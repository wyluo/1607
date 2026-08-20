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
#include "plat_types.h"
#include "imu_i2c_def.h"
#include "isp_input_api.h"

static IMU_I2C_HANDLER handler = NULL;

int imu_i2c_init(IMU_I2C_HANDLER _handler)
{
    handler = _handler;
    return 0;
}