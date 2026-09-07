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
#ifdef MBW_TEST

#include "cmsis.h"
#include "plat_addr_map.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef MBW_TEST_ONLY
#include "hal_iomux.h"
#include "hwtimer_list.h"
#endif
// #include "hal_cache.h"
#include "hal_dma.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "hal_trace.h"

#include <hifi2/basic_op_xtensa.h>
#include <hifi2/oper_32b_xtensa.h>
#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>
#ifdef RTOS
#include "cmsis_os.h"
#endif

/* how many runs to average by default */
#define DEFAULT_NR_LOOPS 10

/* test types */
enum mbw_test_item {
    TEST_MEMCPY = 0,
    TEST_MEMSET,
    TEST_MEMMOVE,
    TEST_DUMB,
    TEST_MCBLOCK,
    TEST_READ,
    TEST_WRITE,
    TEST_FLASH_DMA_MEMCPY,
};
#define MBW_TEST_INVALID 0xff

static const int mbw_cases[] = {
#ifdef MBW_TEST_RW_ONLY
    TEST_READ,
    TEST_WRITE,
#else
    TEST_MEMCPY,
    TEST_MEMSET,
    TEST_MEMMOVE,
    /* TEST_DUMB, */
    /* TEST_MCBLOCK, */
    TEST_READ,
    TEST_WRITE,
#endif
    MBW_TEST_INVALID,
};

#ifndef MBW_ARRAY_SIZE_KB
#define MBW_ARRAY_SIZE_KB 512
#endif

#ifndef MBW_BLOCK_SIZE_KB
#define MBW_BLOCK_SIZE_KB 16
#endif

extern uint32_t _memmap_seg_dram0_0_end[];

enum mbw_test_mem {
    TEST_TCM,
    TEST_SRAM,
    TEST_PSRAM,
    TEST_FLASH,
};

static uint32_t g_heap[] = {
    HIFI4_DTCM_BASE,
    HIFI4_SRAM_BASE,
    PSRAM_DATA_BASE,
    FLASH_BASE,
};

ITCM_TEXT_LOC
void *mempcpy(void *d, const void *s, size_t len)
{
    long *dst = (long *)d;
    long *src = (long *)s;
    // 4 instructions (with one skip)
    while (dst < (long *)(d + len))
        *dst++ = *src++;

    return dst;
}

ITCM_TEXT_LOC
static void *wmempcpy(void *d, const void *s, size_t len)
{
    uint32_t i = 0;
#if 0
    ae_int64 *__restrict dst = (ae_int64 *)d;
    ae_int64 *__restrict src = (ae_int64 *)s;

#pragma aligned(dst, 8)
#pragma aligned(src, 8)

    for (i = 0; i < len / 2; i++) {
        dst[i] = src[i] ;
    }
#else
    ae_int32x2 *__restrict dst = (ae_int32x2 *)d;
    ae_int32x2 *__restrict src = (ae_int32x2 *)s;

#ifdef BLOCK_PREFETCH_ENABLE
    /* prefetch-for-modify dest buffer, start block prefetch group */
    xthal_dcache_block_prefetch_modify_grp (d, len);
    /* prefetch source buffer */
    xthal_dcache_block_prefetch_for_read (src, len);
#endif

#pragma aligned(dst, 8)
#pragma aligned(src, 8)

    for (i = 0; i < len / sizeof(long) / 2; i++) {
        dst[i] = src[i] ;
    }
#endif

    return dst;
}

#define MEM_BANK_SZ (256 * 1024)

ITCM_TEXT_LOC
static long *make_array(uint32_t array_addr, unsigned long asize)
{

    long *a = (long *)array_addr;
    if (array_addr == g_heap[TEST_FLASH]) {
        return a;
    }

    /* make sure both arrays are allocated, fill with pattern */
    for (int i = 0; i < asize / 8; i++) {
        for (int j = 0; j < 8; j++) {
            *(a + i * 8 + j) = j + 1;
        }
    }
    // DUMP32("%x ", a, 16);
    // DUMP32("%x ", a + 16, 16);
    // DUMP32("%x ", a + 32, 16);
    return a;
}

#define DMA_BLK 8 // kB
static struct HAL_DMA_DESC_T dma_desc[MBW_ARRAY_SIZE_KB / DMA_BLK];

ITCM_TEXT_LOC
static int flash_dma_init(struct HAL_DMA_CH_CFG_T *dma_cfg)
{
    memset(dma_cfg, 0, sizeof(*dma_cfg));
    dma_cfg->dst_bsize = HAL_DMA_BSIZE_4;
    dma_cfg->dst_periph = HAL_GPDMA_MEM;
    dma_cfg->dst_width = HAL_DMA_WIDTH_WORD;
    dma_cfg->handler = NULL;
    dma_cfg->src_bsize = HAL_DMA_BSIZE_32;
    dma_cfg->src_periph = HAL_GPDMA_MEM;
    dma_cfg->src_width = HAL_DMA_WIDTH_WORD;
    dma_cfg->type = HAL_DMA_FLOW_M2M_DMA;
    dma_cfg->try_burst = false;
    dma_cfg->ch = hal_dma_get_chan(dma_cfg->dst_periph, HAL_DMA_HIGH_PRIO);
    ASSERT(dma_cfg->ch != HAL_DMA_CHAN_NONE, "%s: Failed to get dma chan",
           __func__);

    dma_cfg->dst = ROM_BASE;
#ifdef MBW_FLASH_NC
    dma_cfg->src = (uint32_t)FLASH_NC_BASE + 0x100000;
#else
    dma_cfg->src = (uint32_t)FLASH_BASE + 0x100000;
#endif
    dma_cfg->src_tsize = (DMA_BLK * 1024) / 4;

    for (int i = 0; i < ARRAY_SIZE(dma_desc); i++) {
        if (i == (ARRAY_SIZE(dma_desc) - 1)) {
            hal_dma_init_desc(&dma_desc[i], dma_cfg, NULL, 0);
        } else {
            dma_cfg->src += dma_cfg->src_tsize;
            hal_dma_init_desc(&dma_desc[i], dma_cfg, &dma_desc[(i + 1)], 0);
        }
    }

    return 0;
}

ITCM_TEXT_LOC
static int flash_dma_memcpy(void)
{
    struct HAL_DMA_CH_CFG_T dma_cfg;
    static int dma_init = false;

    if (!dma_init) {
        flash_dma_init(&dma_cfg);
        dma_init = true;
    }

    hal_dma_sg_start(&dma_desc[0], &dma_cfg);

    while (hal_dma_chan_busy(dma_cfg.ch))
        ;
    return 0;
}

/* actual benchmark */
/* asize: number of type 'long' elements in test arrays
 * long_size: sizeof(long) cached
 * type: 0=use memcpy, 1=use dumb copy loop (whatever GCC thinks best)
 *
 * return value: elapsed time in seconds
 */
int tmpval;
ITCM_TEXT_LOC
static uint32_t worker(unsigned long asize, long *a, long *b, int type,
                       unsigned long block_size)
{
    uint32_t starttime, endtime;
    uint32_t te;
    unsigned int long_size = sizeof(long);
    /* array size in bytes */
    unsigned long array_bytes = asize * long_size;
    uint32_t cyc_cnt = -1u;

    if (type == TEST_MEMCPY) { /* memcpy test */
        /* timer starts */
        starttime = hal_fast_sys_timer_get();
        memcpy(b, a, array_bytes);
        /* timer stops */
        endtime = hal_fast_sys_timer_get();
    } else if (type == TEST_MEMSET) { /* memset test */
        /* timer starts */
        starttime = hal_fast_sys_timer_get();
        memset(a, 0xaa, array_bytes);
        /* timer stops */
        endtime = hal_fast_sys_timer_get();
    } else if (type == TEST_MEMMOVE) { /* memmove test */
        /* timer starts */
        starttime = hal_fast_sys_timer_get();
        memmove(a, b, array_bytes);
        /* timer stops */
        endtime = hal_fast_sys_timer_get();
    } else if (type == TEST_DUMB) { /* dumb test */
        starttime = hal_fast_sys_timer_get();
        long *dst = a;
        long *src = b;
        // 4 instructions (with one skip)
        while (dst < a + asize)
            *dst++ = *src++;
        endtime = hal_fast_sys_timer_get();
    } else if (type == TEST_MCBLOCK) { /* memcpy block test */
        void *aa = (char *)a;
        void *bb = (char *)b;
        starttime = hal_fast_sys_timer_get();
        while (bb + block_size <= (void *)(b + asize)) {
            bb = mempcpy(bb, aa, block_size);
        }

        if (bb < (void *)(b + asize)) {
            bb = mempcpy(bb, aa, (void *)(b + asize) - bb);
        }
        endtime = hal_fast_sys_timer_get();
    } else if (type == TEST_READ) { /* read test */
#if 0
        long temp_val = 0;
        uint32_t *src = a;
        starttime = hal_fast_sys_timer_get();

        while (src < a + asize) {
            asm volatile ("l32i %0, %1, 0 ":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 4 ":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 8 ":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 12":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 16":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 20":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 24":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 28":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 32":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 36":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 40":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 44":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 48":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 52":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 56":"=r" (temp_val): "r"(src):);
            asm volatile ("l32i %0, %1, 60":"=r" (temp_val): "r"(src):);
            asm volatile ("addi %0, %0, 64":"+r" (src)::);
        }

        endtime = hal_fast_sys_timer_get();
#else
        long cal_cnt = asize / 2 / 2;

        ae_int32x2 *__restrict src0 = (ae_f32x2 *)a;
        ae_int32x2 *__restrict src1 = src0 + 1;
#pragma aligned(src0, 8)
#pragma aligned(src1, 8)
        ae_int32x2 d0 = 0;
        ae_int32x2 d1 = 0;
        AE_L32X2_IP(d0, src0, 16);
        AE_L32X2_IP(d1, src1, 16);
        ae_int64 sum = 0;

        xthal_dcache_all_writeback();
        xthal_dcache_all_invalidate();

        starttime = hal_fast_sys_timer_get();
        long ticks0 = xthal_get_ccount();
        for (int i = 0; i < cal_cnt; i++) {
            AE_MULAAFD32S_HH_LL(sum, d0, d1);
            AE_L32X2_IP(d0, src0, 16);
            AE_L32X2_IP(d1, src1, 16);
        }
        long ticks1 = xthal_get_ccount();
        endtime = hal_fast_sys_timer_get();

        TRACE(0, "sum = %lld ", (int64_t)sum);
        TRACE(0, "size = %lu cnt = %ld, tick = %ld", array_bytes, cal_cnt,
              ticks1 - ticks0);
#endif
    } else if (type == TEST_WRITE) { /* write test */
#if 0
        long temp_val = 0xff;
        uint32_t *dst = b;
        starttime = hal_fast_sys_timer_get();

        while (dst < a + asize) {
            /*
             * Note:check the asm code make sure the next instruction is
             * aligned to 4
             */
            asm volatile ("s32i %1, %0, 0 ": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 4 ": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 8 ": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 12": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 16": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 20": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 24": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 28": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 32": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 36": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 40": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 44": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 48": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 52": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 56": "+r"(dst): "r"(temp_val):);
            asm volatile ("s32i %1, %0, 60": "+r"(dst): "r"(temp_val):);

            asm volatile ("addi %0, %0, 64": "+r"(dst)::);
        }
        endtime = hal_fast_sys_timer_get();
#else
        long cal_cnt = asize / 2 / 2;
        ae_int32x2 *__restrict dst0 = (ae_f32x2 *)a;
        ae_int32x2 *__restrict dst1 = dst0 + 1;
#pragma aligned(dst0, 8)
#pragma aligned(dst1, 8)
        ae_int32x2 d0 = {0x01234567, 0x89abcdef};
        ae_int32x2 d1 = {0x01234567, 0x89abcdef};

        xthal_dcache_all_invalidate();

        starttime = hal_fast_sys_timer_get();
        long ticks0 = xthal_get_ccount();
        for (int i = 0; i < cal_cnt; i++) {
            AE_S32X2_IP(d0, dst0, 16);
            AE_S32X2_IP(d1, dst1, 16);
        }
        long ticks1 = xthal_get_ccount();
        endtime = hal_fast_sys_timer_get();

        TRACE(0, "size = %lu cnt = %ld, tick = %ld", array_bytes, cal_cnt,
              ticks1 - ticks0);
#endif
    } else if (type == TEST_FLASH_DMA_MEMCPY) {
        starttime = hal_fast_sys_timer_get();
        flash_dma_memcpy();
        endtime = hal_fast_sys_timer_get();
    } else {
        TRACE(0, "ERROR");
        starttime = 0;
        endtime = 0;
    }

    te = FAST_TICKS_TO_US(endtime - starttime);

    if (cyc_cnt != -1u)
        REL_TRACE_NOCRLF_NOTS(0, "\tcpu cycles %d \n", cyc_cnt);
    return te;
}

/* ------------------------------------------------------ */

/* pretty print worker's output in human-readable terms */
/* te: elapsed time in seconds
 * mt: amount of transferred data in MiB
 * type: see 'worker' above
 *
 * return value: -
 */

ITCM_TEXT_LOC
POSSIBLY_UNUSED static void printout(uint32_t te, int mt, int type)
{
    switch (type) {
    case TEST_MEMCPY:
        REL_TRACE_NOCRLF_NOTS(0, "Method: MEMCPY\t");
        break;
    case TEST_MEMSET:
        REL_TRACE_NOCRLF_NOTS(0, "Method: MEMSET\t");
        break;
    case TEST_MEMMOVE:
        REL_TRACE_NOCRLF_NOTS(0, "Method: MEMMOVE\t");
        break;
    case TEST_DUMB:
        REL_TRACE_NOCRLF_NOTS(0, "Method: DUMB  \t");
        break;
    case TEST_MCBLOCK:
        REL_TRACE_NOCRLF_NOTS(0, "Method: MCBLOCK\t");
        break;
    case TEST_READ:
        REL_TRACE_NOCRLF_NOTS(0, "Method: READ   \t");
        break;
    case TEST_WRITE:
        REL_TRACE_NOCRLF_NOTS(0, "Method: WRITE  \t");
        break;
    case TEST_FLASH_DMA_MEMCPY:
        REL_TRACE_NOCRLF_NOTS(0, "Method: FLASH_DMA_MEMCPY \t");
        break;
    }

    REL_TRACE_NOCRLF_NOTS(0, "Elapsed: %5d us. ", te);
    REL_TRACE_NOCRLF_NOTS(0, "KB: %4d. ", mt);
    uint64_t bytes = mt * 1024;
    uint32_t speed_mhz = bytes / te;
    uint32_t speed_remain = bytes * 100 / te - speed_mhz * 100;
    REL_TRACE_NOCRLF_NOTS(0, "Speed: %4u.%02u MB/s\n", speed_mhz, speed_remain);
    return;
}
ITCM_TEXT_LOC
static int mbw_test_array(uint32_t array_addr, int arraysize_KB,
                          int blocksize_KB)
{
    int long_size;
    uint32_t te, te_sum; /* time elapsed */
    int asize;           /* array size (elements in array) */
    long *a, *b;         /* the two arrays to be copied from/to */

    /* how many runs to average? */
    int nr_loops = DEFAULT_NR_LOOPS;
    /* fixed memcpy block size for -t2 */
    int block_size = blocksize_KB * 1024;
    /* show average, -a */
    /* what tests to run (-t x) */
    int mt = arraysize_KB; /* MiBytes transferred == array size in MiB */

    long_size = sizeof(long);      /* the size of long on this platform */
    asize = 1024 / long_size * mt; /* how many longs then in one array? */

    if (asize * long_size < block_size) {
        TRACE(0, "Error: array size larger than block size (%d bytes)!",
              block_size);
        return -1;
    }

    TRACE(0, "Long uses %d bytes. \n", long_size);
    TRACE(0, "Allocating 2*%d elements = %d bytes of memory.", asize,
          (int)(2 * asize * long_size));
    TRACE(0, "Using %d bytes as blocks for memcpy block copy test.",
          block_size);

    a = make_array(array_addr, asize);
    if (a == NULL)
        return -1;
    b = make_array(array_addr + asize, asize);
    if (b == NULL)
        return -1;
    TRACE(0, "memory a:%p, b:%p", a, b);

    TRACE_IMM(0, "Getting down to business... Doing %d runs per test.",
              nr_loops);

    /* run all tests requested, the proper number of times */
    const int *test_case = &mbw_cases[0];
    int testno = 0;

    while (test_case[testno] != MBW_TEST_INVALID) {
        te_sum = 0;
        for (int i = 0; nr_loops == 0 || i < nr_loops; i++) {
            TRACE_FLUSH();
            hal_sys_timer_delay(16);
            uint32_t lock = int_lock();
            te = worker(asize, a, b, test_case[testno], block_size);
            int_unlock(lock);
            te_sum += te;
            REL_TRACE_NOCRLF_NOTS(0, "%d\t", i);
            printout(te, mt, test_case[testno]);
            //          hal_cache_print_stats();
        }
        REL_TRACE_NOCRLF_NOTS(0, "AVG\t");
        printout(te_sum / nr_loops, mt, test_case[testno]);
        REL_TRACE_NOCRLF_NOTS(0, "\n\r");
        testno++;
    }
    return 0;
}

/* ------------------------------------------------------ */

ITCM_TEXT_LOC
void mbw_test()
{
    POSSIBLY_UNUSED uint32_t test_array[] = {32, 64, 128, 512};

#ifdef MBW_TCM
    g_heap[TEST_TCM] = (uint32_t)_memmap_seg_dram0_0_end;
    TRACE(0, "TEST TCM addr = %x", g_heap[TEST_TCM]);
    for (uint32_t i = 0; i < ARRAY_SIZE(test_array) - 1; i++) {
        mbw_test_array(g_heap[TEST_TCM], test_array[i], MBW_BLOCK_SIZE_KB);
    }
#endif
    osDelay(1000);

#ifdef MBW_SRAM
    TRACE(0, "TEST SRAM addr = %x", g_heap[TEST_SRAM]);
    for (uint32_t i = 0; i < ARRAY_SIZE(test_array); i++) {
        mbw_test_array(g_heap[TEST_SRAM], test_array[i], MBW_BLOCK_SIZE_KB);
    }
#endif
    osDelay(1000);

#ifdef MBW_PSRAM
    TRACE(0, "TEST PSRAM addr = %x", g_heap[TEST_PSRAM]);
    for (uint32_t i = 0; i < ARRAY_SIZE(test_array); i++) {
        mbw_test_array(g_heap[TEST_PSRAM], test_array[i], MBW_BLOCK_SIZE_KB);
    }
#endif
    osDelay(1000);

#ifdef MBW_FLASH
    TRACE(0, "TEST FLASH addr = %x", g_heap[TEST_FLASH]);
    for (uint32_t i = 0; i < ARRAY_SIZE(test_array) - 1; i++) {
        mbw_test_array(g_heap[TEST_FLASH], test_array[i], MBW_BLOCK_SIZE_KB);
    }
#endif
    osDelay(1000);

    while (1) {
    }
}

#endif
