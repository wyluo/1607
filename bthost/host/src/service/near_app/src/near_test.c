/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#define MODULE HTST
#include "bthost_logger.h"
#if defined(NEARLINK_HOST_SUPPORT) && defined(APP_TRACE_RX_ENABLE)
#include "near_app.h"
#include "app_pts_bthost.h"
#include "bt_drv_interface.h"

static uint8_t g_test_near_peer_addr[] = { // lsb to msb
#if 1
    0x00, 0xed, 0xb6, 0xf4, 0xdc, 0x1b, 0x00
#elif 0
    0x00, 0x81, 0x33, 0x33, 0x22, 0x11, 0x11
#elif 0
    0x00, 0x13, 0x71, 0xda, 0x7d, 0x1a, 0x00
#else
    0x00, 0x14, 0x71, 0xda, 0x7d, 0x1a, 0x00
#endif
};

static uint8_t g_test_handle;

uint8_t near_test_get_peer_addr_type(void)
{
    return g_test_near_peer_addr[0];
}

const bt_bdaddr_t *near_test_get_peer_address(void)
{
    return (bt_bdaddr_t *)(g_test_near_peer_addr + 1);
}

static void near_test_show_address(void)
{
    const uint8_t *btaddr = (uint8_t *)bt_get_local_address();
    const uint8_t *leaddr = (uint8_t *)bt_get_ble_local_address();
    const uint8_t *sle_local_addr = (uint8_t *)near_get_local_sle_address();
    const uint8_t *sle_peer_addr = (uint8_t *)near_test_get_peer_address();

    CO_LOG_INFO_4(NEAR_STS_LOCAL_ADDRESS, CO_COMBINE_UINT32_BE(btaddr), CO_COMBINE_UINT32_BE(btaddr+2),
        CO_COMBINE_UINT32_BE(leaddr), CO_COMBINE_UINT32_BE(leaddr+2));
    CO_LOG_INFO_4(NEAR_STS_LOCAL_ADDRESS, CO_COMBINE_UINT32_BE(sle_local_addr), CO_COMBINE_UINT32_BE(sle_local_addr+2),
        CO_COMBINE_UINT32_BE(sle_peer_addr), CO_COMBINE_UINT32_BE(sle_peer_addr+2));
}

void near_test_set_local_addr(void)
{
    near_set_sle_address(near_get_local_sle_address());
}

static bool app_test_is_hex_digit(char c)
{
    return (c >= '0' && c <= '9') ||
        (c >= 'a' && c <= 'f') ||
        (c >= 'A' && c <= 'F');
}

static const char *app_test_get_hex_digit(const char* param, const char *pend, char *out)
{
    for (; param < pend; param += 1)
    {
        if (app_test_is_hex_digit(*param))
        {
            *out = *param;
            return param + 1;
        }
    }

    return NULL;
}

static uint8_t app_test_get_hex_value(char c)
{
    if (c >= '0' && c <= '9')
    {
        return c - '0';
    }

    if (c >= 'a' && c <= 'f')
    {
        return 10 + c - 'a';
    }

    if (c >= 'A' && c <= 'F')
    {
        return 10 + c - 'A';
    }

    return 0;
}

uint16_t app_scan_hex_data_from_string(const char **p, const char *param_end, uint8_t *data_out, int data_max_len)
{
    const char *param_start = *p;
    const char *param = *p;
    const uint8_t *data_end = data_out + data_max_len;
    uint8_t *data = data_out;
    char high = 0;
    char low = 0;

    for (; data < data_end; data += 1)
    {
        param = app_test_get_hex_digit(param, param_end, &high);
        if (param == NULL)
        {
            break;
        }

        param = app_test_get_hex_digit(param, param_end, &low);
        if (param == NULL)
        {
            break;
        }

        *data = (app_test_get_hex_value(high) << 4) | app_test_get_hex_value(low);
    }

    DEBUG_INFO(0, "app test %d %d '%s'", param_end-param_start, data-data_out, param_start);

    DUMP8(data_out, data-data_out);

    *p = param;

    return data-data_out;
}

void near_test_set_peer_addr(const char* Type_BdAddrLsb2Msb, uint32_t str_len)
{
    const char *pend = Type_BdAddrLsb2Msb + str_len;
    uint8_t type_bdaddr[7];
    int len = 0;
    len = app_scan_hex_data_from_string(&Type_BdAddrLsb2Msb, pend, type_bdaddr, 7);
    if (len != 7)
    {
        return;
    }
    memcpy(g_test_near_peer_addr, type_bdaddr, 7);
}

static void near_test_hci_reset(void)
{
    near_hci_reset();
    near_test_set_local_addr();
}

/**
 * broadcast hci: f006 config broadcast, subcode 01 command status, subcode 0e link status ind,
 * 01 [06 f0] [len 19] [lcid ff ff] [interval 1e 00] [start 01] [duration 00 00] [type 00] [chn 07] [own 00 00] [peer 00 00] [peer addr] [len 05] [broadcast data]
 * 04 [ef] [len 06] [subcode 01] [cmd 06 f0] [status 00] [handle 00 0f]
 * 04 [ef] [len 0c] [subcode 0e] [peer addr] [aclhdl 00 0f] [status 00] [type 02] [reason 00]
*/
static void near_test_start_broadcast(void)
{
    near_broadcast_param_t param = {0};
    near_hid_service_data_t hid_service_data = {0};
    if (g_test_handle)
    {
        near_stop_broadcasting(g_test_handle);
    }
    param.relate_lcid = NEAR_INVALID_LCID;
    param.immediately_start = true;
    param.peer_addr = *near_test_get_peer_address();
    hid_service_data.service_uuid = co_host_to_uint16_le(NEAR_SERVICE_UUID_HIDS);
    hid_service_data.device_type = NEAR_HID_DEVICE_TYPE_NORMAL_USB_HID;
    near_dt_add_data_type(&param.broadcast_data, NEAR_DT_16BIT_SERVICE_DATA, (uint8_t *)&hid_service_data, sizeof(hid_service_data));
    g_test_handle = near_config_broadcasting(&param, NULL, false);
}

static void near_test_stop_broadcast(void)
{
    if (g_test_handle)
    {
        near_stop_broadcasting(g_test_handle);
    }
}

static void near_test_start_scanning(void)
{
    near_scan_param_t param = {0};
    near_config_scanning(&param, NULL);
}

static void near_test_stop_scanning(void)
{
    near_stop_scanning();
}

/**
 * connect hci: f001 create link, subcode 01 command status, subcode 0e link status ind,
 * 01 [01 f0] [len 1b] [tcid ff ff] [peer addr] [mode 00] [type 02] [dir 02] [xqi 00 00] [aid 9f 0f] [exclusive 01] [phy 00] [scan_i/w 60 00 20 00] [conn_i/sub 08 00 00 00] [max len 32 00]
 * 04 [ef] [len 08] [subcode 01] [cmd 01 f0] [status 00] [aclhdl 00 00] [aid 00 00]
 * 04 [ef] [len 0c] [subcode 0e] [peer addr] [aclhdl 00 0f] [status 00] [type 02] [reason 00]
*/
static void near_test_direct_connect(void)
{
    near_conn_param_t param = {0};
    param.src_tcid = 0xffff;
    param.exclusive = true;
    param.peer_addr = *near_test_get_peer_address();
    near_start_initiating(&param, NULL);
}

void near_test_cancel_connecting(void)
{
    near_cancel_initiating();
}

static void near_test_disconnect_all(void)
{
    near_terminate_all_connection();
}

#ifdef NEAR_HID_DEVICE_SUPPORT
void near_test_hid_send_report(void)
{
    struct keyboard_control_key_t report;
    report.ctrl_key = HID_KEYBOARD_CTRL_KEY_PLAY;
    near_hid_device_send_mediakey_report(&report);
}
#endif

#if defined(NEAR_DIP_SUPPORT)
void near_test_discover_dip_service(void)
{
    near_dip_start_discover(near_conn_idx_as_hdl(NEAR_DEVICE_ID_1));
}
#endif

#if defined(NEAR_BATT_SUPPORT)
void near_test_discover_batt_service(void)
{
    near_batt_start_discover(near_conn_idx_as_hdl(NEAR_DEVICE_ID_1));
}

void near_test_report_battery_level(void)
{
    near_report_battery_level(NEAR_BATT_INST_LOCAL_DEVICE, 98);
}
#endif

static const app_bt_cmd_handle_t g_near_test_commands[] =
{
    {"near_show_address",           near_test_show_address},
    {"near_set_local_addr",         near_test_set_local_addr},
    {"near_hci_reset",              near_test_hci_reset},
    {"near_start_broadcast",        near_test_start_broadcast},
    {"near_stop_broadcast",         near_test_stop_broadcast},
    {"near_start_scan",             near_test_start_scanning},
    {"near_stop_scan",              near_test_stop_scanning},
    {"near_start_connect",          near_test_direct_connect},
    {"near_cancel_connect",         near_test_cancel_connecting},
    {"near_disconnect",             near_test_disconnect_all},
#ifdef NEAR_HID_DEVICE_SUPPORT
    {"near_hid_send_report",        near_test_hid_send_report},
#endif
#if defined(NEAR_DIP_SUPPORT)
    {"near_discover_dip_service",   near_test_discover_dip_service},
#endif
#if defined(NEAR_BATT_SUPPORT)
    {"near_discover_batt_service",  near_test_discover_batt_service},
    {"near_report_battery_level",   near_test_report_battery_level},
#endif
};

static const app_bt_cmd_handle_with_parm_t g_near_test_with_param_commands[] =
{
    {"near_set_peer_addr",          near_test_set_peer_addr}, // best_test:near_set_peer_addr|00112233445566
};

void near_test_init(void)
{
    app_bt_cmd_add_test_table(g_near_test_commands, ARRAY_SIZE(g_near_test_commands));
    app_bt_cmd_add_test_table_with_param(g_near_test_with_param_commands, ARRAY_SIZE(g_near_test_with_param_commands));
}

#endif /* NEARLINK_HOST_SUPPORT */
