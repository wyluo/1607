/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#include <assert.h>
#include "cmsis_os.h"
#include "bt_drv.h"
#include "bluetooth_bt_api.h"
#include "bts_tws_channel.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_api.h"
#include "app_ui_tws_fsm.h"
#include "bthost_logger.h"
#include "app_ui_monitor.h"
#include "app_audio_active_device_manager.h"
#include "bts_tws_api.h"
#include "bts_bt_if.h"
#include "bts_tws_conn.h"
#include "bts_core_if.h"

#define TWS_STATE_TRAN(me_, target_) if (1) { \
    (me_)->curr_state = (target_); \
} else ((void)0)

static void app_ui_tws_sm_delay_disc_link_timeout(void const *arg);
osTimerDef (APP_UI_TWS_DELAY_START_DISC_TIMER, app_ui_tws_sm_delay_disc_link_timeout);

static void app_ui_tws_sm_delay_report_b9_timeout(void const *arg);
osTimerDef (APP_UI_TWS_DELAY_REPORT_B9_TIMER, app_ui_tws_sm_delay_report_b9_timeout);

static void app_ui_tws_sm_delay_create_link_timeout(void const *arg);
osTimerDef (APP_UI_TWS_DELAY_START_CONN_TIMER, app_ui_tws_sm_delay_create_link_timeout);

static void app_ui_tws_sm_try_reconnect_timeout(void const *arg);
osTimerDef (APP_UI_TWS_RECONNECT_TIMER, app_ui_tws_sm_try_reconnect_timeout);

typedef struct
{
    tws_fsm_states curr_state;
    app_ui_evt_t active_event;
    osTimerId delay_disc_timer_id;
    osTimerId delay_report_B9_evt_timer_id;
    osTimerId nv_slave_delay_tws_timer_id;
    osTimerId tws_reconnect_timer_id;

    bool is_running;
    submit_msg_to_super submit_msg_func;

    uint16_t tws_reconnect_times;
    uint16_t tws_reconnect_max_time;
    app_ui_reconn_type_t reconnect_type;
    app_ui_evt_t reconnect_event;
} app_ui_tws_sm_t;

static app_ui_tws_sm_t tws_sm_ctx;

const char *tws_sm_state_to_string(tws_fsm_states state)
{
    switch (state) {
        case TWS_STATE_DISCONNECTED:
            return "DISCONNECTED";
        case TWS_STATE_CONNECTING:
            return "CONNECTING";
        case TWS_STATE_CONNECTED:
            return "CONNECTED";
        default:
            RUNTIME_ASSERT(0, "Invalid TWS state(%d)", state);
            break;
    }
    return NULL;
}

static inline app_ui_tws_sm_t* app_ui_tws_sm_ctx()
{
    return &tws_sm_ctx;
}

static void app_ui_tws_sm_submit_msg_to_super(app_ui_evt_t evt, app_ui_evt_t extra_evt = APP_UI_EV_NONE)
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();

    if (p_tws_fsm_ctx->active_event != APP_UI_EV_NONE) {
        LOG_I("[TWS-FSM]:submit evt=%s, %s to supper",
              app_ui_event_to_string(evt), app_ui_event_to_string(extra_evt));
        p_tws_fsm_ctx->active_event = APP_UI_EV_NONE;
        p_tws_fsm_ctx->submit_msg_func(evt, extra_evt);
    } else {
        LOG_I("[TWS-FSM]:submit evt=%s, to supper", app_ui_event_to_string(evt));
        p_tws_fsm_ctx->submit_msg_func(evt, APP_UI_EV_NONE);
    }
}

void app_ui_tws_sm_init(submit_msg_to_super submit_msg_cb)
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();

    p_tws_fsm_ctx->delay_disc_timer_id          = osTimerCreate(osTimer(APP_UI_TWS_DELAY_START_DISC_TIMER), osTimerOnce, NULL);
    p_tws_fsm_ctx->delay_report_B9_evt_timer_id = osTimerCreate(osTimer(APP_UI_TWS_DELAY_REPORT_B9_TIMER), osTimerOnce, NULL);
    p_tws_fsm_ctx->nv_slave_delay_tws_timer_id  = osTimerCreate(osTimer(APP_UI_TWS_DELAY_START_CONN_TIMER), osTimerOnce, NULL);
    p_tws_fsm_ctx->tws_reconnect_timer_id       = osTimerCreate(osTimer(APP_UI_TWS_RECONNECT_TIMER), osTimerOnce, (void*)p_tws_fsm_ctx);
    p_tws_fsm_ctx->active_event                 = APP_UI_EV_NONE;
    p_tws_fsm_ctx->tws_reconnect_times          = 0;
    p_tws_fsm_ctx->reconnect_event              = APP_UI_EV_NONE;
    p_tws_fsm_ctx->submit_msg_func              = submit_msg_cb;
}

static bool app_ui_tws_sm_is_this_event_need_retry(app_ui_evt_t active_event)
{
    if ((APP_UI_EV_CASE_OPEN == active_event) ||
        ((app_ui_get_config()->check_plugin_excute_closedbox_event) && (active_event == APP_UI_EV_UNDOCK))
         || (active_event == APP_UI_EV_TWS_RECONNECT)) {
        return true;
    } else {
        return false;
    }
}

bool app_ui_tws_need_delay_mob_reconn()
{
    bta_tws_attributes_t *p_link_config = app_ui_get_config();
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();
    if ((!p_link_config->delay_reconn_mob_until_tws_connected) || bts_tws_if_is_tws_link_connected()) {
        LOG_I("[TWS-FSM]:delay mobile reconnect config is false");
        return false;
    }
    if (p_tws_fsm_ctx->tws_reconnect_times < p_link_config->delay_reconn_mob_max_times) {
        return true;
    }
    return false;
}

static void app_ui_tws_sm_try_reconnect_timeout(void const *arg)
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = (app_ui_tws_sm_t *)arg;

    LOG_I("[TWS-FSM]:reconnect timer timeout, send msg=%s", app_ui_event_to_string(p_tws_fsm_ctx->reconnect_event));
    if (bts_tws_if_is_tws_link_connected()) {
        LOG_I("[TWS-FSM]:tws link already connected");
        p_tws_fsm_ctx->reconnect_event = APP_UI_EV_NONE;
        return;
    }
    if (p_tws_fsm_ctx->reconnect_event == APP_UI_EV_TWS_RECONNECT) {
        app_ui_send_tws_reconnect_event(p_tws_fsm_ctx->reconnect_event);
    } else {
        LOG_D("[TWS-FSM]:invalid reconnect msg");
    }

    p_tws_fsm_ctx->reconnect_event = APP_UI_EV_NONE;
}

static void app_ui_tws_sm_delay_disc_link_timeout(void const *arg)
{
    LOG_I("[TWS-FSM]:delay disconnect tws timeout");
    bts_tws_if_disconnect_acl_link();
}

static void app_ui_tws_sm_delay_report_b9_timeout(void const *arg)
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();
    LOG_I("[TWS-FSM]:delay report tws B9 timeout handle");
    if (bts_tws_if_is_tws_link_connected()) {
        LOG_I("[TWS-FSM]:tws already connected, ignore B9");
        return;
    }
    app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TW_CONNECTING_FAILURE, p_tws_fsm_ctx->active_event);
}

static void app_ui_tws_sm_delay_create_link_timeout(void const *arg)
{
    LOG_I("[TWS-FSM]:nv slave delay connect tws timeout handle");
    uint32_t page_timeout = 0, time_to_next_page = 0;
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();
    uint8_t *bt_peer_addr = bts_tws_if_get_peer_addr();
    app_ui_update_scan_type_policy(SCAN_EV_TWS_CONN_REQUEST_UPDATE);
    app_ui_custom_set_page_para((const bt_bdaddr_t *)bt_peer_addr, p_tws_fsm_ctx->reconnect_type, p_tws_fsm_ctx->tws_reconnect_times, &page_timeout, &time_to_next_page);
    bts_tws_if_connect_acl_link(page_timeout, time_to_next_page);
}

static bool app_ui_tws_sm_reconnect_allowed(void)
{
    bud_box_state box_state = app_ui_get_local_box_state();
    bta_tws_attributes_t *p_link_config = app_ui_get_config();
    bool streaming = app_audio_adm_is_any_device_is_streaming();
    uint8_t connected_count = bts_bt_if_get_dev_acl_connected_count();

    if (!app_ui_enabled_page())
    {
        bts_tws_cancel_page();
        LOG_I("Page disallowed for page disabled");
        return false;
    }

    if (bts_tws_peer_earbuds_addr_null())
    {
        LOG_I("[TWS-FSM]:peer addr is null");
        return false;
    }

    if (box_state == IBRT_IN_BOX_CLOSED || box_state == IBRT_BOX_UNKNOWN)
    {
        LOG_I("[TWS-FSM]:box state=%s", app_ui_box_state_to_string(box_state));
        return false;
    }

    if (connected_count && p_link_config->disallow_reconnect_tws_in_streaming_state  && streaming)
    {
        LOG_I("[TWS-FSM]:streaming!");
        return false;
    }

    if (app_ui_custom_disallow_reconn_tws())
    {
        LOG_I("[TWS-FSM]:tws disallowed, custom policy!");
        return false;
    }
    return true;
}

bool app_ui_set_tws_page_max_times(uint16_t tws_reconnect_max_times)
{
   app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();
   if (p_tws_fsm_ctx)
   {
        p_tws_fsm_ctx->tws_reconnect_max_time = tws_reconnect_max_times;
        return true;
   }
   else
   {
        return false;
   }
   
}
static void app_ui_tws_sm_connect_request(app_ui_tws_sm_t *p_tws_fsm_ctx)
{
    if (bts_tws_if_is_nv_master())
    {
        uint32_t page_timeout = 0, time_to_next_page = 0;
        uint8_t *bt_peer_addr = bts_tws_if_get_peer_addr();
        app_ui_update_scan_type_policy(SCAN_EV_TWS_CONN_REQUEST_UPDATE);
        app_ui_custom_set_page_para((const bt_bdaddr_t *)bt_peer_addr, p_tws_fsm_ctx->reconnect_type, p_tws_fsm_ctx->tws_reconnect_times, &page_timeout, &time_to_next_page);
        bts_tws_if_connect_acl_link(page_timeout, time_to_next_page);
    }
    else
    {
        osTimerStart(p_tws_fsm_ctx->nv_slave_delay_tws_timer_id, 50);
    }
}

static void app_ui_update_tws_reconnect_max_times(app_ui_evt_t evt, uint8_t reasonCode = 0)
{
    bta_tws_attributes_t *p_link_config = app_ui_get_config();
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();

    if (p_tws_fsm_ctx->tws_reconnect_times == 0 && evt == APP_UI_EV_CASE_OPEN) {
        p_tws_fsm_ctx->tws_reconnect_max_time = p_link_config->open_reconnect_tws_max_times;
        p_tws_fsm_ctx->reconnect_type = APP_UI_TWS_OPEN_BOX_RECONNCET;
        LOG_I("[TWS-FSM]:reconnect tws max times=%d trigger_evt=%s",
              p_tws_fsm_ctx->tws_reconnect_max_time, app_ui_event_to_string(evt));
        return;
    }

    if (p_tws_fsm_ctx->tws_reconnect_times == 0 && evt == APP_UI_EV_TW_DISCONNECTED) {
        p_tws_fsm_ctx->tws_reconnect_max_time = p_link_config->reconnect_tws_max_times;
        p_tws_fsm_ctx->reconnect_type = APP_UI_TWS_LINK_LOSS_RECONNCET;
        LOG_I("[TWS-FSM]:reconnect tws max times=%d trigger_evt=%s, reasonCode=%d",
              p_tws_fsm_ctx->tws_reconnect_max_time, app_ui_event_to_string(evt), reasonCode);
        return;
    }
}

void app_ui_clear_reconnect_timer(void)
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();
    if (bts_tws_if_is_nv_master() && p_tws_fsm_ctx->nv_slave_delay_tws_timer_id != NULL) {
        osTimerStop(p_tws_fsm_ctx->nv_slave_delay_tws_timer_id);
    }
    if (p_tws_fsm_ctx->tws_reconnect_timer_id != NULL) {
        osTimerStop(p_tws_fsm_ctx->tws_reconnect_timer_id);
    }
}

static void app_ui_tws_sm_disconnected_state_on_event(app_ui_evt_t evt, uint8_t reasonCode = 0)
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();
    bta_tws_attributes_t* p_link_config = app_ui_get_config();

    switch(evt)
    {
        case APP_UI_EV_CASE_OPEN:
        case APP_UI_EV_AUTO_CONNECT_SIG:
        case APP_UI_EV_TWS_CONNECT_SIG:
            app_ui_update_tws_reconnect_max_times(evt, 0);
        //fall through
        case APP_UI_EV_TWS_RECONNECT:
            if (bts_core_is_freeman_mode() == false) {
                if (app_ui_tws_sm_reconnect_allowed()) {
                    ++p_tws_fsm_ctx->tws_reconnect_times;
                    LOG_I("[TWS-FSM]:reconnect tws times=%d", p_tws_fsm_ctx->tws_reconnect_times);

                    TWS_STATE_TRAN(p_tws_fsm_ctx, TWS_STATE_CONNECTING);
                    app_ui_tws_sm_connect_request(p_tws_fsm_ctx);
                } else {
                    if ((evt == APP_UI_EV_TWS_RECONNECT) && (app_ui_get_local_box_state() != IBRT_IN_BOX_CLOSED)) {
                        LOG_I("[TWS-FSM]:disallow for now, next time out try");
                        p_tws_fsm_ctx->reconnect_event = APP_UI_EV_TWS_RECONNECT;
                        osTimerStart(p_tws_fsm_ctx->tws_reconnect_timer_id, p_link_config->reconnect_tws_wait_ready_timeout);
                    }
                    app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE, evt);
                }
            } else {
                app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE, evt);
            }
            break;
        case APP_UI_EV_UNDOCK:
        case APP_UI_EV_WEAR_UP:
            if ((bts_core_is_freeman_mode() == false) && app_ui_tws_sm_reconnect_allowed())
            {
                TWS_STATE_TRAN(p_tws_fsm_ctx, TWS_STATE_CONNECTING);
                app_ui_update_scan_type_policy(SCAN_EV_TWS_CONN_REQUEST_UPDATE);
                bts_tws_if_connect_acl_link(0, 0);
            } else {
                app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE, evt);
            }
            break;
        case APP_UI_EV_TWS_PAIRING:
        {
            app_ui_update_scan_type_policy(SCAN_EV_TWS_CONN_REQUEST_UPDATE);
            bts_tws_if_connect_acl_link(0, 0);
        }
            break;
        case APP_UI_EV_FREE_MAN_MODE:
            app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE,evt);
            break;
        case APP_UI_EV_TWS_PAIRING_COMPLETE:
        case APP_UI_EV_TW_CONNECTED:
            LOG_D("[TWS-FSM]:ACL Connect, wait BESAUD connect");
            break;
        case APP_UI_EV_BESAUD_CONNECTED:
            app_ui_tws_sm_submit_msg_to_super(evt,p_tws_fsm_ctx->active_event);
            p_tws_fsm_ctx->tws_reconnect_times = 0;
            p_tws_fsm_ctx->tws_reconnect_max_time = 0;
            p_tws_fsm_ctx->reconnect_type = APP_UI_TWS_RECONNECT_NONE;
            TWS_STATE_TRAN(p_tws_fsm_ctx,TWS_STATE_CONNECTED);
            break;
        case APP_UI_EV_TW_CONNECTING:
            TWS_STATE_TRAN(p_tws_fsm_ctx,TWS_STATE_CONNECTING);
            break;
        case APP_UI_EV_TW_CANCEL_PAGE:
            break;
        case APP_UI_EV_CASE_CLOSE:
            if (bts_tws_if_is_tws_link_connected())
            {
                bts_tws_if_disconnect_acl_link();
            }
            break;
        default:
            app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE,evt);
            break;
    }
}

static void app_ui_tws_sm_connecting_state_on_event(app_ui_evt_t evt, uint8_t reasonCode = 0)
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();

    switch(evt)
    {
        case APP_UI_EV_TWS_PAIRING_COMPLETE:
        case APP_UI_EV_TW_CONNECTED:
            p_tws_fsm_ctx->tws_reconnect_times = 0;
            p_tws_fsm_ctx->tws_reconnect_max_time = 0;
            p_tws_fsm_ctx->reconnect_type = APP_UI_TWS_RECONNECT_NONE;

            if(bts_tws_if_is_nv_master() && p_tws_fsm_ctx->nv_slave_delay_tws_timer_id != NULL)
            {
                osTimerStop(p_tws_fsm_ctx->nv_slave_delay_tws_timer_id);
            }
            if(p_tws_fsm_ctx->tws_reconnect_timer_id != NULL)
            {
                osTimerStop(p_tws_fsm_ctx->tws_reconnect_timer_id);
            }
            if(p_tws_fsm_ctx->delay_report_B9_evt_timer_id != NULL)
            {
                osTimerStop(p_tws_fsm_ctx->delay_report_B9_evt_timer_id);
            }
            break;
        case APP_UI_EV_BESAUD_CONNECTED:
            app_ui_tws_sm_submit_msg_to_super(evt,p_tws_fsm_ctx->active_event);
            TWS_STATE_TRAN(p_tws_fsm_ctx,TWS_STATE_CONNECTED);
            break;
        case APP_UI_EV_TW_CONNECTING_FAILURE:
        {
            bta_tws_attributes_t *p_link_config = app_ui_get_config();
            uint16_t reconnect_times = p_tws_fsm_ctx->tws_reconnect_times;
            uint16_t reconnect_max_times = p_tws_fsm_ctx->tws_reconnect_max_time;

            LOG_I("[TWS-FSM]:%s reconnect tws fail 0x%x,%d,%d", app_ui_event_to_string(p_tws_fsm_ctx->active_event),
                  reasonCode, reconnect_times, reconnect_max_times);
            if (bts_tws_if_is_nv_master() && p_tws_fsm_ctx->nv_slave_delay_tws_timer_id != NULL)
            {
                osTimerStop(p_tws_fsm_ctx->nv_slave_delay_tws_timer_id);
            }

            if (p_tws_fsm_ctx->tws_reconnect_timer_id != NULL)
            {
                osTimerStop(p_tws_fsm_ctx->tws_reconnect_timer_id);
            }

            if ((app_ui_tws_sm_is_this_event_need_retry(p_tws_fsm_ctx->active_event)) &&
                ((reasonCode == IBRT_CONN_CONNECTION_TIMEOUT)
                || (reasonCode == IBRT_UI_PAGE_TIMEOUT)
                || (reasonCode == IBRT_BT_CANCEL_PAGE)
                || (reasonCode == IBRT_CONN_ERROR_LMP_RSP_TIMEOUT)
                || (reasonCode == IBRT_LMP_TX_BUFFER_OVERFLOW)
                || (reasonCode == IBRT_UI_CONN_TERM_LOW_RESOURCES)))
            {

                if (reconnect_times < reconnect_max_times)
                {
                    if (bts_tws_if_is_nv_master())
                    {
                        osTimerStart(p_tws_fsm_ctx->tws_reconnect_timer_id,
                                     p_link_config->nv_master_reconnect_tws_wait_response_timeout);
                    }
                    else
                    {
                        osTimerStart(p_tws_fsm_ctx->tws_reconnect_timer_id,
                                     p_link_config->nv_slave_reconnect_tws_wait_response_timeout);
                    }
                    p_tws_fsm_ctx->reconnect_event = APP_UI_EV_TWS_RECONNECT;
                }
                else
                {
                    p_tws_fsm_ctx->tws_reconnect_times = 0;
                    p_tws_fsm_ctx->tws_reconnect_max_time = 0;
                    p_tws_fsm_ctx->reconnect_type = APP_UI_TWS_RECONNECT_NONE;
                }
            }
            if (reasonCode == IBRT_BT_CANCEL_PAGE)
            {
                osTimerStart(p_tws_fsm_ctx->delay_report_B9_evt_timer_id, 1000);
            }
            else
            {
                TWS_STATE_TRAN(p_tws_fsm_ctx,TWS_STATE_DISCONNECTED);
                app_ui_tws_sm_submit_msg_to_super(evt,p_tws_fsm_ctx->active_event);
            }
        }
            break;
        case APP_UI_EV_TW_CANCEL_PAGE:
        {
            p_tws_fsm_ctx->tws_reconnect_times = 0;
            p_tws_fsm_ctx->tws_reconnect_max_time = 0;
            p_tws_fsm_ctx->reconnect_type = APP_UI_TWS_RECONNECT_NONE;
            if (p_tws_fsm_ctx->tws_reconnect_timer_id != NULL) {
                osTimerStop(p_tws_fsm_ctx->tws_reconnect_timer_id);
            }
            bts_tws_cancel_page();
        }
            break;
        case APP_UI_EV_TW_DISCONNECTED:
        {
            bta_tws_attributes_t* p_link_config = app_ui_get_config();

            if(p_tws_fsm_ctx->delay_report_B9_evt_timer_id != NULL)
            {
                osTimerStop(p_tws_fsm_ctx->delay_report_B9_evt_timer_id);
            }

            /* Both sides initiate TWS reconnect */
            if ((bts_core_is_freeman_mode() == false)
                && ((reasonCode == IBRT_CONN_CONNECTION_TIMEOUT)
                || (reasonCode == IBRT_CONN_ERROR_LMP_RSP_TIMEOUT)
                || (reasonCode == IBRT_UI_CONN_TERM_LOW_RESOURCES)
                || (reasonCode == IBRT_LMP_TX_BUFFER_OVERFLOW))
                && (p_tws_fsm_ctx->tws_reconnect_times < p_link_config->reconnect_tws_max_times)
                && (app_ui_get_local_box_state() != IBRT_IN_BOX_CLOSED)
                )
            {
                app_ui_update_tws_reconnect_max_times(evt, reasonCode);
                TWS_STATE_TRAN(p_tws_fsm_ctx,TWS_STATE_DISCONNECTED);
                p_tws_fsm_ctx->reconnect_event = APP_UI_EV_TWS_RECONNECT;
                osTimerStart(p_tws_fsm_ctx->tws_reconnect_timer_id,p_link_config->reconnect_tws_wait_ready_timeout);
                app_ui_tws_sm_submit_msg_to_super(evt,p_tws_fsm_ctx->active_event);
            }
            else
            {
                TWS_STATE_TRAN(p_tws_fsm_ctx,TWS_STATE_DISCONNECTED);
                app_ui_tws_sm_submit_msg_to_super(evt,p_tws_fsm_ctx->active_event);
            }
        }
            break;
        default:
            break;
    }
}

void app_ui_tws_sm_reset_timers()
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();

    if (osTimerIsRunning(p_tws_fsm_ctx->delay_disc_timer_id))
    {
        osTimerStop(p_tws_fsm_ctx->delay_disc_timer_id);
        app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE, p_tws_fsm_ctx->active_event);
    }
    osTimerStop(p_tws_fsm_ctx->delay_report_B9_evt_timer_id);
    osTimerStop(p_tws_fsm_ctx->tws_reconnect_timer_id);
    p_tws_fsm_ctx->tws_reconnect_times = 0;
    LOG_D("[TWS-FSM]: reset TWS SM timers");
}

static void app_ui_tws_sm_connected_state_on_event(app_ui_evt_t evt, uint8_t reasonCode = 0)
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();

    switch(evt)
    {
        case APP_UI_EV_TWS_PAIRING_COMPLETE:
        case APP_UI_EV_TW_CANCEL_PAGE:
            break;
        case APP_UI_EV_BESAUD_CONNECTED:
            app_ui_tws_sm_submit_msg_to_super(evt,p_tws_fsm_ctx->active_event);
            break;
        case APP_UI_EV_CASE_CLOSE:
        {
            bud_box_state box_state = app_ui_get_local_box_state();
            if (box_state > IBRT_IN_BOX_CLOSED)
            {
                LOG_I("[TWS-FSM]: box state %d, ignore close", box_state);
                app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE, p_tws_fsm_ctx->active_event);
                break;
            }
            bud_box_state state = app_ui_get_peer_box_state();
            bool peer_ibox = (state == IBRT_IN_BOX_CLOSED || state == IBRT_IN_BOX_OPEN);
            bool peer_obox = (state == IBRT_OUT_BOX || state == IBRT_OUT_BOX_WEARED);

            bta_tws_attributes_t *cfg = app_ui_get_config();
            if ((peer_ibox) ||(peer_obox && !cfg->disc_tws_imm_on_single_bud_closed))
            {
                if (cfg->close_box_delay_tws_disc_timeout != 0)
                {
                    osTimerStart(p_tws_fsm_ctx->delay_disc_timer_id, cfg->close_box_delay_tws_disc_timeout);
                    break;
                }
            }
        }
        //fall through
        case APP_UI_EV_FREE_MAN_MODE:
        case APP_UI_EV_KEEP_ONLY_MOB_LINK:
        case APP_UI_EV_SYS_SHUTDOWN:
        case APP_UI_EV_EXIT_EARBUD_MODE:
        case APP_UI_EV_ALL_DISCONNECT_SIG:
            bts_tws_if_disconnect_acl_link();
            break;
        case APP_UI_EV_TW_DISCONNECTED:
        {
            bta_tws_attributes_t* p_link_config = app_ui_get_config();

            /* Both sides initiate TWS reconnect */
            if ((bts_core_is_freeman_mode() == false)
                && ((reasonCode == IBRT_CONN_CONNECTION_TIMEOUT)
                || (reasonCode == IBRT_CONN_ERROR_LMP_RSP_TIMEOUT)
                || (reasonCode == IBRT_UI_CONN_TERM_LOW_RESOURCES)
                || (reasonCode == IBRT_LMP_TX_BUFFER_OVERFLOW))
                && (p_tws_fsm_ctx->tws_reconnect_times < p_link_config->reconnect_tws_max_times)
                && (app_ui_get_local_box_state() != IBRT_IN_BOX_CLOSED)
                )
            {
                app_ui_update_tws_reconnect_max_times(evt, reasonCode);
                TWS_STATE_TRAN(p_tws_fsm_ctx,TWS_STATE_DISCONNECTED);
                p_tws_fsm_ctx->reconnect_event = APP_UI_EV_TWS_RECONNECT;
                osTimerStart(p_tws_fsm_ctx->tws_reconnect_timer_id,p_link_config->reconnect_tws_wait_ready_timeout);
                app_ui_tws_sm_submit_msg_to_super(evt,p_tws_fsm_ctx->active_event);
            }
            else
            {
                TWS_STATE_TRAN(p_tws_fsm_ctx,TWS_STATE_DISCONNECTED);
                app_ui_tws_sm_submit_msg_to_super(evt,p_tws_fsm_ctx->active_event);
            }
        }
            break;
        case APP_UI_EV_TWS_PAIRING:
            app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE, evt);
            break;
        /*
         * peer side event trigger tws connected and bes audio connection haven't created.
         * wait for BESAUD_CONNECTED Msg here.
        */
        case APP_UI_EV_AUTO_CONNECT_SIG:
        case APP_UI_EV_TWS_CONNECT_SIG:
        case APP_UI_EV_CASE_OPEN:
        case APP_UI_EV_UNDOCK:
        case APP_UI_EV_WEAR_UP:
        case APP_UI_EV_PEER_CASE_OPEN:
        case APP_UI_EV_PEER_UNDOCK:
        case APP_UI_EV_PEER_WEAR_UP:
            if(bts_tws_channel_is_connected())
            {
                app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE,evt);
            }
            break;
        default:
            app_ui_tws_sm_submit_msg_to_super(APP_UI_EV_TWS_FSM_IGNORE,evt);
            break;
    }
}

void app_ui_tws_sm_handle_event(app_ui_evt_t evt, uint8_t reasonCode)
{
    app_ui_tws_sm_t *p_tws_fsm_ctx = app_ui_tws_sm_ctx();
    tws_fsm_states prev_state = p_tws_fsm_ctx->curr_state;
    tws_fsm_states curr_state;

    if (app_ui_is_user_action_event(evt)) {
        p_tws_fsm_ctx->active_event = evt;
    }

    LOG_I("[TWS-FSM]:curr state=%s, recv evt=%s, reasoncode:0x%x",
          tws_sm_state_to_string(prev_state),
          app_ui_event_to_string(evt), reasonCode);

    app_ui_mnt_record(BTTWS_SM, prev_state, evt, reasonCode);

    switch (p_tws_fsm_ctx->curr_state) {
    case TWS_STATE_DISCONNECTED:
        app_ui_tws_sm_disconnected_state_on_event(evt, reasonCode);
        break;
    case TWS_STATE_CONNECTING:
        app_ui_tws_sm_connecting_state_on_event(evt, reasonCode);
        break;
    case TWS_STATE_CONNECTED:
        app_ui_tws_sm_connected_state_on_event(evt, reasonCode);
        break;
    default:
        RUNTIME_ASSERT(0, "Invalid tws state=%d", p_tws_fsm_ctx->curr_state);
        break;
    }

    curr_state = p_tws_fsm_ctx->curr_state;
    if (curr_state != prev_state) {
        app_ui_mnt_record(BTTWS_SM, prev_state, curr_state, evt, 0);
        LOG_I("[TWS-FSM][Pre: %s] [Event: %s] [Curr: %s]",
              tws_sm_state_to_string(prev_state),
              app_ui_event_to_string(evt),
              tws_sm_state_to_string(curr_state));
    }
}
