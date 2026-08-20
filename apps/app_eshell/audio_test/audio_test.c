/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifdef UTILS_ESHELL_AUDIO_TEST
#include "stdlib.h"
#include "string.h"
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
#include "eshell.h"
#include "app_eshell.h"
#include "cqueue.h"

#ifdef AUDIO_DEBUG_VIA_TOTA
#define AUDIO_STREAM_TEST_AUDIO_DUMP
#endif

// #define DEBUG_DUMP_CNT
#define DEBUG_ADDA_LOOP
// #define STREAM_MCPS_ENABLE
// #define AUDIO_STREAM_TEST_1K_TONE
// #define AUDIO_STREAM_TEST_LOCAL_PCM

#define AUDIO_STREAM_CAPTURE
#define AUDIO_STREAM_PLAYBACK

#define CHAR_BYTES                  (1)
#define SHORT_BYTES                 (2)
#define INT_BYTES                   (4)

#define SAMPLE_BITS                 (24)
#define SAMPLE_BYTES                (2 * ((SAMPLE_BITS + 8) / 16))

#define CAP_CHANNEL_NUM_MAX         (2)
#define PLAYBACK_CHANNEL_NUM_MAX    (2)

#define CAP_SAMPLE_RATE             (48000)
#define PLAYBACK_SAMPLE_RATE        (48000)

#define CAP_PLAYBACK_SIZE_RATIO     2   // 2ms

#define FRAME_LEN                   (((PLAYBACK_SAMPLE_RATE / 1000 * SAMPLE_BYTES) * PLAYBACK_CHANNEL_NUM_MAX) * CAP_PLAYBACK_SIZE_RATIO)

#define CAP_FRAME_BUF_SIZE          (FRAME_LEN * 2)
#define PLAYBACK_FRAME_BUF_SIZE     (FRAME_LEN * 2)

#if SAMPLE_BYTES == SHORT_BYTES
typedef short   VOICE_PCM_T;
#elif SAMPLE_BYTES == INT_BYTES
typedef int     VOICE_PCM_T;
#else
#error "Invalid SAMPLE_BYTES!!!"
#endif

#define CODEC_STREAM_ID     AUD_STREAM_ID_0

static uint8_t POSSIBLY_UNUSED codec_capture_buf[CAP_FRAME_BUF_SIZE];
static uint8_t POSSIBLY_UNUSED codec_playback_buf[PLAYBACK_FRAME_BUF_SIZE];

static uint32_t POSSIBLY_UNUSED codec_capture_cnt = 0;
static uint32_t POSSIBLY_UNUSED codec_playback_cnt = 0;
static uint32_t cap_channel_num = 0;
static uint32_t playback_channel_num = 0;

#ifdef DEBUG_ADDA_LOOP
#define ADC_LOOP_DAC_QUEUE_BUFFER_SIZE  (FRAME_LEN * 4)
static CQueue adc_loop_dac_queue;
static uint8_t adc_loop_dac_queue_buf[ADC_LOOP_DAC_QUEUE_BUFFER_SIZE];
#endif

#ifdef AUDIO_STREAM_TEST_LOCAL_PCM
static const VOICE_PCM_T pcm_data[] = {
// use this script: pcm2array.py
// #include "pcm_file.h"
};
#endif

#if defined(DEBUG_DUMP_CNT)
static int16_t dump_pcm_cnt = 0;
#endif

#ifdef STREAM_MCPS_ENABLE
#include "stream_mcps.h"
static const char *g_stream_mcps_name = "audio_test_stream";
#endif

static uint32_t app_stream_codec_capture_callback(uint8_t *buf, uint32_t len)
{
    int POSSIBLY_UNUSED frame_len = len / sizeof(VOICE_PCM_T) / cap_channel_num;
    VOICE_PCM_T POSSIBLY_UNUSED *pcm_buf[CAP_CHANNEL_NUM_MAX];
    int interval_len = len * 2 / cap_channel_num;

    for (int i=0; i<cap_channel_num; i++) {
        pcm_buf[i] = (VOICE_PCM_T *)(buf + i * interval_len);
#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
        audio_dump_add_channel_data(i, pcm_buf[i], frame_len);
#endif
    }

    // TRACE(2,"[%s] buf[0x%08x,0x%08x] len:%d interval_len:%d frame_len:%d cnt = %d", __func__, buf[0], buf[len - 8],len, interval_len, frame_len, codec_capture_cnt++);

#ifdef STREAM_MCPS_ENABLE
    stream_mcps_run_pre(g_stream_mcps_name);
    osDelay(5);
    stream_mcps_run_post(g_stream_mcps_name);
#endif

#if defined(DEBUG_ADDA_LOOP)
    static uint32_t adc_cb_count = 0;
    POSSIBLY_UNUSED uint32_t queue_len = 0;

    if (CQ_OK != EnCQueue(&adc_loop_dac_queue, buf, len)) {
        TRACE(0,"adc en queue error.");
    }
    queue_len = LengthOfCQueue(&adc_loop_dac_queue);
    if (adc_cb_count++ % 100 == 0) {
        TRACE(0,"[adc_cb] queue_len = %d len:%d", queue_len, len);
    }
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

static uint32_t app_stream_codec_playback_callback(uint8_t *buf, uint32_t len)
{
    // TRACE(2, "%s %d FRAME_LEN:%d buf[0x%08x, 0x%08x],len:%d", __func__, __LINE__, FRAME_LEN,  buf[0], buf[len - 8], len);
    int POSSIBLY_UNUSED frame_len = len / sizeof(VOICE_PCM_T) / playback_channel_num;
    VOICE_PCM_T POSSIBLY_UNUSED *pcm_buf[PLAYBACK_CHANNEL_NUM_MAX];
    int interval_len = len * 2 / playback_channel_num;

    for (int i=0; i<playback_channel_num; i++) {
        pcm_buf[i] = (VOICE_PCM_T *)(buf + i * interval_len);
    }

#if defined(DEBUG_ADDA_LOOP)
    static uint32_t dac_cb_count = 0;
    POSSIBLY_UNUSED uint32_t queue_len = 0;

    if (CQ_OK != PeekCQueueToBuf(&adc_loop_dac_queue, buf, len)) {
        TRACE(0,"dac peek queue error.");
    }
    if (CQ_OK != DeCQueue(&adc_loop_dac_queue, NULL, len)) {
        TRACE(0,"dac de queue error.");
    }
    queue_len = LengthOfCQueue(&adc_loop_dac_queue);
    if (dac_cb_count++ % 100 == 0) {
        TRACE(0,"[dac_cb] queue_len = %d len:%d", queue_len, len);
    }
#endif

#ifdef AUDIO_STREAM_TEST_1K_TONE
    signal_generator_loop_get_data((void *)pcm_buf[0], frame_len);
    for (int i=1; i<playback_channel_num; i++) {
        memcpy(pcm_buf[i], pcm_buf[0], frame_len * sizeof(VOICE_PCM_T));
    }
#endif

#ifdef AUDIO_STREAM_TEST_LOCAL_PCM
    local_pcm_loop_get_data((uint8_t *)pcm_buf[0], frame_len *sizeof(VOICE_PCM_T));
    for (int i=1; i<playback_channel_num; i++) {
        memcpy(pcm_buf[i], pcm_buf[0], frame_len * sizeof(VOICE_PCM_T));
    }
#endif

    if (codec_playback_cnt++ % 100 == 0) {
        TRACE(2,"[%s] cnt = %d", __func__, codec_playback_cnt);
    }

    return len;
}

int app_audio_stream_start(bool on)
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
#ifdef DEBUG_ADDA_LOOP
        static uint8_t q_inited = 0;
         if (!q_inited) {
            InitCQueue(&adc_loop_dac_queue, ADC_LOOP_DAC_QUEUE_BUFFER_SIZE, (CQItemType *)adc_loop_dac_queue_buf);
            q_inited = 1;
        }
#endif
        af_set_priority(AF_USER_TEST, osPriorityHigh);
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, freq);
        TRACE(2, "[%s] sys freq calc : %d\n", __func__, hal_sys_timer_calc_cpu_freq(5, 0));

        // Initialize Cqueue
        codec_capture_cnt = 0;
        codec_playback_cnt = 0;

#if defined(DEBUG_DUMP_CNT)
        dump_pcm_cnt = 0;
#endif

        cap_channel_num = hal_codec_get_input_path_chan_num(AUD_INPUT_PATH_MAINMIC);
        TRACE(2, "%s %d cap_channel_num:%d", __func__, __LINE__, cap_channel_num);
        cap_channel_num = AUD_CHANNEL_NUM_2;
        ASSERT(cap_channel_num <= CAP_CHANNEL_NUM_MAX, "[%s] cap_channel_num(%d) > CAP_CHANNEL_NUM_MAX", __func__, cap_channel_num);

        TRACE(2, "%s %d CAP CH_NUM:%d, sample:%d", __func__, __LINE__, cap_channel_num, CAP_SAMPLE_RATE);
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = cap_channel_num;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)CAP_SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        // stream_cfg.chan_sep_buf = true;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        stream_cfg.handler = app_stream_codec_capture_callback;
        stream_cfg.data_ptr = codec_capture_buf;
        stream_cfg.data_size = CAP_FRAME_BUF_SIZE;

#ifdef AUDIO_STREAM_CAPTURE
        TRACE(3, "[%s] Capture: sample rate: %d, data size: %d, channel num: %d", __func__, stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "codec capture failed: %d", ret);
#endif

        playback_channel_num = PLAYBACK_CHANNEL_NUM_MAX;
        TRACE(2, "%s %d PLAYBACK CH_NUM:%d, sample:%d", __func__, __LINE__, playback_channel_num, PLAYBACK_SAMPLE_RATE);
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = playback_channel_num;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)PLAYBACK_SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        // stream_cfg.chan_sep_buf = true;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = app_stream_codec_playback_callback;
        stream_cfg.data_ptr = codec_playback_buf;
        stream_cfg.data_size = PLAYBACK_FRAME_BUF_SIZE;

#ifdef AUDIO_STREAM_PLAYBACK
        TRACE(3, "[%s] Playback: sample rate: %d, data_size: %d, channel num: %d", __func__, stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "codec playback failed: %d", ret);
#endif

#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
        audio_dump_init(FRAME_LEN, sizeof(VOICE_PCM_T), cap_channel_num);
#endif

#ifdef AUDIO_STREAM_TEST_1K_TONE
        signal_generator_init(SG_TYPE_TONE_1KHz, stream_cfg.sample_rate, stream_cfg.bits, 1, -6.0);
#endif

#ifdef AUDIO_STREAM_TEST_LOCAL_PCM
        TRACE(2, "-----%s %d size:%d----", __func__, __LINE__, sizeof(pcm_data));
        local_pcm_init((uint8_t *)pcm_data, sizeof(pcm_data));
#endif

#ifdef STREAM_MCPS_ENABLE
        stream_mcps_start(g_stream_mcps_name, FRAME_LEN / (CAP_SAMPLE_RATE / 1000), 3000);
#endif

        // Start
#ifdef AUDIO_STREAM_CAPTURE
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
#endif
#ifdef AUDIO_STREAM_PLAYBACK
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif
    } else {
        // Close stream
#ifdef AUDIO_STREAM_PLAYBACK
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif
#ifdef AUDIO_STREAM_CAPTURE
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
#endif
#ifdef STREAM_MCPS_ENABLE
        stream_mcps_stop(g_stream_mcps_name);
#endif

#ifdef AUDIO_STREAM_TEST_1K_TONE
        signal_generator_deinit();
#endif

#if defined(AUDIO_STREAM_TEST_AUDIO_DUMP)
        audio_dump_deinit();
#endif
#ifdef AUDIO_STREAM_PLAYBACK
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif
#ifdef AUDIO_STREAM_CAPTURE
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
#endif
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);

        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);

        TRACE(1, "[%s] OFF", __func__);
    }

    isRun=on;
    return 0;
}

void app_audio_stream_test(int argc, char *argv[])
{
    static int stream_on = 0;

    if (argc >=2) {
        stream_on = atoi(argv[1]);
    } else {
        stream_on = !stream_on;
    }
    eshell_putstring("[%s] status = %d", __func__, stream_on);

    app_audio_stream_start(stream_on);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_AUDIO, "audio_test", "none", app_audio_stream_test);

#endif
