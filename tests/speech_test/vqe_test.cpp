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
#include "speech_test.h"
#include "cmsis_os.h"

#include "app_utils.h"
#include "audioflinger.h"
#include "app_overlay.h"
#include "hal_timer.h"

#include "arm_math.h"
#include "audio_dump.h"
#include "speech_cfg.h"

#include "vqe_impl.h"

#define CHANNEL_NUM         (SPEECH_CODEC_CAPTURE_CHANNEL_NUM)
#define PLAY_CHANNEL_NUM    (1)

#define CHAR_BYTES      (1)
#define SHORT_BYTES     (2)
#define INT_BYTES       (4)

#define SAMPLE_BITS     (16)
#define SAMPLE_BYTES    (SAMPLE_BITS / 8)


#define TX_SAMPLE_RATE  (16000)
#define RX_SAMPLE_RATE  (16000)


#define TX_FRAME_LEN    (256)
#define RX_FRAME_LEN    (256)

#define TX_BUF_SIZE   (TX_FRAME_LEN * CHANNEL_NUM * SAMPLE_BYTES * 2)
#define RX_BUF_SIZE   (RX_FRAME_LEN * PLAY_CHANNEL_NUM * SAMPLE_BYTES * 2)

#if SAMPLE_BYTES == SHORT_BYTES
typedef short   VQE_PCM_T;
#elif SAMPLE_BYTES == INT_BYTES
typedef int     VQE_PCM_T;
#else
#error "Invalid SAMPLE_BYTES!!!"
#endif

static uint8_t POSSIBLY_UNUSED codec_capture_buf[TX_BUF_SIZE];
static uint8_t POSSIBLY_UNUSED codec_playback_buf[RX_BUF_SIZE];

static uint32_t POSSIBLY_UNUSED codec_capture_cnt = 0;
static uint32_t POSSIBLY_UNUSED codec_playback_cnt = 0;

#define CODEC_STREAM_ID     AUD_STREAM_ID_0

#define VQE_MEM_POOL_SIZE    (1024*100)
static uint8_t POSSIBLY_UNUSED  g_vqe_heap_buf[VQE_MEM_POOL_SIZE];
static int POSSIBLY_UNUSED  g_vqe_heap_buf_size = VQE_MEM_POOL_SIZE;

// NOTE: Do not support cascade
// TODO: If want to support cascode, take care of the change including: sample rate, frame length, channel number and others 
static vqe_impl_t g_vqe_impl;

//load vqe algorithms
static void load_vqe_impl(vqe_impl_t vqe_impl)
{
    g_vqe_impl = vqe_impl;
}

static void vqe_init(void)
{
    speech_heap_init(g_vqe_heap_buf, g_vqe_heap_buf_size);

    // TX and RX use same parameters
    g_vqe_impl.init(TX_SAMPLE_RATE, TX_FRAME_LEN, CHANNEL_NUM, NULL);
}

static void vqe_deinit(void)
{
    g_vqe_impl.deinit();
}

static void vqe_tx_process(VQE_PCM_T *pcm_buf[], int pcm_len)
{
    g_vqe_impl.tx_process(pcm_buf, pcm_len);
}

static void vqe_rx_process(VQE_PCM_T *pcm_buf[], int pcm_len)
{
    g_vqe_impl.rx_process(pcm_buf, pcm_len);
}

static uint32_t codec_capture_callback(uint8_t *buf, uint32_t len)
{
    int pcm_len = len / sizeof(VQE_PCM_T) / CHANNEL_NUM;
    VQE_PCM_T *pcm_buf[CHANNEL_NUM];
    int interval_len = len * 2 / CHANNEL_NUM;

    for (int i=0; i<CHANNEL_NUM; i++) {
        pcm_buf[i] = (VQE_PCM_T *)(buf + i * interval_len);
    }

    // TRACE(2,"[%s] cnt = %d", __func__, codec_capture_cnt++);

    vqe_tx_process(pcm_buf, pcm_len);

    return len;
}

static uint32_t codec_playback_callback(uint8_t *buf, uint32_t len)
{
    int pcm_len = len / sizeof(VQE_PCM_T) / PLAY_CHANNEL_NUM;
    VQE_PCM_T *pcm_buf[PLAY_CHANNEL_NUM];
    int interval_len = len * 2 / PLAY_CHANNEL_NUM;

    for (int i=0; i<PLAY_CHANNEL_NUM; i++) {
        pcm_buf[i] = (VQE_PCM_T *)(buf + i * interval_len);
    }

    // TRACE(2,"[%s] cnt = %d", __func__, codec_playback_cnt++);

    vqe_rx_process(pcm_buf, pcm_len);

    return len;
}

static int vqe_start(bool on)
{
    int ret = 0;
    static bool isRun =  false;
    enum APP_SYSFREQ_FREQ_T freq = APP_SYSFREQ_208M;
    struct AF_STREAM_CONFIG_T stream_cfg;

    if (isRun == on)
    {
        return 0;
    }

    if (on)
    {
        TRACE(0,"vqe_start: ON");
        af_set_priority(AF_USER_TEST, osPriorityHigh);

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, freq);
        TRACE(1,"sys freq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));

        // APP_OVERLAY_HFP, APP_OVERLAY_A2DP
        app_overlay_select(APP_OVERLAY_HFP);

        load_vqe_impl(vqe_impl);
        load_vqe_impl(vqe_2mic_ns2);

        // Initialize Cqueue
        codec_capture_cnt = 0;
        codec_playback_cnt = 0;

        vqe_init();

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)CHANNEL_NUM;
        stream_cfg.data_size = TX_BUF_SIZE;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)TX_SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.chan_sep_buf = true;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = codec_capture_callback;
        stream_cfg.data_ptr = codec_capture_buf;

        TRACE(2,"codec capture sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "codec capture failed: %d", ret);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)PLAY_CHANNEL_NUM;
        stream_cfg.data_size = RX_BUF_SIZE;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)RX_SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.chan_sep_buf = true;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = codec_playback_callback;
        stream_cfg.data_ptr = codec_playback_buf;

        TRACE(2,"codec playback sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "codec playback failed: %d", ret);

        // Start
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
    }
    else
    {
        // Close stream
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);  
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);       

        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);

        vqe_deinit();

        app_overlay_unloadall();

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);

        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);

        TRACE(0,"vqe_start: OFF");
    }

    isRun=on;
    return 0;   
}

static bool vqe_test_status = true;
void vqe_test(void)
{
    TRACE(2,"[%s] status = %d", __func__, vqe_test_status);

    vqe_start(vqe_test_status);
    vqe_test_status = !vqe_test_status;
}