#include "leak.h"
#include "../../modbus/nanomodbus.h"
#include "../../JSON_Tool/jsontool.h"
#include <ulog.h>

nmbs_t nmbs_client;
extern  char rs485_flag;
uint8_t leak_sensor_read(void) {
     uint8_t recv_buf[32] = {0};
    // if(!ret) return 0;
    ULOG_DEBUG("llllllllllllllllllllllllllllllllll");
    if(rs485_flag==1)
    {
    nmbs_set_destination_rtu_address(&nmbs_client, LEAK_SENSOR_ADDR);
        ULOG_DEBUG("???????????????????????????????");
     uint16_t registers[1]={0};
    nmbs_read_holding_registers(&nmbs_client, 0x0000, 3, registers);

    }

    // if (err != NMBS_ERROR_NONE) {
    //     fprintf(stderr, "Error reading holding registers: %s\n", nmbs_strerror(err));
    // } else {
    //     printf("Read holding register value: %d\n", registers[0]);
    // }
    
    // // 打印接收到的数据
    // ULOG_INFO("Successfully read holding register:\n");
    // ULOG_INFO("  Register address: 0x0000\n");
    // ULOG_INFO("  Value: %d (0x%04X)\n", registers[0], registers[0]);

    // if(modbus_rtu_read_holding(HUMAN_SENSOR_ADDR, 0x000b, 3, recv_buf) != 0) {
    //     ULOG_WARNING("read human state failed\n");
    //     return 0;
    // }

    // ret->is_exist = recv_buf[4] & 0x01? HUMAN_EXIST : HUMAN_NONE;
    // ret->is_active = recv_buf[6] & 0x02? HUMAN_ACTIVE : (recv_buf[6] & 0x01 ? HUMAN_EXIST : HUMAN_NONE);
    // ret->motions = (uint16_t)(((uint16_t)recv_buf[7] << 8) | (recv_buf[8] & 0xff));

    // ULOG_DEBUG("human state: %d, %d, %d", ret->is_exist, ret->is_active, ret->motions);
     return 1;
}

// cJSON* human_sensor_json(s_Human_Sensor human_value, uint8_t status) {
//     // 创建人体感应节点
//     cJSON* human_node = cJSON_CreateObject();
//     cJSON_AddStringToObject(human_node, "id", HUMAN_ID);
//     cJSON_AddStringToObject(human_node, "status", status == 1 ? "1": "0");
//     cJSON_AddStringToObject(human_node, "name", HUMAN_NAME);
//     // 添加人体感应数据
//     cJSON* values = cJSON_AddObjectToObject(human_node, "values");
//     json_add_int2str(values, "BodySen", human_value.is_exist);
//     json_add_int2str(values, "BodyDetS", human_value.is_active); 
//     json_add_int2str(values, "BodyMot", human_value.motions);

//     return human_node;
// }

cJSON* leak_sensor_get_json_data(void) {
    uint8_t leak_data;
    uint16_t recv_buf[32] = {0};
    // 创建传感器节点
    cJSON* leak_node = cJSON_CreateObject();
    cJSON_AddStringToObject(leak_node, "id", LEAK_ID);
    cJSON_AddStringToObject(leak_node, "name", LEAK_NAME);
    // 获取原始数据
    nmbs_set_destination_rtu_address(&nmbs_client, LEAK_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0x0000, 1, recv_buf) != 0) {
        ULOG_WARNING("read leak state failed\n");
        cJSON_AddStringToObject(leak_node, "status", "0");
        return leak_node;
    }
    cJSON_AddStringToObject(leak_node, "status", "1");
    // 数据转换
    leak_data = recv_buf[0];
    ULOG_DEBUG("leak state: %d", leak_data);
   // 添加传感器数据
    cJSON* values = cJSON_AddObjectToObject(leak_node, "values");
    json_add_int2str(values, "Leak", leak_data);

    return leak_node;
}
