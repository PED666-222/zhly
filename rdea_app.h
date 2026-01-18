#include <stdint.h>
#include <tinyexpr.h>
#include "lte/lte.h"

#define FIELDS_MAX_NR 256
#define CTRL_GROUPS_MAX_NR 16
#define REMOTE_MAX_NR 5
#define TELEMETRY_MAX_NR 64

#define MQTT_CONFIG_CHANNEL 0
#define MQTT_CONFIG_BROKER "iot2.plusweb.com.cn"
#define MQTT_CONFIG_PORT 1883

#define MQTT_CONFIG_USERNAME "sues_mqtt"
#define MQTT_CONFIG_PASSWORD "3yKLOQxa4JcN9DES"

struct ModbusBuffer {
    uint16_t P[158];
    uint16_t S[16];
    int lock;
};
extern struct ModbusBuffer mb_buf;

struct DevDesc {
    char name[16];
    uint8_t addr;
    struct {
        char name[16];
        uint8_t precision;
        double threshold;
        te_expr* expr;
    } datas[128];
    size_t data_count;
};

struct RS485Config {
    int baud_rate;
    int data_bits;
    int stop_bits;
    int parity; // 0: none, 1: odd, 2: even
};

struct TaskDataDesc {
    int period;
    char topic[64];

    struct LteMqttConfig mqtt_config;
    struct RS485Config rs485_config;

    struct DevDesc devs[32];
    size_t dev_count;
};

char client_id_g[64];

int modbus_init();
int rs485_port_config(struct RS485Config* rs485_config);
int sensor_relay_select_gate(int gate_idx);
int task_create();
int task_handler();
int timer_set_timeout(int timeout);
void system_reset(void);
void watchdog_start(void);
void watchdog_feed(void);
int data_update_config(const char* json);
int system_time_init();
int parse_task_data(struct TaskDataDesc* task_data_desc);
void task_data_debug_print(struct TaskDataDesc* task_data);
void server_error(const char* msg);
void task_start();
int task_handle_control(int dev_addr, int code, int value);
long ShowTask(void);
void ShowMemory(void);