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
#include "cmsis_os.h"
#include "app_utils.h"
#include "audioflinger.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_codec.h"
#include "string.h"
#include "audio_dump.h"
#include "signal_generator.h"

typedef short VOICE_PCM_T;

#define FRAME_LEN           (128)
#define CHANNEL_NUM         (1)
#define SAMPLE_RATE         (16000)
#define AF_BUF_SIZE         (FRAME_LEN * CHANNEL_NUM * sizeof(VOICE_PCM_T) * 2)

#define CODEC_STREAM_ID     AUD_STREAM_ID_0

static bool g_audio_dump_en = false;
static bool g_data_dump_en = false;
static bool g_plot_en = false;

static int32_t g_plot_cnt1 = 0;
static uint32_t g_plot_cnt2 = 0;

static VOICE_PCM_T g_dump_pcm_cnt = 0;
static VOICE_PCM_T g_af_process_pcm_buf[FRAME_LEN];

static uint8_t g_af_buf[AF_BUF_SIZE];

static uint32_t codec_playback_callback(uint8_t *buf, uint32_t len)
{
    VOICE_PCM_T *pcm_buf = (VOICE_PCM_T *)buf;

    for (uint32_t i = 0; i < FRAME_LEN; i++) {
        g_af_process_pcm_buf[i] = g_dump_pcm_cnt++;
    }

    signal_generator_loop_get_data(pcm_buf, FRAME_LEN);

    if (g_audio_dump_en) {
        audio_dump_add_channel_data_from_multi_channels(0, pcm_buf, FRAME_LEN, CHANNEL_NUM, 0);
        audio_dump_add_channel_data(1, g_af_process_pcm_buf, FRAME_LEN);
        audio_dump_run();
    }

    if (g_data_dump_en) {
        data_dump_run(0, "[data_dump_ch0]", buf, len);
        data_dump_run(1, "[data_dump_ch1]", g_af_process_pcm_buf, sizeof(g_af_process_pcm_buf));
        data_dump_run(2, "[data_dump_ch2]", buf, len);
    }

    if (g_plot_en) {
        TRACE(0,"[%s] g_plot_cnt1: %d", __func__, ((g_plot_cnt1++) % 100) - 50);
        TRACE(0,"[%s] g_plot_cnt2: %u", __func__, (g_plot_cnt2++) % 200);
    }

    return len;
}

int32_t audio_developer_test(bool audio_dump_en, bool data_dump_en, bool plot_en)
{
    int ret = 0;
    static bool is_run =  false;

    TRACE(0, "[%s] audio_dump:%u, data_dump:%u, plot:%u", __func__, audio_dump_en, data_dump_en, plot_en);

    if (is_run) {
        TRACE(1, "[%s] Stop stream", __func__);

        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);

        signal_generator_deinit();
        audio_dump_deinit();
        data_dump_deinit();
    } else {
        struct AF_STREAM_CONFIG_T stream_cfg;

        TRACE(0, "[%s] Start stream", __func__);

        af_set_priority(AF_USER_TEST, osPriorityHigh);
        app_sysfreq_req(APP_SYSFREQ_USER_BT_SCO, APP_SYSFREQ_208M);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = CHANNEL_NUM;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)(sizeof(VOICE_PCM_T) * AUD_BITS_8);
        stream_cfg.data_size = AF_BUF_SIZE;
        stream_cfg.data_ptr = g_af_buf;
        stream_cfg.vol = TGT_VOLUME_LEVEL_MAX;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = codec_playback_callback;

        TRACE(0, "[%s] Playback: sample rate: %d, data_size: %d, channel num: %d",
            __func__,
            stream_cfg.sample_rate,
            stream_cfg.data_size,
            stream_cfg.channel_num);
        ret = af_stream_open(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "codec playback failed: %d", ret);
    }

    g_audio_dump_en = audio_dump_en;
    g_data_dump_en = data_dump_en;
    g_plot_en = plot_en;

    g_plot_cnt1 = 0;
    g_plot_cnt2 = 0;
    g_dump_pcm_cnt = 0;

    data_dump_init();
    audio_dump_init(FRAME_LEN, sizeof(VOICE_PCM_T), 2);
    signal_generator_init(SG_TYPE_TONE_1KHz, SAMPLE_RATE, sizeof(VOICE_PCM_T) * AUD_BITS_8, 1, 0);

    af_stream_start(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);

    is_run = true;

    return 0;
}
