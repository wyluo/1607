/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __DMA_AUDIO_PORT_H__
#define __DMA_AUDIO_PORT_H__
#include <stdint.h>
#include <stdbool.h>
#include "hal_aud.h"

#ifdef __cplusplus
extern "C" {
#endif

/* DMA AUDIO CPU role type */
enum DAUD_CPU_ROLE_T {
    DAUD_CPU_ROLE_NONE,
    DAUD_CPU_ROLE_APP,
    DAUD_CPU_ROLE_DSP,
};

/* DMA AUDIO DSP core type */
enum DAUD_DSP_CORE_T {
    DAUD_DSP_CORE_NONE,
    DAUD_DSP_CORE_CP,
    DAUD_DSP_CORE_CP1,
    DAUD_DSP_CORE_CP2,
    DAUD_DSP_CORE_SENS,
    DAUD_DSP_CORE_M55,
    DAUD_DSP_CORE_M55C1,
    DAUD_DSP_CORE_HIFI4,
    DAUD_DSP_CORE_BTH,
};

/* DMA AUDIO frequency user */
enum DAUD_FREQ_USER_T {
    DAUD_FREQ_USER_STREAM,
    DAUD_FREQ_USER_ALGO,
    DAUD_FREQ_USER_AUDIO_TOOL,
};

typedef unsigned int (*daud_rpcif_rx_hdlr_t)(const void *data, unsigned int len);

typedef void (*daud_rpcif_tx_hdlr_t)(const void *data, unsigned int len);

void daud_cpu_role_init(void);

void daud_dsp_core_type_init(void);

enum DAUD_CPU_ROLE_T daud_cpu_role_get(void);

enum DAUD_DSP_CORE_T daud_dsp_core_get(void);

void dma_audio_request_freq(enum DAUD_FREQ_USER_T user);

void dma_audio_release_freq(enum DAUD_FREQ_USER_T user);

void dma_audio_rpc_port_init(daud_rpcif_rx_hdlr_t rx_handler, daud_rpcif_tx_hdlr_t tx_handler);

void app_codec_bth_clock_enable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool enable);

static inline bool dma_audio_use_tdm_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    if ((device == AUD_STREAM_USE_TDM0_SLAVE)
        || (device == AUD_STREAM_USE_TDM1_SLAVE)
        || (device == AUD_STREAM_USE_TDM0_MASTER)
        || (device == AUD_STREAM_USE_TDM1_MASTER)) {
        return true;
    }
    return false;
}

static inline bool dma_audio_use_tdm_slv_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    if ((device == AUD_STREAM_USE_TDM0_SLAVE)
        || (device == AUD_STREAM_USE_TDM1_SLAVE)) {
        return true;
    }
    return false;
}

static inline bool dma_audio_use_tdm_mst_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    if ((device == AUD_STREAM_USE_TDM0_MASTER)
        || (device == AUD_STREAM_USE_TDM1_MASTER)) {
        return true;
    }
    return false;
}

static inline bool dma_audio_use_i2s_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    if ((device == AUD_STREAM_USE_I2S0_SLAVE)
        || (device == AUD_STREAM_USE_I2S1_SLAVE)
        || (device == AUD_STREAM_USE_I2S0_MASTER)
        || (device == AUD_STREAM_USE_I2S1_MASTER)) {
        return true;
    }
    return false;
}

static inline bool dma_audio_use_i2s_slv_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    if ((device == AUD_STREAM_USE_I2S0_SLAVE)
        || (device == AUD_STREAM_USE_I2S1_SLAVE)) {
        return true;
    }
    return false;
}

static inline bool dma_audio_use_i2s_mst_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    if ((device == AUD_STREAM_USE_I2S0_MASTER)
        || (device == AUD_STREAM_USE_I2S1_MASTER)) {
        return true;
    }
    return false;
}

static inline bool dma_audio_use_i2s_tdm_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    if (dma_audio_use_i2s_device(device)
        || dma_audio_use_tdm_device(device)) {
        return true;
    }
    return false;
}

static inline bool dma_audio_use_codec_device(enum AUD_STREAM_USE_DEVICE_T device)
{
    if ((device == AUD_STREAM_USE_INT_CODEC)
        || (device == AUD_STREAM_USE_INT_CODEC2)
        || (device == AUD_STREAM_USE_INT_CODEC3)
        || (device == AUD_STREAM_USE_INT_CODEC4)) {
        return true;
    }
    return false;
}

#ifdef __cplusplus
}
#endif

#endif /* __DMA_AUDIO_PORT_H__ */
