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
#include "local_pcm.h"
#include "speech_bone_sensor.h"
#ifdef AUDIO_WAVER_ENABLE
#include "audio_process_AWECore.h"
#endif
// #include "local_wav.h"

// #define AUDIO_TEST_PLAYBACK_AUDIO_DUMP

// #define AF_STREAM_TUNING
// #define STREAM_MCPS_ENABLE

#define SAMPLE_BITS         (24)
#define SAMPLE_BYTES        (2 * ((SAMPLE_BITS + 8) / 16))

#define FRAME_LEN           (512)
#define RX_CHANNEL_NUM_MAX  (2)
#define RX_FRAME_BUF_SIZE   (FRAME_LEN * SAMPLE_BYTES * 2)

#if SAMPLE_BYTES == 2
typedef short   VOICE_PCM_T;
#elif SAMPLE_BYTES == 4
typedef int     VOICE_PCM_T;
#else
#error "Invalid SAMPLE_BYTES!!!"
#endif

#define CODEC_STREAM_ID     AUD_STREAM_ID_0

static uint32_t rx_channel_num = 0;
static uint8_t codec_playback_buf[RX_FRAME_BUF_SIZE * RX_CHANNEL_NUM_MAX];

#ifdef AUDIO_STREAM_TEST_LOCAL_PCM
static const VOICE_PCM_T pcm_data[] = {
// use this script: pcm2array.py
#include "pcm_file.h"
};
#endif

#ifdef STREAM_MCPS_ENABLE
#include "stream_mcps.h"
static const char *g_stream_mcps_name = "audio_test_playback";
#endif

#ifdef AF_STREAM_TUNING
static uint32_t g_playback_ticks = 0;
#endif

static uint32_t codec_playback_callback(uint8_t *buf, uint32_t len)
{
    int frame_len = len / sizeof(VOICE_PCM_T) / rx_channel_num;
    VOICE_PCM_T *pcm_buf = (VOICE_PCM_T *)buf;

#ifdef AF_STREAM_TUNING
    uint32_t ticks = hal_fast_sys_timer_get();
    TRACE(3, "[%s] %4d: %dus", __func__, codec_playback_cnt++, FAST_TICKS_TO_US(ticks - g_playback_ticks));
    g_playback_ticks = ticks;

    af_codec_tune(AUD_STREAM_PLAYBACK, 0.005);
#endif

    signal_generator_loop_get_data(pcm_buf, frame_len);

#ifdef AUDIO_STREAM_TEST_LOCAL_PCM
    local_pcm_loop_get_data((uint8_t *)pcm_buf[0], frame_len *sizeof(VOICE_PCM_T));
    for (int i=1; i<rx_channel_num; i++) {
        memcpy(pcm_buf[i], pcm_buf[0], frame_len * sizeof(VOICE_PCM_T));
    }
#endif

#ifdef AUDIO_TEST_PLAYBACK_AUDIO_DUMP
    audio_dump_add_channel_data_from_multi_channels(0, pcm_buf, frame_len, rx_channel_num, 0);
    audio_dump_run();
#endif

#ifdef AUDIO_WAVER_ENABLE
    awe_process(buf, len);
#endif

    return len;
}

int audio_test_playback_start(bool on, uint32_t fs, uint32_t type, float gain)
{
    int ret = 0;
    static bool isRun =  false;

    /*If it crashes nearby,please lower the frequency*/
    enum APP_SYSFREQ_FREQ_T freq = APP_SYSFREQ_208M;
    struct AF_STREAM_CONFIG_T stream_cfg;

    if (isRun == on) {
        return 0;
    }

    if (on) {
        TRACE(1, "[%s]] ON", __func__);

        af_set_priority(AF_USER_TEST, osPriorityHigh);

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, freq);
        // TRACE(2, "[%s] sys freq calc : %d\n", __func__, hal_sys_timer_calc_cpu_freq(5, 0));

        rx_channel_num = RX_CHANNEL_NUM_MAX;

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = rx_channel_num;
        stream_cfg.data_size = RX_FRAME_BUF_SIZE * rx_channel_num;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)fs;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = codec_playback_callback;
        stream_cfg.data_ptr = codec_playback_buf;

#ifdef AUDIO_WAVER_ENABLE
        awe_open(stream_cfg.sample_rate, stream_cfg.bits, 2, FRAME_LEN);
#endif

        TRACE(3, "[%s] sample rate: %d, data_size: %d, channel num: %d", __func__, stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "codec playback failed: %d", ret);

        signal_generator_init(type, stream_cfg.sample_rate, stream_cfg.bits, rx_channel_num, gain);

#ifdef AUDIO_STREAM_TEST_LOCAL_PCM
        local_pcm_init((uint8_t *)pcm_data, sizeof(pcm_data));
#endif

#ifdef AUDIO_TEST_PLAYBACK_AUDIO_DUMP
        audio_dump_init(FRAME_LEN, sizeof(VOICE_PCM_T), rx_channel_num);
#endif

#ifdef STREAM_MCPS_ENABLE
        stream_mcps_start(g_stream_mcps_name, FRAME_LEN / (TX_SAMPLE_RATE / 1000), 3000);
#endif

#ifdef AF_STREAM_TUNING
        af_codec_tune(AUD_STREAM_NUM, 0);
#endif

        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
    } else {
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);

#ifdef AUDIO_WAVER_ENABLE
        awe_close();
#endif

#ifdef AF_STREAM_TUNING
        af_codec_tune(AUD_STREAM_NUM, 0);
#endif

        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);

#ifdef STREAM_MCPS_ENABLE
        stream_mcps_stop(g_stream_mcps_name);
#endif
        signal_generator_deinit();
#ifdef AUDIO_TEST_PLAYBACK_AUDIO_DUMP
        audio_dump_deinit();
#endif

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);

        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);

        TRACE(1, "[%s] OFF", __func__);
    }

    isRun=on;
    return 0;
}

static bool _playback_status = true;
int32_t audio_test_playback(uint32_t fs, uint32_t type, float gain)
{
    TRACE(0, "[%s] status: %d, type: %d", __func__, _playback_status, type);

    audio_test_playback_start(_playback_status, fs, type, gain);
    _playback_status = !_playback_status;

    return 0;
}