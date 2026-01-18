#include "breaker.h"
#include <transform.h>
#include "../../modbus/nanomodbus.h"
#include "../../JSON_Tool/jsontool.h"
#include <ulog.h>
#include "../../Sensor/TempHumi_Sensor/temphumi.h"

nmbs_t nmbs_client;
#define SWAP_HWORD(x) ((((x) & 0xff) << 8) | (((x) & 0xff00) >> 8))


#ifdef BREAKER_ASCB1
int breaker_sensor_read(s_Breaker_Sensor* ret) {
    static uint16_t recv_buf[256] = {0};
    if(!ret) return 0;

    memset(recv_buf, 0 ,256);
    nmbs_set_destination_rtu_address(&nmbs_client, BREAKER_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0, 106, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        return 0;
    }

    uint16_t* regs = &recv_buf[0];

    // ensure data aligned access
    uint16_t u16_tmp;
    memcpy(&u16_tmp, &regs[0x18], sizeof(uint16_t));
    ret->status = SWAP_HWORD(u16_tmp) & 0x1 ? BREAKER_CLOSE : BREAKER_OPEN;
    ret->temp1 = retrive_float(&regs[0x1c], FLOAT_ABCD);
    ret->temp2 = retrive_float(&regs[0x1e], FLOAT_ABCD);
    ret->temp3 = retrive_float(&regs[0x20], FLOAT_ABCD);
    ret->freq = retrive_float(&regs[0x2e], FLOAT_ABCD);
    ret->Ua = retrive_float(&regs[0x32], FLOAT_ABCD);
    ret->Ub = retrive_float(&regs[0x34], FLOAT_ABCD);
    ret->Uc = retrive_float(&regs[0x36], FLOAT_ABCD);
    ret->Uab = retrive_float(&regs[0x3c], FLOAT_ABCD);
    ret->Ubc = retrive_float(&regs[0x3e], FLOAT_ABCD);
    ret->Uca = retrive_float(&regs[0x40], FLOAT_ABCD);
    ret->Ia = retrive_float(&regs[0x52], FLOAT_ABCD);
    ret->Ib = retrive_float(&regs[0x54], FLOAT_ABCD);
    ret->Ic = retrive_float(&regs[0x56], FLOAT_ABCD);
    ret->Pa = retrive_float(&regs[0x62], FLOAT_ABCD);
    ret->Pb = retrive_float(&regs[0x64], FLOAT_ABCD);
    ret->Pc = retrive_float(&regs[0x66], FLOAT_ABCD);
    ret->P = retrive_float(&regs[0x68], FLOAT_ABCD);

    memset(recv_buf, 0 ,256);
    if(nmbs_read_holding_registers(&nmbs_client, 0x6a, 34, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        return 0;
    }

    regs = &recv_buf[0];
    ret->Qa = retrive_float(&regs[0], FLOAT_ABCD);
    ret->Qb = retrive_float(&regs[2], FLOAT_ABCD);
    ret->Qc = retrive_float(&regs[4], FLOAT_ABCD);
    ret->Q = retrive_float(&regs[6], FLOAT_ABCD);
    ret->Sa = retrive_float(&regs[8], FLOAT_ABCD);
    ret->Sb = retrive_float(&regs[10], FLOAT_ABCD);
    ret->Sc = retrive_float(&regs[12], FLOAT_ABCD);
    ret->S = retrive_float(&regs[14], FLOAT_ABCD);
    ret->Pfa = retrive_float(&regs[16], FLOAT_ABCD);
    ret->Pfb = retrive_float(&regs[18], FLOAT_ABCD);
    ret->Pfc = retrive_float(&regs[20], FLOAT_ABCD);
    ret->Pf = retrive_float(&regs[22], FLOAT_ABCD);

    ULOG_DEBUG("status:%d, temp1:%f, temp2:%f, temp3:%f \
        freq:%f, Ua:%f, Ub:%f, Uc:%f, Uab:%f, Ubc:%f, Uca:%f, \
        Ia:%f, Ib:%f, Ic:%f,    \
        Pa:%f, Pb:%f, Pc:%f, P:%f,  \
        Qa:%f, Qb:%f, Qc:%f, Q:%f,  \
        Sa:%f, Sb:%f, Sc:%f, S:%f",
        ret->status, ret->temp1, ret->temp2, ret->temp3,
        ret->freq, ret->Ua, ret->Ub, ret->Uc, ret->Uab, ret->Ubc, ret->Uca, 
        ret->Ia, ret->Ib, ret->Ic, 
        ret->Pa, ret->Pb, ret->Pc, ret->P,
        ret->Qa, ret->Qb, ret->Qc, ret->Q,
        ret->Sa, ret->Sb, ret->Sc, ret->S
    );

    return 1;
}

int breaker_sensor_control(e_Breaker_Status update_status) {
    uint16_t recv_buf[32] = {0};
    uint16_t gate_ctrl_code;

    e_Breaker_Status cur_stat;
        nmbs_set_destination_rtu_address(&nmbs_client, BREAKER_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0x0018, 1, recv_buf) != 0) {
        ULOG_WARNING("read breaker gate initail status error!");
        return 0;
    }

    cur_stat = recv_buf[0] & 0x01? BREAKER_CLOSE: BREAKER_OPEN;
    ULOG_INFO("initial state: %s, update state %s", 
        cur_stat == BREAKER_CLOSE? "close": "open",
        update_status == BREAKER_CLOSE? "close": "open"
    );

    if(update_status == cur_stat) {
        return 1;
    }

    if(update_status == BREAKER_OPEN) {
        gate_ctrl_code = 0x0;
    } else if(update_status == BREAKER_CLOSE) {
        gate_ctrl_code = 0x1;
    }
    nmbs_write_single_register(&nmbs_client, 0x0019, gate_ctrl_code);

    UserTaskDelay(2000);
    if(nmbs_read_holding_registers(&nmbs_client, 0x0018, 1, recv_buf) != 0) {
        ULOG_WARNING("read breaker gate updated status error!");
        return 0;
    }

    cur_stat = recv_buf[0] & 0x01? BREAKER_CLOSE: BREAKER_OPEN;
    if(update_status != cur_stat) {
        ULOG_WARNING("breaker gate control failed!");
        return 0;
    }
    return 1;
}

cJSON* breaker_get_json_data(void) {

    s_Breaker_Sensor breaker;
    static uint16_t recv_buf[256] = {0};
    // 创建传感器节点
    cJSON* breaker_node = cJSON_CreateObject();
    cJSON_AddStringToObject(breaker_node, "id", "K100001");
    cJSON_AddStringToObject(breaker_node, "name", "K100001");

    memset(recv_buf, 0 ,256);
    nmbs_set_destination_rtu_address(&nmbs_client, BREAKER_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0, 106, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        cJSON_AddStringToObject(breaker_node, "status", "0");
        return breaker_node;
    }

    uint16_t* regs = &recv_buf[0];

    // ensure data aligned access
    uint16_t u16_tmp;
    memcpy(&u16_tmp, &regs[0x18], sizeof(uint16_t));
   breaker.status = SWAP_HWORD(u16_tmp) & 0x1 ? BREAKER_CLOSE : BREAKER_OPEN;
   breaker.temp1 = retrive_float(&regs[0x1c], FLOAT_ABCD);
   breaker.temp2 = retrive_float(&regs[0x1e], FLOAT_ABCD);
   breaker.temp3 = retrive_float(&regs[0x20], FLOAT_ABCD);
   breaker.freq = retrive_float(&regs[0x2e], FLOAT_ABCD);
   breaker.Ua = retrive_float(&regs[0x32], FLOAT_ABCD);
   breaker.Ub = retrive_float(&regs[0x34], FLOAT_ABCD);
   breaker.Uc = retrive_float(&regs[0x36], FLOAT_ABCD);
   breaker.Uab = retrive_float(&regs[0x3c], FLOAT_ABCD);
   breaker.Ubc = retrive_float(&regs[0x3e], FLOAT_ABCD);
   breaker.Uca = retrive_float(&regs[0x40], FLOAT_ABCD);
   breaker.Ia = retrive_float(&regs[0x52], FLOAT_ABCD);
   breaker.Ib = retrive_float(&regs[0x54], FLOAT_ABCD);
   breaker.Ic = retrive_float(&regs[0x56], FLOAT_ABCD);
   breaker.Pa = retrive_float(&regs[0x62], FLOAT_ABCD);
   breaker.Pb = retrive_float(&regs[0x64], FLOAT_ABCD);
   breaker.Pc = retrive_float(&regs[0x66], FLOAT_ABCD);
   breaker.P = retrive_float(&regs[0x68], FLOAT_ABCD);

    memset(recv_buf, 0 ,256);
    if(nmbs_read_holding_registers(&nmbs_client, 0x6a, 34, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        cJSON_AddStringToObject(breaker_node, "status", "0");
        return breaker_node;
    }

    regs = &recv_buf[0];
    breaker.Qa = retrive_float(&regs[0], FLOAT_ABCD);
    breaker.Qb = retrive_float(&regs[2], FLOAT_ABCD);
    breaker.Qc = retrive_float(&regs[4], FLOAT_ABCD);
    breaker.Q = retrive_float(&regs[6], FLOAT_ABCD);
    breaker.Sa = retrive_float(&regs[8], FLOAT_ABCD);
    breaker.Sb = retrive_float(&regs[10], FLOAT_ABCD);
    breaker.Sc = retrive_float(&regs[12], FLOAT_ABCD);
    breaker.S = retrive_float(&regs[14], FLOAT_ABCD);
    breaker.Pfa = retrive_float(&regs[16], FLOAT_ABCD);
    breaker.Pfb = retrive_float(&regs[18], FLOAT_ABCD);
    breaker.Pfc = retrive_float(&regs[20], FLOAT_ABCD);
    breaker.Pf = retrive_float(&regs[22], FLOAT_ABCD);
    // 获取原始数据
        ULOG_DEBUG("status:%d, temp1:%f, temp2:%f, temp3:%f \
        freq:%f, Ua:%f, Ub:%f, Uc:%f, Uab:%f, Ubc:%f, Uca:%f, \
        Ia:%f, Ib:%f, Ic:%f,    \
        Pa:%f, Pb:%f, Pc:%f, P:%f,  \
        Qa:%f, Qb:%f, Qc:%f, Q:%f,  \
        Sa:%f, Sb:%f, Sc:%f, S:%f",
        breaker.status, breaker.temp1, breaker.temp2, breaker.temp3,
        breaker.freq, breaker.Ua, breaker.Ub, breaker.Uc, breaker.Uab, breaker.Ubc, breaker.Uca, 
        breaker.Ia, breaker.Ib, breaker.Ic, 
        breaker.Pa, breaker.Pb, breaker.Pc, breaker.P,
        breaker.Qa, breaker.Qb, breaker.Qc, breaker.Q,
        breaker.Sa, breaker.Sb, breaker.Sc, breaker.S
    );
    cJSON_AddStringToObject(breaker_node, "status", "1");
    // 添加传感器数据
        cJSON* breaker_value = cJSON_AddObjectToObject(breaker_node, "values");
        // 添加断路器数据
        json_add_float2str(breaker_value, "Fr", breaker.freq);
        json_add_float2str(breaker_value, "TempA", breaker.temp1);
        json_add_float2str(breaker_value, "TempB", breaker.temp2);
        json_add_float2str(breaker_value, "TempC", breaker.temp3);
        json_add_float2str(breaker_value, "Ua", breaker.Ua);
        json_add_float2str(breaker_value, "Ub", breaker.Ub);
        json_add_float2str(breaker_value, "Uc", breaker.Uc);
        json_add_float2str(breaker_value, "Uab", breaker.Uab);
        json_add_float2str(breaker_value, "Ubc", breaker.Ubc);
        json_add_float2str(breaker_value, "Uca", breaker.Uca);
        json_add_float2str(breaker_value, "Ia", breaker.Ia);
        json_add_float2str(breaker_value, "Ib", breaker.Ib);
        json_add_float2str(breaker_value, "Ic", breaker.Ic);
        json_add_float2str(breaker_value, "Pa", breaker.Pa);
        json_add_float2str(breaker_value, "Pb", breaker.Pb);
        json_add_float2str(breaker_value, "Pc", breaker.Pc);
        json_add_float2str(breaker_value, "P", breaker.P);
        json_add_float2str(breaker_value, "Qa", breaker.Qa);
        json_add_float2str(breaker_value, "Qb", breaker.Qb);
        json_add_float2str(breaker_value, "Qc", breaker.Qc);
        json_add_float2str(breaker_value, "Q", breaker.Q);
        json_add_float2str(breaker_value, "Sa", breaker.Sa);
        json_add_float2str(breaker_value, "Sb", breaker.Sb);
        json_add_float2str(breaker_value, "Sc", breaker.Sc);
        json_add_float2str(breaker_value, "S", breaker.S);
        json_add_float2str(breaker_value, "Pfa", breaker.Pfa);
        json_add_float2str(breaker_value, "Pfb", breaker.Pfb);
        json_add_float2str(breaker_value, "Pfc", breaker.Pfc);
        json_add_float2str(breaker_value, "Pf", breaker.Pf);
        json_add_int2str(breaker_value, "SwitchOn", breaker.status);

    return breaker_node;
}
#endif

#ifdef BREAKER_ASCB2
int breaker_sensor_read(s_Breaker_Sensor* ret) {
    static uint16_t recv_buf[256] = {0};
    if(!ret) return 0;

    memset(recv_buf, 0 ,256);
        nmbs_set_destination_rtu_address(&nmbs_client, BREAKER_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0x300, 0x4b, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        return 0;
    }

    uint16_t* regs = &recv_buf[0];
    ret->temp1 = retrive_float(&regs[0x0d], H_INT_FLOAT_BIGEND);
    ret->temp2 = retrive_float(&regs[0x0f], H_INT_FLOAT_BIGEND);
    ret->temp3 = retrive_float(&regs[0x11], H_INT_FLOAT_BIGEND);
    ret->Ua = retrive_float(&regs[0x3], H_INT_FLOAT_BIGEND);
    ret->Ub = retrive_float(&regs[0x4], H_INT_FLOAT_BIGEND);
    ret->Uc = retrive_float(&regs[0x5], H_INT_FLOAT_BIGEND);
    ret->Ia = retrive_float(&regs[0x6], INT_FLOAT_ABCD);
    ret->Ib = retrive_float(&regs[0x8], INT_FLOAT_ABCD);
    ret->Ic = retrive_float(&regs[0xa], INT_FLOAT_ABCD);
    ret->freq = retrive_float(&regs[0x17], H_INT_FLOAT_BIGEND) / 10;
    ret->P = retrive_float(&regs[0x18], INT_FLOAT_ABCD);
    ret->Pa = retrive_float(&regs[0x1a], INT_FLOAT_ABCD);
    ret->Pb = retrive_float(&regs[0x1c], INT_FLOAT_ABCD);
    ret->Pc = retrive_float(&regs[0x1e], INT_FLOAT_ABCD);
    ret->Q = retrive_float(&regs[0x20], INT_FLOAT_ABCD);
    ret->Qa = retrive_float(&regs[0x22], INT_FLOAT_ABCD);
    ret->Qb = retrive_float(&regs[0x24], INT_FLOAT_ABCD);
    ret->Qc = retrive_float(&regs[0x26], INT_FLOAT_ABCD);
    ret->S = retrive_float(&regs[0x28], INT_FLOAT_ABCD);
    ret->Sa = retrive_float(&regs[0x2a], INT_FLOAT_ABCD);
    ret->Sb = retrive_float(&regs[0x2c], INT_FLOAT_ABCD);
    ret->Sc = retrive_float(&regs[0x2e], INT_FLOAT_ABCD);
    ret->Pf = retrive_float(&regs[0x32], H_INT_FLOAT_BIGEND);
    ret->Pfa = retrive_float(&regs[0x33], H_INT_FLOAT_BIGEND);
    ret->Pfb = retrive_float(&regs[0x34], H_INT_FLOAT_BIGEND);
    ret->Pfc = retrive_float(&regs[0x35], H_INT_FLOAT_BIGEND);

    memset(recv_buf, 0 ,256);
    if(nmbs_read_holding_registers(&nmbs_client, 0x04b4, 3, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        return 0;
    }
    
    regs = &recv_buf[0];
    ret->Uab = retrive_float(&regs[0], H_INT_FLOAT_BIGEND);
    ret->Ubc = retrive_float(&regs[1], H_INT_FLOAT_BIGEND);
    ret->Uca = retrive_float(&regs[2], H_INT_FLOAT_BIGEND);

    memset(recv_buf, 0 ,256);
    if(nmbs_read_holding_registers(&nmbs_client, 0x0232, 1, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        return 0;
    }

    ret->status = recv_buf[0] & 0x80 ? BREAKER_CLOSE : BREAKER_OPEN;

    ULOG_DEBUG("status:%d, temp1:%f, temp2:%f, temp3:%f \
        freq:%f, Ua:%f, Ub:%f, Uc:%f, Uab:%f, Ubc:%f, Uca:%f, \
        Ia:%f, Ib:%f, Ic:%f,    \
        Pa:%f, Pb:%f, Pc:%f, P:%f,  \
        Qa:%f, Qb:%f, Qc:%f, Q:%f,  \
        Sa:%f, Sb:%f, Sc:%f, S:%f",
        ret->status, ret->temp1, ret->temp2, ret->temp3,
        ret->freq, ret->Ua, ret->Ub, ret->Uc, ret->Uab, ret->Ubc, ret->Uca, 
        ret->Ia, ret->Ib, ret->Ic, 
        ret->Pa, ret->Pb, ret->Pc, ret->P,
        ret->Qa, ret->Qb, ret->Qc, ret->Q,
        ret->Sa, ret->Sb, ret->Sc, ret->S
    );

    return 1;
}

int breaker_sensor_control(e_Breaker_Status update_status) {
    uint16_t recv_buf[32] = {0};
    uint16_t gate_ctrl_code;

    e_Breaker_Status cur_stat;
        nmbs_set_destination_rtu_address(&nmbs_client, BREAKER_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0x0232, 1, recv_buf) != 0) {
        ULOG_WARNING("read breaker gate initail status error!");
        return 0;
    }

    cur_stat = recv_buf[0] & 0x8000 ? BREAKER_CLOSE: BREAKER_OPEN;
    ULOG_INFO("initial state: %s, update state %s", 
        cur_stat == BREAKER_CLOSE? "close": "open",
        update_status == BREAKER_CLOSE? "close": "open"
    );

    if(update_status == cur_stat) {
        return 1;
    }

    if(update_status == BREAKER_OPEN) {
        gate_ctrl_code = 1 << 4;
    } else if(update_status == BREAKER_CLOSE) {
        gate_ctrl_code = 1 << 3;
    }
    nmbs_write_single_register(&nmbs_client, 0x0203, gate_ctrl_code);

    UserTaskDelay(2000);
    if(nmbs_read_holding_registers(&nmbs_client, 0x0232, 1, recv_buf) != 0) {
        ULOG_WARNING("read breaker gate updated status error!");
        return 0;
    }

    cur_stat = recv_buf[0] & 0x8000 ? BREAKER_CLOSE: BREAKER_OPEN;
    if(update_status != cur_stat) {
        ULOG_WARNING("breaker gate control failed!");
        return 0;
    }
    return 1;
}

cJSON* breaker_get_json_data(void) {

    s_Breaker_Sensor breaker;
    static uint16_t recv_buf[256] = {0};
    // 创建传感器节点
    cJSON* breaker_node = cJSON_CreateObject();
    cJSON_AddStringToObject(breaker_node, "id", "K100001");
    cJSON_AddStringToObject(breaker_node, "name", "K100001");

    memset(recv_buf, 0 ,256);
        nmbs_set_destination_rtu_address(&nmbs_client, BREAKER_SENSOR_ADDR);
    if(nmbs_read_holding_registers(&nmbs_client, 0x300, 0x4b, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        cJSON_AddStringToObject(breaker_node, "status", "0");
        return breaker_node;
    }

    uint16_t* regs = &recv_buf[0];
    breaker.temp1 = retrive_float(&regs[0x0d], H_INT_FLOAT_BIGEND);
    breaker.temp2 = retrive_float(&regs[0x0f], H_INT_FLOAT_BIGEND);
    breaker.temp3 = retrive_float(&regs[0x11], H_INT_FLOAT_BIGEND);
    breaker.Ua = retrive_float(&regs[0x3], H_INT_FLOAT_BIGEND);
    breaker.Ub = retrive_float(&regs[0x4], H_INT_FLOAT_BIGEND);
    breaker.Uc = retrive_float(&regs[0x5], H_INT_FLOAT_BIGEND);
    breaker.Ia = retrive_float(&regs[0x6], INT_FLOAT_ABCD);
    breaker.Ib = retrive_float(&regs[0x8], INT_FLOAT_ABCD);
    breaker.Ic = retrive_float(&regs[0xa], INT_FLOAT_ABCD);
    breaker.freq = retrive_float(&regs[0x17], H_INT_FLOAT_BIGEND) / 10;
    breaker.P = retrive_float(&regs[0x18], INT_FLOAT_ABCD);
    breaker.Pa = retrive_float(&regs[0x1a], INT_FLOAT_ABCD);
    breaker.Pb = retrive_float(&regs[0x1c], INT_FLOAT_ABCD);
    breaker.Pc = retrive_float(&regs[0x1e], INT_FLOAT_ABCD);
    breaker.Q = retrive_float(&regs[0x20], INT_FLOAT_ABCD);
    breaker.Qa = retrive_float(&regs[0x22], INT_FLOAT_ABCD);
    breaker.Qb = retrive_float(&regs[0x24], INT_FLOAT_ABCD);
    breaker.Qc = retrive_float(&regs[0x26], INT_FLOAT_ABCD);
    breaker.S = retrive_float(&regs[0x28], INT_FLOAT_ABCD);
    breaker.Sa = retrive_float(&regs[0x2a], INT_FLOAT_ABCD);
    breaker.Sb = retrive_float(&regs[0x2c], INT_FLOAT_ABCD);
    breaker.Sc = retrive_float(&regs[0x2e], INT_FLOAT_ABCD);
    breaker.Pf = retrive_float(&regs[0x32], H_INT_FLOAT_BIGEND);
    breaker.Pfa = retrive_float(&regs[0x33], H_INT_FLOAT_BIGEND);
    breaker.Pfb = retrive_float(&regs[0x34], H_INT_FLOAT_BIGEND);
    breaker.Pfc = retrive_float(&regs[0x35], H_INT_FLOAT_BIGEND);

    memset(recv_buf, 0 ,256);
    if(nmbs_read_holding_registers(&nmbs_client, 0x04b4, 3, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        cJSON_AddStringToObject(breaker_node, "status", "0");
        return breaker_node;
    }

    regs = &recv_buf[0];
    breaker.Uab = retrive_float(&regs[0], H_INT_FLOAT_BIGEND);
    breaker.Ubc = retrive_float(&regs[1], H_INT_FLOAT_BIGEND);
    breaker.Uca = retrive_float(&regs[2], H_INT_FLOAT_BIGEND);
    // 获取原始数据
    memset(recv_buf, 0 ,256);
    if(nmbs_read_holding_registers(&nmbs_client, 0x0232, 1, recv_buf) != 0) {
        ULOG_WARNING("read breaker status error!");
        cJSON_AddStringToObject(breaker_node, "status", "0");
        return breaker_node;
    }
    breaker.status = recv_buf[0] & (1<<15) ? BREAKER_CLOSE : BREAKER_OPEN;
    //breaker.status = recv_buf[0] ;
        ULOG_DEBUG("status:%d, temp1:%f, temp2:%f, temp3:%f \
        freq:%f, Ua:%f, Ub:%f, Uc:%f, Uab:%f, Ubc:%f, Uca:%f, \
        Ia:%f, Ib:%f, Ic:%f,    \
        Pa:%f, Pb:%f, Pc:%f, P:%f,  \
        Qa:%f, Qb:%f, Qc:%f, Q:%f,  \
        Sa:%f, Sb:%f, Sc:%f, S:%f",
        breaker.status, breaker.temp1, breaker.temp2, breaker.temp3,
        breaker.freq, breaker.Ua, breaker.Ub, breaker.Uc, breaker.Uab, breaker.Ubc, breaker.Uca, 
        breaker.Ia, breaker.Ib, breaker.Ic, 
        breaker.Pa, breaker.Pb, breaker.Pc, breaker.P,
        breaker.Qa, breaker.Qb, breaker.Qc, breaker.Q,
        breaker.Sa, breaker.Sb, breaker.Sc, breaker.S
    );
    cJSON_AddStringToObject(breaker_node, "status", "1");
    // 添加传感器数据
        cJSON* breaker_value = cJSON_AddObjectToObject(breaker_node, "values");
        // 添加断路器数据
        json_add_float2str(breaker_value, "Fr", breaker.freq);
        json_add_float2str(breaker_value, "TempA", breaker.temp1);
        json_add_float2str(breaker_value, "TempB", breaker.temp2);
        json_add_float2str(breaker_value, "TempC", breaker.temp3);
        json_add_float2str(breaker_value, "Ua", breaker.Ua);
        json_add_float2str(breaker_value, "Ub", breaker.Ub);
        json_add_float2str(breaker_value, "Uc", breaker.Uc);
        json_add_float2str(breaker_value, "Uab", breaker.Uab);
        json_add_float2str(breaker_value, "Ubc", breaker.Ubc);
        json_add_float2str(breaker_value, "Uca", breaker.Uca);
        json_add_float2str(breaker_value, "Ia", breaker.Ia);
        json_add_float2str(breaker_value, "Ib", breaker.Ib);
        json_add_float2str(breaker_value, "Ic", breaker.Ic);
        json_add_float2str(breaker_value, "Pa", breaker.Pa);
        json_add_float2str(breaker_value, "Pb", breaker.Pb);
        json_add_float2str(breaker_value, "Pc", breaker.Pc);
        json_add_float2str(breaker_value, "P", breaker.P);
        json_add_float2str(breaker_value, "Qa", breaker.Qa);
        json_add_float2str(breaker_value, "Qb", breaker.Qb);
        json_add_float2str(breaker_value, "Qc", breaker.Qc);
        json_add_float2str(breaker_value, "Q", breaker.Q);
        json_add_float2str(breaker_value, "Sa", breaker.Sa);
        json_add_float2str(breaker_value, "Sb", breaker.Sb);
        json_add_float2str(breaker_value, "Sc", breaker.Sc);
        json_add_float2str(breaker_value, "S", breaker.S);
        json_add_float2str(breaker_value, "Pfa", breaker.Pfa);
        json_add_float2str(breaker_value, "Pfb", breaker.Pfb);
        json_add_float2str(breaker_value, "Pfc", breaker.Pfc);
        json_add_float2str(breaker_value, "Pf", breaker.Pf);
        json_add_int2str(breaker_value, "SwitchOn", breaker.status);

    return breaker_node;
}
#endif

