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
#include "hal_norflash.h"
#include "hal_sysfreq.h"
#include "hal_cmu.h"
#include "hal_trace.h"

#define FLASH_WRITE_SIZE                (1024 * 32)
//#define FLASH_BIN_LOAD_CHECK

extern uint32_t __flash_test_bin_start_flash[];
extern uint32_t __flash_test_bin_end_flash[];

static void mtest_flash_bin_download(void)
{
    uint8_t *src = (uint8_t *)__flash_test_bin_start_flash;
    uint8_t flash_id[HAL_NORFLASH_DEVICE_ID_LEN];
    uint32_t byte_size = (uint32_t)__flash_test_bin_end_flash - (uint32_t)__flash_test_bin_start_flash;

    hal_norflash_init(HAL_FLASH_ID_0);
    hal_norflash_get_id(HAL_FLASH_ID_0, flash_id, ARRAY_SIZE(flash_id));

    TR_INFO(0, "FLASH_ID: %02X-%02X-%02X", flash_id[0], flash_id[1], flash_id[2]);
    TR_INFO(0, "alive :%p, %p size:%d", __flash_test_bin_start_flash, __flash_test_bin_end_flash,
        __flash_test_bin_end_flash - __flash_test_bin_start_flash);

    for (uint32_t i = 0; i < byte_size; i += FLASH_WRITE_SIZE) {
        hal_norflash_erase(HAL_FLASH_ID_0, FLASH_NC_BASE + i, FLASH_WRITE_SIZE);
        hal_norflash_write(HAL_FLASH_ID_0, FLASH_NC_BASE + i, src + i,
                           (byte_size - i) > FLASH_WRITE_SIZE ? FLASH_WRITE_SIZE : byte_size - i);
    }
}

#ifdef FLASH_BIN_LOAD_CHECK
static void mtest_flash_bin_check(void)
{
    uint32_t *dst, *src;
    uint32_t error_cnt = 0;

    for (dst = __flash_test_bin_start_flash, src = (uint32_t *)FLASH_NC_BASE;
            dst < __flash_test_bin_end_flash;
            dst++, src++) {
        if (*dst != *src) {
            error_cnt++;
            TR_INFO(0, "FLASH ERR %p/%p %08x/%08x", dst, src, *dst, *src);
        }
    }

    if (error_cnt) {
        TR_INFO(0, "error_cnt=%d", error_cnt);
    }
}
#endif

void mtest_load_flash_bin_test(void)
{
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_104M);
    mtest_flash_bin_download();
#ifdef FLASH_BIN_LOAD_CHECK
    mtest_flash_bin_check();
#endif
    hal_cmu_sys_reboot();
    hal_cmu_simu_set_val(0xfffffff0);
    while(1) {}
}
