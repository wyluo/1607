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
#ifndef __BT_DRV_2007_CONFIG_H__
#define __BT_DRV_2007_CONFIG_H__
/***************************************************************************
 *some vendor software version record
 ****************************************************************************/
#define IBRT_MULTI_SCH_HCI_SUPPORT_VERSION (0x230920)

/***************************************************************************
 *BTC sleep and wakeup configration
 *align BTC wakeup timing with MCU config (HAL_CMU_OSC_STABLE_TIME)
 ****************************************************************************/
//#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
#define HAL_CMU_OSC_STABLE_TIME 2000
/*
*   TWOSC: Time to wake-up osc_en before deepsleep_time expiration
*   TWRM  : Time to wake-up radio module(no used)
*   TWEXT : Time to wake-up osc_en on external wake-up request
*/

//BTC power off section define
#define IP_PROG_DELAY_DFT (3)
#define BTC_LP_OFF       (0x0000)
#define LOGIC_POWEROFF_EN      (0x0004)

#ifdef BT_LOG_POWEROFF
#define BTC_LP_MODE         (LOGIC_POWEROFF_EN)
#define BT_CMU_26M_READY_TIMEOUT_US    (HAL_CMU_OSC_STABLE_TIME + 1000)
#define BT_CMU_OSC_READY_TIMEOUT_US    (HAL_CMU_OSC_STABLE_TIME + 1000 + 100)
#define BT_CMU_WEXT_READY_TIMEOUT_US   (HAL_CMU_OSC_STABLE_TIME + 1000)
#else
#define BTC_LP_MODE         (BTC_LP_OFF)
#define BT_CMU_26M_READY_TIMEOUT_US    (HAL_CMU_OSC_STABLE_TIME)
#define BT_CMU_OSC_READY_TIMEOUT_US    (HAL_CMU_OSC_STABLE_TIME + 100)
#define BT_CMU_WEXT_READY_TIMEOUT_US   (HAL_CMU_OSC_STABLE_TIME)
#endif

/***************************************************************************
 *HW AGC configration
 ****************************************************************************/
#ifdef __HW_AGC__
#define BTC_HW_AGC_ENABLE_FLAG 0x01
#else
#define BTC_HW_AGC_ENABLE_FLAG 0x00
#endif

#define GAIN_TBL_SIZE           0x0F

//#define __DEBUG_FIX_RX_GAIN_CNTL__
/***************************************************************************
 *BT phy configration
 ****************************************************************************/

#define PHY_TX_DELAY    (0x20)
#define PHY_RX_DELAY    (0x1E)

#define BT_CORE_RAMP_DOWN_DELAY (0x6)
/***************************************************************************
 *XTAL cap default val
 ****************************************************************************/
#define DEFAULT_XTAL_FCAP                       (0xFE)

#define RF_REG_XTAL_FCAP        (0x7)


#define RF_REG_PU_RF_INF         (0x5001)
#define REG_PU_RF_INF_SW_DR                    (1 << 2)
#define REG_PU_RF_INF_SW                       (1 << 3)
#define REG_ISO_EN_RF_INF_DR                   (1 << 4)
#define REG_ISO_EN_RF_INF                      (1 << 5)
#define REG_ISO_EN_TO_DIG_DR                   (1 << 6)
#define REG_ISO_EN_TO_DIG                      (1 << 7)

#define RF_REG_SYNC_AGC         (0X22)
/***************************************************************************
 *channel assessment config
 ****************************************************************************/
#define AFH_ASSESS_GAIN  2

/***************************************************************************
 *TX power configration
 ****************************************************************************/
#define BLE_MIN_TX_PWR_IDX    (0)
#define BLE_MAX_TX_PWR_IDX    (3)
#define BT_MIN_TX_PWR_IDX     (0)
#define BT_MAX_TX_PWR_IDX     (3)
#define BT_INIT_TX_PWR_IDX    (BT_MAX_TX_PWR_IDX)
#define RF_MAX_RX_GAIN_IDX    (7)

#ifdef __HW_AGC__
#define BTC_HW_AGC_ENABLE_FLAG 0x01
#else
#define BTC_HW_AGC_ENABLE_FLAG 0x00
#endif

//RF BT TX register
//2007A
#define RF_BT_TX_PWR_TBL0_IDX0_REG_2007A (0x104c)
#define RF_BT_TX_PWR_TBL0_IDX1_REG_2007A (0x104d)
#define RF_BT_TX_PWR_TBL0_IDX2_REG_2007A (0x104e)
#define RF_BT_TX_PWR_TBL0_IDX3_REG_2007A (0x104f)
#define RF_BT_TX_PWR_TBL0_IDX4_REG_2007A (0x1050)
#define RF_BT_TX_PWR_TBL0_IDX5_REG_2007A (0x1051)
#define RF_BT_TX_PWR_TBL0_IDX6_REG_2007A (0x1052)
#define RF_BT_TX_PWR_TBL0_IDX7_REG_2007A (0x1053)

#define RF_BT_TX_PWR_TBL1_IDX0_REG_2007A (0x108E)
#define RF_BT_TX_PWR_TBL1_IDX1_REG_2007A (0x108F)
#define RF_BT_TX_PWR_TBL1_IDX2_REG_2007A (0x1090)
#define RF_BT_TX_PWR_TBL1_IDX3_REG_2007A (0x1091)
#define RF_BT_TX_PWR_TBL1_IDX4_REG_2007A (0x1092)
#define RF_BT_TX_PWR_TBL1_IDX5_REG_2007A (0x1093)
#define RF_BT_TX_PWR_TBL1_IDX6_REG_2007A (0x1094)
#define RF_BT_TX_PWR_TBL1_IDX7_REG_2007A (0x1095)
//RF BLE TX register
#define RF_LE_TX_PWR_TBL0_IDX0_REG_2007A (0x1054)
#define RF_LE_TX_PWR_TBL0_IDX1_REG_2007A (0x1055)
#define RF_LE_TX_PWR_TBL0_IDX2_REG_2007A (0x1056)
#define RF_LE_TX_PWR_TBL0_IDX3_REG_2007A (0x1057)
#define RF_LE_TX_PWR_TBL0_IDX4_REG_2007A (0x1058)
#define RF_LE_TX_PWR_TBL0_IDX5_REG_2007A (0x1059)
#define RF_LE_TX_PWR_TBL0_IDX6_REG_2007A (0x105A)
#define RF_LE_TX_PWR_TBL0_IDX7_REG_2007A (0x105A)

#define RF_LE_TX_PWR_TBL1_IDX0_REG_2007A (0x1096)
#define RF_LE_TX_PWR_TBL1_IDX1_REG_2007A (0x1097)
#define RF_LE_TX_PWR_TBL1_IDX2_REG_2007A (0x1098)
#define RF_LE_TX_PWR_TBL1_IDX3_REG_2007A (0x1099)
#define RF_LE_TX_PWR_TBL1_IDX4_REG_2007A (0x109A)
#define RF_LE_TX_PWR_TBL1_IDX5_REG_2007A (0x109B)
#define RF_LE_TX_PWR_TBL1_IDX6_REG_2007A (0x109C)
#define RF_LE_TX_PWR_TBL1_IDX7_REG_2007A (0x109D)

//2007G
#define RF_BT_TX_PWR_TBL0_IDX0_REG_2007F (0x405C)       //bit [7:0]
#define RF_BT_TX_PWR_TBL0_IDX1_REG_2007F (0x405C)       //bit [15:8]
#define RF_BT_TX_PWR_TBL0_IDX2_REG_2007F (0x405D)       //bit [7:0]
#define RF_BT_TX_PWR_TBL0_IDX3_REG_2007F (0x405D)       //bit [15:8]
#define RF_BT_TX_PWR_TBL0_IDX4_REG_2007F (0x405E)       //bit [7:0]
#define RF_BT_TX_PWR_TBL0_IDX5_REG_2007F (0x405E)       //bit [15:8]
#define RF_BT_TX_PWR_TBL0_IDX6_REG_2007F (0x405F)       //bit [7:0]
#define RF_BT_TX_PWR_TBL0_IDX7_REG_2007F (0x405F)       //bit [15:8]

#define RF_BT_TX_PWR_TBL1_IDX0_REG_2007F (0xD0350568)   //bit [9:0]
#define RF_BT_TX_PWR_TBL1_IDX1_REG_2007F (0xD0350568)   //bit [19:10]
#define RF_BT_TX_PWR_TBL1_IDX2_REG_2007F (0xD0350568)   //bit [29:20]
#define RF_BT_TX_PWR_TBL1_IDX3_REG_2007F (0xD035056C)   //bit [9:0]
#define RF_BT_TX_PWR_TBL1_IDX4_REG_2007F (0xD035056C)   //bit [19:10]
#define RF_BT_TX_PWR_TBL1_IDX5_REG_2007F (0xD035056C)   //bit [29:20]
#define RF_BT_TX_PWR_TBL1_IDX6_REG_2007F (0xD0350570)   //bit [9:0]
#define RF_BT_TX_PWR_TBL1_IDX7_REG_2007F (0xD0350570)   //bit [19:10]

/***************************************************************************
 *RX gain configration
 ****************************************************************************/

/***************************************************************************
 *Fast ack configration
 ****************************************************************************/
#ifdef mHDT_SUPPORT
#define FA_RX_WIN_SIZE            (0x4)
//MDHT todo
#define FA_CNT_PKT_US             (0x1F)
#else
#define FA_RX_WIN_SIZE            (0xA)
#define FA_CNT_PKT_US             (0x1F)
#endif
#define FA_RXPWRUP_TIMING         (0x37)
#define FA_TXPWRUP_TIMING         (0x28)
#define FA_BW2M_RXPWRUP_TIMING    (0x2F)
#define FA_BW2M_TXPWRUP_TIMING    (0x28)

#define FA_FIX_TX_GIAN_IDX        (0x3)
#define FA_FIX_RX_GIAN_IDX        (0x1)
#define FA_MULTI_TX_COUNT         (0x3)
/***************************************************************************
 *BTC activity number configration
 ****************************************************************************/
#define BLE_ACTIVITY_MAX        (20)
#define MAX_NB_ACTIVE_ACL       (5)
#define HCI_HANDLE_MIN         (0x80)
#define HCI_HANDLE_MAX         (HCI_HANDLE_MIN + MAX_NB_ACTIVE_ACL - 1)

/***************************************************************************
 *BEStrx RF timing configration
 ****************************************************************************/
#define BESTRX_OFFSET   (0x32)
#define BESTRX_TXPWRUP_CNT                   (0x20)
#define BESTRX_RXPWRUP_CNT         (0x32)
#define BESTRX_MASTER_RX_WINSIZE         (0XF)
#define BESTRX_TIFS (150)

/***************************************************************************
 *HDT trx RF timing configration
 ****************************************************************************/
#ifdef mHDT_SUPPORT
#define HDT_RXPWRUP_CNT (0x43)
#define HDT_TXPWRUP_CNT (0x3E)
#endif

#endif //__BT_DRV_2007_CONFIG_H__