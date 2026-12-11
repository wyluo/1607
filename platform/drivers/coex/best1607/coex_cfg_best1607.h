/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef _COEX_CFG_BEST1607_H_
#define _COEX_CFG_BEST1607_H_
#if defined(WIFI_BT_COEX_SUPPORT) || defined(BT_COEX_SUPPORT)
/*--------------------------------------------------------------------
                           GENERAL INCLUDES
--------------------------------------------------------------------*/

/*--------------------------------------------------------------------
                               MACROS
--------------------------------------------------------------------*/
/*
 * AON SRAM PARTITION
 * 0x000  WiFi FLAG:         0x4 Bytes
 * 0x004  TRANSQ REQUEST:    0xC Bytes
 * 0x010  TRANSQ RESULT:     0x8 Bytes
 * 0x004  BT STATUS:         0x8 Bytes
 */
#ifdef WIFI_BTC_AON_RAM_BASE
#define COEX_CFG_TRANSQ_AON_MEMORY                      (WIFI_BTC_AON_RAM_BASE)
#ifdef COEX_AON_MEMORY_SIZE
#undef COEX_AON_MEMORY_SIZE
#endif
#define COEX_AON_MEMORY_SIZE                            (0x20)
#if (WIFI_BTC_AON_RAM_SIZE < COEX_AON_MEMORY_SIZE)
#error "AON memory not proper, pls check"
#endif /* (WIFI_BTC_AON_RAM_SIZE < COEX_AON_MEMORY_SIZE) */
#else /* else WIFI_BTC_AON_RAM_BASE*/
#define COEX_CFG_TRANSQ_AON_MEMORY                      (0)
#define COEX_AON_MEMORY_SIZE                            (0)
#endif /* WIFI_BTC_AON_RAM_BASE */

#define COEX_CFG_FREERUN_ADDR                           (0xD0220E78)
#define COEX_CFG_PTA_SWITCH_TIME_US                     (120)
#define COEX_CFG_SET_STREAM_INFO_CMD_OPCODE             (0xFDFE)

#define COEX_MAX_BAUDRATE                               (3000000)
#define COEX_DEFAULT_BAUDRATE                           (2000000)

#ifndef WIFI_BT_COEX_VER
#define WIFI_BT_COEX_VER                                 (2)
#endif
#if (WIFI_BT_COEX_VER < 1) || (WIFI_BT_COEX_VER > 3)
#error "WiFi BT coex version not proper, current support version 1~ 3"
#endif

// Version combination, the support version combination is as follows:
// COEX_CFG_BT_VERSION stands for BT coex version
// BT: WiFi = V1 : V1
// BT: WiFi = V2 : V2 || V3
#if WIFI_BT_COEX_VER >= 2
#define COEX_CFG_BT_VERSION                              (2)
#else
#define COEX_CFG_BT_VERSION                              (1)
#endif

/* The priority should be designed in a more comprehensive manner. Keep align with enum coex_wifi_state_type
 * The default WiFi priority when BT duration > 0.
 * BT has set tdd duration, WiFi priority can set higher.
 */
#define COEX_WIFI_SCANING_DEFAULT_PRI_HI                (7)
#define COEX_WIFI_CONNECTED_DEFAULT_PRI_HI              (2) // CONNNECTED_PRI is used with beacon_loss cnt
#define COEX_WIFI_CONNECTING_DEFAULT_PRI_HI             (15)
#define COEX_WIFI_AP_TRAFFIC_DEFAULT_PRI_HI             (15)
#define COEX_WIFI_AP_TX_BEACON_PRI_HI                   (8)
#define COEX_WIFI_GC_NOA_PRI_HI                         (7)
#define COEX_WIFI_STA_TBTT_PRI_HI                       (15)

/* The default WiFi priority when BT duration = 0.
 * When there are no periodic tdd duration for BT, set WiFi priority as lower level to ensure
 * the request from btc could be satisfied.
 */
#define COEX_WIFI_SCANING_DEFAULT_PRI_LO                (5)
#define COEX_WIFI_CONNECTED_DEFAULT_PRI_LO              (2) // CONNNECTED_PRI is used with beacon_loss cnt
#define COEX_WIFI_CONNECTING_DEFAULT_PRI_LO             (15)
#define COEX_WIFI_AP_TRAFFIC_DEFAULT_PRI_LO             (14)
#define COEX_WIFI_AP_TX_BEACON_PRI_LO                   (8)
#define COEX_WIFI_GC_NOA_PRI_LO                         (7)
#define COEX_WIFI_STA_TBTT_PRI_LO                       (15)

/*
 * BT priority (high/normal/low, see enum coex_bt_priority_type) mapped to WIFI priority value.
 *
 * Note on Coex architecture differences:
 * - 1700 supports 4 priorities: HIGHEST/HIGH/NORMAL/LOW (BT mainly uses HIGHEST/NORMAL).
 * - 1607 supports 3 priorities: HIGH/NORMAL/LOW (BT mainly uses HIGH/NORMAL).
 *
 * The BT 'HIGH' request in 1607 covers the exact same real-time scenarios as the
 * 'HIGHEST' request in 1700. Therefore, COEX_BT_HIGH_PRI is elevated to the maximum
 * Wi-Fi priority value (15) to guarantee BT real-time transq allocation even when
 * Wi-Fi is connecting.
 */
#define COEX_BT_HIGH_PRI_TO_WIFI_VAL_DEFAULT            (15)
#define COEX_BT_NORMAL_PRI_TO_WIFI_VAL_DEFAULT          (7)
#define COEX_BT_LOW_PRI_TO_WIFI_VAL_DEFAULT             (1)

/*--------------------------------------------------------------------
                                TYPES
--------------------------------------------------------------------*/
// Coex WiFi state type, keep aligned with the definition of coex_wifi_pri_map
enum coex_wifi_state_type {
    COEX_WIFI_SCANING              = 0,
    COEX_WIFI_CONNECTING,
    COEX_WIFI_CONNECTED,
    COEX_AP_TRAFFIC,
    COEX_AP_TX_BEACON,
    COEX_GC_NOA,
    COEX_WIFI_STA_TBTT,
    // COEX_WIFI_ROC,
    // COEX_WIFI_BSS_LOST,
    // COEX_WIFI_DHCP,
    // COEX_WIFI_RF_CALI,
    // COEX_WIFI_SIGNAL_TEST,
    // COEX_WIFI_RF_TEST,
    // COEX_WIFI_DEFAULT,
    COEX_WIFI_STATE_MAX = 15,
};

// Coex BT state priority, keep align with BT define
enum coex_bt_priority_type {
    COEX_PRIORITY_HIGH = 0,                             /// High priority
    COEX_PRIORITY_NORMAL,                               /// Normal priority
    COEX_PRIORITY_LOW,                                  /// Low priority
    COEX_PRIORITY_TWS,                                  /// TWS priority (used for WiFi TWS)

    COEX_PRIORITY_LIMIT,                                /// Maximum allowed value (to fit within 2 bits)
};

typedef enum
{
    COEX_CFG_ENABLE_C = 0,                              // Enable configuration
    COEX_CFG_TRANS_TYPE_C,                              // Transfer protocol configuration
    COEX_CFG_ADV_PARAM_C,                               // ADV parameter configuration
    COEX_CFG_TIMESLICE_UNIT_C,                          // Time slice unit configuration
    COEX_CFG_AON_BASE_ADDRESS_C,                        // AON base address configuration
    COEX_CFG_FREERUN_ADDRESS_C,                         // Free-running address configuration
    COEX_CFG_PTA_SWITCH_TIME_C,                         // PTA time configuration

    COEX_CFG_STREAM_INFO_C = 20,                        // Stream info configuration
    COEX_CFG_CALL_INFO_C                                // Call info configuration
} COEX_CFG_TYPE_E;

#endif /* WIFI_BT_COEX_SUPPORT && BT_COEX_SUPPORT */
#endif /* _COEX_CFG_BEST1607_H_ */
