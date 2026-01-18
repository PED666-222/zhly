#ifndef __COO_SENSOR_H
#define __COO_SENSOR_H

#include <stdint.h>
#include <cJSON.h>

#define COO_ID             "T100005"
#define COO_NAME           "T100005"
#define COO_SENSOR_ADDR         17      // t5

//uint8_t co2_sensor_read(uint16_t* ret);
cJSON* co2_get_json_data(void);

#endif
