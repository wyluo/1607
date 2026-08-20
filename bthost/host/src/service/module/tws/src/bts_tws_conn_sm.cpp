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
#include <string.h>
#include <assert.h>
#include "bluetooth_bt_api.h"
#include "app_bt.h"
#include "hsm.h"
#include "app_utils.h"
#include "bts_tws_channel.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "bts_tws_conn_sm.h"
#include "bts_tws_conn.h"
#include "bts_bt_conn.h"
#include "bts_core_conn.h"
#include "bts_core_if.h"
#include "bts_tws_callback_handler.h"
#include "app_ibrt_configure.h"
#include "bt_service_thread.h"
#include "bthost_logger.h"
#define BESAUD_CONNECTING_TIMEOUT       (5000)

static const char * const g_tws_log_event_str[] =
{
    "SIG_TWS_CONNECT",
    "SIG_TWS_SWITCH",
    "SIG_TWS_DISCONNECT",
    "SIG_SHARE_TWS_INFO",
    "SIG_CANCEL_TWS_CONNECT_PAGE",

    "EVT_TWS_CONNECT_FAILED",
    "EVT_TWS_CONNECT_TIMEOUT",
    "EVT_BESAUD_CONNECT_TIMEOUT",
    "EVT_TWS_DISCONNECT_TIMEOUT",

    "EVT_TWS_CONNECTED",
    "EVT_TWS_ENCRYPT",
    "EVT_TWS_SIMPLE_PAIRING_COMPLETED",
    "EVT_TWS_BESAUD_CONNECTED",
    "EVT_TWS_BT_MSS_COMPLETE",
    "EVT_TWS_DISCONNECTED",
    "EVT_BESAUD_DISCONNECTED",
    "EVT_SHARE_INFO_COMPLETED",
    "EVT_TWS_CONNECTING_CANCELED"
};

typedef void (*tws_sm_post_func)(void*);

#define TWS_SM_DEBUG_TRACE(format,evt) if(evt > 0){\
        LOG_I(format,g_tws_log_event_str[evt-TWS_EVENT_BASE]);\
    }else if(evt == START_EVT){\
        LOG_I(format,"START");\
    }else if(evt == ENTRY_EVT){\
        LOG_I(format,"ENTRY");\
    }else if(evt == EXIT_EVT){\
        LOG_I(format,"EXIT");\
    }else ((void)0)

struct ibrt_tws_state_machine
{
    Hsm super;

    State tws_disconnected;
    State tws_connecting;
    State tws_connected;
    State besaud_connecting;//sub state
    State w4_share_tws_info;
    void (*share_info_cb)(void);
    tws_sm_post_func func;
    void* param0;
    uint8_t tws_connect_mode;
    uint32_t page_to;
    ibrt_conn_acl_state tws_conn_state;
    ibrt_conn_acl_state besaud_conn_state;
    bool acl_already_exist_pending;
};

osTimerId  ibrt_tws_connection_exp_handler_timer_id;
void bts_tws_error_handle_timer_cb(void const *current_evt);
osTimerDef (IBRT_TWS_ERROR_HANDLER_TIMER, bts_tws_error_handle_timer_cb);

struct ibrt_tws_state_machine ibrt_tws_statemachine;

void bts_tws_error_handle_timer_cb(void const *current_evt)
{
    Hsm* tws_sm = (Hsm *)&ibrt_tws_statemachine;

    if (tws_sm->curr == &ibrt_tws_statemachine.tws_connecting)
    {
        if (ibrt_tws_statemachine.acl_already_exist_pending)
        {
            ibrt_tws_statemachine.acl_already_exist_pending = false;
            app_tws_ibrt_tws_sm_send_msg(EVT_TWS_CONNECT_FAILED, IBRT_UI_EVT_STATUS_ERROR);
        }
        else
        {
            app_tws_ibrt_tws_sm_send_msg(EVT_TWS_CONNECT_TIMEOUT);
        }
    }
    else if (tws_sm->curr == &ibrt_tws_statemachine.besaud_connecting)
    {
        app_tws_ibrt_tws_sm_send_msg(EVT_BESAUD_CONNECT_TIMEOUT);
    }
    else if (tws_sm->curr == &ibrt_tws_statemachine.tws_connected)
    {
        app_tws_ibrt_tws_sm_send_msg(EVT_TWS_DISCONNECT_TIMEOUT);
    }
}

bool bts_tws_sm_is_connecting(void)
{
    Hsm* tws_sm = (Hsm *)&ibrt_tws_statemachine;

    if ((tws_sm->curr == &ibrt_tws_statemachine.besaud_connecting)
        || (tws_sm->curr == &ibrt_tws_statemachine.tws_connecting))
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool bts_tws_sm_is_in_pairing(void)
{
    return (IBRT_TWS_INITIATE_BY_PAIRING == ibrt_tws_statemachine.tws_connect_mode);
}

bool bts_tws_sm_is_besaud_connnected(void)
{
    return (IBRT_CONN_ACL_CONNECTED == ibrt_tws_statemachine.besaud_conn_state);
}

ibrt_conn_acl_state bts_tws_get_connection_state(void)
{
    Hsm* tws_sm = (Hsm *)&ibrt_tws_statemachine;
    ibrt_conn_acl_state  tws_pairing_state;

    if (tws_sm->curr == &ibrt_tws_statemachine.tws_connecting)
    {
        tws_pairing_state = IBRT_CONN_ACL_CONNECTING;
    }
    else if (tws_sm->curr == &ibrt_tws_statemachine.tws_disconnected)
    {
        tws_pairing_state = IBRT_CONN_ACL_DISCONNECTED;
    }
    else
    {
        tws_pairing_state = IBRT_CONN_ACL_CONNECTED;
    }

    return tws_pairing_state;
}

bool bts_tws_sm_is_disconnected(void)
{
    return (IBRT_CONN_ACL_DISCONNECTED == bts_tws_get_connection_state());
}

bool bts_tws_sm_is_tws_info_shared(void)
{
    Hsm* tws_sm = (Hsm *)&ibrt_tws_statemachine;
    return tws_sm->curr == &ibrt_tws_statemachine.tws_connected;
}

void bts_tws_register_share_info_cb(void (*cb)(void))
{
    ibrt_tws_statemachine.share_info_cb = cb;
}

Msg const* bts_tws_sm_state_top(struct ibrt_tws_state_machine *me, Msg *msg)
{
    switch (msg->evt)
    {
        case START_EVT:
            STATE_START(me, &me->tws_disconnected);
            return 0;
        case EVT_TWS_SIMPLE_PAIRING_COMPLETED:
        {
            bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_SIMPLE_PIARING_COMPLETE, 0);
            return 0;
        }
        case ENTRY_EVT:
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bts_tws_sm_state_disconnected(struct ibrt_tws_state_machine *me, Msg *msg)
{
    TWS_SM_DEBUG_TRACE("TWS-STATE:DISCONNECTED EVENT=%s",msg->evt);
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        {
            osTimerStop(ibrt_tws_connection_exp_handler_timer_id);
            ibrt_tws_statemachine.besaud_conn_state = IBRT_CONN_ACL_DISCONNECTED;
        }
            return 0;
        case SIG_TWS_CONNECT:
        {
            ibrt_conn_config_t* ibrt_conn_config = app_ibrt_conn_get_config();
            uint32_t page_to = msg->param1;

            if (page_to == 0)
            {
                page_to = IBRT_TWS_PAGE_TIMEOUT;
            }

            LOG_I("TWS-STATE:page addr: %02x... timeout 0x%x, idle %d", p_tws_ctrl->peer_addr.address[0], page_to, msg->param2);

            if (bt_adapter_connect_acl_with_page_timeout(&p_tws_ctrl->peer_addr, page_to, msg->param2) == BT_STS_PENDING)
            {
                me->tws_connect_mode = msg->param0;
                LOG_I("%s: wait 03 timeout = %d", __func__, ibrt_conn_config->connect_no_03_timeout);
                osTimerStart(ibrt_tws_connection_exp_handler_timer_id, ibrt_conn_config->connect_no_03_timeout);
                STATE_TRAN(me, &me->tws_connecting);
            }
            else
            {
                bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_CONNECTING_FAILURE, msg->param0);
            }
        }
            return 0;
        case SIG_CANCEL_TWS_CONNECT_PAGE:
        {
            BTIF_BT_ACTIVITY_STOP_E stop_cancel_result = app_tws_ibrt_stop_pending_page_activity((bt_bdaddr_t*)&p_tws_ctrl->peer_addr);

            if (stop_cancel_result == BTIF_STOP_IN_PENDING_SUCESS || stop_cancel_result == BTIF_STOP_IN_ONGOING_SUCESS)
            {
                STATE_TRAN(me, &me->tws_disconnected);
                osTimerStop(ibrt_tws_connection_exp_handler_timer_id);
                bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_CONNECTING_FAILURE, BTIF_BEC_UNKNOWN_CONN_IDENTIFIER);
            }
            else
            {
                osTimerStop(ibrt_tws_connection_exp_handler_timer_id);
                bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_DISCONNECTED, msg->param0);
            }
        }
            return 0;
        case EVT_TWS_CONNECTED:
            if ((ibrt_conn_error_e)msg->param0 == IBRT_UI_ACL_ALREADY_EXIST)
            {
                // Controller reports ACL already exists; BTIF_BTEVENT_LINK_CONNECT_CNF is suppressed
                // for this status, so wait 500ms for it to arrive via the normal connected path.
                me->acl_already_exist_pending = true;
                osTimerStart(ibrt_tws_connection_exp_handler_timer_id, 500);
            }
            else
            {
                me->acl_already_exist_pending = false;
                osTimerStop(ibrt_tws_connection_exp_handler_timer_id);
                STATE_TRAN(me, &me->tws_connected);
            }
            return 0;
        case EXIT_EVT:
            me->acl_already_exist_pending = false;
            return 0;
    }

    return msg;
}

Msg const* bts_tws_sm_state_connecting(struct ibrt_tws_state_machine *me, Msg *msg)
{
    TWS_SM_DEBUG_TRACE("TWS-STATE:CONNECTING EVENT=%s",msg->evt);
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        {
            if (IBRT_TWS_INITIATE_BY_PAIRING == me->tws_connect_mode )
            {
                bts_tws_conn_paring_state_changed(IBRT_CONN_PAIRING_IN_PROGRESS, 0);
            }
            else
            {
                bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_CONNECTING, 0);
            }
        }
            return 0;
        case SIG_CANCEL_TWS_CONNECT_PAGE:
        {
            BTIF_BT_ACTIVITY_STOP_E stop_cancel_result = app_tws_ibrt_stop_pending_page_activity((bt_bdaddr_t*)&p_tws_ctrl->peer_addr);
            if (stop_cancel_result == BTIF_STOP_IN_PENDING_SUCESS || stop_cancel_result == BTIF_STOP_IN_ONGOING_SUCESS)
            {
                STATE_TRAN(me, &me->tws_disconnected);
                osTimerStop(ibrt_tws_connection_exp_handler_timer_id);
                bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_CONNECTING_FAILURE, BTIF_BEC_UNKNOWN_CONN_IDENTIFIER);
            }
            else
            {
                btif_hci_cancel_create_connection((bt_bdaddr_t*)&p_tws_ctrl->peer_addr);
            }
        }
            return 0;
        case EVT_TWS_CONNECTED:
            osTimerStop(ibrt_tws_connection_exp_handler_timer_id);
            STATE_TRAN(me, &me->tws_connected);
            return 0 ;
        case EVT_TWS_CONNECT_FAILED:
        {
            osTimerStop(ibrt_tws_connection_exp_handler_timer_id);

            if (IBRT_TWS_INITIATE_BY_PAIRING == me->tws_connect_mode)
            {
                bts_tws_conn_paring_state_changed(IBRT_CONN_PAIRING_TIMEOUT, msg->param0);
                me->tws_connect_mode = IBRT_TWS_INITIATE_BY_CONNECT;
            }
            else
            {
                bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_CONNECTING_FAILURE, msg->param0);
            }
            STATE_TRAN(me, &me->tws_disconnected);
        }
        return 0 ;
        case EVT_TWS_CONNECT_TIMEOUT:
            app_ibrt_conn_controller_error_handler(IBRT_CONTROLLER_TWS_NO_03, true, NULL);
            return 0;
        case EVT_TWS_DISCONNECTED:
            STATE_TRAN(me, &me->tws_disconnected);
            return 0;
        case EVT_TWS_CONNECTING_CANCELED:
            //According to the SPEC,this cmd_complete just report status:00/0b/02.
            //btc may report 0c replace 0b
            //stack not report status:00
        {
            if (msg->param0 == BTIF_BEC_ACL_ALREADY_EXISTS
                || msg->param0 ==BTIF_BEC_COMMAND_DISALLOWED)
            {
                LOG_I("stop cancel fail,because btc is connected,04 03 0b is reported");
                ibrt_conn_config_t* ibrt_conn_config = app_ibrt_conn_get_config();
                btif_remote_device_t *remdev = app_bt_get_remote_dev_by_handle(bts_tws_conn_get_tws_acl_handle());
                osTimerStart(ibrt_tws_connection_exp_handler_timer_id, ibrt_conn_config->disconnect_no_05_timeout);
                app_bt_call_func_in_bt_thread((uint32_t)remdev, 0, 0, 0, (uint32_t)bts_bt_sink_conn_disconnect_connection);
            }
            else if (msg->param0 == BTIF_BEC_UNKNOWN_CONN_IDENTIFIER)
            {
                LOG_I("no connection exist, but cancel ,please check why???");
            }
            else
            {
                bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_CONNECTING_FAILURE, msg->param0);
                STATE_TRAN(me, &me->tws_disconnected);
            }

            bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_CONNECTING_FAILURE, msg->param0);
        }
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bts_tws_sm_state_connected(struct ibrt_tws_state_machine *me, Msg *msg)
{
    TWS_SM_DEBUG_TRACE("TWS-STATE:CONNECTED EVENT=%s", msg->evt);
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        {
            app_tws_ibrt_start_boost_freq();
            bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_CONNECTED,0);
        }
        return 0;
        case EVT_SHARE_INFO_COMPLETED:
            if (me->func != NULL)
            {
                me->func(me->param0);
            }
            bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_PROFILES_CONNECTED, 0);
        return 0;
        case EVT_TWS_ENCRYPT:
        {
            bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_AUTH_COMPLETE, 0);
            if (bts_tws_conn_get_tws_acl_bt_role() == BTIF_BCR_SLAVE && !bts_tws_sm_is_besaud_connnected())
            {
                STATE_START(me, &me->besaud_connecting);
            }
            return 0;
        }
        case SIG_TWS_DISCONNECT:
        {
            ibrt_conn_config_t* ibrt_conn_config = app_ibrt_conn_get_config();
            btif_remote_device_t *remdev = app_bt_get_remote_dev_by_handle(bts_tws_conn_get_tws_acl_handle());
            osTimerStart(ibrt_tws_connection_exp_handler_timer_id, ibrt_conn_config->disconnect_no_05_timeout);
            app_bt_call_func_in_bt_thread((uint32_t)remdev, 0, 0, 0, (uint32_t)bts_bt_sink_conn_disconnect_connection);
        }
        return 0;
        case SIG_SHARE_TWS_INFO:
            if (bts_tws_sm_is_besaud_connnected())
            {
                me->func = (tws_sm_post_func)msg->param1;
                me->param0 = (void*)msg->param0;
                STATE_TRAN(me, &me->w4_share_tws_info);
            }
            else
            {
                LOG_D("BESAUD NOT CONNECTED!");
            }
            return 0;
        case EVT_BESAUD_CONNECTED: //only master receive bes audio connected in  this state
        {
            me->besaud_conn_state =IBRT_CONN_ACL_CONNECTED;
            if (IBRT_TWS_INITIATE_BY_PAIRING == me->tws_connect_mode )
            {
                bts_tws_conn_paring_state_changed(IBRT_CONN_PAIRING_COMPLETE, 0);
                me->tws_connect_mode = IBRT_TWS_INITIATE_BY_CONNECT;
            }
            if (ibrt_tws_statemachine.share_info_cb != NULL)
            {
                ibrt_tws_statemachine.share_info_cb();
                STATE_TRAN(me, &me->w4_share_tws_info);
            }
            else
            {
                bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_PROFILES_CONNECTED, 0);
            }
        }
            return 0;
        case EVT_TWS_DISCONNECTED:
        {
            osTimerStop(ibrt_tws_connection_exp_handler_timer_id);
            bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_DISCONNECTED, msg->param0);
            STATE_TRAN(me, &me->tws_disconnected);
        }
            return 0;
        case EVT_TWS_DISCONNECT_TIMEOUT:
            app_ibrt_conn_controller_error_handler(IBRT_CONTROLLER_TWS_NO_05, true, NULL);
            STATE_TRAN(me, &me->tws_disconnected);
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bts_tws_sm_state_besaud_connecting(struct ibrt_tws_state_machine *me, Msg *msg)
{
    TWS_SM_DEBUG_TRACE("TWS-STATE:BESAUD-CONNECTING EVENT=%s",msg->evt);
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        {
            osTimerStart(ibrt_tws_connection_exp_handler_timer_id, BESAUD_CONNECTING_TIMEOUT);
            bts_tws_channel_client_create(bts_tws_conn_get_tws_acl_handle());
        }
            return 0;
        case EVT_BESAUD_CONNECTED:
        {
            osTimerStop(ibrt_tws_connection_exp_handler_timer_id);
            me->besaud_conn_state = IBRT_CONN_ACL_CONNECTED;

            if (IBRT_TWS_INITIATE_BY_PAIRING == me->tws_connect_mode )
            {
                bts_tws_conn_paring_state_changed(IBRT_CONN_PAIRING_COMPLETE, 0);
                me->tws_connect_mode = IBRT_TWS_INITIATE_BY_CONNECT;
            }
            if (ibrt_tws_statemachine.share_info_cb != NULL)
            {
                STATE_TRAN(me, &me->w4_share_tws_info);
            }
            else
            {
                STATE_TRAN(me, &me->tws_connected);
                bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_PROFILES_CONNECTED, 0);
            }
        }
        return 0;
        case EVT_BESAUD_CONNECT_TIMEOUT:
            // app_ibrt_conn_controller_error_handler(IBRT_TWS_BESAUD_CONNECT_ERROR, false, NULL);
            app_tws_ibrt_tws_sm_send_msg(SIG_TWS_DISCONNECT);
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bts_tws_sm_state_w4_share_tws_info(struct ibrt_tws_state_machine *me, Msg *msg)
{
    TWS_SM_DEBUG_TRACE("TWS-STATE:W4-SHAREINFO EVENT=%s",msg->evt);

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            return 0;
        case EVT_SHARE_INFO_COMPLETED:
            if (me->func != NULL)
            {
                me->func(me->param0);
            }
            bts_tws_conn_acl_state_changed(IBRT_CONN_ACL_PROFILES_CONNECTED, 0);
            app_sysfreq_req(APP_SYSFREQ_USER_IBRT, APP_SYSFREQ_32K);
            STATE_TRAN(me, &me->tws_connected);
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

static void bts_tws_sm_ctor(struct ibrt_tws_state_machine *me)
{
    HsmCtor((Hsm *)me, "ibrt_sm", (EvtHndlr)bts_tws_sm_state_top);

    AddState(&me->tws_disconnected, "tws_disconnected", &((Hsm *)me)->top, (EvtHndlr)bts_tws_sm_state_disconnected);
    AddState(&me->tws_connecting, "tws_connecting", &((Hsm *)me)->top, (EvtHndlr)bts_tws_sm_state_connecting);
    AddState(&me->tws_connected, "tws_connected", &((Hsm *)me)->top, (EvtHndlr)bts_tws_sm_state_connected);
    AddState(&me->besaud_connecting, "besaud_connecting",  &me->tws_connected, (EvtHndlr)bts_tws_sm_state_besaud_connecting);
    AddState(&me->w4_share_tws_info, "share_tws_info",  &me->tws_connected, (EvtHndlr)bts_tws_sm_state_w4_share_tws_info);
}

void bts_tws_sm_start()
{
    ibrt_tws_statemachine.tws_conn_state = IBRT_CONN_ACL_DISCONNECTED;
    ibrt_tws_statemachine.besaud_conn_state = IBRT_CONN_ACL_DISCONNECTED;
    ibrt_tws_connection_exp_handler_timer_id = osTimerCreate(osTimer(IBRT_TWS_ERROR_HANDLER_TIMER), osTimerOnce, NULL);
    bts_tws_sm_ctor(&ibrt_tws_statemachine);

    HsmOnStart((Hsm *)&ibrt_tws_statemachine);
}

int app_tws_ibrt_tws_sm_send_msg(ibrt_tws_message_e evt, uint32_t param0, uint32_t param1, uint32_t param2)
{
    //switch thread
    app_ibrt_conn_msg_t msg;

    msg.event = evt;
    msg.param0 = param0;
    msg.param1 = param1;
    msg.param2 = param2;

    if (bt_svc_base_thread_run_func(app_ibrt_conn_dispatch_event, (uint8_t *)&msg, sizeof(msg)) != true)
    {
        LOG_D("TWS-STATE critical,drop msg:0x%x", evt);
    }

    return 0;
}

int app_tws_ibrt_tws_sm_on_event(unsigned int event, uint32_t param0, uint32_t param1, uint32_t param2)
{
    Msg message;

    message.evt = event;
    message.param0= param0;
    message.param1= param1;
    message.param2= param2;

    HsmOnEvent((Hsm *)&ibrt_tws_statemachine, &message);

    return 0;
}

