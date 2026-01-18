#ifndef __BREAKER_SENSOR_H
#define __BREAKER_SENSOR_H

#include <stdint.h>
#include <cJSON.h>
#include "../../global.h"

#define BREAKER_SENSOR_ADDR     0x01    // k1

typedef enum {
    BREAKER_OPEN = 0,
    BREAKER_CLOSE = 1,
} e_Breaker_Status;

typedef struct {
    e_Breaker_Status status;
    float temp1, temp2, temp3;
    float Ua, Ub, Uc;
    float Uab, Ubc, Uca;
    float Ia, Ib, Ic;
    float Pa, Pb, Pc, P;
    float Qa, Qb, Qc, Q;
    float Sa, Sb, Sc, S; 
    float Pfa, Pfb, Pfc, Pf;
    float freq;
} s_Breaker_Sensor;


cJSON* breaker_get_json_data(void);
int breaker_sensor_read(s_Breaker_Sensor* ret);
int breaker_sensor_control(e_Breaker_Status update_status);

#endif
