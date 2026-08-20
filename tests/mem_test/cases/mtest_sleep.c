/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#if defined(SLEEP_TEST)
#include "hal_cmu.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_key.h"
#include "hal_psc.h"
#include "hal_sleep.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "mem_test.h"
#include "plat_addr_map.h"
#include "pmu.h"
#ifdef MULTI_CORE_SLEEP
#include "bt_host.h"
#include "sensor_hub.h"
#endif
#ifdef SLEEP_TEST_WITH_PSRAM
#include "hal_psram.h"
#endif

#ifndef SLEEP_PIN_PWRKEY
#ifndef SLEEP_PIN_NUM
#define SLEEP_PIN_NUM                       1_1
#endif
#define MAKE_SLEEP_PIN_A(a)                 HAL_IOMUX_PIN_P ## a
#define MAKE_SLEEP_PIN(a)                   MAKE_SLEEP_PIN_A(a)
#define SLEEP_PIN                           MAKE_SLEEP_PIN(SLEEP_PIN_NUM)

#ifdef SLEEP_PIN_INIT_HIGH
#define SLEEP_PIN_PULL_SEL                  HAL_IOMUX_PIN_PULLUP_ENABLE
#else
#define SLEEP_PIN_PULL_SEL                  HAL_IOMUX_PIN_PULLDOWN_ENABLE
#endif
#endif

#define SLEEP_CNT                           100

static volatile bool sleep =
#ifdef SLEEP_BY_DEFAULT
    true;
#else
    false;
#endif

static uint8_t sleep_cnt;
static bool sleep_quit;

#ifdef SLEEP_PIN_PWRKEY
static int key_event_process(uint32_t key_code, uint8_t key_event)
{
    if (sleep_quit) {
        return 0;
    }

    if (key_event == HAL_KEY_EVENT_CLICK && key_code == HAL_KEY_CODE_PWR) {
        sleep = !sleep;
        if (sleep) {
            sleep_cnt++;
        }
        TR_INFO(0, "%s: sleep=%d cnt=%d", __func__, sleep, sleep_cnt);
    }

    return 0;
}
#else
static void sleep_pin_irqhandler(enum HAL_GPIO_PIN_T pin)
{
    uint8_t gpio_lvl;

    if (sleep_quit) {
        return;
    }

    gpio_lvl = hal_gpio_pin_get_val(pin);
    sleep = !sleep;
    if (sleep) {
        sleep_cnt++;
    }
    TR_INFO(0, "%s: pin=%u val=%d sleep=%d cnt=%d", __func__, pin, gpio_lvl, sleep, sleep_cnt);

    struct HAL_GPIO_IRQ_CFG_T gpiocfg;

    gpiocfg.irq_enable = true;
    gpiocfg.irq_debounce = false;
    gpiocfg.irq_polarity = gpio_lvl ? HAL_GPIO_IRQ_POLARITY_LOW_FALLING : HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    gpiocfg.irq_handler = sleep_pin_irqhandler;
    gpiocfg.irq_type = HAL_GPIO_IRQ_TYPE_LEVEL_SENSITIVE;
    hal_gpio_setup_irq(SLEEP_PIN, &gpiocfg);
}
#endif

#ifdef MULTI_CORE_SLEEP
#define MULTI_CORE_SENS_SLEEP
#define MULTI_CORE_BTH_SLEEP

#ifdef MULTI_CORE_BTH_SLEEP
static unsigned int bth_rx_handler(const void *data, unsigned int len)
{
    return len;
}

static void bth_tx_handler(const void *data, unsigned int len)
{
}
#endif

#ifdef MULTI_CORE_SENS_SLEEP
static unsigned int sens_rx_handler(const void *data, unsigned int len)
{
    return len;
}

static void sens_tx_handler(const void *data, unsigned int len)
{
}
#endif

static uint32_t sleep_mark[2];
#define SLEEP_MARK0 0x11223344
#define SLEEP_MARK1 0xAABBCCDD

void multi_core_sleep_test(void)
{
    int r = 0;

    TRACE(0,"[%s]: start ", __func__);
#ifdef MULTI_CORE_BTH_SLEEP
    TRACE(0,"open BTH ...");
    r = bt_host_open(bth_rx_handler, bth_tx_handler);
    ASSERT(r==0, "[%s]: bt host open failed, r=%d", __func__, r);
    TRACE(0,"open BTH success");
#endif

#ifdef MULTI_CORE_SENS_SLEEP
    TRACE(0,"open SENSOR HUB ...");
    r = sensor_hub_open(sens_rx_handler, sens_tx_handler);
    ASSERT(r==0, "[%s]: sensor hub open failed, r=%d", __func__, r);
    TRACE(0,"open SENSOR HUB success");
#endif

    hal_cmu_simu_init();
    sleep_mark[0] = SLEEP_MARK0;
    sleep_mark[1] = SLEEP_MARK1;

    TRACE(0,"[%s]: done", __func__);
    hal_trace_flush_output();
}

void multi_core_sleep_run(bool sleep)
{
    if (sleep) {
    } else {
        if ((sleep_mark[0] != SLEEP_MARK0) || (sleep_mark[1] != SLEEP_MARK1)) {
            TRACE(0, "[%s]: sleep mark: [%x, %x], should be [%x, %x]", __func__,
                sleep_mark[0], sleep_mark[1], SLEEP_MARK0, SLEEP_MARK1);
            hal_cmu_simu_fail();
            ASSERT(false, "sleep mark error");
        }
    }
}
#endif /* MULTI_CORE_SLEEP */

void sleep_test(void)
{
#ifdef MULTI_CORE_SLEEP
    multi_core_sleep_test();
#endif

#ifdef SLEEP_TEST_WITH_PSRAM
    hal_psram_init();
#endif

#ifndef SLEEP_TEST_NO_CLKOUT
    enum HAL_CMU_CLOCK_OUT_ID_T clk_out;

#ifdef AON_CMU_BASE
    clk_out = HAL_CMU_CLOCK_OUT_AON_OSC;
#else
    clk_out = HAL_CMU_CLOCK_OUT_OSC;
#endif
    hal_cmu_clock_out_enable(clk_out);
    hal_iomux_set_clock_out();
#endif

#ifdef SLEEP_PIN_PWRKEY
    hal_key_open(false, key_event_process);
#else
    const struct HAL_IOMUX_PIN_FUNCTION_MAP iomux_sleep_pin[] = {
        {SLEEP_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, SLEEP_PIN_PULL_SEL},
    };

    hal_iomux_init(iomux_sleep_pin, ARRAY_SIZE(iomux_sleep_pin));
#ifdef SLEEP_PIN_INIT_HIGH
    hal_sys_timer_delay(MS_TO_TICKS(80));
#endif
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)SLEEP_PIN, HAL_GPIO_DIR_IN, 1);

    struct HAL_GPIO_IRQ_CFG_T gpiocfg;

    gpiocfg.irq_enable = true;
    gpiocfg.irq_debounce = false;
    gpiocfg.irq_polarity = (iomux_sleep_pin[0].pull_sel == HAL_IOMUX_PIN_PULLUP_ENABLE) ?
        HAL_GPIO_IRQ_POLARITY_LOW_FALLING : HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    gpiocfg.irq_handler = sleep_pin_irqhandler;
    gpiocfg.irq_type = HAL_GPIO_IRQ_TYPE_LEVEL_SENSITIVE;
    hal_gpio_setup_irq(SLEEP_PIN, &gpiocfg);
#endif

    //pmu_sleep_en(true);
#ifdef DEBUG
    hal_sleep_start_stats(1000, 1000);
#endif

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);

    while (sleep_cnt <= SLEEP_CNT) {

#ifdef MULTI_CORE_SLEEP
        multi_core_sleep_run(sleep);
#endif

        if (sleep) {
            hal_sleep_enter_sleep();
        }
    }

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);

    sleep_quit = true;

#ifndef SLEEP_PIN_PWRKEY
    gpiocfg.irq_enable = false;
    hal_gpio_setup_irq(SLEEP_PIN, &gpiocfg);
#endif
}
#endif
