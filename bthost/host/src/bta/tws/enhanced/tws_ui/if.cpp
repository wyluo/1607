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

#include "if.h"
#include "internal.h"
#include "internal_of_apply.h"

#include "consensus.h"
#include "target.h"
#include "bt_apply.h"
#include "le_apply.h"

#include "cmsis_os2.h"

#include "bt_service_buf.h"
#include "bt_service_thread.h"

#include "audio_policy.h"

#include "bts_bt_if.h"
#include "bts_bt_api.h"
#include "bts_bt_conn.h"
#include "app_tws_ibrt.h"
#include "bts_tws_api.h"
#include "bts_tws_conn.h"
#include "bts_ble_api.h"

#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bts_ibrt_conn.h"
#include "bts_tws_ctrl_thread.h"
#include "app_tws_ibrt_cmd_handler.h"

#include "bta_bt_api.h"
#include "bts_am_api.h"

#include "bth_ef.h"
#include "bluetooth_nv_mgr.h"

#if BLE_AUDIO_ENABLED
#include "nvrecord_ble.h"
#include "bts_lea_api.h"
#include "bes_gap_api.h"
#include "bes_aob_api.h"
#include "ble_aob_common.h"
#include "ble_audio_core_api.h"
#include "bts_lea_callback_handler.h"
#endif

#if BLE_HOST_SUPPORT
#include "app_ble.h"
#include "bes_gap_api.h"
#endif

#include "bts_tws_role_switch_ble.h"

typedef void (*bts_runnable_t)(uint8_t *buf, int len);

struct context_t
{
    bool ready;
    bool hook_apply_mark;

    osTimerId_t pairing_timer;
    osTimerId_t check_single_closed_timer;
    osTimerId_t delay_remove_tws_timer;

    osMutexId_t request_packet_mutex;
};
static struct context_t g_context;
static struct ui_summary_t g_summary;
static struct ui_request_modifier_t g_ui_request_modifier;
static ui_summary_changed_callback_t g_summary_changed_callback;

struct sco_chain_context_t
{
    bool sco_chain_master;
    struct bdaddr_t hfp_streaming;
};
static struct sco_chain_context_t g_sco_chain_context; // BT thread

extern int bt_sco_chain_set_master_role(bool is_master);
static void _update_sco_chain_role()
{
    bool hfp_streaming = !bt_is_allzero_bdaddr(g_sco_chain_context.hfp_streaming.address);
    bool ibrt_master = bts_bt_if_is_dev_link_connected(&g_sco_chain_context.hfp_streaming);
    bool sco_chain_master = hfp_streaming && (g_summary.master_expected || ibrt_master);

    if (g_sco_chain_context.sco_chain_master != sco_chain_master)
    {
        bt_sco_chain_set_master_role(sco_chain_master);
        g_sco_chain_context.sco_chain_master = sco_chain_master;
    }
}

static void update_sco_chain_role()
{
    bt_exec_async_0(false, _update_sco_chain_role);
}

static void _sco_chain_set_hfp_streaming(const struct bdaddr_t *addr)
{
    g_sco_chain_context.hfp_streaming = *addr;
    _update_sco_chain_role();
}

static void sco_chain_set_hfp_streaming(const struct bdaddr_t *addr)
{
    bt_exec_async_1(false, _sco_chain_set_hfp_streaming, bt_alloc_param(addr));
}

static uint16_t g_pairing_conhdl; // BT thread

static void pairing_conhdl_clear()
{
    LOG_I("pairing_conhdl: clear 0x%04x", g_pairing_conhdl);
    g_pairing_conhdl = BT_INVALID_HANDLE;
}

static void pairing_conhdl_set(uint16_t conhdl)
{
    LOG_I("pairing_conhdl: set 0x%04x", conhdl);
    g_pairing_conhdl = conhdl;
}

static bool pairing_conhdl_check()
{
    LOG_I("pairing_conhdl: check 0x%04x", g_pairing_conhdl);
    return BT_INVALID_HANDLE == g_pairing_conhdl;
}

static bool pairing_conhdl_cmp(uint16_t conhdl)
{
    LOG_I("pairing_conhdl: cmp 0x%04x 0x%04x", g_pairing_conhdl, conhdl);
    return g_pairing_conhdl == conhdl;
}

static bool compare_CONFIG(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    if (suc_opcode != REQUEST_CONFIG)
    {
        return false;
    }

    auto pre_config_msg = (const struct request_config_msg_t *)pre_header;
    auto suc_config_msg = (const struct request_config_msg_t *)suc_header;
    return pre_config_msg->id == suc_config_msg->id;
}

static bool compare_DEVICE_NUM_MAX(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return suc_opcode == REQUEST_DEVICE_NUM_MAX;
}

static bool compare_DEVICE_FLAG_NUM_MAX(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    if (suc_opcode != REQUEST_DEVICE_FLAG_NUM_MAX)
    {
        return false;
    }

    auto pre_device_flag_num_max_msg = (const struct request_device_flag_num_max_msg_t *)pre_header;
    auto suc_device_flag_num_max_msg = (const struct request_device_flag_num_max_msg_t *)suc_header;
    return pre_device_flag_num_max_msg->flag == suc_device_flag_num_max_msg->flag;
}

static bool compare_ACCESS_MODE(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    if (suc_opcode != REQUEST_ACCESS_MODE)
    {
        return false;
    }

    auto pre_access_mode = (const struct request_access_mode_msg_t *)pre_header;
    auto suc_access_mode = (const struct request_access_mode_msg_t *)suc_header;
    return pre_access_mode->access_mode == suc_access_mode->access_mode ||
           ACCESS_GENERAL == suc_access_mode->access_mode;
}

static bool compare_ROLESWITCH(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return suc_opcode == REQUEST_ROLESWITCH;
}

static bool compare_TOUCH_DEVICE(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    if (suc_opcode != REQUEST_TOUCH_DEVICE)
    {
        return false;
    }

    auto pre_with_addr_msg = (const struct request_with_addr_msg_t *)pre_header;
    auto suc_with_addr_msg = (const struct request_with_addr_msg_t *)suc_header;
    return bdaddrcmp(&pre_with_addr_msg->addr, &suc_with_addr_msg->addr);
}

static bool compare_PREFER_DEVICE(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return suc_opcode == REQUEST_PREFER_DEVICE;
}

static bool _compare_ADD_DEVICE(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header)
{
    auto pre_add_device_msg = (const struct request_add_device_msg_t *)pre_header;
    auto suc_add_device_msg = (const struct request_add_device_msg_t *)suc_header;
    return bdaddrcmp(&pre_add_device_msg->addr, &suc_add_device_msg->addr) &&
           pre_add_device_msg->flag == suc_add_device_msg->flag &&
           pre_add_device_msg->reason == suc_add_device_msg->reason;
}

static bool compare_ADD_DEVICE_SOFT(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    if (suc_opcode != REQUEST_ADD_DEVICE_SOFT)
    {
        return false;
    }
    return _compare_ADD_DEVICE(pre_header, suc_header);
}

static bool compare_ADD_DEVICE_HARD(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    if (suc_opcode != REQUEST_ADD_DEVICE_HARD)
    {
        return false;
    }
    return _compare_ADD_DEVICE(pre_header, suc_header);
}

static bool compare_REMOVE_TWS(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return suc_opcode == REQUEST_REMOVE_TWS;
}

static bool _compare_PAGE(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header)
{
    auto pre_page_count_msg = (const struct request_page_count_msg_t *)pre_header;
    auto suc_page_count_msg = (const struct request_page_count_msg_t *)suc_header;
    return pre_page_count_msg->reason == suc_page_count_msg->reason;
}

static bool compare_PAGE_ALL(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    if (suc_opcode != REQUEST_PAGE_ALL)
    {
        return false;
    }

    return _compare_PAGE(pre_header, suc_header);
}

static bool compare_PAGE_TWS(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    if (suc_opcode != REQUEST_PAGE_TWS)
    {
        return false;
    }

    return _compare_PAGE(pre_header, suc_header);
}

static bool compare_ADV_ALL(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return suc_opcode == REQUEST_ADV_ALL;
}

static bool compare_CLEAR_ALL_DEVICE_PAGE(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return suc_opcode == REQUEST_CLEAR_ALL_DEVICE_PAGE;
}

static bool compare_CLEAR_TWS_PAGE(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return suc_opcode == REQUEST_CLEAR_TWS_PAGE;
}

static bool compare_STREAMING_DEVICE(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return suc_opcode == REQUEST_STREAMING_DEVICE;
}

static bool compare_BOX_STATE(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return REQUEST_BOX_STATE_WITH_ADDRS == suc_opcode || REQUEST_BOX_STATE == suc_opcode;
}

static bool _merge_BOX_STATE(struct ui_request_header_t *pre_header, enum ui_request_opcode_t pre_opcode,
                            struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    auto pre_box_state_msg = (struct request_box_state_msg_t *)pre_header;
    auto suc_box_state_msg = (struct request_box_state_msg_t *)suc_header;

    enum box_state_t latest_box_state = suc_box_state_msg->box_state;

    uint16_t device_page_count = 0;
    uint16_t tws_page_count = 0;
    struct request_box_state_msg_t *selected_msg = suc_box_state_msg;
    if (latest_box_state > BOX_IN_CLOSED)
    {
        device_page_count = MAX(pre_box_state_msg->device_page_count, suc_box_state_msg->device_page_count);
        tws_page_count = MAX(pre_box_state_msg->tws_page_count, suc_box_state_msg->tws_page_count);

        bool pre_with_addrs = pre_opcode == REQUEST_BOX_STATE_WITH_ADDRS;
        bool suc_with_addrs = suc_opcode == REQUEST_BOX_STATE_WITH_ADDRS;
        if (pre_with_addrs && !suc_with_addrs)
        {
            selected_msg = pre_box_state_msg;
        }
    }

    selected_msg->box_state = latest_box_state;
    selected_msg->device_page_count = device_page_count;
    selected_msg->tws_page_count = tws_page_count;

    return selected_msg == suc_box_state_msg;
}

static bool merge_BOX_STATE_WITH_ADDRS(struct ui_request_header_t *pre_header, struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return _merge_BOX_STATE(pre_header, REQUEST_BOX_STATE_WITH_ADDRS, suc_header, suc_opcode);
}

static bool merge_BOX_STATE(struct ui_request_header_t *pre_header, struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode)
{
    return _merge_BOX_STATE(pre_header, REQUEST_BOX_STATE, suc_header, suc_opcode);
}

static void _2consensus_LE_ACL_CONNECTED(struct ui_request_header_t *msg)
{
    auto request = (struct request_lea_incoming_msg_t *)msg;

    request->accept = true;
    memset(&request->preempt_hint, 0, sizeof(request->preempt_hint));
    memset(&request->reserve_hint, 0, sizeof(request->reserve_hint));

    if (consensus_check_flag(&request->addr, DEVICE_LEA) && consensus_any_le_connected(&request->addr))
    {
        return;
    }

    if (g_ui_request_modifier.lea_incoming)
    {
        request->accept = g_ui_request_modifier.lea_incoming(&request->addr, &request->preempt_hint, &request->reserve_hint);
        LOG_I("preview_ui: lea %s accept %d preempt %s reserve %s",
        bdaddr2sstr(&request->addr), request->accept, bdaddr2sstr(&request->preempt_hint), bdaddr2sstr(&request->reserve_hint));
    }
}

static void wrapper_of_handle_consensus_BOX_STATE(const struct consensus_header_t *consensus)
{
    auto msg = (const struct request_box_state_msg_t *)consensus;

    if (BOX_IN_CLOSED == msg->box_state)
    {
        struct bdaddr_t bt_addrs[BT_LINK_NUM_MAX] = {};
        uint8_t count = consensus_peek_devices(bt_addrs);
        for (int index = count - 1; index >= 0; --index)
        {
            nvrec_btdevicerecord record = {};
            nvrec_btdevicerecord *find = NULL;
            if (0 == nv_record_btdevicerecord_find(&bt_addrs[index], &find)) // found
            {
                record = *find;
            }
            else
            {
                continue;
            }
            bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_UPD_DEV_TO_NV_TOP, (void *)&record);
        }
    }

    handle_consensus_BOX_STATE(consensus);
}

static void check_empty_record(const struct ui_summary_t *summary)
{
    if (!summary->master_expected ||
        !g_ui_attribute->enter_pairing_mode_when_record_empty)
    {
        return;
    }

    nvrec_btdevicerecord *records = NULL;
    int bt_records_num = nv_record_get_paired_dev_list(&records); // can be -1
    bool bt_device_records = false;
    for (int index = 0; index < bt_records_num; ++index)
    {
        if (bt_is_allzero_bdaddr(records[index].record.bdAddr.address))
        {
            continue;
        }

        if (MOBILE_LINK == app_tws_ibrt_get_link_type_by_addr(&records[index].record.bdAddr))
        {
            bt_device_records = true;
            break;
        }
    }

    bool le_device_records = false;
#if BLE_AUDIO_ENABLED
    le_device_records = nv_record_get_paired_ble_dev_info_list_num() > 0;
#endif

    if (!bt_device_records && !le_device_records)
    {
        preview_ui_request_access_mode(NULL, ACCESS_PAIRING);
    }
}

#define ADV_DURATION_COMMON 8
static void post_target_of_BOX_STATE_WITH_ADDRS(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    auto msg = (const struct request_box_state_msg_t *)consensus;

    bool tws_synced = summary->peer_box_state != BOX_UNKNOWN;
    if (tws_synced && summary->unsync_state != TWS_UNSYNC_DECIDED)
    {
        check_empty_record(summary);
    }

    if (msg->box_state > BOX_IN_CLOSED)
    {
        le_apply_set_all_adv(ADV_DURATION_COMMON, PAGE_REASON_BOX_STATE_WITH_ADDRS);
    }
}

static void post_target_of_BOX_STATE(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    auto msg = (const struct request_box_state_msg_t *)consensus;

    if (msg->box_state > BOX_IN_CLOSED)
    {
        le_apply_set_all_adv(ADV_DURATION_COMMON, PAGE_REASON_BOX_STATE);
    }
}

static void post_target_of_ACCESS_MODE(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    if (summary->access_mode != ACCESS_PAIRING)
    {
        return;
    }

    if (g_ui_attribute->enter_pairing_mode_with_disconnect_all)
    {
        bts_bt_if_dev_disconnect_all_links();
#if BLE_AUDIO_ENABLED
        ble_audio_disconnect_all_connection();
#endif
    }
    else if (g_ui_attribute->enter_pairing_mode_with_reserve_slot &&
             consensus_peek_count_of_devices() == summary->configs[CONFIG_DEVICE_NUM_MAX])
    {
        bts_bt_if_dev_disconnect_acl_link(&summary->lowest_priority);
#if BLE_AUDIO_ENABLED
        ble_audio_mobile_req_disconnect((ble_bdaddr_t *)&summary->lowest_priority);
#endif
    }
}

static void post_target_of_ADD_DEVICE(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    auto msg = (const struct request_add_device_msg_t *)consensus;

    if (msg->adv_duration)
    {
        le_apply_set_adv(&msg->addr, msg->adv_duration, msg->reason);
    }
}

static void post_target_of_ADV_ALL(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    auto msg = (const struct request_adv_all_msg_t *)consensus;
    le_apply_set_all_adv(msg->duration, msg->reason);
}

static void update_lk(const struct bdaddr_t *addr, const uint8_t lk[16])
{
    nvrec_btdevicerecord record = {};

    nvrec_btdevicerecord *find = NULL;
    if (0 == nv_record_btdevicerecord_find(addr, &find)) // found
    {
        record = *find;
    }
    else
    {
        record.record.bdAddr = *addr;
    }

    memcpy(record.record.linkKey, lk, sizeof(uint8_t[16]));

    bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_LINKKEY_GENERATED, (void *)&record);
}

static void delete_link_key(const struct bdaddr_t *addr)
{
    btif_device_record_t record = {};
    if (bth_ef_nv_find_record(addr, &record) != BT_STS_SUCCESS)
    {
        return;
    }

    bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_AUTHEN_FAILED, addr->address);

    memset(record.linkKey, 0, sizeof(record.linkKey));
    bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_AUTH_FAIL_KEEP, &record);
}

static void post_target_of_BT_ACL_AUTH(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    auto msg = (const struct request_bt_acl_auth_msg_t *)consensus;
    if (msg->reason)
    {
        delete_link_key(&msg->addr);
        check_empty_record(summary);
    }
    else
    {
        update_lk(&msg->addr, msg->lk);
    }

    nv_record_all_ddbrec_print();
}

static void post_target_of_TWS_PAGE_TIMEOUT(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    if (!bt_apply_peek_entry_exist((struct bdaddr_t *)bts_tws_if_get_peer_addr()))
    {
        check_empty_record(summary);
    }
}

static void post_target_of_LE_ACL_CONNECTED(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
#if BLE_AUDIO_ENABLED
    auto msg = (const struct request_lea_incoming_msg_t *)consensus;

    ble_bdaddr_t peer_addr = { .addr_type = BT_ADDR_TYPE_PUBLIC };
    memcpy(peer_addr.addr, msg->addr.address, sizeof(bt_bdaddr_t));
    uint16_t conhdl = bts_ble_gap_get_conhdl_by_conidx(bts_ble_get_conidx_by_addr(&peer_addr));
    if (BT_INVALID_HANDLE == conhdl)
    {
        return;
    }

    app_ble_smp_pairing_confirm(conhdl, true);
#endif
}

static void post_target_of_LE_ACL_DISCONNECTED(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    auto msg = (const struct request_with_addr_and_reason_msg_t *)consensus;
    if (REASON_SUPERVISION_TIMEOUT == msg->reason)
    {
        le_apply_set_adv(&msg->addr, g_ui_attribute->lea_reconnect_duration_when_device_supervision_timeout, PAGE_REASON_SUPERVISION_TIMEOUT);
    }
}

static void post_target_of_REMOVE_BOND(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    auto msg = (const struct request_with_addrs_msg_t *)consensus;
    for (uint8_t index = 0; index < DEVICE_TARGET_CONTEXT_NUM_MAX; ++index)
    {
        const struct bdaddr_t *addr = &msg->addrs[index];
        if (bt_is_allzero_bdaddr(addr->address))
        {
            continue;
        }

        bt_apply_remove_bond(addr);
    }

    check_empty_record(summary);
}

static void post_target_of_TWS_SYNCED(const struct consensus_header_t *consensus, const struct ui_summary_t *summary)
{
    auto msg = (const struct consensus_tws_synced_packet_t *)consensus;
    if (osTimerIsRunning(g_context.pairing_timer) && msg->restart_pairing_timer)
    {
        LOG_I("preview_ui: restart pairing_timer");
        osTimerStop(g_context.pairing_timer);
        osTimerStart(g_context.pairing_timer, g_ui_attribute->pairing_mode_timeout * 1000);
    }

    le_apply_compensate_all_adv_by_box_state();
    check_empty_record(summary);
}

static const struct request_entry_t REQUEST_ENTRIES[] =
{
    [REQUEST_CONFIG] =               { "CONFIG",                    sizeof(struct request_config_msg_t),
                                        compare_CONFIG,                 NULL,   NULL,
                                        handle_consensus_CONFIG,                NULL, },

    [REQUEST_DEVICE_NUM_MAX] =       { "DEVICE_NUM_MAX",            sizeof(struct request_device_num_max_msg_t),
                                        compare_DEVICE_NUM_MAX,         NULL,   NULL,
                                        handle_consensus_DEVICE_NUM_MAX,        NULL, },

    [REQUEST_DEVICE_FLAG_NUM_MAX] =  { "DEVICE_FLAG_NUM_MAX",       sizeof(struct request_device_flag_num_max_msg_t),
                                        compare_DEVICE_FLAG_NUM_MAX,    NULL,   NULL,
                                        handle_consensus_DEVICE_FLAG_NUM_MAX,   NULL, },

    [REQUEST_BOX_STATE_WITH_ADDRS] = { "BOX_STATE_WITH_ADDRS",      sizeof(struct request_box_state_with_addrs_msg_t),
                                        compare_BOX_STATE,              merge_BOX_STATE_WITH_ADDRS, NULL,
                                        handle_consensus_BOX_STATE_WITH_ADDRS,  post_target_of_BOX_STATE_WITH_ADDRS, },

    [REQUEST_BOX_STATE] =            { "BOX_STATE",                 sizeof(struct request_box_state_msg_t),
                                        compare_BOX_STATE,              merge_BOX_STATE,            NULL,
                                        wrapper_of_handle_consensus_BOX_STATE,  post_target_of_BOX_STATE, },

    [REQUEST_ACCESS_MODE] =          { "ACCESS_MODE",               sizeof(struct request_access_mode_msg_t),
                                        compare_ACCESS_MODE,            NULL,   NULL,
                                        handle_consensus_ACCESS_MODE,           post_target_of_ACCESS_MODE, },

    [REQUEST_ROLESWITCH] =           { "ROLESWITCH",                sizeof(struct request_roleswitch_msg_t),
                                        compare_ROLESWITCH,             NULL,   NULL,
                                        handle_consensus_ROLESWITCH,            NULL, },

    [REQUEST_TOUCH_DEVICE] =         { "TOUCH_DEVICE",              sizeof(struct request_with_addr_msg_t),
                                        compare_TOUCH_DEVICE,           NULL,   NULL,
                                        handle_consensus_TOUCH_DEVICE,          NULL, },

    [REQUEST_PREFER_DEVICE] =        { "PREFER_DEVICE",             sizeof(struct request_with_addr_msg_t),
                                        compare_PREFER_DEVICE,          NULL,   NULL,
                                        handle_consensus_PREFER_DEVICE,         NULL, },

    [REQUEST_ADD_DEVICE_SOFT] =      { "ADD_DEVICE_SOFT",           sizeof(struct request_add_device_msg_t),
                                        compare_ADD_DEVICE_SOFT,        NULL,   NULL,
                                        handle_consensus_ADD_DEVICE_SOFT,       post_target_of_ADD_DEVICE, },

    [REQUEST_ADD_DEVICE_HARD] =      { "ADD_DEVICE_HARD",           sizeof(struct request_add_device_msg_t),
                                        compare_ADD_DEVICE_HARD,        NULL,   NULL,
                                        handle_consensus_ADD_DEVICE_HARD,       post_target_of_ADD_DEVICE, },

    [REQUEST_REMOVE_DEVICE] =        { "REMOVE_DEVICE",             sizeof(struct request_device_flags_msg_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_REMOVE_DEVICE,          NULL, },

    [REQUEST_REMOVE_ALL_DEVICE] =    { "REMOVE_ALL_DEVICE",         sizeof(struct request_device_flags_msg_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_REMOVE_ALL_DEVICE,      NULL, },

    [REQUEST_REMOVE_TWS] =           { "REMOVE_TWS",                sizeof(struct ui_request_header_t),
                                        compare_REMOVE_TWS,             NULL,   NULL,
                                        handle_consensus_REMOVE_TWS,            NULL, },

    [REQUEST_PAGE_ALL] =             { "PAGE_ALL",                  sizeof(struct request_page_count_msg_t),
                                        compare_PAGE_ALL,               NULL,   NULL,
                                        handle_consensus_PAGE_ALL,              NULL, },

    [REQUEST_PAGE_TWS] =             { "PAGE_TWS",                  sizeof(struct request_page_count_msg_t),
                                        compare_PAGE_TWS,               NULL,   NULL,
                                        handle_consensus_PAGE_TWS,              NULL, },

    [REQUEST_ADV_ALL] =              { "ADV_ALL",                   sizeof(struct request_adv_all_msg_t),
                                        compare_ADV_ALL,                NULL,   NULL,
                                        NULL,                                   post_target_of_ADV_ALL, },

    [REQUEST_CLEAR_ALL_DEVICE_PAGE] = { "CLEAR_ALL_DEVICE_PAGE",    sizeof(struct ui_request_header_t),
                                        compare_CLEAR_ALL_DEVICE_PAGE,  NULL,   NULL,
                                        handle_consensus_CLEAR_ALL_DEVICE_PAGE, NULL, },

    [REQUEST_CLEAR_TWS_PAGE] =       { "CLEAR_TWS_PAGE",            sizeof(struct ui_request_header_t),
                                        compare_CLEAR_TWS_PAGE,         NULL,   NULL,
                                        handle_consensus_CLEAR_TWS_PAGE,        NULL, },

    [REQUEST_REMOVE_BOND] =          { "REMOVE_BOND",               sizeof(struct request_with_addrs_msg_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_REMOVE_BOND,           post_target_of_REMOVE_BOND, },

    [REQUEST_STREAMING_DEVICE] =     { "STREAMING_DEVICE",          sizeof(struct request_streaming_msg_t),
                                        compare_STREAMING_DEVICE,       NULL,   NULL,
                                        handle_consensus_STREAMING_DEVICE,      NULL },

    [REQUEST_TWS_UNSYNC_CHECKING_TIMEOUT] = { "TWS_UNSYNC_CHECKING_TIMEOUT", sizeof(struct ui_request_header_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_TWS_UNSYNC_CHECKING_TIMEOUT, NULL, },

    [REQUEST_TWS_UNSYNC_DELAYING_TIMEOUT] = { "TWS_UNSYNC_DELAYING_TIMEOUT", sizeof(struct ui_request_header_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_TWS_UNSYNC_DELAYING_TIMEOUT, NULL, },

    [REQUEST_BT_ACL_RAW_CONNECTED] = { "BT_ACL_RAW_CONNECTED",      sizeof(struct request_with_addr_msg_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_BT_ACL_RAW_CONNECTED,  NULL, },

    [REQUEST_BT_ACL_AUTH] =          { "BT_ACL_AUTH",               sizeof(struct request_bt_acl_auth_msg_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_BT_ACL_AUTH,           post_target_of_BT_ACL_AUTH, },

    [REQUEST_BT_ACL_DISCONNECTED] =  { "BT_ACL_DISCONNECTED",       sizeof(struct request_with_addr_and_reason_msg_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_BT_ACL_DISCONNECTED,   NULL, },

    [REQUEST_DEVICE_PAGE_TIMEOUT] =  { "DEVICE_PAGE_TIMEOUT",       sizeof(struct request_with_addr_msg_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_DEVICE_PAGE_TIMEOUT,   NULL, },

    [REQUEST_TWS_PAGE_TIMEOUT] =     { "TWS_PAGE_TIMEOUT",          sizeof(struct ui_request_header_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_TWS_PAGE_TIMEOUT,      post_target_of_TWS_PAGE_TIMEOUT, },

    [REQUEST_LE_ACL_CONNECTED] =     { "LE_ACL_CONNECTED",          sizeof(struct request_lea_incoming_msg_t),
                                        NULL,   NULL,               _2consensus_LE_ACL_CONNECTED,
                                        handle_consensus_LE_ACL_CONNECTED,      post_target_of_LE_ACL_CONNECTED, },

    [REQUEST_LE_ACL_DISCONNECTED] =  { "LE_ACL_DISCONNECTED",       sizeof(struct request_with_addr_and_reason_msg_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_LE_ACL_DISCONNECTED,   post_target_of_LE_ACL_DISCONNECTED, },

    [REQUEST_BT_INCOMING] =          { "BT_INCOMING",               sizeof(struct request_bt_incoming_msg_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_BT_INCOMING,           NULL, },

    [CONSENSUS_TWS_SYNCED] =         { "TWS_SYNCED",                sizeof(struct consensus_tws_synced_packet_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_TWS_SYNCED,            post_target_of_TWS_SYNCED, },

    [CONSENSUS_TWS_UNSYNCED] =       { "TWS_UNSYNCED",              sizeof(struct consensus_tws_unsynced_packet_t),
                                        NULL,   NULL,   NULL,
                                        handle_consensus_TWS_UNSYNCED,          NULL, },
};

#define MTU 256
struct tws_msg_context_t
{
    uint8_t buf[MTU];
    uint16_t offset;
};
static struct tws_msg_context_t g_tws_msg_context;

static void hook_set_signal()
{
    bt_svc_base_thread_send_signal();
}

static void hook_set_apply()
{
    assert_thread();
    g_context.hook_apply_mark = true;
}



struct request_packet_t
{
    struct ui_request_header_t *header;
    enum ui_request_opcode_t opcode;
    uint16_t len;
    void *context;

    struct request_packet_t *next;
};
static struct request_packet_t g_reqeust_packet_head;

static struct request_packet_t *find_request_packet_tail()
{
    struct request_packet_t *p = &g_reqeust_packet_head;

    while (p->next)
    {
        p = p->next;
    }

    return p;
}

static bool compare_request_packet(const struct request_packet_t *pre, const struct request_packet_t *suc)
{
    if (&g_reqeust_packet_head == pre)
    {
        return false;
    }

    if (pre->context != NULL || suc->context != NULL)
    {
        return false;
    }

    if (REQUEST_ENTRIES[pre->opcode].compare)
    {
        return REQUEST_ENTRIES[pre->opcode].compare(pre->header, suc->header, suc->opcode);
    }

    return false;
}

static void merge_reserve_suc(struct request_packet_t *pre, struct request_packet_t *suc)
{
    bt_svc_base_buf_free(pre->header);
    pre->header = suc->header;
    pre->opcode = suc->opcode;
    pre->len = suc->len;
    bt_svc_base_buf_free(suc);
}

static void merge_reserve_pre(struct request_packet_t *pre, struct request_packet_t *suc)
{
    bt_svc_base_buf_free(suc->header);
    bt_svc_base_buf_free(suc);
}

static void merge_request_packet(struct request_packet_t *pre, struct request_packet_t *suc)
{
    ASSERT(compare_request_packet(pre, suc), "%s mismatch", __func__);

    LOG_I("preview_ui: %s %s", __func__, REQUEST_ENTRIES[pre->opcode].str);

    if (REQUEST_ENTRIES[pre->opcode].merge)
    {
        bool reserve_suc = REQUEST_ENTRIES[pre->opcode].merge(pre->header, suc->header, suc->opcode);
        if (reserve_suc)
        {
            merge_reserve_suc(pre, suc);
        }
        else
        {
            merge_reserve_pre(pre, suc);
        }
    }
    else
    {
        merge_reserve_suc(pre, suc);
    }
}

static struct request_packet_t *find_repeated_from(struct request_packet_t *pre_start)
{
    struct request_packet_t *suc_start = pre_start->next;
    while (suc_start)
    {
        const struct request_packet_t *pre_p = pre_start;
        const struct request_packet_t *suc_p = suc_start;

        while (pre_p != suc_start && suc_p && compare_request_packet(pre_p, suc_p))
        {
            pre_p = pre_p->next;
            suc_p = suc_p->next;
        }

        if (pre_p == suc_start)
        {
            return suc_start;
        }

        suc_start = suc_start->next;
    }

    return NULL;
}

static void find_repeated(struct request_packet_t **out_pre, struct request_packet_t **out_suc)
{
    struct request_packet_t *pre = g_reqeust_packet_head.next;
    struct request_packet_t *suc = NULL;
    while (pre)
    {
        suc = find_repeated_from(pre);

        if (suc)
        {
            *out_pre = pre;
            *out_suc = suc;
            return;
        }

        pre = pre->next;
    }
}

static void shrink_request_packet_list()
{
    struct request_packet_t *pre = NULL;
    struct request_packet_t *suc = NULL;
    find_repeated(&pre, &suc);

    if (!pre || !suc)
    {
        return;
    }

    struct request_packet_t *pre_p = pre;
    struct request_packet_t *suc_p = suc;
    while (pre_p != suc)
    {
        struct request_packet_t *pre_next = pre_p->next;
        struct request_packet_t *suc_next = suc_p->next;

        merge_request_packet(pre_p, suc_p);

        if (pre_p->next == suc)
        {
            pre_p->next = suc_next;
        }

        pre_p = pre_next;
        suc_p = suc_next;
    }
}

static void push_request_packet(void *context, enum ui_request_opcode_t opcode, struct ui_request_header_t *header, uint16_t len)
{
    auto node = (struct request_packet_t *)bt_svc_base_buf_malloc(sizeof(struct request_packet_t));
    memset(node, 0, sizeof(*node));
    node->header = header;
    node->opcode = opcode;
    node->len = len;
    node->context = context;

    osMutexAcquire(g_context.request_packet_mutex, osWaitForever);
    struct request_packet_t *tail = find_request_packet_tail();
    tail->next = node;
    shrink_request_packet_list();
    osMutexRelease(g_context.request_packet_mutex);

    hook_set_signal();
}

static struct request_packet_t *move_request_packet()
{
    osMutexAcquire(g_context.request_packet_mutex, osWaitForever);
    struct request_packet_t *node = g_reqeust_packet_head.next;
    g_reqeust_packet_head.next = NULL;
    osMutexRelease(g_context.request_packet_mutex);

    return node;
}



static void flush_tws_msg()
{
    if (0 == g_tws_msg_context.offset)
    {
        return;
    }

    bts_tws_ctrl_send_cmd(APP_TWS_CMD_PREVIEW_UI_CONSENSUS, g_tws_msg_context.buf, g_tws_msg_context.offset);
    g_tws_msg_context.offset = 0;
}

static void pack_tws_msg(uint8_t *buf, uint16_t len)
{
    assert_thread();

    int rest = MTU - g_tws_msg_context.offset;
    int need = sizeof(uint16_t) + len;
    if (rest < need)
    {
        flush_tws_msg();
    }

    if (need <= MTU)
    {
        *(uint16_t *)(g_tws_msg_context.buf + g_tws_msg_context.offset) = len;
        g_tws_msg_context.offset += sizeof(uint16_t);
        memcpy(g_tws_msg_context.buf + g_tws_msg_context.offset, buf, len);
        g_tws_msg_context.offset += len;
    }
    else
    {
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_PREVIEW_UI_CONSENSUS_JUMBO, buf, len);
    }

    hook_set_signal();
}

static void unpack_tws_msg(uint8_t *buf, uint16_t len)
{
    assert_thread();

    int offset = 0;
    while (offset < len)
    {
        uint16_t msg_len = *(uint16_t *)(buf + offset);
        offset += sizeof(uint16_t);
        consensus_handle_tws_msg(buf + offset, msg_len);
        offset += msg_len;
    }
}

static void hook_thread()
{
    assert_thread();

    struct request_packet_t *node = move_request_packet();
    if (node)
    {
        hook_set_apply();
    }

    while (node)
    {
        move_request_and_handle(node->opcode, node->header, node->len, node->context);

        struct request_packet_t *bak = node;
        node = node->next;
        bt_svc_base_buf_free(bak);
    }

    flush_tws_msg();

    if (g_context.hook_apply_mark)
    {
        g_context.hook_apply_mark = false;
        bt_apply_run();
        le_apply_run();
    }
}


static ui_lowerlayer_listener_t g_lowerlayer_listener;
void preview_ui_set_listener(ui_lowerlayer_listener_t lowerlayer_listener)
{
    g_lowerlayer_listener = lowerlayer_listener;
}

static void forward_lowerlayer(const void *data)
{
    if (NULL == g_lowerlayer_listener)
    {
        return;
    }
    g_lowerlayer_listener(data);
}



static void handle_tws_state(const ibrt_conn_tws_conn_state_event *event)
{
    switch(event->state.acl_state)
    {
    case IBRT_CONN_ACL_DISCONNECTED:
    {
        apply_sync_state_trans(APPLY_UNSYNCED);
        consensus_handle_tws_unsynced(event->state.bluetooth_reason_code);
    }
    break;
    case IBRT_CONN_ACL_CONNECTING_FAILURE:
        ui_event_tws_connect_fail();

        if (REASON_PAGE_TIMEOUT == event->state.bluetooth_reason_code)
        {
            auto msg = (struct ui_request_header_t *)bt_svc_base_buf_malloc(sizeof(struct ui_request_header_t));
            memset(msg, 0, sizeof(*msg));
            move_request_and_handle(REQUEST_TWS_PAGE_TIMEOUT, msg, sizeof(*msg), NULL);
        }
    break;
    case IBRT_CONN_ACL_CONNECTED:
    {
        apply_sync_state_trans(APPLY_SYNCING);
        ui_event_tws_raw_connected();
    }
    break;
    case IBRT_CONN_ACL_PROFILES_CONNECTED:
    {
        nv_record_all_ddbrec_print();

        flush_tws_msg();
        apply_sync_state_trans(APPLY_SYNCED);
        bts_tws_conn_connected_sync_user_info();
    }
    break;
    default:
    break;
    }
}

static void check_unsync_ack()
{
    if (apply_check_unsync_initiator())
    {
        return;
    }

    if (!apply_check_unsync_blocked())
    {
        return;
    }

    if (bt_svc_tws_ble_switch_link_check())
    {
        return;
    }

    consensus_unsync_ack();
    apply_sync_state_trans(APPLY_UNSYNCING);
}

static void handle_tws_event(const ibrt_conn_evt_header *header, int len)
{
    switch (header->type)
    {
    case IBRT_CONN_EVENT_TW_CONNECTION_STATE:
    {
        const auto event = (ibrt_conn_tws_conn_state_event *)header;
        handle_tws_state(event);
    }
    break;
    case IBRT_CONN_EVENT_TW_ROLE_CHANGE_STATE:
    {
        auto event = (const ibrt_conn_tw_role_change_state_event *)header;
        if (IBRT_CONN_ROLE_SWAP_COMPLETE == event->role_state)
        {
            update_sco_chain_role();
        }
        else if (IBRT_CONN_ROLE_SWAP_LE_DONE == event->role_state)
        {
            check_unsync_ack();
        }
    }
    break;
    default:
        // ignore
    break;
    }

    hook_set_apply();
    hook_set_signal();
}

static const bts_tws_to_ui_cbs_t tws_event_callback =
{
    .tws_event_notify = [](void *event) -> int
    {
        assert_thread();
        const auto header = (ibrt_conn_evt_header *)event;
        handle_tws_event(header, sizeof(ibrt_conn_event_packet));
        forward_lowerlayer(event);
        return osOK;
    },
    .tws_disconnect_update_ui_master_cfg  = []() -> bool { return true; },
};

static void request_bt_acl_disconnected(const struct bdaddr_t *addr, uint8_t reason)
{
    auto msg = (struct request_with_addr_and_reason_msg_t *)bt_svc_base_buf_malloc(sizeof(struct request_with_addr_and_reason_msg_t));
    memset(msg, 0, sizeof(*msg));
    msg->addr = *addr;
    msg->reason = reason;
    move_request_and_handle(REQUEST_BT_ACL_DISCONNECTED, (struct ui_request_header_t *)msg, sizeof(*msg), NULL);
}

static void request_bt_acl_auth(const struct bdaddr_t *addr, uint8_t reason, const uint8_t lk[16])
{
    auto msg = (struct request_bt_acl_auth_msg_t *)bt_svc_base_buf_malloc(sizeof(struct request_bt_acl_auth_msg_t));
    memset(msg, 0, sizeof(*msg));
    msg->addr = *addr;
    msg->reason = reason;

    ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(addr);
    msg->initiator = p_mobile_info && !app_tws_ibrt_get_phone_connect_happened(p_mobile_info);

    if (lk)
    {
        memcpy(msg->lk, lk, sizeof(uint8_t[16]));
    }

    move_request_and_handle(REQUEST_BT_ACL_AUTH, (struct ui_request_header_t *)msg, sizeof(*msg), NULL);
}

static void handle_bt_acl_state(const ibrt_mobile_conn_state_event *event, int len)
{
    switch (event->state.acl_state)
    {
    case IBRT_CONN_ACL_DISCONNECTED:
    if (event->current_role != BT_IBRT_SLAVE || !bts_tws_if_is_tws_link_connected())
    {
        ui_event_bt_acl_disconnected(&event->addr);
        request_bt_acl_disconnected(&event->addr, event->state.bluetooth_reason_code);

        // TODO move to BT thread
        uint16_t conhdl = bts_bt_get_device_conhdl(&event->addr);
        if (pairing_conhdl_cmp(conhdl))
        {
            pairing_conhdl_clear();
        }
    }
    break;
    case IBRT_CONN_ACL_CONNECTING_FAILURE:
        ui_event_bt_acl_connect_fail(&event->addr, event->state.bluetooth_reason_code);

        if (REASON_PAGE_TIMEOUT == event->state.bluetooth_reason_code)
        {
            auto msg = (struct request_with_addr_msg_t *)bt_svc_base_buf_malloc(sizeof(struct request_with_addr_msg_t));
            memset(msg, 0, sizeof(*msg));
            msg->addr = event->addr;
            move_request_and_handle(REQUEST_DEVICE_PAGE_TIMEOUT, (struct ui_request_header_t *)msg, sizeof(*msg), NULL);
        }
    break;
    case IBRT_CONN_ACL_RAW_CONNECTED:
    {
        ui_event_bt_acl_raw_connected(&event->addr);

        auto msg = (struct request_with_addr_msg_t *)bt_svc_base_buf_malloc(sizeof(struct request_with_addr_msg_t));
        memset(msg, 0, sizeof(*msg));
        msg->addr = event->addr;
        move_request_and_handle(REQUEST_BT_ACL_RAW_CONNECTED, (struct ui_request_header_t *)msg, sizeof(*msg), NULL);
    }
    break;
    case IBRT_CONN_ACL_AUTH_COMPLETE:
        if (!event->state.bluetooth_reason_code) // success
        {
            ui_event_bt_acl_encrypted(&event->addr);

            const uint8_t *lk = NULL;
            nvrec_btdevicerecord *find = NULL;
            if (0 == nv_record_btdevicerecord_find(&event->addr, &find))
            {
                lk = find->record.linkKey;
            }

            request_bt_acl_auth(&event->addr, event->state.bluetooth_reason_code, lk);
            break; // only break when success
        }

    // fall through
    case IBRT_CONN_ACL_SIMPLE_PIARING_COMPLETE:
        if (event->state.bluetooth_reason_code) // fail
        {
            request_bt_acl_auth(&event->addr, event->state.bluetooth_reason_code, NULL);
        }
    break;
    default:
        // ignore
    break;
    }

    hook_set_apply();
    hook_set_signal();
}

#if BLE_AUDIO_ENABLED
#define PREVIEW_UI_SIRK_LEN 16
static void bdaddr2sirk(const struct bdaddr_t *addr, uint8_t out[PREVIEW_UI_SIRK_LEN])
{
    for (uint8_t index = 0; index < PREVIEW_UI_SIRK_LEN; ++index)
    {
        out[index] = addr->address[index % BTIF_BD_ADDR_SIZE];
    }
}

static void refresh_sirk()
{
    uint8_t sirk[PREVIEW_UI_SIRK_LEN];
    memset(sirk, 0, sizeof(sirk));

    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    bdaddr2sirk(&p_tws_ctrl->peer_addr, sirk);

    bes_ble_aob_csip_if_refresh_sirk(sirk);
}
#endif // BLE_AUDIO_ENABLED

static bool (*g_ui_secure_request_callback)(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req);

void app_ui_register_ui_secure_request_callback(bool (*cb)(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req))
{
    g_ui_secure_request_callback = cb;
}

uint8_t app_ui_user_secure_request_handler(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req)
{
    uint8_t ret = 0xff;
    if (g_ui_secure_request_callback)
    {
        ret = (uint8_t)g_ui_secure_request_callback(bdaddr, local_initiate, is_bt_acl, conn_req);
    }
    return ret;
}

static bool security_check(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req)
{
    bool pairing_mode = ACCESS_PAIRING == g_summary.access_mode;

    if (pairing_mode && pairing_conhdl_check())
    {
        if (!conn_req)
        {
            if (is_bt_acl)
            {
                uint16_t conhdl = bts_bt_get_device_conhdl((struct bdaddr_t *)bdaddr);
                pairing_conhdl_set(conhdl);
            }
#if BLE_HOST_SUPPORT
            else
            {
                uint16_t conhdl = app_ble_get_conhdl_from_conidx(app_ble_get_conidx_from_addr((struct ble_bdaddr_t *)bdaddr));
                pairing_conhdl_set(conhdl);
            }
#endif
        }
        return true;
    }

#if BLE_AUDIO_ENABLED
    if (!is_bt_acl && !bts_tws_if_is_nv_master() &&
        consensus_any_le_connected((struct bdaddr_t *)bdaddr))
    {
        return true;
    }
#endif

    if (bts_bt_conn_io_capbility_request_notify_gfps((const bt_bdaddr_t *)bdaddr, local_initiate))
    {
        return true;
    }

    uint8_t user_ret = app_ui_user_secure_request_handler(bdaddr, local_initiate, is_bt_acl, conn_req);
    LOG_I("user secure request=%d", user_ret);
    if (user_ret != 0xff && user_ret != 0)
    {
        return true;
    }

    return false;
}

#if defined(BLE_HOST_SUPPORT)
static bool le_security_check(uint16_t connhdl, const ble_bdaddr_t *p_addr, bool *pending_cfm)
{
    bool check = security_check((void *)p_addr, false, false, false);

#if BLE_AUDIO_ENABLED
    if (!check && !bts_tws_if_is_nv_master())
    {
        LOG_I("preview_ui: %s", __func__);
        *pending_cfm = true;

        struct packet_t
        {
            uint16_t conhdl;
            struct bdaddr_t addr;
        };

        struct packet_t packet
        {
            .conhdl = connhdl,
        };
        memcpy(packet.addr.address, p_addr, BTIF_BD_ADDR_SIZE);

        bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
        {
            auto p_packet = (const struct packet_t *)buf;
            consensus_dbg_security_check(false, p_packet->conhdl, &p_packet->addr);
        }, (uint8_t *)&packet, sizeof(packet));

        return false;
    }
#endif

    return check;
}
#endif /* BLE_HOST_SUPPORT */

static const bts_bt_to_ui_cbs_t bt_event_callback =
{
    .bt_event_notify = [](void *packet) -> int
    {
        const auto header = (ibrt_conn_evt_header *)packet;
        switch (header->type)
        {
        case IBRT_CONN_EVENT_MOBILE_CONNECTION_STATE:
        {
            assert_thread();
            auto event = (const ibrt_mobile_conn_state_event *)header;
            handle_bt_acl_state(event, sizeof(ibrt_mobile_conn_state_event));
        }
        break;
#if BLE_AUDIO_ENABLED
        case IBRT_CONN_EVENT_GLOBAL_STATE:
        {
            auto event = (ibrt_global_state_change_event *)header;
            switch (event->state)
            {
            case IBRT_BLUETOOTH_ENABLED:
                refresh_sirk();
            break;
            case IBRT_BLUETOOTH_DISABLED:
            break;
            }
        }
        break;
#endif // BLE_AUDIO_ENABLED
        default:
        break;
        }
        forward_lowerlayer(packet);

        return osOK;
    },
    .dev_connect_ind = NULL,
    .io_capbility_request = security_check,
};

static void handle_ibrt_state(const ibrt_connection_state_event *event)
{
    switch(event->state.ibrt_state)
    {
    case IBRT_CONN_IBRT_DISCONNECTED:
        ui_event_ibrt_disconnected(&event->addr);
    break;
    case IBRT_CONN_IBRT_ACL_CONNECTED:
        nv_record_all_ddbrec_print();

        ui_event_ibrt_connected(&event->addr);
    break;
    default:
        // ignore
    break;
    }
}

static void handle_ibrt_event(const ibrt_conn_evt_header *header, int len)
{
    switch(header->type)
    {
    case IBRT_CONN_EVENT_IBRT_CONNECTION_STATE:
    {
        auto event = (const ibrt_connection_state_event *)header;
        handle_ibrt_state(event);
    }
    break;
    default:
        // ignore
    break;
    }

    hook_set_apply();
    hook_set_signal();
}

static const bts_ibrt_to_ui_cbs_t ibrt_event_callback =
{
    .ibrt_event_notify = [](void *event) -> int
    {
        assert_thread();
        const auto header = (ibrt_conn_evt_header *)event;
        handle_ibrt_event(header, sizeof(ibrt_conn_event_packet));
        forward_lowerlayer(event);
        return osOK;
    },
};

static void a2dp_state_changed_handler(const bt_bdaddr_t *addr, ibrt_conn_a2dp_state_change *state)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        hook_set_apply();
        hook_set_signal();
    }, NULL, 0);
}

static void hfp_state_changed_handler(const bt_bdaddr_t *addr, ibrt_conn_hfp_state_change *state)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        hook_set_apply();
        hook_set_signal();
    }, NULL, 0);
}

static void acl_incoming_callback(const struct bdaddr_t *addr, const uint8_t *cod)
{
    if (consensus_bt_connected(addr))
    {
        btif_me_response_acl_conn_req((struct bdaddr_t *)addr, false, BTIF_BEC_LIMITED_RESOURCE);
        return;
    }

    uint8_t bt_connected_limited = MIN(g_summary.configs[CONFIG_DEVICE_NUM_MAX], g_summary.device_num_maxs[DEVICE_BT]);
    bool preempt_reached = bt_apply_count_link_status_quo() >= bt_connected_limited;

    if (!bt_apply_get_preempt() && preempt_reached)
    {
        btif_me_response_acl_conn_req((struct bdaddr_t *)addr, false, BTIF_BEC_LIMITED_RESOURCE);
        return;
    }

    if (!bt_apply_get_preempt_when_hfp_streaming() &&
        bts_am_count_connected_sco() && preempt_reached)
    {
        btif_me_response_acl_conn_req((struct bdaddr_t *)addr, false, BTIF_BEC_LIMITED_RESOURCE);
        return;
    }

    if (!bt_apply_get_preempt_when_a2dp_streaming() &&
        bts_am_count_streaming_a2dp() && preempt_reached)
    {
        btif_me_response_acl_conn_req((struct bdaddr_t *)addr, false, BTIF_BEC_LIMITED_RESOURCE);
        return;
    }

    nvrec_btdevicerecord *record = NULL;
    if (nv_record_btdevicerecord_find(addr, &record) && !security_check((void *)addr, 0, true, true))
    {
        btif_me_response_acl_conn_req((struct bdaddr_t *)addr, false, BTIF_BEC_SECURITY_ERROR);
        return;
    }

    auto msg = (struct request_bt_incoming_msg_t *)bt_svc_base_buf_malloc(sizeof(struct request_bt_incoming_msg_t));
    memset(msg, 0, sizeof(*msg));
    msg->addr = *addr;
    memcpy(msg->cod, cod, sizeof(uint8_t[3]));

    msg->accept = true;
    if (g_ui_request_modifier.bt_incoming)
    {
        msg->accept = g_ui_request_modifier.bt_incoming(&msg->addr, msg->cod, &msg->preempt_hint, &msg->reserve_hint);
        LOG_I("preview_ui: bt %s accept %d preempt %s reserve %s",
        bdaddr2sstr(&msg->addr), msg->accept, bdaddr2sstr(&msg->preempt_hint), bdaddr2sstr(&msg->reserve_hint));
    }

    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        auto bt_incoming = *(struct request_bt_incoming_msg_t **)buf;
        struct bdaddr_t bt_incoming_addr = bt_incoming->addr;
        ui_event_bt_acl_incoming(&bt_incoming_addr, bt_incoming->cod);

        uint8_t transaction_id = move_request_and_handle(REQUEST_BT_INCOMING, (struct ui_request_header_t *)bt_incoming, sizeof(*bt_incoming), NULL);
        bt_apply_set_transaction_waiting(&bt_incoming_addr, transaction_id);

        hook_set_apply();
        hook_set_signal();
    }, (uint8_t *)&msg, sizeof(msg));
}

bool app_ui_incoming_extra_conn_req_callback(uint8_t *addr, uint8_t *cod)
{
    acl_incoming_callback((bt_bdaddr_t *)addr, cod);
    return false;
}

static void handle_tws_msg_and_apply(uint8_t *buf, uint16_t len)
{
    bt_svc_base_thread_run_func([](uint8_t *data_buf, int data_len) -> void
    {
        unpack_tws_msg(data_buf, data_len);

        hook_set_apply();
        hook_set_signal();
    }, buf /* copied internally */ , len);
}

static void handle_jumbo_tws_msg_and_apply(uint8_t *buf, uint16_t len)
{
    bt_svc_base_thread_run_func([](uint8_t *data_buf, int data_len) -> void
    {
        consensus_handle_tws_msg(data_buf, data_len);

        hook_set_apply();
        hook_set_signal();
    }, buf /* copied internally */ , len);
}

#if BLE_AUDIO_ENABLED
static int lea_event_callback(void *data)
{
    // here is BT thread

    auto header = (AOB_EVENT_HEADER_T *)data;
    if (header->type != AOB_EVENT_MOB_CONNECTION_STATE &&
        header->type != AOB_EVENT_STREAM_STATUS_CHANGED)
    {
        return 0;
    }

    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        auto event_header = (AOB_EVENT_HEADER_T *)buf;

        switch (event_header->type)
        {
        case AOB_EVENT_MOB_CONNECTION_STATE:
        {
            auto connection_event = (AOB_EVENT_MOB_STATE_T *)buf;
            switch (connection_event->evt_type)
            {
            case BLE_MOB_CONNECTED:
            {
                const auto addr = (struct bdaddr_t *)connection_event->peer_bdaddr.addr;
                ui_event_le_acl_connected(addr);

                auto msg = (struct request_lea_incoming_msg_t *)bt_svc_base_buf_malloc(sizeof(struct request_lea_incoming_msg_t));
                memset(msg, 0, sizeof(*msg));
                msg->addr = *addr;
                uint8_t transaction_id = move_request_and_handle(REQUEST_LE_ACL_CONNECTED, (struct ui_request_header_t *)msg, sizeof(*msg), NULL);
                le_apply_set_transaction_waiting(addr, transaction_id);
            }
            break;
            case BLE_MOB_DISCONNECTED:
            {
                const auto addr = (struct bdaddr_t *)connection_event->peer_bdaddr.addr;
                ui_event_le_acl_disconnected(addr);

                auto msg = (struct request_with_addr_and_reason_msg_t *)bt_svc_base_buf_malloc(sizeof(struct request_with_addr_and_reason_msg_t));
                memset(msg, 0, sizeof(*msg));
                msg->addr = *addr;
                msg->reason = connection_event->state.err_code;
                move_request_and_handle(REQUEST_LE_ACL_DISCONNECTED, (struct ui_request_header_t *)msg, sizeof(*msg), NULL);
            }
            break;
            default:
            break;
            }
        }
        break;
        default:
            //ignore
        break;
        }

        hook_set_apply();
        hook_set_signal();
    }, (uint8_t *)data, sizeof(AOB_EVENT_PACKET));

    return 0;
}
#endif

#if BLE_HOST_SUPPORT
static void ble_global_handler(ble_event_t *event, void *output)
{
    const ble_event_handled_t *p = &(event->p);

    switch (event->evt_type)
    {
    case BLE_DISCONNECT_EVENT:
        if (pairing_conhdl_cmp(p->disconnect_handled.connhdl))
        {
            pairing_conhdl_clear();
        }
    break;
#if !BLE_AUDIO_ENABLED
    case BLE_SMP_CTKD_KEY_DERIVED_EVENT:
    {
        if (!p->ctkd_key_derived.is_linkkey)
        {
            break;
        }

        bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
        {
            auto addr = (const struct bdaddr_t *)buf;
            consensus_dbg_sync_nvrec(addr);
        }, (uint8_t *)p->ctkd_key_derived.peer_addr.address, BTIF_BD_ADDR_SIZE);
    }
    break;
#endif
    default:
    break;
    }
}
#endif

static void handle_request(void *context, enum ui_request_opcode_t opcode, struct ui_request_header_t *header, uint16_t len)
{
    LOG_I("preview_ui: %s %s", __func__, REQUEST_ENTRIES[opcode].str);
    push_request_packet(context, opcode, header, len);
}

void preview_ui_request_config(void *context, enum ui_config_id_t id, uint8_t value)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_config_msg_t);
    auto msg = (struct request_config_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->id = id;
    msg->value = value;
    handle_request(context, REQUEST_CONFIG, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_device_num_max(void *context, uint8_t device_num_max, const struct bdaddr_t *reserved, uint8_t count)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_device_num_max_msg_t);
    auto msg = (struct request_device_num_max_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->device_num_max = device_num_max;
    memcpy(msg->reserved_addrs, reserved, sizeof(struct bdaddr_t) * count);
    handle_request(context, REQUEST_DEVICE_NUM_MAX, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_device_flag_num_max(void *context, enum ui_device_flag_t flag, uint8_t value)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_device_flag_num_max_msg_t);
    auto msg = (struct request_device_flag_num_max_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->flag = flag;
    msg->value = value;
    handle_request(context, REQUEST_DEVICE_FLAG_NUM_MAX, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_box_state_with_addrs(
    void *context, const struct bdaddr_t *bt_addrs, uint8_t bt_count, const struct bdaddr_t *le_addrs, uint8_t le_count,
    enum box_state_t box_state, uint16_t device_page_count, uint16_t tws_page_count)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_box_state_with_addrs_msg_t);
    auto msg = (struct request_box_state_with_addrs_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    memcpy(msg->bt_addrs, bt_addrs, sizeof(struct bdaddr_t) * bt_count);
    memcpy(msg->le_addrs, le_addrs, sizeof(struct bdaddr_t) * le_count);
    msg->box_state = box_state;
    msg->device_page_count = device_page_count;
    msg->tws_page_count = tws_page_count;
    handle_request(context, REQUEST_BOX_STATE_WITH_ADDRS, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_box_state(void *context, enum box_state_t box_state, uint16_t device_page_count, uint16_t tws_page_count)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_box_state_msg_t);
    auto msg = (struct request_box_state_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->box_state = box_state;
    msg->device_page_count = device_page_count;
    msg->tws_page_count = tws_page_count;
    handle_request(context, REQUEST_BOX_STATE, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_access_mode(void *context, enum ui_access_mode_t access_mode)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_access_mode_msg_t);
    auto msg = (struct request_access_mode_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->access_mode = access_mode;
    handle_request(context, REQUEST_ACCESS_MODE, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_roleswitch(void *context, bool master_expected)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_roleswitch_msg_t);
    auto msg = (struct request_roleswitch_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->master_expected = master_expected;
    handle_request(context, REQUEST_ROLESWITCH, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_touch_device(void *context, const struct bdaddr_t *addr)
{
    if (!g_context.ready || bt_is_allzero_bdaddr(addr->address))
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_with_addr_msg_t);
    auto msg = (struct request_with_addr_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->addr = *addr;
    handle_request(context, REQUEST_TOUCH_DEVICE, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_prefer_device(void *context, const struct bdaddr_t *addr)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_with_addr_msg_t);
    auto msg = (struct request_with_addr_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->addr = *addr;
    handle_request(context, REQUEST_PREFER_DEVICE, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_add_device_soft(void *context, const struct bdaddr_t *addr, enum ui_device_flag_t flag, uint8_t reason, uint16_t page_count, uint16_t adv_duration)
{
    if (!g_context.ready || bt_is_allzero_bdaddr(addr->address))
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_add_device_msg_t);
    auto msg = (struct request_add_device_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->addr = *addr;
    msg->flag = flag;
    msg->reason = reason;
    msg->page_count = page_count;
    msg->adv_duration = adv_duration;
    handle_request(context, REQUEST_ADD_DEVICE_SOFT, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_add_device_hard(void *context, const struct bdaddr_t *addr, enum ui_device_flag_t flag, uint8_t reason, uint16_t page_count, uint16_t adv_duration)
{
    if (!g_context.ready || bt_is_allzero_bdaddr(addr->address))
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_add_device_msg_t);
    auto msg = (struct request_add_device_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->addr = *addr;
    msg->flag = flag;
    msg->reason = reason;
    msg->page_count = page_count;
    msg->adv_duration = adv_duration;
    handle_request(context, REQUEST_ADD_DEVICE_HARD, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_remove_device(void *context, const struct bdaddr_t *addrs, uint8_t count, uint8_t flags)
{
    if (!g_context.ready || 0 == count)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_device_flags_msg_t);
    auto msg = (struct request_device_flags_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    memcpy(msg->addrs, addrs, sizeof(struct bdaddr_t) * count);
    msg->flags = flags;
    handle_request(context, REQUEST_REMOVE_DEVICE, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_remove_all_device(void *context, const struct bdaddr_t *reserved, uint8_t count, uint8_t flags)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_device_flags_msg_t);
    auto msg = (struct request_device_flags_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    memcpy(msg->addrs, reserved, sizeof(struct bdaddr_t) * count);
    msg->flags = flags;
    handle_request(context, REQUEST_REMOVE_ALL_DEVICE, (struct ui_request_header_t *)msg, LEN);
}



void preview_ui_request_remove_tws(void *context)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct ui_request_header_t);
    auto msg = (struct ui_request_header_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    handle_request(context, REQUEST_REMOVE_TWS, msg, LEN);
}

void preview_ui_request_page_all(void *context, uint8_t reason, uint8_t count)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_page_count_msg_t);
    auto msg = (struct request_page_count_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->count = count;
    msg->reason = reason;
    handle_request(context, REQUEST_PAGE_ALL, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_page_tws(void *context, uint8_t reason, uint8_t count)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_page_count_msg_t);
    auto msg = (struct request_page_count_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->count = count;
    msg->reason = reason;
    handle_request(context, REQUEST_PAGE_TWS, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_adv_all(void *context, uint8_t reason, uint8_t duration)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_adv_all_msg_t);
    auto msg = (struct request_adv_all_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->duration = duration;
    msg->reason = reason;
    handle_request(context, REQUEST_ADV_ALL, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_remove_bond(void *context, const struct bdaddr_t *addrs, uint8_t count)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_with_addrs_msg_t);
    auto msg = (struct request_with_addrs_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    memcpy(msg->addrs, addrs, sizeof(struct bdaddr_t) * count);
    handle_request(context, REQUEST_REMOVE_BOND, (struct ui_request_header_t *)msg, LEN);
}

void preview_ui_request_active_device(void *context, const struct bdaddr_t *addr)
{
    if (!g_context.ready)
    {
        return;
    }

    LOG_I("preview_ui: active %s", bdaddr2sstr(addr));

    if (g_ui_attribute->ibrt_whitelist)
    {
        bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
        {
            bt_apply_set_ibrt_whitelist(SLOT_ACTIVE, (struct bdaddr_t *)buf);

            hook_set_apply();
            hook_set_signal();
        }, (uint8_t *)addr, sizeof(*addr));
    }
}

void preview_ui_request_streaming_device(void *context, const struct bdaddr_t *addr, enum ui_stream_type_t type)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct request_streaming_msg_t);
    auto msg = (struct request_streaming_msg_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    msg->addr = *addr;
    msg->type = type;
    handle_request(context, REQUEST_STREAMING_DEVICE, (struct ui_request_header_t *)msg, LEN);

    struct bdaddr_t hfp_streaming = {};
    if (STREAM_HFP == type)
    {
        hfp_streaming = *addr;
    }
    sco_chain_set_hfp_streaming(&hfp_streaming);
}

void preview_ui_request_clear_all_device_page(void *context)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct ui_request_header_t);
    auto msg = (struct ui_request_header_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    handle_request(context, REQUEST_CLEAR_ALL_DEVICE_PAGE, msg, LEN);
}

void preview_ui_request_clear_tws_page(void *context)
{
    if (!g_context.ready)
    {
        return;
    }

    constexpr uint16_t LEN = sizeof(struct ui_request_header_t);
    auto msg = (struct ui_request_header_t *)bt_svc_base_buf_malloc(LEN);
    memset(msg, 0, sizeof(*msg));
    handle_request(context, REQUEST_CLEAR_TWS_PAGE, msg, LEN);
}

static void request_destructor(void *buf, uint16_t len)
{
    bt_svc_base_buf_free(buf);
}

static void if_access_mode_change(enum ui_access_mode_t before, enum ui_access_mode_t after, bool master_expected)
{
    if (after != before)
    {
        pairing_conhdl_clear();
    }

    bool active = bts_tws_if_is_nv_master() || !bts_tws_if_is_tws_link_connected();
    if (!active || ACCESS_GENERAL == after)
    {
        osTimerStop(g_context.pairing_timer);
    }
    else if (!osTimerIsRunning(g_context.pairing_timer) && ACCESS_PAIRING == after)
    {
        osTimerStart(g_context.pairing_timer, g_ui_attribute->pairing_mode_timeout * 1000);
    }
}

#define DELAY_REMOVE_TWS_CHECK 600
static void if_delay_remove_tws(enum tws_unsync_state_t before, enum tws_unsync_state_t after)
{
    if (!bts_tws_if_is_nv_master())
    {
        osTimerStop(g_context.check_single_closed_timer);
        osTimerStop(g_context.delay_remove_tws_timer);
        return;
    }

    bool any_running = osTimerIsRunning(g_context.check_single_closed_timer) ||
                       osTimerIsRunning(g_context.delay_remove_tws_timer);
    if (before == after && any_running)
    {
        return;
    }

    osTimerStop(g_context.check_single_closed_timer);
    osTimerStop(g_context.delay_remove_tws_timer);
    switch (after)
    {
    case TWS_UNSYNC_STATE_NONE:
    break;
    case TWS_UNSYNC_CHECKING:
        osTimerStart(g_context.check_single_closed_timer, DELAY_REMOVE_TWS_CHECK);
    break;
    case TWS_UNSYNC_DELAYING:
    {
        uint16_t delay = g_ui_attribute->delay_remove_tws_when_box_closed;
        ASSERT(delay, "illegal unsync_state");
        osTimerStart(g_context.delay_remove_tws_timer, delay * 1000);
    }
    break;
    case TWS_UNSYNC_DECIDED:
    break;
    }
}

static void if_unsync_decided(enum tws_unsync_state_t before, enum tws_unsync_state_t after)
{
    if (TWS_UNSYNC_DECIDED == before || TWS_UNSYNC_DECIDED != after)
    {
        return;
    }

    if (g_ui_attribute->le_seamless)
    {
        apply_sync_state_trans(APPLY_UNSYNCING_WAIT_NV_MASTER);
    }
    else
    {
        apply_sync_state_trans(APPLY_UNSYNCING);
    }

    check_unsync_ack();
}

static void consensus_handled(const struct ui_summary_t *summary_after, void *context)
{
    struct ui_summary_t summary_before = g_summary;
    g_summary = *summary_after;

    if_unsync_decided(summary_before.unsync_state, summary_after->unsync_state);

    if (summary_before.master_expected != summary_after->master_expected)
    {
        update_sco_chain_role();
    }

    if_access_mode_change(summary_before.access_mode, summary_after->access_mode, summary_after->master_expected);
    if_delay_remove_tws(summary_before.unsync_state, summary_after->unsync_state);

    if (g_summary_changed_callback)
    {
        g_summary_changed_callback(&summary_before, summary_after);
    }
}

static void preview_master_expected(bool master_expected)
{
    if (g_summary.master_expected == master_expected || master_expected)
    {
        return;
    }

    app_ibrt_internal_gfps_role_switch_prepare();
}

static void pairing_timeout(void *argument)
{
    preview_ui_request_access_mode(NULL, ACCESS_GENERAL);
}

static void check_single_closed_timeout(void *argument)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        constexpr uint16_t LEN = sizeof(struct ui_request_header_t);
        auto msg = (struct ui_request_header_t *)bt_svc_base_buf_malloc(LEN);
        memset(msg, 0, sizeof(*msg));
        move_request_and_handle(REQUEST_TWS_UNSYNC_CHECKING_TIMEOUT, msg, LEN, NULL);

        hook_set_apply();
        hook_set_signal();
    }, NULL, 0);
}

static void delay_remove_tws_timeout(void *argument)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        constexpr uint16_t LEN = sizeof(struct ui_request_header_t);
        auto msg = (struct ui_request_header_t *)bt_svc_base_buf_malloc(LEN);
        memset(msg, 0, sizeof(*msg));
        move_request_and_handle(REQUEST_TWS_UNSYNC_DELAYING_TIMEOUT, msg, LEN, NULL);

        hook_set_apply();
        hook_set_signal();
    }, NULL, 0);
}

static void trigger_changed_handler(const struct bdaddr_t *addr)
{
    LOG_I("preview_ui: triggered %s", bdaddr2sstr(addr));

    if (g_ui_attribute->ibrt_whitelist)
    {
        bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
        {
            bt_apply_set_ibrt_whitelist(SLOT_TRIGGERED, (struct bdaddr_t *)buf);

            hook_set_apply();
            hook_set_signal();
        }, (uint8_t *)addr, sizeof(*addr));
    }
}

extern struct ui_attribute_t g_ui_attribute_value;
void preview_ui_init(const struct ui_attribute_t *attribute, const struct ui_request_modifier_t *ui_request_modifier,
                     ui_summary_changed_callback_t summary_changed_callback, trigger_changed_handler_registrar_t trigger_changed_handler_registrar)
{
    ASSERT(!g_context.ready, "reinitial unsupported");
    nv_record_all_ddbrec_print();

    g_context.ready = true;
    if (ui_request_modifier)
    {
        g_ui_request_modifier = *ui_request_modifier;
    }
    g_summary_changed_callback = summary_changed_callback;
    g_context.pairing_timer = osTimerNew(pairing_timeout, osTimerOnce, NULL, NULL);
    g_context.check_single_closed_timer = osTimerNew(check_single_closed_timeout, osTimerOnce, NULL, NULL);
    g_context.delay_remove_tws_timer = osTimerNew(delay_remove_tws_timeout, osTimerOnce, NULL, NULL);
    g_context.request_packet_mutex = osMutexNew(NULL);

    g_summary.master_expected = true;

    bts_tws_reg_tws_share_info_cb(consensus_send_sync_tws_msg);
    bts_tws_conn_register_ui_cbs(&tws_event_callback);
    set_preview_ui_consensus_tws_msg_handler(handle_tws_msg_and_apply, handle_jumbo_tws_msg_and_apply);

    bts_bt_conn_register_ui_cbs(&bt_event_callback);
    bts_ibrt_conn_register_ui_cbs(&ibrt_event_callback);

    static const app_ibrt_profiles_hook_cb profiles_hooks =
    {
        .ibrt_a2dp_state_changed_hook                   = a2dp_state_changed_handler,
        .ibrt_hfp_state_changed_hook                    = hfp_state_changed_handler,
    };
    bts_bt_sink_register_ui_profile_hook_callbcak(&profiles_hooks);
    app_ibrt_conn_reg_super_handle_connect_req_cb([](bt_bdaddr_t *addr, uint8_t *cod) -> bool
    {
        acl_incoming_callback(addr, cod);
        return true;
    });

#if BLE_AUDIO_ENABLED
    bts_lea_register_ui_cb(lea_event_callback);
#endif

#if BLE_HOST_SUPPORT
    bes_ble_gap_core_register_global_handler(ble_global_handler);
    bts_ble_gap_smp_pairing_request_cb_register(le_security_check);
#endif

    g_ui_attribute_value = *attribute;

    if (trigger_changed_handler_registrar)
    {
        trigger_changed_handler_registrar(trigger_changed_handler);
    }

    consensus_init(pack_tws_msg, bts_tws_conn_send_share_info_complete_evt,
        request_destructor, consensus_handled, preview_master_expected, REQUEST_ENTRIES);

    bt_apply_init();
    le_apply_init();
    bt_svc_base_thread_add_task(hook_thread);

    preview_ui_request_box_state(NULL, BOX_IN_CLOSED, 0, 0);
}

const struct ui_summary_t *preview_ui_peek_summary()
{
    return &g_summary;
}

bool preview_ui_peek_page_entry_exist(const struct bdaddr_t *addr)
{
    return bt_apply_peek_entry_exist(addr);
}

void preivew_ui_set_block_page(bool value)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        bt_apply_set_block_page(*buf);
    }, (uint8_t *)&value, sizeof(value));
}

void preivew_ui_set_block_page_when_streaming(bool value4tws, bool value4device)
{
    struct packet_t
    {
        bool value4tws;
        bool value4device;
    };

    struct packet_t packet =
    {
        .value4tws = value4tws,
        .value4device = value4device,
    };

    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        auto p_packet = (const struct packet_t *)buf;
        bt_apply_set_block_page_when_streaming(p_packet->value4tws, p_packet->value4device);
    }, (uint8_t *)&packet, sizeof(packet));
}

void preivew_ui_set_preempt_for_bt(bool value)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        bt_apply_set_preempt(*buf);
    }, (uint8_t *)&value, sizeof(value));
}

void preivew_ui_set_preempt_when_streaming_for_bt(bool value4hfp, bool value4a2dp)
{
    struct packet_t
    {
        bool value4hfp;
        bool value4a2dp;
    };

    struct packet_t packet =
    {
        .value4hfp = value4hfp,
        .value4a2dp = value4a2dp,
    };

    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        auto p_packet = (const struct packet_t *)buf;
        bt_apply_set_preempt_when_streaming(p_packet->value4hfp, p_packet->value4a2dp);
    }, (uint8_t *)&packet, sizeof(packet));
}

void preivew_ui_set_preempt_for_lea(bool value)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        le_apply_set_preempt(*buf);
    }, (uint8_t *)&value, sizeof(value));
}

void preivew_ui_set_pscan_interval_default(uint16_t value)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        bt_apply_set_pscan_interval_default(*(uint16_t *)buf);
    }, (uint8_t *)&value, sizeof(value));
}

void preivew_ui_set_pscan_interval_during_tws_syncing(uint16_t value)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        bt_apply_set_pscan_interval_during_tws_syncing(*(uint16_t *)buf);
    }, (uint8_t *)&value, sizeof(value));
}

void preivew_ui_set_pscan_interval_during_reconnecting(uint16_t value)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        bt_apply_set_pscan_interval_during_reconnecting(*(uint16_t *)buf);
    }, (uint8_t *)&value, sizeof(value));
}

void preivew_ui_set_pscan_interval_during_a2dp_streaming(uint16_t value)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        bt_apply_set_pscan_interval_during_a2dp_streaming(*(uint16_t *)buf);
    }, (uint8_t *)&value, sizeof(value));
}

void preivew_ui_set_pscan_interval_during_sco(uint16_t value)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        bt_apply_set_pscan_interval_during_sco(*(uint16_t *)buf);
    }, (uint8_t *)&value, sizeof(value));
}

void preivew_ui_set_pscan_interval_during_lea_streaming(uint16_t value)
{
    bt_svc_base_thread_run_func([](uint8_t *buf, int len) -> void
    {
        bt_apply_set_pscan_interval_during_lea_streaming(*(uint16_t *)buf);
    }, (uint8_t *)&value, sizeof(value));
}
