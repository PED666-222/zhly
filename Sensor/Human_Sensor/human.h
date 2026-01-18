#ifndef __HUMAN_SENSOR_H
#define __HUMAN_SENSOR_H

#include <stdint.h>
#include <cJSON.h>
#include "../../global.h"

#define HUMAN_ID             "T100003"
#define HUMAN_NAME           "T100003"


#ifdef NEW_SENSOR
#define HUMAN_SENSOR_ADDR    0x06    // t3
#endif
#ifdef OLD_SENSOR
#define HUMAN_SENSOR_ADDR    0x12    // t3
#endif

typedef enum {
    HUMAN_NONE = 0,
    HUMAN_EXIST,
    HUMAN_ACTIVE
} e_Human_State;

typedef struct {
    e_Human_State is_exist;
    e_Human_State is_active;
    uint16_t motions;
} s_Human_Sensor;

// uint8_t human_sensor_read(s_Human_Sensor* ret);
 cJSON* human_sensor_json(s_Human_Sensor human_value, uint8_t status);
cJSON* human_sensor_get_json_data(void);

#endif
