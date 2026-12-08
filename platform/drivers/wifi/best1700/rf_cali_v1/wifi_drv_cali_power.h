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

/***********************   macro   **********************/
#define DEFALT_11B_DIG_GAIN           0x420
#define DEFALT_DIG_GAIN               0x420

#define BAND_2G_CALIB_NUM             14
#define BAND_5G_CALIB_NUM             13
#define RF_INVALID_FREQ               0
#define RF_INVALID_CH                 255
#define BAND_2G_CHAN_NUM              14
#define BAND_5G_CHAN_NUM              25
#define WIFI_CALI_POWER_TABLE_COL_NUM (BAND_2G_CHAN_NUM + BAND_5G_CHAN_NUM)
#define WIFI_CALI_POWER_MCS_NUM       8
#define WIFI_CALI_POWER_RATE_NUM      12
#define WIFI_CALI_POWER_TABLE_ROW_NUM WIFI_CALI_POWER_RATE_NUM
#define CH_PWR_MAP_NUM                WIFI_CALI_POWER_TABLE_COL_NUM

#define WIFI_POWER_CALI_MAX_VAL       0x1FFF

#define WIFI_POWER_CALI_REG_BASE      0x72C03F54
#define WIFI_POWER_CALI_REG_MASK      0x3FFFFFF
#define WIFI_POWER_CALI_OFDM_REG_BASE 0x72C03F54
#define WIFI_POWER_CALI_VALUE_REG     0x72C0301C

#define WIFI_POWER_CALI_REG_READ(b) HW_READ_REG(b)
#define WIFI_POWER_CALI_REG_WRITE(b, v) HW_WRITE_REG(b, v)

#define WIFI_POWER_CALI_2G4_FACTORY_PWR 140 /* unit(0.1dbm) */
#define WIFI_POWER_CALI_5G_FACTORY_PWR  120 /* unit(0.1dbm) */

/***********************   enum    **********************/

enum wifi_power_cali_reg_t {
    WIFI_POWER_CALI_REG_CCK_1_2 = 0,
    WIFI_POWER_CALI_REG_CCK_5_11,
    WIFI_POWER_CALI_REG_OFDM6_9_MCS0_1,
    WIFI_POWER_CALI_REG_OFDM12_18_MCS2_3,
    WIFI_POWER_CALI_REG_OFDM24_36_MCS4_5,
    WIFI_POWER_CALI_REG_OFDM48_54_MCS6_7,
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
} WIFI_DRV_GLOBAL;

typedef struct {
    uint8_t channel;
    uint8_t pwr_index;

} CH_PWR_T;

typedef struct {
    bool initialized;
    bool is_calib;
    uint32_t pwr_data_2g[WIFI_CALI_POWER_RATE_NUM][BAND_2G_CHAN_NUM];
    uint32_t pwr_data_5g[WIFI_CALI_POWER_MCS_NUM][BAND_5G_CHAN_NUM];
    CH_PWR_T ch_pwr_map[CH_PWR_MAP_NUM];
    uint16_t factory_power_2g[BAND_2G_CALIB_NUM];
    uint16_t factory_power_5g[BAND_5G_CALIB_NUM];
} PWR_CALIB_T;

struct wifi_pwr_cali_reg_offset {
    uint32_t reg;
    bool low_bit;
};

/***********************  extern   **********************/

/*********************** interface **********************/
extern WIFI_DRV_GLOBAL g_wfdrv;

void config_tx_power(uint8_t band);

void init_digital_gain(uint16_t channel, uint16_t bandwidth);

void config_dig_gain_no_signal(int mode);

void config_tx_power_share_to_lmac(void);

void wifi_get_power_cali_reg(int rate_mode, struct wifi_pwr_cali_reg_offset *reg_offset);

void wifi_drv_power_calc_one_channel(int ch_column);

void wifi_drv_power_set_calib(bool calib);

int wifi_drv_power_table_update(uint8_t *data, uint16_t offset, uint16_t size, bool last,
                                uint16_t rate_num, uint16_t chan_num);

#endif //__WIFI_DRV_POWER_H__
