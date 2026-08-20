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
#if defined(EPLAYER_TEST) && defined(EAUDIO_ON) && defined(UTILS_ESHELL_EN)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eplatform_log.h"

#include "eaudio.h"
#include "eaudio_track.h"

#include "evf.h"
#include "eplayer.h"
#include "source_evf_file.h"
#include "eshell.h"

#include "mp3_array.h"
#include "mp3_array_48k_2ch_16bit.h"

#define SINK_TRACK_BUFF_SIZE (4096)

// track
static eaudio_track_t *sink_track = NULL;
static eaudio_buffer_t sink_track_buffer;
static unsigned char sink_track_buff[SINK_TRACK_BUFF_SIZE];

// player
static eplayer_t player;
static evfile_t *player_file;
static ep_source_t player_source;
static ep_sink_t player_sink;
static ep_handle_t *player_handle;

static int test_running = 0;

static int _ep_write_pcm(struct ep_sink *sink, unsigned char *pcm, unsigned int pcm_len_bytes)
{
    if (sink_track) {
        eaudio_track_write(sink_track, pcm, pcm_len_bytes);
    }

    return 0;
}

static void eaudio_track_callback(eaudio_track_event_t event, eaudio_track_event_param_t *param)
{
    eplatform_logd("eaudio_track_callback:event=0x%x %s", event, eaudio_track_event_2_str(event));
}

static int _ep_first_frame(struct ep_sink *sink, ep_sink_first_frame_data_t *first_frame)
{
    eaudio_track_param_t track_param;
    eplatform_logd("first_frame:bits=%d,sample_rate=%d,channel_num=%d",
        first_frame->bits, first_frame->sample_rate, first_frame->channel_num);

    sink_track_buffer.buff     = sink_track_buff;
    sink_track_buffer.buff_len = sizeof(sink_track_buff);

    track_param.name               = "eplayer_test";
    track_param.buf                = &sink_track_buffer;
    track_param.format.bits        = first_frame->bits;
    track_param.format.channel_num = first_frame->channel_num;
    track_param.format.sample_rate = first_frame->sample_rate;
    track_param.device_type        = EAUDIO_DEVICE_OUT_PRIMARY;

    if (sink_track == NULL) {
        sink_track = eaudio_track_alloc(&track_param, eaudio_track_callback, NULL);

        if (sink_track != NULL) {
            eaudio_track_start(sink_track);
        }
    }

    return 0;
}

static int eplayer_test_mem_mp3_restart(void)
{
    if (player_file != NULL) {
        evf_fseek(player_file, 0, SEEK_SET);
        eplayer_start(&player, player_handle);
    }

    return 0;
}

// player callback
static int _eplayer_callback(eplayer_event_t event, eplayer_event_param_t *param)
{
    eplatform_logd("player_evt:event=%d%s,param=%p", event, eplayer_event_2_str(event), param);

    switch (event) {
        case EPLAYER_EVT_STOPPED:
        if (test_running == 0) {
            if (sink_track != NULL) {
                eaudio_track_stop(sink_track);
            }
        }
        if (test_running == 1) {
            eplayer_test_mem_mp3_restart();
        }
        break;
        case EPLAYER_EVT_STARTED:
        break;
        default:
        break;
    }

    return 0;
}

int eplayer_test_mem_mp3_start(void)
{
    char resource_name[32];

    // eaudio init
    eaudio_init();
    eaudio_open();

    // player init
    eplayer_config_t config;
    config.decode_task = 1;
    eplayer_open(&player, _eplayer_callback, &config);

    osDelay(200);

    // setup file
    memset(resource_name, '\0', sizeof(resource_name));
    sprintf(resource_name, "mem:-0x%x-0x%x.mp3", (unsigned int)mp3_array_48k_2ch_16bit, sizeof(mp3_array_48k_2ch_16bit));
    player_file = evf_fopen(resource_name, "rb");

    eplatform_logd("play_start_cmd:player_file %p", player_file);

    if (player_file != NULL) {
        ep_source_copy(&player_source, &ep_source_evf_file);
        player_source.priv      = player_file;
        player_sink.priv        = player_file;
        player_sink.write_pcm   = _ep_write_pcm;
        player_sink.first_frame = _ep_first_frame;
        player_handle = eplayer_setup_handle(&player, &player_source, &player_sink, resource_name);

        // start player
        eplayer_start(&player, player_handle);
    }

    test_running = 1;

    return 0;
}

static void eplayer_start_mem_mp3_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("%s ...", __func__);
    eplayer_test_mem_mp3_start();
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eplayer_mem_mp3_start", "eplayer start mem mp3", eplayer_start_mem_mp3_cmd);

int eplayer_test_mem_mp3_stop(void)
{
    test_running = 0;
    eplayer_stop(&player);

    return 0;
}

static void eplayer_stop_mem_mp3_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("%s ...", __func__);
    eplayer_test_mem_mp3_stop();
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "eplayer_mem_mp3_stop", "eplayer stop mem mp3", eplayer_stop_mem_mp3_cmd);
#endif
