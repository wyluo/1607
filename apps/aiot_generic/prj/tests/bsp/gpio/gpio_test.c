/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "gpio_test.h"

static void gpio_output_test(void)
{
    printf("set gpio %d high\r\n", GPIO_OUTPUT_TEST_GPIO);
    hal_gpio_pin_set(GPIO_OUTPUT_TEST_GPIO); // set high
    mdelay(1000);
    printf("set gpio %d low\r\n", GPIO_OUTPUT_TEST_GPIO);
    hal_gpio_pin_clr(GPIO_OUTPUT_TEST_GPIO); // set low
    mdelay(1000);
}

static void gpio_input_test(void)
{
    uint8_t val = 0;
    uint32_t cnt = 0;
    while (1) {
        if (cnt++ > 10) {
            break;
        }
        uint8_t tmp = hal_gpio_pin_get_val(GPIO_INTPUT_TEST_GPIO);
        if (tmp != val) {
            printf("gpio %d toggle from %d to %d\r\n", GPIO_INTPUT_TEST_GPIO, val, tmp);
            val = tmp;
        }
        mdelay(100);
    }
}

static void gpio_irq_handler(enum HAL_GPIO_PIN_T pin)
{
    uint8_t val = hal_gpio_pin_get_val(pin);
    printf("irq: gpio %d, val %d\r\n", pin, val);
}

void gpio_test(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {GPIO_OUTPUT_TEST_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {GPIO_INTPUT_TEST_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {GPIO_IRQ_TEST_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(GPIO_OUTPUT_TEST_GPIO, HAL_GPIO_DIR_OUT, 1);
    hal_gpio_pin_set_dir(GPIO_INTPUT_TEST_GPIO, HAL_GPIO_DIR_IN, 1);
    hal_gpio_pin_set_dir(GPIO_IRQ_TEST_GPIO, HAL_GPIO_DIR_IN, 1);

    struct HAL_GPIO_IRQ_CFG_T cfg;
    cfg.irq_debounce = 1;
    cfg.irq_enable = 1;
    cfg.irq_type = HAL_GPIO_IRQ_TYPE_LEVEL_SENSITIVE; // HAL_GPIO_IRQ_TYPE_LEVEL_SENSITIVE
    cfg.irq_handler = gpio_irq_handler;
    cfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_LOW_FALLING; // HAL_GPIO_IRQ_POLARITY_LOW_FALLING if key_down is low level
    hal_gpio_setup_irq(GPIO_IRQ_TEST_GPIO, &cfg);

    gpio_output_test();
    //gpio_beep_test();
    gpio_input_test();
    //irq_key_test();
}
