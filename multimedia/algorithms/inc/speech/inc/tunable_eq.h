/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef TUNABLE_EQ_H
#define TUNABLE_EQ_H

#include "speech_eq.h"
#include "ae_macros.h"
#include "custom_allocator.h"

typedef struct TunableEqState_ TunableEqState;

#ifdef __cplusplus
extern "C" {
#endif

TunableEqState *tunable_eq_init(int32_t sample_rate, int32_t frame_size, const EqConfig *cfg, custom_allocator *allocator);

int32_t tunable_eq_destroy(TunableEqState *st);

int32_t tunable_eq_set_config(TunableEqState *st, const EqConfig *cfg);

int32_t tunable_eq_process(TunableEqState *st, int16_t *buf, uint32_t len);

int32_t tunable_eq_set_ramp_time(TunableEqState *st, uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif
