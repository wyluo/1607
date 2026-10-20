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
#define WIFI_POWER_ON_CALI_2G_CH_NUM 3

#define WIFI_POWER_ON_CALI_5G_CH_NUM 5

#define WIFI_POWER_ON_CALI_6G_CH_NUM 2

#define WIFI_POWER_ON_CALI_5G_6G_CH_NUM         (WIFI_POWER_ON_CALI_5G_CH_NUM + WIFI_POWER_ON_CALI_6G_CH_NUM)

/***********************   enum    **********************/

/***********************  struct   **********************/
// 5G and 6G are both stored in the 5G data structure
typedef struct POWER_ON_WIFI_DPD_CALI_DATA_S
{
    uint32_t crc32;

    //record 2g dpd,dc,iq data
    uint16_t ch_2g[WIFI_POWER_ON_CALI_2G_CH_NUM][2];               //2(0:en; 1:ch)
    int32_t  temperature_2g[WIFI_POWER_ON_CALI_2G_CH_NUM];
    uint16_t dpd_compresion_2g[WIFI_POWER_ON_CALI_2G_CH_NUM][6];   //0x027a~0x027f
    uint16_t dpd_att_table_2g[WIFI_POWER_ON_CALI_2G_CH_NUM][6];    //0x0282~0x0287
    uint32_t dpd_tbl_2g[WIFI_POWER_ON_CALI_2G_CH_NUM][256];        //256(0x72c03700 ~ 0x72c03afc)
    uint32_t dc_2g[WIFI_POWER_ON_CALI_2G_CH_NUM][6];               //6(L5~L0: 0x72c034dc ~ 0x72c034c8)
    uint32_t iq_2g[WIFI_POWER_ON_CALI_2G_CH_NUM][6];               //6(L5~L0: 0x72c034c4 ~ 0x72c034b0)
    //record 5g dpd,dc,iq data
    uint16_t ch_5g[WIFI_POWER_ON_CALI_5G_6G_CH_NUM][2];             //2(0:en; 1:ch)
    int32_t  temperature_5g[WIFI_POWER_ON_CALI_5G_6G_CH_NUM];
    uint16_t dpd_compresion_5g[WIFI_POWER_ON_CALI_5G_6G_CH_NUM][6]; //0x0253~0x0258
    uint16_t dpd_att_table_5g[WIFI_POWER_ON_CALI_5G_6G_CH_NUM][6];  //0x025b~0x0260
    uint32_t dpd_tbl_5g[WIFI_POWER_ON_CALI_5G_6G_CH_NUM][256];      //256(0x72c03700 ~ 0x72c03afc)
    uint32_t dc_5g[WIFI_POWER_ON_CALI_5G_6G_CH_NUM][6];             //6(L5~L0: 0x72c034dc ~ 0x72c034c8)
    uint32_t iq_5g[WIFI_POWER_ON_CALI_5G_6G_CH_NUM][6];             //6(L5~L0: 0x72c034c4 ~ 0x72c034b0)

} POWER_ON_WIFI_DPD_CALI_DATA_T;
/***********************  extern   **********************/

extern POWER_ON_WIFI_DPD_CALI_DATA_T g_wf_power_on_dpd_cali_mem;
extern POWER_ON_WIFI_DPD_CALI_DATA_T *g_wf_power_on_dpd_cali;
/*********************** interface **********************/
int wifi_cali_judge_skip_step3(uint16_t channel);

void wifi_cali_reocrd_step3_data(uint16_t channel);

void wifi_cali_reset_step3_data(void);

int wifi_power_on_cali_dpd_judge_skip_step3(uint16_t channel, uint8_t band);

void wifi_power_on_cali_dpd_record_result(uint16_t channel, uint8_t band);

void wifi_power_on_cali_dac_res_resume_tmprtr(uint16_t cali_channel, uint8_t band, uint16_t loop);

void wifi_power_on_cali_dpd(void);

int wifi_power_on_cali_dpd_result_crc_check(void);

void wifi_power_on_cali_dpd_crc_update(void);

void wifi_cali_dpd_dc_iq_result_enable(void);

uint16_t wifi_power_on_cali_dpd_get_cali_channel(uint16_t channel, uint8_t band);

#ifdef __cplusplus
}
#endif

#endif //__WIFI_DRV_RESULT_RECORD_H__