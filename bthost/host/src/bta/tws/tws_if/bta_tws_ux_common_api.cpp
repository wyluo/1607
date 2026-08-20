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

#include "bta_tws_ux_api.h"
#include "bta_bt_api.h"

#include "bthost_logger.h"

#include "bts_core_if.h"

#include "bts_bt_if.h"
#include "bts_bt_api.h"
#include "bts_bt_conn.h"
#include "bts_ibrt_conn.h"
#include "app_ibrt_conn_evt.h"

#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_tws_conn_sm.h"
#include "bts_ibrt_tws_switch.h"

#include "app_bt.h"
#include "app_dip.h"
#include "app_btgatt.h"
#include "app_tws_ibrt.h" // app_spp_is_connected_register
#include "bta_tws_audio_api.h"
#include "audio_policy.h"
#include "factory_section.h"

#include "bts_ble_api.h"
#include "bts_lea_api.h"
#include "bts_am_api.h"
#ifdef BLE_HOST_SUPPORT
#include "bes_gap_api.h"
#endif

#if BLE_AUDIO_ENABLED
#include "aob_stream_handler.h"
#endif

static bool g_afh_assess;
static bta_tws_attributes_t g_attributes;

static bta_tws_bt_callbacks_t g_bt_callbacks_hooks[BTA_TWS_UX_USER_MAX];

void bta_tws_register_bt_callbacks(bta_tws_ux_user_t user, const bta_tws_bt_callbacks_t *callbacks)
{
    g_bt_callbacks_hooks[user] = *callbacks;
}

void bta_tws_set_profile_initiation_callback(bta_tws_profile_initiation_callback_t value)
{
    app_bt_set_profile_initiation_callback(value);
}

static void report_bt_access_mode_changed(bt_access_mode_t mode)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_bt_callbacks_hooks[index].bt_access_mode_changed;
        if (f)
        {
            f(mode);
        }
    }
}

static void report_bt_link_mode_changed(const bt_bdaddr_t *addr, bt_link_mode_t mode, uint16_t interval, uint8_t status)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_bt_callbacks_hooks[index].bt_link_mode_changed;
        if (f)
        {
            f(addr, mode, interval, status);
        }
    }
}

static void report_remote_name_request_completed(const bt_bdaddr_t *addr, const uint8_t *name, uint8_t len)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_bt_callbacks_hooks[index].remote_name_request_completed;
        if (f)
        {
            f(addr, name, len);
        }
    }
}

static void report_bt_bond_changed(const bt_bdaddr_t *addr, bool bonded, uint8_t status)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_bt_callbacks_hooks[index].bt_bond_changed;
        if (f)
        {
            f(addr, bonded, status);
        }
    }
}

static bool any_connected()
{
    bool ret = app_bt_count_connected_device();

#ifdef BLE_HOST_SUPPORT
    ret = ret || bes_ble_gap_connection_count();
#endif

    // TODO: bis
    return ret;
}

static bool any_streaming()
{
    bool ret = bts_am_count_streaming_a2dp() || bts_am_count_connected_sco();

#if BLE_AUDIO_ENABLED
    ret = ret || app_ble_audio_count_music_streaming_device();
#endif

    return ret;
}

static void check_afh_assess_en()
{
    bool expected = bta_tws_get_ui_role() != BT_IBRT_SLAVE;

    if (expected)
    {
        switch (g_attributes.afh_assess_policy)
        {
            case BTA_TWS_AFH_ASSESS_POLICY_ALWAYS_ON:
            break;
            case BTA_TWS_AFH_ASSESS_POLICY_ON_LINK:
                expected = any_connected();
            break;
            case BTA_TWS_AFH_ASSESS_POLICY_ON_STREAMING:
                expected = any_streaming();
            break;
        }
    }

    LOG_I("%s %d", __func__, expected);
    if (g_afh_assess != expected)
    {
        bt_drv_reg_op_afh_assess_en(expected);
        g_afh_assess = expected;
    }
}

static void bt_link_state_changed_handler(const bt_bdaddr_t *addr, bta_tws_bt_link_event_t event, bt_ibrt_role_t role, uint8_t reason)
{
    uint8_t device_id = bts_bt_get_device_id(addr);

    switch (event)
    {
        case BTA_TWS_BT_ENCRYPTED_EVENT:
        {
#ifdef BT_DIP_SUPPORT
            uint16_t conhdl = bts_bt_get_device_conhdl(addr);
            bt_remver_t rem_ver = btif_me_get_remote_version_by_handle(conhdl);
            if (0xa == rem_ver.compid && 0x2918 == rem_ver.subvers)
            {
                LOG_I("<Sony S313>: don't send dip request to avoid profile connection failure");
            }
            else
            {
                app_dip_query_remote_info(addr);
            }
#endif
#if defined(__GATT_OVER_BR_EDR__)
            if (app_btgatt_over_br_edr_enabled() && !app_btgatt_is_connected(device_id))
            {
                app_btgatt_client_create(addr);
            }
#endif
        }
        break;
        case BTA_TWS_IBRT_DISCONNECTED_EVENT:
        // fall through
        case BTA_TWS_IBRT_CONNECTED_EVENT:
            bts_ibrt_clear_profile_connect_protect(device_id, APP_IBRT_HFP_PROFILE_ID);
            bts_ibrt_clear_profile_connect_protect(device_id, APP_IBRT_A2DP_PROFILE_ID);
            bts_ibrt_clear_profile_connect_protect(device_id, APP_IBRT_AVRCP_PROFILE_ID);
            bts_ibrt_clear_profile_disconnect_protect(device_id, APP_IBRT_HFP_PROFILE_ID);
            bts_ibrt_clear_profile_disconnect_protect(device_id, APP_IBRT_A2DP_PROFILE_ID);
            bts_ibrt_clear_profile_disconnect_protect(device_id, APP_IBRT_AVRCP_PROFILE_ID);
        break;
        default:
        break;
    }

    check_afh_assess_en();
}

static void report_sco_connection_state(const bt_bdaddr_t *address, bt_connection_state_t state, bt_sco_param_t *param)
{
   for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_bt_callbacks_hooks[index].sco_connection_state;
        if (f)
        {
            f(address, state, param);
        }
    }
}

static void bt_profile_exchanged_handler(const bt_bdaddr_t *addr)
{
#ifdef BT_DIP_SUPPORT
    if (bts_ui_role_is_slave())
    {
        btif_dip_set_state(addr, DIP_CTRL_ST_IDLE);
    }
#endif
}

static void bt_subsys_state_changed_handler(bta_tws_subsys_state_t state)
{
    check_afh_assess_en();
}

static void tws_link_state_changed_handler(bta_tws_sync_state_t state, uint8_t reason)
{
    check_afh_assess_en();
}

static uint8_t g_device_id_need_resume_sco = BT_DEVICE_INVALID_ID;
static void pairing_mode_entered_handler()
{
#ifdef BT_HFP_SUPPORT
    bt_bdaddr_t* curr_sco_addr = bta_tws_get_curr_playing_a2dp();
    uint8_t select_sco_device = bta_get_device_id_by_addr(curr_sco_addr);
    if (BTA_TWS_PAIRING_DISC_SCO == g_attributes.pairing_with_disc_hf_cfg && select_sco_device != BT_DEVICE_INVALID_ID)
    {
        g_device_id_need_resume_sco = select_sco_device;

        for (uint8_t i = 0; i < BT_DEVICE_NUM; ++i)
        {
            struct BT_DEVICE_T *curr_device = app_bt_get_device(i);
            if (BT_HFP_AUDIO_CON == curr_device->hf_audio_state)
            {
                bta_hf_disconnect_audio_link(&curr_device->remote);
            }
        }
    }
    else if (BTA_TWS_PAIRING_HF_HUNGUP == g_attributes.pairing_with_disc_hf_cfg)
    {
        for (uint8_t i = 0; i < BT_DEVICE_NUM; ++i)
        {
            struct BT_DEVICE_T *curr_device = app_bt_get_device(i);
            if (BT_HFP_AUDIO_CON == curr_device->hf_audio_state)
            {
                bta_hf_call_hangup(&curr_device->remote);
            }
        }
    }
#endif
#ifdef BT_A2DP_SUPPORT
    if (g_attributes.pairing_with_pause_music)
    {
        for (uint8_t i = 0; i < BT_DEVICE_NUM; ++i)
        {
            struct BT_DEVICE_T *curr_device = app_bt_get_device(i);
            if (curr_device->a2dp_streamming)
            {
                bta_avrcp_send_pause(&curr_device->remote);
            }
        }
    }
#endif
}

static void pairing_mode_exited_handler()
{
    uint8_t resume_sco_device = g_device_id_need_resume_sco;

    if (BTA_TWS_PAIRING_DISC_SCO == g_attributes.pairing_with_disc_hf_cfg && resume_sco_device != BT_DEVICE_INVALID_ID)
    {
        bt_bdaddr_t addr = {0};
        bta_get_addr_by_device_id(resume_sco_device, &addr);
        bta_hf_connect_audio_link(&addr);
    }
    g_device_id_need_resume_sco = BT_DEVICE_INVALID_ID;
}

static void pairing_mode_changed_handler(bool enabled)
{
    if (enabled)
    {
        pairing_mode_entered_handler();
    }
    else
    {
        pairing_mode_exited_handler();
    }
}

static void tws_role_switch_state_changed_handler(bt_ui_role_t role, bool reached)
{
    check_afh_assess_en();
}

static void disconnect_btgatt_when_basic_profiles_disconncted(const bt_bdaddr_t *addr)
{
#ifdef __IAG_BLE_INCLUDE__
    POSSIBLY_UNUSED uint8_t device_id = bta_get_device_id_by_addr(addr);

    if (!bta_a2dp_is_connected(addr) && !bta_hf_is_connected(addr))
    {

#if defined(__GATT_OVER_BR_EDR__)
        if (app_btgatt_over_br_edr_enabled() &&
            app_btgatt_is_connected(device_id))
        {
            app_btgatt_disconnect(device_id);
        }
#endif
    }
#endif // __IAG_BLE_INCLUDE__
}

static void a2dp_connection_state_changed_handler(const bt_bdaddr_t *addr, bt_a2dp_conn_state_t state, uint8_t error_code)
{
    switch (state)
    {
        case BT_A2DP_CONN_STATE_DISCONNECTED:
            disconnect_btgatt_when_basic_profiles_disconncted(addr);
        break;
        case BT_A2DP_CONN_STATE_CONNECTED:
        break;
    }
}

static void a2dp_audio_state_changed_handler(const bt_bdaddr_t *addr, bt_a2dp_audio_state_t state, uint8_t error_code)
{
    check_afh_assess_en();
}

static void hfp_connection_state_changed_handler(const bt_bdaddr_t *addr, bt_hfp_conn_state_t state, uint8_t error_code)
{
    switch (state)
    {
        case BT_HFP_CONN_STATE_DISCONNECTED:
            disconnect_btgatt_when_basic_profiles_disconncted(addr);
        break;
        case BT_HFP_CONN_STATE_CONNECTED:
        break;
    }
}

static void hfp_audio_status_changed_handler(const bt_bdaddr_t *addr, bt_hfp_audio_state_t state, bt_hfp_audio_codec_t codec, uint8_t error_code)
{
    check_afh_assess_en();
}

static void ble_global_handler(bt_ble_conn_evt_t *evt, void *)
{
    switch (evt->evt_type)
    {
        case BT_BLE_LINK_CONNECTED_EVENT:
        case BT_BLE_DISCONNECT_EVENT:
            check_afh_assess_en();
        break;
        default:
        break;
    }
}

static void lea_event_callback(const bt_lea_evt_packet_t *evt_pkt)
{
    auto header = (bt_lea_evt_header_t *)evt_pkt;

    switch (header->type)
    {
        case BT_LEA_EVT_CIS_ESTABLISHED_IND:
        case BT_LEA_EVT_CIS_DISCONNECTED_IND:
            check_afh_assess_en();
        break;
        default:
        break;
    }
}


void _bta_tws_adapter_init(const bta_tws_attributes_t *attribute);
void bta_tws_init(const bt_am_attributes_t *am_attributes, const bta_tws_attributes_t *tws_attributes)
{
    app_bt_init_config(am_attributes);

    g_attributes = *tws_attributes;

    static bt_callbacks_t bt_callbacks =
    {
        .access_mode_changed_cb = report_bt_access_mode_changed,
        .sco_connection_state_cb = report_sco_connection_state,
        .link_mode_changed_cb = report_bt_link_mode_changed,
        .bond_changed_cb = report_bt_bond_changed,
        .remote_name_cb = report_remote_name_request_completed,
    };
    bts_bt_register_callbacks(BT_CB_USER_BTA, &bt_callbacks);

    app_spp_is_connected_register([](const uint8_t *, uint8_t) -> uint32_t { return 0; });

    const bta_tws_bt_link_state_changed_t link_state_changed =
    {
        .bt_link_state_changed = bt_link_state_changed_handler,
        .bt_profile_exchanged = bt_profile_exchanged_handler,
    };
    bta_tws_register_bt_link_state_changed_hook(BTA_TWS_UX_USER_BTA, &link_state_changed);

    const bta_tws_ui_state_changed_t ui_state_changed =
    {
        .bt_subsys_state_changed = bt_subsys_state_changed_handler,
        .tws_sync_state_changed = tws_link_state_changed_handler,
        .pairing_mode_changed = pairing_mode_changed_handler,
        .ui_role_switch_state_changed = tws_role_switch_state_changed_handler,
    };
    bta_tws_register_ui_state_changed_hook(BTA_TWS_UX_USER_BTA, &ui_state_changed);

    static bt_a2dp_sink_callbacks_t a2dp_sink_callbacks =
    {
        .connection_state_cb = a2dp_connection_state_changed_handler,
        .audio_state_cb = a2dp_audio_state_changed_handler,
    };
    bta_a2dp_register_callbacks(BT_A2DP_SINK_CB_USER_BTA, &a2dp_sink_callbacks);

    static bt_hfp_hf_callbacks_t hfp_hf_callbacks =
    {
        .connection_state_cb = hfp_connection_state_changed_handler,
        .audio_status_cb = hfp_audio_status_changed_handler,
    };
    bta_hf_register_callbacks(BT_HFP_HF_CB_USER_BTA, &hfp_hf_callbacks);

    bts_ble_gap_core_event_handler_register(ble_global_handler);
    bts_lea_event_callback_register(lea_event_callback);

    _bta_tws_adapter_init(tws_attributes);
}

uint8_t bta_tws_find_all_local_bt_device(bt_bdaddr_t *out_addrs)
{
    return bts_bt_if_get_dev_list(out_addrs);
}

bt_ibrt_role_t bta_tws_get_ibrt_role(const bt_bdaddr_t *addr)
{
    return bts_bt_sink_conn_get_ibrt_role(addr);
}

bool bta_tws_is_profile_exchanged(const bt_bdaddr_t *addr)
{
    return bts_ibrt_if_is_profile_exchanged(addr);
}

bt_location_t bta_tws_get_location(void)
{
    return bts_ibrt_conn_get_side();
}

void bta_tws_set_location(bt_location_t location)
{
    bts_tws_if_set_local_side(location);

    if (BT_LOCATION_RIGHT == location)
    {
        bts_bt_if_update_audio_chnl_sel(BT_AUDIO_CHANNEL_SELECT_RCHNL);
    }
    else if (BT_LOCATION_LEFT == location)
    {
        bts_bt_if_update_audio_chnl_sel(BT_AUDIO_CHANNEL_SELECT_LCHNL);
    }

    // TODO: LEA
}

bool bta_tws_is_freeman_mode_enabled()
{
    return bts_core_is_freeman_mode();
}

bt_ibrt_role_t bta_tws_get_nv_role(void)
{
    bts_tws_ctrl_t *p_ctrl = bts_tws_get_ctrl();
    return p_ctrl->nv_role;
}

bt_ui_role_t bta_tws_get_ui_role(void)
{
    return bts_core_get_ui_role();
}

bool bta_tws_is_ui_role_switching(void)
{
    return bts_ibrt_conn_any_role_switch_running();
}

void bta_tws_set_cmd_table(uint8_t cmd_number, const bt_tws_cmd_instance_t *cmd_table)
{
    bts_tws_if_add_cmd_table(APP_TWS_CMD_CUSTOM_USER, cmd_number, cmd_table);
}

void bta_tws_send_cmd(uint32_t opcode, uint8_t *buf, uint16_t len)
{
    tws_ctrl_send_cmd(opcode, buf, len);
}

bool bta_tws_send_cmd_without_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    return bts_tws_if_send_cmd_without_rsp(cmdcode, p_buff, length);
}

void bta_tws_send_cmd_with_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    bts_tws_if_send_cmd_with_rsp(cmdcode, p_buff, length);
}

void bta_tws_send_rsp(uint16_t rsp_code, uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    tws_ctrl_send_rsp(rsp_code, rsp_seq, p_buff, length);
}

void bta_tws_reconfig_nv_role(bt_ibrt_role_t nv_role, const bt_bdaddr_t *peer_addr)
{
    bt_bdaddr_t local_addr = {0};
    factory_section_original_btaddr_get(local_addr.address);

    bool right_master = false;
#ifdef IBRT_RIGHT_MASTER
    right_master = true;
#endif

    if (BT_IBRT_MASTER == nv_role)
    {
        app_tws_ibrt_reconfig_role(nv_role, local_addr.address, peer_addr->address, right_master);
    }
    else if (BT_IBRT_SLAVE == nv_role)
    {
        app_tws_ibrt_reconfig_role(nv_role, peer_addr->address, local_addr.address, right_master);
    }

    app_tws_ibrt_use_the_same_bd_addr();
}

void bta_tws_register_sniff_params_callback(bool (*cb)(bt_sniff_info_t *))
{
    bts_tws_register_sniff_params_callback((bts_sniff_params_callback_t)cb);
}

bool bta_tws_is_tws_addr(const bt_bdaddr_t *addr)
{
    return bts_tws_if_is_tws_addr(addr->address);
}

static const char* box_state2str(bta_tws_box_state_t box_state)
{
    switch (box_state)
    {
        case BTA_TWS_BOX_UNKNOWN:
            return "BOX_UNKNOWN";
        case BTA_TWS_IN_BOX_CLOSED:
            return "IN_BOX_CLOSED";
        case BTA_TWS_IN_BOX_OPEN:
            return "IN_BOX_OPEN";
        case BTA_TWS_OUT_BOX:
            return "OUT_BOX";
        case BTA_TWS_OUT_BOX_WEARED:
            return "OUT_BOX_WEARED";
    }

    return "UNKNOWN_STATE";
}

void app_ibrt_internal_ctx_checker(void)
{
    uint8_t *bt_local_addr = bts_tws_if_get_local_addr();
    uint8_t *bt_peer_addr = bts_tws_if_get_peer_addr();
    uint8_t nv_role = bts_tws_if_get_nv_role();

    POSSIBLY_UNUSED bta_tws_box_state_t box_state = bta_tws_get_box_state(false);

    LOG_I("checker: nv_role:%d current_role:%s access_mode:%d",
        nv_role,
        app_bt_get_device_current_roles(),
        app_bt_get_curr_access_mode());

    if (bts_bt_if_has_any_dev_link_connected())
    {
        rx_agc_t link_agc_info = {0};
        //BT_IBRT_MASTER trace FA rssi info
        bool ret = bt_drv_reg_op_read_fa_rssi_in_dbm(&link_agc_info);
        if (ret)
        {
            LOG_I("FA RSSI=%d,RX gain =%d", link_agc_info.rssi,link_agc_info.rxgain);
        }
    }
    DUMP8_I(bt_local_addr, BT_ADDR_OUTPUT_PRINT_NUM);
    DUMP8_I(bt_peer_addr, BT_ADDR_OUTPUT_PRINT_NUM);

    LOG_I("checker: box_state:%s", box_state2str(box_state));

    if (bts_tws_if_get_tws_link_mode() == IBRT_ACTIVE_MODE)
    {
        bt_drv_reg_op_bt_info_checker();
        app_bt_print_buff_status();
    }
}

uint8_t bta_tws_find_all_connected_bt_device(bt_bdaddr_list_t *p_dev_addr_l)
{
    return bts_bt_if_get_dev_connected_list(p_dev_addr_l ? p_dev_addr_l->addrs : NULL);
}
