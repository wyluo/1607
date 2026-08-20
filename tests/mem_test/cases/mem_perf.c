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
#ifdef MTEST_PERF
int mem_set32(unsigned int addr, unsigned int value, unsigned int size)
{
#define BZ 8
    unsigned int *pd = (unsigned int *)addr;
    int block = size / BZ;
    int last = size - block * BZ;

    if (block) {
        do {
            pd[0] = value;
            pd[1] = value;
            pd[2] = value;
            pd[3] = value;
            pd[4] = value;
            pd[5] = value;
            pd[6] = value;
            pd[7] = value;
            pd += 8;
        } while(--block > 0);
    }
    return last;
}

int mem_sum32(unsigned int addr, unsigned int size)
{
#define BZ 8
    unsigned int *pd = (unsigned int *)addr;
    int block = size / BZ;
    int sum = 0;

    if (block) {
        do {
            sum += pd[0];
            sum += pd[1];
            sum += pd[2];
            sum += pd[3];
            sum += pd[4];
            sum += pd[5];
            sum += pd[6];
            sum += pd[7];
            pd += 8;
        } while(--block > 0);
    }
    return sum;
}

int mem_cpy32(unsigned int dst, unsigned int src, unsigned int size)
{
#define BZ 8
    unsigned int *pd = (unsigned int *)dst;
    unsigned int *ps = (unsigned int *)src;
    int block = size / BZ;
    int last = size - block * BZ;

    if (block) {
        do {
            pd[0] = ps[0];
            pd[1] = ps[1];
            pd[2] = ps[2];
            pd[3] = ps[3];
            pd[4] = ps[4];
            pd[5] = ps[5];
            pd[6] = ps[6];
            pd[7] = ps[7];
            pd += 8;
            ps += 8;
        } while(--block > 0);
    }
    return last;
}

#if 0
#include "hal_timer.h"
#include "hal_trace.h"

#define MEMTMP_BUF_SIZE (1024*260)
static uint32_t memtmp_buf[MEMTMP_BUF_SIZE/4];

int mcu_mem_perf(uint32_t cpu_freq)
{
    unsigned int addr = (unsigned int)&memtmp_buf[0];
    unsigned int size = MEMTMP_BUF_SIZE;
    uint32_t time;
    uint32_t wsize = size/4;

    TRACE(1, "\nCPU=%d HZ, WRITE SRAM: addr=0x%X, size=%d KB", cpu_freq, addr, wsize*4/1024);
    time = hal_fast_sys_timer_get();
    mem_set32(addr, 0x1234ABCD, wsize);
    time = hal_fast_sys_timer_get() - time;
    TRACE(1, "===============> COST: %d us, SPEED: %d KB/s", FAST_TICKS_TO_US(time),
        (size/1024)*1000000/FAST_TICKS_TO_US(time));

    TRACE(1, "\nCPU=%d HZ, READ SRAM: addr=0x%X, size=%d KB", cpu_freq, addr, wsize*4/1024);
    time = hal_fast_sys_timer_get();
    mem_sum32(addr, wsize);
    time = hal_fast_sys_timer_get() - time;
    TRACE(1, "===============> COST: %d us, SPEED: %d KB/s", FAST_TICKS_TO_US(time),
        (size/1024)*1000000/FAST_TICKS_TO_US(time));

    TRACE(1, "\nCPU=%d HZ, SRAM TO SRAM: from 0x%X to 0x%X, size=%d KB",
        cpu_freq, addr+size, addr, wsize*4/1024);
    time = hal_fast_sys_timer_get();
    mem_cpy32(addr, addr+size, wsize);
    time = hal_fast_sys_timer_get() - time;
    TRACE(1, "===============> COST: %d us, SPEED: %d KB/s", FAST_TICKS_TO_US(time),
        (size/1024)*1000000/FAST_TICKS_TO_US(time));

#define FLS_ADDR 0x3C000000
    TRACE(1, "\nCPU=%d HZ, FLASH TO SRAM: from 0x%X to 0x%X, size=%d KB", cpu_freq,
        FLS_ADDR, addr, wsize*4/1024);
    time = hal_fast_sys_timer_get();
    mem_cpy32(addr, FLS_ADDR, wsize);
    time = hal_fast_sys_timer_get() - time;
    TRACE(1, "===============> COST: %d us, SPEED: %d KB/s", FAST_TICKS_TO_US(time),
        (size/1024)*1000000/FAST_TICKS_TO_US(time));
    return 0;
}
#endif

#endif

