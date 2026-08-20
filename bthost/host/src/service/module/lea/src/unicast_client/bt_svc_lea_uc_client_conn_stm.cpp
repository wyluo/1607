/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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

/*****************************header include********************************/
#include "bluetooth_bt_api.h"
#include "app_bt_func.h"
#include "bt_service_thread.h"
#include "bthost_logger.h"
#include "hsm.h"
#include "bes_gap_api.h"

#include "bt_svc_lea_uc_client_api.h"
#include "bt_svc_lea_uc_client.h"
#include "bt_svc_lea_uc_client_ase_stm.h"

#ifdef AOB_MOBILE_ENABLED
/*********************external function declaration*************************/

/************************private macro defination***************************/
#define CASES(s) case s:return "["#s"]";
#define MOBILE_WAIT_BLE_DEF_TIMEOUT         (2000)
#define MOBILE_CONN_INVALID_LID             (0xFF)
#define MOBILE_MONITER_TIMER_NAME           "uc_cli_conn_timer"

/************************private type defination****************************/

/************************private variable defination************************/

/**********************private function declaration*************************/
const char* bt_svc_lea_uc_client_conn_sm_event_to_string(int event)
{
    switch(event)
    {
        CASES(REQ_BLE_RECONNECT)
        CASES(REQ_BLE_DISCONNECT)
        CASES(EVT_BLE_RECONNECTING_CANCELLED)
        CASES(EVT_BLE_CONNECTED)
        CASES(EVT_BLE_RECONNECT_BOND_FAIL)
        CASES(EVT_BLE_RECONNECT_FAILED)
        CASES(EVT_BLE_RECONNECT_TIMEOUT)
        CASES(EVT_BLE_DISCONNECTED)
        CASES(START_EVT)
        CASES(ENTRY_EVT)
        CASES(EXIT_EVT)
    }
    return "[UNDEFINE EVENT]";
}

void bts_lea_uc_client_conn_sm_report(uint8_t event,  ble_event_handled_t* p)
{
    const BLE_AUD_MOB_CORE_EVT_CB_T *report_cb = NULL;

    report_cb = bt_svc_lea_uc_client_get_evt_cb();

    if (report_cb && report_cb->mob_ble_acl_state_changed)
    {
        report_cb->mob_ble_acl_state_changed(event, p);
    }
}

void bt_svc_lea_uc_client_conn_sm_timeout_handler(void *stm)
{
    bt_svc_lea_uc_client_conn_stm_t *ble_mobile_link = (bt_svc_lea_uc_client_conn_stm_t*)stm;
    State *current_state  = ((Hsm *)ble_mobile_link)->curr;

    if(current_state == &ble_mobile_link->connecting)
    {
        bt_svc_lea_uc_client_conn_link_send_message(ble_mobile_link, EVT_BLE_RECONNECT_TIMEOUT, 0, 0);
    }
    else if(current_state == &ble_mobile_link->disconnecting) {
        //
    }
}

void bt_svc_lea_uc_client_conn_sm_init(bt_svc_lea_uc_client_conn_stm_t *ble_mobile_sm)
{
    // Timer init
    osTimerAttr_t timer_def = {0};

    LOG_D("le_core: %s",__func__);
    ble_mobile_sm->conidx = MOBILE_CONN_INVALID_LID;

    timer_def.name = MOBILE_MONITER_TIMER_NAME;
    ble_mobile_sm->moniter_timer_id =
        osTimerNew(bt_svc_lea_uc_client_conn_sm_timeout_handler ,osTimerOnce, ble_mobile_sm, &timer_def);

    bt_svc_lea_uc_client_conn_sm_startup(ble_mobile_sm);
}

void bt_svc_lea_uc_client_conn_sm_deinit(bt_svc_lea_uc_client_conn_stm_t *ble_mobile_sm)
{
    if (ble_mobile_sm->moniter_timer_id)
    {
        osTimerDelete(ble_mobile_sm->moniter_timer_id );
    }

    memset(ble_mobile_sm, 0, sizeof(bt_svc_lea_uc_client_conn_stm_t));
}

Msg const* bt_svc_lea_uc_client_conn_hsm_state_super(bt_svc_lea_uc_client_conn_stm_t *me, Msg *msg)
{
    LOG_I("LE-MOBILE(%d/%d): SUPER ON EVT:%s", me->link_id, me->conidx,
        bt_svc_lea_uc_client_conn_sm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            STATE_START(me, &me->idle);
            return 0;
        case ENTRY_EVT:
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bt_svc_lea_uc_client_conn_sm_state_idle(bt_svc_lea_uc_client_conn_stm_t *me, Msg *msg)
{
    LOG_I("LE-MOBILE(%d/%d): IDLE ON EVT:%s", me->link_id, me->conidx,
        bt_svc_lea_uc_client_conn_sm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            {
                me->conidx = GAP_INVALID_CONIDX;
                me->direction_allow = 0;
                me->conn_dir_bf = 0;
                me->timeout_ms  = 0;
                memset((uint8_t*)&me->address, 0, sizeof(ble_bdaddr_t));
            }
            return 0;
        case ENTRY_EVT:
            return 0;
        case REQ_BLE_RECONNECT:
            if (!me->timeout_ms)
            {
                me->timeout_ms = MOBILE_WAIT_BLE_DEF_TIMEOUT;
            }
            STATE_TRAN(me, &me->connecting);
            return 0;
        case EVT_BLE_CONNECTED:
            me->conidx = msg->param0;
            STATE_TRAN(me, &me->connected);
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bt_svc_lea_uc_client_conn_sm_state_connecting(bt_svc_lea_uc_client_conn_stm_t *me, Msg *msg)
{
    LOG_I("LE-MOBILE(%d/%d): RECONECTING ON EVT:%s", me->link_id, me->conidx,
        bt_svc_lea_uc_client_conn_sm_event_to_string(msg->evt));
    ble_event_handled_t p;

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            osTimerStart(me->moniter_timer_id, me->timeout_ms);
            bes_ble_gap_connect_ble_audio_device((bes_ble_bdaddr_t *)&me->address, BES_GAP_OWN_PUBLIC, 2);

            p.connect_handled.conidx = INVALID_CONNECTION_INDEX;
            p.connect_handled.peer_bdaddr = me->address;
            bts_lea_uc_client_conn_sm_report(MOB_BLE_AUD_CONNECTING, &p);
            return 0;
        case EVT_BLE_CONNECTED:
            me->conidx = msg->param0;
            osTimerStop(me->moniter_timer_id);
            STATE_TRAN(me, &me->connected);
            return 0;
        case EVT_BLE_RECONNECTING_CANCELLED:
        case EVT_BLE_RECONNECT_FAILED:
            osTimerStop(me->moniter_timer_id);

            p.connect_handled.peer_bdaddr = me->address;

            STATE_TRAN(me, &me->idle);
            bts_lea_uc_client_conn_sm_report(MOB_BLE_AUD_CONNECTION_FAILED, &p);
            return 0;
        case REQ_BLE_CANCEL:
        case EVT_BLE_RECONNECT_TIMEOUT:
            bes_ble_gap_cancel_connecting();
            return 0;
        case EVT_BLE_DISCONNECTED:
            p.disconnect_handled.conidx      = me->conidx;
            p.disconnect_handled.errCode     = msg->param0;
            p.disconnect_handled.peer_bdaddr = me->address;

            STATE_TRAN(me, &me->idle);
            bts_lea_uc_client_conn_sm_report(MOB_BLE_AUD_DISCONNECTED, &p);
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bt_svc_lea_uc_client_conn_sm_state_connected(bt_svc_lea_uc_client_conn_stm_t *me, Msg *msg)
{
    ble_event_handled_t p;

    LOG_I("LE-MOBILE(%d/%d): CONNECTED ON EVT:%s", me->link_id, me->conidx,
        bt_svc_lea_uc_client_conn_sm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            return 0;
        case REQ_BLE_DISCONNECT:
            STATE_TRAN(me, &me->disconnecting);
            return 0;
        case EVT_BLE_DISCONNECTED:
            p.disconnect_handled.conidx      = me->conidx;
            p.disconnect_handled.errCode     = msg->param0;
            p.disconnect_handled.peer_bdaddr = me->address;

            STATE_TRAN(me, &me->idle);
            bts_lea_uc_client_conn_sm_report(MOB_BLE_AUD_DISCONNECTED, &p);
            return 0;
        case EVT_BLE_RECONNECT_BOND_FAIL:
            p.connect_handled.conidx = me->conidx;
            p.connect_handled.peer_bdaddr = me->address;

            STATE_TRAN(me, &me->disconnecting);
            bts_lea_uc_client_conn_sm_report(MOB_BLE_AUD_BOND_FAIL, &p);
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bt_svc_lea_uc_client_conn_sm_state_disconnecting(bt_svc_lea_uc_client_conn_stm_t *me, Msg *msg)
{
    ble_event_handled_t p;

    LOG_I("LE-MOBILE(%d/%d): DISCONNECTING ON EVT:%s", me->link_id, me->conidx,
        bt_svc_lea_uc_client_conn_sm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            osTimerStart(me->moniter_timer_id, me->timeout_ms);
            bes_ble_gap_start_disconnect(me->conidx);
            return 0;
        case EVT_BLE_DISCONNECTED:
        {
            osTimerStop(me->moniter_timer_id);

            p.disconnect_handled.conidx      = me->conidx;
            p.disconnect_handled.errCode     = msg->param0;
            p.disconnect_handled.peer_bdaddr = me->address;

            STATE_TRAN(me, &me->idle);
            bts_lea_uc_client_conn_sm_report(MOB_BLE_AUD_DISCONNECTED, &p);
        } return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

void bt_svc_lea_uc_client_conn_sm_startup(bt_svc_lea_uc_client_conn_stm_t *ble_mobile_sm)
{
    LOG_I("LE-MOBILE(%d/%d): Startup", ble_mobile_sm->link_id, ble_mobile_sm->conidx);

    DUMP8_I(ble_mobile_sm->address.addr, BT_ADDR_OUTPUT_PRINT_NUM);

    HsmCtor((Hsm *)ble_mobile_sm, "ble_mobile_stm", (EvtHndlr)bt_svc_lea_uc_client_conn_hsm_state_super);
    AddState(&ble_mobile_sm->idle, "connecting", &((Hsm *)ble_mobile_sm)->top, (EvtHndlr)bt_svc_lea_uc_client_conn_sm_state_idle);
    AddState(&ble_mobile_sm->connecting, "connecting", &((Hsm *)ble_mobile_sm)->top, (EvtHndlr)bt_svc_lea_uc_client_conn_sm_state_connecting);
    AddState(&ble_mobile_sm->connected, "connected", &((Hsm *)ble_mobile_sm)->top, (EvtHndlr)bt_svc_lea_uc_client_conn_sm_state_connected);
    AddState(&ble_mobile_sm->disconnecting, "disconnecting", &((Hsm *)ble_mobile_sm)->top, (EvtHndlr)bt_svc_lea_uc_client_conn_sm_state_disconnecting);

    HsmOnStart((Hsm *)ble_mobile_sm);
}

bt_svc_lea_uc_client_conn_state bt_svc_lea_uc_client_conn_get_connection_state(bt_svc_lea_uc_client_conn_stm_t* ble_mobile_sm)
{
    bt_svc_lea_uc_client_conn_state state = BLE_MOBILE_CONN_UNKNOWN;
    State *current_state  = ((Hsm *)ble_mobile_sm)->curr;

    if(current_state == &ble_mobile_sm->idle)
    {
        state = BLE_MOBILE_CONN_IDLE;
    }
    else if(current_state == &ble_mobile_sm->connecting)
    {
        state = BLE_MOBILE_CONN_RECONNECTING;
    }
    else if(current_state == &ble_mobile_sm->disconnecting)
    {
        state = BLE_MOBILE_CONN_DISCONNECTING;
    }
    else if((current_state == &ble_mobile_sm->connected))
    {
        state = BLE_MOBILE_CONN_CONNECTED;
    }

    LOG_I("%s, state %d", __func__, state);
    return state;
}

void bt_svc_lea_uc_client_conn_sm_on_event(uint8_t *param, int param_len)
{
    Msg* message = (Msg*)param;
    bt_svc_lea_uc_client_conn_stm_t *p_mobile_sm = NULL;

    p_mobile_sm = (bt_svc_lea_uc_client_conn_stm_t*)message->param2;
    HsmOnEvent((Hsm *)p_mobile_sm, message);
}

void bt_svc_lea_uc_client_conn_link_send_message(bt_svc_lea_uc_client_conn_stm_t *mobile_instance,
    BLE_MOBILE_CONNECT_EVENT event, uint32_t param0, uint32_t param1)
{
    Msg message;

    message.evt = event;
    message.param0 = param0;
    message.param1 = param1;
    message.param2 = (uint32_t)mobile_instance;

    bt_svc_base_thread_run_func(bt_svc_lea_uc_client_conn_sm_on_event, (uint8_t *)&message, sizeof(message));
}

#endif
