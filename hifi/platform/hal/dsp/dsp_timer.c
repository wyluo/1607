/*
 * dsp_timer.c
 *
 *  Created on: 2021.04.09
 *      Author: DELL
 */
#include <stdio.h>
#include "dsp_timer.h"
#include "hal_trace.h"
#include <xtensa/hal.h>

#ifdef RTOS
#include "xtensa_api.h"
#else
#include <xtensa/xtruntime.h>
#endif
//
#define DSP_TIMER_BASE 0
//
void dsp_timer_start(dsp_timer_t* timer,void(*cb)(dsp_timer_t*timer)){
    int irq = DSP_TIMER_BASE+timer->irq;
    TRACE(0, "start dsp timer%d:%d\n",timer->irq,irq);
    int interval = timer->interval;

    //set irq handle & enable
#ifdef RTOS
    xt_interrupt_disable(irq); /* Lock out interrupts */
    xt_set_interrupt_handler(irq,(xt_handler)cb, (void*)timer);
    xt_interrupt_clear(irq);
    xthal_set_ccompare(irq,xthal_get_ccount()+interval);
    xt_interrupt_enable(irq);
#else
    xtos_interrupt_disable(irq); /* Lock out interrupts */
    xtos_set_interrupt_handler(irq,(xtos_handler)cb, (void*)timer, NULL);
    xthal_interrupt_clear(irq);
    xthal_set_ccompare(irq,xthal_get_ccount()+interval);
    xtos_interrupt_enable(irq);
#endif
}
void dsp_timer_stop(dsp_timer_e irq0){
    int irq = DSP_TIMER_BASE+irq0;
    TRACE(0, "stop dsp timer%d:%d\n",irq0,irq);
#ifdef RTOS
    xt_interrupt_disable(irq);
#else
    xtos_interrupt_disable(irq);
#endif
}
void dsp_timer_clear(dsp_timer_e irq0){
    int irq = DSP_TIMER_BASE+irq0;
    TRACE(0, "clear dsp timer%d:%d\n",irq0,irq);
    xthal_interrupt_clear(irq);
}
void dsp_timer_next(dsp_timer_t* timer){
    int irq = DSP_TIMER_BASE+timer->irq;
    xthal_set_ccompare(irq,xthal_get_ccount()+timer->interval);
}
