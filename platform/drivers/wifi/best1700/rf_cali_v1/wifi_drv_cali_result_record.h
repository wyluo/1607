/***************************************************************************
 *
 * Copyright 2025 BES.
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
#ifndef __WIFI_DRV_CALI_RESULT_RECORD_H__
#define __WIFI_DRV_CALI_RESULT_RECORD_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "wifi_rf_test_def.h"
/***********************   macro   **********************/

/***********************   enum    **********************/

/***********************  struct   **********************/
#if WIFI_POWER_ON_CALI_DPD
typedef struct DPD_2G_CALI_DATA_S
{
    uint32_t dpd_cali_val_table[256];
} DPD_2G_CALI_DATA_T;

typedef struct WIFI2G_CALI_RESULT_S
{
    uint16_t tx_gain1_val[6]; //0x3ef~0x3f4
    uint16_t tx_gain2_val[6]; //0x1001~0x1006
    uint16_t tx_gain5_val[6]; //0x1060~0x1065
    uint32_t dc_cali_val[6];  //6(L5~L0: 0x72c034dc ~ 0x72c034c8)
    uint32_t iq_cali_val[6];  //6(L5~L0: 0x72c034c4 ~ 0x72c034b0)
    DPD_2G_CALI_DATA_T dpd_cali_val;
} WIFI2G_CALI_RESULT_T;
typedef struct WIFI5G_CALI_RESULT_S
{
    uint16_t tx_gain1_val[6]; //0x3ef~0x3f4
    uint16_t tx_gain2_val[6]; //0x1001~0x1006
    uint16_t tx_gain5_val[6]; //0x1060~0x1065
    uint32_t dc_cali_val[6];  //6(L5~L0: 0x72c034dc ~ 0x72c034c8)
    uint32_t iq_cali_val[6];  //6(L5~L0: 0x72c034c4 ~ 0x72c034b0)
} WIFI5G_CALI_RESULT_T;

#define WIFI2G_CALI_CH_NUM                        3 // cali channel 1 7 13
#define WIFI5G_CALI_CH_NUM                        4 // cali channel 36 100 140 161

typedef struct {
    uint32_t crc32;
    WIFI2G_CALI_RESULT_T wifi2g_cali_ch_result[WIFI2G_CALI_CH_NUM];
    WIFI5G_CALI_RESULT_T wifi5g_cali_ch_result[WIFI5G_CALI_CH_NUM];
} WIFI_CALI_CH_RESULT_T;

#endif //WIFI_POWER_ON_CALI_DPD
/***********************  extern   **********************/
extern uint8_t g_invalid_ch_2g;
extern uint8_t g_invalid_ch_5g;

/*********************** interface **********************/
#if WIFI_RF_RECORD_COMPRESION_DATA
void wifi_cali_compresion_result_enable(void);

void wifi_cali_reocrd_compresion_data(uint16_t channel);
#endif //WIFI_RF_RECORD_COMPRESION_DATA

#if WIFI_RF_RECORD_STEP3_DATA
#if (WIFI_RF_RECORD_STEP3_DATA == 2)
void wifi_cali_dpd_dc_iq_result_enable(uint16_t channel);
#endif

void wifi_cali_reocrd_step3_data(uint16_t channel);

void wifi_cali_write_dpd_tbl(uint16_t channel, uint16_t data_index);

void wifi_cali_write_step3_data(uint16_t channel, uint16_t data_index);

void wifi_cali_reset_step3_data(void);

int wifi_cali_judge_skip_step3(uint16_t channel);
#endif //WIFI_RF_RECORD_STEP3_DATA

#if WIFI_POWER_ON_CALI_DPD
int wifi_cali_all_ch_result_crc_check(void);

void wifi_cali_all_ch_result_crc_update(void);

WIFI_CALI_CH_RESULT_T * wifi_get_all_ch_cali_data_addr(void);

void wifi_set_all_ch_cali_data_addr(WIFI_CALI_CH_RESULT_T * wifi_cali_data_addr_p);

uint16_t wifi_cali_all_ch_get_cali_channel(uint16_t channel);

int wifi_cali_all_ch_get_cali_idx(uint16_t channel);

#if WIFI_BAND_5G_ONLY != __WIFI_BAND__
void wifi2g_cali_store_step3_calib_val(uint16_t channel);

int8_t wifi2g_cali_recover_step3_calib_val(uint16_t channel);
#endif

#if WIFI_BAND_2G_ONLY != __WIFI_BAND__
void wifi5g_cali_store_step3_calib_val(uint16_t channel);

int8_t wifi5g_cali_recover_step3_calib_val(uint16_t channel);
#endif

void wifi_cali_all_ch_store_step3_calib_val(uint16_t channel);

int8_t wifi_cali_all_ch_recover_step3_calib_val(uint16_t channel);

void wifi_cali_all_ch_step3();
#endif //WIFI_POWER_ON_CALI_DPD

#ifdef __cplusplus
}
#endif

#endif //__WIFI_DRV_RESULT_RECORD_H__