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

#include "audio_dump.h"
#include "speech_cfg.h"

static int POSSIBLY_UNUSED  tx_sample_rate = 8000;
static int POSSIBLY_UNUSED  rx_sample_rate = 8000;

#define FRAME_LEN       (128)
#define CHANNEL_NUM     (2)
#define TEMP_BUF_SIZE   (FRAME_LEN * CHANNEL_NUM * 2 * 2)

#define SPEECH_MEM_POOL_SIZE    (1024*100)
static uint8_t POSSIBLY_UNUSED  speech_buf[SPEECH_MEM_POOL_SIZE];

static uint8_t POSSIBLY_UNUSED codec_capture_buf[TEMP_BUF_SIZE];
static uint8_t POSSIBLY_UNUSED codec_playback_buf[TEMP_BUF_SIZE];

static uint8_t POSSIBLY_UNUSED codec_queue_buf[TEMP_BUF_SIZE];

static uint32_t POSSIBLY_UNUSED codec_capture_cnt = 0;
static uint32_t POSSIBLY_UNUSED codec_playback_cnt = 0;

static int16_t POSSIBLY_UNUSED mic0_pcm_buf[FRAME_LEN];
static int16_t POSSIBLY_UNUSED mic1_pcm_buf[FRAME_LEN];

#define CODEC_STREAM_ID     AUD_STREAM_ID_0

AqeKwsConfig kws_cfg;
AqeKwsState *kws_st = NULL;
uint32_t kws_cnt=0;

static uint32_t codec_capture_callback(uint8_t *buf, uint32_t len)
{
    short POSSIBLY_UNUSED *pcm_buf = (short*)buf;
    int pcm_len = len / 2;
    // TRACE(2,"[%s] cnt = %d", __func__, codec_capture_cnt++);
    // TRACE(2,"[%s] pcm_len = %d", __func__, pcm_len);

    memcpy(codec_queue_buf, buf, len);

    audio_dump_clear_up();

    for (int i=0; i<FRAME_LEN; i++)
    {
        mic0_pcm_buf[i] = pcm_buf[CHANNEL_NUM*i + 0];
        mic1_pcm_buf[i] = pcm_buf[CHANNEL_NUM*i + 1];
    }

    audio_dump_add_channel_data(0, mic0_pcm_buf, FRAME_LEN);

    audio_dump_add_channel_data(1, mic1_pcm_buf, FRAME_LEN);

    audio_dump_run();

    int16_t thres_tmp[1] = {77};
    int32_t kws_ret=0;
    // FRAME_LEN: 128 * 19
    kws_ret = aqe_kws_process(kws_st, mic0_pcm_buf, FRAME_LEN, thres_tmp);

    if (kws_ret) {
        kws_cnt++;
        TRACE(2, "[KWS] ret: %d, cnt: %d", kws_ret, kws_cnt);
    }

    // speech_tx_process(pcm_buf, pcm_len, &pcm_buf, &pcm_len);
    
    // TRACE(0,"[test] trace manager!!!");

    // TRACE(0,"[audio dump] Test huoyj");
    // TRACE(0,"[audio dump] huoyj AUDIO_DUMP")

    return pcm_len * 2;
}

static uint32_t codec_playback_callback(uint8_t *buf, uint32_t len)
{
    short POSSIBLY_UNUSED *pcm_buf = (short*)buf;
    int pcm_len = len / 2;
    // TRACE(2,"[%s] cnt = %d", __func__, codec_playback_cnt++);


    memcpy(buf, codec_queue_buf, len);

    // speech_rx_process(pcm_buf, pcm_len, &pcm_buf, &pcm_len);

    // TRACE(0,"[test] trace manager!!!");

    // TRACE(0,"[audio dump] Test huoyj");
    // TRACE(0,"[audio dump] huoyj AUDIO_DUMP")

    return pcm_len * 2;
}

static int test_start(bool on)
{
    int ret = 0;
    static bool isRun =  false;
    enum APP_SYSFREQ_FREQ_T freq = APP_SYSFREQ_104M;
    struct AF_STREAM_CONFIG_T stream_cfg;

    if (isRun == on)
    {
        return 0;
    }

    if (on)
    {
        af_set_priority(AF_USER_TEST, osPriorityHigh);
        freq = APP_SYSFREQ_104M;

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, freq);
        TRACE(1,"bt_sco_player: app_sysfreq_req %d", freq);
        TRACE(1,"sys freq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));

        app_overlay_select(APP_OVERLAY_HFP);

        // app_overlay_select(APP_OVERLAY_HFP);
        
        // Initialize Cqueue
        codec_capture_cnt = 0;
        codec_playback_cnt = 0;

        // Initialize stream process
        // speech_init(tx_sample_rate, FRAME_LEN, FRAME_LEN, rx_frame_len, speech_buf, speech_len);

        speech_heap_init(speech_buf, sizeof(speech_buf));
        kws_st = aqe_kws_create(tx_sample_rate, FRAME_LEN, &kws_cfg);

        audio_dump_init(FRAME_LEN, sizeof(short), CHANNEL_NUM);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.data_size = TEMP_BUF_SIZE;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)tx_sample_rate;
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.vol = 12;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = codec_capture_callback;
        stream_cfg.data_ptr = codec_capture_buf;

        TRACE(2,"codec capture sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "codec capture failed: %d", ret);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.data_size = TEMP_BUF_SIZE;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)rx_sample_rate;
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.vol = 12;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = codec_playback_callback;
        stream_cfg.data_ptr = codec_playback_buf;

        TRACE(2,"codec playback sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "codec playback failed: %d", ret);

        // Start
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
    }
    else
    {
        // Close stream
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);       
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);  

        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);

        // deinitialize stream process
        aqe_kws_destroy(kws_st);

        // speech_deinit();

        TRACE(0,"bt_sco_player off");
        // app_overlay_unloadall();
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);
    }

    isRun=on;
    return 0;   
}

void kws_test(void)
{
    TRACE(1,"[%s]...", __func__);

    test_start(true);
}