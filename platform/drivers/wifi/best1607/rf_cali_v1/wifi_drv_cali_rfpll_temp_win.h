/***************************************************************************
 *
 * Copyright 2026 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef __WIFI_DRV_CALI_RFPLL_TEMP_WIN_H__
#define __WIFI_DRV_CALI_RFPLL_TEMP_WIN_H__

#include "wifi_drv.h"

#ifdef __cplusplus
extern "C" {
#endif

/***********************   macro   **********************/
#define WIFI_DRV_CALI_RFPLL_TEMP_WIN_CAPBANK_SMP_LEN   5
/***********************   enum    **********************/
typedef enum WIFI_DRV_CALI_RFPLL_TEMP_WIN_TIME_E {
    WIFI_DRV_CALI_RFPLL_TEMP_WIN_FIRST = 0,
    WIFI_DRV_CALI_RFPLL_TEMP_WIN_SECOND = 1,
    WIFI_DRV_CALI_RFPLL_TEMP_WIN_TAIL,
} WIFI_DRV_CALI_RFPLL_TEMP_WIN_TIME;
/***********************  struct   **********************/
typedef struct WIFI_DRV_CALI_RFPLL_TEMP_WIN_CFG_S {
    uint8_t wifi_rfpll_temp_winr;
    uint8_t wifi_rfpll_temp_winc;
} WIFI_DRV_CALI_RFPLL_TEMP_WIN_CFG_T;


/***********************  extern   **********************/

/*********************** interface **********************/
void wifi_drv_cali_rfpll_temp_win(void);

void wifi_drv_cali_rfpll_temp_win_write_result(void);

#ifdef __cplusplus
}
#endif
#endif //__WIFI_DRV_CALI_RFPLL_TEMP_WIN_H__
