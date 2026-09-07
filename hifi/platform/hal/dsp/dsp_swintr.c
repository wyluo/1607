/*
 * dsp_swintr.c
 *
 *  Created on: 2021.04.09
 *      Author: DELL
 */
#include <stdio.h>
#include "dsp_swintr.h"
#include "hal_trace.h"
#include <xtensa/hal.h>

#ifdef RTOS
#include "xtensa_api.h"
#else
#include <xtensa/xtruntime.h>
#endif

#define DSP_SWINTR_BASE 3
//
void dsp_swintr_register(dsp_swintr_e irq0,void(*cb)(void*priv),void*priv){
    int irq = DSP_SWINTR_BASE+irq0;
    TRACE(0, "enable dsp swintr%d:%d\n",irq,irq0);
    //set irq handle & enable
#ifdef RTOS
    xt_interrupt_disable(irq); /* Lock out interrupts */
    xt_set_interrupt_handler(irq,(xt_handler)cb, (void*)priv);
    xt_interrupt_clear(irq);
    xt_interrupt_enable(irq);
#else
    xtos_interrupt_disable(irq); /* Lock out interrupts */
    xtos_set_interrupt_handler(irq,(xtos_handler)cb, (void*)priv, NULL);
    xthal_interrupt_clear(irq);
    xtos_interrupt_enable(irq);
#endif
}
void dsp_swintr_unregister(dsp_swintr_e irq0){
    int irq = DSP_SWINTR_BASE+irq0;
    TRACE(0, "disable dsp swintr%d:%d\n",irq0,irq);
#ifdef RTOS
    xt_interrupt_disable(irq);
#else
    xtos_interrupt_disable(irq);
#endif
}
void dsp_swintr_trigger(dsp_swintr_e irq0){
    int irq = DSP_SWINTR_BASE+irq0;
    TRACE(0, "trigger dsp swintr%d:%d\n",irq0,irq);
    xthal_interrupt_trigger(irq);
}
void dsp_swintr_clear(dsp_swintr_e irq0){
    int irq = DSP_SWINTR_BASE+irq0;
    TRACE(0, "clear dsp swintr%d:%d\n",irq0,irq);
    xthal_interrupt_clear(irq);
}
