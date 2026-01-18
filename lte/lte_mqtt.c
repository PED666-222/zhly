#include "stdlib.h"
#include "stdarg.h"
#include "string.h"

#include <xizi.h>
#include <user_api.h>

#include "lte.h"

static int mqtt_post_readies[6] = {-1, -1, -1, -1, -1, -1};
static int mqtt_cmd_results[6] = {0};
static int received_msg_queues[6] = {-1, -1, -1, -1, -1, -1};

enum MqttCmdType {
    MqttCmdConfig,
    MqttCmdOpen,
    MqttCmdClose,
    MqttCmdConnect,
    MqttCmdDisconnect,
    MqttCmdPublish,
    MqttCmdSubscribe,
    MqttCmdUnsubscribe,
};

struct MqttMsg {
    char* topic;
    char* msg;
};


static int lte_mqtt_cmd_string_va(char* buf, int buf_len, enum MqttCmdType cmd_type, int client_idx, va_list args) {
    if(!buf) {
        return -1;
    }

    switch(cmd_type) {
        case MqttCmdConfig: {
            const char* subcmd = va_arg(args, const char*);
            if(!subcmd) {
                goto error_out;
            }

            if(strncmp(subcmd, "version", 7) == 0) {
                int vsn = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d\r\n", subcmd, client_idx, vsn);
            } else if(strncmp(subcmd, "pdpcid", 6) == 0) {
                int pdp_cid = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d\r\n", subcmd, client_idx, pdp_cid);
            } else if(strncmp(subcmd, "ssl", 3) == 0) {
                int ssl_enable = va_arg(args, int);
                int ssl_ctx_idx = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d,%d\r\n", subcmd, client_idx, ssl_enable, ssl_ctx_idx);
            } else if(strncmp(subcmd, "keepalive", 9) == 0) {
                int keep_alive = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d\r\n", subcmd, client_idx, keep_alive);
            } else if(strncmp(subcmd, "session", 7) == 0) {
                int clean_session = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d\r\n", subcmd, client_idx, clean_session);
            } else if(strncmp(subcmd, "timeout", 7) == 0) {
                int pkt_timeout = va_arg(args, int);
                int retry_times = va_arg(args, int);
                int timeout_notice = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d,%d,%d\r\n", subcmd, client_idx, pkt_timeout, retry_times, timeout_notice);
            } else if(strncmp(subcmd, "will", 4) == 0) {
                int will_fg = va_arg(args, int);
                int will_qos = va_arg(args, int);
                int will_retain = va_arg(args, int);
                const char* will_topic = va_arg(args, const char*);
                const char* will_msg = va_arg(args, const char*);
                if(!will_topic || !will_msg) {
                    goto error_out;
                }
                if(strlen(will_topic) > 128 || strlen(will_msg) > 256) {
                    ULOG_ERROR("Will topic or message too long");
                    goto error_out;
                }
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d,%d,%d,\"%s\",\"%s\"\r\n", subcmd, client_idx, will_fg, will_qos, will_retain, will_topic, will_msg);
            } else if(strncmp(subcmd, "send/mode", 9) == 0) {
                int send_mode = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d\r\n", subcmd, client_idx, send_mode);
            } else if(strncmp(subcmd, "recv/mode", 9) == 0) {
                int recv_mode = va_arg(args, int);
                int len_enable = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d,%d\r\n", subcmd, client_idx, recv_mode, len_enable);
            } else if(strncmp(subcmd, "aliauth", 8) == 0) {
                const char* product_key = va_arg(args, const char*);
                const char* device_name = va_arg(args, const char*);
                const char* device_secret = va_arg(args, const char*);
                if(!product_key || !device_name || !device_secret) {
                    goto error_out;
                }
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,\"%s\",\"%s\",\"%s\"\r\n", subcmd, client_idx, product_key, device_name, device_secret);
            } else if(strncmp(subcmd, "onenet", 6) == 0) {
                const char* id = va_arg(args, const char*);
                const char* key = va_arg(args, const char*);
                if(!id || !key) {
                    goto error_out;
                }
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,\"%s\",\"%s\"\r\n", subcmd, client_idx, id, key);
            } else if(strncmp(subcmd, "dataformat", 10) == 0) {
                int send_mode = va_arg(args, int);
                int recv_mode = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d,%d\r\n", subcmd, client_idx, send_mode, recv_mode);
            } else if(strncmp(subcmd, "view/mode", 9) == 0) {
                int view_mode = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d\r\n", subcmd, client_idx, view_mode);
            } else if(strncmp(subcmd, "edit/timeout", 12) == 0) {
                int enable_timeout = va_arg(args, int);
                int timeout = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d,%d\r\n", subcmd, client_idx, enable_timeout, timeout);
            } else if(strncmp(subcmd, "qmtping", 7) == 0) {
                int interval = va_arg(args, int);
                snprintf(buf, buf_len, "AT+QMTCFG=\"%s\",%d,%d\r\n", subcmd, client_idx, interval);
            } else {
                ULOG_ERROR("Unknown MQTT config subcommand: %s", subcmd);
                goto error_out;
            }
            break;
        }
        case MqttCmdOpen: {
            const char* hostname = va_arg(args, const char*);
            int port = va_arg(args, int);
            if(!hostname || port < 0) {
                goto error_out;
            }
            snprintf(buf, buf_len, "AT+QMTOPEN=%d,\"%s\",%d\r\n", client_idx, hostname, port);
            break;
        }
        case MqttCmdClose: {
            snprintf(buf, buf_len, "AT+QMTCLOSE=%d\r\n", client_idx);
            break;
        }
        case MqttCmdConnect: {
            const char* client_id = va_arg(args, const char*);
            const char* username = va_arg(args, const char*);
            const char* password = va_arg(args, const char*);
            if(!client_id || !username || !password) {
                goto error_out;
            }
            snprintf(buf, buf_len, "AT+QMTCONN=%d,\"%s\",\"%s\",\"%s\"\r\n", client_idx, client_id, username, password);
            break;
        }
        case MqttCmdDisconnect: {
            snprintf(buf, buf_len, "AT+QMTDISC=%d\r\n", client_idx);
            break;
        }
        case MqttCmdSubscribe: {
            int topic_num = va_arg(args, int);
            if(topic_num <= 0) {
                ULOG_ERROR("Invalid topic number: %d", topic_num);
                goto error_out;
            }
            snprintf(buf, buf_len, "AT+QMTSUB=%d,%d", client_idx, client_idx);

            for(int i = 0; i < topic_num; i++) {
                const char* topic = va_arg(args, const char*);
                int qos = va_arg(args, int);
                if(!topic || qos < 0 || qos > 2) {
                    ULOG_ERROR("Invalid topic or QoS: %s, %d", topic, qos);
                    goto error_out;
                }
                snprintf(buf + strlen(buf), buf_len - strlen(buf), ",\"%s\",%d", topic, qos);
            }
            snprintf(buf + strlen(buf), buf_len - strlen(buf), "\r\n");
            break;
        }
        case MqttCmdUnsubscribe: {
            int topic_num = va_arg(args, int);
            if(topic_num <= 0) {
                ULOG_ERROR("Invalid topic number: %d", topic_num);
                goto error_out;
            }
            snprintf(buf, buf_len, "AT+QMTUNS=%d,%d", client_idx, client_idx);

            for(int i = 0; i < topic_num; i++) {
                const char* topic = va_arg(args, const char*);
                snprintf(buf + strlen(buf), buf_len - strlen(buf), ",\"%s\"", topic);
                if(!topic) {
                    ULOG_ERROR("Invalid topic: %s", topic);
                    goto error_out;
                }
            }
            snprintf(buf + strlen(buf), buf_len - strlen(buf), "\r\n");
            break;
        }
        case MqttCmdPublish: {
            int qos = va_arg(args, int);
            int retain = va_arg(args, int);
            const char* topic = va_arg(args, const char*);
            int msg_len = va_arg(args, int);
            if(!topic || msg_len < 0 || qos < 0 || qos > 2) {
                ULOG_ERROR("Invalid topic or message length: %s, %d", topic, msg_len);
                goto error_out;
            }
            snprintf(buf, buf_len, "AT+QMTPUBEX=%d,%d,%d,%d,\"%s\",%d\r\n", 
                        client_idx, 0, qos, retain, topic, msg_len);
            break;
        }
        default:
            ULOG_ERROR("Unknown MQTT command type: %d", cmd_type);
            goto error_out;
    }

    return 0;

error_out:
    return -1;
}

static int lte_mqtt_cmd_string(char* buf, int buf_len, enum MqttCmdType cmd_type, int client_idx, ...) {
    if(!buf || buf_len <= 0) {
        return -1;
    }

    va_list args;
    va_start(args, client_idx);
    int rst = lte_mqtt_cmd_string_va(buf, buf_len, cmd_type, client_idx, args);
    va_end(args);

    return rst;
}

int lte_mqtt_channel_setup(int channel_idx, struct LteMqttConfig* config) {

    char* cmd_buf = malloc(256);
    if(!cmd_buf) {
        ULOG_ERROR("Failed to allocate command buffer");
        return -1;
    }
    memset(cmd_buf, 0, 256);

    // config channel
    int rst = -1;
    if(config->keep_alive > 0) {
        rst = lte_mqtt_cmd_string(cmd_buf, 256, MqttCmdConfig, channel_idx, "keepalive", config->keep_alive);
        if(rst < 0) {
            goto error_out;
        }

        ULOG_DEBUG("%s", cmd_buf);
        rst = lte_cmd_call(cmd_buf, AT_RESPONSE_DELAY, NULL);
        if(rst != CMD_CALL_OK) {
            ULOG_ERROR("Failed to set MQTT keep alive: %s", cmd_buf);
            goto error_out;
        }
    }

    // open network
    rst = lte_mqtt_cmd_string(cmd_buf, 256, MqttCmdOpen, channel_idx, config->broker, config->port);
    if(rst < 0) {
        goto error_out;
    }
    ULOG_DEBUG("%s", cmd_buf);
    rst = lte_cmd_call(cmd_buf, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to open MQTT channel: %s", cmd_buf);
        goto error_out;
    }
    if(UserSemaphoreObtain(mqtt_post_readies[channel_idx], 30*1000) == -ETIMEOUT) {
        ULOG_ERROR("MQTT channel open timeout: %s", cmd_buf);
        goto error_out;
    } else if(mqtt_cmd_results[channel_idx] != CMD_CALL_OK) {
        ULOG_ERROR("MQTT channel open failed: %s", cmd_buf);
        goto error_out;
    }
    ULOG_INFO("Opened MQTT channel %d to %s:%d", channel_idx, config->broker, config->port);


    // connect broker
    rst = lte_mqtt_cmd_string(cmd_buf, 256, MqttCmdConnect, channel_idx, 
                              config->client_id, config->username, config->password);
    if(rst < 0) {
        goto error_out;
    }
    ULOG_DEBUG("%s", cmd_buf);
    rst = lte_cmd_call(cmd_buf, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to connect MQTT channel: %s", cmd_buf);
        goto error_out;
    }
    if(UserSemaphoreObtain(mqtt_post_readies[channel_idx], 30*1000) == -ETIMEOUT) {
        ULOG_ERROR("MQTT channel connect timeout: %s", cmd_buf);
        goto error_out;
    }else if(mqtt_cmd_results[channel_idx] != CMD_CALL_OK) {
        ULOG_ERROR("MQTT channel connect failed: %s", cmd_buf);
        goto error_out;
    }
    ULOG_INFO("Connected MQTT channel %d with client ID: %s", channel_idx, config->client_id);

    free(cmd_buf);
    return 0;

error_out:
    free(cmd_buf);
    return -1;
}

int lte_mqtt_channel_close(int channel_idx) {
    if(channel_idx < 0 || channel_idx >= 6) {
        ULOG_ERROR("Invalid MQTT channel index: %d", channel_idx);
        return -1;
    }

    char* cmd_buf = malloc(256);
    if(!cmd_buf) {
        ULOG_ERROR("Failed to allocate command buffer");
        return -1;
    }
    memset(cmd_buf, 0, 256);

    int rst = lte_mqtt_cmd_string(cmd_buf, 256, MqttCmdClose, channel_idx);
    if(rst < 0) {
        ULOG_ERROR("Failed to prepare MQTT close command");
        free(cmd_buf);
        return -1;
    }
    rst = lte_cmd_call(cmd_buf, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to close MQTT channel: %s", cmd_buf);
        free(cmd_buf);
        return -1;
    }
    if(UserSemaphoreObtain(mqtt_post_readies[channel_idx], 30*1000) == -ETIMEOUT) {
        ULOG_ERROR("MQTT channel close timeout: %s", cmd_buf);
        free(cmd_buf);
        return -1;
    }
    ULOG_INFO("Closed MQTT channel %d", channel_idx);

    free(cmd_buf);
    return 0;
}

int lte_mqtt_subscribe(int channel_idx, ...) {
    int rst = -1;
    char* cmd_buf = malloc(256);
    if(!cmd_buf) {
        ULOG_ERROR("Failed to allocate command buffer");
        return -1;
    }
    memset(cmd_buf, 0, 256);

    va_list args;
    va_start(args, channel_idx);
    rst = lte_mqtt_cmd_string_va(cmd_buf, 256, MqttCmdSubscribe, channel_idx, args);
    va_end(args);
    if(rst < 0) {
        ULOG_ERROR("Failed to prepare MQTT subscribe command");
        goto error_out;
    }
    rst = lte_cmd_call(cmd_buf, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to subscribe MQTT topics: %s", cmd_buf);
        goto error_out;
    }
    if(UserSemaphoreObtain(mqtt_post_readies[channel_idx], 30*1000) == -ETIMEOUT) {
        ULOG_ERROR("MQTT subscribe timeout: %s", cmd_buf);
        goto error_out;
    }
    ULOG_INFO("Subscribed MQTT channel %d to topics", channel_idx);

    free(cmd_buf);
    return 0;

error_out:
    free(cmd_buf);
    return -1;
}

int lte_mqtt_publish(int channel_idx, const char* topic, int qos, int retain, const char* msg) {
    if(!topic || !msg) {
        ULOG_ERROR("Invalid topic or message for MQTT publish");
        return -1;
    }

    char* cmd_buf = malloc(256);
    if(!cmd_buf) {
        ULOG_ERROR("Failed to allocate command buffer");
        return -1;
    }
    memset(cmd_buf, 0, 256);

    int rst = -1;
    rst = lte_mqtt_cmd_string(cmd_buf, 256, MqttCmdPublish, channel_idx, qos, retain, topic, strlen(msg));
    if(rst < 0) {
        ULOG_ERROR("Failed to prepare MQTT publish command");
        goto error_out;
    }
    ULOG_DEBUG("%s", cmd_buf);
    rst = lte_cmd_call(cmd_buf, AT_RESPONSE_DELAY, msg);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to publish MQTT message: %s", cmd_buf);
        goto error_out;
    }
    if(UserSemaphoreObtain(mqtt_post_readies[channel_idx], 30*1000) == -ETIMEOUT) {
        ULOG_ERROR("MQTT publish timeout: %s", cmd_buf);
        goto error_out;
    }
    ULOG_INFO("Published MQTT message on channel %d: %s", channel_idx, msg);

    free(cmd_buf);
    return 0;

error_out:
    free(cmd_buf);
    return -1;
}

int lte_mqtt_wait_msg(int client_idx, char** msg, char** topic, int timeout) {
    if(client_idx < 0 || client_idx >= 6) {
        ULOG_ERROR("Invalid MQTT client index: %d", client_idx);
        return -1;
    }
    if(!msg || !topic) {
        ULOG_ERROR("Invalid topic or message buffer for MQTT receive");
        return -1;
    }

    struct MqttMsg mqtt_msg = {
        .topic = NULL,
        .msg = NULL,
    };
    int rst = UserMsgQueueRecv(received_msg_queues[client_idx], &mqtt_msg, sizeof(struct MqttMsg), timeout);

    *msg = mqtt_msg.msg;
    *topic = mqtt_msg.topic;
    return rst;
}

static const char* open_result_err_msg[] = {
    "success",
    "param error",
    "channel already used",
    "PDP activation failed",
    "domain name resolution failed",
    "network disconnected",
};

static const char* conn_retcode_msg[] = {
    "accepted",
    "refused: unacceptable protocol version",
    "refused: identifier rejected",
    "refused: server unavailable",
    "refused: bad user name or password",
    "refused: not authorized"
};

static void mqtt_post_handler(int argc, char* argv[], void* priv) {
    int result_code = 0;
    int channel_idx = atoi(argv[1]);
    if(channel_idx < 0 || channel_idx >= 6) {
        ULOG_ERROR("Invalid MQTT channel index: %d", channel_idx);
        return;
    }

    // OPEN, CLOSE, DISC,
    if(strncmp(argv[0], "QMTOPEN", 7) == 0 || strncmp(argv[0], "QMTDISC", 7) == 0 || strncmp(argv[0], "QMTCLOSE", 8) == 0) {
        result_code = atoi(argv[2]);
        if(result_code == 0) {
            mqtt_cmd_results[channel_idx] = CMD_CALL_OK;
        } else if(result_code == -1) {
            mqtt_cmd_results[channel_idx] = CMD_CALL_ERROR;
        } else if(result_code >= 1 && result_code < 6) {
            mqtt_cmd_results[channel_idx] = CMD_CALL_ERROR;
            ULOG_ERROR("MQTT channel %d open failed: %s", channel_idx, open_result_err_msg[result_code]);
        } else {
            ULOG_ERROR("Unknown MQTT channel open result code: %d", result_code);
            mqtt_cmd_results[channel_idx] = CMD_CALL_ERROR;
        }
    } else if(strncmp(argv[0], "QMTCONN", 7) == 0) {
        result_code = atoi(argv[2]);
        if(result_code == 1) {
            int ret_code = atoi(argv[3]);
            if(ret_code == 0) {
                mqtt_cmd_results[channel_idx] = CMD_CALL_OK;
            } else if(ret_code >= 1 && ret_code < 6) {
                mqtt_cmd_results[channel_idx] = CMD_CALL_ERROR;
                ULOG_ERROR("MQTT channel %d connect failed: %s", channel_idx, conn_retcode_msg[ret_code]);
            } else {
                mqtt_cmd_results[channel_idx] = CMD_CALL_ERROR;
                ULOG_ERROR("Unknown MQTT connect result code: %d", ret_code);
            }
        } else if(result_code == 1) {
            return;
        } else if(result_code == 2) {
            mqtt_cmd_results[channel_idx] = CMD_CALL_ERROR;
        }
    } else if(strncmp(argv[0], "QMTSUB", 6) == 0 || strncmp(argv[0], "QMTPUBEX", 8) == 0) {
        result_code = atoi(argv[3]);
        if(result_code == 0) {
            mqtt_cmd_results[channel_idx] = CMD_CALL_OK;
        } else if(result_code == 1) {
            return;
        } else if(result_code == 2) {
            mqtt_cmd_results[channel_idx] = CMD_CALL_ERROR;
        }
    } else {
        ULOG_ERROR("Unhandled MQTT post response: %s", argv[0]);
        mqtt_cmd_results[channel_idx] = CMD_CALL_ERROR;
    }

    UserSemaphoreAbandon(mqtt_post_readies[channel_idx]);
}

static const char* mqtt_stat_err_msg[] = {
    "no error",
    "connection disconnected by server or reset",
    "PINGREQ timeout",
    "CONNECT timeout or failed",
    "CONNACK timeout or failed",
    "server disconnect activity",
    "failed to send pkg, connection closed by client",
    "network error or remote server unavailable",
    "client disconnect activity",
};

static void mqtt_urc_handler(int argc, char* argv[], void* priv) {
    int client_idx = atoi(argv[1]);
    if(client_idx < 0 || client_idx >= 6) {
        ULOG_ERROR("Invalid MQTT URC client index: %d", client_idx);
        return;
    }

    if(strncmp(argv[0], "QMTSTAT", 7) == 0) {
        int error_code = atoi(argv[2]);
        if (error_code < 0 || error_code >= sizeof(mqtt_stat_err_msg) / sizeof(mqtt_stat_err_msg[0])) {
            ULOG_ERROR("Unknown MQTT status error code: %d", error_code);
            return;
        }
        ULOG_INFO("MQTT client %d status: %s", client_idx, mqtt_stat_err_msg[error_code]);
    } else if(strncmp(argv[0], "QMTRECV", 7) == 0) {
        char* topic = argv[3];
        char* msg = argv[4];

        if(!topic || !msg) {
            ULOG_ERROR("Invalid MQTT message received: topic=%s, msg=%s", topic, msg);
            return;
        }

        struct MqttMsg mqtt_msg;
        mqtt_msg.topic = malloc(strlen(topic) + 1);
        if(!mqtt_msg.topic) {
            ULOG_ERROR("Failed to allocate MQTT topic buffer");
            return;
        }
        mqtt_msg.msg = malloc(strlen(msg) + 1);
        if(!mqtt_msg.msg) {
            ULOG_ERROR("Failed to allocate MQTT message buffer");
            free(mqtt_msg.topic);
            return;
        }
        strncpy(mqtt_msg.topic, topic, strlen(topic) + 1);
        strncpy(mqtt_msg.msg, msg, strlen(msg) + 1);


        if(UserMsgQueueSend(received_msg_queues[client_idx], &mqtt_msg, sizeof(mqtt_msg)) != EOK) {
            ULOG_ERROR("Failed to send MQTT message to queue for client %d", client_idx);
            free(mqtt_msg.topic);
            free(mqtt_msg.msg);
            return;
        }
    }
}


int lte_mqtt_init() {
    for(int i = 0; i < 6; i++) {
        mqtt_post_readies[i] = UserSemaphoreCreate(0);
        if(mqtt_post_readies[i] < 0) {
            ULOG_ERROR("Failed to create MQTT post ready semaphore for channel %d", i);
            return -1;
        }
        mqtt_cmd_results[i] = CMD_CALL_ERROR; // default to error
    }

    for(int i = 0; i < 6; i++) {
        received_msg_queues[i] = UserMsgQueueCreate(sizeof(struct MqttMsg), 8);
        if(received_msg_queues[i] < 0) {
            ULOG_ERROR("Failed to create MQTT message queue for channel %d", i);
            return -1;
        }
    }

    struct RespHandler post_handler = {
        .func = mqtt_post_handler,
        .priv = NULL
    };
    struct RespHandler urc_handler = {
        .func = mqtt_urc_handler,
        .priv = NULL
    };

    lte_resp_handler_register("QMTOPEN", post_handler);
    lte_resp_handler_register("QMTCLOSE", post_handler);
    lte_resp_handler_register("QMTCONN", post_handler);
    lte_resp_handler_register("QMTDISC", post_handler);
    lte_resp_handler_register("QMTSUB", post_handler);
    lte_resp_handler_register("QMTUNS", post_handler);
    lte_resp_handler_register("QMTPUBEX", post_handler);

    lte_resp_handler_register("QMTSTAT", urc_handler);
    lte_resp_handler_register("QMTRECV", urc_handler);

    ULOG_INFO("LTE MQTT module initialized");
    return 0;
}

