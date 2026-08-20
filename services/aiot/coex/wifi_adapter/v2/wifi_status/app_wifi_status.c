/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "app_wifi_bt_coex_service_thread.h"
#include "bwifi_interface.h"
#ifdef __P2P_MODE_SUPPORT__
#include "bwifi_p2p_interface.h"
#endif
#include "hal_trace.h"

#ifndef WIFI_CONN
// For simplicity, use event directly as Wi-Fi status value.
static int app_wifi_status_event_id_convert_stat(int event_id)
{
    return event_id;
}
void app_wifi_status_notify(int type, int status)
{
    struct app_wifi_status_cmd coex_cmd = {0};

    coex_cmd.type = type;
    coex_cmd.status = status;
    app_wifi_bt_ts_request(APP_WIFI_STATUS_NOTIFY_CMD, (uint8_t *)&coex_cmd, sizeof(struct app_wifi_status_cmd));
}

static void app_wifi_user_evt_handler(WIFI_USER_EVT_ID evt_id, void *arg)
{
    int type = WIFI_IF_STATION;
    int event_id = evt_id;
    int status = app_wifi_status_event_id_convert_stat(event_id);

    // AP mode event → dump Windows Wi-Fi/BT coexistence data.
    if (event_id >= EVENT_SAPMODE_AP_STARTED && event_id <= EVENT_SAPMODE_STA_DISCONNECTED) {
        type = WIFI_IF_SOFTAP;
#ifdef __P2P_MODE_SUPPORT__
    } else if (event_id == EVENT_P2PMODE_EVENT) {
        BWIFI_EVENT_INFO_U *event = (BWIFI_EVENT_INFO_U *)arg;
        type = WIFI_IF_P2P;
        status = app_wifi_status_event_id_convert_stat(event->p2p_event.p2p_event_id);
#endif
    }

    app_wifi_status_notify(type, status);
}

void app_wifi_status_init(void)
{
    bwifi_reg_coex_service_evt_handler(app_wifi_user_evt_handler);
}

void app_wifi_status_deinit(void)
{
    bwifi_unreg_coex_service_evt_handler();
}
#else
void app_wifi_status_init(void) {}

void app_wifi_status_deinit(void) {}
#endif //WIFI_CONN
#endif //WIFI_BT_COEX_SUPPORT
