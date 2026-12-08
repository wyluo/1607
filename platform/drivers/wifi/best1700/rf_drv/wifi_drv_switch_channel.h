/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __WIFI_DRV_SWITCH_CHANNEL_H__
#define __WIFI_DRV_SWITCH_CHANNEL_H__

#include "pmu.h"
#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"
#include "wifi_rf_test_def.h"

/***********************   macro   **********************/

/***********************   enum    **********************/

/***********************  struct   **********************/

/***********************  extern   **********************/

/*********************** interface **********************/
void pa_thermal_response_comp(bool enable, uint8_t band);

void wifi_rf_ch_switch_dig_cfg(uint16_t channel);

void wifi_drv_tx_on_reset(void);

void wifi_drv_rf_srrc_cfg_en(uint16_t channel, uint16_t bandwidth, bool srrc_flag);

#endif //__WIFI_DRV_SWITCH_CHANNEL_H__

