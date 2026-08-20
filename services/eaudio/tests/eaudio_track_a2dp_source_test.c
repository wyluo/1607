/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#if defined(EAUDIO_ON) && defined(EAUDIO_TEST) && defined(UTILS_ESHELL_EN) && defined(BT_WATCH_SERVICE_ON)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eshell.h"

#include "eaudio.h"
#include "eaudio_track.h"
#include "eaudio_device_timer.h"
#include "eaudio_device_a2dp_source_thread_delay.h"
#include "eaudio_device_a2dp_source_thread_tick.h"

#include "eplatform_log.h"

#include "evf.h"
#include "eplayer.h"
#include "source_evf_file.h"

#include "bt_service.h"

#include "cmsis_os.h"

//#include "mp3_array_48k_2ch_16bit.h"
#include "mp3_array.h"

#include "app_utils.h"

// pcm test
static eaudio_track_t *audio_track = NULL;
static eaudio_buffer_t track_buffer;
static eaudio_track_param_t track_param;
static char audio_track_running = 0;

static unsigned char track_buff[4096];

#define SINK_TRACK_BUFF_SIZE (4096)

//// mp3 test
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

static int mem_mp3_running = 0;

#define STACK_SIZE (1024)

static void track_a2dp_source_test_thread(void const *argument);
osThreadDef(track_a2dp_source_test_thread, osPriorityHigh, 1, STACK_SIZE, "track_a2dp_source_test_thread");
static osThreadId track_a2dp_source_test_thread_id;

#include "48000_2ch_16bit_number1_16.h"

static void track_a2dp_source_test_thread(void const *argument)
{
    int offset = 0;
    int write_len = 0;
    int len = sizeof(ac48000_2ch_16bit_number1_16);
    while (1) {
        if (audio_track_running) {
            if (audio_track != NULL) {
                write_len = (len-offset)<4096?(len-offset):4096;
                EAUDIO_LOGD("track write:len=%d,offset=%d", write_len, offset);
                eaudio_track_write(audio_track, (unsigned char *)ac48000_2ch_16bit_number1_16+offset, write_len);
                offset += write_len;
                if (offset >= 600000) {
                    //audio_track_running = 0;
                    offset = 0;
                }
            }
            osDelay(1);
        }
        else {
            offset = 0;
            osDelay(10);
        }
    }
}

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

    track_param.name               = "a2dp_source_test_player";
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

static int _eplayer_callback(eplayer_event_t event, eplayer_event_param_t *param)
{
    eplatform_logd("player_evt:event=%d%s,param=%p", event, eplayer_event_2_str(event), param);

    switch (event) {
        case EPLAYER_EVT_STOPPED:
        if (mem_mp3_running == 0) {
            if (sink_track != NULL) {
                eaudio_track_stop(sink_track);
            }
        }
        if (mem_mp3_running == 1) {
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

static bts_status_t bts_a2dp_source_callback(bts_a2dp_source_event_t event, bts_a2dp_source_event_param_t *param)
{
    bts_dev_addr_t *addr = NULL;
    bts_a2dp_source_t *source = NULL;

    switch (event) {
        case BTS_A2DP_SOURCE_EVENT_SEARCH_RESULT:
            addr = param->p.search_result.addr;
            eshell_putstring_nl("found device, addr=0x%x 0x%x 0x%x 0x%x 0x%x 0x%x,name=%s",
                addr->addr[0], addr->addr[1], addr->addr[2], addr->addr[3], addr->addr[4], addr->addr[5],
                param->p.search_result.name);
        break;
        case BTS_A2DP_SOURCE_EVENT_SEARCH_COMPLETE:
            eshell_putstring_nl("search complete");
        break;
        case BTS_A2DP_SOURCE_EVENT_CONNECT_FAIL:
            addr = param->p.connect_fail.addr;
            eshell_putstring_nl("connect fail: addr=0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
                addr->addr[0], addr->addr[1], addr->addr[2], addr->addr[3], addr->addr[4], addr->addr[5]);
        break;
        case BTS_A2DP_SOURCE_EVENT_STREAM_OPEN:
            addr   = param->p.stream_open.addr;
            source = param->a2dp_source;
            eaudio_device_astt_set_a2dp_source(source);
            eaudio_device_update(EAUDIO_DEVICE_OUT_A2DP_SOURCE, EAUDIO_DEVICE_PLUG_IN);
            eshell_putstring_nl("stream open: addr=0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
                addr->addr[0], addr->addr[1], addr->addr[2], addr->addr[3], addr->addr[4], addr->addr[5]);
        break;
        case BTS_A2DP_SOURCE_EVENT_STREAM_CLOSE:
            eaudio_device_update(EAUDIO_DEVICE_OUT_A2DP_SOURCE, EAUDIO_DEVICE_PLUG_OUT);
            addr = param->p.stream_close.addr;
            eshell_putstring_nl("stream close: addr=0x%x 0x%x 0x%x 0x%x 0x%x 0x%x",
                addr->addr[0], addr->addr[1], addr->addr[2], addr->addr[3], addr->addr[4], addr->addr[5]);
        break;
        default:
        break;
    }
    return BTS_ST_SUCCESS;
}

static void eaudio_track_a2dp_source_test_start_cmd(int argc, char *argv[])
{
    app_sysfreq_req(APP_SYSFREQ_USER_BT_A2DP, APP_SYSFREQ_208M);

    eshell_putstring_nl("eaudio_track_a2dp_source test start...");
    eaudio_init();
    eaudio_open();

    eplayer_config_t config;
    config.decode_task = 1;
    eplayer_open(&player, _eplayer_callback, &config);

    bts_a2dp_source_init();
    bts_a2dp_source_register_callback(bts_a2dp_source_callback);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_A2DP_SRC, "eaudio_track_a2dp_source_test_start", "audio track_a2dp_source test start", eaudio_track_a2dp_source_test_start_cmd);

static void eaudio_track_a2dp_source_open_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track_a2dp_source_open ...");
    track_buffer.buff     = track_buff;
    track_buffer.buff_len = sizeof(track_buff);

    track_param.name               = "a2dp_source_test_pcm";
    track_param.buf                = &track_buffer;
    track_param.format.bits        = EAUDIO_BITS_16;
    track_param.format.channel_num = EAUDIO_CHANNEL_NUM_2;
    track_param.format.sample_rate = EAUDIO_SAMPLERATE_44100;
    track_param.device_type        = EAUDIO_DEVICE_OUT_PRIMARY;

    audio_track = eaudio_track_alloc(&track_param, eaudio_track_callback, NULL);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_A2DP_SRC, "eaudio_track_a2dp_source_open", "audio track_a2dp_source open", eaudio_track_a2dp_source_open_test_cmd);

static void eaudio_track_a2dp_source_start_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track_a2dp_source_start ...");
    audio_track_running = 1;
    track_a2dp_source_test_thread_id = osThreadCreate(osThread(track_a2dp_source_test_thread), NULL);
    eaudio_track_start(audio_track);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_A2DP_SRC, "eaudio_track_a2dp_source_start", "audio track_a2dp_source start", eaudio_track_a2dp_source_start_test_cmd);

static void eaudio_track_a2dp_source_stop_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track_stop ...");
    audio_track_running = 0;
    eaudio_track_stop(audio_track);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_A2DP_SRC, "eaudio_track_a2dp_source_stop", "audio track_a2dp_source stop", eaudio_track_a2dp_source_stop_test_cmd);

static void eaudio_track_a2dp_source_start_mem_mp3_cmd(int argc, char *argv[])
{
    char resource_name[32];

    eshell_putstring_nl("eaudio_track_a2dp_source_start_mem_mp3 ...");
    // setup file
    memset(resource_name, '\0', sizeof(resource_name));
    //sprintf(resource_name, "mem:-0x%x-0x%x.mp3", (unsigned int)mp3_array_48k_2ch_16bit, sizeof(mp3_array_48k_2ch_16bit));
    sprintf(resource_name, "mem:-0x%x-0x%x.mp3", (unsigned int)mp3_array, sizeof(mp3_array));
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
    mem_mp3_running = 1;
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_A2DP_SRC, "eaudio_track_a2dp_source_start_mem_mp3", "audio track_a2dp_source start mem mp3", eaudio_track_a2dp_source_start_mem_mp3_cmd);

static void eaudio_track_a2dp_source_stop_mem_mp3_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track_stop mem mp3...");
    mem_mp3_running = 0;
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_A2DP_SRC, "eaudio_track_a2dp_source_stop", "audio track_a2dp_source stop", eaudio_track_a2dp_source_stop_mem_mp3_cmd);

static void eaudio_track_a2dp_source_close_test_cmd(int argc, char *argv[])
{
    eshell_putstring_nl("eaudio_track_a2dp_source_close ...");
    eaudio_track_free(audio_track);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_A2DP_SRC, "eaudio_track_a2dp_source_close", "audio track_a2dp_source close", eaudio_track_a2dp_source_close_test_cmd);

// search
static void eaudio_track_a2dp_source_search_cmd(int argc, char *argv[])
{
    bts_status_t ret = 0;
    ret = bts_a2dp_source_search();
    eshell_putstring_nl("eaudio_track_a2dp_source_search,ret=%d", ret);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_A2DP_SRC, "eaudio_track_a2dp_source_search", "eaudio track a2dp source search", eaudio_track_a2dp_source_search_cmd);

// connect 11:22:33:aa:bb:cc
static void eaudio_track_a2dp_source_connect_cmd(int argc, char *argv[])
{
    bts_status_t ret = 0;
    bts_dev_addr_t addr;
    char *param = argv[1];
    ESHELL_PARAM_CHECK_COUNT(param,1,"eaudio_track_a2dp_source_connect");

    eshell_param_macstr_get_array(param, 0, (unsigned char *)&addr);
    ret = bts_a2dp_source_connect(&addr);
    eshell_putstring_nl("eaudio_track_a2dp_source_connect 0x%x 0x%x 0x%x 0x%x 0x%x 0x%x, ret=%d", 
        addr.addr[0], addr.addr[1], addr.addr[2], addr.addr[3], addr.addr[4], addr.addr[5], ret);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_A2DP_SRC, "eaudio_track_a2dp_source_connect", "eaudio track a2dp source connect", eaudio_track_a2dp_source_connect_cmd);

#endif