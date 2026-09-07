/* mbed Microcontroller Library
 * CMSIS-style functionality to support dynamic vectors
 *******************************************************************************
 * Copyright (c) 2011 ARM Limited. All rights reserved.
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 * 1. Redistributions of source code must retain the above copyright notice,
 *    this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright notice,
 *    this list of conditions and the following disclaimer in the documentation
 *    and/or other materials provided with the distribution.
 * 3. Neither the name of ARM Limited nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR
 * SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
 * CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY,
 * OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *******************************************************************************
 */
//#ifndef __ARM_ARCH_ISA_ARM
#include <stdint.h>
#include "plat_types.h"
#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "dsp_irqc.h"
#include "hal_cmu.h"
#include "hal_irqc.h"
#include "hal_location.h"
#include "hal_trace.h"

#include <xtensa/hal.h>

#ifdef RTOS
#include "xtensa_api.h"
extern void xt_unhandled_exception(XtExcFrame *frame);
extern xt_exc_handler xt_exception_table[XCHAL_EXCCAUSE_NUM];
#else
extern void xtos_unhandled_exception(void *arg);
extern xtos_handler xtos_c_handler_table[XCHAL_EXCCAUSE_NUM];
extern xtos_handler xtos_exc_handler_table[XCHAL_EXCCAUSE_NUM];
#endif

static uint32_t *vector_table;

// static uint32_t vector_table[] __attribute__((alias("xtos_exc_handler_table")));aaa

void NVIC_DisableAllIRQs(void)
{

}

NVIC_DEFAULT_FAULT_HANDLER_T NVIC_default_handler;

POSSIBLY_UNUSED
static const uint32_t BOOT_RODATA_FLASH_LOC fault_handlers[NVIC_USER_IRQ_OFFSET] = {
    0
};

void BOOT_TEXT_FLASH_LOC NVIC_InitVectors(void)
{
#ifndef RTOS
    vector_table = (uint32_t *)xtos_exc_handler_table;
    NVIC_default_handler = (NVIC_DEFAULT_FAULT_HANDLER_T)&xtos_unhandled_exception;
#else
    vector_table = (uint32_t *)xt_exception_table;
    NVIC_default_handler = (NVIC_DEFAULT_FAULT_HANDLER_T)&xt_unhandled_exception;
#endif

}

void NVIC_SetDefaultFaultHandler(NVIC_DEFAULT_FAULT_HANDLER_T handler)
{
    int i, ret = 0;
    for (i = 0; i < NVIC_NUM_VECTORS; i++) {
        if (vector_table[i] == (uint32_t)NVIC_default_handler) {
#ifndef RTOS
            ret = xtos_set_exception_handler(i, (xtos_handler)handler, NULL);
#else
            xt_set_exception_handler(i, (xt_exc_handler)handler);
#endif
            if(ret != 0) {
                TRACE(0, "%p = %p %d", NVIC_default_handler, handler, ret);
                return;
            }
            // TRACE(0, "%p = %p %d", NVIC_default_handler, handler, ret);
        }

    }
}

void NVIC_SetIrqHandler(uint16_t irq,NVIC_DEFAULT_FAULT_HANDLER_T handler)
{
    vector_table[irq] = (uint32_t)handler;
}

uint32_t* NVIC_GetVectorTab()
{
    return vector_table;
}

///////////////////////////////////////////////////
typedef void (*IRQHandler)(void);

typedef struct irq_handler_t{
    uint8_t IRQn;
    uint8_t irq;
    uint8_t priv;
    uint8_t flags;
    IRQHandler func;
} irq_handler_t;

static irq_handler_t _dsp_intr_tbl[] = {
    DSP_INTR_TABLE
};

static irq_handler_t *_dsp_intr_curr = NULL;
///
static irq_handler_t* dsp_intr_get(IRQn_Type IRQn){
    if(IRQn>=sizeof(_dsp_intr_tbl)/sizeof(irq_handler_t)){
        return NULL;
    }
    irq_handler_t* hds = &_dsp_intr_tbl[IRQn];
    if (hds->IRQn != IRQn) {
        ASSERT(false, "Bad IRQn cfg: %d (expecting %d)\n", hds->IRQn, IRQn);
    }
    if(hds->irq >= DSP_CORE_IRQ_CNT)
        return NULL;
    return hds;
}

static void dsp_intr_handler(void*vector){
    irq_handler_t *irqh=(irq_handler_t *)vector;
    _dsp_intr_curr = irqh;
    irqh->func();
    _dsp_intr_curr = NULL;
}
//
void hifi_set_vector(IRQn_Type IRQn, uint32_t vector)
{
    irq_handler_t* hd = dsp_intr_get(IRQn);
    if (hd) {
        //irqh->IRQn = IRQn;
        hd->func = (IRQHandler)vector;
        if (hd->irq == DSP_EXT_IRQ_IRQC) {
            dsp_irqc_register(hd->IRQn,dsp_intr_handler,(void*)hd);
        } else if (hd->irq < DSP_CORE_IRQ_CNT) {
#ifdef RTOS
            xt_set_interrupt_handler(hd->irq,(xt_handler)dsp_intr_handler, (void*)hd);
#else
            xtos_set_interrupt_handler(hd->irq,(xtos_handler)dsp_intr_handler, (void*)hd, NULL);
#endif
        }
    }
}

void NVIC_NMIHandler(void)
{
    //TRACE(0, "%s", __func__);
}

void NVIC_EnableIRQ(IRQn_Type IRQn)
{
    irq_handler_t* hd = dsp_intr_get(IRQn);
    if (hd && hd->func) {
        if (hd->irq == DSP_EXT_IRQ_IRQC) {
            dsp_irqc_enable(hd->IRQn);
        } else if (hd->irq < DSP_CORE_IRQ_CNT) {
#ifdef RTOS
            xt_interrupt_enable(hd->irq);
#else
            xtos_interrupt_enable(hd->irq);
#endif
        }
    }
}

void NVIC_DisableIRQ(IRQn_Type IRQn)
{
    irq_handler_t* hd = dsp_intr_get(IRQn);
    if (hd) {
        if(hd->irq == DSP_EXT_IRQ_IRQC){
            dsp_irqc_disable(hd->IRQn);
        } else if (hd->irq < DSP_CORE_IRQ_CNT) {
#ifdef RTOS
            xt_interrupt_disable(hd->irq);
#else
            xtos_interrupt_disable(hd->irq);
#endif
        }
    }
}

void NVIC_SetPriority(IRQn_Type IRQn, uint32_t priority)
{
    irq_handler_t* hd = dsp_intr_get(IRQn);
    if(hd){
    }
}

uint32_t NVIC_GetPriority(IRQn_Type IRQn)
{
    irq_handler_t* hd = dsp_intr_get(IRQn);
    if(hd){
    }
    return 0;
}

void NVIC_ClearPendingIRQ(IRQn_Type IRQn)
{
    irq_handler_t* hd = dsp_intr_get(IRQn);
    if (hd) {
        if (hd->irq < DSP_CORE_IRQ_CNT && hd->irq != DSP_EXT_IRQ_IRQC) {
            xthal_interrupt_clear(hd->irq);
        }
    }
}

void NVIC_SystemReset(void)
{
}

uint32_t NVIC_GetActive(IRQn_Type IRQn)
{
    irq_handler_t* hd = dsp_intr_get(IRQn);
    if (hd) {
        if (hd->irq == DSP_EXT_IRQ_IRQC) {
            return dsp_irqc_get_active(hd->IRQn);
        } else if (hd->irq < DSP_CORE_IRQ_CNT) {
            return !!xthal_interrupt_pending(hd->irq);
        }
    }
    return 0;
}

uint32_t NVIC_GetEnIntGroup(uint8_t ngroup)
{
#if XCHAL_NUM_INTERRUPTS > 32
    uint32_t intmask = 0;
    intmask = xthal_get_intenable_extd(ngroup);
    return intmask;
#else
    uint8_t n;
    uint32_t ISER[(USER_IRQn_QTY + 31) / 32], irqn;
    uint32_t int_reg = 0, intmask = 0;

    hal_irqc_get_mask(ISER, ARRAY_SIZE(ISER));

    int_reg = xthal_get_intenable();

    for (irqn = 0; irqn < USER_IRQn_QTY; irqn++) {
        irq_handler_t* hd = dsp_intr_get(irqn);
        if (hd) {
            if (hd->irq < DSP_CORE_IRQ_CNT && hd->irq != DSP_EXT_IRQ_IRQC) {
                if (int_reg & (1 << hd->irq)) {
                    n = irqn / 32;
                    ISER[n] |= 1 << (irqn % 32);
                }
            }
        }
    }
    intmask |= ISER[ngroup];
    return intmask;
#endif
}

IRQn_Type NVIC_GetCurrentActiveIRQ(void)
{
    if (_dsp_intr_curr)
        return _dsp_intr_curr->IRQn;
    return INVALID_IRQn;
}

void BOOT_TEXT_FLASH_LOC NVIC_SetResetHandler(NVIC_DEFAULT_FAULT_HANDLER_T handler)
{
#if 1
    extern void _WakeupVector(void);
    hal_cmu_dsp_set_vector((uint32_t)_WakeupVector);
#else
    hal_cmu_dsp_set_vector((uint32_t)handler);
#endif
}

bool NVIC_TriggerIrq(uint16_t IRQn)
{
    irq_handler_t* hd = dsp_intr_get(IRQn);
    if (hd && hd->func) {
        switch (IRQn) {
        case SWINTR0_IRQn:
        case SWINTR1_IRQn:
            xthal_interrupt_trigger(hd->irq);
            break;
        default:
            return false;
        }
        TRACE(0 , "trigger intr%d:%d\n",IRQn,hd->irq);
        return true;
    }
    return false;
}

void NVIC_PowerDownSleep(uint32_t *buf, uint32_t cnt)
{
}

void NVIC_PowerDownWakeup(uint32_t *buf, uint32_t cnt)
{
}
