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
#ifndef __WIFI_DRV_CALI_RC_H__
#define __WIFI_DRV_CALI_RC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"
#include "wifi_rf_test_def.h"

/***********************   macro   **********************/
#define RC_RISING_EDGE_REFERENCE_FREQUENCY   0x067A

#define WIFI_CALI_RC_I2V_CAP_NUM                    17
#define WIFI_CALI_RC_I2V_CAP_REG_BASE_ADDR          WFRF_REG_023B
#define WIFI_CALI_RC_ADC_CAP_NUM                    1
#define WIFI_CALI_RC_ADC_CAP_REG_BASE_ADDR          WFRF_REG_0318
#define WIFI_CALI_RC_ADC_RIN_CSEL_NUM               17
#define WIFI_CALI_RC_ADC_RIN_CSEL_REG_BASE_ADDR     WFRF_REG_022A

/***********************   enum    **********************/

/***********************  struct   **********************/

/***********************  extern   **********************/

/*********************** interface **********************/
float wifi_cali_rc(void);

void wifi_cali_rc_cacult_record(float fD, uint16_t result_index);

#ifdef __cplusplus
}
#endif
#endif //__WIFI_DRV_CALI_RC_H__

