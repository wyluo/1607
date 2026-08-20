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
#include "hal_spi.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hwtimer_list.h"
#include "pmu.h"
#include "ramrun_test.h"

enum CHARGER_STATE {
    CHARGER_PLUGOUT,
    CHARGER_PLUGIN,
};

enum CHARGER_DET_CTRL {
    CHARGER_DET_EN,
    CHARGER_DET_RESET,
};

static enum CHARGER_STATE charger_state = CHARGER_PLUGOUT;
static enum CHARGER_DET_CTRL charger_det_ctrl = CHARGER_DET_EN;
static HWTIMER_ID timer_id;

static void charger_timer_handler(void *param)
{
    int ret;
    unsigned short val;

    TRACE(0,"*** charger_timer_handler ***");

    if (charger_state == CHARGER_PLUGIN) {
        if (charger_det_ctrl == CHARGER_DET_RESET) {
            ret = pmu_write(0x6b, 0x0308);
            if (ret) {
                ASSERT(false, "Failed to enable charger detection");
            }
            charger_det_ctrl = CHARGER_DET_EN;
            hwtimer_start(timer_id, MS_TO_TICKS(500));
            TRACE(0,"CHARGER PLUGIN REPORTED ...");
        } else {
            ret = pmu_read(0x6c, &val);
            if (ret) {
                hwtimer_start(timer_id, MS_TO_TICKS(5));
                return;
            }
            ret = pmu_write(0x6c, val);
            if (ret) {
                ASSERT(false, "Failed to clear charger interrupts");
            }
            if ((val & 0x1) == 0) {
                TRACE(0,"Charger plugout");
                charger_state = CHARGER_PLUGOUT;
            }
            ret = pmu_write(0x6b, 0x0200);
            if (ret) {
                ASSERT(false, "Failed to reset charger detection");
            }
            charger_det_ctrl = CHARGER_DET_RESET;
            hwtimer_start(timer_id, MS_TO_TICKS(1));
        }
    } else if (charger_state == CHARGER_PLUGOUT) {
        if (charger_det_ctrl == CHARGER_DET_RESET) {
            ret = pmu_write(0x6b, 0x0b08);
            if (ret) {
                ASSERT(false, "Failed to enable charger detection");
            }
            charger_det_ctrl = CHARGER_DET_EN;
            TRACE(0,"CHARGER PLUGOUT REPORTED ...");
        } else {
            ret = pmu_read(0x6c, &val);
            if (ret) {
                hwtimer_start(timer_id, MS_TO_TICKS(5));
                return;
            }
            ret = pmu_write(0x6c, val);
            if (ret) {
                ASSERT(false, "Failed to clear charger interrupts");
            }
            if (val & 0x1) {
                TRACE(0,"Charger plugin");
                charger_state = CHARGER_PLUGIN;
            }
            ret = pmu_write(0x6b, 0x0200);
            if (ret) {
                ASSERT(false, "Failed to reset charger detection");
            }
            charger_det_ctrl = CHARGER_DET_RESET;
            hwtimer_start(timer_id, MS_TO_TICKS(1));
            return;
        }
    } else {
        ASSERT(false, "Invalid charger_state: %d", charger_state);
    }
}

static void charger_handler(void)
{
    int ret;

    TRACE(0,"*** charger_handler ***");

    ret = pmu_write(0x6b, 0x0308);
    if (ret) {
        ASSERT(false, "Failed to mask charger irq");
    }

    charger_det_ctrl = CHARGER_DET_EN;
    hwtimer_stop(timer_id);
    hwtimer_start(timer_id, MS_TO_TICKS(1));
}

void charger_test(void)
{
    int ret;
    int charger_on;

    charger_on = (pmu_charger_get_status() == PMU_CHARGER_PLUGIN);

    ret = pmu_write(0x6c, 0xffd3);
    if (ret) {
        ASSERT(false, "Failed to clear charger irq");
    }

    timer_id = hwtimer_alloc(charger_timer_handler, NULL);
    ASSERT(timer_id, "Failed to alloc hwtimer");;

    if (charger_on) {
        TRACE(0,"charger init on");

        ret = pmu_write(0x6b, 0x1600);
        if (ret) {
            ASSERT(false, "Failed to reset charger detection");
        }
        charger_state = CHARGER_PLUGIN;
        charger_det_ctrl = CHARGER_DET_RESET;
        hwtimer_start(timer_id, MS_TO_TICKS(1));
    } else {
        ret = pmu_write(0x6b, 0x0f08);
        if (ret) {
            ASSERT(false, "Failed to mask plug-out irq and unmask plug-in irq");
        }
    }

    NVIC_SetVector(CHARGER_IRQn, (uint32_t)charger_handler);
    NVIC_SetPriority(CHARGER_IRQn, IRQ_PRIORITY_NORMAL);
    NVIC_EnableIRQ(CHARGER_IRQn);

    SAFE_PROGRAM_STOP();
}

void test_main(void) __attribute__((weak,alias("charger_test")));
