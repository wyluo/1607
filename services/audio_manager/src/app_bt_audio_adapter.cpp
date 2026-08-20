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
#include "app_audio_bt_device.h"
#include "audio_policy.h"
#include "audio_player_adapter.h"
#include "app_bt_audio_adapter.h"

static void app_bt_player_play(uint8_t device_id, uint16_t stream_type)
{
    Audio_device_t audio_device;
    audio_device.audio_device.device_id = device_id;
    audio_device.audio_device.device_type = AUDIO_TYPE_BT;
    audio_device.aud_id = MAX_RECORD_NUM;
    audio_player_play(stream_type, &audio_device);
}

static void app_bt_player_stop(uint8_t device_id, uint16_t stream_type)
{
    Audio_device_t audio_device;
    audio_device.audio_device.device_id = device_id;
    audio_device.audio_device.device_type = AUDIO_TYPE_BT;
    audio_device.aud_id = MAX_RECORD_NUM;
    audio_player_playback_stop(stream_type, &audio_device);
}

static void app_bt_player_play_media(uint8_t device_id, uint32_t aud_id)
{
    audio_player_play_prompt(aud_id, device_id);
}

static void app_bt_player_stop_media(uint8_t device_id, uint32_t aud_id)
{
    audio_player_stop_prompt(aud_id, device_id);
}

static void app_bt_adapter_player(app_bt_audio_action_t action, uint8_t device_id, uint32_t aud_id)
{
    switch (action)
    {
        case APP_BT_AUDIO_A2DP_START:
            app_bt_player_play(device_id, AUDIO_STREAM_MUSIC);
        break;
        case APP_BT_AUDIO_A2DP_STOP:
            app_bt_player_stop(device_id, AUDIO_STREAM_MUSIC);
        break;
        case APP_BT_AUDIO_SCO_START:
            app_bt_player_play(device_id, AUDIO_STREAM_VOICE);
        break;
        case APP_BT_AUDIO_SCO_STOP:
            app_bt_player_stop(device_id, AUDIO_STREAM_VOICE);
        break;
        case APP_BT_AUDIO_MEDIA_START:
            app_bt_player_play_media(device_id, aud_id);
        break;
        case APP_BT_AUDIO_MEDIA_STOP:
            app_bt_player_stop_media(device_id, aud_id);
        break;
        default:
        break;
    }
}

void app_bt_audio_adapter_init(void)
{
    app_bt_audio_adapter_player_init(app_bt_adapter_player);
}