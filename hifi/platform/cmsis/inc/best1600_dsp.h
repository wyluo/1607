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


#ifndef __BEST1600_DSP_H__
#define __BEST1600_DSP_H__

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __ASSEMBLER__
/* -------------------------  Interrupt Number Definition  ------------------------ */

typedef enum IRQn
{
/* -------------------  Processor Interrupt Numbers  ------------------------------ */
    DISPLAY_IRQn                =   0,      /*!< DISPLAY Interrupt                  */
    DSI_IRQn                    =   1,      /*!< DSI Interrupt                      */
    BT_STAMP_IRQn               =   2,      /*!< BT Playtime Stamp Interrupt        */
    BT_IRQn                     =   BT_STAMP_IRQn, /*!< BT All Interrupt            */
    USB_IRQn                    =   3,      /*!< USB Interrupt                      */
    SDMMC_IRQn                  =   4,      /*!< SDMMC Interrupt                    */
    BTH_IRQn                    =   5,      /*!< BTH All Interrupt                  */
    SEDMA_IRQn                  =   6,      /*!< Security Engine DMA Interrupt      */
    SEC_ENG_IRQn                =   7,      /*!< Security Engine Interrupt          */
    I2C0_IRQn                   =   8,      /*!< I2C0 Interrupt                     */
    SPI0_IRQn                   =   9,      /*!< SPI0 Interrupt                     */
    I2S0_IRQn                   =  10,      /*!< I2S0 Interrupt                     */
    SPDIF0_IRQn                 =  11,      /*!< SPDIF0 Interrupt                   */
    TRNG_IRQn                   =  12,      /*!< TRNG Interrupt                     */
    GPU_IRQn                    =  13,      /*!< TRNG Interrupt                     */
    IMGDMA_IRQn                 =  14,      /*!< Audio DMA Interrupt                */
    PMU1_IRQn                   =  15,      /*!< PMU1 Interrupt                     */
    PMU_IRQn                    =  16,      /*!< PMU Interrupt                      */
    USB_PIN_IRQn                =  17,      /*!< USB Pin Interrupt                  */
    AON_GPIO_IRQn               =  18,      /*!< AON GPIO Interrupt                 */
    EMMC_IRQn                   =  19,      /*!< EMMC Interrupt                     */
    WAKEUP_IRQn                 =  20,      /*!< Wakeup Interrupt                   */
    SYS_WDT_IRQn                =  21,      /*!< Watchdog Timer Interrupt           */
    AON_IRQn                    =  22,      /*!< AON Interrupt                      */
    UART0_IRQn                  =  23,      /*!< UART0 Interrupt                    */
    AON_TIMER10_IRQn            =  24,      /*!< AON Timer10 Interrupt              */
    AON_TIMER11_IRQn            =  25,      /*!< AON Timer11 Interrupt              */
    SYS_TIMER10_IRQn            =  26,      /*!< Timer10 Interrupt                  */
    SYS_TIMER11_IRQn            =  27,      /*!< Timer11 Interrupt                  */
    SYS_TIMER20_IRQn            =  28,      /*!< Timer20 Interrupt                  */
    SYS_TIMER21_IRQn            =  29,      /*!< Timer21 Interrupt                  */
    SYS_TIMER30_IRQn            =  30,      /*!< Timer30 Interrupt                  */
    SYS_TIMER31_IRQn            =  31,      /*!< Timer31 Interrupt                  */
    UART1_IRQn                  =  32,      /*!< UART1 Interrupt                    */
    CODEC_TX_PEAK_IRQn          =  33,      /*!< CODEC TX PEAK Interrupt            */
    CODEC_IRQn                  =  34,      /*!< CODEC Interrupt                    */
    AUDMA_IRQn                  =  35,      /*!< Audio DMA Interrupt                */
    GPDMA_IRQn                  =  36,      /*!< General Purpose DMA Interrupt      */
    XDMA_IRQn                   =  37,      /*!< General Purpose DMA Interrupt      */
    SYS2BTH_DONE_IRQn           =  38,      /*!< Intersys SYS2BTH Data Done Interrupt */
    SYS2BTH_DONE1_IRQn          =  39,      /*!< Intersys SYS2BTH Data Done Interrupt */
    BTH2SYS_DATA_IRQn           =  40,      /*!< Intersys BTH2SYS Data Indication Interrupt */
    BTH2SYS_DATA1_IRQn          =  41,      /*!< Intersys BTH2SYS Data1 Indication Interrupt */
    MCU2DSP_DONE_IRQn           =  42,      /*!< Intersys MCU2DSP Data Done Interrupt */
    MCU2DSP_DONE1_IRQn          =  43,      /*!< Intersys MCU2DSP Data1 Done Interrupt */
    MCU2DSP_DONE2_IRQn          =  44,      /*!< Intersys MCU2DSP Data2 Done Interrupt */
    MCU2DSP_DONE3_IRQn          =  45,      /*!< Intersys MCU2DSP Data3 Done Interrupt */
    DSP2MCU_DATA_IRQn           =  46,      /*!< Intersys DSP2MCU Data Indication Interrupt */
    DSP2MCU_DATA1_IRQn          =  47,      /*!< Intersys DSP2MCU Data1 Indication Interrupt */
    DSP2MCU_DATA2_IRQn          =  48,      /*!< Intersys DSP2MCU Data2 Indication Interrupt */
    DSP2MCU_DATA3_IRQn          =  49,      /*!< Intersys DSP2MCU Data3 Indication Interrupt */
    SENS_IRQn                   =  50,      /*!< SENSOR Hub All Interrupt           */
    SENS2SYS_DATA_IRQn          =  51,      /*!< Intersys SENS2SYS Data Indication Interrupt */
    SENS2SYS_DATA1_IRQn         =  52,      /*!< Intersys SENS2SYS Data1 Indication Interrupt */
    SENS2SYS_DATA2_IRQn         =  53,      /*!< Intersys SENS2SYS Data2 Indication Interrupt */
    SENS2SYS_DATA3_IRQn         =  54,      /*!< Intersys SENS2SYS Data3 Indication Interrupt */
    SYS2SENS_DONE_IRQn          =  55,      /*!< Intersys SYS2SENS Data Done Interrupt */
    SYS2SENS_DONE1_IRQn         =  56,      /*!< Intersys SYS2SENS Data1 Done Interrupt */
    SYS2SENS_DONE2_IRQn         =  57,      /*!< Intersys SYS2SENS Data2 Done Interrupt */
    SYS2SENS_DONE3_IRQn         =  58,      /*!< Intersys SYS2SENS Data3 Done Interrupt */
    I2S1_IRQn                   =  59,      /*!< I2S1 Interrupt                     */
    SPILCD_IRQn                 =  60,      /*!< SPILCD Interrupt                   */
    I2C1_IRQn                   =  61,      /*!< I2C0 Interrupt                     */
    SYS_GPIO_IRQn               =  62,      /*!< SYS GPIO Interrupt                 */
    AON_WDT_IRQn                =  63,      /*!< AON Watchdog Timer Interrupt       */
    ISDONE_IRQn                 =  64,      /*!< Intersys SYS2BT Data Done Interrupt */
    ISDONE1_IRQn                =  65,      /*!< Intersys SYS2BT Data1 Done Interrupt */
    ISDATA_IRQn                 =  66,      /*!< Intersys BT2SYS Data Indication Interrupt */
    ISDATA1_IRQn                =  67,      /*!< Intersys BT2SYS Data1 Indication Interrupt */
    SPI_WAKEUP_IRQn             =  68,      /*!< SPI Slave Wakeup Interrupt         */
    AON_TIMER00_IRQn            =  69,      /*!< AON Timer00 Interrupt              */
    AON_TIMER01_IRQn            =  AON_TIMER00_IRQn, /*!< AON Timer11 Interrupt              */
    SYS_TIMER00_IRQn            =  70,      /*!< Timer30 Interrupt                  */
    SYS_TIMER01_IRQn            =  SYS_TIMER00_IRQn, /*!< Timer31 Interrupt                  */
    BTPCM_IRQn                  =  71,      /*!< BTPCM Interrupt                    */

    USER_IRQn_QTY,
    INVALID_IRQn                = USER_IRQn_QTY,

    /* -------------------  Processor Exceptions Numbers  ----------------------------- */
    TIMER0_IRQn                 =  72,      /*!< TIMER0 Interrupt                   */
    TIMER1_IRQn                 =  73,      /*!< TIMER1 Interrupt                   */
    TIMER2_IRQn                 =  74,      /*!< TIMER2 Interrupt                   */
    SWINTR0_IRQn                =  75,      /*!< spftware 0 Interrupt               */
    SWINTR1_IRQn                =  76,      /*!< software 1 Interrupt               */
    Writeerr_IRQn               =  77,      /*!< Write error Interrupt              */
    Profiling_IRQn              =  78,      /*!< Profiling Interrupt                */
    NMI_IRQn                    =  79,      /*!< NMI Interrupt                      */

} IRQn_Type;

#define DSP_EXT_IRQ_OFFSET      7
#define DSP_EXT_IRQ_IRQC        (DSP_EXT_IRQ_OFFSET + 24)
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
#define TIMER01_IRQn            INVALID_IRQn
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

#define WDT_IRQn                SYS_WDT_IRQn

#define DSP_INTR_TABLE                                        \
    /* ------irqn----------------irq-priv--flags--func--- */  \
    {/* 0*/DISPLAY_IRQn         ,7+24,0    ,0    ,NULL},      \
    {/* 1*/DSI_IRQn             ,7+23,0    ,0    ,NULL},      \
    {/* 2*/BT_IRQn              ,7+24,0    ,0    ,NULL},      \
    {/* 3*/USB_IRQn             ,7+24,0    ,0    ,NULL},      \
    {/* 4*/SDMMC_IRQn           ,0xff,0    ,0    ,NULL},      \
    {/* 5*/BTH_IRQn             ,0xff,0    ,0    ,NULL},      \
    {/* 6*/SEDMA_IRQn           ,0xff,0    ,0    ,NULL},      \
    {/* 7*/SEC_ENG_IRQn         ,0xff,0    ,0    ,NULL},      \
    {/* 8*/I2C0_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/* 9*/SPI0_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/*10*/I2S0_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/*11*/SPDIF0_IRQn          ,0xff,0    ,0    ,NULL},      \
    {/*12*/TRNG_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/*13*/GPU_IRQn             ,0xff,0    ,0    ,NULL},      \
    {/*14*/IMGDMA_IRQn          ,0xff,0    ,0    ,NULL},      \
    {/*15*/PMU1_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/*16*/PMU_IRQn             ,0xff,0    ,0    ,NULL},      \
    {/*17*/USB_PIN_IRQn         ,0xff,0    ,0    ,NULL},      \
    {/*18*/AON_GPIO_IRQn        ,0xff,0    ,0    ,NULL},      \
    {/*19*/EMMC_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/*20*/WAKEUP_IRQn          ,0xff,0    ,0    ,NULL},      \
    {/*21*/SYS_WDT_IRQn         ,7+24,0    ,0    ,NULL},      \
    {/*22*/AON_IRQn             ,0xff,0    ,0    ,NULL},      \
    {/*23*/UART0_IRQn           ,7+7 ,0    ,0    ,NULL},      \
    {/*24*/AON_TIMER10_IRQn     ,7+1 ,0    ,0    ,NULL},      \
    {/*25*/AON_TIMER11_IRQn     ,0xff,0    ,0    ,NULL},      \
    {/*26*/SYS_TIMER10_IRQn     ,0xff,0    ,0    ,NULL},      \
    {/*27*/SYS_TIMER11_IRQn     ,0xff,0    ,0    ,NULL},      \
    {/*28*/SYS_TIMER20_IRQn     ,7+2 ,0    ,0    ,NULL},      \
    {/*29*/SYS_TIMER21_IRQn     ,7+2 ,0    ,0    ,NULL},      \
    {/*30*/SYS_TIMER30_IRQn     ,7+3 ,0    ,0    ,NULL},      \
    {/*31*/SYS_TIMER31_IRQn     ,7+3 ,0    ,0    ,NULL},      \
    {/*32*/UART1_IRQn           ,0xff,0    ,0    ,NULL},      \
    {/*33*/CODEC_TX_PEAK_IRQn   ,0xff,0    ,0    ,NULL},      \
    {/*34*/CODEC_IRQn           ,0xff,0    ,0    ,NULL},      \
    {/*35*/AUDMA_IRQn           ,7+4 ,0    ,0    ,NULL},      \
    {/*36*/GPDMA_IRQn           ,7+4 ,0    ,0    ,NULL},      \
    {/*37*/XDMA_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/*38*/SYS2BTH_DATA_IRQn    ,7+17,0    ,0    ,NULL},      \
    {/*39*/SYS2BTH_DATA1_IRQn   ,7+18,0    ,0    ,NULL},      \
    {/*40*/BTH2SYS_DATA_IRQn    ,7+15,0    ,0    ,NULL},      \
    {/*41*/BTH2SYS_DATA1_IRQn   ,7+16,0    ,0    ,NULL},      \
    {/*42*/MCU2DSP_DONE_IRQn    ,7+13,0    ,0    ,NULL},      \
    {/*43*/MCU2DSP_DONE1_IRQn   ,7+14,0    ,0    ,NULL},      \
    {/*44*/MCU2DSP_DONE2_IRQn   ,7+13,0    ,0    ,NULL},      \
    {/*45*/MCU2DSP_DONE3_IRQn   ,7+14,0    ,0    ,NULL},      \
    {/*46*/DSP2MCU_DATA_IRQn    ,7+11,0    ,0    ,NULL},      \
    {/*47*/DSP2MCU_DATA1_IRQn   ,7+12,0    ,0    ,NULL},      \
    {/*48*/DSP2MCU_DATA2_IRQn   ,7+11,0    ,0    ,NULL},      \
    {/*49*/DSP2MCU_DATA3_IRQn   ,7+12,0    ,0    ,NULL},      \
    {/*50*/SENS_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/*51*/SENS2SYS_DATA_IRQn   ,0xff,0    ,0    ,NULL},      \
    {/*52*/SENS2SYS_DATA1_IRQn  ,0xff,0    ,0    ,NULL},      \
    {/*53*/SENS2SYS_DATA2_IRQn  ,0xff,0    ,0    ,NULL},      \
    {/*54*/SENS2SYS_DATA3_IRQn  ,0xff,0    ,0    ,NULL},      \
    {/*55*/SYS2SENS_DONE_IRQn   ,0xff,0    ,0    ,NULL},      \
    {/*56*/SYS2SENS_DONE1_IRQn  ,0xff,0    ,0    ,NULL},      \
    {/*57*/SYS2SENS_DONE2_IRQn  ,0xff,0    ,0    ,NULL},      \
    {/*58*/SYS2SENS_DONE3_IRQn  ,0xff,0    ,0    ,NULL},      \
    {/*59*/I2S1_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/*60*/SPILCD_IRQn          ,0xff,0    ,0    ,NULL},      \
    {/*61*/I2C1_IRQn            ,0xff,0    ,0    ,NULL},      \
    {/*62*/SYS_GPIO_IRQn        ,0xff,0    ,0    ,NULL},      \
    {/*63*/AON_WDT_IRQn         ,0xff,0    ,0    ,NULL},      \
    {/*64*/SYS2BTC_DATA_IRQn    ,7+13,0    ,0    ,NULL},      \
    {/*65*/SYS2BTC_DATA1_IRQn   ,7+14,0    ,0    ,NULL},      \
    {/*66*/ISDATA_IRQn          ,0xff,0    ,0    ,NULL},      \
    {/*67*/ISDATA1_IRQn         ,0xff,0    ,0    ,NULL},      \
    {/*68*/SPI_WAKEUP_IRQn      ,0xff,0    ,0    ,NULL},      \
    {/*69*/AON_TIMER00_IRQn     ,0xff,0    ,0    ,NULL},      \
    {/*70*/SYS_TIMER00_IRQn     ,0xff,0    ,0    ,NULL},      \
    {/*71*/BTPCM_IRQn           ,7+24,0    ,0    ,NULL},      \
    /* dsp core interrupt */                                  \
    {/*72*/SWINTR0_IRQn         ,3   ,0    ,0    ,NULL},      \
    {/*73*/SWINTR1_IRQn         ,4   ,0    ,0    ,NULL},      \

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
