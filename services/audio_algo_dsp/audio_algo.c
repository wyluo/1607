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
#include "hal_codec.h"
#include "audio_algo.h"

#ifdef AUDIO_ALGO_DSP_DEBUG
#include "audio_dump.h"
#define AUDIO_ALGO_DSP_DUMP
#endif

static audio_algo_dsp_cfg_t g_audio_dsp_cfg = {0};

int32_t audio_algo_open(audio_algo_dsp_cfg_t *cfg)
{
    g_audio_dsp_cfg = *cfg;

    TRACE(5, "[%s] sample_rate=%d, frame_len=%d, num_channels=%d, bit_depth=%d", __func__, \
                                    g_audio_dsp_cfg.sample_rate, \
                                    g_audio_dsp_cfg.frame_len, \
                                    g_audio_dsp_cfg.num_channels, \
                                    g_audio_dsp_cfg.bits_depth);

    // Add your algo open

#ifdef AUDIO_ALGO_DSP_DUMP
    ASSERT(g_audio_dsp_cfg.num_channels == 2, "[%s] ch(%d) != 2", __func__, g_audio_dsp_cfg.num_channels);
    audio_dump_init(g_audio_dsp_cfg.frame_len, sizeof(int16_t), 2);
#endif

    return 0;
}

int32_t audio_algo_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    // Add your algo close

    return 0;
}

int32_t audio_algo_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    // Add your algo set cfg or create a new set cfg API

    return 0;
}

int32_t audio_algo_process(uint8_t *data, uint32_t len)
{
#ifdef AUDIO_ALGO_DSP_DUMP
    uint32_t dump_ch = 0;
    audio_dump_clear_up();
#endif

    if (g_audio_dsp_cfg.bits_depth == AUD_BITS_16) {
        uint32_t POSSIBLY_UNUSED pcm_len = len / sizeof(int16_t);
        int16_t POSSIBLY_UNUSED *pcm_buf = (int16_t *)data;

#ifdef AUDIO_ALGO_DSP_DUMP
        audio_dump_add_channel_data_from_multi_channels(dump_ch++, pcm_buf, pcm_len/2, 2, 0);
#endif

#if 0
        for (uint32_t i = 0; i < pcm_len; i++) {
            pcm_buf[i] = pcm_buf[i] >> 1;
        }
#endif

        // Add your 16bit algo process

#ifdef AUDIO_ALGO_DSP_DUMP
        audio_dump_add_channel_data_from_multi_channels(dump_ch++, pcm_buf, pcm_len/2, 2, 0);
#endif
    } else if (g_audio_dsp_cfg.bits_depth == AUD_BITS_24) {
        uint32_t POSSIBLY_UNUSED pcm_len = len / sizeof(int32_t);
        int32_t POSSIBLY_UNUSED *pcm_buf = (int32_t *)data;

#ifdef AUDIO_ALGO_DSP_DUMP
        audio_dump_add_channel_data_from_multi_channels_32bit_to_16bit(dump_ch++, pcm_buf, pcm_len/2, 2, 0, 8);
#endif

#if 0
        for (uint32_t i = 0; i < pcm_len; i++) {
            pcm_buf[i] = pcm_buf[i] >> 1;
        }
#endif

        // Add your 24bit algo process

#ifdef AUDIO_ALGO_DSP_DUMP
        audio_dump_add_channel_data_from_multi_channels_32bit_to_16bit(dump_ch++, pcm_buf, pcm_len/2, 2, 0, 8);
#endif
    } else{
        ASSERT(0, "[%s] bits(%d) is invalid", __func__, g_audio_dsp_cfg.bits_depth);
    }

#ifdef AUDIO_ALGO_DSP_DUMP
    audio_dump_run();
#endif

    return 0;
}