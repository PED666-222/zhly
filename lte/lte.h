#pragma once
#include <ulog.h>
#include <time.h>

// EC801E pins


#define AT_RESPONSE_DELAY 300

#define CMD_CALL_OK 0
#define CMD_CALL_ERROR 1

typedef void (*cmd_resp_handler_f)(int argc, char* argv[], void* priv);
struct RespHandler {
    cmd_resp_handler_f func;
    void* priv;
};

struct LteMqttConfig {
    char broker[128];
    int port;
    char client_id[64];
    char username[64];
    char password[64];
    int keep_alive;
};

/**
 * @brief Initialize the LTE module
 * @details Use this function to initialize the whole LTE module
 * @return int 0 on success, -1 on failure
 */
int lte_init();

int lte_rtx_init();
int lte_error_init();
int lte_mqtt_init();

/**
 * @brief Register a response handler for a specific command
 * @details This function allows the registration of a response handler for a specific command response, using hashmap for fast lookup.
 *          The handler will be called when the command response is received.
 * @param cmd_name The name of the command to register the handler for
 * @param handler The response handler to register
 * @return int 0 on success, -1 on failure
 */
int lte_resp_handler_register(const char* cmd_name, struct RespHandler handler);
/**
 * @brief Unregister a response handler for a specific command
 * @details This function allows the unregistration of a response handler for a specific command response.
 * @param cmd_name The name of the command to unregister the handler for
 * @return int 0 on success, -1 on failure
 */
int lte_resp_handler_unregister(const char* cmd_name);

/**
 * @brief Send a command to the LTE module
 * @details This function sends a command to the LTE module and waits for a response.
 * @param cmd The command to send
 * @param timeout The timeout for the command
 * @param edit_input The input for the command, can be NULL if not needed
 * @return int 0 on success, -1 on failure
 */
int lte_cmd_call(const char* cmd, int timeout, const char* edit_input);

int lte_mqtt_channel_setup(int channel_idx, struct LteMqttConfig* config);
int lte_mqtt_channel_close(int channel_idx);
/**
 * @brief Subscribe to a MQTT topic
 * @param channel_idx The index of the channel to subscribe on
 * @param ... The topic and QoS level(s) to subscribe to, parameters should be [int topic_num, const char* topic1, int qos1, const char* topic2, int qos2, ...]
 * @return int 0 on success, -1 on failure
 */
int lte_mqtt_subscribe(int channel_idx, ...);
int lte_mqtt_publish(int channel_idx, const char* topic, int qos, int retain, const char* msg);

/**
 * @brief Wait for a MQTT message
 * @details This function waits for a MQTT message to be received on the specified channel.
 * @param channel_idx The index of the channel to listen on
 * @param msg A pointer to a buffer to store the received message
 * @param topic A pointer to a buffer to store the topic of the received message
 * @param timeout The timeout for waiting for a message
 * @return int 0 on success, -1 on failure, -ETIMEOUT if timeout occurs
 * @remark the received message and topic buffers are dynamically allocated,
 *         you need to free them after use.
 *        The message will be NULL if no message is received within the timeout period.
 */
int lte_mqtt_wait_msg(int channel_idx, char** msg, char** topic, int timeout);

int lte_time_sync(time_t* cur_time);

int http_prepare();
int ota_update(int count, const char* url_base);