/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#include <string.h>
#include "hal_trace.h"
#include "plat_types.h"
#include "app_voice_assist_ecns.h"

//#define VOICE_ASSIST_ECNS_TEST_ENABLED
//#define KWS_FONT_END_ALGO

#define ECNS_SAMPLE_RATE_16K    (16000)
#define ECNS_FRAME_LEN          (120)   // 7.5ms @ 16k
#define ECNS_IN_CH_NUM          (2)     // fb_mic + talk_mic

// Algo PCM sample bytes: 2 = int16, 4 = int32(24bit)
#ifndef VOICE_ASSIST_ECNS_SAMPLE_BYTES
#define VOICE_ASSIST_ECNS_SAMPLE_BYTES   (2)
#endif

// Algo MCPS requirement for DVFS, override per actual algo
#ifndef VOICE_ASSIST_ECNS_MCPS
#define VOICE_ASSIST_ECNS_MCPS           (30)
#endif

POSSIBLY_UNUSED static uint32_t user_index;
POSSIBLY_UNUSED static const uint8_t* const user_name = (const uint8_t*)"ecns";

#ifdef VOICE_ASSIST_ECNS_DSP_ENABLED
/* ==================================================================== *
 *                     DSP (algo server) side                           *
 * ==================================================================== */

#include "app_anc_assist.h"
#include "app_anc_assist_comm.h"

// Registered ECNS algo (mcpp style callback table, registered by algo owner on DSP side)
static const algo_process_stream_t *g_ecns_algo = NULL;
static APP_MCPP_STREAM_PCM_INFO_T g_ecns_cfg = {0};

// Shared info delivered by BTH (contains dev address of output_buf)
static voice_assist_ecns_msg_t *g_ecns_msg = NULL;

#if (VOICE_ASSIST_ECNS_SAMPLE_BYTES == 2)
static int16_t ecns_in_buf[ECNS_IN_CH_NUM * ECNS_FRAME_LEN];
static int16_t ecns_out_buf[ECNS_FRAME_LEN];
static int16_t ecns_ref_buf[ECNS_FRAME_LEN];
#else
static int32_t ecns_in_buf[ECNS_IN_CH_NUM * ECNS_FRAME_LEN];
static int32_t ecns_out_buf[ECNS_FRAME_LEN];
static int32_t ecns_ref_buf[ECNS_FRAME_LEN];
#endif

static POSSIBLY_UNUSED uint8_t speech_buf[150 * 1024] = {0};

int32_t app_voice_assist_ecns_algo_register(const algo_process_stream_t *algo)
{
    ASSERT(algo != NULL, "[%s] algo is NULL", __func__);
    ASSERT((algo->open != NULL) && (algo->close != NULL) && (algo->process != NULL),
           "[%s] open/close/process must be implemented", __func__);

    g_ecns_algo = algo;
    TRACE(0, "[%s] ecns algo registered", __func__);

    return 0;
}

int32_t app_voice_assist_ecns_algo_unregister(void)
{
    g_ecns_algo = NULL;
    return 0;
}

static int32_t voice_assist_ecns_open(void)
{
    ASSERT(g_ecns_algo != NULL, "[%s] ecns algo is not registered", __func__);

    g_ecns_msg = (voice_assist_ecns_msg_t *)voice_assist_get_user_ptr(user_name);
    ASSERT(g_ecns_msg != NULL, "[%s] user ptr is NULL", __func__);

    memset(&g_ecns_cfg, 0, sizeof(g_ecns_cfg));
    g_ecns_cfg.in.sample_rate      = ECNS_SAMPLE_RATE_16K;
    g_ecns_cfg.in.sample_bytes     = VOICE_ASSIST_ECNS_SAMPLE_BYTES;
    g_ecns_cfg.in.algo_frame_len   = ECNS_FRAME_LEN;
    g_ecns_cfg.in.channel_num      = ECNS_IN_CH_NUM;
    g_ecns_cfg.out.sample_rate     = ECNS_SAMPLE_RATE_16K;
    g_ecns_cfg.out.sample_bytes    = VOICE_ASSIST_ECNS_SAMPLE_BYTES;
    g_ecns_cfg.out.frame_len       = ECNS_FRAME_LEN;
    g_ecns_cfg.out.channel_num     = 1;

    return g_ecns_algo->open(&g_ecns_cfg);
}

static int32_t voice_assist_ecns_close(void)
{
    if (g_ecns_algo != NULL) {
        return g_ecns_algo->close();
    }
    return 0;
}

static int32_t voice_assist_ecns_reset(void)
{
    ASSERT(g_ecns_algo != NULL, "[%s] ecns algo is not registered", __func__);

    g_ecns_algo->close();
    return g_ecns_algo->open(&g_ecns_cfg);
}

static int32_t voice_assist_ecns_get_freq(void)
{
    return VOICE_ASSIST_ECNS_MCPS;
}

static int32_t voice_assist_ecns_set_mode(uint32_t mode)
{
    TRACE(2, "[%s] mode: %d", __func__, mode);
    return 0;
}

static int32_t voice_assist_ecns_ctrl(uint32_t ctrl, uint8_t *ptr, uint32_t ptr_len)
{
    TRACE(3, "[%s] ctrl: %d, len: %d", __func__, ctrl, ptr_len);

    if (g_ecns_algo != NULL && g_ecns_algo->ctl != NULL) {
        return g_ecns_algo->ctl(ctrl, ptr, ptr_len);
    }

    return 0;
}

#ifdef VOICE_ASSIST_ECNS_TEST_ENABLED
/*
 * Built-in pass-through test algo, used to verify the cross-core flow when
 * no real algo is registered:
 *   BTH mic capture -> SIMO FIFO -> DSP cap_process -> shared output buf
 *   -> RPC notify -> BTH result_handler -> voice_assist_get_algo_output_buf()
 * Output = talk mic channel (channel 1 of the interleaved input)
 */
static int32_t voice_assist_ecns_test_open(APP_MCPP_STREAM_PCM_INFO_T *cfg)
{
    TRACE(4, "[%s] sr=%d bytes=%d ch=%d frame_len=%d", __func__,
          cfg->in.sample_rate, cfg->in.sample_bytes, cfg->in.channel_num, cfg->in.algo_frame_len);

    speech_heap_init(speech_buf, sizeof(speech_buf));
    kws_font_end_algo_open(cfg, default_allocator());

    return 0;
}

static int32_t voice_assist_ecns_test_close(void)
{
    TRACE(1, "[%s]", __func__);

    kws_font_end_algo_close();

    return 0;
}

static int32_t voice_assist_ecns_test_process(uint8_t *in, uint8_t *out, uint32_t frame_len)
{
#if (VOICE_ASSIST_ECNS_SAMPLE_BYTES == 2)
    int16_t *in16 = (int16_t *)in;
    int16_t *out16 = (int16_t *)out;
#ifdef KWS_FONT_END_ALGO
    kws_font_end_algo_process(in16, ecns_ref_buf, frame_len, out16);
#else
    for (uint32_t i = 0; i < frame_len; i++) {
        out16[i] = in16[2 * i + 1];
    }
#endif
#else
    int32_t *in32 = (int32_t *)in;
    int32_t *out32 = (int32_t *)out;
    for (uint32_t i = 0; i < frame_len; i++) {
        out32[i] = in32[2 * i + 1];
    }
#endif

    static uint32_t frame_cnt = 0;
    if ((frame_cnt++ % 133) == 0) {
        TRACE(1, "[%s] dsp frame %d", __func__, frame_cnt);
    }

    return 0;
}

static const algo_process_stream_t voice_assist_ecns_test_algo = {
    .open       = voice_assist_ecns_test_open,
    .close      = voice_assist_ecns_test_close,
    .process    = voice_assist_ecns_test_process,
};
#endif

/*
 * DSP side data entry: fb/talk float(24bit scale) -> interleaved PCM -> algo
 * -> float output written directly into BTH shared buffer -> RPC notify BTH
 */
static int32_t voice_assist_ecns_process(anc_assist_frame_data_t *process_frame_data)
{
    if (g_ecns_algo == NULL || g_ecns_algo->process == NULL || g_ecns_msg == NULL) {
        return -1;
    }

    uint32_t frame_len = process_frame_data->frame_len;
    ASSERT(((frame_len % ECNS_FRAME_LEN) == 0),
           "[%s] frame_len %d is not multiple of %d", __func__, frame_len, ECNS_FRAME_LEN);
    ASSERT(frame_len <= VOICE_ASSIST_ALGO_OUTPUT_MAX_FRAME,
           "[%s] frame_len %d overflow", __func__, frame_len);

    // mic channel map is delivered by BTH via stream register user_mic_cfg
    uint32_t fb_ch = 0;
    uint32_t talk_ch = 0;
    uint32_t ref_ch = 0;
    uint32_t *mic_cfg = voice_assist_get_user_mic_cfg(user_name);
    ASSERT(mic_cfg != NULL, "[%s] user mic cfg is NULL", __func__);
    memcpy(&fb_ch, &mic_cfg[0], sizeof(uint32_t));
    memcpy(&talk_ch, &mic_cfg[1], sizeof(uint32_t));
    memcpy(&ref_ch, &mic_cfg[2], sizeof(uint32_t));

    uint32_t fb_mic_buf_index = 0;
    uint32_t talk_mic_buf_index = 0;
    uint32_t ref_mic_buf_index = 0;
    if ((app_anc_assist_get_mic_buf_index(fb_ch, &fb_mic_buf_index) != 0) ||
        (app_anc_assist_get_mic_buf_index(talk_ch, &talk_mic_buf_index) != 0) ||
        (app_anc_assist_get_mic_buf_index(ref_ch, &ref_mic_buf_index) != 0)) {
        TRACE(0, "[%s] WARNING:fb/talk/ref mic not in opened mic cfg", __func__);
        return -1;
    }

    float *fb_mic_buf = process_frame_data->adc_ch_buf[fb_mic_buf_index];
    float *talk_mic_buf = process_frame_data->adc_ch_buf[talk_mic_buf_index];
    float *ref_mic_buf = process_frame_data->adc_ch_buf[ref_mic_buf_index];
    float *output_buf = g_ecns_msg->output_buf;

    for (uint32_t offset = 0; offset < frame_len; offset += ECNS_FRAME_LEN) {
#if (VOICE_ASSIST_ECNS_SAMPLE_BYTES == 2)
        // float(24bit) -> int16: drop 8bit precision
        for (uint32_t i = 0; i < ECNS_FRAME_LEN; i++) {
            ecns_in_buf[2 * i]      = (int16_t)(fb_mic_buf[offset + i] * (1.f / (1 << 8)));
            ecns_in_buf[2 * i + 1]  = (int16_t)(talk_mic_buf[offset + i] * (1.f / (1 << 8)));
            ecns_ref_buf[i]         = (int16_t)(ref_mic_buf[offset + i] * (1.f / (1 << 8)));
        }

        g_ecns_algo->process((uint8_t *)ecns_in_buf, (uint8_t *)ecns_out_buf, ECNS_FRAME_LEN);

        // int16 -> float(24bit), keep same scale as other framework data
        for (uint32_t i = 0; i < ECNS_FRAME_LEN; i++) {
            output_buf[offset + i] = (float)ecns_out_buf[i] * (1 << 8);
        }
#else
        // 24bit: float/int32 share the same scale, direct conversion
        for (uint32_t i = 0; i < ECNS_FRAME_LEN; i++) {
            ecns_in_buf[2 * i]      = (int32_t)fb_mic_buf[offset + i];
            ecns_in_buf[2 * i + 1]  = (int32_t)talk_mic_buf[offset + i];
            ecns_ref_buf[i]         = (int32_t)ref_mic_buf[offset + i];
        }

        g_ecns_algo->process((uint8_t *)ecns_in_buf, (uint8_t *)ecns_out_buf, ECNS_FRAME_LEN);

        for (uint32_t i = 0; i < ECNS_FRAME_LEN; i++) {
            output_buf[offset + i] = (float)ecns_out_buf[i];
        }
#endif
    }

    // RPC notify BTH: output frame is ready (data itself is already in the shared buffer)
    static voice_assist_ecns_notify_t notify;
    notify.frame_len = frame_len;
    notify.seq++;
    anc_assist_dsp_send_result_to_apply(user_index, (uint8_t *)&notify, sizeof(notify), 0);

    return 0;
}

static const voice_assist_algo_callback_t voice_assist_ecns_algo = {
    .open           = voice_assist_ecns_open,
    .close          = voice_assist_ecns_close,
    .reset          = voice_assist_ecns_reset,
    .get_freq       = voice_assist_ecns_get_freq,
    .set_mode       = voice_assist_ecns_set_mode,
    .ctrl           = voice_assist_ecns_ctrl,
    .cap_process    = voice_assist_ecns_process,
};

static const voice_assist_user_register_cfg voice_assist_ecns_dsp_cfg = {
    .assist_algo_dsp         = &voice_assist_ecns_algo,
};

int32_t app_voice_assist_ecns_dsp_init(void)
{
    TRACE(0, "[%s] user_index = %d", __func__, user_index);

#ifdef VOICE_ASSIST_ECNS_TEST_ENABLED
    // Auto register the built-in pass-through test algo when no real algo registered
    if (g_ecns_algo == NULL) {
        app_voice_assist_ecns_algo_register(&voice_assist_ecns_test_algo);
    }
#endif

    app_voice_assist_dsp_register(&user_index, user_name, (voice_assist_user_register_cfg *)&voice_assist_ecns_dsp_cfg);

    return 0;
}
#endif

#ifdef VOICE_ASSIST_ECNS_STREAM_ENABLED
/* ==================================================================== *
 *                     BTH (stream client) side                         *
 * ==================================================================== */

#include "tgt_hardware.h"
#include "app_utils.h"
#include "anc_assist_anc.h"
#include "app_anc_assist.h"
#include "app_anc_assist_comm.h"

// Algo output buffer: located on BTH, written directly by DSP
// (dev address delivered to DSP via msg)
static float voice_assist_algo_output_buf[VOICE_ASSIST_ALGO_OUTPUT_MAX_FRAME];
static uint32_t g_output_frame_len = 0;

// Shared info delivered to DSP
static voice_assist_ecns_msg_t dsp_ecns_core_msg;
// fb/talk/ref mic channel map, delivered on register, read by DSP via voice_assist_get_user_mic_cfg
static uint32_t g_mic_index_buf[3];

static uint32_t g_ecns_ref_cnt = 0;

int32_t voice_assist_get_algo_output_buf(float **buf, uint32_t *frame_len)
{
    if (buf) {
        *buf = voice_assist_algo_output_buf;
    }
    if (frame_len) {
        *frame_len = g_output_frame_len;
    }

    return 0;
}

// RPC notification from DSP after each output frame is ready
static int32_t voice_assist_ecns_result_handler(void *buf, uint32_t len, void *other, uint32_t sub_cmd)
{
    voice_assist_ecns_notify_t notify;
    ASSERT(len >= sizeof(notify), "[%s] notify len %d error", __func__, len);
    memcpy(&notify, buf, sizeof(notify));

    // Output data itself is already in the shared buffer, update meta info only
    if (notify.frame_len <= VOICE_ASSIST_ALGO_OUTPUT_MAX_FRAME) {
        g_output_frame_len = notify.frame_len;
    }

#ifdef VOICE_ASSIST_ECNS_TEST_ENABLED
    static uint32_t notify_cnt = 0;
    if ((notify_cnt++ % 133) == 0) {
        TRACE(3, "[%s] seq=%d frame_len=%d out[0]=%d", __func__,
              notify.seq, g_output_frame_len, (int32_t)voice_assist_algo_output_buf[0]);
    }
#endif

    return 0;
}

// TODO: if AEC needs DAC far-end reference, add CAP_REF channels here
// (e.g. PCM_CHANNEL_MAP_CAP_REF / CAP_REF2), or implement get_spk_ch_map
static anc_assist_user_mic_cfg_t voice_assist_ecns_get_mic_cfg(void)
{
    anc_assist_user_mic_cfg_t mic_cfg;
    mic_cfg.mic_ch_map = ANC_FB_MIC_CH_L | ANC_TALK_MIC_CH_L | ANC_REF_MIC_CH_L;
    mic_cfg.fs = ECNS_SAMPLE_RATE_16K;

    return mic_cfg;
}

static const voice_assist_stream_callback_t voice_assist_ecns_stream = {
    .get_mic_cfg    = voice_assist_ecns_get_mic_cfg,
    .get_spk_ch_map = NULL,
    .result_handler = voice_assist_ecns_result_handler,
};

static const voice_assist_user_register_cfg voice_assist_ecns_stream_cfg = {
    .voice_assist_callback   = &voice_assist_ecns_stream,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ECNS_SRV_CORE,
};

int32_t app_voice_assist_ecns_stream_init(void)
{
#ifdef CPU_TO_DEV_ADDR_REMAP
    dsp_ecns_core_msg.output_buf = (float *)addr_remap_cpu_to_dev((uint32_t)voice_assist_algo_output_buf);
#else
    dsp_ecns_core_msg.output_buf = voice_assist_algo_output_buf;
#endif

    g_mic_index_buf[0] = ANC_FB_MIC_CH_L;
    g_mic_index_buf[1] = ANC_TALK_MIC_CH_L;
    g_mic_index_buf[2] = ANC_REF_MIC_CH_L;

    TRACE(0, "[%s].. cli core = %d srv core = %d", __func__,
          voice_assist_ecns_stream_cfg.user_cli_core, voice_assist_ecns_stream_cfg.user_srv_core);

    user_index = app_voice_assist_stream_register(user_name,
                                                  (voice_assist_user_register_cfg *)&voice_assist_ecns_stream_cfg,
                                                  (uint8_t *)&dsp_ecns_core_msg,
                                                  g_mic_index_buf);

    return 0;
}

int32_t app_voice_assist_ecns_open(void)
{
    g_ecns_ref_cnt++;

    if (g_ecns_ref_cnt == 1) {
        TRACE(1, "[%s] first consumer, open, ref_cnt = %d", __func__, g_ecns_ref_cnt);
        app_anc_assist_open(user_index);
    } else {
        TRACE(1, "[%s] already running, ref_cnt = %d", __func__, g_ecns_ref_cnt);
    }

    return 0;
}


int32_t app_voice_assist_ecns_close(void)
{
    if (g_ecns_ref_cnt == 0) {
        TRACE(1, "[%s] WARNING: not opened, ref_cnt = 0", __func__);
        return -1;
    }

    g_ecns_ref_cnt--;

    if (g_ecns_ref_cnt == 0) {
        TRACE(1, "[%s] last consumer left, close", __func__);
        g_output_frame_len = 0;
        app_anc_assist_close(user_index);
    } else {
        TRACE(1, "[%s] consumer left, ref_cnt = %d", __func__, g_ecns_ref_cnt);
    }

    return 0;
}

int32_t app_voice_assist_ecns_reset(void)
{
    TRACE(0, "[%s] reset", __func__);
    app_anc_assist_reset(user_index);

    return 0;
}

int32_t app_voice_assist_ecns_ctrl(uint32_t ctrl, uint8_t *buf, uint32_t len)
{
    // Forwarded to DSP side voice_assist_ecns_ctrl via RPC CTRL_ALGO
    return app_anc_assist_ctrl_algo(user_index, ctrl, ANC_ASSIST_CTRL_TYPE_BUF, buf, len);
}
#endif
