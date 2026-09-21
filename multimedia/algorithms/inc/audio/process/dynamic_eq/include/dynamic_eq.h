/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#ifndef __DYNAMIC_EQ_H__
#define __DYNAMIC_EQ_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdint.h"
#include "hal_aud.h"
#include "iirfilt.h"
#include "custom_allocator.h"

#define MAX_DYEQ_NUM  (6)

#define DYNAMIC_EQ_DEFAULT_LEVEL       (10.0)

#define DYEQ_FRAME_INTERVAL      (15)
#define DYEQ_SMOOTH_COEFF        (0.2)

typedef struct {
	enum IIR_BIQUARD_TYPE type;
	float	gain;
	float	fc;
	float	Q;
} EQ_CFG_T;

typedef struct {
	float	threshold;
	float	attack_time;
	float	release_time;
} DRC_CFG_T;

typedef struct {
	EQ_CFG_T 	dyeq_eq_cfg;
	DRC_CFG_T	dyeq_drc_cfg;
} DYEQ_PARAM_T;

typedef struct
{
	int32_t		switch_on;
	int32_t		debug;
    float       offset;
    float       gain;
	int32_t 	eq_num;
	DYEQ_PARAM_T	dyeq_param_cfg[MAX_DYEQ_NUM];
} DynamicEqConfig;

typedef struct DynamicEqState_ DynamicEqState;

DynamicEqState *dynamic_eq_create(int32_t sample_rate, int32_t frame_size, int32_t sample_bits, int32_t sw_ch_num, const DynamicEqConfig *cfg);

DynamicEqState *dynamic_eq_create_with_custom_allocator(int32_t sample_rate, int32_t frame_size, int32_t sample_bits, int32_t sw_ch_num, const DynamicEqConfig *cfg, custom_allocator *allocator);

int32_t dynamic_eq_process(DynamicEqState *st, uint8_t *input_pcm, int32_t pcm_len);

int32_t dynamic_eq_set_config(DynamicEqState *st, const DynamicEqConfig *config);

int32_t dynamic_eq_destroy(DynamicEqState *st);

void dynamic_eq_set_dynamic_level(DynamicEqState *st, float *level);

void dynamic_eq_switch(DynamicEqState *st, int32_t onoff);

#ifdef __cplusplus
}
#endif
#endif
