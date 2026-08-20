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
#ifndef  __GPIO_PER_TEST__
#define  __GPIO_PER_TEST__

#include "bsp_test.h"

enum GPIO_HIGH_LOW{
    HAL_GPIO_PIN_LOW = 0,
    HAL_GPIO_PIN_HIGH,
};

enum GPIO_COMFIG_T{
    ANALOG_MODE,               /**< Used as a function pin, input and output analog */
    IRQ_MODE,                  /**< Used to trigger interrupt */
    INPUT_PULL_UP,             /**< Input with an internal pull-up resistor - use with devices
                                  that actively drive the signal low - e.g. button connected to ground */
    INPUT_PULL_DOWN,           /**< Input with an internal pull-down resistor - use with devices
                                  that actively drive the signal high - e.g. button connected to a power rail */
    INPUT_HIGH_IMPEDANCE,      /**< Input - must always be driven, either actively or by an external pullup resistor */
    OUTPUT_PUSH_PULL,          /**< Output actively driven high and actively driven low -
                                  must not be connected to other active outputs - e.g. LED output */
    OUTPUT_OPEN_DRAIN_NO_PULL, /**< Output actively driven low but is high-impedance when set high -
                                  can be connected to other open-drain/open-collector outputs.
                                  Needs an external pull-up resistor */
    OUTPUT_OPEN_DRAIN_PULL_UP, /**< Output actively driven low and is pulled high
                                  with an internal resistor when set high -
                                  can be connected to other open-drain/open-collector outputs. */
    OUTPUT_OPEN_DRAIN_AF,      /**< Alternate Function Open Drain Mode. */
    OUTPUT_PUSH_PULL_AF,       /**< Alternate Function Push Pull Mode. */
};

struct GPIO_DEV_T{
    uint8_t             port;   /**< gpio port */
    enum GPIO_COMFIG_T  config; /**< gpio config */
    void                *priv;   /**< priv data */
};

typedef void (*bes_peripheral_gpio_irq_handler_t)(void *arg);

void gpio_beep_test(void);
void irq_key_test(void);
#endif/*__GPIO_PER_TEST__*/