#include <stdlib.h>
#include <stdint.h>

#include <xizi.h>
#include <user_api.h>
#include <device.h>

#include <hashmap.h>
#include "lte.h"

#define CMD_CALL_OK 0
#define CMD_CALL_ERROR 1

static int port = -1;

static int cmd_call_mutex = -1;

static int cmd_resp_ready = -1;
static int cmd_edit_ready = -1;

static int cmd_call_rst = -1;

static int listen_thread_id = -1;

static struct Hashmap* resp_handlers = NULL;
static int handler_map_mutex = -1;

static int lte_port_config() {

    port = open("/dev/usart4_dev4", O_RDWR);
    if(port < 0) {
        ULOG_ERROR("open usart4_dev4 failed");
    }

    struct SerialDataCfg serial_cfg = {0};
    serial_cfg.serial_baud_rate = BAUD_RATE_115200;
    serial_cfg.serial_data_bits = DATA_BITS_8;
    serial_cfg.serial_stop_bits = STOP_BITS_1;
    serial_cfg.serial_parity_mode = PARITY_NONE;
    serial_cfg.serial_timeout = -1;
    serial_cfg.dev_recv_callback = NULL;

    if(ioctl(port, OPE_INT, &serial_cfg) < 0) {
        ULOG_ERROR("ioctl usart4_dev4 failed");
        close(port);
        return -1;
    }

    return 0;
}

enum FrameMatchState {
    Idle,
    MatchStartCR,
    InFrame,
    MatchEndCR,
};

static enum FrameMatchState state = Idle;
static uint8_t frame_buf[4096 + 32] = {0};
static int frame_buf_idx = 0;

static int lte_match_frame(uint8_t c) {
    switch (state) {
        case Idle:
            if(c == '\r') {
                state = MatchStartCR;
            }
            break;

        case MatchStartCR:
            if(c == '\n') {
                state = InFrame;
            } else if(c == '\r') {
                state = MatchStartCR;
            } else {
                state = Idle;
            }
            break;
            
        case InFrame:
            if(c == '\r') {
                state = MatchEndCR;
            } else {
                if(c == ' ' && frame_buf[frame_buf_idx - 1] == '>' && frame_buf_idx == 1) {
                    state = Idle; // special case for '>'
                    frame_buf[frame_buf_idx] = '\0';
                    int len = frame_buf_idx;
                    frame_buf_idx = 0;
                    return len; // return immediately if only '>' is received
                }

                if(frame_buf_idx >= sizeof(frame_buf) - 1) {
                    goto buf_overflow;
                }
                frame_buf[frame_buf_idx++] = c;
            }
            break;
        
        case MatchEndCR:
            if(c == '\n') {
                state = Idle;
                frame_buf[frame_buf_idx] = '\0';
                int len = frame_buf_idx;
                frame_buf_idx = 0; 
                return len;
            } else if(c == '\r') {
                if(frame_buf_idx >= sizeof(frame_buf) - 1) {
                    goto buf_overflow;
                }
                frame_buf[frame_buf_idx++] = '\r';
            } else {
                if(frame_buf_idx >= sizeof(frame_buf) - 2) {
                    goto buf_overflow;
                }
                frame_buf[frame_buf_idx++] = '\r';
                frame_buf[frame_buf_idx++] = c;
                state = InFrame;
            }
            break;

        default:
            ULOG_ERROR("Unknown state in lte_match_frame");
            return -1;
    }
    return 0;

buf_overflow:
    state = Idle;
    frame_buf_idx = 0;
    ULOG_ERROR("Frame buffer overflow");
    return -1;
}

static int parse_params(char* params, char **argv, int max_args) {
    int argc = 0;
    char* p = params;
    
    if (!params || !argv) {
        return 0;
    }

    // Handle empty string case
    if(!*p) {
        return 0;
    }

    while(argc < max_args) {
        // skip leading spaces
        while(*p && *p == ' ') p++;
        
        char* start = p;
        
        // Find the end of current argument
        while(*p && *p != ',') {
            if(*p == '"') {
                p++; // skip opening quote
                while(*p && *p != '"') {
                    p++;
                }
                if(!*p) {
                    return -1; // unclosed quote
                }
                p++; // skip closing quote
            } else {
                p++;
            }
        }
        
        char* end = p;
        bool has_comma = (*p == ',');
        
        // Remove trailing spaces
        while(end > start && *(end-1) == ' ') {
            end--;
        }
        
        // Process the argument
        if(start == end) {
            // Empty argument
            argv[argc++] = NULL;
        } else if(*start == '"' && *(end-1) == '"' && end - start > 1) {
            // Quoted argument - remove quotes
            start++;
            end--;
            if(start == end) {
                // Empty quoted string
                argv[argc++] = NULL;
            } else {
                *end = '\0';
                argv[argc++] = start;
            }
        } else {
            // Regular argument
            *end = '\0';
            argv[argc++] = start;
        }
        
        // Move past the comma if present
        if(has_comma) {
            p++;
            // Check if we've reached the end of string after the comma
            // If so, we need to add one more empty argument
            if(!*p && argc < max_args) {
                argv[argc++] = NULL;
            }
        } else {
            // No more commas, we're done
            break;
        }
        
        // Check if we've reached the end of string
        if(!*p) {
            break;
        }
    }

    return argc;
}

static void handle_cmd_response(int frame_len) {
    char* delim = strchr(frame_buf, ':');
    if (delim) {
        *delim = '\0';
        char* cmd_name = frame_buf + 1;
        char* params = (delim + 2 < (char*)frame_buf + frame_len) ? delim + 2 : NULL; // ensure within bounds
        if (!params) {
            ULOG_ERROR("Malformed command response: insufficient data after ':'");
            return;
        }
        ULOG_DEBUG("\ncmd: %s\nparams: %s", cmd_name, params);

        if (strncmp(cmd_name, "CME ERROR", 10) == 0 || strncmp(cmd_name, "CMS ERROR", 10) == 0) {
            cmd_call_rst = CMD_CALL_ERROR;
            UserSemaphoreAbandon(cmd_resp_ready);
        }

        UserMutexObtain(handler_map_mutex, -1); // wait indefinitely
        struct RespHandler* handler = hashmap_get(resp_handlers, cmd_name);
        UserMutexAbandon(handler_map_mutex);

        char* argv[16] = {0}; // max 16 params
        argv[0] = cmd_name;

        if (handler) {
            int argc = parse_params(params, argv + 1, 15);
            if (argc < 0) {
                ULOG_ERROR("Failed to parse command parameters: %s", params);
                return;
            }
            handler->func(argc + 1, argv, handler->priv);
            ULOG_DEBUG("Command handler executed: %s, argc: %d", cmd_name, argc);
        }
    } else {
        ULOG_ERROR("Invalid command response format: %s", frame_buf);
    }
}

static void handle_ok_response() {
    ULOG_DEBUG("CMD OK");
    cmd_call_rst = CMD_CALL_OK;
    UserSemaphoreAbandon(cmd_resp_ready);
}

static void handle_error_response() {
    ULOG_DEBUG("CMD ERROR");
    cmd_call_rst = CMD_CALL_ERROR;
    UserSemaphoreAbandon(cmd_resp_ready);
}

static void handle_edit_ready_response() {
    ULOG_DEBUG("Edit input ready: %s", frame_buf);
    UserSemaphoreAbandon(cmd_edit_ready);
}

static void handle_rdy_response() {
    ULOG_INFO("LTE module is ready");
    UserSemaphoreAbandon(cmd_resp_ready);
}

static void handle_unhandled_response(int frame_len) {
    ULOG_DEBUG("Unhandled response: %s, with length: %d", frame_buf, frame_len);
}

static bool read_mode = false;
static bool start_read = false;
static int lte_frame_parser(int frame_len) {
    if (start_read) {

        if(frame_len != 4096) {
            ULOG_ERROR("Expected 4096 bytes in read mode, got %d", frame_len);
        } else {
            UserMutexObtain(handler_map_mutex, -1); // wait indefinitely
            struct RespHandler* handler = hashmap_get(resp_handlers, "http_resp");
            UserMutexAbandon(handler_map_mutex);

            handler->func(0, NULL, frame_buf);
        } 

        state = InFrame;
        start_read = false;
    } else if (frame_buf[0] == '+') {
        handle_cmd_response(frame_len);
    } else if (strncmp(frame_buf, "OK", 2) == 0) {
        handle_ok_response();
    } else if (strncmp(frame_buf, "ERROR", 5) == 0) {
        handle_error_response();
    } else if (strncmp(frame_buf, ">", 1) == 0) {
        handle_edit_ready_response();
    } else if (strncmp(frame_buf, "RDY", 3) == 0) {
        handle_rdy_response();
    } else if (strncmp(frame_buf, "CONNECT", 7) == 0) {
        if (read_mode) {
            state = InFrame;
            start_read = true;
        } else {
            handle_edit_ready_response();
        }
    } else {
        handle_unhandled_response(frame_len);
    }
    return 0;
}

static uint8_t recive_buf[SERIAL_RB_BUFSZ] = {0};
static int lte_port_listener() {
    if(port < 0) {
        ULOG_ERROR("LTE port not opened");
        return -1;
    }

    int read_bytes = 0;
    int frame_len = 0;
    while(1)  {
        read_bytes = read(port, recive_buf, sizeof(recive_buf));
        for(int i = 0; i < read_bytes; i++) {
            frame_len = lte_match_frame(recive_buf[i]);
            if(frame_len > 0) {
                lte_frame_parser(frame_len);
            }
        }
    }
}

int lte_cmd_call(const char* cmd, int timeout, const char* edit_input) {
    if(port < 0) {
        ULOG_ERROR("LTE port not opened");
        return -1;
    }

    UserMutexObtain(cmd_call_mutex, -1); // wait indefinitely

    if(edit_input != NULL && strncmp(edit_input, "\r\n", 2) == 0) {
        ULOG_DEBUG("enter read mode");
        read_mode = true;
    }

    ULOG_DEBUG("Sending command: %s", cmd);

    if(write(port, cmd, strlen(cmd)) < 0) {
        ULOG_ERROR("Failed to write command: %s", cmd);
        goto error_out;
    }

    // if edit_input is provided, wait for it to be ready
    if(edit_input != NULL && strncmp(edit_input, "\r\n", 2) != 0) {
        if(UserSemaphoreObtain(cmd_edit_ready, timeout) == -ETIMEOUT) {
            ULOG_ERROR("Command edit wait timeout: %s", cmd);
            goto error_out;
        }
        if(write(port, edit_input, strlen(edit_input)) < 0) {
            ULOG_ERROR("Failed to write edit input: %s", edit_input);
            goto error_out;
        }
    }

    if(UserSemaphoreObtain(cmd_resp_ready, timeout) == -ETIMEOUT) {
        ULOG_ERROR("Command response timed out: %s", cmd);
        goto error_out;
    }

    int ret = cmd_call_rst;

    read_mode = false;
    UserMutexAbandon(cmd_call_mutex);

    return ret;

error_out:
    read_mode = false;
    UserMutexAbandon(cmd_call_mutex);
    return -1;
}

int lte_rtx_init() {
    if(lte_port_config() < 0) {
        ULOG_ERROR("Failed to configure LTE port");
        return -1;
    }

    cmd_call_mutex = UserMutexCreate();
    if(cmd_call_mutex < 0) {
        ULOG_ERROR("Failed to create command call mutex");
        goto error_mutex;
    }

    handler_map_mutex = UserMutexCreate();
    if(handler_map_mutex < 0) {
        ULOG_ERROR("Failed to create response handlers mutex");
        goto error_map_mutex;
    }

    cmd_resp_ready = UserSemaphoreCreate(0);
    if(cmd_resp_ready < 0) {
        ULOG_ERROR("Failed to create command response semaphore");
        goto error_resp_ready;
    }
    cmd_edit_ready = UserSemaphoreCreate(0);
    if(cmd_edit_ready < 0) {
        ULOG_ERROR("Failed to create command edit semaphore");
        goto error_edit_ready;
    }

    resp_handlers = hashmap_create(64);
    if(!resp_handlers) {
        ULOG_ERROR("Failed to create response handlers hashmap");
        goto error_hashmap;
    }

    UtaskType listen_task = {
        .name = "LTE_RTX_Listener",       // Name of the task
        .func_entry = lte_port_listener,  // Entry function for the task
        .func_param = NULL,               // Parameters to pass to the task function
        .stack_size = 2048,               // Stack size for the task
        .prio = 24                       // Priority of the task
    };
    listen_thread_id = UserTaskCreate(listen_task);
    if(listen_thread_id < 0) {
        ULOG_ERROR("Failed to create LTE port listener task");
        goto error_out;
    }
    if(UserTaskStartup(listen_thread_id) != EOK) {
        ULOG_ERROR("Failed to start LTE port listener task");
        UserTaskDelete(listen_thread_id);
        listen_thread_id = -1;
        goto error_out;
    }
    ULOG_INFO("Create LTE port listener task with ID: %d", listen_thread_id);

    return 0;


error_out:
    hashmap_free(resp_handlers);
    resp_handlers = NULL;
error_hashmap:
    UserSemaphoreDelete(cmd_edit_ready);
    cmd_edit_ready = -1;
error_edit_ready:
    UserSemaphoreDelete(cmd_resp_ready);
    cmd_resp_ready = -1;
error_resp_ready:
    UserMutexDelete(handler_map_mutex);
    handler_map_mutex = -1;
error_map_mutex:
    UserMutexDelete(cmd_call_mutex);
    cmd_call_mutex = -1;
error_mutex:
    return -1;
}

int lte_resp_handler_register(const char* cmd_name, struct RespHandler handler) {
    if(!cmd_name) {
        ULOG_ERROR("Invalid command name");
        return -1;
    }

    if (handler_map_mutex < 0) {
        ULOG_ERROR("Invalid handler_map_mutex");
        return -1;
    }

    void* new_handler = malloc(sizeof(struct RespHandler));
    if(!new_handler) {
        ULOG_ERROR("Failed to allocate memory for response handler");
        return -1;
    }
    memcpy(new_handler, &handler, sizeof(struct RespHandler));

    UserMutexObtain(handler_map_mutex, -1);
    void* origin = hashmap_insert(resp_handlers, cmd_name, new_handler);
    if(!origin) {
        ULOG_ERROR("Failed to register response handler for command: %s", cmd_name);
        UserMutexAbandon(handler_map_mutex);
        return -1;
    }
    UserMutexAbandon(handler_map_mutex);

    if(origin && origin != (void*)-1) {
        free(origin); // Free the previous handler if it exists
    }

    ULOG_INFO("Registered response handler for command: %s", cmd_name);
    return 0;
}

int lte_resp_handler_unregister(const char* cmd_name) {
    if(!cmd_name) {
        ULOG_ERROR("Invalid command name for unregistration");
        return -1;
    }

    if (handler_map_mutex < 0) {
        ULOG_ERROR("Invalid handler_map_mutex");
        return -1;
    }

    UserMutexObtain(handler_map_mutex, -1);
    void* origin = hashmap_remove(resp_handlers, cmd_name);
    if(!origin) {
        ULOG_ERROR("Failed to unregister response handler for command: %s", cmd_name);
        UserMutexAbandon(handler_map_mutex);
        return -1;
    }
    UserMutexAbandon(handler_map_mutex);

    if(origin) {
        free(origin); // Free the handler if it exists
    }

    ULOG_INFO("Unregistered response handler for command: %s", cmd_name);
    return 0;
}

// only used for startup code
void lte_wait_for_ready() {
    UserSemaphoreObtain(cmd_resp_ready, -1);
}
