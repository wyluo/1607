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
#ifndef __BT_DRV_1607_CONFIG_H__
#define __BT_DRV_1607_CONFIG_H__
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
#define DEFAULT_XTAL_FCAP (0x100)

#define RF_REG_XTAL_FCAP        (0x1D)

// REG_BT_XTAL_CMOM_ADDR
#define REG_BT_XTAL_CMOM_SHIFT                  4
#define REG_BT_XTAL_CMOM_MASK                   (0x1FF << REG_BT_XTAL_CMOM_SHIFT)
#define REG_BT_XTAL_CMOM(n)                     BITFIELD_VAL(REG_BT_XTAL_CMOM, n)

#define BT_VPA_NORMAL_MODE                      1   // bt use vpa high (1.8V) & use vpa low (1.2V)
#define BT_VPA_HIGH_PWEF_MODE                   2   // bt use vpa high (1.8V) & use vpa low (0.9V)
#define BT_VPA_COEX_MODE                        3   // bt use vpa low (1.8V)
#define BT_VPA_COEX_MODE_HIGH_PWEF_MODE         4   // bt use vpa low (0.9V + PA)

#define RF_REG_PU_RF_INF         (0x0527)
#define REG_PU_RF_INF_SW_DR                    (1 << 8)
#define REG_ISO_EN_RF_INF_DR                   (1 << 10)
#define REG_ISO_EN_TO_DIG_DR                   (1 << 12)

#define RF_REG_SYNC_AGC         (0x104F)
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
#define FA_CNT_PKT_US             (0x12)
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

#endif //__BT_DRV_1607_CONFIG_H__
