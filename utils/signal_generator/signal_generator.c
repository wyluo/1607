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
#include "hal_trace.h"
#include <math.h>
#include <string.h>
#include "signal_generator.h"
#include "dsp/fast_math_functions.h"

// DEFINE
#define _PI               3.14159265358979f

// Modify this to support ultra low sample rate. e.g. 5Hz
#define MULTI_BUF       (1)

// NOTE: Support sample rate: x.xk
#define PERIOD_CNT      (10)

// max sample rate: 48k
#define PCM_BUF_LEN     (48 * sizeof(int) * PERIOD_CNT * MULTI_BUF)


// global parameters
static SG_TYPE_T g_type = 0;
static double g_gain = 1.0f;
static int32_t  g_bits_max_val = 0;
static double g_gain_by_bits_max_val = 0.0;
static uint32_t g_sample_bytes = 2;
static uint32_t g_channel_num = 1;

static uint32_t g_pcm_index = 0;
static uint32_t g_pcm_len = 0;
static uint8_t g_pcm_buf[PCM_BUF_LEN];

static bool g_direct_cal_tone_flag = true;
static uint64_t g_direct_cal_count = 0;
static double g_direct_single_step = 0;
static double g_direct_single_x_step = 0;
static double g_direct_x_pos = 0;
static uint32_t g_sample_rate = 0;

/* White Noise */
static uint32_t g_rand_seed = 1;

static uint32_t g_sweep_freq_hz = 1000;
static float g_sweep_phase = 0.0f;
static float g_sweep_phase_increment = 0.0f;

void _srand(uint32_t seed)
{
    g_rand_seed = seed;
}

int32_t _rand(void)
{
    int max = g_bits_max_val + 1;

    g_rand_seed = g_rand_seed * 1103515245 + 12345;

    return (int32_t)(((int32_t)(g_rand_seed % (2 * max)) - max) * (float)g_gain);
}

/* Pink Noise */
#include <math.h>
#define MAX_STAGE 8

typedef struct {
    float alpha;
    float z;
} lp_stage_t;

typedef struct {
    lp_stage_t stage[MAX_STAGE];
    int num;
    float gain;
} pink_filter_t;

static pink_filter_t g_pink_filter_st;

void pink_filter_init(pink_filter_t *pf, float Fs)
{
    static const float fc_list[] = {
        20.0f, 50.0f, 125.0f, 315.0f,
        800.0f, 2000.0f, 5000.0f, 12000.0f
    };

    pf->num = 0;

    for (int i = 0; i < 8; i++) {
        if (fc_list[i] < 0.45f * Fs) {
            float fc = fc_list[i];
            float a = expf(-2.0f * M_PI * fc / Fs);

            pf->stage[pf->num].alpha = a;
            pf->stage[pf->num].z = 0.0f;
            pf->num++;
        }
    }

    pf->gain = 1.0f / pf->num;
}

int32_t pink_process(pink_filter_t *pf, int32_t white)
{
    float sum = 0.0f;

    for (int i = 0; i < pf->num; i++) {
        lp_stage_t *s = &pf->stage[i];
        s->z = (1.0f - s->alpha) * white + s->alpha * s->z;
        sum += s->z;
    }

    return (int32_t)(sum * pf->gain);
}

/* API */
void signal_generator_init(SG_TYPE_T type, uint32_t sample_rate, uint32_t bits, uint32_t channel_num, float gain_dB)
{
    uint32_t period_samples = 0;
    uint32_t period_cnt = 1;

    g_gain = powf(10, gain_dB / 20);

    TRACE(5, "[%s] type=%d, %dHz, %dbits, %dch, gain(x1000)=%d.", __func__, type, sample_rate, bits, channel_num, (int32_t)(g_gain * 1000));
    ASSERT((bits == 16) || (bits == 24) || (bits == 32), "[%s] bits(%d) is invalid", __func__, bits);
    ASSERT(type < (int32_t)sample_rate / 2, "[%s] type >= sample_rate / 2", __func__);

    g_type = type;
    g_sample_bytes = ((bits + 8) / 16) * sizeof(int16_t);
    g_channel_num =  channel_num;
    g_pcm_index = 0;
    g_bits_max_val = ((0x00000001 << (bits-1)) - 1);
    g_gain_by_bits_max_val = g_gain * g_bits_max_val;

    g_direct_cal_tone_flag = false;

    if (type <= 0) {
        if (type == SG_TYPE_TONE_SWEEP) {
            g_sample_rate = sample_rate;
            g_sweep_freq_hz = 1000;
            g_sweep_phase = 0.0f;
            g_sweep_phase_increment = 2.0f * _PI * g_sweep_freq_hz / sample_rate;
            TRACE(3, "[%s] Sweep tone initialized: freq=%dHz, gain(x100)=%d", __func__, g_sweep_freq_hz, (int)(g_gain_by_bits_max_val * 100));
            return;
        } else if (type == SG_TYPE_WHITE_NOISE) {
            ASSERT(bits <= 24, "[%s] White Noise: bits > 24", __func__);
            TRACE(0, "[%s] White Noise", __func__);
            _srand(3);
        } else if (type == SG_TYPE_PINK_NOISE) {
            ASSERT(bits <= 24, "[%s] Pink Noise: bits > 24", __func__);
            TRACE(0, "[%s] Pink Noise", __func__);
            _srand(3);
            pink_filter_init(&g_pink_filter_st, sample_rate);
        } else {
            TRACE(5, "[%s] type(%d) is invalid.", __func__, type);
        }
    } else {
        for (period_cnt = 1; period_cnt <= PERIOD_CNT; period_cnt++) {
            if ((type % period_cnt == 0) && (sample_rate % (type / period_cnt) == 0)) {
                period_samples = sample_rate / (type / period_cnt);
                break;
            }
        }

        if (period_cnt <= PERIOD_CNT) {
            int16_t *pcm_buf_int16 = (int16_t *)g_pcm_buf;
            int32_t *pcm_buf_int32 = (int32_t *)g_pcm_buf;
            ASSERT(period_samples * g_sample_bytes <= PCM_BUF_LEN, "[%s] period_samples(%d) > PCM_BUF_LEN", __func__, period_samples);
            for (uint32_t i=0; i<period_samples; i++) {
                if (g_sample_bytes == sizeof(int16_t)) {
                    pcm_buf_int16[i] = (int16_t)(sin(i * 2 * _PI * period_cnt / period_samples) * g_gain_by_bits_max_val);
                } else {
                    pcm_buf_int32[i] = (int32_t)(sin(i * 2 * _PI * period_cnt  / period_samples) * g_gain_by_bits_max_val);
                }
            }
            g_pcm_len = period_samples;
            TRACE(0, "[%s] period_cnt = %d, g_pcm_len = %d", __func__, period_cnt, g_pcm_len);
        } else {
            g_sample_rate = sample_rate;
            g_direct_cal_tone_flag = true;
            g_direct_cal_count = 0;
            g_direct_x_pos = 0;
            g_direct_single_step = (double)type / (double)sample_rate;
            g_direct_single_x_step = 2 * (double)_PI * g_direct_single_step;
            TRACE(0, "[%s] g_direct_single_step(x100000) = %d", __func__,  (int)(g_direct_single_step * 100000));
        }
    }
}

void signal_generator_deinit(void)
{
    memset(g_pcm_buf, 0, PCM_BUF_LEN * sizeof(uint8_t));
    g_direct_cal_tone_flag = false;
    g_direct_cal_count = 0;
    g_direct_single_step = 0;
    g_direct_single_x_step = 0;
    g_direct_x_pos = 0;

    g_sample_rate = 0;
    // Clean up sweep tone variables
    g_sweep_freq_hz = 1000;
    g_sweep_phase = 0.0f;
    g_sweep_phase_increment = 0.0f;
}

void signal_generator_get_data(void *pcm_buf, uint32_t frame_len)
{
    ;
}

void signal_generator_loop_get_data(void *pcm_buf, uint32_t frame_len)
{
    if (g_type == SG_TYPE_TONE_SWEEP) {
        // Generate sweep tone with phase continuity
        if (g_sample_bytes == sizeof(int16_t)) {
            int16_t *pcm_buf_i16 = (int16_t *)pcm_buf;
            for (uint32_t i = 0; i < frame_len; i++) {
                float sine_val = arm_sin_f32(g_sweep_phase);
                int16_t sample = (int16_t)((double)sine_val * g_gain_by_bits_max_val);
                for (uint32_t ch = 0; ch < g_channel_num; ch++) {
                    *pcm_buf_i16++ = sample;
                }
                g_sweep_phase += g_sweep_phase_increment;
                // Wrap phase to prevent overflow
                if (g_sweep_phase >= 2.0f * _PI) {
                    g_sweep_phase -= 2.0f * _PI;
                }
            }
        } else {
            int32_t *pcm_buf_i32 = (int32_t *)pcm_buf;
            for (uint32_t i = 0; i < frame_len; i++) {
                float sine_val = arm_sin_f32(g_sweep_phase);
                int32_t sample = (int32_t)((double)sine_val * g_gain_by_bits_max_val);
                for (uint32_t ch = 0; ch < g_channel_num; ch++) {
                    *pcm_buf_i32++ = sample;
                }
                g_sweep_phase += g_sweep_phase_increment;
                // Wrap phase to prevent overflow
                if (g_sweep_phase >= 2.0f * _PI) {
                    g_sweep_phase -= 2.0f * _PI;
                }
            }
        }
    } else if (g_type == SG_TYPE_WHITE_NOISE) {
        int32_t rand_val = 0;
        for (uint32_t i = 0; i < frame_len; i++) {
            rand_val = _rand();
            for (uint32_t ch = 0; ch < g_channel_num; ch++) {
                if (g_sample_bytes == sizeof(int16_t)) {
                    ((int16_t *)pcm_buf)[g_channel_num * i + ch] = (int16_t)rand_val;
                } else {
                    ((int32_t *)pcm_buf)[g_channel_num * i + ch] = (int32_t)rand_val;
                }
            }
        }
    } else if (g_type == SG_TYPE_PINK_NOISE) {
        int32_t rand_val = 0;
        for (uint32_t i = 0; i < frame_len; i++) {
            rand_val = _rand();
            for (uint32_t ch = 0; ch < g_channel_num; ch++) {
                if (g_sample_bytes == sizeof(int16_t)) {
                    ((int16_t *)pcm_buf)[g_channel_num * i + ch] = (int16_t)pink_process(&g_pink_filter_st, rand_val);
                } else {
                    ((int32_t *)pcm_buf)[g_channel_num * i + ch] = (int32_t)pink_process(&g_pink_filter_st, rand_val);
                }
            }
        }
    } else {
        if (g_direct_cal_tone_flag) {
            if (g_sample_bytes == sizeof(int16_t)) {
                int16_t *pcm_buf_i16 = (int16_t *)pcm_buf;
                for (uint32_t i = 0; i < frame_len; i++) {
                    for (uint32_t ch = 0; ch < g_channel_num; ch++) {
                        *pcm_buf_i16++ = (int16_t)round((double)arm_sin_f32((float32_t)(g_direct_x_pos)) * g_gain_by_bits_max_val);
                    }
                    g_direct_x_pos += g_direct_single_x_step;
                    g_direct_cal_count++;
                    if (g_direct_cal_count == g_sample_rate) {
                        g_direct_x_pos = 0;
                        g_direct_cal_count = 0;
                    }
                }
            } else {
                int32_t *pcm_buf_i32 = (int32_t *)pcm_buf;
                for (uint32_t i = 0; i < frame_len; i++) {
                    for (uint32_t ch = 0; ch < g_channel_num; ch++) {
                        *pcm_buf_i32++ = (int32_t)round((double)arm_sin_f32((float32_t)(g_direct_x_pos)) * g_gain_by_bits_max_val);
                    }
                    g_direct_x_pos += g_direct_single_x_step;
                    g_direct_cal_count++;
                    if (g_direct_cal_count == g_sample_rate) {
                        g_direct_x_pos = 0;
                        g_direct_cal_count = 0;
                    }
                }
            }
        } else {
            int16_t *pcm_buf_int16 = (int16_t *)g_pcm_buf;
            int32_t *pcm_buf_int32 = (int32_t *)g_pcm_buf;
            for (uint32_t i = 0; i < frame_len; i++) {
                for (uint32_t ch = 0; ch < g_channel_num; ch++) {
                    if (g_sample_bytes == sizeof(int16_t)) {
                        ((int16_t *)pcm_buf)[g_channel_num * i + ch] = pcm_buf_int16[g_pcm_index];
                    } else {
                        ((int32_t *)pcm_buf)[g_channel_num * i + ch] = pcm_buf_int32[g_pcm_index];
                    }
                }
                g_pcm_index++;
                g_pcm_index = g_pcm_index % g_pcm_len;
            }
        }
    }
}

void signal_generator_set_sweep_frequency(uint32_t freq_hz)
{
    if (g_type != SG_TYPE_TONE_SWEEP) {
        TRACE(1, "[%s] Warning: Not in sweep tone mode", __func__);
        return;
    }

    if (freq_hz == 0 || freq_hz >= g_sample_rate / 2) {
        TRACE(2, "[%s] Error: Invalid frequency %dHz for sample rate %d", __func__, freq_hz, g_sample_rate);
        return;
    }

    g_sweep_freq_hz = freq_hz;
    g_sweep_phase_increment = 2.0f * _PI * freq_hz / g_sample_rate;
}

uint32_t signal_generator_get_sweep_frequency(void)
{
    return g_sweep_freq_hz;
}
