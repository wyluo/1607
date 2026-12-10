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

#ifndef __WIFI_DRV_NONSIG_H__
#define __WIFI_DRV_NONSIG_H__

#include "plat_addr_map.h"
#include "wifi_drv_mem_tx.h"
#include "reg_wifi_best1607.h"
#include "wifi_drv_cali_common.h"
#include "wifi_drv_temperature_comp.h"
#include "wifi_drv_rx_dump.h"
#include "wifi_cali_loop.h"

/***********************   macro   **********************/
#define    WIFI_RF_TRX_DR_REG       WFRF_REG_0079
//wifi rf trx dr mode
#define    WIFI_TX_ON_DR            (1 << 15)
#define    WIFI_TX_ON               (1 << 14)
#define    WIFI_RX_ON_DR            (1 << 13)
#define    WIFI_RX_ON               (1 << 12)
#define    WIFI_5G_MODE_DR          (1 << 9)
#define    WIFI_5G_MODE             (1 << 8)
/***********************   enum    **********************/
typedef enum WIFI_RF_TRX_STATUS_S
{
    WIFI_RF_TX_ON_DR              = 0,
    WIFI_RF_TX_OFF_DR             = 1,
    WIFI_RF_TX_DR_CLEAR           = 2,
    WIFI_RF_RX_ON_DR              = 3,
    WIFI_RF_RX_OFF_DR             = 4,
    WIFI_RF_RX_DR_CLEAR           = 5,
    WIFI_RF_TRX_ON_DR             = 6,
    WIFI_RF_TRX_OFF_DR            = 7,
    WIFI_RF_TRX_DR_CLEAR          = 8,
    WIFI_RF_TX_ON_RX_OFF_DR       = 9,
    WIFI_RF_TX_OFF_RX_ON_DR       = 10,
    WIFI_RF_5G_MODE_DR            = 11,
    WIFI_RF_5G_MODE_DR_CLEAR      = 12,
    WIFI_RF_6E_MODE_EN            = 13,
    WIFI_RF_6E_MODE_DISEN         = 14,
    WIFI_RF_TRX_STATUS_MAX        = 15,

} WIFI_RF_TRX_STATUS_T;
/***********************  struct   **********************/

/***********************  extern   **********************/

/*********************** interface **********************/

void wifi_drv_set_rf_trx_status(uint16_t rf_status);

void wifi_drv_reset_macbypass(void);

void grant_wifi_dr(void);

void wifi_tx_tone_pre(void);

void wifi_tx_tone_post(void);

void wifi_dc_tone_test(void);

void wifi_tx_tone_test(uint8_t freq);

void wifi_tx_tone_test_stop(void);

void wifi_drv_pa_aging_test(uint16_t channel);

void wifi_drv_rxon_reset(void);

void wifi_drv_tx_on_reset(void);

void wifi_cali_close_all_temp_comp(void);

void wifi_cali_open_all_temp_comp(void);

void wifi_drv_nonsig_init(void);

void wifi_drv_nonsig_switch_ch_bw(uint16_t new_channel, uint16_t new_bandwidth,
                                  bool do_cali, bool b_reset_rx, uint8_t band);

void wifi_drv_nonsig_switch_formate_rate(uint32_t new_format_rate, int16_t map_index);

#endif //__WIFI_DRV_NONSIG_H__

