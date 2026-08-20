/**************************************************************************//**
 * @file     best1702.h
 * @brief    CMSIS Core Peripheral Access Layer Header File for
 *           ARMCM55 Device Series (configured for ARMCM55 with double precision FPU,
 *                                  DSP extension, MVE, TrustZone)
 * @version  V1.0.0
 * @date     27. March 2020
 ******************************************************************************/
/*
 * Copyright (c) 2020 Arm Limited. All rights reserved.
   Copyright (c) 2021 - 2022 BES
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


#ifndef __BEST1702_H__
#define __BEST1702_H__

#if defined(CHIP_SUBSYS_DSP)

#include _TO_STRING(CONCAT_NAME(CHIP_ID_LITERAL, _dsp.h))

#else

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __ASSEMBLER__
/* -------------------------  Interrupt Number Definition  ------------------------ */

typedef enum IRQn
{
/* -------------------  Processor Exceptions Numbers  ----------------------------- */
    NonMaskableInt_IRQn         = -14,      /*!<  2 Non Maskable Interrupt          */
    HardFault_IRQn              = -13,      /*!<  3 HardFault Interrupt             */
    MemoryManagement_IRQn       = -12,      /*!<  4 Memory Management Interrupt     */
    BusFault_IRQn               = -11,      /*!<  5 Bus Fault Interrupt             */
    UsageFault_IRQn             = -10,      /*!<  6 Usage Fault Interrupt           */
    SecureFault_IRQn            =  -9,      /*!<  7 Secure Fault Interrupt          */
    SVCall_IRQn                 =  -5,      /*!< 11 SV Call Interrupt               */
    DebugMonitor_IRQn           =  -4,      /*!< 12 Debug Monitor Interrupt         */
    PendSV_IRQn                 =  -2,      /*!< 14 Pend SV Interrupt               */
    SysTick_IRQn                =  -1,      /*!< 15 System Tick Interrupt           */

/* -------------------  Processor Interrupt Numbers  ------------------------------ */
    WDT0_IRQn                   =   0,      /*!< WDT0 Interrupt                     */
    WDT1_IRQn                   =   1,      /*!< WDT1 Interrupt                     */
    WDT2_IRQn                   =   2,      /*!< WDT2 Interrupt                     */
    WDT3_IRQn                   =   3,      /*!< WDT3 Interrupt                     */
    WDT4_IRQn                   =   4,      /*!< WDT4 Interrupt                     */
    SPI3_IRQn                   =   5,      /*!< SPI3 Interrupt                     */
    I2C0_IRQn                   =   6,      /*!< I2C0 Interrupt                     */
    I2C1_IRQn                   =   7,      /*!< I2C1 Interrupt                     */
    I2C2_IRQn                   =   8,      /*!< I2C2 Interrupt                     */
    AON_WDT_IRQn                =   9,      /*!< AON Watchdog Timer Interrupt       */
    BTC_WDT_IRQn                =  10,      /*!< BTC Watchdog Timer Interrupt       */
    USB_IRQn                    =  11,      /*!< USB Interrupt                      */
    USB_PIN_IRQn                =  12,      /*!< USB Pin Interrupt                  */
    SEC_ENG_IRQn                =  13,      /*!< Security Engine Interrupt          */
    SEDMA_IRQn                  =  14,      /*!< Security Engine DMA Interrupt      */
    SHANHAI_NS_IRQn             =  15,      /*!< Shanhai NS Interrupt               */
    SHANHAI_S_IRQn              =  16,      /*!< Shanhai S Interrupt                */
    PMU_IRQn                    =  17,      /*!< PMU Interrupt                      */
    PMU1_IRQn                   =  18,      /*!< PMU1 Interrupt                     */
    SDMMC0_IRQn                 =  19,      /*!< SDMMC0 Interrupt                   */
    SDMMC1_IRQn                 =  20,      /*!< SDMMC1 Interrupt                   */
    CODEC_IRQn                  =  21,      /*!< CODEC Interrupt                    */
    CODEC_TX_PEAK_IRQn          =  22,      /*!< CODEC TX PEAK Interrupt            */
    BT_STAMP_IRQn               =  23,      /*!< BT Playtime Stamp Interrupt        */
    CHKSUM_IRQn                 =  24,      /*!< CHECKSUM Interrupt                 */
    BT_IRQn                     =  25,      /*!< BT All Interrupt                   */
    WAKEUP_IRQn                 =  26,      /*!< Wakeup Interrupt                   */
    PAGE_SPY_IRQn               =  27,      /*!< Page Spy Interrupt                 */
    SPI_WAKEUP_IRQn             =  28,      /*!< SPI Slave Wakeup Interrupt         */
    BTPCM_IRQn                  =  29,      /*!< BTPCM Interrupt                    */
    SPDIF0_IRQn                 =  30,      /*!< SPDIF0 Interrupt                   */
    I2S0_IRQn                   =  31,      /*!< I2S0 Interrupt                     */
    I2S1_IRQn                   =  32,      /*!< I2S1 Interrupt                     */
    SPI0_IRQn                   =  33,      /*!< SPI0 Interrupt                     */
    SPILCD_IRQn                 =  34,      /*!< SPILCD Interrupt                   */
    SPI2_IRQn                   =  35,      /*!< SPI2 Interrupt                     */
    XDMA_IRQn                   =  36,      /*!< AXI DMA Interrupt                  */
    SYS_DMA0_IRQn               =  37,      /*!< General Purpose DMA Interrupt      */
    SYS_DMA1_IRQn               =  38,      /*!< General Purpose DMA Interrupt      */
    SYS_DMA2_IRQn               =  39,      /*!< General Purpose DMA Interrupt      */
    I2C3_IRQn                   =  40,      /*!< I2C3 Interrupt                     */
    I2C4_IRQn                   =  41,      /*!< I2C4 Interrupt                     */
    UART0_IRQn                  =  42,      /*!< UART0 Interrupt                    */
    SYS_TIMER21_IRQn            =  43,      /*!< Timer21 Interrupt                  */
    UART2_IRQn                  =  44,      /*!< UART2 Interrupt                    */
    UART3_IRQn                  =  45,      /*!< UART3 Interrupt                    */
    I3C0_IRQn                   =  46,      /*!< I3C0 Interrupt                     */
    LM_SENSOR_IRQn              =  47,      /*!< LM Sensor Interrupt                */
    SOUNDWIRE_IRQn              =  48,      /*!< SOUNDWIRE Interrupt                */
    HP_CVA_IRQn                 =  49,      /*!< HP CVA Interrupt                   */
    HP_U55_IRQn                 =  50,      /*!< HP U55 Interrupt                   */
    SYS_TIMER00_IRQn            =  51,      /*!< Timer00 Interrupt                  */
    SYS_TIMER01_IRQn            =  52,      /*!< Timer01 Interrupt                  */
    SYS_TIMER10_IRQn            =  53,      /*!< Timer10 Interrupt                  */
    SYS_TIMER11_IRQn            =  54,      /*!< Timer11 Interrupt                  */
    SYS_TIMER20_IRQn            =  55,      /*!< Timer20 Interrupt                  */
    UART1_IRQn                  =  56,      /*!< UART1 Interrupt                    */
    SYS_TIMER30_IRQn            =  57,      /*!< Timer30 Interrupt                  */
    SYS_TIMER31_IRQn            =  58,      /*!< Timer31 Interrupt                  */
    AON_TIMER00_IRQn            =  59,      /*!< AON Timer00 Interrupt              */
    AON_TIMER01_IRQn            =  60,      /*!< AON Timer01 Interrupt              */
    AON_TIMER10_IRQn            =  61,      /*!< AON Timer10 Interrupt              */
    AON_TIMER11_IRQn            =  62,      /*!< AON Timer11 Interrupt              */
    AON_TIMER20_IRQn            =  63,      /*!< AON Timer20 Interrupt              */
    AON_TIMER21_IRQn            =  64,      /*!< AON Timer21 Interrupt              */
    AON_TIMER30_IRQn            =  65,      /*!< AON Timer30 Interrupt              */
    AON_TIMER31_IRQn            =  66,      /*!< AON Timer31 Interrupt              */
    CRC_IRQn                    =  67,      /*!< CRC Interrupt                      */
    AON_IRQn                    =  68,      /*!< AON Interrupt                      */
    FPU_IRQn                    =  69,      /*!< FPU Interrupt                      */
    ISDONE_IRQn                 =  70,      /*!< Intersys SYS2BT Data Done Interrupt */
    ISDONE1_IRQn                =  71,      /*!< Intersys SYS2BT Data1 Done Interrupt */
    ISDONE2_IRQn                =  72,      /*!< Intersys SYS2BT Data2 Done Interrupt */
    ISDONE3_IRQn                =  73,      /*!< Intersys SYS2BT Data3 Done Interrupt */
    ISDATA_IRQn                 =  74,      /*!< Intersys BT2SYS Data Indication Interrupt */
    ISDATA1_IRQn                =  75,      /*!< Intersys BT2SYS Data1 Indication Interrupt */
    ISDATA2_IRQn                =  76,      /*!< Intersys BT2SYS Data2 Indication Interrupt */
    ISDATA3_IRQn                =  77,      /*!< Intersys BT2SYS Data3 Indication Interrupt */
    HP2SYS_DATA_IRQn            =  78,      /*!< Intersys HP2SYS Data Indication Interrupt */
    HP2SYS_DATA1_IRQn           =  79,      /*!< Intersys HP2SYS Data1 Indication Interrupt */
    HP2SYS_DATA2_IRQn           =  80,      /*!< Intersys HP2SYS Data2 Indication Interrupt */
    HP2SYS_DATA3_IRQn           =  81,      /*!< Intersys HP2SYS Data3 Indication Interrupt */
    HP2SYS_DATA4_IRQn           =  82,      /*!< Intersys HP2SYS Data4 Indication Interrupt */
    HP2SYS_DATA5_IRQn           =  83,      /*!< Intersys HP2SYS Data5 Indication Interrupt */
    HP2SYS_DATA6_IRQn           =  84,      /*!< Intersys HP2SYS Data6 Indication Interrupt */
    HP2SYS_DATA7_IRQn           =  85,      /*!< Intersys HP2SYS Data7 Indication Interrupt */
    HP2SYS_DATA8_IRQn           =  86,      /*!< Intersys HP2SYS Data8 Indication Interrupt */
    HP2SYS_DATA9_IRQn           =  87,      /*!< Intersys HP2SYS Data9 Indication Interrupt */
    HP2SYS_DATA10_IRQn          =  88,      /*!< Intersys HP2SYS Data10 Indication Interrupt */
    HP2SYS_DATA11_IRQn          =  89,      /*!< Intersys HP2SYS Data11 Indication Interrupt */
    HP2SYS_DATA12_IRQn          =  90,      /*!< Intersys HP2SYS Data12 Indication Interrupt */
    HP2SYS_DATA13_IRQn          =  91,      /*!< Intersys HP2SYS Data13 Indication Interrupt */
    HP2SYS_DATA14_IRQn          =  92,      /*!< Intersys HP2SYS Data14 Indication Interrupt */
    HP2SYS_DATA15_IRQn          =  93,      /*!< Intersys HP2SYS Data15 Indication Interrupt */
    SYS2HP_DONE_IRQn            =  94,      /*!< Intersys SYS2HP Data Done Interrupt */
    SYS2HP_DONE1_IRQn           =  95,      /*!< Intersys SYS2HP Data Done1 Interrupt */
    SYS2HP_DONE2_IRQn           =  96,      /*!< Intersys SYS2HP Data Done2 Interrupt */
    SYS2HP_DONE3_IRQn           =  97,      /*!< Intersys SYS2HP Data Done3 Interrupt */
    SYS2HP_DONE4_IRQn           =  98,      /*!< Intersys SYS2HP Data Done4 Interrupt */
    SYS2HP_DONE5_IRQn           =  99,      /*!< Intersys SYS2HP Data Done5 Interrupt */
    SYS2HP_DONE6_IRQn           = 100,      /*!< Intersys SYS2HP Data Done6 Interrupt */
    SYS2HP_DONE7_IRQn           = 101,      /*!< Intersys SYS2HP Data Done7 Interrupt */
    SYS2HP_DONE8_IRQn           = 102,      /*!< Intersys SYS2HP Data Done8 Interrupt */
    SYS2HP_DONE9_IRQn           = 103,      /*!< Intersys SYS2HP Data Done9 Interrupt */
    SYS2HP_DONE10_IRQn          = 104,      /*!< Intersys SYS2HP Data Done10 Interrupt */
    SYS2HP_DONE11_IRQn          = 105,      /*!< Intersys SYS2HP Data Done11 Interrupt */
    SYS2HP_DONE12_IRQn          = 106,      /*!< Intersys SYS2HP Data Done12 Interrupt */
    SYS2HP_DONE13_IRQn          = 107,      /*!< Intersys SYS2HP Data Done13 Interrupt */
    SYS2HP_DONE14_IRQn          = 108,      /*!< Intersys SYS2HP Data Done14 Interrupt */
    SYS2HP_DONE15_IRQn          = 109,      /*!< Intersys SYS2HP Data Done15 Interrupt */
    M55C12M55C0_DATA_IRQn       = 110,      /*!< Intersys M55C12M55C0 Data Indication Interrupt */
    M55C3_DMA3_IRQn             = 110,      /*!< General Purpose DMA Interrupt      */
    M55C12M55C0_DATA1_IRQn      = 111,      /*!< Intersys M55C12M55C0 Data1 Indication Interrupt */
    M55C3_DMA4_IRQn             = 111,      /*!< General Purpose DMA Interrupt      */
    M55C12M55C0_DATA2_IRQn      = 112,      /*!< Intersys M55C12M55C0 Data2 Indication Interrupt */
    M55C02M55C1_DATA2_IRQn      = 112,      /*!< Intersys M55C02M55C1 Data2 Indication Interrupt */
    M55C02M55C1_DONE_IRQn       = 113,      /*!< Intersys M55C02M55C1 Data Done Interrupt */
    M55C02M55C1_DONE1_IRQn      = 114,      /*!< Intersys M55C02M55C1 Data1 Done Interrupt */
    M55C02M55C1_DONE2_IRQn      = 115,      /*!< Intersys M55C02M55C1 Data2 Done Interrupt */
 #ifdef CHIP_SUBSYS_M55C2
    M55C22M55C0_DATA_IRQn       = 110,      /*!< Intersys M55C22M55C0 Data Indication Interrupt */
    M55C22M55C0_DATA1_IRQn      = 111,      /*!< Intersys M55C22M55C0 Data1 Indication Interrupt */
    M55C22M55C0_DATA2_IRQn      = 112,      /*!< Intersys M55C22M55C0 Data2 Indication Interrupt */
    M55C02M55C2_DONE_IRQn       = 113,      /*!< Intersys M55C02M55C2 Data Done Interrupt */
    M55C02M55C2_DONE1_IRQn      = 114,      /*!< Intersys M55C02M55C2 Data1 Done Interrupt */
    M55C02M55C2_DONE2_IRQn      = 115,      /*!< Intersys M55C02M55C2 Data2 Done Interrupt */
 #else
    M55C22M55C0_DATA_IRQn       = 116,      /*!< Intersys M55C22M55C0 Data Indication Interrupt */
    M55C22M55C0_DATA1_IRQn      = 117,      /*!< Intersys M55C22M55C0 Data1 Indication Interrupt */
    M55C22M55C0_DATA2_IRQn      = 118,      /*!< Intersys M55C22M55C0 Data2 Indication Interrupt */
    M55C02M55C2_DONE_IRQn       = 119,      /*!< Intersys M55C02M55C2 Data Done Interrupt */
    M55C02M55C2_DONE1_IRQn      = 120,      /*!< Intersys M55C02M55C2 Data1 Done Interrupt */
    M55C02M55C2_DONE2_IRQn      = 121,      /*!< Intersys M55C02M55C2 Data2 Done Interrupt */
#endif
    M55C22M55C1_DATA_IRQn       = 116,      /*!< Intersys M55C22M55C1 Data Indication Interrupt */
    M55C22M55C1_DATA1_IRQn      = 117,      /*!< Intersys M55C22M55C1 Data1 Indication Interrupt */
    M55C22M55C1_DATA2_IRQn      = 118,      /*!< Intersys M55C22M55C1 Data2 Indication Interrupt */
    M55C12M55C2_DONE_IRQn       = 119,      /*!< Intersys M55C12M55C2 Data Done Interrupt */
    M55C12M55C2_DONE1_IRQn      = 120,      /*!< Intersys M55C12M55C2 Data1 Done Interrupt */
    M55C12M55C2_DONE2_IRQn      = 121,      /*!< Intersys M55C12M55C2 Data2 Done Interrupt */
    ISO_ANCHOR_FLUSH_IRQn       = 122,      /*!< Iso Anchor Flush Interrupt         */
    BT_TIME_IRQn                = 123,      /*!< Bt Time Interrupt                  */
    BTC2SYS_SLP_IRQn            = 124,      /*!< BT2SYS Slp Interrupt               */
    DUMP_IRQn                   = 125,      /*!< DUMP Interrupt                     */
    NONE126_IRQn                =  126,      /*!< None126 Interrupt                   */
    NONE127_IRQn                =  127,      /*!< None127 Interrupt                   */
    M55C2_IRQn                  = 128,      /*!< M55 Core2 All Interrupt            */
    M55C1_IRQn                  = 129,      /*!< M55 Core1 All Interrupt            */
    M55C0_IRQn                  = 129,      /*!< M55 Core0 All Interrupt            */
    DSP_IRQn                    = 130,      /*!< DSP Core All Interrupt             */
    M55C3_IRQn                  = 131,      /*!< M55 Core3 All Interrupt            */
    VAD_IRQn                    = 132,      /*!< VAD Interrupt                     */
    SYS_DMA3_IRQn               =  133,      /*!< General Purpose DMA Interrupt      */
    SYS_DMA4_IRQn               =  134,      /*!< General Purpose DMA Interrupt      */
    SDIO_DEVICE_IRQn            =  135,      /*!< SDIO Device Interrupt                     */
    SPICAM0_IRQn                =  136,      /*!< Cam SPI Interrupt                  */

    USER_IRQn_QTY,
    INVALID_IRQn                = USER_IRQn_QTY,
} IRQn_Type;


#define M55C32M55C0_DATA_IRQn       HP2SYS_DATA_IRQn
#define M55C32M55C0_DATA1_IRQn      HP2SYS_DATA1_IRQn
#define M55C02M55C3_DONE_IRQn       SYS2HP_DONE_IRQn
#define M55C02M55C3_DONE1_IRQn      SYS2HP_DONE1_IRQn
#define M55C32M55C1_DATA_IRQn       HP2SYS_DATA2_IRQn
#define M55C32M55C1_DATA1_IRQn      HP2SYS_DATA3_IRQn
#define M55C12M55C3_DONE_IRQn       SYS2HP_DONE2_IRQn
#define M55C12M55C3_DONE1_IRQn      SYS2HP_DONE3_IRQn
#define M55C32M55C2_DATA_IRQn       HP2SYS_DATA4_IRQn
#define M55C32M55C2_DATA1_IRQn      HP2SYS_DATA5_IRQn
#define M55C22M55C3_DONE_IRQn       SYS2HP_DONE4_IRQn
#define M55C22M55C3_DONE1_IRQn      SYS2HP_DONE5_IRQn

#define DSPC02M55C0_DATA_IRQn       HP2SYS_DATA8_IRQn
#define DSPC02M55C0_DATA1_IRQn      HP2SYS_DATA9_IRQn
#define M55C02DSPC0_DONE_IRQn       SYS2HP_DONE8_IRQn
#define M55C02DSPC0_DONE1_IRQn      SYS2HP_DONE9_IRQn
#define DSPC02M55C1_DATA_IRQn       HP2SYS_DATA11_IRQn
#define DSPC02M55C1_DATA1_IRQn      HP2SYS_DATA12_IRQn
#define M55C12DSPC0_DONE_IRQn       SYS2HP_DONE11_IRQn
#define M55C12DSPC0_DONE1_IRQn      SYS2HP_DONE12_IRQn
#define DSPC02M55C2_DATA_IRQn       HP2SYS_DATA13_IRQn
#define DSPC02M55C2_DATA1_IRQn      HP2SYS_DATA14_IRQn
#define M55C32DSPC0_DONE_IRQn       SYS2HP_DONE13_IRQn
#define M55C32DSPC0_DONE1_IRQn      SYS2HP_DONE14_IRQn

#define M55C0_WDT_IRQn                WDT0_IRQn
#define M55C1_WDT_IRQn                WDT2_IRQn
#define M55C2_WDT_IRQn                WDT3_IRQn
#define M55C3_WDT_IRQn                WDT4_IRQn

#include "plat_addr_map.h"

#ifdef CHIP_SUBSYS_M55C1
#define TIMER00_IRQn            AON_TIMER10_IRQn
#define TIMER01_IRQn            INVALID_IRQn
#define TIMER10_IRQn            SYS_TIMER10_IRQn
#define TIMER11_IRQn            SYS_TIMER11_IRQn
#ifdef M55C1_AS_MAIN_MCU
#define WDT_IRQn                AON_WDT_IRQn
#else
#define WDT_IRQn                M55C1_WDT_IRQn
#endif
#elif defined(CHIP_SUBSYS_M55C2)
#define TIMER00_IRQn            AON_TIMER20_IRQn
#define TIMER01_IRQn            AON_TIMER21_IRQn
#define TIMER10_IRQn            SYS_TIMER20_IRQn
#define TIMER11_IRQn            SYS_TIMER21_IRQn
#define WDT_IRQn                M55C2_WDT_IRQn
#elif defined(CHIP_SUBSYS_M55C3)
#define TIMER00_IRQn            AON_TIMER20_IRQn
#define TIMER01_IRQn            AON_TIMER21_IRQn
#define TIMER10_IRQn            SYS_TIMER20_IRQn
#define TIMER11_IRQn            SYS_TIMER21_IRQn
#define WDT_IRQn                M55C3_WDT_IRQn
#else
#define TIMER00_IRQn            AON_TIMER00_IRQn
#define TIMER01_IRQn            AON_TIMER01_IRQn
#define TIMER10_IRQn            SYS_TIMER00_IRQn
#define TIMER11_IRQn            SYS_TIMER01_IRQn
#ifdef M55C1_AS_MAIN_MCU
#define WDT_IRQn                M55C0_WDT_IRQn
#else
#define WDT_IRQn                AON_WDT_IRQn
#endif
#endif

#ifdef CHIP_SUBSYS_M55C1
#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 1)
#define DMA0_IRQn                               SYS_DMA0_IRQn
#define DMA1_IRQn                               SYS_DMA1_IRQn
#else
#define DMA0_IRQn                               SYS_DMA2_IRQn
#endif
#elif defined(CHIP_SUBSYS_M55C2)
#define DMA0_IRQn                               SYS_DMA3_IRQn
#elif defined(CHIP_SUBSYS_M55C3)
#define DMA0_IRQn                               M55C3_DMA4_IRQn
#else  // CHIP_SUBSYS_M55C0
#if defined(CHIP_DMA_CFG_IDX) && (CHIP_DMA_CFG_IDX == 1)
#define DMA0_IRQn                               SYS_DMA2_IRQn
#else
#define DMA0_IRQn                               SYS_DMA0_IRQn
#define DMA1_IRQn                               SYS_DMA1_IRQn
#endif
#endif

#define GPIO_IRQn               AON_IRQn
#define CVA_IRQn                HP_CVA_IRQn
#define U55_IRQn                HP_U55_IRQn
#define DSP_WDT_IRQn            WDT1_IRQn

#endif

/* ================================================================================ */
/* ================      Processor and Core Peripheral Section     ================ */
/* ================================================================================ */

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


/* --------  Configuration of Core Peripherals  ----------------------------------- */
#define __CM55_REV                0x0001U   /* Core revision r0p1 */
#define __NVIC_PRIO_BITS          3U        /* Number of Bits used for Priority Levels */
#define __Vendor_SysTickConfig    0U        /* Set to 1 if different SysTick Config is used */
#define __VTOR_PRESENT            1U        /* VTOR present */
#define __MPU_PRESENT             1U        /* MPU present */
#define __MPU_REGION_NUM          16U       /* MPU region number */
#define __FPU_PRESENT             1U        /* FPU present */
#define __FPU_DP                  1U        /* double precision FPU */
#define __DSP_PRESENT             1U        /* DSP extension present */
#define __SAUREGION_PRESENT       1U        /* SAU regions present */
#define __PMU_PRESENT             1U        /* PMU present */
#define __PMU_NUM_EVENTCNT        8U        /* PMU Event Counters */
#define __ICACHE_PRESENT          1U        /* Instruction Cache present */
#define __DCACHE_PRESENT          1U        /* Data Cache present */

#ifdef ARM_CMNS
#if defined(RTOS) && defined(KERNEL_RTX5)
#define RTE_CMSIS_RTOS2_RTX5_ARMV8M_NS
#endif
#endif

#include "core_cm55.h"                      /* Processor and core peripherals */

#ifndef __ASSEMBLER__
#include "system_ARMCM.h"                   /* System Header */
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

#endif
