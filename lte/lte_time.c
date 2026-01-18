#include <stdio.h>
#include <time.h>
#include <string.h>

#include <user_api.h>

#include <ulog.h>
#include "lte.h"

static int time_rst = CMD_CALL_ERROR;
static int time_ready = -1;
static char time_buf[64];

static void lte_time_resp_handler(int argc, char* argv[], void* priv) {
    if (argc < 2) {
        ULOG_ERROR("Invalid TIME response");
        time_rst = CMD_CALL_ERROR;
    } else {
        time_rst = CMD_CALL_OK;
        strncpy(time_buf, argv[1], sizeof(time_buf) - 1);
        time_buf[sizeof(time_buf) - 1] = '\0'; // Ensure null-termination
    }

    UserSemaphoreAbandon(time_ready);
}

int lte_time_sync(time_t* cur_time) {

    if(!cur_time) {
        ULOG_ERROR("Invalid time pointer");
        return -1;
    }
    struct tm time = {0};

    time_ready = UserSemaphoreCreate(0);

    if (time_ready < 0) {
        ULOG_ERROR("Failed to create time semaphore");
        return -1;
    }

    int ret;
    struct RespHandler time_handler = {
        .func = lte_time_resp_handler,
        .priv = NULL,
    };
    lte_resp_handler_register("QLTS", time_handler);

    ret = lte_cmd_call("AT+QLTS=2\r\n", AT_RESPONSE_DELAY, NULL);
    if(ret != CMD_CALL_OK) {
        ULOG_ERROR("Failed to set QLTS");
        return -1;
    }
    if(UserSemaphoreObtain(time_ready, 5000) < 0) {
        ULOG_ERROR("Timeout waiting for TIME response");
        lte_resp_handler_unregister("QLTS");
        UserSemaphoreDelete(time_ready);
        return -1;
    }
    if(time_rst != CMD_CALL_OK) {
        ULOG_ERROR("Failed to get TIME response");
        lte_resp_handler_unregister("QLTS");
        UserSemaphoreDelete(time_ready);
        return -1;
    }
    
    int  year, month, day, hour, minute, second, timezone;
    if (sscanf(time_buf, "%d/%d/%d,%d:%d:%d%d", &year, &month, &day, &hour, &minute, &second, &timezone) != 7) {
        ULOG_ERROR("Failed to parse TIME response: %s", time_buf);
        lte_resp_handler_unregister("QLTS");
        UserSemaphoreDelete(time_ready);
        return -1;
    }
    
    hour += timezone * 15 / 60;
    if(hour > 23) {
        hour -= 24;
        day += 1;
    } else if(hour < 0) {
        hour += 24;
        day -= 1;
    }
    
    time.tm_year = year - 1900; // tm_year is years since 1900
    time.tm_mon = month - 1; // tm_mon is 0-11
    time.tm_mday = day;
    time.tm_hour = hour;
    time.tm_min = minute;
    time.tm_sec = second;
    time.tm_isdst = -1; // Let the system determine if DST is in effect
    
    *cur_time = mktime(&time);

    lte_resp_handler_unregister("QLTS");
    UserSemaphoreDelete(time_ready);
    return 0;
}