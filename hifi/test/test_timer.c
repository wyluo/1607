/*
 * test_timer.c
 *
 *  Created on: 2021��4��7��
 *      Author: DELL
 */
#include <stdio.h>
#include "test.h"
#include "hal_timer.h"
#define IGNORE_HAL_TIMER_RAW_API_CHECK
#include "hal_timer_raw.h"
#include "hal_timer_fast_irq.h"
#include "hal_timer_user_irq.h"
#include "hal_trace.h"

#define PERIODIC_TEST_CNT                   (0x3)
#define TIMER_TEST_END                      (0xf)

//aco timer
void test_aco_timer(void)
{
    int i;
    uint32_t ticks;

    TRACE(0, "test_aco_timer(loop=10,interval=100ms)");
    for(i = 0; i < 10; i++)
    {
        ticks = hal_aco_timer_get();
        TRACE(0, "[%d]aco_time(%u,aco=%ums,sys=%ums)", i, ticks, TICKS_TO_MS(ticks), get_dsp_timer_ms());
        test_delay(100);
    }
}

/*    hw timer test    */
uint32_t periodic_cnt_stimer  = PERIODIC_TEST_CNT;
uint32_t periodic_cnt_ftimer1 = PERIODIC_TEST_CNT;
uint32_t periodic_cnt_ftimer2 = PERIODIC_TEST_CNT;

static void hw_slow_timer_periodic_test_handler(void)
{
    TRACE(0, "[%s] tick:%d dsp_internal_time:%dms periodic_cnt:%d", __func__, hal_timer_get_raw_value(), get_dsp_timer_ms(), periodic_cnt_stimer);
    periodic_cnt_stimer--;
}

static void hw_slow_timer_oneshot_test_handler(void)
{
    TRACE(0, "[%s] tick:%d dsp_internal_time:%dms", __func__, hal_timer_get_raw_value(), get_dsp_timer_ms());
}

static void hw_fast_timer1_periodic_test_handler(void)
{
    TRACE(0, "[%s] tick:%d dsp_internal_time:%dms periodic_cnt:%d", __func__, hal_fast_timer_get_raw_value(), get_dsp_timer_ms(), periodic_cnt_ftimer1);
    periodic_cnt_ftimer1--;
}

static void hw_fast_timer1_oneshot_test_handler(void)
{
    TRACE(0, "[%s] tick:%d dsp_internal_time:%dms", __func__, hal_fast_timer_get_raw_value(), get_dsp_timer_ms());
}

static void hw_fast_timer2_periodic_test_handler(void)
{
    TRACE(0, "[%s] tick:%d dsp_internal_time:%dms periodic_cnt:%d", __func__, hal_user_timer_get_raw_value(), get_dsp_timer_ms(), periodic_cnt_ftimer2);
    periodic_cnt_ftimer2--;
}

static void hw_fast_timer2_oneshot_test_handler(void)
{
    TRACE(0, "[%s] tick:%d dsp_internal_time:%dms", __func__, hal_user_timer_get_raw_value(), get_dsp_timer_ms());
}

void hw_slow_timer_periodic_test(void)
{
    int interval = 5000;

    TRACE(0, "[%s](interval=%dms MS_TO_TICKS:%d)\n", __func__, interval, MS_TO_TICKS(interval));
    hal_timer_setup(HAL_TIMER_TYPE_PERIODIC, (HAL_TIMER_IRQ_HANDLER_T)hw_slow_timer_periodic_test_handler);
    hal_timer_start(MS_TO_TICKS(interval));
}

void hw_slow_timer_oneshot_test(void)
{
    int interval = 5000;

    TRACE(0, "[%s](interval=%dms MS_TO_TICKS:%d)\n", __func__, interval, MS_TO_TICKS(interval));
    hal_timer_setup(HAL_TIMER_TYPE_ONESHOT, (HAL_TIMER_IRQ_HANDLER_T)hw_slow_timer_oneshot_test_handler);
    hal_timer_start(MS_TO_TICKS(interval));
}

void hw_fast_timer1_periodic_test(void)
{
    int interval = 1000000;

    TRACE(0, "[%s](interval=%dms MS_TO_FAST_TICKS:%d)\n", __func__, interval, US_TO_FAST_TICKS(interval));
    hal_fast_timer_setup(HAL_TIMER_TYPE_PERIODIC, (HAL_TIMER_IRQ_HANDLER_T)hw_fast_timer1_periodic_test_handler);
    hal_fast_timer_start(US_TO_FAST_TICKS(interval));
}

void hw_fast_timer1_oneshot_test(void)
{
    int interval = 5000;

    TRACE(0, "[%s](interval=%dms MS_TO_FAST_TICKS:%d)\n", __func__, interval, MS_TO_FAST_TICKS(interval));
    hal_fast_timer_setup(HAL_TIMER_TYPE_ONESHOT, (HAL_TIMER_IRQ_HANDLER_T)hw_fast_timer1_oneshot_test_handler);
    hal_fast_timer_start(MS_TO_FAST_TICKS(interval));
}

void hw_fast_timer2_periodic_test(void)
{
    int interval = 5000;

    TRACE(0, "[%s](interval=%dms MS_TO_FAST_TICKS:%d)\n", __func__, interval, MS_TO_FAST_TICKS(interval));
    hal_user_timer_setup(HAL_TIMER_TYPE_PERIODIC, (HAL_TIMER_IRQ_HANDLER_T)hw_fast_timer2_periodic_test_handler);
    hal_user_timer_start(MS_TO_FAST_TICKS(interval));
}

void hw_fast_timer2_oneshot_test(void)
{
    int interval = 5000;

    TRACE(0, "[%s](interval=%dms MS_TO_FAST_TICKS:%d)\n", __func__, interval, MS_TO_FAST_TICKS(interval));
    hal_user_timer_setup(HAL_TIMER_TYPE_ONESHOT, (HAL_TIMER_IRQ_HANDLER_T)hw_fast_timer2_oneshot_test_handler);
    hal_user_timer_start(MS_TO_FAST_TICKS(interval));
}

void hw_timer_test(void)
{
    hw_slow_timer_periodic_test();
    // fpga can not change dsp_timer2 frequency
    //hw_fast_timer1_test();
    hw_fast_timer2_periodic_test();
    while(1)
    {
        if (periodic_cnt_stimer == 0)
        {
            periodic_cnt_stimer = TIMER_TEST_END;
            hal_timer_stop();
            TRACE(0, "[%s] slow timer periodic test end !!!", __func__);
            hw_slow_timer_oneshot_test();
        }
        if (periodic_cnt_ftimer2 == 0)
        {
            periodic_cnt_ftimer2 = TIMER_TEST_END;
            hal_user_timer_stop();
            TRACE(0, "[%s] fast timer2 periodic test end !!!", __func__);
            hw_fast_timer2_oneshot_test();
        }

        hal_sys_timer_delay(MS_TO_TICKS(3000));
        TRACE(0, "while in [%s]", __func__);
    }
}

