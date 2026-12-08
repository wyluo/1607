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
#ifndef __WIFI_DRV_TEMPERATURE_COMP_H__
#define __WIFI_DRV_TEMPERATURE_COMP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"
#include "wifi_rf_test_def.h"

/***********************   macro   **********************/
#define WIFI_INVALID_TEMPERATURE         -100
#define WIFI_ORDINARY_TEMPRTR                 25

/***********************   enum    **********************/

/***********************  struct   **********************/

/***********************  extern   **********************/

/*********************** interface **********************/
void wifi_power_on_centigrade_set(int32_t current_centigrade);

int32_t wifi_power_on_centigrade_get(void);

void wifi_5g_tx_gain_comp_by_temperature(int current_centigrade);

void wifi_5g_tx_gain_adjust_by_efuse(uint16_t channel,uint16_t efuse_5gtx_pwr_val);

int wifi_temperature_monitor_on(bool on);

void wifi_cali_set_first_step4_comp_temprtr(int32_t current_centigrade);

int32_t wifi_cali_get_first_step4_comp_temprtr(void);

#if WIFI_TEMPRTR_COMP_ENABLE
void wifi_first_temprtr_comp_flag_en(bool flag_en);

bool wifi_cali_get_first_temprtr_comp_flag(void);

void wifi_temprtr_comp_init(uint16_t channel);

int wifi_drv_read_temperature(void);

#if WIFI_RFPLL_TEMPRTR_COMP
void wifi_rfpll_temprtr_comp(void);
#endif
#if WIFI_BBPLL_TEMPRTR_COMP
void wifi_bbpll_temprtr_comp(int32_t current_centigrade);
#endif
#if WIFI_CALI_TX_GAIN_BY_TMPRTR
void wifi_cali_set_centigrade_tx_gain(int32_t current_centigrade_comp);
void save_5g_init_txgain_val();
void clr_5g_sum_power_comp();
void wifi_tx_gain_temprtr_comp(uint16_t channel, int32_t current_centigrade);
#endif
#if WIFI_CALI_STEP3_BY_TEMPRTR
void wifi_cali_set_centigrade_step3(int32_t current_centigrade_step3);
void wifi_cali_step3_temprtr_comp(uint8_t mode, uint16_t channel, int32_t current_centigrade_step3);
#endif
#endif

#ifdef __cplusplus
}
#endif
#endif //__WIFI_DRV_TEMPERATURE_COMP_H__

