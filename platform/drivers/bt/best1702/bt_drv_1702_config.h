/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef __BT_DRV_1702_CONFIG_H__
#define __BT_DRV_1702_CONFIG_H__
/***************************************************************************
 *some vendor software version record
 ****************************************************************************/
#define IBRT_MULTI_SCH_HCI_SUPPORT_VERSION (0x230920)

#define MCU_WAKEUP_BT_V2_VERSION (0x240325)
/***************************************************************************
 *TPORT GPIO config
 ****************************************************************************/
#define TPORT_GPIO_CONFIG (0x22620200)

/***************************************************************************
 *BTC sleep and wakeup configration
 *align BTC wakeup timing with MCU config (HAL_CMU_OSC_STABLE_TIME)
 ****************************************************************************/
#include CHIP_SPECIFIC_HDR(hal_cmu_pri)
/*
*   TWOSC: Time to wake-up osc_en before deepsleep_time expiration
*   TWRM  : Time to wake-up radio module(no used)
*   TWEXT : Time to wake-up osc_en on external wake-up request
*/
#ifdef BT_LOG_POWEROFF
#define BTC_LP_MODE                     (LOGIC_POWEROFF_EN)
#else
#define BTC_LP_MODE                     (BTC_LP_OFF)
#endif
//BTC power off section define
#ifdef AOB_LOW_LATENCY_MODE
#define IP_PROG_DELAY_DFT (2)
#else
#define IP_PROG_DELAY_DFT (3)
#endif
#define BTC_LP_OFF       (0x0000)
#define LOGIC_POWEROFF_EN      (0x0004)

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
#define DEFAULT_XTAL_FCAP (0x180)

#define RF_REG_XTAL_FCAP        (0x2051)

#define BT_VPA_NORMAL_MODE                      1
#define BT_VPA_HIGH_PWEF_MODE                   2
#define BT_VPA_COEX_MODE                        3
#define BT_VPA_COEX_MODE_HIGH_PWEF_MODE         4

#define RF_REG_PU_RF_INF         (0x0527)
#define REG_PU_RF_INF_SW_DR                    (1 << 8)
#define REG_ISO_EN_RF_INF_DR                   (1 << 10)
#define REG_ISO_EN_TO_DIG_DR                   (1 << 12)

#define RF_REG_SYNC_AGC         (0x0022)
/***************************************************************************
 *channel assessment config
 ****************************************************************************/
#define AFH_ASSESS_GAIN  2

/***************************************************************************
 *TX power configration
 ****************************************************************************/
#define BLE_MIN_TX_PWR_IDX (0)
#define BLE_MAX_TX_PWR_IDX (3)
#define BT_MIN_TX_PWR_IDX (0)
#define BT_MAX_TX_PWR_IDX (3)
#define BT_INIT_TX_PWR_IDX    (BT_MAX_TX_PWR_IDX)
#define RF_MAX_RX_GAIN_IDX    (7)

#ifdef __HW_AGC__
#define BTC_HW_AGC_ENABLE_FLAG 0x01
#else
#define BTC_HW_AGC_ENABLE_FLAG 0x00
#endif

/***************************************************************************
 *BT FEC error detect function
 ****************************************************************************/
#ifndef __BT_FEC_DETECT__
#define __BT_FEC_DETECT__
#endif

#define BT_FEC_DETECT_THR (4)

//RF edr polar TX register
#define REG_BT_TX_EDR_GAIN_0_IDX0 (0x1090)
#define REG_BT_TX_EDR_GAIN_0_IDX1 (0x1091)
#define REG_BT_TX_EDR_GAIN_0_IDX2 (0x1092)
#define REG_BT_TX_EDR_GAIN_0_IDX3 (0x1093)
#define REG_BT_TX_EDR_GAIN_0_IDX4 (0x1094)
#define REG_BT_TX_EDR_GAIN_0_IDX5 (0x1095)
#define REG_BT_TX_EDR_GAIN_0_IDX6 (0x1096)
#define REG_BT_TX_EDR_GAIN_0_IDX7 (0x1097)

#define REG_BT_TX_EDR_GAIN_1_IDX0 (0x1098)
#define REG_BT_TX_EDR_GAIN_1_IDX1 (0x1099)
#define REG_BT_TX_EDR_GAIN_1_IDX2 (0x109A)
#define REG_BT_TX_EDR_GAIN_1_IDX3 (0x109B)
#define REG_BT_TX_EDR_GAIN_1_IDX4 (0x109C)
#define REG_BT_TX_EDR_GAIN_1_IDX5 (0x109D)
#define REG_BT_TX_EDR_GAIN_1_IDX6 (0x109E)
#define REG_BT_TX_EDR_GAIN_1_IDX7 (0x109F)

#define REG_BT_TX_EDR_GAIN_2_IDX0 (0x10A8)
#define REG_BT_TX_EDR_GAIN_2_IDX1 (0x10A9)
#define REG_BT_TX_EDR_GAIN_2_IDX2 (0x10AA)
#define REG_BT_TX_EDR_GAIN_2_IDX3 (0x10AB)
#define REG_BT_TX_EDR_GAIN_2_IDX4 (0x10AC)
#define REG_BT_TX_EDR_GAIN_2_IDX5 (0x10AD)
#define REG_BT_TX_EDR_GAIN_2_IDX6 (0x10AE)
#define REG_BT_TX_EDR_GAIN_2_IDX7 (0x10AF)

//RF br two point TX register
#define REG_BT_TX_2POINT_GAIN_0_IDX0 (0x014C)
#define REG_BT_TX_2POINT_GAIN_0_IDX1 (0x014D)
#define REG_BT_TX_2POINT_GAIN_0_IDX2 (0x014E)
#define REG_BT_TX_2POINT_GAIN_0_IDX3 (0x014F)
#define REG_BT_TX_2POINT_GAIN_0_IDX4 (0x0150)
#define REG_BT_TX_2POINT_GAIN_0_IDX5 (0x0151)
#define REG_BT_TX_2POINT_GAIN_0_IDX6 (0x0152)
#define REG_BT_TX_2POINT_GAIN_0_IDX7 (0x0153)

#define REG_BT_TX_2POINT_GAIN_1_IDX0 (0x018E)
#define REG_BT_TX_2POINT_GAIN_1_IDX1 (0x018F)
#define REG_BT_TX_2POINT_GAIN_1_IDX2 (0x0190)
#define REG_BT_TX_2POINT_GAIN_1_IDX3 (0x0191)
#define REG_BT_TX_2POINT_GAIN_1_IDX4 (0x0192)
#define REG_BT_TX_2POINT_GAIN_1_IDX5 (0x0193)
#define REG_BT_TX_2POINT_GAIN_1_IDX6 (0x0194)
#define REG_BT_TX_2POINT_GAIN_1_IDX7 (0x0195)

#define REG_BT_TX_2POINT_GAIN_2_IDX0 (0x10B0)
#define REG_BT_TX_2POINT_GAIN_2_IDX1 (0x10B1)
#define REG_BT_TX_2POINT_GAIN_2_IDX2 (0x10B2)
#define REG_BT_TX_2POINT_GAIN_2_IDX3 (0x10B3)
#define REG_BT_TX_2POINT_GAIN_2_IDX4 (0x10B4)
#define REG_BT_TX_2POINT_GAIN_2_IDX5 (0x10B5)
#define REG_BT_TX_2POINT_GAIN_2_IDX6 (0x10B6)
#define REG_BT_TX_2POINT_GAIN_2_IDX7 (0x10B7)

//RF ble two point TX register
#define REG_BLE_TX_2point_GAIN_0_IDX0 (0x0154)
#define REG_BLE_TX_2point_GAIN_0_IDX1 (0x0155)
#define REG_BLE_TX_2point_GAIN_0_IDX2 (0x0156)
#define REG_BLE_TX_2point_GAIN_0_IDX3 (0x0157)
#define REG_BLE_TX_2point_GAIN_0_IDX4 (0x0158)
#define REG_BLE_TX_2point_GAIN_0_IDX5 (0x0159)
#define REG_BLE_TX_2point_GAIN_0_IDX6 (0x015A)
#define REG_BLE_TX_2point_GAIN_0_IDX7 (0x015B)

#define REG_BLE_TX_2point_GAIN_1_IDX0 (0x0196)
#define REG_BLE_TX_2point_GAIN_1_IDX1 (0x0197)
#define REG_BLE_TX_2point_GAIN_1_IDX2 (0x0198)
#define REG_BLE_TX_2point_GAIN_1_IDX3 (0x0199)
#define REG_BLE_TX_2point_GAIN_1_IDX4 (0x019A)
#define REG_BLE_TX_2point_GAIN_1_IDX5 (0x019B)
#define REG_BLE_TX_2point_GAIN_1_IDX6 (0x019C)
#define REG_BLE_TX_2point_GAIN_1_IDX7 (0x019D)

#define REG_BLE_TX_2point_GAIN_2_IDX0 (0x1180)
#define REG_BLE_TX_2point_GAIN_2_IDX1 (0x1181)
#define REG_BLE_TX_2point_GAIN_2_IDX2 (0x1182)
#define REG_BLE_TX_2point_GAIN_2_IDX3 (0x1183)
#define REG_BLE_TX_2point_GAIN_2_IDX4 (0x1184)
#define REG_BLE_TX_2point_GAIN_2_IDX5 (0x1185)
#define REG_BLE_TX_2point_GAIN_2_IDX6 (0x1186)
#define REG_BLE_TX_2point_GAIN_2_IDX7 (0x1187)

// bdr 2point
// dig gain
#define REG_AM_RAMP_TARGET_GAIN0_LOW    (0x1133)
#define REG_AM_RAMP_TARGET_GAIN1_LOW    (0x1134)
#define REG_AM_RAMP_TARGET_GAIN2_LOW    (0x1135)
#define REG_AM_RAMP_TARGET_GAIN3_LOW    (0x1136)
#define REG_AM_RAMP_TARGET_GAIN4_LOW    (0x1137)
#define REG_AM_RAMP_TARGET_GAIN5_LOW    (0x1138)
#define REG_AM_RAMP_TARGET_GAIN6_LOW    (0x1139)
#define REG_AM_RAMP_TARGET_GAIN7_LOW    (0x113A)

#define REG_AM_RAMP_TARGET_GAIN0_MID    (0x1058)
#define REG_AM_RAMP_TARGET_GAIN1_MID    (0x1059)
#define REG_AM_RAMP_TARGET_GAIN2_MID    (0x105A)
#define REG_AM_RAMP_TARGET_GAIN3_MID    (0x105B)
#define REG_AM_RAMP_TARGET_GAIN4_MID    (0x105C)
#define REG_AM_RAMP_TARGET_GAIN5_MID    (0x105D)
#define REG_AM_RAMP_TARGET_GAIN6_MID    (0x105E)
#define REG_AM_RAMP_TARGET_GAIN7_MID    (0x105F)

#define REG_AM_RAMP_TARGET_GAIN0_HIGH    (0x1123)
#define REG_AM_RAMP_TARGET_GAIN1_HIGH    (0x1124)
#define REG_AM_RAMP_TARGET_GAIN2_HIGH    (0x1125)
#define REG_AM_RAMP_TARGET_GAIN3_HIGH    (0x1126)
#define REG_AM_RAMP_TARGET_GAIN4_HIGH    (0x1127)
#define REG_AM_RAMP_TARGET_GAIN5_HIGH    (0x1128)
#define REG_AM_RAMP_TARGET_GAIN6_HIGH    (0x1129)
#define REG_AM_RAMP_TARGET_GAIN7_HIGH    (0x112A)

#ifdef REDUCE_EDGE_CHL_TXPWR
#define REG_AM_RAMP_TARGET_GAIN0_EDGE_CHL    (0x1113)
#define REG_AM_RAMP_TARGET_GAIN1_EDGE_CHL    (0x1114)
#define REG_AM_RAMP_TARGET_GAIN2_EDGE_CHL    (0x1115)
#define REG_AM_RAMP_TARGET_GAIN3_EDGE_CHL    (0x1116)
#define REG_AM_RAMP_TARGET_GAIN4_EDGE_CHL    (0x1117)
#define REG_AM_RAMP_TARGET_GAIN5_EDGE_CHL    (0x1118)
#define REG_AM_RAMP_TARGET_GAIN6_EDGE_CHL    (0x1119)
#define REG_AM_RAMP_TARGET_GAIN7_EDGE_CHL    (0x111A)
#endif

// ble 2point
// dig gain
#define REG_BLE_AM_RAMP_TARGET_GAIN0_LOW    (0x112B)
#define REG_BLE_AM_RAMP_TARGET_GAIN1_LOW    (0x112C)
#define REG_BLE_AM_RAMP_TARGET_GAIN2_LOW    (0x112D)
#define REG_BLE_AM_RAMP_TARGET_GAIN3_LOW    (0x112E)
#define REG_BLE_AM_RAMP_TARGET_GAIN4_LOW    (0x112F)
#define REG_BLE_AM_RAMP_TARGET_GAIN5_LOW    (0x1130)
#define REG_BLE_AM_RAMP_TARGET_GAIN6_LOW    (0x1131)
#define REG_BLE_AM_RAMP_TARGET_GAIN7_LOW    (0x1132)

#define REG_BLE_AM_RAMP_TARGET_GAIN0_MID    (0x10B8)
#define REG_BLE_AM_RAMP_TARGET_GAIN1_MID    (0x10B9)
#define REG_BLE_AM_RAMP_TARGET_GAIN2_MID    (0x10BA)
#define REG_BLE_AM_RAMP_TARGET_GAIN3_MID    (0x10BB)
#define REG_BLE_AM_RAMP_TARGET_GAIN4_MID    (0x10BC)
#define REG_BLE_AM_RAMP_TARGET_GAIN5_MID    (0x10BD)
#define REG_BLE_AM_RAMP_TARGET_GAIN6_MID    (0x10BE)
#define REG_BLE_AM_RAMP_TARGET_GAIN7_MID    (0x10BF)

#define REG_BLE_AM_RAMP_TARGET_GAIN0_HIGH    (0x111B)
#define REG_BLE_AM_RAMP_TARGET_GAIN1_HIGH    (0x111C)
#define REG_BLE_AM_RAMP_TARGET_GAIN2_HIGH    (0x111D)
#define REG_BLE_AM_RAMP_TARGET_GAIN3_HIGH    (0x111E)
#define REG_BLE_AM_RAMP_TARGET_GAIN4_HIGH    (0x111F)
#define REG_BLE_AM_RAMP_TARGET_GAIN5_HIGH    (0x1120)
#define REG_BLE_AM_RAMP_TARGET_GAIN6_HIGH    (0x1121)
#define REG_BLE_AM_RAMP_TARGET_GAIN7_HIGH    (0x1122)

#ifdef REDUCE_EDGE_CHL_TXPWR
#define REG_BLE_AM_RAMP_TARGET_GAIN0_EDGE_CHL    (0x110B)
#define REG_BLE_AM_RAMP_TARGET_GAIN1_EDGE_CHL    (0x110C)
#define REG_BLE_AM_RAMP_TARGET_GAIN2_EDGE_CHL    (0x110D)
#define REG_BLE_AM_RAMP_TARGET_GAIN3_EDGE_CHL    (0x110E)
#define REG_BLE_AM_RAMP_TARGET_GAIN4_EDGE_CHL    (0x110F)
#define REG_BLE_AM_RAMP_TARGET_GAIN5_EDGE_CHL    (0x1110)
#define REG_BLE_AM_RAMP_TARGET_GAIN6_EDGE_CHL    (0x1111)
#define REG_BLE_AM_RAMP_TARGET_GAIN7_EDGE_CHL    (0x1112)
#endif

/***************************************************************************
 *RX gain configration
 ****************************************************************************/

/***************************************************************************
 *Fast ack configration
 ****************************************************************************/
#ifdef mHDT_SUPPORT
#define FA_RX_WIN_SIZE            (0x4)
#define FA_CNT_PKT_US             (0x5A)
#define MIC_PKTLEN_ENABLE         (0x0)
#else
#define FA_RX_WIN_SIZE            (0xA)
#define FA_CNT_PKT_US             (0x7)
#define MIC_PKTLEN_ENABLE         (0x1)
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
#define MHDT_RXPWRUP_CNT (0x43)
#define MHDT_TXPWRUP_CNT (0x3E)
#endif


/***************************************************************************
 *CHSD trx RF timing configration
 ****************************************************************************/
#define RF_CHSD_TX_PWR_UP_DUR           (55u)
#define RF_CHSD_TX_PWR_DWN_DUR          (1u)
#define RF_CHSD_TX_PWR_DWN2M_DUR        (3u)
#define RF_CHSD_TX_PWR_UP_FINE_DUR      (5u)
#define RF_CHSD_TX_PWR_DWN_FINE_DUR     (5u)
#define RF_CHSD_TX_CS_SYNC_DELAY        (8u)
#define RF_CHSD_TX_CS_SYNC_DELAY_FINE   (5u)
#define RF_CHSD_TX_CS_SYNC2M_DELAY      (5u)
#define RF_CHSD_TX_CS_SYNC2M_DELAY_FINE (2u)
#define RF_CHSD_TX_TONE_DELAY           (6u)
#define RF_CHSD_TX_TONE_DELAY_FINE      (8u)

#define RF_CHSD_RX_PWR_UP_DUR           (55u)
#define RF_CHSD_RX_PWR_DWN_DUR          (2u)
#define RF_CHSD_RX_PWR_UP_FINE_DUR      (5u)
#define RF_CHSD_RX_PWR_DWN_FINE_DUR     (2u)
#define RF_CHSD_RX_CS_SYNC_DELAY        (13u)
#define RF_CHSD_RX_CS_SYNC_DELAY_FINE   (0u)
#define RF_CHSD_RX_CS_SYNC2M_DELAY      (10u)
#define RF_CHSD_RX_CS_SYNC2M_DELAY_FINE (3u)
#define RF_CHSD_RX_TONE_DELAY           (9u)
#define RF_CHSD_RX_TONE_DELAY_FINE      (1u)

#ifdef BLE_PLL_LOCK
#ifdef __HW_AGC__
#define BLE_PLL_LOCK_RXPWRUP_1M  (0x0f)
#define BLE_PLL_LOCK_RXPWRUP_2M  (0x26)
#else
#define BLE_PLL_LOCK_RXPWRUP_1M  (0x05)
#define BLE_PLL_LOCK_RXPWRUP_2M  (0x05)
#endif
#define BLE_PLL_LOCK_RXPWRUP_S8  (0x02)
#define BLE_PLL_LOCK_RXPWRUP_S2  (0x02)

#define BLE_PLL_LOCK_TXPWRUP_1M  (0x08)
#define BLE_PLL_LOCK_TXPWRDN_1M  (0x0b)
#define BLE_PLL_LOCK_TXPWRUP_2M  (0x08)
#define BLE_PLL_LOCK_TXPWRDN_2M  (0x09)
#define BLE_PLL_LOCK_TXPWRUP_S8  (0x08)
#define BLE_PLL_LOCK_TXPWRDN_S8  (0x0b)
#define BLE_PLL_LOCK_TXPWRUP_S2  (0x08)
#define BLE_PLL_LOCK_TXPWRDN_S2  (0x0b)
#endif

#endif //__BT_DRV_1702_CONFIG_H__
