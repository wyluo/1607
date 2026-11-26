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
void app_wifi_status_notify(uint8_t type, uint8_t dump_win)
{
    struct app_wifi_status_cmd coex_cmd = {0};

    coex_cmd.type = type;
    coex_cmd.dump_win = dump_win;
    app_wifi_bt_ts_request(APP_WIFI_STATUS_NOTIFY_CMD, (uint8_t *)&coex_cmd, sizeof(struct app_wifi_status_cmd));
}

static void app_wifi_user_evt_handler(WIFI_USER_EVT_ID evt_id, void *arg)
{
    if (evt_id == WIFI_USER_EVT_SCAN_DONE ||
        evt_id == WIFI_USER_EVT_GOT_IP ||
        evt_id == WIFI_USER_EVT_DISCONNECTED) {
        app_wifi_status_notify(WIFI_IF_STATION, true);
    }

#ifdef __AP_MODE__
    if (evt_id == WIFI_USER_EVT_AP_ENABLED ||
        evt_id == WIFI_USER_EVT_AP_DISABLED ||
        evt_id == WIFI_USER_EVT_AP_STA_CONNECTED ||
        evt_id == WIFI_USER_EVT_AP_STA_DISCONNECTED) {
        app_wifi_status_notify(WIFI_IF_SOFTAP, true);
    }
#endif

#ifdef __P2P_MODE_SUPPORT__
    if (evt_id == WIFI_USER_EVT_P2PMODE_EVENT) {
        BWIFI_EVENT_P2P_T *event = (BWIFI_EVENT_P2P_T *)arg;

        if (!event) {
            TRACE(0, "%s: NULL arg for P2P event\n", __func__);
            return;
        }

        if (event->p2p_event_id == EVENT_P2P_GOTIP ||
            event->p2p_event_id == EVENT_P2P_DISCONNECT ||
            event->p2p_event_id == EVENT_P2P_GROUP_STARTED ||
            event->p2p_event_id == EVENT_P2P_GROUP_REMOVE ||
            event->p2p_event_id == EVENT_P2P_GC_AUTHED ||
            event->p2p_event_id == EVENT_P2P_GC_DEAUTHED) {
            app_wifi_status_notify(WIFI_IF_P2P, true);
        }
    }
#endif
}

static void app_wifi_status_event_subscribe(bool is_sub)
{
    uint32_t sub_events = 0;

    // STA mode
    sub_events = WIFI_USER_EVT_BIT(SCAN_DONE) | WIFI_USER_EVT_BIT(GOT_IP) |
                 WIFI_USER_EVT_BIT(DISCONNECTED);

    // SoftAP mode
#ifdef __AP_MODE__
    sub_events |= WIFI_USER_EVT_BIT(AP_ENABLED) | WIFI_USER_EVT_BIT(AP_DISABLED) |
                  WIFI_USER_EVT_BIT(AP_STA_CONNECTED) | WIFI_USER_EVT_BIT(AP_STA_DISCONNECTED);
#endif

    // P2P mode
#ifdef __P2P_MODE_SUPPORT__
    sub_events |= WIFI_USER_EVT_BIT(P2PMODE_EVENT);
#endif

    if (is_sub) {
        bwifi_reg_user_evt_handler(sub_events, app_wifi_user_evt_handler);
    } else {
        bwifi_unreg_user_evt_handler(sub_events, app_wifi_user_evt_handler);
    }
}

void app_wifi_status_init(void)
{
    app_wifi_status_event_subscribe(true);
}

void app_wifi_status_deinit(void)
{
    app_wifi_status_event_subscribe(false);
}
#else
void app_wifi_status_init(void) {}

void app_wifi_status_deinit(void) {}
#endif //WIFI_CONN
#endif //WIFI_BT_COEX_SUPPORT
