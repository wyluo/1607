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
#include <nuttx/config.h>

#ifdef CONFIG_DEV_GPIO
#include "arch/board/board.h"
#include "stdarg.h"
#include "stdio.h"
#include "plat_types.h"
#include "hal_gpio.h"
#include "hal_key.h"
#include "hal_iomux.h"
#include <arch/chip/bes_gpio.h>
#include "pmu.h"
#include <debug.h>

#define PMU_LED_VIA_PWM
#define PMU_REG_PWM2_EN            0x2F
#define REG_LED0_OUT               (1 << 0)
#define REG_LED1_OUT               (1 << 0)

#define PMU_REG_LED_CFG_IO1        0x2B
#define PMU_REG_LED_CFG_IO2        0x3E

#define PMU_REG_PWM2_TOGGLE        0x2D
#define WFRF_REG_2E                0x2E

#define PMU_REG_PWM2_BR_EN         0x30
#define REG_PWM2_BR_EN             (1 << 3)
#define PWM_SELECT_EN              (1 << 2)
#define PWM_SELECT_INV             (1 << 1)

#define PMU_REG_PWMB_TOGGLE        0x3A
#define PMU_REG_PWMB_EN            0x3C
#define PMU_REG_PWMB_BR_EN         0x3D
#define WFRF_REG_3B                0x3B

#define REG_PWMB_BR_EN             (1 << 3)
#define PWMB_SELECT_EN             (1 << 2)
#define PWMB_SELECT_INV            (1 << 1)

void nuttx_hal_gpio_pin_set(gpio_pinset_t pinset)
{
    uint8_t pin = bes_gpiopin(pinset);
    hal_gpio_pin_set(pin);
}

void nuttx_hal_gpio_pin_clr(gpio_pinset_t pinset)
{
    uint8_t pin = bes_gpiopin(pinset);
    hal_gpio_pin_clr(pin);
}

void nuttx_hal_gpio_set_dir(gpio_pinset_t pinset,enum GPIO_DIR_T dir, uint8_t val_for_out)
{
    uint8_t pin = bes_gpiopin(pinset);
    hal_gpio_pin_set_dir(pin, dir, val_for_out);
}

uint8_t nuttx_hal_gpio_pin_get_val(gpio_pinset_t pinset)
{
    uint8_t pin = bes_gpiopin(pinset);
    return  hal_gpio_pin_get_val(pin);
}

__attribute__((weak)) uint8_t hal_gpio_pin_get_out_val(enum HAL_GPIO_PIN_T pin)
{
    gpiowarn("weak func imp: nuttx_hal_gpio_pin_get_out_val pin %d\n",pin);
    return hal_gpio_pin_get_val(pin);
}
uint8_t nuttx_hal_gpio_pin_get_out_val(gpio_pinset_t pinset)
{
    uint8_t pin = bes_gpiopin(pinset);
    return  hal_gpio_pin_get_out_val(pin);
}

uint8_t nuttx_hal_gpio_setup_irq(uint8_t pin, uint8_t irq_enable, uint32_t cfgset, void (*handler)(uint8_t pin))
{
    struct HAL_GPIO_IRQ_CFG_T cfg ;

    cfg.irq_enable = irq_enable;
    cfg.irq_debounce = 0;
    if (cfgset & _GPIO_INT_LEVEL){
        cfg.irq_type =  HAL_GPIO_IRQ_TYPE_LEVEL_SENSITIVE;
    }else{
        cfg.irq_type =  HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
    }

    if ( cfgset & _GPIO_INT_RH ){
        cfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    }else{
        cfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_LOW_FALLING;
    }
    cfg.irq_handler = handler;

    gpioinfo("pin=%"PRId32" pincfg=0x%"PRIx32",cfg.irq_enable = %"PRId32" cfg.irq_polarity =%"PRId32" handle =%p\n",pin, cfgset,cfg.irq_enable, cfg.irq_polarity, handler);

    return hal_gpio_setup_irq(pin, &cfg);
}

uint32_t nuttx_hal_gpio_get_pull(uint8_t pin)
{
    uint32_t val;
    hal_iomux_get_io_pull_select(pin, &val);
    return val;
}

uint32_t nuttx_hal_gpio_get_dir(uint8_t pin)
{
    return hal_gpio_pin_get_dir(pin);
}

uint32_t nuttx_hal_gpio_get_func(uint8_t pin)
{
    return hal_iomux_get_function(pin);
}

int nuttx_hal_configgpio(uint8_t pin, uint32_t cfgset)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP map;
    enum HAL_GPIO_DIR_T dir;
    map.pin = pin;
    map.function = (cfgset & GPIO_ALT_MASK) >> GPIO_ALT_SHIFT;
    map.volt = (cfgset & GPIO_VOLD_MASK) >> GPIO_VOLD_SHIFT ;
    map.pull_sel = (cfgset & GPIO_CFG_MASK) >> GPIO_CFG_SHIFT;
    gpioinfo("map.pin=%d map.function=%d map.pull_sel=%d map.volt=%d \n", map.pin,map.function,map.pull_sel,map.volt);
    hal_iomux_init( &map, 1);

    //set direction
    if (map.function == HAL_IOMUX_FUNC_GPIO )
    {
        dir =  (cfgset & GPIO_MODE_MASK) >> GPIO_MODE_SHIFT;
        hal_gpio_pin_set_dir(pin, dir, hal_gpio_pin_get_out_val(pin));
    }
    return 0;
}

uint32_t nuttx_hal_key_get_status(uint8_t number)
{
    uint32_t ret=0;
    for (int i= 0;i < number;i++)
    {
        if (hal_key_read_status(1<<i) == HAL_KEY_EVENT_DOWN)
            ret |= 1<<i;
    }
#ifndef CFG_HW_HAVE_PWR_KEY
    ret &= ~1;
#endif
    return ret;
}

int nuttx_hal_key_open(int checkPwrKey, int (*cb)(uint32_t, uint8_t))
{
    hal_key_open(checkPwrKey, cb);
    return 0;
}


static unsigned int puls_num_last = -1;

static uint16_t period_ticks = 51; //51 //ticks
static uint16_t max_brightness = 255;

int pmu_led_pwm_set(gpio_pinset_t pinset, int on, int brightness )
{
    unsigned int puls_num =0;
    unsigned int space_num = 0;
    uint8_t pin = bes_gpiopin(pinset);
    if (brightness < 0  || brightness > max_brightness)
      return -1;

    gpioinfo("brightness:%d pin:%d\n", brightness, pin);

    puls_num = brightness*period_ticks/max_brightness;
    space_num = period_ticks - puls_num;
    pmu_write(PMU_REG_PWM2_EN, 0x0001);
    switch (pin)
    {
        case HAL_GPIO_PIN_LED1:
            {

                if(puls_num_last == puls_num)
                {
                    return 0;
                }
                else
                {
                    puls_num_last = puls_num;
                }

                if (puls_num == 0)
                {
                    pmu_write(PMU_REG_PWM2_BR_EN, 0x5400); //close led ,pwm disable,pwm clk disable, not gpio
                    pmu_write(PMU_REG_LED_CFG_IO1, 0xce89); // pullup
                    return 0;
                }


                pmu_write(PMU_REG_PWM2_BR_EN, 0x5600); //close pwm en & breath keep pwm clock
                pmu_write(WFRF_REG_2E, puls_num);
                pmu_write(PMU_REG_PWM2_TOGGLE, space_num);
                usleep(1000);
                pmu_write(PMU_REG_PWM2_BR_EN, 0x560c);
                pmu_write(PMU_REG_LED_CFG_IO1, 0xce89);
            }
            break;
        case HAL_GPIO_PIN_LED2:
            {

                if(puls_num_last == puls_num)
                {
                    return 0;
                }
                else
                {
                    puls_num_last = puls_num;
                }

                if (puls_num == 0)
                {

                    pmu_write(PMU_REG_PWMB_BR_EN, 0x5400);
                    pmu_write(PMU_REG_LED_CFG_IO2, 0xce89);
                    return 0;
                }


                pmu_write(PMU_REG_PWMB_BR_EN, 0x5600); //close pwm en & breath keep pwm clock
                pmu_write(WFRF_REG_3B, puls_num);
                pmu_write(PMU_REG_PWMB_TOGGLE, space_num);
                usleep(1000);
                pmu_write(PMU_REG_PWMB_BR_EN, 0x560c);
                pmu_write(PMU_REG_LED_CFG_IO2, 0xce89);
            }
            break;

         default:
            _warn("invalid pmu led pin %d\n", pin);
            break;

    }
    return 0;
}

#endif
