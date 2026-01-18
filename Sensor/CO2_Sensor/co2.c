#include "co2.h"
#include "../../modbus/nanomodbus.h"
#include "../../JSON_Tool/jsontool.h"
#include <ulog.h>

nmbs_t nmbs_client;
// uint8_t co2_sensor_read(uint16_t* ret) {
//     uint8_t recv_buf[32] = {0};
//     if(modbus_rtu_read_holding(COO_SENSOR_ADDR, 5, 1, recv_buf) != 0) {
//         ULOG_WARNING("read co2 failed\n");
//         return 0;
//     }

//     *ret = (uint16_t)(recv_buf[3] << 8) | recv_buf[4];
//     return 1;
// }

cJSON* co2_get_json_data(void) {
    uint16_t co2_data;
    uint16_t recv_buf[32] = {0};
    // 创建传感器节点
    cJSON* co2_node = cJSON_CreateObject();
    cJSON_AddStringToObject(co2_node, "id", COO_ID);
    cJSON_AddStringToObject(co2_node, "name", COO_NAME);
    // 获取原始数据
        nmbs_set_destination_rtu_address(&nmbs_client, COO_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 5, 1, recv_buf) != 0) {
        ULOG_WARNING("read co2 failed\n");
        cJSON_AddStringToObject(co2_node, "status", "0");
        return co2_node;
    }
    cJSON_AddStringToObject(co2_node, "status", "1");
    // 数据转换
    co2_data = recv_buf[0];
    ULOG_DEBUG("human data: %d", co2_data);
    // 添加传感器数据
    cJSON* values = cJSON_AddObjectToObject(co2_node, "values");
    json_add_int2str(values, "CO2", co2_data);

    return co2_node;
}
