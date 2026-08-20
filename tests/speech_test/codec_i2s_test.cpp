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

#include "speech_mics_calibration.h"
#include "speech_memory.h"
#include "speech_ssat.h"
#include "arm_math.h"
#include "audio_dump.h"
#include "local_pcm.h"

#include "bt_sco_chain.h"

/*
If you want to set AF_NON_INTERLEAVE_MODE as true, add follow code into af_stream_open

    // FIXME: Wait to optimize
    if (cfg->chan_sep_buf &&
        (stream == AUD_STREAM_CAPTURE) &&
        ((device == AUD_STREAM_USE_I2S0_MASTER) || (device == AUD_STREAM_USE_I2S0_SLAVE)))
    {
        dma_cfg->src_bsize = HAL_DMA_BSIZE_1;
        dma_cfg->dst_bsize = HAL_DMA_BSIZE_1;
    }

*/

#define AF_NON_INTERLEAVE_MODE      (true)
// AUD_STREAM_USE_I2S0_MASTER
// AUD_STREAM_USE_I2S0_SLAVE
// AUD_STREAM_USE_I2S1_MASTER
// AUD_STREAM_USE_I2S1_SLAVE
#define AF_I2S_ROLE (AUD_STREAM_USE_I2S0_MASTER)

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

static uint32_t POSSIBLY_UNUSED codec_capture_buf_len = TEMP_BUF_SIZE;
static uint32_t POSSIBLY_UNUSED codec_playback_buf_len = TEMP_BUF_SIZE;
static uint32_t POSSIBLY_UNUSED i2s_capture_buf_len = TEMP_BUF_SIZE;
static uint32_t POSSIBLY_UNUSED i2s_playback_buf_len = TEMP_BUF_SIZE;

static uint8_t POSSIBLY_UNUSED codec_capture_buf[TEMP_BUF_SIZE];
static uint8_t POSSIBLY_UNUSED codec_playback_buf[TEMP_BUF_SIZE];
static uint8_t POSSIBLY_UNUSED i2s_capture_buf[TEMP_BUF_SIZE];
static uint8_t POSSIBLY_UNUSED i2s_playback_buf[TEMP_BUF_SIZE];

static uint8_t POSSIBLY_UNUSED codec_queue_buf[TEMP_BUF_SIZE];

static uint32_t POSSIBLY_UNUSED codec_capture_cnt = 0;
static uint32_t POSSIBLY_UNUSED codec_playback_cnt = 0;
static uint32_t POSSIBLY_UNUSED i2s_capture_cnt = 0;
static uint32_t POSSIBLY_UNUSED i2s_playback_cnt = 0;

#define CODEC_STREAM_ID     AUD_STREAM_ID_0
#define I2S_STREAM_ID       AUD_STREAM_ID_1

static uint32_t POSSIBLY_UNUSED codec_capture_callback(uint8_t *buf, uint32_t len)
{
    PCM_T POSSIBLY_UNUSED *pcm_buf = (PCM_T *)buf;
    int pcm_len = len / sizeof(PCM_T);
    TRACE(2,"[%s] cnt = %d", __func__, codec_capture_cnt++);

#if AF_NON_INTERLEAVE_MODE
    memcpy(codec_queue_buf, buf, len / 2);
    memcpy(codec_queue_buf + len / 2, buf + len, len / 2);
#else
    memcpy(codec_queue_buf, buf, len);
#endif

    // speech_tx_process(pcm_buf, pcm_len, &pcm_buf, &pcm_len);

    return pcm_len * sizeof(PCM_T);
}

static uint32_t POSSIBLY_UNUSED codec_playback_callback(uint8_t *buf, uint32_t len)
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

static uint32_t i2s_capture_callback(uint8_t *buf, uint32_t len)
{
    PCM_T POSSIBLY_UNUSED *pcm_buf = (PCM_T *)buf;
    int pcm_len = len / sizeof(PCM_T);

    TRACE(2,"[%s] cnt = %d", __func__, i2s_capture_cnt++);

#if AF_NON_INTERLEAVE_MODE
    TRACE(6,"[%s] channel 0: %d, %d, %d, %d, %d", __func__, pcm_buf[0], pcm_buf[1], pcm_buf[2], pcm_buf[3], pcm_buf[4]);
    TRACE(6,"[%s] channel 1: %d, %d, %d, %d, %d", __func__, pcm_buf[pcm_len], pcm_buf[1 + pcm_len], pcm_buf[2 + pcm_len], pcm_buf[3 + pcm_len], pcm_buf[4 + pcm_len]);

#if 1
    audio_dump_clear_up();

    audio_dump_add_channel_data(0, pcm_buf, FRAME_LEN);
    audio_dump_add_channel_data(1, pcm_buf + pcm_len, FRAME_LEN);

    audio_dump_run();
#endif

#else
    TRACE(4,"[%s] channel 0: %d, %d, %d", __func__, pcm_buf[0], pcm_buf[2], pcm_buf[4]);
    TRACE(4,"[%s] channel 1: %d, %d, %d", __func__, pcm_buf[1], pcm_buf[3], pcm_buf[5]);
#endif

    // memcpy(buf, codec_queue_buf, len);

    return pcm_len * sizeof(PCM_T);
}

static uint32_t i2s_playback_callback(uint8_t *buf, uint32_t len)
{
    PCM_T POSSIBLY_UNUSED *pcm_buf = (PCM_T *)buf;
    int pcm_len = len / sizeof(PCM_T);

    static PCM_T POSSIBLY_UNUSED i2s_playback_send_cnt = 0;

    TRACE(2,"[%s] cnt = %d", __func__, i2s_playback_cnt++);

    // memcpy(buf, codec_queue_buf, len);
#if AF_NON_INTERLEAVE_MODE

#if 1
    for (int32_t i = 0; i < pcm_len / 2; i++)
    {
        pcm_buf[i] = i2s_playback_cnt++;
        // pcm_buf[i + pcm_len] = i2s_playback_cnt++;
        pcm_buf[i + pcm_len] = 0x55;
    }

    // local_pcm_loop_get_data((uint8_t *)pcm_buf, len / 2);
    // Use mic1 data
    // memcpy(buf, codec_queue_buf, len / 2);
    // memset(pcm_buf + pcm_len, 0x55, pcm_len / 2);
#endif
#else
    for (int32_t i = 0; i < pcm_len / 2; i++)
    {
        pcm_buf[2 * i] = i2s_playback_send_cnt++;
        pcm_buf[2 * i + 1] = 0x55;
    }
#endif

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

        TRACE(2,"[%s] AF_NON_INTERLEAVE_MODE = %d", __func__, AF_NON_INTERLEAVE_MODE);
        TRACE(2,"[%s] AF_I2S_ROLE = %d", __func__, AF_I2S_ROLE);

        app_overlay_select(APP_OVERLAY_HFP);

        // Initialize Cqueue
        codec_capture_cnt = 0;
        codec_playback_cnt = 0;
        i2s_capture_cnt = 0;
        i2s_playback_cnt = 0;

        audio_dump_init(FRAME_LEN, sizeof(PCM_T), CHANNEL_NUM);

        // Initialize stream process
        local_pcm_init(NULL, 0);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.data_size = TEMP_BUF_SIZE;
        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.chan_sep_buf = AF_NON_INTERLEAVE_MODE;
        stream_cfg.handler = codec_capture_callback;
        stream_cfg.data_ptr = codec_capture_buf;

        TRACE(2,"codec capture sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "codec capture failed: %d", ret);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.data_size = TEMP_BUF_SIZE;
        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.chan_sep_buf = AF_NON_INTERLEAVE_MODE;
        stream_cfg.handler = codec_playback_callback;
        stream_cfg.data_ptr = codec_playback_buf;

        TRACE(2,"codec playback sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "codec playback failed: %d", ret);

        // I2S
        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.sync_start = true;      // capture and playback start together. Set true when open first stream.
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.vol = 12;
        stream_cfg.device = AF_I2S_ROLE;
        stream_cfg.io_path = AUD_IO_PATH_NULL;
        stream_cfg.chan_sep_buf = AF_NON_INTERLEAVE_MODE;
        stream_cfg.data_size = i2s_playback_buf_len;
        stream_cfg.data_ptr = i2s_playback_buf;
        stream_cfg.handler = i2s_playback_callback;

        TRACE(2,"i2s playback sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        ret = af_stream_open(I2S_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "i2s playback failed: %d", ret);


        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.sync_start = false;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1);
        stream_cfg.sample_rate = AUD_SAMPRATE_16000;
        stream_cfg.vol = 12;
        stream_cfg.device = AF_I2S_ROLE;
        stream_cfg.io_path = AUD_IO_PATH_NULL;
        stream_cfg.chan_sep_buf = AF_NON_INTERLEAVE_MODE;
        stream_cfg.data_size = i2s_capture_buf_len;
        stream_cfg.data_ptr = i2s_capture_buf;
        stream_cfg.handler = i2s_capture_callback;
        TRACE(2,"i2s capture sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        ret = af_stream_open(I2S_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "i2s capture failed: %d", ret);

        // Start
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);

        af_stream_start(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
        af_stream_start(I2S_STREAM_ID, AUD_STREAM_CAPTURE);
    }
    else
    {
        // Close stream
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);

        af_stream_stop(I2S_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_stop(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);

        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);

        af_stream_close(I2S_STREAM_ID, AUD_STREAM_CAPTURE);
        af_stream_close(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);

        // deinitialize stream process
        // speech_deinit();

        TRACE(0,"bt_sco_player off");
        app_overlay_unloadall();
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);
    }

    isRun=on;
    return 0;
}

static bool loop_test_status = true;
void codec_i2s_test(void)
{
    TRACE(2,"[%s] status = %d", __func__, loop_test_status);

    test_start(loop_test_status);
    loop_test_status = !loop_test_status;
}
