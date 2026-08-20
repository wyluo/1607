/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "hal_gpio.h"
#include "hwtimer_list.h"
#include "main_entry.h"
#include "mem_test.h"
#include "pmu.h"
#include "string.h"
#include "tool_msg.h"

void mem_test_gpio_pulse(void)
{
#define GPIO_TST_PIN HAL_GPIO_PIN_P1_2 //
//#define GPIO_TST_PIN HAL_GPIO_PIN_P9_2 //[50020000]18
//#define GPIO_TST_PIN HAL_GPIO_PIN_P9_3 //[50020000]19
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP iomux_pin[] = {
        {GPIO_TST_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(iomux_pin, ARRAY_SIZE(iomux_pin));
    hal_gpio_pin_set_dir(GPIO_TST_PIN, HAL_GPIO_DIR_OUT, 0);
    while (1) {
        hal_gpio_pin_set(GPIO_TST_PIN);
        hal_sys_timer_delay(MS_TO_TICKS(4));
        hal_gpio_pin_clr(GPIO_TST_PIN);
        hal_sys_timer_delay(MS_TO_TICKS(4));
    }
}

void mem_test_sys_select_osc_x4(void)
{
    uint32_t val;
    uint32_t addr;

    // osc x4 pwr up
    addr = 0x40000060;
    val = *(volatile uint32_t *)addr;
    val |= (1<<16) | (1<<15);
    *(volatile uint32_t *)addr = val;
    hal_sys_timer_delay(MS_TO_TICKS(2));

    // select fast sys: 96/48
    val |= (1<<10);
    *(volatile uint32_t *)addr = val;

    // select 96
    addr = 0x40000064;
    val = (1<<9);
    *(volatile uint32_t *)addr = val;

    // select osc
    addr = 0x40000064;
    val = (1<<11);
    *(volatile uint32_t *)addr = val;
}

void mem_test_misc_handler(int flag)
{
    if (flag == 0) {
#ifdef CHIP_BEST1501P
        mem_test_sys_select_osc_x4();
#endif
    }
}

void mem_test_enable_btc_sram(bool enable)
{
    static uint32_t regval[4];

    uint32_t addr, val;

    if (enable) {
        addr = 0x40085168;
        *(volatile uint32_t *)addr = 0xCA0007FF;

        addr = 0xD0340084;
        val = *(volatile uint32_t *)addr;
        regval[0] = val;
        val &= ~(1<<18);
        *(volatile uint32_t *)addr = val;

        addr = 0x40080098;
        val = *(volatile uint32_t *)addr;
        regval[1] = val;
        val = 0x00D55555;
        *(volatile uint32_t *)addr = val;

        addr = 0xD0330008;
        val = *(volatile uint32_t *)addr;
        regval[2] = val;
        val |= (1<<9);
        *(volatile uint32_t *)addr = val;
    } else {
        addr = 0xD0340084;
        *(volatile uint32_t *)addr = regval[0];
        addr = 0x40080098;
        *(volatile uint32_t *)addr = regval[1];
        addr = 0xD0330008;
        *(volatile uint32_t *)addr = regval[2];
    }
}

