/***************************************************************************
 * Copyright 2015-2022 BES.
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
 ***************************************************************************/
#ifndef __FS_DEVICE_H__
#define __FS_DEVICE_H__
#ifdef __cplusplus
extern "C"
{
#endif
#include "lfs.h"

int fs_device_open();

int fs_device_close();

int fs_device_erase(const struct lfs_config *c, lfs_block_t block);

int fs_device_write(const struct lfs_config *c, lfs_block_t start_block, lfs_off_t off, const void *buf, lfs_size_t block_cnt);

int fs_device_read(const struct lfs_config *c, lfs_block_t start_block, lfs_off_t off, void *buf, lfs_size_t block_cnt);

unsigned int fs_device_get_block_count();

unsigned int fs_device_get_block_size();

int fs_device_sync(const struct lfs_config *c);

int lfs_emmc_card_get_read_size(void);
int lfs_emmc_card_get_prog_size(void);
int lfs_emmc_card_get_block_size(void);
int lfs_emmc_card_get_block_count(void);
int lfs_emmc_card_get_block_cycles(void);
int lfs_emmc_card_get_cache_size(void);
int lfs_emmc_card_get_lookahead_size(void);

#ifdef __cplusplus
}
#endif

#endif /* __FS_DEVICE_H__ */