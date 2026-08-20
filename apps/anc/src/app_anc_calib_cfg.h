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
#ifndef __APP_ANC_CALIB_CFG_H__
#define __APP_ANC_CALIB_CFG_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "stdint.h"
#include "hal_aud.h"

void app_anc_calib_gain_section_init();

int app_anc_store_calib_gain_to_flash(enum ANC_TYPE_T type, float gain_l, float gain_r);
//db
int app_anc_load_calib_gain_from_flash(enum ANC_TYPE_T type, float* gain_l, float* gain_r);
//Linear Gain
int app_anc_load_calib_gain_from_flash_q(enum ANC_TYPE_T type, int* gain_l, int* gain_r);

int app_anc_calib_start(uint32_t total_len);
int app_anc_calib_write(uint32_t offset, uint8_t *data, uint32_t len);
int app_anc_calib_finish(void);

#ifdef __cplusplus
}
#endif

#endif
