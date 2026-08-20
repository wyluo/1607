/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "cmsis_os.h"
#include <string.h>
#include "bluetooth_bt_api.h"
#include "audio_policy.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_api.h"
#include "app_ui_queues.h"
#include "app_ui_bt_device.h"
#include "app_ui_le_device.h"
#include "app_ui_mobile_cache_event.h"
#include "bts_tws_channel.h"
#include "bt_drv_interface.h"
#include "bthost_logger.h"
#include "nvrecord_ble.h"
#include "bud_event_entry.h"
#include "app_ui_monitor.h"
#include "app_audio_active_device_manager.h"

#if BLE_AUDIO_ENABLED
#include "bluetooth_ble_api.h"
#include "app_ui_api.h"
#include "bt_svc_lea_gap.h"
#endif
#include "bts_ibrt_tws_switch.h"
#include "bts_module_if.h"
#include "bluetooth_nv_mgr.h"
#include "bts_ibrt_link_cmd_handler.h"
#include "bts_tws_conn.h"
#include "bts_ibrt_conn.h"
#include "bts_bt_conn.h"

#define UI_MAX_RETRY_IBRT_TIMES (3)

extern app_ui_btmob_sm_t *app_ui_find_local_link_info_by_addr(const bt_bdaddr_t *addr);

static bool app_ui_btmob_sm_is_allowed_to_start_ibrt(const bt_bdaddr_t *addr)
{
    bud_box_state l_box_state = app_ui_get_local_box_state();
    bud_box_state p_box_state = app_ui_get_peer_box_state();
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
    app_ui_btmob_sm_t *p_mobile_link_sm = NULL;
    p_mobile_link_sm = app_ui_find_local_link_info_by_addr(addr);

    if (!addr)
    {
        LOG_I("not allowed to start ibrt if addr is null");
        return false;
    }

    if (bts_ibrt_conn_is_ibrt_connected(addr))
    {
        LOG_I("not allowed to start ibrt if ibrt already connected");
        return false;
    }

    if (bt_host_cfg->pts_test_dont_bt_role_switch)
    {
        LOG_I("not allowed to start ibrt if PTS test");
        return false;
    }

    if (!bts_bt_conn_dev_acl_link_connected(addr))
    {
        LOG_I("not allowed to start ibrt if no mobile_handle");
        return false;
    }

    if (!bts_tws_channel_is_connected())
    {
        LOG_I("not allowed to start ibrt if bes_audio is not connected");
        return false;
    }

    if (app_ui_is_destroying_bt_device(p_mobile_link_sm))
    {
        LOG_I("not allowed to start ibrt if mobile link is destroying");
        return false;
    }

    if (l_box_state == IBRT_IN_BOX_CLOSED && p_box_state < IBRT_OUT_BOX)
    {
        LOG_I("not allowed to start ibrt if both in box closed");
        return false;
    }

    if (p_box_state == IBRT_IN_BOX_CLOSED)
    {
        LOG_I("not allowed to start ibrt if peer in box closed");
        return false;
    }

    return true;
}

ibrt_status_t app_ui_dev_connect_ibrt_link(const bt_bdaddr_t *addr)
{
    if (app_ui_btmob_sm_is_allowed_to_start_ibrt(addr))
    {
        if (bts_ibrt_if_dev_connect_ibrt_link(addr)== IBRT_STATUS_SUCCESS)
        {
            app_ui_cancel_all_connecting_bt_device(true);
            return IBRT_STATUS_SUCCESS;
        }
        else
        {
            return IBRT_STATUS_ERROR_INVALID_STATE;
        }
    }
    else
    {
        return IBRT_STATUS_ERROR_OP_NOT_ALLOWED;
    }
}

static bool app_ui_btmob_sm_prehandle_enter_pairing_switch(void)
{
    bool is_nv_master = bts_tws_if_is_nv_master();
    bool is_tws_master = (bts_core_get_ui_role() == BT_IBRT_MASTER);
    auto cfg = app_ui_get_config();

    if (cfg->pairing_with_set_nv_master_as_master && is_nv_master != is_tws_master)
    {
        return true;
    }

    return false;
}

extern void app_ui_send_mobile_connect_event(const bt_bdaddr_t *mobile_addr, uint8_t reconnect_type, uint16_t choice_max_try_times);
void app_ui_btmob_sm_reconnect_timer_callback(void const *mobile_link_sm)
{
    app_ui_btmob_sm_t *reconnect_device = (app_ui_btmob_sm_t *)mobile_link_sm;

    LOG_I("[MOBBT-SM %d] %p timeout,start reconnect", reconnect_device->link_id, reconnect_device->reconnect_delay_timer_id);
    app_ui_send_mobile_connect_event(&reconnect_device->current_addr, APP_UI_MOBILE_INTERNAL_RECONNECT, 0);
}


extern bool app_ui_sync_page_params(app_ui_btmob_sm_t *me);

void app_ui_btmob_sm_init_reconnect_param(app_ui_btmob_sm_t *mobile_link_sm, const app_ui_reconn_type_t reconnect_type, uint16_t max_try_times)
{
    auto cfg = app_ui_get_config();

    if (reconnect_type != APP_UI_MOBILE_INTERNAL_RECONNECT
        && reconnect_type != APP_UI_MOBILE_RS_CONTINUE_RECONNECT
        && reconnect_type != APP_UI_MOBILE_STRAMING_CLOSED_CONTINUE_RECONNECT
        && reconnect_type != APP_UI_MOBILE_IBRT_COMPLETED_CONTINUE_RECONNECT)
    {
        LOG_I("record reconnect_type,Except the type of internal");
        mobile_link_sm->reconnect_type = reconnect_type;
    }
    switch (reconnect_type)
    {
        case APP_UI_MOBILE_IBRT_COMPLETED_CONTINUE_RECONNECT:
        case APP_UI_MOBILE_STRAMING_CLOSED_CONTINUE_RECONNECT:
        {
            if (mobile_link_sm->continue_try_type == APP_UI_STREAM_STOP_CONTINUE_BY_OPEN_BOX)
            {
                mobile_link_sm->max_try_reconnect_times = (cfg->open_reconnect_mobile_max_times > 0)
                                ? (cfg->open_reconnect_mobile_max_times)
                                : 0;
                mobile_link_sm->mobile_try_reconnect_times = 0;
            }
            else if (mobile_link_sm->continue_try_type == APP_UI_STREAM_STOP_CONTINUE_BY_UNDOCK_BOX)
            {
                mobile_link_sm->max_try_reconnect_times = (cfg->without_reconnect_when_fetch_out_wear_up > 0)
                        ? (0)
                        : (1);
                mobile_link_sm->mobile_try_reconnect_times = 0;
            }
            else if (mobile_link_sm->continue_try_type == APP_UI_STREAM_STOP_CONTINUE_BY_OTHER_BOX)
            {
                mobile_link_sm->max_try_reconnect_times = mobile_link_sm->continue_run_max_times;
                mobile_link_sm->mobile_try_reconnect_times = mobile_link_sm->continue_run_try_times +1;
            }
            break;
        }
        case APP_UI_MOBILE_MASTER_CHOICE_CONNECT:
            mobile_link_sm->max_try_reconnect_times = max_try_times;
            mobile_link_sm->mobile_try_reconnect_times = 1;
            break;
        case APP_UI_MOBILE_LINK_LOSS_RECONNCET:
            mobile_link_sm->max_try_reconnect_times = cfg->reconnect_mobile_max_times;
            mobile_link_sm->mobile_try_reconnect_times = 0;
            break;
        case APP_UI_MOBILE_OPEN_BOX_RECONNCET:
            mobile_link_sm->max_try_reconnect_times = cfg->open_reconnect_mobile_max_times;
            mobile_link_sm->mobile_try_reconnect_times = 1;
            break;
        case APP_UI_MOBILE_RS_CONTINUE_RECONNECT:
            mobile_link_sm->max_try_reconnect_times = mobile_link_sm->peer_try_reconnect_max_times;
            mobile_link_sm->mobile_try_reconnect_times = (mobile_link_sm->peer_try_reconnect_times + 1);
            if (mobile_link_sm->max_try_reconnect_times == 0)
            {
                if (mobile_link_sm->peer_continue_try_type == APP_UI_STREAM_STOP_CONTINUE_BY_OPEN_BOX)
                {
                    mobile_link_sm->max_try_reconnect_times = (cfg->open_reconnect_mobile_max_times > 0)
                                ? (cfg->open_reconnect_mobile_max_times)
                                : 0;
                    mobile_link_sm->mobile_try_reconnect_times = 0;
                }
                else if (mobile_link_sm->peer_continue_try_type == APP_UI_STREAM_STOP_CONTINUE_BY_UNDOCK_BOX)
                {
                    mobile_link_sm->max_try_reconnect_times = (cfg->without_reconnect_when_fetch_out_wear_up > 0)
                        ? (0)
                        : (1);
                    mobile_link_sm->mobile_try_reconnect_times = 0;
                }
                else if (mobile_link_sm->peer_continue_try_type == APP_UI_STREAM_STOP_CONTINUE_BY_OTHER_BOX)
                {
                    mobile_link_sm->max_try_reconnect_times = mobile_link_sm->peer_continue_run_max_times;
                    mobile_link_sm->mobile_try_reconnect_times = mobile_link_sm->peer_continue_run_try_times +1;
                }
                break;
            }
        default:
            break;
    }
        app_ui_sync_page_params(mobile_link_sm);
        LOG_I("(link:%d)init_reconnect_params:type:%d max:%d curr:%d",mobile_link_sm->link_id,mobile_link_sm->reconnect_type,mobile_link_sm->max_try_reconnect_times,mobile_link_sm->mobile_try_reconnect_times);
}

static inline void app_ui_btmob_sm_reset_run_result(app_ui_btmob_sm_t* mobile_link_sm)
{
    mobile_link_sm->evt_run_result.complete_evt = APP_UI_EV_NONE;
}

void static inline app_ui_btmob_sm_set_evt_run_complete(app_ui_btmob_sm_t *me)
{
    if (me->active_evt != APP_UI_EV_NONE) {
        LOG_I("[MOBBT-SM %d] evt:%s run complete", me->link_id, app_ui_event_to_string(me->active_evt));
        me->evt_run_result.complete_evt = me->active_evt;
        me->active_evt = APP_UI_EV_NONE;
        me->last_evt_run_complete = true;
    }
}

bool app_ui_btmob_sm_get_evt_run_status(app_ui_btmob_sm_t *me)
{
    return me->last_evt_run_complete;
}

void app_ui_btmob_sm_get_evt_run_result(app_ui_btmob_sm_t *mobile_link_sm,
                                        link_evt_run_result_t *run_result)
{
    run_result->complete_evt = mobile_link_sm->evt_run_result.complete_evt;
}
bool app_ui_btmob_sm_allow_mobile_reconnect_by_local_status(app_ui_btmob_sm_t *me)
{
    bta_tws_attributes_t *p_link_config = app_ui_get_config();
    bool streaming = (app_bt_audio_count_streaming_a2dp() || app_bt_audio_count_connected_sco());
    LOG_D("%s: is streaming: %d", __func__, streaming);

    if (app_ui_get_local_box_state() == IBRT_IN_BOX_CLOSED)
    {
        LOG_D("disallow reconnect mobile if erabud in box closed");
        return false;
    }

    if (me->reconnect_type != APP_UI_MOBILE_OPEN_BOX_RECONNCET && me->is_reconnect_canceled)
    {
        me->is_reconnect_canceled = false;
        LOG_I("disallow reconnect mobile if canceled");
        return false;
    }

    if (p_link_config->disallow_reconnect_bt_device_in_streaming_state && streaming)
    {
        app_ui_record_page_params(me);
        LOG_I("disallow reconnect mobile if erabud in streaming");
        return false;
    }

    return true;
}


void app_ui_btmob_sm_terminate_reconnect(app_ui_btmob_sm_t *me)
{
    osTimerStop(me->reconnect_delay_timer_id);
    me->max_try_reconnect_times = 0;
    me->retry_ibrt_times = 0;
}

bool app_ui_btmob_sm_start_try_reconnect(app_ui_btmob_sm_t *me)
{
    auto cfg = app_ui_get_config();
    osTimerStop(me->reconnect_delay_timer_id);

    LOG_I("[MOBBT-SM %d] curr active_evt:%s, max_times:%d", me->link_id, app_ui_event_to_string(me->active_evt), me->max_try_reconnect_times);

    if ((APP_UI_MOBILE_OPEN_BOX_RECONNCET == me->reconnect_type
        ||APP_UI_MOBILE_LINK_LOSS_RECONNCET == me->reconnect_type)
        && app_ui_need_delay_mob_reconn())
    {
        LOG_D("[MOBBT-SM %d] reconnect delay by reconnect tws first", me->link_id);
        return false;
    }

    if (me->mobile_try_reconnect_times < me->max_try_reconnect_times)
    {
        me->mobile_try_reconnect_times++;
        LOG_I("[MOBBT-SM %d] start reconnect,interval = %d,try:%d,max times=%d", me->link_id,
              cfg->reconnect_mobile_wait_response_timeout,
              me->mobile_try_reconnect_times, me->max_try_reconnect_times);
        osTimerStart(me->reconnect_delay_timer_id, cfg->reconnect_mobile_wait_response_timeout);
        app_ui_sync_page_params(me);
    }
    else
    {
        LOG_I("[MOBBT-SM %d] reconnect reach max times (%d)", me->link_id, me->max_try_reconnect_times);
    }

    return true;
}

bool app_ui_is_destroying_bt_device(app_ui_btmob_sm_t* mobile_link)
{
    return (mobile_link->destroy_device_info.destroy_state != DESTROY_NONE);
}

void app_ui_set_destroy_state(app_ui_btmob_sm_t* mobile_link, app_ui_destroy_state_t new_state)
{
    if (mobile_link != NULL)
    {
        mobile_link->destroy_device_info.destroy_state = new_state;
    }
}

static bool app_ui_btmob_sm_filter_check(app_ui_btmob_sm_t *me, app_ui_evt_t evt)
{

    if (!app_ui_is_destroying_bt_device(me))
    {
        return false;
    }

    if (evt == APP_UI_EV_DESTROY_DEVICE ||
        evt == APP_UI_EV_DELETE_RECORD ||
        evt == APP_UI_EV_DESTROY_DEVICE_SUCCESS ||
        evt == APP_UI_EV_DELETE_RECORD_SUCCESS)
        return false;

    if (app_ui_is_user_action_event(evt))
    {
        switch(me->active_evt)
        {
            case APP_UI_EV_DESTROY_DEVICE:
            case APP_UI_EV_DELETE_RECORD:
                return false;
            default:
                app_ui_btmob_sm_set_evt_run_complete(me);
                return true;
        }
    }

    return false;
}

Msg const* app_ui_btmob_sm_super_state(app_ui_btmob_sm_t *me, Msg *msg)
{
    switch (msg->evt)
    {
        case START_EVT:
            STATE_START(me, &me->mobile_disconnected);
            return 0;
        case ENTRY_EVT:
            return 0;
        case EXIT_EVT:
            return 0;
        default:
            if(msg->evt == APP_UI_EV_CASE_CLOSE
                || msg->evt == APP_UI_EV_ALL_DISCONNECT_SIG
                || msg->evt == APP_UI_EV_SYS_SHUTDOWN
                || msg->evt == APP_UI_EV_EXIT_EARBUD_MODE
                || msg->evt == APP_UI_EV_ALL_BT_DISCONNECT_SIG)
            {
                osTimerStop(me->reconnect_delay_timer_id);
            }
            LOG_D("[MOBBT-SM %d] can't handle %s",me->link_id,app_ui_event_to_string((app_ui_evt_t)msg->evt));
            if (msg->evt != APP_UI_EV_MOBILE_CANCEL) {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            return 0;
    }

    return msg;
}

static bool app_ui_btmob_sm_start_reconnect(app_ui_btmob_sm_t *me)
{
    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
    LOG_I("[MOBBT-SM %d] prepare page dev: %02x:%02x:*:*:*:%02x", me->link_id,
          me->current_addr.address[0], me->current_addr.address[1], me->current_addr.address[5]);

    if (bt_host_cfg->mark_some_code_for_fuzz_test)
    {
        return false;
    }

    if (!app_ui_enabled_page())
    {
        app_ui_cancel_all_connecting_bt_device(false);
        LOG_I("Page disallowed for page disabled");
        return false;
    }

    if (app_ui_get_local_box_state() == IBRT_IN_BOX_CLOSED)
    {
        LOG_I("Page disallowed for box closed");
        return false;
    }

    if (app_ui_custom_disallow_reconn_dev(&me->current_addr, me->active_evt))
    {
        LOG_I("Page disallowed for custom");
        return false;
    }

    if (app_ui_is_destroying_bt_device(me))
    {
        LOG_I("Page disallowed for destroy ongoing");
        return false;
    }

    if (app_ui_is_enter_pairing_mode() || app_ui_in_pairing_mode())
    {
        LOG_I("Page disallowed for enter pairing");
        return false;
    }

    if (app_ui_is_accepting_device(&me->current_addr))
    {
        LOG_I("Page disallowed for accepting device");
        return false;
    }

    if (app_ui_accept_pending_incoming_conn_req(&me->current_addr))
    {
        LOG_I("Page disallowed for accept device");
        return false;
    }

    if (app_ui_pending_conn_req_list_size())
    {
        LOG_I("Page disallowed for handle conn req");
        return false;
    }

    if (me->active_evt != APP_UI_EV_MOBILE_RECONNECT)
    {
        me->mobile_try_reconnect_times = 0;
    }

    /*callback to get page timeout and time to next page*/
    uint32_t page_timeout = 0, time_to_next_page = 0;
    app_ui_custom_set_page_para(&me->current_addr, me->reconnect_type, me->mobile_try_reconnect_times, &page_timeout, &time_to_next_page);

    if (app_ibrt_conn_remote_dev_connect_request(&me->current_addr,
                                                 OUTGOING_CONNECTION_REQ, true, page_timeout, time_to_next_page) != IBRT_STATUS_SUCCESS)
    {
        LOG_I("Page failed");
        return false;
    }
    else
    {
        app_ui_update_scan_type_policy(SCAN_EV_MOBILE_CONN_REQUEST_UPDATE);
    }
    LOG_D("Page ongoing");
    return true;
}

static void app_ui_btmob_sm_destroy_device(app_ui_btmob_sm_t *me, bool delete_record)
{
    if (delete_record) {
        LOG_D("link %d need delete nv record", me->link_id);
        bluetooth_nv_mgr_bt_record_del(BT_NV_REC_DEL_DESTROY_DEV, me->current_addr.address);
    }
    app_ui_btmob_sm_set_evt_run_complete(me);
    app_ui_btmob_sm_destroy(me);
}

#if BLE_AUDIO_ENABLED && !defined(FREEMAN_ENABLED_STERO)
static bool app_tws_ui_find_ble_nv_record(const bt_bdaddr_t* addr,BleDevicePairingInfo *record)
{
    BLE_ADDR_INFO_T ble_connect_addr;

    ble_connect_addr.addr_type = BES_ADDR_PUBLIC;
    memcpy(ble_connect_addr.addr, addr, BD_ADDR_LEN);
    if (nv_record_blerec_get_paired_dev_from_addr(record, &ble_connect_addr))
    {
        return true;
    }
    else
    {
        return false;
    }
}
#endif

Msg const* app_ui_btmob_sm_disconnected_state(app_ui_btmob_sm_t *me, Msg *msg)
{
    auto cfg = app_ui_get_config();
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            return 0;
        case APP_UI_EV_UNDOCK:
        case APP_UI_EV_WEAR_UP:
        case APP_UI_EV_PEER_WEAR_UP:
        case APP_UI_EV_PEER_UNDOCK:
            if (cfg->without_reconnect_when_fetch_out_wear_up)
            {
                LOG_I("without_reconnect_when_fetch_out_wear_up");
                app_ui_btmob_sm_set_evt_run_complete(me);
                return 0;
            }
            //fall through
        case APP_UI_EV_PEER_CASE_OPEN:
        case APP_UI_EV_PEER_AUTO_CONNECT_SIG:
        case APP_UI_EV_PEER_MOBILE_RECONNECT:
            if (cfg->without_reconnect_if_remote_initiate_disc && me->latest_disc_reason == IBRT_CONN_TERM_USER_REQ)
            {
                LOG_I("local_dis_by_remote_dev,recv_peer_reconnect_event not reconnect");
                app_ui_btmob_sm_set_evt_run_complete(me);
                return 0;
            }
            //fall through
        case APP_UI_EV_MOBILE_RECONNECT:
        case APP_UI_EV_CASE_OPEN:
        case APP_UI_EV_AUTO_CONNECT_SIG:
            if(!app_ui_btmob_sm_allow_mobile_reconnect_by_local_status(me)
                || app_ui_disallow_reconnect_mobile_by_peer_status()
                || app_ui_high_priority_event_interrupt_reconnect(me->link_id)
                || app_ui_need_delay_mob_reconn()
                || ((me->is_valid == true) && (me->peer_share_info.mobile_link_status == true)))
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            else
            {
                if (app_ui_btmob_sm_start_reconnect(me))
                {
                    STATE_TRAN(me, &me->mobile_connecting);
                }
                else
                {
                    app_ui_btmob_sm_set_evt_run_complete(me);
                }
            }
            return 0;
        case APP_UI_EV_MOBILE_CONNECTED:
            STATE_TRAN(me, &me->mobile_connected);
            return 0;
        case APP_UI_EV_IBRT_CONNECTED:
            STATE_TRAN(me, &me->ibrt_connected);
            return 0;
        case APP_UI_EV_FREE_MAN_MODE:
        case APP_UI_EV_TWS_PAIRING:
            app_ui_btmob_sm_terminate_reconnect(me);
            app_ui_btmob_sm_set_evt_run_complete(me);
            return 0;
        case APP_UI_EV_IBRT_ACL_CONNECTED: // waiting exchange profile complete
            return 0;
        case APP_UI_EV_DELETE_RECORD:
        case APP_UI_EV_DESTROY_DEVICE:
        {
            bool delete_nv =((msg->evt == APP_UI_EV_DELETE_RECORD) ? true : false);
            if (bts_bt_if_is_dev_link_connected(&me->current_addr))
            {
                bts_bt_if_dev_disconnect_acl_link(&me->current_addr);
            }
            else if (!app_ui_notify_peer_to_destroy_device(&me->current_addr, delete_nv))
            {
                app_ui_btmob_sm_destroy_device(me, delete_nv);
            }
        }
            return 0;
        case APP_UI_EV_DESTROY_DEVICE_SUCCESS:
        case APP_UI_EV_DELETE_RECORD_SUCCESS:
            app_ui_btmob_sm_destroy_device(me, ((msg->evt == APP_UI_EV_DELETE_RECORD_SUCCESS) ? true : false));
            return 0;
        // for timing issue when phone connect happened
        case APP_UI_EV_MOBILE_DISCONNECTED:
        {
            me->latest_disc_reason = msg->param0;
            if (((me->active_evt == APP_UI_EV_DELETE_RECORD) || (me->active_evt == APP_UI_EV_DESTROY_DEVICE))
                && app_ui_is_destroying_bt_device(me))
            {
                bool delete_nv = ((me->active_evt == APP_UI_EV_DELETE_RECORD) ? true:false);
                if (!app_ui_notify_peer_to_destroy_device(&me->current_addr, delete_nv))
                {
                    app_ui_btmob_sm_destroy_device(me, delete_nv);
                }
            }
            else
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
        }
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* app_ui_btmob_sm_connecting_state(app_ui_btmob_sm_t *me, Msg *msg)
{
    switch (msg->evt)
    {
        case START_EVT:
            bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_PAGE_ONGOING, true);
            return 0;
        case ENTRY_EVT:
            return 0;
        case APP_UI_EV_MOBILE_CONNECTING:
        case APP_UI_EV_MOBILE_SIMPLE_PIARING_COMPLETE:
        case APP_UI_EV_MOBILE_AUTH_COMPLETE:
            return 0;
        case APP_UI_EV_MOBILE_CONNECTED:
            app_ui_btmob_sm_terminate_reconnect(me);
            STATE_TRAN(me, &me->mobile_connected);
            return 0;
        case APP_UI_EV_MOBILE_CONNECTING_FAILURE:
            if (me->active_evt == APP_UI_EV_DESTROY_DEVICE ||
                me->active_evt == APP_UI_EV_DELETE_RECORD)
            {
                STATE_TRAN(me, &me->mobile_disconnected);
                return 0;
            }
            // fall through
        case APP_UI_EV_MOBILE_DISCONNECTED:
        {
            // As long as disconnect reason is not 0x13 & 0x16, UI should start reconnect procedure.
            me->latest_disc_reason = msg->param0;

            if ((msg->param0 != IBRT_CONN_TERM_USER_REQ) &&
                (msg->param0 != IBRT_CONN_TERM_BY_LOCAL_HOST) &&
                (msg->param0 != IBRT_CONN_LINK_KEY_MISSING) &&
                (msg->param0 != IBRT_UI_ACL_ALREADY_EXIST) &&
                (msg->param0 != IBRT_UI_UNACCEPTABLE_ADDR) &&
                (msg->param0 != IBRT_HOST_CANCEL_PAGE))
            {
                if (me->active_evt == APP_UI_EV_MOBILE_RECONNECT
                    || me->active_evt == APP_UI_EV_PEER_MOBILE_RECONNECT)
                {
                    LOG_I("The scene has been set, and there's an internal connection");
                    if (!app_ui_btmob_sm_start_try_reconnect(me))
                    {
                        app_ui_btmob_sm_terminate_reconnect(me);
                    }
                }
                else if (me->active_evt == APP_UI_EV_CASE_OPEN
                    || me->active_evt == APP_UI_EV_PEER_CASE_OPEN)
                {
                    app_ui_send_mobile_connect_event(&me->current_addr,APP_UI_MOBILE_OPEN_BOX_RECONNCET,0);
                }
            }

            app_ui_btmob_sm_set_evt_run_complete(me);
            STATE_TRAN(me, &me->mobile_disconnected);
            return 0;
        }
        case APP_UI_EV_DELETE_RECORD:
        case APP_UI_EV_DESTROY_DEVICE:
        case APP_UI_EV_MOBILE_CANCEL:
            bts_bt_if_dev_cancel_create_connection(&me->current_addr);
            app_ui_btmob_sm_terminate_reconnect(me);
            return 0;
        case APP_UI_EV_IBRT_CONNECTED:
            app_ui_btmob_sm_terminate_reconnect(me);
            app_ui_btmob_sm_set_evt_run_complete(me);
            STATE_TRAN(me, &me->ibrt_connected);
            return 0;
        case EXIT_EVT:
            if (!bts_bt_if_has_any_dev_link_connecting())
            {
                bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_PAGE_ONGOING, false);
            }
            return 0;
    }

    return msg;
}

//L_Q keep the first event and last event if last event is high priority event
static void app_ui_btmob_sm_make_new_link_evt_queue(app_ui_btmob_sm_t *moblile_link)
{
    uint8_t queue_size = 0;
    app_ui_event_t first_event;
    app_ui_event_t last_event;

    queue_size = app_ui_queue_size(&moblile_link->link_evt_que);
    LOG_D("[MOBBT-SM %d] Lqueue initial size = 0x%x",moblile_link->link_id,queue_size);
    if(queue_size == 0) //peer event connected IBRT success!
    {
        return;
    }

    if(queue_size == 1) //current event in the queue,use current box state directlly
    {
        app_ui_queue_front(&moblile_link->link_evt_que,&first_event);
        /*
         * if ibrt connected by peer event,erase local event queue except
         * local queue cached high priority event.
        */
        if(app_ui_is_peer_event(moblile_link->active_evt))
        {
            if(!app_ui_is_high_priority_event(first_event.event))
            {
                app_ui_queue_pop(&moblile_link->link_evt_que);
            }
        }
        else
        {
            app_ui_queue_pop(&moblile_link->link_evt_que);
        }
        return;
    }

    app_ui_queue_front(&moblile_link->link_evt_que,&first_event);
    app_ui_queue_back(&moblile_link->link_evt_que,&last_event);
    if(app_ui_is_high_priority_event(last_event.event))
    {
        app_ui_queue_init(&moblile_link->link_evt_que);
        if(app_ui_is_peer_event(moblile_link->active_evt))
        {
            app_ui_queue_push(&moblile_link->link_evt_que,&last_event);
        }
        else
        {
            app_ui_queue_push(&moblile_link->link_evt_que,&first_event);
            app_ui_queue_push(&moblile_link->link_evt_que,&last_event);
        }
    }
    else
    {
        app_ui_queue_init(&moblile_link->link_evt_que);
    }
}

#if BLE_AUDIO_ENABLED && !defined(FREEMAN_ENABLED_STERO)
static void app_tws_ui_mobile_device_sync_smp_dev_info(const BleDevicePairingInfo* record)
{
    DUMP8_I(record->peer_addr.addr, BLE_ADDR_SIZE);
    DUMP8_I(record->IRK,BLE_IRK_SIZE);

    uint8_t buf[BLE_IRK_SIZE  + BLE_ADDR_SIZE]; // IRK  + ADDR
    memcpy(buf,(uint8_t *)record->IRK,BLE_IRK_SIZE);
    memcpy(buf + BLE_IRK_SIZE, (uint8_t *)record->peer_addr.addr, BLE_ADDR_SIZE);
    app_ibrt_conn_sync_smp_remote_device(buf, BLE_IRK_SIZE+BLE_ADDR_SIZE);
}
#endif

static bool app_ui_check_need_tws_role_switch(void)
{
    bud_box_state p_box_state = app_ui_get_peer_box_state();
    bud_box_state l_box_state = app_ui_get_local_box_state();
    bt_ui_role_t curr_role = bts_core_get_ui_role();

    if ((l_box_state == IBRT_IN_BOX_CLOSED) && (p_box_state >= IBRT_IN_BOX_OPEN))
    {
        return true;
    }
    else if ((curr_role == BT_IBRT_MASTER) && app_ui_role_switch_ongoing())
    {
        return true;
    }
    else if ((curr_role == BT_IBRT_SLAVE) && (p_box_state > IBRT_IN_BOX_CLOSED))
    {
        return true;
    }
    else
    {
        return false;
    }
}

Msg const* app_ui_btmob_sm_connected_state(app_ui_btmob_sm_t *me, Msg *msg)
{
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            app_ui_btmob_sm_terminate_reconnect(me);
            if (app_ui_is_reconnect_evt(me->active_evt))
            {
                if (app_ui_dev_connect_ibrt_link(&me->current_addr) != IBRT_STATUS_SUCCESS)
                {
                    LOG_I("[MOBBT-SM %d] start ibrt fail", me->link_id);
                    app_ui_btmob_sm_set_evt_run_complete(me);
                }
            }
            else if (app_ui_is_disconnect_evt(me->active_evt)
                || (me->active_evt == APP_UI_EV_FREE_MAN_MODE)
                || (me->active_evt == APP_UI_EV_TWS_PAIRING))
            {
                bts_bt_if_dev_disconnect_acl_link(&me->current_addr);
            }
            /* There's only one case cause these events could have gotten here is
             * master receive ibrt disconnected msg during role switching.
             */
            else if((me->active_evt == APP_UI_EV_DOCK)
                || (me->active_evt == APP_UI_EV_PEER_DOCK)
                || (me->active_evt == APP_UI_EV_WEAR_DOWN)
                || (me->active_evt == APP_UI_EV_PEER_WEAR_DOWN)
                || (me->active_evt == APP_UI_EV_KEEP_ONLY_MOB_LINK))
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            return 0;
        case APP_UI_EV_CASE_CLOSE:
        {
            bud_box_state l_box_state = app_ui_get_local_box_state();
            bud_box_state p_box_state = app_ui_get_peer_box_state();
            if (l_box_state == IBRT_IN_BOX_CLOSED)
            {
                if ((p_box_state >= IBRT_IN_BOX_OPEN) && (app_ui_dev_connect_ibrt_link(&me->current_addr) != IBRT_STATUS_ERROR_OP_NOT_ALLOWED))
                {
                    LOG_I("[MOBBT-SM %d] wait ibrt and rs", me->link_id);
                    return 0;
                }
            }
            else
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
                return 0;
            }
        }
        //fall through
        case APP_UI_EV_DELETE_RECORD:
        case APP_UI_EV_DESTROY_DEVICE:
        case APP_UI_EV_ALL_DISCONNECT_SIG:
        case APP_UI_EV_ALL_BT_DISCONNECT_SIG:
        case APP_UI_EV_SYS_SHUTDOWN:
        case APP_UI_EV_EXIT_EARBUD_MODE:
            osTimerStop(me->reconnect_delay_timer_id);
            bts_bt_if_dev_disconnect_acl_link(&me->current_addr);
            return 0;
        case APP_UI_EV_CASE_OPEN:
        case APP_UI_EV_UNDOCK:
        case APP_UI_EV_WEAR_UP:
        case APP_UI_EV_PEER_WEAR_UP:
        case APP_UI_EV_PEER_UNDOCK:
        case APP_UI_EV_PEER_CASE_OPEN:
        case APP_UI_EV_PHONE_CONNECT:
        case APP_UI_EV_PEER_MOBILE_RECONNECT:
        case APP_UI_EV_AUTO_CONNECT_SIG:
        case APP_UI_EV_PEER_AUTO_CONNECT_SIG:
            if (app_ui_dev_connect_ibrt_link(&me->current_addr) != IBRT_STATUS_SUCCESS)
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            return 0;
        case APP_UI_EV_TWS_CONNECT_SIG:
             app_ui_btmob_sm_set_evt_run_complete(me);
             return 0;
        case APP_UI_EV_MOBILE_DISCONNECTED:
            me->latest_disc_reason = msg->param0;
            STATE_TRAN(me, &me->mobile_disconnected);
            me->notify_mobile_status_changed_cb(me->link_id,APP_UI_EV_MOBILE_DISCONNECTED,msg->param0);
            // controller report 0x08 when case close happen.
            if((msg->param0 == IBRT_CONN_CONNECTION_TIMEOUT
                || (msg->param0 == IBRT_CONN_ERROR_LMP_RSP_TIMEOUT)
                || (msg->param0 == IBRT_LMP_TX_BUFFER_OVERFLOW))
                && (!app_ui_is_disconnect_evt(me->active_evt)))
            {
                app_ui_send_mobile_connect_event(&me->current_addr,APP_UI_MOBILE_LINK_LOSS_RECONNCET,0);
            }
            if (((me->active_evt == APP_UI_EV_DESTROY_DEVICE) || (me->active_evt == APP_UI_EV_DELETE_RECORD))
                && (app_ui_is_destroying_bt_device(me)))
            {
                bool delete_nv = ((me->active_evt == APP_UI_EV_DELETE_RECORD) ? true : false);
                if (!app_ui_notify_peer_to_destroy_device(&me->current_addr, delete_nv))
                {
                    app_ui_btmob_sm_destroy_device(me, delete_nv);
                }
                return 0;
            }
            app_ui_btmob_sm_set_evt_run_complete(me);
            return 0;
        case APP_UI_EV_IBRT_DISCONNECTED:
            LOG_I("[MOBBT-SM %d] reason:%d", me->link_id,msg->param0);
            if (me->active_evt == APP_UI_EV_DELETE_RECORD || me->active_evt == APP_UI_EV_DESTROY_DEVICE ||msg->param0 == IBRT_UI_SWITCH_TIME_OUT)
            {
                LOG_I("[MOBBT-SM %d] ibrt_stop_sucess, continue stop mobile_link", me->link_id);
            }
            else if (msg->param0 == IBRT_CONN_CONNECTION_TIMEOUT)
            {
                if (app_ui_dev_connect_ibrt_link(&me->current_addr) == IBRT_STATUS_SUCCESS)
                {
                    LOG_I("[MOBBT-SM %d] retry ibrt processing, not run_complete", me->link_id);
                }
                else
                {
                    LOG_I("[MOBBT-SM %d] retry ibrt fail,run complete", me->link_id);
                    app_ui_btmob_sm_set_evt_run_complete(me);
                }
            }
            else
            {
                LOG_I("[MOBBT-SM %d] no need retry ibrt,run complete", me->link_id);
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            return 0;
        case APP_UI_EV_IBRT_CONNECTED:
        {
            app_ui_btmob_sm_make_new_link_evt_queue(me);

            if (app_ui_check_need_tws_role_switch() && bts_ibrt_conn_tws_role_switch(&me->current_addr) == IBRT_STATUS_SUCCESS)
            {
                me->role_status = ROLE_CONFIRMING;
                STATE_TRAN(me, &me->role_switching);
            }
            else
            {
                LOG_D("[MOBBT-SM %d] ibrt role alreay sync", me->link_id);
                STATE_TRAN(me, &me->ibrt_connected);
                me->role_status = ROLE_CONFIRMED;
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            return 0;
        }
        case APP_UI_EV_TWS_PAIRING:
        case APP_UI_EV_FREE_MAN_MODE:
        {
            app_ui_btmob_sm_set_evt_run_complete(me);
        }
            return 0;
        case APP_UI_EV_MOBILE_RECONNECT:
            LOG_D("[MOBBT-SM %d] mobile already connected,igore ...",me->link_id);
            app_ui_btmob_sm_set_evt_run_complete(me);
            return 0;
        case APP_UI_EV_MOBILE_AUTH_COMPLETE: // Authentication complete
            return 0;
#if BLE_AUDIO_ENABLED
        case APP_UI_EV_SMP_IA_EXCHED:
        {
#if !defined(FREEMAN_ENABLED_STERO)
            BleDevicePairingInfo record;
#endif
            LOG_D("smp identify address exch cmp, start adv");
            ble_bdaddr_t ble_connect_addr = {.addr_type = BES_ADDR_PUBLIC};
            memcpy(ble_connect_addr.addr, &me->current_addr, BD_ADDR_LEN);
#if !defined(FREEMAN_ENABLED_STERO)
            if (app_tws_ui_find_ble_nv_record(&me->current_addr,&record))
            {
                if (bts_tws_if_is_nv_master())
                {
                    app_tws_ui_mobile_device_sync_smp_dev_info(&record);
                }
                else
                {
                    LOG_D("NV role =slave/unkonw, CTKD info is already synced to master");
                }
            }
            else
            {
                LOG_I("can't find ble nv record");
            }
#endif
        }
            return 0;
#endif
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

static void app_ui_btmob_sm_start_role_switch(app_ui_btmob_sm_t *me)
{
    if (bts_ibrt_conn_tws_role_switch(&me->current_addr) == IBRT_STATUS_SUCCESS) {
        STATE_TRAN(me, &me->role_switching);
    } else {
        app_ui_btmob_sm_set_evt_run_complete(me);
    }
}

Msg const* app_ui_btmob_sm_ibrt_connected_state(app_ui_btmob_sm_t *me, Msg *msg)
{
    LOG_I("[MOBBT-SM %d] ibrt connected,evt=%s", me->link_id, app_ui_event_to_string(me->active_evt));
    switch (msg->evt)
    {
        case START_EVT:
            me->current_role = bts_bt_sink_conn_get_ibrt_role(&me->current_addr);
            if (me->active_evt == APP_UI_EV_TWS_PAIRING  ||
                me->active_evt == APP_UI_EV_KEEP_ONLY_MOB_LINK ||
                app_ui_is_disconnect_evt(me->active_evt))
            {
                if (bts_ibrt_if_dev_disconnect_ibrt_link(&me->current_addr) != IBRT_STATUS_SUCCESS)
                {
                    LOG_I("warning:disconnect ibrt link %d exp",me->link_id);
                    app_ui_btmob_sm_set_evt_run_complete(me);
                }
            }
            else
            {
                me->current_role = bts_bt_sink_conn_get_ibrt_role(&me->current_addr);
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            return 0;
        case ENTRY_EVT:
            me->current_role = bts_bt_sink_conn_get_ibrt_role(&me->current_addr);
            app_ui_btmob_sm_terminate_reconnect(me);
#ifdef __GMA_VOICE__
            app_tws_ibrt_gma_exchange_ble_key();
#endif
            return 0;
        case APP_UI_EV_DELETE_RECORD:
        case APP_UI_EV_DESTROY_DEVICE:
        case APP_UI_EV_KEEP_ONLY_MOB_LINK:
            osTimerStop(me->reconnect_delay_timer_id);
            if (bts_ibrt_if_is_ibrt_link_connected(&me->current_addr))
            {
                if (bts_ibrt_conn_tws_role_switch(&me->current_addr) == IBRT_STATUS_SUCCESS)
                {
                    STATE_TRAN(me, &me->role_switching);
                }
                else
                {
                    bts_ibrt_if_dev_disconnect_ibrt_link(&me->current_addr);
                }
            }
            else
            {
                bts_ibrt_if_dev_disconnect_ibrt_link(&me->current_addr);
            }
            return 0;
        case APP_UI_EV_TWS_PAIRING:
            if(app_ui_btmob_sm_prehandle_enter_pairing_switch() &&
                bts_ibrt_conn_tws_role_switch(&me->current_addr) == IBRT_STATUS_SUCCESS)
            {
                STATE_TRAN(me, &me->role_switching);
            }
            else
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            return 0;
        case APP_UI_EV_CASE_CLOSE:
        {
            bud_box_state l_box_state = app_ui_get_local_box_state();
            bud_box_state p_box_state = app_ui_get_peer_box_state();
            if (l_box_state > IBRT_IN_BOX_CLOSED)
            {
                LOG_I("[MOBBT-SM %d] box state %d, ignore ibrt close", me->link_id, l_box_state);
                app_ui_btmob_sm_set_evt_run_complete(me);
                return 0;
            }
            if (l_box_state == IBRT_IN_BOX_CLOSED && p_box_state == IBRT_IN_BOX_CLOSED)
            {
                LOG_I("[MOBBT-SM %d] both closed, disc directly", me->link_id);
                bts_ibrt_if_dev_disconnect_ibrt_link(&me->current_addr);
                return 0;
            }
        }
        //fall through
        case APP_UI_EV_ALL_DISCONNECT_SIG:
        case APP_UI_EV_ALL_BT_DISCONNECT_SIG:
        case APP_UI_EV_SYS_SHUTDOWN:
        case APP_UI_EV_EXIT_EARBUD_MODE:
            osTimerStop(me->reconnect_delay_timer_id);
            if (bts_bt_if_is_dev_link_connected(&me->current_addr))
            {
                if (bts_ibrt_conn_tws_role_switch(&me->current_addr) == IBRT_STATUS_SUCCESS)
                {
                    STATE_TRAN(me, &me->role_switching);
                }
                else
                {
                    bts_ibrt_if_dev_disconnect_ibrt_link(&me->current_addr);
                }
            }
            else
            {
                bts_ibrt_if_dev_disconnect_ibrt_link(&me->current_addr);
            }
            return 0;
        case APP_UI_EV_PEER_CASE_CLOSE:
            if(!bts_bt_if_is_dev_link_connected(&me->current_addr))
            {
                RUNTIME_ASSERT(0,"only master run peer case close");
            }
            else
            {
                bts_ibrt_if_dev_disconnect_ibrt_link(&me->current_addr);
            }
            return 0;
        case APP_UI_EV_IBRT_DISCONNECTED:
            LOG_I("[MOBBT-SM %d]ibrt disconnected reason = 0x%x, current_role: %d", me->link_id, msg->param0, me->current_role);
            me->role_status = ROLE_UNCONFIRMED;
            if (bts_bt_if_is_dev_link_connected(&me->current_addr) || (me->current_role == TWS_MASTER))
            {
                STATE_TRAN(me, &me->mobile_connected);
                if((msg->param0 == IBRT_CONN_CONNECTION_TIMEOUT
                || (msg->param0 == IBRT_CONN_ERROR_LMP_RSP_TIMEOUT)
                || (msg->param0 == IBRT_UI_SWITCH_TIME_OUT)
                || (msg->param0 == IBRT_LMP_TX_BUFFER_OVERFLOW))
                && (!app_ui_is_disconnect_evt(me->active_evt)))
                {
                    if (me->retry_ibrt_times < UI_MAX_RETRY_IBRT_TIMES && app_ui_dev_connect_ibrt_link(&me->current_addr) == IBRT_STATUS_SUCCESS)
                    {
                        LOG_I("[MOBBT-SM %d] retry start ibrt,times:%d", me->link_id, me->retry_ibrt_times);
                        me->retry_ibrt_times++;
                        return 0;
                    }
                    else
                    {
                        LOG_I("retry ibrt max or disallow,link (%d),times:%d",me->link_id,me->retry_ibrt_times);
                        me->retry_ibrt_times = 0;
                        bts_ibrt_if_dev_disconnect_ibrt_link(&me->current_addr);
                    }
                }
                if (me->active_evt == APP_UI_EV_USER_SWITCH2MASTER || me->active_evt == APP_UI_EV_USER_SWITCH2SLAVE)
                {
                    app_ui_btmob_sm_set_evt_run_complete(me);
                }
            }
            else
            {
                if((msg->param0 == IBRT_CONN_CONNECTION_TIMEOUT
                || (msg->param0 == IBRT_CONN_ERROR_LMP_RSP_TIMEOUT)
                || (msg->param0 == IBRT_LMP_TX_BUFFER_OVERFLOW))
                && (!app_ui_is_disconnect_evt(me->active_evt))
                && !bts_tws_channel_is_connected())
                {
                    app_ui_send_mobile_connect_event(&me->current_addr,APP_UI_MOBILE_LINK_LOSS_RECONNCET,0);
                }
                STATE_TRAN(me, &me->mobile_disconnected);
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            return 0;
        case APP_UI_EV_IBRT_CONNECTED:
            me->retry_ibrt_times = 0;
            return 0;
        case APP_UI_EV_USER_SWITCH2MASTER:
            if (bts_bt_if_is_dev_link_connected(&me->current_addr))
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            else
            {
                app_ui_btmob_sm_start_role_switch(me);
            }
            return 0;
        case APP_UI_EV_USER_SWITCH2SLAVE:
            if (bts_bt_if_is_dev_link_connected(&me->current_addr))
            {
                app_ui_btmob_sm_start_role_switch(me);
            }
            else
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            return 0;
        case APP_UI_EV_CASE_OPEN:
        case APP_UI_EV_DOCK:
        case APP_UI_EV_UNDOCK:
        case APP_UI_EV_WEAR_UP:
        case APP_UI_EV_WEAR_DOWN:
        case APP_UI_EV_PEER_DOCK:
        case APP_UI_EV_PEER_UNDOCK:
        case APP_UI_EV_PEER_WEAR_UP:
        case APP_UI_EV_PEER_WEAR_DOWN:
        case APP_UI_EV_PEER_CASE_OPEN:
            app_ui_btmob_sm_set_evt_run_complete(me);
            return 0;
        case APP_UI_EV_FREE_MAN_MODE:
            bts_ibrt_if_dev_disconnect_ibrt_link(&me->current_addr);
            return 0;
        case APP_UI_EV_ROLE_SWITCH_COMPLETE: //peer side
            me->current_role = bts_bt_sink_conn_get_ibrt_role(&me->current_addr);
            app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
            return 0;
        case EXIT_EVT:
            me->current_role = TWS_ROLE_UNKNOW;
            return 0;
    }

    return msg;
}

Msg const* app_ui_btmob_sm_role_switch_state(app_ui_btmob_sm_t *me, Msg *msg)
{
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            return 0;
        case APP_UI_EV_ROLE_STATUS_CHANGED:
            return 0;
        case APP_UI_EV_ROLE_SWITCH_COMPLETE:
            if(ROLE_CONFIRMING == me->role_status)
            {
                me->role_status = ROLE_CONFIRMED;
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            if (me->active_evt == APP_UI_EV_CASE_CLOSE) {
                // update ui role here
                if (bts_core_get_ui_role() == BT_IBRT_MASTER) {
                    app_ui_notify_switch_ui_role(true);
                }
            }
            if (me->active_evt == APP_UI_EV_TWS_PAIRING)
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            if ((bts_bt_sink_conn_get_ibrt_role(&me->current_addr) == TWS_SLAVE) &&
                (me->active_evt == APP_UI_EV_SYS_SHUTDOWN))
            {
                app_ui_btmob_sm_set_evt_run_complete(me);
            }
            app_ui_update_scan_type_policy(SCAN_EV_UPDATE);
            STATE_TRAN(me, &me->ibrt_connected);
            return 0;
        case APP_UI_EV_IBRT_DISCONNECTED:
            {
                bt_ibrt_role_t r = (bt_ibrt_role_t)bts_core_get_ui_role();
                app_ui_custom_role_switch_cb_ind(&me->current_addr, IBRT_CONN_ROLE_SWAP_COMPLETE, r);
            }
            return msg;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

btmob_sm_state_e app_ui_btmob_sm_get_state(app_ui_btmob_sm_t *me)
{
    if (me->mobile_sm.curr == &me->mobile_disconnected)
    {
        return MOB_DISCONNECT;
    }
    else if (me->mobile_sm.curr == &me->mobile_connecting)
    {
        return MOB_CONNECTING;
    }
    else if (me->mobile_sm.curr == &me->mobile_connected)
    {
        return MOB_CONNECTED;
    }
    else if (me->mobile_sm.curr == &me->ibrt_connected)
    {
        return MOB_IBRT_CONNECTED;
    }
    else if (me->mobile_sm.curr == &me->role_switching)
    {
        return IBRT_ROLE_SWITCH;
    }
    else
    {
        return MOB_SUPER;
    }
}

const char* btmob_sm_state_to_string(btmob_sm_state_e state)
{
    if (state == MOB_DISCONNECT)
        return "MOB_DISCONNECT";
    else if (state == MOB_CONNECTING)
        return "MOB_CONNECTING";
    else if (state == MOB_CONNECTED)
        return "MOB_CONNECTED";
    else if (state == MOB_IBRT_CONNECTED)
        return "MOB_IBRT_CONNECTED";
    else if (state == IBRT_ROLE_SWITCH)
        return "IBRT_ROLE_SWITCH";
    else
        return "MOB_SUPER";
}

static const char* app_ui_btmob_sm_state_to_string(app_ui_btmob_sm_t *me)
{
    if(me->mobile_sm.curr == &me->mobile_disconnected)
    {
        return "MOBILE_DEV_DISCONNECTED";
    }
    else if(me->mobile_sm.curr == &me->mobile_connecting)
    {
        return  "MOBILE_DEV_CONNECTING";
    }
    else if(me->mobile_sm.curr == &me->mobile_connected)
    {
        return  "MOBILE_DEV_CONNECTED";
    }
    else if(me->mobile_sm.curr == &me->ibrt_connected)
    {
        return "IBRT_DEV_CONNECTED";
    }
    else if(me->mobile_sm.curr == &me->role_switching)
    {
        return  "DEV_ROLE_SWITCHING";
    }
    else
    {
        return  "STATE_TOP";
    }
}

static inline State* app_ui_btmob_sm_get_pstate(app_ui_btmob_sm_t *me)
{
    return me->mobile_sm.curr;
}

static void app_ui_btmob_sm_ctor(app_ui_btmob_sm_t *me)
{
    HsmCtor((Hsm *)me, "btmob_sm", (EvtHndlr)app_ui_btmob_sm_super_state);

    AddState(&me->mobile_disconnected,"disconnected", &((Hsm *)me)->top, (EvtHndlr)app_ui_btmob_sm_disconnected_state);
    AddState(&me->mobile_connecting,  "connecting",   &((Hsm *)me)->top, (EvtHndlr)app_ui_btmob_sm_connecting_state);
    AddState(&me->mobile_connected,   "connected",    &((Hsm *)me)->top, (EvtHndlr)app_ui_btmob_sm_connected_state);
    AddState(&me->ibrt_connected,     "ibrt_connected",&((Hsm *)me)->top,(EvtHndlr)app_ui_btmob_sm_ibrt_connected_state);
      /* child state */
      AddState(&me->role_switching,   "role_switching",&me->ibrt_connected,(EvtHndlr)app_ui_btmob_sm_role_switch_state);
}

void app_ui_btmob_sm_pop_link_queue_event(app_ui_btmob_sm_t *mobile_link_sm)
{
    app_ui_queue_pop(&mobile_link_sm->link_evt_que);
}

/**
 * @brief Set the peer_event_state state of mobile_link_sm
 *
 * @param old_state A pointer to the peer_event_state_t enum
 * @param new_state A new state to set
 */
void app_ui_bt_device_set_peer_event_state(app_ui_btmob_sm_t *p_mobile_link_sm, peer_event_state_t new_state)
{
    LOG_I("Peer State changed from %d to %d", p_mobile_link_sm->peer_event_state, new_state);
    p_mobile_link_sm->peer_event_state = new_state;
}

void app_ui_btmob_sm_push_event_to_link_queue(app_ui_btmob_sm_t *mobile_link_sm,app_ui_event_t *event)
{
    app_ui_queue_push(&mobile_link_sm->link_evt_que, event);
}

void app_ui_clear_page_continue_times(const bt_bdaddr_t *mobile_addr)
{
    app_ui_btmob_sm_t *p_mobile_sm = app_ui_find_local_link_info_by_addr(mobile_addr);

    if (p_mobile_sm)
    {
        LOG_I("[link:%d]clear continue page",p_mobile_sm->link_id);
        p_mobile_sm->continue_try_type = APP_UI_STREAM_STOP_CONTINUE_INVAILD;
        p_mobile_sm->continue_run_max_times = 0;
        p_mobile_sm->continue_run_try_times = 0;
    }
}

void app_ui_btmob_sm_reset_link_info(app_ui_btmob_sm_t* mobile_link_sm)
{
    ibrt_ui_share_link_info *peer_link_info = &mobile_link_sm->peer_share_info;

    mobile_link_sm->is_valid                   = false;
    mobile_link_sm->hold_run_permission        = false;
    mobile_link_sm->last_evt_run_complete      = true;
    mobile_link_sm->is_reconnect_canceled      = false;
    mobile_link_sm->current_role               = TWS_ROLE_UNKNOW;
    mobile_link_sm->role_status                = ROLE_UNCONFIRMED;
    mobile_link_sm->active_evt                 = APP_UI_EV_NONE;
    mobile_link_sm->peer_event_state           = PEER_IDLE;
    mobile_link_sm->notify_type                = REQ_NONE;
    mobile_link_sm->latest_disc_reason         = IBRT_UI_NO_ERROR;
    peer_link_info->req_hdr.req_type           = REQ_NONE;
    peer_link_info->req_hdr.rsp_type           = REQ_NONE;
    peer_link_info->link_id                    = 0xFF;
    peer_link_info->box_event                  = APP_UI_EV_NONE;
    peer_link_info->mobile_link_status         = 0;
    peer_link_info->ibrt_link_status           = 0;
    peer_link_info->is_busy                    = false;
    app_ui_set_destroy_state(mobile_link_sm, DESTROY_NONE);
    app_ui_clear_page_continue_times(&mobile_link_sm->current_addr);
    memset((uint8_t*)&peer_link_info->addr,0,sizeof(bt_bdaddr_t));
}

void app_ui_btmob_sm_init(uint16_t link_id,app_ui_btmob_sm_t* mobile_link_sm)
{
    mobile_link_sm->link_id = link_id;
    mobile_link_sm->max_try_reconnect_times = 0;
    mobile_link_sm->retry_ibrt_times = 0;
    app_ui_btmob_sm_reset_link_info(mobile_link_sm);
    app_ui_btmob_sm_reset_run_result(mobile_link_sm);
    osTimerInit(mobile_link_sm->evt_delay_handler_timer_def,app_ui_btmob_sm_reconnect_timer_callback);
    mobile_link_sm->reconnect_delay_timer_id = \
        osTimerCreate(&mobile_link_sm->evt_delay_handler_timer_def.os_timer_def,osTimerOnce, mobile_link_sm);
    RUNTIME_ASSERT(mobile_link_sm->reconnect_delay_timer_id,"create reconnect timer exp");
    memset((uint8_t*)&mobile_link_sm->current_addr,0,sizeof(bt_bdaddr_t));
    app_ui_queue_init(&mobile_link_sm->link_evt_que);

    app_ui_btmob_sm_ctor(mobile_link_sm);
    HsmOnStart((Hsm *)mobile_link_sm);
}

static notify_btmob_sm_destroyed_t notify_btmob_sm_destroyed;

void app_ui_set_notify_btmob_sm_destroyed(notify_btmob_sm_destroyed_t callback)
{
    notify_btmob_sm_destroyed = callback;
}

void app_ui_btmob_sm_destroy(app_ui_btmob_sm_t* mobile_link_sm)
{
    LOG_I("[MOBBT-SM %d]:destroy current device",mobile_link_sm->link_id);

    if (notify_btmob_sm_destroyed)
    {
        notify_btmob_sm_destroyed(&mobile_link_sm->current_addr);
    }

    mobile_link_sm->is_valid = false;
    mobile_link_sm->max_try_reconnect_times = 0;
    mobile_link_sm->retry_ibrt_times = 0;
    osTimerStop(mobile_link_sm->reconnect_delay_timer_id);
    app_ui_btmob_sm_reset_link_info(mobile_link_sm);
    memset((uint8_t*)&mobile_link_sm->current_addr,0,sizeof(bt_bdaddr_t));
    app_ui_queue_init(&mobile_link_sm->link_evt_que);
}

void app_ui_btmob_sm_register_cbs(app_ui_btmob_sm_t* mobile_link_sm,const app_ui_btmob_sm_cbs_t *cbs)
{
    mobile_link_sm->notify_mobile_status_changed_cb = cbs->on_mobile_status_changed_cb;
}

/*
 * set variable "is_link_idle" true when local side get the run permission and state machine start to
 * run. if all events in the queue have run completed,relase run permission(set permission flag as false).
*/
void app_ui_btmob_sm_release_hold_permission(app_ui_btmob_sm_t* mobile_link_sm)
{
    LOG_I("[MOBBT-SM %d] unlock run permission",mobile_link_sm->link_id);
    mobile_link_sm->hold_run_permission = false;
}

void app_ui_btmob_sm_catch_hold_permission(app_ui_btmob_sm_t* mobile_link_sm)
{
    LOG_I("[MOBBT-SM %d] lock run permission",mobile_link_sm->link_id);
    mobile_link_sm->hold_run_permission = true;
}

bool app_ui_btmob_sm_is_idle(app_ui_btmob_sm_t* mobile_link_sm)
{
    if(mobile_link_sm->active_evt == APP_UI_EV_NONE)
    {
        return true;
    }
    else
    {
        LOG_I("[MOBBT-SM %d]:state = %s,evt %s is running",mobile_link_sm->link_id,\
            app_ui_btmob_sm_state_to_string(mobile_link_sm),
            app_ui_event_to_string(mobile_link_sm->active_evt));
        return false;
    }
}

/*
 * variable "hold_run_permission" will be set true after local side get the run
 * permission after exhange information.
*/
bool app_ui_btmob_sm_is_hold_run_permission(app_ui_btmob_sm_t* mobile_link_sm)
{
    return mobile_link_sm->hold_run_permission;
}

int app_ui_btmob_sm_on_event(app_ui_btmob_sm_t* mobile_link_sm,uint32_t evt, uint32_t param0,uint32_t param1)
{
    Msg message;
    State* prev_state;
    State* curr_state;

    message.evt = evt;
    message.param0 = param0;
    message.param1 = param1;

    if(app_ui_is_user_action_event((app_ui_evt_t)evt))
    {
        app_ui_btmob_sm_reset_run_result(mobile_link_sm);
        mobile_link_sm->active_evt = (app_ui_evt_t)evt;
        mobile_link_sm->last_evt_run_complete = false;
        app_ui_btmob_sm_catch_hold_permission(mobile_link_sm);
    }
    else
    {
        if(mobile_link_sm->last_evt_run_complete)
        {
            app_ui_btmob_sm_reset_run_result(mobile_link_sm);
        }
    }
    prev_state = app_ui_btmob_sm_get_pstate(mobile_link_sm);
    POSSIBLY_UNUSED const char* prev_state_str = app_ui_btmob_sm_state_to_string(mobile_link_sm);
    LOG_I("[MOBBT-SM %d] prev state=%s,on evt=%s",mobile_link_sm->link_id,\
        prev_state_str, \
        app_ui_event_to_string((app_ui_evt_t)evt));

    app_ui_mnt_record(BTMOB_SM, app_ui_btmob_sm_get_state(mobile_link_sm), mobile_link_sm->link_id, evt, mobile_link_sm->active_evt);

    if (!app_ui_btmob_sm_filter_check(mobile_link_sm, (app_ui_evt_t)message.evt))
    {
        HsmOnEvent((Hsm *)mobile_link_sm, &message);
    }


    curr_state = app_ui_btmob_sm_get_pstate(mobile_link_sm);

    if(curr_state != prev_state)
    {
        LOG_I("[MOBBT-SM %d] evt:%s,%s -> %s",mobile_link_sm->link_id,\
            app_ui_event_to_string((app_ui_evt_t)evt),
            prev_state_str,app_ui_btmob_sm_state_to_string(mobile_link_sm));
    }

    return 0;
}

