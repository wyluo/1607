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

#ifdef PMU_WDT_LOAD_TEST
#include "hal_trace.h"
#include "hal_timer.h"
#include "mem_test.h"
#include "pmu.h"

int mtest_pmu_wdt_test(void *arguments)
{
    int err = 0;
    uint32_t time = hal_fast_sys_timer_get();

    TRACE(0, "%s: start", __func__);
    err = pmu_wdt_load_test();
    TRACE(0,"cost %5u ms", TICKS_TO_MS(hal_fast_sys_timer_get() - time));
    return err;
}

MTEST_CASE_DEF(pmu_wdt_test_inst,
    "PMU_WDT_TEST",
    MTEST_MODULE_PMU,
    MTEST_CASE_PMU_WDT,
    MTEST_ERRCODE_WDT,
    mtest_pmu_wdt_test,
    NULL,
    NULL);

#endif
