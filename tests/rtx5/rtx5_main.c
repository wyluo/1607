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
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "hwtimer_list.h"
#ifdef SPI_ROM_ONLY
#include "pmu_rom.h"
#else
#include "hal_analogif.h"
#include "hal_chipid.h"
#include "pmu.h"
#endif
#include "cmsis_os2.h"

osTimerId_t tim_id1;                            // timer id
static uint32_t exec1;                          // argument for the timer call back function

// One-Shoot Timer Function
static void Timer1_Callback (void const *arg) {
  TRACE(1,"TIMER1:%d", TICKS_TO_MS(hal_sys_timer_get()));
}

/*----- Periodic Timer Example -----*/
osTimerId_t tim_id2;                            // timer id
static uint32_t exec2;                          // argument for the timer call back function

// Periodic Timer Function
static void Timer2_Callback (void const *arg) {
    TRACE(1,"TIMER2:%d", TICKS_TO_MS(hal_sys_timer_get()));
}

// Example: Create and Start timers
int Init_Timers (void) {
  osStatus_t status;                            // function return status

  // Create one-shoot timer
  exec1 = 1U;
  tim_id1 = osTimerNew((osTimerFunc_t)&Timer1_Callback, osTimerOnce, &exec1, NULL);
  if (tim_id1 != NULL) {  // One-shot timer created
    // start timer with delay 100ms
    status = osTimerStart(tim_id1, 100U);
    if (status != osOK) {
      return -1;
    }
  } else
    return -3;

  // Create periodic timer
  exec2 = 2U;
  tim_id2 = osTimerNew((osTimerFunc_t)&Timer2_Callback, osTimerPeriodic, &exec2, NULL);
  if (tim_id2 != NULL) {  // Periodic timer created
    // start timer with periodic 1000ms interval
    status = osTimerStart(tim_id2, 1000U);
    if (status != osOK) {
      return -2;
    }
  } else
    return -4;
  return 0;
}

void clock_init(void)
{
#ifdef NO_CLOCK_INIT
    hal_sys_timer_open();
#else
    hal_cmu_rom_setup();
#endif

    // Enable OSC X2/X4
#ifdef SPI_ROM_ONLY
#ifndef NO_PMU
    pmu_rom_open();
    pmu_rom_update_pll_config();
    pmu_rom_enable_osc_x2();
#endif
#else
    hal_analogif_open();
#ifndef NO_PMU
    hal_chipid_init();
    pmu_boot_init();
#endif
#endif

#ifndef NO_CLOCK_INIT
    hal_cmu_module_init_state();

    hal_cmu_osc_x2_enable();
    hal_cmu_osc_x4_enable();

#ifdef NO_LPU_26M
    while (hal_cmu_lpu_init(HAL_CMU_LPU_CLK_NONE) == -1);
#else
    while (hal_cmu_lpu_init(HAL_CMU_LPU_CLK_26M) == -1);
#endif
    hal_cmu_rom_enable_pll();
#endif
}

int main (void) {
    clock_init();

    hal_audma_open();
    hal_gpdma_open();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);

    hwtimer_init();

#ifdef NO_PLL
    // CAUTION: x2/x4 might not be ready
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_78M);
#endif

    TRACE(0,"\n[best of best of best...]\n");
    int ret = Init_Timers();
    TRACE(1,"INIT timer:%d", ret);
}

