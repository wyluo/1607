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
#ifdef MEM_TC
#include "string.h"
#include "mem_tc.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_dma.h"

//#define DMA_TEST_STOP
#define MT_TC_DBG

#ifdef MT_TC_DBG
#define MT_TRACE TRACE
#else
#define MT_TRACE do {} while(0)
#endif

static mem_test_err_notify_t mt_err_notify = NULL;

void mem_test_setup_error_notify(mem_test_err_notify_t notify)
{
    mt_err_notify = notify;
}

static void mem_test_err_notify(const char *title, uint32_t addr, uint32_t val, uint32_t patt)
{
    if (mt_err_notify) {
        mt_err_notify(title, addr, val, patt);
    }
}

static int mem_test_data_bus(uint32_t addr)
{
    volatile uint32_t *start = (volatile uint32_t *)addr;
    uint32_t i;
    uint32_t pattern;
    uint32_t val;

    for (i = 1; i != 0; i <<= 1) {
        pattern = i;
        *start = pattern;
        val = *start;
        if (val != pattern) {
            mem_test_err_notify("DataBusErr", (uint32_t)&start, val, pattern);
            return 1;
        }
    }
    return 0;
}

static int mem_test_addr_bus(uint32_t addr, uint32_t size)
{
    volatile uint8_t *start = (volatile uint8_t *)addr;
    volatile uint8_t *end = start + size;
    uint8_t pattern = 0x55;
    uint8_t anti_pattern;
    uint8_t val;
    int i, t;

    anti_pattern = ~pattern;

    for (i = 1; &start[i] < end; i <<= 1) {
        start[i] = pattern;
    }

    t = 0;
    start[t] = anti_pattern;
    for (i = 1; &start[i] < end; i <<= 1) {
        val = start[i];
        if (val != pattern) {
            mem_test_err_notify("AddrBusErr1", (uint32_t)&start[i], val, pattern);
            return 1;
        }
    }
    start[t] = pattern;

    for (t = 1; &start[t] < end; t <<= 1) {
        start[t] = anti_pattern;
        val = start[0];
        if (val != pattern) {
            mem_test_err_notify("AddrBusErr2", (uint32_t)&start[0], val, pattern);
            return 2;
        }
        for (i = 1; &start[i] < end; i <<= 1) {
            val = start[i];
            if ((val != pattern) && (i != t)) {
                mem_test_err_notify("AddrBusErr3", (uint32_t)&start[i], val, pattern);
                return 3;
            }
        }
        start[t] = pattern;
    }

    return 0;
}

static int mem_test_device_32bit(uint32_t addr, uint32_t size)
{
    volatile uint32_t *start = (volatile uint32_t *)addr;
    volatile uint32_t *end = start + size / 4;
    int i;
    uint32_t pattern;
    uint32_t val;

    for (i = 0; &start[i] < end; i++) {
        pattern = i + 1;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_err_notify("Deivce32BitErr1", (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_err_notify("Deivce32BitErr2", (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

static int mem_test_device_16bit(uint32_t addr, uint32_t size)
{
    volatile uint16_t *start = (volatile uint16_t *)addr;
    volatile uint16_t *end = start + size / 2;
    int i;
    uint16_t pattern;
    uint16_t val;

    for (i = 0; &start[i] < end; i++) {
        pattern = i + 1;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_err_notify("Deivce16BitErr1", (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_err_notify("Deivce16BitErr2", (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

static int mem_test_device_8bit(uint32_t addr, uint32_t size)
{
    volatile uint8_t *start = (volatile uint8_t *)addr;
    volatile uint8_t *end = start + size;
    int i;
    uint8_t pattern;
    uint8_t val;

    for (i = 0; &start[i] < end; i++) {
        pattern = i + 1;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_err_notify("Deivce8BitErr1", (uint32_t)&start[i], val, pattern);
            return 1;
        }
        pattern = ~pattern;
        start[i] = pattern;
        val = start[i];
        if (val != pattern) {
            mem_test_err_notify("Deivce8BitErr2", (uint32_t)&start[i], val, pattern);
            return 2;
        }
    }

    return 0;
}

int mem_device_test_suite(uint32_t addr, uint32_t size)
{
    int ret;
    POSSIBLY_UNUSED uint32_t time;

    MT_TRACE(0," ");
    MT_TRACE(2,"Test Memory Device Address=0x%08X Size=0x%X", addr, size);
    MT_TRACE(0,"---------------------------------------------");

    MT_TRACE(0,"Test memory data bus");
    time = flash_hal_sys_timer_get();
    ret = mem_test_data_bus(addr);
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
    MT_TRACE(0,"Test memory address bus");
    time = flash_hal_sys_timer_get();
    ret = mem_test_addr_bus(addr, size);
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }

    MT_TRACE(0,"Test memory 32-bit access");
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_32bit(addr, size);
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }

    MT_TRACE(0,"Test memory 16-bit access");
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_16bit(addr, size);
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }

    MT_TRACE(0,"Test memory 8-bit access");
    time = flash_hal_sys_timer_get();
    ret = mem_test_device_8bit(addr, size);
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
#if 0
    MT_TRACE(2,"Test memory complex access, 0x%x, 0x%x", addr, size);
    time = flash_hal_sys_timer_get();
    ret = mem_test_access(addr, size);
    MT_TRACE(1,"%5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));
    if (ret) {
        return ret;
    }
#endif
    return 0;
}

#define DMA_DUMP_CNT 0
#define DMA_BUFFER_COUNT 4
#define DMA_DESC_CNT (DMA_BUFFER_COUNT)

#define DST_SIZE 1024*1
#define SRC_SIZE 1024*1

#define MT_DMA_TIMES 100
static struct HAL_DMA_CH_CFG_T dma_cfg;
static POSSIBLY_UNUSED struct HAL_DMA_DESC_T dma_desc[DMA_DESC_CNT], *next_desc;
static uint32_t xfer_size;
static uint32_t xfer_max_cnt = MT_DMA_TIMES;
static uint32_t dma_xfer_src;
static uint32_t dma_xfer_dst;
static uint32_t dma_xfer_len;
static uint32_t dma_dump_cnt = DMA_DUMP_CNT;
static volatile uint32_t dma_xfer_cnt = 0;
static bool dma_stoped = false;
static uint8_t  dma_xfer_chan;

static void mem_data_dump(const char *title, uint32_t addr, uint32_t bytes)
{
    uint32_t *pd = (uint32_t *)addr;
    uint32_t i;

    if (dma_dump_cnt == 0) {
        return;
    }
    dma_dump_cnt--;

    bytes = (bytes / 32) * 32;
    MT_TRACE(0, "-------- DUMP %s (%x, %d) --------", title, addr, bytes);
    for (i = 0; i < bytes / 4; i += 8) {
        MT_TRACE(0, "%8x %8x %8x %8x %8x %8x %8x %8x",
            pd[0], pd[1], pd[2], pd[3],
            pd[4], pd[5], pd[6], pd[7]);
        pd += 8;
//        hal_sys_timer_delay(MS_TO_TICKS(10));
    }
    MT_TRACE(0, "-------- DUMP %s (%x, %d) END--------", title, addr, bytes);
}

static void mem_set_fab(uint32_t addr, uint32_t bytes)
{
    uint32_t *pd = (uint32_t *)addr;
    uint32_t i, n = bytes / 4 - 2;

    pd[0] = 1;
    pd[1] = 1;
    for (i = 2; i < n; i++) {
        pd[i] = pd[i-1] + pd[i-2];
    }
}

static void mem_set_val(uint32_t addr, uint32_t bytes, uint32_t val)
{
    uint32_t *pd = (uint32_t *)addr;
    uint32_t i, n = bytes / 4;

    for (i = 0; i < n; i++) {
        pd[i] = val;
    }
}

static uint32_t mem_get_val(uint32_t addr)
{
    uint32_t val;

    val = *(volatile uint32_t *)addr;
    return val;
}

POSSIBLY_UNUSED static void mem_dma_irq_handler(uint8_t chan, uint32_t remain_tsize,
    uint32_t error, struct HAL_DMA_DESC_T *lli)
{
#if 1
    MT_TRACE(0, "[%s]: chan=%d, remain_tsize=%d, error=%d, lli=%x",
        __func__, chan, remain_tsize, error, (uint32_t)lli);
#endif
    if (chan == dma_cfg.ch) {
        dma_xfer_cnt++;
    }
}

#define DMA_MODE_NUM 6
uint32_t dma_test_mode = 0;
uint32_t dma_samp_size = 4;
uint32_t dma_xfer_size = HAL_DMA_MAX_DESC_XFER_SIZE;
enum HAL_DMA_BSIZE_T dma_xfer_bsize = HAL_DMA_BSIZE_4;
enum HAL_DMA_WIDTH_T dma_xfer_width = HAL_DMA_WIDTH_WORD;

int mem_copy_dma_m0(uint32_t dst_addr, uint32_t src_addr, uint32_t bytes)
{
    int ret = 0;
    enum HAL_DMA_RET_T dma_ret;
    uint32_t dst, src;
    uint32_t remains;
    uint32_t time = hal_sys_timer_get();

    MT_TRACE(0, "[%s]: dst_addr=%x, src_addr=%x, bytes=%d", __func__, dst_addr, src_addr, bytes);

    dst = dst_addr & (~3);
    src = src_addr & (~3);

    if (dma_samp_size == 4) {
        dma_xfer_width = HAL_DMA_WIDTH_WORD;
    } else if (dma_samp_size == 2) {
        dma_xfer_width = HAL_DMA_WIDTH_HALFWORD;
    } else if (dma_samp_size == 1) {
        dma_xfer_width = HAL_DMA_WIDTH_BYTE;
    } else {
        ASSERT(false, "[%s]: invalid width %d", __func__, dma_xfer_width);
    }
    remains = (bytes / dma_samp_size);
    MT_TRACE(0, "dst=%x, src=%x, remains=%d", dst, src, remains);
    MT_TRACE(0, "bsize=%d, width=%d, xfer_size=%d", dma_xfer_bsize, dma_xfer_width, dma_xfer_size);

    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.dst_periph = HAL_GPDMA_MEM;
    if (dma_xfer_chan == 0) {
        dma_xfer_chan = hal_dma_get_chan(dma_cfg.dst_periph, HAL_DMA_LOW_PRIO);
        if (dma_xfer_chan == HAL_DMA_CHAN_NONE) {
            MT_TRACE(0, "[%s]: get dma chan failed", __func__);
            return -1;
        }
    }
    dma_cfg.ch         = dma_xfer_chan;
    dma_cfg.dst_bsize  = dma_xfer_bsize;
    dma_cfg.dst_width  = dma_xfer_width;
    dma_cfg.src_bsize  = dma_xfer_bsize;
    dma_cfg.src_width  = dma_xfer_width;
    dma_cfg.src_periph = HAL_GPDMA_MEM;
    dma_cfg.type       = HAL_DMA_FLOW_M2M_DMA;
    dma_cfg.try_burst  = false;
    dma_cfg.handler    = mem_dma_irq_handler;

    dma_cfg.dst = dst;
    dma_cfg.src = src;

    time = hal_sys_timer_get();
    while (remains > 0) {
        if (remains > dma_xfer_size) {
            xfer_size = dma_xfer_size;
        } else {
            xfer_size = remains;
        }
        dma_cfg.src_tsize = xfer_size;

        dma_ret = hal_dma_start(&dma_cfg);
        ASSERT(dma_ret == HAL_DMA_OK, "%s: start dma failed: %d", __func__, dma_ret);

        MT_TRACE(0, "wait dma xfer done");
        hal_trace_flush_output();
        while (hal_dma_chan_busy(dma_cfg.ch));
        MT_TRACE(0, "dma xfer done");
        hal_trace_flush_output();

        dma_cfg.dst += dma_cfg.src_tsize * dma_samp_size;
        dma_cfg.src += dma_cfg.src_tsize * dma_samp_size;
        remains -= dma_cfg.src_tsize;
    }

#ifdef DMA_TEST_STOP
    hal_dma_stop(dma_cfg.ch);
    hal_dma_free_chan(dma_cfg.ch);
#else
    hal_dma_cancel(dma_cfg.ch);
#endif
    time = hal_sys_timer_get() - time;
    MT_TRACE(0, "[%s]: cost time: %d us", __func__, TICKS_TO_US(time));
    return ret;
}

int mem_copy_dma_m1(uint32_t dst_addr, uint32_t src_addr, uint32_t bytes)
{
    int ret = 0;
    enum HAL_DMA_RET_T dma_ret;
    uint32_t dst, src;
    uint32_t time = hal_sys_timer_get();

    MT_TRACE(0, "[%s]: dst_addr=%x, src_addr=%x, bytes=%d", __func__, dst_addr, src_addr, bytes);

    dst = dst_addr & (~3);
    src = src_addr & (~3);

    if (dma_samp_size == 4) {
        dma_xfer_width = HAL_DMA_WIDTH_WORD;
    } else if (dma_samp_size == 2) {
        dma_xfer_width = HAL_DMA_WIDTH_HALFWORD;
    } else if (dma_samp_size == 1) {
        dma_xfer_width = HAL_DMA_WIDTH_BYTE;
    } else {
        ASSERT(false, "[%s]: invalid width %d", __func__, dma_xfer_width);
    }
    dma_xfer_size = bytes / DMA_BUFFER_COUNT;

    MT_TRACE(0, "dst=%x, src=%x", dst, src);
    MT_TRACE(0, "bsize=%d, width=%d, xfer_size=%d", dma_xfer_bsize, dma_xfer_width, dma_xfer_size);

    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.dst_periph = HAL_GPDMA_MEM;
    if (dma_xfer_chan == 0) {
        dma_xfer_chan = hal_dma_get_chan(dma_cfg.dst_periph, HAL_DMA_LOW_PRIO);
        if (dma_xfer_chan == HAL_DMA_CHAN_NONE) {
            MT_TRACE(0, "[%s]: get dma chan failed", __func__);
            return -1;
        }
    }
    dma_cfg.ch         = dma_xfer_chan;
    dma_cfg.dst_bsize  = dma_xfer_bsize;
    dma_cfg.dst_width  = dma_xfer_width;
    dma_cfg.src_bsize  = dma_xfer_bsize;
    dma_cfg.src_width  = dma_xfer_width;
    dma_cfg.src_periph = HAL_GPDMA_MEM;
    dma_cfg.type       = HAL_DMA_FLOW_M2M_DMA;
    dma_cfg.try_burst  = false;
    dma_cfg.handler    = mem_dma_irq_handler;

    dma_cfg.src_tsize = dma_xfer_size / dma_samp_size;

    int i;
    int irq = 0;
    int irq_wish_cnt = 0;

    dma_xfer_cnt = 0;
    for (i = 0; i < DMA_BUFFER_COUNT; i++) {
        if (i == DMA_BUFFER_COUNT - 1) {
            irq = 1;
//#define DMA_LOOP_TEST
#ifdef DMA_LOOP_TEST
            next_desc = &dma_desc[0];
#else
            next_desc = 0;
#endif
        } else {
            next_desc = &dma_desc[i+1];
            if (i == (DMA_BUFFER_COUNT / 2 - 1)) { //half buffer postion
                irq = 1;
            } else {
                irq = 0;
            }
        }
        if (irq) {
            irq_wish_cnt++;
        }
        dma_cfg.src = src + dma_xfer_size * i;
        dma_cfg.dst = dst + dma_xfer_size * i;
        dma_ret = hal_dma_init_desc(&dma_desc[i], &dma_cfg, next_desc, irq);
        ASSERT(dma_ret ==0 ,"[%s]: failed to init dma, dma_ret=%d", __func__, dma_ret);
        MT_TRACE(0, "init desc[%d]: src=%x, dst=%x, next_desc=%x, irq=%d", i,
            dma_cfg.src, dma_cfg.dst, (int)next_desc, irq);
    }

    dma_ret = hal_dma_sg_start(&dma_desc[0], &dma_cfg);
    ASSERT(dma_ret ==0 ,"[%s]: failed to start dma, dma_ret=%d", __func__, dma_ret);

    MT_TRACE(0, "waiting dma finish ...");
    time = hal_sys_timer_get();
    while(irq_wish_cnt != dma_xfer_cnt);
    MT_TRACE(0, "dma done");

#ifdef DMA_TEST_STOP
    hal_dma_stop(dma_cfg.ch);
    hal_dma_free_chan(dma_cfg.ch);
#else
    hal_dma_cancel(dma_cfg.ch);
#endif
    time = hal_sys_timer_get() - time;
    MT_TRACE(0, "[%s]: cost time: %d us", __func__, TICKS_TO_US(time));
    return ret;
}


static int mem_copy_dma(int mode, uint32_t dst_addr, uint32_t src_addr, uint32_t bytes)
{
    int r = 0;

    switch(mode) {
    case 0:
        dma_samp_size = 4;
        dma_xfer_bsize = HAL_DMA_BSIZE_4;
        dma_xfer_size  = HAL_DMA_MAX_DESC_XFER_SIZE;
        r = mem_copy_dma_m0(dst_addr, src_addr, bytes);
        break;
    case 1:
        dma_samp_size = 2;
        dma_xfer_bsize = HAL_DMA_BSIZE_4;
        dma_xfer_size  = HAL_DMA_MAX_DESC_XFER_SIZE;
        r = mem_copy_dma_m0(dst_addr, src_addr, bytes);
        break;
    case 2:
        dma_samp_size = 1;
        dma_xfer_bsize = HAL_DMA_BSIZE_4;
        dma_xfer_size  = HAL_DMA_MAX_DESC_XFER_SIZE;
        r = mem_copy_dma_m0(dst_addr, src_addr, bytes);
        break;
    case 3:
        dma_samp_size = 4;
        dma_xfer_bsize = HAL_DMA_BSIZE_1;
        dma_xfer_size  = HAL_DMA_MAX_DESC_XFER_SIZE;
        r = mem_copy_dma_m0(dst_addr, src_addr, bytes);
        break;
    case 4:
        dma_samp_size = 4;
        dma_xfer_bsize = HAL_DMA_BSIZE_1;
        dma_xfer_size  = 0x3F;
        r = mem_copy_dma_m0(dst_addr, src_addr, bytes);
        break;
    case 5:
        dma_samp_size = 1;
        dma_xfer_bsize = HAL_DMA_BSIZE_1;
        dma_xfer_size  = HAL_DMA_MAX_DESC_XFER_SIZE;
        r = mem_copy_dma_m1(dst_addr, src_addr, bytes);
        break;
    default:
        break;
    }
    return r;
}

int mem_data_cmp(uint32_t dst, uint32_t src, uint32_t len)
{
    volatile uint32_t *pd = (volatile uint32_t *)dst;
    volatile uint32_t *ps = (volatile uint32_t *)src;
    int err = 0;
    uint32_t i;

    for (i = 0; i < len / 4; i++) {
        if (pd[i] != ps[i]) {
            err++;
            MT_TRACE(0, "[%x]=%x, should be %x", (uint32_t)&pd[i],pd[i],ps[i]);
            break;
        }
    }
    return err;
}

int mem_test_dma(uint32_t dst, uint32_t src, uint32_t bytes)
{
#define SRC_START_MARK (0x11223344)
#define SRC_END_MARK   (0xAABB1234)
#define DST_START_MARK (0x55667788)
#define DST_END_MARK   (0xCCDD5678)

    int err = 0, ret = 0;
    uint32_t val;

    uint32_t src_start, src_end, dst_start, dst_end;
    uint32_t src_data_start, dst_data_start;
    uint32_t src_data_end, dst_data_end;
    uint32_t src_data_bytes, dst_data_bytes;

    src_start = src;
    src_end   = src + bytes;
    src_data_start = src_start + 4;
    src_data_end   = src_start + bytes - 4;
    src_data_bytes = src_data_end - src_data_start;

    dst_start = dst;
    dst_end   = dst + bytes;
    dst_data_start = dst_start + 4;
    dst_data_end   = dst_start + bytes - 4;
    dst_data_bytes = dst_data_end - dst_data_start;

    TRACE(0, "src_start=%x, src_end=%x", src_start, src_end);
    TRACE(0, "src_data_start=%x, src_data_end=%x", dst_data_start, dst_data_end);
    TRACE(0, "src_data_bytes=%x", src_data_bytes);

    TRACE(0, "dst_start=%x, dst_end=%x", dst_start, dst_end);
    TRACE(0, "dst_data_start=%x, dst_data_end=%x", dst_data_start, dst_data_end);
    TRACE(0, "dst_data_bytes=%x", dst_data_bytes);

    // set guard flag
    mem_set_val(src_start, 4, SRC_START_MARK);
    mem_set_val(src_data_end, 4, SRC_END_MARK);
    mem_set_val(dst_start, 4, DST_START_MARK);
    mem_set_val(dst_data_end, 4, DST_END_MARK);

    dma_xfer_dst = src_data_start;
    dma_xfer_src = dst_data_start;
    dma_xfer_len = src_data_bytes;

    // clear buffer
    mem_set_val(dma_xfer_dst, dma_xfer_len, 0x0);
    mem_set_fab(dma_xfer_src, dma_xfer_len);

    mem_data_dump("SRC DATA1", src, bytes);
    mem_data_dump("DST DATA1", dst, bytes);

    mem_copy_dma(dma_test_mode, dma_xfer_dst, dma_xfer_src, dma_xfer_len);

    mem_data_dump("SRC DATA2", src, bytes);
    mem_data_dump("DST DATA2", dst, bytes);

    val = mem_get_val(src_start);
    if (val != SRC_START_MARK) {
        err |= 0x01;
        MT_TRACE(0, "err1: [%x]=%x, should be %x", src_start, val, SRC_START_MARK);
    }
    val = mem_get_val(src_data_end);
    if (val != SRC_END_MARK) {
        err |= 0x02;
        MT_TRACE(0, "err2: [%x]=%x, should be %x", src_data_end, val, SRC_END_MARK);
    }
    val = mem_get_val(dst_start);
    if (val != DST_START_MARK) {
        err |= 0x04;
        MT_TRACE(0, "err3: [%x]=%x, should be %x", dst_start, val, DST_START_MARK);
    }
    val = mem_get_val(dst_data_end);
    if (val != DST_END_MARK) {
        err |= 0x08;
        MT_TRACE(0, "err4: [%x]=%x, should be %x", dst_data_end, val, DST_END_MARK);
    }
    ret = mem_data_cmp(dma_xfer_dst, dma_xfer_src, dma_xfer_len);
    if (ret) {
        err |= 0x10;
    }
    MT_TRACE(0, "[%s]: err=%x", __func__, err);
    return err;
}

int mem_test_entry_dma(uint32_t times, bool start)
{
    static uint32_t dst[DST_SIZE/4];
    static uint32_t src[SRC_SIZE/4];
    static bool state = false;
    int ret = 0;

    MT_TRACE(0, "[%s]: start, start=%d", __func__, start);
    if (state == start) {
        MT_TRACE(0, "exit");
        return 0;
    }
    if (start) {
        uint32_t bytes = DST_SIZE;
        if (times > 0) {
            xfer_max_cnt = times;
        }
        dma_stoped = false;
        uint32_t i, j;
        for (i = 0; i < times; i++) {
            for (j = 0; j < DMA_MODE_NUM; j++) {
                dma_test_mode = j;
                MT_TRACE(0, "==========> DMA MODE[%d] XFER TEST START ...", j);
                ret = mem_test_dma((uint32_t)dst, (uint32_t)src, bytes);
                if (!ret) {
                    MT_TRACE(0, "[%s]: >>>> DMA MODE[%d] XFER TEST SUCCESS [%d/%d] <<<<", __func__, j, i+1, times);
                } else {
                    MT_TRACE(0, "[%s]: #### DMA MODE[%d] XFER TEST ERROR   [%d/%d] ####", __func__, j, i+1, times);
                    goto _end;
                }
            }
        }
    } else {
        if (!dma_stoped) {
#ifdef DMA_TEST_STOP
            hal_dma_stop(dma_cfg.ch);
            hal_dma_free_chan(dma_cfg.ch);
#else
            hal_dma_cancel(dma_cfg.ch);
#endif
        }
    }

_end:
    state = start;
    return ret;
}

#endif /* MEM_TC */
