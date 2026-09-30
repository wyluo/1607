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
#ifndef __NN_ASC_H__
#define __NN_ASC_H__

#include <stdint.h>
#include "custom_allocator.h"


typedef enum {
    MODE_COMMUTE = 0, 
    MODE_NON_COMMUTE, 
    MODE_Default,
    ASC_MODE_QTY,
} AscMode;

#ifdef __cplusplus
extern "C" {
#endif

struct SpeechNNAscState_;
typedef struct SpeechNNAscState_ SpeechNNAscState;

SpeechNNAscState *speech_asc_create(uint32_t sample_rate, uint32_t frame_len, custom_allocator *allocator);
AscMode speech_asc_process(SpeechNNAscState *st, int16_t *pcm_in, uint32_t pcm_len);
int32_t speech_asc_destroy(SpeechNNAscState *st);


#ifdef __cplusplus
}
#endif

#endif