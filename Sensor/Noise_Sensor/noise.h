#ifndef __NOISE_SENSOR_H
#define __NOISE_SENSOR_H

#include <stdint.h>
#include <cJSON.h>

#define NOISE_ID             "T100002"
#define NOISE_NAME           "T100002"
#define NOISE_SENSOR_ADDR       0x02    // t2

// uint8_t noise_sensor_read(uint16_t* ret);

cJSON* noise_sensor_get_json_data(void);

#endif
