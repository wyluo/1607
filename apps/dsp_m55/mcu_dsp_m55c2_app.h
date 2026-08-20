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
#ifndef __MCU_DSP_M55C2_H__
#define __MCU_DSP_M55C2_H__
#include "mcu_cross_core.h"

#ifdef __cplusplus
extern "C" {
#endif

void app_dsp_m55c2_first_init(void);
void app_dsp_m55c2_init(APP_CROSS_CORE_USER_E user);
void app_dsp_m55c2_deinit(APP_CROSS_CORE_USER_E user);
void app_dsp_m55c2_force_deinit(void);
bool app_dsp_m55c2_is_running(void);

#ifdef __cplusplus
}
#endif

#endif
