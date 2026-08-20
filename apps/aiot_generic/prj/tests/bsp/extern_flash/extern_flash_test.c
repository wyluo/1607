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
#include "cmsis.h"
#include "hal_cache.h"
#include "hal_iomux.h"
#include "hal_trace.h"
#include "hal_norflash.h"
#include "cmsis_os2.h"
#include "string.h"

#ifdef EXTERN_FLASH1_TEST

static enum HAL_FLASH_ID_T flash_id = HAL_FLASH_ID_1;
uint8_t base_val = 0x55;
#define FLASH_SECTOR_SIZE   0x1000
uint8_t w_buff[FLASH_SECTOR_SIZE];
uint8_t r_buff[FLASH_SECTOR_SIZE];

static void init_ex_flash(void)
{
    int ret;
    uint8_t flash_dev_id[HAL_NORFLASH_DEVICE_ID_LEN];
    const struct HAL_NORFLASH_CONFIG_T *cfg;

    hal_cmu_set_flash0_size(HAL_FLASH0_SIZE_16M);

    hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_SYS);
    hal_cmu_flash_all_select_pll(HAL_CMU_PLL_AUD);

    hal_cmu_flash1_enable();
    hal_cmu_clock_enable(HAL_CMU_MOD_H_FLASH1);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_FLASH1);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_FLASH1);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_FLASH1);

    cfg = hal_norflash_get_init_config();
    ret = hal_norflash_open(flash_id, cfg);

    hal_norflash_get_id(flash_id, flash_dev_id, ARRAY_SIZE(flash_dev_id));
    TRACE(3,"FLASH_ID: %02X-%02X-%02X", flash_dev_id[0], flash_dev_id[1], flash_dev_id[2]);

    ASSERT(ret == 0, "Failed to open norflash: %d", ret);
}
static void ex_flash_simple_test(void)
{
    uint32_t total_size, block_size, sector_size, page_size, flashid;
    uint32_t flash_base = FLASH_NC_BASE;
    uint8_t *flash_p = (uint8_t *)flash_base;
    uint32_t flash_base1 = FLASH_NC_BASE + (1 << 24);
    uint8_t *flash_p1 = (uint8_t *)flash_base1;
    int i;
    uint32_t lock;

    lock = int_lock();

    init_ex_flash();

    flashid = 0;
    hal_norflash_get_id(flash_id, (uint8_t *)&flashid, sizeof(flashid));
    TRACE(1,"flash id: %x", flashid);

    hal_norflash_get_size(flash_id, &total_size,
                          &block_size, &sector_size, &page_size);
    TRACE(4,"flash info: total: %d KB, block: %d KB, sector: %d KB, page: %d B",
            total_size/1024, block_size/1024, sector_size/1024, page_size);

    TRACE_FLUSH();

    /*-------------flash erase -----------*/
    hal_norflash_erase(flash_id, flash_base, sector_size);
    TRACE(0, "After erase 0x%08X", flash_base);
    TRACE(0, "Dump %p", flash_p);

    /*-----------flash read -------------*/
    uint8_t *p = (uint8_t*)r_buff;
    hal_norflash_read(flash_id, flash_base, r_buff, sizeof(r_buff));

    for (i = 0; i + 16 <= 256; i += 16) {
        DUMP8("%02X ", &p[i], 16);
    }
   for(uint32_t j = 0; j < sizeof(r_buff); j++)
    {
        if(p[j] != 0xff)
        {
            TRACE(1, "%s: @0x%08x (0x%02x) != (0xff)", __func__, flash_base + j, p[j]);
            TRACE_FLUSH();
            return;
        }
    }
    TRACE_FLUSH();
    TRACE(1, "FLASH ERASE PASS");

    /*-----------flash write -------------*/
    memset(w_buff, base_val, sizeof(w_buff));
    hal_norflash_write(flash_id, flash_base, w_buff, sizeof(w_buff));
    TRACE(0, "After write 0x%08X", flash_base);
    TRACE(0, "Dump %p", flash_p);
    /*-----------flash read -------------*/
    *p = (uint8_t*)r_buff;
    hal_norflash_read(flash_id, flash_base, r_buff, sizeof(r_buff));
    for (i = 0; i + 16 <= 256; i += 16) {
        DUMP8("%02X ", &p[i], 16);
    }
   for(uint32_t j = 0; j < sizeof(w_buff); j++)
    {
        if(p[j] != w_buff[j])
        {
            TRACE(1, "%s: @0x%08x (0x%02x) != (0x%02X)", __func__, flash_base + j, p[j], w_buff[j]);
            TRACE_FLUSH();
            return;
        }
    }
    TRACE_FLUSH();
    TRACE(1, "FLASH PROGRAM PASS");

    int_unlock(lock);

    hal_cmu_simu_pass();

}

void ex_flash_test(void)
{
    TRACE(1,"%s, start", __func__);

#ifdef FPGA
    hal_cache_enable(HAL_CACHE_ID_I_CACHE);
    hal_cache_enable(HAL_CACHE_ID_D_CACHE);
    hal_cache_wrap_enable(HAL_CACHE_ID_I_CACHE);
    hal_cache_wrap_enable(HAL_CACHE_ID_D_CACHE);
    hal_cache_writebuffer_enable(HAL_CACHE_ID_D_CACHE);
    hal_cache_writeback_enable(HAL_CACHE_ID_D_CACHE);
#endif
    osDelay(2000);
    ex_flash_simple_test();
}

#endif
