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
// #include "local_wav.h"

#define AUDIO_STREAM_TEST_AUDIO_DUMP
#if defined(AUDIO_DEBUG_VIA_TOTA) || defined(AUDIO_DEBUG_VIA_SPP)
#define AUDIO_STREAM_VPU
#endif

// #define AUDIO_STREAM_PLAYBACK
// #define AF_STREAM_TUNING
// #define AUDIO_STREAM_VPU
// #define DEBUG_DUMP_CNT
// #define DEBUG_ADDA_LOOP
// #define STREAM_MCPS_ENABLE
// #define AUDIO_STREAM_TEST_1K_TONE

#define CHAR_BYTES          (1)
#define SHORT_BYTES         (2)
#define INT_BYTES           (4)

#define SAMPLE_BITS         (16)
#define SAMPLE_BYTES        (2 * ((SAMPLE_BITS + 8) / 16))

#define FRAME_LEN           (128)

#define TX_SAMPLE_RATE      (16000)
#define RX_SAMPLE_RATE      (16000)

#define TX_CHANNEL_NUM_MAX  (4)
#define RX_CHANNEL_NUM_MAX  (2)

#define TX_FRAME_BUF_SIZE   (FRAME_LEN * SAMPLE_BYTES * 2)
#define RX_FRAME_BUF_SIZE   (FRAME_LEN * SAMPLE_BYTES * 2)

#if SAMPLE_BYTES == SHORT_BYTES
typedef short   VOICE_PCM_T;
#elif SAMPLE_BYTES == INT_BYTES
typedef int     VOICE_PCM_T;
#else
#error "Invalid SAMPLE_BYTES!!!"
#endif

#define CODEC_STREAM_ID     AUD_STREAM_ID_0

static uint8_t POSSIBLY_UNUSED codec_capture_buf[TX_FRAME_BUF_SIZE * TX_CHANNEL_NUM_MAX];
static uint8_t POSSIBLY_UNUSED codec_playback_buf[RX_FRAME_BUF_SIZE * RX_CHANNEL_NUM_MAX];

static uint32_t POSSIBLY_UNUSED codec_capture_cnt = 0;
static uint32_t POSSIBLY_UNUSED codec_playback_cnt = 0;

static uint32_t tx_channel_num = 0;
static uint32_t rx_channel_num = 0;

#ifdef AUDIO_STREAM_TEST_LOCAL_PCM
static const VOICE_PCM_T pcm_data[] = {
// use this script: pcm2array.py
#include "pcm_file.h"
};
#endif

#if defined(DEBUG_ADDA_LOOP)
static VOICE_PCM_T adda_loop_buf[FRAME_LEN];
#endif

#if defined(DEBUG_DUMP_CNT)
static int16_t dump_pcm_cnt = 0;
#endif

#ifdef STREAM_MCPS_ENABLE
#include "stream_mcps.h"
static const char *g_stream_mcps_name = "audio_test_stream";
#endif

#ifdef AF_STREAM_TUNING
static uint32_t g_capture_ticks = 0;
static uint32_t g_playback_ticks = 0;
#endif

#ifdef AUDIO_STREAM_VPU
extern void bt_sco_i2s_sync_tuning_reset(void);
static uint32_t g_vpu_ch_map = 0;
static uint32_t g_mic_dump_ch = 0;
static uint32_t g_vpu_dump_ch = 0;
#endif

uint32_t hal_aud_get_ch_num(uint32_t ch_map)
{
    int i = 0;

    ch_map &= (AUD_CHANNEL_MAP_ALL);
    while (ch_map) {
        if (ch_map & 0x1) {
            i++;
        }
        ch_map >>= 1;
    }
    return i;
}

static uint32_t codec_capture_callback(uint8_t *buf, uint32_t len)
{
    int POSSIBLY_UNUSED frame_len = len / sizeof(VOICE_PCM_T) / tx_channel_num;
    VOICE_PCM_T POSSIBLY_UNUSED *pcm_buf[TX_CHANNEL_NUM_MAX];
    int interval_len = len * 2 / tx_channel_num;

#ifdef AF_STREAM_TUNING
    uint32_t ticks = hal_fast_sys_timer_get();
    TRACE(3, "[%s] %4d: %dus", __func__, codec_capture_cnt++, FAST_TICKS_TO_US(ticks - g_capture_ticks));
    g_capture_ticks = ticks;

    af_codec_tune(AUD_STREAM_PLAYBACK, 0.005);
#endif

    for (int i=0; i<tx_channel_num; i++) {
        pcm_buf[i] = (VOICE_PCM_T *)(buf + i * interval_len);
#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
#ifdef AUDIO_STREAM_VPU
        if (g_mic_dump_ch > 0)
#endif
        {
            audio_dump_add_channel_data(i, pcm_buf[i], frame_len);
        }
#endif
    }

#ifdef AUDIO_STREAM_VPU
    for (uint32_t i=0, dump_ch=0; i<SPEECH_BS_CHANNEL_QTY; i++) {
        if (g_vpu_ch_map & (AUD_CHANNEL_MAP_VPU_X << i)) {
            speech_bone_sensor_get_data(pcm_buf[0], frame_len, i, SAMPLE_BITS);
#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
            audio_dump_add_channel_data(g_mic_dump_ch + dump_ch, pcm_buf[0], frame_len);
            dump_ch++;
#endif
        }
    }
#endif
    // TRACE(2,"[%s] cnt = %d", __func__, codec_capture_cnt++);

#ifdef STREAM_MCPS_ENABLE
    stream_mcps_run_pre(g_stream_mcps_name);
    osDelay(5);
    stream_mcps_run_post(g_stream_mcps_name);
#endif

#if defined(DEBUG_ADDA_LOOP)
    memcpy(adda_loop_buf, pcm_buf[0], frame_len * sizeof(VOICE_PCM_T));
#endif

#if defined(DEBUG_DUMP_CNT)
    for (int i=0; i<frame_len; i++) {
        pcm_buf[0][i] = dump_pcm_cnt++;
    }
#endif

#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
    audio_dump_run();
#endif

    return len;
}

static uint32_t codec_playback_callback(uint8_t *buf, uint32_t len)
{
    int POSSIBLY_UNUSED frame_len = len / sizeof(VOICE_PCM_T) / rx_channel_num;

    VOICE_PCM_T POSSIBLY_UNUSED *pcm_buf[RX_CHANNEL_NUM_MAX];
    int interval_len = len * 2 / rx_channel_num;

#ifdef AF_STREAM_TUNING
    uint32_t ticks = hal_fast_sys_timer_get();
    TRACE(3, "[%s] %4d: %dus", __func__, codec_playback_cnt++, FAST_TICKS_TO_US(ticks - g_playback_ticks));
    g_playback_ticks = ticks;
#endif

    for (int i=0; i<rx_channel_num; i++) {
        pcm_buf[i] = (VOICE_PCM_T *)(buf + i * interval_len);
    }

#if defined(DEBUG_ADDA_LOOP)
    memcpy(pcm_buf[0], adda_loop_buf, frame_len * sizeof(VOICE_PCM_T));
#endif

#ifdef AUDIO_STREAM_TEST_1K_TONE
    signal_generator_loop_get_data(pcm_buf[0], frame_len);
    for (int i=1; i<rx_channel_num; i++) {
        memcpy(pcm_buf[i], pcm_buf[0], frame_len * sizeof(VOICE_PCM_T));
    }
#endif

#ifdef AUDIO_STREAM_TEST_LOCAL_PCM
    local_pcm_loop_get_data((uint8_t *)pcm_buf[0], frame_len *sizeof(VOICE_PCM_T));
    for (int i=1; i<rx_channel_num; i++) {
        memcpy(pcm_buf[i], pcm_buf[0], frame_len * sizeof(VOICE_PCM_T));
    }
#endif

    // TRACE(2,"[%s] cnt = %d", __func__, codec_playback_cnt++);

    return len;
}

int audio_test_stream_start(bool on, uint32_t mic_ch_map)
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

        // Initialize Cqueue
        codec_capture_cnt = 0;
        codec_playback_cnt = 0;

#if defined(DEBUG_DUMP_CNT)
        dump_pcm_cnt = 0;
#endif

#ifdef AUDIO_STREAM_VPU
        g_vpu_ch_map = mic_ch_map & AUD_CHANNEL_MAP_VPU_ALL;
        g_vpu_dump_ch = hal_aud_get_ch_num(g_vpu_ch_map);

        mic_ch_map &= AUD_CHANNEL_MAP_ALL;
        g_mic_dump_ch = hal_aud_get_ch_num(mic_ch_map);

        TRACE(3, "[%s] MIC map: %x, ch: %d", __func__, mic_ch_map, g_mic_dump_ch);
        TRACE(3, "[%s] VPU map: %x, ch: %d", __func__, g_vpu_ch_map, g_vpu_dump_ch);
#endif

        if (mic_ch_map) {
            tx_channel_num = hal_codec_get_input_map_chan_num(mic_ch_map);
        } else {
            tx_channel_num = hal_codec_get_input_path_chan_num(AUD_INPUT_PATH_MAINMIC);
        }
        ASSERT(tx_channel_num <= TX_CHANNEL_NUM_MAX, "[%s] tx_channel_num(%d) > TX_CHANNEL_NUM_MAX", __func__, tx_channel_num);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = tx_channel_num;
        if (mic_ch_map) {
            stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)mic_ch_map;
        }
        stream_cfg.data_size = TX_FRAME_BUF_SIZE * tx_channel_num;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)TX_SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.chan_sep_buf = true;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = codec_capture_callback;
        stream_cfg.data_ptr = codec_capture_buf;

        TRACE(3, "[%s] Capture: sample rate: %d, data size: %d, channel num: %d", __func__, stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "codec capture failed: %d", ret);

        rx_channel_num = RX_CHANNEL_NUM_MAX;

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = rx_channel_num;
        stream_cfg.data_size = RX_FRAME_BUF_SIZE * rx_channel_num;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)RX_SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.chan_sep_buf = true;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = codec_playback_callback;
        stream_cfg.data_ptr = codec_playback_buf;

#ifdef AUDIO_STREAM_PLAYBACK
        TRACE(3, "[%s] Playback: sample rate: %d, data_size: %d, channel num: %d", __func__, stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "codec playback failed: %d", ret);
#endif

#ifdef AUDIO_STREAM_VPU
        bt_sco_i2s_sync_tuning_reset();
        speech_bone_sensor_open(TX_SAMPLE_RATE, FRAME_LEN);
#endif

#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
        audio_dump_init(FRAME_LEN, sizeof(VOICE_PCM_T),
#ifdef AUDIO_STREAM_VPU
        g_mic_dump_ch + g_vpu_dump_ch
#else
        tx_channel_num
#endif
        );
#endif

#ifdef AUDIO_STREAM_TEST_1K_TONE
        signal_generator_init(SG_TYPE_TONE_1KHz, stream_cfg.sample_rate, stream_cfg.bits, 1, 0);
#endif

#ifdef AUDIO_STREAM_TEST_LOCAL_PCM
        local_pcm_init((uint8_t *)pcm_data, sizeof(pcm_data));
#endif

#ifdef STREAM_MCPS_ENABLE
        stream_mcps_start(g_stream_mcps_name, FRAME_LEN / (TX_SAMPLE_RATE / 1000), 3000);
#endif

#ifdef AF_STREAM_TUNING
        af_codec_tune(AUD_STREAM_NUM, 0);
#endif

        // Start
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
#ifdef AUDIO_STREAM_PLAYBACK
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif
#ifdef AUDIO_STREAM_VPU
        speech_bone_sensor_start();
#endif
    } else {
        // Close stream
#ifdef AUDIO_STREAM_PLAYBACK
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
#ifdef AUDIO_STREAM_VPU
        speech_bone_sensor_stop();
#endif

#ifdef AF_STREAM_TUNING
        af_codec_tune(AUD_STREAM_NUM, 0);
#endif

#ifdef STREAM_MCPS_ENABLE
        stream_mcps_stop(g_stream_mcps_name);
#endif

#ifdef AUDIO_STREAM_TEST_1K_TONE
        signal_generator_deinit();
#endif

        audio_dump_deinit();

#ifdef AUDIO_STREAM_VPU
        speech_bone_sensor_close();
#endif
#ifdef AUDIO_STREAM_PLAYBACK
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);

        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);

        TRACE(1, "[%s] OFF", __func__);
    }

    isRun=on;
    return 0;
}

static bool audio_test_stream_status = true;
int32_t audio_test_stream(uint32_t mic_ch_map)
{
    TRACE(0, "[%s] status = %d, mic_ch_map: 0x%x", __func__, audio_test_stream_status, mic_ch_map);

    audio_test_stream_start(audio_test_stream_status, mic_ch_map);
    audio_test_stream_status = !audio_test_stream_status;

    return 0;
}