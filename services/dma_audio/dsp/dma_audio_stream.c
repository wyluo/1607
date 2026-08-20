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
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "hal_cache.h"
#include "hal_i2s.h"
#include "dma_audio.h"
#include "dma_audio_stream.h"
#include "dma_audio_stream_conf.h"
#include "aud_data_primitive.h"
#include "dma_audio_fade.h"
#include "dma_audio_port.h"

#ifdef DMA_AUDIO_ALGO
#include "dma_audio_algo.h"
#endif
#include "dma_audio_sync.h"

#define DMA_AUDIO_FADE

#ifdef DMA_AUDIO_DUMP
#include "audio_dump.h"
#define DMA_AUDIO_DUMP_CHANNEL_NUM 4
#endif

#ifdef DMA_AUDIO_DELAY_TEST
#define DELAY_TEST_MAX_PLAY_BUFF_SIZE (200*1024)
#define DELAY_TEST_MAX_CAP_BUFF_SIZE  (200*1024)
#endif

//#define DMA_AUDIO_SLOW_BEEP 1
//#define CAPTURE_VERBOSE  1
//#define PLAYBACK_VERBOSE 1

//#define DMA_AUDIO_BYPASS_SPK_HDLR
//#define DMA_AUDIO_BYPASS_MIC_HDLR

#ifdef DMA_AUDIO_SYNC_CLOCK
#if !defined(__AUDIO_RESAMPLE__) && \
    !defined(DMA_AUDIO_TDM_PLAYBACK) && \
    !defined(DMA_AUDIO_TDM_CAPTURE)

#error "AUDIO_RESAMPLE should be enabled for DMA_AUDIO_SYNC_CLOCK !!"
#endif
#endif

#ifdef DMA_AUDIO_LOW_LATENCY
#if defined(CAPTURE_VERBOSE) || defined(PLAYBACK_VERBOSE)
#error "No any trace should be enabled for DMA_AUDIO_LOW_LATENCY !!"
#endif
#endif

#ifndef ALIGN4
#define ALIGN4 __attribute__((aligned(4)))
#endif

static POSSIBLY_UNUSED enum AUD_STREAM_USE_DEVICE_T g_cap_device = DMA_AUD_CAPT_DEV;
static POSSIBLY_UNUSED bool                   g_cap_data_24bit = false;
static POSSIBLY_UNUSED bool                   g_play_data_24bit = false;
static POSSIBLY_UNUSED enum AUD_SAMPRATE_T    g_cap_samp_rate = DMA_AUD_SAMP_RATE;
static POSSIBLY_UNUSED enum AUD_BITS_T        g_cap_samp_bits = DMA_AUD_SAMP_BITS;
static POSSIBLY_UNUSED enum AUD_CHANNEL_NUM_T g_cap_chan_num  = DMA_AUD_CHAN_NUM_CAP;
static POSSIBLY_UNUSED enum AUD_CHANNEL_MAP_T g_cap_chan_map  = DMA_AUD_CHAN_MAP_CAP;
static POSSIBLY_UNUSED uint32_t               g_cap_samp_size = DMA_AUD_SAMP_SIZE;
static POSSIBLY_UNUSED uint8_t                g_cap_chan_vol  = 17;
static POSSIBLY_UNUSED uint8_t               *g_cap_buf_ptr   = NULL;
static POSSIBLY_UNUSED uint32_t               g_cap_buf_size  = 0;
static POSSIBLY_UNUSED bool                   g_cap_irq_mode = true;

static POSSIBLY_UNUSED enum AUD_STREAM_USE_DEVICE_T g_play_device = DMA_AUD_PLAY_DEV;
static POSSIBLY_UNUSED enum AUD_SAMPRATE_T    g_play_samp_rate = DMA_AUD_SAMP_RATE;
static POSSIBLY_UNUSED enum AUD_BITS_T        g_play_samp_bits = DMA_AUD_PLAY_SAMP_BITS;
static POSSIBLY_UNUSED enum AUD_CHANNEL_NUM_T g_play_chan_num  = DMA_AUD_PLAY_CHAN_NUM;
static POSSIBLY_UNUSED enum AUD_CHANNEL_MAP_T g_play_chan_map  = DMA_AUD_PLAY_CHAN_MAP;
static POSSIBLY_UNUSED uint32_t               g_play_samp_size = DMA_AUD_PLAY_SAMP_SIZE;
static POSSIBLY_UNUSED uint8_t                g_play_chan_vol  = 17;
static POSSIBLY_UNUSED uint8_t               *g_play_buf_ptr   = NULL;
static POSSIBLY_UNUSED uint32_t               g_play_buf_size  = 0;
static POSSIBLY_UNUSED bool                   g_play_irq_mode = true;

enum {
    I2S_SW_TRIG_FLAG_NONE = 0,
    I2S_SW_TRIG_FLAG_OPEN_CLOSE = (1 << 0),
    I2S_SW_TRIG_FLAG_FINISH = (1 << 1),
};

struct i2s_sw_trig_ctl_t {
    enum AUD_STREAM_ID_T id;
    enum AUD_STREAM_T stream;
    enum AUD_STREAM_USE_DEVICE_T device;
    int flag;
};

static struct i2s_sw_trig_ctl_t i2s_sw_trig_ctl;


bool i2s_trig_dac_need_clear = false;
static bool dma_aud_stream_inited = false;
static bool g_stream_on = false;

static DMA_AUD_MIC_DATA_HDLR_T mic_data_handler = NULL;
static DMA_AUD_SPK_DATA_HDLR_T spk_data_handler = NULL;

void cpu_whoami(void);

typedef void (*AUD_DATA_MEMCPY_CB_T)(uint8_t *dst, uint8_t *src, uint32_t len);

static AUD_DATA_MEMCPY_CB_T dma_aud_data_memcpy_cb = NULL;

#ifdef DSP_LOAD_TEST_CNT
#define MAT_M 8
#define MAT_N 8
#define MAT_K 16

static uint16_t MATRIX_A[MAT_M * MAT_K];
static uint16_t MATRIX_B[MAT_K * MAT_N];
static uint32_t MATRIX_Cn[MAT_M * MAT_N];
//static uint32_t Cb[MAT_M*MAT_N];

static void dsp_naive_mmult_aTb(const uint16_t *A, const uint16_t *B, uint32_t *C, int M, int N, int K)
{
    int i, j, p;
    uint32_t dot_p;

    for (i = 0; i < M; i++) {
        for (j = 0; j < N; j++) {
            // Calculate the dot product between A.column and B.column:
            dot_p = 0;
            for (p = 0; p < K; p++) {
                dot_p += A[i + p * M] * B[p * N + j]; // A[M][K] * B[K][N]
            }
            C[i * N + j] = dot_p;
        }
    }
}

void dsp_matrix_test(int times)
{
    memset(MATRIX_A, 0, sizeof(MATRIX_A));
    memset(MATRIX_B, 0, sizeof(MATRIX_B));
    memset(MATRIX_Cn, 0, sizeof(MATRIX_Cn));
    // 0 0...    4500 4501 4502 ...         0    0    0 ...
    // 1 0... x     0    0    0 ...    = 4500 4501 4502 ...
    // 2 0...                            9000 ...
    for (int i = 0; i < 16; i++) {
        MATRIX_A[i] = i;
        MATRIX_B[i] = i + 4500;
    }

    for (int k = 0; k < times; k++) {
        dsp_naive_mmult_aTb(MATRIX_A, MATRIX_B, MATRIX_Cn, MAT_M, MAT_N, MAT_K);
    }
}
#endif /* DSP_LOAD_TEST_CNT */

static void dma_audio_data_format_info_print(void)
{
    DAUD_TRACE(0, "PLAYBACK STREAM:");
    DAUD_TRACE(0, "device   :    %d", g_play_device);
    DAUD_TRACE(0, "samp_rate:    %d", g_play_samp_rate);
    DAUD_TRACE(0, "samp_bits:    %d", g_play_samp_bits);
    DAUD_TRACE(0, "samp_size:    %d", g_play_samp_size);
    DAUD_TRACE(0, "chan_num :    %d", g_play_chan_num);
    DAUD_TRACE(0, "chan_map :    %d", g_play_chan_map);
    DAUD_TRACE(0, "buf_ptr  :    %x", (uint32_t)g_play_buf_ptr);
    DAUD_TRACE(0, "buf_size :    %d", g_play_buf_size);
    DAUD_TRACE(0, "max_buf_size: %d", PLAY_BUFF_MAX_SIZE);
    if (dma_audio_use_i2s_tdm_device(g_play_device)) {
        DAUD_TRACE(0, "align    :    %d", DMA_AUDIO_TDM_ALIGN);
        DAUD_TRACE(0, "fs_edge  :    %d", DMA_AUDIO_TDM_OUT_FS_EDGE);
        DAUD_TRACE(0, "fs_cycles:    %d", DMA_AUDIO_TDM_FS_CYCLES);
        DAUD_TRACE(0, "g_play_data_24bit  :    %d", g_play_data_24bit);
    }
    DAUD_TRACE(0, "-");

    DAUD_TRACE(0, "CAPTURE STREAM:");
    DAUD_TRACE(0, "device   :    %d", g_cap_device);
    DAUD_TRACE(0, "samp_rate:    %d", g_cap_samp_rate);
    DAUD_TRACE(0, "samp_bits:    %d", g_cap_samp_bits);
    DAUD_TRACE(0, "samp_size:    %d", g_cap_samp_size);
    DAUD_TRACE(0, "chan_num :    %d", g_cap_chan_num);
    DAUD_TRACE(0, "chan_map :    %d", g_cap_chan_map);
    DAUD_TRACE(0, "buf_ptr  :    %x", (uint32_t)g_cap_buf_ptr);
    DAUD_TRACE(0, "buf_size :    %d", g_cap_buf_size);
    DAUD_TRACE(0, "max_buf_size: %d", CAP_BUFF_MAX_SIZE);
    if (dma_audio_use_i2s_tdm_device(g_cap_device)) {
        DAUD_TRACE(0, "align    :    %d", DMA_AUDIO_TDM_ALIGN);
        DAUD_TRACE(0, "fs_edge  :    %d", DMA_AUDIO_TDM_IN_FS_EDGE);
        DAUD_TRACE(0, "fs_cycles:    %d", DMA_AUDIO_TDM_FS_CYCLES);
        DAUD_TRACE(0, "g_cap_data_24bit  :    %d", g_cap_data_24bit);
    }

    DAUD_TRACE(0, "-");
}

static void aud_data_memcpy_samp_inc_check(void)
{
#ifdef AUD_DATA_MEMCPY_SAMP_INC
    uint32_t samp_inc = AUD_DATA_MEMCPY_SAMP_INC;
    uint32_t samp_cnt = g_cap_buf_size / g_cap_chan_num / g_cap_samp_size;

    DAUD_TRACE(0, "%s: samp_cnt=%d, samp_inc=%d", __func__, samp_cnt, samp_inc);
    ASSERT(samp_cnt >= samp_inc, "%s: samp_inc %d too large", __func__, samp_inc);
    if (samp_inc > 1) {
        ASSERT((samp_cnt % samp_inc) == 0, "%s: samp_inc %d cannot be divided by samp_cnt", __func__, samp_inc);
    }
#endif
}

static void dma_audio_stream_setup_memcpy_callback(void)
{
    enum AUD_BITS_T out_bits = g_play_samp_bits;
    enum AUD_CHANNEL_NUM_T out_chan_num = g_play_chan_num;
    enum AUD_BITS_T in_bits = g_cap_samp_bits;
    enum AUD_CHANNEL_NUM_T in_chan_num = g_cap_chan_num;

    aud_data_memcpy_samp_inc_check();

    DAUD_TRACE(0, "%s: start", __func__);
    if (out_bits == AUD_BITS_32) {
        if (out_chan_num == AUD_CHANNEL_NUM_2) {
            if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_2)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_stereo_from_i32_stereo;
                DAUD_TRACE(1, "memcpy_i32_stereo_from_i32_stereo");
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_1)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_stereo_from_i32_mono;
                DAUD_TRACE(1, "memcpy_i32_stereo_from_i32_mono");
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_3)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_stereo_from_i32_3ch;
                DAUD_TRACE(1, "memcpy_i32_stereo_from_i32_3ch");
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_4)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_stereo_from_i32_4ch;
                DAUD_TRACE(1, "memcpy_i32_stereo_from_i32_4ch");
            } else if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_1)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_h24_stereo_from_i32_l24_mono;
                DAUD_TRACE(1, "memcpy_i32_stereo_from_i24_mono");
            } else if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_2)) {
                if (dma_audio_use_i2s_tdm_device(g_play_device) && g_play_data_24bit) {
                    dma_aud_data_memcpy_cb = aud_data_memcpy_i32_h24_stereo_from_i32_l24_stereo;
                    DAUD_TRACE(1, "memcpy_i32_h24_stereo_from_i32_l24_stereo");
                } else {
                    ASSERT(false, "[%d]: bad in_chan_num=%d and in_bits=%d", __LINE__, in_chan_num, in_bits);
                }
            } else {
                ASSERT(false, "[%d]: bad in_chan_num=%d and in_bits=%d", __LINE__, in_chan_num, in_bits);
            }
        } else if (out_chan_num == AUD_CHANNEL_NUM_1) {
            if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_2)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_mono_from_i32_stereo;
                DAUD_TRACE(1, "memcpy_i32_mono_from_i32_stereo");
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_1)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_mono_from_i32_mono;
                DAUD_TRACE(1, "memcpy_i32_mono_from_i32_mono");
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_3)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_mono_from_i32_3ch;
                DAUD_TRACE(1, "memcpy_i32_mono_from_i32_3ch");
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_4)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_mono_from_i32_4ch;
                DAUD_TRACE(1, "memcpy_i32_mono_from_i32_4ch");
            } else {
                ASSERT(false, "[%d]: bad in_chan_num=%d and in_bits=%d", __LINE__, in_chan_num, in_bits);
            }
        } else if (out_chan_num == AUD_CHANNEL_NUM_8) {
            if (0) {
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_4)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_8ch_from_i32_4ch;
                DAUD_TRACE(1, "memcpy_i32_8ch_from_i32_4ch");
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_8)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_8ch_from_i32_8ch;
                DAUD_TRACE(1, "memcpy_i32_8ch_from_i32_8ch");
            }
        } else if (out_chan_num == AUD_CHANNEL_NUM_4) {
            if (0) {
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_4)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_4ch_from_i32_4ch;
                DAUD_TRACE(1, "memcpy_i32_4ch_from_i32_4ch");
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_8)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_4ch_from_i32_8ch;
                DAUD_TRACE(1, "memcpy_i32_4ch_from_i32_8ch");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_8)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_4ch_from_i16_8ch;
                DAUD_TRACE(1, "memcpy_i32_4ch_from_i16_8ch");
            }
        } else {
            ASSERT(false, "[%d]: bad out_chan_num=%d", __LINE__, out_chan_num);
        }
    } else if (out_bits == AUD_BITS_24) {
        if (out_chan_num == AUD_CHANNEL_NUM_2) {
            if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_2)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_stereo_from_i32_l24_stereo;
                DAUD_TRACE(1, "memcpy_i32_l24_stereo_from_i32_l24_stereo");
            } else if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_1)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_stereo_from_i32_l24_mono;
                DAUD_TRACE(1, "memcpy_i32_l24_stereo_from_i32_l24_mono");
            } else if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_3)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_stereo_from_i32_l24_3ch;
                DAUD_TRACE(1, "memcpy_i32_l24_stereo_from_i32_l24_3ch");
            } else if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_4)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_stereo_from_i32_l24_4ch;
                DAUD_TRACE(1, "memcpy_i32_l24_stereo_from_i32_l24_4ch");
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_8)) {
                if (dma_audio_use_i2s_tdm_device(g_cap_device) && g_cap_data_24bit) {
                    dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_stereo_from_i32_h24_8ch;
                    DAUD_TRACE(1, "memcpy_i32_l24_stereo_from_i32_h24_8ch");
                }
            } else if ((in_bits == AUD_BITS_32) && (in_chan_num == AUD_CHANNEL_NUM_2)) {
                if (dma_audio_use_i2s_tdm_device(g_cap_device) && g_cap_data_24bit) {
                    //i2s high 24bit data to codec low 24bit data
                    dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_stereo_from_i32_h24_2ch;
                    DAUD_TRACE(1, "memcpy_i32_l24_stereo_from_i32_h24_2ch");
                } else {
                    ASSERT(false, "[%d]: Bad in_chan_num=%d and in_bits=%d", __LINE__, in_chan_num, in_bits);
                }
            } else {
                ASSERT(false, "[%d]: bad in_chan_num=%d and in_bits=%d", __LINE__, in_chan_num, in_bits);
            }
        } else if (out_chan_num == AUD_CHANNEL_NUM_1) {
            if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_2)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_mono_from_i32_l24_stereo;
                DAUD_TRACE(1, "memcpy_i32_l24_mono_from_i32_l24_stereo");
            } else if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_1)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_mono_from_i32_l24_mono;
                DAUD_TRACE(1, "memcpy_i32_l24_mono_from_i32_l24_mono");
            } else if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_3)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_mono_from_i32_l24_3ch;
                DAUD_TRACE(1, "memcpy_i32_l24_mono_from_i32_l24_3ch");
            } else if ((in_bits == AUD_BITS_24) && (in_chan_num == AUD_CHANNEL_NUM_4)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i32_l24_mono_from_i32_l24_4ch;
                DAUD_TRACE(1, "memcpy_i32_l24_mono_from_i32_l24_4ch");
            } else {
                ASSERT(false, "[%d]: bad in_chan_num=%d and in_bits=%d", __LINE__, in_chan_num, in_bits);
            }
        } else {
            ASSERT(false, "[%d]: bad out_chan_num=%d", __LINE__, out_chan_num);
        }
    } else if (out_bits == AUD_BITS_16) {
        if (out_chan_num == AUD_CHANNEL_NUM_2) {
            if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_2)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_stereo_from_i16_stereo;
                DAUD_TRACE(1, "memcpy_i16_stereo_from_i16_stereo");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_1)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_stereo_from_i16_mono;
                DAUD_TRACE(1, "memcpy_i16_stereo_from_i16_mono");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_3)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_stereo_from_i16_3ch;
                DAUD_TRACE(1, "memcpy_i16_stereo_from_i16_3ch");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_4)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_stereo_from_i16_4ch;
                DAUD_TRACE(1, "memcpy_i16_stereo_from_i16_4ch");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_8)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_stereo_from_i16_8ch;
                DAUD_TRACE(1, "memcpy_i16_stereo_from_i16_8ch");
            } else {
                ASSERT(false, "[%d]: bad in_chan_num=%d and in_bits=%d", __LINE__, in_chan_num, in_bits);
            }
        } else if (out_chan_num == AUD_CHANNEL_NUM_1) {
            if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_2)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_mono_from_i16_stereo;
                DAUD_TRACE(1, "memcpy_i16_mono_from_i16_stereo");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_1)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_mono_from_i16_mono;
                DAUD_TRACE(1, "memcpy_i16_mono_from_i16_mono");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_3)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_mono_from_i16_3ch;
                DAUD_TRACE(1, "memcpy_i16_mono_from_i16_3ch");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_4)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_mono_from_i16_4ch;
                DAUD_TRACE(1, "memcpy_i16_mono_from_i16_4ch");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_8)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_mono_from_i16_8ch;
                DAUD_TRACE(1, "memcpy_i16_mono_from_i16_8ch");
            } else {
                ASSERT(false, "[%d]: bad in_chan_num=%d and in_bits=%d", __LINE__, in_chan_num, in_bits);
            }
        } else if (out_chan_num == AUD_CHANNEL_NUM_8) {
            if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_2)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_8ch_from_i16_2ch;
                DAUD_TRACE(1, "memcpy_i16_8ch_from_i16_2ch");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_4)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_8ch_from_i16_4ch;
                DAUD_TRACE(1, "memcpy_i16_8ch_from_i16_4ch");
            } else if ((in_bits == AUD_BITS_16) && (in_chan_num == AUD_CHANNEL_NUM_8)) {
                dma_aud_data_memcpy_cb = aud_data_memcpy_i16_8ch_from_i16_8ch;
                DAUD_TRACE(1, "memcpy_i16_8ch_from_i16_8ch");
            }
        } else {
            ASSERT(false, "[%d]: bad out_chan_num=%d", __LINE__, out_chan_num);
        }
    }
    ASSERT(dma_aud_data_memcpy_cb != NULL, "%s: null callback", __func__);
    DAUD_TRACE(0, "done");
}

static uint32_t daud_play_data_handler(uint8_t *buf, uint32_t len);
static uint32_t daud_cap_data_handler(uint8_t *buf, uint32_t len);

void dma_audio_stream_get_config(enum AUD_STREAM_T stream, struct DAUD_STREAM_CONFIG_T *cfg)
{
    if (stream == AUD_STREAM_PLAYBACK) {
        if (dma_audio_use_i2s_tdm_device(g_play_device)) {
            cfg->sync_start = false;
            cfg->slot_cycles = g_play_samp_bits;
            cfg->align       = DMA_AUDIO_TDM_ALIGN;
            cfg->fs_edge     = DMA_AUDIO_TDM_OUT_FS_EDGE;
            cfg->fs_cycles   = DMA_AUDIO_TDM_FS_CYCLES;
            TRACE(1, "[%s]: I2S SEND: bits = %d", __func__, g_play_samp_bits);
        }
        cfg->irq_mode    = g_play_irq_mode;
        cfg->sample_rate = g_play_samp_rate;
        cfg->bits        = g_play_samp_bits;
        cfg->channel_num = g_play_chan_num;
        cfg->channel_map = g_play_chan_map;
        cfg->device      = g_play_device;
        cfg->vol         = g_play_chan_vol;
        cfg->handler     = daud_play_data_handler;
        cfg->io_path     = AUD_OUTPUT_PATH_SPEAKER;
        cfg->data_ptr    = ADDR_CPU_TO_DEV(g_play_buf_ptr);
        cfg->data_size   = g_play_buf_size;
    } else {
        // I2S RECV: 32bit, 24bit, 16bit
        if (dma_audio_use_i2s_tdm_device(g_cap_device)) {
            cfg->sync_start = false;
            cfg->slot_cycles = g_cap_samp_bits;
            cfg->align       = DMA_AUDIO_TDM_ALIGN;
            cfg->fs_edge     = DMA_AUDIO_TDM_IN_FS_EDGE;
            cfg->fs_cycles   = DMA_AUDIO_TDM_FS_CYCLES;
            TRACE(1, "[%s]: I2S RECV: bits = %d", __func__, g_cap_samp_bits);
        }
        cfg->irq_mode    = g_cap_irq_mode;;
        cfg->sample_rate = g_cap_samp_rate;
        cfg->bits        = g_cap_samp_bits;
        cfg->channel_num = g_cap_chan_num;
        cfg->channel_map = g_cap_chan_map;
        cfg->device      = g_cap_device;
        cfg->vol         = g_cap_chan_vol;
        cfg->handler     = daud_cap_data_handler;
        cfg->io_path     = AUD_INPUT_PATH_MAINMIC;
        cfg->data_ptr    = ADDR_CPU_TO_DEV(g_cap_buf_ptr);
        cfg->data_size   = g_cap_buf_size;
    }
}

void dma_audio_stream_set_config(enum AUD_STREAM_T stream, struct DAUD_STREAM_CONFIG_T *cfg)
{
    if (stream == AUD_STREAM_PLAYBACK) {
        g_play_device = cfg->device;
        if (dma_audio_use_tdm_mst_device(g_play_device)
                || dma_audio_use_i2s_mst_device(g_play_device)) {
            if (cfg->bits == AUD_BITS_24) {
                g_play_data_24bit = true;
                g_play_samp_bits = AUD_BITS_32;
                g_play_samp_size = 4;
            } else {
                g_play_data_24bit = false;
                g_play_samp_bits  = cfg->bits;
                g_play_samp_size  = (cfg->bits == AUD_BITS_16) ? 2 : 4;
            }
        } else {
            g_play_samp_bits = cfg->bits;
            g_play_samp_size = (cfg->bits == AUD_BITS_16) ? 2 : 4;
        }
        g_play_irq_mode  = cfg->irq_mode;
        g_play_samp_rate = cfg->sample_rate;
        g_play_chan_num  = cfg->channel_num;
        g_play_chan_map  = cfg->channel_map;
        g_play_chan_vol  = cfg->vol;
        if ((cfg->data_size != g_play_buf_size) || (cfg->data_ptr == NULL)) {
            if (g_play_buf_ptr) {
                daud_heap_free(g_play_buf_ptr);
                g_play_buf_ptr = NULL;
            }
            ASSERT(cfg->data_size != 0, "[%s]: zero cfg->data_size", __func__);
#ifdef DMA_AUDIO_DELAY_TEST
            cfg->data_ptr = daud_heap_malloc(DELAY_TEST_MAX_PLAY_BUFF_SIZE);
#else
            cfg->data_ptr = daud_heap_malloc(cfg->data_size);
#endif
            ASSERT(cfg->data_ptr != NULL, "[%s] malloc playback buffer failed", __func__);
            TRACE(0, "[%s]: playback buff: data_ptr=%x, data_size=%d",
                  __func__, (int)(cfg->data_ptr), cfg->data_size);
        }
        g_play_buf_ptr   = cfg->data_ptr;
        g_play_buf_size  = cfg->data_size;
    } else if (stream == AUD_STREAM_CAPTURE) {
        g_cap_device = cfg->device;
        if (dma_audio_use_tdm_slv_device(g_cap_device)
                || dma_audio_use_i2s_slv_device(g_cap_device)) {
            if (cfg->bits == AUD_BITS_24) {
                g_cap_data_24bit = true;
                g_cap_samp_bits  = AUD_BITS_32;
                g_cap_samp_size  = 4;
            } else {
                g_cap_data_24bit = false;
                g_cap_samp_bits  = cfg->bits;
                g_cap_samp_size  = (cfg->bits == AUD_BITS_16) ? 2 : 4;
            }
        } else {
            g_cap_samp_bits = cfg->bits;
            g_cap_samp_size = (cfg->bits == AUD_BITS_16) ? 2 : 4;
        }
        g_cap_irq_mode  = cfg->irq_mode;
        g_cap_samp_rate = cfg->sample_rate;
        g_cap_chan_num  = cfg->channel_num;
        g_cap_chan_map  = cfg->channel_map;
        g_cap_chan_vol  = cfg->vol;
        if ((cfg->data_size != g_cap_buf_size) || (cfg->data_ptr == NULL)) {
            if (g_cap_buf_ptr) {
                daud_heap_free(g_cap_buf_ptr);
                g_cap_buf_ptr = NULL;
            }
            ASSERT(cfg->data_size != 0, "[%s]: zero cfg->data_size", __func__);
#ifdef DMA_AUDIO_DELAY_TEST
            cfg->data_ptr = daud_heap_malloc(DELAY_TEST_MAX_CAP_BUFF_SIZE);
#else
            cfg->data_ptr = daud_heap_malloc(cfg->data_size);
#endif
            ASSERT(cfg->data_ptr != NULL, "[%s] malloc capture buffer failed", __func__);
            TRACE(0, "[%s]: capture buff: data_ptr=%x, data_size=%d",
                  __func__, (int)(cfg->data_ptr), cfg->data_size);
        }
        g_cap_buf_ptr   = cfg->data_ptr;
        g_cap_buf_size  = cfg->data_size;
    }
    dma_audio_stream_setup_memcpy_callback();
    //TODO: if DMA_AUDIO_APP_DYN_ON = 0, check if dma audio app need to restart ?
}

#if defined(DMA_AUDIO_TDM_CAPTURE) && !defined(DMA_AUDIO_TDM_PLAYBACK)
void hal_codec_trigger_by_ws_enable(void);
void hal_codec_trigger_by_ws_disable(void);

bool dma_audio_clear_i2s_trig_dac(void)
{
    hal_codec_trigger_by_ws_disable();
    return true;
}
#endif

void dma_audio_set_i2s_trig_dac_clear_flag(bool need_clear)
{
    TRACE(1, "[%s]: need_clear=%d", __func__, need_clear);
    i2s_trig_dac_need_clear = need_clear;
}

void dma_audio_i2s_sw_trig_init(void)
{
    struct i2s_sw_trig_ctl_t *ctl = &i2s_sw_trig_ctl;

    ctl->id = AUD_STREAM_ID_NUM;
    ctl->stream = AUD_STREAM_NUM;
    ctl->device = AUD_STREAM_USE_DEVICE_NULL;
    ctl->flag = I2S_SW_TRIG_FLAG_NONE;
    TRACE(1, "[%s]: done", __func__);
}

void dma_audio_i2s_sw_trig_open(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
                                enum AUD_STREAM_USE_DEVICE_T device)
{
    struct i2s_sw_trig_ctl_t *ctl = &i2s_sw_trig_ctl;

    ctl->id = id;
    ctl->stream = stream;
    ctl->device = device;
    ctl->flag |= I2S_SW_TRIG_FLAG_OPEN_CLOSE;
    TRACE(1, "[%s]: id=%d, stream=%d, device=%d", __func__, id, stream, device);
}

void dma_audio_i2s_sw_trig_close(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
                                 enum AUD_STREAM_USE_DEVICE_T device)
{
    struct i2s_sw_trig_ctl_t *ctl = &i2s_sw_trig_ctl;

    ctl->id = AUD_STREAM_ID_NUM;
    ctl->stream = AUD_STREAM_NUM;
    ctl->device = AUD_STREAM_USE_DEVICE_NULL;
    ctl->flag &= ~(I2S_SW_TRIG_FLAG_OPEN_CLOSE | I2S_SW_TRIG_FLAG_FINISH);
    TRACE(1, "[%s]: id=%d, stream=%d, device=%d", __func__, id, stream, device);
}

int dma_audio_i2s_sw_trig_get_flag(int flag_mask)
{
    return i2s_sw_trig_ctl.flag & flag_mask;
}

void dma_audio_i2s_sw_trig_set_flag(int flag_mask)
{
    i2s_sw_trig_ctl.flag |= flag_mask;
}

void dma_audio_i2s_sw_trig_enable(void)
{
#ifdef DMA_RPC_SVR_CORE_M55
    struct i2s_sw_trig_ctl_t *ctl = &i2s_sw_trig_ctl;
    enum AUD_STREAM_USE_DEVICE_T device = ctl->device;
    enum HAL_I2S_ID_T i2s_id;

    if (ctl->id == DAUD_STREAM_ID && ctl->stream == AUD_STREAM_PLAYBACK) {
        if ((device == AUD_STREAM_USE_TDM0_MASTER)
                || (device == AUD_STREAM_USE_I2S0_MASTER)
                || (device == AUD_STREAM_USE_TDM0_SLAVE)
                || (device == AUD_STREAM_USE_I2S0_SLAVE)) {
            i2s_id = HAL_I2S_ID_0;
        } else if ((device == AUD_STREAM_USE_TDM1_MASTER)
                   || (device == AUD_STREAM_USE_I2S1_MASTER)
                   || (device == AUD_STREAM_USE_TDM1_SLAVE)
                   || (device == AUD_STREAM_USE_I2S1_SLAVE)) {
            i2s_id = HAL_I2S_ID_1;
        } else {
            ASSERT(false, "[%s]: Bad device=%d", __func__, device);
        }
        hal_i2s_enable(i2s_id);
    }
#endif
}

void dma_audio_stream_irq_notify(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    if ((id == DAUD_STREAM_ID) && (stream == AUD_STREAM_CAPTURE)) {
        if (dma_audio_i2s_sw_trig_get_flag(I2S_SW_TRIG_FLAG_OPEN_CLOSE)) {
            if (!dma_audio_i2s_sw_trig_get_flag(I2S_SW_TRIG_FLAG_FINISH)) {
                dma_audio_i2s_sw_trig_enable();
                dma_audio_i2s_sw_trig_set_flag(I2S_SW_TRIG_FLAG_FINISH);
            }
        }
    }
}

static uint32_t daud_play_hdlr_cnt = 0;
static uint32_t daud_cap_hdlr_cnt = 0;

static uint32_t daud_play_data_handler(uint8_t *buf, uint32_t len)
{
    POSSIBLY_UNUSED uint32_t cur_time = hal_fast_sys_timer_get();
#if defined(PLAYBACK_VERBOSE) && (PLAYBACK_VERBOSE > 0)
    DAUD_TRACE(5, "[%8u] PLAY: buf=%x, len=%4u", FAST_TICKS_TO_US(cur_time), (int)buf, len);
#endif

    daud_play_hdlr_cnt++;

#if defined(DMA_AUDIO_TDM_CAPTURE) && !defined(DMA_AUDIO_TDM_PLAYBACK)
    if (i2s_trig_dac_need_clear) {
        bool success = false;
        success = dma_audio_clear_i2s_trig_dac();
        if (success) {
            i2s_trig_dac_need_clear = false;
        }
    }
#endif

#if defined(DSP_LOAD_TEST_CNT) && (DSP_LOAD_TEST_CNT > 0)
    dsp_matrix_test(DSP_LOAD_TEST_CNT);
#endif

#ifdef DMA_AUDIO_SYNC_CLOCK
    dma_audio_stream_sync_callback(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif

#ifndef DMA_AUDIO_BYPASS_SPK_HDLR
    if (spk_data_handler) {
        spk_data_handler(buf, len);
    }
#endif

#ifdef DMA_AUDIO_DUMP
    audio_dump_add_channel_data_from_multi_channels(2, buf, PLAY_MIPS_SAMP, 2, 0); //dump playback ch0
    audio_dump_add_channel_data_from_multi_channels(3, buf, PLAY_MIPS_SAMP, 2, 1); //dump playback ch1
    audio_dump_run();
#endif

#ifdef DMA_BUF_UNCACHE
    hal_dma_sync_for_device(buf, len);
#endif

    return 0;
}

static uint32_t daud_cap_data_handler(uint8_t *buf, uint32_t len)
{
#ifdef DMA_BUF_UNCACHE
    hal_dma_sync_for_cpu(buf, len);
#endif

    uint8_t *dst;
    POSSIBLY_UNUSED uint32_t cur_time = hal_fast_sys_timer_get();

    if ((uint32_t)buf == (uint32_t)ADDR_CPU_TO_DEV(g_cap_buf_ptr)) {
        dst = g_play_buf_ptr;
    } else {
        dst = g_play_buf_ptr + g_play_buf_size / 2;
    }

#ifdef DMA_AUDIO_DYN_FREQ
    dma_audio_request_freq(DAUD_FREQ_USER_ALGO);
#endif

    daud_cap_hdlr_cnt++;
#if defined(DMA_AUDIO_SLOW_BEEP) && (DMA_AUDIO_SLOW_BEEP > 0)
    if ((daud_cap_hdlr_cnt % 2000) == 0) {
        TRACE(1, "[%s]:time=%8u, cap_cnt=%u, play_cnt=%u", __func__,
              FAST_TICKS_TO_US(cur_time), daud_cap_hdlr_cnt, daud_play_hdlr_cnt);
#if (DMA_AUDIO_SLOW_BEEP > 1)
        TRACE(1, "[%x]: %x %x %x %x %x %x %x %x", (uint32_t)buf,
              buf[0], buf[1], buf[2], buf[3], buf[4], buf[5], buf[6], buf[7]);

#endif
    }
#endif

#if defined(CAPTURE_VERBOSE) && (CAPTURE_VERBOSE > 0)
    DAUD_TRACE(4, "[%8u] CAP: buf=%x, len=%4u, g_play_buf_ptr=%x, g_cap_buf_ptr=%x",
               FAST_TICKS_TO_US(cur_time), (int)buf, len, (int)g_play_buf_ptr, (int)g_cap_buf_ptr);
#endif

#ifdef DMA_AUDIO_SYNC_CLOCK
    dma_audio_stream_sync_callback(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
#endif

#ifdef DMA_AUDIO_DUMP
    audio_dump_clear_up();
    audio_dump_add_channel_data_from_multi_channels(0, buf, CAP_MIPS_SAMP, 2, 0); //dump capture ch0
    audio_dump_add_channel_data_from_multi_channels(1, buf, CAP_MIPS_SAMP, 2, 1); //dump capture ch1
#endif

#ifndef DMA_AUDIO_BYPASS_MIC_HDLR
    if (mic_data_handler) {
        mic_data_handler(buf, len);
    }
#endif

#ifdef DMA_AUDIO_ALGO
    dma_audio_algo_process(dst, g_play_buf_size / 2, buf, len);
#endif

#ifndef DMA_AUDIO_NO_MEMCPY
    if (dma_aud_data_memcpy_cb) {
        dma_aud_data_memcpy_cb(dst, buf, len);
    }
#endif

#ifdef DMA_BUF_UNCACHE
    hal_dma_sync_for_cpu(buf, len);
    hal_dma_sync_for_device(dst, g_play_buf_size/2);
#endif

#if defined(DMA_AUDIO_FADE) && defined(DMA_AUDIO_ALGO)
    dma_audio_fade_process(g_play_chan_num, dst, g_play_buf_size / 2);
#endif

#ifdef DMA_AUDIO_DYN_FREQ
    dma_audio_release_freq(DAUD_FREQ_USER_ALGO);
#endif

    return 0;
}

void dma_audio_stream_init(void)
{
    uint32_t samp_num;

    TRACE(0, "[%s]", __func__);

    if (!dma_aud_stream_inited) {
        samp_num = PLAY_BUFF_SAMP_NUM;
        g_play_buf_size = samp_num * g_play_chan_num * g_play_samp_size;
        g_play_buf_ptr  = daud_heap_malloc(g_play_buf_size);
        TRACE(0, "playback: buf_ptr=%x, buf_size=%d", (int)g_play_buf_ptr, g_play_buf_size);

        samp_num = CAP_BUFF_SAMP_NUM;
        g_cap_buf_size = samp_num * g_cap_chan_num * g_cap_samp_size;
        g_cap_buf_ptr  = daud_heap_malloc(g_cap_buf_size);
        TRACE(0, "capture: buf_ptr=%x, buf_size=%d", (int)g_cap_buf_ptr, g_cap_buf_size);
#ifdef DMA_AUDIO_ALGO
        dma_audio_algo_setup_notify_callback();
#endif
        if (dma_audio_use_i2s_tdm_device(g_cap_device)) {
            if (g_cap_samp_bits == AUD_BITS_24) {
                g_cap_data_24bit = true;
                g_cap_samp_bits = AUD_BITS_32;
            } else {
                g_cap_data_24bit = false;
            }
        }
        if (dma_audio_use_i2s_tdm_device(g_play_device)) {
            if (g_play_samp_bits == AUD_BITS_24) {
                g_play_data_24bit = true;
                g_play_samp_bits = AUD_BITS_32;
            } else {
                g_play_data_24bit = false;
            }
        }
        dma_audio_i2s_sw_trig_init();
        dma_aud_stream_inited = true;
    }
}

void dma_audio_stream_deinit(void)
{
    TRACE(0, "[%s]", __func__);

    if (dma_aud_stream_inited) {
        if (g_play_buf_ptr) {
            daud_heap_free(g_play_buf_ptr);
            g_play_buf_ptr = NULL;
            g_play_buf_size = 0;
        }
        if (g_cap_buf_ptr) {
            daud_heap_free(g_cap_buf_ptr);
            g_cap_buf_ptr = NULL;
            g_cap_buf_size = 0;
        }
        dma_aud_stream_inited = false;
    }
}

void dma_audio_stream_on(bool start)
{
    int ret = 0;

    DAUD_TRACE(2, "[%s] start: %d", __func__, start);

    if (g_stream_on == start) {
        TRACE(2, "[%s] WARNING: Invalid operation: %d", __func__, start);
        return;
    }

    if (start) {
        dma_audio_request_freq(DAUD_FREQ_USER_STREAM);

#ifdef DMA_AUDIO_DUMP
        dma_audio_request_freq(DAUD_FREQ_USER_AUDIO_TOOL);
        audio_dump_init(CAP_MIPS_SAMP, sizeof(short), DMA_AUDIO_DUMP_CHANNEL_NUM);
#endif

        struct DAUD_STREAM_CONFIG_T stream_cfg;
#ifdef DMA_AUDIO_ALGO
        struct DAUD_STREAM_CONFIG_T stream_cfg_algo[AUD_STREAM_NUM];
#endif
#if defined(DMA_AUDIO_LOW_LATENCY)
        ASSERT(PLAY_BUFF_SAMP_NUM >= 8, "%s: inavlid PLAY_BUFF_SAMP_NUM %d", __func__, PLAY_BUFF_SAMP_NUM);
        ASSERT(CAP_BUFF_SAMP_NUM >= 8, "%s: inavlid CAP_BUFF_SAMP_NUM %d", __func__, CAP_BUFF_SAMP_NUM);
        ASSERT(DMA_AUD_SAMP_RATE <= AUD_SAMPRATE_384000, "%s, invalid DMA_AUD_SAMP_RATE %d", __func__, DMA_AUD_SAMP_RATE);
#endif

        ASSERT(g_play_buf_size > 0, "%s: Bad g_play_buf_size=%d", __func__, g_play_buf_size);
        ASSERT(g_cap_buf_size > 0, "%s: Bad g_cap_buf_size=%d", __func__, g_cap_buf_size);
        ASSERT(g_play_buf_ptr != NULL, "%s: null g_play_buf_ptr", __func__);
        ASSERT(g_cap_buf_ptr != NULL, "%s: cap g_play_buf_ptr", __func__);

        // config playback stream
        memset(&stream_cfg, 0, sizeof(stream_cfg));

        dma_audio_stream_get_config(AUD_STREAM_PLAYBACK, &stream_cfg);
#ifdef DMA_AUDIO_ALGO
        stream_cfg_algo[AUD_STREAM_PLAYBACK] = stream_cfg;
#endif

        ret = daud_stream_open(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "[%s] daud_stream_open playback failed: %d", __func__, ret);

#ifdef DMA_AUDIO_SYNC_CLOCK
        struct AUD_STREAM_SYNC_CONFIG_T sync_cfg;

        sync_cfg.sample_rate = stream_cfg.sample_rate;
        sync_cfg.bits = stream_cfg.bits;
        sync_cfg.channel_num = stream_cfg.channel_num;
        sync_cfg.data_ptr = stream_cfg.data_ptr;
        sync_cfg.data_size = stream_cfg.data_size;
        sync_cfg.pair_id = DAUD_STREAM_ID;
        sync_cfg.pair_stream = AUD_STREAM_CAPTURE;
        dma_audio_stream_sync_open(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK, &sync_cfg);
        dma_audio_stream_sync_start(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);
#endif

        // config capture stream
        memset(&stream_cfg, 0, sizeof(stream_cfg));

        dma_audio_stream_get_config(AUD_STREAM_CAPTURE, &stream_cfg);
#ifdef DMA_AUDIO_ALGO
        stream_cfg_algo[AUD_STREAM_CAPTURE] = stream_cfg;
#endif

        ret = daud_stream_open(DAUD_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "[%s] daud_stream_open capture failed: %d", __func__, ret);

#ifdef DMA_AUDIO_SYNC_CLOCK
        sync_cfg.sample_rate = stream_cfg.sample_rate;
        sync_cfg.bits = stream_cfg.bits;
        sync_cfg.channel_num = stream_cfg.channel_num;
        sync_cfg.data_ptr = stream_cfg.data_ptr;
        sync_cfg.data_size = stream_cfg.data_size;
        sync_cfg.pair_id = DAUD_STREAM_ID;
        sync_cfg.pair_stream = AUD_STREAM_PLAYBACK;
        dma_audio_stream_sync_open(DAUD_STREAM_ID, AUD_STREAM_CAPTURE, &sync_cfg);
        if (dma_audio_use_i2s_tdm_device(g_cap_device)
                && dma_audio_use_i2s_tdm_device(g_play_device)) {
            dma_audio_stream_sync_sw_trig_mode(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK, true);
        }
        dma_audio_stream_sync_start(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
#endif

        dma_audio_data_format_info_print();
        dma_audio_stream_setup_memcpy_callback();

#ifdef DMA_AUDIO_FADE
        dma_audio_fade_init(&stream_cfg);
#endif

#ifdef DMA_AUDIO_ALGO
        dma_audio_algo_init(&stream_cfg_algo[AUD_STREAM_CAPTURE], &stream_cfg_algo[AUD_STREAM_PLAYBACK]);
#endif

        ret = daud_stream_start(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "[%s] daud_stream_start playback failed: %d", __func__, ret);

        ret = daud_stream_start(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
        ASSERT(ret == 0, "[%s] daud_stream_start capture failed: %d", __func__, ret);

#ifdef DMA_AUDIO_DYN_FREQ
        dma_audio_release_freq(DAUD_FREQ_USER_STREAM);
#endif

    } else {

#ifdef DMA_AUDIO_DYN_FREQ
        dma_audio_request_freq(DAUD_FREQ_USER_STREAM);
#endif

        daud_stream_stop(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
        daud_stream_stop(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);

        daud_stream_close(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
        daud_stream_close(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);

#ifdef DMA_AUDIO_ALGO
        dma_audio_algo_deinit();
#endif

#ifdef DMA_AUDIO_FADE
        dma_audio_fade_deinit();
#endif

#ifdef DMA_AUDIO_SYNC_CLOCK
        dma_audio_stream_sync_stop(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
        dma_audio_stream_sync_stop(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);
        dma_audio_stream_sync_close(DAUD_STREAM_ID, AUD_STREAM_CAPTURE);
        dma_audio_stream_sync_close(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK);
        if (dma_audio_use_i2s_tdm_device(g_cap_device)
            && dma_audio_use_i2s_tdm_device(g_play_device)) {
            dma_audio_stream_sync_sw_trig_mode(DAUD_STREAM_ID, AUD_STREAM_PLAYBACK, false);
        }
#endif

        dma_audio_release_freq(DAUD_FREQ_USER_STREAM);
    }

    g_stream_on = start;
}

void dma_audio_stream_setup_mic_data_handler(DMA_AUD_MIC_DATA_HDLR_T handler)
{
    mic_data_handler = handler;
}

void dma_audio_stream_setup_spk_data_handler(DMA_AUD_SPK_DATA_HDLR_T handler)
{
    spk_data_handler = handler;
}
