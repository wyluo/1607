/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifdef SPA_AUDIO_SEC
#include <string.h>
#include <stdbool.h>
#include <stdio.h>
#include <assert.h>
#include "hal_codec.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "crc32_c.h"
#include "cmsis.h"

#include "hal_trace.h"
#include "app_trace_rx.h"

#include "../sec/tz_audio_process.h"
#include "../sec/ree_audio_process.h"

typedef void (*app_spa_tz_tests_function_handle_with_param) (const char* cmdParam, uint32_t cmdParamLen);

typedef struct
{
    const char* string;
    app_spa_tz_tests_function_handle_with_param function;
} APP_SPA_TZ_TESTS_HANDLE_WITH_PARAM_T;

static void app_tz_audio_process_demo_func_enable_disable(const char* cmd, uint32_t cmd_len)
{
    int enable_disable = 0;

    if (1 != sscanf(cmd, "%d", &enable_disable))
    {
        TRACE(1,"%s invalid param %s", __func__, cmd);
        return;
    }

    TRACE(1,"%s len %d param[0]: 0x%02x 0x%02x",__func__,cmd_len,cmd[0],enable_disable);
    tz_audio_process_demo_func_enable_disable(enable_disable);
}

static void app_ree_audio_process_demo_func_enable_disable(const char* cmd, uint32_t cmd_len)
{
    int enable_disable = 0;

    if (1 != sscanf(cmd, "%d", &enable_disable))
    {
        TRACE(1,"%s invalid param %s", __func__, cmd);
        return;
    }

    TRACE(1,"%s len %d param[0]: 0x%02x 0x%02x",__func__,cmd_len,cmd[0],enable_disable);
    ree_audio_test_demo_enable_disable(enable_disable);
}

static const APP_SPA_TZ_TESTS_HANDLE_WITH_PARAM_T app_tz_test_cmd_handle_p[]=
{
    {"tz_demo_func_enable_disable",app_tz_audio_process_demo_func_enable_disable},
    {"ree_demo_func_enable_disable",app_ree_audio_process_demo_func_enable_disable},
};

static uint32_t app_spa_tz_tests_callback(unsigned char *buf, unsigned int length)
{
    // Check len
    TRACE(0, "[%s] cmd: %s", __func__, buf);
    int cmd_count;
    uint8_t cmd_number;
    char *para_addr=NULL;
    unsigned int para_len=0;

    cmd_number = ARRAY_SIZE(app_tz_test_cmd_handle_p);
    for (cmd_count = 0; cmd_count < cmd_number; cmd_count++)
    {
        if ((strncmp((char*)buf, app_tz_test_cmd_handle_p[cmd_count].string,
                strlen(app_tz_test_cmd_handle_p[cmd_count].string)) == 0) ||
                strstr(app_tz_test_cmd_handle_p[cmd_count].string, (char*)buf))
        {
            para_addr = strstr((char*)buf, "|");
            if(para_addr != NULL)
            {
                para_addr++;
                para_len = length - (para_addr - (char *)buf);
            }

            app_tz_test_cmd_handle_p[cmd_count].function(para_addr, para_len);
            break;
        }
    }

    if (cmd_count >= cmd_number)
    {
        TRACE(0,"bt host not found,cmd=%s", buf);
    }

    return 0;
}

void app_spa_tz_tests_init(void)
{
#ifdef APP_TRACE_RX_ENABLE
    TRACE(0, "%s", __FUNCTION__);
    app_trace_rx_register("SPA_TZ_TEST", app_spa_tz_tests_callback);
#endif
}

#endif
