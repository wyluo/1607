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
#ifndef __MEM_TEST_APP_H__
#define __MEM_TEST_APP_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

#define MEM_BOOT_CMD_ADDR   0x20000000
#define MEM_BOOT_TICK_ADDR  0x20000008
#define MEM_BOOT_CMD_DUMMY  0xDEADBEEF
#define MEM_BOOT_CRC_CHECK  0

typedef void (*mtest_app_entry_t)(void);

enum MDEV_RUN_CMD_T {
    MDEV_RUN_BOOT = 0x55,
    MDEV_RUN_ADDR = 0x56,
    MDEV_RUN_TEST = 0x57,
};

struct MDEV_BOOT_INFO_T {
    uint32_t cmd;
    uint32_t addr;
    uint32_t arg[4];
};

void mem_test_dummy_app(void);

void mem_test_boot_entry(void);

void mem_test_app_entry(void);

#ifdef __cplusplus
}
#endif

#endif
