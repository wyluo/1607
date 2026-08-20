/*
* Copyright 2015-2023 BES.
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
* Author: jianchen@bestechnic.com
* Date: 2023-05-06
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "sink.h"
#include "alsa.h"
#include "audio_source_api.h"

static int speaker_mute = 0;
static void* audio_pcm_player_open(void *parameter)
{
    struct audio_config* cfg = (struct audio_config*)parameter;
    void* handler = sink_open(cfg->sample_rates, cfg->channels, 16);
    if(handler != NULL) {
        speaker_mute = 0;
        sink_volume_set(100);
        sink_start(handler);
    }
    return handler;
}

static void audio_pcm_player_close(void *handler)
{
    if(handler) {
        sink_close(handler);
        handler = NULL;
    }
}

static int audio_pcm_player_write(void *handler, unsigned char* data, int size)
{
    if(speaker_mute) {
        return size;
    }
    if(handler) {
        sink_write(handler, data, size);
    }
    return size;
}

static void audio_pcm_player_set_volume(void *handler, int vol)
{
    (void)handler;
    sink_volume_set(vol);
}

static void audio_pcm_player_set_mute(void *handler, int mute)
{
    (void)handler;
    speaker_mute = mute ? 1 : 0;
}

struct audio_player_ops audio_speaker = {
    .open = audio_pcm_player_open,
    .close = audio_pcm_player_close,
    .write = audio_pcm_player_write,
    .set_volume = audio_pcm_player_set_volume,
    .set_mute = audio_pcm_player_set_mute,
};

struct audio_player_ops* get_audio_pcm_player_ops()
{
    return &audio_speaker;
}