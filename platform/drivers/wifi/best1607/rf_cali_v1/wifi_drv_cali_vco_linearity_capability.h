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
#ifndef __WIFI_DRV_CALI_VCO_LINEARITY_CAPABILITY_H__
#define __WIFI_DRV_CALI_VCO_LINEARITY_CAPABILITY_H__

#ifdef __cplusplus
extern "C" {
#endif

/***********************   macro   **********************/

/***********************   enum    **********************/

/***********************  struct   **********************/

/***********************  extern   **********************/
extern const uint16_t g_wifi_drv_cali_vco_linearity_common_2g_cfg[][4];
extern const uint16_t g_wifi_drv_cali_vco_linearity_2g_sec_cfg[8];
extern const uint16_t g_wifi_drv_cali_vco_linearity_2g_sec_val[][8];

extern const uint16_t g_wifi_drv_cali_vco_linearity_common_5g_cfg[][4];
extern const uint16_t g_wifi_drv_cali_vco_linearity_5g_sec_cfg[][8];
extern const uint16_t g_wifi_drv_cali_vco_linearity_5g_sec_val[][8];

#ifdef WIFI_6G
extern const uint16_t g_wifi_drv_cali_vco_linearity_common_6g_cfg[][4];
extern const uint16_t g_wifi_drv_cali_vco_linearity_6g_sec_cfg[][8];
extern const uint16_t g_wifi_drv_cali_vco_linearity_6g_sec_val[][8];
#endif

/*********************** interface **********************/
uint16_t wifi_rf_get_vco_linearity_common_2g_rows(void);

uint16_t wifi_rf_get_vco_linearity_common_5g_rows(void);

#ifdef WIFI_6G
uint16_t wifi_rf_get_vco_linearity_common_6g_rows(void);
#endif

#ifdef __cplusplus
}
#endif
#endif //__WIFI_DRV_CALI_VCO_LINEARITY_CAPABILITY_H__
