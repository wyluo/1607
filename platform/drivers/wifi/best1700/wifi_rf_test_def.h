/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#ifndef __WIFI_RF_TEST_DEF_H__
#define __WIFI_RF_TEST_DEF_H__
#ifdef RTOS
#include "cmsis_os.h"
#endif

#include "wifi_def.h"

#define WFROM_ISPI_SPEED                   24000000 /*24000000, 12000000, 6000000*/

#define PATCH_USE_FW_SRAM  1
#define NO_SIGNAL_TEST  0
#define NO_SIGNAL_TEST_TX  0
#define ONLY_FW_TEST  0

#define FW_PS_TEST  0
#define SCAN_2G4_ONLY  0

#define MACBYPASS_TEST  0
#define MACBYPASS_TEST_TX  0

#ifndef FW_LOG_IMMEDIATE_DIRIECT
#define FW_LOG_IMMEDIATE_DIRIECT  0
#endif


//#define WIFI2MCU_DONe_IRQn           49      /*!< Intersys WIFI2MCU Data Done Interrupt */
#define WIFI2MCU_IND_IRQn            50      /*!< Intersys WIFI2MCU Data Indication Interrupt */
//add end


#define AUTO_GATING_EN 0
//add for test
#define USE_ZHENGTAO_TX_RF  1
#define USE_RFPLL_TEMP_CAL  1

#define USE_DPD_CONFIG      0

#define USE_AGC  1
#define USE_AGCFM_UPLOAD  0
#define USE_CCA_TIMEOUT_WORKAROUND  1
#define USE_24M_XTAL      0
#define USE_24M_XTAL_LP   0
#define USE_48M_XTAL_LP   0
#define WIFI_ADDBA_RESP_BUF_DEFINE_IN_UMAC 0
/******** caliration switch **********/
#define WIFI_CALI_VERSION                 2 //1: cali all channel when starting up; 2: cali one channel when switch channel

/******** single caliration switch **********/
#define WIFI_DAC_CEIL_CALI                1 //dac ceil calibration

#define WIFI_RX_DC_SOFTWARE_2G_CALI       1 //2g rx dc calibration (software)

#define WIFI_RX_DC_SOFTWARE_5G_CALI       1 //5g rx dc calibration (software)

#define WIFI_PA_I_2G_CALI                 1 //2g pa current calibration (0x99)

#define WIFI_IQ_2G_CALI                   1 //2g 625k tx iq calibration

#define WIFI_DC_2G_CALI                   1 //2g 312.5k tx dc calibration

#define WIFI_DPD_2G_CALI                  1 //2g dpd calibration

#define WIFI_IQ_5G_CALI                   1 //5g 625k tx iq calibration

#define WIFI_DC_5G_CALI                   1 //5g 312.5k tx dc calibration

#define WIFI_DPD_5G_CALI                  1 //5g dpd calibration

#define WIFI_RC_CALI                      1 //rc calibration

#define WIFI_CALI_STEP1                   1 //wifi calibration step1

#define WIFI_CALI_STEP2                   1 //wifi calibration step2

#define WIFI_CALI_SIG_STEP3               1 //wifi calibration signaling step3

#define WIFI_CALI_NONSIG_STEP3            1 //wifi calibration nonsignaling step3

#ifndef WIFI_POWER_ON_CALI_DPD
#define WIFI_POWER_ON_CALI_DPD            0 // wifi all channel tx cali
#endif

#ifndef WIFI_CALI
#define WIFI_CALI                         0 //all cali include step1, step2 and step3
#endif

/******** dynamic caliration switch **********/
#define WIFI_DYN_CALI_RX_IQ               0 //rx iq dynamic calibration (FIIQ)

#define WIFI_DYN_CALI_FREQ                1 //freq offset calibration of signaling

#define WIFI_DYN_CALI_STEP4               1 //wifi calibration step4. (dynamic calibration on/off)

#define WIFI_DYN_CALI_PRIRT_HIGH          0 //wifi dyn cali priority high

/******** temperature switch **********/
#define WIFI_BBPLL_TEMPRTR_COMP           1 //bbpll temperature comp

#ifdef __WIFI_FW_USE_MAINLINE__
#define WIFI_RFPLL_TEMPRTR_COMP           0 //rfpll temperature comp
#else
#define WIFI_RFPLL_TEMPRTR_COMP           1 //rfpll temperature comp
#endif

#ifndef WIFI_CALI_TX_GAIN_BY_TMPRTR
#define WIFI_CALI_TX_GAIN_BY_TMPRTR       1 //tx power temperature comp V2
#endif

#ifndef WIFI_CALI_STEP3_BY_TEMPRTR
#define WIFI_CALI_STEP3_BY_TEMPRTR        1 //cali_step3 by temperature
#endif

#ifndef WIFI_TEMPRTR_COMP_ENABLE
#define WIFI_TEMPRTR_COMP_ENABLE          1 //temperature comp global enable
#endif

/******** low power function ************/

#ifndef WIFI_LOWER_POWER_MODE
#define WIFI_LOWER_POWER_MODE             0 //wifi low power mode
#endif

#define WIFI_48M_XTAL_LP                  0 //wifi 48m xtal lp

#define WIFI_160M_ADC_EN                  0 //wifi use 160m adc; 0:640m; 1:160m;

/******** other function ************/

#define WIFI_PRECOMP_GAIN_FLATNESS        1 //tx gain flatness shaping

#ifndef WIFI_RF_RECORD_STEP3_DATA
#if SDIO_WIFI_TEST || defined(__P2P_MODE_SUPPORT__)
#define WIFI_RF_RECORD_STEP3_DATA         2 //record step3 cali data;1:mcu write res, 2:lmac cali res
#else
#define WIFI_RF_RECORD_STEP3_DATA         0 //record step3 cali data;1:mcu write res, 2:lmac cali res
#endif
#endif

#define WIFI_RF_RECORD_COMPRESION_DATA    1 //2g compresion data; 1:enable; 0:disable;

#define WIFI_RF_RECORD_TPC_DATA           0 //tpc; 1:enable; 0:disable(default);

#define WIFI_RF_VCORE_EN                  1 //wifi rf vcore; 1:enable; 0:disable;

#define WIFI_TB_TPC_EN                    1 //sig 11ax tb tpc feature; 1:enable; 0:disable(default);

#if SDIO_WIFI_TEST || defined(__P2P_MODE_SUPPORT__)
#define WIFI_CALI_SUPPORT_DBAC_MODE       1 //wifi cali support dbac/p2p/online_scan mode
#else
#define WIFI_CALI_SUPPORT_DBAC_MODE       0 //wifi cali support dbac/p2p/online_scan mode
#endif

#ifndef WIFI_RF_CALI_CHINA_ONLY
#define WIFI_RF_CALI_CHINA_ONLY           0 //skip ch100-144
#endif

#ifndef WIFI_SRRC_EN
#define WIFI_SRRC_EN                      0 //0:close srrc config; 1:open srrc config (reduce evm)
#endif

#define WIFI_RXV_SW_UPDATE_EN            0 //0:no udpate rxv val, rxv use default val; 1:update rxv val(because some rxv paramer is inaccurate. eg: snr)

/******** debug log macro ************/
#if FW_LOG_DISABLE
#define WIFI_LMAC_LOG_DEBUG               0 //lmac log debug
#else
#define WIFI_LMAC_LOG_DEBUG               1 //lmac log debug
#endif

#define WIFI_LMAC_RSSI_LOG_DEBUG          0 //lmac rssi debug only

#define WIFI_DAC_CEIL_DEBUG               0 //dac ceil debug

#define WIFI_RC_DEBUG                     0 //rc debug

#define WIFI_RX_DC_2G_CALI_DEBUG          0 //2g rx dc calibration debug(software)

#define WIFI_RX_DC_5G_CALI_DEBUG          0 //5g rx dc calibration debug(software)

#define WIFI_PA_I_2G_DEBUG                0 //2g pa current (two tone) debug

#define WIFI_BBPLL_TEMPRTR_COMP_DEBUG     1 //bbpll temperature comp debug

#define WIFI_RFPLL_TEMPRTR_COMP_DEBUG     1 //rfpll temperature comp debug

#define WIFI_FREQ_OFFSET_CALI_DEBUG       0 // wifi frep offset cali debug

#define WIFI_IQ_2G_CALI_DEBUG             0 //2g 625k tx iq calibration debug

#define WIFI_DC_2G_CALI_DEBUG             0 //2g 312.5k tx dc calibration debug

#define WIFI_DPD_2G_CALI_DEBUG            0 //2g dpd calibration debug

#define WIFI_IQ_5G_CALI_DEBUG             0 //5g 625k tx iq calibration debug

#define WIFI_DC_5G_CALI_DEBUG             0 //5g 312.5k tx dc calibration debug

#define WIFI_DPD_5G_CALI_DEBUG            0 //5g dpd calibration debug

#define WIFI_TX_CALI_ALL_DEBUG            0 //all tx calibration debug

#define WIFI_RX_CALI_ALL_DEBUG            0 //step2 rx calibration debug

#define WIFI_TEMPRTR_COMP_ALL_DEBUG       1 //temperature comp debug

#define WIFI_POWER_ON_CALI_DPD_DEBUG      0 // wifi all channel tx cali

#endif //__WIFI_RF_TEST_DEF_H__

