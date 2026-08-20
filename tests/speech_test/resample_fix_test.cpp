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

#include "local_pcm.h"

/************************************************************
Note:
config/speech_test/target.mk
    SPEECH_TX_2MIC_NS2 ?= 0
config/speech_test/tgt_hardware.h
    #define CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV (AUD_CHANNEL_MAP_CH0)
************************************************************/

#define SPEECH_CHAIN_PROFILE

#ifdef SPEECH_CHAIN_PROFILE
#include "calculate_mips.h"
#endif

#define TEST_RESAMPLE_FUNC

#ifdef TEST_RESAMPLE_FUNC
//-------------------Copy from app_bt_stream.cpp-------------------------
#include "heap_api.h"
#include "hal_aud.h"

typedef int (*APP_RESAMPLE_ITER_CALLBACK)(uint8_t *buf, uint32_t len);

struct APP_RESAMPLE_T {
    enum AUD_STREAM_T stream;
    void *id;
    APP_RESAMPLE_ITER_CALLBACK cb;
    uint8_t *iter_buf;
    uint32_t iter_len;
    uint32_t offset;
    float ratio_step;
};

// =======================================================
// APP RESAMPLE
// =======================================================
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

static void app_resample_reset(struct APP_RESAMPLE_T *resamp)
{
    audio_resample_ex_flush((RESAMPLE_ID *)resamp->id);
    resamp->offset = resamp->iter_len;
}

#define app_audio_mempool_get_buff          syspool_get_buff
#define app_capture_audio_mempool_get_buff  syspool_get_buff

static struct APP_RESAMPLE_T POSSIBLY_UNUSED *app_resample_open(enum AUD_STREAM_T stream, bool isBufFromAudioMempool, const struct RESAMPLE_COEF_T *coef, enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step)
{
    TRACE(0,"app resample is opened.");
    struct APP_RESAMPLE_T *resamp;
    struct RESAMPLE_CFG_T cfg;
    enum RESAMPLE_STATUS_T status;
    uint32_t size, resamp_size;
    uint8_t *buf;

    resamp_size = audio_resample_ex_get_buffer_size(chans, AUD_BITS_16, coef->phase_coef_num);

    size = sizeof(struct APP_RESAMPLE_T);
    size += ALIGN(iter_len, 4);
    size += resamp_size;

    if (isBufFromAudioMempool)
    {
        app_audio_mempool_get_buff(&buf, size);
    }
    else
    {
        app_capture_audio_mempool_get_buff(&buf, size);
    }

    resamp = (struct APP_RESAMPLE_T *)buf;
    buf += sizeof(*resamp);
    resamp->stream = stream;
    resamp->cb = cb;
    resamp->iter_buf = buf;
    buf += ALIGN(iter_len, 4);
    resamp->iter_len = iter_len;
    resamp->offset = iter_len;
    resamp->ratio_step = ratio_step;

    memset(&cfg, 0, sizeof(cfg));
    cfg.chans = chans;
    cfg.bits = AUD_BITS_16;
    cfg.ratio_step = ratio_step;
    cfg.coef = coef;
    cfg.buf = buf;
    cfg.size = resamp_size;

    status = audio_resample_ex_open(&cfg, (RESAMPLE_ID *)&resamp->id);
    ASSERT(status == RESAMPLE_STATUS_OK, "%s: Failed to open resample: %d", __func__, status);

    return resamp;
}

static int POSSIBLY_UNUSED app_resample_close(struct APP_RESAMPLE_T *resamp)
{
    if (resamp)
    {
        audio_resample_ex_close((RESAMPLE_ID *)resamp->id);
    }

    return 0;
}

static struct APP_RESAMPLE_T POSSIBLY_UNUSED *app_playback_resample_open(enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len)
{
    const struct RESAMPLE_COEF_T *coef = NULL;

    coef = &resample_coef_44p1k_to_48k;

    return app_resample_open(AUD_STREAM_PLAYBACK, true, coef, chans, cb, iter_len, 0);
}

static struct APP_RESAMPLE_T POSSIBLY_UNUSED *app_playback_resample_any_open(enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step)
{
    const struct RESAMPLE_COEF_T *coef = &resample_coef_any_up256;

    return app_resample_open(AUD_STREAM_PLAYBACK, true, coef, chans, cb, iter_len, ratio_step);
}

static int POSSIBLY_UNUSED app_playback_resample_close(struct APP_RESAMPLE_T *resamp)
{
    return app_resample_close(resamp);
}

static int POSSIBLY_UNUSED app_playback_resample_run(struct APP_RESAMPLE_T *resamp, uint8_t *buf, uint32_t len)
{
    uint32_t in_size, out_size;
    struct RESAMPLE_IO_BUF_T io;
    enum RESAMPLE_STATUS_T status;
    int ret;
    //uint32_t lock;

    if (resamp == NULL)
    {
        goto _err_exit;
    }

    io.out_cyclic_start = NULL;
    io.out_cyclic_end = NULL;

    if (resamp->offset < resamp->iter_len)
    {
        io.in = resamp->iter_buf + resamp->offset;
        io.in_size = resamp->iter_len - resamp->offset;
        io.out = buf;
        io.out_size = len;

        //lock = int_lock();
        status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        //int_unlock(lock);
        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            goto _err_exit;
        }

        buf += out_size;
        len -= out_size;
        resamp->offset += in_size;

        ASSERT(len == 0 || resamp->offset == resamp->iter_len,
            "%s: Bad resample offset: len=%d offset=%u iter_len=%u",
            __func__, len, resamp->offset, resamp->iter_len);
    }

    while (len)
    {
        ret = resamp->cb(resamp->iter_buf, resamp->iter_len);
        if (ret)
        {
            goto _err_exit;
        }

        io.in = resamp->iter_buf;
        io.in_size = resamp->iter_len;
        io.out = buf;
        io.out_size = len;

        //lock = int_lock();
        status = audio_resample_ex_run((RESAMPLE_ID *)resamp->id, &io, &in_size, &out_size);
        //int_unlock(lock);
        if (status != RESAMPLE_STATUS_OUT_FULL && status != RESAMPLE_STATUS_IN_EMPTY &&
            status != RESAMPLE_STATUS_DONE)
        {
            goto _err_exit;
        }

        ASSERT(out_size <= len, "%s: Bad resample out_size: out_size=%u len=%d", __func__, out_size, len);
        ASSERT(in_size <= resamp->iter_len, "%s: Bad resample in_size: in_size=%u iter_len=%u", __func__, in_size, resamp->iter_len);

        buf += out_size;
        len -= out_size;
        if (in_size != resamp->iter_len)
        {
            resamp->offset = in_size;

            ASSERT(len == 0, "%s: Bad resample len: len=%d out_size=%u", __func__, len, out_size);
        }
    }

    return 0;

_err_exit:
    if (resamp)
    {
        app_resample_reset(resamp);
    }

    memzero_int16(buf, len);

    return 1;
}

static struct APP_RESAMPLE_T POSSIBLY_UNUSED  *app_capture_resample_open(enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len)
{
    const struct RESAMPLE_COEF_T *coef = NULL;

    coef = &resample_coef_44p1k_to_48k;

    return app_resample_open(AUD_STREAM_CAPTURE, false, coef, chans, cb, iter_len, 0);

}

static struct APP_RESAMPLE_T POSSIBLY_UNUSED *app_capture_resample_any_open(enum AUD_CHANNEL_NUM_T chans,
        APP_RESAMPLE_ITER_CALLBACK cb, uint32_t iter_len,
        float ratio_step)
{
    const struct RESAMPLE_COEF_T *coef = &resample_coef_any_up256;
    return app_resample_open(AUD_STREAM_CAPTURE, false, coef, chans, cb, iter_len, ratio_step);
}

static int POSSIBLY_UNUSED app_capture_resample_close(struct APP_RESAMPLE_T *resamp)
{
    return app_resample_close(resamp);
}

static int POSSIBLY_UNUSED app_capture_resample_run(struct APP_RESAMPLE_T *resamp, uint8_t *buf, uint32_t len)
{
    uint32_t in_size, out_size;
    struct RESAMPLE_IO_BUF_T io;
    enum RESAMPLE_STATUS_T status;
    int ret;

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
            "%s: Bad resample offset: len=%d offset=%u iter_len=%u",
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

        ASSERT(in_size <= len, "%s: Bad resample in_size: in_size=%u len=%u", __func__, in_size, len);
        ASSERT(out_size <= resamp->iter_len, "%s: Bad resample out_size: out_size=%u iter_len=%u", __func__, out_size, resamp->iter_len);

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

            ASSERT(len == 0, "%s: Bad resample len: len=%u in_size=%u", __func__, len, in_size);
        }
    }

    return 0;

_err_exit:
    if (resamp)
    {
        app_resample_reset(resamp);
    }

    memzero_int16(buf, len);

    return 1;
}
//--------------------------------------------

#include "cqueue.h"
static CQueue demo_resample_queue;
static uint8_t *demo_resample_queue_buff = NULL;

static struct APP_RESAMPLE_T *demo_resample;

static void POSSIBLY_UNUSED demo_resample_store_data(uint8_t *buf, uint32_t len)
{
    uint32_t l = AvailableOfCQueue(&demo_resample_queue);
    if (l < len) {
        TRACE(2,"demo_resample_queue overflow, len %d, want %d", l, len);
    }
    else {
        EnCQueue(&demo_resample_queue, buf, len);
    }   
}

static void POSSIBLY_UNUSED demo_resample_get_data(uint8_t *buf, uint32_t len)
{
    uint32_t l = LengthOfCQueue(&demo_resample_queue);
    if (l < len) {
        TRACE(2,"demo_resample_queue underflow, len %d, want %d", l, len);
    }
    else {
        DeCQueue(&demo_resample_queue, buf, len);
    } 
}

static int demo_resample_cb(uint8_t *buf, uint32_t len)
{
    // TRACE(2,"[%s] len = %d", __func__, len);
#if 1
    // demo_resample_store_data(buf, len);
#else
    short *pcm_buf = (short*)buf;
    int pcm_len = len / 2;

    TRACE(4,"[%s] %d, %d, %d", __func__, pcm_buf[0], pcm_buf[1], pcm_buf[2]);
#endif

    audio_dump_add_channel_data(0, (short *)buf, len / 2);
    audio_dump_run();

    return 0;
}

static void demo_resample_open(int sample_rate_src, 
                                int sample_rate_dst, 
                                int channel_num, 
                                int size)
{
    TRACE(2,"[%s] sample_rate_src = %d", __func__, sample_rate_src);
    TRACE(2,"[%s] sample_rate_dst = %d", __func__, sample_rate_dst);
    TRACE(2,"[%s] channel_num = %d", __func__, channel_num);
    TRACE(2,"[%s] size = %d", __func__, size);

    enum AUD_CHANNEL_NUM_T chans = (enum AUD_CHANNEL_NUM_T)channel_num;

    syspool_init();

    // Cqueue size should be modify. 
    // For example size * 2 or size / 2 ......
    int cqueue_len = chans * size * (sample_rate_src / sample_rate_dst + 1) * 3;
    demo_resample_queue_buff = 0;
    app_audio_mempool_get_buff(&demo_resample_queue_buff, cqueue_len);

    InitCQueue(&demo_resample_queue, cqueue_len, demo_resample_queue_buff);

    // demo_resample = app_capture_resample_any_open(
    //     chans, 
    //     demo_resample_cb, 
    //     chans * size);  
    
    demo_resample = app_capture_resample_open(
        chans, 
        demo_resample_cb, 
        chans * size);   
}

static void demo_resample_close(void)
{
    app_capture_resample_close(demo_resample);
}

static void demo_resample_process(uint8_t *buf, uint32_t len)
{
    int POSSIBLY_UNUSED ret;
    ret = app_capture_resample_run(demo_resample, buf, len);
    // TRACE(2,"[%s] ret = %d", __func__, ret);
}
//--------------------------------------------
#endif

static int POSSIBLY_UNUSED tx_sample_rate = 44100;
static int POSSIBLY_UNUSED rx_sample_rate = 14700;
static int POSSIBLY_UNUSED tx_frame_len = 256;
static int POSSIBLY_UNUSED rx_frame_len = 256;

#define DOWN_SAMPLE_RATIO   (3)
#define FRAME_LEN           (128 * DOWN_SAMPLE_RATIO)
#define CHANNEL_NUM         (1)
#define TEMP_BUF_SIZE       (FRAME_LEN * CHANNEL_NUM * 2 * 2)

#define SPEECH_MEM_POOL_SIZE    (1024*100)
static uint8_t POSSIBLY_UNUSED speech_buf[SPEECH_MEM_POOL_SIZE];
static int POSSIBLY_UNUSED speech_len = SPEECH_MEM_POOL_SIZE;


static uint32_t POSSIBLY_UNUSED codec_capture_buf_len = TEMP_BUF_SIZE;
static uint32_t POSSIBLY_UNUSED codec_playback_buf_len = TEMP_BUF_SIZE;

static uint8_t POSSIBLY_UNUSED codec_capture_buf[TEMP_BUF_SIZE];
static uint8_t POSSIBLY_UNUSED codec_playback_buf[TEMP_BUF_SIZE];

static uint8_t POSSIBLY_UNUSED codec_queue_buf[TEMP_BUF_SIZE];

static uint32_t POSSIBLY_UNUSED codec_capture_cnt = 0;
static uint32_t POSSIBLY_UNUSED codec_playback_cnt = 0;

#define CODEC_STREAM_ID     AUD_STREAM_ID_0

static short POSSIBLY_UNUSED soir_filter(int32_t PcmValue)
{
    float gain = 2.0F;
    const float NUM[3] = {0.162204, 0.324409, 0.162204};
    const float DEN[3] = {1.000000, -0.648817, 0.297635};

    static float y0 = 0, y1 = 0, y2 = 0, x0 = 0, x1 = 0, x2 = 0;
    int32_t PcmOut = 0;

    // Left channel
    x0 = PcmValue* gain;
    y0 = x0*NUM[0] + x1*NUM[1] + x2*NUM[2] - y1*DEN[1] - y2*DEN[2];
    y2 = y1;
    y1 = y0;
    x2 = x1;
    x1 = x0;

    PcmOut = (int32_t)y0;

    PcmOut = __SSAT(PcmOut,16);

    return (short)PcmOut;
}

static short resample_filter4(int32_t PcmValue)
{
    float gain = 1.0F;
    // [b, a] = butter(4, 7.3e3/(44.1e3/2))
    const float NUM[5] = {0.0255,    0.1021,    0.1531,    0.1021,    0.0255};
    const float DEN[5] = {1.0000,   -1.3245,    1.0456,   -0.3699,    0.0570};

    static float y0 = 0, y1 = 0, y2 = 0,y3=0,y4=0, x0 = 0, x1 = 0, x2 = 0,x3=0,x4=0;
    int32_t PcmOut = 0;

    // Left channel
    x0 = PcmValue* gain;
    y0 = x0*NUM[0] + x1*NUM[1] + x2*NUM[2] + x3*NUM[3] + x4*NUM[4] - y1*DEN[1] - y2*DEN[2] - y3*DEN[3] - y4*DEN[4];
    y4 = y3;
    y3 = y2;
    y2 = y1;
    y1 = y0;
    x4 = x3;
    x3 = x2;
    x2 = x1;
    x1 = x0;

    PcmOut = (int32_t)y0;

    PcmOut = __SSAT(PcmOut, 16);

    return (short)PcmOut;
}

static void _downsample_by_3(short *pcm_buf, uint32_t *pcm_len)
{
    for (uint32_t i=0; i<*pcm_len/3; i++)
    {
        pcm_buf[3*i] = resample_filter4(pcm_buf[3*i]);
        pcm_buf[3*i+1] = resample_filter4(pcm_buf[3*i+1]);
        pcm_buf[3*i+2] = resample_filter4(pcm_buf[3*i+2]);

        pcm_buf[i] = pcm_buf[3*i];
    }

    *pcm_len = *pcm_len / 3;
}

static uint32_t codec_capture_callback(uint8_t *buf, uint32_t len)
{
    short *pcm_buf = (short*)buf;
    uint32_t pcm_len = len / 2;
    // TRACE(2,"[%s] cnt = %d", __func__, codec_capture_cnt++);

    // TRACE(2,"[%s] len = %d", __func__, len);

#if defined(SPEECH_CHAIN_PROFILE)
    calculate_mips_run_start();
#endif

    // local_pcm_get_data(pcm_buf, pcm_len * sizeof(short));

    _downsample_by_3(pcm_buf, &pcm_len);
    // for (int i=0; i<pcm_len; i++)
    // {
    //     pcm_buf[i] = soir_filter(pcm_buf[i]);
    // }

    // memcpy(codec_queue_buf, buf, len);

    // audio_dump_add_channel_data(0, pcm_buf, pcm_len);
    // audio_dump_run();

    demo_resample_process((uint8_t *)pcm_buf, pcm_len * sizeof(short));

#if defined(SPEECH_CHAIN_PROFILE)
    calculate_mips_run_end();
#endif

    return pcm_len * 2;
}

static uint32_t codec_playback_callback(uint8_t *buf, uint32_t len)
{
    short POSSIBLY_UNUSED *pcm_buf = (short*)buf;
    int pcm_len = len / 2;

    // TRACE(2,"[%s] cnt = %d", __func__, codec_playback_cnt++);

#if 0       // rx_sample_rate = 48000;
    memcpy(buf, codec_queue_buf, len);
#else       // rx_sample_rate = 16000;
    // when downsample, a noise in high frequency.
    // need to dump data to analysis
    // demo_resample_get_data(buf, len);
#endif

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
#if defined(SPEECH_CHAIN_PROFILE)
        calculate_mips_create();
#endif

        app_overlay_select(APP_OVERLAY_HFP);

#ifdef TEST_RESAMPLE_FUNC
        demo_resample_open(14700, 16000, 1, TEMP_BUF_SIZE / DOWN_SAMPLE_RATIO / 2);
#endif

        audio_dump_init(TEMP_BUF_SIZE / DOWN_SAMPLE_RATIO / 2 / 2, sizeof(short), 1);

        // local_pcm_init(NULL, 0);

        // Initialize Cqueue
        codec_capture_cnt = 0;
        codec_playback_cnt = 0;

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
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
        stream_cfg.channel_num = AUD_CHANNEL_NUM_1;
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
#ifdef TEST_RESAMPLE_FUNC
        demo_resample_close();
#endif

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
void resample_fix_test(void)
{
    TRACE(2,"[%s] status = %d", __func__, test_status);

    test_start(test_status);
    test_status = !test_status;
}