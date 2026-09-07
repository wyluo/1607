/*
 * test_dsp_swintr.c
 *
 *  Created on: 2021Äê4ÔÂ9ÈÕ
 *      Author: DELL
 */
#include "test.h"
#include <stdio.h>
#include "dsp_swintr.h"
#include "hal_trace.h"

///
typedef struct{
    dsp_swintr_e irq;
    int count;
    void* priv;
}test_dsp_swintr_t;
static void test_cbswintr(void* swintr){
    test_dsp_swintr_t*obj = (test_dsp_swintr_t*)swintr;
    int irq = obj->irq;
    //clear irq(XT)
    dsp_swintr_clear(irq);
    //
    TRACE(0, "swintr[%d]callback(%d,%dms),priv=%p\n",irq,obj->count++,get_dsp_timer_ms(),obj->priv);
}
test_dsp_swintr_t _test_swintr[3];
void test_dsp_swintr_enable(){
    test_dsp_swintr_t*swintr;
    dsp_swintr_e irq;
    ///start
    irq = DSP_SWINTR_0;
    swintr = &_test_swintr[irq];
    swintr->irq=irq;
    swintr->count = 0;
    swintr->priv = (void *)0xaaaaaaa0;
    dsp_swintr_register(irq,test_cbswintr,swintr);
    ///
    irq = DSP_SWINTR_1;
    swintr = &_test_swintr[irq];
    swintr->irq=irq;
    swintr->count = 0;
    swintr->priv = (void *)0xaaaaaaa1;
    dsp_swintr_register(irq,test_cbswintr,swintr);
}
void test_dsp_swintr(){
    //start
    test_dsp_swintr_enable();
    //
    test_delay(1000);
    TRACE(0, "trigger swintr0\n");
    dsp_swintr_trigger(DSP_SWINTR_0);
    //
    test_delay(1000);
    TRACE(0, "trigger swintr1\n");
    dsp_swintr_trigger(DSP_SWINTR_1);
    //
    test_delay(1000);
    TRACE(0, "trigger swintr0&1\n");
    dsp_swintr_trigger(DSP_SWINTR_0);
    dsp_swintr_trigger(DSP_SWINTR_1);
    //
    test_delay(1000);
    TRACE(0, "disable swintr0,trigger swintr0&1\n");
    dsp_swintr_unregister(DSP_SWINTR_0);
    dsp_swintr_trigger(DSP_SWINTR_0);
    dsp_swintr_trigger(DSP_SWINTR_1);
    //
    test_delay(1000);
    TRACE(0, "disable swintr1,trigger swintr0&1\n");
    dsp_swintr_unregister(DSP_SWINTR_1);
    dsp_swintr_trigger(DSP_SWINTR_0);
    dsp_swintr_trigger(DSP_SWINTR_1);
}

