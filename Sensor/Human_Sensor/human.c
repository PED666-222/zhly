#include "human.h"
#include "../../modbus/nanomodbus.h"
#include "../../JSON_Tool/jsontool.h"
#include <ulog.h>

nmbs_t nmbs_client;
// uint8_t human_sensor_read(s_Human_Sensor* ret) {
//     uint8_t recv_buf[32] = {0};
//     if(!ret) return 0;
    
//     if(modbus_rtu_read_holding(HUMAN_SENSOR_ADDR, 0x000b, 3, recv_buf) != 0) {
//         ULOG_WARNING("read human state failed\n");
//         return 0;
//     }

//     ret->is_exist = recv_buf[4] & 0x01? HUMAN_EXIST : HUMAN_NONE;
//     ret->is_active = recv_buf[6] & 0x02? HUMAN_ACTIVE : (recv_buf[6] & 0x01 ? HUMAN_EXIST : HUMAN_NONE);
//     ret->motions = (uint16_t)(((uint16_t)recv_buf[7] << 8) | (recv_buf[8] & 0xff));

//     ULOG_DEBUG("human state: %d, %d, %d", ret->is_exist, ret->is_active, ret->motions);
//     return 1;
// }

cJSON* human_sensor_json(s_Human_Sensor human_value, uint8_t status) {
    // 创建人体感应节点
    cJSON* human_node = cJSON_CreateObject();
    cJSON_AddStringToObject(human_node, "id", HUMAN_ID);
    cJSON_AddStringToObject(human_node, "status", status == 1 ? "1": "0");
    cJSON_AddStringToObject(human_node, "name", HUMAN_NAME);
    // 添加人体感应数据
    cJSON* values = cJSON_AddObjectToObject(human_node, "values");
    json_add_int2str(values, "BodySen", human_value.is_exist);
    json_add_int2str(values, "BodyDetS", human_value.is_active); 
    json_add_int2str(values, "BodyMot", human_value.motions);

    return human_node;
}

cJSON* human_sensor_get_json_data(void) {
    s_Human_Sensor human_data;
    uint16_t recv_buf[32] = {0};
    // 创建传感器节点
    cJSON* human_node = cJSON_CreateObject();
    cJSON_AddStringToObject(human_node, "id", HUMAN_ID);
    cJSON_AddStringToObject(human_node, "name", HUMAN_NAME);
    // 获取原始数据
        nmbs_set_destination_rtu_address(&nmbs_client, HUMAN_SENSOR_ADDR);    
    if(nmbs_read_holding_registers(&nmbs_client, 0x000b, 3, recv_buf) != 0) {
        ULOG_WARNING("read human state failed\n");
        cJSON_AddStringToObject(human_node, "status", "0");
        return human_node;
    }
    cJSON_AddStringToObject(human_node, "status", "1");
    // 数据转换
    human_data.is_exist = recv_buf[0] & 0x01? HUMAN_EXIST : HUMAN_NONE;
    human_data.is_active = recv_buf[1] & 0x02? HUMAN_ACTIVE : (recv_buf[1] & 0x01 ? HUMAN_EXIST : HUMAN_NONE);
    human_data.motions = recv_buf[2] ;
    ULOG_DEBUG("human state: %d, %d, %d", human_data.is_exist, human_data.is_active, human_data.motions);
    // 添加传感器数据
    cJSON* values = cJSON_AddObjectToObject(human_node, "values");
    json_add_int2str(values, "BodySen", human_data.is_exist);
    json_add_int2str(values, "BodyDetS", human_data.is_active); 
    json_add_int2str(values, "BodyMot", human_data.motions);

    return human_node;
}
