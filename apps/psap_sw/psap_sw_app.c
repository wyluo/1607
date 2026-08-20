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
#include "hal_codec.h"
#include "app_utils.h"
#include "tgt_hardware.h"
#include "psap_sw_app.h"
#include "dma_audio_host.h"
#include "dma_audio_svr.h"
#include "dma_audio_stream_conf.h"

/* NOTE: Perhaps can use DMA_AUDIO_LOW_LATENCY to set 1ms or 2ms */
/* M55 core and HIFI core*/
#define PSAP_FRAME_MS           (1)

#if 1
#define PSAP_SAMP_RATE          (AUD_SAMPRATE_96000)
#else
#define PSAP_SAMP_RATE          (AUD_SAMPRATE_101562)
#endif
#define PSAP_SAMP_BITS          (AUD_BITS_24)

/* ANC_TALK_MIC_CH | ANC_FF_MIC_CH_L | ANC_FB_MIC_CH_L | ANC_REF_MIC_CH */
#ifdef FREEMAN_ENABLED_STERO
#define PSAP_CAPT_CHAN_MAP      (ANC_FF_MIC_CH_L | ANC_FF_MIC_CH_R |ANC_TALK_MIC_CH_L |ANC_TALK_MIC_CH_R)
#else
#define PSAP_CAPT_CHAN_MAP      (ANC_FF_MIC_CH_L | ANC_TALK_MIC_CH_L | ANC_FB_MIC_CH_L)
#endif
/* AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1 */
#ifdef FREEMAN_ENABLED_STERO
#define PSAP_PLAY_CHAN_MAP      (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#else
#define PSAP_PLAY_CHAN_MAP      (AUD_CHANNEL_MAP_CH0)
#endif

#define PSAP_PLAY_VOL           (CODEC_DAC_VOL_MAX_INDEX)

#define PSAP_PLAY_DEV           (DMA_AUD_PLAY_DEV)
#define PSAP_CAPT_DEV           (DMA_AUD_CAPT_DEV)

#define AF_COEF_PINGPONG        (2)

#define SAMPLE_CNT_PER_MS(rate) ((rate + (1000 - 1)) / 1000)

#if PSAP_SAMP_RATE == AUD_SAMPRATE_96000
#define PSAP_SAMP_RATE_REAL     (AUD_SAMPRATE_101562)
#else
#define PSAP_SAMP_RATE_REAL     (PSAP_SAMP_RATE)
#endif

static bool g_psap_sw_app_status = false;

/* TODO: Need to support it */
void psap_sw_app_fadeout(uint32_t ms)
{
    // dma_rpc_stream_fadeout(DAUD_STREAM_ID, ms);
}

bool psap_sw_app_is_opened(void)
{
    return g_psap_sw_app_status;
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
    len = frame_size * frame_ms * AF_COEF_PINGPONG;

    TRACE(1, "[%s]: len=%d, sample_rate=%d, bits=%d, chan=%d, frame_ms=%d",
        __func__, len, sample_rate, bits, chan, frame_ms);

    return len;
}

static void psap_sw_stream_setup(void)
{
    TRACE(1, "[%s] ...", __func__);

#ifdef DMA_AUDIO_APP_DYN_ON
    struct DAUD_STREAM_CONFIG_T capture_cfg, playback_cfg;

    memset((void *)&capture_cfg, 0, sizeof(capture_cfg));

    capture_cfg.irq_mode    = true;
    capture_cfg.sample_rate = PSAP_SAMP_RATE_REAL;
    capture_cfg.bits        = PSAP_SAMP_BITS;
    capture_cfg.channel_map = PSAP_CAPT_CHAN_MAP;
    capture_cfg.channel_num = hal_codec_get_input_map_chan_num(PSAP_CAPT_CHAN_MAP);
    capture_cfg.vol         = 0; // This is invalid param.
    capture_cfg.device      = PSAP_CAPT_DEV;
    capture_cfg.io_path     = AUD_INPUT_PATH_MAINMIC;
    capture_cfg.data_ptr    = NULL;
    capture_cfg.data_size   = psap_calc_frame_len(capture_cfg.sample_rate,
                                                  capture_cfg.bits,
                                                  capture_cfg.channel_num, PSAP_FRAME_MS);

    memset((void *)&playback_cfg, 0, sizeof(playback_cfg));
    playback_cfg.irq_mode    = true;
    playback_cfg.sample_rate = PSAP_SAMP_RATE_REAL;
    playback_cfg.bits        = PSAP_SAMP_BITS;
    playback_cfg.channel_map = PSAP_PLAY_CHAN_MAP;
    playback_cfg.channel_num = hal_codec_get_input_map_chan_num(PSAP_PLAY_CHAN_MAP);
    playback_cfg.vol         = PSAP_PLAY_VOL;
    playback_cfg.device      = PSAP_PLAY_DEV;
    playback_cfg.io_path     = AUD_OUTPUT_PATH_SPEAKER;
    playback_cfg.data_ptr    = NULL;
    playback_cfg.data_size   = psap_calc_frame_len(playback_cfg.sample_rate,
                                                   playback_cfg.bits,
                                                   playback_cfg.channel_num, PSAP_FRAME_MS);

    dma_audio_on(true, &capture_cfg, &playback_cfg);
#else
    dma_audio_on(true, NULL, NULL);
#endif
}

int32_t psap_sw_app_open(void)
{
    TRACE(2, "[%s] g_psap_sw_app_status: %d", __func__, g_psap_sw_app_status);

    if (g_psap_sw_app_status == false) {
        dma_audio_svr_open(DAUD_OP_FLAG_SUBSYS, NULL);
        if (daud_dsp_core_get() == DAUD_DSP_CORE_CP) {
            /*
             * Due to The Co-processor(CP) share the same clock source with main CPU,
             * here we use fixed clock frequency for both main CPU and Co-processor.
             */
#ifndef CHIP_BEST1702
            app_sysfreq_req(APP_SYSFREQ_USER_PSAP_SW, APP_SYSFREQ_208M);
#endif
        }
        dma_audio_setup_algo(DMA_AUD_PSAP_SW);
        psap_sw_stream_setup();

        g_psap_sw_app_status = true;
    }
    return 0;
}

int32_t psap_sw_app_close(void)
{
    TRACE(2, "[%s] g_psap_sw_app_status: %d", __func__, g_psap_sw_app_status);

    if (g_psap_sw_app_status == true) {
        dma_audio_svr_close(DAUD_OP_FLAG_SUBSYS | DAUD_OP_FLAG_APP);
        if (daud_dsp_core_get() == DAUD_DSP_CORE_CP) {
#ifndef CHIP_BEST1702
            app_sysfreq_req(APP_SYSFREQ_USER_PSAP_SW, APP_SYSFREQ_32K);
#endif
        }
        g_psap_sw_app_status = false;
        dma_audio_setup_algo(DMA_AUD_DOWN_MIXER);
    }
    return 0;
}
