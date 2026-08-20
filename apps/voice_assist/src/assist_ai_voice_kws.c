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
#ifdef VOICE_ASSIST_AI_KWS_ENABLED
#include <string.h>
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "plat_types.h"
#include "audioflinger.h"
#include "speech_ssat.h"
#include "app_anc_assist.h"

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"kws";

static uint8_t *g_stream_buf_ptr    = NULL;
static AF_STREAM_HANDLER_T g_stream_handler = NULL;

static uint32_t g_talk_ch = 0;
static uint32_t g_mic_index_buf[1];

static int32_t _assist_ai_voice_kws_callback(anc_assist_frame_data_t *buf);

int32_t assist_ai_voice_kws_open(struct AF_STREAM_CONFIG_T *stream_cfg)
{
    ASSERT(stream_cfg != NULL, "[%s] stream_cfg = NULL", __func__);
    ASSERT(stream_cfg->bits == AUD_BITS_16, "[%s] bits(%d) is invalid", __func__, stream_cfg->bits);
    ASSERT(stream_cfg->channel_num == AUD_CHANNEL_NUM_1, "[%s] ch(%d) is invalid", __func__, stream_cfg->channel_num);

    TRACE(0, "[%s] KWS open stream: fs: %d, ch: %d, bits: %d, size: %d", __func__,
        stream_cfg->sample_rate,
        stream_cfg->channel_num,
        stream_cfg->bits,
        stream_cfg->data_size);

    g_stream_buf_ptr = stream_cfg->data_ptr;
    g_stream_handler = stream_cfg->handler;

    app_anc_assist_open(_index);

    return 0;
}

int32_t assist_ai_voice_kws_close(void)
{
    TRACE(0, "[%s] KWS close stream", __func__);

    g_stream_buf_ptr = NULL;
    g_stream_handler = NULL;

    app_anc_assist_close(_index);

    return 0;
}

// int16_t _get_max_pcm_val(int16_t *pcm_buf, uint32_t pcm_len)
// {
//     int16_t max = 0;
//     for (uint32_t i=0; i<pcm_len; i++) {
//         if (max < pcm_buf[i]) {
//             max = pcm_buf[i];
//         }
//     }

//     return max;
// }

static int32_t _assist_ai_voice_kws_callback(anc_assist_frame_data_t *buf)
{
    // TRACE(0, "[%s] len = %d", __func__, len);
    uint32_t len = buf->frame_len;

    if ((g_stream_handler == NULL) || (g_stream_buf_ptr == NULL)) {
        return 1;
    }

    uint32_t mic_buf_index;
    app_anc_assist_get_mic_buf_index(g_talk_ch, &mic_buf_index);
    float   *input_pcm_buf = buf->adc_ch_buf[mic_buf_index];
    int16_t *out_pcm_buf = (int16_t *)g_stream_buf_ptr;

    for (uint32_t i=0; i<len; i++) {
        out_pcm_buf[i] = speech_ssat_int16((int32_t)(input_pcm_buf[i] / (256 / 1)));   // 1:0dB; 16:24db; 8:18
    }
    g_stream_handler((uint8_t *)out_pcm_buf, len * sizeof(int16_t));

    return 0;
}

anc_assist_user_mic_cfg_t _app_voice_assist_kws_get_mic_cfg(void)
{
    uint32_t kws_mic_map = 0;
    anc_assist_user_mic_cfg_t kws_mic_cfg;

    kws_mic_map |= g_talk_ch;

    kws_mic_cfg.mic_ch_map = kws_mic_map;
    kws_mic_cfg.fs = 16000;

    return kws_mic_cfg;
}

static const voice_assist_algo_callback_t voice_assist_kws_algo = {
    .cap_process = _assist_ai_voice_kws_callback,
};

static const voice_assist_stream_callback_t voice_assist_kws_stream = {
    .get_mic_cfg       = _app_voice_assist_kws_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_ai_voice_kws_cfg = {
    .voice_assist_callback = &voice_assist_kws_stream,
    .assist_algo_dsp = &voice_assist_kws_algo,
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t assist_ai_voice_kws_init(void)
{
    g_talk_ch = ANC_TALK_MIC_CH_L;
    g_mic_index_buf[0] = g_talk_ch;
    _index = app_voice_assist_stream_register(user_name, &voice_assist_ai_voice_kws_cfg, NULL, g_mic_index_buf);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_ai_voice_kws_cfg);

    return 0;
}
#endif
