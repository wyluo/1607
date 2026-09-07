/***************************************************************************
 *
 * Copyright 2020-2021 BES.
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
#ifndef __HAL_CMU_BEST1600_H__
#define __HAL_CMU_BEST1600_H__

#ifdef __cplusplus
extern "C" {
#endif

enum HAL_CMU_MOD_ID_T {
    // HCLK/HRST
    HAL_CMU_MOD_H_AHB0,         // 0
    HAL_CMU_MOD_H_AHB1,         // 1
    HAL_CMU_MOD_H_AHB2,         // 2
    HAL_CMU_MOD_H_DMA0,         // 3
    HAL_CMU_MOD_H_DMA1,         // 4
    HAL_CMU_MOD_H_AH2H_AON,     // 5
    HAL_CMU_MOD_H_SYS_FLASH,    // 6
    HAL_CMU_MOD_H_SDMMC,        // 7
    HAL_CMU_MOD_H_USBC,         // 8
    HAL_CMU_MOD_H_USBH,         // 9
    HAL_CMU_MOD_H_CODEC_NA,     // 10
    HAL_CMU_MOD_H_SEC_ENG,      // 11
    HAL_CMU_MOD_H_GPU,          // 12
    HAL_CMU_MOD_H_LCDC,         // 13
    HAL_CMU_MOD_H_DISPPRE,      // 14
    HAL_CMU_MOD_H_DISP,         // 15
    HAL_CMU_MOD_H_DMA2D,        // 16
    HAL_CMU_MOD_H_AHB_S,        // 17
    HAL_CMU_MOD_H_PSRAM,        // 18
    HAL_CMU_MOD_H_SPI_AHB,      // 19
    // PCLK/PRST
    HAL_CMU_MOD_P_CMU,          // 20
    HAL_CMU_MOD_P_WDT,          // 21
    HAL_CMU_MOD_P_TIMER0,       // 22
    HAL_CMU_MOD_P_TIMER1,       // 23
    HAL_CMU_MOD_P_TIMER2,       // 24
    HAL_CMU_MOD_P_TIMER3,       // 25
    HAL_CMU_MOD_P_I2C0,         // 26
    HAL_CMU_MOD_P_I2C1,         // 27
    HAL_CMU_MOD_P_SPI0,         // 28
    HAL_CMU_MOD_P_SPI1,         // 29
    HAL_CMU_MOD_P_SPI_ITN,      // 30
    HAL_CMU_MOD_P_UART0,        // 31
    HAL_CMU_MOD_P_UART1,        // 32
    HAL_CMU_MOD_P_TRNG,         // 33
    HAL_CMU_MOD_P_I2S0,         // 34
    HAL_CMU_MOD_P_I2S1,         // 35
    HAL_CMU_MOD_P_SPDIF0,       // 36
    HAL_CMU_MOD_P_GPIO0,        // 37
    HAL_CMU_MOD_P_GPIO0_INT,    // 38
    HAL_CMU_MOD_P_GPIO1,        // 39
    HAL_CMU_MOD_P_GPIO1_INT,    // 40
    HAL_CMU_MOD_P_IOMUX,        // 41
    HAL_CMU_MOD_P_SEC_ENG,      // 42
    HAL_CMU_MOD_P_TZC,          // 43
    HAL_CMU_MOD_P_PCM,          // 44
    HAL_CMU_MOD_P_IRQCTL,       // 45
    HAL_CMU_MOD_P_PWM,          // 46
    HAL_CMU_MOD_P_TCNT,         // 47
    // OCLK/ORST
    HAL_CMU_MOD_O_SLEEP,        // 48
    HAL_CMU_MOD_O_SYS_FLASH,    // 49
    HAL_CMU_MOD_O_USB,          // 50
    HAL_CMU_MOD_O_SDMMC,        // 51
    HAL_CMU_MOD_O_WDT,          // 52
    HAL_CMU_MOD_O_TIMER0,       // 53
    HAL_CMU_MOD_O_TIMER1,       // 54
    HAL_CMU_MOD_O_TIMER2,       // 55
    HAL_CMU_MOD_O_TIMER3,       // 56
    HAL_CMU_MOD_O_I2C0,         // 57
    HAL_CMU_MOD_O_I2C1,         // 58
    HAL_CMU_MOD_O_SPI0,         // 59
    HAL_CMU_MOD_O_SPI1,         // 60
    HAL_CMU_MOD_O_SPI_ITN,      // 61
    HAL_CMU_MOD_O_UART0,        // 62
    HAL_CMU_MOD_O_UART1,        // 63
    HAL_CMU_MOD_O_EMMC,         // 64
    HAL_CMU_MOD_O_I2S0,         // 65
    HAL_CMU_MOD_O_I2S1,         // 66
    HAL_CMU_MOD_O_SPDIF0,       // 67
    HAL_CMU_MOD_O_USB32K,       // 68
    HAL_CMU_MOD_O_PSRAM,        // 69
    HAL_CMU_MOD_O_CORE0,        // 70
    HAL_CMU_MOD_O_CORETCM,      // 71
    HAL_CMU_MOD_O_COREROM,      // 72
    HAL_CMU_MOD_O_COREDBG,      // 73
    HAL_CMU_MOD_O_DSP,          // 74
    HAL_CMU_MOD_O_DSPTCM,       // 75
    HAL_CMU_MOD_O_GPUX1,        // 76
    HAL_CMU_MOD_O_GPIO0,        // 77
    HAL_CMU_MOD_O_GPIO1,        // 78
    HAL_CMU_MOD_O_IOMUX,        // 79
    // QCLK/QRST
    HAL_CMU_MOD_Q_BTH2SYS,      // 80
    HAL_CMU_MOD_Q_BTH2FLS,      // 81
    HAL_CMU_MOD_Q_SES2SYS,      // 82
    HAL_CMU_MOD_Q_DISPN2D,      // 83
    HAL_CMU_MOD_Q_DISTV2D,      // 84
    HAL_CMU_MOD_Q_LCDC_P,       // 85
    HAL_CMU_MOD_Q_DIS_PN,       // 86
    HAL_CMU_MOD_Q_DIS_TV,       // 87
    HAL_CMU_MOD_Q_DIS_PIX,      // 88
    HAL_CMU_MOD_Q_DIS_DSI,      // 89
    HAL_CMU_MOD_Q_DIS_QSPI,     // 90
    HAL_CMU_MOD_Q_PWM0,         // 91
    HAL_CMU_MOD_Q_PWM1,         // 92
    HAL_CMU_MOD_Q_PWM2,         // 93
    HAL_CMU_MOD_Q_PWM3,         // 94
    HAL_CMU_MOD_Q_PCM,          // 95
    HAL_CMU_MOD_Q_BTC2SYS,      // 96
    // XCLK/XRST
    HAL_CMU_MOD_X_CORE0,        // 97
    HAL_CMU_MOD_X_DSP,          // 98
    HAL_CMU_MOD_X_GPU,          // 99
    HAL_CMU_MOD_X_DMAX,         // 100
    HAL_CMU_MOD_X_NIC,          // 101
    HAL_CMU_MOD_X_DMA2D,        // 102
    HAL_CMU_MOD_X_DISP,         // 103
    HAL_CMU_MOD_X_DISPB,        // 104
    HAL_CMU_MOD_X_EMMC,         // 105
    HAL_CMU_MOD_X_FLASH_NA,     // 106
    HAL_CMU_MOD_X_CODEC,        // 107
    HAL_CMU_MOD_X_RAM0,         // 108
    HAL_CMU_MOD_X_RAM1,         // 109
    HAL_CMU_MOD_X_RAM2,         // 110
    HAL_CMU_MOD_X_RAM3,         // 111
    HAL_CMU_MOD_X_RAM4,         // 112
    HAL_CMU_MOD_X_RAM5,         // 113
    HAL_CMU_MOD_X_PSRAM,        // 114

    // AON ACLK/ARST
    HAL_CMU_AON_A_CMU,          // 115
    HAL_CMU_AON_A_GPIO0,        // 116
    HAL_CMU_AON_A_GPIO0_INT,    // 117
    HAL_CMU_AON_A_WDT,          // 118
    HAL_CMU_AON_A_TIMER0,       // 119
    HAL_CMU_AON_A_PSC,          // 120
    HAL_CMU_AON_A_IOMUX,        // 121
    HAL_CMU_AON_A_APBC,         // 122
    HAL_CMU_AON_A_H2H_MCU,      // 123
    HAL_CMU_AON_A_I2C_SLV,      // 124
    HAL_CMU_AON_A_TZC,          // 125
    HAL_CMU_AON_A_TIMER1,       // 126
    // AON OCLK/ORST
    HAL_CMU_AON_O_WDT,          // 127
    HAL_CMU_AON_O_TIMER0,       // 128
    HAL_CMU_AON_O_GPIO0,        // 129
    HAL_CMU_AON_O_IOMUX,        // 130
    HAL_CMU_AON_O_BTAON,        // 131
    HAL_CMU_AON_O_PSC,          // 132
    HAL_CMU_AON_O_TIMER1,       // 133
    // AON SUBSYS
    HAL_CMU_AON_MCU,            // 134
    HAL_CMU_AON_CODEC,          // 135
    HAL_CMU_AON_SENS,           // 136
    HAL_CMU_AON_BT,             // 137
    HAL_CMU_AON_MCUCPU,         // 138
    HAL_CMU_AON_SENSCPU,        // 139
    HAL_CMU_AON_BTCPU,          // 140
    HAL_CMU_AON_BTH,            // 141
    HAL_CMU_AON_BTHCPU,         // 142
    HAL_CMU_AON_MCUDSP,         // 143
    HAL_CMU_AON_GLOBAL,         // 144

    // BTH
    HAL_CMU_BTH_H_FLASH1,       // 145
    HAL_CMU_BTH_O_FLASH1,       // 146

    HAL_CMU_MOD_QTY,

    HAL_CMU_MOD_GLOBAL = HAL_CMU_AON_GLOBAL,
    HAL_CMU_MOD_BT = HAL_CMU_AON_BT,
    HAL_CMU_MOD_BTCPU = HAL_CMU_AON_BTCPU,

    HAL_CMU_MOD_O_PWM0 = HAL_CMU_MOD_Q_PWM0,
    HAL_CMU_MOD_O_PWM1 = HAL_CMU_MOD_Q_PWM1,
    HAL_CMU_MOD_O_PWM2 = HAL_CMU_MOD_Q_PWM2,
    HAL_CMU_MOD_O_PWM3 = HAL_CMU_MOD_Q_PWM3,

    HAL_CMU_MOD_O_PCM = HAL_CMU_MOD_Q_PCM,

    HAL_CMU_MOD_P_SPI = HAL_CMU_MOD_P_SPI0,
    HAL_CMU_MOD_O_SPI = HAL_CMU_MOD_O_SPI0,
    HAL_CMU_MOD_P_SLCD = HAL_CMU_MOD_P_SPI1,
    HAL_CMU_MOD_O_SLCD = HAL_CMU_MOD_O_SPI1,

    HAL_CMU_MOD_H_CODEC = HAL_CMU_MOD_X_CODEC,

    HAL_CMU_MOD_H_MCU = HAL_CMU_MOD_O_CORE0,

#ifdef ALT_BOOT_FLASH
    HAL_CMU_MOD_H_FLASH = HAL_CMU_BTH_H_FLASH1,
    HAL_CMU_MOD_O_FLASH = HAL_CMU_BTH_O_FLASH1,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_MOD_H_SYS_FLASH,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_MOD_O_SYS_FLASH,
#else
    HAL_CMU_MOD_H_FLASH = HAL_CMU_MOD_H_SYS_FLASH,
    HAL_CMU_MOD_O_FLASH = HAL_CMU_MOD_O_SYS_FLASH,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_BTH_H_FLASH1,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_BTH_O_FLASH1,
#endif
};

#define HAL_CMU_FREQ_32K                    HAL_CMU_AXI_FREQ_32K
#define HAL_CMU_FREQ_3M                     HAL_CMU_AXI_FREQ_3M
#define HAL_CMU_FREQ_3P25M                  HAL_CMU_AXI_FREQ_3P25M
#define HAL_CMU_FREQ_6M                     HAL_CMU_AXI_FREQ_6M
#define HAL_CMU_FREQ_6P5M                   HAL_CMU_AXI_FREQ_6P5M
#define HAL_CMU_FREQ_12M                    HAL_CMU_AXI_FREQ_12M
#define HAL_CMU_FREQ_13M                    HAL_CMU_AXI_FREQ_13M
#define HAL_CMU_FREQ_15M                    HAL_CMU_AXI_FREQ_15M
#define HAL_CMU_FREQ_18M                    HAL_CMU_AXI_FREQ_18M
#define HAL_CMU_FREQ_21M                    HAL_CMU_AXI_FREQ_21M
#define HAL_CMU_FREQ_24M                    HAL_CMU_AXI_FREQ_24M
#define HAL_CMU_FREQ_26M                    HAL_CMU_AXI_FREQ_26M
#define HAL_CMU_FREQ_30M                    HAL_CMU_AXI_FREQ_30M
#define HAL_CMU_FREQ_36M                    HAL_CMU_AXI_FREQ_36M
#define HAL_CMU_FREQ_42M                    HAL_CMU_AXI_FREQ_42M
#define HAL_CMU_FREQ_48M                    HAL_CMU_AXI_FREQ_48M
#define HAL_CMU_FREQ_52M                    HAL_CMU_AXI_FREQ_52M
#define HAL_CMU_FREQ_60M                    HAL_CMU_AXI_FREQ_60M
#define HAL_CMU_FREQ_72M                    HAL_CMU_AXI_FREQ_72M
#define HAL_CMU_FREQ_78M                    HAL_CMU_AXI_FREQ_78M
#define HAL_CMU_FREQ_84M                    HAL_CMU_AXI_FREQ_84M
#define HAL_CMU_FREQ_96M                    HAL_CMU_AXI_FREQ_96M
#define HAL_CMU_FREQ_104M                   HAL_CMU_AXI_FREQ_104M
#define HAL_CMU_FREQ_120M                   HAL_CMU_AXI_FREQ_120M
#define HAL_CMU_FREQ_144M                   HAL_CMU_AXI_FREQ_144M
#define HAL_CMU_FREQ_168M                   HAL_CMU_AXI_FREQ_168M
#define HAL_CMU_FREQ_192M                   HAL_CMU_AXI_FREQ_192M
#define HAL_CMU_FREQ_208M                   HAL_CMU_AXI_FREQ_208M
#ifdef AUD_PLL_DOUBLE
#define HAL_CMU_FREQ_240M                   HAL_CMU_AXI_FREQ_240M
#define HAL_CMU_FREQ_290M                   HAL_CMU_AXI_FREQ_290M
#define HAL_CMU_FREQ_340M                   HAL_CMU_AXI_FREQ_340M
#define HAL_CMU_FREQ_390M                   HAL_CMU_AXI_FREQ_390M
#endif
#define HAL_CMU_FREQ_QTY                    HAL_CMU_AXI_FREQ_QTY
#define HAL_CMU_FREQ_T                      HAL_CMU_AXI_FREQ_T

#define HAL_CMU_CLOCK_OUT_MCU_32K           HAL_CMU_CLOCK_OUT_SYS_32K
#define HAL_CMU_CLOCK_OUT_MCU_SYS           HAL_CMU_CLOCK_OUT_SYS_SYS
#define HAL_CMU_CLOCK_OUT_MCU_FLASH0        HAL_CMU_CLOCK_OUT_SYS_FLASH0
#define HAL_CMU_CLOCK_OUT_MCU_USB           HAL_CMU_CLOCK_OUT_SYS_USB
#define HAL_CMU_CLOCK_OUT_MCU_PCLK          HAL_CMU_CLOCK_OUT_SYS_PCLK
#define HAL_CMU_CLOCK_OUT_MCU_I2S0          HAL_CMU_CLOCK_OUT_SYS_I2S0
#define HAL_CMU_CLOCK_OUT_MCU_CORE          HAL_CMU_CLOCK_OUT_SYS_CORE
#define HAL_CMU_CLOCK_OUT_MCU_SPDIF0        HAL_CMU_CLOCK_OUT_SYS_SPDIF0
#define HAL_CMU_CLOCK_OUT_MCU_SDMMC         HAL_CMU_CLOCK_OUT_SYS_SDMMC
#define HAL_CMU_CLOCK_OUT_MCU_ISPI          HAL_CMU_CLOCK_OUT_SYS_ISPI
#define HAL_CMU_CLOCK_OUT_MCU_SPI1          HAL_CMU_CLOCK_OUT_SYS_SPI1
#define HAL_CMU_CLOCK_OUT_MCU_SPI0          HAL_CMU_CLOCK_OUT_SYS_SPI0
#define HAL_CMU_CLOCK_OUT_MCU_PSRAM         HAL_CMU_CLOCK_OUT_SYS_PSRAM
#define HAL_CMU_CLOCK_OUT_MCU_PIX           HAL_CMU_CLOCK_OUT_SYS_PIX
#define HAL_CMU_CLOCK_OUT_MCU_DISQSPI       HAL_CMU_CLOCK_OUT_SYS_PIX
#define HAL_CMU_CLOCK_OUT_MCU_DSI           HAL_CMU_CLOCK_OUT_SYS_DSI
#define HAL_CMU_CLOCK_OUT_MCU_EMMC          HAL_CMU_CLOCK_OUT_SYS_EMMC
#define HAL_CMU_CLOCK_OUT_MCU_GPU           HAL_CMU_CLOCK_OUT_SYS_GPU
#define HAL_CMU_CLOCK_OUT_MCU_LCDCP         HAL_CMU_CLOCK_OUT_SYS_LCDCP
#define HAL_CMU_CLOCK_OUT_MCU_QSPI          HAL_CMU_CLOCK_OUT_SYS_QSPI
#define HAL_CMU_CLOCK_OUT_MCU_PCM           HAL_CMU_CLOCK_OUT_SYS_PCM
#define HAL_CMU_CLOCK_OUT_MCU_I2S1          HAL_CMU_CLOCK_OUT_SYS_I2S1

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(hal_maincmu)

void hal_cmu_hifi4_sleep_register(void);

void hal_cmu_hifi4_sleep_deregister(void);

uint32_t hal_cmu_dma2d_get_mhz(void);

int hal_cmu_dma2d_set_mhz(uint32_t freqmhz);

#ifdef __cplusplus
}
#endif

#endif

