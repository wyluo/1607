/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include "hsm.h"
#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"
#include "app_bt_func.h"
#include "bthost_logger.h"
#include "bes_gap_api.h"

#include "bt_svc_lea_uc_client_api.h"

#include "bt_svc_lea_uc_server_api.h"
#include "bt_svc_lea_uc_server.h"
#include "bt_svc_lea_uc_server_evt.h"
#include "bt_svc_lea_uc_server_stm.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/
#define CASES(s) case s:return "["#s"]";
#define WAIT_MOBILE_BLE_CONN_TIME_OUT       (30000)
#define WAIT_EXCHANGE_INFO_TIME_OUT         (3000)
#define WAIT_MOBILE_BLE_DISC_TIMEOUT        (2000)

/************************private type defination****************************/

/************************private variable defination************************/
const BLE_AUD_CORE_EVT_CB_T *p_mob_connection_cb = NULL;

/**********************private function declaration*************************/
const char* bt_svc_lea_uc_server_sm_event_to_string(int event)
{
    switch(event)
    {
        CASES(REQ_MOBILE_BLE_CONNECT)
        CASES(REQ_CANCEL_BLE_ACTION)
        CASES(REQ_MOBILE_BLE_DISCONNECT)
        CASES(EVT_MOBILE_CONNECTING_CANCELLED)
        CASES(EVT_MOBILE_BLE_CONNECTED)
        CASES(EVT_MOBILE_BOND_SUCCESS)
        CASES(EVT_MOBILE_BOND_FAILURE)
        CASES(EVT_MOBILE_ENCRYPT)
        CASES(EVT_MOBILE_BLE_CONNECT_TIMEOUT)
        CASES(EVT_MOBILE_BLE_DISCONNECTED)
        CASES(START_EVT)
        CASES(ENTRY_EVT)
        CASES(EXIT_EVT)
    }
    return "[UNDEFINE EVENT]";
}

static void bt_svc_lea_uc_server_streaming_check_timer_handler(void const *param)
{
    bt_svc_lea_uc_server_stm_t *p_ble_mobile_sm = (bt_svc_lea_uc_server_stm_t*)param;

    LOG_I("d(%d) interval check streaming stoped", p_ble_mobile_sm->conidx);
    bt_svc_lea_uc_server_connection_interval_mgr(p_ble_mobile_sm->conidx, LEA_CI_MODE_DEFAULT);
}

void bt_svc_lea_uc_server_stm_connect_mobile_timeout_handler(const void *stm)
{
    bt_svc_lea_uc_server_stm_t *ble_mobile_link = (bt_svc_lea_uc_server_stm_t*)stm;
    State *current_state  = ((Hsm *)ble_mobile_link)->curr;

    if(current_state == &ble_mobile_link->connecting)
    {
        bes_ble_gap_clear_white_list_for_mobile();
        bt_svc_lea_uc_server_link_send_message(ble_mobile_link,EVT_MOBILE_BLE_CONNECT_TIMEOUT,0,0);
    }
    else if(current_state == &ble_mobile_link->disconnecting)
    {
        //
    }
}

void bt_svc_lea_uc_server_sm_init(bt_svc_lea_uc_server_stm_t *ble_mobile_sm)
{
    memset((uint8_t*)&ble_mobile_sm->address,0,sizeof(ble_bdaddr_t));
    memset((uint8_t*)&ble_mobile_sm->public_addr,0,BTIF_BD_ADDR_SIZE);
    ble_mobile_sm->conidx = INVALID_CONNECTION_INDEX;
    ble_mobile_sm->used = false;
    ble_mobile_sm->entry_connected = false;
}

Msg const* bt_svc_lea_uc_server_hsm_state_super(bt_svc_lea_uc_server_stm_t *me, Msg *msg)
{
    p_mob_connection_cb = bes_ble_aob_get_core_evt_cb();
    LOG_I("LE-MOBILE(%d/%d): SUPER ON EVT:%s", me->link_id, me->conidx, 
        bt_svc_lea_uc_server_sm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            if(me->entry_connected)
            {
                STATE_START(me, &me->connected);
            }
            else
            {
                STATE_START(me, &me->connecting);
            }
            return 0;
        case ENTRY_EVT:
            return 0;
        case EXIT_EVT:
            return 0;
        case EVT_MOBILE_BLE_DISCONNECTED:
            // Fallback: ensure disconnect always drives SM to disconnected state
            // regardless of which sub-state the SM is stuck in (e.g. connecting).
            // Without this, the SM pool leaks because sm_init(used=false) is only
            // reachable via the disconnected state's START_EVT handler.
            LOG_W("LE-MOBILE(%d/%d): SUPER handles disconnect, reason=0x%x",
                me->link_id, me->conidx, msg->param0);
            me->disconn_reson = msg->param0;
            STATE_TRAN(me, &me->disconnected);
            return 0;
    }

    return msg;
}

Msg const* bt_svc_lea_uc_server_sm_state_connecting(bt_svc_lea_uc_server_stm_t *me, Msg *msg)
{
    LOG_I("LE-MOBILE(%d/%d): CONECTING ON EVT:%s", me->link_id, me->conidx,
        bt_svc_lea_uc_server_sm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            bes_ble_gap_start_connectable_adv();
            osTimerStart(me->ble_mobile_link_moniter_timer_id,WAIT_MOBILE_BLE_CONN_TIME_OUT);
            {
                if (NULL != p_mob_connection_cb)
                {
                    p_mob_connection_cb->ble_mob_acl_state_changed(BLE_MOB_CONNECTING, &me->address,me->conidx,0);
                }
            }
            return 0;
        case EVT_MOBILE_BLE_CONNECTED:
            osTimerStop(me->ble_mobile_link_moniter_timer_id);
            me->conidx = msg->param0;
            STATE_TRAN(me, &me->connected);
            return 0;
        case EVT_MOBILE_BLE_CONNECT_TIMEOUT:
            STATE_TRAN(me, &me->disconnected);
            return 0;
        case REQ_CANCEL_BLE_ACTION:
            // not exist this case
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

static void bt_svc_lea_uc_server_update_mobile_pub_addr(bt_svc_lea_uc_server_stm_t *me)
{
    ble_bdaddr_t remote_addr = {{0}};
    if (me->address.addr_type == BLE_PEER_RANDOM)
    {
        bes_ble_gap_get_peer_solved_addr(me->conidx, &remote_addr);
    }
    else
    {
        remote_addr = me->address;
    }

    memcpy(me->public_addr, remote_addr.addr, BTIF_BD_ADDR_SIZE);
}

Msg const*bt_svc_lea_uc_server_sm_state_connected(bt_svc_lea_uc_server_stm_t *me, Msg *msg)
{
    LOG_I("LE-MOBILE(%d/%d): CONNECTED ON EVT:%s", me->link_id, me->conidx,
        bt_svc_lea_uc_server_sm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            LOG_I("LE-MOBILE: mobile conidx=%d", me->conidx);
            DUMP8_I(me->address.addr, BT_ADDR_OUTPUT_PRINT_NUM);
            // because le mobile sm created only when pacs/ascs/aics.. bond or char read,
            // and will encrypted already
            bt_svc_lea_uc_server_update_mobile_pub_addr(me);
            return 0;
        case ENTRY_EVT:
        {
            if (NULL != p_mob_connection_cb)
            {
                p_mob_connection_cb->ble_mob_acl_state_changed(BLE_MOB_CONNECTED, &me->address,me->conidx,0);
            }
        }
            return 0;
        case REQ_MOBILE_BLE_DISCONNECT:
            STATE_TRAN(me,&me->disconnecting);
            return 0;
        case EVT_MOBILE_BLE_DISCONNECTED:
            LOG_D("LE-MOBILE: mobile disconected reason = 0x%x",msg->param0);
            me->disconn_reson = msg->param0;
            STATE_TRAN(me,&me->disconnected);
            return 0;
        case EVT_MOBILE_ENCRYPT:
            if (NULL != p_mob_connection_cb)
            {
                p_mob_connection_cb->ble_mob_acl_state_changed(BLE_MOB_ENCRYPT,&me->address,me->conidx,0);
            }
            return 0;
        case EVT_MOBILE_BOND_SUCCESS:
        {
            if (NULL != p_mob_connection_cb)
            {
                p_mob_connection_cb->ble_mob_acl_state_changed(BLE_MOB_BOND_SUCCESS,&me->address,me->conidx,0);
            }
            return 0;
        }
        case EVT_MOBILE_BOND_FAILURE:
        {
            if (NULL != p_mob_connection_cb)
            {
                p_mob_connection_cb->ble_mob_acl_state_changed(BLE_MOB_BOND_FAIL, &me->address,me->conidx,msg->param0);
            }
            return 0;
        }
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bt_svc_lea_uc_server_sm_state_disconnecting(bt_svc_lea_uc_server_stm_t *me, Msg *msg)
{
    LOG_I("LE-MOBILE(%d/%d): DISCONNECTING ON EVT:%s", me->link_id, me->conidx, bt_svc_lea_uc_server_sm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        {
            // TODO: shall use the mobile ble connection index
            osTimerStart(me->ble_mobile_link_moniter_timer_id,WAIT_MOBILE_BLE_DISC_TIMEOUT);
            bes_ble_gap_start_disconnect(me->conidx);
            if (NULL != p_mob_connection_cb)
            {
                p_mob_connection_cb->ble_mob_acl_state_changed(BLE_MOB_DISCONNECTING, &me->address,me->conidx,0);
            }
        }
            return 0;
        case EVT_MOBILE_BLE_DISCONNECTED:
            me->disconn_reson = msg->param0;
             STATE_TRAN(me, &me->disconnected);
             return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* bt_svc_lea_uc_server_sm_state_disconnected(bt_svc_lea_uc_server_stm_t *me, Msg *msg)
{
    LOG_I("LE-MOBILE(%d/%d): DISCONNECTED ON EVT:%s", me->link_id, me->conidx, bt_svc_lea_uc_server_sm_event_to_string(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            LOG_I("LE-MOBILE: free this mobile sm");
            bt_svc_lea_uc_server_sm_init(me);
            return 0;
        case ENTRY_EVT:
            if (NULL != p_mob_connection_cb)
            {
                p_mob_connection_cb->ble_mob_acl_state_changed(BLE_MOB_DISCONNECTED,&me->address,me->conidx,me->disconn_reson);
            }
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

void bt_svc_lea_uc_server_sm_timer_init(bt_svc_lea_uc_server_stm_t *mobile_device)
{
    LOG_D("LE-MOBILE: %s",__func__);
    osTimerInit(mobile_device->ble_mobile_link_moniter_timer_def, bt_svc_lea_uc_server_stm_connect_mobile_timeout_handler);
    mobile_device->ble_mobile_link_moniter_timer_id = \
        osTimerCreate(&mobile_device->ble_mobile_link_moniter_timer_def.os_timer_def,osTimerOnce, mobile_device);

    osTimerInit(mobile_device->ble_streming_chec_timer_def, bt_svc_lea_uc_server_streaming_check_timer_handler);
    mobile_device->ble_streming_check_timer_id = \
    osTimerCreate(&mobile_device->ble_streming_chec_timer_def.os_timer_def,osTimerOnce, mobile_device);
}

void bt_svc_lea_uc_server_sm_startup(bt_svc_lea_uc_server_stm_t *ble_mobile_sm)
{
    LOG_I("LE-MOBILE(%d/%d): Startup", ble_mobile_sm->link_id, ble_mobile_sm->conidx);
    ble_mobile_sm->used = true;

    DUMP8_I(ble_mobile_sm->address.addr, BT_ADDR_OUTPUT_PRINT_NUM);

    HsmCtor((Hsm *)ble_mobile_sm, "ble_mobile_stm", (EvtHndlr)bt_svc_lea_uc_server_hsm_state_super);
    AddState(&ble_mobile_sm->connecting, "connecting", &((Hsm *)ble_mobile_sm)->top, (EvtHndlr)bt_svc_lea_uc_server_sm_state_connecting);
    AddState(&ble_mobile_sm->connected, "connected", &((Hsm *)ble_mobile_sm)->top, (EvtHndlr)bt_svc_lea_uc_server_sm_state_connected);
    AddState(&ble_mobile_sm->disconnecting, "disconnecting", &((Hsm *)ble_mobile_sm)->top, (EvtHndlr)bt_svc_lea_uc_server_sm_state_disconnecting);
    AddState(&ble_mobile_sm->disconnected, "disconnected", &((Hsm *)ble_mobile_sm)->top,(EvtHndlr)bt_svc_lea_uc_server_sm_state_disconnected);

    HsmOnStart((Hsm *)ble_mobile_sm);
}

bool bt_svc_lea_uc_server_link_disconnected(bt_svc_lea_uc_server_stm_t *ble_mobile_sm)
{
    if(((Hsm *)ble_mobile_sm)->curr == &ble_mobile_sm->disconnected)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool bt_svc_lea_uc_server_link_is_connected(bt_svc_lea_uc_server_stm_t *ble_mobile_sm)
{
    if(((Hsm *)ble_mobile_sm)->curr == &ble_mobile_sm->connected)
    {
        return true;
    }
    else
    {
        return false;
    }
}

int bt_svc_lea_uc_server_sm_on_event(uint32_t mobile_ptr,uint32_t event,uint32_t param0,uint32_t param1)
{
    Msg message;
    bt_svc_lea_uc_server_stm_t *p_mobile_sm = NULL;

    message.evt = event;
    message.param0 = param0;
    message.param1 = param1;
    message.param2 = 0;

    p_mobile_sm = (bt_svc_lea_uc_server_stm_t*)mobile_ptr;
    HsmOnEvent((Hsm *)p_mobile_sm, &message);

    return 0;
}

void bt_svc_lea_uc_server_link_send_message(bt_svc_lea_uc_server_stm_t *mobile_instance,BLE_MOBILE_CONN_EVENT event, uint32_t param0, uint32_t param1)
{
    app_bt_call_func_in_bt_thread((uint32_t)mobile_instance,(uint32_t)event,param0,param1,(uint32_t)bt_svc_lea_uc_server_sm_on_event);
}
