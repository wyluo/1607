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
#ifndef __APSRAM_DRV_H__
#define __APSRAM_DRV_H__

#include "hal_apsram.h"
#include "psram_debug.h"

#if defined(APSRAM1_MULTI_HOST) && defined(CHIP_AS_SUBSYS)
#define APSRAM_DEVICE_VAR_LOC SRAM_DATA_LOC
#else
#define APSRAM_DEVICE_VAR_LOC const BOOT_RODATA_FLASH_LOC
#endif

extern struct APSRAM_DEVICE_CFG_T apsram_device_64a_cfg;
APSRAM_DEVICE_VAR_ATTR extern struct APSRAM_DEVICE_TIMING_T apsram_64a_timing;
APSRAM_DEVICE_VAR_ATTR extern struct APSRAM_MR_T apsram_64a_mr;
extern struct APSRAM_DEVICE_CFG_T apsram_device_64b_cfg;
APSRAM_DEVICE_VAR_ATTR extern struct APSRAM_DEVICE_TIMING_T apsram_64b_timing;
APSRAM_DEVICE_VAR_ATTR extern struct APSRAM_MR_T apsram_64b_mr;
extern struct APSRAM_CTRL_CFG_T apsram_ctrl_cfg;

void apsram_struct_init(struct APSRAM_CONFIG_T *apsram_cfg);
int apsram_data_bus_init(struct APSRAM_CONFIG_T *apsram_cfg);
void apsram_calib(enum HAL_APSRAM_ID_T id, struct APSRAM_CONFIG_T *apsram_cfg);
void apsram_device_check(struct APSRAM_CONFIG_T *apsram_cfg);

#endif /* __APSRAM_DRV_H__ */
