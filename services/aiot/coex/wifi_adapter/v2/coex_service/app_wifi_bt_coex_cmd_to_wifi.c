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
#include "bwifi_interface.h"
#ifdef __P2P_MODE_SUPPORT__
#include "bwifi_p2p_interface.h"
#endif
#ifdef BT_NATIVE_SUPPORT
#include "app_wifi_bt_coex.h"
#endif
#include "coex_service_main.h"
#include "coex_bt_def.h"

/************************private type defination****************************/


/************************private variable defination************************/
static uint32_t g_bt_stat = COEX_BT_STATUS_SHUTDOWN;

/****************************function defination****************************/
void app_bt_status_notify_handle(uint8_t *data, uint32_t len)
{
    uint32_t stat = *(uint32_t*)data;

    TRACE(0, "%s, wifi_bt_coex:bt stat=0x%x", __FUNCTION__, stat);
    if (g_bt_stat == stat) {
        return;
    }
    g_bt_stat = stat;
#if (WIFI_BT_COEX_VER == 1)
#ifndef WIFI_CONN
    bwifi_bt_state_notify(stat);
#else
    extern void mcu_send_bt_status_ind(uint32_t bt_status);
    mcu_send_bt_status_ind(stat);
#endif
#endif
}

#ifndef WIFI_CONN
// For simplicity, use Wi-Fi status as event value directly.
static int app_wifi_status_convert_to_event_id(int status)
{
    return status;
}
void app_wifi_status_notify_handle(uint8_t *data, uint32_t len)
{
    bool dump_win = false;
    struct app_wifi_status_cmd *event = (struct app_wifi_status_cmd *)data;
    int event_id = app_wifi_status_convert_to_event_id(event->status);

    TRACE(0, "app_wifi_status_notify_handle, type=%d, event_id=%d\n", event->type, event_id);
    if (event->type == WIFI_IF_STATION) {
        if (event_id == EVENT_STAMODE_GOT_IP ||
            event_id == EVENT_STAMODE_DISCONNECTED ||
            event_id == EVENT_STAMODE_SCAN_DONE) {
            dump_win = true;
        }
    } else if (event->type == WIFI_IF_SOFTAP) {
        dump_win = true;
#ifdef __P2P_MODE_SUPPORT__
    } else if (event->type == WIFI_IF_P2P) {
        if (event_id == EVENT_P2P_GOTIP ||
            event_id == EVENT_P2P_DISCONNECT ||
            event_id == EVENT_P2P_GROUP_STARTED ||
            event_id == EVENT_P2P_GROUP_REMOVE ||
            event_id == EVENT_P2P_GC_AUTHED ||
            event_id == EVENT_P2P_GC_DEAUTHED) {
            dump_win = true;
        }
#endif
    }

    if (dump_win) {
        bwifi_dump_coex_win_stats();
    }

    return;
}


void app_bt_coex_param_reconfig(void)
{
    TRACE(0, "%s, bt_stat: %x\n", __func__, g_bt_stat);
    bwifi_bt_state_notify(g_bt_stat);
}
#else
void app_bt_coex_param_reconfig(void){}
void app_wifi_status_notify_handle(uint8_t *data, uint32_t len){}
#endif
#endif
