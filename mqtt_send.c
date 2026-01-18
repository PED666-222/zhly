#include <xizi.h>
#include <user_api.h>
#include <stdlib.h>

#include <cJSON.h>
#include "modbus/nanomodbus.h"
#include <ulog.h>
#include "lte/lte.h"
#include "rdea_app.h"
#include "global.h"
#include "JSON_Tool/jsontool.h"
#include "Sensor/Leak_Sensor/leak.h"
#include "Sensor/AD400_Sensor/ad400.h"
#include "Sensor/Breaker_Sensor/breaker.h"
#include "Sensor/CO2_Sensor/co2.h"
#include "Sensor/Human_Sensor/human.h"
#include "Sensor/Noise_Sensor/noise.h"
#include "Sensor/TempHumi_Sensor/temphumi.h"
#include "Sensor/TVOC_Sensor/tvoc.h"

#define MQTT_TEXT_TOPIC "/gateway/xixiu/91330109099"
nmbs_t nmbs_client;

static int date_send_server()
{
    int ret = 0;
    int ii = 0;
    s_Breaker_Sensor breaker;
    s_AD400_Sensor ad400;
    while (1)
    {

        cJSON *root = cJSON_CreateObject();
        if (!root)
        {
            ULOG_ERROR("create json failed");
            continue;
        }
        ULOG_DEBUG("create json object success");

        // 添加saleid和gateid字段
        cJSON_AddStringToObject(root, "saleid", SALE_ID);
        cJSON_AddStringToObject(root, "gateid", CLIENT_ID);

        cJSON *sensor_values_array = cJSON_AddArrayToObject(root, "values");
#ifdef TEMP_HUMI_SUPPORT
        cJSON *temp_humi_node = temp_humi_sensor_get_json_data();
        cJSON_AddItemToArray(sensor_values_array, temp_humi_node);
        ULOG_DEBUG("create temp humi node success");
#endif
        watchdog_feed();
#ifdef NOISE_SUPPORT
        // 读取噪音数据
        cJSON *noise_node = noise_sensor_get_json_data();
        cJSON_AddItemToArray(sensor_values_array, noise_node);
        ULOG_DEBUG("create moise node success");
#endif

#ifdef HUMAN_SUPPORT
        // 读取人体感应数据
        cJSON *human_node = human_sensor_get_json_data();
        cJSON_AddItemToArray(sensor_values_array, human_node);
        ULOG_DEBUG("create human node success");
#endif

#ifdef AD400_SUPPORT
        // 读取电流表ad400数据
        cJSON *ad400_node = ad400_sensor_get_json_data();
        cJSON_AddItemToArray(sensor_values_array, ad400_node);
        ULOG_DEBUG("create ad400 node success");
#endif
        watchdog_feed();
#ifdef TVOC_SUPPORT
        cJSON *tvoc_node = tvoc_sensor_get_json_data();
        cJSON_AddItemToArray(sensor_values_array, tvoc_node);
        ULOG_DEBUG("create tvoc node success");
#endif

#ifdef COO_SUPPORT
        cJSON *co2_node = co2_get_json_data();
        cJSON_AddItemToArray(sensor_values_array, co2_node);
        ULOG_WARNING("co2 node OK");
#endif

#ifdef LEAK_SUPPORT
        cJSON *leak_node = leak_sensor_get_json_data();
        cJSON_AddItemToArray(sensor_values_array, leak_node);
        ULOG_DEBUG("create leak node success");
#endif

        watchdog_feed();
#ifdef BREAKER_SUPPORT
        cJSON *breaker_node = breaker_get_json_data();
        cJSON_AddItemToArray(sensor_values_array, breaker_node);
        ULOG_DEBUG("create breaker node success");
#endif
        char *json_str = cJSON_Print(root);
        lte_mqtt_publish(MQTT_CONFIG_CHANNEL, MQTT_TEXT_TOPIC, 0, 0, json_str);
        cJSON_Delete(root);
        cJSON_free(json_str);

        watchdog_feed();
        for (ii = 0; ii < 5; ii++)
        {
            UserTaskDelay(1000);
        }
    }
}
// 断路器控制
int breaker_handler(char *msg)
{
    if (!msg)
    {
        ULOG_ERROR("Empty control message");
        return -1;
    }
    cJSON *root = cJSON_Parse(msg);
    if (!root)
    {
        ULOG_ERROR("Failed to parse JSON");
        return -1;
    }
    cJSON *func_id = cJSON_GetObjectItem(root, "functionid");
    cJSON *client_id = cJSON_GetObjectItem(root, "gateid");
    cJSON *meter_id = cJSON_GetObjectItem(root, "meterid");
    // 如果gateid不匹配，继续循环
    if (strcmp(client_id->valuestring, CLIENT_ID) != 0)
    {
        return -1;
    }
    ULOG_DEBUG("match client id");
    // 如果meterid不匹配，继续循环
    if (strcmp(meter_id->valuestring, "K100001") != 0)
    {
        return -1;
    }
    ULOG_DEBUG("match meter id");
    // 如果functionid不匹配，继续循环
    if (strcmp(func_id->valuestring, "Control_DLQ_Switch") != 0)
    {
        return -1;
    }
    ULOG_DEBUG("match function id");
    // 获取json中的value
    cJSON *value = cJSON_GetObjectItem(root, "value");
    // 根据value的值控制断路器
    if (breaker_sensor_control(value->valuestring[0] == '1' ? BREAKER_CLOSE : BREAKER_OPEN) != 0)
    {
        ULOG_ERROR("control breaker failed");
        // cmd_failed = 1;
    }
    else
    {
        ULOG_INFO("control breaker success");
        // cmd_failed = 0;
    }
    // 释放json内存
    cJSON_Delete(root);
    return 0;
}

#ifdef BREAKER_SUPPORT
static void breaker_control(void)
{
    // 定义命令失败标志和接收数据长度
    int cmd_failed = 0;
    int recv_num = 0;
    char recv_data[100] = {0};

    char *topic = NULL;
    char *msg = NULL;
    int ret = 0;

    char topic_buf[64];
    sprintf(topic_buf, "/%s/breaker", client_id_g);
    ret = lte_mqtt_subscribe(MQTT_CONFIG_CHANNEL, 1, topic_buf, 0);
    // breaker_sensor_control(BREAKER_OPEN);
    while (1)
    {
    }
}
#endif

int date_send_init(void)
{

    int ret;
    // 初始化 RS485 配置结构体
    struct RS485Config rs485_cfg;

    // 设置 RS485 参数
    rs485_cfg.baud_rate = 9600; // 波特率
    rs485_cfg.data_bits = 8;    // 数据位
    rs485_cfg.stop_bits = 1;    // 停止位
    rs485_cfg.parity = 0;       // 校验位 (0: none, 1: odd, 2: even)

    // 调用配置函数
    int result = rs485_port_config(&rs485_cfg);
    ULOG_INFO("Successfully rs485 Init:\n");
    if (result < 0)
    {
        printf("Failed to configure RS485 port. Error code: %d\n", result);
        // return -1;
    }
    UtaskType send = {
        .func_entry = date_send_server,
        .func_param = NULL,
        .stack_size = 2048,
        .prio = 8,
        .name = "date_send"};
    int date_send_id = UserTaskCreate(send);
    if (date_send_id < 0)
    {
        ULOG_ERROR("Failed to create DATE_send task: %d", date_send_id);
        return -1;
    }
    ret = UserTaskStartup(date_send_id);
    if (ret < 0)
    {
        ULOG_ERROR("Failed to start DATE_send task: %d", ret);
        return -1;
    }

    UtaskType control = {
        .func_entry = breaker_control,
        .func_param = NULL,
        .stack_size = 2048,
        .prio = 7,
        .name = "breaker_control"};
    int breaker_control_id = UserTaskCreate(control);
    if (breaker_control_id < 0)
    {
        ULOG_ERROR("Failed to create DATE_send task: %d", breaker_control_id);
        return -1;
    }
    ret = UserTaskStartup(breaker_control_id);
    if (ret < 0)
    {
        ULOG_ERROR("Failed to start DATE_send task: %d", ret);
        return -1;
    }
    UserTaskDelay(500);
    ULOG_INFO("DATE_send initialized successfully");
    return 0;
}