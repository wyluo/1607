/***************************************************************************
 *
 * Copyright 2020-2022 BES.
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
#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_aoniomux)
#include "cmsis.h"
#include CHIP_SPECIFIC_HDR(hal_pmu)
#include "hal_chipid.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_memsc.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include "pmu.h"
#include "tgt_hardware.h"
#ifdef I2C_RECOVERY
#include "hal_i2c.h"
#include "string.h"
#endif

#define MEMSC_ID_IOMUX                      HAL_MEMSC_AON_ID_0

#define UART0_VOLTAGE_SEL                   HAL_IOMUX_PIN_VOLTAGE_MEM
#define UART1_VOLTAGE_SEL                   HAL_IOMUX_PIN_VOLTAGE_MEM
#define UART2_VOLTAGE_SEL                   HAL_IOMUX_PIN_VOLTAGE_MEM

#ifdef I2S0_VOLTAGE_VMEM
#define I2S0_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define I2S0_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef I2S1_VOLTAGE_VMEM
#define I2S1_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define I2S1_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef SPDIF0_VOLTAGE_VMEM
#define SPDIF0_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define SPDIF0_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef DIGMIC_VOLTAGE_VMEM
#define DIGMIC_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define DIGMIC_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef SPI_VOLTAGE_VMEM
#define SPI_VOLTAGE_SEL                     HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define SPI_VOLTAGE_SEL                     HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef SPILCD_VOLTAGE_VMEM
#define SPILCD_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define SPILCD_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef PWM0_VOLTAGE_VMEM
#define PWM0_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define PWM0_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef PWM1_VOLTAGE_VMEM
#define PWM1_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define PWM1_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef PWM2_VOLTAGE_VMEM
#define PWM2_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define PWM2_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef PWM3_VOLTAGE_VMEM
#define PWM3_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define PWM3_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef I2C0_VOLTAGE_VMEM
#define I2C0_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define I2C0_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef I2C1_VOLTAGE_VMEM
#define I2C1_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define I2C1_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef I2C2_VOLTAGE_VMEM
#define I2C2_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define I2C2_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef I2C3_VOLTAGE_VMEM
#define I2C3_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define I2C3_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef I2C4_VOLTAGE_VMEM
#define I2C4_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define I2C4_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef I3C0_VOLTAGE_VMEM
#define I3C0_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define I3C0_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef CLKOUT_VOLTAGE_VMEM
#define CLKOUT_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define CLKOUT_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef CLK_REQ_IN_VOLTAGE_VMEM
#define CLK_REQ_IN_VOLTAGE_SEL              HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define CLK_REQ_IN_VOLTAGE_SEL              HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef SDMMC0_VOLTAGE_VMEM
#define SDMMC0_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define SDMMC0_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef SDMMC0_PULLUP_ENABLE
#define SDMMC0_PULLUP_SEL                   HAL_IOMUX_PIN_PULLUP_ENABLE
#else
#define SDMMC0_PULLUP_SEL                   HAL_IOMUX_PIN_NOPULL
#endif

#ifdef SDMMC0_CLEAR_WITH_NOPULL
#define SDMMC0_CLEAR_RES_SEL                HAL_IOMUX_PIN_NOPULL
#else
#define SDMMC0_CLEAR_RES_SEL                HAL_IOMUX_PIN_PULLDOWN_ENABLE
#endif

#ifndef SDMMC0_IOMUX_INDEX
#define SDMMC0_IOMUX_INDEX                  66
#endif

#ifndef I2S0_IOMUX_INDEX
#define I2S0_IOMUX_INDEX                    0
#endif

#ifndef I2S1_IOMUX_INDEX
#define I2S1_IOMUX_INDEX                    0
#endif

#ifndef I2S_MCLK_IOMUX_INDEX
#define I2S_MCLK_IOMUX_INDEX                0
#endif

#ifndef SPDIF0_IOMUX_INDEX
#define SPDIF0_IOMUX_INDEX                  0
#endif

#ifndef DIG_MIC2_CK_IOMUX_INDEX
#define DIG_MIC2_CK_IOMUX_INDEX             0
#endif

#ifndef DIG_MIC3_CK_IOMUX_INDEX
#define DIG_MIC3_CK_IOMUX_INDEX             0
#endif

#ifndef DIG_MIC_CK_IOMUX_PIN
#define DIG_MIC_CK_IOMUX_PIN                HAL_IOMUX_PIN_P8_2
#endif

#ifndef DIG_MIC_CK1_IOMUX_PIN
#define DIG_MIC_CK1_IOMUX_PIN               HAL_IOMUX_PIN_P8_4
#endif

#ifndef DIG_MIC_CK2_IOMUX_PIN
#define DIG_MIC_CK2_IOMUX_PIN               HAL_IOMUX_PIN_P8_6
#endif

#ifndef DIG_MIC_D0_IOMUX_PIN
#define DIG_MIC_D0_IOMUX_PIN                HAL_IOMUX_PIN_P8_3
#endif

#ifndef DIG_MIC_D1_IOMUX_PIN
#define DIG_MIC_D1_IOMUX_PIN                HAL_IOMUX_PIN_P8_5
#endif

#ifndef DIG_MIC_D2_IOMUX_PIN
#define DIG_MIC_D2_IOMUX_PIN                HAL_IOMUX_PIN_P8_7
#endif

#ifndef PWM0_IOMUX_INDEX
#define PWM0_IOMUX_INDEX                    0
#endif

#ifndef PWM1_IOMUX_INDEX
#define PWM1_IOMUX_INDEX                    0
#endif

#ifndef PWM2_IOMUX_INDEX
#define PWM2_IOMUX_INDEX                    0
#endif

#ifndef PWM3_IOMUX_INDEX
#define PWM3_IOMUX_INDEX                    0
#endif

#ifndef I2C0_IOMUX_INDEX
#define I2C0_IOMUX_INDEX                    0
#endif

#ifndef I2C1_IOMUX_INDEX
#define I2C1_IOMUX_INDEX                    0
#endif

#ifndef I2C2_IOMUX_INDEX
#define I2C2_IOMUX_INDEX                    0
#endif

#ifndef I2C3_IOMUX_INDEX
#define I2C3_IOMUX_INDEX                    0
#endif

#ifndef I2C4_IOMUX_INDEX
#define I2C4_IOMUX_INDEX                    0
#endif

#ifndef CLKOUT_IOMUX_INDEX
#define CLKOUT_IOMUX_INDEX                  0
#endif

#ifndef JTAG_IOMUX_INDEX
#define JTAG_IOMUX_INDEX                    0
#endif

#ifndef JTAG_BTHC1_IOMUX_INDEX
#define JTAG_BTHC1_IOMUX_INDEX              0
#endif

#ifndef JTAG_BTHC0_IOMUX_INDEX
#define JTAG_BTHC0_IOMUX_INDEX              0
#endif

#ifndef JTAG_M55C1_IOMUX_INDEX
#define JTAG_M55C1_IOMUX_INDEX              0
#endif

#ifndef JTAG_M55C0_IOMUX_INDEX
#define JTAG_M55C0_IOMUX_INDEX              0
#endif

#ifndef UART0_IOMUX_INDEX
#define UART0_IOMUX_INDEX                   0
#endif

#ifndef UART1_IOMUX_INDEX
#ifdef CHIP_SUBSYS_BTH
#define UART1_IOMUX_INDEX                   30
#else
#define UART1_IOMUX_INDEX                   0
#endif
#endif

#ifndef UART2_IOMUX_INDEX
#define UART2_IOMUX_INDEX                   0
#endif

#ifndef UART1_IOMUX_CTSRTS_INDEX
#define UART1_IOMUX_CTSRTS_INDEX            0
#endif

#ifndef UART2_IOMUX_CTSRTS_INDEX
#define UART2_IOMUX_CTSRTS_INDEX            0
#endif

#ifndef CLK32K_IOMUX_INDEX
#define CLK32K_IOMUX_INDEX                  0
#endif

#ifndef CLK_REQ_IN_IOMUX_INDEX
#define CLK_REQ_IN_IOMUX_INDEX              0
#endif

#ifndef RXON_IOMUX_INDEX
#define RXON_IOMUX_INDEX                    0
#endif

#ifndef TXON_IOMUX_INDEX
#define TXON_IOMUX_INDEX                    0
#endif

#ifndef LCDTE0_IOMUX_INDEX
#define LCDTE0_IOMUX_INDEX                  0
#endif

#ifndef QSPILCD0_IOMUX_INDEX
#define QSPILCD0_IOMUX_INDEX                0
#endif

#ifndef FLASH2_IOMUX_INDEX
#define FLASH2_IOMUX_INDEX                  60
#endif

#ifndef QSPI_IOMUX_INDEX
#define QSPI_IOMUX_INDEX                    60
#endif

#define IOMUX_FUNC_VAL_GPIO                 0

#define IOMUX_ALT_FUNC_NUM                  6

// Other func values: 0 -> gpio, 5 -> bt, 6 -> sdmmc, 7 -> ana_test
static const uint8_t index_to_func_val[IOMUX_ALT_FUNC_NUM] = { 1, 2, 3, 4, 5, 6, };

static const enum HAL_IOMUX_FUNCTION_T pin_func_map[HAL_IOMUX_PIN_NUM][IOMUX_ALT_FUNC_NUM] = {
    // P0_0
    { HAL_IOMUX_FUNC_BTH_UART1_RX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P0_1
    { HAL_IOMUX_FUNC_BTH_UART1_TX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P0_2
    { HAL_IOMUX_FUNC_BTH_UART1_CTS, HAL_IOMUX_FUNC_BTH_UART2_RX, HAL_IOMUX_FUNC_BTH_I2S0_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P0_3
    { HAL_IOMUX_FUNC_BTH_UART1_RTS, HAL_IOMUX_FUNC_BTH_UART2_TX, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P0_4
    { HAL_IOMUX_FUNC_BTH_I2C_M0_SCL, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_BTH_I2S1_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTC_UART_RX, HAL_IOMUX_FUNC_WF_UART_RX, },
    // P0_5
    { HAL_IOMUX_FUNC_BTH_I2C_M0_SDA, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_BTH_I2S0_MCLK_IN, HAL_IOMUX_FUNC_BTC_UART_TX, HAL_IOMUX_FUNC_WF_UART_TX, },
    // P0_6
    { HAL_IOMUX_FUNC_BTH_I2C_M1_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P0_7
    { HAL_IOMUX_FUNC_BTH_I2C_M1_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P1_0
    { HAL_IOMUX_FUNC_BTH_SPI0_CLK, HAL_IOMUX_FUNC_BTH_SPISLV_CLK, HAL_IOMUX_FUNC_BTH_UART1_RX, HAL_IOMUX_FUNC_BTH_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_NONE, },
    // P1_1
    { HAL_IOMUX_FUNC_BTH_SPI0_CS0, HAL_IOMUX_FUNC_BTH_SPISLV_CS, HAL_IOMUX_FUNC_BTH_UART1_TX, HAL_IOMUX_FUNC_BTH_I2C_M1_SDA, HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_NONE, },
    // P1_2
    { HAL_IOMUX_FUNC_BTH_SPI0_DI0, HAL_IOMUX_FUNC_BTH_SPISLV_DIO, HAL_IOMUX_FUNC_BTH_UART1_CTS, HAL_IOMUX_FUNC_BTH_UART2_RX, HAL_IOMUX_FUNC_SYS_UART1_CTS, HAL_IOMUX_FUNC_NONE, },
    // P1_3
    { HAL_IOMUX_FUNC_BTH_SPI0_DIO, HAL_IOMUX_FUNC_BTH_SPISLV_DO, HAL_IOMUX_FUNC_BTH_UART1_RTS, HAL_IOMUX_FUNC_BTH_UART2_TX, HAL_IOMUX_FUNC_SYS_UART1_RTS, HAL_IOMUX_FUNC_NONE, },
    // P1_4
    { HAL_IOMUX_FUNC_PDM0_CK, HAL_IOMUX_FUNC_BTH_I2S0_SCK, HAL_IOMUX_FUNC_CLK_REQ_OUT, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SPI0_DI1, HAL_IOMUX_FUNC_BTH_SPI0_CS2, },
    // P1_5
    { HAL_IOMUX_FUNC_PDM0_D, HAL_IOMUX_FUNC_BTH_I2S0_WS, HAL_IOMUX_FUNC_CLK_REQ_IN, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SPI0_DI2, HAL_IOMUX_FUNC_BTH_SPI0_CS1, },
    // P1_6
    { HAL_IOMUX_FUNC_BTH_DNTC_IN, HAL_IOMUX_FUNC_BTH_I2S0_SDI0, HAL_IOMUX_FUNC_JTAG_TCK, HAL_IOMUX_FUNC_BTH_I2S1_MCLK_IN, HAL_IOMUX_FUNC_BTH_SPI1_CS1, HAL_IOMUX_FUNC_PDM1_D, },
    // P1_7
    { HAL_IOMUX_FUNC_BTH_DNTC_OUT, HAL_IOMUX_FUNC_BTH_I2S0_SDO, HAL_IOMUX_FUNC_JTAG_TMS, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_BTH_SPI1_CS2, HAL_IOMUX_FUNC_PDM2_D, },
    // P2_0
    { HAL_IOMUX_FUNC_BTH_I2C_M4_SCL, HAL_IOMUX_FUNC_JTAG_TMS1, HAL_IOMUX_FUNC_BTH_I2S0_MCLK, HAL_IOMUX_FUNC_BTH_SPI0_CS1, HAL_IOMUX_FUNC_LCD_TE0, HAL_IOMUX_FUNC_NONE, },
    // P2_1
    { HAL_IOMUX_FUNC_BTH_I2C_M4_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_BTH_SPI0_CS2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P2_2
    { HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_JTAG_TCK, HAL_IOMUX_FUNC_BTH_UART0_RX, HAL_IOMUX_FUNC_WF_UART_RX, HAL_IOMUX_FUNC_BTC_UART_RX, HAL_IOMUX_FUNC_NONE, },
    // P2_3
    { HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_JTAG_TMS, HAL_IOMUX_FUNC_BTH_UART0_TX, HAL_IOMUX_FUNC_WF_UART_TX, HAL_IOMUX_FUNC_BTC_UART_TX, HAL_IOMUX_FUNC_NONE, },
    // P2_4
    { HAL_IOMUX_FUNC_BTH_I2C_M2_SCL, HAL_IOMUX_FUNC_BTH_SPI1_CLK, HAL_IOMUX_FUNC_JTAG_TDI, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_SYS_SPI0_CLK, HAL_IOMUX_FUNC_NONE, },
    // P2_5
    { HAL_IOMUX_FUNC_BTH_I2C_M2_SDA, HAL_IOMUX_FUNC_BTH_SPI1_CS0, HAL_IOMUX_FUNC_JTAG_TDO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPI0_CS0, HAL_IOMUX_FUNC_NONE, },
    // P2_6
    { HAL_IOMUX_FUNC_BTH_I2C_M3_SCL, HAL_IOMUX_FUNC_BTH_SPI1_DI0, HAL_IOMUX_FUNC_JTAG_RST, HAL_IOMUX_FUNC_BTH_I3C_M0_SCL, HAL_IOMUX_FUNC_SYS_SPI0_DI0, HAL_IOMUX_FUNC_NONE, },
    // P2_7
    { HAL_IOMUX_FUNC_BTH_I2C_M3_SDA, HAL_IOMUX_FUNC_BTH_SPI1_DIO, HAL_IOMUX_FUNC_JTAG_TCK1, HAL_IOMUX_FUNC_BTH_I3C_M0_SDA, HAL_IOMUX_FUNC_SYS_SPI0_DIO, HAL_IOMUX_FUNC_NONE, },
    // P3_0
    { HAL_IOMUX_FUNC_BTH_I2S1_SCK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_UART1_RX, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P3_1
    { HAL_IOMUX_FUNC_BTH_I2S1_WS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_UART1_TX, HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P3_2
    { HAL_IOMUX_FUNC_BTH_I2S1_SDI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, HAL_IOMUX_FUNC_QSPILCD0_CS0, },
    // P3_3
    { HAL_IOMUX_FUNC_BTH_I2S1_SDO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, HAL_IOMUX_FUNC_QSPILCD0_CLK, },
    // P3_4
    { HAL_IOMUX_FUNC_BTH_PWM0, HAL_IOMUX_FUNC_SYS_UART1_CTS, HAL_IOMUX_FUNC_BTC_UART_WCI_RX, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_BTH_I2C_M0_SCL, HAL_IOMUX_FUNC_QSPILCD0_DIO0, },
    // P3_5
    { HAL_IOMUX_FUNC_BTH_PWM1, HAL_IOMUX_FUNC_SYS_UART1_RTS, HAL_IOMUX_FUNC_BTC_UART_WCI_TX, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_BTH_I2C_M0_SDA, HAL_IOMUX_FUNC_QSPILCD0_DIO1, },
    // P3_6
    { HAL_IOMUX_FUNC_BTH_PWM2, HAL_IOMUX_FUNC_SYS_SPI0_DCN, HAL_IOMUX_FUNC_SYS_I2S0_MCLK_IN, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, HAL_IOMUX_FUNC_BTH_UART2_RX, HAL_IOMUX_FUNC_QSPILCD0_DIO2, },
    // P3_7
    { HAL_IOMUX_FUNC_BTH_PWM3, HAL_IOMUX_FUNC_SYS_SPI1_DCN, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, HAL_IOMUX_FUNC_BTH_UART2_TX, HAL_IOMUX_FUNC_QSPILCD0_DIO3, },
    // P4_0
    { HAL_IOMUX_FUNC_SYS_SPI0_CLK, HAL_IOMUX_FUNC_SYS_I2S0_SCK, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_FUNC_BTH_UART2_RX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_1
    { HAL_IOMUX_FUNC_SYS_SPI0_CS0, HAL_IOMUX_FUNC_SYS_I2S0_WS, HAL_IOMUX_FUNC_SYS_UART2_TX, HAL_IOMUX_FUNC_BTH_UART2_TX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_2
    { HAL_IOMUX_FUNC_SYS_SPI0_DI0, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, HAL_IOMUX_FUNC_SYS_UART2_CTS, HAL_IOMUX_FUNC_BTH_UART2_CTS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_3
    { HAL_IOMUX_FUNC_SYS_SPI0_DIO, HAL_IOMUX_FUNC_SYS_I2S0_SDO, HAL_IOMUX_FUNC_SYS_UART2_RTS, HAL_IOMUX_FUNC_BTH_UART2_RTS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_4
    { HAL_IOMUX_FUNC_SYS_I2S0_SCK, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_FUNC_SYS_SPI0_DI1, HAL_IOMUX_FUNC_BTH_I2S0_SCK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_5
    { HAL_IOMUX_FUNC_SYS_I2S0_WS, HAL_IOMUX_FUNC_SYS_UART2_TX, HAL_IOMUX_FUNC_SYS_SPI0_CS1, HAL_IOMUX_FUNC_BTH_I2S0_WS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_6
    { HAL_IOMUX_FUNC_SYS_I2S0_SDI0, HAL_IOMUX_FUNC_SYS_UART2_CTS, HAL_IOMUX_FUNC_SYS_SPI0_DI2, HAL_IOMUX_FUNC_BTH_I2S0_SDI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_7
    { HAL_IOMUX_FUNC_SYS_I2S0_SDO, HAL_IOMUX_FUNC_SYS_UART2_RTS, HAL_IOMUX_FUNC_SYS_SPI0_CS2, HAL_IOMUX_FUNC_BTH_I2S0_SDO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_0
    { HAL_IOMUX_FUNC_SYS_I2S1_SCK, HAL_IOMUX_FUNC_BTH_I2S1_SCK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_I2C_M2_SCL, HAL_IOMUX_FUNC_NONE, },
    // P5_1
    { HAL_IOMUX_FUNC_SYS_I2S1_WS, HAL_IOMUX_FUNC_BTH_I2S1_WS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_I2C_M2_SDA, HAL_IOMUX_FUNC_NONE, },
    // P5_2
    { HAL_IOMUX_FUNC_SYS_I2S1_SDI0, HAL_IOMUX_FUNC_BTH_I2S1_SDI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_I2C_M3_SCL, HAL_IOMUX_FUNC_NONE, },
    // P5_3
    { HAL_IOMUX_FUNC_SYS_I2S1_SDO, HAL_IOMUX_FUNC_BTH_I2S1_SDO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_I2C_M3_SDA, HAL_IOMUX_FUNC_NONE, },
    // P5_4
    { HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_BTC_UART_RTS, HAL_IOMUX_FUNC_WF_UART_RTS, HAL_IOMUX_FUNC_BTH_I2C_M0_SCL, HAL_IOMUX_FUNC_NONE, },
    // P5_5
    { HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_BTC_UART_CTS, HAL_IOMUX_FUNC_WF_UART_CTS, HAL_IOMUX_FUNC_BTH_I2C_M0_SDA, HAL_IOMUX_FUNC_NONE, },
    // P5_6
    { HAL_IOMUX_FUNC_LCD_PWM, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_I2S0_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_I2C_M1_SCL, HAL_IOMUX_FUNC_BTH_SPDIF0_DI, },
    // P5_7
    { HAL_IOMUX_FUNC_LCD_TE0, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_SYS_I2S1_MCLK_IN, HAL_IOMUX_FUNC_BTH_I2C_M1_SDA, HAL_IOMUX_FUNC_BTH_SPDIF0_DO, },
    // P6_0
    { HAL_IOMUX_FUNC_QSPILCD0_CS0, HAL_IOMUX_FUNC_QSPILCD1_CS0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_1
    { HAL_IOMUX_FUNC_QSPILCD0_CLK, HAL_IOMUX_FUNC_QSPILCD1_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_2
    { HAL_IOMUX_FUNC_QSPILCD0_DIO0, HAL_IOMUX_FUNC_QSPILCD1_DIO0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_3
    { HAL_IOMUX_FUNC_QSPILCD0_DIO1, HAL_IOMUX_FUNC_QSPILCD1_DIO1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_4
    { HAL_IOMUX_FUNC_QSPILCD0_DIO2, HAL_IOMUX_FUNC_QSPILCD1_DIO2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_5
    { HAL_IOMUX_FUNC_QSPILCD0_DIO3, HAL_IOMUX_FUNC_QSPILCD1_DIO3, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_6
    { HAL_IOMUX_FUNC_SYS_SDMMC0_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SDMMC0_CLK, HAL_IOMUX_FUNC_CLK_REQ_OUT, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_7
    { HAL_IOMUX_FUNC_SYS_SDMMC0_CMD, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SDMMC0_CMD, HAL_IOMUX_FUNC_CLK_REQ_IN, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P7_0
    { HAL_IOMUX_FUNC_SYS_SDMMC0_DATA0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SPI0_CLK, HAL_IOMUX_FUNC_NONE, },
    // P7_1
    { HAL_IOMUX_FUNC_SYS_SDMMC0_DATA1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SPI0_CS0, HAL_IOMUX_FUNC_NONE, },
    // P7_2
    { HAL_IOMUX_FUNC_SYS_SDMMC0_DATA2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA2, HAL_IOMUX_FUNC_LCD_TRIG, HAL_IOMUX_FUNC_BTH_SPI0_DI0, HAL_IOMUX_FUNC_NONE, },
    // P7_3
    { HAL_IOMUX_FUNC_SYS_SDMMC0_DATA3, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA3, HAL_IOMUX_FUNC_LCD_VSYNC, HAL_IOMUX_FUNC_BTH_SPI0_DIO, HAL_IOMUX_FUNC_NONE, },
    // P7_4
    { HAL_IOMUX_FUNC_SYS_SDMMC0_DATA4, HAL_IOMUX_FUNC_SYS_SPI1_CLK, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA4, HAL_IOMUX_FUNC_BTH_PWM0, HAL_IOMUX_FUNC_BTH_SPI1_CLK, HAL_IOMUX_FUNC_BTH_I2S0_SCK, },
    // P7_5
    { HAL_IOMUX_FUNC_SYS_SDMMC0_DATA5, HAL_IOMUX_FUNC_SYS_SPI1_CS0, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA5, HAL_IOMUX_FUNC_BTH_PWM1, HAL_IOMUX_FUNC_BTH_SPI1_CS0, HAL_IOMUX_FUNC_BTH_I2S0_WS, },
    // P7_6
    { HAL_IOMUX_FUNC_SYS_SDMMC0_DATA6, HAL_IOMUX_FUNC_SYS_SPI1_DI0, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA6, HAL_IOMUX_FUNC_BTH_PWM2, HAL_IOMUX_FUNC_BTH_SPI1_DI0, HAL_IOMUX_FUNC_BTH_I2S0_SDI0, },
    // P7_7
    { HAL_IOMUX_FUNC_SYS_SDMMC0_DATA7, HAL_IOMUX_FUNC_SYS_SPI1_DIO, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA7, HAL_IOMUX_FUNC_BTH_PWM3, HAL_IOMUX_FUNC_BTH_SPI1_DIO, HAL_IOMUX_FUNC_BTH_I2S0_SDO, },
    // P8_0
    { HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, HAL_IOMUX_FUNC_SYS_I2S0_MCLK, HAL_IOMUX_FUNC_LCD_TRIG, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_1
    { HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_LCD_VSYNC, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_2
    { HAL_IOMUX_FUNC_PDM0_CK, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, HAL_IOMUX_FUNC_SYS_DNTC_IN, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_3
    { HAL_IOMUX_FUNC_PDM0_D, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, HAL_IOMUX_FUNC_SYS_DNTC_OUT, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_4
    { HAL_IOMUX_FUNC_PDM1_CK, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_5
    { HAL_IOMUX_FUNC_PDM1_D, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_6
    { HAL_IOMUX_FUNC_PDM2_CK, HAL_IOMUX_FUNC_SYS_UART1_RTS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_7
    { HAL_IOMUX_FUNC_PDM2_D, HAL_IOMUX_FUNC_SYS_UART1_CTS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_0
    { HAL_IOMUX_FUNC_SYS_SPI1_CLK, HAL_IOMUX_FUNC_SYS_SPISLV_CLK, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, HAL_IOMUX_FUNC_BTH_SPI0_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_1
    { HAL_IOMUX_FUNC_SYS_SPI1_CS0, HAL_IOMUX_FUNC_SYS_SPISLV_CS, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, HAL_IOMUX_FUNC_BTH_SPI0_CS0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_2
    { HAL_IOMUX_FUNC_SYS_SPI1_DI0, HAL_IOMUX_FUNC_SYS_SPISLV_DIO, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, HAL_IOMUX_FUNC_BTH_SPI0_DI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_3
    { HAL_IOMUX_FUNC_SYS_SPI1_DIO, HAL_IOMUX_FUNC_SYS_SPISLV_DO, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, HAL_IOMUX_FUNC_BTH_SPI0_DIO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_4
    { HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_I3C_M0_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SPI1_DI1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_5
    { HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_SYS_I3C_M0_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_BTH_SPI1_DI2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_6
    { HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_SYS_SPI0_CS1, HAL_IOMUX_FUNC_SYS_I2S1_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_7
    { HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_SYS_SPI0_CS2, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_LCD_TE1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P10_0
    { HAL_IOMUX_FUNC_BTH_UART2_RX, HAL_IOMUX_FUNC_SYS_PWM0, HAL_IOMUX_FUNC_WF_UART_RX, HAL_IOMUX_FUNC_BTH_PWM0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPI1_DI2, },
    // P10_1
    { HAL_IOMUX_FUNC_BTH_UART2_TX, HAL_IOMUX_FUNC_SYS_PWM1, HAL_IOMUX_FUNC_WF_UART_TX, HAL_IOMUX_FUNC_BTH_PWM1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPI1_CS2, },
    // P10_2
    { HAL_IOMUX_FUNC_BTH_UART2_CTS, HAL_IOMUX_FUNC_SYS_PWM2, HAL_IOMUX_FUNC_SYS_SPI1_DI1, HAL_IOMUX_FUNC_BTH_PWM2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPI0_DI1, },
    // P10_3
    { HAL_IOMUX_FUNC_BTH_UART2_RTS, HAL_IOMUX_FUNC_SYS_PWM3, HAL_IOMUX_FUNC_SYS_SPI1_CS1, HAL_IOMUX_FUNC_BTH_PWM3, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPI0_CS1, },
    // P10_4
    { HAL_IOMUX_FUNC_BTH_SPI1_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPI1_CS2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P10_5
    { HAL_IOMUX_FUNC_BTH_SPI1_CS0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPI1_DI2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P10_6
    { HAL_IOMUX_FUNC_BTH_SPI1_DI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P10_7
    { HAL_IOMUX_FUNC_BTH_SPI1_DIO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P11_0
    { HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_QSPILCD0_CS0, HAL_IOMUX_FUNC_BTH_SPI0_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P11_1
    { HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_QSPILCD0_CLK, HAL_IOMUX_FUNC_BTH_SPI0_CS2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P11_2
    { HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_QSPILCD0_DIO0, HAL_IOMUX_FUNC_BTH_SPI0_DI2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P11_3
    { HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_QSPILCD0_DIO1, HAL_IOMUX_FUNC_BTH_SPI0_DIO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P11_4
    { HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_QSPILCD0_DIO2, HAL_IOMUX_FUNC_SYS_SPI0_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P11_5
    { HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_QSPILCD0_DIO3, HAL_IOMUX_FUNC_SYS_SPI0_CS2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P11_6
    { HAL_IOMUX_FUNC_CLK_32K_OUT, HAL_IOMUX_FUNC_PU_OSC, HAL_IOMUX_FUNC_SYS_SPI0_DI2, HAL_IOMUX_FUNC_CLK_REQ_OUT, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P11_7
    { HAL_IOMUX_FUNC_CLK_32K_OUT, HAL_IOMUX_FUNC_PU_RC, HAL_IOMUX_FUNC_SYS_SPI0_DIO, HAL_IOMUX_FUNC_CLK_REQ_IN, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
};

static struct AONIOMUX_T * const iomux = (struct AONIOMUX_T *)AON_IOMUX_BASE;

#ifdef ANC_PROD_TEST
#define OPT_TYPE
#else
#define OPT_TYPE                        const
#endif

static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_ck_pin  = (enum HAL_IOMUX_PIN_T)DIG_MIC_CK_IOMUX_PIN;
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_ck1_pin = (enum HAL_IOMUX_PIN_T)DIG_MIC_CK1_IOMUX_PIN;
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_ck2_pin = (enum HAL_IOMUX_PIN_T)DIG_MIC_CK2_IOMUX_PIN;

static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_d0_pin = DIG_MIC_D0_IOMUX_PIN;
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_d1_pin = DIG_MIC_D1_IOMUX_PIN;
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_d2_pin = DIG_MIC_D2_IOMUX_PIN;

// If there is CP, got_memsc should be an array (one entry for one CPU)
#if !defined(ROM_BUILD) && !defined(PROGRAMMER) || defined(IOMUX_LOCK_ENABLE)
BOOT_BSS_LOC
static bool got_memsc;
#endif

BOOT_TEXT_SRAM_LOC
uint32_t iomux_lock(void)
{
#if (defined(ROM_BUILD) || defined(PROGRAMMER)) && !defined(IOMUX_LOCK_ENABLE)
    return 0;
#else
    uint32_t lock;

    lock = int_lock();
    if (!got_memsc) {
        while (hal_memsc_aon_lock(MEMSC_ID_IOMUX) == 0);
        got_memsc = true;
        // lock is bit[0] when INT_LOCK_EXCEPTION=0 (for PRIMASK),
        // and bit[7:0] when INT_LOCK_EXCEPTION=1 (for BASEPRI)
        lock |= (uint32_t)(1 << 31);
    }

    return lock;
#endif
}

BOOT_TEXT_SRAM_LOC
void iomux_unlock(uint32_t lock)
{
#if defined(ROM_BUILD) || defined(PROGRAMMER) && !defined(IOMUX_LOCK_ENABLE)
    return;
#else
    if (lock & (uint32_t)(1 << 31)) {
        lock &= ~(1 << 31);
        got_memsc = false;
        hal_memsc_aon_unlock(MEMSC_ID_IOMUX);
    }
    int_unlock(lock);
#endif
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_default_iodrv(void)
{
    iomux->REG_050 = 0x66666666;
    iomux->REG_054 = 0x66666666;
    iomux->REG_058 = 0x66666666;
    iomux->REG_05C = 0x66666666;
    iomux->REG_060 = 0x66666666;
    iomux->REG_078 = 0x66666666;
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_default_iodb(void)
{
    iomux->REG_028 = 0x0;
    iomux->REG_02C = 0x0;
    iomux->REG_030 = 0x0;

    iomux->REG_03C = 0x15;
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_default_config(void)
{
    enum HAL_IOMUX_PIN_T pin;
    uint32_t idx;
    volatile uint32_t *reg_sel;
    volatile uint32_t *reg_pu;
    volatile uint32_t *reg_pd;
    uint32_t sel_idx;
    uint32_t pu_idx;
    uint32_t pd_idx;

    // Set all unused GPIOs to pull-down by default
    // Set all GPIOs to Max drv by default
    for (pin = HAL_IOMUX_PIN_P0_0; pin < HAL_IOMUX_PIN_NUM; pin++) {
        if (pin < HAL_IOMUX_PIN_P9_0) {
            idx = pin;
            reg_sel = &iomux->REG_004 + idx / 8;
            if (pin < HAL_IOMUX_PIN_P4_0) {
                reg_pu = &iomux->REG_064;
                reg_pd = &iomux->REG_06C;
            } else if (pin < HAL_IOMUX_PIN_P8_0) {
                reg_pu = &iomux->REG_068;
                reg_pd = &iomux->REG_070;
            } else {
                reg_pu = &iomux->REG_080;
                reg_pd = &iomux->REG_084;
            }
            sel_idx = (idx % 8) * 4;
            pu_idx = idx % 32;
            pd_idx = idx % 32;
        } else if (pin < HAL_IOMUX_PIN_P10_0) {
            idx = pin - HAL_IOMUX_PIN_P9_0;
            reg_sel = &iomux->REG_04C;
            reg_pu = &iomux->REG_080;
            reg_pd = &iomux->REG_084;
            sel_idx = idx * 4;
            pu_idx = idx + 8;
            pd_idx = idx + 8;
        } else if (pin < HAL_IOMUX_PIN_P11_0) {
            idx = pin - HAL_IOMUX_PIN_P10_0;
            reg_sel = &iomux->REG_074;
            reg_pu = &iomux->REG_080;
            reg_pd = &iomux->REG_084;
            sel_idx = idx * 4;
            pu_idx = idx + 16;
            pd_idx = idx + 16;
        } else {
            idx = pin - HAL_IOMUX_PIN_P11_0;
            reg_sel = &iomux->REG_07C;
            reg_pu = &iomux->REG_080;
            reg_pd = &iomux->REG_084;
            sel_idx = idx * 4;
            pu_idx = idx + 24;
            pd_idx = idx + 24;
        }
        if (((*reg_sel & (0xF << sel_idx)) >> sel_idx) == 0xF) {
            *reg_pu &= ~(1 << pu_idx);
            *reg_pd |= (1 << pd_idx);
        }
    }

    hal_iomux_set_default_iodb();

    hal_iomux_set_default_iodrv();

    hal_iomux_ispi_access_init();

#ifdef CLKOUT_PU_OSC
    hal_iomux_set_pu_osc();
#endif

#ifdef CLKOUT_PU_RC
    hal_iomux_set_pu_rc();
#endif

    hal_pmu_rf_tst_buf_disable();

    __DSB();
}

uint32_t hal_iomux_check(const struct HAL_IOMUX_PIN_FUNCTION_MAP *map, uint32_t count)
{
    uint32_t i;
    for (i = 0; i < count; ++i) {
    }
    return 0;
}

uint32_t hal_iomux_init(const struct HAL_IOMUX_PIN_FUNCTION_MAP *map, uint32_t count)
{
    uint32_t i;
    uint32_t ret;
    uint32_t lock;

    ret = 0;

    lock = iomux_lock();

    for (i = 0; i < count; ++i) {
        ret = hal_iomux_set_function(map[i].pin, map[i].function, HAL_IOMUX_OP_CLEAN_OTHER_FUNC_BIT);
        if (ret) {
            ret = (i << 8) + 1;
            goto _exit;
        }
        ret = hal_iomux_set_io_voltage_domains(map[i].pin, map[i].volt);
        if (ret) {
            ret = (i << 8) + 2;
            goto _exit;
        }
        ret = hal_iomux_set_io_pull_select(map[i].pin, map[i].pull_sel);
        if (ret) {
            ret = (i << 8) + 3;
            goto _exit;
        }
    }

_exit:
    iomux_unlock(lock);

    return ret;
}

#ifdef ANC_PROD_TEST
void hal_iomux_set_dig_mic_clock_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P1_4 || pin == HAL_IOMUX_PIN_P8_2) {
        digmic_ck_pin = pin;
    } else if (pin == HAL_IOMUX_PIN_P8_4) {
        digmic_ck1_pin = pin;
    } else if (pin == HAL_IOMUX_PIN_P8_6) {
        digmic_ck2_pin = pin;
    } else if (pin == 0xff) {
        digmic_ck_pin  = HAL_IOMUX_PIN_P8_2;
        digmic_ck1_pin = HAL_IOMUX_PIN_P8_4;
        digmic_ck2_pin = HAL_IOMUX_PIN_P8_6;
    }
}

void hal_iomux_set_dig_mic_data0_pin(enum HAL_IOMUX_PIN_T pin)
{
}

void hal_iomux_set_dig_mic_data1_pin(enum HAL_IOMUX_PIN_T pin)
{
}

void hal_iomux_set_dig_mic_data2_pin(enum HAL_IOMUX_PIN_T pin)
{
}
#endif

uint32_t hal_iomux_set_function(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_FUNCTION_T func, enum HAL_IOMUX_OP_TYPE_T type)
{
    int i;
    uint8_t val;
    uint32_t idx;
    __IO uint32_t *reg_sel;
    uint32_t sel_idx;

    if (pin >= HAL_IOMUX_PIN_LED_NUM) {
        return 1;
    }
    if (func >= HAL_IOMUX_FUNC_END) {
        return 2;
    }

    if (pin == HAL_IOMUX_PIN_P2_2 || pin == HAL_IOMUX_PIN_P2_3) {
        if (func ==  HAL_IOMUX_FUNC_I2C_SCL || func == HAL_IOMUX_FUNC_I2C_SDA) {
            // Enable analog I2C slave
            iomux->REG_048 &= ~IOMUX_AON_GPIO_I2C_MODE;
            // Set mcu GPIO func
            iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P022_SEL_MASK | IOMUX_AON_GPIO_P023_SEL_MASK)) |
                IOMUX_AON_GPIO_P022_SEL(IOMUX_FUNC_VAL_GPIO) | IOMUX_AON_GPIO_P023_SEL(IOMUX_FUNC_VAL_GPIO);
            return 0;
        } else {
            iomux->REG_048 |= IOMUX_AON_GPIO_I2C_MODE;
            // Continue to set the alt func
        }
    } else if ((HAL_IOMUX_PIN_LED1 <= pin) && (pin < HAL_IOMUX_PIN_LED_NUM)) {
        ASSERT(func == HAL_IOMUX_FUNC_GPIO, "Bad func=%d for IOMUX pin=%d", func, pin);
        return 0;
    }

    if (pin >= ARRAY_SIZE(pin_func_map)) {
        return 0;
    }

    if (func == HAL_IOMUX_FUNC_GPIO) {
        val = IOMUX_FUNC_VAL_GPIO;
    } else {
        for (i = 0; i < IOMUX_ALT_FUNC_NUM; i++) {
            if (pin_func_map[pin][i] == func) {
                break;
            }
        }

        if (i == IOMUX_ALT_FUNC_NUM) {
            return 3;
        }
        val = index_to_func_val[i];
    }

    if (pin < HAL_IOMUX_PIN_P9_0) {
        idx = pin;
        reg_sel = &iomux->REG_004 + idx / 8;
        sel_idx = (idx % 8) * 4;
    } else if (pin < HAL_IOMUX_PIN_P10_0) {
        idx = pin - HAL_IOMUX_PIN_P9_0;
        reg_sel = &iomux->REG_04C;
        sel_idx = idx * 4;
    } else if (pin < HAL_IOMUX_PIN_P11_0) {
        idx = pin - HAL_IOMUX_PIN_P10_0;
        reg_sel = &iomux->REG_074;
        sel_idx = idx * 4;
    } else {
        idx = pin - HAL_IOMUX_PIN_P11_0;
        reg_sel = &iomux->REG_07C;
        sel_idx = idx * 4;
    }

    *reg_sel = (*reg_sel & ~(0xF << sel_idx)) | (val << sel_idx);

    return 0;
}

enum HAL_IOMUX_FUNCTION_T hal_iomux_get_function(enum HAL_IOMUX_PIN_T pin)
{
    return HAL_IOMUX_FUNC_NONE;
}

uint32_t hal_iomux_set_io_voltage_domains(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt)
{
    if (pin >= HAL_IOMUX_PIN_LED_NUM) {
        return 1;
    }

#ifdef PMU_HAS_LED_PIN
    if ((HAL_IOMUX_PIN_LED1 <= pin) && (pin < HAL_IOMUX_PIN_LED_NUM)) {
        pmu_led_set_voltage_domains(pin, volt);
    }
#endif

    return 0;
}

uint32_t hal_iomux_set_io_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel)
{
    volatile uint32_t *reg_pu;
    volatile uint32_t *reg_pd;
    uint32_t pu_idx;
    uint32_t pd_idx;
    uint32_t idx;

    if (pin >= HAL_IOMUX_PIN_PMU_NUM) {
        return 1;
    }

    if (pin < HAL_IOMUX_PIN_LED1) {
        idx = pin;
        if (pin < HAL_IOMUX_PIN_P4_0) {
            reg_pu = &iomux->REG_064;
            reg_pd = &iomux->REG_06C;
        } else if (pin < HAL_IOMUX_PIN_P8_0) {
            reg_pu = &iomux->REG_068;
            reg_pd = &iomux->REG_070;
        } else {
            reg_pu = &iomux->REG_080;
            reg_pd = &iomux->REG_084;
        }
        pu_idx = idx % 32;
        pd_idx = idx % 32;

        if (pull_sel == HAL_IOMUX_PIN_PULLUP_ENABLE) {
            *reg_pd &= ~(1 << pd_idx);
            *reg_pu |= (1 << pu_idx);
        } else if (pull_sel == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
            *reg_pu &= ~(1 << pu_idx);
            *reg_pd |= (1 << pd_idx);
        } else {
            *reg_pu &= ~(1 << pu_idx);
            *reg_pd &= ~(1 << pd_idx);
        }
#ifdef PMU_HAS_LED_PIN
    } else if ((HAL_IOMUX_PIN_LED1 <= pin) && (pin < HAL_IOMUX_PIN_LED_NUM)) {
        pmu_led_set_pull_select(pin, pull_sel);
#endif
#ifdef PMU_HAS_GPIO_PIN
    } else if ((HAL_IOMUX_PIN_PMU_P0_0 <= pin) && (pin < HAL_IOMUX_PIN_PMU_NUM)) {
        pmu_gpio_set_io_pull_select(pin, pull_sel);
#endif
    }

    return 0;
}

uint32_t hal_iomux_set_io_drv(enum HAL_IOMUX_PIN_T pin, uint32_t val)
{
    volatile uint32_t *reg_drv;
    uint32_t drv_idx;

    if (pin >= HAL_IOMUX_PIN_PMU_NUM || (pin >= HAL_IOMUX_PIN_NUM && pin <= HAL_IOMUX_PIN_LED_NUM)) {
        return 1;
    }

#ifdef PMU_HAS_GPIO_PIN
    if (pin >= HAL_IOMUX_PIN_PMU_P0_0) {
        return pmu_gpio_set_io_drv(pin, val);
    }
#endif

    if (val > 0xF) {
        return 2;
    }

    if (pin < HAL_IOMUX_PIN_P10_0) {
        reg_drv = &iomux->REG_050 + pin / 16;
    } else {
        reg_drv = &iomux->REG_078;
    }
    drv_idx = (pin % 16) / 2 * 4;
    *reg_drv = (*reg_drv & ~(0xF << drv_idx)) | (val << drv_idx);

    return 0;
}

void hal_iomux_set_uart0_voltage(enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt)
{
}

void hal_iomux_set_uart1_voltage(enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt)
{
}

bool hal_iomux_uart0_connected(void)
{
    uint32_t reg_048, reg_00c, reg_064, reg_06c;
    uint32_t mask;
    int val;

    // Save current iomux settings
    reg_048 = iomux->REG_048;
    reg_00c = iomux->REG_00C;
    reg_064 = iomux->REG_064;
    reg_06c = iomux->REG_06C;

    // Disable analog I2C slave & master
    iomux->REG_048 |= IOMUX_AON_GPIO_I2C_MODE | IOMUX_AON_I2C0_M_SEL_GPIO;
    // Set uart0-rx as gpio
    iomux->REG_00C = SET_BITFIELD(iomux->REG_00C, IOMUX_AON_GPIO_P022_SEL, IOMUX_FUNC_VAL_GPIO);

    mask = (1 << HAL_IOMUX_PIN_P2_2);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Setup pulldown
    iomux->REG_06C |= mask;

    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)HAL_IOMUX_PIN_P2_2, HAL_GPIO_DIR_IN, 0);

    hal_sys_timer_delay(MS_TO_TICKS(2));

    val = hal_gpio_pin_get_val((enum HAL_GPIO_PIN_T)HAL_IOMUX_PIN_P2_2);

    // Restore iomux settings
    iomux->REG_06C = reg_06c;
    iomux->REG_064 = reg_064;
    iomux->REG_00C = reg_00c;
    iomux->REG_048 = reg_048;

    hal_sys_timer_delay(MS_TO_TICKS(2));

    return !!val;
}

bool hal_iomux_uart1_sys_connected(void)
{
    uint32_t reg_018, reg_068, reg_070;
    uint32_t mask;
    int val;
    uint32_t rx_idx;

    // Save current iomux settings
    reg_018 = iomux->REG_018;
    reg_068 = iomux->REG_068;
    reg_070 = iomux->REG_070;

    // Set uart1-rx as gpio
    iomux->REG_018 = SET_BITFIELD(iomux->REG_018, IOMUX_AON_GPIO_P054_SEL, IOMUX_FUNC_VAL_GPIO);

    rx_idx = HAL_IOMUX_PIN_P5_4 - HAL_IOMUX_PIN_P4_0;
    mask = (1 << rx_idx);
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Setup pulldown
    iomux->REG_070 |= mask;

    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)HAL_IOMUX_PIN_P5_4, HAL_GPIO_DIR_IN, 0);

    hal_sys_timer_delay(MS_TO_TICKS(2));

    val = hal_gpio_pin_get_val((enum HAL_GPIO_PIN_T)HAL_IOMUX_PIN_P5_4);

    // Restore iomux settings
    iomux->REG_070 = reg_070;
    iomux->REG_068 = reg_068;
    iomux->REG_018 = reg_018;

    hal_sys_timer_delay(MS_TO_TICKS(2));

    return !!val;
}

bool hal_iomux_uart1_connected(void)
{
#if !defined(CHIP_SUBSYS_BTH)
    return hal_iomux_uart1_sys_connected();
#endif
    return false;
}

static void hal_iomux_set_uart0_common(uint8_t func)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();

    // Disable analog I2C slave & master
    iomux->REG_048 |= IOMUX_AON_GPIO_I2C_MODE | IOMUX_AON_I2C0_M_SEL_GPIO;
    // Set uart0 func
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P022_SEL_MASK | IOMUX_AON_GPIO_P023_SEL_MASK)) |
        IOMUX_AON_GPIO_P022_SEL(func) | IOMUX_AON_GPIO_P023_SEL(func);

    mask = (1 << HAL_IOMUX_PIN_P2_2) | (1 << HAL_IOMUX_PIN_P2_3);
    // Setup pullup
    iomux->REG_064 = (iomux->REG_064 & ~(1 << HAL_IOMUX_PIN_P2_3)) |
        (1 << HAL_IOMUX_PIN_P2_2);
    // Clear pulldown
    iomux->REG_06C &= ~mask;

    iomux_unlock(lock);
}

void hal_iomux_set_sys_uart0(void)
{
#if ((UART0_IOMUX_INDEX == 96) && !defined(CHIP_SUBSYS_BTH)) || \
    ((UART2_IOMUX_INDEX == 96) && defined(CHIP_SUBSYS_BTH) && defined(BTH_USE_SYS_PERIPH))
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P9_6, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P9_7, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif ((UART0_IOMUX_INDEX == 32) && !defined(CHIP_SUBSYS_BTH)) || \
    ((UART2_IOMUX_INDEX == 32) && defined(CHIP_SUBSYS_BTH) && defined(BTH_USE_SYS_PERIPH))
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_SYS_UART0_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_SYS_UART0_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    hal_iomux_set_uart0_common(1);
#endif
}

void hal_iomux_set_bth_uart0(void)
{
#if (UART0_IOMUX_INDEX == 4)
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P004_SEL_MASK | IOMUX_AON_GPIO_P005_SEL_MASK)) |
        IOMUX_AON_GPIO_P004_SEL(7) | IOMUX_AON_GPIO_P005_SEL(7);
    // Setup pullup
    iomux->REG_064 = (iomux->REG_064 & ~(1 << HAL_IOMUX_PIN_P0_5)) | (1 << HAL_IOMUX_PIN_P0_4);
    // Clear pulldown
    iomux->REG_06C &= ~((1 << HAL_IOMUX_PIN_P0_5) | (1 << HAL_IOMUX_PIN_P0_4));
#else
    hal_iomux_set_uart0_common(3);
#endif
}

void hal_iomux_set_wifi_uart0(void)
{
#if (UART0_IOMUX_INDEX == 4)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P0_4,  HAL_IOMUX_FUNC_WF_UART_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_5,  HAL_IOMUX_FUNC_WF_UART_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART0_IOMUX_INDEX == 100)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P10_0, HAL_IOMUX_FUNC_WF_UART_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P10_1, HAL_IOMUX_FUNC_WF_UART_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    hal_iomux_set_uart0_common(4);
#endif
}

void hal_iomux_set_btc_uart0(void)
{
#if (UART0_IOMUX_INDEX == 4)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_BTC_UART_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_BTC_UART_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    hal_iomux_set_uart0_common(5);
#endif
}

void hal_iomux_set_uart0(void)
{
#ifdef CHIP_SUBSYS_WIFI
    hal_iomux_set_wifi_uart0();
#elif defined(CHIP_SUBSYS_BTH)
    hal_iomux_set_bth_uart0();
#else
    hal_iomux_set_sys_uart0();
#endif
}

void hal_iomux_set_sys_uart1(void)
{
#if (UART1_IOMUX_INDEX == 10)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_SYS_UART1_RX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_SYS_UART1_TX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART1_IOMUX_INDEX == 30)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P3_0, HAL_IOMUX_FUNC_SYS_UART1_RX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_1, HAL_IOMUX_FUNC_SYS_UART1_TX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    uint32_t lock;
    uint32_t mask;
    uint32_t rx_idx;
    uint32_t tx_idx;

    lock = iomux_lock();

    // Set uart1 func
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P054_SEL_MASK | IOMUX_AON_GPIO_P055_SEL_MASK)) |
        IOMUX_AON_GPIO_P054_SEL(1) | IOMUX_AON_GPIO_P055_SEL(1);

    rx_idx = HAL_IOMUX_PIN_P5_4 - HAL_IOMUX_PIN_P4_0;
    tx_idx = HAL_IOMUX_PIN_P5_5 - HAL_IOMUX_PIN_P4_0;
    mask = (1 << rx_idx) | (1 << tx_idx);
    // Setup pullup
    iomux->REG_068 = (iomux->REG_068 & ~(1 << tx_idx)) | (1 << rx_idx);
    // Clear pulldown
    iomux->REG_070 &= ~mask;

    iomux_unlock(lock);
#endif
}

void hal_iomux_set_bth_uart1(void)
{
#if (UART1_IOMUX_INDEX == 10)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_BTH_UART1_RX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_BTH_UART1_TX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    uint32_t lock;
    uint32_t mask;

    lock = iomux_lock();

#if (UART1_IOMUX_INDEX == 30)
    // Set uart1 func
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P030_SEL_MASK | IOMUX_AON_GPIO_P031_SEL_MASK)) |
        IOMUX_AON_GPIO_P030_SEL(3) | IOMUX_AON_GPIO_P031_SEL(3);

    mask = (1 << HAL_IOMUX_PIN_P3_0) | (1 << HAL_IOMUX_PIN_P3_1);
    // Setup pullup
    iomux->REG_064 = (iomux->REG_064 & ~(1 << HAL_IOMUX_PIN_P3_1)) |
        (1 << HAL_IOMUX_PIN_P3_0);
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#else
    // Set uart1 func
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P000_SEL_MASK | IOMUX_AON_GPIO_P001_SEL_MASK)) |
        IOMUX_AON_GPIO_P000_SEL(1) | IOMUX_AON_GPIO_P001_SEL(1);

    mask = (1 << HAL_IOMUX_PIN_P0_0) | (1 << HAL_IOMUX_PIN_P0_1);
    // Setup pullup
    iomux->REG_064 = (iomux->REG_064 & ~(1 << HAL_IOMUX_PIN_P0_1)) |
        (1 << HAL_IOMUX_PIN_P0_0);
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#endif

    iomux_unlock(lock);
#endif
}

void hal_iomux_set_uart1(void)
{
#if defined(CHIP_SUBSYS_BTH)
    hal_iomux_set_bth_uart1();
#else
    hal_iomux_set_sys_uart1();
#endif
}

void hal_iomux_set_sys_uart2(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART2_IOMUX_INDEX == 44)
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_SYS_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_SYS_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_SYS_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_SYS_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_bth_uart2(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART2_IOMUX_INDEX == 40)
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_BTH_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_BTH_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART2_IOMUX_INDEX == 2)
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_BTH_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_BTH_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART2_IOMUX_INDEX == 36)
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_BTH_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_BTH_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART2_IOMUX_INDEX == 100)
        {HAL_IOMUX_PIN_P10_0, HAL_IOMUX_FUNC_BTH_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P10_1, HAL_IOMUX_FUNC_BTH_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_BTH_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_BTH_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_uart2(void)
{
#if defined(CHIP_SUBSYS_BTH)
    hal_iomux_set_bth_uart2();
#else
    hal_iomux_set_sys_uart2();
#endif
}

void hal_iomux_set_sys_uart1_ctsrts(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART1_IOMUX_CTSRTS_INDEX == 12)
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_SYS_UART1_CTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_SYS_UART1_RTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART1_IOMUX_CTSRTS_INDEX == 34)
        {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_SYS_UART1_CTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_SYS_UART1_RTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P8_6, HAL_IOMUX_FUNC_SYS_UART1_RTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P8_7, HAL_IOMUX_FUNC_SYS_UART1_CTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_bth_uart1_ctsrts(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART1_IOMUX_CTSRTS_INDEX == 12)
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_SYS_UART1_CTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_SYS_UART1_RTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_SYS_UART1_CTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_SYS_UART1_RTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_uart1_ctsrts(void)
{
#if defined(CHIP_SUBSYS_BTH)
    hal_iomux_set_bth_uart1_ctsrts();
#else
    hal_iomux_set_sys_uart1_ctsrts();
#endif
}

void hal_iomux_set_sys_uart2_ctsrts(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART2_IOMUX_CTSRTS_INDEX == 42)
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_UART2_CTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_UART2_RTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_SYS_UART2_CTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_SYS_UART2_RTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_bth_uart2_ctsrts(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART2_IOMUX_CTSRTS_INDEX == 42)
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_UART2_CTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_UART2_RTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P10_2, HAL_IOMUX_FUNC_SYS_UART2_CTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P10_3, HAL_IOMUX_FUNC_SYS_UART2_RTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_uart2_ctsrts(void)
{
#if defined(CHIP_SUBSYS_BTH)
    hal_iomux_set_bth_uart2_ctsrts();
#else
    hal_iomux_set_sys_uart2_ctsrts();
#endif
}

void hal_iomux_set_sys_sci()
{
    uint32_t mask;
    uint32_t val;
    uint32_t lock;

    lock = iomux_lock();

    mask = IOMUX_AON_GPIO_P104_SEL_MASK | IOMUX_AON_GPIO_P105_SEL_MASK | IOMUX_AON_GPIO_P106_SEL_MASK;
    val = IOMUX_AON_GPIO_P104_SEL(2) | IOMUX_AON_GPIO_P105_SEL(2) | IOMUX_AON_GPIO_P106_SEL(2);
    iomux->REG_074 = (iomux->REG_074 & ~mask) | val;

    mask = (1 << (HAL_IOMUX_PIN_P10_4 - HAL_IOMUX_PIN_P8_0)) | (1 << (HAL_IOMUX_PIN_P10_5 - HAL_IOMUX_PIN_P8_0)) | (1 << (HAL_IOMUX_PIN_P10_6 - HAL_IOMUX_PIN_P8_0));
    // Clear pullup
    iomux->REG_080 &= ~mask;
    // Clear pulldown
    iomux->REG_084 &= ~mask;
    // Pullup SCI IO
    iomux->REG_080 |= (1 << (HAL_IOMUX_PIN_P10_6 - HAL_IOMUX_PIN_P8_0));

    iomux_unlock(lock);
}

void hal_iomux_set_sci(void)
{
    hal_iomux_set_sys_sci();
}

void hal_iomux_set_analog_i2c(void)
{
#if !(defined(JTAG_ENABLE) && (JTAG_IOMUX_INDEX == 22))
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 0))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = HAL_IOMUX_PIN_P2_2;
    cfg.sda = HAL_IOMUX_PIN_P2_3;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    // Disable analog I2C master
    iomux->REG_048 |= IOMUX_AON_I2C0_M_SEL_GPIO;
    // Set mcu GPIO func
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P022_SEL_MASK | IOMUX_AON_GPIO_P023_SEL_MASK)) |
        IOMUX_AON_GPIO_P022_SEL(IOMUX_FUNC_VAL_GPIO) | IOMUX_AON_GPIO_P023_SEL(IOMUX_FUNC_VAL_GPIO);
    // Enable analog I2C slave
    iomux->REG_048 &= ~IOMUX_AON_GPIO_I2C_MODE;

    mask = (1 << HAL_IOMUX_PIN_P2_2) | (1 << HAL_IOMUX_PIN_P2_3);
    // Setup pullup
    iomux->REG_064 |= mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;

    iomux_unlock(lock);
#endif
}

void hal_iomux_set_bthc1_jtag(void)
{
    uint32_t mask;
    uint32_t val;
    uint32_t lock;

    lock = iomux_lock();
#if (JTAG_BTHC1_IOMUX_INDEX == 82)
    mask = IOMUX_AON_GPIO_P082_SEL_MASK | IOMUX_AON_GPIO_P083_SEL_MASK;
    val = IOMUX_AON_GPIO_P082_SEL(5) | IOMUX_AON_GPIO_P083_SEL(5);
    iomux->REG_024 = (iomux->REG_024 & ~mask) | val;
#else
    mask = IOMUX_AON_GPIO_P106_SEL_MASK | IOMUX_AON_GPIO_P107_SEL_MASK;
    val = IOMUX_AON_GPIO_P106_SEL(5) | IOMUX_AON_GPIO_P107_SEL(5);
    iomux->REG_074 = (iomux->REG_074 & ~mask) | val;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_bthc0_jtag(void)
{
    uint32_t mask;
    uint32_t val;
    uint32_t lock;

    lock = iomux_lock();
#if (JTAG_BTHC0_IOMUX_INDEX == 84)
    mask = IOMUX_AON_GPIO_P084_SEL_MASK | IOMUX_AON_GPIO_P085_SEL_MASK;
    val = IOMUX_AON_GPIO_P084_SEL(5) | IOMUX_AON_GPIO_P085_SEL(5);
    iomux->REG_024 = (iomux->REG_024 & ~mask) | val;
#else
    mask = IOMUX_AON_GPIO_P104_SEL_MASK | IOMUX_AON_GPIO_P105_SEL_MASK;
    val = IOMUX_AON_GPIO_P104_SEL(5) | IOMUX_AON_GPIO_P105_SEL(5);
    iomux->REG_074 = (iomux->REG_074 & ~mask) | val;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_m55c1_jtag(void)
{
    uint32_t mask;
    uint32_t val;
    uint32_t lock;

    lock = iomux_lock();
#if (JTAG_M55C1_IOMUX_INDEX == 86)
    mask = IOMUX_AON_GPIO_P086_SEL_MASK | IOMUX_AON_GPIO_P087_SEL_MASK;
    val = IOMUX_AON_GPIO_P086_SEL(5) | IOMUX_AON_GPIO_P087_SEL(5);
    iomux->REG_024 = (iomux->REG_024 & ~mask) | val;
#else
    mask = IOMUX_AON_GPIO_P102_SEL_MASK | IOMUX_AON_GPIO_P103_SEL_MASK;
    val = IOMUX_AON_GPIO_P102_SEL(5) | IOMUX_AON_GPIO_P103_SEL(5);
    iomux->REG_074 = (iomux->REG_074 & ~mask) | val;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_m55c0_jtag(void)
{
    uint32_t mask;
    uint32_t val;
    uint32_t lock;

    lock = iomux_lock();
#if (JTAG_M55C0_IOMUX_INDEX == 92)
    mask = IOMUX_AON_GPIO_P092_SEL_MASK | IOMUX_AON_GPIO_P093_SEL_MASK;
    val = IOMUX_AON_GPIO_P092_SEL(5) | IOMUX_AON_GPIO_P093_SEL(5);
    iomux->REG_04C = (iomux->REG_04C & ~mask) | val;
#else
    mask = IOMUX_AON_GPIO_P100_SEL_MASK | IOMUX_AON_GPIO_P101_SEL_MASK;
    val = IOMUX_AON_GPIO_P100_SEL(5) | IOMUX_AON_GPIO_P101_SEL(5);
    iomux->REG_074 = (iomux->REG_074 & ~mask) | val;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_btc_jtag(void)
{
    uint32_t mask;
    uint32_t val;
    uint32_t lock;

    lock = iomux_lock();
    mask = IOMUX_AON_GPIO_P090_SEL_MASK | IOMUX_AON_GPIO_P091_SEL_MASK;
    val = IOMUX_AON_GPIO_P090_SEL(5) | IOMUX_AON_GPIO_P091_SEL(5);
    iomux->REG_04C = (iomux->REG_04C & ~mask) | val;
    iomux_unlock(lock);
}

void hal_iomux_set_wf_jtag(void)
{
    uint32_t mask;
    uint32_t val;
    uint32_t lock;

    lock = iomux_lock();
    mask = IOMUX_AON_GPIO_P096_SEL_MASK | IOMUX_AON_GPIO_P097_SEL_MASK;
    val = IOMUX_AON_GPIO_P096_SEL(5) | IOMUX_AON_GPIO_P097_SEL(5);
    iomux->REG_04C = (iomux->REG_04C & ~mask) | val;
    iomux_unlock(lock);
}

void hal_iomux_set_hifi4_jtag(void)
{
    uint32_t mask;
    uint32_t val;
    uint32_t lock;

    lock = iomux_lock();
    //P103: TCK,SWDCK, P104:TMS,SWDIO
    mask = IOMUX_AON_GPIO_P103_SEL_MASK | IOMUX_AON_GPIO_P104_SEL_MASK;
    val = IOMUX_AON_GPIO_P103_SEL(8) | IOMUX_AON_GPIO_P104_SEL(8);
    iomux->REG_04C = (iomux->REG_04C & ~mask) | val;
    iomux_unlock(lock);
}

void hal_iomux_set_jtag(void)
{
    uint32_t mask;
    uint32_t lock;

#if (JTAG_IOMUX_INDEX == 22)
    hal_iomux_set_uart0_common(2);

    lock = iomux_lock();

    mask = (1 << HAL_IOMUX_PIN_P2_2) | (1 << HAL_IOMUX_PIN_P2_3);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;

    iomux_unlock(lock);
#else
    uint32_t val;
    uint8_t sel;

    sel = 3;

    lock = iomux_lock();

    // SWCLK/TCK, SWDIO/TMS
    mask = IOMUX_AON_GPIO_P016_SEL_MASK | IOMUX_AON_GPIO_P017_SEL_MASK;
    val = IOMUX_AON_GPIO_P016_SEL(sel) | IOMUX_AON_GPIO_P017_SEL(sel);
    iomux->REG_008 = (iomux->REG_008 & ~mask) | val;

    // TDI, TDO
#ifdef JTAG_TDI_TDO_PIN
    mask = IOMUX_AON_GPIO_P024_SEL_MASK | IOMUX_AON_GPIO_P025_SEL_MASK;
    val = IOMUX_AON_GPIO_P024_SEL(sel) | IOMUX_AON_GPIO_P025_SEL(sel);
    iomux->REG_00C = (iomux->REG_00C & ~mask) | val;
#endif

    // RESET
#ifdef JTAG_RESET_PIN
    iomux->REG_00C = SET_BITFIELD(iomux->REG_00C, IOMUX_AON_GPIO_P026_SEL, sel);
#endif

    mask = (1 << HAL_IOMUX_PIN_P1_6) | (1 << HAL_IOMUX_PIN_P1_7);
#ifdef JTAG_TDI_TDO_PIN
    mask |= (1 << HAL_IOMUX_PIN_P2_4) | (1 << HAL_IOMUX_PIN_P2_5);
#endif
#ifdef JTAG_RESET_PIN
    mask |= (1 << HAL_IOMUX_PIN_P2_6);
#endif
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;

    iomux_unlock(lock);
#endif
}

void hal_iomux_ispi_access_enable(enum HAL_IOMUX_ISPI_MOD_T mod, enum HAL_IOMUX_ISPI_OWNER_T owner)
{
    iomux->REG_048 = (iomux->REG_048 & ~(3 << (IOMUX_AON_SPI_PMU_SEL_SHIFT + (mod * 2)))) |
        ((owner & 3) << (IOMUX_AON_SPI_PMU_SEL_SHIFT + (mod * 2)));
}

void BOOT_TEXT_FLASH_LOC hal_iomux_ispi_access_init(void)
{
    uint32_t mask;
    enum HAL_IOMUX_ISPI_OWNER_T owner, rf_owner;

    mask = IOMUX_AON_SPI_PMU_SEL_MASK |
        IOMUX_AON_SPI_ANA_SEL_MASK |
        IOMUX_AON_SPI_RF_SEL_MASK |
        IOMUX_AON_SPI_EXT_ANA_SEL_MASK |
        IOMUX_AON_SPI_RC_SEL_MASK |
        IOMUX_AON_SPI_PSRAM_SEL_MASK |
        IOMUX_AON_SPI_USB_SEL_MASK |
        IOMUX_AON_SPI_PMU1_SEL_MASK;

#ifdef BTH_AS_MAIN_MCU
    owner = HAL_IOMUX_ISPI_OWNER_BTH;
#else
    owner = HAL_IOMUX_ISPI_OWNER_SYS;
#endif

#ifdef BTH_AS_RF_OWNER
    rf_owner = HAL_IOMUX_ISPI_OWNER_BTH;
#else
    rf_owner = owner;
#endif

    iomux->REG_048 = (iomux->REG_048 & ~mask) |
        IOMUX_AON_SPI_PMU_SEL(owner) |
        IOMUX_AON_SPI_ANA_SEL(owner) |
        IOMUX_AON_SPI_RF_SEL(rf_owner) |
        IOMUX_AON_SPI_EXT_ANA_SEL(owner) |
        IOMUX_AON_SPI_RC_SEL(owner) |
        IOMUX_AON_SPI_PSRAM_SEL(owner) |
        IOMUX_AON_SPI_USB_SEL(owner) |
        IOMUX_AON_SPI_PMU1_SEL(owner);
}

void hal_iomux_set_sys_i2s0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2s[] = {
#if (I2S0_IOMUX_INDEX == 45)
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_SYS_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_SYS_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_SYS_I2S0_SDO,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_SYS_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_SYS_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_I2S0_SDO,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux_i2s, ARRAY_SIZE(pinmux_i2s));
}

void hal_iomux_set_bth_i2s0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2s[] = {
#if (I2S0_IOMUX_INDEX == 44)
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_BTH_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_BTH_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_BTH_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_BTH_I2S0_SDO,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (I2S0_IOMUX_INDEX == 74)
        {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_BTH_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_BTH_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_6, HAL_IOMUX_FUNC_BTH_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_7, HAL_IOMUX_FUNC_BTH_I2S0_SDO,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_BTH_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_BTH_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_BTH_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_BTH_I2S0_SDO,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux_i2s, ARRAY_SIZE(pinmux_i2s));
}

void hal_iomux_set_i2s0(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_i2s0();
#else
    hal_iomux_set_sys_i2s0();
#endif
}

void hal_iomux_set_sys_i2s1(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2s[] = {
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_SYS_I2S1_WS,   I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_SYS_I2S1_SCK,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_2, HAL_IOMUX_FUNC_SYS_I2S1_SDI0, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_3, HAL_IOMUX_FUNC_SYS_I2S1_SDO,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux_i2s, ARRAY_SIZE(pinmux_i2s));
}

void hal_iomux_set_bth_i2s1(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2s[] = {
#if (I2S0_IOMUX_INDEX == 51)
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_BTH_I2S1_WS,   I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_BTH_I2S1_SCK,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_2, HAL_IOMUX_FUNC_BTH_I2S1_SDI0, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_3, HAL_IOMUX_FUNC_BTH_I2S1_SDO,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_1, HAL_IOMUX_FUNC_BTH_I2S1_WS,   I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_0, HAL_IOMUX_FUNC_BTH_I2S1_SCK,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_BTH_I2S1_SDI0, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_BTH_I2S1_SDO,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux_i2s, ARRAY_SIZE(pinmux_i2s));
}

void hal_iomux_set_i2s1(void)
{
#if defined(CHIP_SUBSYS_BTH)
    hal_iomux_set_bth_i2s1();
#else
    hal_iomux_set_sys_i2s1();
#endif
}

void hal_iomux_set_bth_i2s0_mclk(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (I2S_MCLK_IOMUX_INDEX == 20)
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_BTH_I2S0_MCLK, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_BTH_I2S0_MCLK, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_sys_i2s0_mclk(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (I2S_MCLK_IOMUX_INDEX == 80)
        {HAL_IOMUX_PIN_P8_0, HAL_IOMUX_FUNC_SYS_I2S0_MCLK, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_SYS_I2S0_MCLK, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_i2s0_mclk(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_i2s0_mclk();
#else
    hal_iomux_set_sys_i2s0_mclk();
#endif
}

void hal_iomux_set_bth_i2s1_mclk(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_BTH_I2S1_MCLK, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_sys_i2s1_mclk(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P9_6, HAL_IOMUX_FUNC_SYS_I2S1_MCLK, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_i2s1_mclk(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_i2s1_mclk();
#else
    hal_iomux_set_sys_i2s1_mclk();
#endif
}

void hal_iomux_set_bth_i2s0_mclk_in(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_BTH_I2S0_MCLK_IN, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_sys_i2s0_mclk_in(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_SYS_I2S0_MCLK_IN, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_i2s0_mclk_in(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_i2s0_mclk_in();
#else
    hal_iomux_set_sys_i2s0_mclk_in();
#endif
}

void hal_iomux_set_bth_i2s1_mclk_in(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_BTH_I2S1_MCLK_IN, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_sys_i2s1_mclk_in(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_SYS_I2S1_MCLK_IN, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_i2s1_mclk_in(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_i2s1_mclk_in();
#else
    hal_iomux_set_sys_i2s1_mclk_in();
#endif
}

void hal_iomux_set_sys_spdif0(void)
{
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P056_SEL_MASK | IOMUX_AON_GPIO_P057_SEL_MASK)) |
        IOMUX_AON_GPIO_P056_SEL(8) | IOMUX_AON_GPIO_P057_SEL(8);
    // Setup pullup
    iomux->REG_068 = (iomux->REG_068 & ~(1 << (HAL_IOMUX_PIN_P5_7 - HAL_IOMUX_PIN_P4_0))) |
        (1 << (HAL_IOMUX_PIN_P5_6 - HAL_IOMUX_PIN_P4_0));
    // Clear pulldown
    iomux->REG_070 &= ~((1 << (HAL_IOMUX_PIN_P5_6 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P5_7 - HAL_IOMUX_PIN_P4_0)));
}

void hal_iomux_set_bth_spdif0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spdif[] = {
        {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_BTH_SPDIF0_DI, SPDIF0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_BTH_SPDIF0_DO, SPDIF0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux_spdif, ARRAY_SIZE(pinmux_spdif));
}

void hal_iomux_set_spdif0(void)
{
#if defined(CHIP_SUBSYS_BTH)
    hal_iomux_set_bth_spdif0();
#else
    hal_iomux_set_sys_spdif0();
#endif
}

void hal_iomux_set_spdif1(void)
{
}

void hal_iomux_set_dig_mic(uint32_t map)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic_clk[] = {
        {HAL_IOMUX_PIN_P8_2, HAL_IOMUX_FUNC_PDM0_CK, DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic_clk1[] = {
        {HAL_IOMUX_PIN_P8_4, HAL_IOMUX_FUNC_PDM1_CK, DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic_clk2[] = {
        {HAL_IOMUX_PIN_P8_6, HAL_IOMUX_FUNC_PDM2_CK, DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic0[] = {
        {HAL_IOMUX_PIN_P8_3, HAL_IOMUX_FUNC_PDM0_D,  DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic1[] = {
        {HAL_IOMUX_PIN_P8_5, HAL_IOMUX_FUNC_PDM1_D,  DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic2[] = {
        {HAL_IOMUX_PIN_P8_7, HAL_IOMUX_FUNC_PDM2_D,  DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    if ((map & 0xF) == 0) {
        pinmux_digitalmic_clk[0].function  = HAL_IOMUX_FUNC_GPIO;
        pinmux_digitalmic_clk1[0].function = HAL_IOMUX_FUNC_GPIO;
        pinmux_digitalmic_clk2[0].function = HAL_IOMUX_FUNC_GPIO;
    }
    if (digmic_ck_pin == HAL_IOMUX_PIN_P8_2 || digmic_ck_pin == HAL_IOMUX_PIN_P1_4) {
        pinmux_digitalmic_clk[0].pin = digmic_ck_pin;
        hal_iomux_init(pinmux_digitalmic_clk, ARRAY_SIZE(pinmux_digitalmic_clk));
    }
    if (digmic_ck1_pin == HAL_IOMUX_PIN_P8_4) {
        hal_iomux_init(pinmux_digitalmic_clk1, ARRAY_SIZE(pinmux_digitalmic_clk1));
    }
    if (digmic_ck2_pin == HAL_IOMUX_PIN_P8_6) {
        hal_iomux_init(pinmux_digitalmic_clk2, ARRAY_SIZE(pinmux_digitalmic_clk2));
    }

    if (digmic_d0_pin == HAL_IOMUX_PIN_P8_3 || digmic_d0_pin == HAL_IOMUX_PIN_P1_5) {
        pinmux_digitalmic0[0].pin = digmic_d0_pin;
    }

    if (digmic_d1_pin == HAL_IOMUX_PIN_P8_5 || digmic_d1_pin == HAL_IOMUX_PIN_P1_6) {
        pinmux_digitalmic1[0].pin = digmic_d1_pin;
    }

    if (digmic_d2_pin == HAL_IOMUX_PIN_P8_7 || digmic_d2_pin == HAL_IOMUX_PIN_P1_7) {
        pinmux_digitalmic2[0].pin = digmic_d2_pin;
    }

    if (map & (1 << 0)) {
        hal_iomux_init(pinmux_digitalmic0, ARRAY_SIZE(pinmux_digitalmic0));
    }
    if (map & (1 << 1)) {
        hal_iomux_init(pinmux_digitalmic1, ARRAY_SIZE(pinmux_digitalmic1));
    }
    if (map & (1 << 2)) {
        hal_iomux_init(pinmux_digitalmic2, ARRAY_SIZE(pinmux_digitalmic2));
    }
}

void hal_iomux_set_sys_spi(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_3wire[] = {
#if (SPI_IOMUX_INDEX == 40)
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_SYS_SPI0_CLK, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_SYS_SPI0_CS0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_SPI0_DIO, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_SYS_SPI0_CLK, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_SYS_SPI0_CS0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_SYS_SPI0_DIO, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPI_IOMUX_CS1_INDEX
#if (SPI_IOMUX_CS1_INDEX == 96)
        {HAL_IOMUX_PIN_P9_6, HAL_IOMUX_FUNC_SYS_SPI0_CS1,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPI_IOMUX_CS1_INDEX == 103)
        {HAL_IOMUX_PIN_P10_3, HAL_IOMUX_FUNC_SYS_SPI0_CS1,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_SYS_SPI0_CS1,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
#ifdef SPI_IOMUX_CS2_INDEX
#if (SPI_IOMUX_CS2_INDEX == 97)
        {HAL_IOMUX_PIN_P9_7, HAL_IOMUX_FUNC_SYS_SPI0_CS2,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_SYS_SPI0_CS2,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#ifdef SPI_IOMUX_4WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[] = {
#if (SPI_IOMUX_INDEX == 40)
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_SPI0_DI0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_SYS_SPI0_DI0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#if defined(SPI_IOMUX_DI1_INDEX)
#if (SPI_IOMUX_DI1_INDEX == 102)
        {HAL_IOMUX_PIN_P10_2, HAL_IOMUX_FUNC_SYS_SPI0_DI1, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_SYS_SPI0_DI1, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
#if defined(SPI_IOMUX_DI2_INDEX)
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_SYS_SPI0_DI2, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
#endif

    hal_iomux_init(pinmux_spi_3wire, ARRAY_SIZE(pinmux_spi_3wire));
#ifdef SPI_IOMUX_4WIRE
    hal_iomux_init(pinmux_spi_4wire, ARRAY_SIZE(pinmux_spi_4wire));
    iomux->REG_09C &= ~IOMUX_AON_SPI0_WM3_SYS;
#if defined(SPI_IOMUX_DI1_INDEX)
    iomux->REG_09C |= IOMUX_AON_SEL_SPI0_SI1_MUX_SI0_SYS;
#endif
#if defined(SPI_IOMUX_DI2_INDEX)
    iomux->REG_09C |= IOMUX_AON_SEL_SPI0_SI2_MUX_SI0_SYS;
#endif
#else
    iomux->REG_09C |= IOMUX_AON_SPI0_WM3_SYS;
#endif

    uint32_t i;
    uint32_t lock = iomux_lock();
    for (i = 0; i < ARRAY_SIZE(pinmux_spi_3wire); i++) {
        hal_iomux_set_io_drv(pinmux_spi_3wire[i].pin, 0xF);
    }
#ifdef SPI_IOMUX_4WIRE
    for (i = 0; i < ARRAY_SIZE(pinmux_spi_4wire); i++) {
        hal_iomux_set_io_drv(pinmux_spi_4wire[i].pin, 0xF);
    }
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_bth_spi_capsensor(void)
{
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P074_SEL_MASK | IOMUX_AON_GPIO_P075_SEL_MASK | IOMUX_AON_GPIO_P076_SEL_MASK | IOMUX_AON_GPIO_P077_SEL_MASK)) |
#ifdef CHIP_SUBSYS_BTH
        IOMUX_AON_GPIO_P074_SEL(5) | IOMUX_AON_GPIO_P075_SEL(5) | IOMUX_AON_GPIO_P076_SEL(5) | IOMUX_AON_GPIO_P077_SEL(5);
#else
        IOMUX_AON_GPIO_P074_SEL(2) | IOMUX_AON_GPIO_P075_SEL(2) | IOMUX_AON_GPIO_P076_SEL(2) | IOMUX_AON_GPIO_P077_SEL(2);
#endif
    hal_iomux_set_io_pull_select(HAL_IOMUX_PIN_P7_4, HAL_IOMUX_PIN_NOPULL);
    hal_iomux_set_io_pull_select(HAL_IOMUX_PIN_P7_5, HAL_IOMUX_PIN_NOPULL);
    hal_iomux_set_io_pull_select(HAL_IOMUX_PIN_P7_6, HAL_IOMUX_PIN_NOPULL);
    hal_iomux_set_io_pull_select(HAL_IOMUX_PIN_P7_7, HAL_IOMUX_PIN_NOPULL);
}

void hal_iomux_set_bth_spi(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_3wire[] = {
#if (SPI_IOMUX_INDEX == 70)
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_BTH_SPI0_CLK, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_BTH_SPI0_CS0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_3, HAL_IOMUX_FUNC_BTH_SPI0_DIO, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPI_IOMUX_INDEX == 90)
        {HAL_IOMUX_PIN_P9_0, HAL_IOMUX_FUNC_BTH_SPI0_CLK, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P9_1, HAL_IOMUX_FUNC_BTH_SPI0_CS0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P9_3, HAL_IOMUX_FUNC_BTH_SPI0_DIO, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_BTH_SPI0_CLK, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_BTH_SPI0_CS0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_BTH_SPI0_DIO, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPI_IOMUX_CS1_INDEX
#if (SPI_IOMUX_CS1_INDEX == 20)
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_BTH_SPI0_CS1,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_BTH_SPI0_CS1,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
#ifdef SPI_IOMUX_CS2_INDEX
#if (SPI_IOMUX_CS2_INDEX == 21)
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_BTH_SPI0_CS2,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_BTH_SPI0_CS2,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#ifdef SPI_IOMUX_4WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[] = {
#if (SPI_IOMUX_INDEX == 70)
        {HAL_IOMUX_PIN_P7_2, HAL_IOMUX_FUNC_BTH_SPI0_DI0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPI_IOMUX_INDEX == 90)
        {HAL_IOMUX_PIN_P9_2, HAL_IOMUX_FUNC_BTH_SPI0_DI0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_BTH_SPI0_DI0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPI_IOMUX_DI1_INDEX
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_BTH_SPI0_DI1, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPI_IOMUX_DI2_INDEX
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_BTH_SPI0_DI2, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
#endif

    hal_iomux_init(pinmux_spi_3wire, ARRAY_SIZE(pinmux_spi_3wire));
#ifdef SPI_IOMUX_4WIRE
    hal_iomux_init(pinmux_spi_4wire, ARRAY_SIZE(pinmux_spi_4wire));
    iomux->REG_0A0 &= ~IOMUX_AON_SPI0_WM3_BTH;
#if defined(SPI_IOMUX_DI1_INDEX)
    iomux->REG_0A0 |= IOMUX_AON_SEL_SPI0_SI1_MUX_SI0_BTH;
#endif
#if defined(SPI_IOMUX_DI2_INDEX)
    iomux->REG_0A0 |= IOMUX_AON_SEL_SPI0_SI2_MUX_SI0_BTH;
#endif
#else
    iomux->REG_0A0 |= IOMUX_AON_SPI0_WM3_BTH;
#endif

    uint32_t i;
    uint32_t lock = iomux_lock();
    for (i = 0; i < ARRAY_SIZE(pinmux_spi_3wire); i++) {
        hal_iomux_set_io_drv(pinmux_spi_3wire[i].pin, 0xF);
    }
#ifdef SPI_IOMUX_4WIRE
    for (i = 0; i < ARRAY_SIZE(pinmux_spi_4wire); i++) {
        hal_iomux_set_io_drv(pinmux_spi_4wire[i].pin, 0xF);
    }
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_spi(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_spi();
#else
    hal_iomux_set_sys_spi();
#endif
}

void hal_iomux_set_sys_spilcd(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spilcd_3wire[] = {
#if (SPILCD_IOMUX_CLK_INDEX == 90)
        {HAL_IOMUX_PIN_P9_0, HAL_IOMUX_FUNC_SYS_SPI1_CLK, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P9_1, HAL_IOMUX_FUNC_SYS_SPI1_CS0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P9_3, HAL_IOMUX_FUNC_SYS_SPI1_DIO, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_SYS_SPI1_CLK, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_SYS_SPI1_CS0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_7, HAL_IOMUX_FUNC_SYS_SPI1_DIO, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPILCD_IOMUX_CS1_INDEX
        {HAL_IOMUX_PIN_P10_3, HAL_IOMUX_FUNC_SYS_SPI1_CS1, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPILCD_IOMUX_CS2_INDEX
#if (SPILCD_IOMUX_CS2_INDEX == 104)
        {HAL_IOMUX_PIN_P10_4, HAL_IOMUX_FUNC_SYS_SPI1_CS2, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P10_1, HAL_IOMUX_FUNC_SYS_SPI1_CS2, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#ifdef SPILCD_IOMUX_4WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spilcd_4wire[] = {
#if (SPILCD_IOMUX_CLK_INDEX == 90)
        {HAL_IOMUX_PIN_P9_2, HAL_IOMUX_FUNC_SYS_SPI1_DI0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P7_6, HAL_IOMUX_FUNC_SYS_SPI1_DI0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPILCD_IOMUX_DI1_INDEX
        {HAL_IOMUX_PIN_P10_2, HAL_IOMUX_FUNC_SYS_SPI1_DI1, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPILCD_IOMUX_DI2_INDEX
#if (SPILCD_IOMUX_DI2_INDEX == 105)
        {HAL_IOMUX_PIN_P10_5, HAL_IOMUX_FUNC_SYS_SPI1_DI2, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P10_0, HAL_IOMUX_FUNC_SYS_SPI1_DI2, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#endif

    hal_iomux_init(pinmux_spilcd_3wire, ARRAY_SIZE(pinmux_spilcd_3wire));
#ifdef SPILCD_IOMUX_4WIRE
    hal_iomux_init(pinmux_spilcd_4wire, ARRAY_SIZE(pinmux_spilcd_4wire));
    iomux->REG_09C &= ~IOMUX_AON_SPI1_WM3_SYS;
#if defined(SPILCD_IOMUX_DI1_INDEX)
    iomux->REG_09C |= IOMUX_AON_SEL_SPI1_SI1_MUX_SI0_SYS;
#endif
#if defined(SPILCD_IOMUX_DI2_INDEX)
    iomux->REG_09C |= IOMUX_AON_SEL_SPI1_SI2_MUX_SI0_SYS;
#endif
#else
    iomux->REG_09C |= IOMUX_AON_SPI1_WM3_SYS;
#endif
}

void hal_iomux_set_bth_spilcd(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spilcd_3wire[] = {
#if (SPILCD_IOMUX_CLK_INDEX == 74)
        {HAL_IOMUX_PIN_P7_4,  HAL_IOMUX_FUNC_BTH_SPI1_CLK, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_5,  HAL_IOMUX_FUNC_BTH_SPI1_CS0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_7,  HAL_IOMUX_FUNC_BTH_SPI1_DIO, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPILCD_IOMUX_CLK_INDEX == 104)
        {HAL_IOMUX_PIN_P10_4, HAL_IOMUX_FUNC_BTH_SPI1_CLK, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P10_5, HAL_IOMUX_FUNC_BTH_SPI1_CS0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P10_7, HAL_IOMUX_FUNC_BTH_SPI1_DIO, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P2_4,  HAL_IOMUX_FUNC_BTH_SPI1_CLK, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_5,  HAL_IOMUX_FUNC_BTH_SPI1_CS0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_7,  HAL_IOMUX_FUNC_BTH_SPI1_DIO, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPILCD_IOMUX_CS1_INDEX
        {HAL_IOMUX_PIN_P1_6,  HAL_IOMUX_FUNC_BTH_SPI1_CS1, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPILCD_IOMUX_CS2_INDEX
        {HAL_IOMUX_PIN_P1_7,  HAL_IOMUX_FUNC_BTH_SPI1_CS2, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
#ifdef SPILCD_IOMUX_4WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spilcd_4wire[] = {
#if (SPILCD_IOMUX_CLK_INDEX == 74)
        {HAL_IOMUX_PIN_P7_6,  HAL_IOMUX_FUNC_BTH_SPI1_DI0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPILCD_IOMUX_CLK_INDEX == 104)
        {HAL_IOMUX_PIN_P10_6, HAL_IOMUX_FUNC_BTH_SPI1_DI0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P2_6,  HAL_IOMUX_FUNC_BTH_SPI1_DI0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPILCD_IOMUX_DI1_INDEX
        {HAL_IOMUX_PIN_P9_4,  HAL_IOMUX_FUNC_BTH_SPI1_DI1, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPILCD_IOMUX_DI2_INDEX
        {HAL_IOMUX_PIN_P9_5,  HAL_IOMUX_FUNC_BTH_SPI1_DI2, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
#endif

    hal_iomux_init(pinmux_spilcd_3wire, ARRAY_SIZE(pinmux_spilcd_3wire));
#ifdef SPILCD_IOMUX_4WIRE
    hal_iomux_init(pinmux_spilcd_4wire, ARRAY_SIZE(pinmux_spilcd_4wire));
    iomux->REG_0A0 &= ~IOMUX_AON_SPI1_WM3_BTH;
#if defined(SPILCD_IOMUX_DI1_INDEX)
    iomux->REG_0A0 |= IOMUX_AON_SEL_SPI1_SI1_MUX_SI0_BTH;
#endif
#if defined(SPILCD_IOMUX_DI2_INDEX)
    iomux->REG_0A0 |= IOMUX_AON_SEL_SPI1_SI2_MUX_SI0_BTH;
#endif
#else
    iomux->REG_0A0 |= IOMUX_AON_SPI1_WM3_BTH;
#endif
}

void hal_iomux_set_spilcd_slave(void)
{
#ifdef CHIP_SUBSYS_BTH
    iomux->REG_0A0 |= IOMUX_AON_SEL_SPI1_SLAVE_BTH;
#else
    iomux->REG_09C |= IOMUX_AON_SEL_SPI1_SLAVE_SYS;
#endif
}

void hal_iomux_set_spilcd(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_spilcd();
#else
    hal_iomux_set_sys_spilcd();
#endif
}

void hal_iomux_set_sys_i2c0(void)
{
#if (I2C0_IOMUX_INDEX == 22)
    hal_iomux_set_analog_i2c();
    // IOMUX_AON_GPIO_I2C_MODE should be kept in disabled state
    iomux->REG_048 &= ~IOMUX_AON_I2C0_M_SEL_GPIO;
#else
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C0_IOMUX_INDEX == 34)
        {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C0_IOMUX_INDEX == 80)
        {HAL_IOMUX_PIN_P8_0, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P8_1, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 0))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
#endif
}

void hal_iomux_set_bth_i2c0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C0_IOMUX_INDEX == 34)
        {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_BTH_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_BTH_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C0_IOMUX_INDEX == 54)
        {HAL_IOMUX_PIN_P5_4, HAL_IOMUX_FUNC_BTH_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_5, HAL_IOMUX_FUNC_BTH_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_BTH_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_BTH_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 0))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
}

void hal_iomux_set_i2c0(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_i2c0();
#else
    hal_iomux_set_sys_i2c0();
#endif
}

void hal_iomux_set_sys_i2c1(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C1_IOMUX_INDEX == 56)
        {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C1_IOMUX_INDEX == 94)
        {HAL_IOMUX_PIN_P9_4, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P9_5, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P5_4, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_5, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 1))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
    iomux->REG_048 |= IOMUX_AON_I2C1_M_SEL_GPIO;
}

void hal_iomux_set_bth_i2c1(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C1_IOMUX_INDEX == 10)
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_BTH_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_BTH_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C1_IOMUX_INDEX == 56)
        {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_BTH_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_BTH_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_BTH_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_BTH_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 1))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
}

void hal_iomux_set_i2c1(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_i2c1();
#else
    hal_iomux_set_sys_i2c1();
#endif
}

void hal_iomux_set_sys_i2c2(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C2_IOMUX_INDEX == 80)
        {HAL_IOMUX_PIN_P8_0, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P8_1, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C2_IOMUX_INDEX == 92)
        {HAL_IOMUX_PIN_P9_2, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P9_3, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C2_IOMUX_INDEX == 50)
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 2))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
}

void hal_iomux_set_bth_i2c2(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C2_IOMUX_INDEX == 50)
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_BTH_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_BTH_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_BTH_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_BTH_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 2))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
}

void hal_iomux_set_i2c2(void)
{
#if defined(CHIP_SUBSYS_BTH)
    hal_iomux_set_bth_i2c2();
#else
    hal_iomux_set_sys_i2c2();
#endif
}

void hal_iomux_set_sys_i2c3(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C3_IOMUX_INDEX == 82)
        {HAL_IOMUX_PIN_P8_2, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P8_3, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P9_0, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P9_1, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 3))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
}

void hal_iomux_set_bth_i2c3(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C3_IOMUX_INDEX == 52)
        {HAL_IOMUX_PIN_P5_2, HAL_IOMUX_FUNC_BTH_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_3, HAL_IOMUX_FUNC_BTH_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_BTH_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_BTH_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 3))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
}

void hal_iomux_set_i2c3(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_i2c3();
#else
    hal_iomux_set_sys_i2c3();
#endif
}

void hal_iomux_set_sys_i2c4(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C4_IOMUX_INDEX == 84)
        {HAL_IOMUX_PIN_P8_4, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P8_5, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 4))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
}

void hal_iomux_set_bth_i2c4(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_BTH_I2C_M4_SCL, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_BTH_I2C_M4_SDA, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };

#if defined(I2C_RECOVERY) && (I2C_RECOVERY & (1 << 4))
    struct HAL_GPIO_I2C_CONFIG_T cfg;

    memset(&cfg, 0, sizeof(struct HAL_GPIO_I2C_CONFIG_T));
    cfg.scl = pinmux_i2c[0].pin;
    cfg.sda = pinmux_i2c[1].pin;
    hal_gpio_i2c_recovery(&cfg, 0);
#endif
    hal_iomux_init(pinmux_i2c, ARRAY_SIZE(pinmux_i2c));
}

void hal_iomux_set_i2c4(void)
{
#if defined(CHIP_SUBSYS_BTH)
    hal_iomux_set_bth_i2c4();
#else
    hal_iomux_set_sys_i2c4();
#endif
}

void hal_iomux_set_i3c0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#ifdef CHIP_SUBSYS_BTH
        {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_BTH_I3C_M0_SCL, I3C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_BTH_I3C_M0_SDA, I3C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P9_4, HAL_IOMUX_FUNC_SYS_I3C_M0_SCL, I3C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P9_5, HAL_IOMUX_FUNC_SYS_I3C_M0_SDA, I3C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_pwm0(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_pwm[] = {
#ifdef CHIP_SUBSYS_BTH
#if (PWM0_IOMUX_INDEX == 74)
        {HAL_IOMUX_PIN_P7_4,  HAL_IOMUX_FUNC_BTH_PWM0, PWM0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (PWM0_IOMUX_INDEX == 100)
        {HAL_IOMUX_PIN_P10_0, HAL_IOMUX_FUNC_BTH_PWM0, PWM0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_4,  HAL_IOMUX_FUNC_BTH_PWM0, PWM0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#else
        {HAL_IOMUX_PIN_P10_0, HAL_IOMUX_FUNC_SYS_PWM0, PWM0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
    hal_iomux_init(pinmux_pwm, ARRAY_SIZE(pinmux_pwm));
}

void hal_iomux_set_pwm1(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_pwm[] = {
#ifdef CHIP_SUBSYS_BTH
#if (PWM1_IOMUX_INDEX == 75)
        {HAL_IOMUX_PIN_P7_5,  HAL_IOMUX_FUNC_BTH_PWM1, PWM1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (PWM1_IOMUX_INDEX == 101)
        {HAL_IOMUX_PIN_P10_1, HAL_IOMUX_FUNC_BTH_PWM1, PWM1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_5,  HAL_IOMUX_FUNC_BTH_PWM1, PWM1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#else
        {HAL_IOMUX_PIN_P10_1, HAL_IOMUX_FUNC_SYS_PWM1, PWM1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
    hal_iomux_init(pinmux_pwm, ARRAY_SIZE(pinmux_pwm));
}

void hal_iomux_set_pwm2(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_pwm[] = {
#ifdef CHIP_SUBSYS_BTH
#if (PWM2_IOMUX_INDEX == 76)
        {HAL_IOMUX_PIN_P7_6,  HAL_IOMUX_FUNC_BTH_PWM2, PWM2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (PWM2_IOMUX_INDEX == 102)
        {HAL_IOMUX_PIN_P10_2, HAL_IOMUX_FUNC_BTH_PWM2, PWM2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_6,  HAL_IOMUX_FUNC_BTH_PWM2, PWM2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#else
        {HAL_IOMUX_PIN_P10_2, HAL_IOMUX_FUNC_SYS_PWM2, PWM2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
    hal_iomux_init(pinmux_pwm, ARRAY_SIZE(pinmux_pwm));
}

void hal_iomux_set_pwm3(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_pwm[] = {
#ifdef CHIP_SUBSYS_BTH
#if (PWM3_IOMUX_INDEX == 77)
        {HAL_IOMUX_PIN_P7_7,  HAL_IOMUX_FUNC_BTH_PWM3, PWM3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (PWM3_IOMUX_INDEX == 103)
        {HAL_IOMUX_PIN_P10_3, HAL_IOMUX_FUNC_BTH_PWM3, PWM3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_7,  HAL_IOMUX_FUNC_BTH_PWM3, PWM3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#else
        {HAL_IOMUX_PIN_P10_3, HAL_IOMUX_FUNC_SYS_PWM3, PWM3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
    hal_iomux_init(pinmux_pwm, ARRAY_SIZE(pinmux_pwm));
}

void hal_iomux_set_clock_out(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_clkout[] = {
#if (CLKOUT_IOMUX_INDEX == 5)
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (CLKOUT_IOMUX_INDEX == 17)
        {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (CLKOUT_IOMUX_INDEX == 21)
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (CLKOUT_IOMUX_INDEX == 24)
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (CLKOUT_IOMUX_INDEX == 33)
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (CLKOUT_IOMUX_INDEX == 57)
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (CLKOUT_IOMUX_INDEX == 81)
        {HAL_IOMUX_PIN_P8_1, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (CLKOUT_IOMUX_INDEX == 97)
        {HAL_IOMUX_PIN_P9_7, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (CLKOUT_IOMUX_INDEX == 107)
        {HAL_IOMUX_PIN_P10_7, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_CLK_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux_clkout, ARRAY_SIZE(pinmux_clkout));
}

void hal_iomux_set_clock_32k(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (CLK32K_IOMUX_INDEX == 117)
        {HAL_IOMUX_PIN_P11_7, HAL_IOMUX_FUNC_CLK_32K_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P11_6, HAL_IOMUX_FUNC_CLK_32K_OUT, CLKOUT_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_clock_req_in(int active_high)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (CLK_REQ_IN_IOMUX_INDEX == 117)
        {HAL_IOMUX_PIN_P11_7, HAL_IOMUX_FUNC_CLK_REQ_IN, CLK_REQ_IN_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (CLK_REQ_IN_IOMUX_INDEX == 67)
        {HAL_IOMUX_PIN_P6_7,  HAL_IOMUX_FUNC_CLK_REQ_IN, CLK_REQ_IN_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P1_5,  HAL_IOMUX_FUNC_CLK_REQ_IN, CLK_REQ_IN_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

    if (active_high) {
        pinmux[0].pull_sel = HAL_IOMUX_PIN_PULLDOWN_ENABLE;
    }

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_clock_req_in_cfg(int enable, int active_high)
{
    uint32_t mask = IOMUX_AON_CFG_EN_CLK_REQIN | IOMUX_AON_CFG_POL_CLK_REQIN;
    uint32_t val = 0;
    uint32_t lock;

    if (enable) {
        hal_iomux_set_clock_req_in(active_high);
        val |= IOMUX_AON_CFG_EN_CLK_REQIN;
    }
    if (!active_high) {
        val |= IOMUX_AON_CFG_POL_CLK_REQIN;
    }

    lock = iomux_lock();
    iomux->REG_0A0 = (iomux->REG_0A0 & ~mask) | val;
    iomux_unlock(lock);

    hal_cmu_clock_req_in_for_osc(enable);
    pmu_rf_xtal_24m_output_buf_enable(enable);
}

void hal_iomux_set_bt_tport(void)
{
    uint32_t lock;
    uint32_t val;

    val = 14;

    lock = iomux_lock();

#if (BT_COEX_SUPPORT == 6)
    // P3_2,
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P032_SEL_MASK)) | IOMUX_AON_GPIO_P032_SEL(val);
#else
    // P3_0 ~ P3_7,
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P030_SEL_MASK | IOMUX_AON_GPIO_P031_SEL_MASK | IOMUX_AON_GPIO_P032_SEL_MASK | IOMUX_AON_GPIO_P033_SEL_MASK |
        IOMUX_AON_GPIO_P034_SEL_MASK | IOMUX_AON_GPIO_P035_SEL_MASK | IOMUX_AON_GPIO_P036_SEL_MASK | IOMUX_AON_GPIO_P037_SEL_MASK)) |
        IOMUX_AON_GPIO_P030_SEL(val) | IOMUX_AON_GPIO_P031_SEL(val) | IOMUX_AON_GPIO_P032_SEL(val) | IOMUX_AON_GPIO_P033_SEL(val) |
        IOMUX_AON_GPIO_P034_SEL(val) | IOMUX_AON_GPIO_P035_SEL(val) | IOMUX_AON_GPIO_P036_SEL(val) | IOMUX_AON_GPIO_P037_SEL(val);
#endif

    // ANA TEST DIR
    iomux->REG_0AC = 0xFFFF;
    // ANA TEST SEL
    iomux->REG_0B0 = IOMUX_AON_ANA_TEST_SEL(5);

    iomux_unlock(lock);
}

void hal_iomux_clear_bt_tport(void)
{
}

void hal_iomux_set_pta_out(void)
{
    uint32_t lock;
    lock = iomux_lock();
#if (BT_COEX_SUPPORT == 6)
    // P3_0 ~ P3_1
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P030_SEL_MASK | IOMUX_AON_GPIO_P031_SEL_MASK)) |
        IOMUX_AON_GPIO_P030_SEL(2) | IOMUX_AON_GPIO_P031_SEL(2);
#else
    // P3_0 ~ P3_2
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P030_SEL_MASK | IOMUX_AON_GPIO_P031_SEL_MASK | IOMUX_AON_GPIO_P032_SEL_MASK)) |
        IOMUX_AON_GPIO_P030_SEL(2) | IOMUX_AON_GPIO_P031_SEL(2) | IOMUX_AON_GPIO_P032_SEL(2);
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_bt_rf_sw(int rx_on, int tx_on)
{
    uint32_t lock;

    lock = iomux_lock();

    if (rx_on) {
#if (RXON_IOMUX_INDEX == 17)
        iomux->REG_008 = SET_BITFIELD(iomux->REG_008, IOMUX_AON_GPIO_P017_SEL, 7);
#elif (RXON_IOMUX_INDEX == 21)
        iomux->REG_00C = SET_BITFIELD(iomux->REG_00C, IOMUX_AON_GPIO_P021_SEL, 7);
#elif (RXON_IOMUX_INDEX == 25)
        iomux->REG_00C = SET_BITFIELD(iomux->REG_00C, IOMUX_AON_GPIO_P025_SEL, 7);
#else
        iomux->REG_008 = SET_BITFIELD(iomux->REG_008, IOMUX_AON_GPIO_P014_SEL, 4);
#endif
    }

    if (tx_on) {
#if (TXON_IOMUX_INDEX == 16)
        iomux->REG_008 = SET_BITFIELD(iomux->REG_008, IOMUX_AON_GPIO_P016_SEL, 7);
#elif (TXON_IOMUX_INDEX == 20)
        iomux->REG_00C = SET_BITFIELD(iomux->REG_00C, IOMUX_AON_GPIO_P020_SEL, 7);
#elif (TXON_IOMUX_INDEX == 24)
        iomux->REG_00C = SET_BITFIELD(iomux->REG_00C, IOMUX_AON_GPIO_P024_SEL, 7);
#else
        iomux->REG_008 = SET_BITFIELD(iomux->REG_008, IOMUX_AON_GPIO_P015_SEL, 4);
#endif
    }

    iomux_unlock(lock);
}

void hal_iomux_bt_3wire_tports_init(void)
{
    iomux->REG_054 = (iomux->REG_054 |0xfc);  ///set gpio driver max
    ///select 3wire tports function
    iomux->REG_00C = (iomux->REG_00C& ~(IOMUX_AON_GPIO_P021_SEL_MASK | IOMUX_AON_GPIO_P022_SEL_MASK | IOMUX_AON_GPIO_P023_SEL_MASK))|
        IOMUX_AON_GPIO_P021_SEL(6) | IOMUX_AON_GPIO_P022_SEL(6) | IOMUX_AON_GPIO_P023_SEL(6);
}

static const struct HAL_IOMUX_PIN_FUNCTION_MAP iomux_tport[] = {
/*    {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},*/
    {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
};

int hal_iomux_tportopen(void)
{
    int i;

    for (i=0;i<sizeof(iomux_tport)/sizeof(struct HAL_IOMUX_PIN_FUNCTION_MAP);i++){
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&iomux_tport[i], 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)iomux_tport[i].pin, HAL_GPIO_DIR_OUT, 0);
    }
    return 0;
}

int hal_iomux_tportset(int port)
{
    hal_gpio_pin_set((enum HAL_GPIO_PIN_T)iomux_tport[port].pin);
    return 0;
}

int hal_iomux_tportclr(int port)
{
    hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)iomux_tport[port].pin);
    return 0;
}

#ifdef CHIP_SUBSYS_BTH
static void _hal_iomux_config_bth_spi_slave(uint32_t val)
{
    uint32_t lock;
    uint32_t reg_val;

    lock = iomux_lock();

    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P010_SEL_MASK | IOMUX_AON_GPIO_P011_SEL_MASK |
        IOMUX_AON_GPIO_P012_SEL_MASK | IOMUX_AON_GPIO_P013_SEL_MASK)) | IOMUX_AON_GPIO_P010_SEL(val) | IOMUX_AON_GPIO_P011_SEL(val) |
        IOMUX_AON_GPIO_P012_SEL(val) | IOMUX_AON_GPIO_P013_SEL(val);

    hal_cmu_spi_slave_select(true);

    reg_val = IOMUX_AON_SPI_INTR_RESETN | IOMUX_AON_SPI_INTR_MASK;
    if (val == IOMUX_FUNC_VAL_GPIO) {
        iomux->REG_048 &= ~reg_val;
    } else {
        iomux->REG_048 |= reg_val;
    }

    iomux_unlock(lock);
}
#else
static void _hal_iomux_config_sys_spi_slave(uint32_t val)
{
    uint32_t lock;
    uint32_t reg_val;

    lock = iomux_lock();

    iomux->REG_04C = (iomux->REG_04C & ~(IOMUX_AON_GPIO_P090_SEL_MASK | IOMUX_AON_GPIO_P091_SEL_MASK |
        IOMUX_AON_GPIO_P092_SEL_MASK | IOMUX_AON_GPIO_P093_SEL_MASK)) | IOMUX_AON_GPIO_P090_SEL(val) | IOMUX_AON_GPIO_P091_SEL(val) |
        IOMUX_AON_GPIO_P092_SEL(val) | IOMUX_AON_GPIO_P093_SEL(val);

    hal_cmu_spi_slave_select(false);

    reg_val = IOMUX_AON_SPI_INTR_RESETN | IOMUX_AON_SPI_INTR_MASK;
    if (val == IOMUX_FUNC_VAL_GPIO) {
        iomux->REG_048 &= ~reg_val;
    } else {
        iomux->REG_048 |= reg_val;
    }

    iomux_unlock(lock);
}
#endif

void hal_iomux_set_spi_slave(void)
{
#ifdef CHIP_SUBSYS_BTH
    _hal_iomux_config_bth_spi_slave(2);
#else
    _hal_iomux_config_sys_spi_slave(2);
#endif
}

void hal_iomux_clear_spi_slave(void)
{
#ifdef CHIP_SUBSYS_BTH
    _hal_iomux_config_bth_spi_slave(IOMUX_FUNC_VAL_GPIO);
#else
    _hal_iomux_config_sys_spi_slave(IOMUX_FUNC_VAL_GPIO);
#endif
}

int WEAK hal_pwrkey_set_irq(enum HAL_PWRKEY_IRQ_T type)
{
    return 0;
}

bool WEAK hal_pwrkey_pressed(void)
{
    return 0;
}

bool hal_pwrkey_startup_pressed(void)
{
    return hal_pwrkey_pressed();
}

enum HAL_PWRKEY_IRQ_T WEAK hal_pwrkey_get_irq_state(void)
{
    enum HAL_PWRKEY_IRQ_T state = HAL_PWRKEY_IRQ_NONE;

    return state;
}

void hal_iomux_set_codec_gpio_trigger(enum HAL_IOMUX_PIN_T pin, bool polarity)
{
    int trig_sel = 0;

    if (pin == HAL_IOMUX_PIN_P2_2) {
        trig_sel = 0x1;
    } else if (pin == HAL_IOMUX_PIN_P2_5) {
        trig_sel = 0x0;
    } else {
        ASSERT(false, "%s: bad codec trigger pin: %d", __func__, pin);
    }
    iomux->REG_048 = SET_BITFIELD(iomux->REG_048, IOMUX_AON_CFG_CODEC_TRIG_SEL, trig_sel);
    // polarity: the trigger edge, 1 - rising edge, 0 - falling edge
    if (polarity) {
        iomux->REG_048 &= ~IOMUX_AON_CFG_CODEC_TRIG_POL;
    } else {
        iomux->REG_048 |= IOMUX_AON_CFG_CODEC_TRIG_POL;
    }
}

POSSIBLY_UNUSED static void hal_iomux_set_sys_sdmmc0(void)
{
#if (SDMMC0_IOMUX_INDEX == 66)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_SYS_SDMMC0_CLK,   SDMMC0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},//No pull-up required
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_SYS_SDMMC0_CMD,   SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_SYS_SDMMC0_DATA0, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_SYS_SDMMC0_DATA1, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_2, HAL_IOMUX_FUNC_SYS_SDMMC0_DATA2, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_3, HAL_IOMUX_FUNC_SYS_SDMMC0_DATA3, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
#ifdef SDMMC0_IOMUX_8WIRE
        {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_SYS_SDMMC0_DATA4, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_SYS_SDMMC0_DATA5, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_6, HAL_IOMUX_FUNC_SYS_SDMMC0_DATA6, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_7, HAL_IOMUX_FUNC_SYS_SDMMC0_DATA7, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
#endif
    };

#ifdef SDMMC0_IO_DRV
    for (uint8_t i = 0; i < sizeof(pinmux) / sizeof(pinmux[0]); i++) {
        hal_iomux_set_io_drv(pinmux[i].pin, SDMMC0_IO_DRV);
    }
#endif

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    uint32_t mask;
    uint32_t val;

    mask = IOMUX_AON_GPIO_P000_SEL_MASK | IOMUX_AON_GPIO_P001_SEL_MASK | IOMUX_AON_GPIO_P002_SEL_MASK |
        IOMUX_AON_GPIO_P003_SEL_MASK | IOMUX_AON_GPIO_P006_SEL_MASK | IOMUX_AON_GPIO_P007_SEL_MASK;
    val = IOMUX_AON_GPIO_P000_SEL(8) | IOMUX_AON_GPIO_P001_SEL(8) | IOMUX_AON_GPIO_P002_SEL(8) |
        IOMUX_AON_GPIO_P003_SEL(8) | IOMUX_AON_GPIO_P006_SEL(8) | IOMUX_AON_GPIO_P007_SEL(8);
    iomux->REG_004 = (iomux->REG_004 & ~mask) | val;

#ifdef SDMMC0_IO_DRV
    mask = IOMUX_AON_GPIO_P00_DRV0_SEL_MASK | IOMUX_AON_GPIO_P00_DRV1_SEL_MASK | IOMUX_AON_GPIO_P00_DRV2_SEL_MASK |
        IOMUX_AON_GPIO_P00_DRV3_SEL_MASK | IOMUX_AON_GPIO_P00_DRV6_SEL_MASK | IOMUX_AON_GPIO_P00_DRV7_SEL_MASK;
    val = IOMUX_AON_GPIO_P00_DRV0_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P00_DRV1_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P00_DRV2_SEL(SDMMC0_IO_DRV) |
        IOMUX_AON_GPIO_P00_DRV3_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P00_DRV6_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P00_DRV7_SEL(SDMMC0_IO_DRV);
    iomux->REG_050 = (iomux->REG_050 & ~mask) | val;
#endif

    mask = (1 << HAL_IOMUX_PIN_P0_0) | (1 << HAL_IOMUX_PIN_P0_1) | (1 << HAL_IOMUX_PIN_P0_2) |
        (1 << HAL_IOMUX_PIN_P0_3) | (1 << HAL_IOMUX_PIN_P0_6) | (1 << HAL_IOMUX_PIN_P0_7);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;

    if (SDMMC0_PULLUP_SEL == HAL_IOMUX_PIN_PULLUP_ENABLE) {
        mask = (1 << HAL_IOMUX_PIN_P0_1) | (1 << HAL_IOMUX_PIN_P0_2) |
            (1 << HAL_IOMUX_PIN_P0_3) | (1 << HAL_IOMUX_PIN_P0_6) | (1 << HAL_IOMUX_PIN_P0_7);
        iomux->REG_064 |= mask;
    }
#endif
}

POSSIBLY_UNUSED static void hal_iomux_clear_sys_sdmmc0(void)
{
#if (SDMMC0_IOMUX_INDEX == 66)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_2, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_3, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
#ifdef SDMMC0_IOMUX_8WIRE
        {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_6, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_7, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    uint32_t mask;
    uint32_t val;

    mask = IOMUX_AON_GPIO_P000_SEL_MASK | IOMUX_AON_GPIO_P001_SEL_MASK | IOMUX_AON_GPIO_P002_SEL_MASK |
        IOMUX_AON_GPIO_P003_SEL_MASK | IOMUX_AON_GPIO_P006_SEL_MASK | IOMUX_AON_GPIO_P007_SEL_MASK;
    val = IOMUX_AON_GPIO_P000_SEL(0) | IOMUX_AON_GPIO_P001_SEL(0) | IOMUX_AON_GPIO_P002_SEL(0) |
        IOMUX_AON_GPIO_P003_SEL(0) | IOMUX_AON_GPIO_P006_SEL(0) | IOMUX_AON_GPIO_P007_SEL(0);
    iomux->REG_004 = (iomux->REG_004 & ~mask) | val;

    mask = (1 << HAL_IOMUX_PIN_P0_0) | (1 << HAL_IOMUX_PIN_P0_1) | (1 << HAL_IOMUX_PIN_P0_2) |
        (1 << HAL_IOMUX_PIN_P0_3) | (1 << HAL_IOMUX_PIN_P0_6) | (1 << HAL_IOMUX_PIN_P0_7);
    // Clear pullup
    iomux->REG_064 &= ~mask;

    if (SDMMC0_CLEAR_RES_SEL == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
        // pulldown enable
        iomux->REG_06C |= mask;
    } else {
        mask = (1 << HAL_IOMUX_PIN_P0_1) | (1 << HAL_IOMUX_PIN_P0_2) |
            (1 << HAL_IOMUX_PIN_P0_3) | (1 << HAL_IOMUX_PIN_P0_6) | (1 << HAL_IOMUX_PIN_P0_7);
        // Clear pulldown except clk
        iomux->REG_06C = (iomux->REG_06C & ~mask) | (1 << HAL_IOMUX_PIN_P0_0);
    }
#endif
}

POSSIBLY_UNUSED static void hal_iomux_set_bth_sdmmc0(void)
{
#if (SDMMC0_IOMUX_INDEX == 66)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_BTH_SDMMC0_CLK,   SDMMC0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},//No pull-up required
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_BTH_SDMMC0_CMD,   SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA0, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA1, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_2, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA2, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_3, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA3, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
#ifdef SDMMC0_IOMUX_8WIRE
        {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA4, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA5, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_6, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA6, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
        {HAL_IOMUX_PIN_P7_7, HAL_IOMUX_FUNC_BTH_SDMMC0_DATA7, SDMMC0_VOLTAGE_SEL, SDMMC0_PULLUP_SEL},
#endif
    };

#ifdef SDMMC0_IO_DRV
    for (uint8_t i = 0; i < sizeof(pinmux) / sizeof(pinmux[0]); i++) {
        hal_iomux_set_io_drv(pinmux[i].pin, SDMMC0_IO_DRV);
    }
#endif

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    uint32_t mask;
    uint32_t val;

    mask = IOMUX_AON_GPIO_P032_SEL_MASK | IOMUX_AON_GPIO_P033_SEL_MASK | IOMUX_AON_GPIO_P034_SEL_MASK |
        IOMUX_AON_GPIO_P035_SEL_MASK | IOMUX_AON_GPIO_P036_SEL_MASK | IOMUX_AON_GPIO_P037_SEL_MASK;
    val = IOMUX_AON_GPIO_P032_SEL(7) | IOMUX_AON_GPIO_P033_SEL(7) | IOMUX_AON_GPIO_P034_SEL(7) |
        IOMUX_AON_GPIO_P035_SEL(7) | IOMUX_AON_GPIO_P036_SEL(7) | IOMUX_AON_GPIO_P037_SEL(7);
    iomux->REG_010 = (iomux->REG_010 & ~mask) | val;

#ifdef SDMMC0_IO_DRV
    mask = IOMUX_AON_GPIO_P03_DRV2_SEL_MASK | IOMUX_AON_GPIO_P03_DRV3_SEL_MASK | IOMUX_AON_GPIO_P03_DRV4_SEL_MASK |
        IOMUX_AON_GPIO_P03_DRV5_SEL_MASK | IOMUX_AON_GPIO_P03_DRV6_SEL_MASK | IOMUX_AON_GPIO_P03_DRV7_SEL_MASK;
    val = IOMUX_AON_GPIO_P03_DRV2_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P03_DRV3_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P03_DRV4_SEL(SDMMC0_IO_DRV) |
        IOMUX_AON_GPIO_P03_DRV5_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P03_DRV6_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P03_DRV7_SEL(SDMMC0_IO_DRV);
    iomux->REG_054 = (iomux->REG_054 & ~mask) | val;
#endif

    mask = (1 << HAL_IOMUX_PIN_P3_2) | (1 << HAL_IOMUX_PIN_P3_3) | (1 << HAL_IOMUX_PIN_P3_4) |
        (1 << HAL_IOMUX_PIN_P3_5) | (1 << HAL_IOMUX_PIN_P3_6) | (1 << HAL_IOMUX_PIN_P3_7);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;

    if (SDMMC0_PULLUP_SEL == HAL_IOMUX_PIN_PULLUP_ENABLE) {
        mask = (1 << HAL_IOMUX_PIN_P3_3) | (1 << HAL_IOMUX_PIN_P3_4) |
            (1 << HAL_IOMUX_PIN_P3_5) | (1 << HAL_IOMUX_PIN_P3_6) | (1 << HAL_IOMUX_PIN_P3_7);
        iomux->REG_064 |= mask;
    }
#endif
}

POSSIBLY_UNUSED static void hal_iomux_clear_bth_sdmmc0(void)
{
#if (SDMMC0_IOMUX_INDEX == 66)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_2, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_3, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
#ifdef SDMMC0_IOMUX_8WIRE
        {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_6, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
        {HAL_IOMUX_PIN_P7_7, HAL_IOMUX_FUNC_AS_GPIO, SDMMC0_VOLTAGE_SEL, SDMMC0_CLEAR_RES_SEL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    uint32_t mask;
    uint32_t val;

    mask = IOMUX_AON_GPIO_P032_SEL_MASK | IOMUX_AON_GPIO_P033_SEL_MASK | IOMUX_AON_GPIO_P034_SEL_MASK |
        IOMUX_AON_GPIO_P035_SEL_MASK | IOMUX_AON_GPIO_P036_SEL_MASK | IOMUX_AON_GPIO_P037_SEL_MASK;
    val = IOMUX_AON_GPIO_P032_SEL(0) | IOMUX_AON_GPIO_P033_SEL(0) | IOMUX_AON_GPIO_P034_SEL(0) |
        IOMUX_AON_GPIO_P035_SEL(0) | IOMUX_AON_GPIO_P036_SEL(0) | IOMUX_AON_GPIO_P037_SEL(0);
    iomux->REG_010 = (iomux->REG_010 & ~mask) | val;

    mask = (1 << HAL_IOMUX_PIN_P3_2) | (1 << HAL_IOMUX_PIN_P3_3) | (1 << HAL_IOMUX_PIN_P3_4) |
        (1 << HAL_IOMUX_PIN_P3_5) | (1 << HAL_IOMUX_PIN_P3_6) | (1 << HAL_IOMUX_PIN_P3_7);
    // Clear pullup
    iomux->REG_064 &= ~mask;

    if (SDMMC0_CLEAR_RES_SEL == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
        // pulldown enable
        iomux->REG_06C |= mask;
    } else {
        mask = (1 << HAL_IOMUX_PIN_P3_3) | (1 << HAL_IOMUX_PIN_P3_4) |
            (1 << HAL_IOMUX_PIN_P3_5) | (1 << HAL_IOMUX_PIN_P3_6) | (1 << HAL_IOMUX_PIN_P3_7);
        // Clear pulldown except clk
        iomux->REG_06C = (iomux->REG_06C & ~mask) | (1 << HAL_IOMUX_PIN_P3_2);
    }
#endif
}

void hal_iomux_set_sdmmc0(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_set_bth_sdmmc0();
#else
    hal_iomux_set_sys_sdmmc0();
#endif
}

void hal_iomux_clear_sdmmc0(void)
{
#ifdef CHIP_SUBSYS_BTH
    hal_iomux_clear_bth_sdmmc0();
#else
    hal_iomux_clear_sys_sdmmc0();
#endif
}

void hal_iomux_set_sdmmc0_dt_n_out_group(int enable)
{
}

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
void hal_iomux_set_sdmmc1(void) __attribute__((alias("hal_iomux_set_sys_sdmmc0")));
void hal_iomux_clear_sdmmc1(void) __attribute__((alias("hal_iomux_clear_sys_sdmmc0")));
#endif

void hal_iomux_single_wire_sens_uart_tx(uint32_t uart)
{
}

void hal_iomux_single_wire_sens_uart_rx(uint32_t uart)
{
}

void hal_iomux_single_wire_bth_uart_rx(uint32_t uart)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_uart[] = {
#ifdef SINGLE_WIRE_UART_PMU
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_BTH_UART1_RX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_BTH_UART1_TX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P3_0, HAL_IOMUX_FUNC_BTH_UART1_RX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#if defined(SINGLE_WIRE_UART_PMU) && defined(BTH_AS_MAIN_MCU) && defined(UARTCOM_DYNAMIC_IOMUX_INDEX)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_uart_02[] = {
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_BTH_UART2_RX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_BTH_UART2_TX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };
#endif

#ifndef SINGLE_WIRE_UART_PMU
    iomux->REG_0A0 &= ~IOMUX_AON_UART1_HALFN_BTH;
#endif

#if defined(SINGLE_WIRE_UART_PMU) && defined(BTH_AS_MAIN_MCU) && defined(UARTCOM_DYNAMIC_IOMUX_INDEX)
    if (pmu_get_uartcom_iomux_index() == pinmux_uart_02[0].pin) {
        hal_iomux_init(pinmux_uart_02, ARRAY_SIZE(pinmux_uart_02));
    }
    else
#endif
    {
        hal_iomux_init(pinmux_uart, ARRAY_SIZE(pinmux_uart));
    }

#if defined(SINGLE_WIRE_UART_PMU) && defined(BTH_AS_MAIN_MCU)
    pmu_uart_enable();
#endif
}

void hal_iomux_single_wire_bth_uart_tx(uint32_t uart)
{
}

void hal_iomux_single_wire_sys_uart_rx(uint32_t uart)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_uart[] = {
#ifdef SINGLE_WIRE_UART_PMU
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P3_0, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#ifndef SINGLE_WIRE_UART_PMU
    iomux->REG_09C &= ~IOMUX_AON_UART1_HALFN_SYS;
#endif

    hal_iomux_init(pinmux_uart, ARRAY_SIZE(pinmux_uart));

#ifdef SINGLE_WIRE_UART_PMU
    pmu_uart_enable();
#endif
}

void hal_iomux_single_wire_sys_uart_tx(uint32_t uart)
{
}

void hal_iomux_single_wire_uart_rx(uint32_t uart)
{
#ifdef CHIP_SUBSYS_SENS
    hal_iomux_single_wire_sens_uart_rx(uart);
#elif defined(CHIP_SUBSYS_BTH)
    hal_iomux_single_wire_bth_uart_rx(uart);
#else
    hal_iomux_single_wire_sys_uart_rx(uart);
#endif
}

void hal_iomux_single_wire_uart_tx(uint32_t uart)
{
#ifdef CHIP_SUBSYS_SENS
    hal_iomux_single_wire_sens_uart_tx(uart);
#elif defined(CHIP_SUBSYS_BTH)
    hal_iomux_single_wire_bth_uart_tx(uart);
#else
    hal_iomux_single_wire_sys_uart_tx(uart);
#endif
}

enum HAL_IOMUX_PIN_T hal_iomux_get_single_wire_irq_pin(uint32_t uart)
{
    enum HAL_IOMUX_PIN_T pin = HAL_IOMUX_PIN_NUM;

#ifdef CHIP_SUBSYS_SENS
#elif defined(CHIP_SUBSYS_BTH)
#ifdef SINGLE_WIRE_UART_PMU
#if defined(UARTCOM_DYNAMIC_IOMUX_INDEX) && defined(BTH_AS_MAIN_MCU)
    if (uart == HAL_UART_ID_1 || uart == HAL_UART_ID_2) {
        pin = pmu_get_uartcom_iomux_index();
    }
#else
    if (uart == HAL_UART_ID_1) {
        pin = HAL_IOMUX_PIN_P1_0;
    }
#endif
#else // !defined(SINGLE_WIRE_UART_PMU)
    if (uart == HAL_UART_ID_1) {
        pin = HAL_IOMUX_PIN_P3_0;
    }
#endif
#else // M55
#ifdef SINGLE_WIRE_UART_PMU
    if (uart == HAL_UART_ID_1) {
        pin = HAL_IOMUX_PIN_P1_0;
    }
#else
    if (uart == HAL_UART_ID_1) {
        pin = HAL_IOMUX_PIN_P3_0;
    }
#endif
#endif

    return pin;
}

static const struct HAL_IOMUX_PIN_FUNCTION_MAP dsi_te0_pinmux[] = {
#if (LCDTE0_IOMUX_INDEX == 20)
    {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_LCD_TE0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#else
    {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_LCD_TE0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#endif
};

void hal_iomux_set_dsi_te(void)
{
    hal_iomux_init(dsi_te0_pinmux, ARRAY_SIZE(dsi_te0_pinmux));
}

enum HAL_IOMUX_PIN_T hal_iomux_get_dsi_te_pin(void)
{
    return dsi_te0_pinmux[0].pin;
}

static const struct HAL_IOMUX_PIN_FUNCTION_MAP dsi_te1_pinmux[] = {
    {HAL_IOMUX_PIN_P9_7, HAL_IOMUX_FUNC_LCD_TE1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
};

void hal_iomux_set_dsi_te1(void)
{
    hal_iomux_init(dsi_te1_pinmux, ARRAY_SIZE(dsi_te1_pinmux));
}

enum HAL_IOMUX_PIN_T hal_iomux_get_dsi_te1_pin(void)
{
    return dsi_te1_pinmux[0].pin;
}

void hal_iomux_set_qspilcd0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (QSPILCD0_IOMUX_INDEX == 60)
        {HAL_IOMUX_PIN_P6_0, HAL_IOMUX_FUNC_QSPILCD0_CS0,  HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_1, HAL_IOMUX_FUNC_QSPILCD0_CLK,  HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_QSPILCD0_DIO0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_3, HAL_IOMUX_FUNC_QSPILCD0_DIO1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_QSPILCD0_DIO2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_QSPILCD0_DIO3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#elif (QSPILCD0_IOMUX_INDEX == 110)
        {HAL_IOMUX_PIN_P11_0, HAL_IOMUX_FUNC_QSPILCD0_CS0,  HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P11_1, HAL_IOMUX_FUNC_QSPILCD0_CLK,  HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P11_2, HAL_IOMUX_FUNC_QSPILCD0_DIO0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P11_3, HAL_IOMUX_FUNC_QSPILCD0_DIO1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P11_4, HAL_IOMUX_FUNC_QSPILCD0_DIO2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P11_5, HAL_IOMUX_FUNC_QSPILCD0_DIO3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_QSPILCD0_CS0,  HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_QSPILCD0_CLK,  HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_QSPILCD0_DIO0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_QSPILCD0_DIO1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_QSPILCD0_DIO2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_QSPILCD0_DIO3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#endif
    };
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));

    uint32_t lock = iomux_lock();
    for (uint8_t i = 0; i < ARRAY_SIZE(pinmux); i++) {
        hal_iomux_set_io_drv(pinmux[i].pin, 0xF);
    }
    iomux_unlock(lock);
}

void hal_iomux_set_qspilcd1(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P6_0, HAL_IOMUX_FUNC_QSPILCD1_CS0,  HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_1, HAL_IOMUX_FUNC_QSPILCD1_CLK,  HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_QSPILCD1_DIO0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_3, HAL_IOMUX_FUNC_QSPILCD1_DIO1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_QSPILCD1_DIO2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_QSPILCD1_DIO3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));

    uint32_t lock = iomux_lock();
    for (uint8_t i = 0; i < ARRAY_SIZE(pinmux); i++) {
        hal_iomux_set_io_drv(pinmux[i].pin, 0xF);
    }
    iomux_unlock(lock);
}

void hal_iomux_set_rgblcd0(void)
{
    enum HAL_IOMUX_PIN_T pins[] = {
        HAL_IOMUX_PIN_P4_0, HAL_IOMUX_PIN_P4_1, HAL_IOMUX_PIN_P4_2, HAL_IOMUX_PIN_P4_3,
        HAL_IOMUX_PIN_P4_4, HAL_IOMUX_PIN_P4_5, HAL_IOMUX_PIN_P4_6, HAL_IOMUX_PIN_P4_7,
        HAL_IOMUX_PIN_P5_0, HAL_IOMUX_PIN_P5_1, HAL_IOMUX_PIN_P5_2, HAL_IOMUX_PIN_P5_3,
        HAL_IOMUX_PIN_P5_4, HAL_IOMUX_PIN_P5_5, HAL_IOMUX_PIN_P5_6, HAL_IOMUX_PIN_P5_7,
        HAL_IOMUX_PIN_P6_0, HAL_IOMUX_PIN_P6_1, HAL_IOMUX_PIN_P6_2, HAL_IOMUX_PIN_P6_3,
        HAL_IOMUX_PIN_P6_4, HAL_IOMUX_PIN_P6_5, HAL_IOMUX_PIN_P6_6, HAL_IOMUX_PIN_P6_7,
        HAL_IOMUX_PIN_P7_0, HAL_IOMUX_PIN_P7_1, HAL_IOMUX_PIN_P7_2, HAL_IOMUX_PIN_P7_3,
    };
    uint32_t lock = iomux_lock();
    /* PIN 40 ~ 47: PCLK, VSYNC, HSYNC, DEN, D00 ~ D03 */
    iomux->REG_014 = IOMUX_AON_GPIO_P040_SEL(7) | IOMUX_AON_GPIO_P041_SEL(7) |
                     IOMUX_AON_GPIO_P042_SEL(7) | IOMUX_AON_GPIO_P043_SEL(7) |
                     IOMUX_AON_GPIO_P044_SEL(7) | IOMUX_AON_GPIO_P045_SEL(7) |
                     IOMUX_AON_GPIO_P046_SEL(7) | IOMUX_AON_GPIO_P047_SEL(7);
    /* PIN 50 ~ 57: D04 ~ D11 */
    iomux->REG_018 = IOMUX_AON_GPIO_P050_SEL(7) | IOMUX_AON_GPIO_P051_SEL(7) |
                     IOMUX_AON_GPIO_P052_SEL(7) | IOMUX_AON_GPIO_P053_SEL(7) |
                     IOMUX_AON_GPIO_P054_SEL(7) | IOMUX_AON_GPIO_P055_SEL(7) |
                     IOMUX_AON_GPIO_P056_SEL(7) | IOMUX_AON_GPIO_P057_SEL(7);
    /* PIN 60 ~ 67: D12 ~ D19 */
    iomux->REG_01C = IOMUX_AON_GPIO_P060_SEL(7) | IOMUX_AON_GPIO_P061_SEL(7) |
                     IOMUX_AON_GPIO_P062_SEL(7) | IOMUX_AON_GPIO_P063_SEL(7) |
                     IOMUX_AON_GPIO_P064_SEL(7) | IOMUX_AON_GPIO_P065_SEL(7) |
                     IOMUX_AON_GPIO_P066_SEL(7) | IOMUX_AON_GPIO_P067_SEL(7);
    /* PIN 70 ~ 73: D20 ~ D23 */
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P070_SEL_MASK | IOMUX_AON_GPIO_P071_SEL_MASK |
                                         IOMUX_AON_GPIO_P072_SEL_MASK | IOMUX_AON_GPIO_P073_SEL_MASK)) |
                     IOMUX_AON_GPIO_P070_SEL(7) | IOMUX_AON_GPIO_P071_SEL(7) |
                     IOMUX_AON_GPIO_P072_SEL(7) | IOMUX_AON_GPIO_P073_SEL(7);

    /* clear pullup & pulldown */
    iomux->REG_068 &= ~(IOMUX_AON_R_GPIO_P04_PU_MASK | IOMUX_AON_R_GPIO_P05_PU_MASK |
                        IOMUX_AON_R_GPIO_P06_PU_MASK | IOMUX_AON_R_GPIO_P07_PU(0xf));
    iomux->REG_070 &= ~(IOMUX_AON_R_GPIO_P04_PD_MASK | IOMUX_AON_R_GPIO_P05_PD_MASK |
                        IOMUX_AON_R_GPIO_P06_PD_MASK | IOMUX_AON_R_GPIO_P07_PD(0xf));

    /* set drive strength */
    for (uint8_t i = 0; i < ARRAY_SIZE(pins); i++) {
        hal_iomux_set_io_drv(pins[i], 0xF);
    }
    iomux_unlock(lock);
}

BOOT_TEXT_FLASH_LOC
void hal_iomux_set_flash2_qspi(void)
{
    uint32_t mask;
#ifdef FLASH2_IOMUX_8WIRE
    uint32_t val;
#endif
    uint32_t lock;

    lock = iomux_lock();

#if (FLASH2_IOMUX_INDEX == 60)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P060_SEL_MASK | IOMUX_AON_GPIO_P061_SEL_MASK |
                        IOMUX_AON_GPIO_P062_SEL_MASK | IOMUX_AON_GPIO_P063_SEL_MASK | IOMUX_AON_GPIO_P064_SEL_MASK |
                        IOMUX_AON_GPIO_P065_SEL_MASK)) |
                    IOMUX_AON_GPIO_P060_SEL(3) | IOMUX_AON_GPIO_P061_SEL(3) | IOMUX_AON_GPIO_P062_SEL(3) |
                    IOMUX_AON_GPIO_P063_SEL(3) | IOMUX_AON_GPIO_P064_SEL(3) | IOMUX_AON_GPIO_P065_SEL(3);

    mask = ((1 << (HAL_IOMUX_PIN_P6_0 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0)));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;

#ifdef FLASH2_IOMUX_8WIRE
    mask = IOMUX_AON_GPIO_P111_SEL_MASK | IOMUX_AON_GPIO_P112_SEL_MASK | IOMUX_AON_GPIO_P113_SEL_MASK |
        IOMUX_AON_GPIO_P114_SEL_MASK | IOMUX_AON_GPIO_P115_SEL_MASK;
    val = IOMUX_AON_GPIO_P111_SEL(1) | IOMUX_AON_GPIO_P112_SEL(1) | IOMUX_AON_GPIO_P113_SEL(1) |
        IOMUX_AON_GPIO_P114_SEL(1) | IOMUX_AON_GPIO_P115_SEL(1);

    // SCK1
    //mask |= IOMUX_AON_GPIO_P110_SEL_MASK;
    //val |= IOMUX_AON_GPIO_P110_SEL(1);

    iomux->REG_07C = (iomux->REG_07C & ~mask) | val;

    mask = (1 << (HAL_IOMUX_PIN_P11_1 - HAL_IOMUX_PIN_P8_0)) | (1 << (HAL_IOMUX_PIN_P11_2 - HAL_IOMUX_PIN_P8_0)) |
        (1 << (HAL_IOMUX_PIN_P11_3 - HAL_IOMUX_PIN_P8_0)) | (1 << (HAL_IOMUX_PIN_P11_4 - HAL_IOMUX_PIN_P8_0)) |
        (1 << (HAL_IOMUX_PIN_P11_5 - HAL_IOMUX_PIN_P8_0));
    // SCK1
    //mask |= (1 << (HAL_IOMUX_PIN_P11_0 - HAL_IOMUX_PIN_P8_0));
    // Clear pullup
    iomux->REG_080 &= ~mask;
    // Clear pulldown
    iomux->REG_084 &= ~mask;
#endif
#else
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P010_SEL_MASK | IOMUX_AON_GPIO_P011_SEL_MASK |
                        IOMUX_AON_GPIO_P012_SEL_MASK | IOMUX_AON_GPIO_P013_SEL_MASK | IOMUX_AON_GPIO_P014_SEL_MASK |
                        IOMUX_AON_GPIO_P015_SEL_MASK)) |
                    IOMUX_AON_GPIO_P010_SEL(7) | IOMUX_AON_GPIO_P011_SEL(7) | IOMUX_AON_GPIO_P012_SEL(7) |
                    IOMUX_AON_GPIO_P013_SEL(7) | IOMUX_AON_GPIO_P014_SEL(7) | IOMUX_AON_GPIO_P015_SEL(7);

    mask = ((1 << HAL_IOMUX_PIN_P1_0) | (1 << HAL_IOMUX_PIN_P1_1) | (1 << HAL_IOMUX_PIN_P1_2) |
           (1 << HAL_IOMUX_PIN_P1_3) | (1 << HAL_IOMUX_PIN_P1_4) | (1 << HAL_IOMUX_PIN_P1_5));
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;

#ifdef FLASH2_IOMUX_8WIRE
    mask = IOMUX_AON_GPIO_P041_SEL_MASK | IOMUX_AON_GPIO_P042_SEL_MASK | IOMUX_AON_GPIO_P043_SEL_MASK |
        IOMUX_AON_GPIO_P044_SEL_MASK | IOMUX_AON_GPIO_P045_SEL_MASK;
    val = IOMUX_AON_GPIO_P041_SEL(5) | IOMUX_AON_GPIO_P042_SEL(5) | IOMUX_AON_GPIO_P043_SEL(5) |
        IOMUX_AON_GPIO_P044_SEL(5) | IOMUX_AON_GPIO_P045_SEL(5);

    // SCK1
    //mask |= IOMUX_AON_GPIO_P040_SEL_MASK;
    //val |= IOMUX_AON_GPIO_P040_SEL(5);

    iomux->REG_014 = (iomux->REG_014 & ~mask) | val;

    mask = ((1 << (HAL_IOMUX_PIN_P4_1 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P4_2 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P4_3 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P4_4 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P4_5 - HAL_IOMUX_PIN_P4_0)));
    //mask |= (1 << (HAL_IOMUX_PIN_P4_0 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#endif
#endif

    iomux_unlock(lock);
}

BOOT_TEXT_FLASH_LOC
void hal_iomux_clear_flash2_qspi(void)
{
    uint32_t mask;
#ifdef FLASH2_IOMUX_8WIRE
    uint32_t val;
#endif
    uint32_t lock;

    lock = iomux_lock();

#if (FLASH2_IOMUX_INDEX == 60)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P060_SEL_MASK | IOMUX_AON_GPIO_P061_SEL_MASK |
                        IOMUX_AON_GPIO_P062_SEL_MASK | IOMUX_AON_GPIO_P063_SEL_MASK | IOMUX_AON_GPIO_P064_SEL_MASK |
                        IOMUX_AON_GPIO_P065_SEL_MASK)) |
                    IOMUX_AON_GPIO_P060_SEL(0) | IOMUX_AON_GPIO_P061_SEL(0) | IOMUX_AON_GPIO_P062_SEL(0) |
                    IOMUX_AON_GPIO_P063_SEL(0) | IOMUX_AON_GPIO_P064_SEL(0) | IOMUX_AON_GPIO_P065_SEL(0);

    mask = ((1 << (HAL_IOMUX_PIN_P6_0 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0)));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Set pulldown
    iomux->REG_070 |= mask;

#ifdef FLASH2_IOMUX_8WIRE
    mask = IOMUX_AON_GPIO_P111_SEL_MASK | IOMUX_AON_GPIO_P112_SEL_MASK | IOMUX_AON_GPIO_P113_SEL_MASK |
        IOMUX_AON_GPIO_P114_SEL_MASK | IOMUX_AON_GPIO_P115_SEL_MASK;
    val = IOMUX_AON_GPIO_P111_SEL(0) | IOMUX_AON_GPIO_P112_SEL(0) | IOMUX_AON_GPIO_P113_SEL(0) |
        IOMUX_AON_GPIO_P114_SEL(0) | IOMUX_AON_GPIO_P115_SEL(0);

    // SCK1
    //mask |= IOMUX_AON_GPIO_P110_SEL_MASK;
    //val |= IOMUX_AON_GPIO_P110_SEL(0);

    iomux->REG_07C = (iomux->REG_07C & ~mask) | val;

    mask = (1 << (HAL_IOMUX_PIN_P11_1 - HAL_IOMUX_PIN_P8_0)) | (1 << (HAL_IOMUX_PIN_P11_2 - HAL_IOMUX_PIN_P8_0)) |
        (1 << (HAL_IOMUX_PIN_P11_3 - HAL_IOMUX_PIN_P8_0)) | (1 << (HAL_IOMUX_PIN_P11_4 - HAL_IOMUX_PIN_P8_0)) |
        (1 << (HAL_IOMUX_PIN_P11_5 - HAL_IOMUX_PIN_P8_0));
    // SCK1
    //mask |= (1 << (HAL_IOMUX_PIN_P11_0 - HAL_IOMUX_PIN_P8_0));
    // Clear pullup
    iomux->REG_080 &= ~mask;
    // Set pulldown
    iomux->REG_084 |= mask;
#endif
#else
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P010_SEL_MASK | IOMUX_AON_GPIO_P011_SEL_MASK |
                        IOMUX_AON_GPIO_P012_SEL_MASK | IOMUX_AON_GPIO_P013_SEL_MASK | IOMUX_AON_GPIO_P014_SEL_MASK |
                        IOMUX_AON_GPIO_P015_SEL_MASK)) |
                    IOMUX_AON_GPIO_P010_SEL(0) | IOMUX_AON_GPIO_P011_SEL(0) | IOMUX_AON_GPIO_P012_SEL(0) |
                    IOMUX_AON_GPIO_P013_SEL(0) | IOMUX_AON_GPIO_P014_SEL(0) | IOMUX_AON_GPIO_P015_SEL(0);

    mask = ((1 << HAL_IOMUX_PIN_P1_0) | (1 << HAL_IOMUX_PIN_P1_1) | (1 << HAL_IOMUX_PIN_P1_2) |
           (1 << HAL_IOMUX_PIN_P1_3) | (1 << HAL_IOMUX_PIN_P1_4) | (1 << HAL_IOMUX_PIN_P1_5));
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Set pulldown
    iomux->REG_06C |= mask;

#ifdef FLASH2_IOMUX_8WIRE
    mask = IOMUX_AON_GPIO_P041_SEL_MASK | IOMUX_AON_GPIO_P042_SEL_MASK | IOMUX_AON_GPIO_P043_SEL_MASK |
        IOMUX_AON_GPIO_P044_SEL_MASK | IOMUX_AON_GPIO_P045_SEL_MASK;
    val = IOMUX_AON_GPIO_P041_SEL(0) | IOMUX_AON_GPIO_P042_SEL(0) | IOMUX_AON_GPIO_P043_SEL(0) |
        IOMUX_AON_GPIO_P044_SEL(0) | IOMUX_AON_GPIO_P045_SEL(0);

    // SCK1
    //mask |= IOMUX_AON_GPIO_P040_SEL_MASK;
    //val |= IOMUX_AON_GPIO_P040_SEL(0);

    iomux->REG_014 = (iomux->REG_014 & ~mask) | val;

    mask = ((1 << (HAL_IOMUX_PIN_P4_1 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P4_2 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P4_3 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P4_4 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P4_5 - HAL_IOMUX_PIN_P4_0)));
    //mask |= (1 << (HAL_IOMUX_PIN_P4_0 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Set pulldown
    iomux->REG_070 |= mask;
#endif
#endif

    iomux_unlock(lock);
}

void hal_iomux_set_wifi_switch(uint32_t gpio_index)
{
    uint32_t lock;

    lock = iomux_lock();

    if ((0 <= gpio_index) && (gpio_index <= 7)) {

        iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P000_SEL_MASK << (gpio_index - 0) * 4)) | (IOMUX_AON_GPIO_P000_SEL(4) << (gpio_index - 0) * 4);

    } else if ((24 <= gpio_index) && (gpio_index <= 27)) {

        iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P024_SEL_MASK << (gpio_index - 24) * 4)) | (IOMUX_AON_GPIO_P024_SEL(6) << (gpio_index - 24) * 4);

    } else if ((30 <= gpio_index) && (gpio_index <= 31)) {

        iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P030_SEL_MASK << (gpio_index - 30) * 4)) | (IOMUX_AON_GPIO_P030_SEL(5) << (gpio_index - 30) * 4);

    } else {
        ASSERT(false, "%s: gpio %d can not use wifi sw", __func__, gpio_index);
    }

    iomux_unlock(lock);
}

#ifdef WIFI_RF_SW_IO_SELECT
static enum HAL_IOMUX_RF_SWITCH_USER_T switch_user_map;

#if (WIFI_DRV_BOARD_CFG == 1)
#define BT_WIFI_SWITCH_PIN      HAL_IOMUX_PIN_NUM
#define BT_WIFI_SWITCH_PIN_NUM  HAL_IOMUX_PIN_NUM
#elif (WIFI_DRV_BOARD_CFG == 4)
#define BT_WIFI_SWITCH_PIN      HAL_IOMUX_PIN_P2_6
#define BT_WIFI_SWITCH_PIN_NUM  26
#else
#define BT_WIFI_SWITCH_PIN      HAL_IOMUX_PIN_P2_6
#define BT_WIFI_SWITCH_PIN_NUM  26
#endif
#endif //WIFI_RF_SW_IO_SELECT

void hal_iomux_set_rf_switch(enum HAL_IOMUX_RF_SWITCH_USER_T user, bool power_on)
{
#ifdef WIFI_RF_SW_IO_SELECT
    POSSIBLY_UNUSED bool power_change = false, gpio_direct_bt = false, gpio_direct_wifi = false;

    if (BT_WIFI_SWITCH_PIN == HAL_IOMUX_PIN_NUM) {
        return;
    }

    if (power_on) {
        if (switch_user_map == 0) {
            power_change = true;
        }
        switch_user_map |= user;
    } else {
        switch_user_map &= ~user;
        if (switch_user_map == 0) {
            power_change = true;
        }
    }

    if (switch_user_map == HAL_IOMUX_RF_SWITCH_USER_BT) // bt only mode
        gpio_direct_bt = true;
    else if (switch_user_map == HAL_IOMUX_RF_SWITCH_USER_WIFI) // wifi only mode
        gpio_direct_wifi = true;

    TRACE(1, "%s IO_SELECT:%d. user:%u, power:%u ", __FUNCTION__, WIFI_RF_SW_IO_SELECT, user, power_on);
    TRACE(1, "%s switch_user_map:0x%x power_change:%u, gpio_direct_bt:%u ", __FUNCTION__, switch_user_map, power_change, gpio_direct_bt);
#if (WIFI_RF_SW_IO_SELECT == 1 || WIFI_RF_SW_IO_SELECT == 2)
    if (switch_user_map) {
        if (gpio_direct_bt || gpio_direct_wifi) {
            const struct HAL_IOMUX_PIN_FUNCTION_MAP wifi_powert_ctrl_pinmux[] = {
                {BT_WIFI_SWITCH_PIN, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
            };
            hal_iomux_init(wifi_powert_ctrl_pinmux, ARRAY_SIZE(wifi_powert_ctrl_pinmux));

            if (gpio_direct_bt)
                hal_gpio_pin_set_dir(BT_WIFI_SWITCH_PIN, HAL_GPIO_DIR_OUT, 1);
            else
                hal_gpio_pin_set_dir(BT_WIFI_SWITCH_PIN, HAL_GPIO_DIR_OUT, 0);
        } else {
                hal_iomux_set_wifi_switch(BT_WIFI_SWITCH_PIN_NUM);
        }
    }
#elif (WIFI_RF_SW_IO_SELECT == 3)
    if (switch_user_map) {
        if (gpio_direct_bt || gpio_direct_wifi) {
            const struct HAL_IOMUX_PIN_FUNCTION_MAP wifi_powert_ctrl_pinmux[] = {
                {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
            };
            hal_iomux_init(wifi_powert_ctrl_pinmux, ARRAY_SIZE(wifi_powert_ctrl_pinmux));

            if (gpio_direct_bt)
                hal_gpio_pin_set_dir(HAL_IOMUX_PIN_P0_1, HAL_GPIO_DIR_OUT, 1);
            else
                hal_gpio_pin_set_dir(HAL_IOMUX_PIN_P0_1, HAL_GPIO_DIR_OUT, 0);
        } else {
                hal_iomux_set_wifi_switch(1);
        }
    }
#endif
#endif /*WIFI_RF_SW_IO_SELECT*/
}

void hal_iomux_set_lm_sensor0(void)
{
#if defined(CHIP_SUBSYS_BTH)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_BTH_DNTC_IN, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_BTH_DNTC_OUT, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#endif
}

void hal_iomux_clear_lm_sensor0(void)
{
#if defined(CHIP_SUBSYS_BTH)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)HAL_IOMUX_PIN_P1_6, HAL_GPIO_DIR_IN, 0);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)HAL_IOMUX_PIN_P1_7, HAL_GPIO_DIR_IN, 0);
#endif
}

void hal_iomux_set_qspi(void)
{
#if (QSPI_IOMUX_INDEX == 60)
    hal_cmu_qspi_iomux_sel(1);
    hal_iomux_set_qspilcd1();
#else
    hal_cmu_qspi_iomux_sel(0);
    hal_iomux_set_qspilcd0();
#endif
}

void hal_iomux_set_analog_io(enum HAL_IOMUX_PIN_T pin)
{
    uint32_t lock;
    lock = iomux_lock();

    if ((HAL_IOMUX_PIN_P0_0 <= pin) && (pin <= HAL_IOMUX_PIN_P3_7)) {
        iomux->REG_088 |= (1 << pin);    //set pin's agpio_en
        iomux->REG_064 &= ~(1 << pin);   //clr pin's r_gpio_pin_pu
        iomux->REG_06C &= ~(1 << pin);   //clr pin's r_gpio_pin_pd
    } else if ((HAL_IOMUX_PIN_P4_0 <= pin) && (pin <= HAL_IOMUX_PIN_P7_7)) {
        iomux->REG_08C |= (1 << (pin%32));    //set pin's agpio_en
        iomux->REG_068 &= ~(1 << (pin%32));   //clr pin's r_gpio_pin_pu
        iomux->REG_070 &= ~(1 << (pin%32));   //clr pin's r_gpio_pin_pd
    } else if ((HAL_IOMUX_PIN_P8_0 <= pin) && (pin <= HAL_IOMUX_PIN_P11_7)) {
        iomux->REG_090 |= (1 << (pin%32));    //set pin's agpio_en
        iomux->REG_080 &= ~(1 << (pin%32));   //clr pin's r_gpio_pin_pu
        iomux->REG_084 &= ~(1 << (pin%32));   //clr pin's r_gpio_pin_pd
    } else {
        ASSERT(false, "%s: wrong aio pin:%u", __func__, pin);
    }

    iomux_unlock(lock);
}

void hal_iomux_clear_analog_io(enum HAL_IOMUX_PIN_T pin)
{
    uint32_t lock;
    lock = iomux_lock();

    if ((HAL_IOMUX_PIN_P0_0 <= pin) && (pin <= HAL_IOMUX_PIN_P3_7)) {
        iomux->REG_088 &= ~(1 << pin);    //clr pin's agpio_en
    } else if ((HAL_IOMUX_PIN_P4_0 <= pin) && (pin <= HAL_IOMUX_PIN_P7_7)) {
        iomux->REG_08C &= ~(1 << (pin%32));    //clr pin's agpio_en
    } else if ((HAL_IOMUX_PIN_P8_0 <= pin) && (pin <= HAL_IOMUX_PIN_P11_7)) {
        iomux->REG_090 &= ~(1 << (pin%32));    //clr pin's agpio_en
    } else {
        ASSERT(false, "%s: wrong aio pin:%u", __func__, pin);
    }

    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_pu_osc(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();

    // Set func
    iomux->REG_07C = (iomux->REG_07C & ~(IOMUX_AON_GPIO_P116_SEL_MASK)) | IOMUX_AON_GPIO_P116_SEL(2);

    mask = 1 << (HAL_IOMUX_PIN_P11_6 - HAL_IOMUX_PIN_P8_0);

    // Clear pullup
    iomux->REG_080 &= ~mask;

    // Clear pulldown
    iomux->REG_084 &= ~mask;

    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_pu_rc(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();

    // Set func
    iomux->REG_07C = (iomux->REG_07C & ~(IOMUX_AON_GPIO_P117_SEL_MASK)) | IOMUX_AON_GPIO_P117_SEL(2);

    mask = 1 << (HAL_IOMUX_PIN_P11_7 - HAL_IOMUX_PIN_P8_0);

    // Clear pullup
    iomux->REG_080 &= ~mask;

    // Clear pulldown
    iomux->REG_084 &= ~mask;

    iomux_unlock(lock);
}

enum HAL_IOMUX_PIN_T hal_iomux_get_uart_rx_pin(void)
{
#if (DEBUG_PORT == 1)
    return HAL_IOMUX_PIN_P2_2;
#elif (DEBUG_PORT == 2)
#ifdef CHIP_SUBSYS_BTH
    return UART1_IOMUX_INDEX == 0 ? HAL_IOMUX_PIN_P0_0 : UART1_IOMUX_INDEX / 10 * 8 + UART1_IOMUX_INDEX % 10;
#else
    return UART1_IOMUX_INDEX == 0 ? HAL_IOMUX_PIN_P5_4 : UART1_IOMUX_INDEX / 10 * 8 + UART1_IOMUX_INDEX % 10;
#endif
#elif (DEBUG_PORT == 3)
#ifdef CHIP_SUBSYS_BTH
    return UART2_IOMUX_INDEX == 0 ? HAL_IOMUX_PIN_P1_2 : UART2_IOMUX_INDEX / 10 * 8 + UART2_IOMUX_INDEX % 10;
#else
    return UART2_IOMUX_INDEX == 0 ? HAL_IOMUX_PIN_P4_0 : UART2_IOMUX_INDEX / 10 * 8 + UART2_IOMUX_INDEX % 10;
#endif
#else
    return HAL_IOMUX_PIN_LED_NUM;
#endif
}

void hal_iomux_set_gpio_output(enum HAL_GPIO_PIN_T gpio_pin, uint8_t value)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };

    pinmux[0].pin = gpio_pin;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(gpio_pin, HAL_GPIO_DIR_OUT, value);
}
