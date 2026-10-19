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
#ifndef __HAL_ANALOGIF_EXT2_BEST1605_H__
#define __HAL_ANALOGIF_EXT2_BEST1605_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifdef NO_ISPI

__STATIC_FORCEINLINE int hal_analogif_ext2_open(unsigned short spi_id, unsigned short cs, unsigned short is_8bit) { return 0; }

__STATIC_FORCEINLINE int hal_analogif_ext2_close(unsigned short spi_id, unsigned short cs) { return 0; }

__STATIC_FORCEINLINE int hal_analogif_ext2_reg_write(unsigned short reg, unsigned short val) { return 0; }

__STATIC_FORCEINLINE int hal_analogif_ext2_reg_read(unsigned short reg, unsigned short *val) { *val = 0; return 0; }

#else

int hal_analogif_ext2_open(unsigned short spi_id, unsigned short cs, unsigned short is_8bit);

int hal_analogif_ext2_close(unsigned short spi_id, unsigned short cs);

int hal_analogif_ext2_reg_write(unsigned short reg, unsigned short val);

int hal_analogif_ext2_reg_read(unsigned short reg, unsigned short *val);

#endif

#ifdef __cplusplus
}
#endif

#endif

