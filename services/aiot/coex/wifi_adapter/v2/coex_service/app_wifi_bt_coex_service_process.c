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

#ifdef WIFI_BT_COEX_SUPPORT
/*****************************header include********************************/
#include "app_wifi_bt_coex_service_thread.h"
#include "app_wifi_bt_coex_service_process.h"
#include "hal_trace.h"
#ifdef BT_NATIVE_SUPPORT
#include "app_wifi_bt_coex.h"
#endif
#include "hal_trace.h"
#include "app_wifi_bt_coex_cmd_to_wifi.h"

/************************private type defination****************************/
typedef struct
{
    APP_WIFI_BT_EVENT_T type;
    app_wifi_bt_ts_cb_t cb;
} APP_WIFI_BT_TS_REGISTER_T;
/************************private variable defination************************/

/************************function defination********************************/
APP_WIFI_BT_TS_REGISTER_T g_app_wifi_bt_ts_callback[] =
{
    {APP_BT_STATUS_NOTIFY_CMD, app_bt_status_notify_handle},
    {APP_WIFI_STATUS_NOTIFY_CMD, app_wifi_status_notify_handle},
#ifdef WIFI_MODEM_COEX_ENABLE
    {APP_MODEM_STATUS_NOTIFY_CMD, app_mdm_status_notify_handle},
#endif
};

void app_wifi_bt_ts_init(void)
{
#ifdef BT_NATIVE_SUPPORT
    wifi_bt_coex_init();
#endif

    for (int i = 0; i < sizeof(g_app_wifi_bt_ts_callback) / sizeof(g_app_wifi_bt_ts_callback[0]); i++)
    {
        app_wifi_bt_ts_cb_register(g_app_wifi_bt_ts_callback[i].type, g_app_wifi_bt_ts_callback[i].cb);
    }
}

void app_wifi_bt_ts_deinit(void)
{
#ifdef BT_NATIVE_SUPPORT
    wifi_bt_coex_deinit();
#endif

    for (int i = 0; i < sizeof(g_app_wifi_bt_ts_callback) / sizeof(g_app_wifi_bt_ts_callback[0]); i++)
    {
        app_wifi_bt_ts_cb_unregister(g_app_wifi_bt_ts_callback[i].type);
    }
}
#endif
