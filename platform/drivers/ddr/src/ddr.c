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

#include "plat_types.h"
#include "ddr.h"
#include "hal_timer.h"
#include "hal_cmu.h"
#include "hal_trace.h"
/// TODO: remove
#include "hal_cache.h"
#include "ddr_debug.h"
#include "hal_psc.h"
#include "pmu.h"

struct DDR_T ddr = {
    .info = {"unkonw", "unkonw", 0xffffffff},
    .init = NULL,
    .sleep = NULL,
    .wakeup = NULL,
};

void ddr_init(void)
{
    pmu_ddr_int_init();
    mipi_ddr_pll_freq_init();
    hal_cmu_ddr_clock_enable();
    mipi_ddr_pll_reset();

#ifndef SIMU
    hal_sys_timer_delay(MS_TO_TICKS(10));
#endif

    if ( ddr.init ==NULL) {
        ddr_drivers_register();
    }
    ddr.init();
}

void ddr_sleep(void)
{
    if ( ddr.sleep ==NULL) {
        ddr_drivers_register();
    }
    ddr.sleep();
}

void ddr_wakeup(void)
{
    if ( ddr.wakeup ==NULL) {
        ddr_drivers_register();
    }
    ddr.wakeup();
}

const uint32_t *lpddr_base = (uint32_t *)(0x400000 | 0x80000000);

#define ONEBYTE(n) (((((n + 3) & 0xff) << 24)) | ((((n + 2) & 0xff) << 16)) | (((n + 1) & 0xff) << 8) | (((n) & 0xff) << 0))
int ram_easy_test(const void *p, uint32_t len)
{
    uint32_t *p_addr;
    uint32_t val;
    int ret;

    ret = 0;
    TRACE_IMM(0, "Test  base: %p , len(Bytes): 0x%x", p, len);
    len /= 4;
    TRACE_IMM(0, "write ...");
    __asm volatile ("nop"); __asm volatile ("nop"); __asm volatile ("nop"); // Start Writing

    p_addr = (uint32_t *)p;
    for (int i= 0; i < len; i++) {
        *p_addr++ = ONEBYTE(i * 4);
    }

    TRACE_IMM(0, "read and check");
    __asm volatile ("nop"); __asm volatile ("nop"); __asm volatile ("nop"); // Start Reading

    p_addr = (uint32_t *)p;
    for (int i= 0; i < len; i++) {
        val = *p_addr;
        if (val != ONEBYTE(i * 4)) {
            TRACE_IMM(0, " ERROR: [%p] = 0x%x  ---- NOTE : [%p] should be 0x%x", p_addr, val , p_addr, ONEBYTE(i * 4));
            if (++ret >= 0x40) {
                break;
            }
        }
        p_addr++;
    }
    return ret;
}

int ddr_test(void)
{
    int ret = 0;

#if defined(ROM_BUILD) || defined(PROGRAMMER)
    hal_cache_enable(HAL_CACHE_ID_I_CACHE);
    hal_cache_enable(HAL_CACHE_ID_D_CACHE);
    hal_cache_wrap_enable(HAL_CACHE_ID_I_CACHE);
    hal_cache_wrap_enable(HAL_CACHE_ID_D_CACHE);
    hal_cache_writebuffer_enable(HAL_CACHE_ID_D_CACHE);
    hal_cache_writeback_enable(HAL_CACHE_ID_D_CACHE);
#endif
    ddr_init();
    hal_cmu_simu_set_val(0xdd91);
    extern void ddr4_mpr_test(void);
    ddr4_mpr_test();

    do {
        ret = ram_easy_test(lpddr_base, 0x2000);

        TRACE_IMM(0, "ddr easy test %s", ret ? "faild" : "success");
        if (ret) {
            DDR_STEP_WAIT(step_p2);
        }
    } while (0);

    hal_sys_timer_delay(MS_TO_TICKS(500));
    return ret;
}
