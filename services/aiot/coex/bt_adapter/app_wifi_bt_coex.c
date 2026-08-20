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
#ifdef BT_NATIVE_SUPPORT


#include <stdio.h>
// #include <stdarg.h>
// #include "plat_types.h"
// #include "string.h"
#include "stdlib.h"
#include "hal_trace.h"
#include "app_bt_coex_adapter.h"
#include "app_wifi_bt_coex_service_thread.h"
#include "app_wifi_bt_coex_service_process.h"
#include "app_wifi_bt_coex.h"

/************************private variable defination************************/
enum WIFI_BT_BLE_BUSINESS
{
    BT_COEX_IDLE                   = 0, // bt idle state
    BT_COEX_A2DP_START             = 1, // bt a2dp start
    BT_COEX_SCO_START              = 2, // bt sco start
    BT_COEX_RECONNECT_START        = 3, // bt reconnect decice
    BT_COEX_TYPE_MAX,
};

struct coex_request_t {
    uint8_t   user;
    uint8_t   percent;
    bool      enable;
    bool      use_default;
};

void wifi_bt_coex_get_sink_status(uint8_t *data)
{
    app_bt_coex_adapter_get_sink_status(data);
}

#if defined(BT_SOURCE)
void wifi_bt_coex_get_source_status(uint8_t *data)
{
    app_bt_coex_adapter_get_src_status(data);
}
#endif

#ifdef __IAG_BLE_INCLUDE__
void wifi_ble_coex_get_le_status(uint8_t *data)
{
    app_ble_coex_get_status(data);
}
#endif

void wifi_bt_coex_get_ibrt_status(uint8_t *data)
{
    app_bt_coex_adapter_get_ibrt_status(data);
}

void wifi_bt_coex_get_page_state(uint8_t *data)
{
    app_bt_coex_adapter_get_page_state(data);
}

#ifdef BT_NATIVE_SUPPORT
const char bt_event[11][18] = {
    "ACL_CONNECTE_REQ",
    "ACL_CONNECTED",
    "ACL_DISCONNECTED",
    "MODE_CHANGE",
    "ACCESSIBLE_CHANGE",
    "A2DP_STREAMING",
    "SCO_AUDIO_CHANGE",
    "HFP_CALL_CHANGE",
    "LINK_CONNECTED",
    "ADV_CHANGE",
    "SCAN_CHANGE",
};
#endif

const char bt_conn_stat[COEX_BT_STATUS_MAX][18] = {
    "SHUTDOWN",
    "DISCONNECTED",
    "CONNECTING",
    "CONNECTED_SNIFF",
    "CONNECTED",
};

const char bt_scan_stat[COEX_BT_SCAN_MAX][18] = {
    "BOTHSCAN_DISABLE",
    "BOTHSCAN_ENABLE",
    "PSCAN_ENABLE",
    "ISCAN_ENABLE",
};

const char bt_audio_stat[COEX_BT_AUDIO_MAX][18] = {
    "AUDIO_NONE",
    "AUDIO_A2DP",
    "AUDIO_SCO",
};

const char ble_conn_stat[COEX_LE_MAX][18] = {
    "LE_DISCONNECTED",
    "LE_CONNECTED",
};

const char ble_adv_stat[COEX_LE_ADV_MAX][18] = {
    "LE_ADV_STOP",
    "LE_ADV_START",
};

const char ble_scan_stat[COEX_LE_SCAN_MAX][18] = {
    "LE_SCAN_STOP",
    "LE_SCAN_START",
};

/*
* coex_cmd.data[2]:bt sink links overall status
* bit 0-1:BT_COEX_EVENT_ACCESSIBLE_CHANGE,        00：Non-discoverable or connectable
*                                                 10：Connectable but not discoverable
*                                                 11：General discoverable and connectable
* bit 2-3:                                        bt sink link connected num
* bit 4:BT_COEX_EVENT_MODE_CHANGE,                1：Indicates that there is a link in active mode
*                                                 0：No links in active mode
* bit 5:BT_COEX_EVENT_A2DP_STREAMING_CHANGE,      1：Indicates that there is a link playing music
*                                                 0：No links playing music
* bit 6:BT_COEX_EVENT_HFP_CALL_CHANGE,            1：Indicates that there is a link on the call
*                                                 0：No link call (with call sound, the bin may not be on the Bluetooth end)
* bit 7:BT_COEX_EVENT_SCO_AUDIO_CHANGE,           1：Indicates that a link has established a SCO call
*                                                 0：No sco link calls
* coex_cmd.data[3]:bt src links overall status,Same as data[2]
* coex_cmd.data[4]:ble status
* bit 0:BLE_COEX_EVENT_LINK_CONNECTED           1：Has links connected
*                                               0：No links connected
* bit 1:BLE_COEX_EVENT_ADV_CHANGE               0:adv stop   1:adv start
* bit 2:BLE_COEX_EVENT_SCAN_CHANGE              0:scan stop  1:scan start
* bit 3-7:reserve
*
* coex_cmd.data[5]:ibrt status
* bit 0-1:BT_COEX_EVENT_IBRT_LINK_CONNECTED     ibrt link connected num, may same as bt link
* bit 2-7:reserve
*/
uint8_t wifi_bt_coex_get_percent_duration(void)
{
    return 0xff;
}

static uint32_t bt_sink_src_get_conn_status(uint8_t data[8])
{
    uint32_t ret, snk_src_data, ble_data;
    uint8_t value = 0;

    snk_src_data = data[2] | data[3];
    ble_data = data[4];

    if (snk_src_data & (3 << 2))
    {
        /* has BT connected*/
        ret = COEX_BT_STATUS_CONNECTED;
        /* check is a link in active mode ? */
        /* TODO: BT connected and no link in active mode should set CONNECTED_SNIFF,
         *       but CONNECTED_SNIFF_TIME = 0 in coex_bt_state.c, which cause
         *       BT connect fail
         */
        // if (!(snk_src_data & (1 << 4)))
        //     ret = COEX_BT_STATUS_CONNECTED_SNIFF;

        /* In hfp status, set connecting */
        if (snk_src_data & (1 << 6))
            ret = COEX_BT_STATUS_CONNECTING;
    }
    else
    {
        /* no BT connection */
        ret = COEX_BT_STATUS_DISCONNECTED;
        /* check BT is discoverable or connectable ? */
        if (snk_src_data & (3 << 0))
        {
            ret = COEX_BT_STATUS_CONNECTING;
        }
        else
        {
            /* check BLE connected or in adv、scan ? */
            value = (ble_data & (1 << 0)) + (ble_data & (1 << 1)) + (ble_data & (1 << 2));
            if (value == 0)
                /* Satisfying following conditions, set bt shutdown
                * 1. No any bt/ble connection
                * 2. BT is not discoverable and connectable
                * 3. BLE is not in adv, scan state
                */
                ret = COEX_BT_STATUS_SHUTDOWN;
        }
    }

    return ret;
}

static uint32_t bt_sink_src_get_audio_status(uint8_t data[8])
{
    uint32_t ret, snk_src_data;

    snk_src_data = data[2] | data[3];

    if (snk_src_data & (3 << 2)) {
        /* BT connected, check audio business */
        if (snk_src_data & (1 << 7))
            ret = COEX_BT_AUDIO_SCO;
        else if (snk_src_data & (1 << 6))
            ret = COEX_BT_AUDIO_SCO;
        else if (snk_src_data & (1 << 5))
            ret = COEX_BT_AUDIO_A2DP;
        else
            ret = COEX_BT_AUDIO_NONE;
    } else {
        /* no BT connected, set audio business none */
        ret = COEX_BT_AUDIO_NONE;
    }

    return ret;
}

static uint32_t bt_sink_src_get_scan_status(uint8_t data[8])
{
    uint32_t ret, snk_src_data, access_stat;

    snk_src_data = data[2] | data[3];

    access_stat = snk_src_data & (3 << 0);
    if (access_stat == 0x03)
        ret = COEX_BT_BOTHSCAN_ENABLE;
    else if (access_stat == 0x02)
        ret = COEX_BT_PSCAN_ENABLE;
    else if (access_stat == 0x01)
        ret = COEX_BT_ISCAN_ENABLE;
    else
        ret = COEX_BT_BOTHSCAN_DISABLE;

    return ret;
}

uint32_t bt_sink_src_status_handler(uint8_t data[8])
{
    uint32_t conn_stat = 0, scan_stat = 0, audio_stat = 0;
    uint32_t val = 0;

    conn_stat = bt_sink_src_get_conn_status(data);

    audio_stat = bt_sink_src_get_audio_status(data);
    
    scan_stat = bt_sink_src_get_scan_status(data);

    TRACE(0, "sink_src stat, conn: %s, audio: %s, scan: %s\n", bt_conn_stat[conn_stat], bt_audio_stat[audio_stat], bt_scan_stat[scan_stat]);

    val |= (conn_stat << BT_REQUEST_STATUS_SHIFT) | 
           (audio_stat << BT_REQUEST_AUDIO_SHIFT) | 
           (scan_stat << BT_REQUEST_SCAN_SHIFT);

    return val;
}

uint32_t bt_ble_status_handler(uint8_t data[8])
{
    uint32_t val = 0, conn_stat, adv_stat, scan_stat;

    if (data[4] & (1 << 0))
        conn_stat = COEX_LE_CONNECTED;
    else
        conn_stat = COEX_LE_DISCONNECTED;

    if (data[4] & (1 << 1))
        adv_stat = COEX_LE_ADV_START;
    else
        adv_stat = COEX_LE_ADV_STOP;

    if (data[4] & (1 << 2))
        scan_stat = COEX_LE_SCAN_START;
    else
        scan_stat = COEX_LE_SCAN_STOP;

    TRACE(0, "ble stat, conn: %s, adv: %s, scan: %s\n", ble_conn_stat[conn_stat], ble_adv_stat[adv_stat], ble_scan_stat[scan_stat]);

    val |= (conn_stat << BT_REQUEST_LE_STATUS_SHIFT) | 
           (adv_stat << BT_REQUEST_LE_ADV_SHIFT) | 
           (scan_stat << BT_REQUEST_LE_SCAN_SHIFT);

    return val;
}

uint32_t app_wifi_bt_convert_bt_stat(uint8_t evt_type, uint8_t data[8])
{
    int snk_src_stat = 0, ble_stat = 0, ret_stat = 0;

    // match BT sink/src stat
    snk_src_stat = bt_sink_src_status_handler(data);

    // match BLE stat
    ble_stat = bt_ble_status_handler(data);

    ret_stat = snk_src_stat | ble_stat;

    if (data[4] & (1 << 4))
        ret_stat |= (COEX_BT_STATUS_DISCONNECTED << BT_REQUEST_STATUS_SHIFT);

    return ret_stat;
}

void wifi_bt_coex_ts_request(uint8_t type, uint8_t data, bool is_src)
{
    uint8_t current_percent = wifi_bt_coex_get_percent_duration();
    struct app_bt_coex_cmd_info coex_cmd = {0};
    uint32_t bt_stat;

    if (current_percent == 0xff)
    {
        coex_cmd.use_config_duration = false;
    }
    else
    {
        coex_cmd.use_config_duration = true;
        coex_cmd.data[0] = 100 - current_percent;
        coex_cmd.data[1] = current_percent;
    }
    coex_cmd.coex_cmd_id = APP_COEX_CMD_DURATION;
    coex_cmd.bt_cmd_id = APP_BT_COEX_INVLID;
    coex_cmd.type = type;
    coex_cmd.len = sizeof(struct app_bt_coex_cmd_info);

    TRACE(0, "wifi_bt_coex:request type %d data %d is source link=%d", type, data, is_src);
#ifndef BLE_ONLY_ENABLED
    wifi_bt_coex_get_sink_status(&coex_cmd.data[2]);
#if defined(BT_SOURCE)
    wifi_bt_coex_get_source_status(&coex_cmd.data[3]);
#endif
#endif
#ifdef __IAG_BLE_INCLUDE__
    wifi_ble_coex_get_le_status(&coex_cmd.data[4]);
#endif
#ifndef BLE_ONLY_ENABLED
    wifi_bt_coex_get_ibrt_status(&coex_cmd.data[5]);
    wifi_bt_coex_get_page_state(&coex_cmd.data[6]);
#endif
    TRACE(0, "wifi_bt_coex:curr_sink=%d curr_src=%d curr_le=%d type=%d", coex_cmd.data[2], coex_cmd.data[3], coex_cmd.data[4], type);
    bt_stat = app_wifi_bt_convert_bt_stat(coex_cmd.type, coex_cmd.data);
    app_wifi_bt_ts_request(APP_BT_STATUS_NOTIFY_CMD, (uint8_t *)&bt_stat, sizeof(uint32_t));
}

void wifi_bt_coex_init(void)
{
#ifndef BLE_ONLY_ENABLED
    app_bt_coex_adapter_init();
    #if defined(BT_SOURCE)
    app_bt_src_coex_adapter_init();
    #endif
#endif
    #ifdef __IAG_BLE_INCLUDE__
    app_ble_coex_adapter_init();
    #endif
}

void wifi_bt_coex_deinit(void)
{
    //to do, when bt close, this function needs to be called accordingly
    return;
}
#endif
