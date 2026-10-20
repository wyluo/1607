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
#ifndef __WIFI_DRV_POWER_H__
#define __WIFI_DRV_POWER_H__

#include "wifi_drv.h"

/***********************   macro   **********************/
#define DEFALT_11B_DIG_GAIN           0x420
#define DEFALT_DIG_GAIN               0x420
/* Refering to ch_pwr_map */
#define BAND_2G_CALIB_NUM             14
#define BAND_5G_CALIB_NUM             14
#define BAND_6G_CALIB_NUM             13
#define RF_INVALID_FREQ               0
#define RF_INVALID_CH                 255
/* Refering to g_pwr_tab_default */
#define BAND_2G_CHAN_NUM              14
#define BAND_5G_CHAN_NUM              53 /* ch32, ch36 ~ ch177, including non-primary frequencies */
#define BAND_6G_CHAN_NUM              49 /* ch1 ~ ch97, including non-primary frequencies */
#ifndef WIFI_6G
#define WIFI_CALI_POWER_TABLE_COL_NUM (BAND_2G_CHAN_NUM + BAND_5G_CHAN_NUM)
#else
#define WIFI_CALI_POWER_TABLE_COL_NUM (BAND_2G_CHAN_NUM + BAND_5G_CHAN_NUM + BAND_6G_CHAN_NUM)
#endif
#define CH_PWR_MAP_NUM                WIFI_CALI_POWER_TABLE_COL_NUM
#define WIFI_CALI_POWER_CCK_NUM       4
#define WIFI_CALI_POWER_OFDM_NUM      8
#define WIFI_CALI_POWER_MCS_NUM       8
#define WIFI_CALI_OFDM_FIRST_IDX      (0)
#define WIFI_CALI_CCK_FIRST_IDX       (WIFI_CALI_POWER_OFDM_NUM)
#define WIFI_CALI_MCS_FIRST_IDX       (WIFI_CALI_POWER_OFDM_NUM + WIFI_CALI_POWER_CCK_NUM)
#define WIFI_CALI_POWER_MCS_CCK_NUM   (WIFI_CALI_POWER_CCK_NUM + WIFI_CALI_POWER_MCS_NUM)
#define WIFI_CALI_POWER_RATE_NUM      (WIFI_CALI_POWER_OFDM_NUM + WIFI_CALI_POWER_MCS_CCK_NUM)
#define WIFI_CALI_POWER_TABLE_ROW_NUM WIFI_CALI_POWER_RATE_NUM

#ifndef HT_TX_MAX_MCS
#define HT_TX_MAX_MCS                 7
#endif
#ifndef LEGACY_OFDM_TX_MAX_IDX
#define LEGACY_OFDM_TX_MAX_IDX        7
#endif
#if (LEGACY_OFDM_TX_MAX_IDX > 7) || (HT_TX_MAX_MCS > 7)
#error "LEGACY_OFDM_TX_MAX_IDX or HT_TX_MAX_MCS must be less than 8"
#endif
#define WIFI_CALI_POWER_MCS_USE_NUM     (HT_TX_MAX_MCS + 1)
#define WIFI_CALI_POWER_OFDM_USE_NUM    (LEGACY_OFDM_TX_MAX_IDX + 1)
#define WIFI_CALI_POWER_MCS_CCK_USE_NUM (WIFI_CALI_POWER_CCK_NUM + WIFI_CALI_POWER_MCS_USE_NUM)

#define WIFI_CALI_POWER_SCALE_RATE    8
#define WIFI_CALI_POWER_SCALE_OFT     10
#define WIFI_POWER_CALI_MAX_VAL       0x1FFF
#define WIFI_CALI_POWER_SCALE_MASK    0x3FF
#define WIFI_CALI_CTRL_BAND_MASK      0x7FFFF

#define WIFI_POWER_CALI_REG_BASE      0x72C03F64
#define WIFI_POWER_CALI_REG_MASK      0x3FFFFFF
#define WIFI_POWER_CALI_OFDM_REG_BASE 0x72C03F54
#define WIFI_POWER_CALI_VALUE_REG     0x72C0301C
#define WIFI_POWER_CALI_ENABLE_REG    0x72C0310C

#define WIFI_POWER_CALI_REG_READ(b) HW_READ_REG(b)
#define WIFI_POWER_CALI_REG_WRITE(b, v) HW_WRITE_REG(b, v)

#if ((RF_CAP_SET_1 == WIFI_RF_CAP_SET) || (RF_CAP_SET_2 == WIFI_RF_CAP_SET))
#define WIFI_POWER_CALI_2G4_FACTORY_PWR 140 /* unit(0.1dbm), factory calib base mcs7 */
#define WIFI_POWER_CALI_5G_FACTORY_PWR  140 /* unit(0.1dbm), factory calib base mcs7 */
#define WIFI_POWER_CALI_6G_FACTORY_PWR  140 /* unit(0.1dbm), factory calib base mcs7 */
#else
#define WIFI_POWER_CALI_2G4_FACTORY_PWR 130 /* unit(0.1dbm), factory calib base mcs3 */
#define WIFI_POWER_CALI_5G_FACTORY_PWR  130 /* unit(0.1dbm), factory calib base mcs3 */
#define WIFI_POWER_CALI_6G_FACTORY_PWR  130 /* unit(0.1dbm), factory calib base mcs3 */
#endif

#define WIFI_POWER_CALI_GET_OFDM_IDX(ofdm)       (ofdm / 3)
#define WIFI_POWER_CALI_GET_OFDM_SUB_IDX(ofdm)   (ofdm % 3)
#define WIFI_POWER_CALI_OFDM_DATA_NUM            (WIFI_POWER_CALI_GET_OFDM_IDX(7) + 1)
#define WIFI_POWER_CALI_MCS_DATA_NUM             (8)
#define WIFI_POWER_CALI_MCS_CCK_DATA_NUM         (8 + 4)

/***********************   enum    **********************/

enum wifi_power_cali_reg_t {
    WIFI_POWER_CALI_REG_CCK_1_2 = 0,
    WIFI_POWER_CALI_REG_CCK_5_11,
    WIFI_POWER_CALI_REG_OFDM6_9_MCS0_1,
    WIFI_POWER_CALI_REG_OFDM12_18_MCS2_3,
    WIFI_POWER_CALI_REG_OFDM24_36_MCS4_5,
    WIFI_POWER_CALI_REG_OFDM48_54_MCS6_7,
    WIFI_POWER_CALI_REG_MCS8_MCS9,
    WIFI_POWER_CALI_REG_MCS10_MCS11,

    WIFI_POWER_CALI_REG_BW20_40,
    WIFI_POWER_CALI_REG_BW80_160,
};

/***********************  struct   **********************/
typedef struct WIFI_DRV_GLOBAL_S {
    uint8_t cali_tx_power_type;
    uint16_t cali_tx_power_val[BAND_2G_CALIB_NUM];
    uint32_t cali_map_2g;
    uint16_t *cali_tx_power;
    uint16_t cali_tx_power_val_5g[BAND_5G_CALIB_NUM];
    uint32_t cali_map_5g;
    uint16_t *cali_tx_power_5g;
#ifdef WIFI_6G
    uint16_t cali_tx_power_val_6g[BAND_6G_CALIB_NUM];
    uint32_t cali_map_6g;
    uint16_t *cali_tx_power_6g;
#endif
} WIFI_DRV_GLOBAL;

typedef struct {
    uint8_t channel;
    uint8_t pwr_index;

} CH_PWR_T;

typedef struct {
    bool initialized;
    bool is_calib;
    uint8_t mcs_num;
    uint8_t ofdm_num;
    uint32_t pwr_data_2g_ofdm[WIFI_POWER_CALI_OFDM_DATA_NUM][BAND_2G_CHAN_NUM];
    uint32_t pwr_data_2g[WIFI_POWER_CALI_MCS_CCK_DATA_NUM][BAND_2G_CHAN_NUM];
    uint32_t pwr_data_5g_ofdm[WIFI_POWER_CALI_OFDM_DATA_NUM][BAND_5G_CHAN_NUM];
    uint32_t pwr_data_5g[WIFI_POWER_CALI_MCS_DATA_NUM][BAND_5G_CHAN_NUM];
    uint32_t pwr_data_6g_ofdm[WIFI_POWER_CALI_OFDM_DATA_NUM][BAND_6G_CHAN_NUM];
    uint32_t pwr_data_6g[WIFI_POWER_CALI_MCS_DATA_NUM][BAND_6G_CHAN_NUM];
    uint32_t ch_pwr_map_addr;
    uint32_t cali_tx_power_2g_addr;
    uint32_t cali_tx_power_5g_addr;
    uint32_t cali_tx_power_6g_addr;
} PWR_CALIB_T;

struct wifi_pwr_cali_reg_offset {
    uint32_t reg;
    bool low_bit;
};

struct wifi_tx_max_pwr {
    int16_t max_pwr_2g;
    int16_t max_pwr_5g;
    int16_t max_pwr_6g;
};

/***********************  extern   **********************/

/*********************** interface **********************/
extern WIFI_DRV_GLOBAL g_wfdrv;

void wifi_drv_power_table_cfg(void);

void config_tx_power(uint8_t band);

void init_digital_gain(uint16_t channel, uint16_t bandwidth, uint8_t band);

void config_dig_gain_no_signal(int mode);

void config_tx_power_share_to_lmac(void);

void wifi_get_power_cali_reg(int rate_mode, struct wifi_pwr_cali_reg_offset *reg_offset);

void wifi_drv_power_calc_one_channel(int ch_column);

/**
 * wifi_drv_cali_power_adjust_pwr - set the maximum power
 *
 * @max_pwr: maximum power, unit(0.1dbm)
 *
 * Update maximum power in all modes in signal mode
 */
void wifi_drv_cali_power_adjust_pwr(struct wifi_tx_max_pwr *max_pwr);

/**
 * wifi_drv_cali_power_recover_default_pwr - recover default power in signal mode
 */
void wifi_drv_cali_power_recover_default_pwr(void);

/**
 * wifi_drv_get_current_pwr - get current power in nonsignal mode, and signal mode todo
 *
 * @pwr: current power, unit(0.1dbm)
 *
 * @return: true if success to get, false otherwise
 */
bool wifi_drv_get_current_pwr(int16_t *pwr);

/**
 * wifi_drv_set_nonsig_pwr - set power in nonsignal mode
 *
 * @pwr: power, unit(0.1dbm)
 *
 * @return: true if success to set, false otherwise
 */
bool wifi_drv_set_nonsig_pwr(int16_t pwr);

/**
 * wifi_drv_get_signal_max_min_pwr - Obtain the maximum and minimum power of all modes,
 * and do not distinguish between 2.4G and 5G.
 *
 * @max_pwr: maximum power, unit(0.1dbm)
 * @min_pwr: minimum power, unit(0.1dbm)
 */
void wifi_drv_get_signal_max_min_pwr(int16_t *max_pwr, int16_t *min_pwr);

void wifi_drv_power_set_calib(bool calib);

PWR_CALIB_T *wifi_power_cali_get_calib_data(void);

#endif //__WIFI_DRV_POWER_H__
