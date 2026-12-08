/***************************************************************************
 *
 * Copyright 2022-2023 BES.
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
#ifndef __WIFI_RF_DRV_HARDWARE_H__
#define __WIFI_RF_DRV_HARDWARE_H__

#include "stdbool.h"
#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*********************** macro *************************/



/*********************** enum **************************/


/*********************** struct ************************/

/********************** extern *************************/
extern uint16_t wifi_agc_lna[2][25];

extern uint16_t wifi_agc_lna_5g[2][25];

extern uint16_t wifi_agc_i2v_inres[2][25];

extern uint16_t wifi_agc_i2v_gain[2][25];

extern uint32_t wifi_agc_remapper_thr[2][6];

extern uint32_t wifi_agc_dig_cfg[2][16];

/********************* interface ***********************/
#ifdef WIFI_5G_RF_USE_EXTLNA
extern uint16_t wifi_ext_fem_lna_gain_range[3];
#endif

void wifi_external_pa_bias_en(bool pa_bias_en);

void wifi_drv_tgt_hardware_swicth_cfg(uint8_t** sw_normal, uint8_t** sw_tx);

#ifdef __cplusplus
}
#endif

#endif
