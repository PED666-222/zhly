#include "temphumi.h"
#include "../../modbus/nanomodbus.h"
#include "../../JSON_Tool/jsontool.h"
#include <ulog.h>
#include "../Breaker_Sensor/breaker.h"

nmbs_t nmbs_client;
// uint8_t temp_humi_sensor_read(s_TempHumi_Sensor* ret) {
//     uint8_t recv_buf[32] = {0};
//     if(!ret) return -1;

// #ifdef NEW_SENSOR
//     if(modbus_rtu_read_holding(TEMP_HUMI_SENSOR_ADDR, 0x0203, 4, recv_buf) != 0) {
//         ULOG_WARNING("read temp humiture failed\n");
//         return 0;
//     }
//     ret->temp = retrive_float(&recv_buf[3], FLOAT_BADC);
//     ret->humi = retrive_float(&recv_buf[7], FLOAT_BADC);
// #endif

// #ifdef OLD_SENSOR
//     if(modbus_rtu_read_holding(TEMP_HUMI_SENSOR_ADDR, 0, 2, recv_buf) != 0) {
//         ULOG_WARNING("read temp humiture failed\n");
//         return 0;
//     }
//     ret->temp = (float)((int16_t)(recv_buf[5] << 8) | recv_buf[6]) / 10;
//     ret->humi = (float)((int16_t)(recv_buf[3] << 8) | recv_buf[4]) / 10; 
// #endif

//     ULOG_DEBUG("temp:%f, humi:%f", ret->temp, ret->humi);

//     return 1;
// }
float retrive_float(const uint16_t* buf, enum modbus_float_type type) {
    float result;
    uint16_t u16_tmp;
    uint32_t u32_tmp;
    uint8_t temp[4];

    switch(type) {
        case H_INT_FLOAT_BIGEND: {
            // 从buf[0]提取高低字节
            temp[0] = buf[0] & 0xFF; // 高字节
            temp[1] = (buf[0] >> 8) & 0xFF;        // 低字节
            temp[2] = 0;
            temp[3] = 0;

            memcpy(&u16_tmp, temp, sizeof(uint16_t));
            result = (float)u16_tmp;
            return result/10;
        }
        case INT_FLOAT_ABCD: {
            // 从buf[0]和buf[1]提取字节
            temp[0] = buf[1] & 0xFF; // buf[1]的高字节
            temp[1] = (buf[1] >> 8) & 0xFF;        // buf[1]的低字节
            temp[2] = buf[0] & 0xFF; // buf[0]的高字节
            temp[3] = (buf[0] >> 8) & 0xFF;        // buf[0]的低字节

            memcpy(&u32_tmp, temp, sizeof(uint32_t));
            result = (float)u32_tmp;
            return result/100;
        }
        case H_FLOAT_BIGEND: {
            // 从buf[0]提取高低字节
            temp[0] = (buf[0] >> 8) & 0xFF; // 高字节
            temp[1] = buf[0] & 0xFF;        // 低字节
            temp[2] = 0;
            temp[3] = 0;
            break;
        }
        case FLOAT_BADC: {
            // 从buf[0]和buf[1]提取字节
            temp[0] = buf[0] & 0xFF;        // 第一个寄存器的低字节
            temp[1] = (buf[0] >> 8) & 0xFF; // 第一个寄存器的高字节
            temp[2] = buf[1] & 0xFF;        // 第二个寄存器的低字节
            temp[3] = (buf[1] >> 8) & 0xFF; // 第二个寄存器的高字节
            break;
        }
        case FLOAT_ABCD: {
            // 从buf[0]和buf[1]提取字节
            temp[0] = (buf[0] >> 8) & 0xFF; // buf[0]的高字节
            temp[1] = buf[0] & 0xFF;        // buf[0]的低字节
            temp[2] = (buf[1] >> 8) & 0xFF; // buf[1]的高字节
            temp[3] = buf[1] & 0xFF;        // buf[1]的低字节
            break;
        }
        default: {
            ULOG_ERROR("unknown sensor type");
            return -1;
        }
    }

    memcpy(&result, temp, sizeof(float));
    return result;
}

cJSON* temp_humi_sensor_get_json_data(void) {
    s_TempHumi_Sensor temp_humi_data;
    uint16_t recv_buf[32] = {0};
    // 创建传感器节点
    cJSON* temp_humi_node = cJSON_CreateObject();
    cJSON_AddStringToObject(temp_humi_node, "id", TEMP_HUMI_ID);
    cJSON_AddStringToObject(temp_humi_node, "name", TEMP_HUMI_NAME);
        nmbs_set_destination_rtu_address(&nmbs_client, TEMP_HUMI_SENSOR_ADDR);
    // 获取原始数据
#ifdef NEW_SENSOR
    if(nmbs_read_holding_registers(&nmbs_client, 0x0203, 4, recv_buf) != 0) {
        ULOG_WARNING("read temp humiture failed\n");
        cJSON_AddStringToObject(temp_humi_node, "status", "0");
        return temp_humi_node;
    }
    cJSON_AddStringToObject(temp_humi_node, "status", "1");
    // 数据转换
    temp_humi_data.temp = retrive_float(&recv_buf[0], FLOAT_BADC);
    temp_humi_data.humi = retrive_float(&recv_buf[2], FLOAT_BADC);
    ULOG_DEBUG("temp:%f, humi:%f", temp_humi_data.temp, temp_humi_data.humi);
#endif

#ifdef OLD_SENSOR
    if(nmbs_read_holding_registers(&nmbs_client, 0, 2, recv_buf) != 0) {
        ULOG_WARNING("read temp humiture failed\n");
        cJSON_AddStringToObject(temp_humi_node, "status", "0");
        return temp_humi_node;
    }
    cJSON_AddStringToObject(temp_humi_node, "status", "1");
    // 数据转换
    temp_humi_data.temp = (float)(int16_t)(recv_buf[1]) / 10;
    temp_humi_data.humi = (float)(int16_t)(recv_buf[0]) / 10; 
    ULOG_DEBUG("temp:%f, humi:%f", temp_humi_data.temp, temp_humi_data.humi);
#endif
    // 添加传感器数据
    cJSON* values = cJSON_AddObjectToObject(temp_humi_node, "values");
    json_add_float2str(values, "Temp", temp_humi_data.temp);
    json_add_float2str(values, "Humi", temp_humi_data.humi);

    return temp_humi_node;
}
