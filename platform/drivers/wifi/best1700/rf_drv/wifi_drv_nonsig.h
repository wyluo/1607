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

#ifndef __WIFI_DRV_NONSIG_H__
#define __WIFI_DRV_NONSIG_H__

#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"
/***********************   macro   **********************/
#define    WIFI_RF_TRX_DR_REG       0x131
//wifi rf trx dr mode
#define    WIFI_TX_ON_DR            (1 << 0)
#define    WIFI_TX_ON               (1 << 1)
#define    WIFI_RX_ON_DR            (1 << 2)
#define    WIFI_RX_ON               (1 << 3)
#define    WIFI_5G_MODE_DR          (1 << 4)
#define    WIFI_5G_MODE             (1 << 5)
#define    WIFI_6E_MODE_EN          (1 << 15)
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

void wifi_drv_pa_aging_test(uint16_t channel);

void wifi_drv_set_rf_trx_status(uint16_t rf_status);

void wifi_drv_reset_macbypass(void);

int wifi_drv_set_tpc_level_1700(uint16_t tpc_level);

void wifi_mem_tx_pre(void);

void wifi_mem_tx_post(void);
/*
*    src_data_select: 0: 11n 20M, 1: 11ax 20M
*    mem_mux: 4: sram7, 3: sram 6~7, 2: sram5~7, 1: sram4~7
*/
void wifi_drv_nonsig_init(void);

void wifi_drv_mem_tx_test(uint8_t src_data_select, uint8_t mem_mux);

void wifi_drv_nonsig_switch_ch_bw(uint16_t new_channel, uint16_t new_bandwidth,
                                  bool do_cali, bool b_reset_rx, uint8_t band);

void wifi_drv_nonsig_switch_formate_rate(uint32_t new_format_rate, int16_t map_index);

/*
 * wifi rx dump start
 * @ mem_offset: the offset of the first dump memory block (0~3)
 * @ mem_num: the number of memory blocks used by rx dump
 * @ mode: dump mode
 *     0 - manual
 *     1 - start by dsss only
 *     2 - start by ofdm only
 *     3 - start by dsss or ofdm
 *     4 - stop by fcs fail
 *     5 - stop by phy end
 * @ pos: 0 - bbdig_in, 1 - hbf_out
 * Returns: 0 on success, nagtive on failure
 */
int wifi_mem_rx_dump_start(uint8_t mem_offset, uint8_t mem_num, uint8_t mode, uint8_t pos);

/*
 * wifi rx dump finish
 * stop rx dump and print dump data
 */
void wifi_mem_rx_dump_finish(void);

void wifi_tx_tone_pre(void);

void wifi_tx_tone_post(void);

void wifi_dc_tone_test(void);

void wifi_tx_tone_test(uint8_t freq);

void wifi_tx_tone_test_stop(void);

void wifi_tx_triangle_pre(void);

void wifi_tx_triangle_post(void);

void wifi_triangle_send_test(uint16_t step, uint16_t gain, uint32_t len);

void wifi_cali_open_all_temp_comp(void);

void wifi_cali_close_all_temp_comp(void);

#endif //__WIFI_DRV_NONSIG_H__
