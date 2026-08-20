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
#include "efuse_pgm.h"
#include "hal_timer.h"

// REG_B7
#define REG_EFUSE_ADDRESS_SHIFT             6
#define REG_EFUSE_ADDRESS_MASK              (0x3FF << REG_EFUSE_ADDRESS_SHIFT)
#define REG_EFUSE_ADDRESS(n)                BITFIELD_VAL(REG_EFUSE_ADDRESS, n)
#define REG_EFUSE_STROBE_TRIGGER            (1 << 5)
#define REG_EFUSE_TURN_ON                   (1 << 4)
#define REG_EFUSE_CLK_EN                    (1 << 3)
#define REG_EFUSE_READ_MODE                 (1 << 2)
#define REG_EFUSE_PGM_MODE                  (1 << 1)
#define REG_EFUSE_PGM_READ_SEL              (1 << 0)

// REG_147
#define REG_EFUSE_CLK_OSC_SEL               (1 << 14)

enum PMU_REG_T {
    PMU_REG_EFUSE_CTRL          = 0xB7,
    PMU_REG_EFUSE_CLOCK_CTRL    = 0x147,
};

int pmu_set_efuse(enum PMU_EFUSE_PAGE_T page, unsigned short efuse)
{
    int ret;
    unsigned short val;
    unsigned int efuse_val;
    int i;

    // Sel fast clk
    pmu_read(PMU_REG_EFUSE_CLOCK_CTRL, &val);
    if ((val & REG_EFUSE_CLK_OSC_SEL) == 0) {
        val = REG_EFUSE_CLK_OSC_SEL;
        ret = pmu_write(PMU_REG_EFUSE_CLOCK_CTRL, val);
        if (ret) {
            goto _exit;
        }
        hal_sys_timer_delay_us(100);
    }

    // Enable CLK_EN
    val = REG_EFUSE_CLK_EN;
    ret = pmu_write(PMU_REG_EFUSE_CTRL, val);
    if (ret) {
        goto _exit;
    }

    // Select PGM_MODE
    val |= REG_EFUSE_PGM_READ_SEL;
    ret = pmu_write(PMU_REG_EFUSE_CTRL, val);
    if (ret) {
        goto _exit;
    }

    // Enable TURN_ON
    val |= REG_EFUSE_TURN_ON;
    ret = pmu_write(PMU_REG_EFUSE_CTRL, val);
    if (ret) {
        goto _exit;
    }

#ifdef PMU_EFUSE_NO_REDUNDANCY
    if (page & 1) {
        efuse_val = (efuse << 16);
    } else {
        efuse_val = efuse;
    }
    page /= 2;
#else
    efuse_val = (efuse << 16) | efuse;
#endif

    for (i = 0; i < 32; i++) {
        if (efuse_val & (1 << i)) {
            // Write Address
            val = SET_BITFIELD(val, REG_EFUSE_ADDRESS, ((i << 5) | (page & 0x1F)));
            ret = pmu_write(PMU_REG_EFUSE_CTRL, val);
            if (ret) {
                goto _exit;
            }

            // Set Strobe Trigger = 1
            val |= REG_EFUSE_STROBE_TRIGGER;
            ret = pmu_write(PMU_REG_EFUSE_CTRL, val);
            if (ret) {
                goto _exit;
            }

            // set Strobe Trigger = 0
            val &= ~REG_EFUSE_STROBE_TRIGGER;
            ret = pmu_write(PMU_REG_EFUSE_CTRL, val);
            if (ret) {
                goto _exit;
            }
        }
    }

_exit:
    // Disable TURN_ON
    val &= ~REG_EFUSE_TURN_ON;
    ret = pmu_write(PMU_REG_EFUSE_CTRL, val);

    // Disable CLK_EN and PGM_MODE
    val &= ~(REG_EFUSE_CLK_EN | REG_EFUSE_PGM_READ_SEL);
    ret = pmu_write(PMU_REG_EFUSE_CTRL, val);

    return ret;
}

