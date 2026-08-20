/**************************************[*************************************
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eaudio_defines.h"
#include "eaudio_device.h"
#include "eaudio_device_audio_pcm_player.h"
#include "app_bt_audio.h"
#include "bluetooth_bt_api.h"

#define VOLUME (17)
//#define FRAME_LENGTH_SAMPLES (960)
#define FRAME_LENGTH_SAMPLES (882)

static audio_pcm_player_t audio_pcm_player;

static int audio_pcm_player_callback(audio_pcm_player_event_t event, audio_pcm_player_event_param_t *param)
{
    eaudio_device_event_param_t cb_param;
    eaudio_device_t *device = param->player_data;
    (void)device;

    switch (event) {
        case AUDIO_PCM_PLAYER_EVENT_MORE_DATA:
            cb_param.device          = device;
            cb_param.device_data     = device->device_data;
            cb_param.p.pull.buff     = param->p.more_data.buff;
            cb_param.p.pull.buff_len = param->p.more_data.buff_len;
            device->cb(EAUDIO_DEVICE_EVENT_PULL, &cb_param);
        break;
        default:
        break;
    }

    return 0;
}

static int eaudio_device_open(eaudio_device_t *device, eaudio_device_callback_t cb, void *device_data)
{
    audio_pcm_player_config_t player_config;

    device->cb = cb;
    device->device_data = device_data;
    device->sample_size = device->format->bits/8 * device->format->channel_num;

    player_config.volume      = VOLUME;
    player_config.bits        = device->format->bits;
    player_config.sample_rate = device->format->sample_rate;
    player_config.channel_num = device->format->channel_num;
    player_config.frame_length_samples = FRAME_LENGTH_SAMPLES;

    audio_pcm_player_open(&audio_pcm_player, audio_pcm_player_callback, device);
    audio_pcm_player_setup(&audio_pcm_player, &player_config);

    return 0;
}

static int eaudio_device_close(eaudio_device_t *device)
{
    audio_pcm_player_close(&audio_pcm_player);

    return 0;
}

static int eaudio_device_start(eaudio_device_t *device)
{
    audio_pcm_player_start(&audio_pcm_player);

    return 0;
}

static int eaudio_device_stop(eaudio_device_t *device)
{
    audio_pcm_player_stop(&audio_pcm_player);

    return 0;
}

static eaudio_format_t format = {
    .bits = EAUDIO_BITS_16,
    .sample_rate = EAUDIO_SAMPLERATE_44100,
    //.sample_rate = EAUDIO_SAMPLERATE_48000,
    .channel_num = EAUDIO_CHANNEL_NUM_2,
};

eaudio_device_t eaudio_device_bt_pcm_player = {
    .period_samples = FRAME_LENGTH_SAMPLES,
    .device_type = EAUDIO_DEVICE_OUT_AUDIO_PCM_PLAYER,
    .format = &format,
    .open = eaudio_device_open,
    .close = eaudio_device_close,
    .start = eaudio_device_start,
    .stop = eaudio_device_stop,
};