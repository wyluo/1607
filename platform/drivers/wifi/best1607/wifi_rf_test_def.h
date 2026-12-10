/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#define WFROM_ISPI_SPEED                   12000000 /*24000000, 12000000, 6000000*/

//add for BES2007 test
#define PATCH_USE_FW_SRAM                  1

#define NO_SIGNAL_TEST                     0

#define NO_SIGNAL_TEST_TX                  0

#define ONLY_FW_TEST                       0

#define FW_PS_TEST                         0

#define SCAN_2G4_ONLY                      0

#define MACBYPASS_TEST                     0

#define MACBYPASS_TEST_TX                  0

#ifndef FW_LOG_IMMEDIATE_DIRIECT
#define FW_LOG_IMMEDIATE_DIRIECT           0
#endif

//#define WIFI2MCU_DONe_IRQn               49      /*!< Intersys WIFI2MCU Data Done Interrupt */

#define WIFI2MCU_IND_IRQn                  50      /*!< Intersys WIFI2MCU Data Indication Interrupt */
//end for BES2007 test

//add for test
#define USE_ZHENGTAO_TX_RF                 1

#define USE_RFPLL_TEMP_CAL                 1

#define USE_DPD_CONFIG                     0

#define USE_AGC                            1

#define USE_AGCFM_UPLOAD                   1

#define USE_24M_XTAL                       0

#define USE_24M_XTAL_LP                    0

#define WIFI_ADDBA_RESP_BUF_DEFINE_IN_UMAC 0
//end for test

/******** single caliration switch **********/
#define WIFI_RFPLL_CALI                   0 //rfpll calibration

#define WIFI_DAC_CEIL_CALI                0 //dac ceil calibration

#define WIFI_FEM_PDT_5G_CALI              0 //5g FEM tx power calib

#define WIFI_VCO_LINEARITY_CALI           1 //wifi vco linearity calibration

#define WIFI_RC_CALI                      1 //rc calibration

#define WIFI_RX_DC_HARDWARE_2G_CALI       1 //2g rx dc calibration (software)

#define WIFI_RX_DC_HARDWARE_5G_CALI       1 //5g rx dc calibration (software)

#define WIFI_CAP_2G_CALI                  1 //2g cap calibration (0x362, 0x35e, 0x35d)

#define WIFI_PA_I_2G_CALI                 0 //2g pa current calibration

#define WIFI_IQ_2G_CALI                   1 //2g 625k tx iq calibration

#define WIFI_DC_2G_CALI                   1 //2g 312.5k tx dc calibration

#define WIFI_IQ_5G_CALI                   1 //5g 625k tx iq calibration

#define WIFI_DC_5G_CALI                   1 //5g 312.5k tx dc calibration

#define WIFI_CALI_STEP1                   1 //wifi calibration step1

#define WIFI_CALI_STEP2                   1 //wifi calibration step2

#define WIFI_CALI_SIG_STEP3               1 //wifi calibration signaling step3

#define WIFI_CALI_NONSIG_STEP3            1 //wifi calibration nonsignaling step3

#ifndef WIFI_CALI
#define WIFI_CALI                         0 //all cali include step1, step2 and step3
#endif

/******** dynamic caliration switch **********/
#define WIFI_DYN_CALI_FREQ_OFFSET         1 //freq offset calibration of signaling

#define WIFI_DYN_CALI_STEP4               1 //wifi calibration step4. (dynamic calibration on/off)

#define WIFI_DYN_CALI_PRIRT_HIGH          0 //wifi dyn cali priority high

/******** temperature switch **********/
#define WIFI_RFPLL_COMP_BY_TMPRTR         0 //rfpll temperature comp

#define WIFI_BBPLL_COMP_BY_TMPRTR         0 //bbpll temperature comp

#define WIFI_TEMPRTR_SENSOR_ENABLE        1 //wifi temperature sensor enable

/******** low power function ************/
#define WIFI_48M_XTAL_LP                  0 //wifi 48m xtal lp

#define WIFI_160M_ADC_EN                  0 //wifi use 160m adc; 0:640m; 1:160m;

/******** other function ************/
#define WIFI_DRV_RX_CYCLE_DUMP            0 //support use 16M apsram to save rx dump data

#define WIFI_PRECOMP_GAIN_FLATNESS        1 //tx gain flatness shaping

#ifndef __WIFI_FW_RAMRUN__
#ifndef WIFI_APB_WRITE_RF_IF_EN
#define WIFI_APB_WRITE_RF_IF_EN           0 // open apb write function
#endif
#endif

#ifndef WIFI_POWER_ON_CALI_DPD
#if SDIO_WIFI_TEST || defined(__P2P_MODE_SUPPORT__)
#define WIFI_POWER_ON_CALI_DPD            2 //record step3 cali data;1:mcu write res, 2:lmac cali res
#else
#define WIFI_POWER_ON_CALI_DPD            0 //record step3 cali data;1:mcu write res, 2:lmac cali res
#endif
#endif

#define WIFI_RF_VCORE_EN                  1 //wifi rf vcore; 1:enable; 0:disable;

#define WIFI_TB_TPC_EN                    0 //sig 11ax tb tpc feature; 1:enable; 0:disable(default);

#if SDIO_WIFI_TEST || defined(__P2P_MODE_SUPPORT__)
#define WIFI_CALI_SUPPORT_DBAC_MODE       1 //wifi cali support dbac/p2p/online_scan mode
#else
#define WIFI_CALI_SUPPORT_DBAC_MODE       0 //wifi cali support dbac/p2p/online_scan mode
#endif

#define WIFI_REDUCE_SWITCH_CH_TIME_ENABLE 1 //reduce lmac switch channel time; 1:enable; 0:disable;

#ifndef WIFI_RF_CALI_CHINA_ONLY
#define WIFI_RF_CALI_CHINA_ONLY           0 //skip ch100-144
#endif

#ifndef WIFI_SRRC_EN
#define WIFI_SRRC_EN                      0 //0:close srrc config; 1:open srrc config (reduce evm)
#endif

#define WIFI_SUPPORT_MEMORY_TX            0 //0:close; 1:wifi support memory tx
#if (RF_CAP_SET_5 == WIFI_RF_CAP_SET)

#define WIFI_PA_I_5G_CALI                 0 //5g pa current calibration

#define WIFI_DPD_2G_CALI                  0 //0:disable, 1:2g dpd gain,dpd table,dc,iq cali 2:2g dpd gain,dc,iq calib

#define WIFI_DPD_5G_CALI                  0 //0:disable, 1:5g dpd gain,dpd table,dc,iq cali 2:5g dpd gain,dc,iq calib

#define WIFI_CALI_RFPLL_TEMP_WIN          1

#ifndef WIFI_CALI_TX_GAIN_BY_TMPRTR
#define WIFI_CALI_TX_GAIN_BY_TMPRTR       1 //tx power temperature comp V2
#endif

#ifndef WIFI_CALI_DAC_OUT_RES_BY_TMPRTR
#define WIFI_CALI_DAC_OUT_RES_BY_TMPRTR   1 //tx dac out res gain temperature comp
#endif

#ifndef WIFI_CALI_STEP3_BY_TEMPRTR
#define WIFI_CALI_STEP3_BY_TEMPRTR        0 //cali_step3 by temperature
#endif

#ifndef WIFI_TEMPRTR_COMP_ENABLE
#define WIFI_TEMPRTR_COMP_ENABLE          1 //temperature comp global enable
#endif
#elif (RF_CAP_SET_4 == WIFI_RF_CAP_SET)

#define WIFI_PA_I_5G_CALI                 0 //5g pa current calibration

#define WIFI_DPD_2G_CALI                  0 //0:disable, 1:2g dpd gain,dpd table,dc,iq cali 2:2g dpd gain,dc,iq calib

#define WIFI_DPD_5G_CALI                  0 //0:disable, 1:5g dpd gain,dpd table,dc,iq cali 2:5g dpd gain,dc,iq calib

#define WIFI_CALI_RFPLL_TEMP_WIN          1

#ifndef WIFI_CALI_TX_GAIN_BY_TMPRTR
#define WIFI_CALI_TX_GAIN_BY_TMPRTR       1 //tx power temperature comp V2
#endif

#ifndef WIFI_CALI_DAC_OUT_RES_BY_TMPRTR
#define WIFI_CALI_DAC_OUT_RES_BY_TMPRTR   1 //tx dac out res gain temperature comp
#endif

#ifndef WIFI_CALI_STEP3_BY_TEMPRTR
#define WIFI_CALI_STEP3_BY_TEMPRTR        0 //cali_step3 by temperature
#endif

#ifndef WIFI_TEMPRTR_COMP_ENABLE
#define WIFI_TEMPRTR_COMP_ENABLE          1 //temperature comp global enable
#endif
#elif (RF_CAP_SET_3 == WIFI_RF_CAP_SET)

#define WIFI_PA_I_5G_CALI                 1 //5g pa current calibration

#define WIFI_DPD_2G_CALI                  0 //0:disable, 1:2g dpd gain,dpd table,dc,iq cali 2:2g dpd gain,dc,iq calib

#define WIFI_DPD_5G_CALI                  0 //0:disable, 1:5g dpd gain,dpd table,dc,iq cali 2:5g dpd gain,dc,iq calib

#define WIFI_CALI_RFPLL_TEMP_WIN          1

#ifndef WIFI_CALI_TX_GAIN_BY_TMPRTR
#define WIFI_CALI_TX_GAIN_BY_TMPRTR       1 //tx power temperature comp V2
#endif

#ifndef WIFI_CALI_DAC_OUT_RES_BY_TMPRTR
#define WIFI_CALI_DAC_OUT_RES_BY_TMPRTR   0 //tx dac out res gain temperature comp
#endif

#ifndef WIFI_CALI_STEP3_BY_TEMPRTR
#define WIFI_CALI_STEP3_BY_TEMPRTR        1 //cali_step3 by temperature
#endif

#ifndef WIFI_TEMPRTR_COMP_ENABLE
#define WIFI_TEMPRTR_COMP_ENABLE          1 //temperature comp global enable
#endif

#elif (RF_CAP_SET_2 == WIFI_RF_CAP_SET)

#define WIFI_PA_I_5G_CALI                 1 //5g pa current calibration

#define WIFI_DPD_2G_CALI                  1 //0:disable, 1:2g dpd gain,dpd table,dc,iq cali 2:2g dpd gain,dc,iq calib

#define WIFI_DPD_5G_CALI                  1 //0:disable, 1:5g dpd gain,dpd table,dc,iq cali 2:5g dpd gain,dc,iq calib

#define WIFI_CALI_RFPLL_TEMP_WIN          1

#ifndef WIFI_CALI_TX_GAIN_BY_TMPRTR
#define WIFI_CALI_TX_GAIN_BY_TMPRTR       1 //tx power temperature comp V2
#endif

#ifndef WIFI_CALI_DAC_OUT_RES_BY_TMPRTR
#define WIFI_CALI_DAC_OUT_RES_BY_TMPRTR   0 //tx dac out res gain temperature comp
#endif

#ifndef WIFI_CALI_STEP3_BY_TEMPRTR
#define WIFI_CALI_STEP3_BY_TEMPRTR        1 //cali_step3 by temperature
#endif

#ifndef WIFI_TEMPRTR_COMP_ENABLE
#define WIFI_TEMPRTR_COMP_ENABLE          1 //temperature comp global enable
#endif
#elif (RF_CAP_SET_1 == WIFI_RF_CAP_SET)

#define WIFI_PA_I_5G_CALI                 0 //5g pa current calibration

#define WIFI_DPD_2G_CALI                  0 //0:disable, 1:2g dpd gain,dpd table,dc,iq cali 2:2g dpd gain,dc,iq calib

#define WIFI_DPD_5G_CALI                  0 //0:disable, 1:5g dpd gain,dpd table,dc,iq cali 2:5g dpd gain,dc,iq calib

#define WIFI_CALI_RFPLL_TEMP_WIN          1

#ifndef WIFI_CALI_TX_GAIN_BY_TMPRTR
#define WIFI_CALI_TX_GAIN_BY_TMPRTR       1 //tx power temperature comp V2

#endif

#ifndef WIFI_CALI_DAC_OUT_RES_BY_TMPRTR
#define WIFI_CALI_DAC_OUT_RES_BY_TMPRTR   1 //tx dac out res gain temperature comp
#endif

#ifndef WIFI_CALI_STEP3_BY_TEMPRTR
#define WIFI_CALI_STEP3_BY_TEMPRTR        0 //cali_step3 by temperature
#endif

#ifndef WIFI_TEMPRTR_COMP_ENABLE
#define WIFI_TEMPRTR_COMP_ENABLE          1 //temperature comp global enable
#endif
#else
#define WIFI_PA_I_5G_CALI                 0 //5g pa current calibration

#define WIFI_DPD_2G_CALI                  1 //0:disable, 1:2g dpd gain,dpd table,dc,iq cali 2:2g dpd gain,dc,iq calib

#define WIFI_DPD_5G_CALI                  1 //0:disable, 1:5g dpd gain,dpd table,dc,iq cali 2:5g dpd gain,dc,iq calib

#define WIFI_CALI_RFPLL_TEMP_WIN          1

#ifndef WIFI_CALI_TX_GAIN_BY_TMPRTR
#define WIFI_CALI_TX_GAIN_BY_TMPRTR       1 //tx power temperature comp V2
#endif

#ifndef WIFI_CALI_DAC_OUT_RES_BY_TMPRTR
#define WIFI_CALI_DAC_OUT_RES_BY_TMPRTR   0 //tx dac out res gain temperature comp
#endif

#ifndef WIFI_CALI_STEP3_BY_TEMPRTR
#define WIFI_CALI_STEP3_BY_TEMPRTR        1 //cali_step3 by temperature
#endif

#ifndef WIFI_TEMPRTR_COMP_ENABLE
#define WIFI_TEMPRTR_COMP_ENABLE          1 //temperature comp global enable
#endif

#endif

/******** debug log macro ************/
#if FW_LOG_DISABLE
#define WIFI_LMAC_LOG_DEBUG               0 //lmac log debug
#else
#define WIFI_LMAC_LOG_DEBUG               1 //lmac log debug
#endif

#define WIFI_LMAC_RSSI_LOG_DEBUG          0 //lmac rssi debug only

#define WIFI_VCO_LINEARITY_CALI_DEBUG     0 //wifi vco linearity calibration debug

#define WIFI_DAC_CEIL_DEBUG               0 //dac ceil debug

#define WIFI_RC_DEBUG                     0 //rc debug

#define WIFI_RC_DC_2G_DEBUG               0 //rx dc 2g debug

#define WIFI_RC_DC_5G_DEBUG               0 //rx dc 5g  debug

#define WIFI_ADC_2G_DEBUG                 0 //2g adc cali debug

#define WIFI_ADC_5G_DEBUG                 0 //5g adc cali debug

#define WIFI_PA_I_2G_DEBUG                0 //2g pa current (two tone) debug

#define WIFI_PA_I_5G_DEBUG                0 //5g pa current (two tone) debug

#define WIFI_RFPLL_CALI_DEBUG             0 //rfpll cali debug

#define WIFI_TEMPSENSOR_DEBUG             0 //tempsensor debug

#define WIFI_IQ_DEBUG                     0 //IQ debug

#define WIFI_DPD_DEBUG                    0 //dpd debug

#define WIFI_BBPLL_COMP_BY_TMPRTR_DEBUG   0 //rfpll temperature comp debug

#define WIFI_RFPLL_TMPRTR_COMP_DEBUG      0 //rfpll temperature comp debug

#define WIFI_FEM_PDT_5G_CALI_DEBUG        0 //5g tx power calib debug

#define WIFI_CAP_2G_DEBUG                 0 //2g cap calibration debug

#define WIFI_IQ_2G_CALI_DEBUG             0 //2g 625k tx iq calibration debug

#define WIFI_DC_2G_CALI_DEBUG             0 //2g 312.5k tx dc calibration debug

#define WIFI_DPD_2G_CALI_DEBUG            0 //2g dpd calibration debug

#define WIFI_IQ_5G_CALI_DEBUG             0 //5g 625k tx iq calibration debug

#define WIFI_DC_5G_CALI_DEBUG             0 //5g 312.5k tx dc calibration debug

#define WIFI_DPD_5G_CALI_DEBUG            0 //5g dpd calibration debug

#define WIFI_RX_IQ_CALIB_DEBUG            0 //rx iq dynamic calibration debug

#define WIFI_TX_CALI_ALL_DEBUG            0 //all tx calibration debug

#define WIFI_RX_CALI_ALL_DEBUG            0 //step2 rx calibration debug

#define WIFI_TEMPRTR_COMP_ALL_DEBUG       0 //temperature comp debug

#define WIFI_TEMPRTR_SENSOR_DEBUG         0 //wifi temperature sensor debug

#define WIFI_CALI_RFPLL_TEMP_WIN_DEBUG    0

#define WIFI_RF_REG_DUMP_ENABLE           0 //dump rf reg

#endif //__WIFI_RF_TEST_DEF_H__

