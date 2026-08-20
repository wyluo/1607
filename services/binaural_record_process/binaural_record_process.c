/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "hal_trace.h"
#include "audio_dump.h"
#include "speech_cfg.h"
#include "binaural_record_process.h"
#include "binaural_record_process_cfg_default.h"

/* 16 or 24 */ 
// #define VOICE_AUDIO_DUMP_BITS       (16)

// #define VOICE_SELECT_CH     (0)
// #defined PCM_16BIT

#if PCM_16BIT
typedef int16_t PCM_T;
#else
typedef int32_t PCM_T;
#endif

#if defined(VOICE_NS2FLOAT)
SpeechNs2FloatState *voice_ns2float_st = NULL;
#endif

#if defined(VOICE_COMPEXP)
static MultiCompexpState *voice_compexp_st = NULL;
#endif

#if defined(VOICE_EQ)
static EqState *voice_eq_st = NULL;
#endif

static uint32_t g_stream_ch_num = 0;
static uint32_t g_stream_frame_len = 0;
#ifdef VOICE_SELECT_CH
static PCM_T *g_voice_process_buf = NULL;
#endif

#ifdef BINAURAL_RECORD_ADC_HIGH_SAMPLE_RATE
#include "hal_codec.h"
static const int32_t adc_dsf_coef_192k_to_48k[] = {
    #include "adc_dsf_coef_192k_to_48k.txt"
};

static int32_t _set_adc_down_sampling_filter(uint32_t high_sample_rate, uint32_t real_sample_rate)
{
    ASSERT(high_sample_rate == BINAURAL_RECORD_ADC_HIGH_SAMPLE_RATE, "[%s] Don't support high_sample_rate: %d", __func__, high_sample_rate);
    ASSERT(real_sample_rate == BINAURAL_RECORD_SAMPLE_RATE, "[%s] Don't support real_sample_rate: %d", __func__, real_sample_rate);

    hal_codec_adc_set_dsf(ADC_DSF_ID_0, adc_dsf_coef_192k_to_48k, sizeof(adc_dsf_coef_192k_to_48k) / sizeof(int32_t));

    return 0;
}
#endif

int32_t binaural_record_process_init(uint32_t sample_rate, uint32_t bits, uint32_t ch_num, uint32_t frame_len, uint8_t *buf, uint32_t buf_size)
{
#ifdef BINAURAL_RECORD_ADC_HIGH_SAMPLE_RATE
    _set_adc_down_sampling_filter(BINAURAL_RECORD_ADC_HIGH_SAMPLE_RATE, BINAURAL_RECORD_SAMPLE_RATE);
    frame_len /= (BINAURAL_RECORD_ADC_HIGH_SAMPLE_RATE / BINAURAL_RECORD_SAMPLE_RATE);
    sample_rate = BINAURAL_RECORD_SAMPLE_RATE;
#endif

    TRACE(0, "[%s] sample_rate: %d, bits: %d, ch_num: %d, frame_len: %d", __func__, sample_rate, bits, ch_num, frame_len);

#ifdef PCM_16BIT
    ASSERT(bits == 16, "[%s] bits(%d) != 16", __func__, bits);
#else
    ASSERT((bits == 24) || (bits == 32), "[%s] bits(%d) != 24 or 32", __func__, bits);
#endif

    g_stream_ch_num = ch_num;
    g_stream_frame_len = frame_len;

    speech_heap_init(buf, buf_size);
#ifdef VOICE_SELECT_CH
    g_voice_process_buf = (PCM_T *)speech_calloc(frame_len, sizeof(PCM_T));
#endif

#if defined(VOICE_NS2FLOAT)
    voice_ns2float_st = speech_ns2float_create(sample_rate, frame_len, 0, &voice_ns2float_cfg);
#endif

#if defined(VOICE_COMPEXP)
    voice_compexp_st = multi_compexp_create(sample_rate, frame_len, &voice_compexp_cfg);
#endif

#if defined(VOICE_EQ)
    voice_eq_st = eq_init(sample_rate, frame_len, &voice_eq_cfg);
#endif

#if VOICE_AUDIO_DUMP_BITS == 16
    audio_dump_init(frame_len, sizeof(int16_t), 1);
#elif VOICE_AUDIO_DUMP_BITS == 24
    audio_dump_init(frame_len, sizeof(PCM_T), 1);
#endif

    return 0;
}

int32_t binaural_record_process_deinit(void)
{
#ifdef VOICE_AUDIO_DUMP_BITS
    audio_dump_deinit();
#endif

#if defined(VOICE_EQ)
    eq_destroy(voice_eq_st);
#endif

#if defined(VOICE_COMPEXP)
    multi_compexp_destroy(voice_compexp_st);
#endif

#if defined(VOICE_NS2FLOAT)
    speech_ns2float_destroy(voice_ns2float_st);
#endif

#ifdef VOICE_SELECT_CH
    speech_free(g_voice_process_buf);
    g_voice_process_buf = NULL;
#endif

    size_t total = 0, used = 0, max_used = 0;
    speech_memory_info(&total, &used, &max_used);
    TRACE(0, "[%s] total - %d, used - %d, max_used - %d.", __func__, total, used, max_used);
    ASSERT(used == 0, "[%s] used != 0", __func__);

    return 0;
}

int32_t binaural_record_process_run(void *_pcm_buf, uint32_t pcm_len)
{
    // FIXME: When support Call tx algo, will enable this assert.
    // ASSERT(pcm_len == g_stream_ch_num * g_stream_frame_len, "[%s] pcm_len(%d) != ch_num(%d) * frame_len(%d)", __func__, pcm_len, g_stream_ch_num, g_stream_frame_len);

    PCM_T POSSIBLY_UNUSED *pcm_buf = (PCM_T *)_pcm_buf;

    // TRACE(2, "[%s] pcm_len: %d", __func__, pcm_len);

#ifdef VOICE_AUDIO_DUMP_BITS
    uint32_t dump_ch = 0;
    audio_dump_clear_up();
#endif

#ifdef VOICE_SELECT_CH
    for (uint32_t i=0; i<g_stream_frame_len; i++) {
        g_voice_process_buf[i] = pcm_buf[g_stream_ch_num * i + VOICE_SELECT_CH];
    }
    pcm_buf = g_voice_process_buf;
    pcm_len = g_stream_frame_len;
#endif

#if VOICE_AUDIO_DUMP_BITS == 16
    audio_dump_add_channel_data_from_multi_channels_32bit_to_16bit(dump_ch++, pcm_buf, pcm_len, 1, 0, 8);
#elif VOICE_AUDIO_DUMP_BITS == 24
    audio_dump_add_channel_data(dump_ch++, pcm_buf, pcm_len);
#endif

#ifdef PCM_16BIT
#if defined(VOICE_NS2FLOAT)
    speech_ns2float_process(voice_ns2float_st, pcm_buf, pcm_len);
#endif
#if defined(VOICE_COMPEXP)
    multi_compexp_process(voice_compexp_st, pcm_buf, pcm_len);
#endif
#if defined(VOICE_EQ)
    eq_process(voice_eq_st, pcm_buf, pcm_len);
#endif

#else // 24 or 32 bit

#if defined(VOICE_NS2FLOAT)
    speech_ns2float_process_int24(voice_ns2float_st, pcm_buf, pcm_len);
#endif
#if defined(VOICE_COMPEXP)
    multi_compexp_process_int24(voice_compexp_st, pcm_buf, pcm_len);
#endif
#if defined(VOICE_EQ)
    eq_process_int24(voice_eq_st, pcm_buf, pcm_len);
#endif

#endif // PCM_16BIT

#if VOICE_AUDIO_DUMP_BITS == 16
    audio_dump_add_channel_data_from_multi_channels_32bit_to_16bit(dump_ch++, pcm_buf, pcm_len, 1, 0, 8);
#elif VOICE_AUDIO_DUMP_BITS == 24
    audio_dump_add_channel_data(dump_ch++, pcm_buf, pcm_len);
#endif

#ifdef VOICE_SELECT_CH
    pcm_buf = (PCM_T *)_pcm_buf;
    for (uint32_t i=0; i<g_stream_frame_len; i++) {
        pcm_buf[g_stream_ch_num * i + VOICE_SELECT_CH] = g_voice_process_buf[i];
    }
#endif

#ifdef VOICE_AUDIO_DUMP_BITS
    audio_dump_run();
#endif

    return 0;
}
