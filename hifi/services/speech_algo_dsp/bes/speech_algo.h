/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifndef __SPEECH_ALGO_H__
#define __SPEECH_ALGO_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SPEECH_TX_24BIT

#define IO_FRAME_LEN_MAX                (240)   // 16k, 15ms
#define SPEECH_PROCESS_FRAME_LEN_MAX    (240)   // 16k, 15ms

// #define PCM_CHANNEL_REF2_ENABLE
// #define PCM_CHANNEL_VPU_ENABLE

#define SPEECH_HEAP_BUF_SIZE            (1024 * 180)

#if defined(SPEECH_TX_24BIT)
typedef int32_t         SPEECH_PCM_T;
#else
typedef int16_t         SPEECH_PCM_T;
#endif

typedef enum {
    PCM_CHANNEL_MIC1 = 0,
    PCM_CHANNEL_MIC2,
    PCM_CHANNEL_MIC3,
    PCM_CHANNEL_MIC_NUM,
    PCM_CHANNEL_REF = PCM_CHANNEL_MIC_NUM,
#if defined(PCM_CHANNEL_REF2_ENABLE)
    PCM_CHANNEL_REF2,
#endif
#if defined(PCM_CHANNEL_VPU_ENABLE)
    PCM_CHANNEL_VPU,
#endif
    PCM_CHANNEL_NUM
} pcm_channel_t;

typedef struct {
    uint32_t sample_rate;
    uint32_t frame_len;
    uint32_t mic_num;
    uint32_t mode;
    uint32_t delay;
} speech_algo_dsp_cfg_t;

int32_t speech_algo_open(speech_algo_dsp_cfg_t *cfg);
int32_t speech_algo_close(void);
int32_t speech_algo_set_cfg(uint8_t *cfg, uint32_t len);
int32_t speech_algo_capture_process(SPEECH_PCM_T *in[PCM_CHANNEL_NUM], SPEECH_PCM_T *out, uint32_t frame_len);
int32_t speech_algo_playback_process(SPEECH_PCM_T *in, SPEECH_PCM_T *out, uint32_t frame_len);

int32_t speech_algo_audio_open(speech_algo_dsp_cfg_t *cfg);
int32_t speech_algo_audio_close(void);
int32_t speech_algo_audio_set_cfg(uint8_t *cfg, uint32_t len);
int32_t speech_algo_audio_process(SPEECH_PCM_T *in, SPEECH_PCM_T *out, uint32_t frame_len);

#ifdef __cplusplus
}
#endif

#endif
