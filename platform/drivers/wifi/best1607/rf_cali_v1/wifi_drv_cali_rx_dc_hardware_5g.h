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
#ifndef __WIFI_DRV_CALI_RX_DC_HARDWARE_5G_H__
#define __WIFI_DRV_CALI_RX_DC_HARDWARE_5G_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_trace.h"
#include "wifi_rf_test_def.h"

/***********************   macro   **********************/
#define WIFI_CALI_RX_DC_ZERO                   1.0E-6

/***********************   enum    **********************/

/***********************  struct   **********************/

/***********************  extern   **********************/

/*********************** interface **********************/
void wifi_cali_rx_dc_hardware_5g(uint16_t bandwidth, uint16_t channel, uint16_t band, uint8_t index);

#ifdef __cplusplus
}
#endif
#endif //__WIFI_DRV_CALI_RX_DC_HARDWARE_5G_H__

