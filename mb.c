#include <xizi.h>
#include <user_api.h>
#include <device.h>

#include <ulog.h>
#include "modbus/nanomodbus.h"
#include "rdea_app.h"

static int port= -1;
nmbs_t nmbs_client;

static int32_t mb_read(uint8_t* buf, uint16_t count, int32_t byte_timeout_ms, void* arg) {
    int fd = *(int*)arg;
    if (fd < 0) {
        ULOG_ERROR("Invalid file descriptor");
        return -1;
    }

    ULOG_DEBUG("mb_read: count=%d, timeout=%d", count, byte_timeout_ms);

    int32_t bytes_read = 0;
    int counter = byte_timeout_ms >= 0 ? byte_timeout_ms / 10 : INT32_MAX;
    while(bytes_read < count) {
        int ret = read(fd, buf + bytes_read, count - bytes_read);
        if(ret < 0) {
            ULOG_ERROR("Read error: %d", ret);
            return -1;
        }
        bytes_read += ret;
        if(counter > 0) {
            counter--;
        } else {
            break;
        }
        
        if(bytes_read < counter) {
            UserTaskDelay(10); // wait for more data
        }
    }

    return bytes_read;
}

static int32_t mb_write(const uint8_t* buf, uint16_t count, int32_t byte_timeout_ms, void* arg) {
    int fd = *(int*)arg;
    if (fd < 0) {
        ULOG_ERROR("Invalid file descriptor");
        return -1;
    }

    int32_t bytes_written = 0;
    int counter = byte_timeout_ms > 0 ? byte_timeout_ms / 10 : INT32_MAX;
    while(bytes_written < count) {
        int ret = write(fd, buf + bytes_written, count - bytes_written);
        if(ret < 0) {
            ULOG_ERROR("Write error: %d", ret);
            return -1;
        }
        bytes_written += ret;
        if(counter > 0) {
            counter--;
        }else {
            break;
        }

        if(bytes_written < count) {
            UserTaskDelay(10); // wait for more data
        }
    }


    return bytes_written;
}

int rs485_port_config(struct RS485Config* rs485_config) {
    if (!rs485_config) {
        return -1;
    }

    if(port < 0) {
        port = open("/dev/usart6_dev6", O_RDWR);
        if (port < 0) {
            printf("open /dev/usart6_dev6 failed\n");
            return -1;
        }
    }

    struct SerialDataCfg serial_cfg;
    memset(&serial_cfg, 0, sizeof(serial_cfg));
    serial_cfg.serial_baud_rate = rs485_config->baud_rate;
    serial_cfg.serial_data_bits = rs485_config->data_bits;
    serial_cfg.serial_stop_bits = rs485_config->stop_bits;
    serial_cfg.serial_parity_mode = rs485_config->parity; // 1: none, 2: odd, 3: even
    serial_cfg.serial_timeout = 0;
    serial_cfg.dev_recv_callback = NULL;

    if(ioctl(port, OPE_INT, &serial_cfg) != 0) {
        printf("ioctl error");
        return -1;
    }

    ULOG_INFO("RS485 port configured: BaudRate=%d, DataBits=%d, StopBits=%d, Parity=%d",
              rs485_config->baud_rate, rs485_config->data_bits,
              rs485_config->stop_bits, rs485_config->parity);
    // Configure RS485 settings

    return 0;
}

int modbus_init() {
    
    nmbs_platform_conf platform_conf;

    nmbs_platform_conf_create(&platform_conf);
    platform_conf.read = mb_read;
    platform_conf.write = mb_write;
    platform_conf.arg = (void*)&port; // Pass the port file descriptor to the read/write functions
    platform_conf.transport = NMBS_TRANSPORT_RTU;

    nmbs_error err = nmbs_client_create(&nmbs_client, &platform_conf);
    if (err != NMBS_ERROR_NONE) {
        printf("Failed to create Modbus client: %d\n", err);
        close(port);
        return -1;
    }

    nmbs_set_read_timeout(&nmbs_client, 1500); // Set read timeout to 1000 ms
    nmbs_set_byte_timeout(&nmbs_client, 1500);  // Set byte timeout to 100 ms
}