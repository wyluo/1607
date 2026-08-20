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
#include "stdlib.h"
#include "hal_cache.h"
#include "hal_psram.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "plat_addr_map.h"
#include "mem_test.h"

#ifdef PSRAM_PROD_TEST

#ifdef PSRAM_PROD_CACHE
#define PSRAM_CACHE_TEST                    1
#define PSRAM_TEST_BASE                     PSRAM_BASE
#define PSRAM_EN_CACHE
#else
#define PSRAM_CACHE_TEST                    0
#define PSRAM_TEST_BASE                     PSRAM_NC_BASE
#endif

#define PSRAM_CHIP_ROW_NUM                  16*1024

static uint32_t gen_index(uint8_t i)
{
    uint32_t index, offset;
    uint32_t j;

    j = 4;
    if (i <= j) {
        return i;
    }
    index = j;
    offset = 2;
    while (j < i) {
        index += offset;
        j++;
        if ((j & 1) == 0) {
            offset *= 2;
        }
    }

    return index;
}

static uint8_t gen_pattern_8(uint8_t pattern, uint8_t i)
{
    return pattern + i;
}

static uint16_t gen_pattern_16(uint16_t pattern, uint8_t i)
{
    return pattern + ((i << 0) | (i << 8));
}

static uint32_t gen_pattern_32(uint32_t pattern, uint8_t i)
{
    return pattern + ((i << 0) | (i << 8) | (i << 16) | (i << 24));
}

POSSIBLY_UNUSED
int psram_cache_rw8_test(uint32_t cached_addr, uint32_t uncached_addr, enum HAL_CACHE_ID_T id)
{
    volatile uint8_t *c_addr = (volatile uint8_t *)cached_addr;
    volatile uint8_t *nc_addr = (volatile uint8_t *)uncached_addr;
    int i;
    const int word_cnt = 16;
    const uint8_t cached_pattern = 0x5a;
    const uint8_t uncached_pattern = 0xe3;
    volatile uint8_t *test_addr = NULL;
    uint32_t test_val = 0;
    uint32_t expect_val = 0;
    uint32_t line;

    if (PSRAM_CACHE_TEST) {
        for (i = 0; i < word_cnt; i++) {
            c_addr[gen_index(i)] = gen_pattern_8(cached_pattern, i);
            __DSB();
        }
        hal_psram_write_buffer_invalidate();
        for (i = 0; i < word_cnt; i++) {
            test_addr = &c_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_8(cached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
        for (i = 0; i < word_cnt; i++) {
            nc_addr[gen_index(i)];
        }

#ifdef __ARM_ARCH_ISA_ARM
        for (i = 0; i < word_cnt; i++) {
            nc_addr[gen_index(i)] = gen_pattern_8(uncached_pattern, i);
            __DSB();
        }
        hal_psram_write_buffer_invalidate();
        for (i = 0; i < word_cnt; i++) {
            test_addr = &nc_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_8(uncached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
#endif
        hal_cache_sync_all(id);
        for (i = 0; i < word_cnt; i++) {
            test_addr = &nc_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = c_addr[gen_index(i)];
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
            expect_val = gen_pattern_8(cached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
    }

    for (i = 0; i < word_cnt; i++) {
        nc_addr[gen_index(i)] = gen_pattern_8(uncached_pattern, i);
        __DSB();
    }
    hal_psram_write_buffer_invalidate();
    for (i = 0; i < word_cnt; i++) {
        test_addr = &nc_addr[gen_index(i)];
        test_val = *test_addr;
        expect_val = gen_pattern_8(uncached_pattern, i);
        //TRACE_IMM(0, "1:rw8/check: [%p] 0x%08X vs 0x%08X", test_addr, test_val, expect_val);
        if (test_val != expect_val) {
            line = __LINE__;
                goto _err;
        }
        if (PSRAM_CACHE_TEST) {
            test_addr = &c_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_8(cached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
    }

    if (PSRAM_CACHE_TEST) {
        hal_cache_invalidate(id, (uint32_t)&c_addr[gen_index(0)], (gen_index(word_cnt - 1) + 1) * sizeof(c_addr[0]));
        for (i = 0; i < word_cnt; i++) {
            test_addr = &c_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_8(uncached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
            test_addr = &nc_addr[gen_index(i)];
            test_val = *test_addr;
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
    }

    return 0;

_err:
    TRACE_IMM(0, "%s:Error@line %u: [%p] 0x%08X != 0x%08X", __func__, line, test_addr, test_val, expect_val);
    hal_cmu_simu_fail();
    return 1;
}

POSSIBLY_UNUSED
int psram_cache_rw16_test(uint32_t cached_addr, uint32_t uncached_addr, enum HAL_CACHE_ID_T id)
{
    volatile uint16_t *c_addr = (volatile uint16_t *)cached_addr;
    volatile uint16_t *nc_addr = (volatile uint16_t *)uncached_addr;
    int i;
    const int word_cnt = 16;
    const uint16_t cached_pattern = 0xbe57;
    const uint16_t uncached_pattern = (uint16_t)~0xbe57;
    volatile uint16_t *test_addr = NULL;
    uint32_t test_val = 0;
    uint32_t expect_val = 0;
    uint32_t line;

    if (PSRAM_CACHE_TEST) {
        for (i = 0; i < word_cnt; i++) {
            c_addr[gen_index(i)] = gen_pattern_16(cached_pattern, i);
            __DSB();
        }
        hal_psram_write_buffer_invalidate();
        for (i = 0; i < word_cnt; i++) {
            test_addr = &c_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_16(cached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
        for (i = 0; i < word_cnt; i++) {
            nc_addr[gen_index(i)];
        }

#ifdef __ARM_ARCH_ISA_ARM
        for (i = 0; i < word_cnt; i++) {
            nc_addr[gen_index(i)] = gen_pattern_16(uncached_pattern, i);
            __DSB();
        }
        hal_psram_write_buffer_invalidate();
        for (i = 0; i < word_cnt; i++) {
            test_addr = &nc_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_16(uncached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
#endif
        hal_cache_sync_all(id);
        for (i = 0; i < word_cnt; i++) {
            test_addr = &nc_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = c_addr[gen_index(i)];
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
            expect_val = gen_pattern_16(cached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
    }

    for (i = 0; i < word_cnt; i++) {
        nc_addr[gen_index(i)] = gen_pattern_16(uncached_pattern, i);
        __DSB();
    }
    hal_psram_write_buffer_invalidate();
    for (i = 0; i < word_cnt; i++) {
        test_addr = &nc_addr[gen_index(i)];
        test_val = *test_addr;
        expect_val = gen_pattern_16(uncached_pattern, i);
        //TRACE_IMM(0, "1:rw16/check: [%p] 0x%08X vs 0x%08X", test_addr, test_val, expect_val);
        if (test_val != expect_val) {
            line = __LINE__;
                goto _err;
        }
        if (PSRAM_CACHE_TEST) {
            test_addr = &c_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_16(cached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
    }

    if (PSRAM_CACHE_TEST) {
        hal_cache_invalidate(id, (uint32_t)&c_addr[gen_index(0)], (gen_index(word_cnt - 1) + 1) * sizeof(c_addr[0]));
        for (i = 0; i < word_cnt; i++) {
            test_addr = &c_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_16(uncached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
            test_addr = &nc_addr[gen_index(i)];
            test_val = *test_addr;
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
    }

    return 0;

_err:
    TRACE_IMM(0, "%s:Error@line %u: [%p] 0x%08X != 0x%08X", __func__, line, test_addr, test_val, expect_val);
    hal_cmu_simu_fail();
    return 1;
}

POSSIBLY_UNUSED
int psram_cache_rw32_test(uint32_t cached_addr, uint32_t uncached_addr, enum HAL_CACHE_ID_T id)
{
    volatile uint32_t *c_addr = (volatile uint32_t *)cached_addr;
    volatile uint32_t *nc_addr = (volatile uint32_t *)uncached_addr;
    int i;
    const int word_cnt = 16;
    const uint32_t cached_pattern = 0x12345678;
    const uint32_t uncached_pattern = 0xabcdef01;
    volatile uint32_t *test_addr = NULL;
    uint32_t test_val = 0;
    uint32_t expect_val = 0;
    uint32_t line;

    if (PSRAM_CACHE_TEST) {
        for (i = 0; i < word_cnt; i++) {
            c_addr[gen_index(i)] = gen_pattern_32(cached_pattern, i);
            __DSB();
        }
        hal_psram_write_buffer_invalidate();
        for (i = 0; i < word_cnt; i++) {
            test_addr = &c_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_32(cached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
        for (i = 0; i < word_cnt; i++) {
            nc_addr[gen_index(i)];
        }

#ifdef __ARM_ARCH_ISA_ARM
        for (i = 0; i < word_cnt; i++) {
            nc_addr[gen_index(i)] = gen_pattern_32(uncached_pattern, i);
            __DSB();
        }
        hal_psram_write_buffer_invalidate();
        for (i = 0; i < word_cnt; i++) {
            test_addr = &nc_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_32(uncached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
#endif
        hal_cache_sync_all(id);
        for (i = 0; i < word_cnt; i++) {
            test_addr = &nc_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = c_addr[gen_index(i)];
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
            expect_val = gen_pattern_32(cached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
    }

    for (i = 0; i < word_cnt; i++) {
        nc_addr[gen_index(i)] = gen_pattern_32(uncached_pattern, i);
        __DSB();
    }
    hal_psram_write_buffer_invalidate();
    for (i = 0; i < word_cnt; i++) {
        test_addr = &nc_addr[gen_index(i)];
        test_val = *test_addr;
        expect_val = gen_pattern_32(uncached_pattern, i);
        //TRACE_IMM(0, "rw32/check: [%p] 0x%08X vs 0x%08X", test_addr, test_val, expect_val);
        if (test_val != expect_val) {
            line = __LINE__;
                goto _err;
        }
        if (PSRAM_CACHE_TEST) {
            test_addr = &c_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_32(cached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
    }

    if (PSRAM_CACHE_TEST) {
        hal_cache_invalidate(id, (uint32_t)&c_addr[gen_index(0)], (gen_index(word_cnt - 1) + 1) * sizeof(c_addr[0]));
        for (i = 0; i < word_cnt; i++) {
            test_addr = &c_addr[gen_index(i)];
            test_val = *test_addr;
            expect_val = gen_pattern_32(uncached_pattern, i);
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
            test_addr = &nc_addr[gen_index(i)];
            test_val = *test_addr;
            if (test_val != expect_val) {
                line = __LINE__;
                goto _err;
            }
        }
    }

    return 0;

_err:
    TRACE_IMM(0, "%s:Error@line %u: [%p] 0x%08X != 0x%08X", __func__, line, test_addr, test_val, expect_val);
    hal_cmu_simu_fail();
    return 1;
}

static void psram_init(void)
{
#ifndef __ARM_ARCH_ISA_ARM
#ifdef PSRAM_EN_CACHE
    hal_cache_enable(HAL_CACHE_ID_I_CACHE);
    hal_cache_writebuffer_enable(HAL_CACHE_ID_D_CACHE);
    hal_cache_writeback_enable(HAL_CACHE_ID_D_CACHE);
    hal_cache_enable(HAL_CACHE_ID_D_CACHE);
#endif
#if !defined(PSRAM_WINDOW_TEST_FT)
    hal_psram_init();
#endif
#endif
}

static void mem_test_psram_init_state(void)
{
    mem_test_set_module_state(MTEST_MODULE_PSRAM, MTEST_CASE_PSRAM_RW32, MEM_TEST_FAILED);
#ifdef PSRAM_PROD_FULL
    mem_test_set_module_state(MTEST_MODULE_PSRAM, MTEST_CASE_PSRAM_RW16, MEM_TEST_FAILED);
    mem_test_set_module_state(MTEST_MODULE_PSRAM, MTEST_CASE_PSRAM_RW8,  MEM_TEST_FAILED);
#endif
}

POSSIBLY_UNUSED
static void psram_set_pass_state(int tc)
{
    mem_test_set_module_state(MTEST_MODULE_PSRAM, (enum MTEST_CASE_T)tc, MEM_TEST_PASSED);
}

POSSIBLY_UNUSED
static void psram_set_case_tag(int tc)
{
	mem_test_set_module_case_tag((enum MTEST_CASE_T)tc);
}

#define PSRAM_WRITE32(reg, val) \
    do { \
        *(volatile uint32_t *)(reg) = val; \
    } while(0)

#define PSRAM_WRITE16(reg, val) \
    do { \
        *(volatile uint16_t *)(reg) = val; \
    } while(0)

#define PSRAM_READ16(reg) \
    (*((volatile uint16_t *)(reg)))

#define PSRAM_READ32(reg) \
    (*((volatile uint32_t *)(reg)))

static int psram_check_16bit(uint32_t addr, uint16_t val)
{
    uint16_t v = PSRAM_READ16(addr);

    if (v != val) {
        TRACE(0, "    ERROR: address 0x%08x, val 0x%04x, expect 0x%04x", addr, v, val);
        return 1;
    }
    return 0;
}

static int psram_check_32bit(uint32_t addr, uint32_t val)
{
    uint32_t v = PSRAM_READ32(addr);

    if (v != val) {
        TRACE(0, "    ERROR: address 0x%08x, val 0x%08x, expect 0x%08x", addr, v, val);
        return 1;
    }
    return 0;
}

static int bonding_test(void)
{
    int err = 0;
    uint32_t addr = PSRAM_TEST_BASE;

    for (int j = 0; j <= 8; j++) {
        uint8_t c = 1 << j;
        uint16_t v = (c << 8) | c;
        PSRAM_WRITE16(addr, ~v);
        err += psram_check_16bit(addr, ~v);
        PSRAM_WRITE16(addr, v);
        err += psram_check_16bit(addr, v);
    }

    if (err) {
        TRACE(0, "PSRAM bonding test ... FAILED, %d errors", err);
    } else {
        TRACE(0, "PSRAM bonding test ... OKAY");
    }
    return err;
}

static int die_chipping_test(void)
{
    int err = 0;
    uint32_t row, col, addr, pattern;
    uint32_t row_num = PSRAM_CHIP_ROW_NUM;

    pattern = 0x5555aaaa;
    for (row = 0; row < row_num; row++) {
        for (col = 0; col < 16; col += 4) {
            addr = PSRAM_TEST_BASE + row * 2048 + col;
            PSRAM_WRITE32(addr, pattern);
        }
        for (col = 0x3F8; col < 0x40E; col += 8) {
            addr = PSRAM_TEST_BASE + row * 2048 + col;
            PSRAM_WRITE32(addr, pattern);
        }
    }
    for (row = 0; row < row_num; row++) {
        for (col = 0; col < 16; col += 4) {
            addr = PSRAM_TEST_BASE + row * 2048 + col;
            err += psram_check_32bit(addr, pattern);
        }
        for (col = 0x3F8; col < 0x40E; col += 8) {
            addr = PSRAM_TEST_BASE + row * 2048 + col;
            err += psram_check_32bit(addr, pattern);
        }
    }

    if (err) {
        TRACE(0, "PSRAM die chipping test ... FAILED, %d errors", err);
    } else {
        TRACE(0, "PSRAM die chipping test ... OKAY");
    }
    return err;
}

static int reduced_arrary_test(void)
{
    int err = 0;
    uint32_t row, col, addr, pattern;
    uint32_t row_num = PSRAM_CHIP_ROW_NUM;
    // diagonal array test
    pattern = 0xffff0000;
    for (row = 0; row < row_num; row++) {
        col = (row % 512) * 2;
        addr = PSRAM_TEST_BASE + row * 2048 + col;
        if (row % 2 == 0) {
            PSRAM_WRITE32(addr, pattern);
        } else {
            PSRAM_WRITE32(addr, ~pattern);
        }
    }
    for (row = 0; row < row_num; row++) {
        col = (row % 512) * 2;
        addr = PSRAM_TEST_BASE + row * 2048 + col;
        if (row % 2 == 0) {
            err += psram_check_32bit(addr, pattern);
        } else {
            err += psram_check_32bit(addr, ~pattern);
        }
    }
    // 1/64 array test
    pattern = 0x0f00f0ff;
    for (row = 0; row < row_num; row++) {
        for (col = 0; col < 16; col += 4) {
            addr = PSRAM_TEST_BASE + row * 2048 + col;
            if (row % 2 == 0) {
                PSRAM_WRITE32(addr, pattern);
            } else {
                PSRAM_WRITE32(addr, ~pattern);
            }
            pattern = ~pattern;
        }
    }
    pattern = 0x0f00f0ff;
    for (row = 0; row < row_num; row++) {
        for (col = 0; col < 16; col += 4) {
            addr = PSRAM_TEST_BASE + row * 2048 + col;
            if (row % 2 == 0) {
                err += psram_check_32bit(addr, pattern);
            } else {
                err += psram_check_32bit(addr, ~pattern);
            }
            pattern = ~pattern;
        }
    }

    if (err) {
        TRACE(0, "PSRAM reduced array test ... FAILED, %d errors", err);
    } else {
        TRACE(0, "PSRAM reduced array test ... OKAY");
    }
    return err;
}

static int psram_do_test(void)
{
    int ret = 0;
    // high speed test psram_speed=200 use bbpll
    ret += bonding_test();
    ret += die_chipping_test();
    ret += reduced_arrary_test();
    return ret;
}

static void psram_programmer_deinit(void)
{
#ifdef PSRAM_EN_CACHE
    hal_cache_disable(HAL_CACHE_ID_I_CACHE);
    hal_cache_disable(HAL_CACHE_ID_D_CACHE);
    hal_cache_wrap_disable(HAL_CACHE_ID_I_CACHE);
    hal_cache_wrap_disable(HAL_CACHE_ID_D_CACHE);
    hal_cache_writebuffer_disable(HAL_CACHE_ID_D_CACHE);
    hal_cache_writeback_disable(HAL_CACHE_ID_D_CACHE);
#endif
    mem_test_restore_clock();
    mem_test_restore_vcore_volt();
}

int psram_prod_test(void *arguments)
{
    int ret = 0;
    uint32_t time = 0;

    TRACE(1, "%s:ADDR BASE START:0x%x SIZE:0x%x", __func__, PSRAM_TEST_BASE, PSRAM_SIZE);
    hal_cmu_simu_tag(MTEST_MODULE_PSRAM);
    mem_test_set_module_tag(MTEST_MODULE_PSRAM);
    mem_test_psram_init_state();

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
    TR_INFO(0, "SYS_CPU_FREQ: REAL=%u", hal_sys_timer_calc_cpu_freq(5, 0));

    psram_init();

    hal_psram_dump_mr();

    time = flash_hal_sys_timer_get();

    ret = psram_do_test();

    psram_programmer_deinit();
    TRACE(1,"PSRAM COST TIME: %5u us", TICKS_TO_US(flash_hal_sys_timer_get() - time));
    if (ret) {
        TRACE(1,"========> PSRAM TEST ERROR ###: %d", ret);
        hal_cmu_simu_fail();
        mem_test_save_error2(ret, 0, MTEST_ERRCODE_PSRAM, 0);
        mem_test_update_info();
        test_exit();
    } else {
        TRACE(1, "========> PSRAM TEST SUCCESS !!");
    }
    return 0;
}

MTEST_CASE_DEF(psram_test_inst,
    "PSRAM_PRODUCTION_TEST",
    MTEST_MODULE_PSRAM,
    MTEST_CASE_PSRAM_RW32,
    MTEST_ERRCODE_PSRAM,
    psram_prod_test,
    NULL,
    NULL);

#endif /* PSRAM_PROD_TEST */

