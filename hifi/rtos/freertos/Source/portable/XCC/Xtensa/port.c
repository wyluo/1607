
/*
 * FreeRTOS Kernel V10.0.0
 * Copyright (C) 2017 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of
 * this software and associated documentation files (the "Software"), to deal in
 * the Software without restriction, including without limitation the rights to
 * use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of
 * the Software, and to permit persons to whom the Software is furnished to do so,
 * subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software. If you wish to use our Amazon
 * FreeRTOS name, please do so in a fair use way that does not cause confusion.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS
 * FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR
 * COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER
 * IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * http://www.FreeRTOS.org
 * http://aws.amazon.com/freertos
 *
 * 1 tab == 4 spaces!
 */

/*
 * Copyright (c) 2015-2019 Cadence Design Systems, Inc.
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * "Software"), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be included
 * in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 */

#include <stdlib.h>

#include <xtensa/hal.h>
#include <xtensa/config/core.h>
#if XCHAL_HAVE_INTERRUPTS
#include <xtensa/tie/xt_interrupt.h>
#endif

#include "FreeRTOS.h"

#include "xtensa_api.h"
#include "xtensa_rtos.h"
#include "hwtimer_list.h"
#include "hal_timer_fast_irq.h"
#include "hal_trace.h"
#include "hal_location.h"

#include "task.h"
#include "string.h"
#include "os_tick.h"
#include "RTX_CM_lib.h"

#ifdef CPU_SYSTICK_CLOCK
#define configSYSTICK_CLOCK_HZ          CPU_SYSTICK_CLOCK
#elif defined(OSTICK_USE_FAST_TIMER)
#define configSYSTICK_CLOCK_HZ          CONFIG_FAST_SYSTICK_HZ
#else
#define configSYSTICK_CLOCK_HZ          CONFIG_SYSTICK_HZ
#endif

#ifndef TRACE_BACKTRACE_NUM
#define TRACE_BACKTRACE_NUM             20
#endif
#ifndef TRACE_BACKTRACE_SEARCH_WORD
#define TRACE_BACKTRACE_SEARCH_WORD     1024
#endif

#define tskSTACK_FILL_BYTE	( 0xa5U )

#define TRACE_CRASH_TEXT_LOC            PSRAM_TEXT_LOC

static void TRACE_CRASH_TEXT_LOC freertos_show_all_threads(void);

// Defined in xtensa_context.S.
extern void _xt_coproc_init( void );

// Defined in xtensa_vectors.S.
extern void _xt_task_start( void );

// interrupt stack
extern uint32_t port_IntStack[];

// Timer tick interval in cycles.
static uint32_t xt_tick_cycles;
TickType_t xMaxSuppressedTicks;

static uint32_t xt_tick_count;

#if ( configUSE_TICKLESS_IDLE != 0 )
// Flag to indicate tick handling should be skipped.
static volatile uint32_t xt_skip_tick;
#endif

// Duplicate of inaccessible xSchedulerRunning.
uint32_t port_xSchedulerRunning = 0U;

// Interrupt nesting level.
uint32_t port_interruptNesting  = 0U;

//-----------------------------------------------------------------------------
// Tick timer interrupt handler.
//-----------------------------------------------------------------------------
static void xt_tick_handler( void )
{
    uint32_t diff;

#if ( configUSE_TICKLESS_IDLE != 0 )
    if ( xt_skip_tick )
    {
        vTaskStepTick( xt_skip_tick );
        xt_tick_count += xt_skip_tick;
        xt_skip_tick = 0;
    }
#endif

#ifdef OSTICK_USE_FAST_TIMER
    BaseType_t ret;
    uint32_t   interruptMask;
    (void) diff;
    portbenchmarkIntLatency();
    // Interrupts upto configMAX_SYSCALL_INTERRUPT_PRIORITY must be
    // disabled before calling xTaskIncrementTick as it accesses the
    // kernel lists.
    interruptMask = portSET_INTERRUPT_MASK_FROM_ISR();
    {
        ret = xTaskIncrementTick();
        ++xt_tick_count;
    }
    portCLEAR_INTERRUPT_MASK_FROM_ISR( interruptMask );

    portYIELD_FROM_ISR( ret );
#else
    do
    {
        BaseType_t ret;
        uint32_t   interruptMask;
        uint32_t   ulOldCCompare = xt_get_ccompare( XT_TIMER_INDEX );

        // Set CCOMPARE for next tick.
        xt_set_ccompare( XT_TIMER_INDEX, ulOldCCompare + xt_tick_cycles );

        portbenchmarkIntLatency();

        // Interrupts upto configMAX_SYSCALL_INTERRUPT_PRIORITY must be
        // disabled before calling xTaskIncrementTick as it accesses the
        // kernel lists.
        interruptMask = portSET_INTERRUPT_MASK_FROM_ISR();
        {
            ret = xTaskIncrementTick();
            ++xt_tick_count;
        }
        portCLEAR_INTERRUPT_MASK_FROM_ISR( interruptMask );

        portYIELD_FROM_ISR( ret );

        diff = xt_get_ccount() - ulOldCCompare;
    }
    while ( diff > xt_tick_cycles );
#endif
}

//-----------------------------------------------------------------------------
// Tick timer init. Install interrupt handler, set up first tick, and
// enable timer interrupt.
//-----------------------------------------------------------------------------
static void xt_tick_timer_init( void )
{
#ifdef OSTICK_USE_FAST_TIMER
    xt_tick_cycles = US_TO_FAST_TICKS(1000000 / configTICK_RATE_HZ);
    xMaxSuppressedTicks = 0xFFFFFFFFU / xt_tick_cycles;
    hal_fast_timer_setup(HAL_TIMER_TYPE_PERIODIC, (HAL_TIMER_IRQ_HANDLER_T)xt_tick_handler);
    xt_tick_count = xTaskGetTickCount();
    hal_fast_timer_start(xt_tick_cycles);
#else /*OSTICK_USE_FAST_TIMER*/
    // Compute the number of cycles per tick.
    #ifdef XT_CLOCK_FREQ
    xt_tick_cycles = ( XT_CLOCK_FREQ / XT_TICK_PER_SEC );
    #else
    #error "No way to obtain processor clock frequency"
    #endif

    xMaxSuppressedTicks = 0xFFFFFFFFU / xt_tick_cycles;
    xt_set_interrupt_handler( XT_TIMER_INTNUM, (xt_handler) xt_tick_handler, 0 );
    xt_set_ccompare( XT_TIMER_INDEX, xthal_get_ccount() + xt_tick_cycles );
    xt_tick_count = xTaskGetTickCount();
    xt_interrupt_enable( XT_TIMER_INTNUM );
#endif
}

//-----------------------------------------------------------------------------
// Tick timer stop. Disable timer interrupt and clear ccompare register.
//-----------------------------------------------------------------------------
POSSIBLY_UNUSED
static void xt_tick_timer_stop( void )
{
#ifdef OSTICK_USE_FAST_TIMER
    hal_fast_timer_stop();
    hal_fast_timer_reload(0);
#else
    xt_interrupt_disable( XT_TIMER_INTNUM );
    xt_set_ccompare( XT_TIMER_INDEX, 0 );
#endif
}

//-----------------------------------------------------------------------------
// Get the task info.
//-----------------------------------------------------------------------------
#if 0
void freertos_show_all_threads(void)
{

    static char task_memory[1024];
    int i, len;
    char buf[49];

    memset(task_memory, 0, sizeof(task_memory));
    vTaskList(task_memory);
    len = strlen(task_memory);

    hal_trace_flush_buffer();
    TRACE(1,"\r\ntotal active task %u\r\n", (unsigned int)uxTaskGetNumberOfTasks());
    TRACE(1,"\r\nlist all task info: len %d\r\n", len);
    for (i = 0; i < len; i += 48) {
        memset(buf, 0, 49);
        memcpy(buf, &task_memory[i], 48);
        REL_TRACE_NOCRLF(1,"%s", buf);
    }
    hal_trace_flush_buffer();
    TRACE(0,"dump task ok");
}
#endif
//-----------------------------------------------------------------------------
// Start the scheduler.
//-----------------------------------------------------------------------------
BaseType_t xPortStartScheduler( void )
{
    // Interrupts are disabled at this point and stack contains PS with
    // enabled interrupts when task context is restored.

    #if XCHAL_CP_NUM > 0
    // Initialize co-processor management for tasks. Leave CPENABLE alone.
    _xt_coproc_init();
    #endif

    // Set up and enable timer tick.
    xt_tick_timer_init();

    #if XT_USE_THREAD_SAFE_CLIB
    // Init C library
    vPortClibInit();
    #endif

#if !(defined(ROM_BUILD) || defined(PROGRAMMER))
    hal_trace_crash_dump_register(HAL_TRACE_CRASH_DUMP_MODULE_SYS, freertos_show_all_threads);
#endif

    memset(port_IntStack, tskSTACK_FILL_BYTE, configISR_STACK_SIZE);

    port_xSchedulerRunning = 1U;

    // Cannot be directly called from C; never returns
    __asm__ volatile ("call0    _frxt_dispatch\n");

    // Should never get here.
    return pdFALSE;
}

//-----------------------------------------------------------------------------
// Stop the scheduler.
//-----------------------------------------------------------------------------
void vPortEndScheduler( void )
{
#ifdef OSTICK_USE_FAST_TIMER
    hal_fast_timer_stop();
#else
    xt_tick_timer_stop();
#endif
    port_xSchedulerRunning = 0U;
}

//-----------------------------------------------------------------------------
// Stack initialization.
// Reserve coprocessor save area if needed, construct a dummy stack frame and
// populate it for task startup. Return adjusted top-of-stack pointer, which
// is also the pointer to the dummy stack frame.
// (NOTE: the value returned from this function is expected to be stored in
// pxTCB->pxTopOfStack. In the task wrapper code, we will copy this value into
// pxTCB->pxEndOfStack, which will then be treated as the coprocessor state
// area pointer.
//-----------------------------------------------------------------------------
StackType_t *pxPortInitialiseStack( StackType_t * pxTopOfStack,
                                    TaskFunction_t pxCode,
                                    void * pvParameters )
{
    StackType_t *sp, *tp;
    XtExcFrame  *frame;
    #if XCHAL_CP_NUM > 0
    uint32_t *p;
    #endif

    // Allocate enough space for coprocessor state, align base address. This is the
    // adjusted top-of-stack.
    sp = (StackType_t *) ((((uint32_t) pxTopOfStack) - (uint32_t) XT_CP_SIZE) & ~0xF);

    // Allocate interrupt stack frame. XT_STK_FRMSZ is always a multiple of 16 bytes
    // so 16-byte alignment is ensured.
    tp = sp - (XT_STK_FRMSZ/sizeof(StackType_t));
    frame = (XtExcFrame *) tp;

    // Clear the frame (do not use memset() because we don't depend on C library).
    for (; tp < sp; ++tp)
    {
        *tp = 0;
    }

    // Explicitly initialize certain saved registers.
    frame->pc   = (UBaseType_t) pxCode;             // task entrypoint
    frame->a0   = 0;                                // to terminate GDB backtrace
    frame->a1   = (UBaseType_t) sp;                 // physical top of stack frame
    frame->exit = (UBaseType_t) _xt_task_start;     // task start wrapper

    // Set initial PS to int level 0, EXCM disabled ('rfe' will enable), user mode.
    // Also set entry point argument parameter.
    #ifdef __XTENSA_CALL0_ABI__
    frame->a2 = (UBaseType_t) pvParameters;
    frame->ps = PS_UM | PS_EXCM;
    #else
    // + for windowed ABI also set WOE and CALLINC (pretend task was 'call4'd).
    frame->a6 = (UBaseType_t) pvParameters;
    frame->ps = PS_UM | PS_EXCM | PS_WOE | PS_CALLINC(1);
    #endif

    #ifdef XT_USE_SWPRI
    // Set the initial virtual priority mask value to all 1's.
    frame->vpri = 0xFFFFFFFF;
    #endif

    #if XCHAL_CP_NUM > 0
    // Init the coprocessor save area (see xtensa_context.h).
    p = (uint32_t *) sp;
    p[0] = 0;
    p[1] = 0;
    p[2] = (((uint32_t) p) + 12 + XCHAL_TOTAL_SA_ALIGN - 1) & -XCHAL_TOTAL_SA_ALIGN;
    #endif

    return (StackType_t *) frame;
}

//-----------------------------------------------------------------------------
// Tickless idle support. Suppress N ticks and sleep when directed by kernel.
//-----------------------------------------------------------------------------
#if ( configUSE_TICKLESS_IDLE != 0 )
#ifdef OSTICK_USE_FAST_TIMER
#include "hal_sleep.h"
static HWTIMER_ID wakeup_timer;

static void hwtimer_wakeup_handler(void *param)
{
    /*
    * This is just a wakeup source, do nothing
    */
   (void)param;
}

void vPortTaskIdleInit(void)
{
    wakeup_timer = hwtimer_alloc(hwtimer_wakeup_handler, NULL);
    configASSERT(wakeup_timer);
}

void __attribute__((weak)) sleep(void)
{
    hal_sleep_enter_sleep();
}

void vPortLightSleep( TickType_t ulExpectedIdleTime )
{
    hal_sleep_light_sleep();
}
__attribute__((weak)) void vPortSuppressTicksAndSleep( TickType_t target, TickType_t xExpectedIdleTime )
{
    static uint32_t ps;
    static uint32_t xHwRestoreTime = 0;

    POSSIBLY_UNUSED uint32_t skip_tick = 0;
    POSSIBLY_UNUSED uint32_t sleep_ticks = 0;
    POSSIBLY_UNUSED uint32_t systick_lock_val = 0;
    POSSIBLY_UNUSED uint32_t systick_lock_ts = 0;
    POSSIBLY_UNUSED uint32_t resume_ts = 0;
    POSSIBLY_UNUSED uint32_t tick_interval = 0;
    POSSIBLY_UNUSED uint32_t sysclk_remain = 0;
    POSSIBLY_UNUSED uint32_t delta_clk = 0;
    POSSIBLY_UNUSED uint32_t sleep_clk = 0;
    POSSIBLY_UNUSED uint32_t expectedIdleTime = 0;

    if (hal_sleep_light_sleep() != HAL_SLEEP_STATUS_DEEP) {
        return;
    }

    OS_Tick_Disable();

    /* Enter a critical section but don't use the taskENTER_CRITICAL()
        method as that will mask interrupts that should exit sleep mode. */
    __asm volatile( "rsil %0, %1" : "=r" (ps) : "i" (XT_IRQ_LOCK_LEVEL) );
    __asm volatile( "isync" );

    expectedIdleTime = target - xt_tick_count;

    if ( expectedIdleTime > xMaxSuppressedTicks )
    {
        skip_tick = xMaxSuppressedTicks - 1U;
    }
    else
    {
        skip_tick = expectedIdleTime - 1U;
    }

    /* If a context switch is pending or a task is waiting for the scheduler
        to be unsuspended then abandon the low power entry. */
    if( eTaskConfirmSleepModeStatus() == eAbortSleep )
    {
        /* Re-enable interrupts - see comments above the cpsid instruction()
            above. */
        __asm volatile( "wsr.ps %0" :: "a" (ps): "memory" );
    }
    else if (MS_TO_HWTICKS(skip_tick) > xHwRestoreTime)
    {
        int ret;
#ifdef OSTICK_USE_FAST_TIMER
        hal_fast_timer_pause();
        systick_lock_val = hal_fast_timer_get_raw_value();//hal_fast_timer_get_load() - 1 - OS_Tick_GetCount();
#else
        if( ( *( portNVIC_SYSTICK_CTRL ) & portNVIC_SYSTICK_COUNT_FLAG ) != 0 ) {
            __asm volatile( "wsr.ps %0" :: "a" (ps): "memory" );
            return;
        }
#endif
        systick_lock_ts = hal_sys_timer_get();
        ret = hwtimer_start(wakeup_timer, MS_TO_HWTICKS(skip_tick) - xHwRestoreTime);
        if (ret == 0) {
            sleep();
            ret = hwtimer_stop(wakeup_timer);
        }
        resume_ts = hal_sys_timer_get();
        if ((resume_ts - systick_lock_ts > MS_TO_HWTICKS(skip_tick)) &&
                (resume_ts - systick_lock_ts < MS_TO_HWTICKS(skip_tick + portMAX_RESTORE_TIME))) {
            xHwRestoreTime += (int64_t)(resume_ts - systick_lock_ts - MS_TO_HWTICKS(skip_tick));
            if (xHwRestoreTime > MS_TO_HWTICKS(portMAX_RESTORE_TIME))
                xHwRestoreTime = MS_TO_HWTICKS(portMAX_RESTORE_TIME);
        }
        // TRACE(3,"expect %d, sleep ticks:%d, xHwRestoreTime:%u",
        //    MS_TO_HWTICKS(skip_tick), resume_ts - systick_lock_ts, xHwRestoreTime);
#ifdef OSTICK_USE_FAST_TIMER
        tick_interval = hal_fast_timer_get_load();
#ifdef CALIB_SLOW_TIMER
        sleep_clk = (uint64_t)((float)(resume_ts - systick_lock_ts) * configSYSTICK_CLOCK_HZ / hal_sys_timer_systick_hz_float() + 0.5);
#else
        sleep_clk = (uint64_t)(resume_ts - systick_lock_ts) * configSYSTICK_CLOCK_HZ / CONFIG_SYSTICK_HZ;
#endif

        if (systick_lock_val == 0) {
            sleep_ticks = sleep_clk / tick_interval;
            sysclk_remain = sleep_clk % tick_interval;
        } else if (sleep_clk >= systick_lock_val) {
            delta_clk = sleep_clk - systick_lock_val;
            sleep_ticks = delta_clk / tick_interval + 1;
            sysclk_remain = tick_interval - delta_clk % tick_interval;
        } else {
            sleep_ticks = 0;
            sysclk_remain = systick_lock_val - sleep_clk;
        }
        if (sysclk_remain == tick_interval) {
            sysclk_remain = 0;
        }
        if (sysclk_remain) {
            hal_fast_timer_reload(sysclk_remain);
            __asm volatile( "isync" );
            hal_fast_timer_bgload(tick_interval);//don't need sub 1
        } else {
            //Clear current val and this write wouldn't trigger exception
            hal_fast_timer_reload(tick_interval);//don't need sub 1
        }
        hal_fast_timer_continue();
#else
        sleep_ticks = TICKS_TO_MS(resume_ts - systick_lock_ts);
#endif
        if (sleep_ticks > skip_tick) {
            TRACE(0, "[WARN]target:%d expected:%d/%d sleep_ts:%dms", target, xExpectedIdleTime, expectedIdleTime, HWTICKS_TO_MS(resume_ts - systick_lock_ts));
            TRACE(0, "[WARN]sleep_ticks:%d > %d, hrt=%d", sleep_ticks, skip_tick, HWTICKS_TO_MS(xHwRestoreTime));
            sleep_ticks = skip_tick;
            if (sleep_ticks > xExpectedIdleTime){
                    TRACE(0, "[WARN]sleep_ticks > xExpectedIdleTime:%d>%d", sleep_ticks, xExpectedIdleTime);
                    sleep_ticks = xExpectedIdleTime;
            }
            /* This corner case is fixed in prvGetExpectedIdleTime() */
            //ulCompleteTickPeriods = xExpectedIdleTime;
        }
        vTaskStepTick( sleep_ticks );
        xt_tick_count += sleep_ticks;
        /* Exit with interrpts enabled. */
        __asm volatile( "wsr.ps %0" :: "a" (ps): "memory" );
    } else {
        hal_sys_timer_delay(MS_TO_HWTICKS(skip_tick));
        vTaskStepTick(skip_tick );
        xt_tick_count += skip_tick;
    }

    OS_Tick_Enable();
}

#else

void vPortTaskIdleInit(void)
{
    /*do nothing*/
}

void vPortLightSleep( TickType_t ulExpectedIdleTime )
{
    /*do nothing*/
}

void vPortSuppressTicksAndSleep( TickType_t target, TickType_t xExpectedIdleTime )
{
    eSleepModeStatus eSleepStatus;
    uint32_t ps;

    // Lock out all interrupts. Otherwise reading and using ccount can
    // get messy. Shouldn't be a problem here since we are about to go
    // to sleep, and the waiti will re-enable interrupts shortly.
    ps = XT_RSIL( XT_IRQ_LOCK_LEVEL );

    eSleepStatus = eTaskConfirmSleepModeStatus();
    if ( eSleepStatus == eAbortSleep )
    {
        // Abort, fall through.
    }
    else
    {
        uint32_t num_cycles;
        uint32_t first_blocked_tick;
        uint32_t ccompare;
        uint32_t skip_tick;
        uint32_t now;

        xExpectedIdleTime = target - xt_tick_count;
        // Compute number of cycles to sleep for, capped by max limit.
        // we use one less than the number of ticks because we are already
        // partway through the current tick. This is adjusted later below.
        if ( xExpectedIdleTime > xMaxSuppressedTicks )
        {
            skip_tick = xMaxSuppressedTicks - 1U;
        }
        else
        {
            skip_tick = xExpectedIdleTime - 1U;
        }

        num_cycles = xt_tick_cycles * skip_tick;
        first_blocked_tick = xt_get_ccompare( XT_TIMER_INDEX );
        xt_skip_tick = skip_tick;

        // Set up for timer interrupt and sleep.
        ccompare = first_blocked_tick + num_cycles;
        xt_set_ccompare( XT_TIMER_INDEX, ccompare );
        XT_WAITI( 0 );
        XT_RSIL( XT_IRQ_LOCK_LEVEL );

        skip_tick = xt_skip_tick;
        now = xt_get_ccount();

        // Awakened by non-timer interrupt, update tick counter here.

        if ( skip_tick )
        {
            // If there's more than a tick period from now to the timer
            // deadline try to move deadline to the next possible tick.
            // Otherwise update tick count for the passed ticks, but don't
            // change the deadline.

            if ( ccompare - now > xt_tick_cycles &&
                 ccompare - now <= INT32_MAX )
            {
                uint32_t prev_tick = first_blocked_tick - xt_tick_cycles;
                uint32_t actual_cycles = now - prev_tick;
                uint32_t ticks = actual_cycles / xt_tick_cycles;
                uint32_t diff;

                ccompare = first_blocked_tick + ticks * xt_tick_cycles;

                do
                {
                    vTaskStepTick( ticks );
                    xt_tick_count += ticks;
                    xt_set_ccompare( XT_TIMER_INDEX, ccompare );
                    diff = xt_get_ccount() - ccompare;
                    ccompare += xt_tick_cycles;
                    ticks = 1;

                } while ( diff <= INT32_MAX );
            }
            else
            {
                vTaskStepTick( skip_tick );
                xt_tick_count += skip_tick;
            }

            xt_skip_tick = 0;
        }
    }

    XT_WSR_PS( ps );
}
#endif /* !OSTICK_USE_FAST_TIMER */
#endif /* !configUSE_TICKLESS_IDLE */

//-----------------------------------------------------------------------------
// freertos port handler.
//-----------------------------------------------------------------------------

TRACE_CRASH_TEXT_LOC void vAssertCalled( unsigned long ulLine, const char * const pcFileName )
{
    ASSERT(0, "RTOS Assert %ld-%s", ulLine, pcFileName);
}

TRACE_CRASH_TEXT_LOC static void freertos_thread_show(TaskStatus_t * taskStatu)
{
    const char *thread_st_str;

    if (taskStatu) {
        switch (taskStatu->eCurrentState) {
            case eReady:
                thread_st_str = "READY";
                break;
            case eRunning:
                thread_st_str = "RUNNING";
                break;
            case eDeleted:
                thread_st_str = "TERMINAT";
                break;
            case eBlocked:
                thread_st_str = "WAIT_DLY";
                break;
            case eSuspended:
                thread_st_str = "SUSPENDED";
                break;
            default:
                thread_st_str = "BAD";
                break;
        }
    }
    StaticTask_t * xHandle = (StaticTask_t *)taskStatu->xHandle;

    // entry info dump
    REL_TRACE_NOCRLF_NOTS(0,"--- Thread  %d ", taskStatu->xTaskNumber);
    REL_TRACE_NOTS(1,"name=%s thread=%p", taskStatu->pcTaskName ? taskStatu->pcTaskName : "NULL", xHandle);
    REL_TRACE_NOTS(4,"    curr prio=%u base prio=%u state=%-9s ",
        taskStatu->uxCurrentPriority, taskStatu->uxBasePriority, thread_st_str);


    // thread dump
    REL_TRACE_NOTS(3,"    stack_mem=0x%08X stack_size=%u sp:0x%08x min_stack_free=%u",
                    (uint32_t)xHandle->pxDummy6, (uint8_t *)xHandle->pxDummy8 - (uint8_t *)xHandle->pxDummy6, // - (uint32_t) XT_CP_SIZE,
                    (uint32_t)xHandle->pxDummy1, taskStatu->usStackHighWaterMark * sizeof( StackType_t ));

    // CPU TIME STATISTICS
    REL_TRACE_NOTS(2,"    ulRunTimeCounter=%u", taskStatu->ulRunTimeCounter);


    // if crash happens in irq, dump running thread info
    if (taskStatu->eCurrentState != eRunning || port_interruptNesting > 0) {
        hal_trace_output_linefeed();

        uint32_t *frame = xHandle->pxDummy1;
        if (*frame == 0) {
            hal_trace_print_thread_sol_info_xt((XtSolFrame *)frame);
        } else {
            hal_trace_print_thread_exce_info_xt((XtExcFrame *)frame);
        }
        hal_trace_print_backtrace((uint32_t)xHandle->pxDummy1, TRACE_BACKTRACE_SEARCH_WORD, TRACE_BACKTRACE_NUM);
    }

}

void freertos_show_all_threads(void)
{
    REL_TRACE_NOTS(0, "OS Info");

    REL_TRACE_NOCRLF_NOTS(0, "SchedulerRunning=%d  ", port_xSchedulerRunning);
    REL_TRACE_NOTS(0, "interruptNesting=%d", port_interruptNesting);
    hal_trace_output_linefeed();

    /* Note need to stop os scheduling, otherwise, vTaskExitCritical will cause interrupt enabled */
    vTaskEndScheduler();

    uint32_t taskNum = uxTaskGetNumberOfTasks();
    uint32_t totalTime;

    char* dump_array = NULL;
    uint32_t taskStatusSize = (taskNum) * sizeof(TaskStatus_t);
    do {
        dump_array = (char *)pvPortMalloc(taskStatusSize);
        if (dump_array) {
            break;
        }

        dump_array = (char *)malloc(taskStatusSize);
        if (dump_array) {
            break;
        }

        // TODO malloc fail?
        while (1);
    } while (1);

    taskNum = uxTaskGetSystemState((TaskStatus_t *)dump_array, taskNum, &totalTime);
    TaskStatus_t * taskStatu = (TaskStatus_t * )dump_array;

    REL_TRACE_NOTS(0,"Thread List:");
    hal_trace_output_linefeed();

    REL_TRACE_NOTS(0,"Current List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eRunning) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }
    hal_trace_output_linefeed();

    REL_TRACE_NOTS(0,"Ready List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eReady) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }
    hal_trace_output_linefeed();

    REL_TRACE_NOTS(0,"Delay List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eBlocked) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }
    hal_trace_output_linefeed();

    REL_TRACE_NOTS(0,"Wait List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eSuspended) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }
    hal_trace_output_linefeed();

    REL_TRACE_NOTS(0,"Terminate List");
    for (int taskCnt = 0; taskCnt < taskNum; taskCnt++) {
        if (taskStatu[taskCnt].eCurrentState == eDeleted) {
            freertos_thread_show(&taskStatu[taskCnt]);
        }
    }
    hal_trace_output_linefeed();

    uint32_t waterMark = 0;
    uint8_t* intStackPtr = (uint8_t*)port_IntStack;
    while (intStackPtr[waterMark] == tskSTACK_FILL_BYTE) {
        waterMark++;
    }
    const uint32_t usedSize = configISR_STACK_SIZE - waterMark;

    REL_TRACE_NOTS(0, "Interrupt Stack:");
    REL_TRACE_NOTS(0, "Config Size: %d byte, Used Size %d byte", configISR_STACK_SIZE, usedSize);

    hal_trace_print_irq_backtrace((uint32_t)port_IntStack, configISR_STACK_SIZE, TRACE_BACKTRACE_NUM);
    hal_trace_output_linefeed();

}