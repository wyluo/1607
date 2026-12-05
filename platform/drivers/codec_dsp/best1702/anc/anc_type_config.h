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

#ifndef ANC_TYPE_CONFIG_H_
#define ANC_TYPE_CONFIG_H_

#include "anc_internal.h"
#include "hal_timer.h"

#define ANC_SET_GAIN_DELAY_SHORT   ((MS_TO_TICKS(2)))
#define ANC_SET_GAIN_DELAY_LONG    ((MS_TO_TICKS(200)))
#define ANC_SET_GAIN_CALIB_TIME    ((MS_TO_TICKS(70)))
#define CALIB_GAIN_INVALID         (0xFFFF)

#if ANC_GAIN_RAMP_DELAY == 1
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(70)))
#elif ANC_GAIN_RAMP_DELAY == 2
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(150)))
#elif ANC_GAIN_RAMP_DELAY == 3
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(300)))
#elif ANC_GAIN_RAMP_DELAY == 4
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(550)))
#elif ANC_GAIN_RAMP_DELAY == 5
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(3200)))
#else
#error "unsupported ANC_GAIN_RAMP_DELAY"
#endif

uint32_t anc_type_config_get_count(void);
anc_type_config_t *anc_type_config_get_by_index(uint32_t idx);

void anc_type_config_get_switching_delay(ANC_SWITCHING_DELAY delay,
                                         const anc_iir_coefs **ramp_coefs,
                                         int *gain_delay, int *coef_delay);

#endif
