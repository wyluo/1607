/***************************************************************************
 *
 * Copyright 2022-2023 BES.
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
#include "plat_addr_map.h"
#include "cmsis.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hwtest.h"
#include "maxpwr_m55.h"

#define TEST_FREQ                       MACRO_CONCAT(HAL_CMU_FREQ_, MACRO_CONCAT(TEST_FREQ_MHZ, M))

#define BEGIN_EVENT(a)                  ((get_cpu_id() << 16) | (((a) & 0xFF) << 8) | 1)
#define END_EVENT(a)                    ((get_cpu_id() << 16) | (((a) & 0xFF) << 8) | 0)

enum MAX_POWER_EVENT_T {
    MAX_POWER_EVENT_INT     = 1,
    MAX_POWER_EVENT_MVE     = 2,
    MAX_POWER_EVENT_RAM     = 3,
};

void m55_max_power(void)
{
    const int max_loop = TEST_LOOPS;
    int count = 0;
    enum HAL_CMU_FREQ_T freq;
    int ret;

    freq = TEST_FREQ;
#if defined(SIMU) && !defined(FORCE_TEST_FREQ)
    uint32_t mhz;

    hal_cmu_simu_init();
    mhz = hal_cmu_simu_get_val();
    if (mhz == 208 || mhz == 192) {
        freq = HAL_CMU_FREQ_208M;
    } else if (mhz == 104 || mhz == 96) {
        freq = HAL_CMU_FREQ_104M;
    } else if (mhz == 52 || mhz == 48) {
        freq = HAL_CMU_FREQ_52M;
    } else {
        freq = HAL_CMU_FREQ_26M;
    }
#endif
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, freq);

    TRACE_OUTPUT_LINEFEED();
    TRACE_IMM(0, "CPU frequency changed to: %u MHz", (hal_sys_timer_calc_cpu_freq(5, 0) / 1000000));
    TRACE_IMM(0, "------m55 max power test started------");
    TRACE_OUTPUT_LINEFEED();

    TRACE_IMM(TR_ATTR_NO_LF, "Components Enabled: ");
    enable_mpu();
    enable_sau();
    enable_etm();
    enable_dwt();
    TRACE_OUTPUT_LINEFEED();

    for (count = 0; count < max_loop; count++) {
        TRACE_OUTPUT_LINEFEED();
        TRACE_IMM(0, "LOOP: %u / %u", count + 1, max_loop);
        TRACE_OUTPUT_LINEFEED();
        TRACE_FLUSH();

#ifndef MAX_POWER_ONLY
        ret = m55_int_test();
        ASSERT(ret == 0, "Test failed");
#endif
        ret = m55_mve_test();
        ASSERT(ret == 0, "Test failed");
#ifndef MAX_POWER_ONLY
        ret = m55_ram_test();
        ASSERT(ret == 0, "Test failed");
#endif
    }
}
void cpu_max_power_test(void) __attribute__((alias("m55_max_power")));

void m55_int_event_begin(void)
{
#ifdef SIMU
    hal_cmu_simu_set_val(BEGIN_EVENT(MAX_POWER_EVENT_INT));
#endif
}

void m55_int_event_end(void)
{
#ifdef SIMU
    hal_cmu_simu_set_val(END_EVENT(MAX_POWER_EVENT_INT));
#endif
}

void m55_mve_event_begin(void)
{
#ifdef SIMU
    hal_cmu_simu_set_val(BEGIN_EVENT(MAX_POWER_EVENT_MVE));
#endif
}

void m55_mve_event_end(void)
{
#ifdef SIMU
    hal_cmu_simu_set_val(END_EVENT(MAX_POWER_EVENT_MVE));
#endif
}

void m55_ram_event_begin(void)
{
#ifdef SIMU
    hal_cmu_simu_set_val(BEGIN_EVENT(MAX_POWER_EVENT_RAM));
#endif
}

void m55_ram_event_end(void)
{
#ifdef SIMU
    hal_cmu_simu_set_val(END_EVENT(MAX_POWER_EVENT_RAM));
#endif
}
