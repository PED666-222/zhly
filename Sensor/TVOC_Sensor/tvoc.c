#include "tvoc.h"
#include "../../modbus/nanomodbus.h"
#include "../../JSON_Tool/jsontool.h"
#include <ulog.h>

nmbs_t nmbs_client;
// uint8_t tvoc_sensor_read(uint16_t* ret) {
//     uint8_t recv_buf[32] = {0};

//     if(modbus_rtu_read_holding(TVOC_SENSOR_ADDR, 0x000e, 1, recv_buf) != 0) {
//         ULOG_WARNING("read tvoc failed\n");
//         return 0;
//     }

//     *ret = (((uint16_t)recv_buf[3] << 8) | recv_buf[4]);
//     ULOG_DEBUG("TVOC %d", ret);
//     return 1;
// }

cJSON* tvoc_sensor_json(uint16_t tvoc_value, uint8_t status) {
    cJSON* tvoc_node = cJSON_CreateObject();

    cJSON_AddStringToObject(tvoc_node, "id", TVOC_ID);
    cJSON_AddStringToObject(tvoc_node, "status", status == 1 ? "1": "0");
    cJSON_AddStringToObject(tvoc_node, "name", TVOC_NAME);

    cJSON* values = cJSON_AddObjectToObject(tvoc_node, "values");
    json_add_int2str(values, "TVOC", tvoc_value);

    return tvoc_node;
}

cJSON* tvoc_sensor_get_json_data(void) {
    uint16_t tvoc_data;
    uint16_t recv_buf[32] = {0};
    // 创建传感器节点
    cJSON* tvoc_node = cJSON_CreateObject();
    cJSON_AddStringToObject(tvoc_node, "id", TVOC_ID);
    cJSON_AddStringToObject(tvoc_node, "name", TVOC_NAME);
    // 获取原始数据
     nmbs_set_destination_rtu_address(&nmbs_client, TVOC_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0x000e, 1, recv_buf) != 0) {
        ULOG_WARNING("read tvoc failed\n");
        cJSON_AddStringToObject(tvoc_node, "status", "0");
        return tvoc_node;
    }
    cJSON_AddStringToObject(tvoc_node, "status", "1");
    // 数据转换
    tvoc_data = recv_buf[0] ;
    ULOG_DEBUG("TVOC %d", tvoc_data);
    // 添加传感器数据
    cJSON* tvoc_value = cJSON_AddObjectToObject(tvoc_node, "values");
    json_add_int2str(tvoc_value, "TVOC", tvoc_data);

    return tvoc_node;
}
