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
#ifndef _COEX_CFG_BEST1700_H_
#define _COEX_CFG_BEST1700_H_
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

#define COEX_CFG_FREERUN_ADDR                           (BT_ISOCNT_FREERUN_ADDR)
#define COEX_CFG_PTA_SWITCH_TIME_US                     (120)
#define COEX_CFG_SET_STREAM_INFO_CMD_OPCODE             (0xFDFE)

#ifndef WIFI_BT_COEX_VER
#define WIFI_BT_COEX_VER                                (2)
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

/* The default WiFi priority when BT duration = 0.
 * When there are no periodic tdd duration for BT, set WiFi priority as lower level to ensure
 * the request from btc could be satisfied.
 */
#define COEX_WIFI_SCANING_DEFAULT_PRI_LO                (5)
#define COEX_WIFI_CONNECTED_DEFAULT_PRI_LO              (2) // CONNNECTED_PRI is used with beacon_loss cnt
#define COEX_WIFI_CONNECTING_DEFAULT_PRI_LO             (15)
#define COEX_WIFI_AP_TRAFFIC_DEFAULT_PRI_LO             (14)
#define COEX_WIFI_AP_TX_BEACON_PRI_LO                   (8)

// BT priority (highest/high/normal/low, see enum coex_bt_priority_type) map to WIFI value default
#define COEX_BT_HIGHEST_PRI_TO_WIFI_VAL_DEFAULT         (15)
#define COEX_BT_HIGH_PRI_TO_WIFI_VAL_DEFAULT            (14)
#define COEX_BT_NORMAL_PRI_TO_WIFI_VAL_DEFAULT          (7)
#define COEX_BT_LOW_PRI_TO_WIFI_VAL_DEFAULT             (1)

/*--------------------------------------------------------------------
                                TYPES
--------------------------------------------------------------------*/
// Coex WiFi state type, keep aligned with the definition of coex_wifi_pri_map
enum coex_wifi_state_type
{
    COEX_WIFI_SCANING              = 0,
    COEX_WIFI_CONNECTING,
    COEX_WIFI_CONNECTED,
    COEX_AP_TRAFFIC,
    COEX_AP_TX_BEACON,
    // TODO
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
enum coex_bt_priority_type
{
    COEX_PRIORITY_HIGHEST = 0,                          /// Highest priority
    COEX_PRIORITY_HIGH,                                 /// High priority
    COEX_PRIORITY_NORMAL,                               /// Normal priority
    COEX_PRIORITY_LOW,                                  /// Low priority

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
    COEX_CFG_TDD_C,                                     // TDD value configuration
    COEX_CFG_ACL_INFO_C,                                // ACL behaviour configuration

    COEX_CFG_STREAM_INFO_C = 20,                        // Stream info configuration
    COEX_CFG_CALL_INFO_C,                               // Call info configuration

    COEX_CFG_TRACE_PRINT_C = 30,                        // Trace print configuration
} COEX_CFG_TYPE_E;

#endif /* WIFI_BT_COEX_SUPPORT && BT_COEX_SUPPORT */
#endif /* _COEX_CFG_BEST1700_H_ */
