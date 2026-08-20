/***************************************************************************
 *
 * Copyright 2022-2023 BES.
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
#ifndef __CAPSENSOR_SPI_BEST1600_H__
#define __CAPSENSOR_SPI_BEST1600_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_gpio.h"

#define DURATION_HIGH       900
#define DURATION_LOW        600
#define HAL_GPIO_I2C_DELAY(duration)    hal_sys_timer_delay_ns(duration);

struct GPIO_CAPSPI_CONFIG_T {
    enum HAL_GPIO_PIN_T clk;
    enum HAL_GPIO_PIN_T cs;
    enum HAL_GPIO_PIN_T tx;
    enum HAL_GPIO_PIN_T rx;
    uint32_t speed;
    uint8_t isOpen;  // initial value is 0
};

void capsensor_hw_sar_switch_sw_sar_control(uint8_t chnum);
void capsensor_sw_sar_ctrl_baseline_calibrate(uint8_t chnum);

#ifdef __cplusplus
}
#endif

#endif

