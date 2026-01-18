#ifndef __TEMPHUMI_SENSOR_H
#define __TEMPHUMI_SENSOR_H

#include <stdint.h>
#include <cJSON.h>
#include "../../global.h"

#define TEMP_HUMI_ID             "T100001"
#define TEMP_HUMI_NAME           "T100001"

#ifdef NEW_SENSOR
#define TEMP_HUMI_SENSOR_ADDR   0x04    // t1
#endif
#ifdef OLD_SENSOR
#define TEMP_HUMI_SENSOR_ADDR   0x19      // t1
#endif


typedef struct {
    float temp;
    float humi;
} s_TempHumi_Sensor;

enum modbus_float_type {
    FLOAT_ABCD,
    FLOAT_BADC,
    H_FLOAT_BIGEND,
    H_INT_FLOAT_BIGEND,
    INT_FLOAT_ABCD,
};

float retrive_float(const uint16_t* buf, enum modbus_float_type type);
//uint8_t temp_humi_sensor_read(s_TempHumi_Sensor* ret);
cJSON* temp_humi_sensor_get_json_data(void);

#endif
