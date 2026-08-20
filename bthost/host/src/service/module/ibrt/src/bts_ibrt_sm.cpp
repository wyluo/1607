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
#include "cmsis_os.h"
#include "bluetooth_bt_api.h"
#include "app_bt.h"
#include "app_bt_func.h"
#include "audio_policy.h"
#include "hsm.h"
#include "app_tws_ibrt.h"
#include "bts_tws_ctrl_thread.h"
#include "app_utils.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_mobile_conn_sm.h"
#include "bts_ibrt_sm.h"
#include "bts_ibrt_conn.h"
#include "bt_service_thread.h"
#include "bts_bt_conn.h"
#include "bts_bt_if.h"
#include "bts_tws_api.h"
#include "bts_core_if.h"
#include "bts_core_conn.h"
#include "bthost_logger.h"
#include "bts_ibrt_callback_handler.h"
#define RESTART_IBRT_ON_08_INTERVAL   3000
#define DISCONNECT_IBRT_CHECK_RS_COMPLETE_TIMES 6

POSSIBLY_UNUSED static const char* convert_ibrt_event_to_str(Event event)
{
    switch(event)
    {
        case SIGNAL_START_IBRT:
            return "START_IBRT";
        case SIGNAL_START_MSS:
            return "START_MSS";
        case SIGNAL_START_SET_ENV:
            return "START_SET_ENV";
        case SIGNAL_MOBILE_ENTER_ACTIVE_MODE:
            return "ENTER_ACTIVE_MODE";
        case SIGNAL_STOP_IBRT:
            return "STOP_IBRT";
        case SIG_RETRY_START_IBRT:
            return "RETRY_START_IBRT";
        case EVT_MOBILE_MSS_COMPLETEED:
            return "MOBILE_MSS_COMPLETEED";
        case EVT_SET_ENV_COMPLETEED:
            return "SET_ENV_COMPLETEED";
        case EVT_START_IBRT_COMPLETED:
            return "START_IBRT_COMPLETED";
        case EVT_STOP_IBRT_COMPLETED:
            return "STOP_IBRT_COMPLETED";
        case EVT_ENTER_ACTIVE_MODE_COMPLETED:
            return "ENTER_ACTIVE_MODE_COMPLETED";
        case EVT_DATA_EXCHANGE_COMPLETED:
            return "PROFILE_EXCHANGE_COMPLETED";
        case EVT_IBRT_TWS_DISCONNECTED:
            return "TWS_DISCONNECTED";
        case EVT_IBRT_MOBILE_DISCONNECTED:
            return "MOBILE_DISCONNECTED";
        case START_EVT:
            return "START";
        case ENTRY_EVT:
            return "ENTRY";
        case EXIT_EVT:
            return "EXIT";
        default:
            RUNTIME_ASSERT(0,"UNKNOWN IBRT EVT = 0x%x",event);
            break;
    }
}

static void app_bt_audio_report_profile_exchange_event(uint32_t device_id)
{
    app_bt_audio_event_handler((uint8_t)device_id, APP_BT_AUDIO_EVENT_PROFILE_EXCHANGED, 0);
}

static void ibrt_report_profile_is_exchanged_event(ibrt_state_machine_t *me)
{
    uint8_t acl_device_id = btif_me_get_device_id_from_addr(&me->current_mobile_addr);
    app_bt_start_custom_function_in_bt_thread(acl_device_id, (uint32_t)NULL, (uint32_t)(uintptr_t)app_bt_audio_report_profile_exchange_event);
}

void bts_ibrt_set_exchange_profiles_status(ibrt_state_machine_t *p_ibrt_sm,bool status)
{
    if (p_ibrt_sm->ibrt_extra_mobile_info)
    {
        p_ibrt_sm->ibrt_extra_mobile_info->profile_exchanged = status;
    }
}

static inline void on_ibrt_link_state_changed(ibrt_state_machine_t *me, ibrt_conn_ibrt_state state, bt_ibrt_role_t role, uint8_t reason_code)
{
    if (me->used)
    {
        bts_ibrt_conn_ibrt_state_changed(&me->current_mobile_addr, state, role, reason_code);
    }
}

bool bts_ibrt_sm_is_idle_state(ibrt_state_machine_t* ibrt_sm)
{
    bool result = false;

    if (ibrt_sm->ibrt_sm.curr == &ibrt_sm->idle)
    {
        result =  true;
    }

    return result;
}

bool bts_ibrt_sm_is_w4_data_exchange(ibrt_state_machine_t* ibrt_sm)
{
    return (ibrt_sm->ibrt_sm.curr == &ibrt_sm->w4_profile_exchanged);
}

bool bts_ibrt_sm_is_w4_ibrt(ibrt_state_machine_t* ibrt_sm)
{
    return (ibrt_sm->ibrt_sm.curr == &ibrt_sm->w4_start_ibrt_complete);
}

void bts_ibrt_fast_free_ibrt_link_sm(ibrt_state_machine_t *p_ibrt_link_sm, uint8_t reason)
{
    if (p_ibrt_link_sm != NULL)
    {
        LOG_D("ibrt_core_log:fast free stop ibrt %d reason:0x%x", p_ibrt_link_sm->device_id, reason);
        on_ibrt_link_state_changed(p_ibrt_link_sm, IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN,reason);
        bts_ibrt_conn_ibrt_sm_quit(&p_ibrt_link_sm->current_mobile_addr);
    }
}

Msg const* ibrt_sm_state_top(ibrt_state_machine_t *me, Msg *msg)
{
    LOG_I("IBRT-STATE %d:TOP EVT=%s",me->device_id,convert_ibrt_event_to_str(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            STATE_START(me, &me->idle);
            return 0;
        case ENTRY_EVT:
            return 0;
        case EVT_IBRT_TWS_DISCONNECTED:  //if set env state receive tws disconnectd
            on_ibrt_link_state_changed(me, IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN, msg->param0);
            bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
            return 0;
        case EVT_IBRT_MOBILE_DISCONNECTED://if set env state receive tws disconnectd
            LOG_I("ibrt_core_log:stop ibrt reason:0x%x",msg->param0);
            on_ibrt_link_state_changed(me, IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN, msg->param0);
            bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
            return 0;
        case EVT_STOP_IBRT_COMPLETED:
            LOG_I("ibrt disconnected with reason = 0x%x",msg->param0);
            on_ibrt_link_state_changed(me, IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN, msg->param0);
            bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* ibrt_sm_state_idle(ibrt_state_machine_t *me, Msg *msg)
{
    LOG_I("IBRT-STATE %d:IDLE EVT=%s", me->device_id, convert_ibrt_event_to_str(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;

        case ENTRY_EVT:
            return 0;

        case SIGNAL_START_IBRT:
            /* for timing issue, ibrt 08 first, then acl 08 */
            if (!bts_bt_conn_dev_acl_link_connected(&me->current_mobile_addr))
            {
                bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
                return 0;
            }
            me->ibrt_extra_mobile_info = (ibrt_mobile_info_t*)msg->param0;
            me->reconnect_ibrt_try_times = 0;
            me->already_report_ibrt_connected = false;

            bts_ibrt_set_exchange_profiles_status(me, false);

            if (BTIF_BCR_SLAVE != bes_bt_get_link_bt_role(&me->current_mobile_addr))
            {
                STATE_TRAN(me, &me->w4_mss_changed);
            }
            else if (app_tws_ibrt_set_env_needed(&me->current_mobile_addr))
            {
                STATE_TRAN(me, &me->w4_set_env);
            }
            return 0;

        case SIGNAL_STOP_IBRT:
            {
                me->stop_ibrt_post_func = (ibrt_post_func)msg->param2;
                STATE_TRAN(me, &me->w4_stop_ibrt_complete);
            }
            return 0;

        case SIGNAL_START_MSS:
            STATE_TRAN(me, &me->w4_mss_changed);
            return 0;

        case SIGNAL_START_SET_ENV:
            STATE_TRAN(me, &me->w4_set_env);
            return 0;

        case EVT_DATA_EXCHANGE_COMPLETED:
            bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_START_IBRT, false);
            if (IBRT_UI_NO_ERROR == msg->param0)
            {
                if (!me->already_report_ibrt_connected)
                {
                    me->already_report_ibrt_connected = true;
                    ibrt_report_profile_is_exchanged_event(me);
                    app_ibrt_conn_send_mobile_msg(&me->current_mobile_addr, EVT_IBRT_LINK_CONNECTED, 0, 0);
                    on_ibrt_link_state_changed(me, IBRT_CONN_IBRT_CONNECTED, me->ibrt_extra_mobile_info->current_role, msg->param0);
                }
                bts_ibrt_set_exchange_profiles_status(me, true);
            }
            LOG_I("exchange profile result = %d,%d", msg->param0, me->already_report_ibrt_connected);
            return 0;

        case EVT_SET_ENV_COMPLETEED:
            //As the save received this message,nothing need to do...
            return 0;

        case EVT_START_IBRT_COMPLETED:
            on_ibrt_link_state_changed(me,IBRT_CONN_IBRT_ACL_CONNECTED,BT_IBRT_UNKNOWN,msg->param0);
            return 0;

        case EVT_STOP_IBRT_COMPLETED:
            LOG_I("stop ibrt reason is = 0x%x,0x%x,%d",me->ibrt_extra_mobile_info->mobile_conhandle,
                me->ibrt_extra_mobile_info->ibrt_conhandle,msg->param0);
            btif_me_set_link_policy(me->ibrt_extra_mobile_info->p_mobile_remote_dev, BTIF_BLP_SNIFF_MODE);
            bts_ibrt_set_exchange_profiles_status(me, false);
            on_ibrt_link_state_changed(me,IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN,msg->param0);
#ifndef ENHANCED_TWS_UI_ENABLED
            app_ibrt_conn_send_mobile_msg(&me->current_mobile_addr, EVT_IBRT_LINK_DISCONNECTED, msg->param0, 0);
#endif
            bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
            return 0;

        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* ibrt_sm_state_w4_exchange_profiles(ibrt_state_machine_t *me, Msg *msg)
{
    LOG_I("IBRT-STATE %d:W4-EXCHANGE-PROLFE EVT=%s",me->device_id,convert_ibrt_event_to_str(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            app_tws_ibrt_start_boost_freq();
            app_ibrt_conn_profile_data_exchange(me->ibrt_extra_mobile_info);
            return 0;
        case SIGNAL_STOP_IBRT:
            me->stop_ibrt_post_func = (ibrt_post_func)msg->param2;
            STATE_TRAN(me, &me->w4_stop_ibrt_complete);
            return 0;
        case EVT_STOP_IBRT_COMPLETED:
            bts_tws_ctrl_send_cmd(APP_TWS_CMD_START_IBRT_FAILED, (uint8_t *)&me->current_mobile_addr.address[0], BD_ADDR_LEN);
            return msg;
        case EVT_DATA_EXCHANGE_COMPLETED:
        {
            btif_me_set_link_policy(me->ibrt_extra_mobile_info->p_mobile_remote_dev, BTIF_BLP_SNIFF_MODE);
            bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_START_IBRT, false);
            if (msg->param0 == IBRT_UI_NO_ERROR)
            {
                bts_ibrt_set_exchange_profiles_status(me,true);
                me->already_report_ibrt_connected = true;
                ibrt_report_profile_is_exchanged_event(me);
                app_ibrt_conn_send_mobile_msg(&me->current_mobile_addr, EVT_IBRT_LINK_CONNECTED, 0, 0);
                on_ibrt_link_state_changed(me,IBRT_CONN_IBRT_CONNECTED, me->ibrt_extra_mobile_info->current_role, 0);
                STATE_TRAN(me, &me->idle);
            }
            else
            {
                LOG_I("exchanged profles fail reason = %d", msg->param0);
            }
            app_tws_ibrt_stop_boost_freq(1);
            return 0;
        }
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* ibrt_sm_state_w4_mss(ibrt_state_machine_t *me, Msg *msg)
{
    LOG_I("IBRT-STATE %d:W4-MSS EVT=%s",me->device_id,convert_ibrt_event_to_str(msg->evt));

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        {
            btif_me_set_link_policy(me->ibrt_extra_mobile_info->p_mobile_remote_dev, BTIF_BLP_MASTER_SLAVE_SWITCH);
            if(app_tws_ibrt_do_mss_with_mobile(&me->ibrt_extra_mobile_info->mobile_addr) != BT_STS_SUCCESS)
            {
                LOG_D("do_mss fail and mobile disconnect msg will comming soon.");
            }
        }
            return 0;
        case EVT_STOP_IBRT_COMPLETED:
            bts_tws_ctrl_send_cmd(APP_TWS_CMD_START_IBRT_FAILED, (uint8_t *)&me->current_mobile_addr.address[0], BD_ADDR_LEN);
            return msg;
        case EVT_MOBILE_MSS_COMPLETEED:
            if(msg->param0 == BTIF_BEC_NO_ERROR)
            {
                if (bes_bt_get_link_bt_role(&me->current_mobile_addr) == BTIF_BCR_SLAVE)
                {
                    if (app_tws_ibrt_set_env_needed(&me->current_mobile_addr))
                    {
                        STATE_TRAN(me, &me->w4_set_env);
                    }
                }
            }
            else
            {
                LOG_I("MSS fail reason = %d,try times = %d", msg->param0, me->try_mss_times);
                if( me->try_mss_times < me->try_mss_max_times)
                {
                    ++me->try_mss_times;
                    app_tws_ibrt_do_mss_with_mobile(&me->ibrt_extra_mobile_info->mobile_addr);
                }
                else
                {
                    //mobile link mss try fail,disconnect mobile link and reconnect it
                    me->try_mss_times = 0;
                    bts_bt_sink_conn_disconnect_connection(me->ibrt_extra_mobile_info->p_mobile_remote_dev);
                }
            }
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* ibrt_sm_state_w4_set_env(ibrt_state_machine_t *me, Msg *msg)
{
    LOG_I("IBRT-STATE %d:W4-SET-ENV EVT=%s",me->device_id, convert_ibrt_event_to_str(msg->evt));

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            btif_me_set_link_policy(me->ibrt_extra_mobile_info->p_mobile_remote_dev, BTIF_BLP_DISABLE_ALL);
            app_tws_ibrt_set_env(&me->current_mobile_addr);
            return 0;
        case EVT_IBRT_MOBILE_DISCONNECTED:
            bts_tws_ctrl_send_cmd(APP_TWS_CMD_START_IBRT_FAILED, (uint8_t *)&me->current_mobile_addr.address[0], BD_ADDR_LEN);
            // child state handle this event
            on_ibrt_link_state_changed(me, IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN, msg->param0);
            bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
            return 0;
        case EVT_STOP_IBRT_COMPLETED:
            bts_tws_ctrl_send_cmd(APP_TWS_CMD_START_IBRT_FAILED, (uint8_t *)&me->current_mobile_addr.address[0], BD_ADDR_LEN);
            return msg;
        case EVT_SET_ENV_COMPLETEED:
            if (msg->param0 == IBRT_UI_CMD_DISALLOWED && (me->reconnect_ibrt_try_times < me->reconnect_ibrt_max_times))
            {
                LOG_I("set env restart due to reason = 0x%x", msg->param0);
                me->reconnect_ibrt_try_times++;
                app_tws_ibrt_set_env(&me->current_mobile_addr);
                return 0;
            }
            if (msg->param0 != IBRT_UI_NO_ERROR)
            {
                me->reconnect_ibrt_try_times = 0;
                LOG_I("set env fail reason = 0x%x",msg->param0);
                on_ibrt_link_state_changed(me,IBRT_CONN_IBRT_DISCONNECTED,BT_IBRT_UNKNOWN,msg->param0);
                btif_me_set_link_policy(me->ibrt_extra_mobile_info->p_mobile_remote_dev, BTIF_BLP_SNIFF_MODE);
                bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
                return 0;
            }

            if(app_tws_ibrt_start_needed(&me->current_mobile_addr))
            {
                if (IBRT_ACTIVE_MODE == bts_bt_conn_get_dev_link_mode(&me->current_mobile_addr))
                {
                    STATE_TRAN(me, &me->w4_start_ibrt_complete);
                }
                else if(BT_STS_SUCCESS == bts_bt_conn_dev_link_exit_sniff_mode(&me->current_mobile_addr))
                {
                    STATE_TRAN(me, &me->w4_active_mode);
                }
            }
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* ibrt_sm_state_w4_start_ibrt(ibrt_state_machine_t *me, Msg *msg)
{
    LOG_I("IBRT-STATE %d:W4-IBRT READY=%s",me->device_id,convert_ibrt_event_to_str(msg->evt));
    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        {
            start_ibrt_info_t start_ibrt_info;
            start_ibrt_info.mobile_addr = me->current_mobile_addr;
            uint16_t p_mobile_conhandle = app_ibrt_conn_get_dev_acl_handle(&me->current_mobile_addr);
            btif_me_start_ibrt(bts_tws_if_get_tws_acl_handle(), p_mobile_conhandle);
        }
            return 0;
        case EVT_IBRT_MOBILE_DISCONNECTED:
            bts_tws_ctrl_send_cmd(APP_TWS_CMD_START_IBRT_FAILED, (uint8_t *)&me->current_mobile_addr.address[0], BD_ADDR_LEN);
            on_ibrt_link_state_changed(me, IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN, msg->param0);
            me->reconnect_ibrt_try_times = 0;
            bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
            return 0;
        case EVT_STOP_IBRT_COMPLETED:
            bts_tws_ctrl_send_cmd(APP_TWS_CMD_START_IBRT_FAILED, (uint8_t *)&me->current_mobile_addr.address[0], BD_ADDR_LEN);
            return msg;
        case EVT_START_IBRT_COMPLETED:
            if (IBRT_UI_NO_ERROR == msg->param0)
            {
                me->reconnect_ibrt_try_times = 0;
                osTimerStop(me->restart_ibrt_timer_id);
                STATE_TRAN(me, &me->w4_profile_exchanged);
#ifdef ENHANCED_TWS_UI_ENABLED
                on_ibrt_link_state_changed(me, IBRT_CONN_IBRT_ACL_CONNECTED, me->ibrt_extra_mobile_info->current_role, msg->param0);
#endif
            }
            else
            {
                LOG_I("start ibrt fail reason = %d,try = %d", msg->param0, me->reconnect_ibrt_try_times);
                if (me->reconnect_ibrt_try_times < me->reconnect_ibrt_max_times)
                {
                    if (IBRT_CONN_CONNECTION_TIMEOUT == msg->param0)
                    {
                        osTimerStart(me->restart_ibrt_timer_id, RESTART_IBRT_ON_08_INTERVAL);
                    }
                    else
                    {
                        me->reconnect_ibrt_try_times++;
                        STATE_TRAN(me, &me->w4_set_env);
                    }
                }
                else
                {
                    me->reconnect_ibrt_try_times = 0;
                    btif_me_set_link_policy(me->ibrt_extra_mobile_info->p_mobile_remote_dev, BTIF_BLP_SNIFF_MODE);
                    on_ibrt_link_state_changed(me, IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN, msg->param0);
                    bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
                }
            }
            return 0;
        case SIG_RETRY_START_IBRT:
            me->reconnect_ibrt_try_times++;
            STATE_TRAN(me, &me->w4_set_env);
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* ibrt_sm_state_w4_active_mode(ibrt_state_machine_t *me, Msg *msg)
{
    LOG_I("IBRT-STATE %d:W4-ACTIVE MOD EVT=%s",me->device_id,convert_ibrt_event_to_str(msg->evt));

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
            return 0;
        case EVT_ENTER_ACTIVE_MODE_COMPLETED:
            if (IBRT_UI_NO_ERROR == msg->param0)
            {
                STATE_TRAN(me, &me->w4_start_ibrt_complete);
            }
            else
            {
                LOG_I("exit sniff mode fail reason = %d",msg->param0);
                on_ibrt_link_state_changed(me,IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN, msg->param0);
                bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
            }
            return 0;
        case EXIT_EVT:
            return 0;
    }

    return msg;
}

Msg const* ibrt_sm_state_w4_stop_ibrt_complete(ibrt_state_machine_t *me, Msg *msg)
{
    LOG_I("IBRT-STATE %d:W4-STOP IBRT EVT=%s",me->device_id,convert_ibrt_event_to_str(msg->evt));

    switch (msg->evt)
    {
        case START_EVT:
            return 0;
        case ENTRY_EVT:
        {
            stop_ibrt_info_t stop_ibrt_buffer;
            me->restop_ibrt_try_times = 0;
            stop_ibrt_buffer.opcode = IBRT_STOP_IBRT;
            stop_ibrt_buffer.error_code = IBRT_UI_NO_ERROR;
            stop_ibrt_buffer.mobile_addr = me->ibrt_extra_mobile_info->mobile_addr;
            stop_ibrt_buffer.ibrt_role = bts_bt_sink_conn_get_ibrt_role(&me->ibrt_extra_mobile_info->mobile_addr);
            bts_tws_ctrl_send_cmd(APP_TWS_CMD_STOP_IBRT, (uint8_t *)&stop_ibrt_buffer, sizeof(stop_ibrt_buffer));
        }
            return 0;
        case EVT_STOP_IBRT_COMPLETED:
            LOG_I("stop_ibrt reason =%d",msg->param0);
            if ((msg->param0 == IBRT_UI_NOT_ACCEPT) && (me->restop_ibrt_try_times < DISCONNECT_IBRT_CHECK_RS_COMPLETE_TIMES))
            {
                me->restop_ibrt_try_times++;
                stop_ibrt_info_t stop_ibrt_buffer;
                stop_ibrt_buffer.opcode = IBRT_STOP_IBRT;
                stop_ibrt_buffer.error_code = IBRT_UI_NO_ERROR;
                stop_ibrt_buffer.mobile_addr = me->ibrt_extra_mobile_info->mobile_addr;
                stop_ibrt_buffer.ibrt_role = bts_bt_sink_conn_get_ibrt_role(&me->ibrt_extra_mobile_info->mobile_addr);
                bts_tws_ctrl_send_cmd(APP_TWS_CMD_STOP_IBRT, (uint8_t *)&stop_ibrt_buffer, sizeof(stop_ibrt_buffer));
            }
            else
            {
                me->restop_ibrt_try_times = 0;
                bts_ibrt_set_exchange_profiles_status(me,false);
#ifndef ENHANCED_TWS_UI_ENABLED
                app_ibrt_conn_send_mobile_msg(&me->current_mobile_addr, EVT_IBRT_LINK_DISCONNECTED, msg->param0, 0);
#endif
                on_ibrt_link_state_changed(me,IBRT_CONN_IBRT_DISCONNECTED, BT_IBRT_UNKNOWN, msg->param0);
                bts_ibrt_conn_ibrt_sm_quit(&me->current_mobile_addr);
            }
            return 0;
        case EXIT_EVT:
            if (me->stop_ibrt_post_func != NULL)
            {
                me->stop_ibrt_post_func();
            }
            return 0;
    }

    return msg;
}

static void ibrt_sm_ctor(ibrt_state_machine_t *me)
{
    HsmCtor((Hsm *)me, "ibrt_snoop_sm", (EvtHndlr)ibrt_sm_state_top);

    AddState(&me->idle, "idle",  &((Hsm *)me)->top, (EvtHndlr)ibrt_sm_state_idle);
    AddState(&me->w4_profile_exchanged, "profiles_exchanged",  &((Hsm *)me)->top, (EvtHndlr)ibrt_sm_state_w4_exchange_profiles);
    AddState(&me->w4_mss_changed, "w4_mss", &((Hsm *)me)->top, (EvtHndlr)ibrt_sm_state_w4_mss);
    AddState(&me->w4_set_env, "w4_set_env", &((Hsm *)me)->top, (EvtHndlr)ibrt_sm_state_w4_set_env);
    AddState(&me->w4_start_ibrt_complete, "w4_start_ibrt", &((Hsm *)me)->top, (EvtHndlr)ibrt_sm_state_w4_start_ibrt);
    AddState(&me->w4_active_mode, "w4_active_mode", &((Hsm *)me)->top, (EvtHndlr)ibrt_sm_state_w4_active_mode);
    AddState(&me->w4_stop_ibrt_complete, "w4_stop_ibrt", &((Hsm *)me)->top, (EvtHndlr)ibrt_sm_state_w4_stop_ibrt_complete);
}

void bts_ibrt_sm_start(ibrt_state_machine_t *p_ibrt_link_sm)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();

    LOG_I("IBRT-STATE %d addr:",p_ibrt_link_sm->device_id);
    DUMP8_I(p_ibrt_link_sm->current_mobile_addr.address, BD_ADDR_LEN);
    p_ibrt_link_sm->reconnect_ibrt_max_times = p_ibrt_ctrl->custom_config.reconnect_ibrt_max_times;
    p_ibrt_link_sm->reconnect_ibrt_try_times = 0;
    p_ibrt_link_sm->try_mss_max_times = 1;
    p_ibrt_link_sm->try_mss_times = 0;
    p_ibrt_link_sm->already_report_ibrt_connected = 0;

    osMutexWait(p_ibrt_conn_ctrl->ibrt_core_mutex, osWaitForever);
    ibrt_sm_ctor(p_ibrt_link_sm);
    HsmOnStart((Hsm *)p_ibrt_link_sm);
    osMutexRelease(p_ibrt_conn_ctrl->ibrt_core_mutex);
}

int bts_ibrt_send_ibrt_msg(uint32_t ibrt_sm_ptr, ibrt_sm_message_e evt, uint32_t param0, uint32_t param1)
{
    //switch thread
    app_ibrt_conn_msg_t msg;

    msg.event = evt;
    msg.param0 = ibrt_sm_ptr;
    msg.param1 = param0;
    msg.param2 = param1;

    if(bt_svc_base_thread_run_func(app_ibrt_conn_dispatch_event, (uint8_t *)&msg, sizeof(msg)) != true)
    {
        LOG_D("IBRT-STATE critical,drop msg:0x%x",evt);
    }

    return 0;
}

int bts_ibrt_sm_on_event(unsigned int event, unsigned int ibrt_link_ptr,
                             unsigned int param0, unsigned int param1)
{
    bts_ibrt_ctrl_t* p_ibrt_conn_ctrl = bts_ibrt_conn_get_ctrl();
    Msg message;
    ibrt_state_machine_t *current_ibrt_sm = NULL;

    message.evt = event;
    message.param0 = param0;
    message.param1 = param1;
    message.param2 = 0;

    current_ibrt_sm = (ibrt_state_machine_t*)ibrt_link_ptr;

    osMutexWait(p_ibrt_conn_ctrl->ibrt_core_mutex, osWaitForever);
    if (current_ibrt_sm && current_ibrt_sm->used)
    {
        HsmOnEvent((Hsm *)current_ibrt_sm,&message);
    }
    else
    {
        LOG_E("%s:Warning!!ibrt core sm is NULL!", __func__);
    }
    osMutexRelease(p_ibrt_conn_ctrl->ibrt_core_mutex);

    return 0;
}

