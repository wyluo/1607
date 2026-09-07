/***************************************************************************
 *
 * Copyright 2021-2023 BES.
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
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "dsp_irqc.h"
#include "hal_irqc.h"
#include "hal_trace.h"
#include <xtensa/hal.h>
#include "hal_location.h"

#if defined(__NuttX__)
#elif defined(RTOS)
#include "xtensa_api.h"
#else
#include <xtensa/xtruntime.h>
#endif

#define IRQC_CAUSE_REG_CNT                  ((USER_IRQn_QTY + 31) / 32)

struct DSP_USER_IRQ_TABLE_T {
    void(*cb)(void*priv);
    void* priv;
};

static struct DSP_USER_IRQ_TABLE_T user_irq_tbl[USER_IRQn_QTY];
static int POSSIBLY_UNUSED irq_enabled;

void dsp_irqc_print(void)
{
    uint32_t cause[IRQC_CAUSE_REG_CNT], status[IRQC_CAUSE_REG_CNT], mask[IRQC_CAUSE_REG_CNT];
    uint32_t i;

    hal_irqc_get_cause(cause, IRQC_CAUSE_REG_CNT);
    hal_irqc_get_status(status, IRQC_CAUSE_REG_CNT);
    hal_irqc_get_mask(mask, IRQC_CAUSE_REG_CNT);

    for (i = 0; i < IRQC_CAUSE_REG_CNT; i++) {
        TRACE(0, "[%u/%u] C=%08X S=%08X M=%08X", i, IRQC_CAUSE_REG_CNT, cause[i], status[i], mask[i]);
    }
}

#if defined(__NuttX__)
static void POSSIBLY_UNUSED cb_dsp_irqc(int osirq, void *context, FAR void *val)
#else
ITCM_TEXT_LOC static void POSSIBLY_UNUSED cb_dsp_irqc(void* val)
#endif
{
    uint32_t cause[IRQC_CAUSE_REG_CNT];
    uint32_t i, j;
    uint32_t irq;

    //dsp_irqc_print();

    hal_irqc_get_cause(cause, IRQC_CAUSE_REG_CNT);

    for (i = 0; i < IRQC_CAUSE_REG_CNT; i++) {
        j = 0;
        while (cause[i]) {
            if (cause[i] & (1 << j)) {
                cause[i] &= ~(1 << j);
                irq = i * 32 + j;
                if (user_irq_tbl[irq].cb) {
                    //TRACE(0, "callback dsp user irq %u",irq);
                    user_irq_tbl[irq].cb(user_irq_tbl[irq].priv);
                }
            }
            j++;
        }
    }
}

int dsp_irqc_register(IRQn_Type irq, void(*cb)(void*priv), void*priv)
{
    IRQn_Type irq_c = DSP_EXT_IRQ_TO_IRQC(irq);

    if (irq >= USER_IRQn_QTY) {
        return 1;
    }

    TRACE(0, "register dsp user irq:%u irq_c:%u cb:%p", irq, irq_c, cb);
    user_irq_tbl[irq_c].cb = cb;
    user_irq_tbl[irq_c].priv = priv;
    return 0;
}

int dsp_irqc_enable(IRQn_Type irq)
{
#ifdef IRQ_CTRL_BASE
    IRQn_Type irq_c = DSP_EXT_IRQ_TO_IRQC(irq);

    if (irq >= USER_IRQn_QTY) {
        return 1;
    }

    if (!irq_enabled) {
        irq_enabled = true;
        TRACE(0, "enable dsp irqc irq");

        uint32_t core_irq = DSP_EXT_IRQ_IRQC;

        hal_irqc_enable();
#if defined(__NuttX__)
        irq_attach(core_irq, cb_dsp_irqc, (void *)user_irq_tbl);
        up_enable_irq(core_irq);
#elif defined(RTOS)
        xt_interrupt_disable(core_irq);
        xt_set_interrupt_handler(core_irq, (xt_handler)cb_dsp_irqc, (void*)user_irq_tbl);
        xt_interrupt_clear(core_irq);
        xt_interrupt_enable(core_irq);
#else
        xtos_interrupt_disable(core_irq); /* Lock out interrupts */
        xtos_set_interrupt_handler(core_irq, (xtos_handler)cb_dsp_irqc, (void*)user_irq_tbl, NULL);
        xthal_interrupt_clear(core_irq);
        xtos_interrupt_enable(core_irq);
#endif
    }

    TRACE(0, "enable dsp user irq:%u irq_c:%u",irq, irq_c);
    hal_irqc_mask_set(irq_c);
#endif
    return 0;
}

int dsp_irqc_disable(IRQn_Type irq)
{
#ifdef IRQ_CTRL_BASE
    IRQn_Type irq_c = DSP_EXT_IRQ_TO_IRQC(irq);

    if (irq >= USER_IRQn_QTY) {
        return 1;
    }

    TRACE(0, "disable dsp user irq:%u irq_c:%u",irq, irq_c);
    hal_irqc_mask_clear(irq_c);
#endif
    return 0;
}

int dsp_irqc_get_active(IRQn_Type irq)
{
    IRQn_Type irq_c = DSP_EXT_IRQ_TO_IRQC(irq);

    return hal_irqc_cause_active(irq_c);
}
