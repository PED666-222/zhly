#ifndef __TVOC_SENSOR_H
#define __TVOC_SENSOR_H

#include <stdint.h>
#include <cJSON.h>

#define TVOC_ID             "T100004"
#define TVOC_NAME           "T100004"
#define TVOC_SENSOR_ADDR    0x05

// uint8_t tvoc_sensor_read(uint16_t* ret);
cJSON* tvoc_sensor_get_json_data(void);

#endif
