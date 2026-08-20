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

#if !defined(__COEX_MODE_FDD__) || defined(__COEX_MODE_HYBRID__)
/*****************************header include********************************/
#include "app_wifi_bt_time_slot_thread.h"
#include "app_wifi_bt_time_slot_process.h"
#include "hal_trace.h"

/************************private type defination****************************/
typedef struct {
    APP_WIFI_BT_TS_E type;
    app_wifi_bt_ts_cb_t cb;
} app_wifi_bt_ts_register_t;

/************************private variable defination************************/
static int8_t g_a2dp_state = APP_BT_STOP;
static int8_t g_mesh_state = APP_MESH_NONE;
static int8_t g_enter_epta_soft_flag = 0;

/* copy it from bwifi_hal.h */
enum
{
    NOTIFY_BT_STATE_INACTIVE                  = 0,
    NOTIFY_BT_STATE_ACTIVE                    = 1,
    NOTIFY_BT_STATE_A2DP                      = 2,
    NOTIFY_BT_STATE_SCO                       = 3,
    NOTIFY_BT_STATE_MAX,
};

static int32_t g_wifi_bt_ts[2][4][3] = {
    {{60000,40000,0},{50000,50000,0},{20000,80000,0},{60000,40000,0}},
    {{20000,80000,0},{20000,80000,0},{20000,80000,0},{20000,80000,0}},
};

extern void bwifi_bt_state_notify(int state);
extern void bwifi_set_epta_param(int wifi_dur, int bt_dur, int mode);

/****************************function defination****************************/
void app_notify_bt_state(void)
{
    TRACE(0, "app_notify_bt_state %d %d", g_a2dp_state, g_mesh_state);
    if((g_a2dp_state == 0) && (g_mesh_state == 1))
        bwifi_bt_state_notify(NOTIFY_BT_STATE_ACTIVE);
    else if(g_a2dp_state == 1)
        bwifi_bt_state_notify(NOTIFY_BT_STATE_A2DP);
    else
        bwifi_bt_state_notify(NOTIFY_BT_STATE_INACTIVE);
}

void app_a2dp_sco_state_stop(uint8_t *data, uint32_t len)
{
    int32_t wifi_dur, bt_dur, mode;
    if (g_a2dp_state != APP_BT_STOP)
    {
        g_a2dp_state = APP_BT_STOP;
        wifi_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][0];
        bt_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][1];
        mode = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][2];
        bwifi_set_epta_param(wifi_dur, bt_dur, mode);
    }
    else
    {
        TRACE(1,"%s don't need to change epta",__func__);
    }

    app_notify_bt_state();
}

void app_a2dp_sco_state_start(uint8_t *data, uint32_t len)
{
    int32_t wifi_dur, bt_dur, mode;
    if (g_a2dp_state != APP_BT_START)
    {
        g_a2dp_state = APP_BT_START;
        wifi_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][0];
        bt_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][1];
        mode = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][2];
        bwifi_set_epta_param(wifi_dur, bt_dur, mode);
    }
    else
    {
        TRACE(1,"%s don't need to change epta",__func__);
    }

    app_notify_bt_state();
}

void app_mesh_state_none(uint8_t *data, uint32_t len)
{
    int32_t wifi_dur, bt_dur, mode;
    if (g_mesh_state != APP_MESH_NONE)
    {
        g_mesh_state = APP_MESH_NONE;
        wifi_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][0];
        bt_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][1];
        mode = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][2];
        bwifi_set_epta_param(wifi_dur, bt_dur, mode);
    }
    else
    {
        TRACE(1,"%s don't need to change epta",__func__);
    }
    g_enter_epta_soft_flag = 1;

    app_notify_bt_state();
}

void app_mesh_state_idle(uint8_t *data, uint32_t len)
{
    int32_t wifi_dur, bt_dur, mode;
    if (g_mesh_state != APP_MESH_IDLE)
    {
        g_mesh_state = APP_MESH_IDLE;
        wifi_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][0];
        bt_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][1];
        mode = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][2];
        bwifi_set_epta_param(wifi_dur, bt_dur, mode);
    }
    else
    {
        TRACE(1,"%s don't need to change epta",__func__);
    }
    g_enter_epta_soft_flag = 1;

    app_notify_bt_state();
}

void app_mesh_state_busy(uint8_t *data, uint32_t len)
{
    int32_t wifi_dur, bt_dur, mode;
    if (g_mesh_state != APP_MESH_BUSY)
    {
        g_mesh_state = APP_MESH_BUSY;
        wifi_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][0];
        bt_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][1];
        mode = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][2];
        bwifi_set_epta_param(wifi_dur, bt_dur, mode);
    }
    else
    {
        TRACE(1,"%s don't need to change epta",__func__);
    }
    g_enter_epta_soft_flag = 1;

    app_notify_bt_state();
}

void app_bt_scan_enable(uint8_t *data, uint32_t len)
{
    int32_t wifi_dur, bt_dur, mode;
    if (!g_enter_epta_soft_flag)
    {
        g_mesh_state = APP_BT_ENABLE;
        wifi_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][0];
        bt_dur = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][1];
        mode = g_wifi_bt_ts[g_a2dp_state][g_mesh_state - APP_MESH_NONE][2];
        bwifi_set_epta_param(wifi_dur, bt_dur, mode);
    }
}

app_wifi_bt_ts_register_t g_app_wifi_bt_ts_callback[] = {
    {APP_BT_STOP, app_a2dp_sco_state_stop},
    {APP_BT_START, app_a2dp_sco_state_start},
    {APP_MESH_NONE, app_mesh_state_none},
    {APP_MESH_IDLE, app_mesh_state_idle},
    {APP_MESH_BUSY, app_mesh_state_busy},
    {APP_BT_ENABLE, app_bt_scan_enable},
};

void app_wifi_bt_ts_init(void)
{
    for(int i = 0; i < sizeof(g_app_wifi_bt_ts_callback)/sizeof(app_wifi_bt_ts_register_t); i++)
    {
        app_wifi_bt_ts_cb_register(g_app_wifi_bt_ts_callback[i].type, g_app_wifi_bt_ts_callback[i].cb);
    }
}
#endif

