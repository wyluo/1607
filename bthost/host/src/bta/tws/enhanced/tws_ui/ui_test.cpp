/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#include "ui_test.h"

#include "if.h"
#include "internal.h"

#include "app_key.h"
#include "app_trace_rx.h"
#include "bt_service_thread.h"

#include "app_bt.h"
#include "bts_bt_conn.h"
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_core_if.h"
#include "bta_tws_ux_api.h"

#if BLE_AUDIO_ENABLED
#include "bes_gap_api.h"
#include "nvrecord_ble.h"
#endif // BLE_AUDIO_ENABLED

static bool str2bdaddr(const char* p, uint32_t len, struct bdaddr_t *out_addr)
{
    int bytes[BTIF_BD_ADDR_SIZE] = {0};

    if (len < 17)
    {
        LOG_I("test: %s unexpected len %d", p, len);
        return false;
    }

    if (BTIF_BD_ADDR_SIZE != sscanf(p, "%x:%x:%x:%x:%x:%x", bytes + 0, bytes + 1, bytes + 2, bytes + 3, bytes + 4, bytes + 5))
    {
        LOG_I("test: %s parse fail", p);
        return false;
    }

    bt_bdaddr_t addr =
    {{
        (uint8_t)(bytes[0] & 0xff),
        (uint8_t)(bytes[1] & 0xff),
        (uint8_t)(bytes[2] & 0xff),
        (uint8_t)(bytes[3] & 0xff),
        (uint8_t)(bytes[4] & 0xff),
        (uint8_t)(bytes[5] & 0xff),
    }};

    *out_addr = addr;

    return true;
}

static void cmd_enter_pairing(const char* p, uint32_t p_len)
{
    preview_ui_request_access_mode(NULL, ACCESS_PAIRING);
}

static void cmd_exit_pairing(const char* p, uint32_t p_len)
{
    preview_ui_request_access_mode(NULL, ACCESS_GENERAL);
}

static void cmd_add_bt_device_soft(const char* p, uint32_t p_len)
{
    struct bdaddr_t addr;
    memset(&addr, 0, sizeof(addr));

    if (!str2bdaddr(p, p_len, &addr))
    {
        return;
    }

    preview_ui_request_add_device_soft(NULL, &addr, DEVICE_BT, 0, 4, 0);
}

static void cmd_add_bt_device_hard(const char* p, uint32_t p_len)
{
    struct bdaddr_t addr;
    memset(&addr, 0, sizeof(addr));

    if (!str2bdaddr(p, p_len, &addr))
    {
        return;
    }

    preview_ui_request_add_device_hard(NULL, &addr, DEVICE_BT, 0, 4, 0);
}

static void cmd_add_lea_device_soft(const char* p, uint32_t p_len)
{
    struct bdaddr_t addr;
    memset(&addr, 0, sizeof(addr));

    if (!str2bdaddr(p, p_len, &addr))
    {
        return;
    }

    preview_ui_request_add_device_soft(NULL, &addr, DEVICE_LEA, 0, 0, 32);
}

static void cmd_add_lea_device_hard(const char* p, uint32_t p_len)
{
    struct bdaddr_t addr;
    memset(&addr, 0, sizeof(addr));

    if (!str2bdaddr(p, p_len, &addr))
    {
        return;
    }

    preview_ui_request_add_device_hard(NULL, &addr, DEVICE_LEA, 0, 0, 32);
}

static void cmd_remove_device(const char* p, uint32_t p_len)
{
    struct bdaddr_t addr;
    memset(&addr, 0, sizeof(addr));

    if (!str2bdaddr(p, p_len, &addr))
    {
        return;
    }

    preview_ui_request_remove_device(NULL, &addr, 1, 0xff);
}

static void cmd_remove_bond(const char* p, uint32_t p_len)
{
    struct bdaddr_t addr;
    memset(&addr, 0, sizeof(addr));

    if (!str2bdaddr(p, p_len, &addr))
    {
        return;
    }

    preview_ui_request_remove_bond(NULL, &addr, 1);
}

static void cmd_remove_tws(const char* p, uint32_t p_len)
{
    preview_ui_request_remove_tws(NULL);
}

static void cmd_touch_device(const char* p, uint32_t p_len)
{
    struct bdaddr_t addr;
    memset(&addr, 0, sizeof(addr));

    if (!str2bdaddr(p, p_len, &addr))
    {
        return;
    }

    preview_ui_request_touch_device(NULL, &addr);
}

static void cmd_prefer_device(const char* p, uint32_t p_len)
{
    struct bdaddr_t addr;
    memset(&addr, 0, sizeof(addr));

    if (!str2bdaddr(p, p_len, &addr))
    {
        return;
    }

    preview_ui_request_prefer_device(NULL, &addr);
}

static void cmd_block_page(const char* p, uint32_t p_len)
{
    preivew_ui_set_block_page(true);
}

static void cmd_enable_page(const char* p, uint32_t p_len)
{
    preivew_ui_set_block_page(false);
}

static void cmd_set_preempt_when_streaming(const char* p, uint32_t p_len)
{
    preivew_ui_set_preempt_when_streaming_for_bt(true, true);
}

static void cmd_unset_preempt_when_streaming(const char* p, uint32_t p_len)
{
    preivew_ui_set_preempt_when_streaming_for_bt(false, false);
}

static void cmd_print_lowest_priority(const char* p, uint32_t p_len)
{
    auto ui_summary = preview_ui_peek_summary();
    LOG_I("test: lowest_priority %s", bdaddr2sstr(&ui_summary->lowest_priority));
}

static void cmd_dbg_disc_tws(const char* p, uint32_t p_len)
{
    btif_remote_device_t *remdev = app_bt_get_remote_dev_by_handle(bts_tws_conn_get_tws_acl_handle());
    app_bt_call_func_in_bt_thread((uint32_t)remdev, 0, 0, 0, (uint32_t)bts_bt_sink_conn_disconnect_connection);
}

struct cmd_table_item_t
{
    const char* string;
    void (*cmd_function)(const char* p, uint32_t p_len);
};

static const struct cmd_table_item_t cmd_table[] =
{
    { "enter_pairing", cmd_enter_pairing },
    { "exit_pairing", cmd_exit_pairing },
    { "add_bt_device_soft", cmd_add_bt_device_soft },
    { "add_bt_device_hard", cmd_add_bt_device_hard },
    { "add_lea_device_soft", cmd_add_lea_device_soft },
    { "add_lea_device_hard", cmd_add_lea_device_hard },
    { "remove_device", cmd_remove_device },
    { "remove_bond", cmd_remove_bond },
    { "remove_tws", cmd_remove_tws },
    { "touch_device", cmd_touch_device },
    { "prefer_device", cmd_prefer_device },
    { "block_page", cmd_block_page },
    { "enable_page", cmd_enable_page },
    { "set_preempt_when_streaming", cmd_set_preempt_when_streaming },
    { "unset_preempt_when_streaming", cmd_unset_preempt_when_streaming },
    { "print_lowest_priority", cmd_print_lowest_priority },

    { "dbg_disc_tws", cmd_dbg_disc_tws },
};

static unsigned int cmd_callback(unsigned char *buf, unsigned int len)
{
    LOG_I("test: %s", buf);

    constexpr uint8_t ITEM_NUM = sizeof(cmd_table) / sizeof(struct cmd_table_item_t);
    int index = 0;

    for (; index < ITEM_NUM; ++index)
    {
        if ((strncmp((char*)buf, cmd_table[index].string, strlen(cmd_table[index].string)) == 0) ||
             strstr(cmd_table[index].string, (char*)buf))
        {
            unsigned int p_len = 0;
            char *p = strstr((char*)buf, "|");
            if(p != NULL)
            {
                ++p;
                p_len = len - (p - (char *)buf);
            }

            cmd_table[index].cmd_function(p, p_len);
            break;
        }
    }

    if (ITEM_NUM == index)
    {
        LOG_I("test: %s not found", __func__);
    }

    return 0;
}

void preview_ui_test_init()
{
    app_trace_rx_register("pui", cmd_callback);
}
