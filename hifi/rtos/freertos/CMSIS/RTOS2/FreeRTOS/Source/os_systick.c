/**************************************************************************//**
 * @file     os_systick.c
 * @brief    CMSIS OS Tick SysTick implementation
 * @version  V1.0.1
 * @date     29. November 2017
 ******************************************************************************/
/*
 * Copyright (c) 2017-2017 Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "os_tick.h"

//#include "RTE_Components.h"
//#include CMSIS_device_header
#include "cmsis.h"
#include "hal_timer_fast_irq.h"

#ifdef  XCHAL_HAVE_CCOUNT

#include "xtensa_api.h"
#include "xtensa_rtos.h"

#ifndef   __WEAK
  #define __WEAK                                 __attribute__((weak))
#endif

#ifndef SYSTICK_IRQ_PRIORITY
#define SYSTICK_IRQ_PRIORITY    0xFFU
#endif

static uint8_t PendST;

#ifdef CPU_SYSTICK_CLOCK
#define OS_CLOCK            CPU_SYSTICK_CLOCK
#elif defined(OSTICK_USE_FAST_TIMER)
#define OS_CLOCK            CONFIG_FAST_SYSTICK_HZ
#else
#define OS_CLOCK            CONFIG_SYSTICK_HZ
#endif

uint32_t SystemCoreClock;

#ifndef SYSTICK_CLKSRC_CPU
#define SYSTICK_EXTERNAL_CLOCK          1
#endif

void SystemCoreClockUpdate(void)
{
    SystemCoreClock = OS_CLOCK;
}

// Setup OS Tick.
__WEAK int32_t OS_Tick_Setup (uint32_t freq, IRQHandler_t handler) {
  uint32_t load;
  (void)handler;

  if (freq == 0U) {
    return (-1);
  }

  load = (SystemCoreClock / freq) - 1U;

  if (load > 0xFFFFFFFFU) {
    return (-1);
  }

#ifdef OSTICK_USE_FAST_TIMER
  hal_fast_timer_setup(HAL_TIMER_TYPE_PERIODIC, (HAL_TIMER_IRQ_HANDLER_T)handler);
  //NVIC_SetPriority(OS_Tick_GetIRQn(), (1UL << XCHAL_EXCM_LEVEL) - 1UL);
  hal_fast_timer_start(US_TO_FAST_TICKS(1000000/configTICK_RATE_HZ));
  hal_fast_timer_pause();
#else /*OSTICK_USE_FAST_TIMER*/
  xt_set_interrupt_handler( XT_TIMER_INTNUM, (xt_handler) handler, 0 );

  xt_set_ccompare( XT_TIMER_INDEX, xthal_get_ccount() + load );

  xt_interrupt_enable( XT_TIMER_INTNUM );
#endif /*OSTICK_USE_FAST_TIMER*/

  PendST = 0U;

  return (0);
}

/// Enable OS Tick.
__WEAK void OS_Tick_Enable (void) {

   if (PendST != 0U) {
    PendST = 0U;
  }
#ifdef OSTICK_USE_FAST_TIMER
  hal_fast_timer_continue();
#else
  xt_interrupt_enable( XT_TIMER_INTNUM );
#endif
}

/// Disable OS Tick.
__WEAK void OS_Tick_Disable (void) {
#ifdef OSTICK_USE_FAST_TIMER
  hal_fast_timer_pause();
#else
  xt_interrupt_disable( XT_TIMER_INTNUM );
  xt_set_ccompare( XT_TIMER_INDEX, 0 );
#endif
  PendST = 1U;

}

// Acknowledge OS Tick IRQ.
__WEAK void OS_Tick_AcknowledgeIRQ (void) {
#ifdef OSTICK_USE_FAST_TIMER
#else
  (void)xthal_get_intenable();
#endif
}

// Get OS Tick IRQ number.
__WEAK int32_t  OS_Tick_GetIRQn (void) {
#ifdef OSTICK_USE_FAST_TIMER
  return 10;
#else
  return ((int32_t)XT_TIMER_INTNUM);
#endif
}

// Get OS Tick clock.
__WEAK uint32_t OS_Tick_GetClock (void) {
  return (SystemCoreClock);
}

// Get OS Tick interval.
__WEAK uint32_t OS_Tick_GetInterval (void) {
#ifdef OSTICK_USE_FAST_TIMER
  return hal_fast_timer_get_load();
#else
  return ( XT_CLOCK_FREQ / XT_TICK_PER_SEC );
#endif
}

// Get OS Tick count value.
__WEAK uint32_t OS_Tick_GetCount (void) {
#ifdef OSTICK_USE_FAST_TIMER
  return hal_fast_timer_get_count();
#else
  uint32_t load = xt_get_ccompare(XT_TIMER_INDEX);
  return (load - xthal_get_ccount());
#endif
}

// Get OS Tick overflow status.
__WEAK uint32_t OS_Tick_GetOverflow (void) {
#ifdef OSTICK_USE_FAST_TIMER
  return 0;
#else
  return 0;
#endif
}

#endif  // SysTick
