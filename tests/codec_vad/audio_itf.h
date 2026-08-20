/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __AUDIO_ITF_H__
#define __AUDIO_ITF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "hal_cmu.h"
#include "audio_gbl.h"

void pll_i2s_enable(bool enable);
#if defined(CHIP_BEST3005)
void hal_cmu_audio_26m_x4_enable(enum CMU_AUD_26M_X4_USER_T user);
void hal_cmu_audio_26m_x4_disable(enum CMU_AUD_26M_X4_USER_T user);
#endif

void i2s_clock_enable(uint8_t on);
void i2s_clock_update_divider(uint32_t div);

void analog_power_save(void);
void pmu_power_save(void);
void pmu_oscx2_disable(void);
void digital_clock_switch_after_anc_off(void);
void digital_clock_switch(void);
void digital_codec_adc_clock_enable(void);
void digital_codec_adc_clock_disable(void);
void digital_power_save(void);
void testloop(void);
void output_internal_clock(void);

#ifdef __cplusplus
}
#endif

#endif
