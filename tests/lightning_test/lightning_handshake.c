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
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include "cmsis.h"
#include "string.h"
#include "stdio.h"

//------------------------------------------------------------------------
// Options
//------------------------------------------------------------------------

//#define HARDWARE_UART
//#define MONITOR_UART
//#define VIN_PULLUP
//#define DEBUG_OUTPUT

//------------------------------------------------------------------------
// Defines
//------------------------------------------------------------------------

#define SDQ_PIN                         HAL_GPIO_PIN_P0_1
#define VIN_PIN                         HAL_GPIO_PIN_P1_2
#define UART_RX_PIN                     HAL_GPIO_PIN_P3_2
#define UART_TX_PIN                     HAL_GPIO_PIN_P3_3

#define DEBUG_PIN                       HAL_GPIO_PIN_P1_1

#define UART_ID                         HAL_UART_ID_1

#define FAST_TIMER_CLOCK                6500000

#define FAST_NS_TO_TICKS(n)             ((uint64_t)65 * (n) / 10000)
#define FAST_TICKS_TO_NS(n)             ((uint64_t)10000 * (n) / 65)

#define DELAY_NS(n)                     hal_sys_timer_delay(FAST_NS_TO_TICKS(n))

#ifdef VIN_PULLUP
#define VIN_INIT                        hal_gpio_pin_set_dir(VIN_PIN, HAL_GPIO_DIR_OUT, 1)
#define VIN_TERM                        hal_gpio_pin_set_dir(VIN_PIN, HAL_GPIO_DIR_IN, 0)
#else
#define VIN_INIT
#define VIN_TERM
#endif

#ifdef DEBUG_OUTPUT
#define DEBUG_INIT                      hal_gpio_pin_set_dir(DEBUG_PIN, HAL_GPIO_DIR_OUT, 0)
#define DEBUG_START                     hal_gpio_pin_set(DEBUG_PIN)
#define DEBUG_PULSE                     { hal_gpio_pin_clr(DEBUG_PIN); hal_gpio_pin_set(DEBUG_PIN); }
#define DEBUG_END                       hal_gpio_pin_clr(DEBUG_PIN)
#else
#define DEBUG_INIT
#define DEBUG_START
#define DEBUG_PULSE
#define DEBUG_END
#endif

#define SDQ_TIMEOUT_TICKS               ((uint32_t)FAST_NS_TO_TICKS(50 * 1000))

#ifdef MONITOR_UART
#define UART_TIMEOUT_TICKS              ((uint32_t)FAST_NS_TO_TICKS(1 * 1000 * 1000))
#else
#define UART_TIMEOUT_TICKS              ((uint32_t)FAST_NS_TO_TICKS(5 * 1000 * 1000))
#endif

#define UART_SYMBOL_INTERVAL            (52083 - 300) // unit: ns, baud rate: 19200

#define MAX_RUNTIME_RECV_DATA           30

//------------------------------------------------------------------------
// Types
//------------------------------------------------------------------------

struct TALK_GROUP_T {
    const uint8_t *data;
    uint32_t len;
};

//------------------------------------------------------------------------
// Global variables
//------------------------------------------------------------------------

static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_lightning[] = {
	{SDQ_PIN,       HAL_IOMUX_FUNC_AS_GPIO,     HAL_IOMUX_PIN_VOLTAGE_VIO,  0},
    {VIN_PIN,       HAL_IOMUX_FUNC_AS_GPIO,     HAL_IOMUX_PIN_VOLTAGE_VIO,  0},
    {DEBUG_PIN,     HAL_IOMUX_FUNC_AS_GPIO,     HAL_IOMUX_PIN_VOLTAGE_VIO,  0},
};

static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_hw_uart[] = {
    {UART_RX_PIN,   HAL_IOMUX_FUNC_UART1_RX,    HAL_IOMUX_PIN_VOLTAGE_VIO,  0},
    {UART_TX_PIN,   HAL_IOMUX_FUNC_UART1_TX,    HAL_IOMUX_PIN_VOLTAGE_VIO,  0},
};

static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_gpio_uart[] = {
    {UART_RX_PIN,   HAL_IOMUX_FUNC_AS_GPIO,     HAL_IOMUX_PIN_VOLTAGE_VIO,  0},
    {UART_TX_PIN,   HAL_IOMUX_FUNC_AS_GPIO,     HAL_IOMUX_PIN_VOLTAGE_VIO,  0},
};

static const uint8_t sdq_rx0[] = {
    0x74, 0x00, 0x02, 0x1f, };
static const uint8_t sdq_tx0[] = {
    0x75, 0x11, 0xf0, 0x00, 0x00, 0x00, 0x00, 0xd6, };
static const uint8_t sdq_rx1[] = {
    0x70, 0x00, 0x00, 0x3d, };
static const uint8_t sdq_tx1[] = {
    0x71, 0x93, };
static const uint8_t sdq_rx2[] = {
    0x76, 0x10, };
static const uint8_t sdq_tx2[] = {
    0x77, 0x01, 0x25, 0x01, 0x80, 0xa0, 0x6a, 0x8d, 0x25, 0x26, 0x66, 0x2e, };
static const uint8_t sdq_rx3[] = {
    0x78, 0x0f, };
static const uint8_t sdq_tx3[] = {
    0x79, 0x44, 0x57, 0x48, 0x32, 0x33, 0x38, 0x37, 0x34, 0x57, 0x32, 0x44, 0x46, 0x35, 0x4c, 0x34,
    0x41, 0x39, 0x00, 0xbb, 0x88, 0x0e, };
static const uint8_t sdq_rx4[] = {
    0x7a, 0xb3, };
static const uint8_t sdq_tx4[] = {
    0x7b, 0x43, 0x30, 0x38, 0x32, 0x34, 0x32, 0x36, 0x30, 0x4b, 0x37, 0x4c, 0x44, 0x59, 0x37, 0x51,
    0x41, 0x51, 0x00, 0x30, 0x00, 0xcc, };
static const uint8_t sdq_rx5[] = {
    0x72, 0x71, };
static const uint8_t sdq_tx5[] = {
    0x73, 0x00, 0x00, 0xc0, 0x00, 0x5e, };
static const uint8_t sdq_rx6[] = {
    // 0x84, 0x00, 0x00, 0x05, 0x4d, 0x47, 0x34, 0x48, 0x32, 0x82, };
    // 0x84, 0x00, 0x00, 0x05, 0x4d, 0x47, 0x34, 0x45, 0x32, 0x0b, };
    // 0x84, 0x00, 0x00, 0x05, 0x4d, 0x46, 0x33, 0x35, 0x32, 0x48, };
    0x84, 0x00, 0x00, 0x05, 0x4d, 0x4c, 0x37, 0x48, 0x32, 0xf2, };
static const uint8_t sdq_rx7[] = {
    0x84, 0x01, 0x00, 0x05, 0x31, 0x33, 0x47, 0x33, 0x36, 0xd4, };

static const uint8_t uart_tx0[] = {
    0xff, 0x55, 0x04, 0x00, 0x38, 0x03, 0xe9, 0xd8, };
static const uint8_t uart_rx0[] = {
    0xff, 0x55, 0x06, 0x00, 0x02, 0x03, 0xe9, 0x00, 0x38, 0xd4, };
static const uint8_t uart_tx1[] = {
    0xff, 0x55, 0x55, 0x00, 0x39, 0x03, 0xea, 0x0a, 0x0d, 0x00, 0x00, 0x02, 0x00, 0x06, 0x00, 0x00,
    0x00, 0x0e, 0x00, 0x00, 0x02, 0x00, 0x0a, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40,
    0x00, 0x08, 0x00, 0x02, 0x01, 0x55, 0x43, 0x52, 0x00, 0x00, 0x06, 0x00, 0x02, 0x04, 0x08, 0x00,
    0x00, 0x06, 0x00, 0x02, 0x05, 0x08, 0x00, 0x00, 0x05, 0x00, 0x02, 0x06, 0x57, 0x00, 0x05, 0x00,
    0x02, 0x07, 0x59, 0x00, 0x05, 0x00, 0x02, 0x09, 0x00, 0xb0, 0x07, 0x00, 0x02, 0x0b, 0x00, 0x00,
    0x00, 0x04, 0x05, 0x00, 0x03, 0x0e, 0x01, 0x01, 0x32, };
static const uint8_t uart_rx1[] = {
    0xff, 0x55, 0x35, 0x00, 0x3a, 0x03, 0xea, 0x0a, 0x03, 0x00, 0x00, 0x00, 0x03, 0x00, 0x01, 0x00,
    0x04, 0x00, 0x02, 0x00, 0x01, 0x04, 0x00, 0x02, 0x00, 0x04, 0x04, 0x00, 0x02, 0x00, 0x05, 0x04,
    0x00, 0x02, 0x00, 0x06, 0x04, 0x00, 0x02, 0x00, 0x07, 0x04, 0x00, 0x02, 0x00, 0x09, 0x04, 0x00,
    0x02, 0x00, 0x0b, 0x04, 0x00, 0x03, 0x00, 0x0e, 0x29, };
static const uint8_t uart_tx2[] = {
    0xff, 0x55, 0x05, 0x00, 0x3b, 0x03, 0xeb, 0x00, 0xd2, };
static const uint8_t uart_rx2[] = {
    0xff, 0x55, 0x05, 0x00, 0x3c, 0x03, 0xeb, 0x00, 0xd1, 0xff, 0x55, 0x08, 0x00, 0x46, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x04, 0xad, 0xff, 0x55, 0x04, 0x00, 0x14, 0x00, 0x02, 0xe6, };
static const uint8_t uart_tx3[] = {
    0xff, 0x55, 0x88, 0x00, 0x15, 0x00, 0x02, 0x02, 0x00, 0x00, 0x07, 0x30, 0x82, 0x03, 0xad, 0x06,
    0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x07, 0x02, 0xa0, 0x82, 0x03, 0x9e, 0x30, 0x82,
    0x03, 0x9a, 0x02, 0x01, 0x01, 0x31, 0x00, 0x30, 0x0b, 0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7,
    0x0d, 0x01, 0x07, 0x01, 0xa0, 0x82, 0x03, 0x80, 0x30, 0x82, 0x03, 0x7c, 0x30, 0x82, 0x02, 0x64,
    0xa0, 0x03, 0x02, 0x01, 0x02, 0x02, 0x0f, 0x35, 0x33, 0xaa, 0x10, 0x07, 0x26, 0xaa, 0x06, 0xaa,
    0x00, 0x10, 0xaa, 0x03, 0x42, 0x98, 0x30, 0x0d, 0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d,
    0x01, 0x01, 0x05, 0x05, 0x00, 0x30, 0x81, 0x92, 0x31, 0x0b, 0x30, 0x09, 0x06, 0x03, 0x55, 0x04,
    0x06, 0x13, 0x02, 0x55, 0x53, 0x31, 0x1d, 0x30, 0x1b, 0x06, 0x03, 0x55, 0x04, 0x0a, 0x13, 0x14,
    0x41, 0x70, 0x70, 0x6c, 0x65, 0x20, 0x43, 0x6f, 0x6d, 0x70, 0x75, 0x5f, };
static const uint8_t uart_rx3_9[] = {
    0xff, 0x55, 0x06, 0x00, 0x02, 0x00, 0x02, 0x00, 0x15, 0xe1, };
static const uint8_t uart_tx4[] = {
    0xff, 0x55, 0x88, 0x00, 0x15, 0x00, 0x02, 0x02, 0x00, 0x01, 0x07, 0x74, 0x65, 0x72, 0x2c, 0x20,
    0x49, 0x6e, 0x63, 0x2e, 0x31, 0x2d, 0x30, 0x2b, 0x06, 0x03, 0x55, 0x04, 0x0b, 0x13, 0x24, 0x41,
    0x70, 0x70, 0x6c, 0x65, 0x20, 0x43, 0x6f, 0x6d, 0x70, 0x75, 0x74, 0x65, 0x72, 0x20, 0x43, 0x65,
    0x72, 0x74, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x65, 0x20, 0x41, 0x75, 0x74, 0x68, 0x6f, 0x72,
    0x69, 0x74, 0x79, 0x31, 0x35, 0x30, 0x33, 0x06, 0x03, 0x55, 0x04, 0x03, 0x13, 0x2c, 0x41, 0x70,
    0x70, 0x6c, 0x65, 0x20, 0x69, 0x50, 0x6f, 0x64, 0x20, 0x41, 0x63, 0x63, 0x65, 0x73, 0x73, 0x6f,
    0x72, 0x69, 0x65, 0x73, 0x20, 0x43, 0x65, 0x72, 0x74, 0x69, 0x66, 0x69, 0x63, 0x61, 0x74, 0x65,
    0x20, 0x41, 0x75, 0x74, 0x68, 0x6f, 0x72, 0x69, 0x74, 0x79, 0x30, 0x1e, 0x17, 0x0d, 0x31, 0x30,
    0x30, 0x37, 0x32, 0x36, 0x30, 0x36, 0x32, 0x38, 0x32, 0x35, 0x5a, 0x10, };
static const uint8_t uart_tx5[] = {
    0xff, 0x55, 0x88, 0x00, 0x15, 0x00, 0x02, 0x02, 0x00, 0x02, 0x07, 0x17, 0x0d, 0x31, 0x38, 0x30,
    0x37, 0x32, 0x36, 0x30, 0x36, 0x32, 0x38, 0x32, 0x35, 0x5a, 0x30, 0x81, 0x83, 0x31, 0x0b, 0x30,
    0x09, 0x06, 0x03, 0x55, 0x04, 0x06, 0x13, 0x02, 0x55, 0x53, 0x31, 0x1d, 0x30, 0x1b, 0x06, 0x03,
    0x55, 0x04, 0x0a, 0x13, 0x14, 0x41, 0x70, 0x70, 0x6c, 0x65, 0x20, 0x43, 0x6f, 0x6d, 0x70, 0x75,
    0x74, 0x65, 0x72, 0x2c, 0x20, 0x49, 0x6e, 0x63, 0x2e, 0x31, 0x28, 0x30, 0x26, 0x06, 0x03, 0x55,
    0x04, 0x0b, 0x13, 0x1f, 0x41, 0x70, 0x70, 0x6c, 0x65, 0x20, 0x43, 0x6f, 0x6d, 0x70, 0x75, 0x74,
    0x65, 0x72, 0x20, 0x69, 0x50, 0x6f, 0x64, 0x20, 0x41, 0x63, 0x63, 0x65, 0x73, 0x73, 0x6f, 0x72,
    0x69, 0x65, 0x73, 0x31, 0x2b, 0x30, 0x29, 0x06, 0x03, 0x55, 0x04, 0x03, 0x14, 0x22, 0x49, 0x50,
    0x41, 0x5f, 0x33, 0x35, 0x33, 0x33, 0x41, 0x41, 0x31, 0x30, 0x30, 0x21, };
static const uint8_t uart_tx6[] = {
    0xff, 0x55, 0x88, 0x00, 0x15, 0x00, 0x02, 0x02, 0x00, 0x03, 0x07, 0x37, 0x32, 0x36, 0x41, 0x41,
    0x30, 0x36, 0x41, 0x41, 0x30, 0x30, 0x31, 0x30, 0x41, 0x41, 0x30, 0x33, 0x34, 0x32, 0x39, 0x38,
    0x30, 0x81, 0x9f, 0x30, 0x0d, 0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x01,
    0x05, 0x00, 0x03, 0x81, 0x8d, 0x00, 0x30, 0x81, 0x89, 0x02, 0x81, 0x81, 0x00, 0xcf, 0x3b, 0xf1,
    0x24, 0xb6, 0xb2, 0x57, 0xa4, 0x51, 0x39, 0xa3, 0x40, 0x54, 0xf0, 0x2e, 0x07, 0x88, 0xf1, 0x35,
    0x0a, 0x4a, 0x81, 0x19, 0x7e, 0x26, 0x92, 0xb1, 0x3a, 0x21, 0x5f, 0x4d, 0x28, 0xa8, 0xe4, 0x3f,
    0xef, 0xd9, 0x54, 0x4c, 0xb4, 0x83, 0x93, 0x0a, 0xfe, 0x7c, 0x56, 0x7a, 0xbb, 0x8e, 0x92, 0x25,
    0x44, 0x6e, 0x5f, 0x73, 0x89, 0xfb, 0x64, 0xca, 0x76, 0xb5, 0xba, 0x3f, 0xa0, 0x92, 0xbc, 0xdb,
    0x07, 0xcb, 0xf8, 0x1e, 0xd4, 0x71, 0x39, 0x08, 0xc0, 0xfe, 0x7a, 0x26, };
static const uint8_t uart_tx7[] = {
    0xff, 0x55, 0x88, 0x00, 0x15, 0x00, 0x02, 0x02, 0x00, 0x04, 0x07, 0xea, 0xe3, 0x34, 0x11, 0x7c,
    0x55, 0xe7, 0x94, 0x5a, 0xed, 0xfe, 0xb1, 0x53, 0x3c, 0x6d, 0x83, 0xe5, 0xf7, 0x15, 0x86, 0x3b,
    0x54, 0x85, 0xbb, 0x29, 0x15, 0x74, 0xee, 0x04, 0xb0, 0x2e, 0x59, 0x79, 0xff, 0x25, 0x2a, 0x63,
    0x6a, 0x4b, 0x5d, 0xd6, 0xed, 0xc1, 0x1a, 0xf5, 0x99, 0x8a, 0x15, 0x4f, 0x1d, 0x02, 0x03, 0x01,
    0x00, 0x01, 0xa3, 0x60, 0x30, 0x5e, 0x30, 0x0e, 0x06, 0x03, 0x55, 0x1d, 0x0f, 0x01, 0x01, 0xff,
    0x04, 0x04, 0x03, 0x02, 0x03, 0xb8, 0x30, 0x0c, 0x06, 0x03, 0x55, 0x1d, 0x13, 0x01, 0x01, 0xff,
    0x04, 0x02, 0x30, 0x00, 0x30, 0x1d, 0x06, 0x03, 0x55, 0x1d, 0x0e, 0x04, 0x16, 0x04, 0x14, 0x8d,
    0xb7, 0x96, 0xc2, 0x3b, 0xb6, 0xe9, 0x09, 0x35, 0xf9, 0x3a, 0x6e, 0x06, 0xfc, 0x72, 0x19, 0x41,
    0x7b, 0xbf, 0x90, 0x30, 0x1f, 0x06, 0x03, 0x55, 0x1d, 0x23, 0x04, 0xdd, };
static const uint8_t uart_tx8[] = {
    0xff, 0x55, 0x88, 0x00, 0x15, 0x00, 0x02, 0x02, 0x00, 0x05, 0x07, 0x18, 0x30, 0x16, 0x80, 0x14,
    0xc9, 0xaa, 0x84, 0x6b, 0x06, 0xb8, 0x76, 0xe2, 0x96, 0x4f, 0xe7, 0x27, 0x02, 0xd7, 0x2e, 0x3b,
    0xda, 0xf7, 0xb0, 0x18, 0x30, 0x0d, 0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01,
    0x05, 0x05, 0x00, 0x03, 0x82, 0x01, 0x01, 0x00, 0x94, 0xea, 0x5f, 0x5b, 0x8a, 0xbd, 0x16, 0x34,
    0x4b, 0xfd, 0x11, 0xc7, 0xd1, 0x50, 0x4d, 0x9e, 0xa3, 0x30, 0xce, 0x7e, 0x00, 0xf4, 0x00, 0xb9,
    0x11, 0x5b, 0x2d, 0x75, 0x84, 0xe1, 0x56, 0xde, 0x34, 0x5d, 0xf1, 0x5b, 0x9f, 0x48, 0xe5, 0xfd,
    0x22, 0xb0, 0xd6, 0xfe, 0x6d, 0xde, 0x59, 0xdd, 0x73, 0xbd, 0x82, 0xdb, 0x98, 0xf2, 0x4b, 0xf8,
    0x4c, 0x75, 0x66, 0xd5, 0x2c, 0x94, 0x40, 0xe6, 0x85, 0xc3, 0x08, 0xb0, 0x1f, 0xc6, 0xb1, 0x5d,
    0x5a, 0x46, 0x33, 0x8e, 0x6b, 0x7f, 0xc8, 0x5d, 0xb8, 0x4c, 0x77, 0x6b, };
static const uint8_t uart_tx9[] = {
    0xff, 0x55, 0x88, 0x00, 0x15, 0x00, 0x02, 0x02, 0x00, 0x06, 0x07, 0x24, 0xea, 0x3c, 0x59, 0x18,
    0xcc, 0x7c, 0x0f, 0xc9, 0x30, 0x70, 0x9d, 0xc2, 0xb6, 0xab, 0xee, 0xd4, 0xb1, 0xcf, 0xcb, 0x52,
    0xfe, 0x4e, 0x1d, 0x6a, 0xe4, 0x3e, 0x7e, 0x70, 0x47, 0x57, 0x51, 0x3c, 0xaa, 0xf9, 0xc1, 0x3e,
    0xa0, 0x41, 0xa8, 0x25, 0xbc, 0x92, 0x7b, 0xe9, 0x0b, 0x66, 0x8a, 0x4f, 0x72, 0x13, 0x03, 0x60,
    0x27, 0x6f, 0xad, 0x15, 0xc4, 0x61, 0xd6, 0x13, 0x18, 0x45, 0x43, 0xc1, 0xba, 0xfc, 0xf1, 0x70,
    0x16, 0xcb, 0x40, 0x95, 0x24, 0x43, 0xe7, 0x66, 0xee, 0x73, 0x03, 0xbe, 0xcb, 0x14, 0x59, 0x3d,
    0xc1, 0x8a, 0x96, 0xef, 0x9c, 0xb6, 0xea, 0x98, 0x2b, 0x8d, 0xe2, 0xd2, 0x1d, 0x42, 0xb0, 0x4e,
    0x2b, 0xdd, 0x7f, 0x1e, 0x9f, 0xc0, 0xea, 0xcc, 0x42, 0x5c, 0x76, 0x2f, 0xa0, 0x0e, 0x11, 0xe4,
    0x12, 0xde, 0x88, 0xc5, 0xc3, 0xf6, 0xef, 0x85, 0x3f, 0x7d, 0x5d, 0x07, };
static const uint8_t uart_tx10[] = {
    0xff, 0x55, 0x39, 0x00, 0x15, 0x00, 0x02, 0x02, 0x00, 0x07, 0x07, 0xa4, 0xa8, 0x91, 0x94, 0xdb,
    0x9c, 0xf6, 0x73, 0x57, 0x20, 0xc1, 0x2c, 0x50, 0x3b, 0x53, 0x3b, 0x05, 0x80, 0x63, 0x15, 0x58,
    0x75, 0x5c, 0x6b, 0xff, 0xf1, 0xa2, 0xe9, 0xd2, 0x6f, 0x37, 0x27, 0xed, 0xbc, 0x6a, 0x58, 0x55,
    0xdf, 0xdf, 0xa0, 0x5d, 0x6a, 0x5f, 0xe4, 0x51, 0xa1, 0x00, 0x31, 0x00, 0xdc, };
static const uint8_t uart_rx10[] = {
#if 0
    0xff, 0x55, 0x05, 0x00, 0x16, 0x00, 0x02, 0x00, 0xe3, 0xff, 0x55, 0x19, 0x00, 0x17, 0x00, 0x02,
    0x4e, 0x50, 0x41, 0x2c, 0x13, 0xfd, 0xdf, 0x5a, 0xdd, 0x13, 0xff, 0xe3, 0x96, 0xb4, 0x25, 0x62,
    0x9e, 0x58, 0xfc, 0x0a, 0x01, 0xda, 0xff, 0x55, 0x05, 0x06, 0x04, 0x00, 0x03, 0x01, 0xed, };
#else
    0xff, 0x55, 0x05, 0x00, 0x16, 0x00, 0x02, 0x00, 0xe3, 0xff, 0x55, 0x19, 0x00, 0x17, 0x00, 0x02,
    0x97, 0x9d, 0x5b, 0x1c, 0x35, 0x84, 0x17, 0x0e, 0x5c, 0xd1, 0x74, 0x46, 0xc5, 0x9a, 0x38, 0xdf,
    0xa6, 0x64, 0x97, 0xc0, 0x01, 0x86, 0xff, 0x55, 0x05, 0x06, 0x04, 0x00, 0x03, 0x01, 0xed, };
#endif
static const uint8_t uart_tx11[] = {
    0xff, 0x55, 0x05, 0x06, 0x83, 0x03, 0xec, 0x02, 0x81, };
static const uint8_t uart_rx11[] = {
    0xff, 0x55, 0x06, 0x06, 0x80, 0x03, 0xec, 0x00, 0x83, 0x02, 0xff, 0x55, 0x05, 0x06, 0x04, 0x00,
    0x04, 0x02, 0xeb, };

static const uint8_t uart_runtime_rx0[] = {
    0xff, 0x55, 0x04, 0x00, 0x14, 0x00, 0x05, 0xe3, };
static const uint8_t uart_runtime_tx7[] = {
    0xff, 0x55, 0x39, 0x00, 0x15, 0x00, 0x02, 0x02, 0x00, 0x07, 0x07, };

static const struct TALK_GROUP_T sdq_rx_group[] = {
    { sdq_rx0, ARRAY_SIZE(sdq_rx0), },
    { sdq_rx1, ARRAY_SIZE(sdq_rx1), },
    { sdq_rx2, ARRAY_SIZE(sdq_rx2), },
    { sdq_rx3, ARRAY_SIZE(sdq_rx3), },
    { sdq_rx4, ARRAY_SIZE(sdq_rx4), },
    { sdq_rx5, ARRAY_SIZE(sdq_rx5), },
    { sdq_rx6, ARRAY_SIZE(sdq_rx6), },
    { sdq_rx7, ARRAY_SIZE(sdq_rx7), },
};

static const struct TALK_GROUP_T sdq_tx_group[] = {
    { sdq_tx0, ARRAY_SIZE(sdq_tx0), },
    { sdq_tx1, ARRAY_SIZE(sdq_tx1), },
    { sdq_tx2, ARRAY_SIZE(sdq_tx2), },
    { sdq_tx3, ARRAY_SIZE(sdq_tx3), },
    { sdq_tx4, ARRAY_SIZE(sdq_tx4), },
    { sdq_tx5, ARRAY_SIZE(sdq_tx5), },
};

static const struct TALK_GROUP_T uart_tx_group[] = {
    { uart_tx0, ARRAY_SIZE(uart_tx0), },
    { uart_tx1, ARRAY_SIZE(uart_tx1), },
    { uart_tx2, ARRAY_SIZE(uart_tx2), },
    { uart_tx3, ARRAY_SIZE(uart_tx3), },
    { uart_tx4, ARRAY_SIZE(uart_tx4), },
    { uart_tx5, ARRAY_SIZE(uart_tx5), },
    { uart_tx6, ARRAY_SIZE(uart_tx6), },
    { uart_tx7, ARRAY_SIZE(uart_tx7), },
    { uart_tx8, ARRAY_SIZE(uart_tx8), },
    { uart_tx9, ARRAY_SIZE(uart_tx9), },
    { uart_tx10, ARRAY_SIZE(uart_tx10), },
    { uart_tx11, ARRAY_SIZE(uart_tx11), },
};

static const struct TALK_GROUP_T uart_rx_group[] = {
    { uart_rx0, ARRAY_SIZE(uart_rx0), },
    { uart_rx1, ARRAY_SIZE(uart_rx1), },
    { uart_rx2, ARRAY_SIZE(uart_rx2), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx10, ARRAY_SIZE(uart_rx10), },
    { uart_rx11, ARRAY_SIZE(uart_rx11), },
};

static const struct TALK_GROUP_T uart_runtime_rx_group[] = {
    { uart_runtime_rx0, ARRAY_SIZE(uart_runtime_rx0), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
    { uart_rx3_9, ARRAY_SIZE(uart_rx3_9), },
};

static const struct TALK_GROUP_T uart_runtime_tx_group[] = {
    { uart_tx3, ARRAY_SIZE(uart_tx3), },
    { uart_tx4, ARRAY_SIZE(uart_tx4), },
    { uart_tx5, ARRAY_SIZE(uart_tx5), },
    { uart_tx6, ARRAY_SIZE(uart_tx6), },
    { uart_tx7, ARRAY_SIZE(uart_tx7), },
    { uart_tx8, ARRAY_SIZE(uart_tx8), },
    { uart_tx9, ARRAY_SIZE(uart_tx9), },
    { uart_runtime_tx7, ARRAY_SIZE(uart_runtime_tx7), },
};

static const struct HAL_UART_CFG_T uart_cfg = {
    .parity = HAL_UART_PARITY_NONE,
    .stop = HAL_UART_STOP_BITS_1,
    .data = HAL_UART_DATA_BITS_8,
    .flow = HAL_UART_FLOW_CONTROL_NONE,//HAL_UART_FLOW_CONTROL_RTSCTS,
    .tx_level = HAL_UART_FIFO_LEVEL_1_2,
    .rx_level = HAL_UART_FIFO_LEVEL_1_4,
    .baud = 19200,
    .dma_rx = false,
    .dma_tx = false,
    .dma_rx_stop_on_err = false,
};

static uint8_t runtime_recv_data[MAX_RUNTIME_RECV_DATA];

static uint8_t runtime_stage;

static uint16_t runtime_handshake_cnt;

static union HAL_UART_IRQ_T uart_irq_mask;

//------------------------------------------------------------------------
// Functions
//------------------------------------------------------------------------

static int sdq_read_bit(uint8_t *bit)
{
    uint8_t val;
    uint32_t time;

    time = hal_sys_timer_get();
    while (hal_gpio_pin_get_val(SDQ_PIN) == 1 &&
            hal_sys_timer_get() - time < SDQ_TIMEOUT_TICKS);
    if (hal_gpio_pin_get_val(SDQ_PIN) == 1) {
        // Timeout
        return 1;
    }
    DEBUG_START;
    DELAY_NS(4400);
    DEBUG_PULSE;
    val = hal_gpio_pin_get_val(SDQ_PIN);
    DELAY_NS(3900);
    DEBUG_PULSE;
    if (hal_gpio_pin_get_val(SDQ_PIN) == 1) {
        *bit = val;
        //DELAY_NS(1400);
        DEBUG_END;
        return 0;
    }

    // This might be a reset
    time = hal_sys_timer_get();
    while (hal_gpio_pin_get_val(SDQ_PIN) == 0 &&
            hal_sys_timer_get() - time < FAST_NS_TO_TICKS(7500));
    // Bus has been released
    DEBUG_END;
    if (hal_gpio_pin_get_val(SDQ_PIN) == 1) {
        // A real reset
        return 2;
    } else {
        // Bad signal
        return 3;
    }
}

static int sdq_write_bit(uint8_t bit)
{
    hal_gpio_pin_clr(SDQ_PIN);
    if (bit & 0x01) {
        DELAY_NS(1700);
    } else {
        DELAY_NS(6700);
    }
    hal_gpio_pin_set(SDQ_PIN);
    if (bit & 0x01) {
        DELAY_NS(8000);
    } else {
        DELAY_NS(3000);
    }

    return 0;
}

int sdq_reset_signal(void)
{
    uint32_t lock;

    lock = int_lock();

    hal_gpio_pin_set_dir(SDQ_PIN, HAL_GPIO_DIR_OUT, 0);
    DELAY_NS(13500);
    hal_gpio_pin_set(SDQ_PIN);
    DELAY_NS(3000);
    hal_gpio_pin_set_dir(SDQ_PIN, HAL_GPIO_DIR_IN, 0);

    int_unlock(lock);

    return 0;
}

int sdq_read_byte(uint8_t *byte)
{
    uint8_t val = 0;
    uint8_t bit;
    int ret = 0;
    uint32_t lock;

    lock = int_lock();

    hal_gpio_pin_set_dir(SDQ_PIN, HAL_GPIO_DIR_IN, 0);

    for (int i = 0; i < 8; i++) {
        ret = sdq_read_bit(&bit);
        if (ret) {
            goto _exit;
        }
        val |= ((bit & 0x01) << i);
    }
    *byte = val;

_exit:
    int_unlock(lock);

    return ret;
}

int sdq_write_byte(uint8_t byte)
{
    int ret = 0;
    uint32_t lock;

    lock = int_lock();

    hal_gpio_pin_set_dir(SDQ_PIN, HAL_GPIO_DIR_OUT, 0);

    for (int i = 0; i < 8; i++) {
        ret = sdq_write_bit(byte >> i);
        if (ret) {
            goto _exit;
        }
    }
    DELAY_NS(11700);

_exit:
    hal_gpio_pin_set_dir(SDQ_PIN, HAL_GPIO_DIR_IN, 0);

    int_unlock(lock);

    return 0;
}

static int POSSIBLY_UNUSED uart_hw_init(const struct HAL_UART_CFG_T *cfg)
{
    hal_iomux_init(pinmux_hw_uart, ARRAY_SIZE(pinmux_hw_uart));
    return hal_uart_open(UART_ID, cfg);
}

static int POSSIBLY_UNUSED uart_gpio_init(enum HAL_GPIO_PIN_T rx_pin, enum HAL_GPIO_PIN_T tx_pin)
{
    hal_iomux_init(pinmux_gpio_uart, ARRAY_SIZE(pinmux_gpio_uart));
    hal_gpio_pin_set_dir(rx_pin, HAL_GPIO_DIR_IN, 0);
    hal_gpio_pin_set_dir(tx_pin, HAL_GPIO_DIR_OUT, 1);
    return 0;
}

int uart_init(enum HAL_GPIO_PIN_T rx_pin, enum HAL_GPIO_PIN_T tx_pin)
{
#ifdef HARDWARE_UART
    return uart_hw_init(&uart_cfg);
#else
    return uart_gpio_init(rx_pin, tx_pin);
#endif
}

static int POSSIBLY_UNUSED uart_hw_read_byte(uint8_t *byte)
{
    uint32_t time;
    uint8_t val = 0;
    int ret;

    time = hal_sys_timer_get();

    while (hal_uart_readable(UART_ID) == 0 &&
            hal_sys_timer_get() - time < UART_TIMEOUT_TICKS);
    if (hal_uart_readable(UART_ID)) {
        val = hal_uart_getc(UART_ID);
        *byte = val;
        ret = 0;
    } else {
        ret = 1;
    }

    return ret;
}

static int POSSIBLY_UNUSED uart_gpio_read_byte(enum HAL_GPIO_PIN_T rx_pin, uint8_t *byte)
{
    uint32_t time;
    uint8_t val = 0;
    int ret;
    uint32_t lock;

    time = hal_sys_timer_get();

    lock = int_lock();

    while (hal_gpio_pin_get_val(rx_pin) == 1 &&
            hal_sys_timer_get() - time < UART_TIMEOUT_TICKS);
    if (hal_gpio_pin_get_val(rx_pin) == 0) {
        DEBUG_START;
        // Check start bit
        DELAY_NS(UART_SYMBOL_INTERVAL / 2);
        DEBUG_PULSE;
        if (hal_gpio_pin_get_val(rx_pin) == 1) {
            ret = 2;
            goto _exit;
        }
        for (int i = 0; i < 8; i++) {
            DELAY_NS(UART_SYMBOL_INTERVAL);
            DEBUG_PULSE;
            val |= ((hal_gpio_pin_get_val(rx_pin) & 0x01) << i);
        }
        // Check stop bit
        DELAY_NS(UART_SYMBOL_INTERVAL);
        DEBUG_PULSE;
        if (hal_gpio_pin_get_val(rx_pin) == 0) {
            ret = 3;
            goto _exit;
        }
        *byte = val;
        ret = 0;
    } else {
        ret = 1;
    }

_exit:
    DEBUG_END;
    int_unlock(lock);

    return ret;
}

int uart_read_byte(enum HAL_GPIO_PIN_T rx_pin, uint8_t *byte)
{
#ifdef HARDWARE_UART
    return uart_hw_read_byte(byte);
#else
    return uart_gpio_read_byte(rx_pin, byte);
#endif
}

static int POSSIBLY_UNUSED uart_hw_write_byte(uint8_t byte)
{
    return hal_uart_blocked_putc(UART_ID, byte);
}

static int POSSIBLY_UNUSED uart_gpio_write_byte(enum HAL_GPIO_PIN_T tx_pin, uint8_t byte)
{
    uint32_t lock;

    lock = int_lock();

    // Generate start bit
    hal_gpio_pin_clr(tx_pin);
    DELAY_NS(UART_SYMBOL_INTERVAL);
    // Send data bits
    for (int i = 0; i < 8; i++) {
        if (byte & (1 << i)) {
            hal_gpio_pin_set(tx_pin);
        } else {
            hal_gpio_pin_clr(tx_pin);
        }
        DELAY_NS(UART_SYMBOL_INTERVAL);
    }
    // Generate stop bit
    hal_gpio_pin_set(tx_pin);
    DELAY_NS(UART_SYMBOL_INTERVAL);

    int_unlock(lock);

    return 0;
}

int uart_write_byte(enum HAL_GPIO_PIN_T tx_pin, uint8_t byte)
{
#ifdef HARDWARE_UART
    return uart_hw_write_byte(byte);
#else
    return uart_gpio_write_byte(tx_pin, byte);
#endif
}

static void dump_data(const uint8_t *data, uint32_t len)
{
    int ret;
    char buf[100];

    buf[0] = 0;
    ret = 0;
    for (int i = 0; i < len; i++) {
        ret += format_string(buf + ret, sizeof(buf) - ret, "0x%02x, ", data[i]);
        if ((i + 1) % 16 == 0) {
            //ret += format_string(buf + ret, sizeof(buf) - ret, "\n");
            buf[sizeof(buf) - 1] = 0;
            TRACE(buf);
            ret = 0;
        }
        if (ret + 1 >= sizeof(buf)) {
            TRACE(0,"(dump buffer overflow)");
            buf[sizeof(buf) - 1] = 0;
            break;
        } else {
            buf[ret] = 0;
        }
    }
    TRACE(buf);
}

#ifdef MONITOR_UART
static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_monitor_uart[] = {
	{HAL_GPIO_PIN_P0_4, HAL_IOMUX_FUNC_AS_GPIO,     HAL_IOMUX_PIN_VOLTAGE_VIO,  0},
    {HAL_GPIO_PIN_P0_5, HAL_IOMUX_FUNC_AS_GPIO,     HAL_IOMUX_PIN_VOLTAGE_VIO,  0},
};

#define MAX_MSG_COUNT                   50
#define MAX_MSG_LEN                     160
#define MAX_TIMEOUT_COUNT               300

static uint8_t mon_msg[MAX_MSG_COUNT][MAX_MSG_LEN + 1];

void monitor_uart(void)
{
    int ret;
    uint32_t len;
    int index;
    int i;
    int timeout_cnt;
    enum HAL_GPIO_PIN_T rx_pin;

    TRACE(0,"MONITOR: UART start");

    hal_iomux_init(pinmux_monitor_uart, ARRAY_SIZE(pinmux_monitor_uart));
    hal_gpio_pin_set_dir(HAL_GPIO_PIN_P0_4, HAL_GPIO_DIR_IN, 0);
    hal_gpio_pin_set_dir(HAL_GPIO_PIN_P0_5, HAL_GPIO_DIR_IN, 0);

    timeout_cnt = 0;
    index = 0;
    while (1) {
        len = 0;
        rx_pin = (index & 0x01) ? HAL_GPIO_PIN_P0_5 : HAL_GPIO_PIN_P0_4;
        while (len < MAX_MSG_LEN) {
            ret = uart_gpio_read_byte(rx_pin, &mon_msg[index][len + 1]);
            if (ret) {
                //ASSERT(ret == 1, "MONITOR: UART rx failed: index=%d ret=%d", index, ret);
                if (len > 0) {
                    timeout_cnt = 0;
                    break;
                } else {
                    if (timeout_cnt == MAX_TIMEOUT_COUNT && index > 0) {
                        for (i = 0; i < index; i++) {
                            TRACE(1,"\nlen=%u", mon_msg[i][0]);
                            dump_data(&mon_msg[i][1], mon_msg[i][0]);
                            DELAY_NS(50 * 1000 * 1000);
                        }
                        TRACE(0,"\n================================\n");
                        index = 0;
                        timeout_cnt++;
                    } else if (timeout_cnt < MAX_TIMEOUT_COUNT) {
                        timeout_cnt++;
                    }
                }
            } else {
                len++;
                timeout_cnt = 0;
            }
        }
        if (len == MAX_MSG_LEN) {
            TRACE(2,"MONITOR: UART rx buffer overflow: index=%d len=%u", index, len);
        }
        mon_msg[index][0] = len;
        index++;
        ASSERT(index < MAX_MSG_COUNT, "MONITOR: UART index overflow: index=%d", index);
    }
}
#endif

static void lightning_runtime_recv(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    int ret;
    uint8_t stage;

    ASSERT(dma_error == 0, "LIGHTNING:RUNTIME: UART DMA recv error: %d", dma_error);

    if (runtime_stage >= ARRAY_SIZE(uart_runtime_rx_group)) {
        ASSERT(false, "LIGHTNING:RUNTIME: Recv extra data when previous talk in progress: stage=%d", runtime_stage);
    }

    if (xfer_size != uart_runtime_rx_group[runtime_stage].len ||
            memcmp(runtime_recv_data, uart_runtime_rx_group[runtime_stage].data, xfer_size) != 0) {
        TRACE(2,"\nLIGHTNING:RUNTIME: Unknown UART recv data: stage=%d size=%u", runtime_stage, xfer_size);
        dump_data(runtime_recv_data, xfer_size);
        TRACE(0," ");
    }

    // Avoid error when rx line is pulled down when disconnected
    if (xfer_size > 1) {
        if (runtime_stage == 0) {
            runtime_handshake_cnt++;
            TRACE(1,"\nLIGHTNING:RUNTIME: Handshake start: %u\n", runtime_handshake_cnt);
        }

        stage = runtime_stage;

        runtime_stage++;
        if (runtime_stage >= ARRAY_SIZE(uart_runtime_rx_group)) {
            runtime_stage = 0;
        }

        ret = hal_uart_dma_send(UART_ID, uart_runtime_tx_group[stage].data,
            uart_runtime_tx_group[stage].len, NULL, NULL);
        ASSERT(ret == 0, "LIGHTNING:RUNTIME: UART send failed: stage=%d ret=%d", stage, ret);
    }

    ret = hal_uart_dma_recv_mask(UART_ID, runtime_recv_data, MAX_RUNTIME_RECV_DATA, NULL, NULL, &uart_irq_mask);
    ASSERT(ret == 0, "LIGHTNING:RUNTIME: UART recv failed: stage=%d ret=%d", runtime_stage, ret);
}

static void lightning_runtime_send(uint32_t xfer_size, int dma_error)
{
    uint8_t stage;

    ASSERT(dma_error == 0, "LIGHTNING:RUNTIME: UART DMA send error: %d", dma_error);

    stage = runtime_stage;
    if (stage == 0) {
        TRACE(1,"\nLIGHTNING:RUNTIME: Handshake end: %u\n", runtime_handshake_cnt);
    }
}

static void lightning_runtime_init(void)
{
    int ret;
    struct HAL_UART_CFG_T cfg;

    runtime_stage = 0;

    cfg = uart_cfg;
    cfg.dma_rx = true;
    cfg.dma_tx = true;
    ret = uart_hw_init(&cfg);
    ASSERT(ret == 0, "LIGHTNING:RUNTIME: UART hw init failed: ret=%d", ret);

    hal_uart_irq_set_dma_handler(UART_ID, lightning_runtime_recv, lightning_runtime_send);

    uart_irq_mask.reg = 0;
    uart_irq_mask.BE = 1;
    uart_irq_mask.FE = 1;
    uart_irq_mask.OE = 1;
    uart_irq_mask.PE = 1;
    uart_irq_mask.RT = 1;
    ret = hal_uart_dma_recv_mask(UART_ID, runtime_recv_data, MAX_RUNTIME_RECV_DATA, NULL, NULL, &uart_irq_mask);
    ASSERT(ret == 0, "LIGHTNING:RUNTIME: UART recv failed: ret=%d", ret);

    TRACE(0,"LIGHTNING:RUNTIME: Init done");
}

void lightning_handshake_init(void)
{
    int ret;
    uint8_t data[200];
    uint32_t len;
    int index;
    int i;

    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_2, HAL_CMU_FREQ_208M);
    hal_cmu_timer0_select_fast();
    hal_iomux_init(pinmux_lightning, ARRAY_SIZE(pinmux_lightning));
    VIN_INIT;
    DEBUG_INIT;

#ifdef MONITOR_UART
    monitor_uart();
#endif

    TRACE(0,"LIGHTNING: Start to talk");

    TRACE(0,"LIGHTNING: SDQ start");

    for (index = 0; index < ARRAY_SIZE(sdq_rx_group); index++) {
        len = 0;
        while (len < ARRAY_SIZE(data)) {
            ret = sdq_read_byte(&data[len]);
            if (ret) {
                if (len > 0) {
                    break;
                }
            } else {
                len++;
            }
        }
        if (len == ARRAY_SIZE(data)) {
            TRACE(2,"LIGHTNING: SDQ rx buffer overflow: index=%d len=%u", index, len);
        }
        if (len != sdq_rx_group[index].len || memcmp(data, sdq_rx_group[index].data, len) != 0) {
            TRACE(2,"LIGHTNING: Unknown SDQ rx data: index=%d len=%u", index, len);
            dump_data(data, len);
            if (index != 6) {
                ASSERT(false, "LIGHTNING: SDQ handshake failed");
            }
        }
        if (index < ARRAY_SIZE(sdq_tx_group)) {
            DELAY_NS(90 * 1000);
            for (i = 0; i < sdq_tx_group[index].len; i++) {
                ret = sdq_write_byte(sdq_tx_group[index].data[i]);
                ASSERT(ret == 0, "LIGHTNING: SDQ tx failed: index=%d", index);
            }
        }
        if (index == 1) {
            VIN_TERM;
        }
    }

    TRACE(0,"LIGHTNING: SDQ end");

    TRACE(0,"LIGHTNING: UART start");

    ret = uart_init(UART_RX_PIN, UART_TX_PIN);
    ASSERT(ret == 0, "LIGHTNING: UART open failed");

    for (index = 0; index < ARRAY_SIZE(uart_tx_group); index++) {
        for (i = 0; i < uart_tx_group[index].len; i++) {
            uart_write_byte(UART_TX_PIN, uart_tx_group[index].data[i]);
        }
        len = 0;
        while (len < ARRAY_SIZE(data)) {
            ret = uart_read_byte(UART_RX_PIN, &data[len]);
            if (ret) {
                ASSERT(ret == 1, "LIGHTNING: UART rx failed: index=%d ret=%d", index, ret);
                if (len > 0) {
                    break;
                }
            } else {
                len++;
            }
        }
        if (len == ARRAY_SIZE(data)) {
            TRACE(2,"LIGHTNING: UART rx buffer overflow: index=%d len=%u", index, len);
        }
        if (len != uart_rx_group[index].len || memcmp(data, uart_rx_group[index].data, len) != 0) {
            TRACE(2,"LIGHTNING: Unknown UART rx data: index=%d len=%u", index, len);
            dump_data(data, len);
            ret = 1;
            if (index == 2) {
                if (len != uart_rx_group[index].len) {
                    if (len > uart_rx_group[index].len) {
                        len = uart_rx_group[index].len;
                    }
                    if (memcmp(data, uart_rx_group[index].data, len) == 0) {
                        ret = 0;
                    }
                }
            } else if (index == 10) {
                ret = 0;
            }
            ASSERT(ret == 0, "LIGHTNING: UART handshake failed");
        }
        DELAY_NS(5 * 1000 * 1000);
    }

    TRACE(0,"LIGHTNING: UART end");

    TRACE(0,"LIGHTNING: Done");

    hal_cmu_timer0_select_slow();
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_2, HAL_CMU_FREQ_32K);

    lightning_runtime_init();
}

