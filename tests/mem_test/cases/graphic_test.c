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
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "mem_test.h"

extern int run_graphic_test_cases(void);

int graphic_test(void *arguments)
{
    int err = 0;
    uint32_t time;

    TRACE(1, "%s: start", __func__);

    time = flash_hal_sys_timer_get();
    err = run_graphic_test_cases();
    TRACE(1,"cost %5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));

    return err;
}

MTEST_CASE_DEF(graphic_test_inst,
    "GRAPHIC_TEST",
    MTEST_MODULE_GRAPHIC,
    MTEST_CASE_GRAPHIC_DSI,
    MTEST_ERRCODE_GRAPHIC,
    graphic_test,
    NULL,
    NULL);


