/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifndef __HOST_TRANS_I2C_H__
#define __HOST_TRANS_I2C_H__

#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>

void mst_i2c_init(void);
void mst_i2c_set_chip_addr(uint8_t addr);
void mst_i2c_setup_speed(uint32_t speed_hz);
int mst_i2c_write32(uint32_t addr, uint32_t val);
int mst_i2c_read32(uint32_t addr, uint32_t *val);
int mst_i2c_write8(uint8_t addr, uint8_t val);
int mst_i2c_read8(uint8_t addr, uint8_t *val);
int mst_i2c_read32_array(uint32_t addr, uint32_t *pbuf, uint32_t size);
int mst_i2c_write32_array(uint32_t addr, const uint32_t *pbuf, uint32_t word_size);
int i2c_device_check(uint32_t start_addr, uint32_t orign_val);

#ifdef __cplusplus
}
#endif

#endif /* __HOST_TRANS_I2C_H__*/
