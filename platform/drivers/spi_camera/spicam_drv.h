/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef __SPICAM_DRV_H__
#define __SPICAM_DRV_H__

#include "plat_types.h"
#include "hal_i2c.h"
#include "hal_spicam.h"

#ifdef __cplusplus
extern "C"
{
#endif

struct CAM_REG_T
{
    uint8_t RegByteNum; // Register Address Len
    uint8_t Addr_H;     // Register Address
    uint8_t Addr_L;     // Register Address
    uint8_t Data;       // Register Data
    uint8_t Wait;       // Time to wait after write
};

struct CAMERA_I2C_DEV
{
    const char *name;
    enum HAL_I2C_ID_T bus;
    uint32_t dev_addr; // device address
    int speed;
    struct CAM_REG_T *camera_init;
    struct CAM_REG_T *camera_deinit;
};

int spicam_init(enum HAL_SPICAM_ID_T id, struct HAL_SPICAM_CTRL_T *ctrl);

int spicam_deinit(enum HAL_SPICAM_ID_T id);

struct CAMERA_I2C_DEV *get_current_camera_dev(void);

void get_spicam_cfg(const struct CAM_REG_T *RegList, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif //__SPICAM_DRV_H__
