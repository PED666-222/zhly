#ifndef __AD400_SENSOR_H
#define __AD400_SENSOR_H

#include <stdint.h>
#include <cJSON.h>

#define AD400_ID             "T100006"
#define AD400_NAME           "T100006"
#define AD400_SENSOR_ADDR       0x03       // t6

typedef struct {
    float Ua, Ub, Uc;
    float Uab, Ubc, Uca;
    float Ia, Ib, Ic;
    float Pa, Pb, Pc, P;
    float Qa, Qb, Qc, Q;
    float Sa, Sb, Sc, S; 
    float Pfa, Pfb, Pfc, Pf;
    float freq;
    float epi;
    float eqc;
} s_AD400_Sensor;

//int ad400_sensor_read(s_AD400_Sensor* ret);
cJSON* ad400_sensor_get_json_data(void);

#endif
