#include <hc32_ll.h>
#include <hc32_ll_efm.h>
#include <hc32f4a0.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <cJSON.h>
#include <stdio.h>

#include "rdea_app.h"

extern const char __config_start[];
extern const char __config_end[];

#ifdef MQTT_CONFIG_CLIENT_ID
char client_id_g[64] = MQTT_CONFIG_CLIENT_ID;
#else
char client_id_g[64] = "sgd";
#endif

struct ModbusBuffer mb_buf;

static double P(void* context, double n) {
    struct ModbusBuffer* mb_buf = (struct ModbusBuffer*)context;
    return mb_buf->P[(int)n];
}

static double S(void* context, double n) {
    struct ModbusBuffer* mb_buf = (struct ModbusBuffer*)context;
    return mb_buf->S[(int)n];
}

static double bit(double val, double n) {
    return (double)(((uint32_t)val >> (uint32_t)n) & 1);
}

static double bits(double val, double high, double low) {
    return (double)(((uint32_t)val >> (uint32_t)low) & ((1U << ((uint32_t)high - (uint32_t)low + 1)) - 1));
}

static double combine(double high, double low) {
    return (double)(((uint32_t)high << 16) | ((uint32_t)low & 0xFFFF));
}

static te_variable vars[] = {
    {"P", P, TE_CLOSURE1, &mb_buf},
    {"S", S, TE_CLOSURE1, &mb_buf},
    {"bit", bit, TE_FUNCTION2 | TE_FLAG_PURE, NULL},
    {"bits", bits, TE_FUNCTION3 | TE_FLAG_PURE, NULL},
    {"combine", combine, TE_FUNCTION2 | TE_FLAG_PURE, NULL},
};

static int parse_mqtt(cJSON* root, struct TaskDataDesc* task_data_desc) {
    cJSON* mqtt_item = cJSON_GetObjectItem(root, "mqtt");
    if(!mqtt_item) {
        return -1;
    }

    cJSON* addr_item = cJSON_GetObjectItem(mqtt_item, "addr");
    cJSON* port_item = cJSON_GetObjectItem(mqtt_item, "port");
    cJSON* client_id_item = cJSON_GetObjectItem(mqtt_item, "client_id");
    cJSON* username_item = cJSON_GetObjectItem(mqtt_item, "username");
    cJSON* password_item = cJSON_GetObjectItem(mqtt_item, "password");
    cJSON* topic_item = cJSON_GetObjectItem(mqtt_item, "topic");
    cJSON* period_item = cJSON_GetObjectItem(mqtt_item, "period");

    if(!addr_item || !cJSON_IsString(addr_item) ||
       !port_item || !cJSON_IsNumber(port_item) ||
       !username_item || !cJSON_IsString(username_item) ||
       !password_item || !cJSON_IsString(password_item) ||
       !topic_item || !cJSON_IsString(topic_item) ||
       !period_item || !cJSON_IsNumber(period_item)) {
        return -1;
    }

    if (strlen(addr_item->valuestring) >= sizeof(task_data_desc->mqtt_config.broker) ||
        strlen(username_item->valuestring) >= sizeof(task_data_desc->mqtt_config.username) ||
        strlen(password_item->valuestring) >= sizeof(task_data_desc->mqtt_config.password) ||
        strlen(topic_item->valuestring) >= sizeof(task_data_desc->topic)) {
        return -1;
    }

    strcpy(task_data_desc->mqtt_config.broker, addr_item->valuestring);
    task_data_desc->mqtt_config.port = port_item->valueint;
    strcpy(task_data_desc->mqtt_config.username, username_item->valuestring);
    strcpy(task_data_desc->mqtt_config.password, password_item->valuestring);
    strcpy(task_data_desc->topic, topic_item->valuestring);
    task_data_desc->period = period_item->valueint;
    
    if(!client_id_item) {
        return -1;
    } else if(cJSON_IsString(client_id_item)) {
        if(strlen(client_id_item->valuestring) >= sizeof(task_data_desc->mqtt_config.client_id)) {
            return -1;
        }
        strcpy(task_data_desc->mqtt_config.client_id, client_id_item->valuestring);
    } else if(cJSON_IsNull(client_id_item)) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%s_send", client_id_g);
        strcpy(task_data_desc->mqtt_config.client_id, buf);
    } else {
        return -1;
    }

    task_data_desc->mqtt_config.keep_alive = 60;
    return 0;
}

static int parse_rs485(cJSON* root, struct RS485Config* rs485_config) {
    cJSON* rs485_item = cJSON_GetObjectItem(root, "rs485");
    if(!rs485_item) {
        return -1;
    }

    cJSON* baud_rate_item = cJSON_GetObjectItem(rs485_item, "baudrate");
    cJSON* data_bits_item = cJSON_GetObjectItem(rs485_item, "databits");
    cJSON* stop_bits_item = cJSON_GetObjectItem(rs485_item, "stopbits");
    cJSON* parity_item = cJSON_GetObjectItem(rs485_item, "parity");

    if(!baud_rate_item || !cJSON_IsNumber(baud_rate_item) ||
       !data_bits_item || !cJSON_IsNumber(data_bits_item) ||
       !stop_bits_item || !cJSON_IsNumber(stop_bits_item) ||
       !parity_item || !cJSON_IsNumber(parity_item)) {
        return -1;
    }

    rs485_config->baud_rate = baud_rate_item->valueint;
    rs485_config->data_bits = data_bits_item->valueint;
    rs485_config->stop_bits = stop_bits_item->valueint;
    rs485_config->parity = parity_item->valueint;
    return 0;
}

int parse_data(cJSON* datas_item, struct DevDesc* dev) {
    cJSON* data_item = NULL;
    cJSON_ArrayForEach(data_item, datas_item) {
        if(dev->data_count >= sizeof(dev->datas)/sizeof(dev->datas[0])) {
            break;
        }

        cJSON* name_item = cJSON_GetObjectItem(data_item, "name");
        cJSON* ops_item = cJSON_GetObjectItem(data_item, "ops");
        cJSON* precision_item = cJSON_GetObjectItem(data_item, "precision");
        cJSON* threshold_item = cJSON_GetObjectItem(data_item, "threshold");
        if(!name_item || !cJSON_IsString(name_item) ||
           !ops_item || !cJSON_IsString(ops_item) ||
           !precision_item || !cJSON_IsNumber(precision_item)) {
            return -1;
        }

        if(strlen(name_item->valuestring) >= sizeof(dev->datas[dev->data_count].name)) {
            return -1;
        }
        strcpy(dev->datas[dev->data_count].name, name_item->valuestring);

        te_expr* expr = te_compile(ops_item->valuestring, vars, sizeof(vars)/sizeof(vars[0]), NULL);
        if(!expr) {
            return -1;
        }

        dev->datas[dev->data_count].expr = expr;
        dev->datas[dev->data_count].precision = (uint8_t)precision_item->valueint;

        if(!threshold_item) {
            return -1;
        } else if(cJSON_IsNumber(threshold_item)) {
            dev->datas[dev->data_count].threshold = threshold_item->valuedouble;
        } else if(cJSON_IsNull(threshold_item)) {
            dev->datas[dev->data_count].threshold = 1e10;
        } else {
            return -1;
        }

        dev->data_count++;
    }
}

int parse_devices(cJSON* root, struct TaskDataDesc* task_data_desc) {
    cJSON* devices_item = cJSON_GetObjectItem(root, "devices");
    if(!devices_item || !cJSON_IsArray(devices_item)) {
        return -1;
    }

    cJSON* dev_item = NULL;
    cJSON_ArrayForEach(dev_item, devices_item) {
        if(task_data_desc->dev_count >= 256) {
            break;
        }

        cJSON* name_item = cJSON_GetObjectItem(dev_item, "name");
        cJSON* addr_item = cJSON_GetObjectItem(dev_item, "addr");
        cJSON* datas_item = cJSON_GetObjectItem(dev_item, "datas");
        if(!name_item || !cJSON_IsString(name_item) ||
           !addr_item || !cJSON_IsNumber(addr_item) ||
           !datas_item || !cJSON_IsArray(datas_item)) {
            return -1;
        }

        struct DevDesc* dev = &task_data_desc->devs[task_data_desc->dev_count++];
        if(strlen(name_item->valuestring) >= sizeof(dev->name)) {
            return -1;
        }
        strcpy(dev->name, name_item->valuestring);
        if(addr_item->valueint <=0 || addr_item->valueint >= 255) {
            return -1;
        }
        dev->addr = (uint8_t)addr_item->valueint;

        if(parse_data(datas_item, dev) < 0) {
            return -1;
        }
    }
}

int parse_task_data(struct TaskDataDesc* task_data_desc) {
    if (!task_data_desc) {
        return -1;
    }

    memset(task_data_desc, 0, sizeof(struct TaskDataDesc));
    ULOG_DEBUG("Config data from flash: %s", (const char*)__config_start);

    cJSON* root = cJSON_Parse((const char*)__config_start);
    if(!root) {
        ULOG_ERROR("Failed to parse config JSON");
        return -1;
    }

    if (parse_mqtt(root, task_data_desc) < 0) {
        ULOG_ERROR("Failed to parse MQTT config");
        cJSON_Delete(root);
        return -1;
    }
    if (parse_rs485(root, &task_data_desc->rs485_config) < 0) {
        ULOG_ERROR("Failed to parse RS485 config");
        cJSON_Delete(root);
        return -1;
    }
    if (parse_devices(root, task_data_desc) < 0) {
        ULOG_ERROR("Failed to parse devices config");
        cJSON_Delete(root);
        return -1;
    }
    cJSON_Delete(root);
    return 0;
}

void task_data_debug_print(struct TaskDataDesc* task_data) {
    if (!task_data) {
        return;
    }

    printf("MQTT Config:\n");
    printf("  Broker: %s\n", task_data->mqtt_config.broker);
    printf("  Port: %d\n", task_data->mqtt_config.port);
    printf("  Client ID: %s\n", task_data->mqtt_config.client_id);
    printf("  Username: %s\n", task_data->mqtt_config.username);
    printf("  Password: %s\n", task_data->mqtt_config.password);
    printf("  Keep Alive: %d\n", task_data->mqtt_config.keep_alive);
    printf("RS485 Config:\n");
    printf("  Baud Rate: %d\n", task_data->rs485_config.baud_rate);
    printf("  Data Bits: %d\n", task_data->rs485_config.data_bits);
    printf("  Stop Bits: %d\n", task_data->rs485_config.stop_bits);
    printf("  Parity: %d\n", task_data->rs485_config.parity);
    printf("Devices (%d):\n", task_data->dev_count);
    for (size_t i = 0; i < task_data->dev_count; i++) {
        struct DevDesc* dev = &task_data->devs[i];
        printf("  Device %d:\n", i + 1);
        printf("    Name: %s\n", dev->name);
        printf("    Address: %d\n", dev->addr);
        printf("    Data Points (%d):\n", dev->data_count);
        for (size_t j = 0; j < dev->data_count; j++) {
            printf("      Data Point %d:\n", j + 1);
            printf("        Name: %s\n", dev->datas[j].name);
            printf("        Precision: %d\n", dev->datas[j].precision);
            printf("        Threshold: %.2f\n", dev->datas[j].threshold);
            printf("        Expression: ");
            te_print(dev->datas[j].expr);
            // Note: te_expr is a complex structure; printing it directly may not be meaningful.
        }
    }
}