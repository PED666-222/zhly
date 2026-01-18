/*
 * Copyright (c) 2020 AIIT XUOS Lab
 * XiUOS is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan PSL v2.
 * You may obtain a copy of Mulan PSL v2 at:
 *        http://license.coscl.org.cn/MulanPSL2
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
 * EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
 * MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 * See the Mulan PSL v2 for more details.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include <user_api.h>

#include <device.h>

#include <ulog.h>
#include "lte/lte.h"
#include "modbus/nanomodbus.h"
#include "rdea_app.h"
#include "global.h"

int main(void)
{
    extern void logger_register_default(ulog_level_t level);
    logger_register_default(ULOG_DEBUG_LEVEL);

    watchdog_start();

    if (lte_init() < 0)
    {
        ULOG_ERROR("LTE initialization failed");
        return -1;
    }

    extern int server_init(void);
    if(server_init() < 0) {
        ULOG_ERROR("Server initialization failed");
        return -1;
    }

    if(modbus_init() < 0) {
        ULOG_ERROR("Modbus initialization failed");
        return -1;
    }

    extern int date_send_init(void);
    if(date_send_init() < 0) {
        ULOG_ERROR("date_send initialization failed");
        return -1;
    }      
    // if(system_time_init() < 0) {
    //     ULOG_ERROR("System time initialization failed");
    //     return -1;
    // }

    // task_start();
    return 0;
}
// int cppmain(void);