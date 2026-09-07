/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "hal_timer.h"
#include "reg_timer.h"
#include "cmsis_nvic.h"
#include "hal_trace.h"
#include "hal_location.h"
#include "debug.h"
#include "nuttx_timer.h"
#include "hwtimer_list.h"

/*
 * dual m33 core system use hwtimer as cpuload monitoring timer.
*/

typedef  struct {
    HWTIMER_ID ltimer;
    void (*irq_handler)(uint32_t elapsed);
    uint32_t ticks; //timer load
    uint32_t start; //timer start value
    bool is_enabled;
}cpuload_timer_t; 


static cpuload_timer_t   cpuload_timer;


uint32_t hal_cpuload_us_to_ticks(uint32_t us )
{
    return __US_TO_TICKS(us);
}

uint32_t hal_cpuload_ticks_to_us(uint32_t ticks )
{
    return  __TICKS_TO_US(ticks);
}

static uint32_t hal_cpuload_timer_get_elapsed_time(void)
{
    return hal_sys_timer_get() - cpuload_timer.start;
}

static void hal_cpuload_oneshot_irq_handler(void *data)
{
    uint32_t elapsed = hal_cpuload_timer_get_elapsed_time();
    tmrinfo("%s %d irqh:%p \r\n",__func__, __LINE__, cpuload_timer.irq_handler);
    if (cpuload_timer.irq_handler){
        cpuload_timer.irq_handler(elapsed);
    }
    tmrinfo("%s %d \r\n",__func__, __LINE__);
}


uint32_t  hal_cpuload_timer_alloc_timer(int channel)
{
    ASSERT((channel == 0 || channel == 1), "%s invalid timer channel: %d", __func__, channel );
    hwtimer_init();
    cpuload_timer.ltimer = hwtimer_alloc(hal_cpuload_oneshot_irq_handler, &cpuload_timer);
    ASSERT(cpuload_timer.ltimer, "no available hw timer !!!!!");

    tmrinfo("%s %d channel:%d \r\n ",__func__, __LINE__,channel );

    return (uint32_t)cpuload_timer.ltimer;
}


 void hal_cpuload_timer_set_load(uint32_t tch , uint32_t load, uint32_t delta)
{
    tmrinfo("%s %d  nload:%ld tch:%ld\r\n",__func__, __LINE__, (long int)load ,(long int)tch);
    cpuload_timer.ticks = load;

}



uint32_t  hal_cpuload_timer_get_value(uint32_t tch)
{
    return hal_cpuload_timer_get_elapsed_time();
}

uint32_t  hal_cpuload_timer_get_load(uint32_t tch)
{
    return cpuload_timer.ticks;
}

uint32_t hal_cpuload_timer_get_max(uint32_t tch)
{
    return 0xFFFFFFFF;
}



void hal_cpuload_timer_setup(uint32_t tch, enum BES_TIMER_TYPE_T type, BES_TIMER_IRQ_HANDLER handler)
{
    tmrinfo("%s %d  tch:%ld type:%d\r\n", __func__, __LINE__, (long int)tch, type);
    cpuload_timer.irq_handler = handler;
    cpuload_timer.is_enabled = true;
}



void hal_cpuload_timer_start(uint32_t tch, uint32_t load)
{
    HWTIMER_ID id = (HWTIMER_ID)tch;
    hwtimer_start( id, cpuload_timer.ticks);
    cpuload_timer.start = hal_sys_timer_get();
}

void hal_cpuload_timer_stop(uint32_t tch)
{
    HWTIMER_ID id = (HWTIMER_ID)tch;
    hwtimer_stop(id);
    cpuload_timer.is_enabled = false;
}

void bes_cpuload_timer_continue(uint32_t tch)
{
    HWTIMER_ID id = (HWTIMER_ID)tch;
    hwtimer_start( id, cpuload_timer.ticks);

}

int bes_cpuload_timer_is_enabled(uint32_t tch)
{
    return cpuload_timer.is_enabled;
}

void hal_cpuload_timer_reload(uint32_t tch, uint32_t load)
{
    cpuload_timer.ticks = load;
}




