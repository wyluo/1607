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

#include "arm_math.h"
#include "audio_dump.h"

// #include "bt_sco_chain.h"

#define AF_NON_INTERLEAVE_MODE      (true)

#if defined(HW_DC_FILTER_WITH_IIR)
#include "hw_filter_codec_iir.h"
#include "hw_codec_iir_process.h"

static hw_filter_codec_iir_cfg POSSIBLY_UNUSED adc_iir_cfg = {
    .bypass = 0,
    .iir_device = HW_CODEC_IIR_ADC,
#if 1
    .iir_cfg = {
        .iir_filtes_l = {
            .iir_bypass_flag = 0,
            .iir_counter = 1,
            .iir_coef = {
                    {{0.994406, -1.988812, 0.994406}, {1.000000, -1.988781, 0.988843}}, // iir_designer('highpass', 0, 20, 0.7, 16000);
                    // {{8.0, 0.0, 0.0}, {1.0, 0.0, 0.0}},
            }
        },
        .iir_filtes_r = {
            .iir_bypass_flag = 0,
            .iir_counter = 1,
            .iir_coef = {
                    {{0.755443, -1.510886, 0.755443}, {1.000000, -1.451106, 0.570666}},
                    // {{0.994406, -1.988812, 0.994406}, {1.000000, -1.988781, 0.988843}},
                    // {{1.0, 0.0, 0.0}, {1.0, 0.0, 0.0}},
            }
        }
    }
#else
    .iir_cfg = {
        .gain0 = 0,
        .gain1 = 0,
        .num = 1,
        .param = {
            {IIR_TYPE_HIGH_PASS, 0,   1000.0,   0.7},
        }
    }
#endif
};

static hw_filter_codec_iir_state *hw_filter_codec_iir_st;
#endif

static int POSSIBLY_UNUSED  tx_sample_rate = 16000;
static int POSSIBLY_UNUSED  rx_sample_rate = 16000;
static int POSSIBLY_UNUSED  tx_frame_len = 256;
static int POSSIBLY_UNUSED  rx_frame_len = 256;

#define CHAR_BYTES      (1)
#define SHORT_BYTES     (2)
#define INT_BYTES       (4)

#define SAMPLE_BITS     (16)
#define FRAME_LEN       (256)
#define CHANNEL_NUM     (2)
#define SAMPLE_BYTES    (SAMPLE_BITS / 8)
#define TEMP_BUF_SIZE   (FRAME_LEN * CHANNEL_NUM * SAMPLE_BYTES * 2)

#if SAMPLE_BYTES == SHORT_BYTES
typedef short   PCM_T;
#elif SAMPLE_BYTES == INT_BYTES
typedef int     PCM_T;
#else
#error "Invalid SAMPLE_BYTES!!!"
#endif

#define SPEECH_MEM_POOL_SIZE    (1024*100)
static uint8_t POSSIBLY_UNUSED  speech_buf[SPEECH_MEM_POOL_SIZE];
static int POSSIBLY_UNUSED  speech_len = SPEECH_MEM_POOL_SIZE;


static uint32_t POSSIBLY_UNUSED codec_capture_buf_len = TEMP_BUF_SIZE;
static uint32_t POSSIBLY_UNUSED codec_playback_buf_len = TEMP_BUF_SIZE;

static uint8_t POSSIBLY_UNUSED codec_capture_buf[TEMP_BUF_SIZE];
static uint8_t POSSIBLY_UNUSED codec_playback_buf[TEMP_BUF_SIZE];

static uint8_t POSSIBLY_UNUSED codec_queue_buf[TEMP_BUF_SIZE];

static uint32_t POSSIBLY_UNUSED codec_capture_cnt = 0;
static uint32_t POSSIBLY_UNUSED codec_playback_cnt = 0;

static PCM_T POSSIBLY_UNUSED mic0_pcm_buf[FRAME_LEN];
static PCM_T POSSIBLY_UNUSED mic1_pcm_buf[FRAME_LEN];

#define CODEC_STREAM_ID     AUD_STREAM_ID_0

static uint32_t codec_capture_callback(uint8_t *buf, uint32_t len)
{
    PCM_T POSSIBLY_UNUSED *pcm_buf = (PCM_T *)buf;
    int pcm_len = len / sizeof(PCM_T);
    TRACE(2,"[%s] cnt = %d", __func__, codec_capture_cnt++);

    audio_dump_clear_up();

#if AF_NON_INTERLEAVE_MODE
    memcpy(codec_queue_buf, buf, len / 2);
    memcpy(codec_queue_buf + len / 2, buf + len, len / 2);

    // Take care of pcm_len, you must skip len from buf address to find other channel data.
    for (int i = 0; i < FRAME_LEN; i++)
    {
        mic0_pcm_buf[i] = pcm_buf[i];
        mic1_pcm_buf[i] = pcm_buf[i + pcm_len];
    }
#else
    memcpy(codec_queue_buf, buf, len);

    for (int i = 0; i < FRAME_LEN; i++)
    {
        mic0_pcm_buf[i] = pcm_buf[CHANNEL_NUM * i + 0];
        mic1_pcm_buf[i] = pcm_buf[CHANNEL_NUM * i + 1];
    }
#endif

    audio_dump_add_channel_data(0, mic0_pcm_buf, FRAME_LEN);
    audio_dump_add_channel_data(1, mic1_pcm_buf, FRAME_LEN);

    audio_dump_run();

    // speech_tx_process(pcm_buf, pcm_len, &pcm_buf, &pcm_len);
    
    return pcm_len * sizeof(PCM_T);
}

static uint32_t codec_playback_callback(uint8_t *buf, uint32_t len)
{
    PCM_T POSSIBLY_UNUSED *pcm_buf = (PCM_T *)buf;
    int pcm_len = len / sizeof(PCM_T);
    TRACE(2,"[%s] cnt = %d", __func__, codec_playback_cnt++);

#if AF_NON_INTERLEAVE_MODE
    memcpy(buf, codec_queue_buf, len / 2);
    memcpy(buf + len, codec_queue_buf + len / 2, len / 2);
#else
    memcpy(buf, codec_queue_buf, len);
#endif

    // speech_rx_process(pcm_buf, pcm_len, &pcm_buf, &pcm_len);

    return pcm_len * sizeof(PCM_T);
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
        freq = APP_SYSFREQ_208M;

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, freq);
        TRACE(1,"bt_sco_player: app_sysfreq_req %d", freq);
        //TRACE(1,"sys freq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));

        // app_overlay_select(APP_OVERLAY_HFP);
        
        // Initialize Cqueue
        codec_capture_cnt = 0;
        codec_playback_cnt = 0;

        // Initialize stream process
        // speech_init(tx_sample_rate, tx_frame_len, rx_sample_rate, rx_frame_len, speech_buf, speech_len);

        audio_dump_init(FRAME_LEN, sizeof(PCM_T), CHANNEL_NUM);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)CHANNEL_NUM;
        stream_cfg.data_size = TEMP_BUF_SIZE;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)tx_sample_rate;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.chan_sep_buf = AF_NON_INTERLEAVE_MODE;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = codec_capture_callback;
        stream_cfg.data_ptr = codec_capture_buf;

        TRACE(2,"codec capture sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "codec capture failed: %d", ret);

#if defined(HW_DC_FILTER_WITH_IIR)
        hw_filter_codec_iir_st = hw_filter_codec_iir_create(stream_cfg.sample_rate, stream_cfg.channel_num, stream_cfg.bits, &adc_iir_cfg);
#endif

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)CHANNEL_NUM;
        stream_cfg.data_size = TEMP_BUF_SIZE;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)rx_sample_rate;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.chan_sep_buf = AF_NON_INTERLEAVE_MODE;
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

#if defined(HW_DC_FILTER_WITH_IIR)
        hw_filter_codec_iir_destroy(hw_filter_codec_iir_st);
#endif

        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);

        // deinitialize stream process
        // speech_deinit();

        TRACE(0,"bt_sco_player off");
        // app_overlay_unloadall();
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);
    }

    isRun=on;
    return 0;   
}

static bool loop_test_status = true;
void loop_test(void)
{
    TRACE(2,"[%s] status = %d", __func__, loop_test_status);

    test_start(loop_test_status);
    loop_test_status = !loop_test_status;
}