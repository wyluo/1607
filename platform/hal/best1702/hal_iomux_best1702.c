/***************************************************************************
 *
 * Copyright 2020-2024 BES.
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
#define UART3_VOLTAGE_SEL                   HAL_IOMUX_PIN_VOLTAGE_MEM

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

#ifdef SPI2_VOLTAGE_VMEM
#define SPI2_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define SPI2_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef SPI3_VOLTAGE_VMEM
#define SPI3_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define SPI3_VOLTAGE_SEL                    HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef SPICAM_VOLTAGE_VMEM
#define SPICAM_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define SPICAM_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_VIO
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
#define SDMMC0_IOMUX_INDEX                  60
#endif

#ifdef SDMMC1_VOLTAGE_VMEM
#define SDMMC1_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_MEM
#else
#define SDMMC1_VOLTAGE_SEL                  HAL_IOMUX_PIN_VOLTAGE_VIO
#endif

#ifdef SDMMC1_PULLUP_ENABLE
#define SDMMC1_PULLUP_SEL                   HAL_IOMUX_PIN_PULLUP_ENABLE
#else
#define SDMMC1_PULLUP_SEL                   HAL_IOMUX_PIN_NOPULL
#endif

#ifdef SDMMC1_CLEAR_WITH_NOPULL
#define SDMMC1_CLEAR_RES_SEL                HAL_IOMUX_PIN_NOPULL
#else
#define SDMMC1_CLEAR_RES_SEL                HAL_IOMUX_PIN_PULLDOWN_ENABLE
#endif

#ifndef SDMMC1_IOMUX_INDEX
#define SDMMC1_IOMUX_INDEX                  0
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
#define DIG_MIC_CK_IOMUX_PIN                HAL_IOMUX_PIN_P0_0
#endif

#ifndef DIG_MIC_CK1_IOMUX_PIN
#define DIG_MIC_CK1_IOMUX_PIN               HAL_IOMUX_PIN_NUM
#endif

#ifndef DIG_MIC_CK2_IOMUX_PIN
#define DIG_MIC_CK2_IOMUX_PIN               HAL_IOMUX_PIN_NUM
#endif

#ifndef DIG_MIC_CK3_IOMUX_PIN
#define DIG_MIC_CK3_IOMUX_PIN               HAL_IOMUX_PIN_NUM
#endif

#ifndef DIG_MIC_CK4_IOMUX_PIN
#define DIG_MIC_CK4_IOMUX_PIN               HAL_IOMUX_PIN_NUM
#endif

#ifndef DIG_MIC_D0_IOMUX_PIN
#define DIG_MIC_D0_IOMUX_PIN                HAL_IOMUX_PIN_P0_1
#endif

#ifndef DIG_MIC_D1_IOMUX_PIN
#define DIG_MIC_D1_IOMUX_PIN                HAL_IOMUX_PIN_P0_3
#endif

#ifndef DIG_MIC_D2_IOMUX_PIN
#define DIG_MIC_D2_IOMUX_PIN                HAL_IOMUX_PIN_P0_5
#endif

#ifndef DIG_MIC_D3_IOMUX_PIN
#define DIG_MIC_D3_IOMUX_PIN                HAL_IOMUX_PIN_P0_7
#endif

#ifndef DIG_MIC_D4_IOMUX_PIN
#define DIG_MIC_D4_IOMUX_PIN                HAL_IOMUX_PIN_P1_1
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

#ifndef JTAG_M55C1_IOMUX_INDEX
#define JTAG_M55C1_IOMUX_INDEX              0
#endif

#ifndef JTAG_M55C0_IOMUX_INDEX
#define JTAG_M55C0_IOMUX_INDEX              0
#endif

#ifndef UART0_IOMUX_INDEX
#define UART0_IOMUX_INDEX                   22
#endif

#ifndef UART1_IOMUX_INDEX
#define UART1_IOMUX_INDEX                   0
#endif

#ifndef UART2_IOMUX_INDEX
#define UART2_IOMUX_INDEX                   0
#endif

#ifndef UART3_IOMUX_INDEX
#define UART3_IOMUX_INDEX                   0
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

#ifndef QSPILCD0_IOMUX_INDEX
#define QSPILCD0_IOMUX_INDEX                0
#endif

#ifndef FLASH2_IOMUX_INDEX
#define FLASH2_IOMUX_INDEX                  60
#endif

#ifndef CAMERA0_IOMUX_MCLK_INDEX
#define CAMERA0_IOMUX_MCLK_INDEX            0
#endif

#ifndef SPICAM0_IOMUX_D0_INDEX
#define SPICAM0_IOMUX_D0_INDEX              0
#endif

#ifndef SPICAM0_IOMUX_D1_INDEX
#define SPICAM0_IOMUX_D1_INDEX              0
#endif

#ifndef QSPI0_IOMUX_INDEX
#define QSPI0_IOMUX_INDEX                   0
#endif

#ifndef PTA_IOMUX_INDEX
#define PTA_IOMUX_INDEX                     13
#endif

#define IOMUX_FUNC_VAL_GPIO                 15

#define IOMUX_ALT_FUNC_NUM                  7

// Other func values: 7 -> bt, 9 -> sdmmc, 10 -> ana_test, 15 -> gpio
static const uint8_t index_to_func_val[IOMUX_ALT_FUNC_NUM] = { 0, 1, 2, 3, 4, 5, 6, };

static const enum HAL_IOMUX_FUNCTION_T pin_func_map[HAL_IOMUX_PIN_NUM][IOMUX_ALT_FUNC_NUM] = {
    // P0_0
    { HAL_IOMUX_FUNC_SYS_SPI0_CLK, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SCK, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_CLK, HAL_IOMUX_FUNC_SYS_SPICAM_MCLK, HAL_IOMUX_FUNC_PDM0_CK, },
    // P0_1
    { HAL_IOMUX_FUNC_SYS_SPI0_CS0, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_SYS_I2S0_WS, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_D, HAL_IOMUX_FUNC_SYS_SPICAM_PCLK, HAL_IOMUX_FUNC_PDM0_D, },
    // P0_2
    { HAL_IOMUX_FUNC_SYS_SPI0_DI0, HAL_IOMUX_FUNC_SYS_UART0_CTS, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_CLK, HAL_IOMUX_FUNC_SYS_SPICAM_D0, HAL_IOMUX_FUNC_PDM1_CK, },
    // P0_3
    { HAL_IOMUX_FUNC_SYS_SPI0_DIO, HAL_IOMUX_FUNC_SYS_UART0_RTS, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO0, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_D, HAL_IOMUX_FUNC_SYS_SPICAM_D1, HAL_IOMUX_FUNC_PDM1_D, },
    // P0_4
    { HAL_IOMUX_FUNC_SYS_SPI0_CS1, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI1, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_CLK, HAL_IOMUX_FUNC_SYS_SPICAM_D2, HAL_IOMUX_FUNC_PDM2_CK, },
    // P0_5
    { HAL_IOMUX_FUNC_SYS_SPI0_DI1, HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO1, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_D, HAL_IOMUX_FUNC_SYS_SPICAM_D3, HAL_IOMUX_FUNC_PDM2_D, },
    // P0_6
    { HAL_IOMUX_FUNC_SYS_SPI1_CLK, HAL_IOMUX_FUNC_SYS_UART1_CTS, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI2, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM3_CK, },
    // P0_7
    { HAL_IOMUX_FUNC_SYS_SPI1_CS0, HAL_IOMUX_FUNC_SYS_UART1_RTS, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO2, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_D, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM3_D, },
    // P1_0
    { HAL_IOMUX_FUNC_SYS_SPI2_CS1, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI2, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_MST_CLK, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CLK, HAL_IOMUX_FUNC_PDM4_CK, },
    // P1_1
    { HAL_IOMUX_FUNC_SYS_SPI2_DI1, HAL_IOMUX_FUNC_SYS_UART2_TX, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO2, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_MST_D, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CS, HAL_IOMUX_FUNC_PDM4_D, },
    // P1_2
    { HAL_IOMUX_FUNC_SYS_SPI0_CLK, HAL_IOMUX_FUNC_SYS_UART2_CTS, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SCK, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_MST_CLK, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D0, HAL_IOMUX_FUNC_PDM0_CK, },
    // P1_3
    { HAL_IOMUX_FUNC_SYS_SPI0_CS0, HAL_IOMUX_FUNC_SYS_UART2_RTS, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_SYS_I2S1_WS, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_MST_D, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D1, HAL_IOMUX_FUNC_PDM0_D, },
    // P1_4
    { HAL_IOMUX_FUNC_SYS_SPI0_DI0, HAL_IOMUX_FUNC_SYS_UART3_RX, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SDI0, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_MST_CLK, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D2, HAL_IOMUX_FUNC_PDM1_CK, },
    // P1_5
    { HAL_IOMUX_FUNC_SYS_SPI0_DIO, HAL_IOMUX_FUNC_SYS_UART3_TX, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_SYS_I2S1_SDO0, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_MST_D, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D3, HAL_IOMUX_FUNC_PDM1_D, },
    // P1_6
    { HAL_IOMUX_FUNC_SYS_SPI0_CS1, HAL_IOMUX_FUNC_SYS_UART3_CTS, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SDI1, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_MST_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM3_CK, },
    // P1_7
    { HAL_IOMUX_FUNC_SYS_SPI0_DI1, HAL_IOMUX_FUNC_SYS_UART3_RTS, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, HAL_IOMUX_FUNC_SYS_I2S1_SDO1, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_MST_D, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM3_D, },
    // P2_0
    { HAL_IOMUX_FUNC_SYS_SPI1_DI0, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI3, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_CLK, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CLK, HAL_IOMUX_FUNC_PDM0_CK, },
    // P2_1
    { HAL_IOMUX_FUNC_SYS_SPI1_DIO, HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO3, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_D, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CS, HAL_IOMUX_FUNC_PDM0_D, },
    // P2_2
    { HAL_IOMUX_FUNC_SYS_SPI1_CS1, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SCK, HAL_IOMUX_FUNC_JTAG_TCK, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D0, HAL_IOMUX_FUNC_PDM1_CK, },
    // P2_3
    { HAL_IOMUX_FUNC_SYS_SPI1_DI1, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, HAL_IOMUX_FUNC_SYS_I2S0_WS, HAL_IOMUX_FUNC_JTAG_TMS, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D1, HAL_IOMUX_FUNC_PDM1_D, },
    // P2_4
    { HAL_IOMUX_FUNC_SYS_SPI2_CLK, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, HAL_IOMUX_FUNC_JTAG_TDI, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D2, HAL_IOMUX_FUNC_PDM2_CK, },
    // P2_5
    { HAL_IOMUX_FUNC_SYS_SPI2_CS0, HAL_IOMUX_FUNC_SYS_UART2_TX, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO0, HAL_IOMUX_FUNC_JTAG_TDO, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D3, HAL_IOMUX_FUNC_PDM2_D, },
    // P2_6
    { HAL_IOMUX_FUNC_SYS_SPI2_DI0, HAL_IOMUX_FUNC_SYS_UART3_RX, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI1, HAL_IOMUX_FUNC_JTAG_RST, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM4_CK, },
    // P2_7
    { HAL_IOMUX_FUNC_SYS_SPI2_DIO, HAL_IOMUX_FUNC_SYS_UART3_TX, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO1, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM4_D, },
    // P3_0
    { HAL_IOMUX_FUNC_SYS_SPI0_DI0, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SDI2, HAL_IOMUX_FUNC_JTAG_TCK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM0_CK, },
    // P3_1
    { HAL_IOMUX_FUNC_SYS_SPI0_DIO, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, HAL_IOMUX_FUNC_SYS_I2S1_SDO2, HAL_IOMUX_FUNC_JTAG_TMS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM0_D, },
    // P3_2
    { HAL_IOMUX_FUNC_SYS_SPI3_CLK, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SDI3, HAL_IOMUX_FUNC_JTAG_TDI, HAL_IOMUX_FUNC_SYS_SPICAM_MCLK, HAL_IOMUX_FUNC_PDM1_CK, },
    // P3_3
    { HAL_IOMUX_FUNC_SYS_SPI3_CS0, HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, HAL_IOMUX_FUNC_SYS_I2S1_SDO3, HAL_IOMUX_FUNC_JTAG_TDO, HAL_IOMUX_FUNC_SYS_SPICAM_PCLK, HAL_IOMUX_FUNC_PDM1_D, },
    // P3_4
    { HAL_IOMUX_FUNC_SYS_SPI3_DI0, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SCK, HAL_IOMUX_FUNC_JTAG_RST, HAL_IOMUX_FUNC_SYS_SPICAM_D0, HAL_IOMUX_FUNC_PDM2_CK, },
    // P3_5
    { HAL_IOMUX_FUNC_SYS_SPI3_DIO, HAL_IOMUX_FUNC_SYS_UART2_TX, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, HAL_IOMUX_FUNC_SYS_I2S0_WS, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SPICAM_D1, HAL_IOMUX_FUNC_PDM2_D, },
    // P3_6
    { HAL_IOMUX_FUNC_SYS_SPI3_CS1, HAL_IOMUX_FUNC_SYS_UART3_RX, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, HAL_IOMUX_FUNC_BTC_SYNC_PMIC, HAL_IOMUX_FUNC_SYS_SPICAM_D2, HAL_IOMUX_FUNC_PDM3_CK, },
    // P3_7
    { HAL_IOMUX_FUNC_SYS_SPI3_DI1, HAL_IOMUX_FUNC_SYS_UART3_TX, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO0, HAL_IOMUX_FUNC_BTC_SYNC_PMIC, HAL_IOMUX_FUNC_SYS_SPICAM_D3, HAL_IOMUX_FUNC_PDM3_D, },
    // P4_0
    { HAL_IOMUX_FUNC_SYS_SPI0_CLK, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI1, HAL_IOMUX_FUNC_SYS_SDIO_SLV_CLK, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CLK, HAL_IOMUX_FUNC_NONE, },
    // P4_1
    { HAL_IOMUX_FUNC_SYS_SPI0_CS0, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO1, HAL_IOMUX_FUNC_SYS_SDIO_SLV_CMD, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CS, HAL_IOMUX_FUNC_NONE, },
    // P4_2
    { HAL_IOMUX_FUNC_SYS_SPI0_DI0, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI2, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA0, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D0, HAL_IOMUX_FUNC_NONE, },
    // P4_3
    { HAL_IOMUX_FUNC_SYS_SPI0_DIO, HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO2, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA1, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D1, HAL_IOMUX_FUNC_NONE, },
    // P4_4
    { HAL_IOMUX_FUNC_SYS_SPI0_CS1, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, HAL_IOMUX_FUNC_SYS_I2S0_SDI3, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA2, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D2, HAL_IOMUX_FUNC_NONE, },
    // P4_5
    { HAL_IOMUX_FUNC_SYS_SPI0_DI1, HAL_IOMUX_FUNC_SYS_UART2_TX, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, HAL_IOMUX_FUNC_SYS_I2S0_SDO3, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA3, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D3, HAL_IOMUX_FUNC_NONE, },
    // P4_6
    { HAL_IOMUX_FUNC_SYS_SPI1_CLK, HAL_IOMUX_FUNC_SYS_UART3_RX, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SCK, HAL_IOMUX_FUNC_SYS_SDIO_SLV_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P4_7
    { HAL_IOMUX_FUNC_SYS_SPI1_CS0, HAL_IOMUX_FUNC_SYS_UART3_TX, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, HAL_IOMUX_FUNC_SYS_I2S1_WS, HAL_IOMUX_FUNC_SYS_SDIO_SLV_CMD, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_0
    { HAL_IOMUX_FUNC_SYS_SPI1_DI0, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SDI0, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA0, HAL_IOMUX_FUNC_SYS_SPI0_DCN, HAL_IOMUX_FUNC_NONE, },
    // P5_1
    { HAL_IOMUX_FUNC_SYS_SPI1_DIO, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_SYS_I2S1_SDO0, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA1, HAL_IOMUX_FUNC_SYS_SPI1_DCN, HAL_IOMUX_FUNC_NONE, },
    // P5_2
    { HAL_IOMUX_FUNC_SYS_SPI1_CS1, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SDI1, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA2, HAL_IOMUX_FUNC_SYS_SPI2_DCN, HAL_IOMUX_FUNC_NONE, },
    // P5_3
    { HAL_IOMUX_FUNC_SYS_SPI1_DI1, HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_SYS_I2S1_SDO1, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA3, HAL_IOMUX_FUNC_SYS_SPI3_DCN, HAL_IOMUX_FUNC_NONE, },
    // P5_4
    { HAL_IOMUX_FUNC_SYS_SPI2_CLK, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SDI2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_5
    { HAL_IOMUX_FUNC_SYS_SPI2_CS0, HAL_IOMUX_FUNC_SYS_UART2_TX, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, HAL_IOMUX_FUNC_SYS_I2S1_SDO2, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, },
    // P5_6
    { HAL_IOMUX_FUNC_SYS_SPI2_DI0, HAL_IOMUX_FUNC_SYS_UART3_RX, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, HAL_IOMUX_FUNC_SYS_I2S1_SDI3, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM2_CK, },
    // P5_7
    { HAL_IOMUX_FUNC_SYS_SPI2_DIO, HAL_IOMUX_FUNC_SYS_UART3_TX, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, HAL_IOMUX_FUNC_SYS_I2S1_SDO3, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM2_D, },
    // P6_0
    { HAL_IOMUX_FUNC_SYS_SPI2_CS1, HAL_IOMUX_FUNC_SYS_UART0_RX, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, HAL_IOMUX_FUNC_SYS_I2S1_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM3_CK, },
    // P6_1
    { HAL_IOMUX_FUNC_SYS_SPI2_DI1, HAL_IOMUX_FUNC_SYS_UART0_TX, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM3_D, },
    // P6_2
    { HAL_IOMUX_FUNC_SYS_SPI3_CLK, HAL_IOMUX_FUNC_SYS_UART0_CTS, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_SYS_I2S0_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CLK, HAL_IOMUX_FUNC_PDM4_CK, },
    // P6_3
    { HAL_IOMUX_FUNC_SYS_SPI3_CS0, HAL_IOMUX_FUNC_SYS_UART0_RTS, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CS, HAL_IOMUX_FUNC_PDM4_D, },
    // P6_4
    { HAL_IOMUX_FUNC_SYS_SPI3_DI0, HAL_IOMUX_FUNC_SYS_UART1_RX, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_SYS_I2S1_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D0, HAL_IOMUX_FUNC_PDM0_CK, },
    // P6_5
    { HAL_IOMUX_FUNC_SYS_SPI3_DIO, HAL_IOMUX_FUNC_SYS_UART1_TX, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D1, HAL_IOMUX_FUNC_PDM0_D, },
    // P6_6
    { HAL_IOMUX_FUNC_SYS_SPI3_CS1, HAL_IOMUX_FUNC_SYS_UART1_CTS, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, HAL_IOMUX_FUNC_SYS_I2S0_MCLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D2, HAL_IOMUX_FUNC_PDM0_CK, },
    // P6_7
    { HAL_IOMUX_FUNC_SYS_SPI3_DI1, HAL_IOMUX_FUNC_SYS_UART1_RTS, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D3, HAL_IOMUX_FUNC_PDM0_D, },
    // P7_0
    { HAL_IOMUX_FUNC_SYS_SPI3_CS2, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM1_CK, },
    // P7_1
    { HAL_IOMUX_FUNC_SYS_SPI3_CS1, HAL_IOMUX_FUNC_SYS_UART2_TX, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_D, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM1_D, },
    // P7_2
    { HAL_IOMUX_FUNC_SYS_SPI3_DI1, HAL_IOMUX_FUNC_SYS_UART2_CTS, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_CLK, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM2_CK, },
    // P7_3
    { HAL_IOMUX_FUNC_SYS_SPI3_CS2, HAL_IOMUX_FUNC_SYS_UART2_RTS, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_D, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_PDM2_D, },
    // P7_4
    { HAL_IOMUX_FUNC_SYS_SPI1_CLK, HAL_IOMUX_FUNC_SYS_UART3_RX, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_CLK, HAL_IOMUX_FUNC_SYS_SPI0_DCN, HAL_IOMUX_FUNC_PDM3_CK, },
    // P7_5
    { HAL_IOMUX_FUNC_SYS_SPI1_CS0, HAL_IOMUX_FUNC_SYS_UART3_TX, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_D, HAL_IOMUX_FUNC_SYS_SPI1_DCN, HAL_IOMUX_FUNC_PDM3_D, },
    // P7_6
    { HAL_IOMUX_FUNC_SYS_SPI1_DI0, HAL_IOMUX_FUNC_SYS_UART3_CTS, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, HAL_IOMUX_FUNC_NONE, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_CLK, HAL_IOMUX_FUNC_SYS_SPI2_DCN, HAL_IOMUX_FUNC_PDM4_CK, },
    // P7_7
    { HAL_IOMUX_FUNC_SYS_SPI1_DIO, HAL_IOMUX_FUNC_SYS_UART3_RTS, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, HAL_IOMUX_FUNC_BTC_SYNC_PMIC, HAL_IOMUX_FUNC_SYS_SOUNDWIRE_SLV_D, HAL_IOMUX_FUNC_SYS_SPI3_DCN, HAL_IOMUX_FUNC_PDM4_D, },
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
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_ck3_pin = (enum HAL_IOMUX_PIN_T)DIG_MIC_CK3_IOMUX_PIN;
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_ck4_pin = (enum HAL_IOMUX_PIN_T)DIG_MIC_CK4_IOMUX_PIN;

static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_d0_pin = (enum HAL_IOMUX_PIN_T)DIG_MIC_D0_IOMUX_PIN;
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_d1_pin = (enum HAL_IOMUX_PIN_T)DIG_MIC_D1_IOMUX_PIN;
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_d2_pin = (enum HAL_IOMUX_PIN_T)DIG_MIC_D2_IOMUX_PIN;
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_d3_pin = (enum HAL_IOMUX_PIN_T)DIG_MIC_D3_IOMUX_PIN;
static OPT_TYPE enum HAL_IOMUX_PIN_T digmic_d4_pin = (enum HAL_IOMUX_PIN_T)DIG_MIC_D4_IOMUX_PIN;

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
    // 240 ohm
    iomux->REG_050 = 0x44444444;
    iomux->REG_054 = 0x44444444;
    iomux->REG_058 = 0x44444444;
    iomux->REG_05C = 0x44444444;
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
        idx = pin;
        reg_sel = &iomux->REG_004 + idx / 8;
        if (pin < HAL_IOMUX_PIN_P4_0) {
            reg_pu = &iomux->REG_064;
            reg_pd = &iomux->REG_06C;
        } else {
            reg_pu = &iomux->REG_068;
            reg_pd = &iomux->REG_070;
        }
        sel_idx = (idx % 8) * 4;
        pu_idx = idx % 32;
        pd_idx = idx % 32;
        if (((*reg_sel & (0xF << sel_idx)) >> sel_idx) == 0xF) {
            *reg_pu &= ~(1 << pu_idx);
            *reg_pd |= (1 << pd_idx);
        }
    }

    hal_iomux_set_default_iodrv();

    hal_iomux_ispi_access_init();

#ifdef CLKOUT_PU_OSC
    hal_iomux_set_pu_osc();
#endif

#ifdef CLKOUT_PU_RC
    hal_iomux_set_pu_rc();
#endif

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
    if (pin == HAL_IOMUX_PIN_P0_0 || pin == HAL_IOMUX_PIN_P1_2 ||
            pin == HAL_IOMUX_PIN_P2_0 || pin == HAL_IOMUX_PIN_P3_0) {
        digmic_ck_pin = pin;
    } else if (pin == 0xff) {
        digmic_ck_pin  = HAL_IOMUX_PIN_P0_0;
    } else {
        digmic_ck_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
}

void hal_iomux_set_dig_mic_clock1_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P0_2 || pin == HAL_IOMUX_PIN_P1_4 ||
            pin == HAL_IOMUX_PIN_P2_2 || pin == HAL_IOMUX_PIN_P3_2) {
        digmic_ck1_pin = pin;
    } else if (pin == 0xff) {
        digmic_ck1_pin  = HAL_IOMUX_PIN_P0_2;
    } else {
        digmic_ck1_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
}

void hal_iomux_set_dig_mic_clock2_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P0_4 || pin == HAL_IOMUX_PIN_P2_4 ||
            pin == HAL_IOMUX_PIN_P3_4) {
        digmic_ck2_pin = pin;
    } else if (pin == 0xff) {
        digmic_ck2_pin  = HAL_IOMUX_PIN_P0_4;
    } else {
        digmic_ck2_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
}

void hal_iomux_set_dig_mic_clock3_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P0_6 || pin == HAL_IOMUX_PIN_P1_6 ||
            pin == HAL_IOMUX_PIN_P3_6 || pin == HAL_IOMUX_PIN_P7_4) {
        digmic_ck3_pin = pin;
    } else if (pin == 0xff) {
        digmic_ck3_pin  = HAL_IOMUX_PIN_P0_6;
    } else {
        digmic_ck3_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
}

void hal_iomux_set_dig_mic_clock4_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P1_0 || pin == HAL_IOMUX_PIN_P2_6) {
        digmic_ck4_pin = pin;
    } else if (pin == 0xff) {
        digmic_ck4_pin  = HAL_IOMUX_PIN_P1_0;
    } else {
        digmic_ck4_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
}

void hal_iomux_set_dig_mic_clock1_pin(enum HAL_IOMUX_PIN_T pin)
{
}

void hal_iomux_set_dig_mic_clock2_pin(enum HAL_IOMUX_PIN_T pin)
{
}

void hal_iomux_set_dig_mic_clock3_pin(enum HAL_IOMUX_PIN_T pin)
{
}

void hal_iomux_set_dig_mic_clock4_pin(enum HAL_IOMUX_PIN_T pin)
{
}

void hal_iomux_set_dig_mic_data0_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P0_1 || pin == HAL_IOMUX_PIN_P1_3 ||
            pin == HAL_IOMUX_PIN_P2_1 || pin == HAL_IOMUX_PIN_P3_1) {
        digmic_d0_pin = pin;
    } else {
        digmic_d0_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
}

void hal_iomux_set_dig_mic_data1_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P0_3 || pin == HAL_IOMUX_PIN_P1_5 ||
            pin == HAL_IOMUX_PIN_P2_3 || pin == HAL_IOMUX_PIN_P3_3) {
        digmic_d1_pin = pin;
    } else {
        digmic_d1_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
}

void hal_iomux_set_dig_mic_data2_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P0_5 || pin == HAL_IOMUX_PIN_P2_5 ||
            pin == HAL_IOMUX_PIN_P3_5) {
        digmic_d2_pin = pin;
    } else {
        digmic_d2_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
}

void hal_iomux_set_dig_mic_data3_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P0_7 || pin == HAL_IOMUX_PIN_P1_7 ||
            pin == HAL_IOMUX_PIN_P3_7 || pin == HAL_IOMUX_PIN_P7_5) {
        digmic_d3_pin = pin;
    } else {
        digmic_d3_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
}

void hal_iomux_set_dig_mic_data4_pin(enum HAL_IOMUX_PIN_T pin)
{
    if (pin == HAL_IOMUX_PIN_P1_1 || pin == HAL_IOMUX_PIN_P2_7) {
        digmic_d4_pin = pin;
    } else {
        digmic_d4_pin  = HAL_IOMUX_PIN_PMU_NUM;
    }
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

    idx = pin;
    reg_sel = &iomux->REG_004 + idx / 8;
    sel_idx = (idx % 8) * 4;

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
        } else {
            reg_pu = &iomux->REG_068;
            reg_pd = &iomux->REG_070;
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

    reg_drv = &iomux->REG_050 + pin / 16;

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

bool hal_iomux_uart1_connected(void)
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
    iomux->REG_018 = SET_BITFIELD(iomux->REG_018, IOMUX_AON_GPIO_P052_SEL, IOMUX_FUNC_VAL_GPIO);

    rx_idx = HAL_IOMUX_PIN_P5_2 - HAL_IOMUX_PIN_P4_0;
    mask = (1 << rx_idx);
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Setup pulldown
    iomux->REG_070 |= mask;

    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)HAL_IOMUX_PIN_P5_2, HAL_GPIO_DIR_IN, 0);

    hal_sys_timer_delay(MS_TO_TICKS(2));

    val = hal_gpio_pin_get_val((enum HAL_GPIO_PIN_T)HAL_IOMUX_PIN_P5_2);

    // Restore iomux settings
    iomux->REG_070 = reg_070;
    iomux->REG_068 = reg_068;
    iomux->REG_018 = reg_018;

    hal_sys_timer_delay(MS_TO_TICKS(2));

    return !!val;
}

POSSIBLY_UNUSED static void hal_iomux_set_uart0_common(uint8_t func)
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

void hal_iomux_set_uart0(void)
{
#if (UART0_IOMUX_INDEX == 00)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_SYS_UART0_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_SYS_UART0_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART0_IOMUX_INDEX == 30)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P3_0, HAL_IOMUX_FUNC_SYS_UART0_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_1, HAL_IOMUX_FUNC_SYS_UART0_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART0_IOMUX_INDEX == 40)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_SYS_UART0_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_SYS_UART0_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART0_IOMUX_INDEX == 50)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_SYS_UART0_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_SYS_UART0_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART0_IOMUX_INDEX == 60)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P6_0, HAL_IOMUX_FUNC_SYS_UART0_RX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P6_1, HAL_IOMUX_FUNC_SYS_UART0_TX, UART0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    hal_iomux_set_uart0_common(1);
#endif
}

void hal_iomux_set_btc_uart0(void)
{
    uint32_t lock;
    uint32_t mask;
    uint32_t rx_idx;
    uint32_t tx_idx;

    lock = iomux_lock();

#if (UART0_IOMUX_INDEX == 24)
    // Set uart0 func
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P024_SEL_MASK | IOMUX_AON_GPIO_P025_SEL_MASK)) |
        IOMUX_AON_GPIO_P024_SEL(11) | IOMUX_AON_GPIO_P025_SEL(11);

    rx_idx = HAL_IOMUX_PIN_P2_4;
    tx_idx = HAL_IOMUX_PIN_P2_5;
    mask = (1 << rx_idx) | (1 << tx_idx);
#else
    // Set uart0 func
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P000_SEL_MASK | IOMUX_AON_GPIO_P001_SEL_MASK)) |
        IOMUX_AON_GPIO_P000_SEL(11) | IOMUX_AON_GPIO_P001_SEL(11);

    rx_idx = HAL_IOMUX_PIN_P0_0;
    tx_idx = HAL_IOMUX_PIN_P0_1;
    mask = (1 << rx_idx) | (1 << tx_idx);
#endif

    // Setup pullup
    iomux->REG_064 = (iomux->REG_068 & ~(1 << tx_idx)) | (1 << rx_idx);
    // Clear pulldown
    iomux->REG_06C &= ~mask;

    iomux_unlock(lock);
}

void hal_iomux_set_uart1(void)
{
#if (UART1_IOMUX_INDEX == 04)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_SYS_UART1_RX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_SYS_UART1_TX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART1_IOMUX_INDEX == 20)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_SYS_UART1_RX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_SYS_UART1_TX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART1_IOMUX_INDEX == 32)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_SYS_UART1_RX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_SYS_UART1_TX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART1_IOMUX_INDEX == 42)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_UART1_RX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_UART1_TX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#elif (UART1_IOMUX_INDEX == 64)
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_SYS_UART1_RX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_SYS_UART1_TX, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
#else
    uint32_t lock;
    uint32_t mask;
    uint32_t rx_idx;
    uint32_t tx_idx;

    lock = iomux_lock();

    // Set uart1 func
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P052_SEL_MASK | IOMUX_AON_GPIO_P053_SEL_MASK)) |
        IOMUX_AON_GPIO_P052_SEL(1) | IOMUX_AON_GPIO_P053_SEL(1);

    rx_idx = HAL_IOMUX_PIN_P5_2 - HAL_IOMUX_PIN_P4_0;
    tx_idx = HAL_IOMUX_PIN_P5_3 - HAL_IOMUX_PIN_P4_0;
    mask = (1 << rx_idx) | (1 << tx_idx);
    // Setup pullup
    iomux->REG_068 = (iomux->REG_068 & ~(1 << tx_idx)) | (1 << rx_idx);
    // Clear pulldown
    iomux->REG_070 &= ~mask;

    iomux_unlock(lock);
#endif
}

void hal_iomux_set_uart2(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART2_IOMUX_INDEX == 24)
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_SYS_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_SYS_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART2_IOMUX_INDEX == 34)
        {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_SYS_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_SYS_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART2_IOMUX_INDEX == 44)
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_SYS_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_SYS_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART2_IOMUX_INDEX == 54)
        {HAL_IOMUX_PIN_P5_4, HAL_IOMUX_FUNC_SYS_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_5, HAL_IOMUX_FUNC_SYS_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART2_IOMUX_INDEX == 70)
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_SYS_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_SYS_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_SYS_UART2_RX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_SYS_UART2_TX, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_uart3(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART3_IOMUX_INDEX == 26)
        {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_SYS_UART3_RX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_SYS_UART3_TX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART3_IOMUX_INDEX == 36)
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_SYS_UART3_RX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_SYS_UART3_TX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART3_IOMUX_INDEX == 46)
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_SYS_UART3_RX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_SYS_UART3_TX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART3_IOMUX_INDEX == 56)
        {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_SYS_UART3_RX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_SYS_UART3_TX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (UART3_IOMUX_INDEX == 74)
        {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_SYS_UART3_RX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_SYS_UART3_TX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_SYS_UART3_RX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_SYS_UART3_TX, UART3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_uart1_ctsrts(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART1_IOMUX_CTSRTS_INDEX == 66)
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_SYS_UART1_CTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_SYS_UART1_RTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_SYS_UART1_CTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_SYS_UART1_RTS, UART1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_uart2_ctsrts(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (UART2_IOMUX_CTSRTS_INDEX == 72)
        {HAL_IOMUX_PIN_P7_2, HAL_IOMUX_FUNC_SYS_UART2_CTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_3, HAL_IOMUX_FUNC_SYS_UART2_RTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_SYS_UART2_CTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_SYS_UART2_RTS, UART2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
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

void hal_iomux_set_m55c1_jtag(void)
{
}

void hal_iomux_set_m55c0_jtag(void)
{
}

void hal_iomux_set_btc_jtag(void)
{
}

void hal_iomux_set_hifi4_jtag(void)
{
}

void hal_iomux_set_jtag(void)
{
    uint32_t mask;
    uint32_t lock;
#ifdef M55C1_AS_MAIN_MCU
    hal_cmu_jtag_select(HAL_CMU_JTAG_SEL_M55_C1, false);
#endif
#if (JTAG_IOMUX_INDEX == 22)
    hal_iomux_set_uart0_common(4);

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

    sel = 4;

    lock = iomux_lock();

    // SWCLK/TCK, SWDIO/TMS
    mask = IOMUX_AON_GPIO_P030_SEL_MASK | IOMUX_AON_GPIO_P031_SEL_MASK;
    val = IOMUX_AON_GPIO_P030_SEL(sel) | IOMUX_AON_GPIO_P031_SEL(sel);
    iomux->REG_010 = (iomux->REG_010 & ~mask) | val;

    // TDI, TDO
#ifdef JTAG_TDI_TDO_PIN
    mask = IOMUX_AON_GPIO_P032_SEL_MASK | IOMUX_AON_GPIO_P033_SEL_MASK;
    val = IOMUX_AON_GPIO_P032_SEL(sel) | IOMUX_AON_GPIO_P033_SEL(sel);
    iomux->REG_010 = (iomux->REG_010 & ~mask) | val;
#endif

    // RESET
#ifdef JTAG_RESET_PIN
    iomux->REG_010 = SET_BITFIELD(iomux->REG_010, IOMUX_AON_GPIO_P034_SEL, sel);
#endif

    mask = (1 << HAL_IOMUX_PIN_P3_0) | (1 << HAL_IOMUX_PIN_P3_1);
#ifdef JTAG_TDI_TDO_PIN
    mask |= (1 << HAL_IOMUX_PIN_P3_2) | (1 << HAL_IOMUX_PIN_P3_3);
#endif
#ifdef JTAG_RESET_PIN
    mask |= (1 << HAL_IOMUX_PIN_P3_4);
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
}

void BOOT_TEXT_FLASH_LOC hal_iomux_ispi_access_init(void)
{
}

void hal_iomux_set_i2s0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2s[] = {
#if (I2S0_IOMUX_INDEX == 23)
        {HAL_IOMUX_PIN_P2_3, HAL_IOMUX_FUNC_SYS_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_2, HAL_IOMUX_FUNC_SYS_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_SYS_I2S0_SDO0,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (I2S0_IOMUX_INDEX == 35)
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_SYS_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_SYS_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_SYS_I2S0_SDO0,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_SYS_I2S0_WS,   I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_SYS_I2S0_SCK,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_SYS_I2S0_SDI0, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_SYS_I2S0_SDO0,  I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux_i2s, ARRAY_SIZE(pinmux_i2s));
}

void hal_iomux_set_i2s1(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2s[] = {
#if (I2S1_IOMUX_INDEX == 47)
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_SYS_I2S1_WS,   I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_SYS_I2S1_SCK,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_SYS_I2S1_SDI0, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_SYS_I2S1_SDO0,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_SYS_I2S1_WS,   I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_SYS_I2S1_SCK,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_SYS_I2S1_SDI0, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_SYS_I2S1_SDO0,  I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux_i2s, ARRAY_SIZE(pinmux_i2s));
}

void hal_iomux_set_i2s0_mclk(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (I2S0_MCLK_IOMUX_INDEX == 66)
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_SYS_I2S0_MCLK, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_SYS_I2S0_MCLK, I2S0_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_i2s1_mclk(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (I2S1_MCLK_IOMUX_INDEX == 64)
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_SYS_I2S1_MCLK, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P6_0, HAL_IOMUX_FUNC_SYS_I2S1_MCLK, I2S1_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_i2s0_mclk_in(void)
{
}

void hal_iomux_set_i2s1_mclk_in(void)
{
}

void hal_iomux_set_spdif0(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();

    // Set spdif func
#if (SPDIF0_IOMUX_INDEX == 41)
    iomux->REG_014 = (iomux->REG_014 & ~(IOMUX_AON_GPIO_P041_SEL_MASK | IOMUX_AON_GPIO_P042_SEL_MASK)) |
        IOMUX_AON_GPIO_P041_SEL(9) | IOMUX_AON_GPIO_P042_SEL(9);

    mask = (1 << (HAL_IOMUX_PIN_P4_1 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P4_2 - HAL_IOMUX_PIN_P4_0));
    // Setup pullup
    iomux->REG_068 |= (1 << (HAL_IOMUX_PIN_P4_1 - HAL_IOMUX_PIN_P4_0));
    iomux->REG_068 &= ~(1 << (HAL_IOMUX_PIN_P4_2 - HAL_IOMUX_PIN_P4_0));
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P015_SEL_MASK | IOMUX_AON_GPIO_P016_SEL_MASK)) |
        IOMUX_AON_GPIO_P015_SEL(9) | IOMUX_AON_GPIO_P016_SEL(9);

    mask = (1 << HAL_IOMUX_PIN_P1_5) | (1 << HAL_IOMUX_PIN_P1_6);
    // Setup pullup
    iomux->REG_064 |= (1 << HAL_IOMUX_PIN_P1_5);
    iomux->REG_064 &= ~(1 << HAL_IOMUX_PIN_P1_6);
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#endif

    iomux_unlock(lock);
}

void hal_iomux_set_spdif1(void)
{
}

void hal_iomux_set_dig_mic(uint32_t map)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic_clk[] = {
        {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_PDM0_CK, DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic_clk1[] = {
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_PDM1_CK, DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic_clk2[] = {
        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_PDM2_CK, DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic_clk3[] = {
        {HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_PDM3_CK, DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic_clk4[] = {
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_PDM4_CK, DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic0[] = {
        {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_PDM0_D,  DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic1[] = {
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_PDM1_D,  DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic2[] = {
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_PDM2_D,  DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic3[] = {
        {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_PDM3_D,  DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_digitalmic4[] = {
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_PDM4_D,  DIGMIC_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

#ifdef ANC_PROD_TEST
    if ((map & 0x1F) == 0) {
        pinmux_digitalmic_clk[0].function  = HAL_IOMUX_FUNC_GPIO;
        pinmux_digitalmic_clk1[0].function = HAL_IOMUX_FUNC_GPIO;
        pinmux_digitalmic_clk2[0].function = HAL_IOMUX_FUNC_GPIO;
        pinmux_digitalmic_clk3[0].function = HAL_IOMUX_FUNC_GPIO;
        pinmux_digitalmic_clk4[0].function = HAL_IOMUX_FUNC_GPIO;
    }
#else
    uint32_t ck_pin_map = ((digmic_ck_pin < HAL_IOMUX_PIN_NUM ? 1 : 0) << 0) |
                          ((digmic_ck1_pin < HAL_IOMUX_PIN_NUM ? 1 : 0) << 1) |
                          ((digmic_ck2_pin < HAL_IOMUX_PIN_NUM ? 1 : 0) << 2) |
                          ((digmic_ck3_pin < HAL_IOMUX_PIN_NUM ? 1 : 0) << 3) |
                          ((digmic_ck4_pin < HAL_IOMUX_PIN_NUM ? 1 : 0) << 4);
    if (!(map & (1 << 0)) && !(map & ((0x1F & ~ck_pin_map) | (1 << 0)))) {
        pinmux_digitalmic_clk[0].function  = HAL_IOMUX_FUNC_GPIO;
    }
    if (!(map & (1 << 1)) && !(map & ((0x1F & ~ck_pin_map) | (1 << 1)))) {
        pinmux_digitalmic_clk1[0].function = HAL_IOMUX_FUNC_GPIO;
    }
    if (!(map & (1 << 2)) && !(map & ((0x1F & ~ck_pin_map) | (1 << 2)))) {
        pinmux_digitalmic_clk2[0].function = HAL_IOMUX_FUNC_GPIO;
    }
    if (!(map & (1 << 3)) && !(map & ((0x1F & ~ck_pin_map) | (1 << 3)))) {
        pinmux_digitalmic_clk3[0].function = HAL_IOMUX_FUNC_GPIO;
    }
    if (!(map & (1 << 4)) && !(map & ((0x1F & ~ck_pin_map) | (1 << 4)))) {
        pinmux_digitalmic_clk4[0].function = HAL_IOMUX_FUNC_GPIO;
    }
#endif

    if (digmic_ck_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic_clk[0].pin = digmic_ck_pin;
        hal_iomux_init(pinmux_digitalmic_clk, ARRAY_SIZE(pinmux_digitalmic_clk));
    }
    if (digmic_ck1_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic_clk1[0].pin = digmic_ck1_pin;
        hal_iomux_init(pinmux_digitalmic_clk1, ARRAY_SIZE(pinmux_digitalmic_clk1));
    }
    if (digmic_ck2_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic_clk2[0].pin = digmic_ck2_pin;
        hal_iomux_init(pinmux_digitalmic_clk2, ARRAY_SIZE(pinmux_digitalmic_clk2));
    }
    if (digmic_ck3_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic_clk3[0].pin = digmic_ck3_pin;
        hal_iomux_init(pinmux_digitalmic_clk3, ARRAY_SIZE(pinmux_digitalmic_clk3));
    }
    if (digmic_ck4_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic_clk4[0].pin = digmic_ck4_pin;
        hal_iomux_init(pinmux_digitalmic_clk4, ARRAY_SIZE(pinmux_digitalmic_clk4));
    }

    if ((map & (1 << 0)) && digmic_d0_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic0[0].pin = digmic_d0_pin;
        hal_iomux_init(pinmux_digitalmic0, ARRAY_SIZE(pinmux_digitalmic0));
    }
    if ((map & (1 << 1)) && digmic_d1_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic1[0].pin = digmic_d1_pin;
        hal_iomux_init(pinmux_digitalmic1, ARRAY_SIZE(pinmux_digitalmic1));
    }
    if ((map & (1 << 2)) && digmic_d2_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic2[0].pin = digmic_d2_pin;
        hal_iomux_init(pinmux_digitalmic2, ARRAY_SIZE(pinmux_digitalmic2));
    }
    if ((map & (1 << 3)) && digmic_d3_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic3[0].pin = digmic_d3_pin;
        hal_iomux_init(pinmux_digitalmic3, ARRAY_SIZE(pinmux_digitalmic3));
    }
    if ((map & (1 << 4)) && digmic_d4_pin < HAL_IOMUX_PIN_NUM) {
        pinmux_digitalmic4[0].pin = digmic_d4_pin;
        hal_iomux_init(pinmux_digitalmic4, ARRAY_SIZE(pinmux_digitalmic4));
    }

    hal_cmu_pdm_clock_out(map);
}

void hal_iomux_set_spi(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_3wire[] = {
#if (SPI_IOMUX_INDEX == 12)
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_SYS_SPI0_CLK, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_SYS_SPI0_CS0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_SYS_SPI0_DIO, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPI_IOMUX_INDEX == 40)
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_SYS_SPI0_CLK, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_SYS_SPI0_CS0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_SPI0_DIO, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_SYS_SPI0_CLK, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_SYS_SPI0_CS0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_SYS_SPI0_DIO, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPI_IOMUX_CS1_INDEX
#if (SPI_IOMUX_CS1_INDEX == 16)
        {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_SYS_SPI0_CS1,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPI_IOMUX_CS1_INDEX == 44)
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_SYS_SPI0_CS1,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_SYS_SPI0_CS1,  SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#ifdef SPI_IOMUX_4WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[] = {
#ifdef SPI_IOMUX_DI0_INDEX
#if (SPI_IOMUX_DI0_INDEX == 14)
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_SYS_SPI0_DI0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPI_IOMUX_DI0_INDEX == 42)
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_SPI0_DI0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_SYS_SPI0_DI0, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
#if defined(SPI_IOMUX_DI1_INDEX)
#if (SPI_IOMUX_DI1_INDEX == 17)
        {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_SYS_SPI0_DI1, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPI_IOMUX_DI1_INDEX == 45)
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_SYS_SPI0_DI1, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_SYS_SPI0_DI1, SPI_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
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

void hal_iomux_set_spi_slave(void)
{
    iomux->REG_09C |= IOMUX_AON_SEL_SPI0_SLAVE_SYS;
}

void hal_iomux_set_spilcd(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spilcd_3wire[] = {
#if (SPILCD_IOMUX_INDEX == 46)
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_SYS_SPI1_CLK, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_SYS_SPI1_CS0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_SYS_SPI1_DIO, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPILCD_IOMUX_INDEX == 74)
        {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_SYS_SPI1_CLK, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_SYS_SPI1_CS0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P7_7, HAL_IOMUX_FUNC_SYS_SPI1_DIO, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_SYS_SPI1_CLK, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_SYS_SPI1_CS0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_SYS_SPI1_DIO, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPILCD_IOMUX_CS1_INDEX
#if (SPILCD_IOMUX_CS1_INDEX == 52)
        {HAL_IOMUX_PIN_P5_2, HAL_IOMUX_FUNC_SYS_SPI1_CS1, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P2_2, HAL_IOMUX_FUNC_SYS_SPI1_CS1, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#ifdef SPILCD_IOMUX_4WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spilcd_4wire[] = {
#ifdef SPILCD_IOMUX_DI0_INDEX
#if (SPILCD_IOMUX_DI0_INDEX == 50)
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_SYS_SPI1_DI0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPILCD_IOMUX_DI0_INDEX == 76)
        {HAL_IOMUX_PIN_P7_6, HAL_IOMUX_FUNC_SYS_SPI1_DI0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_SYS_SPI1_DI0, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
#ifdef SPILCD_IOMUX_DI1_INDEX
#if (SPILCD_IOMUX_DI1_INDEX == 53)
        {HAL_IOMUX_PIN_P5_3, HAL_IOMUX_FUNC_SYS_SPI1_DI1, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P2_3, HAL_IOMUX_FUNC_SYS_SPI1_DI1, SPILCD_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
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
#else
    iomux->REG_09C |= IOMUX_AON_SPI1_WM3_SYS;
#endif
}

void hal_iomux_set_spilcd_slave(void)
{
    iomux->REG_09C |= IOMUX_AON_SEL_SPI1_SLAVE_SYS;
}

void hal_iomux_set_spi2(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi2_3wire[] = {
#if (SPI2_IOMUX_INDEX == 54)
        {HAL_IOMUX_PIN_P5_4, HAL_IOMUX_FUNC_SYS_SPI2_CLK, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_5, HAL_IOMUX_FUNC_SYS_SPI2_CS0, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_SYS_SPI2_DIO, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_SYS_SPI2_CLK, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_SYS_SPI2_CS0, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_SYS_SPI2_DIO, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPI2_IOMUX_CS1_INDEX
#if (SPI2_IOMUX_CS1_INDEX == 60)
        {HAL_IOMUX_PIN_P6_0, HAL_IOMUX_FUNC_SYS_SPI2_CS1, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_SYS_SPI2_CS1, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#ifdef SPI2_IOMUX_4WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi2_4wire[] = {
#if (SPI2_IOMUX_DI0_INDEX == 56)
        {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_SYS_SPI2_DI0, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_SYS_SPI2_DI0, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPI2_IOMUX_DI1_INDEX
#if (SPI2_IOMUX_DI1_INDEX == 61)
        {HAL_IOMUX_PIN_P6_1, HAL_IOMUX_FUNC_SYS_SPI2_DI1, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_SYS_SPI2_DI1, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#endif

    hal_iomux_init(pinmux_spi2_3wire, ARRAY_SIZE(pinmux_spi2_3wire));
#ifdef SPI2_IOMUX_4WIRE
    hal_iomux_init(pinmux_spi2_4wire, ARRAY_SIZE(pinmux_spi2_4wire));
    iomux->REG_09C &= ~IOMUX_AON_SPI2_WM3_SYS;
#if defined(SPI2_IOMUX_DI1_INDEX)
    iomux->REG_09C |= IOMUX_AON_SEL_SPI2_SI1_MUX_SI0_SYS;
#endif
#else
    iomux->REG_09C |= IOMUX_AON_SPI2_WM3_SYS;
#endif
}

void hal_iomux_set_spi2_slave(void)
{
    iomux->REG_09C |= IOMUX_AON_SEL_SPI2_SLAVE_SYS;
}

void hal_iomux_set_spi3(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi3_3wire[] = {
#if (SPI3_IOMUX_INDEX == 62)
        {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_SYS_SPI3_CLK, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_3, HAL_IOMUX_FUNC_SYS_SPI3_CS0, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_SYS_SPI3_DIO, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_SYS_SPI3_CLK, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_SYS_SPI3_CS0, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_SYS_SPI3_DIO, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPI3_IOMUX_CS1_INDEX
#if (SPI3_IOMUX_CS1_INDEX == 66)
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_SYS_SPI3_CS1, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPI3_IOMUX_CS1_INDEX == 71)
        {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_SYS_SPI3_CS1, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_SYS_SPI3_CS1, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
#ifdef SPI3_IOMUX_CS2_INDEX
#if (SPI3_IOMUX_CS2_INDEX == 73)
        {HAL_IOMUX_PIN_P7_3, HAL_IOMUX_FUNC_SYS_SPI3_CS2, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_SYS_SPI3_CS2, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#ifdef SPI3_IOMUX_4WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi3_4wire[] = {
#if (SPI3_IOMUX_DI0_INDEX == 62)
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_SYS_SPI3_DI0, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_SYS_SPI3_DI0, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#ifdef SPI3_IOMUX_DI1_INDEX
#if (SPI3_IOMUX_DI1_INDEX == 67)
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_SYS_SPI3_DI1, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#elif (SPI3_IOMUX_DI1_INDEX == 72)
        {HAL_IOMUX_PIN_P7_2, HAL_IOMUX_FUNC_SYS_SPI3_DI1, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_SYS_SPI3_DI1, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
#endif
    };
#endif

    hal_iomux_init(pinmux_spi3_3wire, ARRAY_SIZE(pinmux_spi3_3wire));
#ifdef SPI3_IOMUX_4WIRE
    hal_iomux_init(pinmux_spi3_4wire, ARRAY_SIZE(pinmux_spi3_4wire));
    iomux->REG_09C &= ~IOMUX_AON_SPI3_WM3_SYS;
#if defined(SPI3_IOMUX_DI1_INDEX)
    iomux->REG_09C |= IOMUX_AON_SEL_SPI3_SI1_MUX_SI0_SYS;
#endif
#else
    iomux->REG_09C |= IOMUX_AON_SPI3_WM3_SYS;
#endif
}

void hal_iomux_set_spi3_slave(void)
{
    iomux->REG_09C |= IOMUX_AON_SEL_SPI3_SLAVE_SYS;
}

void hal_iomux_set_analogif_ext1_spi(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P5_4, HAL_IOMUX_FUNC_SYS_SPI2_CLK, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_5, HAL_IOMUX_FUNC_SYS_SPI2_CS0, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_SYS_SPI2_DIO, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_0, HAL_IOMUX_FUNC_SYS_SPI2_CS1, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_SYS_SPI2_DI0, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_1, HAL_IOMUX_FUNC_SYS_SPI2_DI1, SPI2_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    iomux->REG_09C &= ~IOMUX_AON_SPI2_WM3_SYS;
    iomux->REG_09C |= IOMUX_AON_SEL_SPI2_SI1_MUX_SI0_SYS;
}

void hal_iomux_set_analogif_ext2_spi(int index)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_SYS_SPI3_CLK, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_3, HAL_IOMUX_FUNC_SYS_SPI3_CS0, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_SYS_SPI3_DIO, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_SYS_SPI3_CS1, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_SYS_SPI3_DI0, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_SYS_SPI3_DI1, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_1[] = {
        {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_SYS_SPI3_CLK, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_3, HAL_IOMUX_FUNC_SYS_SPI3_CS0, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_SYS_SPI3_DIO, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_SYS_SPI3_DI0, SPI3_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
    };

    if (index == 0) {
        hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
        iomux->REG_09C &= ~IOMUX_AON_SPI3_WM3_SYS;
        iomux->REG_09C |= IOMUX_AON_SEL_SPI3_SI1_MUX_SI0_SYS;
    } else if (index == 1) {
        hal_iomux_init(pinmux_1, ARRAY_SIZE(pinmux_1));
        iomux->REG_09C &= ~IOMUX_AON_SPI3_WM3_SYS;
    } else {
        ASSERT(false, "%s: Invalid index! %d", __func__, index);
    }
}

void hal_iomux_set_camera0_mclk(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_mclk[] = {
#if (CAMERA0_IOMUX_MCLK_INDEX == 32)
        {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_SYS_SPICAM_MCLK, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_SYS_SPICAM_MCLK, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux_mclk, ARRAY_SIZE(pinmux_mclk));
    uint32_t lock = iomux_lock();
    for (uint8_t i = 0; i < ARRAY_SIZE(pinmux_mclk); i++) {
        hal_iomux_set_io_drv(pinmux_mclk[i].pin, 0x6);
    }
    iomux_unlock(lock);
}

void hal_iomux_set_spicam0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_1wire[] = {
#if (SPICAM0_IOMUX_D0_INDEX == 34)
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_SYS_SPICAM_PCLK, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_SYS_SPICAM_D0, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_SYS_SPICAM_PCLK, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_SYS_SPICAM_D0, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
#ifdef SPICAM0_IOMUX_2WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_2wire[1] = {
#if (SPICAM0_IOMUX_D1_INDEX == 35)
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_SYS_SPICAM_D1, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_SYS_SPICAM_D1, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
#endif
#ifdef SPICAM0_IOMUX_4WIRE
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_spi_4wire[3] = {
#if (SPICAM0_IOMUX_D1_INDEX == 35)
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_SYS_SPICAM_D1, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_SYS_SPICAM_D2, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_SYS_SPICAM_D3, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_SYS_SPICAM_D1, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_SYS_SPICAM_D2, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_SYS_SPICAM_D3, SPICAM_VOLTAGE_SEL, HAL_IOMUX_PIN_NOPULL},
#endif
    };
#endif

    hal_iomux_init(pinmux_spi_1wire, ARRAY_SIZE(pinmux_spi_1wire));
#ifdef SPICAM0_IOMUX_2WIRE
    hal_iomux_init(pinmux_spi_2wire, ARRAY_SIZE(pinmux_spi_2wire));
#endif
#ifdef SPICAM0_IOMUX_4WIRE
    hal_iomux_init(pinmux_spi_4wire, ARRAY_SIZE(pinmux_spi_4wire));
#endif
}

void hal_iomux_set_dvpcam0(void)
{
    return;
}

void hal_iomux_set_i2c0(void)
{
#if (I2C0_IOMUX_INDEX == 22)
    hal_iomux_set_analog_i2c();
    // IOMUX_AON_GPIO_I2C_MODE should be kept in disabled state
    iomux->REG_048 &= ~IOMUX_AON_I2C0_M_SEL_GPIO;
#else
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C0_IOMUX_INDEX == 12)
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C0_IOMUX_INDEX == 24)
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C0_IOMUX_INDEX == 36)
        {HAL_IOMUX_PIN_P3_6, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_7, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C0_IOMUX_INDEX == 50)
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C0_IOMUX_INDEX == 62)
        {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P6_3, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C0_IOMUX_INDEX == 74)
        {HAL_IOMUX_PIN_P7_4, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P7_5, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P0_0, HAL_IOMUX_FUNC_SYS_I2C_M0_SCL, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_1, HAL_IOMUX_FUNC_SYS_I2C_M0_SDA, I2C0_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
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

void hal_iomux_set_i2c1(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C1_IOMUX_INDEX == 14)
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C1_IOMUX_INDEX == 26)
        {HAL_IOMUX_PIN_P2_6, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_7, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C1_IOMUX_INDEX == 40)
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C1_IOMUX_INDEX == 52)
        {HAL_IOMUX_PIN_P5_2, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_3, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C1_IOMUX_INDEX == 64)
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C1_IOMUX_INDEX == 76)
        {HAL_IOMUX_PIN_P7_6, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P7_7, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P0_2, HAL_IOMUX_FUNC_SYS_I2C_M1_SCL, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_3, HAL_IOMUX_FUNC_SYS_I2C_M1_SDA, I2C1_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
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
    //iomux->REG_048 |= IOMUX_AON_I2C1_M_SEL_GPIO;
}

void hal_iomux_set_i2c2(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C2_IOMUX_INDEX == 16)
        {HAL_IOMUX_PIN_P1_6, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C2_IOMUX_INDEX == 30)
        {HAL_IOMUX_PIN_P3_0, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_1, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C2_IOMUX_INDEX == 42)
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C2_IOMUX_INDEX == 54)
        {HAL_IOMUX_PIN_P5_4, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_5, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C2_IOMUX_INDEX == 66)
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P0_4, HAL_IOMUX_FUNC_SYS_I2C_M2_SCL, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_5, HAL_IOMUX_FUNC_SYS_I2C_M2_SDA, I2C2_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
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

void hal_iomux_set_i2c3(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C3_IOMUX_INDEX == 20)
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C3_IOMUX_INDEX == 32)
        {HAL_IOMUX_PIN_P3_2, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_3, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C3_IOMUX_INDEX == 44)
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C3_IOMUX_INDEX == 56)
        {HAL_IOMUX_PIN_P5_6, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P5_7, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C3_IOMUX_INDEX == 70)
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P0_6, HAL_IOMUX_FUNC_SYS_I2C_M3_SCL, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P0_7, HAL_IOMUX_FUNC_SYS_I2C_M3_SDA, I2C3_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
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

void hal_iomux_set_i2c4(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_i2c[] = {
#if (I2C4_IOMUX_INDEX == 22)
        {HAL_IOMUX_PIN_P2_2, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P2_3, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C4_IOMUX_INDEX == 34)
        {HAL_IOMUX_PIN_P3_4, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C4_IOMUX_INDEX == 46)
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C4_IOMUX_INDEX == 60)
        {HAL_IOMUX_PIN_P6_0, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P6_1, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#elif (I2C4_IOMUX_INDEX == 72)
        {HAL_IOMUX_PIN_P7_2, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P7_3, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_SYS_I2C_M4_SCL, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_SYS_I2C_M4_SDA, I2C4_VOLTAGE_SEL, HAL_IOMUX_PIN_PULLUP_ENABLE},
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

void hal_iomux_set_i3c0(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set i3c func
#if (I3C0_IOMUX_INDEX == 30)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P030_SEL_MASK | IOMUX_AON_GPIO_P031_SEL_MASK)) |
        IOMUX_AON_GPIO_P030_SEL(9) | IOMUX_AON_GPIO_P031_SEL(9);

    mask = (1 << HAL_IOMUX_PIN_P3_0) | (1 << HAL_IOMUX_PIN_P3_1);
    // Setup pullup
    iomux->REG_064 |= mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#elif (I3C0_IOMUX_INDEX == 46)
    iomux->REG_014 = (iomux->REG_014 & ~(IOMUX_AON_GPIO_P046_SEL_MASK | IOMUX_AON_GPIO_P047_SEL_MASK)) |
        IOMUX_AON_GPIO_P046_SEL(9) | IOMUX_AON_GPIO_P047_SEL(9);

    mask = (1 << (HAL_IOMUX_PIN_P4_6 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P4_7 - HAL_IOMUX_PIN_P4_0));
    // Setup pullup
    iomux->REG_068 |= mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (I3C0_IOMUX_INDEX == 70)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P070_SEL_MASK | IOMUX_AON_GPIO_P071_SEL_MASK)) |
        IOMUX_AON_GPIO_P070_SEL(9) | IOMUX_AON_GPIO_P071_SEL(9);

    mask = (1 << (HAL_IOMUX_PIN_P7_0 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P7_1 - HAL_IOMUX_PIN_P4_0));
    // Setup pullup
    iomux->REG_068 |= mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P004_SEL_MASK | IOMUX_AON_GPIO_P005_SEL_MASK)) |
        IOMUX_AON_GPIO_P004_SEL(9) | IOMUX_AON_GPIO_P005_SEL(9);

    mask = (1 << HAL_IOMUX_PIN_P0_4) | (1 << HAL_IOMUX_PIN_P0_5);
    // Setup pullup
    iomux->REG_064 |= mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);

}

void hal_iomux_set_pwm0(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set PWM0 func
#if (PWM0_IOMUX_INDEX == 32)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P032_SEL_MASK)) | IOMUX_AON_GPIO_P032_SEL(9);
    mask = (1 << HAL_IOMUX_PIN_P3_2);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (PWM0_IOMUX_INDEX == 50)
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P050_SEL_MASK)) | IOMUX_AON_GPIO_P050_SEL(9);
    mask = (1 << (HAL_IOMUX_PIN_P5_0 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (PWM0_IOMUX_INDEX == 72)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P072_SEL_MASK)) | IOMUX_AON_GPIO_P072_SEL(9);
    mask = (1 << (HAL_IOMUX_PIN_P7_2 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P006_SEL_MASK)) | IOMUX_AON_GPIO_P006_SEL(9);
    mask = (1 << HAL_IOMUX_PIN_P0_6);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_pwm1(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set PWM0 func
#if (PWM1_IOMUX_INDEX == 33)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P033_SEL_MASK)) | IOMUX_AON_GPIO_P033_SEL(9);
    mask = (1 << HAL_IOMUX_PIN_P3_3);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (PWM1_IOMUX_INDEX == 51)
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P051_SEL_MASK)) | IOMUX_AON_GPIO_P051_SEL(9);
    mask = (1 << (HAL_IOMUX_PIN_P5_1 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (PWM1_IOMUX_INDEX == 73)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P073_SEL_MASK)) | IOMUX_AON_GPIO_P073_SEL(9);
    mask = (1 << (HAL_IOMUX_PIN_P7_3 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P007_SEL_MASK)) | IOMUX_AON_GPIO_P007_SEL(9);
    mask = (1 << HAL_IOMUX_PIN_P0_7);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_pwm2(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set PWM0 func
#if (PWM2_IOMUX_INDEX == 34)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P034_SEL_MASK)) | IOMUX_AON_GPIO_P034_SEL(9);
    mask = (1 << HAL_IOMUX_PIN_P3_4);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (PWM2_IOMUX_INDEX == 52)
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P052_SEL_MASK)) | IOMUX_AON_GPIO_P052_SEL(9);
    mask = (1 << (HAL_IOMUX_PIN_P5_2 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (PWM2_IOMUX_INDEX == 74)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P074_SEL_MASK)) | IOMUX_AON_GPIO_P074_SEL(9);
    mask = (1 << (HAL_IOMUX_PIN_P7_4 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P010_SEL_MASK)) | IOMUX_AON_GPIO_P010_SEL(9);
    mask = (1 << HAL_IOMUX_PIN_P1_0);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_pwm3(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set PWM0 func
#if (PWM3_IOMUX_INDEX == 35)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P035_SEL_MASK)) | IOMUX_AON_GPIO_P035_SEL(9);
    mask = (1 << HAL_IOMUX_PIN_P3_5);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (PWM3_IOMUX_INDEX == 53)
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P053_SEL_MASK)) | IOMUX_AON_GPIO_P053_SEL(9);
    mask = (1 << (HAL_IOMUX_PIN_P5_3 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (PWM3_IOMUX_INDEX == 75)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P075_SEL_MASK)) | IOMUX_AON_GPIO_P075_SEL(9);
    mask = (1 << (HAL_IOMUX_PIN_P7_5 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P011_SEL_MASK)) | IOMUX_AON_GPIO_P011_SEL(9);
    mask = (1 << HAL_IOMUX_PIN_P1_1);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_clock_out(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set clock out func
#if (CLKOUT_IOMUX_INDEX == 11)
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P011_SEL_MASK)) | IOMUX_AON_GPIO_P011_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P1_1);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#else
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P000_SEL_MASK)) | IOMUX_AON_GPIO_P000_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P0_0);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_sys_clock_out(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set clock out func
#if (SYS_CLKOUT_IOMUX_INDEX == 30)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P030_SEL_MASK)) | IOMUX_AON_GPIO_P030_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P3_0);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (SYS_CLKOUT_IOMUX_INDEX == 34)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P034_SEL_MASK)) | IOMUX_AON_GPIO_P034_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P3_4);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (SYS_CLKOUT_IOMUX_INDEX == 40)
    iomux->REG_014 = (iomux->REG_014 & ~(IOMUX_AON_GPIO_P040_SEL_MASK)) | IOMUX_AON_GPIO_P040_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P4_0 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (SYS_CLKOUT_IOMUX_INDEX == 56)
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P056_SEL_MASK)) | IOMUX_AON_GPIO_P056_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P5_6 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (SYS_CLKOUT_IOMUX_INDEX == 67)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P067_SEL_MASK)) | IOMUX_AON_GPIO_P067_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P6_7 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P006_SEL_MASK)) | IOMUX_AON_GPIO_P006_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P0_6);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_btc_clock_out(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set clock out func
#if (BT_CLKOUT_IOMUX_INDEX == 25)
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P025_SEL_MASK)) | IOMUX_AON_GPIO_P025_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P2_5);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (BT_CLKOUT_IOMUX_INDEX == 31)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P031_SEL_MASK)) | IOMUX_AON_GPIO_P031_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P3_1);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (BT_CLKOUT_IOMUX_INDEX == 35)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P035_SEL_MASK)) | IOMUX_AON_GPIO_P035_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P3_5);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (BT_CLKOUT_IOMUX_INDEX == 41)
    iomux->REG_014 = (iomux->REG_014 & ~(IOMUX_AON_GPIO_P041_SEL_MASK)) | IOMUX_AON_GPIO_P041_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P4_1 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (BT_CLKOUT_IOMUX_INDEX == 57)
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P057_SEL_MASK)) | IOMUX_AON_GPIO_P057_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P5_7 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (BT_CLKOUT_IOMUX_INDEX == 70)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P070_SEL_MASK)) | IOMUX_AON_GPIO_P070_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P7_0 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P007_SEL_MASK)) | IOMUX_AON_GPIO_P007_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P0_7);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_hp_clock_out(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set clock out func
#if (HP_CLKOUT_IOMUX_INDEX == 60)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P060_SEL_MASK)) | IOMUX_AON_GPIO_P060_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P6_0 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (HP_CLKOUT_IOMUX_INDEX == 71)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P071_SEL_MASK)) | IOMUX_AON_GPIO_P071_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P7_1 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P010_SEL_MASK)) | IOMUX_AON_GPIO_P010_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P1_0);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_clock_32k(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set clock out func
#if (CLK32K_IOMUX_INDEX == 12)
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P012_SEL_MASK)) | IOMUX_AON_GPIO_P012_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P1_2);
    // setup pullup
    iomux->REG_064 |= mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#else
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P001_SEL_MASK)) | IOMUX_AON_GPIO_P001_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P0_1);
    // setup pullup
    iomux->REG_064 |= mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);

}

void hal_iomux_set_clock_req_in(int active_high)
{
    volatile uint32_t *reg_pu;
    volatile uint32_t *reg_pd;
    uint32_t pu_idx;
    uint32_t pd_idx;
    uint32_t lock;

    lock = iomux_lock();
    // Set clock out func
#if (CLK_REQ_IN_IOMUX_INDEX == 05)
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P005_SEL_MASK)) | IOMUX_AON_GPIO_P005_SEL(10);
    reg_pu = &iomux->REG_064;
    reg_pd = &iomux->REG_06C;
    pu_idx = (1 << HAL_IOMUX_PIN_P0_5);
    pd_idx = (1 << HAL_IOMUX_PIN_P0_5);
#elif (CLK_REQ_IN_IOMUX_INDEX == 16)
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P016_SEL_MASK)) | IOMUX_AON_GPIO_P016_SEL(10);
    reg_pu = &iomux->REG_064;
    reg_pd = &iomux->REG_06C;
    pu_idx = (1 << HAL_IOMUX_PIN_P1_6);
    pd_idx = (1 << HAL_IOMUX_PIN_P1_6);
#elif (CLK_REQ_IN_IOMUX_INDEX == 55)
    iomux->REG_018 = (iomux->REG_018 & ~(IOMUX_AON_GPIO_P055_SEL_MASK)) | IOMUX_AON_GPIO_P055_SEL(10);
    reg_pu = &iomux->REG_068;
    reg_pd = &iomux->REG_070;
    pu_idx = (1 << (HAL_IOMUX_PIN_P5_5 - HAL_IOMUX_PIN_P4_0));
    pd_idx = (1 << (HAL_IOMUX_PIN_P5_5 - HAL_IOMUX_PIN_P4_0));
#elif (CLK_REQ_IN_IOMUX_INDEX == 70)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P070_SEL_MASK)) | IOMUX_AON_GPIO_P070_SEL(11);
    reg_pu = &iomux->REG_068;
    reg_pd = &iomux->REG_070;
    pu_idx = (1 << (HAL_IOMUX_PIN_P7_0 - HAL_IOMUX_PIN_P4_0));
    pd_idx = (1 << (HAL_IOMUX_PIN_P7_0 - HAL_IOMUX_PIN_P4_0));
#else
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P077_SEL_MASK)) | IOMUX_AON_GPIO_P077_SEL(11);
    reg_pu = &iomux->REG_068;
    reg_pd = &iomux->REG_070;
    pu_idx = (1 << (HAL_IOMUX_PIN_P7_7 - HAL_IOMUX_PIN_P4_0));
    pd_idx = (1 << (HAL_IOMUX_PIN_P7_7 - HAL_IOMUX_PIN_P4_0));
#endif

    if (active_high) {
        *reg_pu &= ~(1 << pu_idx);
        *reg_pd |= (1 << pd_idx);
    } else {
        *reg_pd &= ~(1 << pd_idx);
        *reg_pu |= (1 << pu_idx);
    }

    iomux_unlock(lock);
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

    val = 12;

    lock = iomux_lock();

    // P4_0 ~ P4_7
    iomux->REG_014 = (iomux->REG_014 & ~(IOMUX_AON_GPIO_P040_SEL_MASK | IOMUX_AON_GPIO_P041_SEL_MASK |
        IOMUX_AON_GPIO_P042_SEL_MASK | IOMUX_AON_GPIO_P043_SEL_MASK | IOMUX_AON_GPIO_P044_SEL_MASK |
        IOMUX_AON_GPIO_P045_SEL_MASK | IOMUX_AON_GPIO_P046_SEL_MASK | IOMUX_AON_GPIO_P047_SEL_MASK)) |
        IOMUX_AON_GPIO_P040_SEL(val) | IOMUX_AON_GPIO_P041_SEL(val) | IOMUX_AON_GPIO_P042_SEL(val) | IOMUX_AON_GPIO_P043_SEL(val) |
        IOMUX_AON_GPIO_P044_SEL(val) | IOMUX_AON_GPIO_P045_SEL(val) | IOMUX_AON_GPIO_P046_SEL(val) | IOMUX_AON_GPIO_P047_SEL(val);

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
    uint32_t lock = iomux_lock();
#if (PTA_IOMUX_INDEX == 13)
    /*
    * P13 -> BT_ACTIVE
    * P14 -> BT_PRIO
    * P20 -> WF_ACTIVE
    */
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P013_SEL_MASK | IOMUX_AON_GPIO_P014_SEL_MASK)) |
        IOMUX_AON_GPIO_P013_SEL(11) | IOMUX_AON_GPIO_P014_SEL(11);
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P020_SEL_MASK)) | IOMUX_AON_GPIO_P020_SEL(11);
#elif (PTA_IOMUX_INDEX == 37)
    /*
    * P37 -> BT_ACTIVE
    * P40 -> BT_PRIO
    * P44 -> WF_ACTIVE
    */
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P037_SEL_MASK)) | IOMUX_AON_GPIO_P037_SEL(11);
    iomux->REG_014 = (iomux->REG_014 & ~(IOMUX_AON_GPIO_P040_SEL_MASK | IOMUX_AON_GPIO_P044_SEL_MASK)) |
        IOMUX_AON_GPIO_P040_SEL(11) | IOMUX_AON_GPIO_P044_SEL(11);
#endif
    iomux_unlock(lock);
}

void hal_iomux_set_bt_rf_sw(int rx_on, int tx_on)
{
    uint32_t lock;

    lock = iomux_lock();

    if (rx_on) {
#if (RXON_IOMUX_INDEX == 31)
        iomux->REG_010 = SET_BITFIELD(iomux->REG_010, IOMUX_AON_GPIO_P031_SEL, 11);
#else
        iomux->REG_004 = SET_BITFIELD(iomux->REG_004, IOMUX_AON_GPIO_P005_SEL, 11);
#endif
    }

    if (tx_on) {
#if (TXON_IOMUX_INDEX == 30)
        iomux->REG_010 = SET_BITFIELD(iomux->REG_010, IOMUX_AON_GPIO_P030_SEL, 11);
#else
        iomux->REG_004 = SET_BITFIELD(iomux->REG_004, IOMUX_AON_GPIO_P004_SEL, 11);
#endif
    }

    iomux_unlock(lock);
}

void hal_iomux_bt_3wire_tports_init(void)
{
    ///set gpio driver max
    iomux->REG_054 = (iomux->REG_054 |0xFF00000);
    ///select 3wire tports function
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P032_SEL_MASK | IOMUX_AON_GPIO_P033_SEL_MASK | IOMUX_AON_GPIO_P034_SEL_MASK)) |
        IOMUX_AON_GPIO_P032_SEL(11) | IOMUX_AON_GPIO_P033_SEL(11) | IOMUX_AON_GPIO_P034_SEL(11);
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

static void _hal_iomux_config_sys_spi_slave(uint32_t val)
{
    uint32_t lock;
    uint32_t reg_val;

    lock = iomux_lock();

    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P024_SEL_MASK | IOMUX_AON_GPIO_P025_SEL_MASK |
        IOMUX_AON_GPIO_P026_SEL_MASK | IOMUX_AON_GPIO_P027_SEL_MASK)) | IOMUX_AON_GPIO_P024_SEL(val) |
        IOMUX_AON_GPIO_P025_SEL(val) | IOMUX_AON_GPIO_P026_SEL(val) | IOMUX_AON_GPIO_P027_SEL(val);

    reg_val = IOMUX_AON_SPI_INTR_RESETN | IOMUX_AON_SPI_INTR_MASK;
    if (val == IOMUX_FUNC_VAL_GPIO) {
        iomux->REG_048 &= ~reg_val;
    } else {
        iomux->REG_048 |= reg_val;
    }

    iomux_unlock(lock);
}

void hal_iomux_set_debug_spi_slave(void)
{
    _hal_iomux_config_sys_spi_slave(9);
}

void hal_iomux_clear_debug_spi_slave(void)
{
    _hal_iomux_config_sys_spi_slave(IOMUX_FUNC_VAL_GPIO);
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

POSSIBLY_UNUSED void hal_iomux_set_sdmmc0(void)
{
    uint32_t mask;
    uint32_t val;

    mask = IOMUX_AON_GPIO_P060_SEL_MASK | IOMUX_AON_GPIO_P061_SEL_MASK | IOMUX_AON_GPIO_P062_SEL_MASK |
        IOMUX_AON_GPIO_P063_SEL_MASK | IOMUX_AON_GPIO_P064_SEL_MASK | IOMUX_AON_GPIO_P065_SEL_MASK;
    val = IOMUX_AON_GPIO_P060_SEL(7) | IOMUX_AON_GPIO_P061_SEL(7) | IOMUX_AON_GPIO_P062_SEL(7) |
        IOMUX_AON_GPIO_P063_SEL(7) | IOMUX_AON_GPIO_P064_SEL(7) | IOMUX_AON_GPIO_P065_SEL(7);
    iomux->REG_01C = (iomux->REG_01C & ~mask) | val;

#ifdef SDMMC0_IO_DRV
    mask = IOMUX_AON_GPIO_P06_DRV0_SEL_MASK | IOMUX_AON_GPIO_P06_DRV1_SEL_MASK | IOMUX_AON_GPIO_P06_DRV2_SEL_MASK |
        IOMUX_AON_GPIO_P06_DRV3_SEL_MASK | IOMUX_AON_GPIO_P06_DRV4_SEL_MASK | IOMUX_AON_GPIO_P06_DRV5_SEL_MASK;
    val = IOMUX_AON_GPIO_P06_DRV0_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P06_DRV1_SEL(SDMMC0_IO_DRV) |
        IOMUX_AON_GPIO_P06_DRV2_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P06_DRV3_SEL(SDMMC0_IO_DRV) |
        IOMUX_AON_GPIO_P06_DRV4_SEL(SDMMC0_IO_DRV) | IOMUX_AON_GPIO_P06_DRV5_SEL(SDMMC0_IO_DRV);
    iomux->REG_05C = (iomux->REG_05C & ~mask) | val;
#endif

    mask = (1 << (HAL_IOMUX_PIN_P6_0 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;

    if (SDMMC0_PULLUP_SEL == HAL_IOMUX_PIN_PULLUP_ENABLE) {
        mask = (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
            (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
            (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0));
        iomux->REG_068 |= mask;
    }
}

POSSIBLY_UNUSED void hal_iomux_clear_sdmmc0(void)
{
    uint32_t mask;
    uint32_t val;

    mask = IOMUX_AON_GPIO_P060_SEL_MASK | IOMUX_AON_GPIO_P061_SEL_MASK | IOMUX_AON_GPIO_P062_SEL_MASK |
        IOMUX_AON_GPIO_P063_SEL_MASK | IOMUX_AON_GPIO_P064_SEL_MASK | IOMUX_AON_GPIO_P065_SEL_MASK;
    val = IOMUX_AON_GPIO_P060_SEL(IOMUX_FUNC_VAL_GPIO) | IOMUX_AON_GPIO_P061_SEL(IOMUX_FUNC_VAL_GPIO) |
        IOMUX_AON_GPIO_P062_SEL(IOMUX_FUNC_VAL_GPIO) | IOMUX_AON_GPIO_P063_SEL(IOMUX_FUNC_VAL_GPIO) |
        IOMUX_AON_GPIO_P064_SEL(IOMUX_FUNC_VAL_GPIO) | IOMUX_AON_GPIO_P065_SEL(IOMUX_FUNC_VAL_GPIO);
    iomux->REG_010 = (iomux->REG_010 & ~mask) | val;

    mask = (1 << (HAL_IOMUX_PIN_P6_0 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;

    if (SDMMC0_CLEAR_RES_SEL == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
        // pulldown enable
        iomux->REG_070 |= mask;
    } else {
    mask = (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0));
        // Clear pulldown except clk
        iomux->REG_070 = (iomux->REG_070 & ~mask) | (1 << (HAL_IOMUX_PIN_P6_0 - HAL_IOMUX_PIN_P4_0));
    }
}

POSSIBLY_UNUSED void hal_iomux_set_sdmmc1(void)
{
    uint32_t mask;
    uint32_t val;

    mask = IOMUX_AON_GPIO_P060_SEL_MASK | IOMUX_AON_GPIO_P061_SEL_MASK | IOMUX_AON_GPIO_P062_SEL_MASK |
        IOMUX_AON_GPIO_P063_SEL_MASK | IOMUX_AON_GPIO_P064_SEL_MASK | IOMUX_AON_GPIO_P065_SEL_MASK;
    val = IOMUX_AON_GPIO_P060_SEL(8) | IOMUX_AON_GPIO_P061_SEL(8) | IOMUX_AON_GPIO_P062_SEL(8) |
        IOMUX_AON_GPIO_P063_SEL(8) | IOMUX_AON_GPIO_P064_SEL(8) | IOMUX_AON_GPIO_P065_SEL(8);
    iomux->REG_01C = (iomux->REG_01C & ~mask) | val;

#ifdef SDMMC1_IO_DRV
    mask = IOMUX_AON_GPIO_P06_DRV0_SEL_MASK | IOMUX_AON_GPIO_P06_DRV1_SEL_MASK | IOMUX_AON_GPIO_P06_DRV2_SEL_MASK |
        IOMUX_AON_GPIO_P06_DRV3_SEL_MASK | IOMUX_AON_GPIO_P06_DRV4_SEL_MASK | IOMUX_AON_GPIO_P06_DRV5_SEL_MASK;
    val = IOMUX_AON_GPIO_P06_DRV0_SEL(SDMMC1_IO_DRV) | IOMUX_AON_GPIO_P06_DRV1_SEL(SDMMC1_IO_DRV) |
        IOMUX_AON_GPIO_P06_DRV2_SEL(SDMMC1_IO_DRV) | IOMUX_AON_GPIO_P06_DRV3_SEL(SDMMC1_IO_DRV) |
        IOMUX_AON_GPIO_P06_DRV4_SEL(SDMMC1_IO_DRV) | IOMUX_AON_GPIO_P06_DRV5_SEL(SDMMC1_IO_DRV);
    iomux->REG_05C = (iomux->REG_05C & ~mask) | val;
#endif

    mask = (1 << (HAL_IOMUX_PIN_P6_0 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;

    if (SDMMC1_PULLUP_SEL == HAL_IOMUX_PIN_PULLUP_ENABLE) {
        mask = (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
            (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
            (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0));
        iomux->REG_068 |= mask;
    }
}

POSSIBLY_UNUSED void hal_iomux_clear_sdmmc1(void)
{
    uint32_t mask;
    uint32_t val;

    mask = IOMUX_AON_GPIO_P060_SEL_MASK | IOMUX_AON_GPIO_P061_SEL_MASK | IOMUX_AON_GPIO_P062_SEL_MASK |
        IOMUX_AON_GPIO_P063_SEL_MASK | IOMUX_AON_GPIO_P064_SEL_MASK | IOMUX_AON_GPIO_P065_SEL_MASK;
    val = IOMUX_AON_GPIO_P060_SEL(IOMUX_FUNC_VAL_GPIO) | IOMUX_AON_GPIO_P061_SEL(IOMUX_FUNC_VAL_GPIO) |
        IOMUX_AON_GPIO_P062_SEL(IOMUX_FUNC_VAL_GPIO) | IOMUX_AON_GPIO_P063_SEL(IOMUX_FUNC_VAL_GPIO) |
        IOMUX_AON_GPIO_P064_SEL(IOMUX_FUNC_VAL_GPIO) | IOMUX_AON_GPIO_P065_SEL(IOMUX_FUNC_VAL_GPIO);
    iomux->REG_010 = (iomux->REG_010 & ~mask) | val;

    mask = (1 << (HAL_IOMUX_PIN_P6_0 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;

    if (SDMMC1_CLEAR_RES_SEL == HAL_IOMUX_PIN_PULLDOWN_ENABLE) {
        // pulldown enable
        iomux->REG_070 |= mask;
    } else {
    mask = (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0)) |
        (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0)) | (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0));
        // Clear pulldown except clk
        iomux->REG_070 = (iomux->REG_070 & ~mask) | (1 << (HAL_IOMUX_PIN_P6_0 - HAL_IOMUX_PIN_P4_0));
    }
}

void hal_iomux_set_sdmmc0_dt_n_out_group(int enable)
{
}

void hal_iomux_set_sdio(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_sdio[] = {
#if (SDIO_IOMUX_INDEX == 46)
        {HAL_IOMUX_PIN_P4_6, HAL_IOMUX_FUNC_SYS_SDIO_SLV_CLK, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_7, HAL_IOMUX_FUNC_SYS_SDIO_SLV_CMD, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_0, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_1, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_2, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P5_3, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_SYS_SDIO_SLV_CLK, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_SYS_SDIO_SLV_CMD, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_SYS_SDIO_SLV_DATA3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux_sdio, ARRAY_SIZE(pinmux_sdio));
}

void hal_iomux_set_sdio_voltage(enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt)
{
}

enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T hal_iomux_get_sdio_voltage(void)
{
    return HAL_IOMUX_PIN_VOLTAGE_VIO;
}

void hal_iomux_single_wire_uart_rx(uint32_t uart)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_uart[] = {
#ifdef SINGLE_WIRE_UART_PMU
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {HAL_IOMUX_PIN_P7_1, HAL_IOMUX_FUNC_SYS_UART2_TX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
#else
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_SYS_UART2_RX, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
#endif
    };

#ifdef SINGLE_WIRE_UART_PMU
    ASSERT(uart == 2, "%s: Invalid uart! uart:%d", __func__, uart);
#endif

#ifndef SINGLE_WIRE_UART_PMU
    if (uart == HAL_UART_ID_2) {
        iomux->REG_09C &= ~IOMUX_AON_UART2_HALFN_SYS;
    }
#endif

    hal_iomux_init(pinmux_uart, ARRAY_SIZE(pinmux_uart));

#ifdef SINGLE_WIRE_UART_PMU
    pmu_uart_enable();
#endif
}

void hal_iomux_single_wire_uart_tx(uint32_t uart)
{
}

enum HAL_IOMUX_PIN_T hal_iomux_get_single_wire_irq_pin(uint32_t uart)
{
    enum HAL_IOMUX_PIN_T pin = HAL_IOMUX_PIN_NUM;

    if (uart != HAL_UART_ID_2) {
        return pin;
    }

#ifdef SINGLE_WIRE_UART_PMU
    pin = HAL_IOMUX_PIN_P7_0;
#else
    pin = HAL_IOMUX_PIN_P1_0;
#endif

    return pin;
}

void hal_iomux_set_single_wire_default_config(int index)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {HAL_IOMUX_PIN_P7_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_1[] = {
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };

    if (index == 0) {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&pinmux[0], 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)pinmux[0].pin, HAL_GPIO_DIR_IN, 0);
    } else if (index == 1) {
        hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&pinmux_1[0], 1);
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)pinmux_1[0].pin, HAL_GPIO_DIR_IN, 0);
    } else {
        ASSERT(false, "%s: Invalid index! %d", __func__, index);
    }
}

BOOT_TEXT_FLASH_LOC
void hal_iomux_set_flash2_qspi(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (NAND_IOMUX_INDEX == 20)
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CLK, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CS, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_2, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_3, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#elif (NAND_IOMUX_INDEX == 40)
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CLK, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CS, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#elif (NAND_IOMUX_INDEX == 62)
        {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CLK, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_3, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CS, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CLK, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_SYS_QSPI_NAND_CS, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D0, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D1, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D2, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_SYS_QSPI_NAND_D3, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

BOOT_TEXT_FLASH_LOC
void hal_iomux_clear_flash2_qspi(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (NAND_IOMUX_INDEX == 20)
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P2_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#elif (NAND_IOMUX_INDEX == 40)
        {HAL_IOMUX_PIN_P4_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P4_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#elif (NAND_IOMUX_INDEX == 62)
        {HAL_IOMUX_PIN_P6_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_6, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P6_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#else
        {HAL_IOMUX_PIN_P1_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_1, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_2, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {HAL_IOMUX_PIN_P1_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
}

void hal_iomux_set_lm_sensor0(void)
{
    uint32_t lock;
    uint32_t mask;
    uint32_t rx_idx;
    uint32_t tx_idx;

    lock = iomux_lock();
    // Set func
#if (LM_SENSOR0_IOMUX_INDEX == 43)
    iomux->REG_014 = (iomux->REG_014 & ~(IOMUX_AON_GPIO_P043_SEL_MASK | IOMUX_AON_GPIO_P044_SEL_MASK)) |
        IOMUX_AON_GPIO_P043_SEL(9) | IOMUX_AON_GPIO_P044_SEL(9);

    rx_idx = HAL_IOMUX_PIN_P4_3 - HAL_IOMUX_PIN_P4_0;
    tx_idx = HAL_IOMUX_PIN_P4_4 - HAL_IOMUX_PIN_P4_0;
    mask = (1 << rx_idx) | (1 << tx_idx);
    // Setup pullup
    iomux->REG_068 = (iomux->REG_068 & ~(1 << rx_idx)) | (1 << tx_idx);
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P017_SEL_MASK)) |IOMUX_AON_GPIO_P017_SEL(9);
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P020_SEL_MASK)) |IOMUX_AON_GPIO_P020_SEL(9);
    rx_idx = HAL_IOMUX_PIN_P1_7;
    tx_idx = HAL_IOMUX_PIN_P2_0;
    mask = (1 << rx_idx) | (1 << tx_idx);
    // Setup pullup
    iomux->REG_064 = (iomux->REG_064 & ~(1 << rx_idx)) | (1 << tx_idx);
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#endif
    iomux_unlock(lock);
}

void hal_iomux_clear_lm_sensor0(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
#if (LM_SENSOR0_IOMUX_INDEX == 43)
        {HAL_IOMUX_PIN_P4_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {HAL_IOMUX_PIN_P4_4, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
#else
        {HAL_IOMUX_PIN_P1_7, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
        {HAL_IOMUX_PIN_P2_0, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLDOWN_ENABLE},
#endif
    };

    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)pinmux[0].pin, HAL_GPIO_DIR_IN, 0);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)pinmux[1].pin, HAL_GPIO_DIR_IN, 0);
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
#if (PU_OSC_IOMUX_INDEX == 13)
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P013_SEL_MASK)) | IOMUX_AON_GPIO_P013_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P1_3);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#else
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P002_SEL_MASK)) | IOMUX_AON_GPIO_P002_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P0_2);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_pu_osc_sys(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set func
#if (SYS_PU_OSC_IOMUX_INDEX == 26)
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P026_SEL_MASK)) | IOMUX_AON_GPIO_P026_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P2_6);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (SYS_PU_OSC_IOMUX_INDEX == 32)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P032_SEL_MASK)) | IOMUX_AON_GPIO_P032_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P3_2);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (SYS_PU_OSC_IOMUX_INDEX == 36)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P036_SEL_MASK)) | IOMUX_AON_GPIO_P036_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P3_6);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (SYS_PU_OSC_IOMUX_INDEX == 42)
    iomux->REG_014 = (iomux->REG_014 & ~(IOMUX_AON_GPIO_P042_SEL_MASK)) | IOMUX_AON_GPIO_P042_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P4_2 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (SYS_PU_OSC_IOMUX_INDEX == 62)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P062_SEL_MASK)) | IOMUX_AON_GPIO_P062_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P6_2 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (SYS_PU_OSC_IOMUX_INDEX == 73)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P073_SEL_MASK)) | IOMUX_AON_GPIO_P073_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P7_3 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P020_SEL_MASK)) | IOMUX_AON_GPIO_P020_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P2_0);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_pu_osc_btc(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set func
#if (BTC_PU_OSC_IOMUX_INDEX == 27)
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P027_SEL_MASK)) | IOMUX_AON_GPIO_P027_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P2_7);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (BTC_PU_OSC_IOMUX_INDEX == 33)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P033_SEL_MASK)) | IOMUX_AON_GPIO_P033_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P3_3);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (BTC_PU_OSC_IOMUX_INDEX == 37)
    iomux->REG_010 = (iomux->REG_010 & ~(IOMUX_AON_GPIO_P037_SEL_MASK)) | IOMUX_AON_GPIO_P037_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P3_7);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C &= ~mask;
#elif (BTC_PU_OSC_IOMUX_INDEX == 43)
    iomux->REG_014 = (iomux->REG_014 & ~(IOMUX_AON_GPIO_P043_SEL_MASK)) | IOMUX_AON_GPIO_P043_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P4_3 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (BTC_PU_OSC_IOMUX_INDEX == 61)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P061_SEL_MASK)) | IOMUX_AON_GPIO_P061_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P6_1 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (BTC_PU_OSC_IOMUX_INDEX == 72)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P072_SEL_MASK)) | IOMUX_AON_GPIO_P072_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P7_2 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P017_SEL_MASK)) | IOMUX_AON_GPIO_P017_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P1_7);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_pu_osc_hp(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set func
#if (HP_PU_OSC_IOMUX_INDEX == 63)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P063_SEL_MASK)) | IOMUX_AON_GPIO_P063_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P6_3 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (HP_PU_OSC_IOMUX_INDEX == 74)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P074_SEL_MASK)) | IOMUX_AON_GPIO_P074_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P7_4 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P021_SEL_MASK)) | IOMUX_AON_GPIO_P021_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P2_1);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_pu_rc(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set func
#if (PU_RC_IOMUX_INDEX == 14)
    iomux->REG_008 = (iomux->REG_008 & ~(IOMUX_AON_GPIO_P014_SEL_MASK)) | IOMUX_AON_GPIO_P014_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P1_4);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#else
    iomux->REG_004 = (iomux->REG_004 & ~(IOMUX_AON_GPIO_P003_SEL_MASK)) | IOMUX_AON_GPIO_P003_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P0_3);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_pu_rc_sys(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set func
#if (SYS_PU_RC_IOMUX_INDEX == 64)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P064_SEL_MASK)) | IOMUX_AON_GPIO_P064_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P6_4 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (SYS_PU_RC_IOMUX_INDEX == 75)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P075_SEL_MASK)) | IOMUX_AON_GPIO_P075_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P7_5 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P022_SEL_MASK)) | IOMUX_AON_GPIO_P022_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P2_2);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_pu_rc_btc(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set func
#if (BTC_PU_RC_IOMUX_INDEX == 65)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P065_SEL_MASK)) | IOMUX_AON_GPIO_P065_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P6_5 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (BTC_PU_RC_IOMUX_INDEX == 76)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P076_SEL_MASK)) | IOMUX_AON_GPIO_P076_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P7_6 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P023_SEL_MASK)) | IOMUX_AON_GPIO_P023_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P2_3);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

void BOOT_TEXT_FLASH_LOC hal_iomux_set_pu_rc_hp(void)
{
    uint32_t mask;
    uint32_t lock;

    lock = iomux_lock();
    // Set func
#if (HP_PU_RC_IOMUX_INDEX == 66)
    iomux->REG_01C = (iomux->REG_01C & ~(IOMUX_AON_GPIO_P066_SEL_MASK)) | IOMUX_AON_GPIO_P066_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P6_6 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#elif (HP_PU_RC_IOMUX_INDEX == 77)
    iomux->REG_020 = (iomux->REG_020 & ~(IOMUX_AON_GPIO_P077_SEL_MASK)) | IOMUX_AON_GPIO_P077_SEL(10);
    mask = (1 << (HAL_IOMUX_PIN_P7_7 - HAL_IOMUX_PIN_P4_0));
    // Clear pullup
    iomux->REG_068 &= ~mask;
    // Clear pulldown
    iomux->REG_070 &= ~mask;
#else
    iomux->REG_00C = (iomux->REG_00C & ~(IOMUX_AON_GPIO_P024_SEL_MASK)) | IOMUX_AON_GPIO_P024_SEL(10);
    mask = (1 << HAL_IOMUX_PIN_P2_4);
    // Clear pullup
    iomux->REG_064 &= ~mask;
    // Clear pulldown
    iomux->REG_06C&= ~mask;
#endif
    iomux_unlock(lock);
}

enum HAL_IOMUX_PIN_T hal_iomux_get_uart_rx_pin(void)
{
#if (DEBUG_PORT == 1)
    return HAL_IOMUX_PIN_P2_2;
#elif (DEBUG_PORT == 2)
    return UART1_IOMUX_INDEX == 0 ? HAL_IOMUX_PIN_P5_2 : UART1_IOMUX_INDEX / 10 * 8 + UART1_IOMUX_INDEX % 10;
#elif (DEBUG_PORT == 3)
    return UART2_IOMUX_INDEX == 0 ? HAL_IOMUX_PIN_P1_0 : UART2_IOMUX_INDEX / 10 * 8 + UART2_IOMUX_INDEX % 10;
#else
    return HAL_IOMUX_PIN_LED_NUM;
#endif
}
