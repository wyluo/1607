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
#ifndef __WIFI_DRV_CALI_VCO_LINEARITY_H__
#define __WIFI_DRV_CALI_VCO_LINEARITY_H__

#ifdef __cplusplus
extern "C" {
#endif


/***********************   macro   **********************/
#define WIFI_VCO_LINEARITY_RES_NUM   24 // 5g or 6g
/***********************   enum    **********************/
typedef enum WIFI_VCO_LINEARITY_CALI_SEC_E{
    WIFI_VCO_LINEARITY_CALI_SEC_HEAD = 0,
    WIFI_VCO_LINEARITY_CALI_SEC_TAIL = 1,
} WIFI_VCO_LINEARITY_CALI_SEC;

/***********************  struct   **********************/
typedef struct WIFI_VCO_LINEARITY_CALI_RESULT_S
{
    uint16_t cnt_lo_high;
    uint8_t cnt_lo_low :1;
    uint16_t cnt_hi_high;
    uint8_t cnt_hi_low :1;
    uint16_t cal_k_region;
} WIFI_VCO_LINEARITY_CALI_RESULT_T;

typedef struct WIFI_VCO_LINEARITY_CALI_WRITE_RESULT_REG_S
{
    uint16_t linear_cal_pllcnt_1;
    uint16_t linear_cal_pllcnt_2;
    uint16_t linear_cal_k_region;
} WIFI_VCO_LINEARITY_CALI_WRITE_RESULT_REG_T;

typedef struct WIFI_VCO_LINEARITY_CALI_INFO_S
{
    enum ENUM_WIFI_BAND sdm_band;
    WIFI_VCO_LINEARITY_CALI_RESULT_T result;
    WIFI_VCO_LINEARITY_CALI_WRITE_RESULT_REG_T addr;
} WIFI_VCO_LINEARITY_CALI_INFO_T;

typedef struct WIFI_VCO_LINEARITY_RST_S {
    uint16_t vco_linearity_rst_5g[WIFI_VCO_LINEARITY_RES_NUM][2];
    uint16_t vco_linearity_rst_6g[WIFI_VCO_LINEARITY_RES_NUM][2];
} WIFI_VCO_LINEARITY_RST_T;
/***********************  extern   **********************/

/*********************** interface **********************/
void wifi_drv_cali_vco_linearity(void);

void wifi_drv_cali_vco_linearity_result_resume_2g(void);

void wifi_drv_cali_vco_linearity_get_result(WIFI_VCO_LINEARITY_CALI_INFO_T *wifi_vco_linearity,
                                            WIFI_VCO_LINEARITY_CALI_SEC is_hi_lo, uint16_t sec_index);

void wifi_drv_cali_vco_linearity_result_record(enum ENUM_WIFI_BAND band);

#ifdef __cplusplus
}
#endif
#endif //__WIFI_DRV_CALI_VCO_LINEARITY_H__
