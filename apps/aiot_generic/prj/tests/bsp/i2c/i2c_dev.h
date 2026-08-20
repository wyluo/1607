/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __I2C_DEV_H__
#define __I2C_DEV_H__

#include "hal_i2c.h"
#include <stdint.h>

// #define CONFIG_I2C_HW
//#define CONFIG_I2C_SW

#ifdef CONFIG_I2C_HW
struct i2c_dev {
    const char *name;
    uint32_t addr;
    enum HAL_I2C_ID_T bus;
    struct HAL_I2C_CONFIG_T cfg;
    int inited;
};

int i2c_init(struct i2c_dev *dev);

void i2c_deinit(struct i2c_dev *dev);

uint32_t i2c_write(struct i2c_dev *dev, const uint8_t *txbuf, uint16_t txlen);

uint32_t i2c_read(struct i2c_dev *dev, uint8_t *rxbuf, uint16_t rxlen);
#endif

#endif /* __I2C_DEV_H__ */
