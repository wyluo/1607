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

#ifndef __BSP_TEST_H__
#define __BSP_TEST_H__
#include <stdio.h>
#include <string.h>
#include "hal_timer.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include "hal_iomux_best2003.h"
#include "cmsis_os.h"
#include "cmsis_os2.h"

#ifdef __cplusplus
extern "C" {
#endif

#define mdelay(ms) hal_sys_timer_delay(MS_TO_TICKS(ms))

// Test iomux config, can test in a bin
// default config board:BES2600WM MAIN BOARD V1.0

// gpio
#define GPIO_OUTPUT_TEST_GPIO HAL_IOMUX_PIN_P2_2
#define GPIO_INTPUT_TEST_GPIO HAL_IOMUX_PIN_P0_3
#define GPIO_IRQ_TEST_GPIO HAL_IOMUX_PIN_P2_4

#ifndef BEEP_PIN_NUM
#define BEEP_PIN_NUM GPIO_OUTPUT_TEST_GPIO
#endif

#ifndef KEY_ON_NUM
#define KEY_ON_NUM GPIO_INTPUT_TEST_GPIO
#endif

#ifndef KEY_OFF_NUM
#define KEY_OFF_NUM GPIO_IRQ_TEST_GPIO
#endif

// SPIlcd
#define SPILCD_TEST_CS0_GPIO HAL_IOMUX_PIN_P1_1
#define SPILCD_TEST_CLK_GPIO HAL_IOMUX_PIN_P1_0
#define SPILCD_TEST_MOSI_GPIO HAL_IOMUX_PIN_P1_5
#define SPILCD_TEST_MISO_GPIO HAL_IOMUX_PIN_P1_4

// spi0
#define SPI_TEST_CS0_GPIO HAL_IOMUX_PIN_P0_6
#define SPI_TEST_CLK_GPIO HAL_IOMUX_PIN_P2_7
#define SPI_TEST_MOSI_GPIO HAL_IOMUX_PIN_P0_7
#define SPI_TEST_MISO_GPIO HAL_IOMUX_PIN_P3_0
// uart
#define UART_TEST_ID  HAL_UART_ID_1 // uart1 gpio20:rx gpio21:tx
// I2C0
// #define I2C0_TEST_SDA_GPIO HAL_IOMUX_PIN_P0_5
// #define I2C0_TEST_SCL_GPIO HAL_IOMUX_PIN_P0_4

// pwm
#define PWM_TEST_GPIO HAL_IOMUX_PIN_P3_1 // pwm1

// ir
#define IR_TEST_RX HAL_IOMUX_PIN_P3_4
#define IR_TEST_TX HAL_IOMUX_PIN_P3_7

// gpadc

//void bes_peripheral_modules_test(void);

int aht10_test(void);
void gpio_test(void);
void uart_test(void);
void hwtimer_test(void);
void spi_test(void);
void w25q_test(void);
void dma_test(void);
void pwm_test(void);
void pwm_beep_test(void);
void watchdog_test(void);
void i2c_test(void);
void i2c_sim_test(void);

#ifdef __cplusplus
}
#endif

#endif
