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

#include "bt_sco_chain.h"

// wav_48k_1ch_6s_sweepfreq.h
#include "local_pcm.h"

#define SRC_SAMPLE_RATE     (48000)
#define DST_SAMPLE_RATE     (32000)

#define FRAME_LEN           (128)
#define CHANNEL_NUM         (1)
#define TEMP_BUF_SIZE       (FRAME_LEN * CHANNEL_NUM * 2 * 2 * SRC_SAMPLE_RATE / DST_SAMPLE_RATE)

#define SPEECH_MEM_POOL_SIZE    (1024*100)
static uint8_t POSSIBLY_UNUSED speech_buf[SPEECH_MEM_POOL_SIZE];
static int POSSIBLY_UNUSED speech_len = SPEECH_MEM_POOL_SIZE;

static uint32_t POSSIBLY_UNUSED codec_capture_buf_len = TEMP_BUF_SIZE;

static uint8_t POSSIBLY_UNUSED codec_capture_buf[TEMP_BUF_SIZE];

#define CODEC_STREAM_ID     AUD_STREAM_ID_0

/************************************************************
Note:
config/speech_test/target.mk
    SPEECH_TX_2MIC_NS2 ?= 0
config/speech_test/tgt_hardware.h
    #define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV (AUD_CHANNEL_MAP_CH0)
************************************************************/

// #define SPEECH_CHAIN_PROFILE

#ifdef SPEECH_CHAIN_PROFILE
#include "calculate_mips.h"
#endif

//-------------------Copy from app_bt_stream.cpp-------------------------
#include "heap_api.h"
#include "hal_aud.h"

typedef int32_t (*_RESAMPLE_CALLBACK)(uint8_t *buf, uint32_t len);
struct _RESAMPLE_T {
    void *id;
    _RESAMPLE_CALLBACK cb;
    uint8_t *iter_buf;
    uint32_t iter_len;
    uint32_t offset;
};

// =======================================================
// APP RESAMPLE
// =======================================================
#include "resample_coef.h"

#define app_audio_mempool_get_buff          syspool_get_buff
#define app_capture_audio_mempool_get_buff  syspool_get_buff

#include "resample_coef.h"

static void memzero_int16(void *dst, uint32_t len)
{
    int16_t *dst16 = (int16_t *)dst;
    int16_t *dst16_end = dst16 + len / 2;

    while (dst16 < dst16_end)
    {
        *dst16++ = 0;
    }
}

static void _resample_reset(struct _RESAMPLE_T *resamp)
{
    audio_resample_ex_flush((RESAMPLE_ID *)resamp->id);
    resamp->offset = resamp->iter_len;
}

static struct _RESAMPLE_T POSSIBLY_UNUSED *_resample_open(enum AUD_CHANNEL_NUM_T chans, _RESAMPLE_CALLBACK cb, uint32_t iter_len)
{
    TRACE(0, "app resample is opened.");
    struct _RESAMPLE_T *resamp;
    struct RESAMPLE_CFG_T cfg;
    enum RESAMPLE_STATUS_T status;
    uint32_t size, resamp_size;
    uint8_t *buf;
    const struct RESAMPLE_COEF_T *coef = &resample_coef_48k_to_32k;

    resamp_size = audio_resample_ex_get_buffer_size(chans, AUD_BITS_16, coef->phase_coef_num);

    size = sizeof(struct _RESAMPLE_T);
    size += ALIGN(iter_len, 4);
    size += resamp_size;

    // buf = (uint8_t *)g_get_ext_buff(size);
    app_audio_mempool_get_buff(&buf, size);

    resamp = (struct _RESAMPLE_T *)buf;
    buf += sizeof(*resamp);
    resamp->cb = cb;
    resamp->iter_buf = buf;
    buf += ALIGN(iter_len, 4);
    resamp->iter_len = iter_len;
    resamp->offset = iter_len;

    memset(&cfg, 0, sizeof(cfg));
    cfg.chans = chans;
    cfg.bits = AUD_BITS_16;
    cfg.ratio_step = 0;
    cfg.coef = coef;
    cfg.buf = buf;
    cfg.size = resamp_size;

    status = audio_resample_ex_open(&cfg, (RESAMPLE_ID *)&resamp->id);
    ASSERT(status == RESAMPLE_STATUS_OK, "%s: Failed to open resample: %d", __func__, status);

    return resamp;
}

static int32_t POSSIBLY_UNUSED _resample_close(struct _RESAMPLE_T *resamp)
{
    if (resamp)
    {
        audio_resample_ex_close((RESAMPLE_ID *)resamp->id);
    }

    return 0;
}

static int32_t POSSIBLY_UNUSED _resample_run(struct _RESAMPLE_T *resamp, uint8_t *buf, uint32_t len)
{
    uint32_t in_size, out_size;
    struct RESAMPLE_IO_BUF_T io;
    enum RESAMPLE_STATUS_T status;
    int32_t ret;

    if (resamp == NULL)
    {
        goto _err_exit;
    }

    io.out_cyclic_start = NULL;
    io.out_cyclic_end = NULL;

    if (resamp->offset < resamp->iter_len)
    {
        io.in = buf;
        io.in_size = len;
        io.out = resamp->iter_buf + resamp->offset;
        io.out_size = resamp->iter_len - resamp->offset;

        status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            goto _err_exit;
        }

        buf += in_size;
        len -= in_size;
        resamp->offset += out_size;

        ASSERT(len == 0 || resamp->offset == resamp->iter_len,
            "%s: Bad resample offset: len=%d offset=%d iter_len=%d",
            __func__, len, resamp->offset, resamp->iter_len);

        if (resamp->offset == resamp->iter_len)
        {
            ret = resamp->cb(resamp->iter_buf, resamp->iter_len);
            if (ret)
            {
                goto _err_exit;
            }
        }
    }

    while (len)
    {
        io.in = buf;
        io.in_size = len;
        io.out = resamp->iter_buf;
        io.out_size = resamp->iter_len;

        status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            goto _err_exit;
        }

        ASSERT(in_size <= len, "%s: Bad resample in_size: in_size=%d len=%d", __func__, in_size, len);
        ASSERT(out_size <= resamp->iter_len, "%s: Bad resample out_size: out_size=%d iter_len=%d", __func__, out_size, resamp->iter_len);

        buf += in_size;
        len -= in_size;
        if (out_size == resamp->iter_len)
        {
            ret = resamp->cb(resamp->iter_buf, resamp->iter_len);
            if (ret)
            {
                goto _err_exit;
            }
        }
        else
        {
            resamp->offset = out_size;

            ASSERT(len == 0, "%s: Bad resample len: len=%d in_size=%d", __func__, len, in_size);
        }
    }

    return 0;

_err_exit:
    if (resamp)
    {
        _resample_reset(resamp);
    }

    memzero_int16(buf, len);

    return 1;
}
//--------------------------------------------
static struct _RESAMPLE_T *demo_resample = NULL;
static uint8_t *demo_resample_buf = NULL;
static uint32_t demo_resample_buf_len = 0;

static void demo_resample_store_data(uint8_t *buf, uint32_t len)
{
    ASSERT(demo_resample_buf_len == len, "[%s] len is invalid: %d, %d", __func__, demo_resample_buf_len, len);

    memcpy(demo_resample_buf, buf, len);
}

static void demo_resample_get_data(uint8_t *buf, uint32_t len)
{
    ASSERT(demo_resample_buf_len == len, "[%s] len is invalid: %d, %d", __func__, demo_resample_buf_len, len);

    memcpy(buf, demo_resample_buf, len);
}

static int demo_resample_cb(uint8_t *buf, uint32_t len)
{
    // TRACE(2,"[%s] len = %d", __func__, len);

    demo_resample_store_data(buf, len);
#if 0
    short *pcm_buf = (short*)buf;
    int pcm_len = len / 2;

    TRACE(4,"[%s] %d, %d, %d", __func__, pcm_buf[0], pcm_buf[1], pcm_buf[2]);
#endif

    return 0;
}

static void demo_resample_process(uint8_t *buf, uint32_t len)
{
    int POSSIBLY_UNUSED ret;

    ret = _resample_run(demo_resample, buf, len);

    len = len * DST_SAMPLE_RATE / SRC_SAMPLE_RATE;

    demo_resample_get_data(buf, len);

    audio_dump_add_channel_data(0, (short *)buf, len / sizeof(short));
    audio_dump_run();

    // TRACE(2,"[%s] ret = %d", __func__, ret);
}

static void demo_resample_open(int channel_num, int input_size)
{
    TRACE(0, "[%s] channel_num = %d", __func__, channel_num);
    TRACE(0, "[%s] input_size = %d", __func__, input_size);

    int output_size = input_size * DST_SAMPLE_RATE / SRC_SAMPLE_RATE;

    enum AUD_CHANNEL_NUM_T chans = (enum AUD_CHANNEL_NUM_T)channel_num;

    syspool_init();

    // FIXME: Based on sample rate
    demo_resample_buf_len = chans * output_size;
    app_audio_mempool_get_buff(&demo_resample_buf, demo_resample_buf_len);

    demo_resample = _resample_open(
        chans,
        demo_resample_cb,
        chans * output_size);
}

static void demo_resample_close(void)
{
    _resample_close(demo_resample);
}
//--------------------------------------------
static uint32_t codec_capture_callback(uint8_t *buf, uint32_t len)
{
    short *pcm_buf = (short*)buf;
    uint32_t pcm_len = len / 2;
    // TRACE(2,"[%s] cnt = %d", __func__, codec_capture_cnt++);

    // TRACE(2,"[%s] len = %d", __func__, len);

#if defined(SPEECH_CHAIN_PROFILE)
    calculate_mips_run_start();
#endif

    local_pcm_loop_get_data(pcm_buf, pcm_len * sizeof(short));

    // audio_dump_add_channel_data(0, pcm_buf, pcm_len);
    // audio_dump_run();

    demo_resample_process((uint8_t *)pcm_buf, pcm_len * sizeof(short));

#if defined(SPEECH_CHAIN_PROFILE)
    calculate_mips_run_end();
#endif

    return pcm_len * 2;
}

static int test_start(bool on)
{
    int ret = 0;
    static bool isRun =  false;
    enum APP_SYSFREQ_FREQ_T freq = APP_SYSFREQ_104M;
    struct AF_STREAM_CONFIG_T stream_cfg;

    if (isRun == on) {
        return 0;
    }

    if (on) {
        af_set_priority(AF_USER_TEST, osPriorityHigh);
        freq = APP_SYSFREQ_104M;

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, freq);
        TRACE(1,"bt_sco_player: app_sysfreq_req %d", freq);
#if defined(SPEECH_CHAIN_PROFILE)
        calculate_mips_create();
#endif

        app_overlay_select(APP_OVERLAY_HFP);

        demo_resample_open(1, TEMP_BUF_SIZE / 2);
        audio_dump_init(FRAME_LEN, sizeof(short), 1);

        local_pcm_init(NULL, 0);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)AUD_CHANNEL_MAP_CH0;
        stream_cfg.data_size = TEMP_BUF_SIZE;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)SRC_SAMPLE_RATE;
        stream_cfg.bits = AUD_BITS_16;
        stream_cfg.vol = 12;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = codec_capture_callback;
        stream_cfg.data_ptr = codec_capture_buf;

        TRACE(2,"codec capture sample_rate:%d, data_size:%d",stream_cfg.sample_rate,stream_cfg.data_size);
        af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "codec capture failed: %d", ret);

        // Start
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
    }
    else
    {
        // Close stream
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);       
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);

        demo_resample_close();
#if defined(SPEECH_CHAIN_PROFILE)
        calculate_mips_destroy();
#endif

        TRACE(0,"bt_sco_player off");
        app_overlay_unloadall();
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);
    }

    isRun=on;
    return 0;   
}

static bool test_status = true;
void resample_fix2_test(void)
{
    TRACE(2,"[%s] status = %d", __func__, test_status);

    test_start(test_status);
    test_status = !test_status;
}