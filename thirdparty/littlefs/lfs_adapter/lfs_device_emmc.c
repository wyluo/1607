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
#include "string.h"
#include "hal_trace.h"
#include "device_emmc.h"
// #include "device_sdmmc.h"
#include "lfs_device_emmc.h"
#include "lfs.h"


#define EMMC_CARD_BLOCK_SIZE_IN_BYTES  4096
#define EMMC_CARD_BLOCK_COUNT_IN_BYTES  4096
#define EMMC_CARD_READ_BLOCK_SIZE_IN_BYTES  512
#define EMMC_CARD_WRITE_BLOCK_SIZE_IN_BYTES  512


int fs_device_open()
{
    int ret = 0;

    ret = fs_device_emmc_card_open();
    TRACE(0,"FS DEVICE OPEN %d",ret);
    return ret;
}

int fs_device_close()
{
    int ret = 0;

    ret = fs_device_emmc_card_close();
    TRACE(0,"FS DEVICE OPEN %d",ret);
    return ret;
}

int fs_device_erase(const struct lfs_config *c, lfs_block_t block)
{
    int ret = 0;

    ret = fs_device_emmc_card_erase();
    return ret;
}

int fs_device_write(const struct lfs_config *c, lfs_block_t start_block, lfs_off_t off, const void *buf, lfs_size_t block_cnt)
{
    int ret = 0;
    ret = fs_device_emmc_card_write(start_block, buf, block_cnt);
    return ret;
}

int fs_device_read(const struct lfs_config *c, lfs_block_t start_block, lfs_off_t off, void *buf, lfs_size_t block_cnt)
{
    int ret = 0;

    ret = fs_device_emmc_card_read(start_block, buf, block_cnt);
    return ret;
}

unsigned int fs_device_get_block_count()
{
    unsigned int len = 0;
    
    len = fs_get_emmc_card_sector_count();
    return len;
}

unsigned int fs_device_get_block_size()
{
    unsigned int len = 0;
    
    len = fs_get_emmc_card_sector_size();
    return len;
}


int fs_device_sync(const struct lfs_config *c)
{
    return 0;
}

int lfs_emmc_card_get_read_size(void)
{
    // Minimum size of a block read. All read operations will be a
    // multiple of this value.
    return EMMC_CARD_READ_BLOCK_SIZE_IN_BYTES;
}

int lfs_emmc_card_get_prog_size(void)
{
    // Minimum size of a block program. All program operations will be a
    // multiple of this value.
    return EMMC_CARD_WRITE_BLOCK_SIZE_IN_BYTES;
}

int lfs_emmc_card_get_block_size(void)
{
    // Size of an erasable block. This does not impact ram consumption and
    // may be larger than the physical erase size. However, non-inlined files
    // take up at minimum one block. Must be a multiple of the read
    // and program sizes.
    return EMMC_CARD_BLOCK_SIZE_IN_BYTES;
}

int lfs_emmc_card_get_block_count(void)
{
    // Number of erasable blocks on the device.
    return EMMC_CARD_BLOCK_COUNT_IN_BYTES;
}

int lfs_emmc_card_get_block_cycles(void)
{
    // Number of erase cycles before littlefs evicts metadata logs and moves
    // the metadata to another block. Suggested values are in the
    // range 100-1000, with large values having better performance at the cost
    // of less consistent wear distribution.
    //
    // Set to 0 to disable block-level wear-leveling.
    return 1000;
}

int lfs_emmc_card_get_cache_size(void)
{
    // Size of block caches. Each cache buffers a portion of a block in RAM.
    // The littlefs needs a read cache, a program cache, and one additional
    // cache per file. Larger caches can improve performance by storing more
    // data and reducing the number of disk accesses. Must be a multiple of
    // the read and program sizes, and a factor of the block size.
    return 4096;
}

int lfs_emmc_card_get_lookahead_size(void)
{
    // Size of the lookahead buffer in bytes. A larger lookahead buffer
    // increases the number of blocks found during an allocation pass. The
    // lookahead buffer is stored as a compact bitmap, so each byte of RAM
    // can track 8 blocks. Must be a multiple of 8.
    return 512;
}
