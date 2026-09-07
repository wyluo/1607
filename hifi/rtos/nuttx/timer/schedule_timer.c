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
#ifndef CONFIG_BES_ONESHOT_SYSTICK
#if defined(CONFIG_USE_SLOW_TIMER)

#if defined(CONFIG_ARCH_CHIP_BES1600)
static struct DUAL_TIMER_T * const  dual_timer = (struct DUAL_TIMER_T *)TIMER0_BASE;
#define SCHED_TIMER0_IRQ    INVALID_IRQn
#define SCHED_TIMER1_IRQ    TIMER00_IRQn /* M55 use aon 0-0 */
#define SCHED_TIMER1_SUB_ID    (0)
#elif defined(CONFIG_ARCH_CHIP_BES1600_BTH)
static struct DUAL_TIMER_T * const  dual_timer = (struct DUAL_TIMER_T *)TIMER0_BASE;
#define SCHED_TIMER0_IRQ    INVALID_IRQn
#define SCHED_TIMER1_IRQ    TIMER01_IRQn /* BTH use aon 0-1 */
#define SCHED_TIMER1_SUB_ID    (1)
#elif defined(CONFIG_ARCH_CHIP_BES1600_SENS)
static struct DUAL_TIMER_T * const  dual_timer = (struct DUAL_TIMER_T *)TIMER0_BASE;
#define SCHED_TIMER0_IRQ    INVALID_IRQn
#define SCHED_TIMER1_IRQ    TIMER01_IRQn /* SENS use aon 1-1 */
#define SCHED_TIMER1_SUB_ID    (1)
#elif defined(CONFIG_ARCH_CHIP_BESHIFI4)
static struct DUAL_TIMER_T * const  dual_timer = (struct DUAL_TIMER_T *)TIMER0_BASE;
#define SCHED_TIMER0_IRQ    INVALID_IRQn
#define SCHED_TIMER1_IRQ    AON_TIMER1_IRQn /* HIFI4 use aon 1-0 */
#define SCHED_TIMER1_SUB_ID    (0)
#else /* !CONFIG_ARCH_CHIP_BEST1600 */
static struct DUAL_TIMER_T * const  dual_timer = (struct DUAL_TIMER_T *)TIMER0_BASE;
#define SCHED_TIMER0_IRQ    TIMER00_IRQn
#define SCHED_TIMER1_IRQ    TIMER01_IRQn
#endif /* CONFIG_ARCH_CHIP_BEST1600 */

#else /* CONFIG_USE_SLOW_TIMER */

#ifdef CHIP_A7_DSP
static struct DUAL_TIMER_T * const  dual_timer = (struct DUAL_TIMER_T *)TIMER1_BASE;
#define SCHED_TIMER0_IRQ    DSP_TIMER10_IRQn
#define SCHED_TIMER1_IRQ    DSP_TIMER11_IRQn
#else /* !CHIP_A7_DSP */
#ifdef CHIP_SUBSYS_SENS
static struct DUAL_TIMER_T * const  dual_timer = (struct DUAL_TIMER_T *)TIMER1_BASE;
#define SCHED_TIMER0_IRQ    TIMER10_IRQn
#define SCHED_TIMER1_IRQ    TIMER11_IRQn
#else /* !CHIP_SUBSYS_SENS */
static struct DUAL_TIMER_T * const  dual_timer = (struct DUAL_TIMER_T *)TIMER1_BASE;
#define SCHED_TIMER0_IRQ    TIMER20_IRQn
#define SCHED_TIMER1_IRQ    TIMER21_IRQn
#endif /* CHIP_SUBSYS_SENS */
#endif /* CHIP_A7_DSP */

#endif /* CONFIG_USE_SLOW_TIMER */

#if defined(CHIP_A7_DSP) || defined(CHIP_SUBSYS_SENS) || defined(CONFIG_USE_SLOW_TIMER) || defined(CONFIG_GEN_CMCP_BIN)
#define hal_user_timer_clock_enable()
#else
static void hal_user_timer_clock_enable()
{
    if (hal_cmu_clock_get_status(HAL_CMU_MOD_O_TIMER2) == HAL_CMU_CLK_DISABLED) {
        hal_cmu_clock_enable(HAL_CMU_MOD_O_TIMER2);
        hal_cmu_clock_enable(HAL_CMU_MOD_P_TIMER2);
        hal_cmu_reset_clear(HAL_CMU_MOD_O_TIMER2);
        hal_cmu_reset_clear(HAL_CMU_MOD_P_TIMER2);
    }
}
#endif

typedef  struct {
    struct DUAL_TIMER_T * stimer;
    void (*irq_handler[TIMER_CHANNELS])(uint32_t elapsed);
    int irqn;
    int oneshot;  //one shot timer channel
    int freerun;  //free run timer channel
    uint32_t start_time;
}sched_timer_t;


static sched_timer_t   sched_timer;
void hal_sched_timer_stop(int tch);
void hal_sched_timer_reload(int tch, uint32_t load);

int hal_sched_timer_alloc_timer()
{
    int tch = -1;
    sched_timer.stimer = dual_timer;
    sched_timer.irqn = SCHED_TIMER1_IRQ;

#if !defined(SCHED_TIMER1_SUB_ID)
    tch = 1;
#else
    tch = SCHED_TIMER1_SUB_ID;
#endif

#if !defined(CONFIG_ARCH_CHIP_BESHIFI4) && (defined(CONFIG_GEN_DSP_BIN) || defined(CONFIG_BES_GEN_HIFI_BIN))
    sched_timer.irqn = SCHED_TIMER0_IRQ;
    tch = 0;
#endif

    tmrinfo("%s %d tch:%d\n",__func__, __LINE__ ,tch);
    return tch;
}


__STATIC_FORCEINLINE uint32_t timer_get_value(int tch, uint32_t delta)
{
    struct TIMER_T *timer = &sched_timer.stimer->timer[tch];
#ifdef CLOCK_SYNC_WORKAROUND
    uint32_t lock;
    uint32_t v1, v2;

    lock = spin_lock_irqsave();
    do {
        v1 = timer->Value;
        v2 = timer->Value;
    } while ((v1 < v2) || (v1 > v2 + delta));
    spin_unlock_irqrestore(lock);

    return v2;
#else
    return timer->Value;
#endif
}

__STATIC_FORCEINLINE void hal_sched_timer_clear_irq(int tch)
{
    struct TIMER_T *timer = &sched_timer.stimer->timer[tch];
#ifdef CLOCK_SYNC_WORKAROUND
    do {
        timer->IntClr = 1;
    } while (timer->RIS & TIMER_RIS_RIS);
#else
    timer->IntClr = 1;
#endif
}

__STATIC_FORCEINLINE void hal_sched_timer_set_load(int tch , uint32_t load, uint32_t delta)
{
    struct TIMER_T *timer = &sched_timer.stimer->timer[tch];
   // tmrwarn("%s %d cval:%x nload:%d tch:%d",__func__, __LINE__,timer->Value, load ,tch);

#ifdef CLOCK_SYNC_WORKAROUND
    uint32_t lock;
    uint32_t val;

    lock = spin_lock_irqsave();
    do {
        timer->Load = load;
        val = timer->Value;
    } while ((load < val) || (load > val + delta));
    spin_unlock_irqrestore(lock);
#else
    timer->Load = load;
#endif
}


void  hal_sched_timer_open(int tch)
{
    struct TIMER_T *timer = &sched_timer.stimer->timer[tch];
    timer->Control |= TIMER_CTRL_EN | TIMER_CTRL_PRESCALE_DIV_1 | TIMER_CTRL_SIZE_32_BIT;
}

uint32_t  hal_sched_timer_get_value(int tch)
{
    return -timer_get_value(tch, SLOW_TIMER_VAL_DELTA);
}

uint32_t  hal_sched_timer_get_load(int tch)
{
    struct TIMER_T *timer = &sched_timer.stimer->timer[tch];
    return timer->Load;
}

uint32_t hal_sched_timer_get_max(int tch)
{
    return 0xFFFFFFFF;
}

static uint32_t hal_sched_timer_get_elapsed_time(int tch)
{
    return hal_sched_timer_get_value(tch) - sched_timer.start_time;
}

__STATIC_FORCEINLINE void clear_timer_irq(int tch)
{
    struct TIMER_T *timer = &sched_timer.stimer->timer[tch];
    timer->IntClr = 1;
}

void wakeup_irq_handler(void)
{
    sched_timer.irq_handler[sched_timer.oneshot](0);
}

static void hal_sched_oneshot_irq_handler(void)
{
    uint32_t lk = int_lock();
    uint32_t elapsed;
    if (sched_timer.stimer->timer[sched_timer.oneshot].MIS !=0)
    {
        hal_sched_timer_stop(sched_timer.oneshot);
        if (sched_timer.irq_handler[sched_timer.oneshot]) {
            elapsed = hal_sched_timer_get_elapsed_time(sched_timer.oneshot);
            tmrinfo("%s %d count:%ld\n",__func__, __LINE__,sched_timer.stimer->timer[sched_timer.oneshot].Value );

            sched_timer.irq_handler[sched_timer.oneshot](elapsed);
        }
    }
    else
    {
        tmrerr("Wrong irq!! RIS=%ld,MIS=%ld\n",sched_timer.stimer->timer[sched_timer.oneshot].RIS,sched_timer.stimer->timer[sched_timer.oneshot].MIS);
    }
    int_unlock(lk);
}

extern uint32_t hal_cmu_get_crystal_freq(void);
void hal_sched_timer_setup(int tch, enum BES_TIMER_TYPE_T type, BES_TIMER_IRQ_HANDLER handler)
{
    uint32_t lk = int_lock();
    struct TIMER_T *timer = &sched_timer.stimer->timer[tch];
    uint32_t mode = TIMER_CTRL_ONESHOT;
    tmrwarn("%s %d  tch:%d type:%d, timer:%p, irqn:%d, crystal_freq:%d\n", __func__, __LINE__, tch, type, timer, sched_timer.irqn,hal_cmu_get_crystal_freq());

    timer->Load = 0xffffffff;
    hal_user_timer_clock_enable();
    if (type == BES_TIMER_TYPE_ONESHOT) {
        mode = TIMER_CTRL_ONESHOT;
        sched_timer.oneshot = tch;
    } else if (type == BES_TIMER_TYPE_FREERUNNING) {
        ASSERT(0,"Dont use freerun irq handler\n");
    }
    sched_timer.irq_handler[tch] = handler;
    clear_timer_irq(tch);
#ifdef ELAPSED_TIMER_ENABLED
    sched_timer.stimer->elapsed_timer[tch].ElapsedCtrl = TIMER_ELAPSED_CTRL_CLR;
#endif

    if (handler) {
        NVIC_SetVector( sched_timer.irqn, (uint32_t)hal_sched_oneshot_irq_handler);
        NVIC_SetPriority(sched_timer.irqn, IRQ_PRIORITY_NORMAL);
        NVIC_ClearPendingIRQ(sched_timer.irqn);
        NVIC_EnableIRQ(sched_timer.irqn);
        tmrinfo("%s %d\n",__func__, __LINE__);
    }

    timer->Control = mode |
                                   (handler ? TIMER_CTRL_INTEN : 0) |
                                   TIMER_CTRL_PRESCALE_DIV_1 |
                                   TIMER_CTRL_SIZE_32_BIT;
    int_unlock(lk);
}

static void bes_timer_continue(int tch)
{
#ifndef CHIP_A7_DSP
    extern void hal_wakeup_timer_stop(void);
    hal_wakeup_timer_stop();
#endif
#ifdef ELAPSED_TIMER_ENABLED
    sched_timer.stimer->elapsed_timer[tch].ElapsedCtrl = TIMER_ELAPSED_CTRL_EN | TIMER_ELAPSED_CTRL_CLR;
#endif
    do {
        sched_timer.stimer->timer[tch].Control |= TIMER_CTRL_EN;
    } while ((sched_timer.stimer->timer[tch].Control & TIMER_CTRL_EN) != TIMER_CTRL_EN);
}

static int bes_timer_is_enabled(int tch)
{
    struct TIMER_T *timer = &sched_timer.stimer->timer[tch];
    return !!(timer->Control & TIMER_CTRL_EN);
}

void hal_sched_timer_start(int tch, uint32_t load)
{
    uint32_t lk = int_lock();
    tmrinfo("%s %d tch:%d irqn:%d load %ld\n",__func__, __LINE__, tch,sched_timer.irqn, load );
    //tmrwarn("%s count:%d", __func__,sched_timer.stimer->timer[tch].Value );
    hal_sched_timer_stop(tch);
    sched_timer.start_time = hal_sched_freerun_timer_get();
    hal_sched_timer_reload(tch, load);
    bes_timer_continue(tch);

    tmrinfo("%s count:%ld\n", __func__,sched_timer.stimer->timer[tch].Value );
    int_unlock(lk);
   // tmrinfo("%s %d tch:%d irqn:%d crv:%x",__func__, __LINE__, tch,sched_timer.irqn[tch], sched_timer.stimer->timer[tch].Control );
}

void hal_sched_timer_stop(int tch)
{
    uint32_t lk = int_lock();
    struct TIMER_T *timer = &sched_timer.stimer->timer[tch];
    timer->Control &= ~TIMER_CTRL_EN;
#ifdef ELAPSED_TIMER_ENABLED
    sched_timer.stimer->elapsed_timer[tch].ElapsedCtrl = TIMER_ELAPSED_CTRL_CLR;
#endif
    clear_timer_irq(tch);
    NVIC_ClearPendingIRQ( sched_timer.irqn);
    int_unlock(lk);
}

void hal_sched_timer_reload(int tch, uint32_t load)
{
    if (load > BES_TIMER_LOAD_DELTA) {
        load -= BES_TIMER_LOAD_DELTA;
    } else {
        load = 1;
    }
    hal_sched_timer_set_load(tch, load, SLOW_TIMER_VAL_DELTA);
}

uint32_t bes_timer_get_overrun_time(int tch)
{
 #ifdef ELAPSED_TIMER_ENABLED
    uint32_t extra;
    struct ELAPSED_TIMER_T * elapsed_timer;
    elapsed_timer = &sched_timer.stimer->elapsed_timer[0];

    if (elapsed_timer->ElapsedCtrl & TIMER_ELAPSED_CTRL_EN) {
        extra = elapsed_timer->ElapsedVal;
    } else {
        extra = 0;
    }
    return extra;
#else
    return 0;
#endif
}

uint32_t hal_sched_timer_sleep(void)
{
    uint32_t ret = 0;
    uint32_t lk = int_lock();
    if (bes_timer_is_enabled(sched_timer.oneshot)) {
        ret = timer_get_value(sched_timer.oneshot, SLOW_TIMER_VAL_DELTA);
        if (ret > FAST_TIMER_VAL_DELTA)
            hal_sched_timer_stop(sched_timer.oneshot);
        else
            ret = 0;
        //hal_uart_printf("%d,hal_sched_timer_sleep ret:%d",get_cpu_id(),ret);
        //if (ret == 0 && get_cpu_id() == 0)
        //    hal_uart_printf("RIS:%d,pending irq:0x%x",sched_timer.stimer->timer[sched_timer.oneshot].RIS,NVIC_GetPendingIRQ(sched_timer.irqn));
    }
    int_unlock(lk);
    return ret;
}

uint32_t hal_sched_timer_wakeup(uint32_t tick)
{
    uint32_t lk = int_lock();
    hal_sched_timer_reload(sched_timer.oneshot, tick);
    //hal_uart_printf("%d,hal_sched_timer_wakeup tick:%d",get_cpu_id(),tick);
    bes_timer_continue(sched_timer.oneshot);
    int_unlock(lk);
    return 0;
}

bool hal_sched_timer_is_sleeped(void)
{
    return !bes_timer_is_enabled(sched_timer.oneshot);
}
#endif
