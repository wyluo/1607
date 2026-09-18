/**************************************************************************//**
 * @file     best1600.h
 * @brief    CMSIS Core Peripheral Access Layer Header File for
 *           ARMCM55 Device Series (configured for ARMCM55 with double precision FPU,
 *                                  DSP extension, MVE, TrustZone)
 * @version  V1.0.0
 * @date     27. March 2020
 ******************************************************************************/
/*
 * Copyright (c) 2020 Arm Limited. All rights reserved.
   Copyright (c) 2021 BES
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */


#ifndef __BEST1702_DSP_H__
#define __BEST1702_DSP_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __ASSEMBLER__
/* -------------------------  Interrupt Number Definition  ------------------------ */

typedef enum IRQn
{
/* -------------------  Processor Interrupt Numbers  ------------------------------ */
    HP_DSP_NMI_IRQn             =   0,      /*!< NMI Interrupt                      */
    SYS_DMA3_IRQn               =   1,      /*!< General Purpose DMA Interrupt      */
    SYS_DMA4_IRQn               =   2,      /*!< General Purpose DMA Interrupt      */
    M55C32DSP_DONE_IRQn         =   3,      /*!< Intersys M55C32DSP_ Data Done Interrupt */
    M55C32DSP_DONE1_IRQn        =   4,      /*!< Intersys M55C32DSP_ Data1 Done Interrupt */
    M55C32DSP_DONE2_IRQn        =   5,      /*!< Intersys M55C32DSP_ Data2 Done Interrupt */
    M55C0_IRQn                  =   6,      /*!< CPU 0 ALL IRQ */
    M55C1_IRQn                  =   7,      /*!< CPU 1 ALL IRQ */
    M55C2_IRQn                  =   8,      /*!< CPU 2 ALL IRQ */
    DSP2M55C3_DONE_IRQn         =   9,      /*!< Intersys DSP2M55C3 Data Done Interrupt */
    DSP2M55C3_DONE1_IRQn        =  10,      /*!< Intersys DSP2M55C3 Data1 Done Interrupt */
    DSP2M55C3_DONE2_IRQn        =  11,      /*!< Intersys DSP2M55C3 Data2 Done Interrupt */
    WDT0_IRQn                   =  12,      /*!< WDT0 Interrupt                     */
    WDT1_IRQn                   =  13,      /*!< WDT1 Interrupt                     */	
    WDT2_IRQn                   =  14,      /*!< WDT2 Interrupt                     */
    WDT3_IRQn                   =  15,      /*!< WDT3 Interrupt                     */
    WDT4_IRQn                   =  16,      /*!< WDT4 Interrupt                     */
    SPI3_IRQn                   =  17,      /*!< SPI3 Interrupt                     */
    I2C0_IRQn                   =  18,      /*!< I2C0 Interrupt                     */
    I2C1_IRQn                   =  19,      /*!< I2C1 Interrupt                     */
    I2C2_IRQn                   =  20,      /*!< I2C2 Interrupt                     */
    AON_WDT_IRQn                =  21,      /*!< AON Watchdog Timer Interrupt       */
    BTC_WDT_IRQn                =  22,      /*!< BTC Watchdog Timer Interrupt       */
    USB_IRQn                    =  23,      /*!< USB Interrupt                      */
    USB_PIN_IRQn                =  24,      /*!< USB Pin Interrupt                  */
    SEC_ENG_IRQn                =  25,      /*!< Security Engine Interrupt          */
    SEDMA_IRQn                  =  26,      /*!< Security Engine DMA Interrupt      */
    SHANHAI_NS_IRQn             =  27,      /*!< Shanhai NS Interrupt               */
    SHANHAI_S_IRQn              =  28,      /*!< Shanhai S Interrupt                */
    PMU_IRQn                    =  29,      /*!< PMU Interrupt                      */
    PMU1_IRQn                   =  30,      /*!< PMU1 Interrupt                     */
    SDMMC0_IRQn                 =  31,      /*!< SDMMC0 Interrupt                   */
    SDMMC1_IRQn                 =  32,      /*!< SDMMC1 Interrupt                   */
    CODEC_IRQn                  =  33,      /*!< CODEC Interrupt                    */
    CODEC_TX_PEAK_IRQn          =  34,      /*!< CODEC TX PEAK Interrupt            */
    BT_STAMP_IRQn               =  35,      /*!< BT Playtime Stamp Interrupt        */
    CHKSUM_IRQn                 =  36,      /*!< CHECKSUM Interrupt                 */	
    BT_IRQn                     =  37,      /*!< BT All Interrupt                   */
    WAKEUP_IRQn                 =  38,      /*!< Wakeup Interrupt                   */
    PAGE_SPY_IRQn               =  39,      /*!< Page Spy Interrupt                 */
    SPI_WAKEUP_IRQn             =  40,      /*!< SPI Slave Wakeup Interrupt         */
    BTPCM_IRQn                  =  41,      /*!< BTPCM Interrupt                    */
    SPDIF0_IRQn                 =  42,      /*!< SPDIF0 Interrupt                   */
    I2S0_IRQn                   =  43,      /*!< I2S0 Interrupt                     */
    I2S1_IRQn                   =  44,      /*!< I2S1 Interrupt                     */
    SPI0_IRQn                   =  45,      /*!< SPI0 Interrupt                     */
    SPILCD_IRQn                 =  46,      /*!< SPILCD Interrupt                   */
    SPI2_IRQn                   =  47,      /*!< SPI2 Interrupt                     */
    XDMA_IRQn                   =  48,      /*!< AXI DMA Interrupt                  */
    SYS_DMA0_IRQn               =  49,      /*!< General Purpose DMA Interrupt      */
    SYS_DMA1_IRQn               =  50,      /*!< General Purpose DMA Interrupt      */
    SYS_DMA2_IRQn               =  51,      /*!< General Purpose DMA Interrupt      */
    I2C3_IRQn                   =  52,      /*!< I2C3 Interrupt                     */
    I2C4_IRQn                   =  53,      /*!< I2C4 Interrupt                     */
    UART0_IRQn                  =  54,      /*!< UART0 Interrupt                    */
    SYS_TIMER21_IRQn            =  55,      /*!< Timer21 Interrupt                  */
    UART2_IRQn                  =  56,      /*!< UART2 Interrupt                    */
    UART3_IRQn                  =  57,      /*!< UART3 Interrupt                    */
    I3C0_IRQn                   =  58,      /*!< I3C0 Interrupt                     */
    LM_SENSOR_IRQn              =  59,      /*!< LM Sensor Interrupt                */	
    SOUNDWIRE_IRQn              =  60,      /*!< SOUNDWIRE Interrupt                */
    HP_CVA_IRQn                 =  61,      /*!< HP CVA Interrupt                   */
    ISDONE_IRQn                 =  62,      /*!< Intersys SYS2BT Data Done Interrupt */
    ISDONE1_IRQn                =  63,      /*!< Intersys SYS2BT Data1 Done Interrupt */
    ISDONE2_IRQn                =  64,      /*!< Intersys SYS2BT Data2 Done Interrupt */
    ISDONE3_IRQn                =  65,      /*!< Intersys SYS2BT Data3 Done Interrupt */
    ISDATA_IRQn                 =  66,      /*!< Intersys BT2SYS Data Indication Interrupt */
    ISDATA1_IRQn                =  67,      /*!< Intersys BT2SYS Data1 Indication Interrupt */
    ISDATA2_IRQn                =  68,      /*!< Intersys BT2SYS Data2 Indication Interrupt */
    ISDATA3_IRQn                =  69,      /*!< Intersys BT2SYS Data3 Indication Interrupt */
    SYS2HP_DATA_IRQn            =  70,      /*!< Intersys SYS2HP Data Done Interrupt */
    SYS2HP_DATA1_IRQn           =  71,      /*!< Intersys SYS2HP Data Done1 Interrupt */
    SYS2HP_DATA2_IRQn           =  72,      /*!< Intersys SYS2HP Data Done2 Interrupt */
    SYS2HP_DATA3_IRQn           =  73,      /*!< Intersys SYS2HP Data Done3 Interrupt */
    SYS2HP_DATA4_IRQn           =  74,      /*!< Intersys SYS2HP Data Done4 Interrupt */
    SYS2HP_DATA5_IRQn           =  75,      /*!< Intersys SYS2HP Data Done5 Interrupt */
    SYS2HP_DATA6_IRQn           =  76,      /*!< Intersys SYS2HP Data Done6 Interrupt */
    SYS2HP_DATA7_IRQn           =  77,      /*!< Intersys SYS2HP Data Done7 Interrupt */
    SYS2HP_DATA8_IRQn           =  78,      /*!< Intersys SYS2HP Data Done8 Interrupt */
    SYS2HP_DATA9_IRQn           =  79,      /*!< Intersys SYS2HP Data Done9 Interrupt */
    SYS2HP_DATA10_IRQn          =  80,      /*!< Intersys SYS2HP Data Done10 Interrupt */
    SYS2HP_DATA11_IRQn          =  81,      /*!< Intersys SYS2HP Data Done11 Interrupt */
    SYS2HP_DATA12_IRQn          =  82,      /*!< Intersys SYS2HP Data Done12 Interrupt */
    SYS2HP_DATA13_IRQn          =  83,      /*!< Intersys SYS2HP Data Done13 Interrupt */
    SYS2HP_DATA14_IRQn          =  84,      /*!< Intersys SYS2HP Data Done14 Interrupt */
    SYS2HP_DATA15_IRQn          =  85,      /*!< Intersys SYS2HP Data Done15 Interrupt */
    HP2SYS_DATA_IRQn            =  86,      /*!< Intersys HP2SYS Data Indication Interrupt */
    HP2SYS_DATA1_IRQn           =  87,      /*!< Intersys HP2SYS Data1 Indication Interrupt */
    HP2SYS_DATA2_IRQn           =  88,      /*!< Intersys HP2SYS Data2 Indication Interrupt */
    HP2SYS_DATA3_IRQn           =  89,      /*!< Intersys HP2SYS Data3 Indication Interrupt */
    HP2SYS_DATA4_IRQn           =  90,      /*!< Intersys HP2SYS Data4 Indication Interrupt */
    HP2SYS_DATA5_IRQn           =  91,      /*!< Intersys HP2SYS Data5 Indication Interrupt */
    HP2SYS_DATA6_IRQn           =  92,      /*!< Intersys HP2SYS Data6 Indication Interrupt */
    HP2SYS_DATA7_IRQn           =  93,      /*!< Intersys HP2SYS Data7 Indication Interrupt */
    HP2SYS_DATA8_IRQn           =  94,      /*!< Intersys HP2SYS Data8 Indication Interrupt */
    HP2SYS_DATA9_IRQn           =  95,      /*!< Intersys HP2SYS Data9 Indication Interrupt */
    HP2SYS_DATA10_IRQn          =  96,      /*!< Intersys HP2SYS Data10 Indication Interrupt */
    HP2SYS_DATA11_IRQn          =  97,      /*!< Intersys HP2SYS Data11 Indication Interrupt */
    HP2SYS_DATA12_IRQn          =  98,      /*!< Intersys HP2SYS Data12 Indication Interrupt */
    HP2SYS_DATA13_IRQn          =  99,      /*!< Intersys HP2SYS Data13 Indication Interrupt */
    HP2SYS_DATA14_IRQn          = 100,      /*!< Intersys HP2SYS Data14 Indication Interrupt */
    HP2SYS_DATA15_IRQn          = 101,      /*!< Intersys HP2SYS Data15 Indication Interrupt */
    AON_IRQn                    = 102,      /*!< DSP Core 1 All Interrupt           */
    RSV_IRQn                    = 103,      /*!< RSV Interrupt                     */
    HP_U55_IRQn                 = 104,      /*!< HP U55 Interrupt                   */
    SYS_TIMER00_IRQn            = 105,      /*!< Timer00 Interrupt                  */
    SYS_TIMER01_IRQn            = 106,      /*!< Timer01 Interrupt                  */
    SYS_TIMER10_IRQn            = 107,      /*!< Timer10 Interrupt                  */
    SYS_TIMER11_IRQn            = 108,      /*!< Timer11 Interrupt                  */
    SYS_TIMER20_IRQn            = 109,      /*!< Timer20 Interrupt                  */
    UART1_IRQn                  = 110,      /*!< UART1 Interrupt                    */
    SYS_TIMER30_IRQn            = 111,      /*!< Timer30 Interrupt                  */
    SYS_TIMER31_IRQn            = 112,      /*!< Timer31 Interrupt                  */
    AON_TIMER00_IRQn            = 113,      /*!< AON Timer00 Interrupt              */
    AON_TIMER01_IRQn            = 114,      /*!< AON Timer01 Interrupt              */
    AON_TIMER10_IRQn            = 115,      /*!< AON Timer10 Interrupt              */
    AON_TIMER11_IRQn            = 116,      /*!< AON Timer11 Interrupt              */
    AON_TIMER20_IRQn            = 117,      /*!< AON Timer20 Interrupt              */
    AON_TIMER21_IRQn            = 118,      /*!< AON Timer21 Interrupt              */
    AON_TIMER30_IRQn            = 119,      /*!< AON Timer30 Interrupt              */
    AON_TIMER31_IRQn            = 120,      /*!< AON Timer31 Interrupt              */
    CRC_IRQn                    = 121,      /*!< CRC Interrupt                      */
    HP_WAKEUP_IRQn              = 122,      /*!< Wakeup Interrupt                   */
    VAD_IRQn                    = 123,      /*!< VAD Interrupt                      */
    SDIO_DEVICE_IRQn            = 124,      /*!< SDIO Device Interrupt              */
    SPICAM_IRQn                 = 125,      /*!< Cam SPI Interrupt                  */

    USER_IRQn_QTY,
    INVALID_IRQn                = USER_IRQn_QTY,

    /* -------------------  Processor Exceptions Numbers  ----------------------------- */
    TIMER0_IRQn                 = 126,      /*!< TIMER0 Interrupt                   */
    TIMER1_IRQn                 = 127,      /*!< TIMER1 Interrupt                   */
    TIMER2_IRQn                 = 128,      /*!< TIMER2 Interrupt                   */
    SWINTR0_IRQn                = 129,      /*!< spftware 0 Interrupt               */
    SWINTR1_IRQn                = 130,      /*!< software 1 Interrupt               */
    Writeerr_IRQn               = 131,      /*!< Write error Interrupt              */
    Profiling_IRQn              = 132,      /*!< Profiling Interrupt                */
    L2_ERR_IRQn                 = 133,      /*!< L2_ERR Interrupt                   */
    IDMA_DONE_IRQn              = 134,      /*!< IDMA_DONE Interrupt                */
    IDMA1_DONE_IRQn             = 135,      /*!< IDMA_DONE Interrupt                */
    IDMA2_DONE_IRQn             = 136,      /*!< IDMA_DONE Interrupt                */
    IDMA3_DONE_IRQn             = 137,      /*!< IDMA_DONE Interrupt                */
    IDMA_ERR_IRQn               = 138,      /*!< IDMA_ERR Interrupt                 */
    IDMA1_ERR_IRQn              = 139,      /*!< IDMA_ERR Interrupt                 */
    IDMA2_ERR_IRQn              = 140,      /*!< IDMA_ERR Interrupt                 */
    IDMA3_ERR_IRQn              = 141,      /*!< IDMA_ERR Interrupt                 */
    L2_STATUS_IRQn              = 142,      /*!< L2_STATU Interrupt                 */
} IRQn_Type;

#define DSP_CORE_IRQ_CNT        128

#define DSP_INTR_OFFSET         17
#define DSP_IRQn                0

//offset 109,SYS_TIMER20_IRQn
#define DSP_EXT_IRQ_OFFSET      SYS_TIMER20_IRQn
#define DSP_EXT_IRQ_IRQC        DSP_INTR_OFFSET+DSP_EXT_IRQ_OFFSET

#define DSP_EXT_IRQ_TO_IRQC(n)  ((n) - DSP_EXT_IRQ_OFFSET)
#define DSP_IRQC_TO_EXT_IRQ(n)  ((n) + DSP_EXT_IRQ_OFFSET)

#define TIMER00_IRQn            AON_TIMER30_IRQn
#define TIMER01_IRQn            AON_TIMER31_IRQn
#define TIMER10_IRQn            INVALID_IRQn
#define TIMER11_IRQn            SYS_TIMER11_IRQn
#define TIMER20_IRQn            INVALID_IRQn
#define TIMER21_IRQn            INVALID_IRQn

#define BTC2SYS_DATA_IRQn       ISDATA_IRQn
#define BTC2SYS_DATA1_IRQn      ISDATA1_IRQn
#define SYS2BTC_DATA_IRQn       ISDONE_IRQn
#define SYS2BTC_DATA1_IRQn      ISDONE1_IRQn
#define SYS2BTH_DATA_IRQn       SYS2BTH_DONE_IRQn
#define SYS2BTH_DATA1_IRQn      SYS2BTH_DONE1_IRQn
#define BT_SYNC_IRQn            BT_STAMP_IRQn

#define MCU2DSP_DATA_IRQn       SYS2HP_DATA8_IRQn 
#define MCU2DSP_DATA1_IRQn      SYS2HP_DATA9_IRQn
#define DSP2MCU_DONE_IRQn       HP2SYS_DATA8_IRQn
#define DSP2MCU_DONE1_IRQn      HP2SYS_DATA9_IRQn

#define GPIO_IRQn               AON_IRQn
#define GPADC_IRQn              INVALID_IRQn
#define PWRKEY_IRQn             INVALID_IRQn

#define WDT_IRQn                WDT4_IRQn
#define DMA0_IRQn               SYS_DMA4_IRQn

#define U55_IRQn                HP_U55_IRQn

#define DSP_INTR_TABLE                                          \
    /* irqn                             irq  priv flags func */ \
    {/*  0*/HP_DSP_NMI_IRQn,           DSP_INTR_OFFSET+ HP_DSP_NMI_IRQn,   0,  0,  NULL,}, \
    {/*  1*/SYS_DMA3_IRQn,                                         0xFF,   0,  0,  NULL,}, \
    {/*  2*/SYS_DMA4_IRQn,                DSP_INTR_OFFSET+SYS_DMA4_IRQn,   0,  0,  NULL,}, \
    {/*  3*/M55C32DSP_DONE_IRQn,                                   0xFF,   0,  0,  NULL,}, \
    {/*  4*/M55C32DSP_DONE1_IRQn,                                  0xFF,   0,  0,  NULL,}, \
    {/*  5*/M55C32DSP_DONE2_IRQn,                                  0xFF,   0,  0,  NULL,}, \
    {/*  6*/M55C0_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/*  7*/M55C1_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/*  8*/M55C2_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/*  9*/DSP2M55C3_DONE_IRQn,                                   0xFF,   0,  0,  NULL,}, \
    {/* 10*/DSP2M55C3_DONE1_IRQn,                                  0xFF,   0,  0,  NULL,}, \
    {/* 11*/DSP2M55C3_DONE2_IRQn,                                  0xFF,   0,  0,  NULL,}, \
    {/* 12*/WDT0_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 13*/WDT1_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 14*/WDT2_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 15*/WDT3_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 16*/WDT4_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 17*/SPI3_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 18*/I2C0_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 19*/I2C1_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 20*/I2C2_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 21*/AON_WDT_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 22*/BTC_WDT_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 23*/USB_IRQn,                                              0xFF,   0,  0,  NULL,}, \
    {/* 24*/USB_PIN_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 25*/SEC_ENG_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 26*/SEDMA_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/* 27*/SHANHAI_NS_IRQn,                                       0xFF,   0,  0,  NULL,}, \
    {/* 28*/SHANHAI_S_IRQn,                                        0xFF,   0,  0,  NULL,}, \
    {/* 29*/PMU_IRQn,                                              0xFF,   0,  0,  NULL,}, \
    {/* 30*/PMU1_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 31*/SDMMC0_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    {/* 32*/SDMMC1_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    {/* 33*/CODEC_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/* 34*/CODEC_TX_PEAK_IRQn,                                    0xFF,   0,  0,  NULL,}, \
    {/* 35*/BT_STAMP_IRQn,                                         0xFF,   0,  0,  NULL,}, \
    {/* 36*/CHKSUM_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    {/* 37*/BT_IRQn,                                               0xFF,   0,  0,  NULL,}, \
    {/* 38*/WAKEUP_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    {/* 39*/PAGE_SPY_IRQn,                                         0xFF,   0,  0,  NULL,}, \
    {/* 40*/SPI_WAKEUP_IRQn,                                       0xFF,   0,  0,  NULL,}, \
    {/* 41*/BTPCM_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/* 42*/SPDIF0_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    {/* 43*/I2S0_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 44*/I2S1_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 45*/SPI0_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 46*/SPILCD_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    {/* 47*/SPI2_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 48*/XDMA_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 49*/SYS_DMA0_IRQn,                                         0xFF,   0,  0,  NULL,}, \
    {/* 50*/SYS_DMA1_IRQn,                                         0xFF,   0,  0,  NULL,}, \
    {/* 51*/SYS_DMA2_IRQn,                DSP_INTR_OFFSET+SYS_DMA2_IRQn,   0,  0,  NULL,}, \
    {/* 52*/I2C3_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 53*/I2C4_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 54*/UART0_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/* 55*/SYS_TIMER21_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/* 56*/UART2_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/* 57*/UART3_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/* 58*/I3C0_IRQn,                                             0xFF,   0,  0,  NULL,}, \
    {/* 59*/LM_SENSOR_IRQn,                                        0xFF,   0,  0,  NULL,}, \
    {/* 60*/SOUNDWIRE_IRQn,                                        0xFF,   0,  0,  NULL,}, \
    {/* 61*/HP_CVA_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    {/* 62*/ISDONE_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    {/* 63*/ISDONE1_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 64*/ISDONE2_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 65*/ISDONE3_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 66*/ISDATA_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    {/* 67*/ISDATA1_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 68*/ISDATA2_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 69*/ISDATA3_IRQn,                                          0xFF,   0,  0,  NULL,}, \
    {/* 70*/SYS2HP_DATA_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/* 71*/SYS2HP_DATA1_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 72*/SYS2HP_DATA2_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 73*/SYS2HP_DATA3_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 74*/SYS2HP_DATA4_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 75*/SYS2HP_DATA5_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 76*/SYS2HP_DATA6_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 77*/SYS2HP_DATA7_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 78*/SYS2HP_DATA8_IRQn,        DSP_INTR_OFFSET+SYS2HP_DATA8_IRQn,   0,  0,  NULL,}, \
    {/* 79*/SYS2HP_DATA9_IRQn,        DSP_INTR_OFFSET+SYS2HP_DATA9_IRQn,   0,  0,  NULL,}, \
    {/* 80*/SYS2HP_DATA10_IRQn,                                    0xFF,   0,  0,  NULL,}, \
    {/* 81*/SYS2HP_DATA11_IRQn,       DSP_INTR_OFFSET+SYS2HP_DATA11_IRQn,   0,  0,  NULL,}, \
    {/* 82*/SYS2HP_DATA12_IRQn,       DSP_INTR_OFFSET+SYS2HP_DATA12_IRQn,   0,  0,  NULL,}, \
    {/* 83*/SYS2HP_DATA13_IRQn,                                    0xFF,   0,  0,  NULL,}, \
    {/* 84*/SYS2HP_DATA14_IRQn,                                    0xFF,   0,  0,  NULL,}, \
    {/* 85*/SYS2HP_DATA15_IRQn,                                    0xFF,   0,  0,  NULL,}, \
    {/* 86*/HP2SYS_DATA_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/* 87*/HP2SYS_DATA1_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 88*/HP2SYS_DATA2_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 89*/HP2SYS_DATA3_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 90*/HP2SYS_DATA4_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 91*/HP2SYS_DATA5_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 92*/HP2SYS_DATA6_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 93*/HP2SYS_DATA7_IRQn,                                     0xFF,   0,  0,  NULL,}, \
    {/* 94*/HP2SYS_DATA8_IRQn,        DSP_INTR_OFFSET+HP2SYS_DATA8_IRQn,   0,  0,  NULL,}, \
    {/* 95*/HP2SYS_DATA9_IRQn,        DSP_INTR_OFFSET+HP2SYS_DATA9_IRQn,   0,  0,  NULL,}, \
    {/* 96*/HP2SYS_DATA10_IRQn,                                    0xFF,   0,  0,  NULL,}, \
    {/* 97*/HP2SYS_DATA11_IRQn,       DSP_INTR_OFFSET+HP2SYS_DATA11_IRQn,   0,  0,  NULL,}, \
    {/* 98*/HP2SYS_DATA12_IRQn,       DSP_INTR_OFFSET+HP2SYS_DATA12_IRQn,   0,  0,  NULL,}, \
    {/* 99*/HP2SYS_DATA13_IRQn,                                    0xFF,   0,  0,  NULL,}, \
    {/*100*/HP2SYS_DATA14_IRQn,                                    0xFF,   0,  0,  NULL,}, \
    {/*101*/HP2SYS_DATA15_IRQn,                                    0xFF,   0,  0,  NULL,}, \
    {/*102*/AON_IRQn,                                              0xFF,   0,  0,  NULL,}, \
    {/*103*/RSV_IRQn,                                              0xFF,   0,  0,  NULL,}, \
    {/*104*/HP_U55_IRQn,             DSP_INTR_OFFSET+HP_U55_IRQn,          0,  0,  NULL,}, \
    {/*105*/SYS_TIMER00_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*106*/SYS_TIMER01_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*107*/SYS_TIMER10_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*108*/SYS_TIMER11_IRQn,        DSP_INTR_OFFSET+SYS_TIMER11_IRQn,     0,  0,  NULL,}, \
    {/*109*/SYS_TIMER20_IRQn,        DSP_INTR_OFFSET+DSP_EXT_IRQ_OFFSET,   0,  0,  NULL,}, \
    {/*110*/UART1_IRQn,                                            0xFF,   0,  0,  NULL,}, \
    {/*111*/SYS_TIMER30_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*112*/SYS_TIMER31_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*113*/AON_TIMER00_IRQn,        DSP_INTR_OFFSET+DSP_EXT_IRQ_OFFSET,   0,  0,  NULL,}, \
    {/*114*/AON_TIMER01_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*115*/AON_TIMER10_IRQn,        DSP_INTR_OFFSET+DSP_EXT_IRQ_OFFSET,   0,  0,  NULL,}, \
    {/*116*/AON_TIMER11_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*117*/AON_TIMER20_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*118*/AON_TIMER21_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*119*/AON_TIMER30_IRQn,        DSP_INTR_OFFSET+DSP_EXT_IRQ_OFFSET,   0,  0,  NULL,}, \
    {/*120*/AON_TIMER31_IRQn,        DSP_INTR_OFFSET+DSP_EXT_IRQ_OFFSET,   0,  0,  NULL,}, \
    {/*121*/CRC_IRQn,                                              0xFF,   0,  0,  NULL,}, \
    {/*122*/HP_WAKEUP_IRQn,                                        0xFF,   0,  0,  NULL,}, \
    {/*123*/VAD_IRQn,                                              0xFF,   0,  0,  NULL,}, \
    {/*124*/SDIO_DEVICE_IRQn,                                      0xFF,   0,  0,  NULL,}, \
    {/*125*/SPICAM_IRQn,                                           0xFF,   0,  0,  NULL,}, \
    /* dsp core interrupt */                           \
    {/*126*/TIMER0_IRQn,                                              0,   0,  0,  NULL,}, \
    {/*127*/TIMER1_IRQn,                                              1,   0,  0,  NULL,}, \
    {/*128*/TIMER2_IRQn,                                              2,   0,  0,  NULL,}, \
    {/*129*/SWINTR0_IRQn,                                             3,   0,  0,  NULL,}, \
    {/*130*/SWINTR1_IRQn,                                             4,   0,  0,  NULL,}, \
    {/*131*/Writeerr_IRQn,                                            5,   0,  0,  NULL,}, \
    {/*132*/Profiling_IRQn,                                           6,   0,  0,  NULL,}, \
    {/*133*/L2_ERR_IRQn,                                              7,   0,  0,  NULL,}, \
    {/*134*/IDMA_DONE_IRQn,                                           8,   0,  0,  NULL,}, \
    {/*135*/IDMA1_DONE_IRQn,                                          9,   0,  0,  NULL,}, \
    {/*136*/IDMA2_DONE_IRQn,                                         10,   0,  0,  NULL,}, \
    {/*137*/IDMA3_DONE_IRQn,                                         11,   0,  0,  NULL,}, \
    {/*138*/IDMA_ERR_IRQn,                                           12,   0,  0,  NULL,}, \
    {/*139*/IDMA1_ERR_IRQn,                                          13,   0,  0,  NULL,}, \
    {/*140*/IDMA2_ERR_IRQn,                                          14,   0,  0,  NULL,}, \
    {/*141*/IDMA3_ERR_IRQn,                                          15,   0,  0,  NULL,}, \
    {/*142*/L2_STATUS_IRQn,                                          16,   0,  0,  NULL,}, 
#endif

#ifndef __ASSEMBLER__

#include "system_XTENSA.h"                   /* System Header */

#endif

#ifndef __ASSEMBLER__

#include "cmsis_xcc.h"               /* CMSIS compiler specific defines */

#endif

/* ================================================================================ */
/* ================      Processor and Core Peripheral Section     ================ */
/* ================================================================================ */

#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>
#include <xtensa/config/core.h>

/* -------  Start of section using anonymous unions and disabling warnings  ------- */
#if   defined (__CC_ARM)
  #pragma push
  #pragma anon_unions
#elif defined (__ICCARM__)
  #pragma language=extended
#elif defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wc11-extensions"
  #pragma clang diagnostic ignored "-Wreserved-id-macro"
#elif defined (__GNUC__)
  /* anonymous unions are enabled by default */
#elif defined (__TMS470__)
  /* anonymous unions are enabled by default */
#elif defined (__TASKING__)
  #pragma warning 586
#elif defined (__CSMC__)
  /* anonymous unions are enabled by default */
#else
  #warning Not supported compiler type
#endif

/* --------  End of section using anonymous unions and disabling warnings  -------- */
#if   defined (__CC_ARM)
  #pragma pop
#elif defined (__ICCARM__)
  /* leave anonymous unions enabled */
#elif (defined(__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050))
  #pragma clang diagnostic pop
#elif defined (__GNUC__)
  /* anonymous unions are enabled by default */
#elif defined (__TMS470__)
  /* anonymous unions are enabled by default */
#elif defined (__TASKING__)
  #pragma warning restore
#elif defined (__CSMC__)
  /* anonymous unions are enabled by default */
#else
  #warning Not supported compiler type
#endif

#ifdef __cplusplus
}
#endif

#endif
