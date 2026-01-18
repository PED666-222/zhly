
#include "rdea_app.h"
#include "lte/lte.h"
#include <user_api.h>
#include <stdatomic.h>
#include <nanomodbus.h>
#include <cJSON.h>
#include <ulog.h>
#include <stdlib.h>
#include <time.h>

#define TASK_MQTT_IDX 1

extern nmbs_t nmbs_client;

static struct TaskDataDesc task_data_desc;
static atomic_uintptr_t json_root;
static int msg_send_signal = -1;

static cJSON* double_to_string_item(double val, uint8_t precision) {
    char buf[32];
    if(precision == 0) {
        snprintf(buf, sizeof(buf), "%.0f", val);
    } else if(precision == 1) {
        snprintf(buf, sizeof(buf), "%.1f", val);
    } else if(precision == 2) {
        snprintf(buf, sizeof(buf), "%.2f", val);
    } else {
        return NULL;
    }
    return cJSON_CreateString(buf);
}

static cJSON* int_to_string_item(int val) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", val);
    return cJSON_CreateString(buf);
}

static void task_failed(const char* msg) {
    ULOG_ERROR("Task failed, halting...");
    server_error(msg);
    abort();
}

static inline void send_message_sync(char* msg) {
    int ret = lte_mqtt_publish(TASK_MQTT_IDX, task_data_desc.topic, 0, 0, msg);
    if(ret < 0) {
        ULOG_ERROR("Failed to publish MQTT message: %d", ret);
        task_failed("Failed to publish MQTT message");
    }
}

static void send_notify() {
    int sleep_time = task_data_desc.period * 1000;
    UserTaskDelay(10 * 1000);
    while(1) {
        UserTaskDelay(sleep_time);
        UserSemaphoreAbandon(msg_send_signal);
    }
}

static void send_message_async() {
    while(1) {
        if(UserSemaphoreObtain(msg_send_signal, WAITING_FOREVER) < 0) {
            ULOG_ERROR("Failed to obtain semaphore");
            task_failed("Failed to obtain semaphore");
        }

        cJSON* root = (cJSON*)atomic_exchange(&json_root, (uintptr_t)NULL);
        if(!root) {
            ULOG_ERROR("JSON root is NULL");
            continue;
        }

        char* msg = cJSON_PrintUnformatted(root);
        if(!msg) {
            ULOG_ERROR("Failed to print JSON");
            task_failed("Failed to print JSON");
        }

        send_message_sync(msg);
        // ULOG_DEBUG("Publishing message: %s", msg);
        

        free(msg);
    }
}

static void send_message_urgent(cJSON* dev) {
    cJSON* root = cJSON_CreateObject();
    if(!root) {
        ULOG_ERROR("Failed to create JSON root object for urgent message");
        task_failed("Failed to create JSON root object for urgent message");
    }

    if(!cJSON_AddStringToObject(root, "clientId", task_data_desc.mqtt_config.client_id)) {
        ULOG_ERROR("Failed to add clientId to JSON root for urgent message");
        task_failed("Failed to add clientId to JSON root for urgent message");
    }

    char datetime[32];
    time_t current_time = time(NULL);
    struct tm* tm_info = localtime(&current_time);
    strftime(datetime, sizeof(datetime), "%Y-%m-%d %H:%M:%S", tm_info);
    if(!cJSON_AddStringToObject(root, "time", datetime)) {
        ULOG_ERROR("Failed to add timestamp to JSON root for urgent message");
        task_failed("Failed to add timestamp to JSON root for urgent message");
    }

    cJSON* meters = cJSON_CreateArray();
    if(!meters) {
        ULOG_ERROR("Failed to create JSON array for urgent message");
        task_failed("Failed to create JSON array for urgent message");
    }

    if(!cJSON_AddItemToArray(meters, dev)) {
        ULOG_ERROR("Failed to add device data to meters array for urgent message");
        task_failed("Failed to add device data to meters array for urgent message");
    }

    if(!cJSON_AddItemToObject(root, "meters", meters)) {
        ULOG_ERROR("Failed to add meters array to JSON root for urgent message");
        task_failed("Failed to add meters array to JSON root for urgent message");
    }

    cJSON* prev_root = (cJSON*)atomic_exchange(&json_root, (uintptr_t)root);
    if(prev_root) {
        cJSON_Delete(prev_root);
    }

    UserSemaphoreAbandon(msg_send_signal);
}

static void poll_data() {
    int state;
    int urgent_send;
    cJSON* meters = cJSON_CreateArray();
    if(!meters) {
        ULOG_ERROR("Failed to create JSON array");
        task_failed("Failed to create JSON array");
    }

    ULOG_DEBUG("Polling data from %d devices", task_data_desc.dev_count);
    for(int i = 0; i < task_data_desc.dev_count; i++) {
        struct DevDesc* dev = &task_data_desc.devs[i];

        cJSON* dev_data = cJSON_CreateObject();
        if(!dev_data) {
            ULOG_ERROR("Failed to create JSON object");
            task_failed("Failed to create JSON object");
        }
        if(!cJSON_AddStringToObject(dev_data, "name", dev->name)) {
            ULOG_ERROR("Failed to add device name to JSON");
            task_failed("Failed to add device name to JSON");
        }

        state = 1;
        urgent_send = 0;
        int err = 0;
        ULOG_DEBUG("1");
        nmbs_set_destination_rtu_address(&nmbs_client, dev->addr);
        if((err = nmbs_read_holding_registers(&nmbs_client, 0, 100, mb_buf.P)) != NMBS_ERROR_NONE) {
            ULOG_ERROR("Failed to read holding registers from device %d, with %d", i, err);
            state = 0;
            goto next_turn;
        }
        if((err = nmbs_read_holding_registers(&nmbs_client, 100, 58, mb_buf.P + 100)) != NMBS_ERROR_NONE) {
            ULOG_ERROR("Failed to read holding registers from device %d, with %d", i, err);
            state = 0;
            goto next_turn;
        }
        if((err = nmbs_read_holding_registers(&nmbs_client, 0x2100, 16, mb_buf.S)) != NMBS_ERROR_NONE) {
            ULOG_ERROR("Failed to read holding registers from device %d, with %d", i, err);
            state = 0;
            goto next_turn;
        }

        ULOG_DEBUG("2");

        cJSON* values = cJSON_CreateObject();
        if(!values) {
            ULOG_ERROR("Failed to create JSON object for values");
            task_failed("Failed to create JSON object for values");
        }

        for(int j = 0; j < dev->data_count; j++) {
            double val = te_eval(dev->datas[j].expr);
            if(val > dev->datas[j].threshold) {
                ULOG_WARNING("Value %f for data point %d of device %d exceeds threshold %f", 
                             val, j, i, dev->datas[j].threshold);
                urgent_send = 1;
            }

            cJSON* item = double_to_string_item(val, dev->datas[j].precision);
            if(!item) {
                ULOG_ERROR("Failed to create JSON item for data point %d of device %d", j, i);
                task_failed("Failed to create JSON item for data point");
            }
            if(!cJSON_AddItemToObject(values, dev->datas[j].name, item)) {
                ULOG_ERROR("Failed to add data point %d of device %d to JSON", j, i);
                task_failed("Failed to add data point to JSON");
            }
        }

        if(!cJSON_AddItemToObject(dev_data, "values", values)) {
            ULOG_ERROR("Failed to add values to JSON");
            task_failed("Failed to add values to JSON");
        }

next_turn:
        if(!cJSON_AddStringToObject(dev_data, "state", state ? "1" : "0")) {
            ULOG_ERROR("Failed to add device state to JSON");
            task_failed("Failed to add device state to JSON");
        }

        if(urgent_send) {
            cJSON* dev = cJSON_Duplicate(dev_data, 1);
            if(!dev) {
                ULOG_ERROR("Failed to duplicate device data for urgent send");
                task_failed("Failed to duplicate device data for urgent send");
            }
            send_message_urgent(dev);
        }

        if(!cJSON_AddItemToArray(meters, dev_data)) {
            ULOG_ERROR("Failed to add device data to meters array");
            task_failed("Failed to add device data to meters array");
        }
    }
    ULOG_DEBUG("3");

    cJSON* root = cJSON_CreateObject();
    if(!root) {
        ULOG_ERROR("Failed to create JSON root object");
        task_failed("Failed to create JSON root object");
    }
    if(!cJSON_AddStringToObject(root, "clientId", task_data_desc.mqtt_config.client_id)) {
        ULOG_ERROR("Failed to add clientId to JSON root");
        task_failed("Failed to add clientId to JSON root");
    }

    char datetime[32];
    time_t current_time = time(NULL);
    struct tm* tm_info = localtime(&current_time);
    strftime(datetime, sizeof(datetime), "%Y-%m-%d %H:%M:%S", tm_info);

    if(!cJSON_AddStringToObject(root, "time", datetime)) {
        ULOG_ERROR("Failed to add timestamp to JSON root");
        task_failed("Failed to add timestamp to JSON root");
    }

    if(!cJSON_AddItemToObject(root, "meters", meters)) {
        ULOG_ERROR("Failed to add meters to JSON root");
        task_failed("Failed to add meters to JSON root");
    }

    cJSON* prev_root = (cJSON*)atomic_exchange(&json_root, (uintptr_t)root);
    if(prev_root) {
        cJSON_Delete(prev_root);
    }
}

void task_start() {

    memset(&mb_buf, 0, sizeof(mb_buf));
    mb_buf.lock = UserMutexCreate();
    if(mb_buf.lock < 0) {
        ULOG_ERROR("Failed to create Modbus buffer mutex");
        task_failed("Failed to create Modbus buffer mutex");
    }

    if(parse_task_data(&task_data_desc) < 0) {
        ULOG_ERROR("Failed to parse configuration data");
        task_failed("Failed to parse configuration data");
    }

    task_data_debug_print(&task_data_desc);

    if(lte_mqtt_channel_setup(TASK_MQTT_IDX, &task_data_desc.mqtt_config) < 0) {
        ULOG_ERROR("Failed to setup MQTT channel");
        task_failed("Failed to setup MQTT channel");
    }

    if(rs485_port_config(&task_data_desc.rs485_config) < 0) {
        ULOG_ERROR("Failed to configure RS485 port");
        task_failed("Failed to configure RS485 port");
    }
    
    msg_send_signal = UserSemaphoreCreate(0);
    if(msg_send_signal < 0) {
        ULOG_ERROR("Failed to create message send semaphore");
        task_failed("Failed to create message send semaphore");
    }

    atomic_init(&json_root, (uintptr_t)NULL);

    UtaskType notify = {
        .func_entry = send_notify,
        .func_param = NULL,
        .stack_size = 1024,
        .prio = 18,
        .name = "notify"
    };
    int notify_id = UserTaskCreate(notify);
    if (notify_id < 0) {
        ULOG_ERROR("Failed to create notify task: %d", notify_id);
        task_failed("Failed to create notify task");
    }
    int ret = UserTaskStartup(notify_id);
    if (ret < 0) {
        ULOG_ERROR("Failed to start notify task: %d", ret);
        task_failed("Failed to start notify task");
    }

    UtaskType send = {
        .func_entry = send_message_async,
        .func_param = NULL,
        .stack_size = 4096,
        .prio = 18,
        .name = "send"
    };
    int send_id = UserTaskCreate(send);
    if (send_id < 0) {
        ULOG_ERROR("Failed to create send task: %d", send_id);
        task_failed("Failed to create send task");
    }
    ret = UserTaskStartup(send_id);
    if (ret < 0) {
        ULOG_ERROR("Failed to start send task: %d", ret);
        task_failed("Failed to start send task");
    }

    while(1) {
        poll_data();
    }
}

int task_handle_control(int dev_addr, int code, int value) {
    // lock needed

    return 0;
}