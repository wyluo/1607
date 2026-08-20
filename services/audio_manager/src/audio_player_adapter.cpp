/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "app_audio_route_manager.h"
#include "audio_player_adapter.h"
#include "audio_manager_dbg.h"

static const Audio_Player_Adapter_t* audio_player_array[AUDIO_TYPE_NUM];

void audio_player_register(AUDIO_DEVICE_TYPE_E device_type, const Audio_Player_Adapter_t* audio_player)
{
    return_if_fail(audio_player);
    if (device_type > AUDIO_TYPE_NUM)
    {
        TRACE(0, "player type(%d) is not correct!", device_type);
        return;
    }

    audio_player_array[device_type] = audio_player;
}

int32_t audio_player_play(uint16_t stream_type, const Audio_device_t* device)
{
    return_val_if_fail(device, RET_INVALID_PARAMS);

    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->play != NULL)
    {
        app_audio_arm_output_device_t *output_route = app_audio_arm_get_output();
        if (output_route && player->set_output_route)
        {
            TRACE(3, "[%s][%d]: output_route = %p", __func__, __LINE__, output_route);
            player->set_output_route((Audio_output_route_t*) output_route);
        }
        player->play(stream_type, device);
    }

    return 0;
}

void audio_player_volume_up()
{
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->volume_up != NULL)
    {
        player->volume_up();
    }
}

void audio_player_volume_down()
{
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->volume_down != NULL)
    {
        player->volume_down();
    }
}

int32_t audio_player_set_volume(uint16_t volume)
{
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->set_volume != NULL)
    {
        player->set_volume(volume);
    }

    return 0;
}

void audio_player_restore_volume(uint8_t *bdAddr)
{
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->restore_volume != NULL)
    {
        player->restore_volume(bdAddr);
    }
}

int32_t audio_player_playback_stop(uint16_t stream_type, const Audio_device_t* device)
{
    return_val_if_fail(device, RET_INVALID_PARAMS);
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->stop != NULL)
    {
        player->stop(stream_type, device);

        if(player->set_output_route)
        {
            TRACE(0, "[%s][%d]: clean output route info", __func__, __LINE__);
            player->set_output_route(NULL);
        }
    }

    return 0;
}

int32_t audio_player_pause(uint16_t stream_type, const Audio_device_t* device)
{
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->pause != NULL)
    {
        player->pause(stream_type, device);
    }

    return 0;
}

int32_t audio_player_seek(int64_t time_in_ms)
{
    return 0;
}

void audio_player_dump_playback_status()
{
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->dump_playback_status != NULL)
    {
        player->dump_playback_status();
    }
}

void audio_player_play_prompt(uint32_t id, uint8_t device_id)
{
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->play_prompt != NULL)
    {
        player->play_prompt(id, device_id);
    }
}

void audio_player_stop_prompt(uint32_t id, uint8_t device_id)
{
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->stop_prompt != NULL)
    {
        player->stop_prompt(id, device_id);
    }
}

int32_t audio_player_swap_sco(uint16_t stream_type, uint8_t device_id)
{
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->swap_sco != NULL)
    {
        player->swap_sco(stream_type, device_id);
    }

    return 0;
}

void audio_player_start_capture(const Audio_device_t* device)
{
    return_if_fail(device);
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->start_capture!= NULL)
    {
         player->start_capture(device);
    }
}

void audio_player_stop_capture(const Audio_device_t* device)
{
    return_if_fail(device);
    const Audio_Player_Adapter_t *player = audio_player_array[AUDIO_TYPE_BT];
    if (player != NULL && player->stop_capture!= NULL)
    {
        player->stop_capture(device);
    }
}
