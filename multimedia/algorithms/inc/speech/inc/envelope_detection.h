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
#ifndef ENVELOPE_H
#define ENVELOPE_H

#include <stdint.h>

struct envelopeState_
{
    int32_t bypass;
    int32_t sample_rate;
    int32_t frame_size;
    int32_t period;
    int32_t max_type_cnt;
    int32_t *max_buf;
    int32_t max_buf_cnt;
};

typedef struct
{
    int32_t     bypass;
    int32_t     period; //the num of samples calculated the maximum
    int32_t     max_type_cnt; //the num of intervals of the table
} envelopeConfig;

typedef struct envelopeState_ envelopeState;

#ifdef __cplusplus
extern "C" {
#endif

envelopeState *envelope_create(int32_t sample_rate, uint32_t max_sample_cnt, const envelopeConfig *cfg);

int32_t envelope_destroy(envelopeState *st);

int32_t envelope_set_config(envelopeState *st, const envelopeConfig *cfg);

int32_t envelope_process(envelopeState *st, int32_t *pcm_buf, int32_t sample_cnt);

#ifdef __cplusplus
}
#endif

#endif