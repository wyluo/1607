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
/*        MOBILE HSM TRANSTION DIAGRAM
 *
 *               MOBILE_DISCONNECTED
 *                |             ^
 *                v             |
 *       MOBILE_CONNECTING     MOIBLIE_DISCONNECTING
 *                |             ^
 *                v             |
 *               MOBILE_CONNECTED
 *                   |    ^
 *                   v    |
 *               IBRT_CONNECTED
 *                |           ^
 *                v           |
 *       ROLE_SWTICH_PREPARE  |
 *                |           |
 *                v           |
 *             ROLE_SWITCH_EXECUTE
*/
#include <string.h>
#include <assert.h>
#include "bluetooth_bt_api.h"
#include "app_bt.h"
#include "app_utils.h"
#include "hsm.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_tws_ibrt_mobile_conn_sm.h"
#include "app_vendor_cmd_evt.h"
#include "app_ibrt_nvrecord.h"
#include "bth_ef.h"
#include "app_ibrt_customif_cmd.h"
#include "besux_cfg.h"
#include "bt_service_thread.h"
#include "bts_bt_conn.h"
#include "bts_bt_if.h"
#include "bts_bt_callback_handler.h"
#ifdef BT_SVC_MODULE_TWS_ENABLED
#include "bts_tws_api.h"
#include "bts_tws_callback_handler.h"
#endif
#include "bts_core_if.h"
#include "bts_core_conn.h"
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include "bts_ibrt_tws_switch.h"
#include "bts_ibrt_conn.h"
#endif
#include "bthost_logger.h"
#define ROLESWITCH_TIMEOUT      (16000)
#define ROLESWITCH_FAIL_RESTART_RS_MAX_TIMES (2)
/* add timer to deal with roleswitch timeout */

POSSIBLY_UNUSED static const char* convert_mobile_event_to_str(Event event)
{
    switch(event)
    {
        case SIG_CONNECT_MOBILE:
            return "CONNECT_EVT";
        case SIG_DISCONNECT_MOBILE:
            return "DISCONNCT_EVT";
        case SIG_CANCEL_MOBILE_CONNECT_REQUEST:
            return "CANCEL_CONNECT_REQ";
        case SIG_START_ROLE_SWITCH:
            return "ROLE_SWITCH";
        case SIG_PASSIVE_ROLE_SWITCH:
            return "PASSIVE_ROLE_SWITCH";
        case EVT_MOBILE_CONNECT_FAILED:
            return "MOBILE_CONNECT_FAILED";
        case EVT_MOBILE_CONNECT_TIMEOUT:
            return "CONNECT_TIMEOUT";
        case EVT_MOBILE_DISCONNECT_TIMEOUT:
            return "DISCONNECT_TIMEOUT";
        case EVT_MOBILE_CONNECTING_CANCELED:
            return "CONNECT_CANCLED";
        case EVT_TWS_ROLE_SIWTCH_FAILED:
            return "ROLE_SWITCH_FAILED";
        case EVT_TWS_ROLE_SWITCH_TIMEOUT:
            return "ROLE_SWITCH_TIMEOUT";
        case EVT_MOBILE_CONNECTED:
            return "MOBILE_CONNECTED";
        case EVT_MOBILE_SIMPLE_PAIRING_COMPLETED:
            return "EVT_MOBILE_SIMPLE_PAIRING_COMPLETED";
        case EVT_MOBILE_DISCONNECTED:
            return "MOBILE_DISCONNECTED";
        case EVT_MOBILE_ACL_AUTH_COMPLETE:
            return "AUTH_COMPLETE";
        case EVT_MOBILE_PROFILE_CHANGED:
            return "PROFILE_CHANFED";
        case EVT_IBRT_LINK_CONNECTED:
            return "IBRT_CONNECTED";
        case EVT_IBRT_LINK_DISCONNECTED:
            return "IBRT_DISCONNECTED";
        case EVT_ROLE_SWITCH_PREPARATION_COMPLETED:
            return "RW_PREPARE_COMPLETED";
        case EVT_ROLE_SWITCH_COMPLTED:
            return "ROLE_SWITCH_COMPLETE";
        case EVT_MOBILE_RAW_CONNECTED:
            return "EVT_MOBILE_RAW_CONNECTED";
        case START_EVT:
            return "START";
        case ENTRY_EVT:
            return "ENTRY";
        case EXIT_EVT:
            return "EXIT";
        default:
            RUNTIME_ASSERT(0,"unknow mobile evt = 0x%x",event);
            break;
     }
}

ibrt_conn_acl_state app_ibrt_get_mobile_connection_state(mobile_statemachine_t* p_mobile_sm)
{
    ibrt_conn_acl_state state = IBRT_CONN_ACL_DISCONNECTED;
    State *current_state  = ((Hsm *)p_mobile_sm)->curr;

    if(current_state == &p_mobile_sm->disconnected)
    {
        state = IBRT_CONN_ACL_DISCONNECTED;
    }
    else if(current_state == &p_mobile_sm->connecting)
    {
        state = IBRT_CONN_ACL_CONNECTING;
    }
    else if(current_state == &p_mobile_sm->disconnecting)
    {
        state = IBRT_CONN_ACL_DISCONNECTING;
    }
    else if((current_state == &p_mobile_sm->connected)
        || (current_state == &p_mobile_sm->ibrt_connected)
        || (current_state == &p_mobile_sm->prepare_roleswitch)
        || (current_state == &p_mobile_sm->execute_roleswitch))
    {
        state = IBRT_CONN_ACL_CONNECTED;
    }

    return state;
}
#ifdef BT_SVC_MODULE_TWS_ENABLED
void app_ibrt_mobile_conn_roleswitch_timeout_timer_cb(void const * ctx)
{
    mobile_statemachine_t* p_mobile_sm = (mobile_statemachine_t*)ctx;
    app_tws_ibrt_mobile_sm_send_msg((uint32_t)p_mobile_sm, EVT_TWS_ROLE_SWITCH_TIMEOUT, 0, 0);
}
#endif
void app_ibrt_mobile_conn_error_handle_timer_cb(void const *ctx)
{
    mobile_statemachine_t* ibrt_mobile_sm = (mobile_statemachine_t*)ctx;
    State *current_state = ((Hsm *)ctx)->curr;

    if(current_state == &ibrt_mobile_sm->connecting)
    {
        app_tws_ibrt_mobile_sm_send_msg((uint32_t)ibrt_mobile_sm,EVT_MOBILE_CONNECT_TIMEOUT, 0, 0);
    }
    else if(current_state == &ibrt_mobile_sm->disconnecting)
    {
        app_tws_ibrt_mobile_sm_send_msg((uint32_t)ibrt_mobile_sm,EVT_MOBILE_DISCONNECT_TIMEOUT, 0, 0);
    }
}

void app_tws_ibrt_fast_free_mobile_link_sm(mobile_statemachine_t *p_mobile_link,uint8_t reason)
{
    if (NULL != p_mobile_link) {
        app_ibrt_conn_free_mobile_sm(&p_mobile_link->current_addr);
        bts_bt_conn_acl_state_changed(&p_mobile_link->current_addr,IBRT_CONN_ACL_DISCONNECTED,reason);
    }
}

Msg const* mobile_hsm_state_top(mobile_statemachine_t *me, Msg *msg)
{
    switch (msg->evt)
    {
        case START_EVT:
            // Slave is no need to transtion to connecting.
            if(me->entry_connected)
            {
                //Allocate IBRT core link resource
                memcpy((char*)&me->mobile_dev_info,(char*)&me->current_addr,sizeof(bt_bdaddr_t));
                STATE_START(me, &me->connected);
            }
            else
            {
                STATE_START(me, &me->connecting);
            }
            return 0;
        case ENTRY_EVT:
            return 0;
        case EVT_MOBILE_PROFILE_CHANGED:
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* mobile_hsm_state_disconnected(mobile_statemachine_t *me, Msg *msg)
{
    //osStatus status;
    LOG_I("MOBILE-STATE %d:DISCONNECTED EVT=%s",me->device_id,convert_mobile_event_to_str(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            me->acl_up = false;
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* mobile_hsm_state_connecting(mobile_statemachine_t *me, Msg *msg)
{
    LOG_I("MOBILE-STATE %d:CONNECTING EVT=%s",me->device_id,convert_mobile_event_to_str(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            me->cancel_page_ongoing = false;
            return 0;
        case ENTRY_EVT:
        {
            ibrt_conn_config_t* ibrt_conn_config = app_ibrt_conn_get_config();
            me->disconnect_evt = IBRT_CONN_ACL_UNKNOWN;
            me->disc_reason = 0;

            if (bts_bt_conn_dev_acl_link_connected(&me->current_addr))
            {
                LOG_D("%s: ACL Connected, so do nothing and wait for Authentication.", __func__);
                return 0;
            }

            if(me->is_connect_initiated_locally && me->initiate_connect)
            {
                // Allocate IBRT CORE link resource resource
                app_tws_ibrt_mobile_info_init(&me->current_addr,&me->mobile_dev_info);

                LOG_D("%s: wait 03 timeout = %d", __func__, ibrt_conn_config->connect_no_03_timeout);
                osTimerStart(me->exp_handler_timer_id, ibrt_conn_config->connect_no_03_timeout);
                if (bt_adapter_connect_acl_with_page_timeout(&me->current_addr, me->page_to, me->time_to_next_page) != BT_STS_PENDING)
                {
                    LOG_I("Warnning! Create mobile connection failed");
                    osTimerStop(me->exp_handler_timer_id);
                    me->safe_entry_disconnect = true;
                    me->disconnect_evt = IBRT_CONN_ACL_CONNECTING_FAILURE;
                }
                bts_bt_conn_acl_state_changed(&me->current_addr, IBRT_CONN_ACL_CONNECTING, 0);
            }
            else
            {
                memcpy((char*)&me->mobile_dev_info,(char*)&me->current_addr,sizeof(bt_bdaddr_t));
                LOG_D("waiting for Encription/Authentication = %d,%d",me->is_connect_initiated_locally,me->initiate_connect);
                osTimerStart(me->exp_handler_timer_id,ibrt_conn_config->connect_no_03_timeout);
            }

            return 0;
        }
        case EVT_MOBILE_RAW_CONNECTED:
            if(me->mobile_dev_info.mobile_conhandle != BT_INVALID_CONN_HANDLE)
            {
                me->acl_up = true;
                bts_bt_conn_acl_state_changed(&me->current_addr,IBRT_CONN_ACL_RAW_CONNECTED,0);
            }
            return 0;
        case EVT_MOBILE_SIMPLE_PAIRING_COMPLETED:
            if(me->mobile_dev_info.mobile_conhandle != BT_INVALID_CONN_HANDLE)
            {
                bts_bt_conn_acl_state_changed(&me->current_addr,IBRT_CONN_ACL_SIMPLE_PIARING_COMPLETE,msg->param0);
                if(msg->param0 == BTIF_BEC_AUTHENTICATE_FAILURE || msg->param0 == BTIF_BEC_LMP_RESPONSE_TIMEOUT)
                {
                    app_ibrt_conn_mobile_ssp_failed_handler(&me->current_addr);
                }
            }
            return 0;
        /* only for special devices, that do not have encryption and authentication so after connect it will also stay at connecting stage */
        case SIG_DISCONNECT_MOBILE:
            if (me->acl_up)
            {
                ibrt_conn_config_t* ibrt_conn_config = app_ibrt_conn_get_config();

#ifdef ENHANCED_TWS_UI_ENABLED
                bts_bt_sink_conn_disconnect_connection(me->mobile_dev_info.p_mobile_remote_dev);
                osTimerStart(me->exp_handler_timer_id, ibrt_conn_config->disconnect_no_05_timeout);
                me->dis_mobile_post_func = (ibrt_post_func)msg->param1;
                STATE_TRAN(me, &me->disconnecting);
#else
                bt_status_t status = \
                    bts_bt_sink_conn_disconnect_connection(me->mobile_dev_info.p_mobile_remote_dev);
                if(status == BT_STS_PENDING)
                {
                    osTimerStart(me->exp_handler_timer_id, ibrt_conn_config->disconnect_no_05_timeout);
                    me->dis_mobile_post_func = (ibrt_post_func)msg->param1;
                    STATE_TRAN(me, &me->disconnecting);
                }
                else
                {
                    LOG_D("mobile already disconnect");
                    STATE_TRAN(me, &me->disconnected);
                    me->disconnect_evt = IBRT_CONN_ACL_DISCONNECTED;
                    me->disc_reason = 0;
                }
#endif
            }
            return 0;
        /* positive connect*/
        case EVT_MOBILE_CONNECTED:
            /*
             * only device which connected mobile notify mobile ACL status changed
            */
            app_tws_ibrt_stop_pending_page_activity((bt_bdaddr_t*)&me->current_addr);
            if(me->mobile_dev_info.mobile_conhandle != BT_INVALID_CONN_HANDLE)
            {
                bts_bt_conn_acl_state_changed(&me->current_addr,IBRT_CONN_ACL_CONNECTED,0);
            }
            STATE_TRAN(me, &me->connected);
            return 0 ;
        case SIG_CANCEL_MOBILE_CONNECT_REQUEST:
        {
            /* Stop connection check timer here, becasue of controller not respond cancel connect command */
            if (me->mobile_dev_info.mobile_conhandle != BT_INVALID_CONN_HANDLE)
            {
#ifndef ENHANCED_TWS_UI_ENABLED
                app_tws_ibrt_disconnect_mobile(&me->current_addr);
#endif
            }
            else
            {
                BTIF_BT_ACTIVITY_STOP_E stop_cancel_result = app_tws_ibrt_stop_pending_page_activity((bt_bdaddr_t*)&me->current_addr);
                if (stop_cancel_result == BTIF_STOP_IN_PENDING_SUCESS || stop_cancel_result == BTIF_STOP_IN_ONGOING_SUCESS)
                {
                    STATE_TRAN(me, &me->disconnected);
                    bts_bt_conn_acl_state_changed(&me->current_addr,IBRT_CONN_ACL_CONNECTING_FAILURE, BTIF_BEC_UNKNOWN_CONN_IDENTIFIER);
                }
                else
                {
                    btif_hci_cancel_create_connection((bt_bdaddr_t*)&me->current_addr);
                }
            }
        }
            return 0;
        case EVT_MOBILE_CONNECTING_CANCELED:
            //According to the SPEC,this cmd_complete just report status:00/0c/02.
            //stack not report status:00
            if (msg->param0 == BTIF_BEC_COMMAND_DISALLOWED)
            {
                LOG_I("stop cancel fail,because btc is connected,04 03 0b is reported");
                bts_bt_if_dev_disconnect_acl_link(&me->current_addr);
                osTimerStop(me->exp_handler_timer_id);
            }
            else if (msg->param0 == BTIF_BEC_UNKNOWN_CONN_IDENTIFIER)
            {
                LOG_I("no connection exist, but cancel ,please check why???");
            }
            else
            {
                osTimerStop(me->exp_handler_timer_id);
                STATE_TRAN(me, &me->disconnected);
                me->disconnect_evt = IBRT_CONN_ACL_CONNECTING_FAILURE;
                me->disc_reason = msg->param0;
                bts_bt_conn_acl_state_changed(&me->current_addr,IBRT_CONN_ACL_CONNECTING_FAILURE,msg->param1);
            }
            return 0;
        case EVT_MOBILE_CONNECT_FAILED:
            if (BT_INVALID_CONN_HANDLE == me->mobile_dev_info.mobile_conhandle)
            {
                STATE_TRAN(me, &me->disconnected);
                me->disconnect_evt = IBRT_CONN_ACL_CONNECTING_FAILURE;
                me->disc_reason = msg->param0;
            }
            return 0;
        case EVT_MOBILE_CONNECT_TIMEOUT:
        {
            if (bts_bt_conn_dev_acl_link_connected(&me->current_addr))
            {
#if defined(BT_SVC_MODULE_TWS_ENABLED)
                if(!bts_tws_if_is_tws_link_connected() && (!me->is_connect_initiated_locally))
#else
                if (!me->is_connect_initiated_locally)
#endif
                {
                    // may be this is a special device,such as instrument,nothing to do
                }
                else
                {
                    me->disc_for_entription_fail = true;
                    app_ibrt_conn_controller_error_handler(IBRT_MOBILE_ENCRYP_ERROR, false,&me->current_addr);
                }
            }
            else
            {
                if (me->cancel_page_ongoing)
                {
                    app_ibrt_conn_controller_error_handler(IBRT_CONTROLLER_MOBILE_NO_03, true, &me->current_addr);
                }
                else
                {
                    me->cancel_page_ongoing = true;
                    btif_hci_cancel_create_connection((bt_bdaddr_t *)&me->current_addr);
                    osTimerStart(me->exp_handler_timer_id, 2000);
                }
            }
        }
            return 0;
        case EVT_MOBILE_ACL_AUTH_COMPLETE:
        {
            // move from app_tws_ibrt_global_callback. 1/27/2021
            /* Authentication fail with mobile phone,check whether peer device is a
             * local unpaired device if it is,means peer device reject/cancel pairing,
             * clear local mobile address and no active reconnect
            */
            btif_device_record_t record;

            if((msg->param0 == BTIF_BEC_AUTHENTICATE_FAILURE) || (msg->param0 == BTIF_BEC_MISSING_KEY))
            {
                if (bth_ef_nv_find_record((const bt_bdaddr_t *)&me->current_addr, &record) == BT_STS_SUCCESS)
                {
                    LOG_D("only delete link key");
                }
                else
                {
                    LOG_D("unpaired device auth fail,clear mobile address,%d",me->mobile_dev_info.mobile_pair_canceled);
                    me->disc_for_key_missing = true;
                }
            }
            bts_bt_conn_acl_state_changed(&me->current_addr,IBRT_CONN_ACL_AUTH_COMPLETE,msg->param0);
        }
            return 0;
        case EVT_MOBILE_DISCONNECTED:
            app_tws_ibrt_stop_pending_page_activity((bt_bdaddr_t*)&me->current_addr);
            STATE_TRAN(me, &me->disconnected);
            me->disconnect_evt = IBRT_CONN_ACL_DISCONNECTED;
            if(me->disc_for_entription_fail)
            {
                me->disc_for_entription_fail = false;
                me->disc_reason = IBRT_UI_CONN_TERM_LOW_RESOURCES;
            }
            else if(me->disc_for_key_missing)
            {
                me->disc_for_key_missing = false;
                me->disc_reason = IBRT_CONN_LINK_KEY_MISSING;
            }
            else
            {
                me->disc_reason = msg->param0;
            }
            LOG_D("mobile disconnected with reason = 0x%x,0x%x",msg->param0,me->disc_reason);
            return 0;
        case EVT_IBRT_LINK_CONNECTED:
            // Both side connects to mobile, if peer connect success, peer will start ibrt.
            // So evt EVT_IBRT_LINK_CONNECTED may recived in conecting status.
            LOG_D("The other bud start ibrt success, switch to IBRT-CONNECTED");
            STATE_TRAN(me,&me->ibrt_connected);
            return 0;
        case EXIT_EVT:
            me->cancel_page_ongoing = false;
            osTimerStop(me->exp_handler_timer_id);
            return 0;
    }

    return msg;
}

Msg const* mobile_hsm_state_connected(mobile_statemachine_t *me, Msg *msg)
{
    LOG_I("MOBILE-STATE %d:CONNECTED EVT=%s",me->device_id,convert_mobile_event_to_str(msg->evt));

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            me->disconnect_evt = IBRT_CONN_ACL_UNKNOWN;
            me->disc_reason = 0;
            if(!me->is_connect_initiated_locally && !me->entry_connected)
            {
                bts_bt_conn_notify_dev_connect_ind(&me->current_addr);
            }
            return 0;
        case SIG_DISCONNECT_MOBILE:
        {
            ibrt_conn_config_t* ibrt_conn_config = app_ibrt_conn_get_config();

            bt_status_t status = \
                bts_bt_sink_conn_disconnect_connection(me->mobile_dev_info.p_mobile_remote_dev);
            if(status == BT_STS_PENDING)
            {
                osTimerStart(me->exp_handler_timer_id, ibrt_conn_config->disconnect_no_05_timeout);
                me->dis_mobile_post_func = (ibrt_post_func)msg->param1;
                STATE_TRAN(me, &me->disconnecting);
            }
            else
            {
                LOG_D("mobile already disconnect");
                STATE_TRAN(me, &me->disconnected);
                me->disconnect_evt = IBRT_CONN_ACL_DISCONNECTED;
                me->disc_reason = 0;
            }
            return 0;
        }
        case EVT_MOBILE_DISCONNECTED:
            STATE_TRAN(me, &me->disconnected);
            LOG_D("mobile disconnected reason = 0x%x",msg->param0);
            me->disconnect_evt = IBRT_CONN_ACL_DISCONNECTED;
            me->disc_reason = msg->param0;
            return 0;
        case EVT_MOBILE_ACL_AUTH_COMPLETE: //Encrption success.
            if(msg->param0 == BTIF_BEC_AUTHENTICATE_FAILURE)
            {
            }
            else
            {
                me->is_acl_auth_success = true;
            }
            bts_bt_conn_acl_state_changed(&me->current_addr,IBRT_CONN_ACL_AUTH_COMPLETE,msg->param0);
            return 0;
        case EVT_IBRT_LINK_CONNECTED:
            STATE_TRAN(me,&me->ibrt_connected);
            return 0;
        case EXIT_EVT:
            if(me->dis_mobile_post_func != NULL)
            {
                me->dis_mobile_post_func();
            }
            return 0;
    }

    return msg;
}

Msg const* mobile_hsm_state_disconnecting(mobile_statemachine_t *me, Msg *msg)
{
    LOG_I("MOBILE-STATE %d:DISCONNECTING EVT=%s",me->device_id,convert_mobile_event_to_str(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            return 0;
        case EVT_MOBILE_DISCONNECTED:
            LOG_D("mobile disconnect error =0x%x",msg->param0);
            STATE_TRAN(me, &me->disconnected);
            me->disconnect_evt = IBRT_CONN_ACL_DISCONNECTED;
            //local initiate disconnect,report 0x16 reason to up layer
            me->disc_reason = BTIF_BEC_LOCAL_TERMINATED;//msg->param0;
            return 0;
        case EVT_MOBILE_DISCONNECT_TIMEOUT:
            if(bts_bt_conn_dev_acl_link_connected(&me->current_addr))
            {
                app_ibrt_conn_controller_error_handler(IBRT_CONTROLLER_MOBILE_NO_05, true,&me->current_addr);
            }
            else
            {
                LOG_D("disconnected msg was not received for unknown reason");
                STATE_TRAN(me, &me->disconnected);
                me->disconnect_evt = IBRT_CONN_ACL_DISCONNECTED;
                me->disc_reason = 0;
            }
            return 0;
        case EXIT_EVT:
            osTimerStop(me->exp_handler_timer_id);
            return 0;
    }

    return msg;
}

#ifdef BT_SVC_MODULE_IBRT_ENABLED
Msg const* mobile_hsm_ibrt_connected_state(mobile_statemachine_t *me, Msg *msg)
{
    LOG_I("MOBILE-STATE %d:IBRT CONNECTED EVT=%s",me->device_id,convert_mobile_event_to_str(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            me->disconnect_evt = IBRT_CONN_ACL_UNKNOWN;
            me->disc_reason = 0;
            return 0;
        case EVT_TWS_ROLE_SIWTCH_FAILED:
        case EVT_TWS_ROLE_SWITCH_TIMEOUT:
            if (me->role_switch_fail_retry_rs_times == ROLESWITCH_FAIL_RESTART_RS_MAX_TIMES)
            {
                LOG_I("role_switch match max_rs_times");
                return 0;
            }
            else
            {
                LOG_I("core_layer restart role_switch_times:%d",me->role_switch_fail_retry_rs_times);
                me->role_switch_fail_retry_rs_times++;
            }
        //fall through
        case SIG_START_ROLE_SWITCH:
        {
            if(bts_ibrt_conn_is_profile_exchanged(&me->current_addr))
            {
                app_tws_ibrt_start_boost_freq();
                bool upper_custom_prepare = me->role_switch_prepare_needed(&me->roleSwitchPreparingTimeoutInMs);
                if (upper_custom_prepare)
                {
                    me->upper_custom_switch_prepare = true;
                    LOG_I("mobile_hsm_ibrt_connected_state: upper_custom_switch_prepare");
                }
                if (bts_ibrt_conn_is_enable_rs_delay() || upper_custom_prepare)
                {
                    STATE_TRAN(me, &me->prepare_roleswitch);
                }
                else
                {
                    STATE_TRAN(me, &me->execute_roleswitch);
                }
            }
            return 0;
        }
        case SIG_PASSIVE_ROLE_SWITCH:
            me->wait_role_switch_complete = true;
            app_tws_ibrt_start_boost_freq();
            return 0;
        case EVT_IBRT_LINK_DISCONNECTED:
            me->wait_role_switch_complete = false;
            if (bts_bt_sink_conn_get_ibrt_role(&me->current_addr) == BT_IBRT_SLAVE)
            {
                me->disconnect_evt = IBRT_CONN_ACL_DISCONNECTED;
                me->disc_reason = msg->param0;
                STATE_TRAN(me, &me->disconnected);
            }
            else // IMPOSSIBLE to be BT_IBRT_UNKNOWN
            {
                STATE_TRAN(me, &me->connected);
            }
            return 0;
        case EVT_ROLE_SWITCH_COMPLTED: // peer side start role switch
            me->wait_role_switch_complete = false;
            bts_tws_conn_role_changed(&me->current_addr,IBRT_CONN_ROLE_SWAP_COMPLETE,me->mobile_dev_info.current_role);
            app_tws_ibrt_stop_boost_freq(0);
            app_tws_ibrt_write_link_policy_in_tws_switch(&me->current_addr, TRUE);
            return 0;
        case EVT_MOBILE_DISCONNECTED:
            // BTC BUG: Sometimes BTC report ACL_DSIC event first, and then report IBRT_STOP.
            me->wait_role_switch_complete = false;
            me->disconnect_evt = IBRT_CONN_ACL_DISCONNECTED;
            me->disc_reason = msg->param0;
            STATE_TRAN(me, &me->disconnected);
            return 0;
        case EXIT_EVT:
            app_tws_ibrt_write_link_policy_in_tws_switch(&me->current_addr, TRUE);
            return 0;
    }

    return msg;
}

Msg const* mobile_hsm_prepare_role_switch_state(mobile_statemachine_t *me, Msg *msg)
{
    LOG_I("MOBILE-STATE %d:PREPARE RW,EVENT=%s",me->device_id,convert_mobile_event_to_str(msg->evt));

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            if (me->upper_custom_switch_prepare)
            {
                me->upper_custom_switch_prepare = false;
                me->role_switch_prepare(me->roleSwitchPreparingTimeoutInMs);
            }
            return 0;
        case EVT_ROLE_SWITCH_PREPARATION_COMPLETED:
            if (bts_tws_if_is_tws_link_connected())
            {
                STATE_TRAN(me, &me->execute_roleswitch);
            }
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* mobile_hsm_execute_role_switch_state(mobile_statemachine_t *me, Msg *msg)
{
    LOG_I("MOBILE-STATE %d:EXECUTE RW,EVENT=%s",me->device_id,convert_mobile_event_to_str(msg->evt));

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            if (bts_bt_sink_conn_get_ibrt_role(&me->current_addr) == BT_IBRT_UNKNOWN)
            {
                LOG_I("do nothing and wait disconnection event");
                return 0;
            }

            app_tws_ibrt_write_link_policy_in_tws_switch(&me->current_addr, FALSE);
            //RUNTIME_ASSERT(me->roleswitch_timeout_timer_id,"rs timer is not ready!");
            if (!app_tws_ibrt_start_role_switch(&me->current_addr))
            {
                if(me->roleswitch_timeout_timer_id != NULL)
                {
                    LOG_I("start RS timer %p",me->roleswitch_timeout_timer_id);
                    me->wait_role_switch_complete = true;
                    osTimerStart (me->roleswitch_timeout_timer_id, ROLESWITCH_TIMEOUT);
                }
                bts_tws_conn_role_changed(&me->current_addr,IBRT_CONN_ROLE_SWAP_INITIATED,me->mobile_dev_info.current_role);
            }
            else
            {
                me->wait_role_switch_complete = false;
                bts_tws_conn_role_changed(&me->current_addr,IBRT_CONN_ROLE_SWAP_FAILED,me->mobile_dev_info.current_role);
                STATE_TRAN(me, &me->ibrt_connected);
            }
            return 0;
        case EVT_IBRT_LINK_CONNECTED: //receive exchange profile done again.do nothing
            return 0;
        case EVT_ROLE_SWITCH_COMPLTED:
            me->wait_role_switch_complete = false;
            bts_tws_conn_role_changed(&me->current_addr,IBRT_CONN_ROLE_SWAP_COMPLETE,me->mobile_dev_info.current_role);
            app_tws_ibrt_stop_boost_freq(0);
            STATE_TRAN(me, &me->ibrt_connected);
            return 0;
        case EVT_TWS_ROLE_SWITCH_TIMEOUT:
        case EVT_TWS_ROLE_SIWTCH_FAILED:
            me->wait_role_switch_complete = false;
            bts_tws_conn_role_changed(&me->current_addr,IBRT_CONN_ROLE_SWAP_FAILED,me->mobile_dev_info.current_role);
            app_tws_ibrt_stop_boost_freq(0);
            STATE_TRAN(me, &me->ibrt_connected);
            return 0;
        case EXIT_EVT:
            /* role switch done stop timer, first check the time id is not NULL */
            if (me->roleswitch_timeout_timer_id != NULL)
            {
                LOG_D("stop RS timer (RS complete) %p",me->roleswitch_timeout_timer_id);
                osTimerStop(me->roleswitch_timeout_timer_id);
            }
            me->mobile_dev_info.role_switch_cmd_set = false;
            me->wait_role_switch_complete = false;
            app_tws_ibrt_write_link_policy_in_tws_switch(&me->current_addr, TRUE);
            return 0;
    }

    return msg;
}
#endif

static void mobile_sm_ctor(mobile_statemachine_t *me)
{
    LOG_I("mobile ctor = %p",me);
    HsmCtor((Hsm *)me, "ibrt_mobile_sm", (EvtHndlr)mobile_hsm_state_top);

    AddState(&me->disconnected, "disconnected", &((Hsm *)me)->top,(EvtHndlr)mobile_hsm_state_disconnected);
    AddState(&me->connecting, "connecting", &((Hsm *)me)->top, (EvtHndlr)mobile_hsm_state_connecting);
    AddState(&me->disconnecting, "disconnecting", &((Hsm *)me)->top, (EvtHndlr)mobile_hsm_state_disconnecting);
    AddState(&me->connected, "connected", &((Hsm *)me)->top, (EvtHndlr)mobile_hsm_state_connected);
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    /* The child state of mobile connected state */
    AddState(&me->ibrt_connected, "ibrt_connected", &me->connected,(EvtHndlr)mobile_hsm_ibrt_connected_state);
    /* The child state of ibrt connected state */
    AddState(&me->prepare_roleswitch, "preparing role switch", &me->ibrt_connected,(EvtHndlr)mobile_hsm_prepare_role_switch_state);
    AddState(&me->execute_roleswitch, "executing role switch", &me->ibrt_connected,(EvtHndlr)mobile_hsm_execute_role_switch_state);
#endif
}

static void app_tws_ibrt_deinit_mobile_sm(mobile_statemachine_t* p_mobile_sm)
{
    if((((Hsm *)p_mobile_sm)->curr == &p_mobile_sm->disconnected)
        || p_mobile_sm->safe_entry_disconnect)
    {
        if (p_mobile_sm->already_startup && (p_mobile_sm->disconnect_evt != IBRT_CONN_ACL_UNKNOWN))
        {
            bts_bt_conn_acl_state_changed(
                &p_mobile_sm->current_addr,p_mobile_sm->disconnect_evt,p_mobile_sm->disc_reason);
        }
        app_ibrt_conn_free_mobile_sm(&p_mobile_sm->current_addr);
    }
}

void app_tws_ibrt_mobile_start(mobile_statemachine_t* p_mobile_sm)
{
    p_mobile_sm->already_startup = true;
    p_mobile_sm->safe_entry_disconnect = false;
    p_mobile_sm->dis_mobile_post_func = NULL;
    p_mobile_sm->is_acl_auth_success = false;
    p_mobile_sm->disconnect_reason = ACL_CONNECTED_USR_TERMINATE;
    p_mobile_sm->disconnect_evt = IBRT_CONN_ACL_UNKNOWN;
    p_mobile_sm->role_switch_fail_retry_rs_times = 0;
    p_mobile_sm->disc_reason = 0;
    p_mobile_sm->acl_up = false;
    p_mobile_sm->disc_for_entription_fail = false;
    p_mobile_sm->wait_role_switch_complete = false;

    LOG_I("MOBILE-STATE %d constructor addr: %02x:%02x:*:*:*:%02x",
        p_mobile_sm->device_id, p_mobile_sm->current_addr.address[0],
        p_mobile_sm->current_addr.address[1], p_mobile_sm->current_addr.address[5]);
    mobile_sm_ctor(p_mobile_sm);
    HsmOnStart((Hsm *)p_mobile_sm);
    app_tws_ibrt_deinit_mobile_sm(p_mobile_sm);
    app_tws_ibrt_start_boost_freq();
}

/*****************************************************************************
 Prototype    : app_tws_ibrt_mobile_sm_send_msg
 Description  : send message to mobile state machine
 Input        : evt: Event
                param0:mobile state machine pointer
                param1:
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/6/25
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
int app_tws_ibrt_mobile_sm_send_msg(uint32_t mobile_sm_ptr,ibrt_mobile_message_e evt,uint32_t param0,uint32_t param1)
{
    //switch thread
    app_ibrt_conn_msg_t msg;

    msg.event = evt;
    msg.param0 = mobile_sm_ptr;
    msg.param1 = param0;
    msg.param2 = param1;

    if(bt_svc_base_thread_run_func(app_ibrt_conn_dispatch_event, (uint8_t *)&msg, sizeof(msg)) != true)
    {
        POSSIBLY_UNUSED mobile_statemachine_t *p_mobile_sm = (mobile_statemachine_t*)mobile_sm_ptr;
        LOG_D("MOBILE-STATE %d critical,drop msg:0x%x",p_mobile_sm->device_id,evt);
    }

    return 0;
}

int app_tws_ibrt_mobile_sm_on_event(uint32_t event, uint32_t mobile_ptr,uint32_t param0,uint32_t param1)
{
    Msg message;
    mobile_statemachine_t *current_mobile_sm = NULL;

    message.evt = event;
    message.param0 = param0;
    message.param1 = param1;
    message.param2 = 0;

    current_mobile_sm = (mobile_statemachine_t*)mobile_ptr;
    current_mobile_sm->safe_entry_disconnect = false;
    HsmOnEvent((Hsm *)current_mobile_sm, &message);
    app_tws_ibrt_deinit_mobile_sm(current_mobile_sm);

    return 0;
}

