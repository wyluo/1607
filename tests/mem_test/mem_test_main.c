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
#include "plat_types.h"
#include "cmsis.h"
#include "cmsis_nvic.h"
#include "hal_analogif.h"
#include "hal_chipid.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_norflash.h"
#include "hal_psc.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hwtimer_list.h"
#include "main_entry.h"
#include "mem_test.h"
#include "mem_test_app.h"
#include "pmu.h"
#include "string.h"
#include "tool_msg.h"
#include "analog.h"

extern uint32_t __StackTop[];
extern uint32_t __StackLimit[];
extern uint32_t __pgm_bss_start__[];
extern uint32_t __pgm_bss_end__[];

#define EXEC_STRUCT_LOC                 __attribute__((section(".exec_struct")))

#ifdef PROGRAMMER_LOAD_RAM
#ifndef PROGRAMMER
#error "PROGRAMMER_LOAD_RAM works in PROGRAMMER only"
#endif
#ifndef LOAD_RAM_BASE
#error "PROGRAMMER_LOAD_RAM needs LOAD_RAM_BASE"
#endif
#ifdef __PIE__
#error "PROGRAMMER_LOAD_RAM conflicts with PIE"
#endif
extern uint32_t __exec_load_start[];
extern uint32_t __exec_load_end[];
extern uint32_t __exec_data_start[];

#define PGM_START_LOC                   __attribute__((section(".pgm_start")))
#endif

#if defined(PROGRAMMER) && defined(PROGRAMMER_BOOT_ENTRY_HOOK)
extern void boot_loader_entry_hook(void);
#endif

#ifndef MTEST_CLK_MHZ
#define MTEST_CLK_MHZ                   52
#endif

#ifdef PROGRAMMER
static int system_setup(void)
{
    uint32_t *dst;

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

    return 0;
}
#endif

void mem_test_entry(void)
{
    POSSIBLY_UNUSED int ret;
    enum HAL_TRACE_TRANSPORT_T transport;

    hwtimer_init();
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

#ifdef MTEST_LOAD_FLASH_BIN
    mtest_load_flash_bin_test();
#endif

#ifdef MTEST_DUMMY_APP
    mem_test_dummy_app();
#endif

#ifndef PROGRAMMER
    uint8_t flash_id[HAL_NORFLASH_DEVICE_ID_LEN];
    hal_norflash_get_id(HAL_FLASH_ID_0, flash_id, ARRAY_SIZE(flash_id));
    TR_INFO(0, "FLASH_ID: %02X-%02X-%02X", flash_id[0], flash_id[1], flash_id[2]);
#endif

#ifdef FORCE_ANALOG_I2C
    hal_iomux_set_analog_i2c();
#endif

    mem_test_pre_pmu_test();

    pmu_open();

    hal_cmu_simu_init();

#ifdef SLEEP_TEST

#ifdef MTEST_DYN_VOLT
    mem_test_init_volt();
#endif

    mem_test_power_off_subsys();
    analog_open();
    sleep_test();
#endif

    /* init sub system */
    mem_test_init_subsys();

    /* init clock and voltage */
    mem_test_init_clock(MTEST_CLK_MHZ);

    TR_INFO(0, "------ %s ------\n", __FUNCTION__);

    /* init test info */
    mem_test_init_info();

#if defined(MTEST_AUD_TEST) || defined(AUDIO_OUTPUT_DC_PROD_TEST)
    audio_test();
#endif

#ifdef IQ_CALI_TEST
    bt_calib_test();
#endif

    /* run test case one by one */
    mem_test_run_case();

    /* close trace port(UART+DMA), use UART interface for log */
    hal_trace_flush_output();
    hal_trace_close();

    mem_test_normal_trace(false);

    ret = hal_uart_printf_init();
    if (ret) {
        hal_cmu_simu_fail();
        mem_test_save_error2(ret, 0, MTEST_ERRCODE_UART, 0);
        mem_test_update_info();
        test_exit();
    }

#ifdef MTEST_MEM
    mem_test();
#endif

#ifdef MTEST_MISC_HDLR
    mem_test_misc_handler(0);
#endif

    /* update test result & info */
    hal_cmu_simu_pass();

    mem_test_update_info();
}

void mem_test_main(void)
{
#ifdef MTEST_OPEN_I2C_ONLY
    hal_iomux_set_analog_i2c();
    while(1);
#endif

#ifdef MTEST_DELAY
    hal_sys_timer_delay(MS_TO_TICKS(10000));
#endif

#ifdef PROGRAMMER
    system_setup();

#ifdef MTEST_WAIT_PWRKEY
    while (hal_pwrkey_pressed());
    while (!hal_pwrkey_pressed());
#endif
#endif

#ifdef MTEST_BOOT_BIN
    mem_test_boot_entry();
#endif

#ifdef MTEST_APP_BIN
    mem_test_app_entry();
#endif

#if !defined(MTEST_BOOT_BIN) && !defined(MTEST_APP_BIN)
    mem_test_entry();
#endif

    SAFE_PROGRAM_STOP();
}

void mem_test_start(void)
{
#if defined(PROGRAMMER) && defined(PROGRAMMER_BOOT_ENTRY_HOOK)
    boot_loader_entry_hook();
    // Now PGM_START_LOC code and data might be invalid
#endif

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

    mem_test_main();
}

#ifdef PROGRAMMER
#if defined(PROGRAMMER_LOAD_RAM) && defined(LOAD_RAM_BASE)
PGM_START_LOC
void mem_test_load_start(void)
{
    uint32_t *dst, *src;

    GotBaseInit();

    for (dst = __exec_data_start, src = __exec_load_start;
            src < __exec_load_end;
            dst++, src++) {
        *dst = *src;
    }

    mem_test_start();
}
void programmer_start(void) __attribute__((weak,alias("mem_test_load_start")));
#else
void programmer_start(void) __attribute__((weak,alias("mem_test_start")));
#endif

const struct exec_struct_t EXEC_STRUCT_LOC exec_struct = {
    .entry = (uint32_t)programmer_start,
    .param = 0,
    .sp = 0,
    .exec_addr = (uint32_t)&exec_struct,
};
#else // !PROGRAMMER
int MAIN_ENTRY(void)
{
    mem_test_start();
    return 0;
}
#endif // !PROGRAMMER
