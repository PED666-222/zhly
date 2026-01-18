#define TASK_STACK_SIZE 2048
#define MSG_BUF_SIZE 512

// 新开需要释放此宏定义烧录修改卡的apn，之后可以关闭再烧一次
// #define NEW_CARD

#define NEW_SENSOR
//#define OLD_SENSOR

#define LEAK_SUPPORT
#define HUMAN_SUPPORT
#define TEMP_HUMI_SUPPORT
//#define COO_SUPPORT
#define NOISE_SUPPORT
// #define TVOC_SUPPORT
// #define AD400_SUPPORT
#define BREAKER_SUPPORT
#ifdef BREAKER_SUPPORT
//#define BREAKER_ASCB1
#define BREAKER_ASCB2
#endif


#define CLIENT_ID "91330109099"
#define SALE_ID "91330109MAC0ALH17X"

#define SERVER_ADDRESS_0 "iot2.plusweb.com.cn"
#define SERVER_PORT_0 1883
#define USERNAME_0 "sues_mqtt"
#define PASSWORD_0 "3yKLOQxa4JcN9DES"


int rtc_init_time(const char* new_time);
void rtc_get_time(char* new_time);

