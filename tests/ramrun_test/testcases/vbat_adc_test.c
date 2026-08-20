/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "cmsis_nvic.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"
#include "ramrun_test.h"

void vbat_adc_test(void)
{
    int ret;
    unsigned short val;
    uint32_t start, vtime;

    // Enable vbat measurement clock
    pmu_write(0x45, 0x445b);
    // Enable gpadc interval mode
    pmu_write(0x60, 0x1000);
    // Set gpadc interval
    pmu_write(0x64, 0x0008);
    // Enable gpadc channel valid signal
    pmu_write(0x68, 0x0002);

    start = hal_sys_timer_get();

    // Enable gpadc module and channel
    pmu_write(0x65, 0x0102);

    do {
        ret = pmu_read(0x69, &val);
        ASSERT(ret == 0, "Failed to read gpadc valid flags");
        if (val & 0x0002) {
            break;
        }
    } while (1);

    vtime = (uint64_t)(hal_sys_timer_get() - start) * 1000000 / 16000;
    TRACE(1,"gpadc first data valid: %u us", vtime);

    int cnt = 0;

    while (1) {
        ret = pmu_read(0x79, &val);
        val &= 0x03ff;
        TRACE(3,"vbat read as: 0x%02x, %u (%u us)", val, val, vtime);
        hal_sys_timer_delay(MS_TO_TICKS(2000));
        if (cnt++ > 10) {
            pmu_shutdown();
        }
    }

    SAFE_PROGRAM_STOP();
}

void test_main(void) __attribute__((weak,alias("vbat_adc_test")));
