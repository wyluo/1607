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
#ifndef __WIFI_DRV_CALI_FREQ_OFFSET_H__
#define __WIFI_DRV_CALI_FREQ_OFFSET_H__

#ifdef __cplusplus
extern "C" {
#endif

/***********************   macro   **********************/
#define WIFI_CALI_FREQ_OFFSET_MAX        0x1FF
#define WIFI_CALI_FREQ_OFFSET_MIN        0
/***********************   enum    **********************/

/***********************  struct   **********************/

/***********************  extern   **********************/

/*********************** interface **********************/
typedef void (*wifi_drv_xtal_set_callback)(int current_val);

void wifi_cali_freq_offset_enable(bool b_enable);

uint8_t wifi_cali_freq_offset_status_get(void);

void wifi_cali_freq_offset(void);

void config_freq_calib();

void wifi_drv_rf_get_default_xtal_fcap(uint16_t* default_xtal_fcap);

int wifi_drv_rf_get_xtal_fcap(uint16_t* xtal_fcap);

void wifi_drv_set_freqoffset_calib_satus(bool freqoffset_has_been_calib);

#ifdef __cplusplus
}
#endif
#endif //__WIFI_DRV_CALI_FREQ_OFFSET_H__

