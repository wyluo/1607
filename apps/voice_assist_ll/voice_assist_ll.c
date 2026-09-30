/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "string.h"
#include <stdbool.h>
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_trace.h"
#include "hal_aud.h"
#include "app_utils.h"
#include "tgt_hardware.h"
#include "hal_codec.h"
#include "dma_audio_public.h"
#include "voice_assist_ll.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#ifdef DMA_RPC_SVR
#include "dma_audio_stream.h"
#include "dma_audio_stream_conf.h"
#include "dma_audio_algo.h"
#include "dma_audio.h"
#include "audio_dump.h"
#include "stream_mcps.h"
#include "kfifo.h"
#endif

#ifdef RTOS
#include "cmsis_os.h"
#endif
#define LONG_TIME_FRAME_MS          (6)
#define REAL_TIME_FRAME_MS          (2)

#ifdef DMA_RPC_CLI
#include "dma_audio_host.h"
#include "dma_audio_svr.h"
#include "stream_dma_rpc.h"

/* M55 core and HIFI core*/
#define VOICE_ASSIST_LL_FRAME_MS           (REAL_TIME_FRAME_MS)

#define VOICE_ASSIST_LL_PLAY_DEV           (AUD_STREAM_USE_INT_CODEC3)
#define VOICE_ASSIST_LL_CAPT_DEV           (AUD_STREAM_USE_INT_CODEC2)

#if 1
#ifdef VOICE_ASSIST_LL_HOWLING
#define VOICE_ASSIST_LL_SAMP_RATE          (16000)
#else
#define VOICE_ASSIST_LL_SAMP_RATE          (96000)
#endif
#else
#define VOICE_ASSIST_LL_SAMP_RATE          (AUD_SAMPRATE_101562)
#endif
#define VOICE_ASSIST_LL_SAMP_BITS          (AUD_BITS_24)

/* ANC_TALK_MIC_CH_L | ANC_FF_MIC_CH_L | ANC_FB_MIC_CH_L | ANC_REF_MIC_CH */
#ifdef VOICE_ASSIST_LL_HOWLING
#define VOICE_ASSIST_LL_CAPT_CHAN_MAP      (ANC_FB_MIC_CH_L | ANC_FF_MIC_CH_L)
#else
#define VOICE_ASSIST_LL_CAPT_CHAN_MAP      (ANC_TALK_MIC_CH_L | ANC_FF_MIC_CH_L)
#endif
/* AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 */
#define VOICE_ASSIST_LL_PLAY_CHAN_MAP      (CFG_HW_AUD_OUTPUT_PATH_SPEAKER_DEV)

#define VOICE_ASSIST_LL_PLAY_VOL           (TGT_VOLUME_LEVEL_MAX)

#define SAMPLE_CNT_PER_MS(rate) ((rate + (1000 - 1)) / 1000)

#if VOICE_ASSIST_LL_SAMP_RATE == 96000 && !defined(CP_AS_SUBSYS)
#define VOICE_ASSIST_LL_SAMP_RATE_REAL     (AUD_SAMPRATE_101562)
#else
#define VOICE_ASSIST_LL_SAMP_RATE_REAL     (VOICE_ASSIST_LL_SAMP_RATE)
#endif

#define AF_PINGPONG             (2)

static bool g_voice_assist_ll_app_status = false;

/* TODO: Need to support it */
void voice_assist_ll_app_fadeout(uint32_t ms)
{
    // dma_rpc_stream_fadeout(DAUD_STREAM_ID, ms);
}

bool voice_assist_ll_app_is_opened(void)
{
    return g_voice_assist_ll_app_status;
}

static uint32_t psap_calc_frame_len(uint32_t sample_rate, uint32_t bits,
    uint32_t chan, uint32_t frame_ms)
{
    uint32_t rate;
    uint32_t sample_size;
    uint32_t frame_size;
    uint32_t len;

    if (bits == 8) {
        sample_size = 1;
    } else if (bits == 16) {
        sample_size = 2;
    } else {
        sample_size = 4;
    }
    if (sample_rate == AUD_SAMPRATE_101562) {
        rate = AUD_SAMPRATE_96000;
    } else if (sample_rate == AUD_SAMPRATE_50781) {
        rate = AUD_SAMPRATE_48000;
    } else if (sample_rate == AUD_SAMPRATE_44100) {
        rate = AUD_SAMPRATE_48000;
    } else {
        rate = sample_rate;
    }
    frame_size = sample_size * chan * SAMPLE_CNT_PER_MS(rate);
    len = frame_size * frame_ms * AF_PINGPONG;

    TRACE(1, "[%s]: len=%d, sample_rate=%d, bits=%d, chan=%d, frame_ms=%d",
        __func__, len, sample_rate, bits, chan, frame_ms);

    return len;
}

static void voice_assist_ll_stream_setup(void)
{
    TRACE(1, "[%s] ...", __func__);

#ifdef DMA_AUDIO_APP_DYN_ON
    struct DAUD_STREAM_CONFIG_T capture_cfg, playback_cfg;

    memset((void *)&capture_cfg, 0, sizeof(capture_cfg));
    capture_cfg.irq_mode    = true;
    capture_cfg.sample_rate = VOICE_ASSIST_LL_SAMP_RATE_REAL;
    capture_cfg.bits        = VOICE_ASSIST_LL_SAMP_BITS;
    capture_cfg.channel_map = VOICE_ASSIST_LL_CAPT_CHAN_MAP;
    capture_cfg.channel_num = hal_codec_get_input_map_chan_num(VOICE_ASSIST_LL_CAPT_CHAN_MAP);
    capture_cfg.vol         = 0; // This is invalid param.
    capture_cfg.device      = VOICE_ASSIST_LL_CAPT_DEV;
    capture_cfg.io_path     = AUD_INPUT_PATH_MAINMIC;
    capture_cfg.data_ptr    = NULL;
    capture_cfg.data_size   = psap_calc_frame_len(capture_cfg.sample_rate,
                                                  capture_cfg.bits,
                                                  capture_cfg.channel_num, VOICE_ASSIST_LL_FRAME_MS);

    memset((void *)&playback_cfg, 0, sizeof(playback_cfg));
    playback_cfg.irq_mode    = true;
    playback_cfg.sample_rate = VOICE_ASSIST_LL_SAMP_RATE_REAL;
    playback_cfg.bits        = VOICE_ASSIST_LL_SAMP_BITS;
    playback_cfg.channel_map = VOICE_ASSIST_LL_PLAY_CHAN_MAP;
    playback_cfg.channel_num = hal_codec_get_input_map_chan_num(VOICE_ASSIST_LL_PLAY_CHAN_MAP);
    playback_cfg.vol         = VOICE_ASSIST_LL_PLAY_VOL;
    playback_cfg.device      = VOICE_ASSIST_LL_PLAY_DEV;
    playback_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
    playback_cfg.data_ptr    = NULL;
    playback_cfg.data_size   = psap_calc_frame_len(playback_cfg.sample_rate,
                                                   playback_cfg.bits,
                                                   playback_cfg.channel_num, VOICE_ASSIST_LL_FRAME_MS);

    dma_audio_on(true, &capture_cfg, &playback_cfg);
#else
    dma_audio_on(true, NULL, NULL);
#endif
}

#ifdef VOICE_ASSIST_LL_HOWLING
#include "anc_assist.h"
#include "anc_assist_anc.h"
extern int32_t anc_ramp_set_time(uint32_t ms);
extern int32_t anc_ramp_get_time(void);
#include "app_anc.h"
#endif

POSSIBLY_UNUSED static int32_t fade_time;

void voice_assist_ll_get_result(uint8_t *data, uint32_t len)
{
    ASSERT(len == sizeof(voice_assist_ll_result_t), "len %d != %d", len, sizeof(voice_assist_ll_result_t));

    voice_assist_ll_result_t result;

    memcpy(&result, data, len);

#ifdef VOICE_ASSIST_LL_HOWLING
    assist_ll_howling_res_t assist_ll_howling_res = result.assist_ll_howling_res;

    if(assist_ll_howling_res.algo_status == ASSIST_LL_HOWLING_ALGO_STATUS_CHANGED){
        if (assist_ll_howling_res.status == ASSIST_LL_HOWLING_STATUS_HOWLING){
            fade_time = anc_ramp_get_time();
            anc_ramp_set_time(1);
            app_anc_set_gain(ANC_GAIN_USER_LL_HOWLING, ANC_FEEDFORWARD, 0.0);
            app_anc_set_gain(ANC_GAIN_USER_LL_HOWLING, ANC_FEEDBACK, 0.0);
#ifdef VOICE_ASSIST_FIR_LMS_ENABLED
            app_anc_set_gain(ANC_GAIN_USER_LL_HOWLING, ANC_TALKTHRU, 0.0);
            app_anc_set_gain(ANC_GAIN_USER_LL_HOWLING, ANC_FEEDFORWARD1, 0.0);
#endif            
        }
        else{    
            anc_ramp_set_time(fade_time);
            app_anc_set_gain(ANC_GAIN_USER_LL_HOWLING, ANC_FEEDFORWARD, 1.0);
            app_anc_set_gain(ANC_GAIN_USER_LL_HOWLING, ANC_FEEDBACK, 1.0);
#ifdef VOICE_ASSIST_FIR_LMS_ENABLED
            app_anc_set_gain(ANC_GAIN_USER_LL_HOWLING, ANC_TALKTHRU, 1.0);
            app_anc_set_gain(ANC_GAIN_USER_LL_HOWLING, ANC_FEEDFORWARD1, 1.0);
#endif
        }
    }
#endif

    // TRACE(0, "[%s] data:%d", __func__, result.data);
}

int32_t voice_assist_ll_app_open(void)
{
    TRACE(2, "[%s] g_voice_assist_ll_app_status: %d", __func__, g_voice_assist_ll_app_status);

    if (g_voice_assist_ll_app_status == false) {
        dma_audio_svr_open(DAUD_OP_FLAG_SUBSYS, NULL);
        if (daud_dsp_core_get() == DAUD_DSP_CORE_CP) {
            /*
             * Due to The Co-processor(CP) share the same clock source with main CPU,
             * here we use fixed clock frequency for both main CPU and Co-processor.
             */
            app_sysfreq_req(APP_SYSFREQ_USER_PSAP_SW, APP_SYSFREQ_208M);
        }
        dma_audio_setup_algo(DMA_AUD_ASSIST_LL);
        dma_rpc_setup_get_result_handler(voice_assist_ll_get_result);
        voice_assist_ll_stream_setup();

        g_voice_assist_ll_app_status = true;
    }
    return 0;
}

int32_t voice_assist_ll_app_close(void)
{
    TRACE(2, "[%s] g_voice_assist_ll_app_status: %d", __func__, g_voice_assist_ll_app_status);

    if (g_voice_assist_ll_app_status == true) {
        dma_audio_svr_close(DAUD_OP_FLAG_SUBSYS | DAUD_OP_FLAG_APP);
        if (daud_dsp_core_get() == DAUD_DSP_CORE_CP) {
            app_sysfreq_req(APP_SYSFREQ_USER_PSAP_SW, APP_SYSFREQ_32K);
        }
        g_voice_assist_ll_app_status = false;
        dma_audio_setup_algo(DMA_AUD_DOWN_MIXER);
    }
    return 0;
}
#endif

#ifdef DMA_RPC_SVR
// #define VOICE_ASSIST_LL_AUDIO_DUMP
// #define VOICE_ASSIST_LL_MCPS
#define SHORT_BYTES                 (2)
#define INT_BYTES                   (4)

#if VOICE_ASSIST_LL_SAMP_BITS == SHORT_BYTES
typedef short   VOICE_PCM_T;
#elif DMA_AUD_SAMP_SIZE == INT_BYTES
typedef int     VOICE_PCM_T;
#else
#error "Invalid DMA_AUD_SAMP_SIZE!!!"
#endif
#define SHIFT_DEFAULT               (4)
#define NS_STREAM_ID                AUD_STREAM_ID_0

#ifdef VOICE_ASSIST_LL_MCPS
static const char *g_stream_mcps_name = "voice_assist_ll_dsp";
#endif

static struct DAUD_STREAM_CONFIG_T g_play_stream_cfg;
static struct DAUD_STREAM_CONFIG_T g_cap_stream_cfg;

static uint32_t g_cap_channel_num = 0;
static uint32_t g_play_channel_num = 0;

static uint32_t g_cap_frame_len = 0;
static uint32_t g_play_frame_len = 0;
static uint32_t g_gain_left_shift = 0;

#ifdef VOICE_ASSIST_LL_DSP_LONG_TIME_ENABLE
static uint32_t g_long_time_frame_len = 0;
static uint32_t g_buf_sum_len = 0;

static struct kfifo g_voice_assist_ll_long_time_fifo;
static uint8_t *g_voice_assist_ll_thread_buf;
static uint32_t long_time_size;
static VOICE_PCM_T *g_long_time_buf = NULL;

extern void daud_send_signal(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream);

static void voice_assist_ll_dsp_long_time_process(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    if (id == NS_STREAM_ID) {
        kfifo_get(&g_voice_assist_ll_long_time_fifo, (unsigned char *)g_long_time_buf, long_time_size);
        //add your algo;
    }

    return;
}

static void voice_assist_ll_dsp_store_time_process(uint8_t *buf, uint32_t len)
{
    g_buf_sum_len += len;
    kfifo_put(&g_voice_assist_ll_long_time_fifo, (unsigned char *)buf, len);
    if (g_buf_sum_len >= long_time_size) {
        daud_send_signal(NS_STREAM_ID, 0);
        g_buf_sum_len %= long_time_size;
    }

    return;
}

static int findTableSizeof2(const int target)
{
    TRACE(0, "[%s]", __func__);

    int temp = target -1;
    temp |= temp >> 1;
    temp |= temp >> 2;
    temp |= temp >> 4;
    temp |= temp >> 8;
    temp |= temp >> 16;

    return (temp < 0) ? 1 : temp + 1;
}

static void voice_assist_ll_dsp_long_time_init()
{
    daud_set_thread_stream_notify(voice_assist_ll_dsp_long_time_process);

    uint32_t heap_size = findTableSizeof2(long_time_size);

    g_voice_assist_ll_thread_buf = (uint8_t *)daud_heap_malloc(heap_size * 2);

    kfifo_init(&g_voice_assist_ll_long_time_fifo, (unsigned char *)g_voice_assist_ll_thread_buf, heap_size);

    g_long_time_buf = (VOICE_PCM_T *)daud_heap_malloc(long_time_size);

    ASSERT(g_voice_assist_ll_thread_buf != NULL && g_long_time_buf != NULL, 
            "[%s] init fail!!!", __func__);

    return;
}
#endif

#ifdef VOICE_ASSIST_LL_HOWLING
static const assist_ll_howling_cfg_t assist_ll_howling_cfg = {
    .debug_en = false,
    .ff_howling_cfg = {
        .ind0 = 1,         // 250Hz
        .ind1 = 32,        // 8kHz
        .time_thd = 2500,    // ff recover time 2500*2ms=5s
        .power_thd = 1e4f,
    },
    .fb_howling_cfg = {
        .ind0 = 1,         // 250Hz
        .ind1 = 32,        // 8kHz
        .time_thd = 2500,    // fb recover time 2500*2ms=5s
        .power_thd = 1000e5f,
    },
};

static assist_ll_howling_inst_t *assist_ll_howling_st = NULL;

#define HEAP_BUFF_SIZE (1024 * 5)
static ALIGNED(4) uint8_t ll_howling_ext_heap[HEAP_BUFF_SIZE];
#include "ext_heap.h"
#endif

static int32_t voice_assist_ll_stream_init(struct DAUD_STREAM_CONFIG_T *cap_cfg, struct DAUD_STREAM_CONFIG_T *play_cfg)
{
    ASSERT(cap_cfg->sample_rate == play_cfg->sample_rate, "[%s] sample_rate is diff: %d != %d",
        __func__, cap_cfg->sample_rate, play_cfg->sample_rate);

    ASSERT(cap_cfg->bits == play_cfg->bits, "[%s] bits is diff: %d != %d",
        __func__, cap_cfg->bits, play_cfg->bits);

    ASSERT(((cap_cfg->bits + 8) / 16) * sizeof(int16_t) == sizeof(VOICE_PCM_T), "[%s] bits is diff: %d, %d",
        __func__, cap_cfg->bits, sizeof(VOICE_PCM_T));

    g_cap_channel_num = cap_cfg->channel_num;
    g_cap_frame_len = cap_cfg->data_size / 2 / sizeof(VOICE_PCM_T) / g_cap_channel_num;

    g_play_channel_num = play_cfg->channel_num;
    g_play_frame_len = play_cfg->data_size / 2 / sizeof(VOICE_PCM_T) / g_play_channel_num;

#ifdef VOICE_ASSIST_LL_DSP_LONG_TIME_ENABLE
    g_long_time_frame_len = LONG_TIME_FRAME_MS * cap_cfg->sample_rate / 1000;

    long_time_size = sizeof(VOICE_PCM_T) * g_long_time_frame_len * g_cap_channel_num;
#endif

    g_gain_left_shift = SHIFT_DEFAULT;

    ASSERT(g_cap_frame_len == g_play_frame_len, "[%s] frame_len is diff: %d != %d",
        __func__, g_cap_frame_len, g_play_frame_len);

    TRACE(0, "[%s] sample_rate: %d, bits: %d", __func__, cap_cfg->sample_rate, cap_cfg->bits);
    TRACE(0, "[%s] cap_frame_len: %d, play_frame_len: %d", __func__, g_cap_frame_len, g_play_frame_len);
    TRACE(0, "[%s] g_cap_channel_num: %d, g_play_channel_num: %d", __func__, g_cap_channel_num, g_play_channel_num);

#ifdef VOICE_ASSIST_LL_AUDIO_DUMP
    audio_dump_init(g_cap_frame_len, sizeof(short), 2);
#endif

#ifdef VOICE_ASSIST_LL_DSP_LONG_TIME_ENABLE
    voice_assist_ll_dsp_long_time_init();
#endif

#ifdef VOICE_ASSIST_LL_HOWLING
    ext_heap_init(ll_howling_ext_heap);
    assist_ll_howling_st = assist_ll_howling_create(cap_cfg->sample_rate, g_cap_frame_len, &assist_ll_howling_cfg, &ext_allocator);
#endif

#ifdef VOICE_ASSIST_LL_MCPS
    //96：This is the main frequency value, it needs to be changed to the actual main frequency value
    stream_mcps_start(g_stream_mcps_name, g_cap_frame_len / (cap_cfg->sample_rate  / 1000), 3000);
#endif

    size_t total = 0, used = 0, max_used = 0;
    daud_heap_info(&total, &used, &max_used);
    TRACE(3,"daud heap mem: total - %d, used - %d, max_used - %d.", total, used, max_used);

    return 0;
}

static int32_t voice_assist_ll_stream_deinit(void)
{
#ifdef VOICE_ASSIST_LL_AUDIO_DUMP
    audio_dump_deinit();
#endif

#ifdef VOICE_ASSIST_LL_MCPS
    stream_mcps_stop(g_stream_mcps_name);
#endif

#ifdef VOICE_ASSIST_LL_DSP_LONG_TIME_ENABLE
    daud_heap_free(g_voice_assist_ll_thread_buf);
    daud_heap_free(g_long_time_buf);
#endif

#ifdef VOICE_ASSIST_LL_HOWLING
    assist_ll_howling_destory(assist_ll_howling_st);
    ext_heap_deinit();
#endif

    return 0;
}

static int32_t voice_assist_ll_cmd_handler(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, void *cfg, uint32_t len, bool set)
{
    ASSERT(len == sizeof(voice_assist_ll_cmd_t), "[%s] thirdparty input len(%d) != cfg len", __func__, len);

    voice_assist_ll_cmd_t cmd;

    memcpy(&cmd, (voice_assist_ll_cmd_t *)cfg, sizeof(voice_assist_ll_cmd_t));

    TRACE(2, "[%s] mode: %d", __func__, cmd.mode);

    if (cmd.mode == VOICE_ASSIST_LL_THIRD_CMD_GAIN) {
        TRACE(2, "[%s] gain :%d", __func__, cmd.gain);
        g_gain_left_shift = cmd.gain;
    } else {
        TRACE(2, "[%s] WARNING: mode(%d) is invalid", __func__, cmd.mode);
    }

    return 0;
}

static int32_t voice_assist_ll_dsp_real_time_process(uint8_t *play_buf, uint32_t play_len, uint8_t *cap_buf, uint32_t cap_len)
{
    VOICE_PCM_T *cap_pcm_buf = (VOICE_PCM_T *)cap_buf;
    VOICE_PCM_T *play_pcm_buf = (VOICE_PCM_T *)play_buf;

#ifdef VOICE_ASSIST_LL_DSP_LONG_TIME_ENABLE
    voice_assist_ll_dsp_store_time_process(cap_buf, cap_len);
#endif

    ASSERT(cap_len == g_cap_frame_len * g_cap_channel_num * sizeof(VOICE_PCM_T), "[%s] cap_len is invalid: %d", __func__, cap_len);
    ASSERT(play_len == g_play_frame_len * g_play_channel_num * sizeof(VOICE_PCM_T), "[%s] play_len is invalid: %d", __func__, play_len);

#ifdef VOICE_ASSIST_LL_AUDIO_DUMP
    audio_dump_clear_up();
    audio_dump_add_channel_data_from_multi_channels_32bit_to_16bit(0, cap_pcm_buf, g_cap_frame_len, g_cap_channel_num, 0, 8);
    audio_dump_add_channel_data_from_multi_channels_32bit_to_16bit(1, cap_pcm_buf, g_cap_frame_len, g_cap_channel_num, 1, 8);
    audio_dump_run();
#endif

#ifdef VOICE_ASSIST_LL_MCPS
    stream_mcps_run_pre(g_stream_mcps_name);
#endif

#ifdef VOICE_ASSIST_LL_HOWLING
    float ff_buf[g_cap_frame_len];
    float fb_buf[g_cap_frame_len];
    for (int i = 0; i < g_cap_frame_len; i++){
        ff_buf[i] = (float)(((int *)cap_pcm_buf)[i * g_cap_channel_num + 1]);    //ch0
        fb_buf[i] = (float)(((int *)cap_pcm_buf)[i * g_cap_channel_num + 0]);    //ch1
    }

    assist_ll_howling_res_t assist_ll_howling_res = assist_ll_howling_process(assist_ll_howling_st, ff_buf, fb_buf, g_cap_frame_len);
#endif

//return test start
    static uint32_t idx;
    static voice_assist_ll_result_t result;
    result.data = idx++;
    result.id = VOICE_ASSIST_LL_REAL_TIME;

#ifdef VOICE_ASSIST_LL_HOWLING
    if(assist_ll_howling_res.algo_status == ASSIST_LL_HOWLING_ALGO_STATUS_CHANGED){
        result.assist_ll_howling_res = assist_ll_howling_res;
        dma_audio_algo_return_result((uint8_t *)&result, sizeof(result));
    }
#else
    dma_audio_algo_return_result((uint8_t *)&result, sizeof(result));
#endif
//return test end

    if (g_play_channel_num == 1) {
        for(int i = 0; i < g_cap_frame_len; i++) {
            play_pcm_buf[g_play_channel_num * i + 0] = cap_pcm_buf[g_cap_channel_num * i + 0] << g_gain_left_shift;
        }
    } else if (g_play_channel_num == 2) {
        for(int i = 0; i < g_cap_frame_len; i++) {
            play_pcm_buf[g_play_channel_num * i + 0] = cap_pcm_buf[g_cap_channel_num * i + 0] << g_gain_left_shift;
            play_pcm_buf[g_play_channel_num * i + 1] = cap_pcm_buf[g_cap_channel_num * i + 0] << g_gain_left_shift;
        }
    }

#ifdef VOICE_ASSIST_LL_MCPS
    stream_mcps_run_post(g_stream_mcps_name);
#endif

    return 0;
}

static void voice_assist_ll_dsp_init(bool init)
{
    if (init) {
        dma_audio_stream_get_config(AUD_STREAM_PLAYBACK, &g_play_stream_cfg);
        dma_audio_stream_get_config(AUD_STREAM_CAPTURE, &g_cap_stream_cfg);
        voice_assist_ll_stream_init(&g_cap_stream_cfg, &g_play_stream_cfg);
    } else {
        voice_assist_ll_stream_deinit();
    }
}

int32_t voice_assist_ll_dsp_register_cb(bool en)
{
    if (en) {
        dma_audio_algo_setup_init_callback(voice_assist_ll_dsp_init);
        dma_audio_algo_setup_config_callback(voice_assist_ll_cmd_handler);
        dma_audio_algo_setup_algo_proc_callback(voice_assist_ll_dsp_real_time_process);
    } else {
        dma_audio_algo_setup_init_callback(NULL);
        dma_audio_algo_setup_config_callback(NULL);
        dma_audio_algo_setup_algo_proc_callback(NULL);
    }

    return 0;
}
#endif
