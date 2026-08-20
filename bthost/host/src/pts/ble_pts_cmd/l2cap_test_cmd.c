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

/*
 * BLE PTS L2CAP test commands
 * Migrated from bthost/host/src/adapter/test/app_ble_test.cpp
 * Only calls interfaces from bthost/host/src/stack/
 */

#include "app_pts_bthost.h"
#include "gap_service.h"
#include "gap_i.h"
#include "l2cap_service.h"
#include "bt_common_define.h"
#include "bthost_logger.h"

#ifndef BLE_ONLY_ENABLED
#include "l2cap_i.h"
#endif

#if defined(BQB_PROFILE_TEST)

/* -------------------------------------------------------------------------
 * Local hex parse helper
 * ------------------------------------------------------------------------- */

static int pts_l2cap_scan_hex(const char **pp, const char *end, uint8_t *out, int n)
{
    int parsed = 0;
    while (parsed < n && *pp < end)
    {
        while (*pp < end && (**pp == ' ' || **pp == '\t' || **pp == ','))
        {
            (*pp)++;
        }
        if (*pp + 1 >= end)
        {
            break;
        }
        uint8_t hi = **pp;
        uint8_t lo = *(*pp + 1);
        if (hi >= '0' && hi <= '9')
        {
            hi -= '0';
        }
        else if (hi >= 'a' && hi <= 'f')
        {
            hi -= 'a' - 10;
        }
        else if (hi >= 'A' && hi <= 'F')
        {
            hi -= 'A' - 10;
        }
        else
        {
            break;
        }
        if (lo >= '0' && lo <= '9')
        {
            lo -= '0';
        }
        else if (lo >= 'a' && lo <= 'f')
        {
            lo -= 'a' - 10;
        }
        else if (lo >= 'A' && lo <= 'F')
        {
            lo -= 'A' - 10;
        }
        else
        {
            break;
        }
        out[parsed++] = (hi << 4) | lo;
        *pp += 2;
    }
    return parsed;
}

/* -------------------------------------------------------------------------
 * BLE CoC state
 * ------------------------------------------------------------------------- */

static uint32_t g_l2cap_coc_l2cap_handle = 0;
static uint16_t g_l2cap_coc_connhdl = 0;

/* -------------------------------------------------------------------------
 * BLE CoC callback
 * ------------------------------------------------------------------------- */

static int pts_l2cap_callback(uintptr_t connhdl, bt_l2cap_event_t event, bt_l2cap_callback_param_t param)
{
    switch (event)
    {
        case BT_L2CAP_EVENT_OPENED:
            g_l2cap_coc_connhdl = (uint16_t)connhdl;
            g_l2cap_coc_l2cap_handle = param.opened->l2cap_handle;
            DEBUG_INFO(0, "l2cap opened connhdl %04x hdl %08x",
                       (unsigned)connhdl, (unsigned)param.opened->l2cap_handle);
            break;
        case BT_L2CAP_EVENT_CLOSED:
            DEBUG_INFO(0, "l2cap closed connhdl %04x err %02x",
                       (unsigned)connhdl,
                       param.closed ? (unsigned)param.closed->error_code : 0);
            if (g_l2cap_coc_connhdl == (uint16_t)connhdl)
            {
                g_l2cap_coc_l2cap_handle = 0;
                g_l2cap_coc_connhdl = 0;
            }
            break;
        case BT_L2CAP_EVENT_RX_DATA:
            DEBUG_INFO(0, "l2cap rx connhdl %04x hdl %08x",
                       (unsigned)connhdl,
                       param.rx_data ? (unsigned)param.rx_data->l2cap_handle : 0);
            break;
        case BT_L2CAP_EVENT_ACCEPT:
            DEBUG_INFO(0, "l2cap accept connhdl %04x psm %04x",
                       (unsigned)param.accept->conn_handle,
                       (unsigned)param.accept->remote_req_psm);
            return 1;
        default:
            break;
    }
    return 0;
}

/* -------------------------------------------------------------------------
 * Command: ble_set_l2cap_test  param: <l2cap_test:1B>
 * Migrated from app_ble_set_l2cap_test (app_ble_test.cpp:5145)
 * ------------------------------------------------------------------------- */

static void pts_l2cap_set_test(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t l2cap_test = 0;
    if (pts_l2cap_scan_hex(&param, pend, &l2cap_test, 1) != 1)
    {
        return;
    }
    gap_pts_set_ble_l2cap_test(l2cap_test);
}

/* -------------------------------------------------------------------------
 * Command: l2cap_create_port  param: <local_psm:2B>
 * Register a BLE CoC PSM with the stack callback.
 * ------------------------------------------------------------------------- */

static void pts_l2cap_create_port(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t psm_be[2] = {0};
    if (pts_l2cap_scan_hex(&param, pend, psm_be, 2) != 2)
    {
        return;
    }
    uint16_t local_psm = CO_COMBINE_UINT16_BE(psm_be);
    bt_l2cap_create_port(local_psm, pts_l2cap_callback);
}

/* -------------------------------------------------------------------------
 * Command: l2cap_set_rx_expected  param: <local_psm:2B> <rx_mtu:2B> <rx_mps:2B> <init_credits:2B> <credit_step:2B>
 * ------------------------------------------------------------------------- */

static void pts_l2cap_set_rx_expected(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t psm_be[2] = {0};
    uint8_t mtu_be[2] = {0};
    uint8_t mps_be[2] = {0};
    uint8_t cred_be[2] = {0};
    uint8_t step_be[2] = {0};
    if (pts_l2cap_scan_hex(&param, pend, psm_be, 2) != 2)
    {
        return;
    }
    if (pts_l2cap_scan_hex(&param, pend, mtu_be, 2) != 2)
    {
        return;
    }
    if (pts_l2cap_scan_hex(&param, pend, mps_be, 2) != 2)
    {
        return;
    }
    if (pts_l2cap_scan_hex(&param, pend, cred_be, 2) != 2)
    {
        return;
    }
    if (pts_l2cap_scan_hex(&param, pend, step_be, 2) != 2)
    {
        return;
    }
    uint16_t local_psm   = CO_COMBINE_UINT16_BE(psm_be);
    uint16_t rx_mtu      = CO_COMBINE_UINT16_BE(mtu_be);
    uint16_t rx_mps      = CO_COMBINE_UINT16_BE(mps_be);
    uint16_t init_credits = CO_COMBINE_UINT16_BE(cred_be);
    uint16_t credit_step  = CO_COMBINE_UINT16_BE(step_be);
    bt_l2cap_set_rx_expected(local_psm, rx_mtu, rx_mps, init_credits, credit_step);
}

/* -------------------------------------------------------------------------
 * Command: l2cap_listen  param: <local_psm:2B>
 * ------------------------------------------------------------------------- */

static void pts_l2cap_listen(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t psm_be[2] = {0};
    if (pts_l2cap_scan_hex(&param, pend, psm_be, 2) != 2)
    {
        return;
    }
    uint16_t local_psm = CO_COMBINE_UINT16_BE(psm_be);
    bt_l2cap_channel_listen(local_psm);
}

/* -------------------------------------------------------------------------
 * Command: l2cap_coc_connect  param: <conidx:1B> <local_spsm:2B>
 * Initiate a BLE LE CoC connection.
 * ------------------------------------------------------------------------- */

static void pts_l2cap_coc_connect(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t conidx = 0;
    uint8_t spsm_be[2] = {0};
    if (pts_l2cap_scan_hex(&param, pend, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_l2cap_scan_hex(&param, pend, spsm_be, 2) != 2)
    {
        return;
    }
    uint16_t connhdl   = gap_zero_based_ble_conidx_as_hdl(conidx);
    uint16_t local_spsm = CO_COMBINE_UINT16_BE(spsm_be);
    bt_l2cap_le_coc_connect(connhdl, local_spsm);
}

/* -------------------------------------------------------------------------
 * Command: l2cap_send_packet  param: <l2cap_handle:4B> <data:NB>
 * Send data over a BLE CoC channel.
 * ------------------------------------------------------------------------- */

static void pts_l2cap_send_packet(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t hdl_le[4] = {0};
    uint8_t data[64] = {0};
    if (pts_l2cap_scan_hex(&param, pend, hdl_le, 4) != 4)
    {
        return;
    }
    uint32_t l2cap_handle = CO_COMBINE_UINT32_LE(hdl_le);
    int data_len = pts_l2cap_scan_hex(&param, pend, data, (int)sizeof(data));
    if (data_len <= 0)
    {
        return;
    }
    bt_l2cap_send_packet(g_l2cap_coc_connhdl, l2cap_handle, data, (uint16_t)data_len, NULL);
}

/* -------------------------------------------------------------------------
 * Command: l2cap_disconnect  param: <l2cap_handle:4B> <reason:1B>
 * Disconnect a BLE CoC channel.
 * ------------------------------------------------------------------------- */

static void pts_l2cap_disconnect(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t hdl_le[4] = {0};
    uint8_t reason = 0;
    if (pts_l2cap_scan_hex(&param, pend, hdl_le, 4) != 4)
    {
        return;
    }
    if (pts_l2cap_scan_hex(&param, pend, &reason, 1) != 1)
    {
        return;
    }
    uint32_t l2cap_handle = CO_COMBINE_UINT32_LE(hdl_le);
    bt_l2cap_channel_disconnect(l2cap_handle, reason);
}

/* -------------------------------------------------------------------------
 * Command: l2cap_remove_port  param: <local_psm:2B>
 * ------------------------------------------------------------------------- */

static void pts_l2cap_remove_port(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t psm_be[2] = {0};
    if (pts_l2cap_scan_hex(&param, pend, psm_be, 2) != 2)
    {
        return;
    }
    uint16_t local_psm = CO_COMBINE_UINT16_BE(psm_be);
    bt_l2cap_remove_port(local_psm);
}

/* -------------------------------------------------------------------------
 * BR/EDR L2CAP: l2cap_close_or_send
 * Guarded by #ifndef BLE_ONLY_ENABLED — uses l2cap_i.h internals.
 * Migrated from bt_l2cap_close_or_send_data (app_ble_test.cpp:3203)
 * param: <conidx:1B> <dcid:2B> <data_len:1B> [<is_echo:1B> <data:data_len B>]
 * If data_len==0: close channel. If is_echo: send echo request. Else: send data.
 * ------------------------------------------------------------------------- */

#ifndef BLE_ONLY_ENABLED
static void pts_l2cap_close_or_send(const char *param, uint32_t param_len)
{
    const char *pend = param + param_len;
    uint8_t conidx = 0;
    uint8_t dcid_be[2] = {0};
    uint8_t data_len = 0;
    uint8_t is_echo_data = 0;
    uint8_t data[16] = {0};
    uint16_t dcid = 0;

    if (pts_l2cap_scan_hex(&param, pend, &conidx, 1) != 1)
    {
        return;
    }
    if (pts_l2cap_scan_hex(&param, pend, dcid_be, 2) != 2)
    {
        return;
    }
    if (pts_l2cap_scan_hex(&param, pend, &data_len, 1) != 1)
    {
        return;
    }

    if (data_len)
    {
        if (pts_l2cap_scan_hex(&param, pend, &is_echo_data, 1) != 1)
        {
            return;
        }
        if (data_len <= 16)
        {
            if (pts_l2cap_scan_hex(&param, pend, data, data_len) != data_len)
            {
                return;
            }
        }
    }

    dcid = CO_COMBINE_UINT16_BE(dcid_be);

    uint16_t connhdl = gap_zero_based_ble_conidx_as_hdl(conidx);
    l2cap_conn_t *l2cap_conn = l2cap_conn_search_by_handle(connhdl);
    if (l2cap_conn == NULL)
    {
        DEBUG_INFO(0, "invalid bt connhdl %04x", connhdl);
        return;
    }

    l2cap_channel_t *chan = l2cap_channel_search_dcid(l2cap_conn, dcid);
    if (chan == NULL)
    {
        DEBUG_INFO(0, "invalid l2cap dcid %04x", dcid);
        return;
    }

    if (data_len)
    {
        if (is_echo_data)
        {
            l2cap_send_echo_req(l2cap_conn->device_id, l2cap_conn, data_len, data, NULL);
        }
        else
        {
            l2cap_send_data(chan->l2cap_handle, data, data_len, NULL);
        }
    }
    else
    {
        l2cap_close(chan->l2cap_handle);
    }
}
#endif /* !BLE_ONLY_ENABLED */

/* -------------------------------------------------------------------------
 * Command table
 * ------------------------------------------------------------------------- */

static const app_bt_host_cmd_table_t g_l2cap_pts_cmd_table[] =
{
    { "ble_set_l2cap_test",   pts_l2cap_set_test        },
    { "l2cap_create_port",    pts_l2cap_create_port     },
    { "l2cap_set_rx_expected", pts_l2cap_set_rx_expected },
    { "l2cap_listen",         pts_l2cap_listen          },
    { "l2cap_coc_connect",    pts_l2cap_coc_connect     },
    { "l2cap_send_packet",    pts_l2cap_send_packet     },
    { "l2cap_disconnect",     pts_l2cap_disconnect      },
    { "l2cap_remove_port",    pts_l2cap_remove_port     },
#ifndef BLE_ONLY_ENABLED
    { "l2cap_close_or_send",  pts_l2cap_close_or_send   },
#endif
};

#endif /// BQB_PROFILE_TEST

/* -------------------------------------------------------------------------
 * Registration
 * ------------------------------------------------------------------------- */

void app_pts_ble_l2cap_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_l2cap_pts_cmd_table) / sizeof(g_l2cap_pts_cmd_table[0]),
        g_l2cap_pts_cmd_table);
#endif
}
