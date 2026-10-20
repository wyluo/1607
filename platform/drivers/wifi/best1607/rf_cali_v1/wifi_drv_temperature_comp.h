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
#ifndef __WIFI_DRV_TEMPERATURE_COMP_H__
#define __WIFI_DRV_TEMPERATURE_COMP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_analogif.h"
#include "wifi_rf_test_def.h"

/***********************   macro   **********************/
#define TMPRTR_REDUCTION       0
#define TMPRTR_INCREMENT       1
#define TMPRTR_PWR_COEF_2G     (0.0855)
#define TMPRTR_PWR_COEF_5G     (0.0913)

/***********************   enum    **********************/

/***********************  struct   **********************/
typedef struct WIFI_TX_TMPRTR_COMPRT_S {
    bool first_comp_flag;
    uint16_t old_channel;
    int32_t last_tmprtr;
    int32_t current_tmprtr;
} WIFI_TX_TMPRTR_COMPRT_T;

typedef struct WIFI_TX_DAC_OUT_GAIN_TMPRTR_COMPRT_S {
    uint16_t old_channel;
    uint8_t old_band;
    int32_t last_tmprtr;
    int32_t current_tmprtr;
    uint16_t gain_addr;
    const int (*gain_pwr_table)[2];
    uint16_t gain_index; //The index of wifi adc out gain.
    uint16_t gain; //wifi adc out gain.
    int power_delta;
    uint16_t relative_tx_pwr_index; //The index of relative tx power.
    int relative_tx_pwr; //The tx power is relative to wifi adc out gain is 0.
} WIFI_TX_DAC_OUT_GAIN_TMPRTR_COMPRT_T;
/***********************  extern   **********************/
extern WIFI_TX_DAC_OUT_GAIN_TMPRTR_COMPRT_T *gp_wifi_dac_out_gain_comp;
/*********************** interface **********************/
int32_t wifi_cali_get_temperature(void);

int wifi_temperature_get(void);

int wifi_temperature_monitor_on(bool on);

void wifi_cali_tx_dac_res_first_tmprtr(uint16_t channel, uint8_t band);

void wifi_drv_tx_power_comp_by_temprtr_init(uint16_t channel, uint8_t band);

void wifi_drv_tx_comp_by_tmprtr(uint8_t mode, uint16_t channel,
                                int32_t current_centigrade, uint8_t band);

void wifi_drv_tx_comp_by_tmprtr_enable(bool b_enable);

bool wifi_drv_tx_comp_by_tmprtr_status_get(void);

void wifi_drv_rfpll_comp_by_tmprtr(void);

void wifi_drv_rfpll_comp_by_tmprtr_enable(bool enable);

void wifi_drv_bbpll_comp_by_tmprtr(int32_t current_tmprtr);

void wifi_drv_bbpll_comp_by_tmprtr_enable(bool enable);

void wifi_cali_tx_dac_out_gain_by_tmprtr(uint16_t channel, uint8_t band, int32_t current_centigrade);

#ifdef __cplusplus
}
#endif
#endif //__WIFI_DRV_TEMPERATURE_COMP_H__

