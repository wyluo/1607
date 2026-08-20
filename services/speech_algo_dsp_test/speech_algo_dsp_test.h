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
#ifndef __SPEECH_ALGO_DSP_H__
#define __SPEECH_ALGO_DSP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"

typedef struct {
    uint32_t sample_rate;
    uint32_t frame_len;
    uint32_t mic_num;
    /**
     * Not necessary. Depend on your algo.
     * Normally, mode is used to indicate codec type
     * Can add more parameters.
     */
    uint32_t mode;
    /**
     * Normally, if IO frame len == algo process frame len, set delay = frame_len, or delay=0.
     * If IO frame len != algo process frame len, set delay = 2 * frame_len.
     */
    uint32_t delay;
} speech_algo_dsp_cfg_t;

typedef struct {
    void    *mic;
    void    *ref;
    void    *ref2;
    void    *vpu;
    void    *out;
    int32_t len;
} speech_algo_dsp_pcm_t;

int32_t speech_algo_dsp_test_init(void);

int32_t speech_algo_dsp_test_open(speech_algo_dsp_cfg_t *cfg);

int32_t speech_algo_dsp_test_close(void);

int32_t speech_algo_dsp_test_process(speech_algo_dsp_pcm_t *pcm_cfg);

#ifdef __cplusplus
}
#endif

#endif

