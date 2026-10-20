/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __WIFI_DRV_RF_INIT_H__
#define __WIFI_DRV_RF_INIT_H__

#include "pmu.h"
#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"
#include "wifi_rf_test_def.h"

/***********************   macro   **********************/
#define wifi_rf_delay(delay)    osDelay(delay)

#define wifi_cali_delay_us(us)  hal_sys_timer_delay(US_TO_TICKS(us))

#define wifi_cali_delay_ns(ns)  hal_sys_timer_delay(NS_TO_FAST_TICKS(ns))

/***********************   enum    **********************/

/***********************  struct   **********************/

/***********************  extern   **********************/

/*********************** interface **********************/
void wifi_rf_init(void);

void wifi_rfpll_reset(uint16_t channel);

void wifi_cfg_umac2lmac_addr(void);

void wifi_precomp_config();

void wifi_agc_umac2lmac_addr(void);

void wifi_drv_adda_clk_init(void);
#endif //__WIFI_DRV_RF_INIT_H__

