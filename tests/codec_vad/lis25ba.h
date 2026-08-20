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
#ifndef __LIS25BA_H__
#define __LIS25BA_H__

#ifdef __cplusplus
extern "C" {
#endif

enum LIS25_WCLK_T
{
    LIS25_WCLK_8K,
    LIS25_WCLK_16K,
    LIS25_WCLK_32K,
};

enum LIS25_MAPPING_T
{
    LIS25_MAPPING_012,
    LIS25_MAPPING_456,
};

enum LIS25_DATA_VALID_T
{
    LIS25_DATA_VALID_RISE,
    LIS25_DATA_VALID_FALLING,
};

enum LIS25_DELAYED_T
{
    LIS25_DELAYED_DISABLE,
    LIS25_DELAYED_ENABLE,
};

enum LIS25_TDM_ENABLE
{
    LIS25_TDM_OFF,
    LIS25_TDM_ON,
};

struct LIST25_CONFIG_T
{
    bool ord_auto_enbale;
    bool interp_bypass;
    bool x;
    bool y;
    bool z;
    enum LIS25_WCLK_T wclk;
    enum LIS25_MAPPING_T mapp;
    enum LIS25_DATA_VALID_T data_valid;
    enum LIS25_DELAYED_T delayed;
};

int32_t lis25ba_open(void);
int32_t lis25ba_setup(struct LIST25_CONFIG_T *cfg);
int32_t lis25ba_start(void);
int32_t lis25ba_stop(void);
int32_t lis25ba_get_chip_id(uint8_t *chip_id);

#ifdef __cplusplus
}
#endif

#endif // __LIS25BA_H__
