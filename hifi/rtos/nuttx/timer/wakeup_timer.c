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
#include "debug.h"
#include "hwtimer_list.h"

static HWTIMER_ID wakeup_timer = NULL;

#ifdef BES_PM_DEBUG
#undef pwrinfo
#define pwrinfo(fmt,...) \
    hal_uart_printf(fmt"\n", ##__VA_ARGS__);
#endif

static void wakeup_timer_handler(void *param)
{
    extern void wakeup_irq_handler(void);
    wakeup_irq_handler();
}

void hal_wakeup_timer_alloc_timer()
{
    if(wakeup_timer == NULL)
    {
        hwtimer_init();
        wakeup_timer = hwtimer_alloc(wakeup_timer_handler, NULL);
        ASSERT(wakeup_timer, "no available hw timer !!!!!");
    }
}

void hal_wakeup_timer_start(uint32_t os_us)
{
    //printf("hal_wakeup_timer_start %d\n",os_ticks);
    if(wakeup_timer == NULL)
        return;
    enum E_HWTIMER_T ret = hwtimer_start(wakeup_timer, US_TO_HWTICKS(os_us));
    pwrinfo("hal_wakeup_timer_start:%d us, ret:0x%x",os_us,ret);
}

void hal_wakeup_timer_stop()
{
    if(wakeup_timer == NULL)
        return;
    enum E_HWTIMER_T ret = hwtimer_stop(wakeup_timer);
    (void) ret;
    //pwrinfo("hal_wakeup_timer_stop ret:0x%x",ret);
}

uint32_t  hal_sched_freerun_timer_get(void)
{
#if 1 //!defined(CHIP_A7_DSP) && defined(CONFIG_USE_SLOW_TIMER) || defined(CONFIG_BES_ONESHOT_SYSTICK)
    return hal_sys_timer_get();
#else
    return hal_fast_sys_timer_get();
#endif
}
