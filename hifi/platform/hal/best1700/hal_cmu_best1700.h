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
#ifndef __HAL_CMU_BEST1700_H__
#define __HAL_CMU_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

#define HAL_L2CACHE_VALID_VAL           { 0xAAAA, 0x5555, }

enum HAL_CMU_MOD_ID_T {
    // HCLK/HRST
    HAL_CMU_MOD_H_AHB0,         // 0
    HAL_CMU_MOD_H_AHB1,         // 1
    HAL_CMU_MOD_H_AHB2,         // 2
    HAL_CMU_MOD_H_DMA0,         // 3
    HAL_CMU_MOD_H_DMA1,         // 4
    HAL_CMU_MOD_H_AH2H_AON,     // 5
    HAL_CMU_MOD_H_REAL_FLASH0,  // 6
    HAL_CMU_MOD_H_SDMMC,        // 7
    HAL_CMU_MOD_H_USBC,         // 8
    HAL_CMU_MOD_H_USBH,         // 9
    HAL_CMU_MOD_H_CODEC_UNUSED, // 10
    HAL_CMU_MOD_H_SEC_ENG,      // 11
    HAL_CMU_MOD_H_GPU,          // 12
    HAL_CMU_MOD_H_LCDC,         // 13
    HAL_CMU_MOD_H_DISPPRE,      // 14
    HAL_CMU_MOD_H_DISP,         // 15
    HAL_CMU_MOD_H_DMA2D,        // 16
    HAL_CMU_MOD_H_AHB_S,        // 17
    HAL_CMU_MOD_H_PSRAM0,       // 18
    HAL_CMU_MOD_H_SPI_AHB,      // 19
    HAL_CMU_MOD_H_DMA2,         // 20
    HAL_CMU_MOD_H_H2X,          // 21
    HAL_CMU_MOD_H_AH2H_BTH,     // 22
    HAL_CMU_MOD_H_AH2H_BTC,     // 23
    HAL_CMU_MOD_H_AH2H_WF,      // 24
    HAL_CMU_MOD_H_DIS_PNG,      // 25
    HAL_CMU_MOD_H_DIS_MMU,      // 26
    HAL_CMU_MOD_H_I3C0,         // 27
    HAL_CMU_MOD_H_PS_MMU,       // 28
    HAL_CMU_MOD_H_REAL_FLASH1,  // 29
    HAL_CMU_MOD_H_JPEG,         // 30
    // PCLK/PRST
    HAL_CMU_MOD_P_CMU,          // 31
    HAL_CMU_MOD_P_WDT,          // 32
    HAL_CMU_MOD_P_TIMER0,       // 33
    HAL_CMU_MOD_P_TIMER1,       // 34
    HAL_CMU_MOD_P_TIMER2,       // 35
    HAL_CMU_MOD_P_TIMER3,       // 36
    HAL_CMU_MOD_P_I2C0,         // 37
    HAL_CMU_MOD_P_I2C1,         // 38
    HAL_CMU_MOD_P_SPI0,         // 39
    HAL_CMU_MOD_P_SPI1,         // 40
    HAL_CMU_MOD_P_SPI_ITN,      // 41
    HAL_CMU_MOD_P_UART0,        // 42
    HAL_CMU_MOD_P_UART1,        // 43
    HAL_CMU_MOD_P_WDT2,         // 44
    HAL_CMU_MOD_P_I2S0,         // 45
    HAL_CMU_MOD_P_I2S1,         // 46
    HAL_CMU_MOD_P_SPDIF0,       // 47
    HAL_CMU_MOD_P_UART2,        // 48
    HAL_CMU_MOD_P_DDR,          // 49
    HAL_CMU_MOD_P_SEC_ENG,      // 50
    HAL_CMU_MOD_P_TZC,          // 51
    HAL_CMU_MOD_P_I2C2,         // 52
    HAL_CMU_MOD_P_PCM,          // 53
    HAL_CMU_MOD_P_IRQCTL,       // 54
    HAL_CMU_MOD_P_PWM,          // 55
    HAL_CMU_MOD_P_TCNT,         // 56
    HAL_CMU_MOD_P_I2C3,         // 57
    HAL_CMU_MOD_P_I2C4,         // 58
    HAL_CMU_MOD_P_WDT1,         // 59
    HAL_CMU_MOD_P_SCI,          // 60
    // OCLK/ORST
    HAL_CMU_MOD_O_SLEEP,        // 61
    HAL_CMU_MOD_O_REAL_FLASH0,  // 62
    HAL_CMU_MOD_O_USB,          // 63
    HAL_CMU_MOD_O_SDMMC,        // 64
    HAL_CMU_MOD_O_WDT,          // 65
    HAL_CMU_MOD_O_TIMER0,       // 66
    HAL_CMU_MOD_O_TIMER1,       // 67
    HAL_CMU_MOD_O_TIMER2,       // 68
    HAL_CMU_MOD_O_TIMER3,       // 69
    HAL_CMU_MOD_O_I2C0,         // 70
    HAL_CMU_MOD_O_I2C1,         // 71
    HAL_CMU_MOD_O_SPI0,         // 72
    HAL_CMU_MOD_O_SPI1,         // 73
    HAL_CMU_MOD_O_SPI_ITN,      // 74
    HAL_CMU_MOD_O_UART0,        // 75
    HAL_CMU_MOD_O_UART1,        // 76
    HAL_CMU_MOD_O_EMMC,         // 77
    HAL_CMU_MOD_O_I2S0,         // 78
    HAL_CMU_MOD_O_I2S1,         // 79
    HAL_CMU_MOD_O_SPDIF0,       // 80
    HAL_CMU_MOD_O_USB32K,       // 81
    HAL_CMU_MOD_O_REAL_FLASH1,  // 82
    HAL_CMU_MOD_O_CORE0,        // 83
    HAL_CMU_MOD_O_CORE0TCM,     // 84
    HAL_CMU_MOD_O_COREROM,      // 85
    HAL_CMU_MOD_O_CORE0DBG,     // 86
    HAL_CMU_MOD_O_DSP0,         // 87
    HAL_CMU_MOD_O_DSP0TCM,      // 88
    HAL_CMU_MOD_O_GPUX1,        // 89
    HAL_CMU_MOD_O_UART2,        // 90
    HAL_CMU_MOD_O_I2C2,         // 91
    HAL_CMU_MOD_O_I2C3,         // 92
    // QCLK/QRST
    HAL_CMU_MOD_Q_BTH2SYS,      // 93
    HAL_CMU_MOD_Q_BTH2FLS,      // 94
    HAL_CMU_MOD_Q_WF2SYS,       // 95
    HAL_CMU_MOD_Q_DISPN2D,      // 96
    HAL_CMU_MOD_Q_DISTV2D,      // 97
    HAL_CMU_MOD_Q_LCDC_P,       // 98
    HAL_CMU_MOD_Q_DIS_PN,       // 99
    HAL_CMU_MOD_Q_DIS_TV,       // 100
    HAL_CMU_MOD_Q_DIS_PIX,      // 101
    HAL_CMU_MOD_Q_DMA2D,        // 102
    HAL_CMU_MOD_Q_DIS_QSPI,     // 103
    HAL_CMU_MOD_Q_PWM0,         // 104
    HAL_CMU_MOD_Q_PWM1,         // 105
    HAL_CMU_MOD_Q_PWM2,         // 106
    HAL_CMU_MOD_Q_PWM3,         // 107
    HAL_CMU_MOD_Q_PCM,          // 108
    HAL_CMU_MOD_Q_BTC2SYS,      // 109
    HAL_CMU_MOD_Q_I2C4,         // 110
    HAL_CMU_MOD_Q_WFDMA,        // 111
    HAL_CMU_MOD_Q_WDT1,         // 112
    HAL_CMU_MOD_Q_SCI,          // 113
    HAL_CMU_MOD_Q_WDT2,         // 114
    HAL_CMU_MOD_Q_I3C0,         // 115
    HAL_CMU_MOD_Q_CODEC,        // 116
    HAL_CMU_MOD_Q_DIS_PNG,      // 117
    HAL_CMU_MOD_Q_DIS_PIX1,     // 118
    HAL_CMU_MOD_Q_LCDC_P1,      // 119
    // UCLK/URST
    HAL_CMU_MOD_U_CORE1,        // 120
    HAL_CMU_MOD_U_CORE1TCM,     // 121
    HAL_CMU_MOD_U_CORE1DBG,     // 122
    HAL_CMU_MOD_U_CP0,          // 123
    HAL_CMU_MOD_U_CP1,          // 124
    HAL_CMU_MOD_U_L2CC,         // 125
    HAL_CMU_MOD_U_NIC_CORE,     // 126
    HAL_CMU_MOD_U_PHYDSI0,      // 127
    HAL_CMU_MOD_U_PHYDSI1,      // 128
    HAL_CMU_MOD_U_WF_TSF,       // 129
    HAL_CMU_MOD_U_PPS_CAL,      // 130
    HAL_CMU_MOD_U_EMMC32K,      // 131
    HAL_CMU_MOD_U_DUMP_PC,      // 132
    // XCLK/XRST
    HAL_CMU_MOD_X_STORE,        // 133
    HAL_CMU_MOD_X_DSP0,         // 134
    HAL_CMU_MOD_X_GPU,          // 135
    HAL_CMU_MOD_X_DMAX,         // 136
    HAL_CMU_MOD_X_NIC,          // 137
    HAL_CMU_MOD_X_DMA2D,        // 138
    HAL_CMU_MOD_X_DISP,         // 139
    HAL_CMU_MOD_X_DISPB,        // 140
    HAL_CMU_MOD_X_EMMC,         // 141
    HAL_CMU_MOD_X_FLASH,        // 142
    HAL_CMU_MOD_X_CODEC,        // 143
    HAL_CMU_MOD_X_RAM0,         // 144
    HAL_CMU_MOD_X_RAM1,         // 145
    HAL_CMU_MOD_X_RAM2,         // 146
    HAL_CMU_MOD_X_RAM3,         // 147
    HAL_CMU_MOD_X_RAM4,         // 148
    HAL_CMU_MOD_X_RAM5,         // 149
    HAL_CMU_MOD_X_RAM6,         // 150
    HAL_CMU_MOD_X_RAM7,         // 151
    HAL_CMU_MOD_X_DIS_PNG,      // 152
    HAL_CMU_MOD_X_DIS_MMU,      // 153
    HAL_CMU_MOD_X_PSRAM00,      // 154
    HAL_CMU_MOD_X_WF_TSF,       // 155
    HAL_CMU_MOD_X_WF_DUMP,      // 156
    HAL_CMU_MOD_X_PS1_MMU,      // 157
    HAL_CMU_MOD_X_SH,           // 158
    HAL_CMU_MOD_X_AHB3,         // 159
    HAL_CMU_MOD_X_PSRAM01,      // 160
    HAL_CMU_MOD_X_CRC,          // 161
    HAL_CMU_MOD_X_CHS,          // 162
    HAL_CMU_MOD_X_CRCCHS,       // 163
    HAL_CMU_MOD_X_QSPI,         // 164

    // AON ACLK/ARST
    HAL_CMU_AON_A_CMU,          // 165
    HAL_CMU_AON_A_GPIO0,        // 166
    HAL_CMU_AON_A_GPIO0_INT,    // 167
    HAL_CMU_AON_A_WDT,          // 168
    HAL_CMU_AON_A_TIMER0,       // 169
    HAL_CMU_AON_A_PSC,          // 170
    HAL_CMU_AON_A_IOMUX,        // 171
    HAL_CMU_AON_A_APBC,         // 172
    HAL_CMU_AON_A_H2H_MCU,      // 173
    HAL_CMU_AON_A_I2C_SLV,      // 174
    HAL_CMU_AON_A_TZC,          // 175
    HAL_CMU_AON_A_TIMER1,       // 176
    HAL_CMU_AON_A_GPIO1,        // 177
    HAL_CMU_AON_A_GPIO1_INT,    // 178
    HAL_CMU_AON_A_GPIO2,        // 179
    HAL_CMU_AON_A_GPIO2_INT,    // 180
    HAL_CMU_AON_A_TIMER2,       // 181
    HAL_CMU_AON_A_TIMER3,       // 182
    HAL_CMU_AON_A_WF_AON,       // 183
    HAL_CMU_AON_A_EFUSE,        // 184
    HAL_CMU_AON_A_AON_RAM,      // 185
    // AON OCLK/ORST
    HAL_CMU_AON_O_WDT,          // 186
    HAL_CMU_AON_O_TIMER0,       // 187
    HAL_CMU_AON_O_GPIO0,        // 188
    HAL_CMU_AON_O_IOMUX,        // 189
    HAL_CMU_AON_O_BTAON,        // 190
    HAL_CMU_AON_O_PSC,          // 191
    HAL_CMU_AON_O_TIMER1,       // 192
    HAL_CMU_AON_O_GPIO1,        // 193
    HAL_CMU_AON_O_GPIO2,        // 194
    HAL_CMU_AON_O_TIMER2,       // 195
    HAL_CMU_AON_O_TIMER3,       // 196
    HAL_CMU_AON_O_WF_AON_32K,   // 197
    HAL_CMU_AON_O_WF_AON_24M,   // 198
    HAL_CMU_AON_O_PSRAM0,       // 199
    HAL_CMU_AON_O_EFUSE,        // 200
    HAL_CMU_AON_O_SEC,          // 201
    // AON SUBSYS
    HAL_CMU_AON_MCU,            // 202
    HAL_CMU_AON_CODEC,          // 203
    HAL_CMU_AON_SENS,           // 204
    HAL_CMU_AON_BT,             // 205
    HAL_CMU_AON_WF,             // 206
    HAL_CMU_AON_MCUCPU0,        // 207
    HAL_CMU_AON_MCUCPU1,        // 208
    HAL_CMU_AON_BTCPU,          // 209
    HAL_CMU_AON_BTH,            // 210
    HAL_CMU_AON_BTHCPU0,        // 211
    HAL_CMU_AON_MCUDSP0,        // 212
    HAL_CMU_AON_WFCPU,          // 213
    HAL_CMU_AON_BTHCPU1,        // 214
    HAL_CMU_AON_MCUDSP1,        // 215
    HAL_CMU_AON_GLOBAL,         // 216

    // BTH
    HAL_CMU_BTH_H_FLASH1,       // 217
    HAL_CMU_BTH_O_FLASH1,       // 218

    HAL_CMU_MOD_QTY,

    HAL_CMU_MOD_GLOBAL = HAL_CMU_AON_GLOBAL,
    HAL_CMU_MOD_BT = HAL_CMU_AON_BT,
    HAL_CMU_MOD_BTCPU = HAL_CMU_AON_BTCPU,
    HAL_CMU_MOD_WFCPU = HAL_CMU_AON_WFCPU,

    HAL_CMU_MOD_O_PWM0 = HAL_CMU_MOD_Q_PWM0,
    HAL_CMU_MOD_O_PWM1 = HAL_CMU_MOD_Q_PWM1,
    HAL_CMU_MOD_O_PWM2 = HAL_CMU_MOD_Q_PWM2,
    HAL_CMU_MOD_O_PWM3 = HAL_CMU_MOD_Q_PWM3,

    HAL_CMU_MOD_O_PCM = HAL_CMU_MOD_Q_PCM,
    HAL_CMU_MOD_O_I2C4 = HAL_CMU_MOD_Q_I2C4,
    HAL_CMU_MOD_O_I3C0 = HAL_CMU_MOD_Q_I3C0,

    HAL_CMU_MOD_P_SPI = HAL_CMU_MOD_P_SPI0,
    HAL_CMU_MOD_O_SPI = HAL_CMU_MOD_O_SPI0,
    HAL_CMU_MOD_P_SLCD = HAL_CMU_MOD_P_SPI1,
    HAL_CMU_MOD_O_SLCD = HAL_CMU_MOD_O_SPI1,

    HAL_CMU_MOD_H_CODEC = HAL_CMU_MOD_X_CODEC,
    HAL_CMU_MOD_H_MCU = HAL_CMU_MOD_O_CORE0,
    HAL_CMU_MOD_H_QSPI = HAL_CMU_MOD_X_QSPI,
    HAL_CMU_MOD_O_QSPI = HAL_CMU_MOD_QTY,

#ifdef ALT_BOOT_FLASH
    HAL_CMU_MOD_H_FLASH = HAL_CMU_BTH_H_FLASH1,
    HAL_CMU_MOD_O_FLASH = HAL_CMU_BTH_O_FLASH1,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_MOD_H_REAL_FLASH0,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_MOD_O_REAL_FLASH0,
#else
    HAL_CMU_MOD_H_FLASH = HAL_CMU_MOD_H_REAL_FLASH0,
    HAL_CMU_MOD_O_FLASH = HAL_CMU_MOD_O_REAL_FLASH0,
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_BTH_H_FLASH1,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_BTH_O_FLASH1,
#endif
    HAL_CMU_MOD_H_FLASH2 = HAL_CMU_MOD_H_REAL_FLASH1,
    HAL_CMU_MOD_O_FLASH2 = HAL_CMU_MOD_O_REAL_FLASH1,

    HAL_CMU_MOD_H_WF_TSF = HAL_CMU_MOD_X_WF_TSF,
    HAL_CMU_MOD_O_TSF = HAL_CMU_MOD_U_WF_TSF,
};

enum HAL_MEMSC_ID_T {
    HAL_MEMSC_ID_0,
    HAL_MEMSC_ID_1,
    HAL_MEMSC_ID_2,
    HAL_MEMSC_ID_3,
    HAL_MEMSC_ID_4,
    HAL_MEMSC_ID_5,
    HAL_MEMSC_ID_6,
    HAL_MEMSC_ID_7,

    HAL_MEMSC_ID_QTY
};
#define HAL_MEMSC_ID_T                      HAL_MEMSC_ID_T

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
#define HAL_CMU_CLOCK_OUT_MCU_DSI           HAL_CMU_CLOCK_OUT_SYS_DSI
#define HAL_CMU_CLOCK_OUT_MCU_EMMC          HAL_CMU_CLOCK_OUT_SYS_EMMC
#define HAL_CMU_CLOCK_OUT_MCU_GPU           HAL_CMU_CLOCK_OUT_SYS_GPU
#define HAL_CMU_CLOCK_OUT_MCU_LCDCP         HAL_CMU_CLOCK_OUT_SYS_LCDCP
#define HAL_CMU_CLOCK_OUT_MCU_DISQSPI       HAL_CMU_CLOCK_OUT_SYS_QSPI
#define HAL_CMU_CLOCK_OUT_MCU_PCM           HAL_CMU_CLOCK_OUT_SYS_PCM
#define HAL_CMU_CLOCK_OUT_MCU_I2S1          HAL_CMU_CLOCK_OUT_SYS_I2S1

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(hal_maincmu)

uint32_t hal_cmu_m55c1_sleep_req_get(void);

void hal_cmu_m55c1_sleep_signal_set(void);

void hal_cmu_m55c1_sleep_register(void);

void hal_cmu_m55c1_sleep_deregister(void);

uint32_t hal_cmu_hifi4_sleep_req_get(void);

void hal_cmu_hifi4_sleep_signal_set(void);

void hal_cmu_hifi4_sleep_register(void);

void hal_cmu_hifi4_sleep_deregister(void);

uint32_t hal_cmu_sys_get_freq_value(void);

void hal_cmu_programmer_chip_init(void);

void hal_cmu_jpeg_clock_enable(void);

void hal_cmu_jpeg_clock_disable(void);

void hal_cmu_png_clock_enable(uint16_t freqmhz);

void hal_cmu_png_clock_disable(void);

void hal_cmu_l2cache_clock_enable(int id);

void hal_cmu_l2cache_clock_disable(int id);

int hal_cmu_l2cache_clock_enabled(int id);

#ifdef __cplusplus
}
#endif

#endif

