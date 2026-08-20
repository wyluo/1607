/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include "efuse_pgm.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_trace.h"

// 3F   PMU_REG_EFUSE_CTRL
#define TSMC_EFUSE_A_SHIFT                  0
#define TSMC_EFUSE_A_MASK                   (0x3F << TSMC_EFUSE_A_SHIFT)
#define TSMC_EFUSE_A(n)                     BITFIELD_VAL(TSMC_EFUSE_A, n)
#define TSMC_EFUSE_CLK_EN                   (1 << 8)
#define TSMC_EFUSE_NR                       (1 << 9)
#define TSMC_EFUSE_MR                       (1 << 10)
#define MANUAL_MODE                         (1 << 11)
#define TSMC_EFUSE_PGENB                    (1 << 12)
#define REG_MARGIN_READ                     (1 << 13)

// 40   PMU_REG_EFUSE_SEL
#define TSMC_EFUSE_STROBE_TRIG              (1 << 0)
#define TSMC_EFUSE_STROBE_WIDTH_SHIFT       1
#define TSMC_EFUSE_STROBE_WIDTH_MASK        (0xFF << TSMC_EFUSE_STROBE_WIDTH_SHIFT)
#define TSMC_EFUSE_STROBE_WIDTH(n)          BITFIELD_VAL(TSMC_EFUSE_STROBE_WIDTH, n)
#define REG_READ_STROBE_WIDTH_SHIFT         9
#define REG_READ_STROBE_WIDTH_MASK          (0xF << REG_READ_STROBE_WIDTH_SHIFT)
#define REG_READ_STROBE_WIDTH(n)            BITFIELD_VAL(REG_READ_STROBE_WIDTH, n)
#define EFUSE_SEL_SHIFT                     13
#define EFUSE_SEL_MASK                      (0x7 << EFUSE_SEL_SHIFT)
#define EFUSE_SEL(n)                        BITFIELD_VAL(EFUSE_SEL, n)

enum PMU_REG_T {
    PMU_REG_EFUSE_CTRL          = 0x3F,
    PMU_REG_EFUSE_SEL           = 0x40,
};

int pmu_set_efuse(enum PMU_EFUSE_PAGE_T page, unsigned short efuse)
{
    int ret;
    uint16_t ctrl;
    uint16_t sel;
    uint8_t block;
    uint8_t bit_offset;
    int i;

    block = page * 16 / 64;
    bit_offset = page * 16 % 64;

    //hal_cmu_pmu_fast_clock_enable();

    ctrl = TSMC_EFUSE_CLK_EN | MANUAL_MODE;
    sel = TSMC_EFUSE_STROBE_WIDTH(0x14) | REG_READ_STROBE_WIDTH(4) | EFUSE_SEL(block);

    // Enable CLK_EN and MANUAL, PROGRAM
    ret = pmu_write(PMU_REG_EFUSE_CTRL, ctrl);
    if (ret) {
        goto _exit;
    }

    for (i = 0; i < 16; i++) {
        if (efuse & (1 << i)) {
            // Write Address
            ctrl = SET_BITFIELD(ctrl, TSMC_EFUSE_A, (i + bit_offset));
            ret = pmu_write(PMU_REG_EFUSE_CTRL, ctrl);
            if (ret) {
                goto _exit;
            }

            // Set Strobe Trigger = 1
            sel |= TSMC_EFUSE_STROBE_TRIG;
            ret = pmu_write(PMU_REG_EFUSE_SEL, sel);
            if (ret) {
                goto _exit;
            }

            // set Strobe Trigger = 0
            sel &= ~TSMC_EFUSE_STROBE_TRIG;
            ret = pmu_write(PMU_REG_EFUSE_SEL, sel);
            if (ret) {
                goto _exit;
            }

            hal_sys_timer_delay(100);
        }
    }

_exit:
    // Disable PROGRAM
    ctrl = SET_BITFIELD(ctrl, TSMC_EFUSE_A, 0) | TSMC_EFUSE_PGENB;
    ret = pmu_write(PMU_REG_EFUSE_CTRL, ctrl);

    // Disable CLK_EN
    ctrl &= ~TSMC_EFUSE_CLK_EN;
    ret = pmu_write(PMU_REG_EFUSE_CTRL, ctrl);

    // Disable MANUAL
    ctrl &= ~MANUAL_MODE;
    ret = pmu_write(PMU_REG_EFUSE_CTRL, ctrl);

    //hal_cmu_pmu_fast_clock_disable();

    return ret;
}

