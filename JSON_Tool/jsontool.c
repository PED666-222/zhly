#include "jsontool.h"
// 将浮点数转换为字符串并添加到JSON对象中
void json_add_float2str(cJSON* root, char* key, float value) {
    // 定义一个字符数组，用于存储转换后的字符串
    char str[20];
    // 将浮点数转换为字符串，保留一位小数
    sprintf(str, "%.1f", value);
    // 将转换后的字符串添加到JSON对象中
    cJSON_AddStringToObject(root, key, str);
}

// 将整数转换为字符串并添加到JSON对象中
void json_add_int2str(cJSON* root, char* key, int value) {
    // 定义一个字符数组，用于存储转换后的字符串
    char str[20];
    // 将整数转换为字符串
    sprintf(str, "%d", value);
    // 将字符串添加到JSON对象中
    cJSON_AddStringToObject(root, key, str);
}
