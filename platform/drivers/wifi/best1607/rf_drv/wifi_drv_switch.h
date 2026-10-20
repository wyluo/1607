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

#ifndef __WIFI_DRV_SWITCH_H__
#define __WIFI_DRV_SWITCH_H__

/***********************   macro   **********************/

/***********************   enum    **********************/
typedef enum {
    WIFI_RX_GAIN_2G_FEM_SW = 0,
    WIFI_RX_GAIN_2G_DIG_L,
    WIFI_RX_GAIN_2G_DIG_H,
    WIFI_RX_GAIN_2G_ANA_L,
    WIFI_RX_GAIN_2G_ANA_H,

    WIFI_RX_GAIN_5G_FEM_SW,
    WIFI_RX_GAIN_5G_S1_DIG_L,
    WIFI_RX_GAIN_5G_S1_DIG_H,
    WIFI_RX_GAIN_5G_S1_ANA_L,
    WIFI_RX_GAIN_5G_S1_ANA_H,

    WIFI_RX_GAIN_5G_S2_DIG_L,
    WIFI_RX_GAIN_5G_S2_DIG_H,
    WIFI_RX_GAIN_5G_S2_ANA_L,
    WIFI_RX_GAIN_5G_S2_ANA_H,

    WIFI_RX_GAIN_5G_S3_DIG_L,
    WIFI_RX_GAIN_5G_S3_DIG_H,
    WIFI_RX_GAIN_5G_S3_ANA_L,
    WIFI_RX_GAIN_5G_S3_ANA_H,

    WIFI_RX_GAIN_6G_S1_DIG_L,
    WIFI_RX_GAIN_6G_S1_DIG_H,
    WIFI_RX_GAIN_6G_S1_ANA_L,
    WIFI_RX_GAIN_6G_S1_ANA_H,
    WIFI_RX_GAIN_6G_S2_DIG_L,
    WIFI_RX_GAIN_6G_S2_DIG_H,
    WIFI_RX_GAIN_6G_S2_ANA_L,
    WIFI_RX_GAIN_6G_S2_ANA_H,
    WIFI_RX_GAIN_PARAM_NUM,
} WIFI_RX_GAIN_PARAM_E;

typedef enum {
    WIFI_RF_SW_CFG_SW2 = 0,
    WIFI_RF_SW_CFG_SW567,
    WIFI_RF_SW_CFG_SW8,
    WIFI_RF_SW_CFG_SW9,
    WIFI_RF_SW_CFG_SW11,
    WIFI_RF_SW_CFG_NUM,
} WIFI_RF_SW_CFG_E;
/***********************  struct   **********************/

/***********************  extern   **********************/
extern uint16_t wifi_ext_fem_lna_gain_range[6][3];
/*********************** interface **********************/
void wifi_ext_fem_lna_dr_on(void);

void wifi_ext_fem_lna_dr_off(void);

void wifi_ext_fem_lna_set(bool enable, uint16_t rx_ana_agc_index, uint16_t channel, uint16_t band);

void wifi_ext_fem_lna_clr();

/**
 * @brief Check whether the external FEM (Front-End Module) is enabled.
 *
 * @return true  if external FEM is enabled.
 * @return false if external FEM is disabled (internal PA is used).
 */
bool wifi_ext_fem_enable(void);

void wifi_ext_fem_lna_umac2lmac_addr(void);

void wifi_switch_iomux_cfg(void);

void wifi_switch_matrix_cfg(void);

void wifi_switch_matrix_on_tx_status(void);

uint16_t wifi_rf_switch_io_get(void);

void wifi_drv_switch_matrix_cfg(uint8_t sw_matrix_normal_des[], uint8_t sw_matrix_on_tx_des[], uint16_t *rf_sw_io_select);

#endif //__WIFI_DRV_SWITCH_H__

