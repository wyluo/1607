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
 * @brief ull_trans_test application.
 *
 ****************************************************************************/

#ifdef ULL_TRANSPORT
/****************************** header include ********************************/
#include "app_trace_rx.h"
#include "bt_drv_reg_op.h"
#include "hci_i.h"
#include "heap_api.h"

#ifdef ULL_BIS_SUPPORT
#include "app_ull_bis.h"
#endif

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/

/*****************************  type defination ********************************/
typedef struct
{
    const char *string;
    void (*function)(const char* BufPtr, uint32_t BufLen);
} app_ull_trans_cmd_handle_t;
/*****************************  variable defination *****************************/

/*****************************  function declaration ****************************/
#ifdef ULL_BIS_SUPPORT
static void ull_bis_source_open_cmd_handler(const char* param, uint32_t len)
{
    struct ull_bis_stream_cfg_t cfg = {0};
    if (param && len)
    {
        int matched = sscanf(param, "%u %u %u %u %u %u", &cfg.frame_us, &cfg.mic_chn_num,
                             &cfg.irc, &cfg.hb_en, &cfg.rate, &cfg.hdt_e);
        if (matched < 6)
        {
            TRACE(1, "[ull_bis_source] only %d/6 params parsed, missing fields use defaults "
                     "(order: frame_us mic_chn_num irc hb_en rate hdte)", matched);
        }
    }
    ull_bis_open(ULL_BIS_SOURCE, &cfg);
}

static void ull_bis_sink_open_cmd_handler(const char* param, uint32_t len)
{
    struct ull_bis_stream_cfg_t cfg = {0};
    if (param && len)
    {
        int matched = sscanf(param, "%u %u %u %u %u %u", &cfg.frame_us, &cfg.mic_chn_num,
                             &cfg.irc, &cfg.hb_en, &cfg.rate, &cfg.hdt_e);
        if (matched < 6)
        {
            TRACE(1, "[ull_bis_sink] only %d/6 params parsed, missing fields use defaults "
                     "(order: frame_us mic_chn_num irc hb_en rate hdte)", matched);
        }
    }
    ull_bis_open(ULL_BIS_SINK, &cfg);
}

static void ull_bis_metrics_cmd_handler(const char* param, uint32_t len)
{
    // Control the ULL BIS ISO quality report (metrics): over a window of
    // evt_cnt BIG events the controller reports the CRC-error count and the
    // actual lost-packet count. Sink side only; disabled by default.
    // Usage: ull_bis_metrics <enable> [evt_cnt]
    //   enable  : 1 = on, 0 = off
    //   evt_cnt : optional stats-window span in BIG events (e.g. 1000),
    //             omit or 0 to keep the current/default span.
    uint32_t enable = 0;
    uint32_t evt_cnt = 0;
    if (param && len)
    {
        int matched = sscanf(param, "%u %u", &enable, &evt_cnt);
        if (matched < 1)
        {
            TRACE(0, "[ull_bis_metrics] usage: ull_bis_metrics <enable> [evt_cnt]");
            return;
        }
    }
    else
    {
        TRACE(0, "[ull_bis_metrics] usage: ull_bis_metrics <enable> [evt_cnt]");
        return;
    }
    ull_bis_set_iso_quality_report(enable != 0, (uint16_t)evt_cnt);
}

static void ull_bis_terminate_cmd_handler(const char* param, uint32_t len)
{
    ull_bis_terminate_big(HCI_ERR_CONN_TERM_USER_REQ);
}
#endif

static const app_ull_trans_cmd_handle_t app_ull_trans_cmd_table[] =
{
#ifdef ULL_BIS_SUPPORT
    {"ull_source_open",     ull_bis_source_open_cmd_handler},
    {"ull_sink_open",       ull_bis_sink_open_cmd_handler},
    {"ull_bis_metrics",     ull_bis_metrics_cmd_handler},
    {"ull_bis_terminate",   ull_bis_terminate_cmd_handler},
#endif
};

uint32_t app_ull_trans_cmd_handler(unsigned char *buf, unsigned int length)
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

    for (uint32_t i = 0; i < ARRAY_SIZE(app_ull_trans_cmd_table); i++)
    {
        table_str = app_ull_trans_cmd_table[i].string;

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

                app_ull_trans_cmd_table[i].function(para_addr, para_len);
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

void app_ull_trans_test_init(void)
{
#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_register("ULL_TRANS", app_ull_trans_cmd_handler);
#endif
}

void app_ull_trans_test_deinit(void)
{
#ifdef APP_TRACE_RX_ENABLE
    app_trace_rx_deregister("ULL_TRANS");
#endif
}

#endif
