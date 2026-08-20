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
#ifndef __HOST_TRANS_SPI_H__
#define __HOST_TRANS_SPI_H__

#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>

void mst_spi_init(void);
void mst_spi_deinit(void);
void mst_spi_setup_speed(uint32_t hz);
void mst_spi_set_chip_addr(uint8_t chip_addr);
int mst_spi_write32(uint32_t addr, uint32_t val);
int mst_spi_write16(uint32_t addr, uint16_t val);
int mst_spi_write8(uint32_t addr, uint8_t val);
int mst_spi_read32(uint32_t addr, uint32_t *val);
int mst_spi_read16(uint32_t addr, uint16_t *val);
int mst_spi_read8(uint32_t addr,  uint8_t *val);
int mst_spi_read32_array(uint32_t addr, uint32_t *pbuf, uint32_t size);
int mst_spi_write32_array(uint32_t addr, const uint32_t *pbuf, uint32_t word_size);


int mst_spi_rw32_test(void);

#ifdef __cplusplus
}
#endif
#endif /* __HOST_TRANS_SPI_H__*/
