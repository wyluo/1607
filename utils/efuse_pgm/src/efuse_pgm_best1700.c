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
#include CHIP_SPECIFIC_HDR(reg_aonpmu)
#include "efuse_pgm.h"
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_trace.h"

static struct AONPMU_T * const aonpmu = (struct AONPMU_T *)AON_PMU_BASE;

int pmu_set_efuse(enum PMU_EFUSE_PAGE_T page, unsigned short efuse)
{
    unsigned int efuse_val;
    unsigned int reg_val;
    int i;

    // Enable CLK_EN and PGM_MODE
    reg_val = AON_PMU_REG_EFUSE_CLK_EN | AON_PMU_REG_EFUSE_PGM_READ_SEL;
    aonpmu->EFUSE_CTRL = reg_val;

    // Enable TURN_ON
    reg_val |= AON_PMU_REG_EFUSE_TURN_ON;
    aonpmu->EFUSE_CTRL = reg_val;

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
            reg_val = SET_BITFIELD(reg_val, AON_PMU_REG_EFUSE_ADDRESS, ((i << 7) | (page & 0x7F)));
            aonpmu->EFUSE_CTRL = reg_val;
            hal_sys_timer_delay_us(30);

            // Set Strobe Trigger = 1
            reg_val |= AON_PMU_REG_EFUSE_STROBE_TRIGGER;
            aonpmu->EFUSE_CTRL = reg_val;
            hal_sys_timer_delay_us(5);

            // set Strobe Trigger = 0
            reg_val &= ~AON_PMU_REG_EFUSE_STROBE_TRIGGER;
            aonpmu->EFUSE_CTRL = reg_val;
        }
    }

    // Disable TURN_ON
    reg_val &= ~(AON_PMU_REG_EFUSE_TURN_ON | AON_PMU_REG_EFUSE_ADDRESS_MASK);
    aonpmu->EFUSE_CTRL = reg_val;
    hal_sys_timer_delay_us(30);

    // Disable CLK_EN and PGM_MODE
    aonpmu->EFUSE_CTRL = 0;

    return 0;
}
