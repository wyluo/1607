/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include CHIP_SPECIFIC_HDR(reg_aoncmu)
#include CHIP_SPECIFIC_HDR(reg_aoniomux)
#include CHIP_SPECIFIC_HDR(reg_iomux)
#include "hal_chipid.h"
#include "hal_iomux.h"
#include "hal_memsc.h"
#include "cmsis.h"
#if !defined(SINGLE_WIRE_UART_PMU_1803)
#define UART_HALF_DUPLEX
#endif

#define MEMSC_ID_IOMUX                      HAL_MEMSC_AON_ID_0

#define UART0_VOLTAGE_SEL                   HAL_IOMUX_PIN_VOLTAGE_MEM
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

#define I2C2_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM

#define I2C3_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM

#ifdef CLKOUT_VOLTAGE_VMEM
#define CLKOUT_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define CLKOUT_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifndef I2S0_IOMUX_INDEX
#define I2S0_IOMUX_INDEX                    (0)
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
#define DIG_MIC_CK_IOMUX_PIN                0
#endif

#ifndef DIG_MIC_CK1_IOMUX_PIN
#define DIG_MIC_CK1_IOMUX_PIN               0
#endif

#ifndef DIG_MIC_CK2_IOMUX_PIN
#define DIG_MIC_CK2_IOMUX_PIN               0
#endif

#ifndef DIG_MIC_D0_IOMUX_PIN
#define DIG_MIC_D0_IOMUX_PIN                1
#endif

#ifndef DIG_MIC_D1_IOMUX_PIN
#define DIG_MIC_D1_IOMUX_PIN                2
#endif

#ifndef DIG_MIC_D2_IOMUX_PIN
#define DIG_MIC_D2_IOMUX_PIN                3
#endif

#ifndef I2C0_IOMUX_INDEX
#define I2C0_IOMUX_INDEX                    0
#endif

#ifndef I2C1_IOMUX_INDEX
#define I2C1_IOMUX_INDEX                    0
#endif

#ifndef UART0_RX_IOMUX_INDEX
#define UART0_RX_IOMUX_INDEX                (0)
#endif

#ifndef I2S_MCLK_IN_IOMUX_INDEX
#define I2S_MCLK_IN_IOMUX_INDEX             (0)
#endif

#define IOMUX_FUNC_VAL_GPIO                 (0)

#define IOMUX_ALT_FUNC_NUM                  (5)

// Other func values: 0 -> gpio, 5 -> bt, 6 -> sdmmc, 7 -> ana_test
static const uint8_t index_to_func_val[IOMUX_ALT_FUNC_NUM] = { 1, 2, 3, 4, 5, };

static const enum HAL_IOMUX_FUNCTION_T pin_func_map[HAL_IOMUX_PIN_NUM][IOMUX_ALT_FUNC_NUM] = {
    // P0_0
    { HAL_IOMUX_FUNC_SENS_UART1_RX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P0_1
    { HAL_IOMUX_FUNC_SENS_UART1_TX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P0_2
    { HAL_IOMUX_FUNC_SENS_UART1_CTS, HAL_IOMUX_FUNC_SENS_UART2_RX, HAL_IOMUX_FUNC_SENS_I2S_MCLK, HAL_IOMUX_FUNC_BTH_UART1_RX, HAL_IOMUX_FUNC_NONE, },
    // P0_3
    { HAL_IOMUX_FUNC_SENS_UART1_RTS, HAL_IOMUX_FUNC_SENS_UART2_TX, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_BTH_UART1_TX, HAL_IOMUX_FUNC_NONE, },
    // P0_4
    { HAL_IOMUX_FUNC_SENS_I2C_M0_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SENS_I2S_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P0_5
    { HAL_IOMUX_FUNC_SENS_I2C_M0_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_SENS_I2S_MCLK_IN, HAL_IOMUX_FUNC_NONE, },
    // P0_6
    { HAL_IOMUX_FUNC_SENS_I2C_M1_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P0_7
    { HAL_IOMUX_FUNC_SENS_I2C_M1_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P1_0
    { HAL_IOMUX_FUNC_SENS_SPI_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P1_1
    { HAL_IOMUX_FUNC_SENS_SPI_CS0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P1_2
    { HAL_IOMUX_FUNC_SENS_SPI_DI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P1_3
    { HAL_IOMUX_FUNC_SENS_SPI_DIO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P1_4
    { HAL_IOMUX_FUNC_SENS_I2S0_SCK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SENS_PDM0_CK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SENS_SPI_DI1, },
    // P1_5
    { HAL_IOMUX_FUNC_SENS_I2S0_WS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SENS_PDM0_D, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SENS_SPI_DI2, },
    // P1_6
    { HAL_IOMUX_FUNC_SENS_I2S0_SDI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_DNTC_IN, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SENS_SPILCD_CS1, },
    // P1_7
    { HAL_IOMUX_FUNC_SENS_I2S0_SDO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_DNTC_OUT, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_SENS_SPILCD_CS2, },
    // P2_0
    { HAL_IOMUX_FUNC_SENS_SPI_CS1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SENS_I2S_MCLK, HAL_IOMUX_FUNC_SENS_I2C_M4_SCL, },
    // P2_1
    { HAL_IOMUX_FUNC_SENS_SPI_CS2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_SENS_I2C_M4_SDA, },
    // P2_2
    { HAL_IOMUX_FUNC_SENS_UART0_RX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_BTH_UART0_RX, HAL_IOMUX_FUNC_BT_UART_RX, },
    // P2_3
    { HAL_IOMUX_FUNC_SENS_UART0_TX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_BTH_UART0_TX, HAL_IOMUX_FUNC_BT_UART_TX, },
    // P2_4
    { HAL_IOMUX_FUNC_SENS_SPILCD_CLK, HAL_IOMUX_FUNC_SENS_I2C_M2_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_NONE, },
    // P2_5
    { HAL_IOMUX_FUNC_SENS_SPILCD_CS0, HAL_IOMUX_FUNC_SENS_I2C_M2_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P2_6
    { HAL_IOMUX_FUNC_SENS_SPILCD_DI0, HAL_IOMUX_FUNC_SENS_I2C_M3_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P2_7
    { HAL_IOMUX_FUNC_SENS_SPILCD_DIO, HAL_IOMUX_FUNC_SENS_I2C_M3_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P3_0
    { HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_DNTC_IN, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P3_1
    { HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_DNTC_OUT, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P3_2
    { HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P3_3
    { HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P3_4
    { HAL_IOMUX_FUNC_PWM0, HAL_IOMUX_FUNC_SYS_UART1_CTS, HAL_IOMUX_FUNC_BT_UART_WCI_RX, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_NONE, },
    // P3_5
    { HAL_IOMUX_FUNC_PWM1, HAL_IOMUX_FUNC_SYS_UART1_RTS, HAL_IOMUX_FUNC_BT_UART_WCI_TX, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_NONE, },
    // P3_6
    { HAL_IOMUX_FUNC_PWM2, HAL_IOMUX_FUNC_SYS_SPI_DCN, HAL_IOMUX_FUNC_SYS_I2S_MCLK_IN, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P3_7
    { HAL_IOMUX_FUNC_PWM3, HAL_IOMUX_FUNC_SYS_SPILCD_DCN, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_0
    { HAL_IOMUX_FUNC_SYS_SPI_CLK, HAL_IOMUX_FUNC_SYS_I2S0_SCK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_1
    { HAL_IOMUX_FUNC_SYS_SPI_CS0, HAL_IOMUX_FUNC_SYS_I2S0_WS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_2
    { HAL_IOMUX_FUNC_SYS_SPI_DI0, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_3
    { HAL_IOMUX_FUNC_SYS_SPI_DIO, HAL_IOMUX_FUNC_SYS_I2S0_SDO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_4
    { HAL_IOMUX_FUNC_SYS_I2S0_SCK, HAL_IOMUX_FUNC_SPDIF0_DI, HAL_IOMUX_FUNC_SYS_SPI_DI1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_5
    { HAL_IOMUX_FUNC_SYS_I2S0_WS, HAL_IOMUX_FUNC_SPDIF0_DO, HAL_IOMUX_FUNC_SYS_SPI_CS1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_6
    { HAL_IOMUX_FUNC_SYS_I2S0_SDI0, HAL_IOMUX_FUNC_SYS_SPI_DI2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_7
    { HAL_IOMUX_FUNC_SYS_I2S0_SDO, HAL_IOMUX_FUNC_SYS_SPI_CS2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_0
    { HAL_IOMUX_FUNC_SYS_I2S1_SCK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_1
    { HAL_IOMUX_FUNC_SYS_I2S1_WS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_2
    { HAL_IOMUX_FUNC_SYS_I2S1_SDI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_3
    { HAL_IOMUX_FUNC_SYS_I2S1_SDO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_4
    { HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_5
    { HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_6
    { HAL_IOMUX_FUNC_LCD_PWM, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_I2S_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_7
    { HAL_IOMUX_FUNC_LCD_TE, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_SYS_I2S_MCLK_IN, HAL_IOMUX_FUNC_NONE, },
    // P6_0
    { HAL_IOMUX_FUNC_QSPILCD_CS0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_1
    { HAL_IOMUX_FUNC_QSPILCD_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_2
    { HAL_IOMUX_FUNC_QSPILCD_DIO0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_3
    { HAL_IOMUX_FUNC_QSPILCD_DIO1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_4
    { HAL_IOMUX_FUNC_QSPILCD_DIO2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_5
    { HAL_IOMUX_FUNC_QSPILCD_DIO3, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_6
    { HAL_IOMUX_FUNC_SDMMC0_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P6_7
    { HAL_IOMUX_FUNC_SDMMC0_CMD, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P7_0
    { HAL_IOMUX_FUNC_SDMMC0_DATA0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P7_1
    { HAL_IOMUX_FUNC_SDMMC0_DATA1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P7_2
    { HAL_IOMUX_FUNC_SDMMC0_DATA2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P7_3
    { HAL_IOMUX_FUNC_SDMMC0_DATA3, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P7_4
    { HAL_IOMUX_FUNC_SDMMC0_DATA4, HAL_IOMUX_FUNC_SYS_SPILCD_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P7_5
    { HAL_IOMUX_FUNC_SDMMC0_DATA5, HAL_IOMUX_FUNC_SYS_SPILCD_CS0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P7_6
    { HAL_IOMUX_FUNC_SDMMC0_DATA6, HAL_IOMUX_FUNC_SYS_SPILCD_DI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P7_7
    { HAL_IOMUX_FUNC_SDMMC0_DATA7, HAL_IOMUX_FUNC_SYS_SPILCD_DIO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_0
    { HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_I2S_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_1
    { HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_2
    { HAL_IOMUX_FUNC_PDM0_CK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPILCD_CS1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_3
    { HAL_IOMUX_FUNC_PDM0_D, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPILCD_DI1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_4
    { HAL_IOMUX_FUNC_PDM1_CK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPILCD_CS2, HAL_IOMUX_FUNC_SYS_I2S_MCLK_IN, HAL_IOMUX_FUNC_NONE, },
    // P8_5
    { HAL_IOMUX_FUNC_PDM1_D, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPILCD_DI2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_6
    { HAL_IOMUX_FUNC_PDM2_CK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_I2S_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P8_7
    { HAL_IOMUX_FUNC_PDM2_D, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_0
    { HAL_IOMUX_FUNC_SYS_SPILCD_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_1
    { HAL_IOMUX_FUNC_SYS_SPILCD_CS0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_2
    { HAL_IOMUX_FUNC_SYS_SPILCD_DI0, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_3
    { HAL_IOMUX_FUNC_SYS_SPILCD_DIO, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_4
    { HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_5
    { HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P9_6
    { HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_SYS_SPI_CS1, HAL_IOMUX_FUNC_SYS_I2S_MCLK, HAL_IOMUX_FUNC_DNTC_IN, HAL_IOMUX_FUNC_NONE, },
    // P9_7
    { HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_SYS_SPI_CS2, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_FUNC_DNTC_OUT, HAL_IOMUX_FUNC_NONE, },

};

static struct AONIOMUX_T * const aoniomux = (struct AONIOMUX_T *)AON_IOMUX_BASE;
static struct IOMUX_T * const iomux = (struct IOMUX_T *)SYS_IOMUX_BASE;
static struct AONCMU_T * const aoncmu = (struct AONCMU_T *)AON_CMU_BASE;

#ifdef ANC_PROD_TEST
#define OPT_TYPE
#else
#define OPT_TYPE                        const
#endif

// If there is CP, got_memsc should be an array (one entry for one CPU)
#if !defined(ROM_BUILD) && !defined(PROGRAMMER) || defined(IOMUX_LOCK_ENABLE)
static bool got_memsc;
#endif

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

uint32_t hal_iomux_set_io_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel)
{
    volatile uint32_t *reg_pu;
    volatile uint32_t *reg_pd;
    uint32_t pu_idx;
    uint32_t pd_idx;
    uint32_t metal_id;

    if (pin >= HAL_IOMUX_PIN_PMU_NUM) {
        return 1;
    }

    if (pin < HAL_IOMUX_PIN_LED1) {
        metal_id = hal_get_chip_metal_id();
        if (metal_id >= HAL_CHIP_METAL_ID_2 && pin >= HAL_IOMUX_PIN_P3_0) {
            uint32_t mask = 0;

            if (pin < HAL_IOMUX_PIN_P4_0) {
                pu_idx = pin - HAL_IOMUX_PIN_P3_0;
                pd_idx = pin - HAL_IOMUX_PIN_P3_0 + 8;
                reg_pu = &aoncmu->RAM_POFF0;
            } else if (pin < HAL_IOMUX_PIN_P5_0) {
                pu_idx = pin - HAL_IOMUX_PIN_P4_0 + 16;
                pd_idx = pin - HAL_IOMUX_PIN_P4_0 + 24;
                reg_pu = &aoncmu->RAM_POFF0;
            } else if (pin < HAL_IOMUX_PIN_P6_0) {
                pu_idx = pin - HAL_IOMUX_PIN_P5_0;
                pd_idx = pin - HAL_IOMUX_PIN_P5_0 + 8;
                reg_pu = &aoncmu->RAM2_POFF0;
            } else if (pin < HAL_IOMUX_PIN_P7_0) {
                pu_idx = pin - HAL_IOMUX_PIN_P6_0 + 16;
                pd_idx = pin - HAL_IOMUX_PIN_P6_0 + 24;
                reg_pu = &aoncmu->RAM2_POFF0;
            } else if (pin < HAL_IOMUX_PIN_P8_0) {
                pu_idx = pin - HAL_IOMUX_PIN_P7_0;
                pd_idx = pin - HAL_IOMUX_PIN_P7_0 + 8;
                reg_pu = &aoncmu->RAM3_POFF0;
            } else if (pin < HAL_IOMUX_PIN_P9_0) {
                pu_idx = pin - HAL_IOMUX_PIN_P8_0 + 16;
                pd_idx = pin - HAL_IOMUX_PIN_P8_0 + 24;
                reg_pu = &aoncmu->RAM3_POFF0;
            } else {
                pu_idx = pin - HAL_IOMUX_PIN_P9_0;
                pd_idx = pin - HAL_IOMUX_PIN_P9_0 + 8;
                reg_pu = &aoncmu->RAM4_POFF0;
            }
            if (pull_sel == HAL_IOMUX_PIN_PULLUP_ENABLE) {
                mask |= (1 << pu_idx);
            } else if (pull_sel == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
                mask |= (1 << pd_idx);
            }
            *reg_pu = (*reg_pu & ~((1 << pu_idx) | (1 << pd_idx))) | mask;
        } else {
            if (pin < HAL_IOMUX_PIN_P3_0) {
                reg_pu = &aoniomux->REG_02C;
                reg_pd = &aoniomux->REG_030;
                pu_idx = pin;
                pd_idx = pin;
            } else if (pin < HAL_IOMUX_PIN_P4_0) {
                pin -= HAL_GPIO_PIN_P3_0;
                reg_pu = &iomux->REG_060;
                reg_pd = &iomux->REG_060;
                pu_idx = pin;
                pd_idx = pin + 8;
            } else if (pin < HAL_IOMUX_PIN_P8_0) {
                pin -= HAL_IOMUX_PIN_P4_0;
                reg_pu = &iomux->REG_024;
                reg_pd = &iomux->REG_028;
                pu_idx = pin;
                pd_idx = pin;
            } else if (pin < HAL_IOMUX_PIN_P9_0) {
                pin -= HAL_IOMUX_PIN_P8_0;
                reg_pu = &iomux->REG_02C;
                reg_pd = &iomux->REG_02C;
                pu_idx = pin;
                pd_idx = pin + 8;
            } else {
                pin -= HAL_IOMUX_PIN_P9_0;
                reg_pu = &iomux->REG_02C;
                reg_pd = &iomux->REG_02C;
                pu_idx = pin + 16;
                pd_idx = pin + 24;
            }
            *reg_pu &= ~(1 << pu_idx);
            *reg_pd &= ~(1 << pd_idx);
            if (pull_sel == HAL_IOMUX_PIN_PULLUP_ENABLE) {
                *reg_pu |= (1 << pu_idx);
            } else if (pull_sel == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
                *reg_pd |= (1 << pd_idx);
            }
        }
    }

    return 0;
}

uint32_t hal_iomux_set_io_voltage_domains(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt)
{
    if (pin >= HAL_IOMUX_PIN_LED_NUM) {
        return 1;
    }

    return 0;
}

uint32_t hal_iomux_set_function(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_FUNCTION_T func, enum HAL_IOMUX_OP_TYPE_T type)
{
    int i;
    uint8_t val;
    __IO uint32_t *reg;
    uint32_t shift;

    if (pin >= HAL_IOMUX_PIN_LED_NUM) {
        return 1;
    }
    if (func >= HAL_IOMUX_FUNC_END) {
        return 2;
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

    if (pin < HAL_IOMUX_PIN_P3_0) {
        reg = &aoniomux->REG_004 + pin / 8;
    } else if (pin < HAL_GPIO_PIN_P4_0) {
        pin -= HAL_GPIO_PIN_P3_0;
        reg = &iomux->REG_058 + pin / 8;
    } else if (pin < HAL_IOMUX_PIN_P9_0) {
        pin -= HAL_IOMUX_PIN_P4_0;
        reg = &iomux->REG_004 + pin / 8;
    } else {
        pin -= HAL_IOMUX_PIN_P9_0;
        reg = &iomux->REG_038 + pin / 8;
    }

    shift = (pin % 8) * 4;

    *reg = (*reg & ~(0xF << shift)) | (val << shift);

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

void hal_iomux_set_uart0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART0_RX_IOMUX_INDEX == 32)
        {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_SYS_UART0_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_SYS_UART0_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P9_6, HAL_IOMUX_FUNC_SYS_UART0_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P9_7, HAL_IOMUX_FUNC_SYS_UART0_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_uart1(void)
{
    uint32_t mask;
    uint32_t lock;
    uint32_t rx_idx;
    uint32_t tx_idx;

    lock = iomux_lock();

    // Set uart1 func
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_SYS_GPIO_S24_SEL_MASK | IOMUX_SYS_GPIO_S25_SEL_MASK)) |
        IOMUX_SYS_GPIO_S24_SEL(2) | IOMUX_SYS_GPIO_S25_SEL(2);

    rx_idx = HAL_IOMUX_PIN_P5_4 - HAL_IOMUX_PIN_P4_0;
    tx_idx = HAL_IOMUX_PIN_P5_5 - HAL_IOMUX_PIN_P4_0;
    mask = (1 << rx_idx) | (1 << tx_idx);
    // Setup pullup
    iomux->REG_024 |= (1 << rx_idx);
    iomux->REG_024 &= ~(1 << tx_idx);
    // Clear pulldown
    iomux->REG_028 &= ~mask;

    iomux_unlock(lock);
}

void hal_iomux_set_i2s_mclk(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P8_0, HAL_IOMUX_FUNC_SYS_I2S_MCLK, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_i2s_mclk_in(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (I2S_MCLK_IN_IOMUX_INDEX == 36)
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_SYS_I2S_MCLK_IN,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_SYS_I2S_MCLK_IN,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_i2s0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (I2S0_IOMUX_INDEX == 41)
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_SYS_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_SYS_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_I2S0_SDO,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_SYS_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_SYS_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_SYS_I2S0_SDO,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_i2s1(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_SYS_I2S1_WS,   I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_SYS_I2S1_SCK,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_2, HAL_IOMUX_FUNC_SYS_I2S1_SDI0, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_3, HAL_IOMUX_FUNC_SYS_I2S1_SDO,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_tdm0(void)
{
    hal_iomux_set_i2s0();
}

void hal_iomux_set_tdm1(void)
{
    hal_iomux_set_i2s1();
}

int hal_iomux_tportopen(void)
{
    return 0;
}

int hal_iomux_tportclr(int port)
{
    return 0;
}

int hal_iomux_tportset(int port)
{
    return 0;
}

