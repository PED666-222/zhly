#include <stdlib.h>
#include <user_api.h>

#include <device.h>
#include <ulog.h>
#include <../global.h>
#include <hashmap.h>
#include "lte.h"

#define EC801E_PWR_PIN 37
#define EC801E_RST_PIN 59
#define EC801E_STA_PIN 38
#define EC801E_NET_PIN 40

static int pin = -1;

static int lte_read_pin(int pin_number) {
    struct PinStat pin_stat = {0};
    pin_stat.pin = pin_number;
    if(read(pin, &pin_stat, sizeof(pin_stat)) < 0) {
        return -1;
    }

    return pin_stat.val;
}

static int lte_write_pin(int pin_number, int val) {
    struct PinStat pin_stat = {
        .pin = pin_number,
        .val = val,
    };
    if(write(pin, &pin_stat, sizeof(pin_stat)) < 0) {
        return -1;
    }
    return 0;
}

static int lte_pin_config() {
    
    pin = open("/dev/pin_dev", O_RDWR);
    if(pin < 0) {
        ULOG_ERROR("open pin_dev failed", pin);
        return -1;
    }

    struct PinParam pin_param = {0};
    
    // config ec801e gpio pin
    pin_param.cmd = GPIO_CONFIG_MODE;

    pin_param.pin = EC801E_PWR_PIN;
    pin_param.mode = GPIO_CFG_OUTPUT;
    if(ioctl(pin, OPE_CFG, &pin_param) < 0) {
        goto ioctl_error;
    }

    pin_param.pin = EC801E_RST_PIN;
    pin_param.mode = GPIO_CFG_OUTPUT;
    if(ioctl(pin, OPE_CFG, &pin_param) < 0) {
        goto ioctl_error;
    }

    pin_param.pin = EC801E_STA_PIN;
    pin_param.mode = GPIO_CFG_INPUT;
    if(ioctl(pin, OPE_CFG, &pin_param) < 0) {
        goto ioctl_error;
    }

    pin_param.pin = EC801E_NET_PIN;
    pin_param.mode = GPIO_CFG_INPUT;
    if(ioctl(pin, OPE_CFG, &pin_param) < 0) {
        goto ioctl_error;
    }
    
    return 0;

ioctl_error:
    ULOG_ERROR("pin ioctl error");
    return -1;
}

static bool imei_ok = false;
extern char client_id_g[64];
static void lte_cgsn_resp_handler(int argc, char* argv[], void* priv) {
    char* cgsn = argv[1];
    ULOG_INFO("Module IMEI: %s", cgsn);
    strcpy(client_id_g, cgsn);
    imei_ok = true;
}
static int lte_at_config() {
    int rst = -1;

    const char at_version[] = "ATI\r\n";
    rst = lte_cmd_call(at_version, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to get module version");
        return -1;
    }
    
    // reset module config
    const char at_reset[] = "AT&F0\r\n";
    rst = lte_cmd_call(at_reset, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to reset module configuration");
        return -1;
    }
    ULOG_INFO("reset module configuration");

    // disable cmd echo
    const char ate[] = "ATE0\r\n";
    rst = lte_cmd_call(ate, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to disable command echo");
        return -1;
    }
    ULOG_INFO("Command echo disabled");

    // set URC port to UART1
    const char at_urcport[] = "AT+QURCCFG=\"urcport\",\"uart1\"\r\n";
    rst = lte_cmd_call(at_urcport, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to set URC port to UART1");
        return -1;
    }
    ULOG_INFO("URC port set to UART1");

#ifdef NEW_CARD
    UserTaskDelay(100);     
    const char set_apn[] = "AT+CGDCONT=1,\"IP\",\"shgcjsdx4g02s.5gsh.shio\"\r\n";
    rst = lte_cmd_call(set_apn, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to set URC port to UART1");
        return -1;
    }
    UserTaskDelay(100);
    const char enable_pdp[] = "AT+CGACT=1,1\r\n";
    rst = lte_cmd_call(enable_pdp, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to set URC port to UART1");
        return -1;
    }
    UserTaskDelay(100);
#endif
    
#ifndef MQTT_CONFIG_CLIENT_ID
    struct RespHandler imei_handler = {
        .func = lte_cgsn_resp_handler,
        .priv = NULL,
    };

    if(lte_resp_handler_register("CGSN", imei_handler) < 0) {
        ULOG_ERROR("Failed to register CGSN response handler");
        return -1;
    }
#endif

    const char at_csgn[] = "AT+CGSN=1\r\n";
    rst = lte_cmd_call(at_csgn, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to get module IMEI");
        return -1;
    }

#ifndef MQTT_CONFIG_CLIENT_ID
    while(!imei_ok) {
        UserTaskDelay(100);
    }
#endif

    return 0;
}

static int lte_power_on() {
    if(lte_read_pin(EC801E_STA_PIN) == GPIO_LOW) {
        // poweroff the module
        if(lte_write_pin(EC801E_PWR_PIN, GPIO_HIGH) < 0) {
            return -1;
        }
        UserTaskDelay(1000);
        if(lte_write_pin(EC801E_PWR_PIN, GPIO_LOW) < 0) {
            return -1;
        }
    }

    int count = 4;
    int state = -1;
    while(count--) {
        UserTaskDelay(1000);
        if((state = lte_read_pin(EC801E_STA_PIN)) == GPIO_HIGH) {
            break;
        } else if(state < 0) {
            ULOG_ERROR("Failed to read module status pin");
            return -1;
        }
    }

    if(count < 0) {
        ULOG_ERROR("Failed to power off the module");
        return -1;
    }

        // power on the module
    if(lte_write_pin(EC801E_PWR_PIN, GPIO_HIGH) < 0) {
        return -1;
    }
    UserTaskDelay(1000);
    if(lte_write_pin(EC801E_PWR_PIN, GPIO_LOW) < 0) {
        return -1;
    }

    count = 4;
    state = -1;
    // wait for the module to be ready
    while(count--) {
        UserTaskDelay(1000);
        if((state = lte_read_pin(EC801E_STA_PIN)) == GPIO_LOW) {
            return 0;
        } else if(state < 0) {
            ULOG_ERROR("Failed to read module status pin");
            return -1;
        }
    }

    return -1;
}


static void lte_qccid_resp_handler(int argc, char* argv[], void* priv) {
    char* qccid = argv[1];
    ULOG_INFO("USIM QCCID: %s", qccid);
}

static void lte_qinistat_resp_handler(int argc, char* argv[], void* priv) {
    int status = atoi(argv[1]);
    if(status == 0) {
        ULOG_INFO("initializing ...");
        return;
    }
    for(int i=0; i<3; i++) {
        if(status & (0x1 << 0)) {
            switch(i) {
                case 0: ULOG_INFO("USIM CPIN ready"); break;
                case 1: ULOG_INFO("SMS ready"); break;
                case 2: ULOG_INFO("PB ready"); break;
            } 
        }
    }
}
static void lte_netstatus_resp_handler(int argc, char* argv[], void* priv) {
    int status = atoi(argv[2]);
    switch (status) {
        case 0:
            ULOG_INFO("Not registered to network");
            break;
        case 1:
            ULOG_INFO("Registered to network, home network");
            break;
        case 2:
            ULOG_INFO("Not registered, but MT is currently searching for a new operator to register to");
            break;
        case 3:
            ULOG_INFO("Registration denied");
            break;
        case 4:
            ULOG_INFO("Unknown registration status");
            break;
        case 5:
            ULOG_INFO("Registered to network, roaming");
            break;
        default:
            ULOG_ERROR("Unknown network registration status: %d", status);
            break;
    }
}

static int lte_net_diagnose() {

    struct RespHandler qccid_handler = {
        .func = lte_qccid_resp_handler,
        .priv = NULL,
    };
    struct RespHandler qinistat_handler = {
        .func = lte_qinistat_resp_handler,
        .priv = NULL,
    };
    struct RespHandler netstatus_handler = {
        .func = lte_netstatus_resp_handler,
        .priv = NULL,
    };

    if(lte_resp_handler_register("QCCID", qccid_handler) < 0) {
        ULOG_ERROR("Failed to register QCCID response handler");
        return -1;
    }
    if(lte_resp_handler_register("QINISTAT", qinistat_handler) < 0) {
        ULOG_ERROR("Failed to register QINISTAT response handler");
        lte_resp_handler_unregister("QCCID");
        return -1;
    }
    if(lte_resp_handler_register("CGREG", netstatus_handler) < 0) {
        ULOG_ERROR("Failed to register CGREG response handler");
        lte_resp_handler_unregister("QCCID");
        lte_resp_handler_unregister("QINISTAT");
        return -1;
    }
    // check USIM status

    const char at_qccid[] = "AT+QCCI\r\n";
    int rst = lte_cmd_call(at_qccid, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to check USIM status");
        return -1;
    }

    const char at_qinistat[] = "AT+QINISTAT\r\n";
    rst = lte_cmd_call(at_qinistat, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to check USIM network status");
        return -1;
    }


    // check network status
    const char at_cgreg[] = "AT+CGREG?\r\n";
    rst = lte_cmd_call(at_cgreg, AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to check network status");
        return -1;
    }

    return 0;
}

static int lte_wait_network() {
    //check USIM Status

    int rst = lte_cmd_call("AT+QCFG=\"ledmode\",1\r\n", AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to configure network pin");
        return -1;
    }

    int count = 10;
    while(lte_read_pin(EC801E_NET_PIN) == GPIO_HIGH && count--) {
        ULOG_INFO("Waiting for network connection...");
        UserTaskDelay(500);
    }
    if(count <= 0) {
        ULOG_ERROR("Network connection timeout");
        lte_net_diagnose();
        return -1;
    }

    rst = lte_cmd_call("AT+QCFG=\"ledmode\",0\r\n", AT_RESPONSE_DELAY, NULL);
    if(rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to reset network pin configuration");
        return -1;
    }
    ULOG_INFO("Network connected");

    return 0;
}


int lte_init() {
    ULOG_INFO("Initializing LTE module ...");

    if(lte_rtx_init() < 0) {
        ULOG_ERROR("Failed to initialize LTE RTX");
        return -1;
    }

    if(lte_pin_config() < 0) {
        ULOG_ERROR("Failed to configure LTE pins");
        return -1;
    }

    if(lte_power_on() < 0) {
        ULOG_ERROR("Failed to power on LTE module");
        return -1;
    }
    
    if(lte_error_init() < 0) {
        ULOG_ERROR("Failed to initialize LTE error handling");
        return -1;
    }
    if(lte_mqtt_init() < 0) {
        ULOG_ERROR("Failed to initialize LTE MQTT");
        return -1;
    }
    
    extern void lte_wait_for_ready();
    lte_wait_for_ready();

    if(lte_at_config() < 0) {
        ULOG_ERROR("Failed to configure LTE AT commands");
        return -1;
    }



    lte_wait_network();

    if(http_prepare() < 0) {
        ULOG_ERROR("Failed to prepare HTTP");
        return -1;
    }

    return 0;
}