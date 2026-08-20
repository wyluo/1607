/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author wangzhuli
 * @date 2023.02.15         v1.0
 *
 ****************************************************************************/
#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
#include "Sound.h"
#include "SoundSmBis.h"
#include "SoundAdaptor.h"
#include "bthost_logger.h"
#include "SoundApiInternal.h"
#include "app_audio_active_device_manager.h"
#include "app_audio_control.h"
#include "app_audio_bt_device.h"
#include "app_audio_focus_control.h"
#include "audio_player_adapter.h"
#include "app_bt_media_manager.h"
#include "app_bt_stream.h"
#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"
#include "bt_svc_lea_bc_sink_api.h"
#include "bt_service.h"
#ifdef LOCAL_AUDIO_SUPPORT
#include "app_local_audio_stream_handler.h"
#endif

#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
#include "usb_audio_app.h"
#endif

soundSmBisCallback userCallback = {0};

void saRegBisUserCallback(soundSmBisCallback func)
{
    userCallback = func;
}

static void saBisGetBtsvcInfo(soundSmBisBtsvcInfo *info)
{
    ///soundSmBisBtsvcInfo bis_info = {0};
    bt_svc_lea_bc_src_get_info_t src_bis_info = {0};
    bt_svc_lea_bc_sink_get_info_t sink_bis_info = {0};

    bt_svc_lea_bc_src_get_info(&src_bis_info);
    bt_svc_lea_bc_sink_get_info(&sink_bis_info);

    if(info)
    {
        if(src_bis_info.state != BT_SVC_LEA_BC_SRC_STATE_CLOSE)
        {
            info->state = src_bis_info.state;
            info->role = SOUND_BC_ROLE_SRC;
            info->input_type = src_bis_info.input_type;
        }
        else if(sink_bis_info.state != BT_SVC_LEA_BC_SINK_STATE_CLOSE)
        {
            info->state = sink_bis_info.state;
            info->role = SOUND_BC_ROLE_SINK;
        }
        else
        {
             LOG_I("BIS:info NULL no active mode");
        }
    }
}

static SoundInputAudioType audio_input_info = {0};

SoundInputAudioType *saBisGetAudioType(void)
{
    return &audio_input_info;
}

void saBisSetInputStreamType(uint8_t type, bool state)
{
    SoundInputAudioType * audio_info = saBisGetAudioType();

    LOG_I("%s: type %d, state %d", __func__, type, state);
    switch (type)
    {
        case BT_SVC_AUD_PATH_LINEIN:
            audio_info->LineinState = state;
            break;
        case BT_SVC_AUD_PATH_USB:
            audio_info->UsbState = state;
            break;
        case BT_SVC_AUD_PATH_A2DP:
            audio_info->A2dpState = state;
            break;
        case BT_SVC_AUD_PATH_SMF:
            audio_info->SmfState = state;
            break;
        default:
            break;
    }

    if (audio_info->A2dpState)
    {
        audio_info->AudioType = BT_SVC_AUD_PATH_A2DP;
        return;
    }

    if (audio_info->SmfState)
    {
        audio_info->AudioType = BT_SVC_AUD_PATH_SMF;
        return;
    }

    if (audio_info->UsbState)
    {
        audio_info->AudioType = BT_SVC_AUD_PATH_USB;
        return;
    }

    if (audio_info->LineinState)
    {
        audio_info->AudioType = BT_SVC_AUD_PATH_LINEIN;
        return;
    }
    audio_info->AudioType = BT_SVC_AUD_PATH_A2DP;
}

void saBisLineinStreamOnoff(bool open)
{
    if (open)
    {
        LOG_D("BIS:bis linein stream start");
        soundEventEntry(SoundEvStaLineinStart);
    }
    else
    {
        LOG_D("BIS:bis linein stream stop");
        soundEventEntry(SoundEvStaLineinStop);
    }
}

void saBisSmfStreamOnoff(SmfStreamState state)
{
    LOG_I("BIS: Smf state %d", state);
    if (state == SmfStreamPlay)
    {
        LOG_D("BIS:bis smf stream start");
        soundEventEntry(SoundEvStaSmfStart);
    }
    else if (state == SmfStreamPause)
    {
        LOG_D("BIS:bis smf stream pause");
        soundEventEntry(SoundEvStaSmfPause);
    }
    else if (state == SmfStreamStop)
    {
        LOG_D("BIS:bis smf stream stop");
        soundEventEntry(SoundEvStaSmfStop);
    }
    else
    {
        LOG_D("BIS:unkown Smf state");
    }
}

void saBisUsbAudioStreamOnoff(bool open)
{
    if (open)
    {
        LOG_D("BIS:bis Usb audio stream start");
        soundEventEntry(SoundEvStaUsbAudioStart);
    }
    else
    {
        LOG_D("BIS:bis Usb audio stream stop");
        soundEventEntry(SoundEvStaUsbAudioStop);
    }
}

static void saBisbisEventHandlerCallback(uint8_t event_type, uint8_t *param, uint8_t param_len)
{
    LOG_I("BIS:bis stream state changed %d", event_type);
    soundSmBisBtsvcInfo bis_info;
    saBisGetBtsvcInfo(&bis_info);
    switch (event_type)
    {
        case BT_SVC_LEA_BC_SRC_EVENT_STREAM_START:
            soundEventEntry(SoundEvStaStreamStart);
            if (userCallback.bisStreamStateChangeFunc)
            {
                userCallback.bisStreamStateChangeFunc(true, bis_info.role);
            }
            LOG_D("BIS:bis stream state start");
            break;
        case BT_SVC_LEA_BC_SRC_EVENT_STREAM_STOP:
            soundEventEntry(SoundEvStaSrcStreamStop);
            if (userCallback.bisStreamStateChangeFunc)
            {
                userCallback.bisStreamStateChangeFunc(false, bis_info.role);
            }
            LOG_D("BIS:bis src stream state stop");
            break;
        case BT_SVC_LEA_BC_SINK_EVENT_STREAM_STOP:
            soundEventEntry(SoundEvStaSinkStreamStop);
            if (userCallback.bisStreamStateChangeFunc)
            {
                userCallback.bisStreamStateChangeFunc(false, bis_info.role);
            }
            LOG_D("BIS:bis sink stream state stop");
            break;
        case BT_SVC_LEA_BC_SINK_EVENT_SINK_ADV_DATA_MANUFACTURER:
            if (userCallback.bisSinkReceiveMfrsDataFunc)
            {
                userCallback.bisSinkReceiveMfrsDataFunc(param, param_len);
            }
            LOG_D("BIS:bis stream sink user data");
            break;
        default:
            break;
    }
}

static void saBisSrcEventHandlerCallback(bt_svc_lea_bc_src_event_t* event_type)
{
    saBisbisEventHandlerCallback(event_type->event_type, NULL, 0);
}

static void saBisSinkEventHandlerCallback(bt_svc_lea_bc_sink_event_t *event_type)
{
    if (event_type->event_type == BT_SVC_LEA_BC_SINK_EVENT_SINK_ADV_DATA_MANUFACTURER)
    {
        saBisbisEventHandlerCallback(event_type->event_type,
            event_type->param.adv_manu_data.data, event_type->param.adv_manu_data.data_len);
    }
    else
    {
        saBisbisEventHandlerCallback(event_type->event_type, NULL, 0);
    }
}

static void saBisSrcOpen()
{
    uint8_t result = BT_SVC_ERROR_NO;
    bt_svc_lea_bc_src_param_t tran_param = {0};

    uint8_t bis_tran_broadcast_id[3] = {1,2,3};
    uint8_t bis_tran_broadcast_key[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};

    tran_param.input_type = audio_input_info.AudioType;
    tran_param.input_mode = BT_SVC_LEA_BC_SRC_PLAY_MONO;
    tran_param.encrypt_enable = 1;
    memcpy(tran_param.broadcast_id, bis_tran_broadcast_id, 3);
    memcpy(tran_param.encrypt_key, bis_tran_broadcast_key, sizeof(tran_param.encrypt_key));
    tran_param.event_callback = saBisSrcEventHandlerCallback;

    if(userCallback.bisSetParamFunc)
    {
        SoundBisParam param = {0};

        userCallback.bisSetParamFunc(&param);

        if (!(param.broadcast_id[0]
            || param.broadcast_id[1]
            || param.broadcast_id[2]))
        {
             LOG_I("BIS:broadcast_id is invalid,Source Open Fail!!!");
             return;
        }

        memcpy(tran_param.broadcast_id, param.broadcast_id, 3);
        if (param.encrypt_enable)
        {
            tran_param.encrypt_enable =true;
            memcpy(tran_param.encrypt_key, param.encrypt_key, sizeof(tran_param.encrypt_key));
        }
        else
        {
            tran_param.encrypt_enable =false;
            memset(tran_param.encrypt_key, 0, 16);
        }

        tran_param.adv_mfrs_data_len = param.adv_mfrs_data_len;
        tran_param.adv_mfrs_data     = param.adv_mfrs_data;
        tran_param.bcast_name        = param.bcast_name;
        tran_param.company_id        = param.company_id;
        LOG_D("BIS:custom reconfig source param");
    }

    result = bt_svc_lea_bc_src_open(&tran_param);
    if(!result)
    {
        LOG_D("BIS:Source open success");
    }
    else
    {
        LOG_I("BIS:Source open fail,reson code:%d", result);
    }
}

static void saBisSrcClose()
{
    bt_svc_lea_bc_src_close();
    LOG_I("BIS:Source Close");
}

static void saBisSinkOpen()
{
    uint8_t result = BT_SVC_ERROR_NO;
    bt_svc_lea_bc_sink_param_t tran_param = {0};
    uint8_t bis_tran_broadcast_id[3] = {1,2,3};
    uint8_t bis_tran_broadcast_key[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};

    tran_param.ch_bf = 3;
    memcpy(tran_param.broadcast_id, bis_tran_broadcast_id, 3);
    memcpy(tran_param.encrypt_key, bis_tran_broadcast_key, sizeof(tran_param.encrypt_key));
    tran_param.sync_policy = BT_SVC_LEA_BC_SINK_SYNC_POLICY_BCAST_ID;
    tran_param.event_callback = saBisSinkEventHandlerCallback;

    if(userCallback.bisSetParamFunc)
    {
        SoundBisParam param = {0};

        userCallback.bisSetParamFunc(&param);

        if (!(param.broadcast_id[0]
            || param.broadcast_id[1]
            || param.broadcast_id[2]))
        {
             LOG_I("BIS:broadcast_id is invalid, Sink Open Fail!!!");
             return;
        }

        memcpy(tran_param.broadcast_id, param.broadcast_id, 3);
        if (param.encrypt_enable)
        {
            memcpy(tran_param.encrypt_key, param.encrypt_key, sizeof(tran_param.encrypt_key));
        }
        else
        {
            memset(tran_param.encrypt_key, 0, 16);
        }
        tran_param.bcast_name        = param.bcast_name;
        tran_param.company_id        = param.company_id;
        tran_param.sync_policy       = param.sync_policy;
        LOG_D("BIS:custom reconfig sink param");
    }

    result = bt_svc_lea_bc_sink_open(&tran_param);
    if (!result)
    {
        LOG_D("BIS:sink open success");
    }
    else
    {
        LOG_I("BIS:sink open fail,reson code:%d", result);
    }
}

static void saBisSinkClose()
{
    bt_svc_lea_bc_sink_close();
    LOG_I("BIS:mode Sink Close");
}

static void saBtStreamPlay()
{
    soundSmBisBtsvcInfo bis_info;
    uint8_t device_id = bes_bt_me_select_device(BT_SELECT_CURR_PLAYING_A2DP);
    saBisGetBtsvcInfo(&bis_info);
    uint8_t input_type = bis_info.input_type;

    if (device_id == BT_DEVICE_INVALID_ID)
    {
        LOG_I("BIS:(d%d) not in playing status", device_id);
        return;
    }

    LOG_I("BIS: saBtStreamPlay input_type:%d", input_type);
    Audio_device_t audio_device;
    audio_device.audio_device.device_id = device_id;
    if ((input_type == BT_SVC_AUD_PATH_LINEIN) ||
                (input_type == BT_SVC_AUD_PATH_USB) ||
                (input_type == BT_SVC_AUD_PATH_SMF))
    {
        audio_device.audio_device.device_type = AUDIO_TYPE_LOCAL_AUDIO;
    }
    else
    {
        audio_device.audio_device.device_type = AUDIO_TYPE_BT;
    }
    audio_device.aud_id = MAX_RECORD_NUM;
    audio_player_play(AUDIO_STREAM_MUSIC, &audio_device);
    LOG_D("BIS:stream play");
}

static void saBtStreamStop()
{
    soundSmBisBtsvcInfo bis_info;
    uint8_t device_id = bes_bt_me_select_device(BT_SELECT_CURR_PLAYING_A2DP);
    saBisGetBtsvcInfo(&bis_info);
    uint8_t input_type = bis_info.input_type;
    if (device_id == BT_DEVICE_INVALID_ID)
    {
        LOG_I("BIS:(d%d) not in playing status", device_id);
        return;
    }
    Audio_device_t audio_device;
    audio_device.audio_device.device_id = device_id;
    if ((input_type == BT_SVC_AUD_PATH_LINEIN) ||
                (input_type == BT_SVC_AUD_PATH_USB) ||
                (input_type == BT_SVC_AUD_PATH_SMF))
    {
        audio_device.audio_device.device_type = AUDIO_TYPE_LOCAL_AUDIO;
    }
    else
    {
        audio_device.audio_device.device_type = AUDIO_TYPE_BT;
    }
    audio_device.aud_id = MAX_RECORD_NUM;
    audio_player_playback_stop(AUDIO_STREAM_MUSIC, &audio_device);
    LOG_I("BIS:stream stop");
}

#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
void saUsbAudioPlaybackStopCallback()
{
    LOG_D("%s", __func__);
    // switch BIS src and resume usb audio
}

static void saUsbAduioStreamStart()
{
    LOG_D("%s", __func__);
    usb_audio_allow_codec_playback();
}

static void saUsbAduioStreamStop()
{
    LOG_D("%s", __func__);
    usb_audio_disallow_codec_playback(saUsbAudioPlaybackStopCallback);
}
#endif

static void saBisSrcAudioStreamStart(uint8_t input_type)
{
    soundSmBisBtsvcInfo bis_info;
    saBisGetBtsvcInfo(&bis_info);

    LOG_I("BIS: Src audio stream start input_type:%d ,role:%d", input_type, bis_info.role);
    if (bis_info.role == SOUND_BC_ROLE_SRC)
    {
        switch (input_type)
        {
            case BT_SVC_AUD_PATH_A2DP:
                saBtStreamPlay();
                break;
            case BT_SVC_AUD_PATH_LINEIN:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
                saBisSetInputStreamType(BT_SVC_AUD_PATH_LINEIN, true);
                bt_svc_lea_bc_src_stream(true);
#endif
                break;
            case BT_SVC_AUD_PATH_SMF:
#ifdef LOCAL_AUDIO_SUPPORT
                saBisSetInputStreamType(BT_SVC_AUD_PATH_SMF, true);
                app_local_audio_play_song();
                osDelay(500);
                bt_svc_lea_bc_src_stream(true);
#endif
                break;
            case BT_SVC_AUD_PATH_USB:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
                saBisSetInputStreamType(BT_SVC_AUD_PATH_USB, true);
                saUsbAduioStreamStart();
#endif
                break;
            default:
                break;
        }
    }
}


void saBisSinkEnterSource(uint8_t input_type)
{
    soundSmBisBtsvcInfo bis_info;

    saBisGetBtsvcInfo(&bis_info);
    if (bis_info.role == SOUND_BC_ROLE_SINK)
    {
        LOG_I("BIS:input_type:%d Bis Sink tranfer Source", input_type);
        switch (input_type)
        {
            case BT_SVC_AUD_PATH_A2DP:
                saBisSinkClose();
                saBtStreamStop(); //avoid local a2dp play for gap of bis src/sink transfer
                saBisSetInputStreamType(BT_SVC_AUD_PATH_A2DP, true);
                saBisSrcOpen();
                saBtStreamPlay();
                break;
            case BT_SVC_AUD_PATH_LINEIN:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
                saBisSinkClose();
                saBisSetInputStreamType(BT_SVC_AUD_PATH_LINEIN, true);
                saBisSrcOpen();
                bt_svc_lea_bc_src_stream(true);
#endif
                break;
            case BT_SVC_AUD_PATH_SMF:
#ifdef LOCAL_AUDIO_SUPPORT
                saBisSinkClose();
                saBisSetInputStreamType(BT_SVC_AUD_PATH_SMF, true);
                saBisSrcOpen();
                app_local_audio_play_song();
                osDelay(500);
                bt_svc_lea_bc_src_stream(true);
#endif
                break;
            case BT_SVC_AUD_PATH_USB:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
                saBisSinkClose();
                saBisSetInputStreamType(BT_SVC_AUD_PATH_USB, true);
                saBisSrcOpen();
                osDelay(100);
                saUsbAduioStreamStart();
#endif
                break;
            default:
                break;
        }
    }
}

POSSIBLY_UNUSED static void saBisSourceEnterSink()
{
    soundSmBisBtsvcInfo bis_info;
    saBisGetBtsvcInfo(&bis_info);
    uint8_t input_type = bis_info.input_type;

    LOG_I("BIS: mode enter sink strean type:%d", input_type);
    if (bis_info.role == SOUND_BC_ROLE_SRC)
    {
        switch (input_type) 
        {
            case BT_SVC_AUD_PATH_A2DP:
                saBisSetInputStreamType(BT_SVC_AUD_PATH_A2DP, false);
                saBisSrcClose();
                osDelay(60);
                saBisSinkOpen();
                break;
            case BT_SVC_AUD_PATH_LINEIN:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
                saBisSetInputStreamType(BT_SVC_AUD_PATH_LINEIN, false);
                bt_svc_lea_bc_src_stream(false);
                saBisSrcClose();
                osDelay(60);
                saBisSinkOpen();
#endif
                break;
            case BT_SVC_AUD_PATH_SMF:
#ifdef LOCAL_AUDIO_SUPPORT
                saBisSetInputStreamType(BT_SVC_AUD_PATH_SMF, false);
                bt_svc_lea_bc_src_stream(false);
                saBisSrcClose();
                osDelay(60);
                saBisSinkOpen();
#endif
                break;
            case BT_SVC_AUD_PATH_USB:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
                saBisSetInputStreamType(BT_SVC_AUD_PATH_USB, false);
                saUsbAduioStreamStop();
                saBisSrcClose();
                osDelay(60);
                saBisSinkOpen();
#endif
                break;
            default:
                break;
        }
        LOG_D("BIS:mode Sink open");
    }
}

static void saBisModeSwitch()
{
    uint8_t input_type = BT_SVC_AUD_PATH_UNKONW;

    if (userCallback.bisGetInputMediaTypeFunc)
    {
        input_type = userCallback.bisGetInputMediaTypeFunc();
    }

    audio_input_info.AudioType = input_type;
    LOG_I("BIS:saBisModeSwitch input_type %d", input_type);

    switch (input_type) {
        case BT_SVC_AUD_PATH_A2DP:
            if (app_audio_adm_get_music_stream_device() != NULL)
            {
                saBtStreamStop();
                saBisSetInputStreamType(BT_SVC_AUD_PATH_A2DP, true);
                saBisSrcOpen();
                LOG_D("BIS:bt audio is active, enter source mode");
                saBtStreamPlay();
            }
            else
            {
                saBisSinkOpen();
                LOG_D("BIS:audio isn't active, enter sink mode");
            }
            break;
        case BT_SVC_AUD_PATH_LINEIN:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
            app_audio_manager_sendrequest(APP_BT_STREAM_MANAGER_STOP, BT_STREAM_LINEIN, BT_DEVICE_ID_1, 0);
            saBisSetInputStreamType(BT_SVC_AUD_PATH_LINEIN, true);
            saBisSrcOpen();
            bt_svc_lea_bc_src_stream(true);
            LOG_D("BIS:linein audio is active, enter source mode");
#endif
            break;
        case BT_SVC_AUD_PATH_USB:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
            saUsbAduioStreamStop();
            osDelay(100);
            saBisSetInputStreamType(BT_SVC_AUD_PATH_USB, true);
            saBisSrcOpen();
            saUsbAduioStreamStart();
#endif
            break;
        case BT_SVC_AUD_PATH_SMF:
#ifdef LOCAL_AUDIO_SUPPORT
            app_local_audio_pause_song_without_exit_local_mode();
            saBisSetInputStreamType(BT_SVC_AUD_PATH_SMF, true);
            saBisSrcOpen();
            osDelay(100);
            app_local_audio_play_song();
            osDelay(800);
            bt_svc_lea_bc_src_stream(true);
            LOG_D("BIS:smf audio is active, enter source mode");
#endif
            break;
        default:
            saBisSinkOpen();
            LOG_D("BIS:audio isn't active, enter sink mode");
            break;
    }
}

uint8_t incoming_audio_type = BT_SVC_AUD_PATH_UNKONW;

static void saBisExitRecoverStream(bool exiting)
{   
    soundSmBisBtsvcInfo bis_info;
    audio_focus_req_info_t* focus = app_audio_get_curr_audio_focus();
    saBisGetBtsvcInfo(&bis_info);
    uint8_t input_type = bis_info.input_type;

    if (bis_info.role == SOUND_BC_ROLE_SRC && (incoming_audio_type == BT_SVC_AUD_PATH_UNKONW))
    {
        saBisSrcClose();
    }

    LOG_I("BIS:Bis Exit,input stream:%d, exiting:%d, role:%d", input_type, exiting, bis_info.role);
    if(exiting)
    {

        switch (input_type) 
        {
            case BT_SVC_AUD_PATH_A2DP:
                saBisSetInputStreamType(BT_SVC_AUD_PATH_A2DP, false);
                app_audio_notify_focus_changed(focus, AUDIOFOCUS_GAIN);
                LOG_D("BIS:Bis Exit Recover a2dp audio");
                break;
            case BT_SVC_AUD_PATH_LINEIN:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
                saBisSetInputStreamType(BT_SVC_AUD_PATH_LINEIN, false);
                app_audio_manager_sendrequest(APP_BT_STREAM_MANAGER_START, BT_STREAM_LINEIN, BT_DEVICE_ID_1, 0);
                LOG_D("BIS:Bis Exit Recover linein audio");
#endif
                break;
            case BT_SVC_AUD_PATH_SMF:
#ifdef LOCAL_AUDIO_SUPPORT
                saBisSetInputStreamType(BT_SVC_AUD_PATH_SMF, false);
                app_local_audio_pause_song_without_exit_local_mode();
                app_local_audio_play_song();
                LOG_D("BIS:Bis Exit Recover smf audio");
#endif
                break;
            case BT_SVC_AUD_PATH_USB:
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
                saBisSetInputStreamType(BT_SVC_AUD_PATH_USB, false);
                saUsbAduioStreamStart();
#endif
                break;
            default:
                LOG_D("BIS:Unkown stream type");
                break;
        }
    }
}

static bool saBisReset()
{
    soundSmBisBtsvcInfo bis_info={0};
    audio_focus_req_info_t* focus = app_audio_get_curr_audio_focus();

    saBisGetBtsvcInfo(&bis_info);
    uint8_t input_type = bis_info.input_type;

    if (bis_info.state != BT_SVC_LEA_BC_SRC_STATE_CLOSE)
    {
        if (bis_info.role == SOUND_BC_ROLE_SRC)
        {
            switch (input_type) 
            {
                case BT_SVC_AUD_PATH_A2DP:
                    if (app_audio_adm_get_music_stream_device() != NULL)
                    {
                        if (focus)
                        {
                            app_audio_notify_focus_changed(focus, AUDIOFOCUS_LOSS_TRANSIENT);
                            LOG_D("BIS:mode reset fail wait for Src close");
                        }
                        return false;
                    }
                    else
                    {
                        saBisSrcClose();
                        return true;
                    }
                case BT_SVC_AUD_PATH_LINEIN:
#ifdef BLE_BIS_TRAN_INPUT_LINEIN
                    saBisSetInputStreamType(BT_SVC_AUD_PATH_LINEIN, false);
                    bt_svc_lea_bc_src_stream(false);
#endif
                    return false;
                case BT_SVC_AUD_PATH_SMF:
#ifdef LOCAL_AUDIO_SUPPORT
                    saBisSetInputStreamType(BT_SVC_AUD_PATH_SMF, false);
                    bt_svc_lea_bc_src_stream(false);
#endif
                    return false;
                case BT_SVC_AUD_PATH_USB:
#ifdef BLE_BIS_TRAN_INPUT_USB
                    saBisSetInputStreamType(BT_SVC_AUD_PATH_USB, false);
                    saUsbAduioStreamStop();
#endif
                    return false;
                default:
                    return false;
            }

        }
        else if (bis_info.role == SOUND_BC_ROLE_SINK)
        {
            saBisSinkClose();
            LOG_D("BIS:Sink close reset success");
            return true;
        }
        else
        {
            LOG_D("BIS:mode reset fail check role");
            return false;
        }
    }
    LOG_I("BIS:state is close");
    return true;
}

SoundSmBis::SoundSmBis()
{
    LOG_I("BIS:Init");
}

SoundSmBis::~SoundSmBis()
{
}

void SoundSmBis::eventHandle(SoundEvtPkt &pkt)
{
    soundSmBisBtsvcInfo bis_info;
    saBisGetBtsvcInfo(&bis_info);
    uint8_t input_type = bis_info.input_type;
    LOG_I("BIS:on event %s input_type %d", AppSound::event2str(pkt), input_type);

    switch (pkt.evt) {
        case SoundEvBtEnable:
            saBtEnable();
            break;
        case SoundEvBtPairing:
            saBtPairing();
            break;
        case SoundEvBtDisable:
            saBtDisable();
            break;
        case SoundEvSmSubComplete:
            LOG_I("BIS:ext event=[%s]", soundEvt2str(pkt.data.extEvt));
            soundComplete(pkt.data.extEvt);
            break;
        case SoundEvStaA2dpStream:
            if ((BT_SVC_AUD_PATH_A2DP != input_type) && (BT_SVC_AUD_PATH_UNKONW != input_type))
            {
                incoming_audio_type = BT_SVC_AUD_PATH_A2DP;
                LOG_D("BIS:Bt A2dp coming");
            }
            saBisSinkEnterSource(BT_SVC_AUD_PATH_A2DP);
            break;
#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
        case SoundEvStaLineinStart:
            if ((BT_SVC_AUD_PATH_LINEIN != input_type) && (BT_SVC_AUD_PATH_UNKONW != input_type))
            {
                incoming_audio_type = BT_SVC_AUD_PATH_LINEIN;
                LOG_D("BIS:Line in coming");

            }
            saBisSinkEnterSource(BT_SVC_AUD_PATH_LINEIN);
            if (SOUND_BC_ROLE_SRC == bis_info.role)
            {
                if(BT_SVC_AUD_PATH_SMF == input_type)
                {
#ifdef LOCAL_AUDIO_SUPPORT
                    app_local_audio_stop_song_without_exit_local_mode();
                    bt_svc_lea_bc_src_stream(false);
#endif
                }
                else if(BT_SVC_AUD_PATH_A2DP == input_type)
                {
                    saBtStreamStop();
                }
            }
            break;
        case SoundEvStaLineinStop:
            saBisSetInputStreamType(BT_SVC_AUD_PATH_LINEIN, false);
            bt_svc_lea_bc_src_stream(false);
            break;
#endif
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
        case SoundEvStaUsbAudioStart:
            saBisSinkEnterSource(BT_SVC_AUD_PATH_USB);
            break;
        case SoundEvStaUsbAudioStop:
            saBisSetInputStreamType(BT_SVC_AUD_PATH_USB, false);
            saUsbAduioStreamStop();
            break;
#endif
        case SoundEvStaA2dpClosed:
            //saBisSourceEnterSink();
            break;
        case SoundEvStaStreamStart:
            /* stash current access mode for streaming performance */
            if ((BT_SVC_AUD_PATH_A2DP == input_type) && (SOUND_BC_ROLE_SRC == bis_info.role))
            {
                if(!accessModeStashed)
                {
                    accessModeStashed = saBtStashAccessMode();
                }
            }
            break;
        case SoundEvStaA2dpClosedAudio:
            saBisSetInputStreamType(BT_SVC_AUD_PATH_A2DP, false);
            //saBisSourceEnterSink();
            break;
#ifdef LOCAL_AUDIO_SUPPORT
        case SoundEvStaSmfStart:
            if ((BT_SVC_AUD_PATH_SMF != input_type) && (BT_SVC_AUD_PATH_UNKONW != input_type))
            {
                incoming_audio_type = BT_SVC_AUD_PATH_SMF;
                LOG_D("BIS:SMF in coming");
            }
            saBisSinkEnterSource(BT_SVC_AUD_PATH_SMF);
            if (SOUND_BC_ROLE_SRC == bis_info.role)
            {
                if(BT_SVC_AUD_PATH_LINEIN == input_type)
                {
#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
                    bt_svc_lea_bc_src_stream(false);
#endif
                }
                else if(BT_SVC_AUD_PATH_A2DP == input_type)
                {
                    saBtStreamStop();
                }
            }
            break;
        case SoundEvStaSmfPause:
            saBisSetInputStreamType(BT_SVC_AUD_PATH_SMF, false);
            app_local_audio_pause_song_without_exit_local_mode();
            bt_svc_lea_bc_src_stream(false);
            break;
        case SoundEvStaSmfStop:
            saBisSetInputStreamType(BT_SVC_AUD_PATH_SMF, false);
            app_local_audio_stop_song_without_exit_local_mode();
            bt_svc_lea_bc_src_stream(false);
            break;
#endif
        case SoundEvStaSrcStreamStop:
            /* recover access mode for streaming stop */
            if ((BT_SVC_AUD_PATH_A2DP == input_type) && (SOUND_BC_ROLE_SRC == bis_info.role))
            {
                if (accessModeStashed) {
                    accessModeStashed = false;
                    saBtPopAccessMode();
                }
            }

            saBisExitRecoverStream(exiting);

            if (exiting)
            {
                exiting = false;
                if (exitDoneReport && parent)
                {
                    exitDoneReport(parent, 0);
                }
                LOG_D("BIS:Exiting Src close");
                break;
            }
            else
            {
                LOG_I("BIS:src input type change :%d", incoming_audio_type);
                if (incoming_audio_type != BT_SVC_AUD_PATH_UNKONW)
                {
                    if (BT_SVC_AUD_PATH_LINEIN == input_type)
                    {
                        saBisSetInputStreamType(BT_SVC_AUD_PATH_LINEIN, false);
                        saBisSrcClose();
                        saBisSetInputStreamType(incoming_audio_type, true);
                    }
                    else if (BT_SVC_AUD_PATH_SMF == input_type)
                    {
                        saBisSetInputStreamType(BT_SVC_AUD_PATH_SMF, false);
                        saBisSrcClose();
                        saBisSetInputStreamType(incoming_audio_type, true);
                    }
                    else if (BT_SVC_AUD_PATH_A2DP == input_type)
                    {
                        saBisSetInputStreamType(BT_SVC_AUD_PATH_A2DP, false);
                        saBisSrcClose();
                        saBisSetInputStreamType(incoming_audio_type, true);
                    }
                    osDelay(800);
                    saBisSrcOpen();
                    saBisSrcAudioStreamStart(incoming_audio_type);
                    incoming_audio_type = BT_SVC_AUD_PATH_UNKONW;
                    LOG_D("BIS:bt a2dp audio play");
                }
                else
                {
                    LOG_D("BIS:Src -> Sink");
                    osDelay(60);
                    saBisSinkOpen();
                }
                break;
            }
        default:
            break;
    }
}

SoundBisRole SoundSmBis::getCurrRole()
{
    soundSmBisBtsvcInfo bis_info;
    saBisGetBtsvcInfo(&bis_info);
    LOG_I("BIS:state %d role %d", bis_info.state, bis_info.role);

    if (bis_info.state != BT_SVC_LEA_BC_SRC_STATE_CLOSE) {
        if (bis_info.role == SOUND_BC_ROLE_SRC) {
            LOG_D("BIS:Role: Source");
            return BIS_ROLE_SRCE;
        } else if (bis_info.role == SOUND_BC_ROLE_SINK) {
            LOG_D("BIS:Role: Sink");
            return BIS_ROLE_SINK;
        } else {
            LOG_D("BIS:Role: Unknown");
            return BIS_ROLE_UNKNOWN;
        }
    } else {
        LOG_D("BIS:is close!");
        return BIS_ROLE_UNKNOWN;
    }
}

bool SoundSmBis::entry(SoundSmType from)
{
    LOG_I("BIS:entry");
    exiting = false;
    if (saBtSupportMultipoint())
    {
        multipointEnabled  = false;
        saBtDisableMultipoint();
        LOG_D("BIS:entry don't support multipoint");
    }
    saBisModeSwitch();
    return true;
}

void SoundSmBis::regEntryDoneCb(reportFunc func, void *obj)
{
    entryDoneReport = func;
    parent = obj;
}


bool SoundSmBis::exit(SoundSmType to)
{
    bool resetState = true;
    audio_input_info = {0};

    LOG_I("BIS:exit");
    if (accessModeStashed) {
        accessModeStashed = false;
        saBtPopAccessMode();
    }
    if (!multipointEnabled  && !saBtSupportMultipoint())
    {
        multipointEnabled  = true;
        saBtEnableMultipoint();
        LOG_D("BIS:exit recover multipoint");
    }
    resetState = saBisReset();
    if (to == SM_Freeman && !resetState)
    {
        exiting = true;
        return false;
    }
    return true;
}

void SoundSmBis::regExitDoneCb(reportFunc func, void *obj)
{
    exitDoneReport = func;
    parent = obj;
}
#endif
