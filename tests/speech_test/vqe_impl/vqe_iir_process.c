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
#include "speech_cfg.h"
#include "vqe_utils.h"
#include "vqe_impl.h"
#include "hal_trace.h"
#include "audio_dump.h"

#include "iir_process.h"

#define SAMPLE_BITS         (16)
#define FRAME_LEN           (256)
#define CHANNEL_NUM         (1)

static int g_sample_rate = 0;
static int g_frame_len = 0;
static int g_channel_num = 0;
static VQE_PCM_T POSSIBLY_UNUSED loop_pcm_buf[CHANNEL_NUM][FRAME_LEN * sizeof(VQE_PCM_T)];

#if SAMPLE_BITS == 24
static int pcm_buf_int[FRAME_LEN];
#endif

#define LOOP_CNT_THD    (200)
static unsigned int g_loop_cnt = 0;

const IIR_CFG_T vqe_iir_eq_cfg_1 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 5,
    .param = {
        {IIR_TYPE_LOW_PASS, .0,   1000,   0.707},
        {IIR_TYPE_PEAK, .0,   600,  2},
        {IIR_TYPE_PEAK, .0,   2000.0, 2},
        {IIR_TYPE_PEAK, .0,  6000.0, 2},
        {IIR_TYPE_PEAK, .0,  7000.0, 2}            
    }
};

const IIR_CFG_T vqe_iir_eq_cfg_2 = {
    .gain0 = 0,
    .gain1 = 0,
    .num = 5,
    .param = {
        {IIR_TYPE_HIGH_PASS, .0,   1000,   0.707},
        {IIR_TYPE_PEAK, .0,   600,  2},
        {IIR_TYPE_PEAK, .0,   2000.0, 2},
        {IIR_TYPE_PEAK, .0,  6000.0, 2},
        {IIR_TYPE_PEAK, .0,  7000.0, 2}            
    }
};

static int vqe_init(int sample_rate, int frame_len, int channel_num, void *other)
{
    ASSERT(channel_num == CHANNEL_NUM, "[%s] Don't support channel_num(%d)!!!", __func__, channel_num);

    TRACE(2,"[%s] TEST: %s", __func__, __FILE__);
    // Check parameters

    // Save parameters
    g_sample_rate = sample_rate;
    g_frame_len = frame_len;
    g_channel_num = channel_num;

    audio_dump_init(frame_len, sizeof(VQE_PCM_T), channel_num + 1);

    // Reset parameters
    vqe_memset(loop_pcm_buf, 0, sizeof(loop_pcm_buf));

    iir_open(sample_rate, SAMPLE_BITS, channel_num);
    iir_set_cfg(&vqe_iir_eq_cfg_1);

    return 0;
}

static int vqe_deinit(void)
{
    TRACE(2,"[%s] TEST: %s", __func__, __FILE__);

    iir_close();

    return 0;
}

static int vqe_tx_process(VQE_PCM_T *pcm_buf[], int frame_len)
{
    int ch_index = 0;
    audio_dump_clear_up();

    for (int i = 0; i < g_channel_num; i++) {
        vqe_memcpy(loop_pcm_buf[i], pcm_buf[i], frame_len * sizeof(VQE_PCM_T));
        audio_dump_add_channel_data(ch_index++, pcm_buf[i], frame_len);
    }

    audio_dump_add_channel_data(ch_index++, pcm_buf[0], frame_len);

    audio_dump_run();


    return 0;
}

static int vqe_rx_process(VQE_PCM_T *pcm_buf[], int frame_len)
{
    for (int i = 0; i < g_channel_num; i++) {
        vqe_memcpy(pcm_buf[i], loop_pcm_buf[i], frame_len * sizeof(VQE_PCM_T));
    }

#if SAMPLE_BITS == 24
    for (int i = 0; i < frame_len; i++) {
        pcm_buf_int[i] = pcm_buf[0][i];
    }

    iir_run((uint8_t *)pcm_buf_int, frame_len);

    for (int i = 0; i < frame_len; i++) {
        pcm_buf[0][i] = pcm_buf_int[i];
    }    
#else
    iir_run((uint8_t *)pcm_buf[0], frame_len);
#endif

    g_loop_cnt++;

    if (g_loop_cnt == 1) {
        TRACE(0, "Switch IIR EQ --> 1");
        iir_set_cfg(&vqe_iir_eq_cfg_1);
    } else if (g_loop_cnt == 1 * LOOP_CNT_THD) {
        TRACE(0, "Switch IIR EQ --> 2");
        iir_set_cfg(&vqe_iir_eq_cfg_2);
    } else if (g_loop_cnt >= 2 * LOOP_CNT_THD) {
        g_loop_cnt = 0;
    } else {
        ;
    }

    return 0;
}

vqe_impl_t vqe_iir_process = {
    .init = vqe_init,
    .deinit = vqe_deinit,
    .tx_process = vqe_tx_process,
    .rx_process = vqe_rx_process,
};