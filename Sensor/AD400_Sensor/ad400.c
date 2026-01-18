#include "ad400.h"
#include <string.h>
#include "../../modbus/nanomodbus.h"
#include "../../JSON_Tool/jsontool.h"
#include <ulog.h>

nmbs_t nmbs_client;
// int sensor_read_ad400(s_AD400_Sensor* ret) {
//     static uint8_t recv_buf[256] = {0};
//     if(!ret) return 0;
    
//     memset(recv_buf,0,256);
//     if(modbus_rtu_read_holding(AD400_SENSOR_ADDR, 0x61, 0x1a, recv_buf) != 0) {
//         ULOG_WARNING("read ad400 failed\n");
//         return 0;
//     }

//     ret->Ua = (float)((int16_t)(recv_buf[3] << 8) | recv_buf[4]) * 0.1;
//     ret->Ub = (float)((int16_t)(recv_buf[5] << 8) | recv_buf[6]) * 0.1;
//     ret->Uc = (float)((int16_t)(recv_buf[7] << 8) | recv_buf[8]) * 0.1;
//     ret->Ia = (float)((int16_t)(recv_buf[9] << 8) | recv_buf[10]) * 0.01;
//     ret->Ib = (float)((int16_t)(recv_buf[11] << 8) | recv_buf[12]) * 0.01;
//     ret->Ic = (float)((int16_t)(recv_buf[13] << 8) | recv_buf[14]) * 0.01;
//     ret->Pa = (float)((int16_t)(recv_buf[15] << 8) | recv_buf[16]) * 0.001;
//     ret->Pb = (float)((int16_t)(recv_buf[17] << 8) | recv_buf[18]) * 0.001;
//     ret->Pc = (float)((int16_t)(recv_buf[19] << 8) | recv_buf[20]) * 0.001;
//     ret->P = (float)((int16_t)(recv_buf[21] << 8) | recv_buf[22]) * 0.001;
//     ret->Qa = (float)((int16_t)(recv_buf[23] << 8) | recv_buf[24]) * 0.001;
//     ret->Qb = (float)((int16_t)(recv_buf[25] << 8) | recv_buf[26]) * 0.001;
//     ret->Qc = (float)((int16_t)(recv_buf[27] << 8) | recv_buf[28]) * 0.001;
//     ret->Q = (float)((int16_t)(recv_buf[29] << 8) | recv_buf[30]) * 0.001;
//     ret->Sa = (float)((int16_t)(recv_buf[31] << 8) | recv_buf[32]) * 0.001;
//     ret->Sb = (float)((int16_t)(recv_buf[33] << 8) | recv_buf[34]) * 0.001;
//     ret->Sc = (float)((int16_t)(recv_buf[35] << 8) | recv_buf[36]) * 0.001;
//     ret->S = (float)((int16_t)(recv_buf[37] << 8) | recv_buf[38]) * 0.001;
//     ret->Pfa = (float)((int16_t)(recv_buf[39] << 8) | recv_buf[40]) * 0.001;
//     ret->Pfb = (float)((int16_t)(recv_buf[41] << 8) | recv_buf[42]) * 0.001;
//     ret->Pfc = (float)((int16_t)(recv_buf[43] << 8) | recv_buf[44]) * 0.001;
//     ret->Pf = (float)((int16_t)(recv_buf[45] << 8) | recv_buf[46]) * 0.001;
//     ret->freq = (float)((int16_t)(recv_buf[47] << 8) | recv_buf[48]) * 0.01;
//     ret->Uab = (float)((int16_t)(recv_buf[49] << 8) | recv_buf[50]) * 0.1;
//     ret->Ubc = (float)((int16_t)(recv_buf[51] << 8) | recv_buf[52]) * 0.1;
//     ret->Uca = (float)((int16_t)(recv_buf[53] << 8) | recv_buf[54]) * 0.1;

//     memset(recv_buf,0,256);
//     if(modbus_rtu_read_holding(AD400_SENSOR_ADDR,0xa,0x2,recv_buf) != 0) {
//         ULOG_WARNING("read ad400 failed\n");
//         return 0;
//     }

//     ret->epi = (float)((int32_t)(recv_buf[3] << 24) | (int32_t)(recv_buf[4] << 16) | (int32_t)(recv_buf[5]<<8) | recv_buf[6]) * 0.01;

//     memset(recv_buf,0,256);
//     if(modbus_rtu_read_holding(AD400_SENSOR_ADDR,0x32,0x2,recv_buf) != 0) {
//         ULOG_WARNING("read ad400 failed\n");
//         return 0;
//     }

//     ret->eqc = (float)((int32_t)(recv_buf[3] << 24) | (int32_t)(recv_buf[4] << 16) | (int32_t)(recv_buf[5]<<8) | recv_buf[6]) * 0.01;

//     return 1;
// }

cJSON* ad400_sensor_get_json_data(void) {
    s_AD400_Sensor ad400_data;
    static uint16_t recv_buf[256] = {0};
    memset(recv_buf,0,256);
    // 创建传感器节点
    cJSON* ad400_node = cJSON_CreateObject();
    cJSON_AddStringToObject(ad400_node, "id", AD400_ID);
    cJSON_AddStringToObject(ad400_node, "name", AD400_NAME);
    // 获取原始数据
    memset(recv_buf,0,256);
    nmbs_set_destination_rtu_address(&nmbs_client, AD400_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0x61, 0x1a, recv_buf) != 0) {
        ULOG_WARNING("read ad400 failed\n");
        cJSON_AddStringToObject(ad400_node, "status", "0");
        return ad400_node;
    }
    cJSON_AddStringToObject(ad400_node, "status", "1");
    // 获取原始数据
    ad400_data.Ua = (float)((int16_t)(recv_buf[0] ) ) * 0.1;
    ad400_data.Ub = (float)((int16_t)(recv_buf[1] ) ) * 0.1;
    ad400_data.Uc = (float)((int16_t)(recv_buf[2] ) ) * 0.1;
    ad400_data.Ia = (float)((int16_t)(recv_buf[3] ) ) * 0.01;
    ad400_data.Ib = (float)((int16_t)(recv_buf[4] ) ) * 0.01;
    ad400_data.Ic = (float)((int16_t)(recv_buf[5] ) ) * 0.01;
    ad400_data.Pa = (float)((int16_t)(recv_buf[6] ) ) * 0.001;
    ad400_data.Pb = (float)((int16_t)(recv_buf[7] ) ) * 0.001;
    ad400_data.Pc = (float)((int16_t)(recv_buf[8] ) ) * 0.001;
    ad400_data.P = (float)((int16_t)(recv_buf[9] ) ) * 0.001;
    ad400_data.Qa = (float)((int16_t)(recv_buf[10] ) ) * 0.001;
    ad400_data.Qb = (float)((int16_t)(recv_buf[11] ) ) * 0.001;
    ad400_data.Qc = (float)((int16_t)(recv_buf[12] ) ) * 0.001;
    ad400_data.Q = (float)((int16_t)(recv_buf[13] ) ) * 0.001;
    ad400_data.Sa = (float)((int16_t)(recv_buf[14] ) ) * 0.001;
    ad400_data.Sb = (float)((int16_t)(recv_buf[15] ) ) * 0.001;
    ad400_data.Sc = (float)((int16_t)(recv_buf[16] ) ) * 0.001;
    ad400_data.S = (float)((int16_t)(recv_buf[17] ) ) * 0.001;
    ad400_data.Pfa = (float)((int16_t)(recv_buf[18] ) ) * 0.001;
    ad400_data.Pfb = (float)((int16_t)(recv_buf[19] ) ) * 0.001;
    ad400_data.Pfc = (float)((int16_t)(recv_buf[20] ) ) * 0.001;
    ad400_data.Pf = (float)((int16_t)(recv_buf[21] ) ) * 0.001;
    ad400_data.freq = (float)((int16_t)(recv_buf[22] ) ) * 0.01;
    ad400_data.Uab = (float)((int16_t)(recv_buf[23] ) ) * 0.1;
    ad400_data.Ubc = (float)((int16_t)(recv_buf[24] ) ) * 0.1;
    ad400_data.Uca = (float)((int16_t)(recv_buf[25] ) ) * 0.1;
    // 获取原始数据
    memset(recv_buf,0,256);
    if(nmbs_read_holding_registers(&nmbs_client,0xa,0x2,recv_buf) != 0) {
        ULOG_WARNING("read ad400 failed\n");
        return ad400_node;
    }
    // 获取原始数据
    ad400_data.epi = (float)((int32_t)(recv_buf[0] << 16) | (int32_t)(recv_buf[1]) ) * 0.01;
    // 获取原始数据
    memset(recv_buf,0,256);
    if(nmbs_read_holding_registers(&nmbs_client,0x32,0x2,recv_buf) != 0) {
        ULOG_WARNING("read ad400 failed\n");
        return ad400_node;
    }
    // 获取原始数据
    ad400_data.eqc = (float)((int32_t)(recv_buf[0] << 16) | (int32_t)(recv_buf[1]) ) * 0.01;
    // 添加传感器数据
    cJSON* values = cJSON_AddObjectToObject(ad400_node, "values");
    json_add_float2str(values, "Fr", ad400_data.freq);
    json_add_float2str(values, "Ua", ad400_data.Ua);
    json_add_float2str(values, "Ub", ad400_data.Ub);
    json_add_float2str(values, "Uc", ad400_data.Uc);
    json_add_float2str(values, "Uab", ad400_data.Uab);
    json_add_float2str(values, "Ubc", ad400_data.Ubc);
    json_add_float2str(values, "Uca", ad400_data.Uca);
    json_add_float2str(values, "Ia", ad400_data.Ia);
    json_add_float2str(values, "Ib", ad400_data.Ib);
    json_add_float2str(values, "Ic", ad400_data.Ic);
    json_add_float2str(values, "Pa", ad400_data.Pa);
    json_add_float2str(values, "Pb", ad400_data.Pb);
    json_add_float2str(values, "Pc", ad400_data.Pc);
    json_add_float2str(values, "P", ad400_data.P);
    json_add_float2str(values, "Qa", ad400_data.Qa);
    json_add_float2str(values, "Qb", ad400_data.Qb);
    json_add_float2str(values, "Qc", ad400_data.Qc);
    json_add_float2str(values, "Q", ad400_data.Q);
    json_add_float2str(values, "Sa", ad400_data.Sa);
    json_add_float2str(values, "Sb", ad400_data.Sb);
    json_add_float2str(values, "Sc", ad400_data.Sc);
    json_add_float2str(values, "S", ad400_data.S);
    json_add_float2str(values, "Pfa", ad400_data.Pfa);
    json_add_float2str(values, "Pfb", ad400_data.Pfb);
    json_add_float2str(values, "Pfc", ad400_data.Pfc);
    json_add_float2str(values, "Pf", ad400_data.Pf);
    json_add_int2str(values, "EPI", ad400_data.epi);
    json_add_int2str(values, "EPC", ad400_data.eqc);

    return ad400_node;
}

