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
#ifdef GPADC_TEST
#include "cmsis_nvic.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_gpadc.h"
#include "mem_test.h"

#define INTR_TIMEOUT_MS                     4

#ifdef PMU_IRQ_UNIFIED
#define GPADC_IRQ_INDEX                     PMU_IRQn
#else
#define GPADC_IRQ_INDEX                     GPADC_IRQn
#endif

static volatile int gpadc_intr = 0;

static void gpadc_ch1_irq_handler(uint16_t irq_val, HAL_GPADC_MV_T volt)
{
    TRACE(0, "%s", __func__);
    gpadc_intr = 1;
}

static void gpadc_ch3_irq_handler(uint16_t irq_val, HAL_GPADC_MV_T volt)
{
    TRACE(0, "%s", __func__);
    gpadc_intr = 1;
}

int mtest_gpadc_test(void *arguments)
{
    uint32_t time = 0;
    int err = 0;

    TRACE(0, "========> GPADC TEST START");

    if (GPADC_IRQ_INDEX != INVALID_IRQn) {
        if (NVIC_GetPendingIRQ(GPADC_IRQ_INDEX)) {
            NVIC_ClearPendingIRQ(GPADC_IRQ_INDEX);
            // Ensure the next IRQ can be detected
            __DSB();
            __NOP();
            if (NVIC_GetPendingIRQ(GPADC_IRQ_INDEX)) {
                TRACE(0, "Error: irq cannot be cleared");
                err = -1;
                goto _exit;
            }
        }
    }

    hal_gpadc_open(HAL_GPADC_CHAN_3, HAL_GPADC_ATP_ONESHOT, gpadc_ch3_irq_handler);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    TRACE(0, "========> OPEN CH %d DONE", HAL_GPADC_CHAN_3);

    TRACE(0, "========> WAITING IRQ ...");
#endif
    time = flash_hal_sys_timer_get();
    while (1) {
        if ((TICKS_TO_MS(flash_hal_sys_timer_get() - time)) > INTR_TIMEOUT_MS) {
            err = 3;
            TRACE(0,"wait irq timeout");
            goto _exit;
        }
        if (gpadc_intr) {
            break;
        }
    }
    hal_gpadc_close(HAL_GPADC_CHAN_3);
    TRACE(1,"IRQ DONE1, %5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));

    gpadc_intr = 0;
    hal_gpadc_open(HAL_GPADC_CHAN_BATTERY, HAL_GPADC_ATP_ONESHOT, gpadc_ch1_irq_handler);
#if defined(MTEST_VERBOSE) && (MTEST_VERBOSE > 0)
    TRACE(0, "========> OPEN CH %d DONE", HAL_GPADC_CHAN_BATTERY);

    TRACE(0, "========> WAITING IRQ ...");
#endif
    time = flash_hal_sys_timer_get();
    while (1) {
        if ((TICKS_TO_MS(flash_hal_sys_timer_get() - time)) > INTR_TIMEOUT_MS) {
            err = 1;
            TRACE(1,"wait irq timeout");
            goto _exit;
        }
        if (gpadc_intr) {
            break;
        }
    }
    hal_gpadc_close(HAL_GPADC_CHAN_BATTERY);
    TRACE(1,"IRQ DONE2, %5u ms", TICKS_TO_MS(flash_hal_sys_timer_get() - time));

_exit:
    return err;
}

MTEST_CASE_DEF(gpadc_test_inst,
    "GPADC_TEST",
    MTEST_MODULE_GPADC,
    MTEST_CASE_GPADC,
    MTEST_ERRCODE_GPADC,
    mtest_gpadc_test,
    NULL,
    NULL);

#endif

