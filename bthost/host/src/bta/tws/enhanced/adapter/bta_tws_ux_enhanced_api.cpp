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

#include "if.h"
#include "ui_test.h"
#include "bthost_logger.h"

#include <algorithm>

#include "apps.h"
#include "nvrecord_env.h"

#include "bt_service_hci.h"
#include "bt_service_thread.h"
#include "app_vendor_cmd_evt.h"

#include "app_bt.h"
#include "bts_bt_if.h"
#include "bts_core_if.h"
#include "app_tws_ibrt.h"
#include "audio_policy.h"
#include "bts_bt_conn.h"
#include "bts_tws_conn.h"
#include "bts_tws_api.h"
#include "bts_ibrt_conn.h"
#include "app_ibrt_keyboard.h"
#include "app_audio_active_device_manager.h"

#ifdef BLE_HOST_SUPPORT
#include "bes_gap_api.h"
#endif // BLE_HOST_SUPPORT

#if BLE_AUDIO_ENABLED
#include "nvrecord_ble.h"
#include "bes_aob_api.h"
#endif // BLE_AUDIO_ENABLED

#define REASON_REMOTE_USER_TERMINATED_CONNECTION 0x13

#define PAGE_COUNT_COMMON 1
#define PAGE_COUNT_IF_DEVICE_NUM_MAX 1
#define PAGE_COUNT_IF_SET_REQUIRE 2

#define ADV_DURATION_IF_DEVICE_NUM_MAX 30
#define ADV_DURATION_IF_SET_REQUIRE 30

static bool is_allzero_link_key(const uint8_t array[BTIF_LINK_KEY_SIZE])
{
    uint8_t allzero[BTIF_LINK_KEY_SIZE] = {};
    return 0 == memcmp(allzero, array, BTIF_LINK_KEY_SIZE);
}

static bool g_shutdown;
static bta_tws_attributes_t g_attributes;

static void load_addrs(struct bdaddr_t bt_addrs[BT_LINK_NUM_MAX], uint8_t *out_bt_count, struct bdaddr_t le_addrs[LE_LINK_NUM_MAX], uint8_t *out_le_count)
{
    nvrec_btdevicerecord *records = NULL;
    int bt_records_num = nv_record_get_paired_dev_list(&records); // can be -1

    uint8_t bt_count = 0;
    for (int index = 0; index < bt_records_num && bt_count < BT_LINK_NUM_MAX; ++index)
    {
        if (bts_tws_if_is_tws_addr(records[index].record.bdAddr.address))
        {
            continue;
        }

        if (is_allzero_link_key(records[index].record.linkKey))
        {
            continue;
        }

        bt_addrs[bt_count] = records[index].record.bdAddr;
        ++bt_count;
    }
    *out_bt_count = bt_count;

    uint8_t le_count = 0;

#if BLE_AUDIO_ENABLED
    if (g_attributes.sdk_lea_adv_enable)
    {
        for (int index = 0; index < bt_count && le_count < LE_LINK_NUM_MAX; ++index)
        {
            if (nv_record_blerec_is_paired_from_addr(bt_addrs[index].address))
            {
                le_addrs[le_count] = bt_addrs[index];
                ++le_count;
            }
        }

        auto le_exist = [&le_addrs, le_count](const struct bdaddr_t *addr) -> bool
        {
            for (int index = 0; index < le_count; ++index)
            {
                if (0 == memcmp(le_addrs[index].address, addr->address, sizeof(struct bdaddr_t)))
                {
                    return true;
                }
            }
            return false;
        };

        BleDevicePairingInfo record;
        uint8_t le_records_num = nv_record_get_paired_ble_dev_info_list_num();
        for (int index = 0; index < le_records_num && le_count < LE_LINK_NUM_MAX; ++index)
        {
            memset(&record, 0, sizeof(record));
            if (!nv_record_get_ble_pairing_info_through_list_index(index, &record))
            {
                break;
            }

            if (le_exist((const struct bdaddr_t *)record.peer_addr.addr))
            {
                continue;
            }

            memcpy(&le_addrs[le_count], record.peer_addr.addr, sizeof(struct bdaddr_t));
            ++le_count;
        }
    }
#endif

    *out_le_count = le_count;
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

static void customer_global_callback(const btif_event_t *event)
{
    uint8_t evt_type = btif_me_get_callback_event_type(event);
    uint8_t error_code = btif_me_get_callback_event_err_code(event);

    if (evt_type != BTIF_BTEVENT_LINK_CONNECT_CNF &&
        evt_type != BTIF_BTEVENT_LINK_CONNECT_IND &&
        evt_type != BTIF_BTEVENT_LINK_DISCONNECT &&
        evt_type != BTIF_BTEVENT_AUTHENTICATED &&
        evt_type != BTIF_BTEVENT_ENCRYPTION_CHANGE)
    {
        return;
    }

    btif_remote_device_t *p_remote_dev = btif_me_get_callback_event_rem_dev(event);
    bt_bdaddr_t *p_remote_bd_addr = btif_me_get_remote_device_bdaddr(p_remote_dev);
    ibrt_link_type_e link_type = app_tws_ibrt_get_link_type_by_addr(p_remote_bd_addr);

    if (link_type != MOBILE_LINK)
    {
        return;
    }

    switch (evt_type)
    {
        case BTIF_BTEVENT_LINK_CONNECT_CNF:
        case BTIF_BTEVENT_LINK_CONNECT_IND:
            if (BTIF_BEC_NO_ERROR == error_code)
            {
                report_bt_link_state_changed(p_remote_bd_addr, BTA_TWS_BT_CONNECTED_EVENT, error_code);
            }
            else if (error_code != BTIF_BEC_ACL_ALREADY_EXISTS)
            {
                report_bt_link_state_changed(p_remote_bd_addr, BTA_TWS_BT_CONNECTING_FAILURE_EVENT, error_code);
            }
        break;
        case BTIF_BTEVENT_LINK_DISCONNECT:
            report_bt_link_state_changed(p_remote_bd_addr, BTA_TWS_BT_DISCONNECTED_EVENT, error_code);
        break;
        case BTIF_BTEVENT_AUTHENTICATED:
            if (BTIF_BEC_AUTHENTICATE_FAILURE == error_code || BTIF_BEC_MISSING_KEY == error_code)
            {
                report_bt_link_state_changed(p_remote_bd_addr, BTA_TWS_BT_ENCRYPTED_EVENT, error_code);
            }
        break;
        case BTIF_BTEVENT_ENCRYPTION_CHANGE:
            if (BTIF_BEC_NO_ERROR == error_code)
            {
                report_bt_link_state_changed(p_remote_bd_addr, BTA_TWS_BT_ENCRYPTED_EVENT, error_code);
            }
        break;
        default:
        break;
    }
}

static void vender_event_callback(uint8_t *pbuf, uint8_t length)
{
    uint8_t subcode = *pbuf;
    switch (subcode)
    {
        case HCI_DBG_IBRT_CONNECTED_EVT_SUBCODE:
        {
            const snoop_connect_evt_t *evt = (snoop_connect_evt_t *)&pbuf[1];
            if (IBRT_UI_NO_ERROR == evt->status)
            {
                report_bt_link_state_changed(&evt->mobile_addr, BTA_TWS_IBRT_CONNECTED_EVENT, evt->status);
            }
        }
        break;
        case HCI_DBG_IBRT_DISCONNECTED_EVT_SUBCODE:
        {
            const snoop_disconnect_evt_t *evt = (snoop_disconnect_evt_t *)&pbuf[1];
            report_bt_link_state_changed(&evt->mobile_addr, BTA_TWS_IBRT_DISCONNECTED_EVENT, evt->reason);
        }
        break;
        case HCI_DBG_IBRT_SWITCH_COMPLETE_EVT_SUBCODE:
        {
            const tws_switch_evt_t *evt = (tws_switch_evt_t *)&pbuf[1];
            report_bt_link_state_changed(&evt->mobile_addr, BTA_TWS_IBRT_ROLE_CHANGED_EVENT, IBRT_UI_NO_ERROR);
        }
        break;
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

static void report_tws_role_switch_state_changed(bt_ui_role_t role, bool reached)
{
    for (uint8_t index = 0; index < BTA_TWS_UX_USER_MAX; ++index)
    {
        auto f = g_ui_state_changed_hooks[index].ui_role_switch_state_changed;
        if (f)
        {
            f(role, reached);
        }
    }
}

static bta_tws_accept_connection_request_callback_t g_accept_connection_request_callback;
static bta_tws_lea_connection_admitted_callback_t g_lea_connection_admitted_callback;

void bta_tws_set_accept_connection_request_callback(bta_tws_accept_connection_request_callback_t value)
{
    g_accept_connection_request_callback = value;
}

void bta_tws_set_lea_connection_admitted_callback(bta_tws_lea_connection_admitted_callback_t value)
{
    g_lea_connection_admitted_callback = value;
}

static void if_tws_role_switch(bool before, bool after)
{
    static bool last_reached = true;

    struct bdaddr_t addrs[BT_LINK_NUM_MAX] = {};
    bts_bt_if_get_dev_list(addrs);

    bool reached = true;
    for (uint8_t index = 0; index < BT_LINK_NUM_MAX; ++index)
    {
        if (bt_is_allzero_bdaddr(addrs[index].address))
        {
            continue;
        }

        bool snoop_connected = bts_ibrt_conn_is_ibrt_connected(&addrs[index]);
        if (!snoop_connected)
        {
            continue;
        }

        bool acl_connected = bts_bt_if_is_dev_link_connected(&addrs[index]);
        if (after != acl_connected)
        {
            reached = false;
            break;
        }
    }

    if (last_reached == reached && before == after)
    {
        return;
    }

    last_reached = reached;
    bt_ui_role_t role = after ? BT_IBRT_MASTER : BT_IBRT_SLAVE;

    if (reached)
    {
        app_ibrt_middleware_role_switch_complete_handler(role);
#ifdef BLE_HOST_SUPPORT
        bes_ble_gap_refresh_adv_state();
#endif
    }

    report_tws_role_switch_state_changed(role , reached);
}

static void check_bis()
{
#if BLE_AUDIO_ENABLED
    auto ui_summary = preview_ui_peek_summary();
    bool tws_unsynced = BOX_UNKNOWN == ui_summary->peer_box_state;
    bool local_closed = BOX_IN_CLOSED == ui_summary->local_box_state;

    if (tws_unsynced && local_closed)
    {
        bes_ble_bis_scan_pa_sync_stop();
        bes_ble_bis_sink_stop();
    }
#endif
}

struct nv_conn_mode_t
{
    uint8_t multipoint_mode : 4;
    uint8_t leaudio_mode : 4;
};

static void on_ui_summary_changed(const struct ui_summary_t *before, const struct ui_summary_t *after)
{
    if (before->configs[CONFIG_DEVICE_NUM_MAX] != after->configs[CONFIG_DEVICE_NUM_MAX])
    {
        struct nv_conn_mode_t conn_mode =
        {
            .multipoint_mode = after->configs[CONFIG_DEVICE_NUM_MAX],
            .leaudio_mode = 1,
        };
        auto conn_mode_raw = (const uint8_t *)&conn_mode;
        nv_record_update_conn_mode(*conn_mode_raw);
    }

    if (before->peer_box_state != after->peer_box_state)
    {
        report_peer_box_state_changed((bta_tws_box_state_t)after->peer_box_state);
        check_bis();
    }

    if (before->local_box_state != after->local_box_state)
    {
        report_local_box_state_changed((bta_tws_box_state_t)after->local_box_state);
        check_bis();
    }

#ifdef BLE_HOST_SUPPORT
    if (before->configs[CONFIG_PRODUCT_MODE] != after->configs[CONFIG_PRODUCT_MODE])
    {
        bes_ble_recv_enter_freeman_mode(PRODUCT_FREEMAN == after->configs[CONFIG_PRODUCT_MODE]);
    }
#endif

    if_tws_role_switch(before->master_expected, after->master_expected);

    if (before->access_mode != after->access_mode)
    {
        report_pairing_mode_changed(ACCESS_PAIRING == after->access_mode);
    }
}

// override
bt_ui_role_t bts_tws_conn_get_ui_role()
{
    auto ui_summary = preview_ui_peek_summary();

    // any BOX_UNKNOWN means tws unsynced
    if (!g_attributes.is_changed_to_ui_master_on_tws_disconnected &&
        BOX_UNKNOWN == ui_summary->peer_box_state)
    {
        return BT_IBRT_UNKNOWN;
    }

    if (ui_summary->master_expected)
    {
        return BT_IBRT_MASTER;
    }
    else
    {
        return BT_IBRT_SLAVE;
    }
}

// override
bool bts_core_is_freeman_mode(void)
{
    auto ui_summary = preview_ui_peek_summary();
    return PRODUCT_FREEMAN == ui_summary->configs[CONFIG_PRODUCT_MODE];
}

// override
bool app_ui_incoming_sco_req_callback(uint8_t device_id, void *addr)
{
    return true;
}

// override
extern "C" bta_tws_attributes_t* app_ui_get_config()
{
    return &g_attributes;
}

// override
void bts_tws_conn_set_ui_role(bt_ui_role_t ui_role)
{

}

static void check_shutdown()
{
    if (!g_shutdown)
    {
        return;
    }

    if (bts_tws_if_is_tws_link_connected() || app_tws_ibrt_get_mobile_num_connected())
    {
        return;
    }

    app_shutdown();
}

static void ui_lowerlayer_listener(const void *data)
{
    auto header = (const ibrt_conn_evt_header *)data;
    switch (header->type)
    {
    case IBRT_CONN_EVENT_TW_CONNECTION_STATE:
    {
        auto event = (ibrt_conn_tws_conn_state_event *)header;
        switch (event->state.acl_state)
        {
        case IBRT_CONN_ACL_DISCONNECTED:
            report_tws_link_state_changed(BTA_TWS_DISCONNECTED, event->state.bluetooth_reason_code);
            check_shutdown();
        break;
        case IBRT_CONN_ACL_CONNECTED:
            report_tws_link_state_changed(BTA_TWS_SYNCING, event->state.bluetooth_reason_code);
        break;
        case IBRT_CONN_ACL_PROFILES_CONNECTED:
            report_tws_link_state_changed(BTA_TWS_SYNCED, event->state.bluetooth_reason_code);
        break;
        default:
        break;
        }
    }
    break;
    case IBRT_CONN_EVENT_TW_ROLE_CHANGE_STATE:
    {
        auto event = (ibrt_conn_tw_role_change_state_event *)header;
        if (IBRT_CONN_ROLE_SWAP_COMPLETE == event->role_state)
        {
            auto ui_summary = preview_ui_peek_summary();
            if_tws_role_switch(ui_summary->master_expected, ui_summary->master_expected);
        }
    }
    break;
    case IBRT_CONN_EVENT_MOBILE_CONNECTION_STATE:
    {
        auto event = (ibrt_mobile_conn_state_event *)header;
        switch (event->state.acl_state)
        {
        case IBRT_CONN_ACL_DISCONNECTED:
            check_shutdown();
        break;
        case IBRT_CONN_ACL_CONNECTING:
            report_bt_link_state_changed(&event->addr, BTA_TWS_BT_CONNECTING_EVENT, event->state.bluetooth_reason_code);
        break;
        case IBRT_CONN_ACL_CONNECTING_CANCELED:
            report_bt_link_state_changed(&event->addr, BTA_TWS_BT_CONNECTING_CANCELLED_EVENT, event->state.bluetooth_reason_code);
        break;
        default:
        break;
        }
    }
    break;
    case IBRT_CONN_EVENT_A2DP_STATE:
    {
        auto event = (ibrt_conn_a2dp_state_change *)header;
        if (g_attributes.exit_pairing_on_streaming &&
            bts_bt_sink_conn_get_ibrt_role(&event->addr) != BT_IBRT_MASTER && IBRT_CONN_A2DP_STREAMING == event->a2dp_state)
        {
            preview_ui_request_access_mode(NULL, ACCESS_GENERAL);
        }
    }
    break;
    case IBRT_CONN_EVENT_HFP_STATE:
    {
        auto event = (ibrt_conn_hfp_state_change *)header;
        if (g_attributes.exit_pairing_on_streaming &&
            bts_bt_sink_conn_get_ibrt_role(&event->addr) != BT_IBRT_MASTER && IBRT_CONN_HFP_SCO_OPEN == event->hfp_state)
        {
            preview_ui_request_access_mode(NULL, ACCESS_GENERAL);
        }
    }
    break;
    case IBRT_CONN_EVENT_GLOBAL_STATE:
    {
        auto event = (ibrt_global_state_change_event *)header;
        switch (event->state)
        {
        case IBRT_BLUETOOTH_ENABLED:
            report_bt_subsys_state_changed(BTA_TWS_SUBSYS_ENABLED);
        break;
        case IBRT_BLUETOOTH_DISABLED:
            report_bt_subsys_state_changed(BTA_TWS_SUBSYS_DISABLED);
        break;
        }
    }
    break;
    case IBRT_CONN_EVENT_IBRT_CONNECTION_STATE:
    {
        auto event = (ibrt_connection_state_event *)header;
        switch (event->state.ibrt_state)
        {
        case IBRT_CONN_IBRT_CONNECTED:
            report_bt_profile_exchanged(&event->addr);
        break;
        default:
        break;
        }
    }
    break;
    default:
    break;
    }
}

static bool handle_bt_incoming(const bt_bdaddr_t *addr, const uint8_t cod[3], bt_bdaddr_t *preempt_hint, bt_bdaddr_t *reserve_hint)
{
    if (g_accept_connection_request_callback)
    {
        return g_accept_connection_request_callback(addr, cod, preempt_hint, reserve_hint);
    }

    return true;
}

static bool handle_lea_incoming(const bt_bdaddr_t *addr, bt_bdaddr_t *preempt_hint, bt_bdaddr_t *reserve_hint)
{
    if (g_lea_connection_admitted_callback)
    {
        return g_lea_connection_admitted_callback(addr, preempt_hint, reserve_hint);
    }

    return true;
}

static const bts_tws_to_apps_cbs_t g_tws_cbs =
{
    .keyboard_request_handler   = app_ibrt_keyboard_request_handler_v2,
    .ui_perform_user_action     = app_ibrt_ui_perform_user_action_v2,
};

void _bta_tws_adapter_init(const bta_tws_attributes_t *config)
{
    g_attributes = *config;

    static bts_tws_customer_cb_t customer_callbacks =
    {
        .global_callback = customer_global_callback,
    };
    app_bt_register_customer_callback(&customer_callbacks);

    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        static bt_svc_base_event_callback_t base_event_callback =
        {
            .vender = vender_event_callback,
        };
        bt_svc_base_hci_reg_callback(&base_event_callback);
    }, NULL, 0);

    ibrt_core_param_t reconfig_core_param;
    memset(&reconfig_core_param, 0, sizeof(reconfig_core_param));
    ibrt_core_config_t reconfig_core_env;
    memset(&reconfig_core_env, 0, sizeof(reconfig_core_env));
    bts_tws_config_t tws_config;
    memset(&tws_config, 0, sizeof(tws_config));

    reconfig_core_param.freeman_enable = config->freeman_enable;
    reconfig_core_param.reconnect_ibrt_max_times = config->reconnect_ibrt_max_times;
    reconfig_core_param.support_max_remote_link = BT_DEVICE_NUM; // default support BT_DEVICE_NUM in core.
    reconfig_core_param.lowlayer_monitor_enable = config->lowlayer_monitor_enable;
    reconfig_core_param.llmonitor_report_format = config->llmonitor_report_format;
    reconfig_core_param.llmonitor_report_count = config->llmonitor_report_count;
    reconfig_core_param.allow_sniff_in_sco = config->allow_sniff_in_sco;
    tws_config.is_changed_to_ui_master_on_tws_disconnected = config->is_changed_to_ui_master_on_tws_disconnected;
    reconfig_core_param.profile_concurrency_supported = config->profile_concurrency_supported;

    reconfig_core_env.tws_switch_tx_data_protect = config->tws_switch_tx_data_protect;

    app_tws_ibrt_core_reconfig(&reconfig_core_param, &reconfig_core_env);
    app_tws_conn_update_config(&tws_config);

    bts_tws_if_register_apps_cbs(&g_tws_cbs);

    const struct ui_attribute_t attribute =
    {
        .adv_module = g_attributes.sdk_lea_adv_enable,
#ifdef BT_SVC_MODULE_TWS_BLE_SEAMLESS_SWITCH
        .le_seamless = true,
#else
        .le_seamless = false,
#endif

        .ibrt_whitelist = false,
        .dedicated_activity_for_scan = bt_drv_reg_op_get_max_acl_nb() > BT_DEVICE_NUM + 1,
        .sync_nvrec_minimal = BTA_TWS_NV_MERGE_SCOPE_MINIMAL == g_attributes.nv_merge_scope,

        .enter_pairing_mode_when_all_disconnected = g_attributes.enter_pairing_on_mobile_disconnect,
        .enter_pairing_mode_when_reconnect_fail = g_attributes.enter_pairing_on_reconnect_mobile_failed,
        .enter_pairing_mode_when_record_empty = g_attributes.enter_pairing_on_empty_record,
        .enter_pairing_mode_with_roleswitch = g_attributes.pairing_with_set_nv_master_as_master,
        .enter_pairing_mode_with_reserve_slot = BTA_TWS_PAIRING_DISC_ONE_MOB == g_attributes.paring_with_disc_mob_num,
        .enter_pairing_mode_with_disconnect_all = BTA_TWS_PAIRING_DISC_ALL_MOB == g_attributes.paring_with_disc_mob_num,

        .allow_pairing_mode_only_when_tws_synced_and_both_box_open = g_attributes.allow_pairing_only_when_tws_connected_and_both_open,

        .pairing_mode_timeout = (uint16_t)(g_attributes.pairing_timeout_value / 1000),
        .delay_remove_tws_when_box_closed = (uint16_t)(g_attributes.close_box_delay_tws_disc_timeout / 1000),
        .no_delay_remove_tws_when_single_closed = g_attributes.disc_tws_imm_on_single_bud_closed,
        .page_count_when_tws_supervision_timeout = g_attributes.reconnect_tws_max_times,
        .page_count_when_device_supervision_timeout = g_attributes.reconnect_mobile_max_times,

        .lea_reconnect_duration_when_device_supervision_timeout = (uint16_t)(g_attributes.lea_reconnect_adv_duration_on_link_loss / 1000),
        .delay_page_after_page_timeout = (uint16_t)(g_attributes.reconnect_mobile_wait_response_timeout / 1000),
    };

    const struct ui_request_modifier_t ui_request_modifier =
    {
        .bt_incoming = handle_bt_incoming,
        .lea_incoming = handle_lea_incoming,
    };

    preview_ui_init(&attribute, &ui_request_modifier, on_ui_summary_changed, NULL);
    preview_ui_set_listener(ui_lowerlayer_listener);
    preview_ui_test_init();

    uint8_t conn_mode_raw = nv_record_get_conn_mode();
    auto conn_mode = (const struct nv_conn_mode_t *)&conn_mode_raw;
    preview_ui_request_device_num_max(NULL, conn_mode->multipoint_mode, NULL, 0);

    if (g_attributes.freeman_enable)
    {
        preview_ui_request_config(NULL, CONFIG_PRODUCT_MODE, PRODUCT_FREEMAN);
    }

    preivew_ui_set_block_page_when_streaming(g_attributes.disallow_reconnect_tws_in_streaming_state,
                                             g_attributes.disallow_reconnect_bt_device_in_streaming_state);

    preivew_ui_set_preempt_for_bt(g_attributes.support_steal_connection);

    preivew_ui_set_preempt_when_streaming_for_bt(g_attributes.support_steal_connection_in_sco,
                                          g_attributes.support_steal_connection_in_a2dp_steaming);

#ifdef BLE_HOST_SUPPORT
    bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_BOX, false);
#endif
}

void bta_tws_shutdown()
{
    preview_ui_request_box_state(NULL, BOX_IN_CLOSED, 0, 0);
    preview_ui_request_remove_tws(NULL);

    g_shutdown = true;
    check_shutdown();
}

bta_tws_sync_state_t bta_tws_get_sync_state()
{
    auto ui_summary = preview_ui_peek_summary();
    if (ui_summary->peer_box_state != BOX_UNKNOWN)
    {
        return BTA_TWS_SYNCED;
    }

    if (bts_tws_if_is_tws_link_connected())
    {
        return BTA_TWS_SYNCING;
    }

    return BTA_TWS_DISCONNECTED;
}

bta_tws_box_state_t bta_tws_get_box_state(bool peer)
{
    auto ui_summary = preview_ui_peek_summary();
    if (peer)
    {
        return (bta_tws_box_state_t)ui_summary->peer_box_state;
    }
    else
    {
        return (bta_tws_box_state_t)ui_summary->local_box_state;
    }
}

void bta_tws_box_open_specifying_addrs(const bt_bdaddr_t *bt_addrs, uint8_t bt_count, const bt_bdaddr_t *lea_addrs, uint8_t lea_count)
{
    uint16_t device_page_count = g_attributes.open_reconnect_mobile_max_times;
    uint16_t tws_page_count = g_attributes.open_reconnect_tws_max_times;
    if (g_attributes.open_without_auto_reconnect)
    {
        device_page_count = 0;
        tws_page_count = 0;
    }

    preview_ui_request_box_state_with_addrs(NULL, bt_addrs, bt_count, lea_addrs, lea_count, BOX_IN_OPEN, device_page_count, tws_page_count);

#ifdef BLE_HOST_SUPPORT
    bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_BOX, true);
#endif
}

static void open_case()
{
    struct bdaddr_t bt_addrs[BT_LINK_NUM_MAX] = {};
    struct bdaddr_t lea_addrs[LE_LINK_NUM_MAX] = {};
    uint8_t bt_count = 0, lea_count = 0;
    load_addrs(bt_addrs, &bt_count, lea_addrs, &lea_count);
    bta_tws_box_open_specifying_addrs(bt_addrs, bt_count, lea_addrs, lea_count);
}

static void close_case()
{
    preview_ui_request_box_state(NULL, BOX_IN_CLOSED, 0, 0);
}

static void take_earbud_out_of_case()
{
    uint16_t page_count = PAGE_COUNT_COMMON;
    if (g_attributes.without_reconnect_when_fetch_out_wear_up)
    {
        page_count = 0;
    }
    preview_ui_request_box_state(NULL, BOX_OUT, page_count, page_count);
}

static void put_earbud_in_case()
{
    preview_ui_request_box_state(NULL, BOX_IN_OPEN, 0, 0);
}

static void put_on_earbud()
{
    uint16_t page_count = PAGE_COUNT_COMMON;
    if (g_attributes.without_reconnect_when_fetch_out_wear_up)
    {
        page_count = 0;
    }
    preview_ui_request_box_state(NULL, BOX_OUT_WEARED, page_count, page_count);
}

static void take_off_earbud()
{
    preview_ui_request_box_state(NULL, BOX_OUT, 0, 0);
}

void bta_tws_box_event_entry(bta_tws_box_event_t evt)
{
    switch (evt)
    {
    case BTA_TWS_OPEN:
        open_case();
    break;
    case BTA_TWS_CLOSE:
        close_case();
#ifdef BLE_HOST_SUPPORT
        bes_ble_gap_disconnect_all();
        bes_ble_gap_stop_generic_adv();
        bes_ble_gap_force_switch_adv(BLE_SWITCH_USER_BOX, false);
#endif
    break;
    case BTA_TWS_DOCK:
        put_earbud_in_case();
    break;
    case BTA_TWS_UNDOCK:
        take_earbud_out_of_case();
    break;
    case BTA_TWS_WEAR_UP:
        put_on_earbud();
    break;
    case BTA_TWS_WEAR_DOWN:
        take_off_earbud();
    break;
    default:
    break;
    }
}

void bta_tws_enable_access_mode(bool enable)
{
    preview_ui_request_config(NULL, CONFIG_ACCESSIABLE, enable);
}

bool bta_tws_is_access_mode_enabled(void)
{
    auto ui_summary = preview_ui_peek_summary();
    return ui_summary->configs[CONFIG_ACCESSIABLE];
}

void bta_tws_enable_pairing_mode(bool enable)
{
    if (enable)
    {
        preview_ui_request_access_mode(NULL, ACCESS_PAIRING);
    }
    else
    {
        preview_ui_request_access_mode(NULL, ACCESS_GENERAL);
    }
}

bool bta_tws_is_pairing_mode_enabled()
{
    auto ui_summary = preview_ui_peek_summary();
    return ACCESS_PAIRING == ui_summary->access_mode;
}

void bta_tws_enable_freeman_mode(bool enable)
{
    if (enable)
    {
        preview_ui_request_config(NULL, CONFIG_PRODUCT_MODE, PRODUCT_FREEMAN);
    }
    else
    {
        preview_ui_request_config(NULL, CONFIG_PRODUCT_MODE, PRODUCT_TWS);
    }
}

void bta_tws_connect_bt_device(const bt_bdaddr_t *addr, uint8_t page_count)
{
    preview_ui_request_add_device_soft(NULL, addr, DEVICE_BT, 0, page_count, 0);
}

void bta_tws_connect_all_bt_devices(uint8_t page_count)
{
    preview_ui_request_page_all(NULL, 0, page_count);
}

void bta_tws_remove_bt_device(const bt_bdaddr_t *addr)
{
    preview_ui_request_remove_device(NULL, addr, 1, MAKE_FLAGS(DEVICE_BT));
}

void bta_tws_remove_all_bt_devices(void)
{
    preview_ui_request_remove_all_device(NULL, NULL, 0, MAKE_FLAGS(DEVICE_BT));
}

void bta_tws_connect_lea_device(const bt_bdaddr_t *addr, uint32_t ms)
{
    preview_ui_request_add_device_soft(NULL, addr, DEVICE_LEA, 0, 0, ms / 1000);
}

void bta_tws_remove_device(const bt_bdaddr_t *addr)
{
    preview_ui_request_remove_device(NULL, addr, 1, 0xff);
}

void bta_tws_remove_all_devices(void)
{
    preview_ui_request_remove_all_device(NULL, NULL, 0, 0xff);
}

void bta_tws_remove_bond(const bt_bdaddr_t *addr)
{
    preview_ui_request_remove_bond(NULL, addr, 1);
}

void bta_tws_connect_tws_link(void)
{
    preview_ui_request_page_tws(NULL, 0, 1);
}

void bta_tws_disconnect_tws_link(void)
{
    preview_ui_request_remove_tws(NULL);
}

void bta_tws_clear_all_device_page()
{
    preview_ui_request_clear_all_device_page(NULL);
}

void bta_tws_clear_tws_page()
{
    preview_ui_request_clear_tws_page(NULL);
}

void bta_tws_block_page(bool block)
{
    preivew_ui_set_block_page(block);
}

void bta_tws_block_page_when_streaming(bool block_tws, bool block_device)
{
    preivew_ui_set_block_page_when_streaming(block_tws, block_device);
}

void bta_tws_config_preempt(bool allow_preempt)
{
    preivew_ui_set_preempt_for_bt(allow_preempt);
}

void bta_tws_config_preempt_during_streaming(bool allow_preempt_during_hfp, bool allow_preempt_during_a2dp)
{
    preivew_ui_set_preempt_when_streaming_for_bt(allow_preempt_during_hfp, allow_preempt_during_a2dp);
}

void bta_tws_config_pscan_interval(bta_tws_pscan_scenario_t scenario, uint16_t interval)
{
    switch (scenario)
    {
    case BTA_TWS_PSCAN_SCENARIO_DEFAULT:
        preivew_ui_set_pscan_interval_default(interval);
    break;
    case BTA_TWS_PSCAN_SCENARIO_TWS_SYNCING:
        preivew_ui_set_pscan_interval_during_tws_syncing(interval);
    break;
    case BTA_TWS_PSCAN_SCENARIO_RECONNECTING:
        preivew_ui_set_pscan_interval_during_reconnecting(interval);
    break;
    case BTA_TWS_PSCAN_SCENARIO_A2DP_STREAMING:
        preivew_ui_set_pscan_interval_during_a2dp_streaming(interval);
    break;
    case BTA_TWS_PSCAN_SCENARIO_SCO:
        preivew_ui_set_pscan_interval_during_sco(interval);
    break;
    case BTA_TWS_PSCAN_SCENARIO_LEA_STREAMING:
        preivew_ui_set_pscan_interval_during_lea_streaming(interval);
    break;
    }
}

uint8_t bta_tws_get_device_num_max()
{
    auto ui_summary = preview_ui_peek_summary();
    return ui_summary->configs[CONFIG_DEVICE_NUM_MAX];
}

void bta_tws_set_device_num_max(uint8_t device_num_max, const bt_bdaddr_t reserved_hint[], uint8_t reserved_hint_count)
{
    preview_ui_request_device_num_max(NULL, device_num_max, reserved_hint, reserved_hint_count);
}

void bta_tws_request_ui_role_switch(bt_ui_role_t role_expected)
{
    preview_ui_request_roleswitch(NULL, BT_IBRT_MASTER == role_expected);
}

void bta_tws_block_ui_role_switch(bool block)
{
    preview_ui_request_config(NULL, CONFIG_BLOCK_ROLESWITCH, block);
}

void bta_tws_enable_limited_mode(bool enable)
{
    if (enable)
    {
        preview_ui_request_access_mode(NULL, ACCESS_RENDEZVOUS);
    }
    else
    {
        preview_ui_request_access_mode(NULL, ACCESS_GENERAL);
    }
}

bool bta_tws_is_limited_mode_enabled(void)
{
    auto ui_summary = preview_ui_peek_summary();
    return ACCESS_RENDEZVOUS == ui_summary->access_mode;
}

void bta_tws_get_device_with_lowest_priority(bt_bdaddr_t *addr)
{
    auto ui_summary = preview_ui_peek_summary();
    *addr = ui_summary->lowest_priority;
}

void bta_tws_mark_as_latest_connected_device(const bt_bdaddr_t *addr)
{
    preview_ui_request_touch_device(NULL, addr);
}

void bta_tws_set_preferred_device_for_connection(const bt_bdaddr_t *addr)
{
    preview_ui_request_prefer_device(NULL, addr);
}

void bta_tws_register_ui_secure_request_callback(bool (*cb)(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req))
{
    app_ui_register_ui_secure_request_callback(cb);
}

void bta_tws_get_page_status(const bt_bdaddr_t *addr, bool *paging, bool *page_count_exist)
{
    ibrt_conn_acl_state state = bts_bt_conn_get_dev_acl_state(addr);
    *paging = IBRT_CONN_ACL_CONNECTING == state;

    *page_count_exist = preview_ui_peek_page_entry_exist(addr);
}
