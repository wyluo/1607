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

#ifdef IRQ_CTRL_BASE

#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_irqc.h"
#include CHIP_SPECIFIC_HDR(reg_irqc)
#include "hal_location.h"

enum REG_TYPE_T {
    REG_TYPE_CAUSE,
    REG_TYPE_STATUS,
    REG_TYPE_MASK,
};

static struct IRQC_T * const irqc = (struct IRQC_T *)IRQ_CTRL_BASE;

void hal_irqc_enable(void)
{
    uint32_t i;

    hal_cmu_clock_enable(HAL_CMU_MOD_P_IRQCTL);
    hal_cmu_reset_clear(HAL_CMU_MOD_P_IRQCTL);

    for (i = 0; i < ARRAY_SIZE(irqc->MASK_CLR); i++) {
        irqc->MASK_CLR[i] = ~0UL;
    }

    irqc->ENABLE = 1;
}

void hal_irqc_disable(void)
{
    irqc->ENABLE = 0;

    hal_cmu_clock_disable(HAL_CMU_MOD_P_IRQCTL);
    hal_cmu_reset_set(HAL_CMU_MOD_P_IRQCTL);
}

ITCM_TEXT_LOC int hal_irqc_get_cause(uint32_t *val, uint32_t cnt)
{
    uint32_t i;

    if (cnt > ARRAY_SIZE(irqc->CAUSE)) {
        cnt = ARRAY_SIZE(irqc->CAUSE);
    }

    for (i = 0; i < cnt; i++) {
        val[i] = irqc->CAUSE[i];
    }

    return 0;
}

int hal_irqc_get_status(uint32_t *val, uint32_t cnt)
{
    uint32_t i;

    if (cnt > ARRAY_SIZE(irqc->STATUS)) {
        cnt = ARRAY_SIZE(irqc->STATUS);
    }

    for (i = 0; i < cnt; i++) {
        val[i] = irqc->STATUS[i];
    }

    return 0;
}

int hal_irqc_get_mask(uint32_t *val, uint32_t cnt)
{
    uint32_t i;

    if (cnt > ARRAY_SIZE(irqc->MASK_SET)) {
        cnt = ARRAY_SIZE(irqc->MASK_SET);
    }

    for (i = 0; i < cnt; i++) {
        val[i] = irqc->MASK_SET[i];
    }

    return 0;
}

static int hal_irqc_mask_config(uint32_t irq, int set)
{
    uint32_t index;
    uint32_t offset;

    if (irq >= ARRAY_SIZE(irqc->MASK_SET) * 32) {
        return 1;
    }

    index = irq / 32;
    offset = irq % 32;

    if (set) {
        irqc->MASK_SET[index] = (1 << offset);
    } else {
        irqc->MASK_CLR[index] = (1 << offset);
    }

    return 0;
}

int hal_irqc_mask_set(uint32_t irq)
{
    return hal_irqc_mask_config(irq, true);
}

int hal_irqc_mask_clear(uint32_t irq)
{
    return hal_irqc_mask_config(irq, false);
}

static int hal_irqc_irq_state(uint32_t irq, enum REG_TYPE_T type)
{
    uint32_t index;
    uint32_t offset;
    uint32_t active;

    if (irq >= ARRAY_SIZE(irqc->MASK_SET) * 32) {
        return 0;
    }

    index = irq / 32;
    offset = irq % 32;

    if (type == REG_TYPE_CAUSE) {
        active = irqc->CAUSE[index] & (1 << offset);
    } else if (type == REG_TYPE_STATUS) {
        active = irqc->STATUS[index] & (1 << offset);
    } else {
        active = irqc->MASK_SET[index] & (1 << offset);
    }

    return !!active;
}

int hal_irqc_cause_active(uint32_t irq)
{
    return hal_irqc_irq_state(irq, REG_TYPE_CAUSE);
}

int hal_irqc_status_active(uint32_t irq)
{
    return hal_irqc_irq_state(irq, REG_TYPE_STATUS);
}

int hal_irqc_mask_active(uint32_t irq)
{
    return hal_irqc_irq_state(irq, REG_TYPE_MASK);
}

#endif
