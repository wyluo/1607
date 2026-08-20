/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"

#ifdef U55_FRAMEWORK_TEST
#include "ethosu_driver.h"
#ifdef TFLITE_IF_TEST
#include "tflite_if_test.h"
#elif defined(EXECUTORCH_IF_TEST)
#include "executorch_if_test.h"
#else
#include "ethosu_platform_test.h"
#endif

// #define U55_CLOCK_OUT

// 24, 96, 192
#define U55_SYSFREQ     (24)

void u55_test(void)
{
    POSSIBLY_UNUSED int user_id = ethosu_bes_open();

#if U55_SYSFREQ == 192
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_192M);
    // hal_subsysfreq_req(HAL_CMU_CP_SUBSYS_ID_0, HAL_CMU_FREQ_192M);
    hal_cmu_u55_set_freq(HAL_CMU_U55_FREQ_192M);
#elif U55_SYSFREQ == 96
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_96M);
    // hal_subsysfreq_req(HAL_CMU_CP_SUBSYS_ID_0, HAL_CMU_FREQ_96M);
    hal_cmu_u55_set_freq(HAL_CMU_U55_FREQ_96M);
#elif U55_SYSFREQ == 24
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_24M);
    // hal_subsysfreq_req(HAL_CMU_CP_SUBSYS_ID_0, HAL_CMU_FREQ_24M);
    hal_cmu_u55_set_freq(HAL_CMU_U55_FREQ_24M);
#else
#error "Invalid U55_SYSFREQ"
#endif

    TRACE(2, "[%s] CPU freq: %u", __func__, hal_sys_timer_calc_cpu_freq(5, 0));

#ifdef U55_CLOCK_OUT
    hal_iomux_set_clock_out();
    hal_cmu_clock_out_enable((enum HAL_CMU_CLOCK_OUT_ID_T)HAL_CMU_CLOCK_OUT_HP_U55);
#endif

#ifdef TFLITE_IF_TEST
    tflite_if_test();
#elif defined(EXECUTORCH_IF_TEST)
    executorch_if_test();
#else
    ethosu_test();
#endif

#ifndef U55_CLOCK_OUT
    ethosu_bes_close(user_id);
#endif
}
#elif defined(U55_TEST)
#include "string.h"
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_cache.h"
#include "hal_psc.h"
#include "reg_u55.h"

#ifdef U55_MAX_POWER_TEST
#include "test_maxpower_include_128_256.h"
#else
#include "test_include_128_256.h"
#endif

volatile bool irq_triggered = false;
volatile uint16_t irq_history_mask = 0;

static inline uint32_t POSSIBLY_UNUSED read_reg(uint32_t address) {
    volatile uint32_t *reg = (uint32_t *)(uintptr_t)(U55_BASE + address);
    return *reg;
}

static inline void POSSIBLY_UNUSED write_reg(uint32_t  address, uint32_t  value) {
    volatile uint32_t *reg = (uint32_t *)(uintptr_t)(U55_BASE + address);
    *reg = value;
}

static uint32_t wait_for_reset(void)
{
    uint32_t status_register = 0;
    uint32_t reset_success = 0;

    //Wait until reset status indicates that reset has been completed
    while(1) {
        status_register = read_reg(U55_REG_STATUS);
        if (0 == (status_register & 0x8)) {
            reset_success = 1;
            TRACE(0,"Reset Success!");
            break;
        }
    }
    return reset_success;
}

void u55_irq_handler(void)
{
    int32_t status_register = 0;
    status_register = read_reg(U55_REG_STATUS);
    // Get the MASK bits into status_mask
    irq_history_mask = status_register >> 16;
    if ((status_register & 0x02)){
        TRACE(0, "Got IRQ, History_mask is 0x%x status_register is 0x%x", irq_history_mask, status_register);
        TRACE(0, "Expected History_mask is set in CMD0_U55_OP_STOP of the corresponding cmd stream include file");
        irq_triggered = true;
        write_reg(U55_REG_CMD, 2);
    }
}

static inline void wait_for_irq(void)
{
    while (1) {
      if (irq_triggered) {
        break;
      }
    }
}

#ifdef U55_MAX_POWER_TEST
void u55_maxpower_test(void)
{
    uint32_t read_val = 0;

    TRACE(0, "%s", __func__);

    ///TRACE(0, "Always ask for CLK and PWR on Q interfaces");
    //Writeing a 0 Bit[2] enables CLKQ, and Bit[3] Enables PWRQ
    //write_reg(U55_REG_CMD, 0x00000000);

    read_val = read_reg(U55_REG_PROT);
    TRACE(0, "PORPL is connected to: 0x%0x, PORSL is connected to: 0x%0x", read_val & 0x1, (read_val & 0x2) >> 1);
    read_val = read_reg(U55_REG_ID);
    TRACE(0, "U55_REG_ID: 0x%0x", read_val);
    read_val = read_reg(U55_REG_CONFIG);
    TRACE(0, "U55_REG_CONFIG: 0x%0x", read_val);

    // Program security and privilege levels
    // The value programmed into U55_REG_RESET will be affect
    // the protection bits used by the bus transfers
    // Bit[0] : Privilege level to apply after reset
    // Bit[1] : Security  level to apply after reset
    // Refer to the programmers manual for more details
    //TRACE(0, "Enabling PROT signals testing");
    //write_reg(U55_REG_RESET, 0x3);
    //wait_for_reset();
    //read_val = read_reg(U55_REG_PROT);
    //TRACE(0, "PORPL is : %0x, PORSL is : 0x%0x", read_val & 0x1, (read_val & 0x2) >> 1);

    write_reg(U55_REG_PMCR, 0x00000001);//0x180
    write_reg(U55_REG_QCONFIG, 0x00000000);//0x1c
    write_reg(U55_REG_REGIONCFG, 0x00000000);//0x3c
    write_reg(U55_REG_AXI_LIMIT0, 0x0f1f00b0);//0x40
    write_reg(U55_REG_AXI_LIMIT1, 0x0f1f00b0);//0x44
    write_reg(U55_REG_AXI_LIMIT2, 0x0f1f00b0);//0x48
    write_reg(U55_REG_AXI_LIMIT3, 0x0f1f00b0);//0x4c
    write_reg(U55_REG_QBASE0, (uint32_t)cmd_st_maxpower);//0x10
    write_reg(U55_REG_QBASE1, 0x00000000);//0x14
    write_reg(U55_REG_QSIZE, MAX_POWER_CMD_Q_SIZE);//0x20
    write_reg(U55_REG_BASEP0, (uint32_t)weights_maxpower);//0x80
    write_reg(U55_REG_BASEP1, 0x00000000);//0x84
    write_reg(U55_REG_BASEP2, (uint32_t)scratch_buffer_maxpower);//0x88
    write_reg(U55_REG_BASEP3, 0x00000000);//0x8c
    write_reg(U55_REG_BASEP4, (uint32_t)in_data_maxpower_0);//0x90
    write_reg(U55_REG_BASEP5, 0x00000000);//0x94
    write_reg(U55_REG_BASEP6, (uint32_t)out_data_maxpower_0);//0x98
    write_reg(U55_REG_BASEP7, 0x00000000);//0x9c

    // 1605 all in sram select AXI0
    write_reg(U55_REG_QCONFIG, 0x00000000);

    wait_for_irq();
    hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, (uint32_t)out_data_maxpower_0, ROUND_UP(OUTPUT_MAXPOWER_SIZE, 32));

    // Read QREAD register
    read_val = read_reg(U55_REG_QREAD);
    write_reg(U55_REG_CMD, 0x00000002);
    if(read_val == MAX_POWER_CMD_Q_SIZE)
        TRACE(0, "Read match at address: U55_REG_QREAD, Expected Read Value: 0x%x ", MAX_POWER_CMD_Q_SIZE);
    else
        TRACE(0, "ERROR: Read mismatch at address: U55_REG_QREAD, Expected Read Value: 0x%x, Read Value : 0x%x", MAX_POWER_CMD_Q_SIZE, read_val);
    //Stop U55
    write_reg(U55_REG_CMD, 0x0000000e);
    write_reg(U55_REG_CMD, 0x0000000C);

    // Outputs
    int result;
    result = memcmp(out_data_maxpower_0, out_ver_data_maxpower_0, OUTPUT_MAXPOWER_SIZE);
    if (result)
        TRACE(0, "TEST FAILED.\n");
    else
        TRACE(0, "TEST SUCCESS.\n");

    TRACE(0, "Test complete\n");
}
#else
void u55_testcase1(void)
{
    uint32_t read_val = 0;

    TRACE(0, "[%s] Always ask for CLK and PWR on Q interfaces", __func__);
    //Writeing a 0 Bit[2] enables CLKQ, and Bit[3] Enables PWRQ
    write_reg(U55_REG_CMD, 0x00000000);

    read_val = read_reg(U55_REG_PROT);
    TRACE(0, "PORPL is connected to: 0x%0x, PORSL is connected to: 0x%0x", read_val & 0x1, (read_val & 0x2) >> 1);
    read_val = read_reg(U55_REG_ID);
    TRACE(0, "U55_REG_ID: 0x%0x", read_val);
    read_val = read_reg(U55_REG_CONFIG);
    TRACE(0, "U55_REG_CONFIG: 0x%0x", read_val);

    // Program security and privilege levels
    // The value programmed into U55_REG_RESET will be affect
    // the protection bits used by the bus transfers
    // Bit[0] : Privilege level to apply after reset
    // Bit[1] : Security  level to apply after reset
    // Refer to the programmers manual for more details
    TRACE(0, "Enabling PROT signals testing");
    write_reg(U55_REG_RESET, 0x3);
    wait_for_reset();
    read_val = read_reg(U55_REG_PROT);
    TRACE(0, "PORPL is : %0x, PORSL is : 0x%0x", read_val & 0x1, (read_val & 0x2) >> 1);

    // Product supports 256 Byte bursts
    if((read_reg(U55_REG_ID) & 0x0000F000) == 0x00006000) {
        // Setup longer length bursts
        write_reg(U55_REG_AXI_LIMIT0, 0x0f1f0002);
        write_reg(U55_REG_AXI_LIMIT1, 0x0f1f0002);
        // Setup AXI1 interface as well
        write_reg(U55_REG_AXI_LIMIT2, 0x0f1f0002);
        write_reg(U55_REG_AXI_LIMIT3, 0x0f1f0002);
    } else {
        // Setup longer length bursts
        write_reg(U55_REG_AXI_LIMIT0, 0x0f1f0001);
        write_reg(U55_REG_AXI_LIMIT1, 0x0f1f0001);
        // Setup AXI1 interface as well
        write_reg(U55_REG_AXI_LIMIT2, 0x0f1f0001);
        write_reg(U55_REG_AXI_LIMIT3, 0x0f1f0001);
  }

    // Setup memtype to Bufferable, cacheable, read allocate, write allocate
    // Setup longer length bursts
    write_reg(U55_REG_AXI_LIMIT0, read_reg(U55_REG_AXI_LIMIT0) | 0x000000B0);
    write_reg(U55_REG_AXI_LIMIT1, read_reg(U55_REG_AXI_LIMIT1) | 0x000000B0);
    // Setup AXI1 interface as well
    write_reg(U55_REG_AXI_LIMIT2, read_reg(U55_REG_AXI_LIMIT2) | 0x000000B0);
    write_reg(U55_REG_AXI_LIMIT3, read_reg(U55_REG_AXI_LIMIT3) | 0x000000B0);

    // BASEP0 and BASEP1 are configured to point to Weight stream
    // This is configured by the CMD0_U55_SET_WEIGHT_REGION command
    // that chooses region 0 for weights
    write_reg(U55_REG_BASEP0, (uint32_t)weights);
    write_reg(U55_REG_BASEP1, 0x00000000);
    // BASEP2 and BASEP3 are configured to point to scratch data section
    // The app.scatter file should match this
    write_reg(U55_REG_BASEP2, (uint32_t)scratch_buffer);
    write_reg(U55_REG_BASEP3, 0x00000000);
    // BASEP4 and BASEP5 are configured to point to IFM stream
    // This is configured by the CMD0_U55_SET_IFM_REGION command
    // that chooses region 2 for ifm data
    write_reg(U55_REG_BASEP4, (uint32_t)in_data_0);
    write_reg(U55_REG_BASEP5, 0x00000000);
    // BASEP6 and BASEP7 are configured to point to OFM stream
    // This is configured by the CMD0_U55_SET_OFM_REGION command
    // that chooses region 3 for ofm data
    write_reg(U55_REG_BASEP6, (uint32_t)out_data_0);
    write_reg(U55_REG_BASEP7, 0x00000000);
    // QBASE0 and QBASE1 are configured to point to command stream
    // They should match with the setting in the scatter file
    write_reg(U55_REG_QBASE0, (uint32_t)cmd_st);
    write_reg(U55_REG_QBASE1, 0x00000000);
    //Size of command stream
    write_reg(U55_REG_QSIZE, CMD_Q_SIZE);
    write_reg(U55_REG_QCONFIG, 0x00000000);

    // Region config sets up which axi interface to use for what region
    // 1605 select AXI0
    // bits[1:0] are for region 0
    // bits[3:2] are for region 1 and so on
    write_reg(U55_REG_REGIONCFG, 0x00000000);

    // TRACE(0, "Enabling AXI1 testing");
    // if((read_reg(U55_REG_ID) & 0x0000F000) == 0x00006000) {
    //     // Product supports READ/WRITE on AXI1 port
    //     write_reg(U55_REG_REGIONCFG, 0x000000AA);
    // } else {
    //     // Product supports READ on AXI1 port
    //     write_reg(U55_REG_REGIONCFG, 0x00000020);
    // }

    //Start U55
    read_val = read_reg(U55_REG_CMD);
    write_reg(U55_REG_CMD, read_val | 0x00000001);
    //Clear IRQ
    wait_for_irq();
    hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, (uint32_t)out_data_0, ROUND_UP(OUTPUT_0_SIZE, 32));

    // Read QREAD register
    read_val = read_reg(U55_REG_QREAD);
    write_reg(U55_REG_CMD, 0x00000002);
    if(read_val == CMD_Q_SIZE)
        TRACE(0, "Read match at address: U55_REG_QREAD, Expected Read Value: 0x%x ", CMD_Q_SIZE); 
    else
        TRACE(0, "ERROR: Read mismatch at address: U55_REG_QREAD, Expected Read Value: 0x%x, Read Value : 0x%x", CMD_Q_SIZE, read_val);
    //Stop U55
    write_reg(U55_REG_CMD, 0x00000000);

    // Enable clock and power Q interfaces to ask for shutdown
    TRACE(0, "Testing CPM signals\n");
    //Enable Program CLKQ and PWRQ interfaces
    //Bit[2] enables CLKQ, and Bit[3] Enables PWRQ
    write_reg(U55_REG_CMD, 0x0000000C);

    read_val = read_reg(0x0);
    TRACE(0, "read_reg [0x0] %x; [0x4] %x; [0x8] %x; [0x10] %x; ", \
        read_reg(0x0), read_reg(0x4), read_reg(0x8), read_reg(0x10));

    // Outputs
    int result;
    result = memcmp(out_data_0, out_ver_data_0, OUTPUT_0_SIZE);
    if (result)
        TRACE(0, "TEST FAILED.\n");
    else
        TRACE(0, "TEST SUCCESS.\n");

    TRACE(0, "Test complete\n");
}
#endif

void u55_test(void)
{
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
    TRACE(2, "[%s] CPU freq: %u", __func__, hal_sys_timer_calc_cpu_freq(5, 0));

    hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);
    hal_cmu_u55_enable();

    hal_sys_timer_delay(MS_TO_TICKS(2));

    NVIC_SetVector(U55_IRQn, (uint32_t)u55_irq_handler);
    NVIC_SetPriority(U55_IRQn, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(U55_IRQn);
    NVIC_EnableIRQ(U55_IRQn);

    wait_for_reset();

#ifdef U55_MAX_POWER_TEST
    u55_maxpower_test();
#else
    u55_testcase1();
#endif
}
#endif
