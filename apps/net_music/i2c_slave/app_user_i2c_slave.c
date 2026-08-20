/***************************************************************************
*
* Copyright 2015-2024 BES.
* All rights reserved. All unpublished rights reserved.
*
* No part of this work may be used or reproduced in any form or by any
* means, or stored in a database or retrieval system, without prior written
* permission of BES.
*
* Use of this work is governed by a license granted by BES.
* This work contains confidential and proprietary information of
* BES. which is protected by copyright, trade secret,
* trademark and other intellectual property rights.
*
****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "i2c_trace.h"
#include "i2c_slave_api.h"
#include "eshell.h"
#include "app_i2c_slave_oh1.h"

#ifndef CHECK_RET_BREAK
#define eprt(fmt, args...) TRACE(0, "Err:" fmt, ##args);
#define wprt(fmt, args...) TRACE(0, "Wrn:" fmt, ##args);
#define iprt(fmt, args...) TRACE(0, fmt, ##args);
#define dprt(fmt, args...) TRACE(0, fmt, ##args);
#define CHECK_RET_BREAK(cond, fmt, args...) if(cond){ eprt(fmt, ##args); break;}
#define CHECK_RET_BREAK_I(cond, fmt, args...) if(cond){ iprt(fmt, ##args); break;}
#define CHECK_RET_RETURN(cond, ret, fmt, args...) if(cond){ eprt(fmt, ##args); return ret;}
#define CHECK_RET_RETURN_NULL(cond, fmt, args...) if(cond){ eprt(fmt, ##args); return;}
#endif


static int i2c_slave_inited = 0;

/* Changes can be made by the user according to the actual situation. */
/* =============================== For User Start ===================================== */
#ifndef APP_I2C_INDEX
#define APP_I2C_INDEX                  (0) /* 0,1 */
#endif

// static char* tx_data = "i2c_slave";

static void i2c_slave_writable_process(uint32_t reg_addr, void** buf, uint32_t* len)
{
    dprt("reg_addr:%x", reg_addr);
    app_user_i2c_slave_oh1_writable_process(reg_addr, buf, len);
}

static void i2c_slave_rx_process(void* buf, uint32_t len)
{
    i2c_slave_hex_dump("user-rx", buf, len);
    app_user_i2c_slave_oh1_process_rx_data(buf, len);
}

static void i2c_slave_tx_process(void* buf, uint32_t len)
{
    app_user_i2c_slave_oh1_process_tx_data(buf, len);
}
/* =============================== For User End ===================================== */


void app_user_i2c_slave_release(void)
{
    i2c_slave_release();
    i2c_slave_inited = 0;
}

static uint8_t i2c_slave_rx_buffer[1024];
int app_user_i2c_slave_init(void)
{
    int ret = -1;
    do {
        if (i2c_slave_inited) { return 0; }
        i2c_slave_cfg_t cfg = {
            .id = APP_I2C_INDEX,
            .rx_buffer = i2c_slave_rx_buffer,
            .rx_size = sizeof(i2c_slave_rx_buffer),
        };
        ret = i2c_slave_init(&cfg);
        CHECK_RET_BREAK(ret != 0, "i2c_slave_init");
        i2c_slave_set_rx_callback(i2c_slave_rx_process);
        i2c_slave_set_tx_callback(i2c_slave_tx_process);
        i2c_slave_set_writable_callback(i2c_slave_writable_process);
        i2c_slave_inited = 1;
        return 0;
    } while(0);
    return ret;
}
