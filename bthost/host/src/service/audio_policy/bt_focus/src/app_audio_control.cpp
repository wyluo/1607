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
#if BLE_AUDIO_ENABLED
#include "bluetooth_bt_api.h"
#include "bluetooth_ble_api.h"
#include "ble_audio_earphone_info.h"
#include "ble_audio_core_api.h"
#include "ble_audio_mobile_info.h"
#endif
#ifdef IBRT
#include "app_ibrt_keyboard.h"
#endif
#include "bluetooth_bt_api.h"
#include "app_bt_func.h"
#include "app_audio_active_device_manager.h"
#include "app_audio_control.h"
#include "btapp.h"
#include "hal_trace.h"
#include "bthost_logger.h"
/*********************external function declaration*************************/

/************************private macro defination***************************/
#define INVALID_CONIDX          (0xFF)
/************************private type defination****************************/

/**********************private function declaration*************************/

/************************private variable defination************************/

/****************************function defination****************************/
typedef enum
{
    BT_CALL_STATE_IDLE                         = 0,
    BT_CALL_STATE_INCOMING                     = 1,
    BT_CALL_STATE_OUTGING                      = 2,
    BT_CALL_STATE_ALERTING                     = 3,
    BT_CALL_STATE_HELD                         = 4,
    BT_CALL_STATE_ACTIVE                       = 5,
    BT_CALL_STATE_THREE_WAY_INCOMING           = 6,
    BT_CALL_STATE_THREE_WAY_HOLD_CALLING       = 7,
} BT_CALL_STATE_T;

CALL_STATE_INFO_T  act_call_info;
PLAYBACK_INFO_T act_music_playback_info;

#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
static void app_audio_avrcp_control(uint8_t device_id,uint8_t action)
{
    DEBUG_INFO(1, "%s", __func__);

    if (device_id != BT_DEVICE_INVALID_ID)
    {
        app_ibrt_if_start_user_action_v2(device_id, action, 0, 0);
    }
}
#endif

static void _audio_ctrol_media_play(void)
{
    PLAYBACK_INFO_T* playback_info = app_bt_get_music_playback_info();

    DEBUG_INFO(3, "%s,type = %d,id = %d", __func__,playback_info->device_type,playback_info->device_id);
    if (AUDIO_TYPE_LE_AUDIO == playback_info->device_type)
    {
#if BLE_AUDIO_ENABLED
        bes_ble_aob_media_play(playback_info->device_id);
#endif
    }
    else if (AUDIO_TYPE_BT == playback_info->device_type)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        app_audio_avrcp_control(playback_info->device_id,IBRT_ACTION_PLAY);
#endif
    }
}

static void _audio_ctrol_media_pause(void)
{
    PLAYBACK_INFO_T* playback_info = app_bt_get_music_playback_info();

    DEBUG_INFO(3, "%s,type = %d,id = %d", __func__,playback_info->device_type,playback_info->device_id);
    if (AUDIO_TYPE_LE_AUDIO == playback_info->device_type)
    {
#if BLE_AUDIO_ENABLED
        bes_ble_aob_media_pause(playback_info->device_id);
#endif
    }
    else if (AUDIO_TYPE_BT == playback_info->device_type)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        app_audio_avrcp_control(playback_info->device_id,IBRT_ACTION_PAUSE);
#endif
    }
}

static void _audio_ctrol_volume_dowm(void)
{
    DEBUG_INFO(0, "%s", __func__);
    BT_AUDIO_DEVICE_T* active_device = app_audio_adm_get_active_device();
    if (active_device == NULL)
    {
        return;
    }
    DEBUG_INFO(2,"app_volume_down_device type = %d, id = %d",active_device->device_type,active_device->device_id);
    if (AUDIO_TYPE_LE_AUDIO == active_device->device_type)
    {
#if BLE_AUDIO_ENABLED
        bes_ble_aob_vol_down();
#endif
    }
    else if (AUDIO_TYPE_BT == active_device->device_type)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        app_ibrt_if_start_user_action_v2(active_device->device_id, IBRT_ACTION_LOCAL_VOLDN,0 ,0);
#endif
    }
}

static void _audio_ctrol_volume_up(void)
{
    DEBUG_INFO(0, "%s", __func__);
    BT_AUDIO_DEVICE_T* active_device =  app_audio_adm_get_active_device();
    if (active_device == NULL)
    {
        return;
    }
    DEBUG_INFO(2,"app_volume_up_device type = %d, id = %d",active_device->device_type,active_device->device_id);
    if (AUDIO_TYPE_LE_AUDIO == active_device->device_type)
    {
#if BLE_AUDIO_ENABLED
        bes_ble_aob_vol_up();
#endif
    }
    else if (AUDIO_TYPE_BT == active_device->device_type)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        app_ibrt_if_start_user_action_v2(active_device->device_id, IBRT_ACTION_LOCAL_VOLUP,0 ,0);
#endif
    }
}

static void _audio_ctrol_call_answer(void)
{
    DEBUG_INFO(0, "%s", __func__);
    CALL_STATE_INFO_T* call_state_info = app_bt_get_call_state_info();

    DEBUG_INFO(2,"app_call_answer_device type = %d, id = %d",call_state_info->device_type,call_state_info->device_id);
    if (AUDIO_TYPE_LE_AUDIO == call_state_info->device_type)
    {
        if (INVALID_CONIDX != call_state_info->device_id)
        {
#if BLE_AUDIO_ENABLED
            bes_ble_aob_call_if_accept_call(call_state_info->device_id,call_state_info->call_id);
#endif
        }
        else
        {
            DEBUG_INFO(0,"No active call to accept!");
        }
    }
    else if (AUDIO_TYPE_BT == call_state_info->device_type)
    {
        if (call_state_info->device_id != BT_DEVICE_INVALID_ID)
        {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
            app_ibrt_if_start_user_action_v2(call_state_info->device_id, IBRT_ACTION_ANSWER, 0, 0);
#endif
        }
    }
}

static void _audio_ctrl_call_terminate(void)
{
    DEBUG_INFO(0, "%s", __func__);
    CALL_STATE_INFO_T* call_state_info = app_bt_get_call_state_info();
    DEBUG_INFO(2,"app_call_terminate_device type = %d, id = %d",call_state_info->device_type,call_state_info->device_id);
    if (call_state_info->device_type == AUDIO_TYPE_LE_AUDIO)
    {
        if (INVALID_CONIDX != call_state_info->device_id)
        {
#if BLE_AUDIO_ENABLED
            // TODO:
            bes_ble_aob_call_if_terminate_call(call_state_info->device_id,call_state_info->call_id);
#endif
        }
        else
        {
            DEBUG_INFO(0,"No active call to terminate!");
        }
    }
    else if (call_state_info->device_type == AUDIO_TYPE_BT)
    {
        if (call_state_info->device_id != BT_DEVICE_INVALID_ID)
        {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
            app_ibrt_if_start_user_action_v2(call_state_info->device_id, IBRT_ACTION_HANGUP, 0, 0);
#endif
        }
    }
}

static void _audio_ctrl_hold_active_call(void)
{
    CALL_STATE_INFO_T* call_state_info = app_bt_get_call_state_info();
    DEBUG_INFO(2, "%s,call_state:%d", __func__, call_state_info->state);

    if(call_state_info->device_type == AUDIO_TYPE_BT)
    {
        if(call_state_info->device_id != BT_DEVICE_INVALID_ID &&
          (call_state_info->state == CALL_STATE_THREE_WAY_INCOMING || call_state_info->state == CALL_STATE_THREE_WAY_HOLD_CALLING))
        {
#if defined(IBRT) && defined(IBRT_UI) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
            app_ibrt_if_start_user_action_v2(call_state_info->device_id, IBRT_ACTION_HOLD_ACTIVE_CALL, 0, 0);
#endif
        }
    }
#if BLE_AUDIO_ENABLED
    else if(call_state_info->device_type == AUDIO_TYPE_LE_AUDIO)
    {
        uint8_t action_call_id  = 0;
        if(call_state_info->state == CALL_STATE_THREE_WAY_INCOMING)
        {
            action_call_id = ble_audio_earphone_info_get_incoming_call_id_by_conidx(call_state_info->device_id);
            bes_ble_aob_call_if_accept_call(call_state_info->device_id, action_call_id);
        }
        else if(call_state_info->state == CALL_STATE_THREE_WAY_HOLD_CALLING)
        {
            action_call_id = ble_audio_earphoe_info_get_call_id_by_conidx_and_type(call_state_info->device_id, AOB_CALL_STATE_LOCAL_HELD);
            bes_ble_aob_call_if_retrieve_call(call_state_info->device_id, action_call_id);
        }
    }
#endif
}

static void _audio_ctrl_release_hold_call(void)
{
    CALL_STATE_INFO_T* call_state_info = app_bt_get_call_state_info();
    DEBUG_INFO(2, "%s,call_state:%d", __func__, call_state_info->state);
    if(call_state_info->device_type == AUDIO_TYPE_BT)
    {
        if(call_state_info->device_id != BT_DEVICE_INVALID_ID)
        {
#if defined(IBRT) && defined(IBRT_UI) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
            if(call_state_info->state == CALL_STATE_THREE_WAY_HOLD_CALLING){
                app_ibrt_if_start_user_action_v2(call_state_info->device_id, IBRT_ACTION_RELEASE_HOLD_CALL, 0, 0);
            }
            else if(call_state_info->state == CALL_STATE_THREE_WAY_INCOMING){
                app_ibrt_if_start_user_action_v2(call_state_info->device_id, IBRT_ACTION_3WAY_HUNGUP_INCOMING, 0, 0);
            }
#endif
        }
    }
    else if(call_state_info->device_type == AUDIO_TYPE_LE_AUDIO)
    {
#if BLE_AUDIO_ENABLED
        uint8_t action_call_id = 0;
        if(call_state_info->state == CALL_STATE_THREE_WAY_INCOMING)
        {
            action_call_id = bes_ble_aob_get_call_id_by_conidx_and_type(call_state_info->device_id, CALL_STATE_INCOMING);
            if(action_call_id != BLE_CALL_INVALID_ID)
            {
                bes_ble_aob_call_if_terminate_call(call_state_info->device_id, action_call_id);
            }
        }
        else if(call_state_info->state == CALL_STATE_THREE_WAY_HOLD_CALLING)
        {
            action_call_id = bes_ble_aob_get_call_id_by_conidx_and_type(call_state_info->device_id, CALL_STATE_ACTIVE);
            if(action_call_id != BLE_CALL_INVALID_ID)
            {
                bes_ble_aob_call_if_terminate_call(call_state_info->device_id, action_call_id);
            }
        }
#endif
    }
}

static void _audio_ctrl_release_active_call(void)
{
    DEBUG_INFO(1, "%s", __func__);
    CALL_STATE_INFO_T* call_state_info = app_bt_get_call_state_info();
    if(call_state_info->device_type == AUDIO_TYPE_BT)
    {
        if(call_state_info->device_id != BT_DEVICE_INVALID_ID && call_state_info->state == CALL_STATE_THREE_WAY_HOLD_CALLING)
        {
#if defined(IBRT) && defined(IBRT_UI) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
            app_ibrt_if_start_user_action_v2(call_state_info->device_id, IBRT_ACTION_RELEASE_ACTIVE_ACCEPT_ANOTHER, 0, 0);
#endif
        }
    }
    else if(call_state_info->device_type == AUDIO_TYPE_LE_AUDIO)
    {
#if BLE_AUDIO_ENABLED
        uint8_t action_call_id = bes_ble_aob_get_call_id_by_conidx_and_type(call_state_info->device_id, CALL_STATE_ACTIVE);
        if(action_call_id != BLE_CALL_INVALID_ID)
        {
            bes_ble_aob_call_if_terminate_call(call_state_info->device_id, action_call_id);
        }
#endif
    }
}

#ifdef SUPPORT_SIRI
uint8_t voice_assistant_flag = 0;
static void _audio_ctrl_open_voice_assistant(void)
{
    uint8_t voice_assistant_device_id = BT_DEVICE_INVALID_ID;
    BT_AUDIO_DEVICE_T *active_device = app_audio_adm_get_active_device();
    if(active_device && active_device->device_id != BT_DEVICE_INVALID_ID){
        voice_assistant_device_id = active_device->device_id;
    }

    if(voice_assistant_device_id == BT_DEVICE_INVALID_ID){
        voice_assistant_device_id = BT_DEVICE_ID_1;
    }
    if(voice_assistant_flag)
    {
        if(btif_hf_is_voice_rec_active(app_bt_get_device(voice_assistant_device_id)->hf_channel) == false){
            voice_assistant_flag = 0;
            DEBUG_INFO(1,"d%x auto_voice_assistant_open", voice_assistant_device_id);
        }
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        else
        {
            voice_assistant_flag = 0;
            app_ibrt_if_start_user_action_v2(voice_assistant_device_id, IBRT_ACTION_CLOSE_VOICE_ASSISTANT, 0, 0);
            DEBUG_INFO(1,"d%x Frist_voice_assistant_close", voice_assistant_device_id);
        }
#endif
    }

    if(voice_assistant_flag == 0)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        voice_assistant_flag = 1;
        app_ibrt_if_start_user_action_v2(voice_assistant_device_id, IBRT_ACTION_OPEN_VOICE_ASSISTANT, 0, 0);
        DEBUG_INFO(1,"d%x execute open voice_assistant sucess!", voice_assistant_device_id);
#endif
    }
}

static void _audio_ctrl_close_voice_assistant(void)
{
#if defined(BT_SVC_FW_PRODUCT_EARBUDS)
    uint8_t voice_assistant_device_id = BT_DEVICE_INVALID_ID;
    for (uint8_t i=0; i < BT_DEVICE_NUM; i += 1)
    {
        if(btif_hf_is_voice_rec_active(app_bt_get_device(i)->hf_channel))
        {
            DEBUG_INFO(1, "%d voice_assistant->close", i);
            voice_assistant_device_id = i;
            break;
        }
    }

    if(voice_assistant_flag)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        if(voice_assistant_device_id != BT_DEVICE_INVALID_ID){
            voice_assistant_flag = 0;
            app_ibrt_if_start_user_action_v2(voice_assistant_device_id, IBRT_ACTION_CLOSE_VOICE_ASSISTANT, 0, 0);
            DEBUG_INFO(0,"correct voice_assistant->close");
        }
#endif
    }else{
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        if(voice_assistant_device_id != BT_DEVICE_INVALID_ID){
            app_ibrt_if_start_user_action_v2(voice_assistant_device_id, IBRT_ACTION_CLOSE_VOICE_ASSISTANT, 0, 0);
            DEBUG_INFO(0,"flag wrong voice_assistant->close");
        }
#endif
    }
#endif
}

void app_audio_control_open_voice_assistant(void)
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrl_open_voice_assistant);
}

void app_audio_control_close_voice_assistant(void)
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrl_close_voice_assistant);
}
#endif
/***************************************************************************
 *audio_control_interface
 ****************************************************************************/
void app_audio_control_media_play(void)
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrol_media_play);
}

void app_audio_control_media_pause(void)
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrol_media_pause);
}

void app_audio_control_media_fast_forward_start(void)
{
    BT_AUDIO_DEVICE_T* active_device =  app_audio_adm_get_active_device();

    if (NULL == active_device)
    {
        return;
    }
    DEBUG_INFO(1, "%s,type = %d", __func__,active_device->device_type);
    if (AUDIO_TYPE_LE_AUDIO == active_device->device_type)
    {
#if BLE_AUDIO_ENABLED
        DEBUG_INFO(0, "device_type is le, please check");
#endif
    }
    else if (AUDIO_TYPE_BT == active_device->device_type)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        app_ibrt_if_start_user_action_v2(active_device->device_id, IBRT_ACTION_AVRCP_FAST_FORWARD_START, 0, 0);
#endif
    }

}

void app_audio_control_media_fast_forward_stop(void)
{
        BT_AUDIO_DEVICE_T* active_device =  app_audio_adm_get_active_device();

        if (NULL == active_device)
        {
            return;
        }
        DEBUG_INFO(1, "%s,type = %d", __func__,active_device->device_type);
        if (AUDIO_TYPE_LE_AUDIO == active_device->device_type)
        {
#if BLE_AUDIO_ENABLED
            DEBUG_INFO(0, "device_type is le, please check");
#endif
        }
        else if (AUDIO_TYPE_BT == active_device->device_type)
        {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
            app_ibrt_if_start_user_action_v2(active_device->device_id, IBRT_ACTION_AVRCP_FAST_FORWARD_STOP, 0, 0);
#endif
        }
}

void app_audio_control_media_rewind_start(void)
{
    BT_AUDIO_DEVICE_T* active_device =  app_audio_adm_get_active_device();

    if (NULL == active_device)
    {
        return;
    }
    DEBUG_INFO(1, "%s,type = %d", __func__,active_device->device_type);
    if (AUDIO_TYPE_LE_AUDIO == active_device->device_type)
    {
#if BLE_AUDIO_ENABLED
        DEBUG_INFO(0, "device_type is le, please check");
#endif
    }
    else if (AUDIO_TYPE_BT == active_device->device_type)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        app_ibrt_if_start_user_action_v2(active_device->device_id, IBRT_ACTION_AVRCP_REWIND_START, 0, 0);
#endif
    }

}

void app_audio_control_media_rewind_stop(void)
{
        BT_AUDIO_DEVICE_T* active_device =  app_audio_adm_get_active_device();

        if (NULL == active_device)
        {
            return;
        }
        DEBUG_INFO(1, "%s,type = %d", __func__,active_device->device_type);
        if (AUDIO_TYPE_LE_AUDIO == active_device->device_type)
        {
#if BLE_AUDIO_ENABLED
            DEBUG_INFO(0, "device_type is le, please check");
#endif
        }
        else if (AUDIO_TYPE_BT == active_device->device_type)
        {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
            app_ibrt_if_start_user_action_v2(active_device->device_id, IBRT_ACTION_AVRCP_REWIND_STOP, 0, 0);
#endif
        }
}

void app_audio_control_media_forward()
{
    BT_AUDIO_DEVICE_T* active_device =  app_audio_adm_get_active_device();

    if (NULL == active_device)
    {
        return;
    }
    DEBUG_INFO(1, "%s,type = %d", __func__,active_device->device_type);
    if (AUDIO_TYPE_LE_AUDIO == active_device->device_type)
    {
#if BLE_AUDIO_ENABLED
        bes_ble_aob_media_next(active_device->device_id);
#endif
    }
    else if (AUDIO_TYPE_BT == active_device->device_type)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        //app_audio_avrcp_control(active_device->device_id,IBRT_ACTION_FORWARD);
        app_ibrt_if_start_user_action_v2(active_device->device_id, IBRT_ACTION_FORWARD, 0, 0);
#endif
    }
}

void app_audio_control_media_backward()
{
     BT_AUDIO_DEVICE_T* active_device =  app_audio_adm_get_active_device();

    if (NULL == active_device)
    {
        return;
    }
    DEBUG_INFO(1, "%s,type = %d", __func__,active_device->device_type);
    if (AUDIO_TYPE_LE_AUDIO == active_device->device_type)
    {
#if BLE_AUDIO_ENABLED
        bes_ble_aob_media_prev(active_device->device_id);
#endif
    }
    else if (AUDIO_TYPE_BT == active_device->device_type)
    {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
        app_ibrt_if_start_user_action_v2(active_device->device_id, IBRT_ACTION_BACKWARD, 0, 0);
#endif
    }
}

void app_audio_control_streaming_volume_down(void)
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrol_volume_dowm);
}

void app_audio_control_streaming_volume_up(void)
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrol_volume_up);
}

void app_audio_control_call_answer(void)
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrol_call_answer);
}

void app_audio_control_call_terminate(void)
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrl_call_terminate);
}

void app_audio_control_handle_three_way_incoming_call(void)                //hold active call or answer incoming call AT+HELD=2
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrl_hold_active_call);
}

void app_audio_control_switch_hold_active_call(void)
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrl_hold_active_call);
}

void app_audio_control_release_hold_call_and_3way_incoming(void)                    //hungup 3way incoming and hold call AT+HELD=0
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrl_release_hold_call);
}

void app_audio_control_release_active_call(void)                     //release active and accept hold or waiting call AT+HELD=1
{
    app_bt_call_func_in_bt_thread(0, 0, 0, 0, (uint32_t)_audio_ctrl_release_active_call);
}

void app_audio_control_redial_last_call()
{
    DEBUG_INFO(0, "%s", __func__);
    BT_AUDIO_DEVICE_T* active_device = app_audio_adm_get_active_device();
    if (active_device == NULL)
    {
        return;
    }
    DEBUG_INFO(2,"app_call_terminate_device type = %d, id = %d",active_device->device_type,active_device->device_id);
    if (active_device->device_type == AUDIO_TYPE_LE_AUDIO)
    {
        if (INVALID_CONIDX != active_device->device_id)
        {
#if BLE_AUDIO_ENABLED
            bes_ble_aob_call_if_outgoing_dial(active_device->device_id,
                (uint8_t *)APP_ACC_DFT_CALL_OUTGOING_URI, strlen(APP_ACC_DFT_CALL_OUTGOING_URI));
#endif
        }
        else
        {
            DEBUG_INFO(0,"No active call to terminate!");
        }
    }
    else if (active_device->device_type == AUDIO_TYPE_BT)
    {
#ifndef BLE_ONLY_ENABLED
        struct BT_DEVICE_T *curr_device = app_bt_get_device(active_device->device_id);
        if ( curr_device != NULL)
        {
#if defined(IBRT) && defined(BT_SVC_FW_PRODUCT_EARBUDS)
            app_ibrt_if_start_user_action_v2(active_device->device_id, IBRT_ACTION_REDIAL, 0, 0);
            //btif_hf_redial_call(curr_device->hf_channel);
#endif
        }
#endif
    }
}

void app_audio_control_reset_media_call_info()
{
   memset((uint8_t*)&act_call_info,0xFF,sizeof(CALL_STATE_INFO_T));
   memset((uint8_t*)&act_music_playback_info,0xFF,sizeof(PLAYBACK_INFO_T));
}

CALL_STATE_INFO_T* app_bt_get_call_state_info()
{
    return &act_call_info;
}

CALL_STATE_E app_bt_get_call_state()
{
    return act_call_info.state;
}

PLAYBACK_INFO_T* app_bt_get_music_playback_info()
{
    return &act_music_playback_info;
}

PLAYBACK_STATE_E app_bt_get_music_playback_status()
{
    return act_music_playback_info.playback_status;
}

void app_audio_ctrl_le_update_call_state(uint8_t conidx, uint8_t call_id, uint8_t state)
{
#if BLE_AUDIO_ENABLED
    BT_AUDIO_DEVICE_T *active_device = NULL;
    CALL_STATE_INFO_T *curr_call_state = app_bt_get_call_state_info();

    if(app_bt_manager.config.bt_update_active_device_when_incoming_call && state == CALL_STATE_INCOMING)
    {
        DEBUG_INFO(0,"app_audio_ctrol:update le audio call state directly");
    }
    else
    {
        active_device = app_audio_adm_get_active_device();
        if(active_device->device_id != conidx || active_device->device_type != AUDIO_TYPE_LE_AUDIO)
        {
            DEBUG_INFO(0,"app_audio_ctrol:dont update ble audio call state");
            return;
        }
    }

    curr_call_state->device_type = AUDIO_TYPE_LE_AUDIO;
    curr_call_state->device_id = conidx;
    curr_call_state->call_id = call_id;
    curr_call_state->state = (CALL_STATE_E)state;

    DEBUG_INFO(2,"app_audio_ctrol:active_le d%x, call_state:%d",curr_call_state->device_id, curr_call_state->state);
    if(curr_call_state->device_id != BT_DEVICE_INVALID_ID && curr_call_state->state != CALL_STATE_IDLE)
    {
        app_audio_ctrl_update_ble_audio_music_state(curr_call_state->device_id, AOB_CALL_BUSY);
    }
#endif
}

void app_audio_ctrl_update_ble_audio_music_state(uint8_t conidx, uint8_t event)
{
#if BLE_AUDIO_ENABLED
    PLAYBACK_INFO_T* active_music_state = app_bt_get_music_playback_info();
    BT_AUDIO_DEVICE_T *active_device = app_audio_adm_get_active_device();

    if(active_device->device_id != conidx || active_device->device_type != AUDIO_TYPE_LE_AUDIO)
    {
        DEBUG_INFO(0,"app_audio_ctrol:ble dont update pb state");
        return;
    }
    switch(event)
    {
        case STRAEMING_START:
            active_music_state->playback_status = PLAYING;
        break;
        case STRAEMING_STOP:
            active_music_state->playback_status = PAUSED;
        break;
        case AOB_CALL_BUSY:
            active_music_state->playback_status = IDLE;
        break;
    }
    active_music_state->device_id = conidx;
    active_music_state->device_type = AUDIO_TYPE_LE_AUDIO;
    DEBUG_INFO(2,"app_audio_ctrol:active_le d%x, music_state:%d", active_music_state->device_id, active_music_state->playback_status);
#endif
}

#ifdef BT_HFP_SUPPORT
static uint8_t app_audio_convert_to_call_state(uint8_t device_id)
{
    bt_hfp_state_t hfp_state = bes_bt_hfp_get_state(device_id);
    CALL_STATE_E bt_call_state = CALL_STATE_IDLE;
    if(hfp_state.call_is_active)
    {
        if(hfp_state.callheld_state == BT_HFP_CALL_HELD_ACTIVE)
        {
            bt_call_state = CALL_STATE_THREE_WAY_HOLD_CALLING;
        }
        else if(hfp_state.callheld_state == BT_HFP_CALL_HELD_NO_ACTIVE)
        {
            bt_call_state = CALL_STATE_LOCAL_HELD;
        }
        else if(hfp_state.callsetup_state == BT_HFP_CALL_SETUP_IN)
        {
            bt_call_state = CALL_STATE_THREE_WAY_INCOMING;
        }
        else
        {
            bt_call_state = CALL_STATE_ACTIVE;
        }
    }
    else
    {
        if(hfp_state.callsetup_state == BT_HFP_CALL_SETUP_IN)
        {
            bt_call_state = hfp_state.call_is_active ? CALL_STATE_THREE_WAY_INCOMING : CALL_STATE_INCOMING;
        }
        else if(hfp_state.callsetup_state == BT_HFP_CALL_SETUP_OUT)
        {
            bt_call_state = CALL_STATE_OUTGOING;
        }
        else if(hfp_state.callsetup_state == BT_HFP_CALL_SETUP_ALERT)
        {
            bt_call_state = CALL_STATE_ALERTING;
        }
        else if(hfp_state.callheld_state == BT_HFP_CALL_HELD_NO_ACTIVE)
        {
            bt_call_state = CALL_STATE_LOCAL_HELD;
        }
        else
        {
            bt_call_state = CALL_STATE_IDLE;
        }
    }
    return bt_call_state;
}
#endif

void app_audio_bt_update_call_state(uint8_t device_id, bool force_update)
{
#ifdef BT_HFP_SUPPORT
    BT_AUDIO_DEVICE_T ibrt_device;
    BT_AUDIO_DEVICE_T *active_device = app_audio_adm_get_active_device();
    CALL_STATE_INFO_T *curr_call_state = app_bt_get_call_state_info();
    struct BT_ADAPTER_DEVICE_T *curr_device = bt_adapter_get_device(device_id);

    uint8_t curr_call_device_id = BT_DEVICE_INVALID_ID;
    if(NULL == curr_device)
    {
        DEBUG_INFO(0,"app_audio_ctrol:invalid device id");
        return;
    }

    if(force_update)
    {
        if(app_audio_convert_to_call_state(device_id) == CALL_STATE_IDLE && bt_adapter_count_connected_hfp() > 1)
        {
            uint8_t another_device_id = (device_id == 0) ? BT_DEVICE_ID_2:BT_DEVICE_ID_1;
            if(app_audio_convert_to_call_state(another_device_id) != CALL_STATE_IDLE)
            {
                curr_call_device_id = another_device_id;
                ibrt_device.device_id = another_device_id;
                ibrt_device.device_type = AUDIO_TYPE_BT;
                app_adm_force_set_active_device(&ibrt_device);
            }
            else
            {
                //current hungup and another is hfp idle,update current call state,dont care active device.
                curr_call_device_id = device_id;
                DEBUG_INFO(0,"app_audio_ctrol:hungup update call state0");
            }
        }
        else
        {
            if(active_device->device_id != device_id)
            {
                DEBUG_INFO(0,"app_audio_ctrol:dont update call state1");
                return;
            }
            curr_call_device_id = device_id;
        }
    }
    else
    {
        if(active_device->device_id != device_id)
        {
            DEBUG_INFO(0,"app_audio_ctrol:dont update call state2");
            return;
        }
        curr_call_device_id = device_id;
    }

    curr_call_state->device_type = AUDIO_TYPE_BT;
    curr_call_state->device_id = curr_call_device_id;
    curr_call_state->call_id = 0xff;
    curr_call_state->state = (CALL_STATE_E)app_audio_convert_to_call_state(curr_call_state->device_id);

    DEBUG_INFO(2,"app_audio_ctrol:active_bt d%x, call_state:%d",curr_call_state->device_id, curr_call_state->state);
    if(curr_call_state->device_id != BT_DEVICE_INVALID_ID && curr_call_state->state != CALL_STATE_IDLE)
    {
        app_audio_ctrl_update_bt_music_state(device_id, HFP_BUSY);
    }
#endif
}

void app_audio_ctrl_update_bt_music_state(uint8_t device_id, uint8_t event)
{
    PLAYBACK_INFO_T* active_music_state = app_bt_get_music_playback_info();
    BT_AUDIO_DEVICE_T *active_device = app_audio_adm_get_active_device();

    if(active_device->device_id != device_id || active_device->device_type != AUDIO_TYPE_BT)
    {
        DEBUG_INFO(0,"app_audio_ctrol[1]:bt dont update music pb state");
        return;
    }
    if(event == STATE_CONNECTED && active_music_state->device_id != BT_DEVICE_INVALID_ID
         && active_music_state->playback_status == PLAYING)
    {
        DEBUG_INFO(0,"app_audio_ctrol[2]:bt dont update music pb state");
        return;
    }
    switch(event)
    {
        case STRAEMING_START:
        case AVRCP_PLAYING:
            active_music_state->playback_status = PLAYING;
        break;
        case STATE_CONNECTED:
        case STRAEMING_STOP:
        case AVRCP_PAUSED:
        case HFP_BUSY:
            active_music_state->playback_status = PAUSED;
        break;
        default:
        break;
    }
    active_music_state->device_id = device_id;
    active_music_state->device_type = AUDIO_TYPE_BT;
    DEBUG_INFO(2,"app_audio_ctrol:active_bt d%x, music_state:%d", active_music_state->device_id, active_music_state->playback_status);
}


void app_bt_audio_control_state_checker(void)
{
    POSSIBLY_UNUSED PLAYBACK_INFO_T* music_state = app_bt_get_music_playback_info();
    POSSIBLY_UNUSED CALL_STATE_INFO_T *call_state = app_bt_get_call_state_info();
    DEBUG_INFO(6,"audio_control: music id: %d, type: %d, state: %d, call id: %d, type: %d, state: %d",
            music_state->device_id, music_state->device_type, music_state->playback_status,
            call_state->device_id, call_state->device_type, call_state->state);
}


