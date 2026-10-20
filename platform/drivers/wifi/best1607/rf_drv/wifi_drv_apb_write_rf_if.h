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
#ifndef __WIFI_DRV_APB_WRITE_RF_IF_H__
#define __WIFI_DRV_APB_WRITE_RF_IF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "wifi_def.h"

/***********************   macro   **********************/
#ifdef WIFI_6G
#define WIFI_APB_WRITE_RF_IF_SEG_NUM       10
#else
#define WIFI_APB_WRITE_RF_IF_SEG_NUM       8
#endif
/***********************   enum    **********************/
enum WIFI_APB_WRITE_RF_IF_STATUS {
    WIFI_APB_WRITE_RF_IF_IDLE,
    WIFI_APB_WRITE_RF_IF_READY,
    WIFI_APB_WRITE_RF_IF_RUNNING,
    WIFI_APB_WRITE_RF_IF_ERROR,
};

/***********************  struct   **********************/
typedef struct WIFI_APB_WRITE_RF_IF_CH_BW_S{
    uint16_t channel;
    enum ENUM_WIFI_BAND_WIDTH bandwidth;
} WIFI_APB_WRITE_RF_IF_CH_T;

typedef struct WIFI_APB_WRITE_RF_IF_INFO_S {

    uint16_t (*rf_if_2g_src)[2];
    uint32_t *rf_if_2g_20M;

    uint16_t (*rf_if_5g_src)[2];
    uint32_t *rf_if_5g_20M;

    uint16_t (*rf_if_6g_src)[2];
    uint32_t *rf_if_6g_20M;

    uint16_t (*rf_if_diff_src)[2];
    uint32_t **rf_if_diff_20M;

    uint16_t rf_if_2g_src_row_len;
    uint16_t rf_if_5g_src_row_len;
    uint16_t rf_if_6g_src_row_len;
    uint16_t rf_if_diff_row_len;

    enum WIFI_APB_WRITE_RF_IF_STATUS rf_if_status;

} WIFI_APB_WRITE_RF_IF_INFO_T;

/***********************  extern   **********************/
extern WIFI_APB_WRITE_RF_IF_INFO_T *gp_wifi_apb_write_info;

/*********************** interface **********************/
void wifi_apb_write_rf_if_tbl_size_get(void);

void wifi_apb_write_rf_if_init(void);

#ifdef __cplusplus
}
#endif

#endif // __WIFI_DRV_APB_WRITE_RF_IF_H__