#include <xizi.h>
#include <user_api.h>
#include <stdlib.h>
#include <stdatomic.h>

#include <cJSON.h>

#include <ulog.h>
#include "lte/lte.h"
#include "rdea_app.h"
extern int breaker_handler(char *msg);

static bool need_reboot = false;
static char err_msg[128] = "Error: ";
static inline void set_err_msg(const char *msg)
{
    strncpy(err_msg + 7, msg, sizeof(err_msg) - 8);
    err_msg[sizeof(err_msg) - 1] = '\0';
}
static char sys_err_msg[128] = "System Error: ";
static inline void set_sys_err_msg(const char *msg)
{
    strncpy(sys_err_msg + 14, msg, sizeof(sys_err_msg) - 15);
    sys_err_msg[sizeof(sys_err_msg) - 1] = '\0';
}
static atomic_bool error_halt;

static inline void server_halt()
{
    while (1)
    {
        asm volatile(
            "wfi" : : : "memory");
    }
}

static int cmd_handler(char *msg)
{
    if (!msg)
    {
        server_halt();
    }

    if (strncmp(msg, "reset", 5) == 0)
    {
        system_reset();
    }
    else
    {
        set_err_msg("Unknown command");
        ULOG_ERROR("Unknown command: %s", msg);
        return -1;
    }

    return -1;
}

static int update_handler(char *msg, int ota)
{
    if (!msg)
    {
        return -1;
    }

    cJSON *root = cJSON_Parse(msg);
    if (!root)
    {
        ULOG_ERROR("Failed to parse JSON");
        set_err_msg("Invalid JSON format");
        return -1;
    }

    cJSON *url_base_item = cJSON_GetObjectItem(root, "url_base");
    cJSON *chunks_item = cJSON_GetObjectItem(root, "chunks");

    if (!url_base_item || !cJSON_IsString(url_base_item) || !chunks_item || !cJSON_IsNumber(chunks_item))
    {
        ULOG_ERROR("Invalid JSON format");
        set_err_msg("Json data type error");
        cJSON_Delete(root);
        return -1;
    }

    int ret = -1;
    if (ota)
    {
        ret = ota_update(chunks_item->valueint, url_base_item->valuestring);
    }
    else
    {
        ret = config_update(chunks_item->valueint, url_base_item->valuestring);
    }
    // bad error handling design
    switch (ret)
    {
    case 0:
        need_reboot = true;
        break;
    case -1:
        set_err_msg("Base Url too long than 127");
        break;
    case -2:
        set_err_msg("Flash erase failed");
        break;
    case -3:
        set_err_msg("Http request failed");
        break;
    case -4:
        set_err_msg("base64 decode failed");
        break;
    case -5:
        set_err_msg("Data length error");
        break;
    case -6:
        set_err_msg("Flash write failed");
        break;
    case -7:
        set_err_msg("Flash verify failed");
        break;
    default:
        break;
    }

    return ret;
}

static int control_handler(const char *msg)
{
    if (!msg)
    {
        set_err_msg("Invalid control message");
        ULOG_ERROR("Empty control message");
        return -1;
    }

    cJSON *root = cJSON_Parse(msg);
    if (!root)
    {
        set_err_msg("Failed to parse JSON");
        ULOG_ERROR("Failed to parse JSON");
        return -1;
    }

    cJSON *addr_item = cJSON_GetObjectItem(root, "addr");
    cJSON *code_item = cJSON_GetObjectItem(root, "code");
    cJSON *value_item = cJSON_GetObjectItem(root, "value");

    if (!addr_item || !cJSON_IsNumber(addr_item) || !code_item || !cJSON_IsNumber(code_item) || !value_item || !cJSON_IsNumber(value_item))
    {
        set_err_msg("Invalid JSON format");
        ULOG_ERROR("Invalid JSON format");
        cJSON_Delete(root);
        return -1;
    }

    int addr = addr_item->valueint;
    int code = code_item->valueint;
    int value = value_item->valueint;

    if (task_handle_control(addr, code, value) < 0)
    {
        set_err_msg("Failed to handle control command");
        ULOG_ERROR("Failed to handle control command");
        cJSON_Delete(root);
        return -1;
    }

    cJSON_Delete(root);
    return 0;
}

static int message_handler(const char *topic, char *msg)
{
    if (!topic || !msg)
    {
        set_err_msg("Invalid message");
        ULOG_ERROR("Empty topic or message");
        return -1;
    }

    // topic = "/{client_id}/{ops}"
    // first match client_id
    char *token = strtok((char *)topic, "/");
    if (!token || strcmp(token, client_id_g) != 0)
    {
        set_err_msg("Client ID mismatch");
        ULOG_ERROR("Client ID mismatch: expected %s, got %s", client_id_g, token ? token : "NULL");
        return -1;
    }

    token = strtok(NULL, "/");
    if (!token)
    {
        set_err_msg("Invalid topic format");
        ULOG_ERROR("Invalid topic format");
        return -1;
    }

    if (strcmp(token, "cmd") == 0)
    {
        return cmd_handler(msg);
    }
    else if (strcmp(token, "update") == 0)
    {
        return update_handler(msg, 1);
    }
    else if (strcmp(token, "config") == 0)
    {
        return update_handler(msg, 0);
    }
    else if (strcmp(token, "control") == 0)
    {
        return control_handler(msg);
    }
    else if (strcmp(token, "breaker") == 0)
    {
        return breaker_handler(msg);
    }
    else
    {
        set_err_msg("Unknown topic");
        ULOG_ERROR("Unknown topic: %s", token);
        return -1;
    }
}

static char topic_resp[64];
static int mqtt_receive_server()
{
    char *topic = NULL;
    char *msg = NULL;
    int ret = 0;

    ULOG_INFO("Starting MQTT receive server task...");

    char topic_resp[64];
    sprintf(topic_resp, "/%s/resp", client_id_g);

    while (1)
    {
        ret = lte_mqtt_wait_msg(MQTT_CONFIG_CHANNEL, &msg, &topic, 10000);
        if (ret == -ETIMEOUT)
        {
            ULOG_DEBUG("No MQTT message received in the last 10 seconds, sending alive message");
            // ShowTask();
            watchdog_feed();
            if (atomic_load(&error_halt))
            {
                if (lte_mqtt_publish(MQTT_CONFIG_CHANNEL, topic_resp, 0, 0, sys_err_msg) < 0)
                {
                    server_halt();
                }
            }
            else
            {
                if (lte_mqtt_publish(MQTT_CONFIG_CHANNEL, topic_resp, 0, 0, "Alive") < 0)
                {
                    server_halt();
                }
            }
            continue;
        }
        else if (ret < 0)
        {
            ULOG_ERROR("Failed to receive MQTT message: %d", ret);
            return -1;
        }

        ret = message_handler(topic, msg);

        if (ret < 0)
        {
            lte_mqtt_publish(MQTT_CONFIG_CHANNEL, topic_resp, 0, 0, err_msg);
            ULOG_ERROR("Failed to handle MQTT message");
        }
        else
        {
            lte_mqtt_publish(MQTT_CONFIG_CHANNEL, topic_resp, 0, 0, "Ok");
            ULOG_INFO("Successfully handled MQTT message");
        }

        if (need_reboot)
        {
            ULOG_INFO("Rebooting system...");
            UserTaskDelay(2000);
            system_reset();
        }

        free(topic);
        free(msg);
        topic = NULL;
        msg = NULL;
    }
}

void server_error(const char *msg)
{
    if (msg)
    {
        set_sys_err_msg(msg);
    }
    else
    {
        set_sys_err_msg("Unknown error");
    }
    atomic_exchange(&error_halt, true);
}

int server_init(void)
{

    ULOG_INFO("Initializing server...");
    int ret;

    atomic_init(&error_halt, false);

    struct LteMqttConfig mqtt_config = {
        .broker = MQTT_CONFIG_BROKER,
        .port = MQTT_CONFIG_PORT,
        .username = MQTT_CONFIG_USERNAME,
        .password = MQTT_CONFIG_PASSWORD,
        .keep_alive = 60,
    };

    strcpy(mqtt_config.client_id, client_id_g);

    int retry = 5;
    while ((ret = lte_mqtt_channel_setup(MQTT_CONFIG_CHANNEL, &mqtt_config)) < 0 && retry--)
    {
        ULOG_ERROR("Failed to setup MQTT channel, retrying... (%d retries left)", retry);
        UserTaskDelay(500);
    }
    if (retry <= 0)
    {
        ULOG_ERROR("Failed to setup MQTT channel after multiple retries");
        return -1;
    }
    char topic_buf[64];
    sprintf(topic_buf, "/%s/config", client_id_g);
    ret = lte_mqtt_subscribe(MQTT_CONFIG_CHANNEL, 1, topic_buf, 0);
    sprintf(topic_buf, "/%s/update", client_id_g);
    ret = lte_mqtt_subscribe(MQTT_CONFIG_CHANNEL, 1, topic_buf, 0);
    sprintf(topic_buf, "/%s/cmd", client_id_g);
    ret = lte_mqtt_subscribe(MQTT_CONFIG_CHANNEL, 1, topic_buf, 0);

    if (ret < 0)
    {
        ULOG_ERROR("Failed to subscribe to MQTT topic");
        return -1;
    }

    UtaskType mqtt = {
        .func_entry = mqtt_receive_server,
        .func_param = NULL,
        .stack_size = 2048,
        .prio = 16,
        .name = "mqtt_server"};
    int mqtt_server_id = UserTaskCreate(mqtt);
    if (mqtt_server_id < 0)
    {
        ULOG_ERROR("Failed to create MQTT server task: %d", mqtt_server_id);
        return -1;
    }
    ret = UserTaskStartup(mqtt_server_id);
    if (ret < 0)
    {
        ULOG_ERROR("Failed to start MQTT server task: %d", ret);
        return -1;
    }

    ULOG_INFO("Server initialized successfully");
    return 0;
}