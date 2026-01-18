#ifndef __JSON_TOOL_H
#define __JSON_TOOL_H

#include <stdint.h>
#include <cJSON.h>
#include <stdio.h>

void json_add_float2str(cJSON* root, char* key, float value);
void json_add_int2str(cJSON* root, char* key, int value);

#endif
