/****************************************************************************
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

#pragma once

#include "bt_types.h"


#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    BTA_PROFILE_STATUS_SUCCESS                  = 0,
    BTA_PROFILE_STATUS_PENDING                  = 1,
    BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS = 2,
    BTA_PROFILE_STATUS_ERROR_NO_CONNECTION      = 3,
    BTA_PROFILE_STATUS_ERROR_CONNECTION_EXISTS  = 4,
    BTA_PROFILE_STATUS_IN_PROGRESS              = 5,
    BTA_PROFILE_STATUS_ERROR_DUPLICATE_REQUEST  = 6,
    BTA_PROFILE_STATUS_ERROR_INVALID_STATE      = 7,
    BTA_PROFILE_STATUS_ERROR_TIMEOUT            = 8,
    BTA_PROFILE_STATUS_ERROR_ROLE_SWITCH_FAILED = 9,
    BTA_PROFILE_STATUS_ERROR_UNEXPECTED_VALUE  = 10,
    BTA_PROFILE_STATUS_ERROR_OP_NOT_ALLOWED    = 11,
} bta_profile_status_t;

typedef struct
{
    // use big endian
    uint8_t data[BT_UUID_MAX_LEN];
    uint8_t len;
} bta_uuid_t;

/// Host channel classification channel map
typedef union
{
    /// BT channel map 79 bits
    uint8_t bt_chn_map[10];
} bta_bt_chn_map_t;

typedef enum {
    BTA_BT_SLEEP_DEFAULT = 0,
    BTA_BT_SLEEP_A2DP_BASE = 1,
    BTA_BT_SLEEP_ID_0_A2DP = BTA_BT_SLEEP_A2DP_BASE,
    BTA_BT_SLEEP_ID_1_A2DP,
    BTA_BT_SLEEP_ID_2_A2DP,
    BTA_BT_SLEEP_ANC_ASSIST,
    BTA_BT_SLEEP_BT_MEDIA_MANAGER,
    BTA_BT_SLEEP_GAF_BIS_MEDIA_STREAM,
    BTA_BT_SLEEP_GAF_BIS_EXT_MEDIA_STREAM,
    BTA_BT_SLEEP_GAF_MEDIA_STREAM,
    BTA_BT_SLEEP_GAF_MOBILE_STREAM,
    BTA_BT_SLEEP_GAF_NON_CODEC,
    BTA_BT_SLEEP_GAF_HID,
    BTA_BT_SLEEP_GAF_OFFLOAD_STREAM,
    BTA_BT_SLEEP_GAF_WIRELESS_SRV,
    BTA_BT_SLEEP_GAF_WIRELESS_CLI,
    BTA_BT_SLEEP_GAF_DATAPATH_BLE,
    BTA_BT_SLEEP_GAF_PATH_USB,
    BTA_BT_SLEEP_ULL_TRANS,
    // add new user
    BTA_BT_SLEEP_MAX_USER,
} bta_sleep_user_t;


#ifdef __cplusplus
}
#endif
