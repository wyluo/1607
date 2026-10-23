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
#ifndef __HAL_BTHCMU_BEST1700_H__
#define __HAL_BTHCMU_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

enum HAL_CMU_MOD_ID_T {
    // HCLK/HRST
    HAL_CMU_MOD_H_CORE0,        // 0
    HAL_CMU_MOD_H_CORE1,        // 1
    HAL_CMU_MOD_H_CACHE0,       // 2
    HAL_CMU_MOD_H_FLASH_UNUSED, // 3
    HAL_CMU_MOD_H_FLASH_BTH,    // 4
    HAL_CMU_MOD_H_GDMA,         // 5
    HAL_CMU_MOD_H_ADMA,         // 6
    HAL_CMU_MOD_H_AHB0,         // 7
    HAL_CMU_MOD_H_AHB1,         // 8
    HAL_CMU_MOD_H_AH2H_BT,      // 9
    HAL_CMU_MOD_H_AH2H_WF,      // 10
    HAL_CMU_MOD_H_AH2H_WFDMA,   // 11
    HAL_CMU_MOD_H_CACHE1,       // 12
    HAL_CMU_MOD_H_BT_TPORT,     // 13
    HAL_CMU_MOD_H_BT_DUMP,      // 14
    HAL_CMU_MOD_H_CODEC,        // 15
    HAL_CMU_MOD_H_RAM0,         // 16
    HAL_CMU_MOD_H_RAM1,         // 17
    HAL_CMU_MOD_H_RAM2,         // 18
    HAL_CMU_MOD_H_RAM3,         // 19
    HAL_CMU_MOD_H_RAM4,         // 20
    HAL_CMU_MOD_H_RAM5,         // 21
    HAL_CMU_MOD_H_RAM6,         // 22
    HAL_CMU_MOD_H_AH2H_SYS,     // 23
    HAL_CMU_MOD_H_SENSOR_ENG0,  // 24
    HAL_CMU_MOD_H_SENSOR_ENG1,  // 25
    HAL_CMU_MOD_H_SENSOR_ENG2,  // 26
    HAL_CMU_MOD_H_SENSOR_ENG3,  // 27
    HAL_CMU_MOD_H_SPI_SLV,      // 28
    HAL_CMU_MOD_H_AH2H_AON,     // 29
    HAL_CMU_MOD_H_CORDIC,       // 30
    HAL_CMU_MOD_H_I3C0,         // 31
    // QCLK/QRST
    HAL_CMU_MOD_Q_BECO0,        // 32
    HAL_CMU_MOD_Q_BECO1,        // 33
    HAL_CMU_MOD_Q_WF_TSF,       // 34
    HAL_CMU_MOD_Q_SDMMC,        // 35
    HAL_CMU_MOD_Q_DUMP_CPU,     // 36
    HAL_CMU_MOD_Q_RAM7,         // 37
    HAL_CMU_MOD_Q_RAM8,         // 38
    HAL_CMU_MOD_Q_CACHE_BR,     // 39
    HAL_CMU_MOD_Q_BUS_BR,       // 40
    // PCLK/PRST
    HAL_CMU_MOD_P_CMU,          // 41
    HAL_CMU_MOD_P_WDT,          // 42
    HAL_CMU_MOD_P_TIMER0,       // 43
    HAL_CMU_MOD_P_TIMER1,       // 44
    HAL_CMU_MOD_P_TIMER2,       // 45
    HAL_CMU_MOD_P_TIMER3,       // 46
    HAL_CMU_MOD_P_I2C0,         // 47
    HAL_CMU_MOD_P_I2C1,         // 48
    HAL_CMU_MOD_P_I2C2,         // 49
    HAL_CMU_MOD_P_SPI_ITN,      // 50
    HAL_CMU_MOD_P_I2C3,         // 51
    HAL_CMU_MOD_P_UART0,        // 52
    HAL_CMU_MOD_P_UART1,        // 53
    HAL_CMU_MOD_P_I2C4,         // 54
    HAL_CMU_MOD_P_PCM,          // 55
    HAL_CMU_MOD_P_I2S0,         // 56
    HAL_CMU_MOD_P_SPI0,         // 57
    HAL_CMU_MOD_P_SPI1,         // 58
    HAL_CMU_MOD_P_RESERVED0,    // 59
    HAL_CMU_MOD_P_RESERVED1,    // 60
    HAL_CMU_MOD_P_TZC,          // 61
    HAL_CMU_MOD_P_RESERVED2,    // 62
    HAL_CMU_MOD_P_UART2,        // 63
    HAL_CMU_MOD_P_PWM,          // 64
    HAL_CMU_MOD_P_LM0,          // 65
    HAL_CMU_MOD_P_WDT1,         // 66
    HAL_CMU_MOD_P_I2S1,         // 67
    HAL_CMU_MOD_P_SPDIF0,       // 68
    // OCLK/ORST
    HAL_CMU_MOD_O_SLEEP,        // 69
    HAL_CMU_MOD_O_FLASH_BTH,    // 70
    HAL_CMU_MOD_O_WDT,          // 71
    HAL_CMU_MOD_O_TIMER0,       // 72
    HAL_CMU_MOD_O_TIMER1,       // 73
    HAL_CMU_MOD_O_TIMER2,       // 74
    HAL_CMU_MOD_O_TIMER3,       // 75
    HAL_CMU_MOD_O_I2C0,         // 76
    HAL_CMU_MOD_O_I2C1,         // 77
    HAL_CMU_MOD_O_I2C2,         // 78
    HAL_CMU_MOD_O_SPI_ITN,      // 79
    HAL_CMU_MOD_O_I2C3,         // 80
    HAL_CMU_MOD_O_UART0,        // 81
    HAL_CMU_MOD_O_UART1,        // 82
    HAL_CMU_MOD_O_I2C4,         // 83
    HAL_CMU_MOD_O_PCM,          // 84
    HAL_CMU_MOD_O_I2S0,         // 85
    HAL_CMU_MOD_O_SPI0,         // 86
    HAL_CMU_MOD_O_SPI1,         // 87
    HAL_CMU_MOD_O_UART2,        // 88
    HAL_CMU_MOD_O_PWM0,         // 89
    HAL_CMU_MOD_O_PWM1,         // 90
    HAL_CMU_MOD_O_PWM2,         // 91
    HAL_CMU_MOD_O_PWM3,         // 92
    HAL_CMU_MOD_O_WDT1,         // 93
    HAL_CMU_MOD_O_I2S1,         // 94
    HAL_CMU_MOD_O_SPDIF0,       // 95
    HAL_CMU_MOD_O_CAL32K,       // 96
    HAL_CMU_MOD_O_CAL26M,       // 97
    HAL_CMU_MOD_O_I3C0,         // 98
    HAL_CMU_MOD_O_WF_TSF,       // 99
    HAL_CMU_MOD_O_SDMMC,        // 100

    // AON ACLK/ARST
    HAL_CMU_AON_A_CMU,          // 101
    HAL_CMU_AON_A_GPIO0,        // 102
    HAL_CMU_AON_A_GPIO0_INT,    // 103
    HAL_CMU_AON_A_WDT,          // 104
    HAL_CMU_AON_A_TIMER0,       // 105
    HAL_CMU_AON_A_PSC,          // 106
    HAL_CMU_AON_A_IOMUX,        // 107
    HAL_CMU_AON_A_APBC,         // 108
    HAL_CMU_AON_A_H2H_MCU,      // 109
    HAL_CMU_AON_A_I2C_SLV,      // 110
    HAL_CMU_AON_A_TZC,          // 111
    HAL_CMU_AON_A_TIMER1,       // 112
    HAL_CMU_AON_A_GPIO1,        // 113
    HAL_CMU_AON_A_GPIO1_INT,    // 114
    HAL_CMU_AON_A_GPIO2,        // 115
    HAL_CMU_AON_A_GPIO2_INT,    // 116
    HAL_CMU_AON_A_TIMER2,       // 117
    HAL_CMU_AON_A_TIMER3,       // 118
    HAL_CMU_AON_A_WF_AON,       // 119
    HAL_CMU_AON_A_EFUSE,        // 120
    HAL_CMU_AON_A_AON_RAM,      // 121
    // AON OCLK/ORST
    HAL_CMU_AON_O_WDT,          // 122
    HAL_CMU_AON_O_TIMER0,       // 123
    HAL_CMU_AON_O_GPIO0,        // 124
    HAL_CMU_AON_O_IOMUX,        // 125
    HAL_CMU_AON_O_BTAON,        // 126
    HAL_CMU_AON_O_PSC,          // 127
    HAL_CMU_AON_O_TIMER1,       // 128
    HAL_CMU_AON_O_GPIO1,        // 129
    HAL_CMU_AON_O_GPIO2,        // 130
    HAL_CMU_AON_O_TIMER2,       // 131
    HAL_CMU_AON_O_TIMER3,       // 132
    HAL_CMU_AON_O_WF_AON_32K,   // 133
    HAL_CMU_AON_O_WF_AON_24M,   // 134
    HAL_CMU_AON_O_PSRAM0,       // 135
    HAL_CMU_AON_O_EFUSE,        // 136
    HAL_CMU_AON_O_SEC,          // 137
    // AON SUBSYS
    HAL_CMU_AON_MCU,            // 138
    HAL_CMU_AON_CODEC,          // 139
    HAL_CMU_AON_SENS,           // 140
    HAL_CMU_AON_BT,             // 141
    HAL_CMU_AON_WF,             // 142
    HAL_CMU_AON_MCUCPU0,        // 143
    HAL_CMU_AON_MCUCPU1,        // 144
    HAL_CMU_AON_BTCPU,          // 145
    HAL_CMU_AON_BTH,            // 146
    HAL_CMU_AON_BTHCPU0,        // 147
    HAL_CMU_AON_MCUDSP0,        // 148
    HAL_CMU_AON_WFCPU,          // 149
    HAL_CMU_AON_BTHCPU1,        // 150
    HAL_CMU_AON_MCUDSP1,        // 151
    HAL_CMU_AON_GLOBAL,         // 152

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    // SYS HCLK/HRST
    HAL_CMU_SYS_H_AHB0,         // 153
    HAL_CMU_SYS_H_AHB1,         // 154
    HAL_CMU_SYS_H_AHB2,         // 155
    HAL_CMU_SYS_H_DMA0,         // 156
    HAL_CMU_SYS_H_DMA1,         // 157
    HAL_CMU_SYS_H_AH2H_AON,     // 158
    HAL_CMU_SYS_H_REAL_FLASH0,  // 159
    HAL_CMU_SYS_H_SDMMC,        // 160
    HAL_CMU_SYS_H_USBC,         // 161
    HAL_CMU_SYS_H_USBH,         // 162
    HAL_CMU_SYS_H_CODEC_UNUSED, // 163
    HAL_CMU_SYS_H_SEC_ENG,      // 164
    HAL_CMU_SYS_H_GPU,          // 165
    HAL_CMU_SYS_H_LCDC,         // 166
    HAL_CMU_SYS_H_DISPPRE,      // 167
    HAL_CMU_SYS_H_DISP,         // 168
    HAL_CMU_SYS_H_DMA2D,        // 169
    HAL_CMU_SYS_H_AHB_S,        // 170
    HAL_CMU_SYS_H_PSRAM0,       // 171
    HAL_CMU_SYS_H_SPI_AHB,      // 172
    HAL_CMU_SYS_H_DMA2,         // 173
    HAL_CMU_SYS_H_H2X,          // 174
    HAL_CMU_SYS_H_AH2H_BTH,     // 175
    HAL_CMU_SYS_H_AH2H_BTC,     // 176
    HAL_CMU_SYS_H_AH2H_WF,      // 177
    HAL_CMU_SYS_H_DIS_PNG,      // 178
    HAL_CMU_SYS_H_DIS_MMU,      // 179
    HAL_CMU_SYS_H_I3C0,         // 180
    HAL_CMU_SYS_H_PS_MMU,       // 181
    HAL_CMU_SYS_H_REAL_FLASH1,  // 182
    HAL_CMU_SYS_H_JPEG,         // 183
    // SYS PCLK/PRST
    HAL_CMU_SYS_P_CMU,          // 184
    HAL_CMU_SYS_P_WDT,          // 185
    HAL_CMU_SYS_P_TIMER0,       // 186
    HAL_CMU_SYS_P_TIMER1,       // 187
    HAL_CMU_SYS_P_TIMER2,       // 188
    HAL_CMU_SYS_P_TIMER3,       // 189
    HAL_CMU_SYS_P_I2C0,         // 190
    HAL_CMU_SYS_P_I2C1,         // 191
    HAL_CMU_SYS_P_SPI0,         // 192
    HAL_CMU_SYS_P_SPI1,         // 193
    HAL_CMU_SYS_P_SPI_ITN,      // 194
    HAL_CMU_SYS_P_UART0,        // 195
    HAL_CMU_SYS_P_UART1,        // 196
    HAL_CMU_SYS_P_WDT2,         // 197
    HAL_CMU_SYS_P_I2S0,         // 198
    HAL_CMU_SYS_P_I2S1,         // 199
    HAL_CMU_SYS_P_SPDIF0,       // 200
    HAL_CMU_SYS_P_UART2,        // 201
    HAL_CMU_SYS_P_DDR,          // 202
    HAL_CMU_SYS_P_SEC_ENG,      // 203
    HAL_CMU_SYS_P_TZC,          // 204
    HAL_CMU_SYS_P_I2C2,         // 205
    HAL_CMU_SYS_P_PCM,          // 206
    HAL_CMU_SYS_P_IRQCTL,       // 207
    HAL_CMU_SYS_P_PWM,          // 208
    HAL_CMU_SYS_P_TCNT,         // 209
    HAL_CMU_SYS_P_I2C3,         // 210
    HAL_CMU_SYS_P_I2C4,         // 211
    HAL_CMU_SYS_P_WDT1,         // 212
    HAL_CMU_SYS_P_SCI,          // 213
    // SYS OCLK/ORST
    HAL_CMU_SYS_O_SLEEP,        // 214
    HAL_CMU_SYS_O_REAL_FLASH0,  // 215
    HAL_CMU_SYS_O_USB,          // 216
    HAL_CMU_SYS_O_SDMMC,        // 217
    HAL_CMU_SYS_O_WDT,          // 218
    HAL_CMU_SYS_O_TIMER0,       // 219
    HAL_CMU_SYS_O_TIMER1,       // 220
    HAL_CMU_SYS_O_TIMER2,       // 221
    HAL_CMU_SYS_O_TIMER3,       // 222
    HAL_CMU_SYS_O_I2C0,         // 223
    HAL_CMU_SYS_O_I2C1,         // 224
    HAL_CMU_SYS_O_SPI0,         // 225
    HAL_CMU_SYS_O_SPI1,         // 226
    HAL_CMU_SYS_O_SPI_ITN,      // 227
    HAL_CMU_SYS_O_UART0,        // 228
    HAL_CMU_SYS_O_UART1,        // 229
    HAL_CMU_SYS_O_EMMC,         // 230
    HAL_CMU_SYS_O_I2S0,         // 231
    HAL_CMU_SYS_O_I2S1,         // 232
    HAL_CMU_SYS_O_SPDIF0,       // 233
    HAL_CMU_SYS_O_USB32K,       // 234
    HAL_CMU_SYS_O_REAL_FLASH1,  // 235
    HAL_CMU_SYS_O_CORE0,        // 236
    HAL_CMU_SYS_O_CORE0TCM,     // 237
    HAL_CMU_SYS_O_COREROM,      // 238
    HAL_CMU_SYS_O_CORE0DBG,     // 239
    HAL_CMU_SYS_O_DSP0,         // 240
    HAL_CMU_SYS_O_DSP0TCM,      // 241
    HAL_CMU_SYS_O_GPUX1,        // 242
    HAL_CMU_SYS_O_UART2,        // 243
    HAL_CMU_SYS_O_I2C2,         // 244
    HAL_CMU_SYS_O_I2C3,         // 245
    // SYS QCLK/QRST
    HAL_CMU_SYS_Q_BTH2SYS,      // 246
    HAL_CMU_SYS_Q_BTH2FLS,      // 247
    HAL_CMU_SYS_Q_WF2SYS,       // 248
    HAL_CMU_SYS_Q_DISPN2D,      // 249
    HAL_CMU_SYS_Q_DISTV2D,      // 250
    HAL_CMU_SYS_Q_LCDC_P,       // 251
    HAL_CMU_SYS_Q_DIS_PN,       // 252
    HAL_CMU_SYS_Q_DIS_TV,       // 253
    HAL_CMU_SYS_Q_DIS_PIX,      // 254
    HAL_CMU_SYS_Q_DMA2D,        // 255
    HAL_CMU_SYS_Q_DIS_QSPI,     // 256
    HAL_CMU_SYS_Q_PWM0,         // 257
    HAL_CMU_SYS_Q_PWM1,         // 258
    HAL_CMU_SYS_Q_PWM2,         // 259
    HAL_CMU_SYS_Q_PWM3,         // 260
    HAL_CMU_SYS_Q_PCM,          // 261
    HAL_CMU_SYS_Q_BTC2SYS,      // 262
    HAL_CMU_SYS_Q_I2C4,         // 263
    HAL_CMU_SYS_Q_WFDMA,        // 264
    HAL_CMU_SYS_Q_WDT1,         // 265
    HAL_CMU_SYS_Q_SCI,          // 266
    HAL_CMU_SYS_Q_WDT2,         // 267
    HAL_CMU_SYS_Q_I3C0,         // 268
    HAL_CMU_SYS_Q_CODEC,        // 269
    HAL_CMU_SYS_Q_DIS_PNG,      // 270
    HAL_CMU_SYS_Q_DIS_PIX1,     // 271
    HAL_CMU_SYS_Q_LCDC_P1,      // 272
    // SYS UCLK/URST
    HAL_CMU_SYS_U_CORE1,        // 273
    HAL_CMU_SYS_U_CORE1TCM,     // 274
    HAL_CMU_SYS_U_CORE1DBG,     // 275
    HAL_CMU_SYS_U_CP0,          // 276
    HAL_CMU_SYS_U_CP1,          // 277
    HAL_CMU_SYS_U_L2CC,         // 278
    HAL_CMU_SYS_U_NIC_CORE,     // 279
    HAL_CMU_SYS_U_PHYDSI0,      // 280
    HAL_CMU_SYS_U_PHYDSI1,      // 281
    HAL_CMU_SYS_U_WF_TSF,       // 282
    HAL_CMU_SYS_U_PPS_CAL,      // 283
    HAL_CMU_SYS_U_EMMC32K,      // 284
    HAL_CMU_SYS_U_DUMP_PC,      // 285
    // SYS XCLK/XRST
    HAL_CMU_SYS_X_STORE,        // 286
    HAL_CMU_SYS_X_DSP0,         // 287
    HAL_CMU_SYS_X_GPU,          // 288
    HAL_CMU_SYS_X_DMAX,         // 289
    HAL_CMU_SYS_X_NIC,          // 290
    HAL_CMU_SYS_X_DMA2D,        // 291
    HAL_CMU_SYS_X_DISP,         // 292
    HAL_CMU_SYS_X_DISPB,        // 293
    HAL_CMU_SYS_X_EMMC,         // 294
    HAL_CMU_SYS_X_FLASH,        // 295
    HAL_CMU_SYS_X_CODEC,        // 296
    HAL_CMU_SYS_X_RAM0,         // 297
    HAL_CMU_SYS_X_RAM1,         // 298
    HAL_CMU_SYS_X_RAM2,         // 299
    HAL_CMU_SYS_X_RAM3,         // 300
    HAL_CMU_SYS_X_RAM4,         // 301
    HAL_CMU_SYS_X_RAM5,         // 302
    HAL_CMU_SYS_X_RAM6,         // 303
    HAL_CMU_SYS_X_RAM7,         // 304
    HAL_CMU_SYS_X_DIS_PNG,      // 305
    HAL_CMU_SYS_X_DIS_MMU,      // 306
    HAL_CMU_SYS_X_PSRAM00,      // 307
    HAL_CMU_SYS_X_WF_TSF,       // 308
    HAL_CMU_SYS_X_WF_DUMP,      // 309
    HAL_CMU_SYS_X_PS1_MMU,      // 310
    HAL_CMU_SYS_X_SH,           // 311
    HAL_CMU_SYS_X_AHB3,         // 312
    HAL_CMU_SYS_X_PSRAM01,      // 313
    HAL_CMU_SYS_X_CRC,          // 314
    HAL_CMU_SYS_X_CHS,          // 315
    HAL_CMU_SYS_X_CRCCHS,       // 316
    HAL_CMU_SYS_X_QSPI,         // 317
#endif

    HAL_CMU_MOD_QTY,

    HAL_CMU_MOD_GLOBAL = HAL_CMU_AON_GLOBAL,
    HAL_CMU_MOD_BT = HAL_CMU_AON_BT,
    HAL_CMU_MOD_BTCPU = HAL_CMU_AON_BTCPU,
    HAL_CMU_MOD_WFCPU = HAL_CMU_AON_WFCPU,

    HAL_CMU_MOD_P_SPI = HAL_CMU_MOD_P_SPI0,
    HAL_CMU_MOD_O_SPI = HAL_CMU_MOD_O_SPI0,
    HAL_CMU_MOD_P_SLCD = HAL_CMU_MOD_P_SPI1,
    HAL_CMU_MOD_O_SLCD = HAL_CMU_MOD_O_SPI1,

    HAL_CMU_MOD_H_SDMMC = HAL_CMU_MOD_Q_SDMMC,

    HAL_CMU_MOD_H_FLASH = HAL_CMU_MOD_H_FLASH_BTH,
    HAL_CMU_MOD_O_FLASH = HAL_CMU_MOD_O_FLASH_BTH,
#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_SYS_H_REAL_FLASH0,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_SYS_O_REAL_FLASH0,
    HAL_CMU_MOD_H_FLASH2 = HAL_CMU_SYS_H_REAL_FLASH1,
    HAL_CMU_MOD_O_FLASH2 = HAL_CMU_SYS_O_REAL_FLASH1,
#else
    HAL_CMU_MOD_H_FLASH1 = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_O_FLASH1 = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_FLASH2 = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_O_FLASH2 = HAL_CMU_MOD_QTY,
#endif

    HAL_CMU_MOD_H_CP = HAL_CMU_MOD_H_CORE1,
    HAL_CMU_MOD_H_ICACHECP = HAL_CMU_MOD_H_CACHE1,

    HAL_CMU_MOD_H_WF_TSF = HAL_CMU_MOD_Q_WF_TSF,
    HAL_CMU_MOD_O_TSF = HAL_CMU_MOD_O_WF_TSF,

#if defined(BTH_AS_MAIN_MCU) && defined(BTH_USE_SYS_PERIPH)
    HAL_CMU_MOD_O_EMMC = HAL_CMU_SYS_O_EMMC,
    HAL_CMU_MOD_X_EMMC = HAL_CMU_SYS_X_EMMC,
    HAL_CMU_MOD_H_USBC = HAL_CMU_SYS_H_USBC,
    HAL_CMU_MOD_H_USBH = HAL_CMU_SYS_H_USBH,
    HAL_CMU_MOD_O_USB = HAL_CMU_SYS_O_USB,
    HAL_CMU_MOD_O_USB32K = HAL_CMU_SYS_O_USB32K,
    HAL_CMU_MOD_H_SEC_ENG = HAL_CMU_SYS_H_SEC_ENG,
    HAL_CMU_MOD_P_SEC_ENG = HAL_CMU_SYS_P_SEC_ENG,
    HAL_CMU_MOD_X_STORE = HAL_CMU_SYS_X_STORE,
    HAL_CMU_MOD_X_CRC = HAL_CMU_SYS_X_CRC,
    HAL_CMU_MOD_X_CHS = HAL_CMU_SYS_X_CHS,
    HAL_CMU_MOD_X_CRCCHS = HAL_CMU_SYS_X_CRCCHS,
    HAL_CMU_MOD_X_SH = HAL_CMU_SYS_X_SH,
#else
    HAL_CMU_MOD_O_EMMC = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_X_EMMC = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_H_SEC_ENG = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_P_SEC_ENG = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_X_STORE = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_X_CRC = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_X_CHS = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_X_CRCCHS = HAL_CMU_MOD_QTY,
    HAL_CMU_MOD_X_SH = HAL_CMU_MOD_QTY,
#endif
};

enum HAL_CMU_FREQ_T {
    HAL_CMU_FREQ_32K,
    HAL_CMU_FREQ_6M,
    HAL_CMU_FREQ_6P5M = HAL_CMU_FREQ_6M,
    HAL_CMU_FREQ_12M,
    HAL_CMU_FREQ_13M = HAL_CMU_FREQ_12M,
    HAL_CMU_FREQ_15M,
    HAL_CMU_FREQ_18M,
    HAL_CMU_FREQ_21M,
    HAL_CMU_FREQ_24M,
    HAL_CMU_FREQ_26M = HAL_CMU_FREQ_24M,
    HAL_CMU_FREQ_30M,
    HAL_CMU_FREQ_36M,
    HAL_CMU_FREQ_42M,
    HAL_CMU_FREQ_48M,
    HAL_CMU_FREQ_52M = HAL_CMU_FREQ_48M,
    HAL_CMU_FREQ_60M,
    HAL_CMU_FREQ_72M,
    HAL_CMU_FREQ_78M = HAL_CMU_FREQ_72M,
    HAL_CMU_FREQ_84M,
    HAL_CMU_FREQ_96M,
    HAL_CMU_FREQ_104M = HAL_CMU_FREQ_96M,
    HAL_CMU_FREQ_120M,
    HAL_CMU_FREQ_144M,
    HAL_CMU_FREQ_168M,
    HAL_CMU_FREQ_192M,
    HAL_CMU_FREQ_208M = HAL_CMU_FREQ_192M,
#ifdef AUD_PLL_DOUBLE
    HAL_CMU_FREQ_240M,
    HAL_CMU_FREQ_290M,
    HAL_CMU_FREQ_340M,
    HAL_CMU_FREQ_390M,
#endif

    HAL_CMU_FREQ_QTY
};
#define HAL_CMU_FREQ_T                      HAL_CMU_FREQ_T
#define HAL_CMU_FREQ_15M                    HAL_CMU_FREQ_15M

#define HAL_CMU_CLOCK_OUT_MCU_32K           HAL_CMU_CLOCK_OUT_BTH_32K
#define HAL_CMU_CLOCK_OUT_MCU_SYS           HAL_CMU_CLOCK_OUT_BTH_SYS
#define HAL_CMU_CLOCK_OUT_MCU_FLASH0        HAL_CMU_CLOCK_OUT_BTH_FLASH0
#define HAL_CMU_CLOCK_OUT_MCU_PCLK          HAL_CMU_CLOCK_OUT_BTH_PCLK
#define HAL_CMU_CLOCK_OUT_MCU_PCM           HAL_CMU_CLOCK_OUT_BTH_PCM
#define HAL_CMU_CLOCK_OUT_MCU_ISPI          HAL_CMU_CLOCK_OUT_BTH_ISPI
#define HAL_CMU_CLOCK_OUT_MCU_I2S0          HAL_CMU_CLOCK_OUT_SYS_I2S0
#define HAL_CMU_CLOCK_OUT_MCU_SPDIF0        HAL_CMU_CLOCK_OUT_SYS_SPDIF0

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(hal_maincmu)

void hal_cmu_beco_enable(void);

void hal_cmu_beco_disable(void);

void hal_cmu_cp_beco_enable(void);

void hal_cmu_cp_beco_disable(void);

void hal_cmu_mpc_ram_clock_set_mode(int manual);

uint32_t hal_cmu_bthc1_sleep_req_get(void);

void hal_cmu_bthc1_sleep_signal_set(void);

#define DMA_MEM_ADDR_CHECK
int hal_cmu_dma_mem_addr_valid(uint32_t addr);

uint32_t hal_cmu_bth_clock_mode_all_manual(void);

void hal_cmu_bth_clock_mode_restore(uint32_t val);

#ifdef __cplusplus
}
#endif

#endif

