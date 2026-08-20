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
#include "cmsis_nvic.h"
#include "hal_bootmode.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "pmu.h"
#include "ramrun_test.h"
#include "tool_msg.h"

extern uint32_t __StackTop[];
extern uint32_t __StackLimit[];
extern uint32_t __pgm_bss_start__[];
extern uint32_t __pgm_bss_end__[];

#define EXEC_STRUCT_LOC                 __attribute__((section(".exec_struct")))

void ramrun_test(void)
{
    enum HAL_TRACE_TRANSPORT_T transport;
    int ret;

    hal_dma_open();

#if defined(UART2_BASE) && (DEBUG_PORT == 3)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart2();
    transport = HAL_TRACE_TRANSPORT_UART2;
#elif defined(UART1_BASE) && (DEBUG_PORT == 2)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart1();
    transport = HAL_TRACE_TRANSPORT_UART1;
#elif (DEBUG_PORT == 1)
    hal_iomux_set_uart0();
    transport = HAL_TRACE_TRANSPORT_UART0;
#else
    transport = HAL_TRACE_TRANSPORT_QTY;
#endif
    hal_trace_open(transport);

    ret = pmu_open();
    ASSERT(ret == 0, "Failed to open pmu");

    TRACE(1,"------ Enter %s ------", __FUNCTION__);

    test_main();

    TRACE(1,"------ Exit %s ------", __FUNCTION__);

#ifdef RERUN_ROM
    NVIC_DisableAllIRQs();
    rerun_rom();
#else
    SAFE_PROGRAM_STOP();
#endif
}

#ifdef RTOS
void main(void) __attribute__((weak,alias("ramrun_test")));
#endif

int ramrun_start(void)
{
    uint32_t *dst;

    // Init Got Base
    GotBaseInit();

    // Set stack pointer
    __set_MSP((uint32_t)__StackTop);
#ifdef __ARM_ARCH_8M_MAIN__
    __set_MSPLIM((uint32_t)__StackLimit);
#endif
    // Always use MSP and set privileged mode
    __set_CONTROL(0);
    __ISB();

    for (dst = __pgm_bss_start__; dst < __pgm_bss_end__; dst++) {
        *dst = 0;
    }
#ifdef DEBUG
    for (dst = (uint32_t *)(__get_MSP() - 4); dst >= __StackLimit; dst--) {
        *dst = 0xCCCCCCCC;
    }
#endif

    NVIC_InitVectors();
#ifdef UNALIGNED_ACCESS
    SystemInit();
#endif
    hal_cmu_programmer_setup();

#ifdef RTOS
#ifdef __ARMCC_VERSION
    extern void __rt_entry(void);
    __rt_entry();
#else
    extern void _start(void);
    _start();
#endif
#else
    ramrun_test();
#endif

    return 0;
}

const struct exec_struct_t EXEC_STRUCT_LOC exec_struct = {
    .entry = (uint32_t)ramrun_start,
    .param = 0,
    .sp = 0,
    .exec_addr = (uint32_t)&exec_struct,
};

int programmer_start(void) __attribute__((weak,alias("ramrun_start")));

