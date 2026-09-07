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


#ifndef __BEST1700_DSP_H__
#define __BEST1700_DSP_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __ASSEMBLER__
/* -------------------------  Interrupt Number Definition  ------------------------ */

typedef enum IRQn
{
/* -------------------  Processor Interrupt Numbers  ------------------------------ */
    RESERVED_00_IRQn            =   0,      /*!< Reserved Interrupt                 */
    BT_STAMP_IRQn               =   1,      /*!< BT Playtime Stamp Interrupt        */
    AON_IRQn                    =   2,      /*!< AON Interrupt                      */
    BT_IRQn                     =   3,      /*!< BT All Interrupt                   */
    BTH_IRQn                    =   4,      /*!< BTH All Interrupt                  */
    WIFI_IRQn                   =   5,      /*!< WIFI All Interrupt                 */
    M55C0_IRQn                  =   6,      /*!< The Other M55 Core All Interrupt   */
    M55C1_IRQn                  =   7,      /*!< DSP Core 0 All Interrupt           */
    DSPC1_IRQn                  =   8,      /*!< DSP Core 1 All Interrupt           */
    WAKEUP_IRQn                 =   9,      /*!< Wakeup Interrupt                   */
    AON_WDT_IRQn                =  10,      /*!< AON Watchdog Timer Interrupt       */
    M55C0_WDT_IRQn              =  11,      /*!< Watchdog Timer Interrupt           */
    DSPC0_WDT_IRQn              =  12,      /*!< Watchdog Timer Interrupt           */
    BTH_WDT_IRQn                =  13,      /*!< Watchdog Timer Interrupt           */
    SENS_WDT_IRQn               =  14,      /*!< Watchdog Timer Interrupt           */
    BTC_WDT_IRQn                =  15,      /*!< Watchdog Timer Interrupt           */
    WIFI_WDT_IRQn               =  16,      /*!< Watchdog Timer Interrupt           */
    USB_IRQn                    =  17,      /*!< USB Interrupt                      */
    USB_PIN_IRQn                =  18,      /*!< USB Pin Interrupt                  */
    SEC_ENG_IRQn                =  19,      /*!< Security Engine Interrupt          */
    SEDMA_IRQn                  =  20,      /*!< Security Engine DMA Interrupt      */
    SHANHAI_NS_IRQn             =  21,      /*!< Shanhai NS Interrupt               */
    SHANHAI_S_IRQn              =  22,      /*!< Shanhai S Interrupt                */
    PMU_IRQn                    =  23,      /*!< PMU Interrupt                      */
    PMU1_IRQn                   =  24,      /*!< PMU1 Interrupt                     */
    SDMMC0_IRQn                 =  25,      /*!< SDMMC0 Interrupt                   */
    EMMC_IRQn                   =  26,      /*!< EMMC Interrupt                     */
    DISPLAY_IRQn                =  27,      /*!< DISPLAY Interrupt                  */
    DSI_IRQn                    =  28,      /*!< DSI Interrupt                      */
    ISDONE2_IRQn                =  29,      /*!< MCU2BTC Done Interrupt             */
    ISDONE3_IRQn                =  30,      /*!< MCU2BTC Done Interrupt             */
    PNG_IRQn                    =  31,      /*!< PNG Interrupt                      */
    IMGDMA_IRQn                 =  32,      /*!< Audio DMA Interrupt                */
    GPU_IRQn                    =  33,      /*!< TRNG Interrupt                     */
    CODEC_IRQn                  =  34,      /*!< CODEC Interrupt                    */
    CODEC_TX_PEAK_IRQn          =  35,      /*!< CODEC TX PEAK Interrupt            */
    XDMA_IRQn                   =  36,      /*!< AXI DMA Interrupt                  */
    SYS_DMA0_IRQn               =  37,      /*!< General Purpose DMA Interrupt      */
    SYS_DMA1_IRQn               =  38,      /*!< General Purpose DMA Interrupt      */
    SYS_DMA2_IRQn               =  39,      /*!< General Purpose DMA Interrupt      */
    PAGE_SPY_IRQn               =  40,      /*!< Page Spy Interrupt                 */
    SPI_WAKEUP_IRQn             =  41,      /*!< SPI Slave Wakeup Interrupt         */
    WIFI_HOST_IRQn              =  42,      /*!< WIFI Host Interrupt                */
    ISDATA2_IRQn                =  43,      /*!< BTC2MCU Data Interrupt             */
    BTPCM_IRQn                  =  44,      /*!< BTPCM Interrupt                    */
    SPDIF0_IRQn                 =  45,      /*!< SPDIF0 Interrupt                   */
    I2S0_IRQn                   =  46,      /*!< I2S0 Interrupt                     */
    I2S1_IRQn                   =  47,      /*!< I2S1 Interrupt                     */
    SPI0_IRQn                   =  48,      /*!< SPI0 Interrupt                     */
    SPILCD_IRQn                 =  49,      /*!< SPILCD Interrupt                   */
    I2C0_IRQn                   =  50,      /*!< I2C0 Interrupt                     */
    I2C1_IRQn                   =  51,      /*!< I2C1 Interrupt                     */
    I2C2_IRQn                   =  52,      /*!< I2C2 Interrupt                     */
    I2C3_IRQn                   =  53,      /*!< I2C3 Interrupt                     */
    I2C4_IRQn                   =  54,      /*!< I2C4 Interrupt                     */
    UART0_IRQn                  =  55,      /*!< UART0 Interrupt                    */
    UART1_IRQn                  =  56,      /*!< UART1 Interrupt                    */
    UART2_IRQn                  =  57,      /*!< UART2 Interrupt                    */
    AON_TIMER00_IRQn            =  58,      /*!< AON Timer00 Interrupt              */
    AON_TIMER01_IRQn            =  59,      /*!< AON Timer01 Interrupt              */
    AON_TIMER10_IRQn            =  60,      /*!< AON Timer10 Interrupt              */
    AON_TIMER11_IRQn            =  61,      /*!< AON Timer11 Interrupt              */
    AON_TIMER20_IRQn            =  62,      /*!< AON Timer20 Interrupt              */
    AON_TIMER21_IRQn            =  63,      /*!< AON Timer21 Interrupt              */
    AON_TIMER30_IRQn            =  64,      /*!< AON Timer30 Interrupt              */
    AON_TIMER31_IRQn            =  65,      /*!< AON Timer31 Interrupt              */
    SYS_TIMER00_IRQn            =  66,      /*!< Timer00 Interrupt                  */
    SYS_TIMER01_IRQn            =  67,      /*!< Timer01 Interrupt                  */
    SYS_TIMER10_IRQn            =  68,      /*!< Timer10 Interrupt                  */
    SYS_TIMER11_IRQn            =  69,      /*!< Timer11 Interrupt                  */
    SYS_TIMER20_IRQn            =  70,      /*!< Timer20 Interrupt                  */
    SYS_TIMER21_IRQn            =  71,      /*!< Timer21 Interrupt                  */
    SYS_TIMER30_IRQn            =  72,      /*!< Timer30 Interrupt                  */
    SYS_TIMER31_IRQn            =  73,      /*!< Timer31 Interrupt                  */
    RESERVED_74_IRQn            =  74,      /*!< Reserved Interrupt                 */
    RESERVED_75_IRQn            =  75,      /*!< Reserved Interrupt                 */
    M55C0_DSPC0_DATA_IRQn       =  76,      /*!< Intersys M55C0 to DSPC0 Data Indication Interrupt */
    M55C0_DSPC0_DATA1_IRQn      =  77,      /*!< Intersys M55C0 to DSPC0 Data1 Indication Interrupt */
    M55C0_DSPC0_DATA2_IRQn      =  78,      /*!< Intersys M55C0 to DSPC0 Data2 Indication Interrupt */
    DSPC0_M55C0_DONE_IRQn       =  79,      /*!< Intersys DSPC0 to M55C0 Data Done Interrupt */
    DSPC0_M55C0_DONE1_IRQn      =  80,      /*!< Intersys DSPC0 to M55C0 Data1 Done Interrupt */
    DSPC0_M55C0_DONE2_IRQn      =  81,      /*!< Intersys DSPC0 to M55C0 Data2 Done Interrupt */
    M55C1_DSPC0_DATA_IRQn       =  82,      /*!< Intersys M55C1 to DSPC0 Data Indication Interrupt */
    M55C1_DSPC0_DATA1_IRQn      =  83,      /*!< Intersys M55C1 to DSPC0 Data1 Indication Interrupt */
    M55C1_DSPC0_DATA2_IRQn      =  84,      /*!< Intersys M55C1 to DSPC0 Data2 Indication Interrupt */
    DSPC0_M55C1_DONE_IRQn       =  85,      /*!< Intersys DSPC0 to M55C1 Data Done Interrupt */
    DSPC0_M55C1_DONE1_IRQn      =  86,      /*!< Intersys DSPC0 to M55C1 Data1 Done Interrupt */
    DSPC0_M55C1_DONE2_IRQn      =  87,      /*!< Intersys DSPC0 to M55C1 Data2 Done Interrupt */
    RESERVED_88_IRQn            =  88,      /*!< Reserved Interrupt                 */
    RESERVED_89_IRQn            =  89,      /*!< Reserved Interrupt                 */
    SYS_QSPI_IRQn               =  90,      /*!< SYS QSPI Interrupt                 */
    RESERVED_92_IRQn            =  91,      /*!< Reserved Interrupt                 */
    RESERVED_93_IRQn            =  92,      /*!< Reserved Interrupt                 */
    RESERVED_94_IRQn            =  93,      /*!< Reserved Interrupt                 */
    SYS2BTH_DONE4_IRQn          =  94,      /*!< Intersys SYS2BTH Data Done Interrupt */
    SYS2BTH_DONE5_IRQn          =  95,      /*!< Intersys SYS2BTH Data Done Interrupt */
    BTH2SYS_DATA4_IRQn          =  96,      /*!< Intersys BTH2SYS Data Indication Interrupt */
    BTH2SYS_DATA5_IRQn          =  97,      /*!< Intersys BTH2SYS Data1 Indication Interrupt */
    SYS2SENS_DONE4_IRQn         =  98,      /*!< Intersys SYS2SENS Data Done Interrupt */
    SYS2SENS_DONE5_IRQn         =  99,      /*!< Intersys SYS2SENS Data1 Done Interrupt */
    SENS2SYS_DATA4_IRQn         = 100,      /*!< Intersys SENS2SYS Data Indication Interrupt */
    SENS2SYS_DATA5_IRQn         = 101,      /*!< Intersys SENS2SYS Data1 Indication Interrupt */
    ISDONE_IRQn                 = 102,      /*!< Intersys SYS2BT Data Done Interrupt */
    ISDONE1_IRQn                = 103,      /*!< Intersys SYS2BT Data1 Done Interrupt */
    ISDATA_IRQn                 = 104,      /*!< Intersys BT2SYS Data Indication Interrupt */
    ISDATA1_IRQn                = 105,      /*!< Intersys BT2SYS Data1 Indication Interrupt */
    MCU2WIFI_DONE_IRQn          = 106,      /*!< Intersys MCU2WIFI Data Done Interrupt */
    MCU2WIFI_DONE1_IRQn         = 107,      /*!< Intersys MCU2WIFI Data1 Done Interrupt */
    WIFI2MCU_DATA_IRQn          = 108,      /*!< Intersys WIFI2MCU Data Indication Interrupt */
    WIFI2MCU_DATA1_IRQn         = 109,      /*!< Intersys WIFI2MCU Data1 Indication Interrupt */
    FULLMAP_MMU_PSRAM0_IRQn     = 110,      /*!< Fullmap MMU PSRAM Interrupt        */
    SCI_IRQn                    = 111,      /*!< SCI Interrupt                      */
    M55C1_WDT_IRQn              = 112,      /*!< Watchdog Timer Interrupt           */
    CRC_IRQn                    = 113,      /*!< CRC Interrupt                      */
    CHECKSUM_IRQn               = 114,      /*!< CHECKSUM Interrupt                 */
    I3C0_IRQn                   = 115,      /*!< I3C0 Interrupt                     */
    FULLMAP_MMU_PSRAM1_IRQn     = 116,      /*!< Fullmap MMU PSRAM Interrupt        */
    LM_SENSOR_IRQn              = 117,      /*!< LM Sensor Interrupt                */
    WIFI_TSF_IRQn               = 118,      /*!< WIFI TSF Interrupt                 */
    ISDATA3_IRQn                = 119,      /*!< Intersys BT2SYS Interrupt          */

    USER_IRQn_QTY,
    INVALID_IRQn                = USER_IRQn_QTY,

    /* -------------------  Processor Exceptions Numbers  ----------------------------- */
    TIMER0_IRQn                 = 120,      /*!< TIMER0 Interrupt                   */
    TIMER1_IRQn                 = 121,      /*!< TIMER1 Interrupt                   */
    TIMER2_IRQn                 = 122,      /*!< TIMER2 Interrupt                   */
    SWINTR0_IRQn                = 123,      /*!< spftware 0 Interrupt               */
    SWINTR1_IRQn                = 124,      /*!< software 1 Interrupt               */
    Writeerr_IRQn               = 125,      /*!< Write error Interrupt              */
    Profiling_IRQn              = 126,      /*!< Profiling Interrupt                */
    NMI_IRQn                    = 127,      /*!< NMI Interrupt                      */

} IRQn_Type;

#define DSP_EXT_IRQ_OFFSET      7
#define DSP_EXT_IRQ_IRQC        (DSP_EXT_IRQ_OFFSET + 1)
#define DSP_CORE_IRQ_CNT        32

#define DSP_EXT_IRQ_TO_IRQC(n)  (n)
#define DSP_IRQC_TO_EXT_IRQ(n)  (n)

#define SENS2MCU_DATA_IRQn      SENS2SYS_DATA_IRQn
#define SENS2MCU_DATA1_IRQn     SENS2SYS_DATA1_IRQn
#define SENS2MCU_DATA2_IRQn     SENS2SYS_DATA2_IRQn
#define SENS2MCU_DATA3_IRQn     SENS2SYS_DATA3_IRQn
#define MCU2SENS_DONE_IRQn      SYS2SENS_DONE_IRQn
#define MCU2SENS_DONE1_IRQn     SYS2SENS_DONE1_IRQn
#define MCU2SENS_DONE2_IRQn     SYS2SENS_DONE2_IRQn
#define MCU2SENS_DONE3_IRQn     SYS2SENS_DONE3_IRQn

#define TIMER00_IRQn            AON_TIMER10_IRQn
#define TIMER01_IRQn            AON_TIMER11_IRQn
#define TIMER10_IRQn            SYS_TIMER20_IRQn
#define TIMER11_IRQn            SYS_TIMER21_IRQn
#define TIMER20_IRQn            SYS_TIMER30_IRQn
#define TIMER21_IRQn            SYS_TIMER31_IRQn

#define BTC2SYS_DATA_IRQn       ISDATA_IRQn
#define BTC2SYS_DATA1_IRQn      ISDATA1_IRQn
#define SYS2BTC_DATA_IRQn       ISDONE_IRQn
#define SYS2BTC_DATA1_IRQn      ISDONE1_IRQn
#define SYS2BTH_DATA_IRQn       SYS2BTH_DONE_IRQn
#define SYS2BTH_DATA1_IRQn      SYS2BTH_DONE1_IRQn
#define BT_SYNC_IRQn            BT_STAMP_IRQn

#define GPIO_IRQn               AON_IRQn
#define GPADC_IRQn              INVALID_IRQn
#define PWRKEY_IRQn             INVALID_IRQn

#define WDT_IRQn                DSPC0_WDT_IRQn
#define DMA0_IRQn               SYS_DMA2_IRQn

#define DSP_INTR_TABLE                                          \
    /* irqn                             irq  priv flags func */ \
    {/*  0*/RESERVED_00_IRQn,           0xFF,   0,  0,  NULL,}, \
    {/*  1*/BT_STAMP_IRQn,              0xFF,   0,  0,  NULL,}, \
    {/*  2*/AON_IRQn,                   7+ 2,   0,  0,  NULL,}, \
    {/*  3*/BT_IRQn,                    0xFF,   0,  0,  NULL,}, \
    {/*  4*/BTH_IRQn,                   0xFF,   0,  0,  NULL,}, \
    {/*  5*/WIFI_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/*  6*/M55C0_IRQn,                 0xFF,   0,  0,  NULL,}, \
    {/*  7*/M55C1_IRQn,                 0xFF,   0,  0,  NULL,}, \
    {/*  8*/DSPC1_IRQn,                 0xFF,   0,  0,  NULL,}, \
    {/*  9*/WAKEUP_IRQn,                0xFF,   0,  0,  NULL,}, \
    {/* 10*/AON_WDT_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/* 11*/M55C0_WDT_IRQn,             0xFF,   0,  0,  NULL,}, \
    {/* 12*/DSPC0_WDT_IRQn,             7+ 3,   0,  0,  NULL,}, \
    {/* 13*/BTH_WDT_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/* 14*/SENS_WDT_IRQn,              0xFF,   0,  0,  NULL,}, \
    {/* 15*/BTC_WDT_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/* 16*/WIFI_WDT_IRQn,              0xFF,   0,  0,  NULL,}, \
    {/* 17*/USB_IRQn,                   0xFF,   0,  0,  NULL,}, \
    {/* 18*/USB_PIN_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/* 19*/SEC_ENG_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/* 20*/SEDMA_IRQn,                 0xFF,   0,  0,  NULL,}, \
    {/* 21*/SHANHAI_NS_IRQn,            0xFF,   0,  0,  NULL,}, \
    {/* 22*/SHANHAI_S_IRQn,             0xFF,   0,  0,  NULL,}, \
    {/* 23*/PMU_IRQn,                   0xFF,   0,  0,  NULL,}, \
    {/* 24*/PMU1_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 25*/SDMMC0_IRQn,                0xFF,   0,  0,  NULL,}, \
    {/* 26*/EMMC_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 27*/DISPLAY_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/* 28*/DSI_IRQn,                   0xFF,   0,  0,  NULL,}, \
    {/* 29*/ISDONE2_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/* 30*/ISDONE3_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/* 31*/PNG_IRQn,                   0xFF,   0,  0,  NULL,}, \
    {/* 32*/IMGDMA_IRQn,                0xFF,   0,  0,  NULL,}, \
    {/* 33*/GPU_IRQn,                   0xFF,   0,  0,  NULL,}, \
    {/* 34*/CODEC_IRQn,                 0xFF,   0,  0,  NULL,}, \
    {/* 35*/CODEC_TX_PEAK_IRQn,         0xFF,   0,  0,  NULL,}, \
    {/* 36*/XDMA_IRQn,                  7+ 4,   0,  0,  NULL,}, \
    {/* 37*/SYS_DMA0_IRQn,              7+ 5,   0,  0,  NULL,}, \
    {/* 38*/SYS_DMA1_IRQn,              7+ 6,   0,  0,  NULL,}, \
    {/* 39*/SYS_DMA2_IRQn,              7+ 7,   0,  0,  NULL,}, \
    {/* 40*/PAGE_SPY_IRQn,              0xFF,   0,  0,  NULL,}, \
    {/* 41*/SPI_WAKEUP_IRQn,            0xFF,   0,  0,  NULL,}, \
    {/* 42*/WIFI_HOST_IRQn,             0xFF,   0,  0,  NULL,}, \
    {/* 43*/ISDATA2_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/* 44*/BTPCM_IRQn,                 0xFF,   0,  0,  NULL,}, \
    {/* 45*/SPDIF0_IRQn,                0xFF,   0,  0,  NULL,}, \
    {/* 46*/I2S0_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 47*/I2S1_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 48*/SPI0_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 49*/SPILCD_IRQn,                0xFF,   0,  0,  NULL,}, \
    {/* 50*/I2C0_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 51*/I2C1_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 52*/I2C2_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 53*/I2C3_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 54*/I2C4_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/* 55*/UART0_IRQn,                 7+ 8,   0,  0,  NULL,}, \
    {/* 56*/UART1_IRQn,                 7+ 9,   0,  0,  NULL,}, \
    {/* 57*/UART2_IRQn,                 7+10,   0,  0,  NULL,}, \
    {/* 58*/AON_TIMER00_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 59*/AON_TIMER01_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 60*/AON_TIMER10_IRQn,           7+11,   0,  0,  NULL,}, \
    {/* 61*/AON_TIMER11_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 62*/AON_TIMER20_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 63*/AON_TIMER21_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 64*/AON_TIMER30_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 65*/AON_TIMER31_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 66*/SYS_TIMER00_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 67*/SYS_TIMER01_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 68*/SYS_TIMER10_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 69*/SYS_TIMER11_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 70*/SYS_TIMER20_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 71*/SYS_TIMER21_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 72*/SYS_TIMER30_IRQn,           7+ 1,   0,  0,  NULL,}, \
    {/* 73*/SYS_TIMER31_IRQn,           7+12,   0,  0,  NULL,}, \
    {/* 74*/RESERVED_74_IRQn,           0xFF,   0,  0,  NULL,}, \
    {/* 75*/RESERVED_75_IRQn,           0xFF,   0,  0,  NULL,}, \
    {/* 76*/M55C0_DSPC0_DATA_IRQn,      7+13,   0,  0,  NULL,}, \
    {/* 77*/M55C0_DSPC0_DATA1_IRQn,     7+14,   0,  0,  NULL,}, \
    {/* 78*/M55C0_DSPC0_DATA2_IRQn,     0xFF,   0,  0,  NULL,}, \
    {/* 79*/DSPC0_M55C0_DONE_IRQn,      7+15,   0,  0,  NULL,}, \
    {/* 80*/DSPC0_M55C0_DONE1_IRQn,     7+16,   0,  0,  NULL,}, \
    {/* 81*/DSPC0_M55C0_DONE2_IRQn,     0xFF,   0,  0,  NULL,}, \
    {/* 82*/M55C1_DSPC0_DATA_IRQn,      7+17,   0,  0,  NULL,}, \
    {/* 83*/M55C1_DSPC0_DATA1_IRQn,     7+18,   0,  0,  NULL,}, \
    {/* 84*/M55C1_DSPC0_DATA2_IRQn,     0xFF,   0,  0,  NULL,}, \
    {/* 85*/DSPC0_M55C1_DONE_IRQn,      7+19,   0,  0,  NULL,}, \
    {/* 86*/DSPC0_M55C1_DONE1_IRQn,     7+20,   0,  0,  NULL,}, \
    {/* 87*/DSPC0_M55C1_DONE2_IRQn,     0xFF,   0,  0,  NULL,}, \
    {/* 88*/RESERVED_88_IRQn,           0xFF,   0,  0,  NULL,}, \
    {/* 89*/RESERVED_89_IRQn,           0xFF,   0,  0,  NULL,}, \
    {/* 90*/SYS_QSPI_IRQn,              0xFF,   0,  0,  NULL,}, \
    {/* 91*/RESERVED_92_IRQn,           0xFF,   0,  0,  NULL,}, \
    {/* 92*/RESERVED_93_IRQn,           0xFF,   0,  0,  NULL,}, \
    {/* 93*/RESERVED_94_IRQn,           0xFF,   0,  0,  NULL,}, \
    {/* 94*/SYS2BTH_DONE4_IRQn,         7+21,   0,  0,  NULL,}, \
    {/* 95*/SYS2BTH_DONE5_IRQn,         7+22,   0,  0,  NULL,}, \
    {/* 96*/BTH2SYS_DATA4_IRQn,         7+23,   0,  0,  NULL,}, \
    {/* 97*/BTH2SYS_DATA5_IRQn,         7+24,   0,  0,  NULL,}, \
    {/* 98*/SYS2SENS_DONE4_IRQn,        0xFF,   0,  0,  NULL,}, \
    {/* 99*/SYS2SENS_DONE5_IRQn,        0xFF,   0,  0,  NULL,}, \
    {/*100*/SENS2SYS_DATA4_IRQn,        0xFF,   0,  0,  NULL,}, \
    {/*101*/SENS2SYS_DATA5_IRQn,        0xFF,   0,  0,  NULL,}, \
    {/*102*/ISDONE_IRQn,                0xFF,   0,  0,  NULL,}, \
    {/*103*/ISDONE1_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/*104*/ISDATA_IRQn,                0xFF,   0,  0,  NULL,}, \
    {/*105*/ISDATA1_IRQn,               0xFF,   0,  0,  NULL,}, \
    {/*106*/MCU2WIFI_DONE_IRQn,         0xFF,   0,  0,  NULL,}, \
    {/*107*/MCU2WIFI_DONE1_IRQn,        0xFF,   0,  0,  NULL,}, \
    {/*108*/WIFI2MCU_DATA_IRQn,         0xFF,   0,  0,  NULL,}, \
    {/*109*/WIFI2MCU_DATA1_IRQn,        0xFF,   0,  0,  NULL,}, \
    {/*110*/FULLMAP_MMU_PSRAM0_IRQn,    0xFF,   0,  0,  NULL,}, \
    {/*111*/SCI_IRQn,                   0xFF,   0,  0,  NULL,}, \
    {/*112*/M55C1_WDT_IRQn,             0xFF,   0,  0,  NULL,}, \
    {/*113*/CRC_IRQn,                   0xFF,   0,  0,  NULL,}, \
    {/*114*/CHECKSUM_IRQn,              0xFF,   0,  0,  NULL,}, \
    {/*115*/I3C0_IRQn,                  0xFF,   0,  0,  NULL,}, \
    {/*116*/FULLMAP_MMU_PSRAM1_IRQn,    0xFF,   0,  0,  NULL,}, \
    {/*117*/LM_SENSOR_IRQn,             0xFF,   0,  0,  NULL,}, \
    {/*118*/WIFI_TSF_IRQn,              0xFF,   0,  0,  NULL,}, \
    {/*119*/ISDATA3_IRQn,               0xFF,   0,  0,  NULL,}, \
    /* dsp core interrupt */                                    \
    {/*120*/SWINTR0_IRQn,               3,      0,  0,  NULL,}, \
    {/*121*/SWINTR1_IRQn,               4,      0,  0,  NULL,}, \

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
