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
#ifdef LOCAL_AUDIO_SUPPORT
#include "app_local_audio_stream_handler.h"
#include "audio_player_adapter.h"
#include "smf_local_playback.h"
#include "app_utils.h"

LOCAL_AUDIO_SOURCE_DEVICE_T local_audio_obj;

static local_audio_player_config_t local_audio_player_config = {0};

LOCAL_AUDIO_SOURCE_DEVICE_T* app_local_audio_get_local_audio_obj(void)
{
    return &local_audio_obj;
}

void local_audio_play_method(uint8_t device_id, uint16_t stream_type)
{
    TRACE(0, "local_audio_play start");
    Audio_device_t audio_device;
    audio_device.audio_device.device_id = device_id;
    audio_device.audio_device.device_type = AUDIO_TYPE_LOCAL_AUDIO;
    audio_device.aud_id = MAX_RECORD_NUM;
    audio_player_play(stream_type, &audio_device);
    /*
    app_sysfreq_req(APP_SYSFREQ_USER_APP_9, APP_SYSFREQ_208M);
    #if SMF_PLAY_LOCAL == 1
    smf_local_player_start_test();
 
    #elif SMF_PLAY_TWS == 1
    smf_tws_start(0);
    #elif SMF_PLAY_REMOTE == 1

    #endif
    */

}

void local_audio_stop_method(uint8_t device_id, uint16_t stream_type)
{
    TRACE(0, "local_audio_stop start");
    Audio_device_t audio_device;
    audio_device.audio_device.device_id = device_id;
    audio_device.audio_device.device_type = AUDIO_TYPE_LOCAL_AUDIO;
    audio_device.aud_id = MAX_RECORD_NUM;
    audio_player_playback_stop(stream_type, &audio_device);
    /*
    #if SMF_PLAY_LOCAL == 1
    smf_local_player_stop();
    #elif SMF_PLAY_TWS == 1
    smf_tws_stop(0);
    #elif SMF_PLAY_REMOTE == 1

    #endif
    */
}

void local_audio_pause_method(uint8_t device_id, uint16_t stream_type)
{
    TRACE(0, "local_audio_pause start");
    Audio_device_t audio_device;
    audio_device.audio_device.device_id = device_id;
    audio_device.audio_device.device_type = AUDIO_TYPE_LOCAL_AUDIO;
    audio_device.aud_id = MAX_RECORD_NUM;
    // audio_player_playback_stop(stream_type, &audio_device);
    audio_player_pause(stream_type, &audio_device);
    /*
    #if SMF_PLAY_LOCAL == 1
    smf_local_player_stop();
    #elif SMF_PLAY_TWS == 1
    smf_tws_stop(0);
    #elif SMF_PLAY_REMOTE == 1

    #endif
    */
}

void local_audio_play_next_song_method(void)
{
    TRACE(0, "play_next_song start");
    smf_local_playback_next();
}

void local_audio_play_prev_song_method(void)
{
    TRACE(0, "play_prev_song start");
    smf_local_playback_previous();
}

void app_local_audio_focus_change(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change)
{
    LOCAL_AUDIO_SOURCE_DEVICE_T *device = app_local_audio_get_local_audio_obj();
    TRACE(0, "app_local_audio_focus_change %d %d %d %d", audio_focus_change,  device->audio_focus_state, device->local_player_state, device->audio_close_mode);
    switch (audio_focus_change)
    {
        case AUDIOFOCUS_GAIN:
            app_sysfreq_req(APP_SYSFREQ_USER_LOCAL_PLAY, APP_SYSFREQ_208M);
            device->audio_focus_state = AUDIOFOCUS_GAIN;
            device->local_player_state = LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING;
            device->player_action.play(device->dev_id, AUDIO_STREAM_MUSIC);
            break;
        case AUDIOFOCUS_LOSS:
            app_sysfreq_req(APP_SYSFREQ_USER_LOCAL_PLAY, APP_SYSFREQ_32K);
            device->audio_focus_state = AUDIOFOCUS_LOSS;
            if (device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING)
            {
                if (device->audio_close_mode == LOCAL_AUDIO_PAUSE_MODE)
                {
                    if (device->player_action.pause)
                    {
                        device->player_action.pause(device->dev_id, AUDIO_STREAM_MUSIC);
                    }
                }
                else if (device->audio_close_mode == LOCAL_AUDIO_STOP_MODE)
                {
                    if (device->player_action.stop)
                    {
                        device->player_action.stop(device->dev_id, AUDIO_STREAM_MUSIC);
                    }
                }
                else
                {
                    TRACE(0, "audio_close_mode %d invalid", device->audio_close_mode);
                }
                device->local_player_state = LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY;
            }
            else
            {
                TRACE(0, "device->local_player_state INVALID %d", device->local_player_state);
            }
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT:
            app_sysfreq_req(APP_SYSFREQ_USER_LOCAL_PLAY, APP_SYSFREQ_32K);
            device->audio_focus_state = AUDIOFOCUS_LOSS_TRANSIENT;
            if (device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING)
            {
                if (device->audio_close_mode == LOCAL_AUDIO_PAUSE_MODE)
                {
                    if (device->player_action.pause)
                    {
                        device->player_action.pause(device->dev_id, AUDIO_STREAM_MUSIC);
                    }
                }
                else if (device->audio_close_mode == LOCAL_AUDIO_STOP_MODE)
                {
                    if (device->player_action.stop)
                    {
                        device->player_action.stop(device->dev_id, AUDIO_STREAM_MUSIC);
                    }
                }
                else
                {
                    TRACE(0, "audio_close_mode INVALID %d", device->audio_close_mode);
                }
                device->local_player_state = LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY;
            }
            else
            {
                TRACE(0, "local_player_state INVALID %d", device->local_player_state);
            }
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
            break;
        default:
            break;
    }
}

int app_local_audio_player_ext_policy(focus_device_info_t* cdevice_info, focus_device_info_t *rdevice_info)
{
    if (cdevice_info == NULL || rdevice_info == NULL)
    {
        TRACE(0, "cdevice_info %p rdevice_info %p", cdevice_info, rdevice_info);
        return AUDIOFOCUS_REQUEST_FAILED;
    }

    TRACE(0, "local_audio_ext_policy req audio_type 0x%x stream_type 0x%x", rdevice_info->audio_type, rdevice_info->stream_type);

    if( rdevice_info->audio_type == AUDIO_TYPE_BT)
    {
        if (rdevice_info->stream_type == USAGE_CALL)
        {
            TRACE(0, "call can prompt local audio");
            return AUDIOFOCUS_REQUEST_GRANTED;
        }

        if (rdevice_info->stream_type == USAGE_MEDIA)
        {
            TRACE(0, "music cant prompt local audio");
            return AUDIOFOCUS_REQUEST_DELAYED;
        }
        TRACE(0, "stream_type error");
        return AUDIOFOCUS_REQUEST_FAILED;
    }
    else
    {
        TRACE(0, "NOT SUPPORT LE");
        return AUDIOFOCUS_REQUEST_FAILED;
    }
}

void app_local_audio_player_config_init(void)
{
    local_audio_player_config.exit_local_mode_when_user_call_pause = false;
    local_audio_player_config.exit_local_mode_when_user_call_stop = true;
    local_audio_player_config.start_play_immediately_when_enter_local_mode = false;

#if defined(EXIT_LOCAL_MODE_WHEN_USER_CALL_PAUSE)
    local_audio_player_config.exit_local_mode_when_user_call_pause = true;
#endif // EXIT_LOCAL_MODE_WHEN_USER_CALL_PAUSE

#if defined(EXIT_LOCAL_MODE_WHEN_USER_CALL_STOP)
    local_audio_player_config.exit_local_mode_when_user_call_stop = true;
#endif // EXIT_LOCAL_MODE_WHEN_USER_CALL_STOP

#if defined(PLAY_IMMEDIATELY_WHEN_ENTER_LOCAL_MODE)
    local_audio_player_config.start_play_immediately_when_enter_local_mode = true;
#endif // PLAY_IMMEDIATELY_WHEN_ENTER_LOCAL_MODE
}

void app_local_audio_obj_init(void)
{
    LOCAL_AUDIO_SOURCE_DEVICE_T *device = app_local_audio_get_local_audio_obj();

    if (device->is_obj_init == true)
    {
        return;
    }

    TRACE(0, "app_local_audio_obj_init");
    device->local_player_state = LOCAL_AUDIO_STATE_IDLE;
    device->addr = {0};
    device->dev_id = LOCAL_AUDIO_DEVICE_ID;
    device->audio_focus_state = AUDIOFOCUS_NONE;
    device->audio_type = AUDIO_TYPE_LOCAL_AUDIO;
    device->stream_type = USAGE_MEDIA;
    device->focus_request_type = AUDIOFOCUS_GAIN;
    device->player_action.play = local_audio_play_method;
    device->player_action.stop = local_audio_stop_method;
    device->player_action.pause = local_audio_pause_method;
    device->player_action.play_next = local_audio_play_next_song_method;
    device->player_action.play_prev = local_audio_play_prev_song_method;
    device->focus_changed_listener = app_local_audio_focus_change;
    device->ext_policy = app_local_audio_player_ext_policy;
    device->audio_close_mode = LOCAL_AUDIO_PAUSE_MODE;
    device->is_obj_init = true;

    #if SMF_PLAY_LOCAL == 1
    smf_msg_service_open();
    #elif SMF_PLAY_TWS == 1
    smf_tws_config();
    #elif SMF_PLAY_REMOTE == 1

    #endif
}

int app_local_audio_request_audio_focus(LOCAL_AUDIO_SOURCE_DEVICE_T *device)
{
    audio_focus_req_info_t request_info;
    int ret;

    memcpy((uint8_t*)&request_info.device_info.device_addr.address[0], (void*)&(device->addr), sizeof(local_audio_addr_t));
    request_info.device_info.device_idx = device->dev_id;
    request_info.device_info.audio_type = device->audio_type;
    request_info.device_info.focus_request_type = device->focus_request_type;
    request_info.device_info.stream_type = device->stream_type;
    request_info.device_info.delayed_focus_allow = device->allow_delay;
    request_info.focus_changed_listener = device->focus_changed_listener;
    request_info.ext_policy = device->ext_policy;

    ret = app_audio_request_focus(&request_info);

    TRACE(0, "local_audio_request ret %d", ret);
    TRACE(0, "start_play_immediately_when_enter_local_mode %d", local_audio_player_config.start_play_immediately_when_enter_local_mode);
    if (ret == AUDIOFOCUS_REQUEST_GRANTED)
    {
        if (local_audio_player_config.start_play_immediately_when_enter_local_mode == true)
        {
            app_sysfreq_req(APP_SYSFREQ_USER_LOCAL_PLAY, APP_SYSFREQ_208M);
            request_info.focus_changed_listener(device->dev_id, device->stream_type, ret);
            device->local_player_state = LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING;
        }
        else
        {
            device->audio_focus_state = AUDIOFOCUS_GAIN;
            device->local_player_state = LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY;
        }
    }
    return ret;
}

void app_local_audio_abandon_audio_focus(LOCAL_AUDIO_SOURCE_DEVICE_T *device)
{
    audio_focus_req_info_t removed_fouces;

    memcpy((uint8_t*)&removed_fouces.device_info.device_addr, (void*)&(device->addr), sizeof(local_audio_addr_t));
    removed_fouces.device_info.device_idx = device->dev_id;
    removed_fouces.device_info.audio_type = device->audio_type;
    removed_fouces.device_info.stream_type = device->stream_type;
    removed_fouces.focus_changed_listener = device->focus_changed_listener;
    removed_fouces.ext_policy = device->ext_policy;
    device->focus_changed_listener(device->dev_id, device->stream_type, AUDIOFOCUS_LOSS);
    app_audio_abandon_focus(&removed_fouces);
}

void app_local_audio_set_audio_focus(LOCAL_AUDIO_SOURCE_DEVICE_T* device, int8_t state)
{
    if (device)
    {
        device->audio_focus_state = state;
    }
    else
    {
        TRACE(0, "device NULL");
    }
}

void app_local_audio_enter_local_mode(void)
{
    LOCAL_AUDIO_SOURCE_DEVICE_T* device = app_local_audio_get_local_audio_obj();
    if (device->local_player_state == LOCAL_AUDIO_STATE_ENTERRING
        || device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY
        || device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING)
    {
        TRACE(0, "local is playing req repeatly");
        return;
    }

    audio_focus_req_info_t* top_focus =  app_audio_focus_ctrl_stack_top();

    if (top_focus != NULL && top_focus->device_info.stream_type == USAGE_CALL)
    {
        TRACE(0, "d(%d) CALL going, cant enter mp3 mode", top_focus->device_info.device_idx);
        return;
    }

    if (app_local_audio_request_audio_focus(device) == AUDIOFOCUS_REQUEST_GRANTED)
    {
        TRACE(0, "local req play success");
    }

    return;
}

void app_local_audio_exit_local_mode(void)
{
    LOCAL_AUDIO_SOURCE_DEVICE_T* device = app_local_audio_get_local_audio_obj();

    app_local_audio_abandon_audio_focus(device);
    app_local_audio_set_audio_focus(device, AUDIOFOCUS_NONE);
    device->local_player_state = LOCAL_AUDIO_STATE_IDLE;
    return;
}

void app_local_audio_request_to_stop_and_exit_local_mode(void)
{
    TRACE(0, "app_local_audio_stop_and_exit start");
    LOCAL_AUDIO_SOURCE_DEVICE_T* device = app_local_audio_get_local_audio_obj();
    if (device->audio_focus_state == AUDIOFOCUS_NONE)
    {
        TRACE(0, "LOCAL already stop or pause");
        return;
    }
    device->audio_close_mode = LOCAL_AUDIO_STOP_MODE;
    app_local_audio_abandon_audio_focus(device);
    app_local_audio_set_audio_focus(device, AUDIOFOCUS_NONE);
    device->local_player_state = LOCAL_AUDIO_STATE_IDLE;
}

void app_local_audio_request_to_pause_and_exit_local_mode(void)
{
    TRACE(0, "app_local_audio_pause_and_exit start");
    LOCAL_AUDIO_SOURCE_DEVICE_T* device = app_local_audio_get_local_audio_obj();
    if (device->audio_focus_state == AUDIOFOCUS_NONE)
    {
        TRACE(0, "LOCAL already stop or pause");
        return;
    }
    device->audio_close_mode = LOCAL_AUDIO_PAUSE_MODE;
    app_local_audio_abandon_audio_focus(device);
    app_local_audio_set_audio_focus(device, AUDIOFOCUS_NONE);
    device->local_player_state = LOCAL_AUDIO_STATE_IDLE;
}

void app_local_audio_play_song(void)
{
    audio_focus_req_info_t* top_focus =  app_audio_focus_ctrl_stack_top();
    LOCAL_AUDIO_SOURCE_DEVICE_T *device = app_local_audio_get_local_audio_obj();

    if (top_focus && top_focus->device_info.audio_type != AUDIO_TYPE_LOCAL_AUDIO)
    {
        TRACE(0, "app_local_audio_play_song curr not local %d %d", top_focus->device_info.audio_type, top_focus->device_info.device_idx);
        return ;
    }

    TRACE(0, "app_local_audio_play_song start %d", device->local_player_state);
    if (device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY)
    {
        app_sysfreq_req(APP_SYSFREQ_USER_LOCAL_PLAY, APP_SYSFREQ_208M);
        if (device->player_action.play)
        {
            device->player_action.play(device->dev_id, AUDIO_STREAM_MUSIC);
        }
        device->local_player_state = LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING;
    }
    else
    {
        TRACE(0, "cant play_song now");
    }
}

void app_local_audio_play_next_song(void)
{
    LOCAL_AUDIO_SOURCE_DEVICE_T *device = app_local_audio_get_local_audio_obj();
    TRACE(0, "app_local_audio_play_next_song start %d", device->local_player_state);
    if (device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING
        || device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY)
    {
        if (device->player_action.play_next)
        {
            device->player_action.play_next();
        }
    }
    else
    {
        TRACE(0, "cant play_next_song now");
    }
}

void app_local_audio_play_prev_song(void)
{
    LOCAL_AUDIO_SOURCE_DEVICE_T *device = app_local_audio_get_local_audio_obj();
    TRACE(0, "app_local_audio_play_prev_song start %d", device->local_player_state);
    if (device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING
        || device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY)
    {
        if (device->player_action.play_prev)
        {
            device->player_action.play_prev();
        }
    }
    else
    {
        TRACE(0, "cant play_prev_song now");
    }
}

void app_local_audio_pause_song_without_exit_local_mode(void)
{
    LOCAL_AUDIO_SOURCE_DEVICE_T *device = app_local_audio_get_local_audio_obj();
    TRACE(0, "app_local_audio_pause_song_no_exit start %d", device->local_player_state);
    device->audio_close_mode = LOCAL_AUDIO_PAUSE_MODE;
    if (device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING)
    {
        if (device->player_action.pause)
        {
            device->player_action.pause(device->dev_id, AUDIO_STREAM_MUSIC);
        }
        device->local_player_state = LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY;
    }
    else
    {
        TRACE(0, "cant pause now");
    }
}

void app_local_audio_stop_song_without_exit_local_mode(void)
{
    LOCAL_AUDIO_SOURCE_DEVICE_T *device = app_local_audio_get_local_audio_obj();
    TRACE(0, "app_local_audio_stop_song_no_exit start %d", device->local_player_state);
    device->audio_close_mode = LOCAL_AUDIO_STOP_MODE;
    if (device->local_player_state == LOCAL_AUDIO_STATE_ENTERED_AND_PLAYING)
    {
        if (device->player_action.stop)
        {
            device->player_action.stop(device->dev_id, AUDIO_STREAM_MUSIC);
        }
        device->local_player_state = LOCAL_AUDIO_STATE_ENTERED_AND_NOT_PLAY;
    }
    else
    {
        TRACE(0, "cant stop now");
    }

}

#endif // LOCAL_AUDIO_SUPPORT