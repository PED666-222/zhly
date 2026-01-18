#include "noise.h"
#include "../../modbus/nanomodbus.h"
#include "../../JSON_Tool/jsontool.h"
#include <ulog.h>

nmbs_t nmbs_client;
// uint8_t noise_sensor_read(uint16_t* ret) {
//     uint8_t recv_buf[32] = {0};

//     if(modbus_rtu_read_holding(NOISE_SENSOR_ADDR, 0x0201, 1, recv_buf) != 0) {
//         ULOG_WARNING("read noise failed\n");
//         return 0;
//     }

//     *ret = (((uint16_t)recv_buf[3] << 8) | recv_buf[4]);
//     ULOG_DEBUG("noise %dDB", ret);
//     return 1;
// }

cJSON* noise_sensor_get_json_data(void) {
    uint16_t noise_data;
     uint16_t recv_buf[32] = {0};
    // 创建传感器节点
    cJSON* noise_node = cJSON_CreateObject();
    cJSON_AddStringToObject(noise_node, "id", NOISE_ID);
    cJSON_AddStringToObject(noise_node, "name", NOISE_NAME);
    // 获取原始数据
        nmbs_set_destination_rtu_address(&nmbs_client, NOISE_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0x0201, 1, recv_buf) != 0) {
        ULOG_WARNING("read noise failed\n");
        cJSON_AddStringToObject(noise_node, "status", "0");
        return noise_node;
    }
    cJSON_AddStringToObject(noise_node, "status", "1");
    // 数据转换
    noise_data = recv_buf[0] ;
    ULOG_DEBUG("noise %dDB", noise_data);
    // 添加传感器数据
    cJSON* noise_value = cJSON_AddObjectToObject(noise_node, "values");
    json_add_int2str(noise_value, "Noise", noise_data);

    return noise_node;
}
