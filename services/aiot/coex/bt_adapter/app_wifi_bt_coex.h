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

#ifndef __APP_WIFI_BT_COEX_H__
#define __APP_WIFI_BT_COEX_H__

enum BT_COEX_EVENT_E
{
    BT_COEX_EVENT_ACL_CONNECTE_REQ   = 0,
    BT_COEX_EVENT_ACL_CONNECTED,
    BT_COEX_EVENT_ACL_DISCONNECTED,
    BT_COEX_EVENT_MODE_CHANGE,
    BT_COEX_EVENT_ACCESSIBLE_CHANGE,
    BT_COEX_EVENT_IBRT_LINK_CONNECTED,
    BT_COEX_EVENT_A2DP_STREAMING_CHANGE,
    BT_COEX_EVENT_SCO_AUDIO_CHANGE,
    BT_COEX_EVENT_HFP_CALL_CHANGE,
    BT_COEX_EVENT_PAGE_STATE_CHANGE,
    BLE_COEX_EVENT_LINK_CONNECTED,
    BLE_COEX_EVENT_ADV_CHANGE,
    BLE_COEX_EVENT_SCAN_CHANGE,
    BT_BLE_COEX_EVENT_END,
};

#ifdef __cplusplus
extern "C" {
#endif

#include "coex_bt_def.h"

enum app_bt_business
{
    APP_BT_COEX_BT_IDLE                   = 0,  // classic bt connected but idle state
    APP_BT_COEX_BT_A2DP_START             = 1,  // classic bt a2dp start
    APP_BT_COEX_BT_SCO_START              = 2,  // classic bt sco start
    APP_BT_COEX_BT_RECONNECT_START        = 3,  // classic bt reconnect device
    APP_BT_COEX_BT_HFP_START              = 4,  // classic bt hfp call start
    APP_BT_COEX_BLE_CONNECTED             = 5,  // ble connected
    APP_BT_COEX_BLE_ADV                   = 6,  // ble adv start
    APP_BT_COEX_BLE_SCAN                  = 7,  // ble scan start
    APP_BT_COEX_IBRT_CONNECTED            = 8,  // ibrt connected but idle state
    APP_BT_COEX_IBRT_A2DP_START           = 9,  // ibrt a2dp start
    APP_BT_COEX_IBRT_SCO_START            = 10, // ibrt sco start
    APP_BT_COEX_IBRT_HFP_START            = 11, // ibrt hfp start
    APP_BT_COEX_BT_CLOSE                  = 12, // bt close
    APP_BT_COEX_MAX,
    APP_BT_COEX_INVLID                    = 0xff,   // invid
};

void wifi_bt_coex_ts_request(uint8_t type, uint8_t data, bool is_src);

void wifi_bt_coex_init(void);
void wifi_bt_coex_deinit(void);

#ifdef __cplusplus
}
#endif

#endif