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
#ifndef __ANC_IIR_COEFF_CONFIG_H__
#define __ANC_IIR_COEFF_CONFIG_H__
#ifdef __cplusplus
extern "C" {
#endif

#include "aud_section.h"

typedef struct _iir_parameter
{
    int32_t total_gain;
    uint16_t iir_bypass_flag;
    uint16_t iir_counter;
    anc_iir_coefs iir_coef[AUD_IIR_NUM];
} anc_iir_parameter_t;

int32_t anc_iir_coeff_config_init();
int32_t anc_iir_coeff_config_deinit();
int32_t anc_iir_get_len(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map);
int32_t anc_iir_set_coeff_q27(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map, const aud_item *cfg);
int32_t anc_iir_set_gain(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map, float gain); // gain: 0~1.0

#ifdef __cplusplus
}
#endif
#endif
