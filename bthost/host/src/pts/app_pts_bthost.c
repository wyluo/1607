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

#include "bthost_logger.h"
#include "app_pts_bthost.h"
#include "bt_if.h"
#include "pts_test_cmd.h"
#include "ble_pts_test_cmd.h"
#include "bt_callback_func.h"
#include "sco_api.h"
#include "me_api.h"

#ifdef BTHOST_MIDDLEWARE
#include "api/bth_api_bluetooth.h"
#else
#include "bluetooth_nv_mgr.h"
#endif

#if defined(UTILS_ESHELL_EN)
#include "eshell.h"
#endif

static app_pts_config_t app_pts_config = {
    .need_handle_specially = false,
    .handle_code = 0,
    .hfp_hf_pts_acs_bv_09_i = false,
    .hfp_ag_pts_ecc = false,
    .allow_accpet_sco_req = true,
};
static bt_bdaddr_t g_app_bt_pts_addr = {{
#if 0
    0xed, 0xb6, 0xf4, 0xdc, 0x1b, 0x00
#elif 0
    0x81, 0x33, 0x33, 0x22, 0x11, 0x11
#elif 1
    0x13, 0x71, 0xda, 0x7d, 0x1a, 0x00
#else
    0x14, 0x71, 0xda, 0x7d, 0x1a, 0x00
#endif
}};

#define APP_BT_CMD_TABLE_MAX    20

typedef struct
{
    struct
    {
        uint8_t cmd_number;
        const app_bt_host_cmd_table_t* table_list;
    } cmd_table[APP_BT_CMD_TABLE_MAX];
} app_bt_cmd_env_t;

static app_bt_cmd_env_t app_bt_cmd_env = {0};

void app_pts_module_cmd_init(void);

bt_bdaddr_t *app_bt_get_pts_address(void)
{
    return &g_app_bt_pts_addr;
}

bool app_bt_is_pts_address(void *remote)
{
    return memcmp(remote, g_app_bt_pts_addr.address, sizeof(g_app_bt_pts_addr)) == 0;
}

void app_bt_pts_set_address(const char* param, uint32 len)
{
    bt_bdaddr_t addr;

    if (!app_bt_scan_bdaddr_from_string(param, len, &addr))
    {
        return;
    }

    DEBUG_INFO(2, "%s %02x:%02x:%02x:%02x:%02x:%02x", __func__,
            addr.address[0], addr.address[1], addr.address[2],
            addr.address[3], addr.address[4], addr.address[5]);

    g_app_bt_pts_addr = addr;

#ifndef BLE_ONLY_ENABLED
    btif_register_is_pts_address_check_callback(app_bt_is_pts_address);
#endif
}

bool app_bt_scan_bdaddr_from_string(const char* param, uint32_t len, bt_bdaddr_t *out_addr)
{
    int bytes[sizeof(bt_bdaddr_t)] = {0};

    if (len < 17)
    {
        DEBUG_INFO(0, "%s wrong len %d '%s'", __func__, len, param);
        return false;
    }

    DEBUG_INFO(0,  "%s '%s'", __func__,param);


    if (6 != sscanf(param, "%x:%x:%x:%x:%x:%x", bytes+0, bytes+1, bytes+2, bytes+3, bytes+4, bytes+5))
    {
        DEBUG_INFO(0, "%s parse address failed %s sscanf=%d", __func__, param,sscanf(param, "%x:%x:%x:%x:%x:%x", bytes+0, bytes+1, bytes+2, bytes+3, bytes+4, bytes+5));
        return false;
    }

    bt_bdaddr_t addr = {{
        (uint8_t)(bytes[0]&0xff),
        (uint8_t)(bytes[1]&0xff),
        (uint8_t)(bytes[2]&0xff),
        (uint8_t)(bytes[3]&0xff),
        (uint8_t)(bytes[4]&0xff),
        (uint8_t)(bytes[5]&0xff)}};

    *out_addr = addr;

    return true;
}

/**
 * Parses the length of the command string and retrieves the parameter part with its length from the buffer.
 * The command string is the segment before the first '|' delimiter, and the parameter is the segment after.
 *
 * @param buf        Pointer to the input buffer containing the command and potential parameter
 * @param buf_len    Total length of the input buffer in bytes
 * @param param      Output pointer to store the address of the parameter part (after '|')
 * @param param_len  Output pointer to store the length of the parameter part
 *
 * @return Length of the command string (before the first '|').
 *         Returns 0 if input is invalid (NULL buffer or zero length).
 *         If no '|' is found, returns total buffer length and leaves param/param_len unchanged.
 *
 * Note: When '|' is found, param_len includes all bytes from the position after '|' to the end of the buffer.
 */
static unsigned int parse_cmd_str_length_and_param_from_buf(const char *buf, unsigned int buf_len, char **param, unsigned int *param_len)
{
    // Check for invalid input (NULL buffer or zero length)
    if (buf == NULL || buf_len == 0)
    {
        DEBUG_INFO(2, "%s: input command buf is empty(NULL).", __func__);
        return 0;
    }

    // Default length is the entire buffer if no delimiter is found
    unsigned int cmd_str_len = buf_len;
    // Find the first occurrence of the '|' delimiter
    char *sep_ptr = strstr(buf, "|");
    // If delimiter found, update command length and set parameter pointer
    if (sep_ptr != NULL && (unsigned int)(sep_ptr - buf) != buf_len)
    {
        cmd_str_len = sep_ptr - buf;
        *param = sep_ptr + 1;
        *param_len = buf_len - cmd_str_len - 1; // Subtract 1 to exclude the '|' itself from parameter length
    }
    return cmd_str_len;
}

unsigned int app_bt_host_cmd_callback(unsigned char *buf, unsigned int length)
{
    // Check len
    DEBUG_INFO(0, "[%s] cmd: %s", __func__, buf);
    uint8_t cmd_number = 0;
    int cmd_count = 0;
    char *para_addr=NULL;
    unsigned int para_len=0;
    const app_bt_host_cmd_table_t* cmd_table;
    unsigned int cmd_str_len = 0;
    cmd_str_len = parse_cmd_str_length_and_param_from_buf((char *)buf, length, &para_addr, &para_len); // the length of the command string
    if (cmd_str_len == 0)
    {
        DEBUG_INFO(2,"%s: invalid cmd! command string is not exist in buf", __func__);
        return 0;
    }

    for (int tab_num=0; tab_num<APP_BT_CMD_TABLE_MAX; tab_num++)
    {
        if (!app_bt_cmd_env.cmd_table[tab_num].table_list)
        {
            continue;
        }

        cmd_number = app_bt_cmd_env.cmd_table[tab_num].cmd_number;
        cmd_table  = app_bt_cmd_env.cmd_table[tab_num].table_list;
        for (cmd_count = 0; cmd_count < cmd_number; cmd_count++)
        {
            if (((cmd_str_len == strlen(cmd_table[cmd_count].string)) && (strncmp((char*)buf, cmd_table[cmd_count].string, cmd_str_len) == 0)) ||
                    strstr(cmd_table[cmd_count].string, (char*)buf))
            {
                if (para_addr)
                {
                    DEBUG_INFO(2,"%s: cmd string: %s, param string: %s", __func__, cmd_table[cmd_count].string, para_addr);
                }
                bt_exec_async_2(true, cmd_table[cmd_count].cmd_function, bt_alloc_param_size(para_addr, para_len), bt_fixed_param(para_len));
                break;
            }
        }

        if (cmd_count < cmd_number)
        {
            break;
        }
    }

    if (cmd_count >= cmd_number)
    {
        DEBUG_INFO(0,"bt host not found,cmd=%s", buf);
    }

    return 0;
}

bool app_bt_host_add_cmd_table(uint8_t cmd_number, const app_bt_host_cmd_table_t *cmd_table)
{
#if defined(APP_TRACE_RX_ENABLE) || defined(UTILS_ESHELL_EN)
    for (int i=0; i<APP_BT_CMD_TABLE_MAX; ++i)
    {
        if (!app_bt_cmd_env.cmd_table[i].table_list)
        {
            app_bt_cmd_env.cmd_table[i].cmd_number = cmd_number;
            app_bt_cmd_env.cmd_table[i].table_list = cmd_table;
            return true;
        }
    }

    DEBUG_INFO(0, "bt host add add cmd table fail! table=%p", cmd_table);
    return false;
#else
    DEBUG_INFO(0, "bt host cmd add table, not open APP_TRACE_RX_ENABLE");
    return false;
#endif
}

bool app_bt_host_delete_cmd_table(const app_bt_host_cmd_table_t* cmd_table)
{
#if defined(APP_TRACE_RX_ENABLE) || defined(UTILS_ESHELL_EN)
    for (int i=0; i<APP_BT_CMD_TABLE_MAX; ++i)
    {
        if (app_bt_cmd_env.cmd_table[i].table_list == cmd_table)
        {
            app_bt_cmd_env.cmd_table[i].cmd_number = 0;
            app_bt_cmd_env.cmd_table[i].table_list = NULL;
            return true;
        }
    }

    DEBUG_INFO(0, "bt host delete cmd table fail! table=%p", cmd_table);
    return false;
#else
    DEBUG_INFO(0, "bt host cmd delete table, not open APP_TRACE_RX_ENABLE");
    return false;
#endif
}

POSSIBLY_UNUSED static void app_pts_confirm_req_callback(struct bdaddr_t* bdaddr, uint32 numeric_value)
{
    btif_confirmation_resp((bt_bdaddr_t*) bdaddr, true);
}

POSSIBLY_UNUSED static void app_pts_bt_callback(const btif_event_t* event)
{
    uint8_t                    type = btif_me_get_callback_event_type(event);
    POSSIBLY_UNUSED uint8_t              error_code = btif_me_get_callback_event_err_code(event);
    btif_remote_device_t* p_rmt_dev = btif_me_get_callback_event_rem_dev(event);
    bt_bdaddr_t*        peer_addr = (bt_bdaddr_t*)btif_me_get_remote_device_bdaddr(p_rmt_dev);

    if (type != BTIF_BTEVENT_ACL_DATA_ACTIVE)
    {
        LOG_D("event(%d) status code = %d", type, error_code);
    }
    switch (type)
    {
    case BTIF_BTEVENT_INQUIRY_RESULT:
        break;
    case BTIF_BTEVENT_INQUIRY_COMPLETE:
    case BTIF_BTEVENT_INQUIRY_CANCELED:
        break;
    case BTIF_BTEVENT_LINK_DISCONNECT:
        break;
    case BTIF_BTEVENT_LINK_CONNECT_REQ:
        btif_me_response_acl_conn_req((bt_bdaddr_t*)peer_addr, true, BTIF_BEC_NO_ERROR);
        break;
    case BTIF_BTEVENT_LINK_CONNECT_IND:
        break;
    case BTIF_BTEVENT_LINK_CONNECT_CNF:
        break;
    case BTIF_BTEVENT_SIMPLE_PAIRING_COMPLETE:
        break;
    case BTIF_BTEVENT_AUTHENTICATED:
        break;
    case BTIF_BTEVENT_ENCRYPTION_CHANGE:
        break;
    case BTIF_BTEVENT_NAME_RESULT:
        break;
    case BTIF_BTEVENT_ACCESSIBLE_CHANGE:
        break;
    case BTIF_BTEVENT_ROLE_CHANGE:
        break;
    case BTIF_BTEVENT_MODE_CHANGE:
        break;
    case BTIF_BTEVENT_LINK_POLICY_CHANGED:
        break;
    case BTIF_BTEVENT_USER_PASSKEY_REQUEST_EVENT:
    default:
        break;
    }
}

POSSIBLY_UNUSED bool app_bt_pts_io_cap_req_callback(void* bd_addr, uint8_t local_initiate, bool is_bt_acl)
{
    return true;
}


static void pts_sco_connect_req(uint8_t device_id, const uint8_t *remote)
{
    app_pts_config_t *cfg = app_pts_get_cfg();
    LOG_I("pts sco req %d", cfg->allow_accpet_sco_req);
    btif_sco_connect_resp(device_id, cfg->allow_accpet_sco_req);
}

static void pts_sco_connected(uint8_t device_id, const uint8_t *remote, uint16_t conn_hdl, uint8_t codec_type)
{
    LOG_I("pts sco connected");
}

static void pts_sco_connect_fail(uint8_t device_id, const uint8_t *remote, uint8_t status)
{
    LOG_I("pts sco fail %02x", status);
}

static void pts_sco_disconnected(uint8_t device_id, const uint8_t *remote, uint16_t conn_hdl, uint8_t reason)
{
    LOG_I("pts sco disc %02x", reason);
}

static void pts_sco_data_rx(uint8_t dev_id, uint16_t sco_hdl, uint8_t flag, const uint8_t* data, uint16_t data_len)
{

}

POSSIBLY_UNUSED static btif_sco_user_callbak_t pts_sco_callback =
{
    .connect_req    = pts_sco_connect_req,
    .connected      = pts_sco_connected,
    .connect_fail   = pts_sco_connect_fail,
    .disconnected   = pts_sco_disconnected,
    .data_rx        = pts_sco_data_rx,
};

void app_bt_pts_enter(const char* param, uint32 len)
{
#ifdef BQB_PROFILE_TEST
#ifndef BLE_ONLY_ENABLED
    btif_me_clear_globa_handler();
    void *bt_handler = btif_me_get_bt_handler();
    struct BT_CALLBACK_FUNC_T* fn = bt_get_callback_func();
    btif_me_set_handler(bt_handler, app_pts_bt_callback);
    btif_me_register_global_handler(bt_handler);
    btif_me_set_bt_source_event_handler(bt_handler);
    btif_me_set_event_mask(bt_handler, 0xffffffff);
    btif_confirmation_register_callback(app_pts_confirm_req_callback);
    fn->io_capbility_request_callback = app_bt_pts_io_cap_req_callback;
    //btif_me_register_nv_operator(&pts_nv_op);
    btif_sco_init(&pts_sco_callback);
#ifdef BT_A2DP_SUPPORT
    app_pts_a2dp_stack_init();
#endif
#ifdef BT_AVRCP_SUPPORT
    app_pts_avrcp_stack_init();
#endif
#ifdef BT_HFP_SUPPORT
    app_pts_hfp_stack_init();
#endif
#ifdef BT_PBAP_SUPPORT
    app_pts_pbap_stack_init();
#endif
#endif //BLE_ONLY_ENABLED

#ifdef BLE_HOST_SUPPORT
    app_pts_ble_stack_init();
#endif

    app_pts_module_cmd_init();
#endif //BQB_PROFILE_TEST
}

void app_bt_set_scan(const char* param, uint32 len)
{
#ifndef BLE_ONLY_ENABLED
    if (param == NULL || len == 0)
    {
        return ;
    }
    uint8_t mode = param[0] - '0';
    bt_thread_call_func_2(btif_me_set_accessible_mode, bt_fixed_param(mode), bt_alloc_param_size(NULL, 0));
#endif
}

void app_bt_pts_clear_ltk(const char* param, uint32 len)
{
#ifdef BTHOST_MIDDLEWARE
    bluetooth_remove_bond((const bth_address_t*)app_bt_get_pts_address());
#else
    bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_REMOVE_BOND, (uint8_t *)app_bt_get_pts_address());
#endif
}

void app_bt_set_accept_sco(const char* param, uint32 len)
{
    if (param == NULL || len == 0)
    {
        return ;
    }
    app_pts_config_t *cfg = app_pts_get_cfg();
    cfg->allow_accpet_sco_req = param[0] - '0' == 0 ? false : true;
}

void app_bt_pts_disc_pts_link(const char* param, uint32 len)
{
#ifndef BLE_ONLY_ENABLED
    btif_cmgr_remove_data_link(app_bt_get_pts_address());
#endif
}

static app_bt_host_cmd_table_t app_common_test_cmd_table[] =
{
    {"bt_set_pts_address",      app_bt_pts_set_address},            // bt_set_pts_address|ed:b6:f4:dc:1b:00
    {"bt_enter_pts",            app_bt_pts_enter},
    {"bt_set_scan",             app_bt_set_scan},
    {"bt_clear_pts_ltk",        app_bt_pts_clear_ltk},
    {"bt_allow_sco",            app_bt_set_accept_sco},
    {"bt_disc_pts_link",        app_bt_pts_disc_pts_link},
};

static void app_pts_common_cmd_init(void)
{
    app_bt_host_add_cmd_table(sizeof(app_common_test_cmd_table)/sizeof(app_common_test_cmd_table[0]),
        app_common_test_cmd_table);
}

void app_pts_cmd_init(void)
{
    app_pts_common_cmd_init();
}

void app_pts_module_cmd_init(void)
{
#ifndef BLE_ONLY_ENABLED
    app_pts_a2dp_cmd_init();
    app_pts_hfp_cmd_init();
    app_pts_avrcp_cmd_init();
    app_pts_pbap_cmd_init();
#endif

#ifdef BLE_HOST_SUPPORT
    app_pts_ble_gap_gatt_svc_cmd_init();
    app_pts_ble_gap_cmd_init();
    app_pts_ble_smp_cmd_init();
    app_pts_ble_gatt_cmd_init();
    app_pts_ble_l2cap_cmd_init();
    app_pts_ble_bap_cmd_init();
    app_pts_ble_mcp_cmd_init();
    app_pts_ble_ccp_cmd_init();
    app_pts_ble_vcp_cmd_init();
    app_pts_ble_micp_cmd_init();
    app_pts_ble_vap_cmd_init();
    app_pts_ble_csip_cmd_init();
#endif
}

#if defined(UTILS_ESHELL_EN)

const static char app_bthost_cmd_helper[] =     \
    "BT_HOST usage:\r\n"                        \
    "   BT_HOST <cmd>\r\n";

void app_bthost_cmd_usage(void)
{
    eshell_putstring("%s", app_bthost_cmd_helper);
}

void app_bthost_cmd_entry(int argc, char *argv[])
{
    char *cmd_name = NULL;
    char cmd_buffer[128] = {0};
    size_t cmd_buffer_offset = 0;
    eshell_putstring("argc %d %s",argc,argv[1]);

    if (argc < 2) {
        app_bthost_cmd_usage();
        return;
    }

    cmd_name = argv[1];
    cmd_buffer_offset += sprintf(&cmd_buffer[cmd_buffer_offset], "%s|", cmd_name);

    if (argc > 2) {
        for (int arg_index = 2; arg_index < argc; arg_index++) {
            cmd_buffer_offset += sprintf(&cmd_buffer[cmd_buffer_offset], "%s ", argv[arg_index]);
        }
    }

    app_bt_host_cmd_callback((unsigned char *)cmd_buffer, cmd_buffer_offset-1);

    return;
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "BT_HOST", app_bthost_cmd_helper, app_bthost_cmd_entry);
#endif

app_pts_config_t *app_pts_get_cfg(void)
{
    return &app_pts_config;
}