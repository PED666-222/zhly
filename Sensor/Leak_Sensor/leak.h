#ifndef __LEAK_SENSOR_H
#define __LEAK_SENSOR_H

#include <stdint.h>
#include <cJSON.h>
#include "../../global.h"

#define LEAK_ID             "T100008"
#define LEAK_NAME           "T100008"


#define LEAK_SENSOR_ADDR    0x08    // t3


typedef enum {
    LEAK_NONE = 0,
    LEAK_EXIST,
    LEAK_ACTIVE
} e_Leak_State;

typedef struct {
    e_Leak_State is_exist;
    e_Leak_State is_active;
    uint16_t motions;
} s_Leak_Sensor;

uint8_t leak_sensor_read(void);
// cJSON* leak_sensor_json(s_Human_Sensor human_value, uint8_t status);
 cJSON* leak_sensor_get_json_data(void);


#endif
