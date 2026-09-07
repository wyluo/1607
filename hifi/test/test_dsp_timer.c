/*
 * test_dsp_timer.c
 *
 *  Created on: 2021Äê4ÔÂ9ÈÕ
 *      Author: DELL
 */
#include "test.h"
#include <stdio.h>
#include "dsp_timer.h"

///
typedef struct{
    dsp_timer_t timer;
    int count;
    void* priv;
}test_dsp_timer_t;
static void test_cbtimer(dsp_timer_t* timer){
    test_dsp_timer_t*obj = (test_dsp_timer_t*)timer;
    int irq = timer->irq;
    //clear irq(XT)
    dsp_timer_clear(irq);
    //update timer
    dsp_timer_next(timer);
    //
    TRACE(0, "timer[%d]callback(%d,%dms),priv=%p\n",irq,obj->count++,get_dsp_timer_ms(),obj->priv);
}
test_dsp_timer_t _test_timer[6];
void test_dsp_timer_start(){
    test_dsp_timer_t*timer;
    dsp_timer_e irq;
    ///start
    irq = DSP_TIMER_0;
    timer = &_test_timer[irq];
    timer->timer.irq=irq;
    timer->timer.interval = dsp_ms_to_ticks(1000);
    timer->count = 0;
    timer->priv = (void *)0xaaaaaaa0;
    dsp_timer_start((dsp_timer_t*)timer,test_cbtimer);
    ///
    irq = DSP_TIMER_1;
    timer = &_test_timer[irq];
    timer->timer.irq=irq;
    timer->timer.interval = dsp_ms_to_ticks(700);
    timer->count = 0;
    timer->priv = (void *)0xaaaaaaa1;
    dsp_timer_start((dsp_timer_t*)timer,test_cbtimer);
    ///
    irq = DSP_TIMER_2;
    timer = &_test_timer[irq];
    timer->timer.irq=irq;
    timer->timer.interval = dsp_ms_to_ticks(300);
    timer->count = 0;
    timer->priv = (void *)0xaaaaaaa2;
    dsp_timer_start((dsp_timer_t*)timer,test_cbtimer);
}
void test_dsp_timer(){
    //start
    test_dsp_timer_start();
    //stop
    test_delay(5000);
    dsp_timer_stop(DSP_TIMER_0);
    test_delay(5000);
    dsp_timer_stop(DSP_TIMER_1);
    test_delay(5000);
    dsp_timer_stop(DSP_TIMER_2);
    //timer restart
    test_dsp_timer_start();
    test_delay(5000);
    dsp_timer_stop(DSP_TIMER_0);
    dsp_timer_stop(DSP_TIMER_1);
    dsp_timer_stop(DSP_TIMER_2);
}

