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

#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bts_tws_api.h"
#include "bts_tws_conn_sm.h"
#include "bts_bt_if.h"
#include "bts_bt_conn.h"
#include "app_ibrt_keyboard.h"

#include "bes_gap_api.h"

#include "app_ui_api.h"
#include "app_ui_devices_mgr.h"

void bta_tws_shutdown()
{
    app_ui_shutdown();
}

bta_tws_sync_state_t bta_tws_get_sync_state()
{
    if (!bts_tws_if_is_tws_link_connected())
    {
        return BTA_TWS_DISCONNECTED;
    }

    if (!bts_tws_sm_is_tws_info_shared())
    {
        return BTA_TWS_SYNCING;
    }

    return BTA_TWS_SYNCED;
}

bta_tws_box_state_t bta_tws_get_box_state(bool peer)
{
    if (peer)
    {
        return (bta_tws_box_state_t)app_ui_get_peer_box_state();
    }
    else
    {
        return (bta_tws_box_state_t)app_ui_get_local_box_state();
    }
}

void bta_tws_box_event_entry(bta_tws_box_event_t event)
{
    app_ui_evt_t map[] =
    {
        [BTA_TWS_OPEN] = APP_UI_EV_CASE_OPEN,
        [BTA_TWS_CLOSE] = APP_UI_EV_CASE_CLOSE,
        [BTA_TWS_UNDOCK] = APP_UI_EV_UNDOCK,
        [BTA_TWS_DOCK] = APP_UI_EV_DOCK,
        [BTA_TWS_WEAR_UP] = APP_UI_EV_WEAR_UP,
        [BTA_TWS_WEAR_DOWN] = APP_UI_EV_WEAR_DOWN,
    };

    app_dev_mgr_event_entry(map[event]);
}

void bta_tws_enable_access_mode(bool enable)
{
    if (enable)
    {
        app_ui_update_scan_type_policy(SCAN_EV_ENABLE);
    }
    else
    {
        app_ui_update_scan_type_policy(SCAN_EV_DISABLE);
    }
}

void bta_tws_enable_pairing_mode(bool enable)
{
    if (enable)
    {
        app_dev_mgr_event_entry(APP_UI_EV_TWS_PAIRING);
    }
    else
    {
        app_ui_exit_pairing_mode_ext(true);
    }
}

bool bta_tws_is_pairing_mode_enabled()
{
    return app_ui_in_pairing_mode();
}

void bta_tws_enable_freeman_mode(bool enable)
{
    if (enable)
    {
        app_dev_mgr_event_entry(APP_UI_EV_FREE_MAN_MODE);
    }
    else
    {
        app_ibrt_conn_clear_freeman_enable();
    }
}

void bta_tws_connect_bt_device(const bt_bdaddr_t *addr, uint8_t page_count)
{
    app_ui_choice_mobile_connect(addr, page_count);
}

void bta_tws_connect_all_bt_devices(uint8_t page_count)
{
    app_ui_start_reconnect_all_mobile(page_count);
}

void bta_tws_remove_bt_device(const bt_bdaddr_t *addr)
{
    app_ui_remove_bt_device(addr, false);
}

void bta_tws_remove_all_bt_devices(void)
{
    best_btmgr_send_msg(APP_UI_EV_ALL_BT_DISCONNECT_SIG);
}

void bta_tws_remove_device(const bt_bdaddr_t *addr)
{
    app_dev_mgr_user_disconnect_dev(addr);
}

void bta_tws_remove_all_devices(void)
{
    best_btmgr_send_msg(APP_UI_EV_ALL_DISCONNECT_SIG);
}

void bta_tws_remove_bond(const bt_bdaddr_t *addr)
{
    app_ui_destroy_device(addr, true);
}

void bta_tws_connect_tws_link(void)
{
    best_btmgr_send_msg(APP_UI_EV_TWS_CONNECT_SIG);
}

void bta_tws_disconnect_tws_link(void)
{
    bts_tws_if_disconnect_acl_link();
}

void bta_tws_clear_all_device_page()
{
    app_ui_cancel_all_connecting_bt_device(false);
}

void bta_tws_clear_tws_page()
{
    bt_bdaddr_t *peer_tws_addr = app_ui_get_peer_tws_device_address();
    app_ui_cancel_page(peer_tws_addr);
}

void bta_tws_block_page(bool block)
{
    app_ui_set_page_enabled(!block);
}

void bta_tws_block_page_when_streaming(bool block_tws, bool block_device)
{
    app_ui_get_config()->disallow_reconnect_bt_device_in_streaming_state = block_device;
    app_ui_get_config()->disallow_reconnect_tws_in_streaming_state = block_tws;
}

void bta_tws_config_preempt(bool allow_preempt)
{
    app_ui_get_config()->support_steal_connection = allow_preempt;
}

void bta_tws_config_preempt_during_streaming(bool allow_preempt_during_hfp, bool allow_preempt_during_a2dp)
{
    app_ui_get_config()->support_steal_connection_in_sco = allow_preempt_during_hfp;
    app_ui_get_config()->support_steal_connection_in_a2dp_steaming = allow_preempt_during_a2dp;
}

uint8_t bta_tws_get_device_num_max(void)
{
    return app_ui_support_max_links();
}

void bta_tws_set_device_num_max(uint8_t device_num_max, const bt_bdaddr_t reserved_hint[], uint8_t reserved_hint_count)
{
    app_ui_change_support_max_links_ext((multipoint_mode_t)device_num_max, reserved_hint, reserved_hint_count);
}

void bta_tws_request_ui_role_switch(bt_ui_role_t role_expected)
{
    app_ui_user_role_switch(BT_IBRT_MASTER == role_expected);
}

void bta_tws_enable_limited_mode(bool enable)
{
    if (enable)
    {
        app_ui_update_scan_type_policy(SCAN_EV_ENTER_LIMITED_MODE);
    }
    else
    {
        app_ui_update_scan_type_policy(SCAN_EV_EXIT_LIMITED_MODE);
    }
}

void bta_tws_register_ui_secure_request_callback(bool (*cb)(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req))
{
    app_ui_register_ui_secure_request_callback(cb);
}

void bta_tws_get_page_status(const bt_bdaddr_t *addr, bool *paging, bool *page_count_exist)
{
    ibrt_conn_acl_state state = bts_bt_if_get_dev_acl_state(addr);
    *paging = IBRT_CONN_ACL_CONNECTING == state;
}

static bta_tws_bt_link_state_changed_t g_bt_link_state_changed_hooks[BTA_TWS_UX_USER_MAX];

void bta_tws_register_bt_link_state_changed_hook(bta_tws_ux_user_t user, const bta_tws_bt_link_state_changed_t *hooks)
{
    if (NULL == hooks)
    {
        return;
    }

    g_bt_link_state_changed_hooks[user] = *hooks;
}

static void report_bt_link_state_changed(const bt_bdaddr_t *addr, bta_tws_bt_link_event_t event, uint8_t reason)
{
    bt_ibrt_role_t role = bts_bt_sink_conn_get_ibrt_role(addr);
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_bt_link_state_changed_hooks[index].bt_link_state_changed;
        if (f)
        {
            f(addr, event, role, reason);
        }
    }
}

static void report_bt_profile_exchanged(const bt_bdaddr_t *addr)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_bt_link_state_changed_hooks[index].bt_profile_exchanged;
        if (f)
        {
            f(addr);
        }
    }
}

static bta_tws_ui_state_changed_t g_ui_state_changed_hooks[BTA_TWS_UX_USER_MAX];

void bta_tws_register_ui_state_changed_hook(bta_tws_ux_user_t user, const bta_tws_ui_state_changed_t *hooks)
{
    if (NULL == hooks)
    {
        return;
    }

    g_ui_state_changed_hooks[user] = *hooks;
}

static void report_bt_subsys_state_changed(bta_tws_subsys_state_t state)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].bt_subsys_state_changed;
        if (f)
        {
            f(state);
        }
    }
}

static void report_tws_link_state_changed(bta_tws_sync_state_t state, uint8_t reason)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].tws_sync_state_changed;
        if (f)
        {
            f(state, reason);
        }
    }
}

static void report_pairing_mode_changed(bool enabled)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].pairing_mode_changed;
        if (f)
        {
            f(enabled);
        }
    }
}

static void report_peer_box_state_changed(bta_tws_box_state_t box_state)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].peer_box_state_changed;
        if (f)
        {
            f(box_state);
        }
    }
}

static void report_local_box_state_changed(bta_tws_box_state_t box_state)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].local_box_state_changed;
        if (f)
        {
            f(box_state);
        }
    }
}

static void report_tws_role_switch_state_changed(bt_ui_role_t role)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].ui_role_switch_state_changed;
        if (f)
        {
            f(role, true);
        }
    }
}

static bta_tws_accept_connection_request_callback_t g_accept_connection_request_callback;
void bta_tws_set_accept_connection_request_callback(bta_tws_accept_connection_request_callback_t value)
{
    g_accept_connection_request_callback = *value;
}

static void global_state_changed_handler(ibrt_global_state_change_event *state)
{
    switch (state->state)
    {
        case IBRT_BLUETOOTH_ENABLED:
            report_bt_subsys_state_changed(BTA_TWS_SUBSYS_ENABLED);
        break;
        case IBRT_BLUETOOTH_DISABLED:
            report_bt_subsys_state_changed(BTA_TWS_SUBSYS_DISABLED);
        break;
    }
}

static void tws_acl_state_changed_handler(ibrt_conn_tws_conn_state_event *state, uint8_t reason_code)
{
    switch (state->state.acl_state)
    {
        case IBRT_CONN_ACL_DISCONNECTED:
            report_tws_link_state_changed(BTA_TWS_DISCONNECTED, reason_code);
        break;
        case IBRT_CONN_ACL_CONNECTED:
            report_tws_link_state_changed(BTA_TWS_SYNCING, reason_code);
        break;
        case IBRT_CONN_ACL_PROFILES_CONNECTED:
            report_tws_link_state_changed(BTA_TWS_SYNCED, reason_code);
        break;
        default:
        break;
    }
}

static void mobile_acl_state_changed_handler(const bt_bdaddr_t *addr, ibrt_mobile_conn_state_event *state, uint8_t reason_code)
{
    switch (state->state.acl_state)
    {
        case IBRT_CONN_ACL_DISCONNECTED:
            report_bt_link_state_changed(addr, BTA_TWS_BT_DISCONNECTED_EVENT, reason_code);
        break;
        case IBRT_CONN_ACL_CONNECTING:
            report_bt_link_state_changed(addr, BTA_TWS_BT_CONNECTING_EVENT, reason_code);
        break;
        case IBRT_CONN_ACL_CONNECTING_CANCELED:
            report_bt_link_state_changed(addr, BTA_TWS_BT_CONNECTING_CANCELLED_EVENT, reason_code);
        break;
        case IBRT_CONN_ACL_CONNECTING_FAILURE:
            report_bt_link_state_changed(addr, BTA_TWS_BT_CONNECTING_FAILURE_EVENT, reason_code);
        break;
        case IBRT_CONN_ACL_RAW_CONNECTED:
            report_bt_link_state_changed(addr, BTA_TWS_BT_CONNECTED_EVENT, reason_code);
        break;
        case IBRT_CONN_ACL_AUTH_COMPLETE:
            report_bt_link_state_changed(addr, BTA_TWS_BT_ENCRYPTED_EVENT, reason_code);
        break;
        default:
        break;
    }
}

static void tws_role_switch_status_ind_handler(const bt_bdaddr_t *addr, ibrt_conn_role_change_state state, bt_ibrt_role_t role)
{
    switch (state)
    {
        case IBRT_CONN_ROLE_SWAP_COMPLETE:
            report_bt_link_state_changed(addr, BTA_TWS_IBRT_ROLE_CHANGED_EVENT, 0);
        break;
        default:
        break;
    }
}

static void ibrt_state_changed_handler(const bt_bdaddr_t *addr, ibrt_connection_state_event* state, bt_ibrt_role_t role, uint8_t reason_code)
{
    switch(state->state.ibrt_state)
    {
        case IBRT_CONN_IBRT_CONNECTED:
            report_bt_profile_exchanged(addr);
        break;
        case IBRT_CONN_IBRT_DISCONNECTED:
            report_bt_link_state_changed(addr, BTA_TWS_IBRT_DISCONNECTED_EVENT, 0);
        break;
        case IBRT_CONN_IBRT_ACL_CONNECTED:
            report_bt_link_state_changed(addr, BTA_TWS_IBRT_CONNECTED_EVENT, 0);
        break;
        default:
        break;
    }
}

static void pairing_mode_entry_handler()
{
    report_pairing_mode_changed(true);
}

static void pairing_mode_exit_handler()
{
    report_pairing_mode_changed(false);

}

static bool incoming_conn_req_callback(const bt_bdaddr_t* addr, const uint8_t *cod)
{
    if (g_accept_connection_request_callback)
    {
        return g_accept_connection_request_callback(addr, cod, NULL, NULL);
    }

    return true;
}

static bool extra_incoming_conn_req_callback(const bt_bdaddr_t* incoming_addr, const uint8_t *cod, bt_bdaddr_t *steal_addr)
{
    if (g_accept_connection_request_callback)
    {
        return g_accept_connection_request_callback(incoming_addr, cod, steal_addr, NULL);
    }

    return true;
}

static ibrt_link_status_changed_cb_t g_link_status_cbs = {
    .ibrt_global_state_changed          = global_state_changed_handler,
    .ibrt_tws_acl_state_changed         = tws_acl_state_changed_handler,
    .ibrt_mobile_acl_state_changed      = mobile_acl_state_changed_handler,
    .ibrt_tws_role_switch_status_ind    = tws_role_switch_status_ind_handler,
    .ibrt_ibrt_state_changed            = ibrt_state_changed_handler,
};

static ibrt_mgr_status_changed_cb_t g_mgr_status_cbs =
{
    .ibrt_mgr_pairing_mode_entry_hook       = pairing_mode_entry_handler,
    .ibrt_mgr_pairing_mode_exit_hook        = pairing_mode_exit_handler,
    .peer_box_state_update_hook             = [](bud_box_state box_state) -> void { report_peer_box_state_changed((bta_tws_box_state_t)box_state); },
    .local_box_state_update_hook            = [](bud_box_state box_state) -> void { report_local_box_state_changed((bta_tws_box_state_t)box_state); },
};

static ibrt_ext_conn_policy_cb_t g_conn_policy_cbs = {
    .accept_incoming_conn_req_hook       = incoming_conn_req_callback,
    .accept_extra_incoming_conn_req_hook = extra_incoming_conn_req_callback,
};

static const bts_tws_to_apps_cbs_t g_tws_cbs = {
    .keyboard_request_handler   = app_ibrt_keyboard_request_handler_v2,
    .ui_perform_user_action     = app_ibrt_ui_perform_user_action_v2,
    .ui_role_updated            = report_tws_role_switch_state_changed,
};

void _bta_tws_adapter_init(const bta_tws_attributes_t *attribute)
{
    app_ui_init();

    app_ui_register_link_status_callback(&g_link_status_cbs);
    app_ui_register_mgr_status_callback(&g_mgr_status_cbs);
    app_ui_register_ext_conn_policy_callback(&g_conn_policy_cbs);
    bts_tws_if_register_apps_cbs(&g_tws_cbs);
    app_dev_mgr_register_adapter_devices_limite_callback(extra_incoming_conn_req_callback);
    app_ui_reconfig_env(attribute);
}
