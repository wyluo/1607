/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __WIFI_CALI_LOOP_H__
#define __WIFI_CALI_LOOP_H__
#include "plat_addr_map.h"


/*SHAREMEN ADDR BASE*/
#define LOOP_MEM_SEL_SHMEM4                       (1 << 4)
#define LOOP_MEM_SEL_SHMEM5                       (1 << 5)
#define LOOP_MEM_SEL_SHMEM6                       (1 << 6)
#define LOOP_MEM_SEL_SHMEM7                       (1 << 7)
#define LOOP_MEM_SEL_SHMEM8                       (1 << 8)
#define LOOP_MEM_SEL_SHMEM9                       (1 << 9)
#define LOOP_MEM_SHMEM_NUM                        6
#define ARRAY_ROWS(arr) (sizeof(arr) / sizeof((arr)[0]))
#define ARRAY_COLS(arr) (sizeof((arr)[0]) / sizeof((arr)[0][0]))

enum loop_cali_case_e {
    LOOP_CALI_TX_COMPRESSPOINT,
    LOOP_CALI_TX_LINEARITY,
    LOOP_CALI_TX_DC,
    LOOP_CALI_TX_IQ,
    LOOP_CALI_TX_DPD,
    LOOP_CALI_DEBUG,
    LOOP_CALI_TX_CAP,
    LOOP_CALI_TX_POWER,
    LOOP_CALI_CASE_MAX,
};

enum loop_cali_flag_e {
    LOOP_CALI_SUCCESS = 0,
    LOOP_CALI_FAIL = 1,
};

enum loop_tx_date_type_e {
    LOOP_TX_TONE = 0,
    LOOP_TX_DOUB_TONE = 1,
    LOOP_TX_TRIANGLE = 2,
    LOOP_TX_SQUARE = 3,
};

enum loop_share_mem_sel_mode_e {
    LOOP_FOR_NONE = 0,
    LOOP_FOR_TX = 1,
    LOOP_FOR_RX = 2,
    LOOP_FOR_GOLDEN = 3,
    LOOP_FOR_CORR = 4,
    LOOP_FOR_EVEN = 5,
    LOOP_FOR_ODD = 6,
};

enum loop_txiq_sel_step_e {
    LOOP_TXIQ_CORR_STEP = 0,
    LOOP_TXIQ_POWER_STEP,
};

enum loop_dpd_triangle_sel_mode_e {
    LOOP_TRIANGLE_DUR_512_16384 = 0,
    LOOP_TRIANGLE_DUR_512_2048,
    LOOP_TRIANGLE_DUR_512_1024,
    LOOP_TRIANGLE_DUR_MAX,
};

typedef struct LOOP_TX_SHARE_MEM_CFG_S {
    uint32_t loop_tx_share_mem_sel : 16;
    uint32_t loop_tx_start_addr : 32;
    uint32_t loop_tx_end_addr : 32;
    uint32_t loop_tx_data_addr : 32;
    uint32_t loop_tx_data_len : 32;
} LOOP_TX_SHARE_MEM_CFG;

typedef struct LOOP_TX_DIG_CTL_CFG_S {
    uint32_t loop_tx_data_type_sel : 4;
    uint32_t loop_tx_data_tone1_freq : 16;
    uint32_t loop_tx_data_tone2_freq : 16;
} LOOP_TX_DIG_CTL_CFG;

typedef struct LOOP_RX_NORMAL_CFG_S {
    uint32_t loop_rx_share_mem_sel : 16;
    uint32_t loop_rx_dump_len : 32;
    uint32_t loop_rx_start_addr : 32;
    uint32_t loop_rx_end_addr : 32;
} LOOP_RX_NORMAL_CFG;

typedef struct LOOP_RX_BLOCKACC_CFG_S {
    uint32_t loop_rx_blockacc_nums : 16;
    uint32_t loop_rx_blockacc_even_mem_sel : 32;
    uint32_t loop_rx_blockacc_even_addr : 32;
    uint32_t loop_rx_blockacc_odd_mem_sel : 32;
    uint32_t loop_rx_blockacc_odd_addr : 32;
} LOOP_RX_BLOCKACC_CFG;

typedef struct LOOP_TX_CAP_CFG_S {
    LOOP_TX_SHARE_MEM_CFG loop_tx_share_mem_cfg;
    LOOP_RX_BLOCKACC_CFG loop_rx_blockacc_cfg;
    int32_t tone_power;
} LOOP_TX_CAP_CFG;

typedef struct LOOP_TX_POWER_CFG_S {
    LOOP_TX_SHARE_MEM_CFG loop_tx_share_mem_cfg;
    LOOP_RX_BLOCKACC_CFG loop_rx_blockacc_cfg;
    int32_t tone_power;
    uint16_t adc0_voltage;
} LOOP_TX_POWER_CFG;

typedef struct LOOP_TX_COMPRESSPOINT_CFG_S {
    LOOP_TX_SHARE_MEM_CFG loop_tx_share_mem_cfg;
    LOOP_RX_BLOCKACC_CFG loop_rx_blockacc_cfg;
    int32_t compresspoint_tone_power;
} LOOP_TX_COMPRESSPOINT_CFG;

typedef struct LOOP_TX_LINEARITY_CFG_S {
    LOOP_TX_DIG_CTL_CFG loop_tx_dig_ctl_cfg;
    LOOP_RX_BLOCKACC_CFG loop_rx_blockacc_cfg;
    int32_t linearity_tone_power[4];
} LOOP_TX_LINEARITY_CFG;

typedef struct LOOP_TXDC_CFG_S {
    uint16_t loop_txdc_accl_len;
    float txdc_sum_re;
    float txdc_sum_im;
} LOOP_TXDC_CFG;

typedef struct LOOP_TXIQ_CORR_CFG_S {
    LOOP_TX_SHARE_MEM_CFG loop_tx_share_mem_cfg;
    LOOP_RX_NORMAL_CFG loop_rx_normal_cfg;
    uint16_t iq_corr_data_offset;
    uint16_t iq_corr_result_offset;
    uint16_t loop_txiq_accl_len;
    uint16_t loop_txiq_corr_window_size;
} LOOP_TXIQ_CORR_CFG;

typedef struct LOOP_TXIQ_POWER_CFG_S {
    LOOP_TX_SHARE_MEM_CFG loop_tx_share_mem_cfg;
    LOOP_RX_BLOCKACC_CFG loop_rx_blockacc_cfg;
} LOOP_TXIQ_POWER_CFG;

typedef struct LOOP_TXIQ_CFG_S {
    uint32_t loop_txiq_step;
    LOOP_TXIQ_CORR_CFG txiq_corr_cfg;
    LOOP_TXIQ_POWER_CFG txiq_power_cfg;
    float txiq_corr_phy;
    float txiq_power[4];
} LOOP_TXIQ_CFG;

typedef struct LOOP_TXDPD_CFG_S {
    uint32_t loop_dpd_triangle_mode;
    uint32_t loop_dpd_data_start_addr;
    uint32_t loop_dpd_data_len;
    uint32_t loop_dpd_peak_a;
    uint32_t loop_dpd_peak_b;
} LOOP_TXDPD_CFG;

typedef struct LOOP_DEBUG_CFG_S {
    LOOP_RX_NORMAL_CFG loop_rx_normal_cfg;
} LOOP_DEBUG_CFG;

typedef struct LOOP_CALI_CFG_S {
    uint32_t cali_case_sel;
    bool cali_flag;
    LOOP_TX_CAP_CFG tx_cap_cfg;
    LOOP_TX_POWER_CFG tx_power_cfg;
    LOOP_TX_COMPRESSPOINT_CFG tx_compresspoint_cfg;
    LOOP_TX_LINEARITY_CFG tx_linearity_cfg;
    LOOP_TXDC_CFG tx_dc_cfg;
    LOOP_TXIQ_CFG tx_iq_cfg;
    LOOP_TXDPD_CFG tx_dpd_cfg;
    LOOP_DEBUG_CFG debug_cfg;
} LOOP_CALI_CFG;

void wifi_cali_loop_start(LOOP_CALI_CFG * loop_cali_cfg);
void wifi_cali_loop_get_cfg(LOOP_CALI_CFG * loop_cali_cfg);
void wifi_drv_reg_pre(uint16_t (*wifi_drv_anareg)[2], uint16_t ana_reg_size, uint32_t (*wifi_drv_digreg)[2], uint16_t dig_reg_size);
void wifi_drv_reg_post(uint16_t (*wifi_drv_anareg)[2], uint16_t ana_reg_size, uint32_t (*wifi_drv_digreg)[2], uint16_t dig_reg_size);
void wifi_drv_reg_debug(uint16_t debug_info, uint16_t (*wifi_drv_anareg)[2], uint16_t ana_reg_size, uint32_t (*wifi_drv_digreg)[2], uint16_t dig_reg_size);
#endif
