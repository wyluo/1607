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
#ifndef __APP_WIFI_BT_COEX_SERVICE_THREAD_H__
#define __APP_WIFI_BT_COEX_SERVICE_THREAD_H__

#ifdef WIFI_BT_COEX_SUPPORT
#include "stdint.h"
/******************************type defination******************************/
typedef enum
{
    APP_BT_STATUS_NOTIFY_CMD                 = 1, // Only for coex ver=1
    APP_WIFI_STATUS_NOTIFY_CMD,
    APP_MODEM_STATUS_NOTIFY_CMD,
    APP_WIFI_BT_TS_NUM,
} APP_WIFI_BT_EVENT_T;

typedef enum
{
    APP_COEX_CMD_DURATION        = 0,
    APP_COEX_CMD_MAX,
} APP_WIFI_BT_TS_T;

typedef enum
{
    APP_BT_NOTIFY_ACL_DISCONN           = 0,   // BT disconnect
    APP_BT_A2DP_DATA_LOW_WATER_LEVEL    = 1,   // A2DP audio data low water level
    APP_BT_NOTIFY_STATUS_CMD_MAX,
} APP_BT_DEBUG_NOTIFY_STATUS_T;

struct app_bt_coex_cmd_info
{
    uint8_t bt_cmd_id;              // @ref enum app_bt_business
    uint8_t use_config_duration;
    uint8_t coex_cmd_id;            // @ref enum APP_WIFI_BT_TS_T
    uint8_t len;
    uint8_t type;
    uint8_t data[8];                // Match with coex_cmd_id;
};

struct app_wifi_status_cmd
{
    uint8_t type;                   // Type of interface @ref BWIFI_INTF_TYPE_T
    uint8_t dump_win;               // Whether to dump coex win stats
};

struct app_mdm_status_cmd
{
    int freq;
    int status;
};

typedef struct
{
    APP_WIFI_BT_EVENT_T type;
    uint8_t *p_data;
    uint32_t data_len;
} APP_WIFI_BT_TS_EVENT_T;

typedef void (*app_wifi_bt_ts_cb_t)(uint8_t *data, uint32_t len);

/******************************function declaration******************************/
#ifdef __cplusplus
extern "C" {
#endif

void app_wifi_bt_ts_thread_init(void);
void app_wifi_bt_ts_cb_register(APP_WIFI_BT_EVENT_T type, app_wifi_bt_ts_cb_t cb);
void app_wifi_bt_ts_cb_unregister(APP_WIFI_BT_EVENT_T type);
int app_wifi_bt_ts_request(APP_WIFI_BT_EVENT_T type, uint8_t *data, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif  // #ifdef WIFI_BT_COEX_SUPPORT
#endif