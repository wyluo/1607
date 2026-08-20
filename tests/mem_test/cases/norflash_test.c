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
#ifdef NORFLASH_TEST
#include <string.h>
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_cache.h"
#include "hal_norflash.h"
#include "hal_norflaship.h"
#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "norflash_drv.h"
#include "norflash_td.h"
#include "norflash_test.h"
#include "mem_test.h"
#ifdef NORFLASH_RAND_ACCESS_TEST
#include "stdlib.h"
#endif

static enum HAL_FLASH_ID_T nf_id = HAL_FLASH_ID_0;
static uint32_t nf_base = FLASH_NC_BASE;
static uint32_t nf_tsize = 0;
static uint32_t nf_bsize = 0;
static uint32_t nf_ssize = 0;
static uint32_t nf_psize = 0;
static uint8_t flash_id[4];
#ifdef FLASH_DUAL_CHIP
static uint8_t flash_id1[4];
#endif
static uint32_t write_buffer[FLASH_PAGE_SIZE / 4];
static uint32_t chk_addr;
static uint32_t chk_val;
static uint32_t exp_val;

static POSSIBLY_UNUSED uint32_t flash_read_mode =
#if defined(NORFLASH_CHIP_ERASE_PART_READ_TEST) && defined(NORFLASH_PART_READ_MODE)
    NORFLASH_PART_READ_MODE;
#else
    FLASH_PART_READ_MODE_64KB;
#endif

static uint32_t flash_state = 0;

#define FLASH_STATE_RST()      {flash_state = 0;}
#define FLASH_STATE_SET(state) {flash_state |= (1<<(state));}
#define FLASH_STATE_CLR(state) {flash_state &= ~(1<<(state));}
#define FLASH_STATE_GET(state) (flash_state & (1<<(state)))

#define GD25Q32C_CMD_SFDP (0x5A)
#define SFDP_REG_SIGN     (0x00000000)
#define SFDP_REG_GRANU    (0x00300000)
#define SFDP_REG_XM_CP    (0x000000FC)
#define SFDP_REG_SIGN_VAL (0x50444653)

#define FLASH_NUM FLASH_DEV_QTY

static POSSIBLY_UNUSED uint32_t g_calc_time = 0;
#define FLASH_CALC_TIME_START() {g_calc_time = hal_sys_timer_get();}
#define FLASH_CALC_TIME_END()  {TRACE(1, "cost time:%d ms\n", \
    TICKS_TO_MS(hal_sys_timer_get() - g_calc_time));}

#define FLASH_DELAY_TIME_US(us) {hal_sys_timer_delay(US_TO_TICKS(us));}

static flash_base_info_t flash_info[FLASH_NUM];

static POSSIBLY_UNUSED uint32_t flash_test_buff[FLASH_SECTOR_SIZE/4];

static const uint32_t flash_base_list[][2] = {
    {HAL_FLASH_ID_0, FLASH_NC_BASE},
#ifdef FLASH1_CTRL_BASE
    {HAL_FLASH_ID_1, FLASH1_NC_BASE},
#endif
#ifdef FLASH2_CTRL_BASE
    {HAL_FLASH_ID_2, FLASH2_NC_BASE},
#endif
};

static void norflash_dump_info(flash_base_info_t *p)
{
    TRACE(0, "NORFLASH_DUMP_INFO:");
    TRACE(0, "flash id   : %x-%x-%x", p->dev_id[0], p->dev_id[1], p->dev_id[2]);
#ifdef FLASH_DUAL_CHIP
    TRACE(0, "dual flash id1   : %x-%x-%x", p->dev_id1[0], p->dev_id1[1], p->dev_id1[2]);
#endif
    TRACE(0, "drive id   : %d", p->drv_id);
    TRACE(0, "base addr  : 0x%x", p->base_addr);
    TRACE(0, "total size : 0x%x B", p->total_size);
    TRACE(0, "block size : 0x%x B", p->block_size);
    TRACE(0, "sector size: 0x%x B", p->sector_size);
    TRACE(0, "page size  : 0x%x B", p->page_size);
}

static int norflash_probe_device(const struct HAL_NORFLASH_CONFIG_T *cfg)
{
    int ret = 0;
    uint32_t probe_cnt = 0;
    uint32_t i;
    flash_base_info_t *p = flash_info;

    TRACE(0, "[%s]: start", __func__);
    TRACE(1, "flash num cnt = %d", FLASH_NUM);

    for (i = 0; i < ARRAY_SIZE(flash_base_list); i++) {
        ret = hal_norflash_open(i, cfg);
        if (ret == HAL_NORFLASH_OK) {
            p->drv_id    = flash_base_list[i][0];
            p->base_addr = flash_base_list[i][1];

            uint32_t ts, bs, ss, ps;
            uint8_t id[4] = {0,0,0,0};

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(1, "open flash[%d] done", i);
#endif
            // get flash id
#ifdef FLASH_DUAL_CHIP
            uint8_t id1[4] = {0,0,0,0};
            if (norflaship_get_dual_chip_mode(i)) {
                hal_norflash_dual_chip_get_id(i, id, id1, 4);
            } else
#endif
            {
                hal_norflash_get_id(i, id, 4);
            }
            if ((id[0] == 0xFF) && (id[1] == 0xFF)
                && (id[2] == 0xFF) && (id[3] == 0xFF)) {
                TRACE(1, "%s: flash id is invalid: %X-%X-%X-%X",
                    __func__, id[0],id[1],id[2],id[3]);

                continue;
            }
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(1, "flash[%d] id: %X-%X-%X", i, id[0],id[1],id[2]);
#endif
            memcpy(p->dev_id, id, 4);

#ifdef FLASH_DUAL_CHIP
            if ((id1[0] == 0xFF) && (id1[1] == 0xFF)
                && (id1[2] == 0xFF) && (id1[3] == 0xFF)) {
                TRACE(1, "%s: flash id is invalid: %X-%X-%X-%X",
                    __func__, id1[0],id1[1],id1[2],id1[3]);

                continue;
            }
            memcpy(p->dev_id1, id1, 4);
#endif

            // get flash capacity
            ts = 0;
            bs = 0;
            ss = 0;
            ps = 0;
            hal_norflash_get_size(i, &ts, &bs, &ss, &ps);
            if ((ts == 0) || (bs == 0)
                || (ss == 0) || (ps == 0)) {
                TRACE(1, "%s: flash size is invalid: ts=%d,bs=%d,ss=%d,ps=%d",
                    __func__, ts, bs, ss, ps);

                continue;
            }
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(0, "FLASH[%d] CAPACITY: total: %d KB, block: %d KB, sector: %d KB, page: %d B",
                i, ts/1024, bs/1024, ss/1024, ps);
#endif
            // update flash info
            p->total_size  = ts;
            p->block_size  = bs;
            p->sector_size = ss;
            p->page_size   = ps;
            norflash_dump_info(p);
            TRACE(0, "FLASH PROBE SUCCESS:");
            probe_cnt++;
            if(probe_cnt == FLASH_NUM){
                break;
            }
            p++;
        } else {
            TRACE(1, "%s: open flash %d failed, ret=%d", __func__, i, ret);
            ret = hal_norflash_close(i);
        }
    }
    if (probe_cnt != FLASH_NUM) {
        TRACE(1, "%s: flash device cnt is error", __func__);
        return -1;
    }
    return 0;
}

static void norflash_test_init_state(uint8_t chip_id)
{
    // init memory test state
    mem_test_set_module_state(MTEST_MODULE_NORFLASH, MTEST_CASE_NORFLASH_CID, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_NORFLASH, MTEST_CASE_NORFLASH_CE_RD, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_NORFLASH, MTEST_CASE_NORFLASH_SCRATCH, MEM_TEST_FAILED);

    // init flash test state
    FLASH_STATE_RST();

#if defined(NORFLASH_NO_CHIP_ERASE)
    FLASH_STATE_CLR(FLASH_STATE_NEED_ERASE);
#else
    FLASH_STATE_SET(FLASH_STATE_NEED_ERASE);
#endif

    if ((chip_id == NORFLASH_SK_ID_PREFIX)
        || (chip_id == NORFLASH_XMC_ID_PREFIX)) {
#ifdef NORFLASH_SK_FORCE_CE
        FLASH_STATE_SET(FLASH_STATE_NEED_ERASE);
#else
        FLASH_STATE_CLR(FLASH_STATE_NEED_ERASE);
        FLASH_STATE_SET(FLASH_STATE_NEED_PART_ERASE);
#ifdef NORFLASH_CHIP_ERASE_PART_READ_TEST
        flash_read_mode = FLASH_PART_READ_MODE_64KB;
#endif
#endif
    }

#if defined(NORFLASH_SCRATCH_TEST)
    FLASH_STATE_SET(FLASH_STATE_NEED_SCRATCH);
#elif defined(NORFLASH_FULL_CHIP_SCRATCH_TEST)
    FLASH_STATE_SET(FLASH_STATE_NEED_FULL_CHIP_SCRATCH);
#elif defined(NORFLASH_FULL_CHIP_SW_SCRATCH_TEST)
    FLASH_STATE_SET(FLASH_STATE_NEED_FULL_CHIP_SW_SCRATCH);
    FLASH_STATE_CLR(FLASH_STATE_NEED_PART_ERASE);
    FLASH_STATE_CLR(FLASH_STATE_NEED_ERASE);
#endif

#if defined(NORFLASH_CHIP_ERASE_PART_READ_TEST)
    FLASH_STATE_SET(FLASH_STATE_NEED_PART_READ);
#else
    FLASH_STATE_SET(FLASH_STATE_NEED_READ_AFTER_CE);
#endif

}

static void norflash_test_set_case_tag(int tc)
{
    mem_test_set_module_case_tag((enum MTEST_CASE_T)tc);
}

static void norflash_test_set_pass_state(int tc)
{
    mem_test_set_module_state(MTEST_MODULE_NORFLASH, (enum MTEST_CASE_T)tc, MEM_TEST_PASSED);
}

static void norflash_test_set_device_state(int flash_drv_id)
{
    mem_test_set_flash_id(flash_drv_id);
}

static void norflash_switch_info(uint32_t idx)
{
    flash_base_info_t *p;

    p = &flash_info[idx];
    nf_id    = p->drv_id;
    nf_base  = p->base_addr;
    nf_tsize = p->total_size;
    nf_bsize = p->block_size;
    nf_ssize = p->sector_size;
    nf_psize = p->page_size;
    memcpy(flash_id, p->dev_id, 4);
#ifdef FLASH_DUAL_CHIP
    memcpy(flash_id1, p->dev_id1, 4);
#endif
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
    TRACE(0, "update flash dev[%d] info done", idx);
    norflash_dump_info(p);
#endif
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
    TRACE(0, "%s: idx=%d, done", __func__, idx);
#endif
}

static int norflash_get_sfdp(enum HAL_FLASH_ID_T id, uint32_t addr, uint8_t *value, uint32_t len)
{
    int ret = 0;
    uint8_t cmd = GD25Q32C_CMD_SFDP;
    uint32_t param = addr;

    norflash_pre_operation(id);

    // Assume 3-byte-address mode with 1 dummy byte
    norflash_read_reg_ex(id, cmd, (uint8_t *)&param, sizeof(param), value, len);

    norflash_post_operation(id);

    return ret;
}

int test_norflash_init(void)
{
    int ret = 0;
    static const struct HAL_NORFLASH_CONFIG_T *cfg = NULL;

    cfg = hal_norflash_get_init_config();

    TRACE(1, "FLASH CFG: source_clk=%d, speed=%d, opt=%x, mode=%x",
        cfg->source_clk, cfg->speed, cfg->opt, cfg->mode);

    ret = norflash_probe_device(cfg);
    if (ret) {
        TRACE(1, "%s: probe flash failed %d", __func__, ret);
        return ret;
    }

    // clear I/D cache
    hal_cache_disable(HAL_CACHE_ID_I_CACHE);
    hal_cache_disable(HAL_CACHE_ID_D_CACHE);
    hal_cache_enable(HAL_CACHE_ID_I_CACHE);
    hal_cache_enable(HAL_CACHE_ID_D_CACHE);
    hal_cache_disable(HAL_CACHE_ID_I_CACHE);
    hal_cache_disable(HAL_CACHE_ID_D_CACHE);

    return ret;
}

int norflash_test_page_w_r_no_erase(uint32_t start_addr, uint32_t pattern)
{
    uint32_t offset;
    uint32_t i;

    for (i = 0; i < nf_psize / 4; ++i) {
        write_buffer[i] = pattern;
    }

    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);

    hal_norflash_write(nf_id, start_addr, (const uint8_t *)write_buffer, nf_psize);

    exp_val = pattern;
    for (offset = 0; offset < nf_psize; offset += 4) {
        chk_addr = start_addr + offset;
        chk_val = *(uint32_t *)chk_addr;
        if (chk_val != exp_val) {
            TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
            return -1;
        }
    }

    return 0;
}

int norflash_test_page_w2_r_no_erase(uint32_t start_addr, uint32_t pattern[])
{
    uint32_t offset;
    uint32_t i;

    for (i = 0; i < nf_psize / 4; ++i) {
        write_buffer[i] = pattern[i];
    }

    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);

    hal_norflash_write(nf_id, start_addr, (const uint8_t *)write_buffer, nf_psize);

    i = 0;
    for (offset = 0; offset < nf_psize; offset += 4) {
        exp_val = pattern[i++];
        chk_addr = start_addr + offset;
        chk_val = *(uint32_t *)chk_addr;
        if (chk_val != exp_val) {
            TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
            return -1;
        }
    }

    return 0;
}

int norflash_test_page_w2_r_with_erase(uint32_t start_addr, uint32_t pattern[])
{
    uint32_t offset;
    uint32_t i;

    for (i = 0; i < nf_psize / 4; ++i) {
        write_buffer[i] = pattern[i];
    }

    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);

    hal_norflash_erase(nf_id, start_addr, nf_ssize);

    hal_norflash_write(nf_id, start_addr, (const uint8_t *)write_buffer, nf_psize);

    i = 0;
    for (offset = 0; offset < nf_psize; offset += 4) {
        exp_val = pattern[i++];
        chk_addr = start_addr + offset;
        chk_val = *(uint32_t *)chk_addr;
        if (chk_val != exp_val) {
            TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
            return -1;
        }
    }

    return 0;
}

#ifdef NORFLASH_CHIP_ERASE_PART_READ_TEST
int norflash_test_chip_erase_part_read(int mode)
{
#define BLOCK_SIZE_4KB   (0x1000)
#define BLOCK_SIZE_64KB  (0x10000)
#define BLOCK_SIZE_128KB (0x20000)
#define BLOCK_SIZE_1MB   (0x100000)
#define BLOCK_SIZE_4MB   (0x400000)
#define BLOCK_SIZE_8MB   (0x800000)

    uint32_t offset;
    uint32_t time;
    uint32_t pattern;
    uint32_t start_addr;
    uint32_t i;

    time = hal_sys_timer_get();
    if (!FLASH_STATE_GET(FLASH_STATE_NEED_PART_READ)) {
        TRACE(0, "%s: SKIP PART READ TEST", __func__);
        goto _exit;
    }

    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_CE_RD);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
    TRACE(0, "%s: start", __func__);
#endif
    switch (mode) {
    case FLASH_PART_READ_MODE_4KB_AT_128KB:
        TRACE(0, "MODE1: read 4 KB for each 128KB flash space");
        break;
    case FLASH_PART_READ_MODE_64KB_AT_128KB:
        TRACE(0, "MODE2: read 64 KB for each 128KB flash space");
        break;
    case FLASH_PART_READ_MODE_128KB_AT_1MB:
        TRACE(0, "MODE3: read 128 KB for each 1MB flash space");
        break;
    case FLASH_PART_READ_MODE_128KB_AT_4MB:
        TRACE(0, "MODE4: read 128 KB for each 4MB flash space");
        break;
    case FLASH_PART_READ_MODE_4MB_AND_4KB_AT_128KB:
        TRACE(0, "MODE5: read 4 MB, then to read 4KB for each 128KB flash space");
        break;
    case FLASH_PART_READ_MODE_8MB_AND_4KB_AT_128KB:
        TRACE(0, "MODE6: read 8 MB, then to read 4KB for each 128KB flash space");
        break;
    case FLASH_PART_READ_MODE_64KB:
        TRACE(0, "MODE7: read 64 KB");
        break;
    case FLASH_PART_READ_MODE_4KB_AT_64KB_TAIL_4MB:
        TRACE(0, "MODE8: read 4 KB for each 64KB, then to read 4MB at tail space");
        break;
    default:
        ASSERT(false, "%s: invalid mode %d", __func__, mode);
        break;
    }

    // We assume chip is empty, no need to erase chip again
#if 0
    TRACE(0, "erasing chip ...");

    hal_norflash_erase_chip(nf_id);

    // Workaround for PUYA: wait some time before reading
    hal_sys_timer_delay(2);

    TRACE(0, "erase done: elapsed %5u ms", TICKS_TO_MS(hal_sys_timer_get() - time));

    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);
#endif


    TRACE(0, "reading chip ...");
    if (mode == FLASH_PART_READ_MODE_4KB_AT_128KB) {
        //read 4KB for each 128KB flash space
        start_addr = nf_base;
        pattern = ~0UL;
        exp_val = pattern;
        for (offset = 0; offset < nf_tsize; offset += BLOCK_SIZE_128KB) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(0, "read [%08x - %08x]", start_addr + offset, start_addr + offset + BLOCK_SIZE_4KB);
#endif
            for (i = 0; i < BLOCK_SIZE_4KB; i += 4) {
                chk_addr = start_addr + offset + i;
                chk_val = *(uint32_t *)chk_addr;
                if (chk_val != exp_val) {
                    TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                    return -1;
                }
            }
        }
    } else if (mode == FLASH_PART_READ_MODE_64KB_AT_128KB) {
        //read 64KB for each 128KB flash space
        start_addr = nf_base;
        pattern = ~0UL;
        exp_val = pattern;
        for (offset = 0; offset < nf_tsize; offset += BLOCK_SIZE_128KB) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(0, "read [%08x - %08x]", start_addr + offset, start_addr + offset + BLOCK_SIZE_64KB);
#endif
            for (i = 0; i < BLOCK_SIZE_64KB; i += 4) {
                chk_addr = start_addr + offset + i;
                chk_val = *(uint32_t *)chk_addr;
                if (chk_val != exp_val) {
                    TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                    return -1;
                }
            }
        }
    } else if (mode == FLASH_PART_READ_MODE_128KB_AT_1MB) {
        //read 128KB for each 1MB flash space
        start_addr = nf_base;
        pattern = ~0UL;
        exp_val = pattern;
        for (offset = 0; offset < nf_tsize; offset += BLOCK_SIZE_1MB) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(0, "read [%08x - %08x]", start_addr + offset, start_addr + offset + BLOCK_SIZE_128KB);
#endif
            for (i = 0; i < BLOCK_SIZE_128KB; i += 4) {
                chk_addr = start_addr + offset + i;
                chk_val = *(uint32_t *)chk_addr;
                if (chk_val != exp_val) {
                    TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                    return -1;
                }
            }
        }
    } else if (mode == FLASH_PART_READ_MODE_128KB_AT_4MB) {
        //read 128KB for each 4MB flash space
        start_addr = nf_base;
        pattern = ~0UL;
        exp_val = pattern;
        for (offset = 0; offset < nf_tsize; offset += BLOCK_SIZE_4MB) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(0, "read [%08x - %08x]", start_addr + offset, start_addr + offset + BLOCK_SIZE_128KB);
#endif
            for (i = 0; i < BLOCK_SIZE_128KB; i += 4) {
                chk_addr = start_addr + offset + i;
                chk_val = *(uint32_t *)chk_addr;
                if (chk_val != exp_val) {
                    TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                    return -1;
                }
            }
        }
    } else if (mode == FLASH_PART_READ_MODE_4MB_AND_4KB_AT_128KB) {
        // read all 4MB flash space
        start_addr = nf_base;
        pattern = ~0UL;
        exp_val = pattern;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
        TRACE(0, "read [%08x - %08x]", start_addr, start_addr + BLOCK_SIZE_4MB);
#endif
        for (i = 0; i < BLOCK_SIZE_4MB; i += 4) {
            chk_addr = start_addr + i;
            chk_val = *(uint32_t *)chk_addr;
            if (chk_val != exp_val) {
                TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                return -1;
            }
        }
        //read 4KB for each 128KB after 4MB flash space
        start_addr = nf_base + BLOCK_SIZE_4MB;
        pattern = ~0UL;
        exp_val = pattern;
        for (offset = 0; offset < nf_tsize; offset += BLOCK_SIZE_128KB) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(0, "read [%08x - %08x]", start_addr + offset, start_addr + offset + BLOCK_SIZE_4KB);
#endif
            for (i = 0; i < BLOCK_SIZE_4KB; i += 4) {
                chk_addr = start_addr + offset + i;
                chk_val = *(uint32_t *)chk_addr;
                if (chk_val != exp_val) {
                    TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                    return -1;
                }
            }
        }
    } else if (mode == FLASH_PART_READ_MODE_8MB_AND_4KB_AT_128KB) {
        // read all 4MB flash space
        start_addr = nf_base;
        pattern = ~0UL;
        exp_val = pattern;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
        TRACE(0, "read [%08x - %08x]", start_addr, start_addr + BLOCK_SIZE_8MB);
#endif
        for (i = 0; i < BLOCK_SIZE_8MB; i += 4) {
            chk_addr = start_addr + i;
            chk_val = *(uint32_t *)chk_addr;
            if (chk_val != exp_val) {
                TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                return -1;
            }
        }
        //read 4KB for each 128KB after 8MB flash space
        start_addr = nf_base + BLOCK_SIZE_8MB;
        pattern = ~0UL;
        exp_val = pattern;
        for (offset = 0; offset < nf_tsize; offset += BLOCK_SIZE_128KB) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(0, "read [%08x - %08x]", start_addr + offset, start_addr + offset + BLOCK_SIZE_4KB);
#endif
            for (i = 0; i < BLOCK_SIZE_4KB; i += 4) {
                chk_addr = start_addr + offset + i;
                chk_val = *(uint32_t *)chk_addr;
                if (chk_val != exp_val) {
                    TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                    return -1;
                }
            }
        }
    } else if (mode == FLASH_PART_READ_MODE_64KB) {
        //read 64K flash space
        start_addr = nf_base;
        pattern = ~0UL;
        exp_val = pattern;
        offset = 0;
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
        TRACE(0, "read [%08x - %08x]", start_addr + offset, start_addr + offset + BLOCK_SIZE_64KB);
#endif
        for (i = 0; i < BLOCK_SIZE_64KB; i += 4) {
            chk_addr = start_addr + offset + i;
            chk_val = *(uint32_t *)chk_addr;
            if (chk_val != exp_val) {
                TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                return -1;
            }
        }
    } else if (mode == FLASH_PART_READ_MODE_4KB_AT_64KB_TAIL_4MB) {
        start_addr = nf_base;
        pattern = ~0UL;
        exp_val = pattern;

        //read 4KB for each 64KB
        start_addr = nf_base;
        pattern = ~0UL;
        exp_val = pattern;
        for (offset = 0; offset < nf_tsize - BLOCK_SIZE_4MB; offset += BLOCK_SIZE_64KB) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(0, "read [%08x - %08x]", start_addr + offset, start_addr + offset + BLOCK_SIZE_4KB);
#endif
            for (i = 0; i < BLOCK_SIZE_4KB; i += 4) {
                chk_addr = start_addr + offset + i;
                chk_val = *(uint32_t *)chk_addr;
                if (chk_val != exp_val) {
                    TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                    return -1;
                }
            }
        }
        // read tail 4MB
        start_addr = nf_base + offset;
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
        TRACE(0, "read [%08x - %08x]", start_addr, start_addr + nf_tsize - BLOCK_SIZE_4MB);
#endif
        for (i = 0; i < BLOCK_SIZE_4MB; i += 4) {
            chk_addr = start_addr + i;
            chk_val = *(uint32_t *)chk_addr;
            if (chk_val != exp_val) {
                TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
                return -1;
            }
        }
    }
    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_CE_RD);

_exit:
    TRACE(0, "%s:done: %5u ms", __func__, TICKS_TO_MS(hal_sys_timer_get() - time));
    return 0;
}
#endif

int norflash_test_sector_erase(uint32_t start_addr);
int norflash_test_block_erase(uint32_t start_addr);
int norflash_test_chip_erase()
{
#if defined(NORFLASH_CHIP_ERASE_TEST)
    uint32_t offset;
    uint32_t time, time1;
    uint32_t pattern;
    uint32_t start_addr;

    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_CE_RD);

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
    TRACE(0, "%s: %d", __func__, nf_id);
#endif
    time = hal_sys_timer_get();

    if (FLASH_STATE_GET(FLASH_STATE_NEED_ERASE)) {
        if (!FLASH_STATE_GET(FLASH_STATE_ERASE_DONE)) {
            TRACE(0, "chip erasing ...");
            hal_norflash_erase_chip(nf_id);
            FLASH_STATE_SET(FLASH_STATE_ERASE_DONE);
            TRACE(0, "erase done: %5u ms", TICKS_TO_MS(hal_sys_timer_get() - time));
        }
    }
    // Workaround for PUYA: wait some time before reading
    hal_sys_timer_delay(2);

    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);

    if (FLASH_STATE_GET(FLASH_STATE_NEED_PART_ERASE)) {
        hal_norflash_erase(nf_id, nf_base, nf_bsize*4);
        TRACE(0, "[%s]: part erase done, size=0x%x", __func__, nf_bsize*4);
    }
    if (FLASH_STATE_GET(FLASH_STATE_READ_DONE)) {
        TRACE(0, "[%s]: read test done", __func__);
        goto _exit;
    }
    if (!FLASH_STATE_GET(FLASH_STATE_NEED_READ_AFTER_CE)) {
        TRACE(0, "[%s]: skip read test", __func__);
        goto _exit;
    }

    time1 = hal_sys_timer_get();
    TRACE(0, "chip read test ...");
    start_addr = nf_base;
    pattern = ~0UL;
    exp_val = pattern;
    for (offset = 0; offset < nf_tsize; offset += 4) {
        chk_addr = start_addr + offset;
        chk_val = *(uint32_t *)chk_addr;
        if (chk_val != exp_val) {
            TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
            return -1;
        }
    }
    TRACE(0, "read test done: %5u ms", TICKS_TO_MS(hal_sys_timer_get() - time1));

    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_CE_RD);
    FLASH_STATE_SET(FLASH_STATE_READ_DONE);
_exit:
    TRACE(0, "%s:done: %5u ms", __func__, TICKS_TO_MS(hal_sys_timer_get() - time));
#else
    TRACE(0, "%s: No chip erase test", __func__);
#endif
    return 0;
}

int norflash_test_block_erase(uint32_t start_addr)
{
    uint32_t offset;
    uint32_t pattern;

    hal_norflash_erase(nf_id, start_addr, nf_bsize);

    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);

    pattern = ~0UL;
    exp_val = pattern;
    for (offset = 0; offset < nf_bsize; offset += 4) {
        chk_addr = start_addr + offset;
        chk_val = *(uint32_t *)chk_addr;
        if (chk_val != exp_val) {
            TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
            return -1;
        }
    }
    return 0;
}

int norflash_test_sector_erase(uint32_t start_addr)
{
    uint32_t offset;
    uint32_t pattern;

    hal_norflash_erase(nf_id, start_addr, nf_ssize);

    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);

    pattern = ~0UL;
    exp_val = pattern;
    for (offset = 0; offset < nf_ssize; offset += 4) {
        chk_addr = start_addr + offset;
        chk_val = *(uint32_t *)chk_addr;
        if (chk_val != exp_val) {
            TRACE(0, "%s:error: 0x%08x(0x%08x) != 0x%08x", __func__, chk_addr, chk_val, exp_val);
            return -1;
        }
    }
    return 0;
}

#ifdef NORFLASH_RAND_ACCESS_TEST
#ifndef NORFLASH_RAND_ACCESS_MODE
#define NORFLASH_RAND_ACCESS_MODE 0
#endif
#define RAND_BUF_SIZE                (0x80000)
#define FLASH_RAND_ACCCESS_TEST_SIZE (RAND_BUF_SIZE)
#define FLASH_RAND_ACCCESS_TEST_CNT  (RAND_BUF_SIZE>>4)
static uint8_t rand_buff[RAND_BUF_SIZE];

void hal_cmu_ram_timing_init(void);
void hal_cmu_ram_timing_config(uint8_t val);
int hal_cmu_ram_timing_set(int mse, int ms, int wmse, int wms);

static POSSIBLY_UNUSED int rand_access_fill_patt_FF(uint8_t *buf, uint32_t size)
{
    uint32_t *pd = (uint32_t *)buf;
    uint32_t i = 0;

    for (i = 0; i < size / 4; i++) {
        pd[i] = 0xFFFFFFFF;
    }
    return size - size / 4;
}

static int rand_access_fill_patt32(uint8_t *buf, uint32_t size)
{
    uint32_t *pd = (uint32_t *)buf;
    uint32_t i = 0;

    pd[i++] = 0x11223344; pd[i++] = 0x55667788; pd[i++] = 0x99AABBCC; pd[i++] = 0xDDEEFF00;
    pd[i++] = 0x44332211; pd[i++] = 0x88776655; pd[i++] = 0xCCBBAA99; pd[i++] = 0x00FFEEDD;
    pd[i++] = 0x12345678; pd[i++] = 0x9ABCDEF0; pd[i++] = 0xDEADBEEF; pd[i++] = 0xCAFEEEAA;
    pd[i++] = 0x5A5AA5A5; pd[i++] = 0xA5A55A5A; pd[i++] = 0x5A5A5555; pd[i++] = 0x5A5AAAAA;

    pd[i++] = 0x11111111; pd[i++] = 0x22222222; pd[i++] = 0x33333333; pd[i++] = 0x44444444;
    pd[i++] = 0x55555555; pd[i++] = 0x66666666; pd[i++] = 0x77777777; pd[i++] = 0x88888888;
    pd[i++] = 0x99999999; pd[i++] = 0xAAAAAAAA; pd[i++] = 0xBBBBBBBB; pd[i++] = 0xCCCCCCCC;
    pd[i++] = 0xDDDDDDDD; pd[i++] = 0xEEEEEEEE; pd[i++] = 0xFFFFFFFF; pd[i++] = 0x00000000;

    pd[i++] = 0x12121212; pd[i++] = 0x35353535; pd[i++] = 0x3C3C3C3C; pd[i++] = 0x3E3E3E3E;
    pd[i++] = 0x71717171; pd[i++] = 0x73737373; pd[i++] = 0x7E7E7E7E; pd[i++] = 0x7F7F7F7F;
    pd[i++] = 0xF1F1F1F1; pd[i++] = 0xF2F3F4F5; pd[i++] = 0xF6F7F8F9; pd[i++] = 0xE1D2EE23;
    pd[i++] = 0xACDEFFEC; pd[i++] = 0x89823019; pd[i++] = 0x858AA858; pd[i++] = 0x192FDEEF;

    pd[i++] = 0x27102910; pd[i++] = 0x7575ABEE; pd[i++] = 0x11223344; pd[i++] = 0x11223344;
    pd[i++] = 0xA0D0BCE8; pd[i++] = 0x73FD8007; pd[i++] = 0x11223344; pd[i++] = 0x11223344;
    pd[i++] = 0xDDEEFAD8; pd[i++] = 0x0000FFFF; pd[i++] = 0xF0F0F0F0; pd[i++] = 0xEEEEFFFF;
    pd[i++] = 0x23840391; pd[i++] = 0x668855AA; pd[i++] = 0xEEEE0000; pd[i++] = 0xE0E0E0E0;

    return size - i * 4;
}

static int rand_access_fill_rand32(uint8_t *buf, uint32_t size)
{
#define SEED 0x11EABE8E
    uint32_t *pd = (uint32_t *)buf;
    uint32_t i;
    static int rand_cnt = 0;

    if (rand_cnt == 0) {
        srand(SEED);
    }
    rand_cnt++;
    for (i = 0; i < size / 4; i++) {
        pd[i] = rand();
    }
    return 0;
}

static void rand_access_dump_data(const char *s, uint8_t *buf, uint32_t size)
{
#define BSIZE 8
    uint32_t *pd = (uint32_t *)buf;
    uint32_t i;

    TRACE(0, "-------- dump data: %s, buf=%x, size=%d --------", s, (int)buf, size);
    size = (size / BSIZE) * BSIZE;
    for (i = 0; i < size / 4; i += BSIZE) {
        TRACE(0, "%08X %08X %08X %08X %08X %08X %08X %08X",
            pd[0], pd[1], pd[2], pd[3], pd[4], pd[5], pd[6], pd[7]);
        pd += BSIZE;
    }
    TRACE(0, "------------------------------------------------");
}

static int flash_rand_access(uint32_t base, uint32_t buf, uint32_t buf_size, uint32_t cnt)
{
    int ret = 0;
    uint32_t i;

    srand(0);
    for (i = 0; i < cnt; i++) {
        uint32_t offset = 0;
        uint32_t a[4];
        uint32_t dst;
        uint32_t src;

        a[0] = rand()&0xFFFF;
        a[1] = rand()&0xFFFF;
        a[2] = rand()&0xFFFF;
        a[3] = rand()&0xFFFF;
        if ((i%2) == 0) {
            offset = (a[2]<<16) | a[0];
        } else {
            offset = (a[3]<<16) | a[1];
        }
        offset = (offset % buf_size)&(~3);
        dst = *(volatile uint32_t *)(base + offset);
        src = *(volatile uint32_t *)(buf + offset);
        if (dst != src) {
            TRACE(0, "[%s]: error data, [%08X] = %08X, should be %08X, offset=%x",
            __func__, base+offset, dst, src, offset);
            ret = -1;
            break;
        }
    }
    if (ret) {
        TRACE(0, "%s:i=%d,cnt=%d", __func__, i, cnt);
    }
    return ret;
}

static void rand_access_cache_enable(bool enable)
{
    if (enable) {
        // Enable icache
        hal_cache_enable(HAL_CACHE_ID_I_CACHE);
        // Enable write buffer
        hal_cache_writebuffer_enable(HAL_CACHE_ID_D_CACHE);
        // Enable write back
        hal_cache_writeback_enable(HAL_CACHE_ID_D_CACHE);
        // Enable dcache
        hal_cache_enable(HAL_CACHE_ID_D_CACHE);
    } else {
        // clear I/D cache
        hal_cache_disable(HAL_CACHE_ID_I_CACHE);
        hal_cache_disable(HAL_CACHE_ID_D_CACHE);
        hal_cache_enable(HAL_CACHE_ID_I_CACHE);
        hal_cache_enable(HAL_CACHE_ID_D_CACHE);
        hal_cache_disable(HAL_CACHE_ID_I_CACHE);
        hal_cache_disable(HAL_CACHE_ID_D_CACHE);
    }
}

int norflash_rand_access(void)
{
#define OFFS_LIST_NUM 32
    static int rand_test_done = 0;

    int ret = 0;
    uint32_t i,j;
    uint32_t flash_start;
    uint32_t flash_end;
    uint32_t time;

    uint8_t *pbuf = (uint8_t *)rand_buff;
    uint32_t pbuf_size = sizeof(rand_buff);
    uint32_t page_size = nf_psize;
    uint32_t page_cnt = pbuf_size / page_size;
    uint32_t offs = 0, flash_offs = 0;
    uint32_t start = 0;

    int mode = NORFLASH_RAND_ACCESS_MODE;
    uint32_t *p_offs, offs_list_size = 0;
    uint32_t offs_list[OFFS_LIST_NUM] = {0};

    if (rand_test_done) {
        TRACE(0, "[%s]: already done", __func__);
        return 0;
    }
    for (i = 0; i <= mode; i++) {
        offs = i * FLASH_RAND_ACCCESS_TEST_SIZE;
        ASSERT(offs < nf_tsize, "[%s]: Invalid offs=%x, nt_tsize=%x, mode=%d", __func__, offs, nf_tsize, mode);
        ASSERT(i < OFFS_LIST_NUM, "[%s]: Invalid i=%d, OFFS_LIST_NUM=%d", __func__, i, OFFS_LIST_NUM);
        offs_list[i] = offs;
        TRACE(0, "offs_list[%d] = %x", i, offs);
    }
    p_offs = offs_list;
    offs_list_size = mode + 1;
    TRACE(0, "mode=%d, offs_list_size=%d", mode, offs_list_size);

    ASSERT(page_cnt * page_size == pbuf_size, "[%s]: Bad pbuf_size=%d, page_cnt=%d, page_size=%d",
        __func__, pbuf_size, page_cnt, page_size);

    TRACE(0, ">>>>>>>> FLASH RAND ACCESS TEST START <<<<<<<<");
    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_RAND_ACCESS);

    nf_base = FLASH_BASE;
    flash_start = nf_base;
    flash_end   = flash_start + pbuf_size;
    flash_offs  = 0;
    TRACE(0, "%s: flash_start=0x%08X flash_end=0x%08X", __func__, flash_start, flash_end);

    TRACE(0, "fill buffer data ...");
    time = hal_sys_timer_get();
    i = 0;

#define SKIP_SIZE(ps) (ps*3)

    rand_access_fill_patt32(pbuf, page_size);
    for (offs = page_size;  offs < pbuf_size - page_size;) {
        if ((i % 2) == 0) {
            rand_access_fill_rand32(pbuf+offs, page_size);
            offs += page_size;
        } else {
            rand_access_fill_patt_FF(pbuf+offs, SKIP_SIZE(page_size));
            offs += SKIP_SIZE(page_size);
        }
        i++;
    }
    TRACE(0, "cost time: %5u ms", TICKS_TO_MS(hal_sys_timer_get() - time));

    rand_access_dump_data("page[0]", pbuf, page_size);
    rand_access_dump_data("page[1]", pbuf+page_size, page_size);

    time = hal_sys_timer_get();
    if (FLASH_STATE_GET(FLASH_STATE_NEED_PART_ERASE)) {
        hal_norflash_erase(nf_id, nf_base, RAND_BUF_SIZE);
        TRACE(0, "[%s]: part erase done, size=0x%x", __func__, RAND_BUF_SIZE);
    }
    TRACE(0, "cost time: %5u ms", TICKS_TO_MS(hal_sys_timer_get() - time));

    for (j = 0; j < offs_list_size; j++) {
        flash_offs = p_offs[j];
        start = flash_start + flash_offs;
        TRACE(0, "write flash: flash_start=%x, flash_offs=%x", flash_start, flash_offs);
        time = hal_sys_timer_get();
        hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);
        i = 0;
        hal_norflash_write(nf_id, start, (const uint8_t *)(pbuf), page_size);
        for (offs = page_size; offs < pbuf_size - page_size;) {
            if ((i%2) == 0) {
                hal_norflash_write(nf_id, start+offs, (const uint8_t *)(pbuf+offs), page_size);
                offs += page_size;
            } else {
                offs += SKIP_SIZE(page_size);
            }
            i++;
        }
        TRACE(0, "write flash done, cost time: %5u ms", TICKS_TO_MS(hal_sys_timer_get() - time));
    }

    TRACE(0, "enable CACHE ...");
    rand_access_cache_enable(true);
    hal_cache_invalidate_all(HAL_CACHE_ID_I_CACHE);
    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);

    for (j = 0; j < offs_list_size; j++) {
        flash_offs = p_offs[j];
        start = flash_start + flash_offs;
        TRACE(0, "random read flash: flash_start=%x, flash_offs=%x ...", flash_start, flash_offs);
        time = hal_sys_timer_get();
        ret = flash_rand_access(start, (uint32_t)pbuf, pbuf_size, FLASH_RAND_ACCCESS_TEST_CNT);
        TRACE(0, "rand access flash, cost time: %5u ms", TICKS_TO_MS(hal_sys_timer_get() - time));
        if (ret) {
            TRACE(0, "rand access failed, %d", ret);
            goto _exit;
        }
    }
    ret = norflash_test_chip_erase();
    if (ret) {
        TRACE(0, "chip erase fail, %d", ret);
        goto _exit;
    }
    rand_test_done = 1;
    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_RAND_ACCESS);
    // Disable write buffer
    hal_cache_writebuffer_disable(HAL_CACHE_ID_D_CACHE);
    // Disable write back
    hal_cache_writeback_disable(HAL_CACHE_ID_D_CACHE);
    rand_access_cache_enable(false);
    TRACE(0, ">>>> FLASH RAND ACCESS TEST SUCCESS <<<<");
    return 0;
_exit:
    // Disable write buffer
    hal_cache_writebuffer_disable(HAL_CACHE_ID_D_CACHE);
    // Disable write back
    hal_cache_writeback_disable(HAL_CACHE_ID_D_CACHE);
    rand_access_cache_enable(false);
    TRACE(0, "#### FLASH RAND ACCESS TEST FAILED ####, %d", ret);
    return ret;
}
#endif

#if defined(NORFLASH_FULL_CHIP_SCRATCH_TEST)
#if 0
static void hal_norflash_disable_fetch(enum HAL_FLASH_ID_T id)
{
    norflaship_fetch_disable(id);
}
#endif

#define NORFLASH_TEST_PLANE_PAGE_SIZE    (0x100)

#define U16_HALF_BYTE_EXCHANGE(b) (((b & 0x000F)<<4) | ((b & 0xF000)>>4) | ((b & 0x00F0) << 8) | ((b&0x0F00)>>8))
#define DUAL_CHIP_DATA_RESTORE(a) (U16_HALF_BYTE_EXCHANGE((a & 0xffff)) | (U16_HALF_BYTE_EXCHANGE(((a>>16) & 0xffff)) << 16))
#define PLANE_PROGRAM_PATTERN0 0xAA
#define PLANE_PROGRAM_PATTERN1 0x55

#define TEST_MODE_DMA 1
#if (TEST_MODE_DMA)
#include "hal_dma.h"

static uint32_t rx_dma_buf[0x1100 / 4];
#endif

static bool test_mode1_verify = false;
static bool test_mode2_verify = false;

static inline void _norflash_wpr_pin_ctrl(enum HAL_FLASH_ID_T id, uint32_t v)
{
    norflaship_wpr_pin(id, v);
#if (CHIP_FLASH_CTRL_VER >= 5)
    if (norflaship_get_dual_chip_mode(id)) {
        norflaship_cs1_wpr_pin(id, v);
    }
#endif
}

static int norflash_testmode_status_WIP1(enum HAL_FLASH_ID_T id)
{
    uint32_t status;

    _norflash_wpr_pin_ctrl(id, 1);
#if (CHIP_FLASH_CTRL_VER >= 5)
    if (norflaship_get_dual_chip_mode(id)) {
        uint8_t s[2];
        norflash_dual_chip_read_status_s0_s7(id, s, s + 1);
        status = s[0] | s[1];
    } else
#endif
    {
        status = norflash_read_status_s0_s7(id);
    }
    _norflash_wpr_pin_ctrl(id,0);

    return !!(status & 1);
}

static int norflash_testmode_status_WIP_1_wait(enum HAL_FLASH_ID_T id)
{
#define WAIT_TIMEOUT_US   1000*1000
#define WAIT_TIMEOUT_SLOT 100
    volatile int wait = WAIT_TIMEOUT_US / WAIT_TIMEOUT_SLOT;
    int r = 0;

    while (norflash_testmode_status_WIP1(id)) {
        hal_sys_timer_delay_us(WAIT_TIMEOUT_SLOT);
        wait--;
        if (wait == 0) {
            TRACE(1, "%s: timeout %d us", __func__, WAIT_TIMEOUT_US);
#if (CHIP_FLASH_CTRL_VER >= 5)
            if (norflaship_get_dual_chip_mode(id)) {
                uint8_t s[2];
                _norflash_wpr_pin_ctrl(id, 1);
                norflash_dual_chip_read_status_s0_s7(id, s, s + 1);
                _norflash_wpr_pin_ctrl(id,0);
                TRACE(1, "status_s0_s7: %x %x", s[0], s[1]);
            } else
#endif
            {
                uint32_t status;
                _norflash_wpr_pin_ctrl(id, 1);
                status = norflash_read_status_s0_s7(id);
                _norflash_wpr_pin_ctrl(id,0);
                TRACE(1, "status_s0_s7: %x", status);
            }
            r = -1;
            break;
        }
    }
    return r;
}

static struct HAL_NORFLASH_CONFIG_T flash_tst_cfg;

static void init_flash_speed(enum HAL_FLASH_ID_T id, enum HAL_NORFLASH_SPEED speed)
{
    int ret;
    uint8_t fid[HAL_NORFLASH_DEVICE_ID_LEN];
    static const struct HAL_NORFLASH_CONFIG_T *cfg = NULL;

    cfg = hal_norflash_get_init_config();
    flash_tst_cfg.mode = cfg->mode;
    flash_tst_cfg.opt = cfg->opt;
    flash_tst_cfg.source_clk = speed*2;
    flash_tst_cfg.speed = speed;

    // ret = hal_cmu_flash_set_freq(hal_norflash_clk_to_cmu_freq(flash_tst_cfg.source_clk));
    // ASSERT(ret == 0, "Failed to open norflash: %d", ret);

    ret = hal_norflash_open(id, &flash_tst_cfg);
    ASSERT(ret == 0, "Failed to open norflash: %d", ret);

    hal_norflash_get_id(id, fid, ARRAY_SIZE(fid));
    TRACE(1, "FLASH_ID: %02X-%02X-%02X", fid[0], fid[1], fid[2]);
}

static void save_flash_result(uint32_t addr, uint32_t read_val, uint32_t check_val)
{
    TRACE(1, "=========> flash error: addr=%x, read_val=%x, check_val=%x",
        addr, read_val, check_val);
}

static inline void _norflash_scratch_tx_cmd(enum HAL_FLASH_ID_T id, uint8_t cmd, uint8_t len)
{
    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, cmd, len);
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    hal_sys_timer_delay_us(1000);
}

//chip select ----> WP#
static void norflash_hw_scratch_enter_testmode(enum HAL_FLASH_ID_T id)
{
    _norflash_scratch_tx_cmd(id, 0x96, 0);
    _norflash_scratch_tx_cmd(id, 0x69, 0);
    _norflash_scratch_tx_cmd(id, 0xa8, 0);

    TRACE(0, "ENTER TEST MODE DONE");
    return;
}

//chip select ---> CS#
static void norflash_hw_scratch_enter_testmode2(enum HAL_FLASH_ID_T id)
{
    _norflash_scratch_tx_cmd(id, 0x96, 0);
    _norflash_scratch_tx_cmd(id, 0x69, 0);
    _norflash_scratch_tx_cmd(id, 0x8a, 0);

    const uint8_t buf[] =  { 0x01, 0x07, 0xfe, 0xb4, };
    norflaship_clear_fifos(id);
    norflaship_write_txfifo(id, buf, sizeof(buf));
    norflaship_ext_tx_cmd(id, 0xd0, sizeof(buf));
    norflaship_cmd_done(id);
    TRACE(1, "ENTER TEST MODE2 DONE");
}

static void norflash_hw_scratch_exit_testmode(enum HAL_FLASH_ID_T id)
{
    _norflash_scratch_tx_cmd(id, 0x66, 0);
    _norflash_scratch_tx_cmd(id, 0x99, 0);

    TRACE(0, "EXIT TEST MODE");
    return;
}

static void norflash_hw_scratch_exit_testmode2(enum HAL_FLASH_ID_T id)
{
    norflaship_ext_tx_cmd(id, 0x66, 0);
    norflaship_cmd_done(id);
    hal_sys_timer_delay_us(1000);
    norflaship_ext_tx_cmd(id, 0x99, 0);
    norflaship_cmd_done(id);

    TRACE(1, "EXIT TEST MODE2");
}

static void norflash_hw_scratch_fill_page_data(uint8_t *buff, uint32_t page_size, uint32_t first_data, uint32_t sec_data)
{
    int i = 0;
    for (i = 0; i < page_size; i++) {
        if (i < page_size/2) {
            buff[i] = first_data;
        } else {
            buff[i] = sec_data;
        }
    }
    return;
}

static int norflash_test_plane_program(enum HAL_FLASH_ID_T id, uint32_t start_address, uint8_t *tx_buff, uint32_t len)
{
    uint32_t remains;
    enum HAL_NORFLASH_RET_T ret;
    uint32_t send_len;
    uint8_t *buffer = tx_buff;

    buffer[2] = start_address&0xff;
    buffer[1] = (start_address>>8)&0xff;
    buffer[0] = (start_address>>16)&0xff;

    norflaship_busy_wait(id);
    norflaship_clear_fifos(id);
    send_len = 3;
    remains = norflaship_write_txfifo_start(id, buffer, send_len);
    while (remains > 0) {
        buffer +=  (send_len - remains);
        send_len = remains;
        remains = norflaship_write_txfifo_cont(id, buffer, send_len);
    }

    send_len = len;
    buffer = buffer + 3;
    norflaship_busy_wait(id);

    _norflash_wpr_pin_ctrl(id, 1);
    norflaship_ext_tx_cmd(id, 0xDA, send_len);
    remains = norflaship_write_txfifo_start(id, buffer, send_len);
    while (remains > 0) {
        //TRACE(1, "SEND DATA:send_len = %d, remains = %d", send_len, remains);
        buffer += (send_len - remains);
        send_len = remains;
        remains = norflaship_write_txfifo_cont(id, buffer, send_len);
    }
    norflaship_cmd_done(id);
    _norflash_wpr_pin_ctrl(id, 0);
    hal_sys_timer_delay_us(1000);
    ret = norflash_testmode_status_WIP_1_wait(id);
    if(ret)
    {
        TRACE(1, "%s: norflash_status_WIP_1_wait return %d", __func__, ret);
        return -1;
    }
    hal_sys_timer_delay_us(1000);

    return 0;
}

static int norflash_test_plane_program_p25q32s(enum HAL_FLASH_ID_T id, uint8_t *buf, uint32_t buf_len, uint32_t first_data, uint32_t sec_data)
{
    uint32_t i;
    uint32_t addr;
    int ret = 0;
    uint8_t *data = buf+3;

    TRACE(0, "PROGRAM P25Q32S");

#if (CHIP_FLASH_CTRL_VER >= 5)
    if (norflaship_get_dual_chip_mode(id)) {
        // p25q32s not support test mode2 verify yet
        test_mode1_verify = false;
        test_mode2_verify = false;
    } else
#endif
    {
        test_mode1_verify = true;
        test_mode2_verify = false;
    }

    addr = 0;
    for (i = 0; i < 8; i++) {
        TRACE(0, "PROGRAM EVEN: 0x%06X", addr);
        norflash_hw_scratch_fill_page_data(data, NORFLASH_TEST_PLANE_PAGE_SIZE, first_data, sec_data);
        ret = norflash_test_plane_program(id, addr, buf, buf_len);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x400) {
            addr = 0x1000;
        }
    }

    addr = 0x400;
    for (i = 0; i < 8; i++) {
        TRACE(1, "PROGRAM ODD: 0x%06X", addr); TRACE_FLUSH();
        norflash_hw_scratch_fill_page_data(data, NORFLASH_TEST_PLANE_PAGE_SIZE, sec_data, first_data);
        ret = norflash_test_plane_program(id, addr, buf, buf_len);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x800) {
            addr = 0x1400;
        }
    }

    return 0;
}

static int norflash_test_plane_program_p25q64s(enum HAL_FLASH_ID_T id, uint8_t *buf, uint32_t buf_len, uint32_t first_data, uint32_t sec_data)
{
    uint32_t i;
    uint32_t addr;
    int ret = 0;
    uint8_t *data = buf+3;

    TRACE(0, "PROGRAM P25Q64S");

    // test mode2 can support dual chip mode
    test_mode1_verify = false;
    test_mode2_verify = true;

    addr = 0;
    for (i = 0; i < 16; i++) {
        TRACE(1, "PROGRAM EVEN: 0x%06X", addr);
        norflash_hw_scratch_fill_page_data(data, NORFLASH_TEST_PLANE_PAGE_SIZE, first_data, sec_data);
        ret = norflash_test_plane_program(id, addr, buf, buf_len);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x800) {
            addr = 0x10000;
        }
    }

    addr = 0x800;
    for (i = 0; i < 16; i++) {
        TRACE(1, "PROGRAM ODD: 0x%06X", addr);
        norflash_hw_scratch_fill_page_data(data, NORFLASH_TEST_PLANE_PAGE_SIZE, sec_data, first_data);
        ret = norflash_test_plane_program(id, addr, buf, buf_len);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x1000) {
            addr = 0x10800;
        }
    }

    return 0;
}

static int norflash_test_plane_program_p25q64sn(enum HAL_FLASH_ID_T id, uint8_t *buf, uint32_t buf_len, uint32_t first_data, uint32_t sec_data)
{
    uint32_t i;
    uint32_t addr;
    int ret = 0;
    uint8_t *data = buf+3;

    TRACE(0, "PROGRAM P25Q64SN");

    // test mode2 can support dual chip mode
    test_mode1_verify = true;
    test_mode2_verify = false;

    addr = 0;
    for (i = 0; i < 8; i++) {
        TRACE(1, "PROGRAM EVEN: 0x%06X", addr);
        norflash_hw_scratch_fill_page_data(data, NORFLASH_TEST_PLANE_PAGE_SIZE, first_data, sec_data);
        ret = norflash_test_plane_program(id, addr, buf, buf_len);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x400) {
            addr = 0x1000;
        }
    }

    addr = 0x400;
    for (i = 0; i < 8; i++) {
        TRACE(1, "PROGRAM ODD: 0x%06X", addr);
        norflash_hw_scratch_fill_page_data(data, NORFLASH_TEST_PLANE_PAGE_SIZE, sec_data, first_data);
        ret = norflash_test_plane_program(id, addr, buf, buf_len);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x800) {
            addr = 0x1400;
        }
    }

    return 0;
}

static int norflash_test_plane_program_p25q128l(enum HAL_FLASH_ID_T id, uint8_t *buf, uint32_t buf_len, uint32_t first_data, uint32_t sec_data)
{
    uint32_t i;
    uint32_t addr;
    int ret = 0;
    uint8_t *data = buf+3;

    TRACE(0, "PROGRAM P25Q128l");

    // test mode2 can support dual chip mode
    test_mode1_verify = false;
    test_mode2_verify = false;

    addr = 0;
    for (i = 0; i < 32; i++) {
        TRACE(1, "PROGRAM EVEN: 0x%06X", addr);
        norflash_hw_scratch_fill_page_data(data, NORFLASH_TEST_PLANE_PAGE_SIZE, first_data, sec_data);
        ret = norflash_test_plane_program(id, addr, buf, buf_len);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x1000) {
            addr = 0x10000;
        }
    }

    addr = 0x1000;
    for (i = 0; i < 32; i++) {
        TRACE(1, "PROGRAM ODD: 0x%06X", addr);
        norflash_hw_scratch_fill_page_data(data, NORFLASH_TEST_PLANE_PAGE_SIZE, first_data, sec_data);
        ret = norflash_test_plane_program(id, addr, buf, buf_len);
        ASSERT(ret == 0, "Failed to program plane: %d", ret);
        addr += 0x100;
        if (addr == 0x2000) {
            addr = 0x11000;
        }
    }


    return 0;
}

static int norflash_chip_erase_60H(enum HAL_FLASH_ID_T id)
{
    int ret = 0;

    //write enable
    _norflash_scratch_tx_cmd(id, 0x06, 0);
    //chip erase
    _norflash_scratch_tx_cmd(id, 0x60, 0);

    ret = norflash_testmode_status_WIP_1_wait(id);
    if (ret) {
        TRACE(1, "wait WIP status error -4");
        return -1;
    }
    hal_sys_timer_delay_us(1000);

    return 0;
}

static int norflash_dual_chip_hw_scratch_check_data(uint32_t base_addr, uint32_t page_cnt, uint32_t page_size)
{
    volatile uint32_t *src;
    uint32_t addr, pval, rval, cval, i, j;

    addr = base_addr;
    norflash_hw_scratch_fill_page_data((uint8_t *)flash_test_buff, page_size, PLANE_PROGRAM_PATTERN1, PLANE_PROGRAM_PATTERN0);
    TRACE(0, "%s page size:%x cnt:%x", __func__, page_size, page_cnt);
    for (i = 0; i < page_cnt; i++) {
        src = (volatile uint32_t *)(addr+i*page_size);
        for (j = 0; j < page_size / 4; j++) {
            pval = flash_test_buff[j];
            rval = src[j];
#ifdef FLASH_DUAL_CHIP
            if (norflaship_get_dual_chip_mode(nf_id)) {
                cval = DUAL_CHIP_DATA_RESTORE(rval);
            } else
#endif
            {
                cval = rval;
            }
            if (cval != pval) {
                TRACE(1, "bad data: [%x] = %x, should be %x", (uint32_t)&src[j], cval, pval);
                save_flash_result((uint32_t)&src[j], cval, pval);
                return -1;
            }
        }
    }

    return 0;
}


static bool norflash_test_mode_verify_data(enum HAL_FLASH_ID_T id, uint32_t addr, uint32_t len, int dual_chip_en, uint8_t patt0, uint8_t patt1)
{
    int ret = true;
    uint32_t div = 16;
    uint32_t result_cnt = 1;
    uint32_t rx_len;
    uint8_t tx_buf[5];
    uint32_t sector_size = FLASH_SECTOR_SIZE_IN_BYTES;
    uint8_t verif_cmd = 0xDB;

#if (CHIP_FLASH_CTRL_VER >= 5)
    if (dual_chip_en) {
#if (CHIP_FLASH_CTRL_VER <= 6)
        // Quad-input: /4 (1 cycle per 4 bits)
        div /= 4;
        // Dual-chip: x2
        // Quad-input: x4 (1 line valid inside 4 lines)
        result_cnt = result_cnt * 2 * 4;
#else
        result_cnt *= 2;
#endif
        addr /= 2;
        sector_size *= 2;
    }
#endif

    rx_len = len / div + result_cnt;
#if (TEST_MODE_DMA)
    if (TEST_MODE_DMA & (1 << id)) {
        // Align to 4-byte
        rx_len = (rx_len + 3) & ~0x3;
    }
#endif

    ASSERT((len >= sector_size && (len & (sector_size - 1)) == 0 && rx_len <= 0x1FFF), "%s: Bad len=%u", __func__, len);

    norflaship_clear_fifos(id);
    memset(tx_buf, 0, sizeof(tx_buf));
    tx_buf[0] = (addr >> 16) & 0xff;
    tx_buf[1] = (addr >> 8) & 0xff;
    tx_buf[2] = (addr >> 0) & 0xff;
    tx_buf[3] = patt0;
    tx_buf[4] = patt1;
    norflaship_write_txfifo(id, tx_buf, sizeof(tx_buf));
#if (TEST_MODE_DMA)
    enum HAL_DMA_RET_T dma_ret;
    struct HAL_DMA_CH_CFG_T dma_cfg;

    if (TEST_MODE_DMA & (1 << id)) {
        ASSERT(rx_len <= sizeof(rx_dma_buf), "rx_len too large: %u", rx_len);

        norflaship_dma_rx_size(id, 4);
        norflaship_dmactrl_rx_en(id, true);

        enum HAL_DMA_PERIPH_T periph;
        uint8_t ch;

        if (0) {
    #ifdef FLASH1_CTRL_BASE
        } else if (id == HAL_FLASH_ID_1) {
            periph = HAL_GPDMA_FLASH1;
    #endif
    #ifdef FLASH2_CTRL_BASE
        } else if (id == HAL_FLASH_ID_2) {
            periph = HAL_GPDMA_FLASH2;
    #endif
        } else {
            periph = HAL_GPDMA_FLASH0;
        }

        ch = hal_gpdma_get_chan(periph, HAL_DMA_HIGH_PRIO);
        ASSERT(ch != HAL_DMA_CHAN_NONE, "Failed to get dma chan");

        memset(&dma_cfg, 0, sizeof(dma_cfg));
        dma_cfg.handler = NULL;
        dma_cfg.dst = (uint32_t)rx_dma_buf;
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.dst_periph = 0;
        dma_cfg.dst_width = HAL_DMA_WIDTH_WORD;
        dma_cfg.src = 0;
        dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.src_periph = periph;
        dma_cfg.src_width = HAL_DMA_WIDTH_WORD;
        dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;
        dma_cfg.try_burst = 0;
        dma_cfg.ch = ch;
        dma_cfg.src_tsize = rx_len / 4;

        dma_ret = hal_dma_start(&dma_cfg);
        if (dma_ret != HAL_DMA_OK) {
            ASSERT(false, "%s: Failed to start dma: %d", __func__, dma_ret);
        }
    }
#endif

    if (test_mode1_verify) {
        _norflash_wpr_pin_ctrl(id, 1);
    }

#if (CHIP_FLASH_CTRL_VER >= 5)
    if (dual_chip_en) {
#if (CHIP_FLASH_CTRL_VER <= 6)
        norflaship_cfg_rx_fifo_width(id, 4);
        norflaship_ext_rx_cmd_rx_4x(id, verif_cmd, sizeof(tx_buf), rx_len);
        // Change to word (uint32_t) count
        rx_len /= 4;
#else
        norflaship_ext_rx_cmd(id, verif_cmd, sizeof(tx_buf), rx_len);
#endif
    } else
#endif
    {
        norflaship_ext_rx_cmd(id, verif_cmd, sizeof(tx_buf), rx_len);
    }

#if (TEST_MODE_DMA)
    if (TEST_MODE_DMA & (1 << id)) {
        while (hal_dma_chan_busy(dma_cfg.ch));
        hal_dma_free_chan(dma_cfg.ch);

        norflaship_dma_rx_size(id, 1);
        norflaship_dmactrl_rx_en(id, false);
    }
#endif

    uint32_t buf[2];
    uint8_t val0 = 0;
    uint8_t val1 = 0;
    uint32_t i;
    uint32_t j = 0;
    for (i = 0; ; i++) {
        if (0) {
#if (TEST_MODE_DMA)
        } else if (TEST_MODE_DMA & (1 << id)) {
            if (i >= rx_len) {
                break;
            }
#if (5 <= CHIP_FLASH_CTRL_VER && CHIP_FLASH_CTRL_VER <= 6)
            if (dual_chip_en) {
                // Process by word
                buf[j++] = *((uint32_t *)rx_dma_buf + i);
            } else
#endif
            {
                // Process by byte
                buf[j++] = *((uint8_t *)rx_dma_buf + i);
            }
#endif
        } else {
            if (!norflaship_is_busy(id) && norflaship_rxfifo_is_empty(id)) {
                break;
            }
            norflaship_rxfifo_empty_wait(id);
            buf[j++] = norflaship_read_rxfifo(id);
        }

#if (CHIP_FLASH_CTRL_VER >= 5)
        if (dual_chip_en) {
#if (CHIP_FLASH_CTRL_VER <= 6)
            if (j == 2) {
                uint8_t v0 = 0;
                uint8_t v1 = 0;
                uint32_t k;
                for (k = 0; k < 4; k++) {
                    v0 |= ((buf[0] >> (1 + 8 * k)) & 1) << (7 - k);
                    v1 |= ((buf[0] >> (5 + 8 * k)) & 1) << (7 - k);
                }
                for (k = 0; k < 4; k++) {
                    v0 |= ((buf[1] >> (1 + 8 * k)) & 1) << (3 - k);
                    v1 |= ((buf[1] >> (5 + 8 * k)) & 1) << (3 - k);
                }
                val0 = v0;
                val1 = v1;
                j = 0;
            }
#else
            if (j == 2) {
                val0 = ((buf[0] & 0xF) << 4) | (buf[1] & 0xF);
                buf[0] >>= 4;
                buf[1] >>= 4;
                val1 = ((buf[0] & 0xF) << 4) | (buf[1] & 0xF);
                j = 0;
            }
#endif
        } else
#endif
        {
            val0 = buf[0];
            j = 0;
        }

        if (val0 != 0 || val1 != 0) {
            uint32_t rough_addr, err_addr;
            uint32_t bit_pos;
#if (CHIP_FLASH_CTRL_VER >= 5)
            if (dual_chip_en) {
                rough_addr = (addr << 1) + i / 2 * 16 * 2;
                uint32_t pos0 = __CLZ(val0);
                uint32_t pos1 = __CLZ(val1);
                if (pos0 > pos1) {
                    pos0 = pos1;
                }
                bit_pos = pos0 - 24;
                err_addr = rough_addr + bit_pos * 2 * 2;
            } else
#endif
            {
                rough_addr = addr + i * 16;
                bit_pos = __CLZ(val0);
                bit_pos = bit_pos - 24;
                err_addr = rough_addr + bit_pos * 2;
            }
            //TRACE(0, "i=0x%X rough_addr=0x%08X val=0x%02X/0x%02X bit_pos=%u err_addr=0x%08X", i, rough_addr, val0, val1, bit_pos, err_addr);
            err_addr += nf_base;
            TRACE(0, "Verif failed @ 0x%08X %s", err_addr, dual_chip_en ? "(DUAL-CHIP)" : "");
#if (TEST_MODE_DMA)
            if ((TEST_MODE_DMA & (1 << id)) == 0)
#endif
            {
                // Make sure the cmd is done
                ++i;
                while (norflaship_is_busy(id) || !norflaship_rxfifo_is_empty(id)) {
                    norflaship_rxfifo_empty_wait(id);
                    norflaship_read_rxfifo(id);
                    ++i;
                }
            }
            ret = false;
            break;
        }
    }
#if (TEST_MODE_DMA)
    if ((TEST_MODE_DMA & (1 << id)) == 0)
#endif
    {
        if (i > rx_len) {
            static uint32_t err_cnt = 0;

            if ((err_cnt++ % 0x20) == 0) {
                // TRACE(0, "Warning: [%4u] read_cnt %u (expecting %u)", err_cnt, i, rx_len);
            }
        }
    }

#if (CHIP_FLASH_CTRL_VER >= 5)
#if (CHIP_FLASH_CTRL_VER <= 6)
    if (dual_chip_en) {
        norflaship_cfg_rx_fifo_width(id, 1);
    }
#endif
#endif

    if (test_mode1_verify) {
        _norflash_wpr_pin_ctrl(id, 0);
    }
    return ret;
}

static int norflash_test_mode_plane_program_verify(enum HAL_FLASH_ID_T id, uint8_t patt0, uint8_t patt1)
{
    uint32_t base_addr = nf_base;
    uint32_t cnt;
    uint32_t addr;
    uint32_t check_len = 0x1000 * 16;
    uint32_t i;
    bool verify_result;
    int dual_chip_en = false;

#if (CHIP_FLASH_CTRL_VER >= 5)
    if (norflaship_get_dual_chip_mode(id)) {
        dual_chip_en = true;
#if (CHIP_FLASH_CTRL_VER <= 6)
        check_len = 0x1000 * 4;
#endif
    }
#endif

    cnt = hal_norflash_get_flash_total_size(id) / check_len;

    for(i = 0; i < cnt; i ++) {
        addr = i * check_len;
        verify_result = norflash_test_mode_verify_data(id, addr, check_len, dual_chip_en, patt0, patt1);

        if(!verify_result) {
            TRACE(1, "plane program verify: 0x%08x FAIL", addr + base_addr);
            goto _VERIFY_FAIL;
        }
        if((addr & (0x00100000 - 1)) == 0) {
            TRACE(1, "plane program verify: 0x%08x OK", addr + base_addr);
        }
    }
    TRACE(1, "PLANE PROGRAM VERIFY: PASS");
    return 0;

_VERIFY_FAIL:
    TRACE(1, "PLANE PROGRAM VERIFY: NG");
    return -1;
}

static int puya_hw_scratch_verify_data(enum HAL_FLASH_ID_T id, uint8_t patt0, uint8_t patt1)
{
    int ret = 0;
    if (test_mode1_verify || test_mode2_verify) {
        norflash_pre_operation(id);

        if (test_mode1_verify) {
            norflash_hw_scratch_enter_testmode(id);
        } else {
            norflash_hw_scratch_enter_testmode2(id);
        }

        ret = norflash_test_mode_plane_program_verify(id, patt0, patt1);

        if (test_mode1_verify) {
            norflash_hw_scratch_exit_testmode(id);
        } else {
            norflash_hw_scratch_exit_testmode2(id);
        }

        norflash_post_operation(id);
    } else {
        init_flash_speed(id, HAL_NORFLASH_SPEED_52M);
        ret = norflash_dual_chip_hw_scratch_check_data(nf_base, nf_tsize/nf_psize, nf_psize);
    }

    return ret;
}

static int puya_hw_scratch_test(enum HAL_FLASH_ID_T id)
{
    int ret = 0;
    uint8_t test_buf[NORFLASH_TEST_PLANE_PAGE_SIZE+3] = {0};

    norflash_pre_operation(id);
    uint32_t time = flash_hal_sys_timer_get();
    norflash_hw_scratch_enter_testmode(id);
    ret = norflash_chip_erase_60H(id);
    if (ret) {
        TRACE(0, "CHIP ERASE ERR");
        goto _exit;
    }
    TRACE(0, "CHIP ERASE 60H DONE:%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    TRACE_FLUSH();

    time = flash_hal_sys_timer_get();
    if (flash_id[1] == 0x60 && flash_id[2] == 0x16) {
        ret = norflash_test_plane_program_p25q32s(id, test_buf, sizeof(test_buf), PLANE_PROGRAM_PATTERN0, PLANE_PROGRAM_PATTERN1);
    } else if (flash_id[1] == 0x60 && flash_id[2] == 0x17) {
        ret = norflash_test_plane_program_p25q64s(id, test_buf, sizeof(test_buf), PLANE_PROGRAM_PATTERN0, PLANE_PROGRAM_PATTERN1);
    } else if (flash_id[1] == 0x66 && flash_id[2] == 0x17) {
        ret = norflash_test_plane_program_p25q64sn(id, test_buf, sizeof(test_buf), PLANE_PROGRAM_PATTERN0, PLANE_PROGRAM_PATTERN1);
    } else if (flash_id[1] == 0x60 && flash_id[2] == 0x18) {
        ret = norflash_test_plane_program_p25q128l(id, test_buf, sizeof(test_buf), PLANE_PROGRAM_PATTERN1, PLANE_PROGRAM_PATTERN0);
    } else {
        TRACE(0, "BAD DEV ID CANNT SUPPORT HW SCRATCH [%x]-[%x]-[%x]", flash_id[0], flash_id[1], flash_id[2]);
        goto _exit;
    }
    if (ret) {
        TRACE(0, "FULL CHIP FILL 0xAA+0x55 ERR");
        goto _exit;
    }
    TRACE(0, "FULL CHIP FILL 0xAA+0x55 DONE:%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));

_exit:
    norflash_hw_scratch_exit_testmode(id);
    norflash_post_operation(id);
    if (ret) return ret;

    //VERIFY DATA 0xAA+0x55
    time = flash_hal_sys_timer_get();
    ret = puya_hw_scratch_verify_data(id, PLANE_PROGRAM_PATTERN0, PLANE_PROGRAM_PATTERN1);
    if (ret) {
        TRACE(0, "VERIFY DATA %x+%x ERR", PLANE_PROGRAM_PATTERN0, PLANE_PROGRAM_PATTERN1);
        return -1;
    }
    TRACE(0, "VERIFY DATA %x+%x DONE%5u ms", PLANE_PROGRAM_PATTERN0, PLANE_PROGRAM_PATTERN1, TICKS_TO_MS(flash_hal_sys_timer_get() - time));

    return 0;
}

int norflash_full_chip_test(enum HAL_FLASH_ID_T id, uint32_t op_flag, uint32_t op_val);
static int gd25q32_hw_scratch_test(enum HAL_FLASH_ID_T id)
{
    int err = 0;
    uint32_t op_flag = 0;
    uint32_t op_val = 0;

    op_flag = FLASH_TEST_OP_CHIP_ERASE
            | FLASH_TEST_OP_WRITE_PATT1
            | FLASH_TEST_OP_CHECK_DATA
            | 0;
    op_val = 0;
    err = norflash_full_chip_test(id, op_flag, op_val);

    return err;
}

//#define FULL_CHIP_SCRATCH_TEST_PATT_DUMP
//#define FULL_CHIP_SCRATCH_TEST_DATA_DUMP

nf_scrtst_info_t *norflash_get_scrtst_info(void);

int norflash_program_full_chip_scratch_test(enum HAL_FLASH_ID_T id)
{
    int ret = 0;
    uint32_t addr, time, time0;

    if (!FLASH_STATE_GET(FLASH_STATE_NEED_FULL_CHIP_SCRATCH)) {
        TRACE(1, "skip full chip scratch test");
        return 0;
    }

    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_SCRATCH);
    TRACE(0, "HW SCRATCH START FLASH CTL VER:%d", CHIP_FLASH_CTRL_VER);

    time = flash_hal_sys_timer_get();
    time0 = time;
    TRACE_FLUSH();
    if (flash_id[0] == NORFLASH_PUYA_ID_PREFIX) {
        init_flash_speed(id, HAL_NORFLASH_SPEED_13M);

        hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);
        TRACE(0, "CHIP MODE:%d", norflaship_get_dual_chip_mode(id));
        ret = puya_hw_scratch_test(id);
        // ret = gd25q32_hw_scratch_test(id);
    } else {
        ret = gd25q32_hw_scratch_test(id);
    }
    if (ret) {
        TRACE(1, "HW SCRATCH TEST ERR");
        return -1;
    }

    init_flash_speed(id, HAL_NORFLASH_SPEED_52M);
    //full chip erase and verify
    time = flash_hal_sys_timer_get();
    hal_norflash_erase_chip(id);
    TRACE(1, "chip erase done:%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);

    //v1.71 add scratch addr CKBD-BAR test
    uint32_t sector_addr[MAX_GROUP_NUM/2] = {0};
    nf_scrtst_info_t *scrtst_info = norflash_get_scrtst_info();
    for (int k = 0; k < scrtst_info->num[0]/2; k++) {
        sector_addr[k] = scrtst_info->page[k][0].offs;
#ifdef FLASH_DUAL_CHIP
        sector_addr[k] = sector_addr[k]*2;
#endif
        TRACE(0, "SECTOR ADDR:%x", sector_addr[k]);
        for (int i = 0; i < scrtst_info->num[1]; i++) {
            addr = scrtst_info->page[k][i].offs;
#ifdef FLASH_DUAL_CHIP
            addr = addr*2;
#endif
            ret = norflash_test_page_w2_r_no_erase(nf_base+addr, (uint32_t *)nf_ptaa55);
            if (ret) return -1;

            TRACE(0, "CHECK AA55 ADDR:%x", addr);
        }

        hal_norflash_erase(nf_id, sector_addr[k], nf_ssize);
    }

    //check ff
    time = flash_hal_sys_timer_get();
#ifdef HW_SCRTST_ERASE_CHECK_SCRATCH_PAGE
    uint32_t offs = 0;
    uint32_t read_val, check_val = 0;
    for (int k = 0; k < scrtst_info->num[0]/2; k++) {
        offs = scrtst_info->page[k][0].offs;
#ifdef FLASH_DUAL_CHIP
        offs = offs*2;
#endif
        for (addr = nf_base + offs;addr < nf_base + offs + nf_ssize; addr+=4) {
            read_val = *(volatile uint32_t *)addr;
            check_val = 0xffffffff;
            if (read_val != check_val) {
                TRACE(1, "bad data: 0x%08x(0x%08x) != 0xffffffff", addr, read_val);
                save_flash_result(addr, read_val, check_val);
                return -2;
            }
        }
        TRACE(0, "CHECK FF ADDR:%x", addr);
    }
#else
    if (flash_id[0] == NORFLASH_PUYA_ID_PREFIX) {
        ret = puya_hw_scratch_verify_data(id, 0xFF, 0xFF);
        if (ret) {
            TRACE(1, "CHECK FF ERR");
            return -1;
        }
    } else {
        for (addr = nf_base; addr < nf_base+nf_tsize; addr+=4) {
            uint32_t read_val = *(uint32_t *)(addr);
            uint32_t check_val = 0xffffffff;
            if (read_val != check_val) {
                TRACE(1, "bad data: 0x%08x(0x%08x) != 0xffffffff", (addr), *(uint32_t *)(addr));
                save_flash_result(addr, read_val, check_val);
                return -2;
            }
        }
    }
#endif

    mem_test_set_module_state(MTEST_MODULE_NORFLASH, MTEST_CASE_NORFLASH_CE_RD, MEM_TEST_PASSED);

    TRACE(1, "check 0xFF done:%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    TRACE(1, "FLASH FULL CHIP SCRATCH TEST SUCCESS !! cost %5u ms",
        TICKS_TO_MS(flash_hal_sys_timer_get() - time0));

    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_SCRATCH);

    //hal_norflash_deinit(id);
    return 0;
}
#endif /* NORFLASH_FULL_CHIP_SCRATCH_TEST */

#if defined(NORFLASH_FULL_CHIP_SW_SCRATCH_TEST)
uint8_t *norflash_test_get_pattern(uint32_t op_flag, uint32_t *ptr_len)
{
    static uint8_t patt0[] = {0x55, 0x55, 0xAA, 0xAA, 0x55, 0x55, 0xAA, 0xAA,
                              0xAA, 0xAA, 0x55, 0x55, 0xAA, 0xAA, 0x55, 0x55};

    static uint8_t patt1[] = {0xAA, 0xAA, 0x55, 0x55, 0xAA, 0xAA, 0x55, 0x55,
                              0x55, 0x55, 0xAA, 0xAA, 0x55, 0x55, 0xAA, 0xAA};

    static uint8_t patt2[] = {0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A,
                              0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A, 0x5A};

    static uint8_t patt3[] = {0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5,
                              0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5, 0xA5};

    static uint8_t patt4[] = {0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff,
                              0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00};

    static uint8_t patt5[] = {0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0x00, 0x00,
                              0x00, 0x00, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff};

    uint8_t *ptr_patt = NULL;
    uint32_t patt_len = 16;

    if (op_flag & FLASH_TEST_OP_WRITE_PATT0) {
        ptr_patt = patt0;
        TRACE(1, "use pattern[0], len=%d", patt_len);
    } else if (op_flag & FLASH_TEST_OP_WRITE_PATT1) {
        ptr_patt = patt1;
        TRACE(1, "use pattern[1], len=%d", patt_len);
    } else if (op_flag & FLASH_TEST_OP_WRITE_PATT2) {
        ptr_patt = patt2;
        TRACE(1, "use pattern[2], len=%d", patt_len);
    } else if (op_flag & FLASH_TEST_OP_WRITE_PATT3) {
        ptr_patt = patt3;
        TRACE(1, "use pattern[3], len=%d", patt_len);
    } else if (op_flag & FLASH_TEST_OP_WRITE_PATT4) {
        ptr_patt = patt4;
        TRACE(1, "use pattern[4], len=%d", patt_len);
    } else if (op_flag & FLASH_TEST_OP_WRITE_PATT5) {
        ptr_patt = patt5;
        TRACE(1, "use pattern[5], len=%d", patt_len);
    } else {
        ptr_patt = patt2;
        TRACE(1, "use default pattern[2], len=%d", patt_len);
    }
    if (ptr_len) {
        *ptr_len = patt_len;
    }
    return ptr_patt;
}

int norflash_full_chip_test(enum HAL_FLASH_ID_T id, uint32_t op_flag, uint32_t op_val)
{
    int err = 0;

    uint32_t i, j;
    uint32_t start_addr, addr;
    uint32_t total_size, block_size, page_size;
    uint32_t sector_cnt, sector_size;
    uint8_t *src_buf = (uint8_t *)flash_test_buff;
    uint32_t src_buf_len = sizeof(flash_test_buff);

    start_addr  = nf_base;
    total_size  = nf_tsize;
    block_size  = nf_bsize;
    sector_size = nf_ssize;
    page_size   = nf_psize;
    sector_cnt  = total_size / sector_size;

    ASSERT(src_buf_len >= sector_size, "[%s]: Bad src_buf_len=%d", __func__, src_buf_len);
    TRACE(1, "\n[%s]: start: id=%d, op_flag=%x, op_val=%x", __func__, id, op_flag, op_val);
    TRACE(1, "base=%X, total_size=%X, sector_size=%X, sector_cnt=%d", start_addr, total_size, sector_size, sector_cnt);

    if (op_flag & FLASH_TEST_OP_CHIP_ERASE) {
        TRACE(1, "full chip erase ...");
        FLASH_CALC_TIME_START();
        hal_norflash_erase_chip(id);
        FLASH_CALC_TIME_END();
    }
    if (op_flag & FLASH_TEST_OP_BLOCK_ERASE) {
        TRACE(1, "full chip block erase ...");
        FLASH_CALC_TIME_START();
        addr = start_addr;
        for (i = 0; i < total_size / block_size; i++) {
            hal_norflash_erase(id, addr, block_size);
            addr += block_size;
        }
        FLASH_CALC_TIME_END();
    }
    if (op_flag & FLASH_TEST_OP_SECTOR_ERASE) {
        TRACE(1, "full chip sector erase ...");
        FLASH_CALC_TIME_START();
        addr = start_addr;
        for (i = 0; i < total_size / sector_size; i++) {
            hal_norflash_erase(id, addr, sector_size);
            addr += sector_size;
        }
        FLASH_CALC_TIME_END();
    }
    if (op_flag & FLASH_TEST_OP_CHECK_FF) {
        TRACE(1, "check FF ...");
        FLASH_CALC_TIME_START();
        uint32_t *pt = (uint32_t *)start_addr;
        for (i = 0; i < total_size / 4; i++) {
            if (pt[i] != 0xFFFFFFFF) {
                TRACE(0, "data error1, [%x] = %x, should be 0xFFFFFFFF", (uint32_t)&pt[i], pt[i]);
                err++;
                if (err > 8) {
                    break;
                }
            }
        }
        FLASH_CALC_TIME_END();
        if (err > 0) {
            TRACE(1, "quit check data");
            goto _next;
        }
    }

    if (op_flag & FLASH_TEST_OP_WRITE_DATA) {
        TRACE(1, "fill pattern ...");
        FLASH_CALC_TIME_START();
        uint8_t *pd = (uint8_t *)src_buf;
        uint8_t *ptr_patt = NULL;
        uint32_t patt_len = 0;

        ptr_patt = norflash_test_get_pattern(op_flag, &patt_len);
        ASSERT(ptr_patt != NULL, "[%s]: null patt ptr", __func__);
        for (i = 0; i < sector_size / page_size; i++) {
            for (j = 0; j < page_size; j++) {
                pd[j] = ptr_patt[i % patt_len];
            }
            pd += page_size;
        }
        FLASH_CALC_TIME_END();
    }

    if (op_flag & FLASH_TEST_OP_SHOW_PATT) {
        TRACE(1, "show pattern ...");
        FLASH_CALC_TIME_START();
        addr = (uint32_t)src_buf;
        for (j = 0; j < sector_size / page_size; j++) {
            TRACE(1, "page[%d]:", j);
            uint8_t *pd = (uint8_t *)addr;
            for (i = 0; i < page_size; i += 16) {
                TRACE(1, "%2X %2X %2X %2X %2X %2X %2X %2X  %2X %2X %2X %2X %2X %2X %2X %2X",
                    pd[i+0],pd[i+1],pd[i+2],pd[i+3],pd[i+4],pd[i+5],pd[i+6],pd[i+7],
                    pd[i+8],pd[i+9],pd[i+10],pd[i+11],pd[i+12],pd[i+13],pd[i+14],pd[i+15]);
                FLASH_DELAY_TIME_US(500);
            }
            addr += page_size;
        }
        TRACE(1, "show pattern data end");
        FLASH_CALC_TIME_END();
    }

    if (op_flag & FLASH_TEST_OP_WRITE_DATA) {
        TRACE(1, "write flash ...");
        FLASH_CALC_TIME_START();
        addr = start_addr;
        for (i = 0; i < sector_cnt; i++) {
            hal_norflash_write(id, addr, (const uint8_t *)src_buf, sector_size);
            addr += sector_size;
        }
        FLASH_CALC_TIME_END();
    }

    if (op_flag & FLASH_TEST_OP_CHECK_DATA) {
        uint32_t *src;
        uint32_t *dst;
        TRACE(1, "read flash data ...");
        FLASH_CALC_TIME_START();
        addr = start_addr;
        for (i = 0; i < sector_cnt; i++) {
            src = (uint32_t *)src_buf;
            dst = (uint32_t *)addr;
            for (j = 0; j < sector_size / 4; j++) {
                if (src[j] != dst[j]) {
                    TRACE(1, "data error2, [%x]=%x, should be %x", (uint32_t)&dst[j], dst[j], src[j]);
                    err++;
                }
                if (err > 8) {
                    TRACE(1, "quit read flash data");
                    goto _next;
                }
            }
            addr += sector_size;
        }
        FLASH_CALC_TIME_END();
    }

_next:
    if (op_flag & FLASH_TEST_OP_SHOW_DATA) {
        uint32_t offs = 0, round_size = 0;
        uint32_t end_addr = 0, show_size = 0;
        uint32_t flash_end_addr = 0;

        FLASH_CALC_TIME_START();
        TRACE(1, "show flash data ...");
        if (op_flag & FLASH_TEST_OP_SHOW_PAGE_DATA) {
            round_size = page_size;
            show_size  = page_size;
        } else if (op_flag & FLASH_TEST_OP_SHOW_SECTOR_DATA) {
            round_size = sector_size;
            show_size  = sector_size;
        } else if (op_flag & FLASH_TEST_OP_SHOW_BLOCK_DATA) {
            round_size = block_size;
            show_size  = block_size;
        } else if (op_flag & FLASH_TEST_OP_SHOW_CHIP_DATA) {
            round_size = 16;
            show_size  = total_size - round_size;
        } else {
            round_size = 16;
            show_size  = total_size - round_size;
        }
        offs = op_val / round_size;
        addr = start_addr + offs;
        end_addr = addr + show_size;
        flash_end_addr = start_addr + total_size;

        TRACE(1, "op_val=%x, round_size=%x, offs=%x", op_val, round_size, offs);
        TRACE(1, "flash_start_addr=%x, flash_end_addr=%x", start_addr, flash_end_addr);
        TRACE(1, "addr=%x, end_addr=%x", addr, end_addr);
        if (addr > flash_end_addr || end_addr > flash_end_addr) {
            ASSERT(false, "[%s]: Bad addr=%x, end_addr=%x", __func__, addr, end_addr);
        }
        for (j = 0; j < show_size / page_size; j++) {
            TRACE(1, "[%08X] page[%d]:", addr, j);
            uint8_t *pd = (uint8_t *)addr;
            for (i = 0; i < page_size; i += 16) {
                TRACE(1, "%2X %2X %2X %2X %2X %2X %2X %2X  %2X %2X %2X %2X %2X %2X %2X %2X",
                    pd[i+0],pd[i+1],pd[i+2],pd[i+3],pd[i+4],pd[i+5],pd[i+6],pd[i+7],
                    pd[i+8],pd[i+9],pd[i+10],pd[i+11],pd[i+12],pd[i+13],pd[i+14],pd[i+15]);
                FLASH_DELAY_TIME_US(500);
            }
            addr += page_size;
        }
        TRACE(1, "show flash data end");
        FLASH_CALC_TIME_END();
    }

    if (op_flag & FLASH_TEST_OP_FINAL_CHIP_ERASE) {
        TRACE(1, "full chip erase ...");
        FLASH_CALC_TIME_START();
        hal_norflash_erase_chip(id);
        FLASH_CALC_TIME_END();
    }
    if (err) {
        TRACE(1, "#### FLASH FULL CHIP TEST ERROR ####, err=%d", err);
        return -1;
    } else {
        TRACE(1, ">>>> FLASH FULL CHIP TEST SUCCESS <<<<");
    }
    return 0;
}

int norflash_program_full_chip_sw_scratch_test(enum HAL_FLASH_ID_T id)
{
    int err = 0;
    uint32_t op_flag = 0;
    uint32_t op_val = 0;

    if (!FLASH_STATE_GET(FLASH_STATE_NEED_FULL_CHIP_SW_SCRATCH)) {
        TRACE(1, "skip full chip sw scratch test");
        return 0;
    }
    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_SCRATCH);

    op_flag = FLASH_TEST_OP_CHIP_ERASE
            | FLASH_TEST_OP_CHECK_FF
            | FLASH_TEST_OP_WRITE_PATT0
            | FLASH_TEST_OP_CHECK_DATA
            | FLASH_TEST_OP_SHOW_PATT
            | FLASH_TEST_OP_SHOW_SECTOR_DATA
            //| FLASH_TEST_OP_FINAL_CHIP_ERASE
            | 0;
    op_val = 0;
    err = norflash_full_chip_test(id, op_flag, op_val);
    if (err) {
        return err;
    }

    op_flag = FLASH_TEST_OP_CHIP_ERASE
            | FLASH_TEST_OP_CHECK_FF
            | FLASH_TEST_OP_WRITE_PATT1
            | FLASH_TEST_OP_CHECK_DATA
            | FLASH_TEST_OP_SHOW_PATT
            | FLASH_TEST_OP_SHOW_SECTOR_DATA
            | FLASH_TEST_OP_FINAL_CHIP_ERASE
            | 0;
    op_val = 0;
    err = norflash_full_chip_test(id, op_flag, op_val);
    if (err) {
        return err;
    }

    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_CE_RD);
    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_SCRATCH);

    TRACE(1, ">>>> FLASH FULL CHIP SW SCRATCH TEST SUCCESS <<<<");
    return 0;
}
#endif

nf_scrtst_info_t *norflash_get_scrtst_info(void)
{
    int i = 0,k=0xdead;
    uint8_t nfid[4] = {0};
    nf_scrtst_info_t *pi = scrtst_info;
    uint32_t scrnum = ARRAY_SIZE(scrtst_info);

    nfid[0] = flash_id[0];
    nfid[1] = flash_id[1];
    nfid[2] = flash_id[2];
    nfid[3] = 0;

    for (i = 0; i < scrnum; i++, pi++) {
        if ((pi->id[0] == nfid[0])
            && (pi->id[1] == nfid[1])
            && (pi->id[2] == nfid[2])) {
            if (pi->id[3] != 0) {
                uint32_t tmp[2] = {0};
                TRACE(0, "READ SFDP");
                norflash_get_sfdp(nf_id, SFDP_REG_SIGN, (uint8_t *)&tmp[0], 4);
                norflash_get_sfdp(nf_id, SFDP_REG_GRANU, (uint8_t *)&tmp[1], 4);
                nfid[3] = (tmp[1]>>16) & 0xFF;
                TRACE(0, "SFDP[00] = [%x], SFDP[30]=[%x], nfid[3]=%x", tmp[0],tmp[1], nfid[3]);
                if (pi->id[3] == nfid[3]) {
                    k = i;
                    break;
                }
            } else {
                k = i;
                break;
            }
        }
    }
    if (k == 0xdead) {
        TRACE(0, "%s: invalid norflash id[%x]-[%x]-[%x]", __func__, nfid[0],nfid[1],nfid[2]);
        if (nfid[0] == 0xC8) {
            k = 2;
        } else if (nfid[0] == 0x85) {
            k = 0;
        } else {
            k = 0;
        }
        ASSERT(false, "force set: name=%s, k=%d", scrtst_info[k].name, k);
    }

    return pi;
}

int norflash_program_scratch_test(void)
{
    int ret = 0;
    uint32_t i, j;
    uint32_t *pattern;
    uint32_t time;
    nf_scrtst_info_t *pi = NULL;
    uint32_t offs = 0, addr = 0;

    if (!FLASH_STATE_GET(FLASH_STATE_NEED_SCRATCH)) {
        TRACE(1, "skip scratch test");
        goto _exit;
    }
    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_SCRATCH);


    pi = norflash_get_scrtst_info();
    addr = nf_base;
    time = hal_sys_timer_get();

    uint16_t grp_num, page_num,erase_idx;
    TRACE(0, "Testing flash %s, id: %x-%x-%x", pi->name,pi->id[0],pi->id[1],pi->id[2]);

    grp_num   = pi->num[0];
    page_num  = pi->num[1];
    erase_idx = pi->num[2];
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
    TRACE(0, "grp_num=%d,page_num=%d,erase_idx=%d", grp_num, page_num, erase_idx);
#endif
    for (i = 0; i < grp_num; i++) {
        for (j = 0; j < page_num; j++) {
            if (pi->page[i][j].size == 0) {
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
                TRACE(0, "pi.page[%d][%d].size=0, skip",i,j);
#endif
                continue;
            }
            offs = pi->page[i][j].offs;
#ifdef FLASH_DUAL_CHIP
            if (norflaship_get_dual_chip_mode(nf_id)) {
                offs =  offs * 2;
            }
#endif

            pattern = (uint32_t *)(pi->page[i][j].pd);

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
            TRACE(0, "addr: %x, write pattern: %x %x %x %x %x %x %x %x", addr+offs,
                pattern[0],pattern[1],pattern[2],pattern[3],
                pattern[4],pattern[5],pattern[6],pattern[7]);
#endif
            if (FLASH_STATE_GET(FLASH_STATE_NEED_PART_ERASE)) {
                ret = norflash_test_page_w2_r_with_erase(addr + offs, pattern);
            } else {
                ret = norflash_test_page_w2_r_no_erase(addr + offs, pattern);
            }
            if (ret) {
                TRACE(0, "norflash_test_page_w_r_no_erase fail: pattern[0]=0x%08X", pattern[0]);
                goto _exit;
            }
        }
        offs = pi->page[i][0].offs;
#ifdef FLASH_DUAL_CHIP
        if (norflaship_get_dual_chip_mode(nf_id)) {
            offs =  offs * 2;
        }
#endif

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
        TRACE(0, "erase sector, offs=%x", offs);
#endif
        ret = norflash_test_sector_erase(addr + offs);

        offs = pi->page[i][erase_idx].offs;
#ifdef FLASH_DUAL_CHIP
        if (norflaship_get_dual_chip_mode(nf_id)) {
            offs =  offs * 2;
        }
#endif
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
        TRACE(0, "erase sector, offs=%x", offs);
#endif
        ret = norflash_test_sector_erase(addr + offs);
        if (ret) {
            TRACE(0, "norflash_test_sector_erase fail");
            goto _exit;
        }
    }

    TRACE(0, "%s: %5u ms", __func__, TICKS_TO_MS(hal_sys_timer_get() - time));

    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_SCRATCH);

#ifdef NORFLASH_CHIP_ERASE_PART_READ_TEST
    ret = norflash_test_chip_erase_part_read(flash_read_mode);
#else
    ret = norflash_test_chip_erase();
#endif
    if (ret) {
        TRACE(0, "norflash_test_chip_erase fail");
        goto _exit;
    }
_exit:
    return ret;
}

int norflash_erase_program_test(void)
{
    int ret = 0;
    uint32_t time;

    TRACE(0, "%s", __func__);
    time = hal_sys_timer_get();

#if defined(NORFLASH_SCRATCH_TEST)
    ret = norflash_test_chip_erase();
    if (ret) {
        TRACE(0, "norflash_test_chip_erase fail");
        goto _exit;
    }

    ret = norflash_program_scratch_test();
    if (ret) {
        TRACE(0, "norflash_program_scratch_tst fail");
        goto _exit;
    }
#elif defined(NORFLASH_FULL_CHIP_SCRATCH_TEST)
    ret = norflash_program_full_chip_scratch_test(nf_id);
    if (ret) {
        TRACE(0, "norflash_program_scratch_tst fail");
        goto _exit;
    }
#elif defined(NORFLASH_FULL_CHIP_SW_SCRATCH_TEST)
    ret = norflash_program_full_chip_sw_scratch_test(nf_id);
    if (ret) {
        TRACE(0, "norflash_program_sw_scratch_tst fail");
        goto _exit;
    }
#endif

#ifdef NORFLASH_RAND_ACCESS_TEST
    ret = norflash_rand_access();
    if (ret) {
        TRACE(0, "norflash_rand_access fail");
        goto _exit;
    }
#endif
    TRACE(0, "%s:done: %5u ms", __func__, TICKS_TO_MS(hal_sys_timer_get() - time));
_exit:
    return ret;

}

int gd_norflash_test_kgd(void)
{
    uint8_t flash_unique_id[HAL_NORFLASH_UNIQUE_ID_LEN+HAL_NORFLASH_CP_ID_LEN] = {0};
#ifdef FLASH_DUAL_CHIP
    uint8_t flash_unique_id1[HAL_NORFLASH_UNIQUE_ID_LEN+HAL_NORFLASH_CP_ID_LEN] = {0};
    if (norflaship_get_dual_chip_mode(nf_id)) {
        hal_norflash_dual_chip_get_unique_id(nf_id, flash_unique_id, flash_unique_id1, HAL_NORFLASH_UNIQUE_ID_LEN+HAL_NORFLASH_CP_ID_LEN);
    } else
#endif
    {
        hal_norflash_get_unique_id(nf_id, flash_unique_id, HAL_NORFLASH_UNIQUE_ID_LEN+HAL_NORFLASH_CP_ID_LEN);
    }

    if (flash_unique_id[16] == 0xc8 && flash_unique_id[17] == 0x01) {
        TRACE(0, "GD: KGD good ID %x-%x", flash_unique_id[16], flash_unique_id[17]);
#ifdef FLASH_DUAL_CHIP
        if (norflaship_get_dual_chip_mode(nf_id) &&
        (flash_unique_id1[16] != 0xc8 || flash_unique_id1[17] != 0x01)) {
            TRACE(0, "GD DUAL FLASH: KGD bad ID %x-%x", flash_unique_id1[16], flash_unique_id1[17]);
        } else
#endif
        {
            return 0;
        }
    } else {
        TRACE(0, "GD: KGD bad ID %x-%x", flash_unique_id[16], flash_unique_id[17]);
    }

    return -1;
}

int gd_norflash_test(void)
{
    int ret = 0;

    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_CID);
    ret = gd_norflash_test_kgd();
    if (ret) {
        TRACE(0, "norflash_test_kgd fail");
        goto _exit;
    }
    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_CID);

    ret = norflash_erase_program_test();

_exit:
    return ret;
}

int puya_norflash_test_kgd(void)
{
    uint8_t flash_unique_id[HAL_NORFLASH_UNIQUE_ID_LEN] = {0};
#ifdef FLASH_DUAL_CHIP
    uint8_t flash_unique_id1[HAL_NORFLASH_UNIQUE_ID_LEN] = {0};
    if (norflaship_get_dual_chip_mode(nf_id)) {
        hal_norflash_dual_chip_get_unique_id(nf_id, flash_unique_id, flash_unique_id1, HAL_NORFLASH_UNIQUE_ID_LEN);
    } else
#endif
    {
        hal_norflash_get_unique_id(nf_id, flash_unique_id, HAL_NORFLASH_UNIQUE_ID_LEN);
    }

    if (flash_unique_id[15] == 0x78) {
        TRACE(0, "PUYA: KGD good ID %x", flash_unique_id[15]);
#ifdef FLASH_DUAL_CHIP
        if (norflaship_get_dual_chip_mode(nf_id) && flash_unique_id1[15] != 0x78) {
            TRACE(0, "PUYA DUAL FLASH: KGD bad ID %x", flash_unique_id1[15]);
        } else
#endif
        {
            return 0;
        }
    } else {
        TRACE(0, "PUYA: KGD bad ID %x", flash_unique_id[15]);
    }

    return -1;
}

int sk_norflash_test_kgd(void)
{
    uint8_t flash_unique_id[HAL_NORFLASH_UNIQUE_ID_LEN] = {0};
    uint8_t cpid;

    hal_norflash_get_unique_id(nf_id, flash_unique_id, sizeof(flash_unique_id));

    TRACE(0, "%02x %02x %02x %02x %02x %02x %02x %02x",
        flash_unique_id[0],flash_unique_id[1],
        flash_unique_id[2],flash_unique_id[3],
        flash_unique_id[4],flash_unique_id[5],
        flash_unique_id[6],flash_unique_id[7]);

    TRACE(0, "%02x %02x %02x %02x %02x %02x %02x %02x",
        flash_unique_id[8],flash_unique_id[7],
        flash_unique_id[10],flash_unique_id[11],
        flash_unique_id[12],flash_unique_id[13],
        flash_unique_id[14],flash_unique_id[15]);

    cpid = flash_unique_id[14];
    if (cpid == 0x01) {
        TRACE(0, "SK: KGD good ID %x", cpid);
        return 0;
    } else {
        TRACE(0, "SK: KGD bad ID %x", cpid);
        return -1;
    }
}

int zb_norflash_test_kgd(void)
{
    uint8_t flash_unique_id[HAL_NORFLASH_UNIQUE_ID_LEN] = {0};

    hal_norflash_get_unique_id(nf_id, flash_unique_id, sizeof(flash_unique_id));

    TRACE(0, "%x, %x, %x, %x",flash_unique_id[0],
        flash_unique_id[1],flash_unique_id[2],flash_unique_id[15]);
    if (((flash_unique_id[0] & 0xf) == 0x05) || ((flash_unique_id[0] & 0xf) == 0x06) ||
            ((flash_unique_id[0] & 0xf) == 0x09)){
        TRACE(0, "ZB: KGD good ID %x", flash_unique_id[0]);
        return 0;
    } else {
        TRACE(0, "ZB: KGD bad ID %x", flash_unique_id[0]);
        return -1;
    }
}

int xm_norflash_test_kgd(void)
{
    uint8_t flash_unique_id[HAL_NORFLASH_UNIQUE_ID_LEN] = {0};

    hal_norflash_get_unique_id(nf_id, flash_unique_id, sizeof(flash_unique_id));

    TRACE(0, "%x, %x, %x, %x",flash_unique_id[0],
        flash_unique_id[1],flash_unique_id[2],flash_unique_id[15]);
    if ((flash_unique_id[9] & 0xFF) == 0x3A) {
        TRACE(0, "XM: KGD good ID %x", flash_unique_id[0]);
        return 0;
    } else {
        TRACE(0, "XM: KGD bad ID %x", flash_unique_id[0]);
        return -1;
    }
}

int puya_norflash_test(void)
{
    int ret = 0;

    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_CID);
    ret = puya_norflash_test_kgd();
    if (ret) {
        TRACE(0, "norflash_test_kgd fail");
        goto _exit;
    }
    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_CID);

    ret = norflash_erase_program_test();

_exit:
    return ret;
}

int sk_norflash_test(void)
{
    int ret = 0;

    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_CID);
    ret = sk_norflash_test_kgd();
    if (ret) {
        TRACE(0, "norflash_test_kgd fail");
        goto _exit;
    }
    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_CID);

    ret = norflash_erase_program_test();

_exit:
    return ret;
}

int zb_norflash_test(void)
{
    int ret = 0;

    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_CID);
    ret = zb_norflash_test_kgd();
    if (ret) {
        TRACE(0, "norflash_test_kgd fail");
        goto _exit;
    }
    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_CID);

    ret = norflash_erase_program_test();

_exit:
    return ret;
}

int xm_norflash_test(void)
{
    int ret = 0;

    norflash_test_set_case_tag(MTEST_CASE_NORFLASH_CID);
    ret = xm_norflash_test_kgd();
    if (ret) {
        TRACE(0, "norflash_test_kgd fail");
        goto _exit;
    }
    norflash_test_set_pass_state(MTEST_CASE_NORFLASH_CID);

    ret = norflash_erase_program_test();

_exit:
    return ret;
}

int norflash_test(void *arguments)
{
    int err = 0;
    uint32_t time;
    uint32_t i;
    uint8_t chip_id;

#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 1)
    TRACE(0, "%s", __func__);
#endif

    hal_cmu_simu_tag(MTEST_MODULE_NORFLASH);
    mem_test_set_module_tag(MTEST_MODULE_NORFLASH);

    time = hal_sys_timer_get();

    err = test_norflash_init();
    if (err) {
        goto _exit;
    }

    for (i = 0; i < FLASH_NUM; i++) {
        norflash_switch_info(i);
        chip_id = flash_id[0];
        norflash_test_init_state(chip_id);
        switch (chip_id) {
        case NORFLASH_GD_ID_PREFIX:
            TRACE(0, "GD flash");
            err = gd_norflash_test();
            break;
        case NORFLASH_PUYA_ID_PREFIX:
            TRACE(0, "PUYA flash");
            err = puya_norflash_test();
            break;
        case NORFLASH_SK_ID_PREFIX:
            TRACE(0, "SK flash");
            err = sk_norflash_test();
            break;
        case NORFLASH_ZBIT_ID_PREFIX:
            TRACE(0, "ZB flash");
            err = zb_norflash_test();
            break;
        case NORFLASH_XMC_ID_PREFIX:
            TRACE(0, "XMC flash");
            err = xm_norflash_test();
            break;
        default:
            TRACE(0, "unknown flash");
            err = norflash_erase_program_test();
            break;
        }
        if (!err) {
            norflash_test_set_device_state(nf_id);
        } else {
            TRACE(0, "%s: flash dev[%d] test failed", __func__, i);
            break;
        }
    }
    TRACE(0, "%s:done: %5u ms", __func__, TICKS_TO_MS(hal_sys_timer_get() - time));

_exit:
    if (err) {
        TRACE(2,"%s: test fail ###, err=%d", __func__, err);
        mem_test_save_error2(MTEST_ERRCODE_NF, chk_addr, chk_val, exp_val);
        mem_test_update_info();
        hal_cmu_simu_fail();
        test_exit();
    } else {
        TRACE(1,"%s: test success", __func__);
    }
    return 0;
}

static void norflash_fill_page_data(uint8_t *buf, uint32_t size, uint32_t seed)
{
    uint32_t i;

    ASSERT(buf != NULL, "[%s]: null ptr", __func__);
    for (i = 0; i < size; i++) {
        buf[i] = seed++;
    }
}

int norflash_block_ewr_test(uint32_t offset, uint32_t block_size)
{
    int err = 0;
    uint32_t i, j;
    enum HAL_FLASH_ID_T id = nf_id;
    uint32_t start_addr = nf_base;
    uint32_t bsize = block_size;
    uint8_t *data_buf = (uint8_t *)flash_test_buff;
    uint32_t data_size = nf_psize;

    TRACE(1, "[%s]: test start, offset=%x, block_size=%x", __func__, offset, block_size);

    ASSERT(data_size <= sizeof(flash_test_buff), "[%s]: Bad data_size(%d) > %d",
        __func__, data_size, sizeof(flash_test_buff));

    offset = (offset / bsize) * bsize;

    start_addr = nf_base + offset;
    TRACE(1, "flash erase [%08X %08X] ...", start_addr, start_addr + bsize);
    FLASH_CALC_TIME_START();
    hal_norflash_erase(id, start_addr, bsize);
    FLASH_CALC_TIME_END();

    start_addr = nf_base + offset;
    TRACE(1, "flash write [%08X %08X] ...", start_addr, start_addr + bsize);
    FLASH_CALC_TIME_START();
    for (i = 0; i < bsize / data_size; i++) {
        norflash_fill_page_data(data_buf, data_size, i);
        hal_norflash_write(id, start_addr, data_buf, data_size);
        start_addr += data_size;
    }
    FLASH_CALC_TIME_END();

    start_addr = nf_base + offset;
    TRACE(1, "flash read [%08X %08X] ...", start_addr, start_addr + bsize);
    FLASH_CALC_TIME_START();
    for (i = 0; i < bsize / data_size; i++) {
        norflash_fill_page_data(data_buf, data_size, i);
        uint8_t *pt = (uint8_t *)start_addr;
        for (j = 0; j < data_size; j++) {
            if (pt[j] != data_buf[j]) {
                TRACE(1, "data error [%08X] = %02X, should be %02X", (int)&pt[j], pt[j], data_buf[j]);
                err++;
            }
            if (err > 10) {
                goto _end;
            }
        }
        start_addr += data_size;
    }

_end:
    FLASH_CALC_TIME_END();
    if (err) {
        TRACE(1, "[%s]: test error, err=%d", __func__, err);
    } else {
        TRACE(1, "[%s]: test success", __func__);
    }
    return err;
}

int norflash_simple_test(void *arguments)
{
    int err = 0;
    uint32_t i;

    hal_cmu_simu_tag(MTEST_MODULE_NORFLASH);
    mem_test_set_module_tag(MTEST_MODULE_NORFLASH);

    err = test_norflash_init();
    if (err) {
        goto test_exit;
    }
    for (i = 0; i < FLASH_NUM; i++) {
        norflash_switch_info(i);
        err = norflash_block_ewr_test(0, nf_psize*16);
        if (err) {
            TRACE(0, "[%s]: block ewr test error, %d", __func__, err);
            break;
        }
    }

test_exit:
    if (err) {
        TRACE(0,"### NORFLASH PRE PMU TEST ERROR ###, err=%d", err);
        mem_test_save_error2(MTEST_ERRCODE_NF, 0, 0, err);
        mem_test_update_info();
        hal_cmu_simu_fail();
        test_exit();
    } else {
        TRACE(0,">>>> NORFLASH PRE PMU TEST SUCCESS <<<<");
    }
	return err;
}

MTEST_CASE_DEF(norflash_test_inst,
    "NORFLASH_TEST",
    MTEST_MODULE_NORFLASH,
    MTEST_CASE_NORFLASH_SCRATCH,
    MTEST_ERRCODE_NF,
    norflash_test,
    NULL,
    NULL);

#endif
