/**
 * @file bt_svc_lea_bc_source_input_mgr.cpp
 * @author BES CD team
 * @version 0.1
 * @date 2026-03-18
 *
 * @brief Bluetooth Service LEA Broadcast Source Input Manager
 *
 * @copyright Copyright (c) 2015-2023 BES Technic.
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
 */

/*****************************header include********************************/
#include "hal_timer.h"
#include "bt_svc_lea_bc_source_input_mgr.h"
#include "bt_svc_lea_bc_source.h"
#include "bt_svc_lea_bc_source_api.h"
#include "bt_svc_lea_bc_sink_api.h"
#include "app_audio_active_device_manager.h"
#include "app_audio_control.h"
#include "app_audio_bt_device.h"
#include "app_audio_focus_control.h"
#include "audio_player_adapter.h"
#include "app_bt_media_manager.h"
#include "app_bt_stream.h"
#include "bt_service.h"
#include "bthost_logger.h"

#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
#include "usb_audio_app.h"
#endif
/**********************private function declaration*************************/

/************************private variable defination************************/
bt_svc_bis_cfg_param_t g_bis_src_cfg_param = {0};

static uint8_t stream_state = APP_BIS_TRAN_EVENT_UNKNOWN;
static uint8_t g_bis_src_audio_type = 0;

/**
 * @brief Get BIS information
 *
 * Retrieves the current BIS (Broadcast Isochronous Streams) information including
 * state, role, and input type from both source and sink components.
 *
 * @param info Pointer to bt_svc_bis_info_t structure to store the retrieved information
 */
static void bt_svc_get_bis_info(bt_svc_bis_info_t *info)
{
    bt_svc_lea_bc_src_get_info_t src_bis_info = {0};
    bt_svc_lea_bc_sink_get_info_t sink_bis_info = {0};

    bt_svc_lea_bc_src_get_info(&src_bis_info);
    bt_svc_lea_bc_sink_get_info(&sink_bis_info);

    if(info)
    {
        if(src_bis_info.state != BT_SVC_LEA_BC_SRC_STATE_CLOSE)
        {
            info->state = src_bis_info.state;
            info->role = LEA_BC_ROLE_SRC;
            info->input_type = src_bis_info.input_type;
        }
        else if(sink_bis_info.state != BT_SVC_LEA_BC_SINK_STATE_CLOSE)
        {
            info->state = sink_bis_info.state;
            info->role = LEA_BC_ROLE_SINK;
        }
        else
        {
             LOG_I("Bis_source:info NULL no active mode");
        }
    }
}


/**
 * @brief Start local audio player
 *
 * Starts the local audio player for the BIS source, handling different input types
 * including line-in, USB, and SMF.
 */
static void bt_svc_local_audio_player_start()
{
    bt_svc_bis_info_t bis_info;
    uint8_t device_id = bes_bt_me_select_device(BT_SELECT_CURR_PLAYING_A2DP);
    bt_svc_get_bis_info(&bis_info);
    uint8_t input_type = bis_info.input_type;

    if (device_id == BT_DEVICE_INVALID_ID)
    {
        LOG_I("Bis_source:(d%d) not in playing status", device_id);
        return;
    }

    LOG_I("Bis_source: saBtStreamPlay input_type:%d", input_type);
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
    LOG_D("Bis_source:local audio stream play");
}

/**
 * @brief Stop local audio player
 *
 * Stops the local audio player for the BIS source, handling different input types
 * including line-in, USB, and SMF.
 */
static void bt_svc_local_audio_player_stop()
{
    bt_svc_bis_info_t bis_info;
    uint8_t device_id = bes_bt_me_select_device(BT_SELECT_CURR_PLAYING_A2DP);
    bt_svc_get_bis_info(&bis_info);
    uint8_t input_type = bis_info.input_type;
    if (device_id == BT_DEVICE_INVALID_ID)
    {
        LOG_I("Bis_source:(d%d) not in playing status", device_id);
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
    LOG_I("Bis_source:local audio stream stop");
}

/**
 * @brief Start BIS source audio stream
 *
 * Starts the audio stream for the BIS source based on the audio type.
 *
 * @param audio_type The audio type to start streaming for
 */
static void bt_svc_bis_src_audio_stream_start(uint8_t audio_type)
{
    switch (audio_type)
    {
        case BT_SVC_AUD_PATH_A2DP:
            bt_svc_local_audio_player_start();
            break;
        case BT_SVC_AUD_PATH_LINEIN:
            bt_svc_lea_bc_src_stream(true);
            break;
        case BT_SVC_AUD_PATH_SMF:
            bt_svc_lea_bc_src_stream(true);
            break;
        case BT_SVC_AUD_PATH_USB:
            bt_svc_lea_bc_src_stream(true);
        default:
            break;
    }
}

/**
 * @brief BIS source event handler callback
 *
 * Callback function to handle events from the BIS source, such as stream start/stop.
 * This function processes the events and notifies the upper layer through the registered
 * stream state callback function.
 *
 * @param event Pointer to the event structure containing event information
 */
static void bt_svc_src_event_handler_callback(bt_svc_lea_bc_src_event_t* event)
{
    bt_svc_bis_info_t bis_info;
    bt_svc_get_bis_info(&bis_info);
    stream_state = event->event_type;
    switch (event->event_type)
    {
        case BT_SVC_LEA_BC_SRC_EVENT_STREAM_START:
            if (g_bis_src_cfg_param.bt_svc_bis_stream_state_cb)
            {
                g_bis_src_cfg_param.bt_svc_bis_stream_state_cb(true, bis_info.role);
            }
            break;
        case BT_SVC_LEA_BC_SRC_EVENT_STREAM_STOP:
            if (g_bis_src_cfg_param.bt_svc_bis_stream_state_cb)
            {
                g_bis_src_cfg_param.bt_svc_bis_stream_state_cb(false, bis_info.role);
            }
            break;
        default:
            break;
    }
}
/**
 * @brief Convert audio type from BTA layer to BTS layer
 *
 * This function maps the audio type from the BTA (Bluetooth Audio) layer
 * to the BTS (Bluetooth Service) layer for proper processing.
 *
 * @param audio_type The audio type from BTA layer
 * @return The corresponding audio type in BTS layer
 */
static BT_SVC_DATA_PATH_TYPE_E bt_svc_convert_audio_type(bt_svc_input_audio_type audio_type)
{
    LOG_I("Bis_source: convert audio type %d", audio_type);
    switch(audio_type)
    {
        case BTS_AUDIO_TYPE_LINEIN:
            return BT_SVC_AUD_PATH_LINEIN;
        case BTS_AUDIO_TYPE_USB:
            return BT_SVC_AUD_PATH_USB;
        case BTS_AUDIO_TYPE_WIFI:
            return BT_SVC_AUD_PATH_WIFI;
        case BTS_AUDIO_TYPE_A2DP:
            return BT_SVC_AUD_PATH_A2DP;
        case BTS_AUDIO_TYPE_SMF:
            return BT_SVC_AUD_PATH_SMF;
        default:
            return BT_SVC_AUD_PATH_UNKONW;
    }
}

/**
 * @brief Set audio type for Bluetooth service LEA BIS source
 *
 * Configures the audio type for the Bluetooth service LEA BIS source.
 *
 * @param audio_type The audio type to be set
 */
void bts_lea_bis_src_set_audio_type(bt_svc_input_audio_type audio_type)
{
    g_bis_src_audio_type = bt_svc_convert_audio_type(audio_type);
    LOG_I("Bis_source: set audio type to %d", g_bis_src_audio_type);
}

/**
 * @brief Open Bluetooth service LEA BIS source
 *
 * Opens a Bluetooth service LEA BIS (Broadcast Isochronous Streams) source connection
 * with the specified configuration parameters.
 *
 * @param cfg_param Pointer to Bluetooth service BIS configuration parameters
 */
uint8_t bt_svc_bc_src_open(bt_svc_bis_cfg_param_t *cfg_param)
{
    uint8_t status = BT_SVC_ERROR_NO;
    bt_svc_lea_bc_src_param_t tran_param = {0};

    uint8_t bis_tran_broadcast_id[3] = {1,2,3};
    uint8_t bis_tran_broadcast_key[16] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16};

    tran_param.input_type = g_bis_src_audio_type;
    tran_param.input_mode = BT_SVC_LEA_BC_SRC_PLAY_STEREO_ONE_DEV_TWO_ISO;
    tran_param.encrypt_enable = 1;
    memcpy(tran_param.broadcast_id, bis_tran_broadcast_id, 3);
    memcpy(tran_param.encrypt_key, bis_tran_broadcast_key, sizeof(tran_param.encrypt_key));
    tran_param.event_callback = bt_svc_src_event_handler_callback;

    if(cfg_param)
    {
        if (cfg_param->bt_svc_bis_param_set_cb)
        {
            cfg_param->bt_svc_bis_param_set_cb(cfg_param);
        }
        if (!(cfg_param->broadcast_id[0]
            || cfg_param->broadcast_id[1]
            || cfg_param->broadcast_id[2]))
        {
            LOG_I("Bis_source:broadcast_id is invalid,Source Open Fail!!!");
            return BT_SVC_ERROR_PARAM_INVALID;
        }
        memcpy(tran_param.broadcast_id, cfg_param->broadcast_id, 3);
        tran_param.encrypt_enable = cfg_param->encrypt_enable;
        if (cfg_param->encrypt_enable)
        {
            memcpy(tran_param.encrypt_key, cfg_param->encrypt_key, sizeof(tran_param.encrypt_key));
        }
        else
        {
            memset(tran_param.encrypt_key, 0, 16);
        }
        tran_param.adv_mfrs_data_len = cfg_param->adv_mfrs_data_len;
        tran_param.adv_mfrs_data     = cfg_param->adv_mfrs_data;
        tran_param.bcast_name        = cfg_param->bcast_name;
        tran_param.company_id        = cfg_param->company_id;
        LOG_D("Bis_source:custom reconfig source param");
    }

    status = bt_svc_lea_bc_src_open(&tran_param);
    if(!status)
    {
        LOG_D("Bis_source: open success");
    }
    else
    {
        LOG_I("Bis_source:Source open fail,reson code:%d", status);
    }
    return status;
}

/**
 * @brief Close Bluetooth service LEA BIS source
 *
 * Closes the Bluetooth service LEA BIS source connection and releases associated resources.
 */
static uint8_t bt_svc_bc_src_close()
{
    return bt_svc_lea_bc_src_close();
    LOG_I("[%s][%d]: close", __FUNCTION__, __LINE__);
}

/**
 * @brief Open LEA BIS source
 *
 * Opens the LEA BIS (Broadcast Isochronous Streams) source with the specified configuration.
 * This function handles the complete initialization process including parameter copying
 * and starting the audio stream.
 *
 * @param cfg_param Pointer to the BIS configuration parameters
 * @return uint8_t BT_SVC_ERROR_NO on success, other value on failure
 */
uint8_t bts_lea_bis_src_open(bt_svc_bis_cfg_param_t *cfg_param)
{
    uint8_t status = BT_SVC_ERROR_NO;
    LOG_I("[%s][%d]: open", __FUNCTION__, __LINE__);
    if (cfg_param)
    {
        memcpy(&g_bis_src_cfg_param, cfg_param, sizeof(bt_svc_bis_cfg_param_t));
    }
    else
    {
        memset(&g_bis_src_cfg_param, 0, sizeof(bt_svc_bis_cfg_param_t));
    }

    bt_svc_local_audio_player_stop();
    status = bt_svc_bc_src_open(cfg_param);
    bt_svc_bis_src_audio_stream_start(g_bis_src_audio_type);

    return status;
}

/**
 * @brief Close LEA BIS source
 *
 * Closes the LEA BIS (Broadcast Isochronous Streams) source and cleans up resources.
 *
 * @return uint8_t BT_SVC_ERROR_NO on success, other value on failure
 */
uint8_t bts_lea_bis_src_close()
{
    uint8_t status = BT_SVC_ERROR_NO;
    uint8_t stream_restore = 0;
    LOG_I("[%s][%d]: close", __FUNCTION__, __LINE__);
    if (stream_state == BT_SVC_LEA_BC_SRC_EVENT_STREAM_START)
    {
        stream_restore = 1;
        bt_svc_local_audio_player_stop();
        osDelay(MS_TO_TICKS(30));
    }

    bt_svc_bc_src_close();

    if (stream_restore)
    {
        bt_svc_bis_src_audio_stream_start(g_bis_src_audio_type);
    }

    memset(&g_bis_src_cfg_param, 0, sizeof(bt_svc_bis_cfg_param_t));

    return status;
}