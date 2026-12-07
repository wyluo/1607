/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "app_trace_rx.h"
#include "app_utils.h"
#include "rm_ctrl_bis.h"
#include "rm_ctrl_acl.h"

typedef struct
{
    const char *string;
    void (*function)(const char* BufPtr, uint32_t BufLen);
} app_rm_ctrl_cmd_handle_t;

static void start_adv(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_bis_start_adv();
}

static void stop_adv(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_bis_stop_adv();
}

static void start_pa(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_bis_start_pa();
}

static void stop_pa(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_bis_stop_pa();
}

static void start_pawr(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_bis_start_pawr();
}

static void stop_pawr(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_bis_stop_pawr();
}

static void bis_send(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_bis_send_data();
}

static void start_sync(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_start_sync();
}

static void stop_sync_pawr(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_stop_sync_pawr();
}

static void stop_sync_pa(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_stop_sync_pa();
}

static void start_acl_adv(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_acl_start_adv();
}

static void start_acl_scan(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_acl_start_scan();
}

static void acl_send(const char* BufPtr, uint32_t BufLen)
{
    rm_ctrl_acl_send_data();
}

static const app_rm_ctrl_cmd_handle_t app_rm_ctrl_cmd_table[] =
{
    { "start_adv", start_adv },
    { "stop_adv", stop_adv },
    { "start_pa", start_pa },
    { "stop_pa", stop_pa },
    { "start_pawr", start_pawr },
    { "stop_pawr", stop_pawr },
    { "bis_send", bis_send },
    { "start_sync", start_sync },
    { "stop_sync_pawr", stop_sync_pawr },
    { "stop_sync_pa", stop_sync_pa },
    { "start_acl_adv", start_acl_adv },
    { "start_acl_scan", start_acl_scan },
    { "acl_send", acl_send },
};

uint32_t app_rm_ctrl_cmd_handler(unsigned char *buf, unsigned int length)
{
    char *para_addr = NULL;
    unsigned int para_len = 0;
    uint8_t found = 0;
    const char *table_str;
    const char *pipe_pos;
    size_t name_len;
    char c;

    TRACE(1, "cmd: %s", buf);

    while (length > 0 && (buf[length - 1] == '\r' || buf[length - 1] == '\n'))
    {
        buf[length - 1] = '\0';
        length--;
    }

    for (uint32_t i = 0; i < ARRAY_SIZE(app_rm_ctrl_cmd_table); i++)
    {
        table_str = app_rm_ctrl_cmd_table[i].string;

        pipe_pos = strchr(table_str, '|');
        name_len = pipe_pos ? (size_t)(pipe_pos - table_str) : strlen(table_str);

        if (strncmp((char *)buf, table_str, name_len) == 0)
        {
            c = ((char *)buf)[name_len];
            if (c == '\0' || c == ' ' || c == '\t' || c == '|')
            {
                para_addr = (char *)buf + name_len;
                while (*para_addr == ' ' || *para_addr == '\t' || *para_addr == '|')
                {
                    para_addr++;
                }
                if (*para_addr == '\0')
                {
                    para_addr = NULL;
                    para_len = 0;
                }
                else
                {
                    para_len = length - (para_addr - (char *)buf);
                }

                app_rm_ctrl_cmd_table[i].function(para_addr, para_len);
                found = 1;
                break;
            }
        }
    }

    if (!found)
    {
        TRACE(0, "ERROR:can not find handle function");
    }

    return 0;
}

void app_rm_ctrl_test_init(void)
{
    app_sysfreq_req(APP_SYSFREQ_USER_MCPP, APP_SYSFREQ_104M);

#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_register("RM_CTRL", app_rm_ctrl_cmd_handler);
#endif
}

void app_rm_ctrl_test_deinit(void)
{
#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_deregister("RM_CTRL");
#endif
}
