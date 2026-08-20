/***************************************************************************
 *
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
 *
 ****************************************************************************/
#ifndef __NORFLASH_TEST_H__
#define __NORFLASH_TEST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_cmu.h"

enum FLASH_TEST_OP_FLAG_T {
    FLASH_TEST_OP_CHIP_ERASE       = (1<<0),
    FLASH_TEST_OP_BLOCK_ERASE      = (1<<1),
    FLASH_TEST_OP_SECTOR_ERASE     = (1<<2),
    FLASH_TEST_OP_FINAL_CHIP_ERASE = (1<<3),
    FLASH_TEST_OP_CHECK_FF         = (1<<4),
    FLASH_TEST_OP_CHECK_DATA       = (1<<5),
    FLASH_TEST_OP_SHOW_PATT        = (1<<6), //show pattern data
    FLASH_TEST_OP_SHOW_PAGE_DATA   = (1<<7), //show 1 page data,   op_val=offset addr
    FLASH_TEST_OP_SHOW_SECTOR_DATA = (1<<8), //show 1 sector data, op_val=offset addr
    FLASH_TEST_OP_SHOW_BLOCK_DATA  = (1<<9), //show 1 block data,  op_val=offset addr
    FLASH_TEST_OP_SHOW_CHIP_DATA   = (1<<10),//show whole data,    op_val=offset addr
    FLASH_TEST_OP_WRITE_PATT0      = (1<<11),
    FLASH_TEST_OP_WRITE_PATT1      = (1<<12),
    FLASH_TEST_OP_WRITE_PATT2      = (1<<13),
    FLASH_TEST_OP_WRITE_PATT3      = (1<<14),
    FLASH_TEST_OP_WRITE_PATT4      = (1<<15),
    FLASH_TEST_OP_WRITE_PATT5      = (1<<16),
};

#define FLASH_TEST_PATT1_VAL 0x5A5A5A5A
#define FLASH_TEST_PATT2_VAL 0xA5A5A5A5
#define FLASH_TEST_DEF_PATT  0x5A5A5A5A

#define FLASH_TEST_OP_WRITE_DATA ( \
            FLASH_TEST_OP_WRITE_PATT0 \
            | FLASH_TEST_OP_WRITE_PATT1 \
            | FLASH_TEST_OP_WRITE_PATT2 \
            | FLASH_TEST_OP_WRITE_PATT3 \
            | FLASH_TEST_OP_WRITE_PATT4 \
            | FLASH_TEST_OP_WRITE_PATT5 \
            | 0)

#define FLASH_TEST_OP_SHOW_DATA ( \
            FLASH_TEST_OP_SHOW_PAGE_DATA \
            | FLASH_TEST_OP_SHOW_SECTOR_DATA \
            | FLASH_TEST_OP_SHOW_BLOCK_DATA \
            | FLASH_TEST_OP_SHOW_CHIP_DATA)



#ifdef FLASH_DUAL_CHIP
#define FLASH_SECTOR_SIZE (4096*2)
#define FLASH_PAGE_SIZE 0x200
#define FLASH_BLOCK_SIZE (32*1024*2)
#else
#define FLASH_SECTOR_SIZE (4096)
#define FLASH_PAGE_SIZE 0x100
#define FLASH_BLOCK_SIZE (32*1024)
#endif

enum FLASH_PART_READ_MODE_T {
    FLASH_PART_READ_MODE_NULL,
    FLASH_PART_READ_MODE_4KB_AT_128KB,
    FLASH_PART_READ_MODE_64KB_AT_128KB,
    FLASH_PART_READ_MODE_128KB_AT_1MB,
    FLASH_PART_READ_MODE_128KB_AT_4MB,
    FLASH_PART_READ_MODE_4MB_AND_4KB_AT_128KB,
    FLASH_PART_READ_MODE_8MB_AND_4KB_AT_128KB,
    FLASH_PART_READ_MODE_64KB,
    FLASH_PART_READ_MODE_4KB_AT_64KB_TAIL_4MB,
};

enum FLASH_STATE_T {
    FLASH_STATE_NEED_ERASE,
    FLASH_STATE_NEED_PART_ERASE,
    FLASH_STATE_NEED_READ_AFTER_CE,
    FLASH_STATE_NEED_PART_READ,
    FLASH_STATE_NEED_SCRATCH,
    FLASH_STATE_NEED_FULL_CHIP_SCRATCH,
    FLASH_STATE_NEED_FULL_CHIP_SW_SCRATCH,
    FLASH_STATE_ERASE_DONE,
    FLASH_STATE_READ_DONE,
};

typedef struct {
    uint32_t base_addr;
    enum HAL_FLASH_ID_T drv_id;
    uint8_t  dev_id[4];
#ifdef FLASH_DUAL_CHIP
    uint8_t  dev_id1[4];
#endif
    uint32_t total_size;
    uint32_t block_size;
    uint32_t sector_size;
    uint32_t page_size;
} flash_base_info_t;

int norflash_simple_test(void *arguments);

int norflash_test(void *arguments);

#ifdef __cplusplus
}
#endif

#endif
