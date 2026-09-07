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
#ifndef __NUTTX_HAL_GPIO_H__
#define __NUTTX_HAL_GPIO_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_iomux.h"

void nuttx_hal_gpio_pin_set(uint8_t pin);
void nuttx_hal_gpio_pin_clr(uint8_t pin);
uint8_t nuttx_hal_gpio_pin_get_val(uint8_t pin);
uint8_t nuttx_hal_gpio_pin_get_out_val(gpio_pinset_t pinset);
uint8_t nuttx_hal_gpio_setup_irq(uint8_t pin, uint8_t irq_enable, uint32_t cfgset, void (*handler)(uint8_t pin));
int nuttx_hal_configgpio(uint8_t pin, uint32_t cfgset);

#ifdef __cplusplus
}
#endif

#endif
