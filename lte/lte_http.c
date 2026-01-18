#include "lte.h"
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <user_api.h>

#define DOWNLOAD_PARTITION_START 0xE0000
#define DOWNLOAD_PARTITION_END 0x190000
extern const char __config_start[];
extern const char __config_end[];

// Base64 decode table
static const uint8_t base64_decode_table[256] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x3E, 0xFF, 0xFF, 0xFF, 0x3F,
    0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0xFF, 0xFF, 0xFF, 0x00, 0xFF, 0xFF,
    0xFF, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E,
    0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28,
    0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
};

/**
 * @brief Decode base64 encoded data
 * @param input Base64 encoded string
 * @param input_len Length of input string
 * @param output Buffer to store decoded data (must be large enough)
 * @param output_len Pointer to store the length of decoded data
 * @return 0 on success, -1 on error
 */
int base64_decode(const char* input, size_t input_len, uint8_t* output, size_t* output_len) {
    if (!input || !output || !output_len) {
        return -1;
    }

    // Remove any whitespace and calculate actual input length
    size_t actual_len = 0;
    for (size_t i = 0; i < input_len; i++) {
        if (input[i] != ' ' && input[i] != '\t' && input[i] != '\r' && input[i] != '\n') {
            actual_len++;
        }
    }

    // Base64 input must be multiple of 4
    if (actual_len % 4 != 0) {
        return -1;
    }

    size_t decoded_len = (actual_len / 4) * 3;
    
    // Count padding characters
    size_t padding = 0;
    if (actual_len >= 2) {
        if (input[input_len - 1] == '=') padding++;
        if (input[input_len - 2] == '=') padding++;
    }
    
    decoded_len -= padding;
    *output_len = decoded_len;

    size_t input_idx = 0;
    size_t output_idx = 0;
    
    while (input_idx < input_len) {
        // Skip whitespace
        while (input_idx < input_len && 
               (input[input_idx] == ' ' || input[input_idx] == '\t' || 
                input[input_idx] == '\r' || input[input_idx] == '\n')) {
            input_idx++;
        }
        
        if (input_idx >= input_len) break;

        // Get 4 characters for decoding
        uint8_t sextet[4];
        int valid_chars = 0;
        
        for (int i = 0; i < 4 && input_idx < input_len; i++) {
            // Skip whitespace
            while (input_idx < input_len && 
                   (input[input_idx] == ' ' || input[input_idx] == '\t' || 
                    input[input_idx] == '\r' || input[input_idx] == '\n')) {
                input_idx++;
            }
            
            if (input_idx >= input_len) break;
            
            char c = input[input_idx++];
            if (c == '=') {
                sextet[i] = 0;
            } else {
                uint8_t val = base64_decode_table[(uint8_t)c];
                if (val == 0xFF) {
                    return -1; // Invalid character
                }
                sextet[i] = val;
            }
            valid_chars++;
        }

        if (valid_chars < 2) break;

        // Decode the group
        uint32_t combined = (sextet[0] << 18) | (sextet[1] << 12) | (sextet[2] << 6) | sextet[3];
        
        if (output_idx < decoded_len) {
            output[output_idx++] = (combined >> 16) & 0xFF;
        }
        if (output_idx < decoded_len && valid_chars > 2) {
            output[output_idx++] = (combined >> 8) & 0xFF;
        }
        if (output_idx < decoded_len && valid_chars > 3) {
            output[output_idx++] = combined & 0xFF;
        }
    }

    return 0;
}

int32_t flash_erase(uint32_t from, uint32_t to);
int32_t flash_write(uint32_t addr, const uint8_t *data, uint32_t size);
int flash_verify_download();

#define TIMEOUT 30 * 1000
static int http_ok = -1;
static uint8_t resp_buf[4096] = {0};
static uint8_t data_buf[3072] = {0};

const char set_context[] = "AT+QHTTPCFG=\"contextid\",1\r\n";
const char query_pdp[] = "AT+QIACT?\r\n";
const char set_pdp[] = "AT+QICSGP=1,1,\"\",\"\",1\r\n";
const char active_pdp[] = "AT+QIACT=1\r\n";
const char set_url[] = "AT+QHTTPURL=%d,30\r\n";
const char http_get[] = "AT+QHTTPGET=30\r\n";
const char http_read_msg[] = "AT+QHTTPREAD=30\r\n";


static void qact_handler(int argc, char* argv[], void* priv) {
    if(argc < 5) {
        ULOG_DEBUG("Invalid arguments");
        return;
    }
    char* ip = argv[4];
    ULOG_INFO("pdp activated with ip %s", ip);
}

static void http_get_handler(int argc, char* argv[], void* priv) {
    if(argc < 4) {
        ULOG_DEBUG("Invalid arguments");
        return;
    }

    int content_length = atoi(argv[3]);
    int resp_code = atoi(argv[2]);

    if(content_length != 4096) {
        ULOG_DEBUG("Invalid content length");
        return;
    }

    if(resp_code == 200) {
        UserSemaphoreAbandon(http_ok);
    }
}

static void httpread_handler(int argc, char* argv[], void* priv) {
    ULOG_DEBUG("copy http response data");
    memcpy(resp_buf, priv, 4096);
    UserSemaphoreAbandon(http_ok);
}

int http_prepare() {
    int ret = 0;

    http_ok = UserSemaphoreCreate(0);

    ret = lte_cmd_call(set_context, TIMEOUT, NULL);
    if(ret != CMD_CALL_OK) {
        ULOG_ERROR("Failed to set HTTP context");
        return -1;
    }

    ret = lte_cmd_call(set_pdp, TIMEOUT, NULL);
    if(ret != CMD_CALL_OK) {
        ULOG_ERROR("Failed to set PDP context");
        return -1;
    }

    ret = lte_cmd_call(active_pdp, 2 * TIMEOUT, NULL);
    if(ret != CMD_CALL_OK) {
        ULOG_ERROR("Failed to activate PDP context");
        return -1;
    }

    ret = lte_cmd_call(query_pdp, TIMEOUT, NULL);
    if(ret != CMD_CALL_OK) {
        ULOG_ERROR("Failed to query PDP context");
        return -1;
    }

    struct RespHandler handler = {
        .func = qact_handler,
        .priv = NULL,
    };

    lte_resp_handler_register("QIACT", handler);
    handler.func = http_get_handler;
    lte_resp_handler_register("QHTTPGET", handler);
    handler.func = httpread_handler;
    lte_resp_handler_register("http_resp", handler);

    return 0;
}

int http_request(const char* url) {
    if (!url) {
        ULOG_ERROR("Invalid URL");
        return -1;
    }

    int ret = 0;
    char cmd_buf[32];

    sprintf(cmd_buf, set_url, (int)strlen(url));

    ret = lte_cmd_call(cmd_buf, TIMEOUT, url);
    if (ret != CMD_CALL_OK) {
        ULOG_ERROR("Failed to set HTTP URL");
        return -1;
    }

    ret = lte_cmd_call(http_get, TIMEOUT, NULL);
    if (ret != CMD_CALL_OK) {
        ULOG_ERROR("Failed to send HTTP GET request");
        return -1;
    }

    if (UserSemaphoreObtain(http_ok, TIMEOUT) != EOK) {
        ULOG_ERROR("http get failed");
        return -1;
    }

    ret = lte_cmd_call(http_read_msg, TIMEOUT, "\r\n");
    if (ret != CMD_CALL_OK) {
        ULOG_ERROR("Failed to read HTTP response");
        return -1;
    }

    if (UserSemaphoreObtain(http_ok, TIMEOUT) != EOK) {
        ULOG_ERROR("http read failed");
        return -1;
    }

    return 0;
}

int ota_update(int count, const char* url_base) {

    char url_buf[128];
    if(strlen(url_base) + 10 > sizeof(url_buf)) {
        ULOG_ERROR("Base URL too long");
        return -1;
    }

    if(flash_erase(DOWNLOAD_PARTITION_START, DOWNLOAD_PARTITION_END) != 0) {
        ULOG_ERROR("Failed to erase flash");
        return -2;
    }

    ULOG_DEBUG("url_base: %s, count: %d", url_base, count);

    for(int i=0; i<count; i++) {

        snprintf(url_buf, sizeof(url_buf), "%s/%d", url_base, i);
        if(http_request(url_buf) != 0) {
            ULOG_ERROR("Failed to request URL: %s", url_buf);
            return -3;
        }

        int data_len = 0;
        if(base64_decode(resp_buf, 4096, data_buf, &data_len) < 0) {
            ULOG_ERROR("Failed to decode base64");
            return -4;
        }

        if(data_len != 3072) {
            ULOG_ERROR("Expected 3072 bytes after base64 decode, got %d", data_len);
            return -5;
        }

        uint32_t addr = DOWNLOAD_PARTITION_START + i * 3072;
        if(addr + 3072 > DOWNLOAD_PARTITION_END) {
            ULOG_ERROR("Download partition overflow");
            return -5;
        }

        if(flash_write(addr, data_buf, 3072) != 0) {
            ULOG_ERROR("Failed to write flash for URL: %s", url_buf);
            return -6;
        }

        extern int watchdog_feed();
        watchdog_feed();
    }

    if(flash_verify_download() != 0) {
        ULOG_ERROR("Failed to verify flash");
        return -7;
    }

    return 0;
}

int config_update(int count, const char* url_base) {
    char url_buf[128];
    if(strlen(url_base) + 10 > sizeof(url_buf)) {
        ULOG_ERROR("Base URL too long");
        return -1;
    }

    if(flash_erase((uint32_t)__config_start, (uint32_t)__config_end) != 0) {
        ULOG_ERROR("Failed to erase flash");
        return -2;
    }

    ULOG_DEBUG("url_base: %s, count: %d", url_base, count);
    for(int i=0; i<count; i++) {

        snprintf(url_buf, sizeof(url_buf), "%s/%d", url_base, i);
        if(http_request(url_buf) != 0) {
            ULOG_ERROR("Failed to request URL: %s", url_buf);
            return -3;
        }

        uint32_t addr = (uint32_t)__config_start + i * 4096;
        if(addr + 4096 >= (uint32_t)__config_end) {
            ULOG_ERROR("Config area overflow");
            return -5;
        }

        if(flash_write(addr, resp_buf, 4096) != 0) {
            ULOG_ERROR("Failed to write flash for URL: %s", url_buf);
            return -6;
        }

        extern int watchdog_feed();
        watchdog_feed();
    }

    return 0;
}


#include <hc32_ll.h>
#include <hc32_ll_efm.h>
#include <hc32f4a0.h>

struct ImageHeader {
    uint32_t magic;
    uint32_t size;
    uint32_t timestamp;
    uint32_t crc;
    uint32_t reserved[0x400/4 - 4];
};

#define EFM_SECTOR_SIZE (0x2000UL)


int32_t flash_erase(uint32_t from, uint32_t to) {
    int32_t ret = LL_OK;

    uint32_t start_sector = from / EFM_SECTOR_SIZE;
    uint32_t end_sector = (to - 1) / EFM_SECTOR_SIZE;

    int cs = DISABLE_INTERRUPT();

    int flag1, flag2;
    do {
        flag1 = EFM_GetStatus(EFM_FLAG_RDY);
        flag2 = EFM_GetStatus(EFM_FLAG_RDY1);
    } while ((SET != flag1) || (SET != flag2));
    
    // Enable register write access
    LL_PERIPH_WE(LL_PERIPH_EFM);
    
    // Enable EFM operation
    EFM_FWMC_Cmd(ENABLE);
    
    // Enable write access for the sectors to be erased
    EFM_SequenceSectorOperateCmd(start_sector, (uint16_t)(end_sector - start_sector + 1), ENABLE);
    
    // Erase each sector
    uint32_t sector;
    for (sector = start_sector; sector <= end_sector; sector++) {
        uint32_t sector_addr = EFM_SECTOR_ADDR(sector);
        ret = EFM_SectorErase(sector_addr);
        if (ret != LL_OK) {
            return ret;
        }
    }
    
    // Disable write access
    EFM_SequenceSectorOperateCmd(start_sector, (uint16_t)(end_sector - start_sector + 1), DISABLE);
    
    // Disable EFM operation
    EFM_FWMC_Cmd(DISABLE);
    
    // Protect registers
    LL_PERIPH_WP(LL_PERIPH_EFM);

    ENABLE_INTERRUPT(cs);
    
    return ret;
}

int32_t flash_write(uint32_t addr, const uint8_t *data, uint32_t size) {
    int32_t ret = LL_OK;

    // Validate parameters
    DDL_ASSERT((addr & (4UL - 1)) == 0); // Ensure address is aligned to 4 bytes
    DDL_ASSERT((size & (4UL - 1)) == 0); // Ensure size is a multiple of 4 bytes

    // Calculate sectors that will be written to
    uint32_t start_sector = addr / 0x2000;
    uint32_t end_sector = (addr + size - 1) / 0x2000;

    int cs = DISABLE_INTERRUPT();

    // Enable register write access
    LL_PERIPH_WE(LL_PERIPH_EFM);
    
    // Enable EFM operation
    EFM_FWMC_Cmd(ENABLE);
    
    // Enable write access for the sectors to be programmed
    EFM_SequenceSectorOperateCmd(start_sector, (uint16_t)(end_sector - start_sector + 1), ENABLE);
    
    // Use sequence programming for better performance
    ret = EFM_Program(addr, data, size);
    
    // Disable write access
    EFM_SequenceSectorOperateCmd(start_sector, (uint16_t)(end_sector - start_sector + 1), DISABLE);
    
    // Disable EFM operation
    EFM_FWMC_Cmd(DISABLE);
    
    // Protect registers
    LL_PERIPH_WP(LL_PERIPH_EFM);

    ENABLE_INTERRUPT(cs);
    
    return ret;
}

uint32_t crc32(const uint8_t *data, size_t length) {
    uint32_t crc = 0xFFFFFFFF;
    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ 0xEDB88320;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc ^ 0xFFFFFFFF;
}

int flash_verify_download() {

    struct ImageHeader *header = (struct ImageHeader *)DOWNLOAD_PARTITION_START;

    if (memcmp((const void *)&header->magic, (const void *)"XIOS", 4) != 0) {
        ULOG_ERROR("Invalid image magic");
        return -1;
    }

    uint32_t crc = crc32((const uint8_t *)DOWNLOAD_PARTITION_START + sizeof(struct ImageHeader), header->size);
    ULOG_INFO("Calculated CRC: 0x%08X, Expected CRC: 0x%08X", crc, header->crc);
    if (crc != header->crc) {
        ULOG_ERROR("CRC verification failed");
        return -1;
    }


    return 0;
}