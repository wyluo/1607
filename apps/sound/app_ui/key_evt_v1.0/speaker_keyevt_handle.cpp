/***************************************************************************
 *
 * @copyright 2023-2030 BES.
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
 * @author bestechnic
 * @date 2023.06.15         v1.0
 *
 ****************************************************************************/
#include "app_speaker_api.h"
#include "app_sound_debug.h"
#include "SoundApi.h"
#include "speaker_keyevt_handle.h"
#include "app_key.h"
#include "apps.h"
#include "audio_player_adapter.h"
#include "app_audio_control.h"
#include "speaker_prompt.h"
#include "app_speaker_ui.h"
#if defined(NEW_NV_RECORD_ENABLED)
#include "nvrecord_env.h"
#endif
#if defined(WIFI_SPEAKER_UI_ENABLE)
#include "AppWifiSoundCustom.h"
#endif

/*****************************************************************************
 Prototype    : app_sound_power_key_click_handle
 Description  : power key click event handle,reserved
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_power_key_click_handle(void)
{
    LOG_D("%s: Not yet implemented!", __func__);
}

/*****************************************************************************
 Prototype    : app_sound_power_key_double_click_handle
 Description  : In Freeman mode, double-click the Power key to enter TWS mode;
                In TWS mode, double-click the Power key to enter Freeman mode;
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_power_key_double_click_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    if (app_speaker_ctrl->onoff_status < SPEAKER_OPENING_STATE)
    {
        return;
    }

    if (SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type))
    {
        if (p_bt_device->mode_type == SPEAKER_BT_FREEMAN_MODE)
        {
            app_speaker_ui_freeman_to_tws_event();
        }
        else if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
        {
            app_speaker_ui_tws_to_freeman_event();
        }
    }
}

/*****************************************************************************
 Prototype    : app_sound_power_key_long_press_handle
 Description  : poweron event handler power on/off
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_power_key_long_press_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type))
    {
        if ((app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE) || (app_speaker_ctrl->active_event == SPEAKER_UI_CLOSE_EVENT))
        {
            app_speaker_ui_event_entry(SPEAKER_UI_OPEN_EVENT);
        }
        else
        {
            app_speaker_ui_event_entry(SPEAKER_UI_CLOSE_EVENT);
        }
    }
    if (SPEAKER_ONLY_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type))
    {
#ifdef WIFI_SPEAKER_UI_ENABLE
        if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
        {
            soundWifiPowerOn();
            app_speaker_ctrl->onoff_status = SPEAKER_OPENED_STATE;
        }
        else
        {
            speakerWifiPowerOff();
            app_speaker_ctrl->onoff_status = SPEAKER_SHOUTED_STATE;
        }
#endif
    }
}

/*****************************************************************************
 Prototype    : app_sound_bt_key_long_click_handle
 Description  : bt key click  event handler
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_bt_key_click_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        app_speaker_ui_enter_pairing_mode_event(false);
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
        app_speaker_ctrl->business_mode = BT_DEVICE_TYPE;
        app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_WIFI_SWITCH_BT, 0);
    }
}

/*****************************************************************************
 Prototype    : app_sound_bt_key_long_click_handle
 Description  : bt key double click  event handler
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_bt_key_double_click_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        soundEnableMultipoint();
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
        app_speaker_ctrl->business_mode = BT_DEVICE_TYPE;
        app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_WIFI_SWITCH_BT, 0);
    }
}

/*****************************************************************************
 Prototype    : app_sound_bt_key_long_click_handle
 Description  : bt key three click  event handler
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_bt_key_three_click_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        if (p_bt_device->mode_type == SPEAKER_BT_FREEMAN_MODE)
        {
            app_speaker_ui_freeman_to_bis_event();
        }
        else if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
        {
            app_speaker_ui_tws_to_bis_event();
        }
        else if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
        {
            app_speaker_ui_bis_to_freeman_event();
        }
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
        app_speaker_ctrl->business_mode = BT_DEVICE_TYPE;
        app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_WIFI_SWITCH_BT, 0);
    }
}

/*****************************************************************************
 Prototype    : app_sound_bt_key_long_click_handle
 Description  : bt key long click  event handler
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_bt_key_long_click_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        app_speaker_ui_clear_pairing_recoder_event(false);
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
        app_speaker_ctrl->business_mode = BT_DEVICE_TYPE;
        app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_WIFI_SWITCH_BT, 0);
    }
}

/*****************************************************************************
 Prototype    : app_sound_wifi_key_click_handle
 Description  : switch to wifi business
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/26
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_wifi_key_click_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    //first wifi disconnect,second clear wifi pair record
    if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
#ifdef WIFI_SPEAKER_UI_ENABLE
        app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_AIRPLAY_PAIRING, 0);
        soundWifiPairingModeEntry();
#endif
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        app_speaker_ctrl->business_mode = WIFI_DEVICE_TYPE;
        app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_AIRPLAY_PAIRING, 0);
    }
}

/*****************************************************************************
 Prototype    : app_sound_wifi_key_double_click_handle
 Description  : reseved
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/28
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_wifi_key_double_click_handle(void)
{
    LOG_D("%s: Not yet implemented!", __func__);
}

/*****************************************************************************
 Prototype    : app_sound_wifi_key_long_click_handle
 Description  : clear wifi pair record
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/26
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_wifi_key_long_click_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    //first wifi disconnect,second clear wifi pair record
    if (SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type))
    {
        app_speaker_ctrl->business_mode = BT_DEVICE_TYPE;
        app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_CLEAR_WIFI_NV_RECORD, 0);
#ifdef WIFI_SPEAKER_UI_ENABLE
        soundWifiPairingModeExit();
#endif
    }
}

/*****************************************************************************
 Prototype    : app_speaker_circle_click_handle
 Description  : circle click event handler
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_circle_click_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_wifi_device_info_t *p_wifi_device_info = &app_speaker_ctrl->wifi_device_info;
    uint8_t active_id = p_bt_device->active_device_id;
    app_speaker_bt_remote_info_t *p_remote_info = &p_bt_device->remote_info[active_id];
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;
    uint8_t a2dp_play_pause_flag = soundBtGetA2dpPlayPauseState(p_bt_device->active_device_id);

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
    {
#ifdef BLE_WALKIE_TALKIE
        apps_walkie_build_net_confirm();
        //call cfm api //caobins
#endif
        return;
    }
    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        LOG_I("active_device_id=%d hfp_state=%d a2dp_state=%d!", p_bt_device->active_device_id,
                                p_remote_info->hfp_state,
                                p_remote_info->a2dp_state);

        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CIRCLE_CLICK_EVENT);
        }

        if (p_remote_info->hfp_state == SPEAKER_BT_HFP_INCOMING_CALL)
        {
            //call bt hfp answer API
            app_audio_control_call_answer();
        }
        else if (a2dp_play_pause_flag == 1) 
        {
            //call bt music play API
            app_audio_control_media_pause();
        }
        else if ((a2dp_play_pause_flag == 0) || (p_remote_info->a2dp_state == SPEAKER_BT_A2DP_CONNECTED))
        {
            //call bt music play API
            app_audio_control_media_play();
        }
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
        LOG_I("state=%d !", p_wifi_device_info->profile_state);
        if (p_wifi_device_info->profile_state == SPEAKER_WIFI_AIRPLAY_STREAM_STARTED)
        {
            //call wifi music stop API
#ifdef WIFI_SPEAKER_UI_ENABLE
            speakerWifiAirplayPause();
#endif
        }
        else if (p_wifi_device_info->profile_state == SPEAKER_WIFI_AIRPLAY_STREAM_CLOSE)
        {
            //call wifi music play API
#ifdef WIFI_SPEAKER_UI_ENABLE
            speakerWifiAirplayPlay();
#endif
        }
    }
}

/*****************************************************************************
 Prototype    : app_speaker_circle_double_click_handle
 Description  : circle double click event handler
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_circle_double_click_handle(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;
    app_speaker_bt_remote_info_t *p_remote_info = &p_bt_device->remote_info[p_bt_device->active_device_id];

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CIRCLE_DOUBLE_CLICK_EVENT);
        }

        if (p_remote_info->hfp_state > SPEAKER_BT_HFP_CONNECTED)
        {
            app_audio_control_call_terminate();
        }
    }
}

/*****************************************************************************
 Prototype    : app_sound_vol_ctrl_event
 Description  : volum ctrl handle
 Input        : bool direction
                    true: add vol
                    false:sub vol
                uint8_t offset_vol_level : offset vol level
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_sound_vol_ctrl_event(bool direction,uint8_t offset_vol_level)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s speaker is shut down status!", __func__);
        return;
    }

    if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
    {
#ifdef BLE_WALKIE_TALKIE
        //call vol contrl api  //caobin WT hong ding yi bao qi lai
        if (direction)
        {
            apps_walkie_volume_up();
        }
        else
        {
            apps_walkie_volume_down();
        }
#endif
        return;
    }

    if (app_speaker_ctrl->aux_in)
    {
        //call aux playback api
        LOG_I("%s:current aux_in insert status!", __func__);
        if (direction)
        {
            audio_player_volume_up();
        }
        else
        {
            audio_player_volume_down();
        }
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            if (direction)
            {
                app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_VOLUME_UP_EVENT);
            }
            else
            {
                app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_VOLUME_DOWN_EVENT);
            }
        }
        else
        {
            if (direction)
            {
                app_audio_control_streaming_volume_up();
            }
            else
            {
                app_audio_control_streaming_volume_down();
            }
        }
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
#ifdef WIFI_SPEAKER_UI_ENABLE
        if (direction)
        {
            speakerWifiAirplayVolUp();
        }
        else
        {
            speakerWifiAirplayVolDown();
        }
#endif
    }
}

/*****************************************************************************
 Prototype    : app_sound_playback_direction
 Description  : Controls the music that is played
 Input        : bool direction
                true: Perform playback of the previous music
                false:Perform playback of a piece of music after playing
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_sound_playback_direction(bool direction)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s speaker is shut down status!", __func__);
        return;
    }

    if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
    {
#ifdef BLE_WALKIE_TALKIE
        apps_wakie_talke_register_speaker_call_back(app_speaker_ui_wt_build_evt_cb);
        //call cfm or standby api  //caobin WT hong ding yi bao qi lai
        if (direction)
        {
            app_speaker_checker_timer_manager(SPEAKER_TIMER_WT_STREAMING, 0, true);
            apps_walkie_build_net_start();
            //call build api
        }
        else
        {
            app_speaker_checker_timer_manager(SPEAKER_TIMER_WT_STREAMING, 0, false);
            apps_walkie_build_net_quit();
            //call standby api
        }
#endif
        return;
    }

    if (app_speaker_ctrl->aux_in)
    {
        //call aux playback api
        LOG_I("%s:current aux_in insert status!", __func__);
        return;
    }
    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            if (direction)
            {
                app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CONTROL_MEDIA_FORWARD_EVENT);
            }
            else
            {
                app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CONTROL_MEDIA_BACKWARD_EVENT);
            }
        }
        else
        {
            if (direction)
            {
                app_audio_control_media_forward();
            }
            else
            {
                app_audio_control_media_backward();
            }
        }
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
#ifdef WIFI_SPEAKER_UI_ENABLE
        if (direction)
        {
            speakWifiAirplayPrevious();
        }
        else
        {
            speakerWifiAirplayNext();
        }
#endif
    }
}

/*****************************************************************************
 Prototype    : app_sound_bt_and_power
 Description  : Clear the pairing record of Bluetooth mode, WiFi mode,
                and TWS mode and shut down
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_bt_and_power(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    app_speaker_ui_reset_factory(false);
}

/*****************************************************************************
 Prototype    : app_sound_circle_and_power
 Description  : Query the current version
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_circle_and_power(void)
{
    LOG_D("%s: Not yet implemented!", __func__);
    app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_SDK_VERSION, 0);
}

/*****************************************************************************
 Prototype    : app_sound_aux_in
 Description  : aux in mode
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_aux_in(bool aux_in)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_ctrl->aux_in = aux_in;
    app_speaker_checker_timer_manager(SPEAKER_TIMER_AUX_STREAMING, 0, aux_in);
}

/*****************************************************************************
 Prototype    : app_sound_enter_walkie_talkie
 Description  : normal mode and walkie talkie mode switch
 Input        : is_enter=true    disconnnet all connected ande system reset enter walkie talkie mode
 Input        : is_enter=false   system reset enter normal mode
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/7/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

static void app_sound_walkie_talkie_mode_switch(bool is_enter)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    LOG_D("%s: enter=%d! business_mode=%d", __func__, is_enter,app_speaker_ctrl->bt_business_mode);
    if (is_enter)
    {
        if (app_speaker_ctrl->bt_business_mode == SPEAKER_NORMAL_MODE)
        {
            //app_speaker_ui_event_entry(SPEAKER_UI_NORMAL_TO_WT_EVENT);
            app_switch_mode(NV_APP_WALKIE_TALKIE, true);
        }
    }
    else
    {
        if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
        {
            app_switch_mode(NV_APP_EARBUDS_MONO, true);
            //CALL SWITCH FUNCTION ,PRAMA=NV_APP_WALKIE_TALKIE  caobin
        }
    }
}

/*****************************************************************************
 Prototype    : app_sound_key_handle
 Description  : key events handle
 Input        : SPEAKER_EVENT_TYPE sound_key
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/12
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_sound_key_handle(SPEAKER_EVENT_TYPE sound_key)
{
    switch(sound_key)
    {
        case SOUND_POWER_KEY_CLICK:
            app_sound_power_key_click_handle();
            break;
        case SOUND_POWER_KEY_DOUBLE_CLICK:
            app_sound_power_key_double_click_handle();
            break;

        case SOUND_POWER_KEY_LONG_PRESS:
            app_sound_power_key_long_press_handle();
            break;

        case SOUND_BT_KEY_CLICK:
            app_sound_bt_key_click_handle();
            break;

        case SOUND_BT_KEY_DOUBLE_CLICK:
            app_sound_bt_key_double_click_handle();
            break;

        case SOUND_BT_KEY_THREE_CLICK:
            app_sound_bt_key_three_click_handle();
            break;

        case SOUND_BT_KEY_LONG_PRESS:
            app_sound_bt_key_long_click_handle();
            break;

        case SOUND_WIFI_KEY_CLICK:
            app_sound_wifi_key_click_handle();
            break;

        case SOUND_WIFI_KEY_DOUBLE_CLICK:
            app_sound_wifi_key_double_click_handle();
            break;

        case SOUND_WIFI_KEY_LONG_PRESS:
            app_sound_wifi_key_long_click_handle();
            break;

        case SOUND_CIRCLE_KEY_CLICK:
            app_speaker_circle_click_handle();
            break;

        case SOUND_CIRCLE_KEY_DOUBLE_CLICK:
            app_speaker_circle_double_click_handle();
            break;

        case SOUND_CIRCLE_UP_KEY_CLICK:
            app_sound_vol_ctrl_event(true, 1);
            break;

        case SOUND_CIRCLE_DOWN_KEY_CLICK:
            app_sound_vol_ctrl_event(false, 1);
            break;

        case SOUND_CIRCLE_LEFT_KEY_CLICK:
            app_sound_playback_direction(true);
            break;

        case SOUND_CIRCLE_RIGHT_KEY_CLICK:
            app_sound_playback_direction(false);
            break;

        case SOUND_BT_AND_POWER:
            app_sound_bt_and_power();
            break;

        case SOUND_CIRCLE_AND_POWER:
            app_sound_circle_and_power();
            break;

        case SOUND_AUX_IN_INSERT:
            app_sound_aux_in(true);
            break;

        case SOUND_AUX_IN_EXTRACT:
            app_sound_aux_in(false);
            break;

        case SOUND_ENTER_WT_MODE:
            app_sound_walkie_talkie_mode_switch(true);
            break;

        case SOUND_EXIT_WT_MODE:
            app_sound_walkie_talkie_mode_switch(false);
            break;

        default:
            break;
    }
}

void app_sound_ui_test_key_io_event(APP_KEY_STATUS *status, void *param)
{
    if (!status || !param)
    {
        return;
    }

    switch(status->event)
    {
        case APP_KEY_EVENT_CLICK:
            if (status->code== APP_KEY_CODE_PWR)
            {
                app_sound_key_handle(SOUND_POWER_KEY_CLICK);
            }
            else if (status->code== APP_KEY_CODE_FN1)
            {
                app_sound_key_handle(SOUND_BT_KEY_CLICK);
            }
            else if (status->code== APP_KEY_CODE_FN2)
            {
                app_sound_key_handle(SOUND_WIFI_KEY_CLICK);
            }
            else
            {
            }
            break;

        case APP_KEY_EVENT_DOUBLECLICK:
            if (status->code== APP_KEY_CODE_PWR)
            {
                app_sound_key_handle(SOUND_POWER_KEY_DOUBLE_CLICK);
            }
            else if (status->code== APP_KEY_CODE_FN1)
            {
                app_sound_key_handle(SOUND_BT_KEY_DOUBLE_CLICK);
            }
            else if (status->code== APP_KEY_CODE_FN2)
            {
                app_sound_key_handle(SOUND_WIFI_KEY_DOUBLE_CLICK);
            }
            else
            {

            }
            break;

        case APP_KEY_EVENT_LONGPRESS:
            if (status->code== APP_KEY_CODE_PWR)
            {
                app_sound_key_handle(SOUND_POWER_KEY_LONG_PRESS);
            }
            else if (status->code== APP_KEY_CODE_FN1)
            {
                app_sound_key_handle(SOUND_BT_KEY_LONG_PRESS);
            }
            else if (status->code== APP_KEY_CODE_FN2)
            {
                app_sound_key_handle(SOUND_WIFI_KEY_LONG_PRESS);
            }
            else
            {
            }
            break;

        case APP_KEY_EVENT_TRIPLECLICK:
            if (status->code== APP_KEY_CODE_FN1)
            {
                app_sound_key_handle(SOUND_BT_KEY_THREE_CLICK);
            }
            else
            {
            }
            break;

        case HAL_KEY_EVENT_LONGLONGPRESS:
            break;

        case APP_KEY_EVENT_ULTRACLICK:
            break;

        case APP_KEY_EVENT_RAMPAGECLICK:
            break;
        default:
            break;
    }
}

static const APP_KEY_HANDLE  app_sound_ui_test_key_cfg[] =
{
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_CLICK},"app_ibrt_ui_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_DOUBLECLICK},"app_ibrt_ui_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_PWR,APP_KEY_EVENT_LONGPRESS},"app_ibrt_ui_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_CLICK},"app_ibrt_service_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_DOUBLECLICK},"app_ibrt_service_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_LONGPRESS},"app_ibrt_ui_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN1,APP_KEY_EVENT_TRIPLECLICK},"app_ibrt_ui_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_CLICK},"app_ibrt_service_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_DOUBLECLICK},"app_ibrt_service_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN2,APP_KEY_EVENT_LONGPRESS},"app_ibrt_ui_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN3,APP_KEY_EVENT_CLICK},"app_ibrt_service_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN3,APP_KEY_EVENT_DOUBLECLICK},"app_ibrt_service_test_key", app_sound_ui_test_key_io_event, NULL},
    {{APP_KEY_CODE_FN3,APP_KEY_EVENT_LONGPRESS},"app_ibrt_service_test_key", app_sound_ui_test_key_io_event, NULL},
};

void app_speaker_ui_test_key_init(void)
{
    LOG_I("app_speaker_ui_test_key_init");
    app_key_open(false);
    app_key_handle_clear();
    for (uint8_t i=0; i<ARRAY_SIZE(app_sound_ui_test_key_cfg); i++)
    {
        app_key_handle_registration(&app_sound_ui_test_key_cfg[i]);
    }
}
