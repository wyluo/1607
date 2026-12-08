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

#include "bwifi_interface.h"
#include "bwifi_interface_v2_i.h"
#include "net_debug.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "hal_timer.h"
#include "net_misc.h"
#include "net_system.h"
#if LWIP_ETHERNETIF
#include "bwifi_lwip.h"
#endif
#include "bwifi_mgmt.h"
#ifdef __WIFI_NVR_SUPPORT__
#include "nvrecord_wifi.h"
#endif
#ifdef WIFI_BT_COEX_SERVICE
#include "coex_service_main.h"
#endif
#ifdef __AIOT_NET_DEBUG__
#include "wifi_linkinfo.h"
#endif
#include "bwifi_rxf.h"
#ifdef __AWARE_MODE_SUPPORT__
#include "bwifi_nan_interface.h"
#endif
#include "net_link_mgr.h"

#ifndef WIFI_CONNECT_RETRIES
#define WIFI_CONNECT_RETRIES   1
#endif

#ifndef WIFI_RECONNECT_RETRIES
#define WIFI_RECONNECT_RETRIES 100
#endif

#ifndef BWIFI_RECONN_TASK_SZ
#define BWIFI_RECONN_TASK_SZ (2*1024)
#endif

#ifndef BWIFI_EVENT_TASK_SZ
#define BWIFI_EVENT_TASK_SZ  (4*1024)
#endif
#define BWIFI_EVENT_QUEUE_SIZE 12

static osThreadId_t g_wifi_event_bh_thread_id = NULL;
static struct net_link_mgr g_wifi_event_link_mgr = NET_LINK_MGR_CLOSED_INITIALIZER;
static osMessageQueueId_t g_wifi_event_queue = NULL;
static bool g_net_inited = false;

static osMutexId_t g_init_mutex = NULL;
static const osMutexAttr_t g_init_mutex_attr = {
    "wifi_init_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

static user_evt_handler_t user_evt_cb[WIFI_USER_EVT_MAX][WIFI_USER_EVT_SUBSCRIBER_CNT];

static bool g_auto_connect[2];
#define AUTO_CONNECT_CFG(intf)  g_auto_connect[((intf) == WIFI_IF_STATION) ? 0 : 1]

static uint32_t g_wifi_connect_timeout = 20000;
static bool g_reconnect_thread_running = false;
static uint8_t g_wifi_reconnect_retries = WIFI_RECONNECT_RETRIES;
static struct bwifi_network_config g_last_network;

static int _bwifi_connect(BWIFI_INTF_TYPE_T iftype);
static int _bwifi_reset(int type);
static void _bwifi_stop_auto_reconnect(void);


/********************************************************************************
 * Get status command
 *******************************************************************************/

BWIFI_STATUS_T bwifi_get_current_status(void)
{
    int ret;
    BWIFI_STATUS_T current_status = BWIFI_STATUS_INVALID;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_GET_STATUS, BWIFI_REQ_CUR_STATUS, &iftype, &current_status);
    if (ret)
        TRACE(0, "%s, error: %d", __func__, ret);

    return current_status;
}

BWIFI_SOFTAP_STATUS_T bwifi_softap_get_current_status(void)
{
    int ret;
    BWIFI_SOFTAP_STATUS_T softap_status = BWIFI_SOFTAP_STATUS_INVALID;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_SOFTAP;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_GET_STATUS, BWIFI_REQ_CUR_STATUS, &iftype, &softap_status);
    if (ret)
        TRACE(0, "%s, error: %d", __func__, ret);

    return softap_status;
}

BWIFI_CONNECT_INTER_STATE bwifi_get_sta_connect_state(BWIFI_INTF_TYPE_T iftype)
{
    int ret;
    BWIFI_CONNECT_INTER_STATE conn_state = INTER_STATE_INVALID;

    if (!STA_CHECK_INTF(iftype))
        return INTER_STATE_INVALID;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_GET_STATUS, BWIFI_REQ_STA_CONN_STATE, &iftype, &conn_state);
    if (ret)
        TRACE(0, "%s, error: %d", __func__, ret);

    return conn_state;
}


/********************************************************************************
 * Network command
 *******************************************************************************/

int bwifi_sta_add_network(BWIFI_INTF_TYPE_T iftype, struct bwifi_network_config *config)
{
    int ret;

    if (!STA_CHECK_INTF(iftype) || !config)
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_NETWORK, BWIFI_REQ_NETWORK_ADD,
                              &BWIFI_ARGS(&iftype, config), NULL);
    if (ret)
        return ret;

    /*
     * Save the network config to local, in case that SSIDs stored in supplicant
     * have been flushed after wifi reset, use this cache to do reconnect.
     */
    if (iftype == WIFI_IF_STATION)
        g_last_network = *config;

    return BWIFI_R_OK;
}

int bwifi_add_network(struct bwifi_network_config *config)
{
    return bwifi_sta_add_network(WIFI_IF_STATION, config);
}

int bwifi_sta_modify_network(BWIFI_INTF_TYPE_T iftype, struct bwifi_config_item *item)
{
    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_NETWORK, BWIFI_REQ_NETWORK_MOD,
                               &BWIFI_ARGS(&iftype, item), NULL);
}

int bwifi_modify_network(struct bwifi_config_item *item)
{
    return bwifi_sta_modify_network(WIFI_IF_STATION, item);
}

int bwifi_get_configured_networks(struct bwifi_network_info *network, int count)
{
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    if ((count < 0) || (count > 0 && network == NULL))
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_NETWORK, BWIFI_REQ_NETWORK_GET,
                               &BWIFI_ARGS(&iftype, network, &count), NULL);
}

int bwifi_sta_del_network(BWIFI_INTF_TYPE_T iftype, struct bwifi_network_config *config)
{
    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_NETWORK, BWIFI_REQ_NETWORK_DEL,
                               &BWIFI_ARGS(&iftype, config), NULL);
}

int bwifi_del_network(struct bwifi_network_config *config)
{
    return bwifi_sta_del_network(WIFI_IF_STATION, config);
}

static int _bwifi_enable_network(BWIFI_INTF_TYPE_T iftype, int nid)
{
    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_NETWORK, BWIFI_REQ_NETWORK_ENABLE,
                               &BWIFI_ARGS(&iftype, &nid), NULL);
}

static int _bwifi_conn_config_network(BWIFI_INTF_TYPE_T iftype,
                                      struct bwifi_network_config *config)
{
    int ret;

    if (!config)
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_NETWORK, BWIFI_REQ_NETWORK_CONN_CFG,
                              &BWIFI_ARGS(&iftype, config), NULL);
    if (ret)
        return ret;

    /*
     * Save the network config to local, in case that SSIDs stored in supplicant
     * have been flushed after wifi reset, use this cache to do reconnect.
     */
    if (iftype == WIFI_IF_STATION)
        g_last_network = *config;

    return BWIFI_R_OK;
}


/********************************************************************************
 * Scan command
 *******************************************************************************/

int bwifi_sta_scan(BWIFI_INTF_TYPE_T iftype, struct bwifi_scan_config *scan_config)
{
/* Maximum probe requests sent out on each channel */
#define MAX_PROBE_REQ_NUM  5
/* Minimum channel dwell time */
#define MIN_CH_DWELL_TIME  30

    int ret = 0;
    int scan_result = 0;

    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    if (scan_config) {
        if (scan_config->passive && scan_config->ssids)
            return BWIFI_R_INVALID_ARG;

        if ((scan_config->max_probes > MAX_PROBE_REQ_NUM) ||
            (scan_config->max_probes <= 1 && scan_config->probe_interval_ms) ||
            (scan_config->max_probes > 1 && scan_config->probe_interval_ms == 0))
            return BWIFI_R_INVALID_ARG;

        if (scan_config->duration_ms) {
            if ((scan_config->duration_ms < MIN_CH_DWELL_TIME) ||
                (scan_config->max_probes * scan_config->probe_interval_ms > scan_config->duration_ms)) {
                return BWIFI_R_INVALID_ARG;
            }
        } else if (scan_config->max_probes * scan_config->probe_interval_ms > 100) {
            return BWIFI_R_INVALID_ARG;
        }
    }

    /* Terminate reconnect thread when start a new scan request */
    if (g_reconnect_thread_running)
        _bwifi_stop_auto_reconnect();

    ret = bwifi_mgmt_send_req_wait(BWIFI_REQ_SCAN, BWIFI_REQ_SCAN_SCAN,
                                   &BWIFI_ARGS(&iftype, scan_config),
                                   NULL,
                                   BIT(EVENT_STAMODE_SCAN_DONE),
                                   bwifi_mgmt_scan_event_handler,
                                   &scan_result,
                                   osWaitForever);
    if (ret) {
        TRACE(0, "%s fail", __func__);
        return ret;
    }

    TRACE(0, "%sscan complete, scan result: %d\n", BWIFI_STA_STR(iftype), scan_result);

    return scan_result ? scan_result : BWIFI_R_SCAN_NO_AP_FOUND;
}

int bwifi_scan(void)
{
    return bwifi_sta_scan(WIFI_IF_STATION, NULL);
}

int bwifi_config_scan(struct bwifi_scan_config *scan_config)
{
    return bwifi_sta_scan(WIFI_IF_STATION, scan_config);
}

int bwifi_sta_get_scan_result(BWIFI_INTF_TYPE_T iftype,
                              struct bwifi_bss_info *result, int count)
{
    int ret = 0;

    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    if (result == NULL)
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_SCAN, BWIFI_REQ_SCAN_GET_RESULT,
                              &BWIFI_ARGS(&iftype, &count), result);
#ifdef WIFI_SCAN_DUMP
    if (ret > 0) {
        int i;
        struct bwifi_bss_info * bss;
        bss = result;
        for (i = 0; i < ret; i++) {
            TRACE(0, "%sscan result%d:(ch:%d, secu:%d, \"%s\", %d, \""TR_MACSTR"\")\n",
                  BWIFI_STA_STR(iftype), i,
                  bss->channel, bss->security_type,
                  TR_SSID(bss->ssid, bss->ssid_len),
                  bss->rssi, TR_MAC2STR(bss->bssid));
            bss++;
            osDelay(1);
        }
    }
#endif

    return ret;
}

int bwifi_get_scan_result(struct bwifi_bss_info *result, int count)
{
    return bwifi_sta_get_scan_result(WIFI_IF_STATION, result, count);
}

void bwifi_sta_flush_scan_result(BWIFI_INTF_TYPE_T iftype)
{
    if (!STA_CHECK_INTF(iftype))
        return;

    bwifi_mgmt_send_req(BWIFI_REQ_SCAN, BWIFI_REQ_SCAN_FLUSH_RESULT, &iftype, NULL);
}

void bwifi_flush_scan_result(void)
{
    bwifi_sta_flush_scan_result(WIFI_IF_STATION);
}

static int _bwifi_abort_scan(BWIFI_INTF_TYPE_T iftype)
{
    int ret;
    bool cmd_start_scanning = false;

    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req_wait(BWIFI_REQ_SCAN, BWIFI_REQ_SCAN_ABORT,
                                   &iftype,
                                   &cmd_start_scanning,
                                   BIT(EVENT_STAMODE_SCAN_DONE),
                                   bwifi_mgmt_abort_scan_event_handler,
                                   NULL,
                                   osWaitForever);
    if (ret) {
        if (cmd_start_scanning)
            TRACE(0, "%s fail", __func__);
        else
            ret = 0;

        return ret;
    }

    return 0;
}

#ifdef WIFI_SCHED_SCAN
int bwifi_set_sched_scan(BWIFI_INTF_TYPE_T type, bool start, const char *plans)
{
    if (!STA_CHECK_INTF(type))
        return BWIFI_R_INVALID_ARG;

    if (start) {
        int plans_len;

        /* Starting requires a valid, non-empty plans string */
        if (!plans)
            return BWIFI_R_INVALID_ARG;

        /* strnlen bounds the scan to keep a non-NUL-terminated input
         * (e.g. a fixed-size array slice) safe; reject empty (invalid
         * plans) and overlong (no room for the NUL terminator) ones. */
        plans_len = strnlen(plans, BWIFI_SCHED_SCAN_PLANS_STRING_MAX_SIZE);
        if (plans_len == 0 || plans_len >= BWIFI_SCHED_SCAN_PLANS_STRING_MAX_SIZE)
            return BWIFI_R_INVALID_ARG;
    }

    return bwifi_mgmt_send_req(BWIFI_REQ_SCAN, BWIFI_REQ_SCAN_SET_SCHED_SCAN,
                               &BWIFI_ARGS(&type, &start, (void *)plans), NULL);
}
#endif /* WIFI_SCHED_SCAN */

/********************************************************************************
 * Connection command
 *******************************************************************************/

static void wifi_reconnect_thread(void *arg)
{
    int ret = -1, retry = 0, count = 0;
    bool try_other_networks = true;
    int last_network_retries = 10;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    /* Try to reconnect to last network at least 10 times, then we can
     * enable all saved networks for reconnection, this is a better
     * experience for roaming scenario.
     * If the total retry count (g_wifi_reconnect_retries) is already
     * insufficient (<= 10), only reserve the last attempt for other
     * networks. If the total retry count is 1, no need to consider others.
     */
    if (g_wifi_reconnect_retries > 1 && g_wifi_reconnect_retries <= 10)
        last_network_retries = g_wifi_reconnect_retries - 1;

    g_reconnect_thread_running = true;

    while (AUTO_CONNECT_CFG(iftype) && (retry < g_wifi_reconnect_retries)) {
        count = bwifi_get_configured_networks(NULL, 0);
        if (count <= 0) {
            TRACE(0, "No saved network config, add last connected network for reconnection\n");
            try_other_networks = false;
            ret = bwifi_mgmt_send_req(BWIFI_REQ_NETWORK, BWIFI_REQ_NETWORK_ADD,
                                      &BWIFI_ARGS(&iftype, &g_last_network), NULL);
            if (ret >= 0) {
                ret = _bwifi_connect(iftype);
                if (ret == BWIFI_R_OK)
                    break;
            } else {
                TRACE(0, "Add last network config failed, retry later\n");
            }
        } else {
            if ((retry >= last_network_retries) && try_other_networks) {
                /* Allow all network configs for reconnection */
                ret = _bwifi_enable_network(iftype, -1);
                if (!ret)
                    try_other_networks = false;
            }
            ret = _bwifi_connect(iftype);
            if (ret == BWIFI_R_OK)
                break;
        }

        retry++;
        osDelay(1000);
    }

    if (ret == BWIFI_R_OK)
        TRACE(0, "wifi reconnect success\n");
    else
        TRACE(0, "wifi reconnect fail\n");

    g_reconnect_thread_running = false;
    osThreadExit();
}

static osThreadId_t wifi_reconn_thread_create(void)
{
    osThreadId_t thread_id = NULL;
    osThreadAttr_t attr = {
        .name = "wifi_reconnect",
        .stack_size = BWIFI_RECONN_TASK_SZ,
        .priority = osPriorityNormal,
    };

    thread_id = osThreadNew(wifi_reconnect_thread, NULL, &attr);
    if (thread_id == NULL) {
        TRACE(0, "%s, create %s fail\n", __func__, attr.name);
        return NULL;
    }

    return thread_id;
}

static int _bwifi_disconnect(BWIFI_INTF_TYPE_T iftype)
{
    int ret;
    bool disconned = false;

    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req_wait(BWIFI_REQ_CONN, BWIFI_REQ_CONN_DISCONNECT,
                                   &iftype,
                                   NULL,
                                   BIT(EVENT_STAMODE_DISCONNECTED),
                                   bwifi_mgmt_disconnect_event_handler,
                                   &disconned,
                                   osWaitForever);
    if (ret) {
        TRACE(0, "%s fail", __func__);
        return ret;
    }

    TRACE(0, "%sdisconnect %s\n", BWIFI_STA_STR(iftype), disconned ? "success" : "fail");

    return disconned ? BWIFI_R_OK : BWIFI_R_DISC_FAIL;
}

static void _bwifi_stop_auto_reconnect(void)
{
    AUTO_CONNECT_CFG(WIFI_IF_STATION) = false;

    _bwifi_disconnect(WIFI_IF_STATION);

    while (g_reconnect_thread_running)
        osDelay(10);
}

static int __bwifi_connect(BWIFI_INTF_TYPE_T iftype)
{
    int ret;
    bool connect_success = false;
    uint32_t wait_evts = BIT(EVENT_STAMODE_DISCONNECTED);

#if LWIP_SUPPORT
    wait_evts |= BIT(EVENT_STAMODE_GOT_IP);
#else
    wait_evts |= BIT(EVENT_STAMODE_CONNECTED);
#endif

    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    /*
     * Wait g_wifi_connect_timeout(default 20s) sec for connection complete.
     * The timeout value is considered to be larger than
     * one scan (~4.5s) + association (reserve 0.5s for WPA2) + 4way authentication timeout (10s) +
     * one more connection retry,
     * so that we can cover the case that two networks with the same SSID but different
     * passwords in the vicinity, to add one into blacklist after authentication timeout
     * and make another one can be selected on next retry.
     * Notice that WPA3 connection will get failed early in auth stage and directly return
     * assoc reject in such case.
     */
    ret = bwifi_mgmt_send_req_wait(BWIFI_REQ_CONN, BWIFI_REQ_CONN_CONNECT,
                                   &iftype,
                                   NULL,
                                   wait_evts,
                                   bwifi_mgmt_connect_event_handler,
                                   &connect_success,
                                   g_wifi_connect_timeout);
    if (ret && (ret != BWIFI_R_SEMA_FAIL)) {
        TRACE(0, "%s fail", __func__);
        return ret;
    }

    /* Connection timeout, interrupt the ongoing connection */
    if (ret == BWIFI_R_SEMA_FAIL) {
        if (bwifi_get_sta_connect_state(iftype) == INTER_STATE_SCANNING)
            ret = BWIFI_R_NO_SUITABLE_NETWORK;

        _bwifi_disconnect(iftype);
    }

    if (ret != BWIFI_R_NO_SUITABLE_NETWORK)
        ret = connect_success ? BWIFI_R_OK : BWIFI_R_CONN_FAIL;

    TRACE(0, "%sconnect %s\n", BWIFI_STA_STR(iftype), (ret == BWIFI_R_OK) ? "success" : "fail");

    return ret;
}

static int _bwifi_connect(BWIFI_INTF_TYPE_T iftype)
{
    int ret;

    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);

#ifndef WIFI_CONNECT_WITHOUT_SCAN
    /*
     * Generally, we should do scan first before trying to connect,
     * but this step can be skipped under below conditions:
     * 1. Upper layer user will call bwifi_scan (or bwifi_config_scan)
     *    before attempt to connect, and do not expect a redundant
     *    scan procedure in bwifi_connect interface;
     * 2. wpa_supplicant will schedule scan request internally if no
     *    fresh scan results for fast association.
     */
    ret = bwifi_sta_scan(iftype, NULL);
    if (ret < 0) {
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
        return ret;
    }
#endif

    ret = __bwifi_connect(iftype);

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);

    return ret;
}

int bwifi_auto_connect(void)
{
    int ret;
    int retry = 0;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    /* Terminate reconnect thread when start a new connection request */
    if (g_reconnect_thread_running)
        _bwifi_stop_auto_reconnect();

    ret = bwifi_mgmt_send_req(BWIFI_REQ_NETWORK,
                              BWIFI_REQ_NETWORK_ENABLE_ANY, &iftype, NULL);
    if (ret < 0) {
        TRACE(0, "%s fail", __func__);
        return ret;
    }

    AUTO_CONNECT_CFG(iftype) = true;
    while (AUTO_CONNECT_CFG(iftype) && (retry++ < WIFI_CONNECT_RETRIES)) {
        ret = _bwifi_connect(iftype);
        if (ret == BWIFI_R_OK)
            break;
    }

    return ret;
}

int bwifi_sta_connect(BWIFI_INTF_TYPE_T iftype, struct bwifi_network_config *config)
{
    int ret;
    int retry = 0;

    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    if (config == NULL)
        return BWIFI_R_INVALID_ARG;

    /* Terminate reconnect thread when start a new connection request */
    if (g_reconnect_thread_running)
        _bwifi_stop_auto_reconnect();

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);
    ret = _bwifi_conn_config_network(iftype, config);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
    if (ret < 0) {
        TRACE(0, "%s fail", __func__);
        return ret;
    }

    AUTO_CONNECT_CFG(iftype) = true;
    while (AUTO_CONNECT_CFG(iftype) && (retry++ < WIFI_CONNECT_RETRIES)) {
        ret = _bwifi_connect(iftype);
        if (ret == BWIFI_R_OK)
            break;
    }

    return ret;
}

int bwifi_connect(struct bwifi_network_config *config)
{
    return bwifi_sta_connect(WIFI_IF_STATION, config);
}

int bwifi_wps_bss_find(struct bwifi_bss_info *scan_result)
{
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    return bwifi_mgmt_send_req(BWIFI_REQ_CONN, BWIFI_REQ_CONN_WPS_BSS_FIND,
                               &BWIFI_ARGS(&iftype, scan_result), NULL);
}

int bwifi_connect_wps_pbc(void)
{
    int i;
    int ret, temp;
    int scan_retry = 10;
    struct bwifi_bss_info *scan_result = NULL;
    uint8_t bssid[ETH_ALEN] = {0};
    bool pre_do = true;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_CONN, BWIFI_REQ_CONN_WPS,
                              &BWIFI_ARGS(&iftype, &pre_do, bssid), NULL);
    if (ret)
        return ret;

    while ((--scan_retry) >= 0) {
        ret = bwifi_scan();
        if (ret < 0)
            continue;

        scan_result = malloc(ret * sizeof(struct bwifi_bss_info));
        if (scan_result == NULL) {
            TRACE(0, "malloc scan result buf fail\n");
            ret = BWIFI_R_MEMORY_ERROR;
            goto out;
        }
        ret = bwifi_get_scan_result(scan_result, ret);
        for (i = 0; i < ret; ++i) {
            TRACE(0, "%sscan result(%d):%s, chan:%d, ie_len:%d\n",
                  BWIFI_STA_STR(iftype), i,
                  TR_SSID(scan_result[i].ssid, scan_result[i].ssid_len),
                  scan_result[i].channel, (int)scan_result[i].ie_length);
            temp = bwifi_wps_bss_find(&scan_result[i]);
            if (temp == 1) {
                TRACE(0, "find wps ssid:%s\n",
                      TR_SSID(scan_result[i].ssid, scan_result[i].ssid_len));
                memcpy(bssid, scan_result[i].bssid, ETH_ALEN);
                free(scan_result);
                scan_result = NULL;
                goto wps_connect;
            }
        }
        free(scan_result);
        scan_result = NULL;
    }

    if (scan_retry < 0) {
        TRACE(0, "Couldn't find an AP in WPS state\n");
        ret = BWIFI_R_WPS_NOT_FOUND;
        goto out;
    }

wps_connect:
    pre_do = false;
    ret = bwifi_mgmt_send_req(BWIFI_REQ_CONN, BWIFI_REQ_CONN_WPS,
                              &BWIFI_ARGS(&iftype, &pre_do, bssid), NULL);

out:
    return ret;
}

int bwifi_connect_to_nid(int nid)
{
    int ret;
    int retry = 0;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    /* Terminate reconnect thread when start a new connection request */
    if (g_reconnect_thread_running)
        _bwifi_stop_auto_reconnect();

    ret = _bwifi_enable_network(iftype, nid);
    if (ret < 0) {
        TRACE(0, "%s fail", __func__);
        return ret;
    }

    AUTO_CONNECT_CFG(iftype) = true;
    while (AUTO_CONNECT_CFG(iftype) && (retry++ < WIFI_CONNECT_RETRIES)) {
        ret = _bwifi_connect(WIFI_IF_STATION);
        if (ret == BWIFI_R_OK)
            break;
    }

    return ret;
}

int bwifi_sta_connect_to_ssid(BWIFI_INTF_TYPE_T iftype, const char *ssid,
                              const char *passwd, int8_t wep_keyid, uint8_t hidden,
                              uint8_t *bssid, struct bwifi_connect_config_extra *extra)
{
    struct bwifi_network_config config;
    size_t ssid_len;

    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    if (!ssid) {
        TRACE(0, "Invalid ssid!\n");
        return BWIFI_R_INVALID_ARG;
    }

    memset(&config, 0, sizeof(config));

    ssid_len = strlen(ssid);
    if (ssid_len == 0 || ssid_len > sizeof(config.ssid)) {
        TRACE(0, "Invalid ssid length!\n");
        return BWIFI_R_INVALID_ARG;
    }
    TRACE(0, "%sconnect to ssid: %s\n", BWIFI_STA_STR(iftype), TR_SSID((uint8_t *)ssid, ssid_len));

    config.ssid_len = ssid_len;
    memcpy(config.ssid, ssid, ssid_len);

    if (passwd) {
        size_t passwd_len = strlen(passwd);

        if ((passwd_len < 8 && passwd_len != 0 && passwd_len != 5) ||
            (passwd_len > (sizeof(config.passwd) - 1))) {
            TRACE(0, "Invalid password length!\n");
            return BWIFI_R_INVALID_PASSWORD;
        }
        strcpy((char *)config.passwd, passwd);
    }

    config.wep_keyid = wep_keyid;
    config.hidden = hidden;

    if (bssid)
        memcpy(config.bssid, bssid, ETH_ALEN);

    config.mfp = BWIFI_MFP_DEFAULT;
    config.sec_type = BWIFI_SECURITY_UNSPEC;

    if (extra) {
        if (extra->mfp >= BWIFI_MFP_DISABLE && extra->mfp <= BWIFI_MFP_DEFAULT)
            config.mfp = extra->mfp;
        if (extra->sec_type >= BWIFI_SECURITY_UNSPEC && extra->sec_type < BWIFI_SECURITY_MAX)
            config.sec_type = extra->sec_type;
    }

    return bwifi_sta_connect(iftype, &config);
}

int bwifi_connect_to_ssid(const char *ssid, const char *passwd,
                          int8_t wep_keyid, uint8_t hidden, uint8_t *bssid,
                          struct bwifi_connect_config_extra *extra)
{
    return bwifi_sta_connect_to_ssid(WIFI_IF_STATION, ssid, passwd, wep_keyid, hidden, bssid, extra);
}

#ifdef IEEE8021X_SUPPORT
int bwifi_set_eap_config(uint8_t *client_cert, uint32_t client_cert_len,
                         uint8_t *private_key, uint32_t private_key_len)
{
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    if (!client_cert || !private_key || client_cert_len <= 0 || private_key_len <= 0)
        return -1;

    return bwifi_mgmt_send_req(BWIFI_REQ_NETWORK, BWIFI_REQ_NETWORK_EAP_ADD,
                               &BWIFI_ARGS(&iftype, client_cert, &client_cert_len,
                               private_key, &private_key_len),
                               NULL);
}

int bwifi_connect_to_ssid_with_enterprise(const char *ssid, const char *identity,
                                          const char *passwd, BWIFI_EAP_TYPE_T eap_type,
                                          BWIFI_EAP_TYPE_T phase2_type)
{
    struct bwifi_network_config config;
    size_t ssid_len;

    memset(&config, 0, sizeof(config));

    if (!ssid || !identity) {
        TRACE(0, "Invalid argument!\n");
        return BWIFI_R_INVALID_ARG;
    }

    if (strlen(identity) >= sizeof(config.identity)) {
        TRACE(0, "Invalid identity length!\n");
        return BWIFI_R_INVALID_ARG;
    }

    if (eap_type != BWIFI_EAP_PEAP && eap_type != BWIFI_EAP_TLS) {
        TRACE(0, "Unsupport eap type!\n");
        return BWIFI_R_INVALID_ARG;
    }

    ssid_len = strlen(ssid);
    if (ssid_len == 0 || ssid_len > sizeof(config.ssid)) {
        TRACE(0, "Invalid ssid!\n");
        return BWIFI_R_INVALID_ARG;
    }

    TRACE(0, "connect to enterprise ssid: %s, identity: %s, eap_type: %d\n",
          TR_SSID((uint8_t *)ssid, ssid_len), identity, eap_type);
    memcpy(config.ssid, ssid, ssid_len);
    config.ssid_len = ssid_len;

    if (passwd && eap_type == BWIFI_EAP_PEAP) {
        size_t passwd_len = strlen(passwd);

        if ((passwd_len < 8 && passwd_len != 0 && passwd_len != 5) ||
            (passwd_len > (sizeof(config.passwd) - 1))) {
            TRACE(0, "Invalid password length!\n");
            return BWIFI_R_INVALID_PASSWORD;
        }
        strcpy((char *)config.passwd, passwd);
    }

    config.eap_type = eap_type;
    config.phase2_type = phase2_type;
    strcpy(config.identity, identity);

    return bwifi_connect(&config);
}
#endif

int bwifi_connect_to_bssid(uint8_t *bssid, const char *passwd)
{
    struct bwifi_network_config config;

    memset(&config, 0, sizeof(config));

    if (bssid == NULL || !net_is_valid_mac(bssid)) {
        TRACE(0, "Invalid bssid!\n");
        return BWIFI_R_INVALID_ARG;
    }
    TRACE(0, "connect to bssid: " TR_MACSTR "\n", TR_MAC2STR(bssid));
    memcpy(config.bssid, bssid, ETH_ALEN);

    if (passwd) {
        size_t passwd_len = strlen(passwd);

        if ((passwd_len < 8 && passwd_len != 0 && passwd_len != 5) ||
            (passwd_len > (sizeof(config.passwd) - 1))) {
            TRACE(0, "Invalid password length!\n");
            return BWIFI_R_INVALID_PASSWORD;
        }
        strcpy((char *)config.passwd, passwd);
    }

    config.mfp = BWIFI_MFP_DEFAULT;
    config.sec_type = BWIFI_SECURITY_UNSPEC;

    return bwifi_connect(&config);
}

int bwifi_sta_disconnect(BWIFI_INTF_TYPE_T iftype)
{
    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    AUTO_CONNECT_CFG(iftype) = false;

    _bwifi_abort_scan(iftype);

    return _bwifi_disconnect(iftype);
}

int bwifi_disconnect(void)
{
    return bwifi_sta_disconnect(WIFI_IF_STATION);
}

int bwifi_sta_quick_connect(BWIFI_INTF_TYPE_T iftype,
                            struct bwifi_quick_connect_config *quick_config)
{
#ifndef WIFI_QUICK_CONN_SCAN_RETRIES
#define WIFI_QUICK_CONN_SCAN_RETRIES 3
#endif
    int ret;
    uint8_t scan_chs[2] = {0, 0};
    struct bwifi_network_config *config;
    struct bwifi_ssid scan_ssid;
    struct bwifi_scan_config scan_config = {0};
    int retry = WIFI_QUICK_CONN_SCAN_RETRIES;

    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    if (!quick_config)
        return BWIFI_R_INVALID_ARG;

    config = &quick_config->config;
    config->mfp = BWIFI_MFP_DEFAULT;
    config->sec_type = BWIFI_SECURITY_UNSPEC;

    scan_chs[0] = quick_config->channel;

    if (config->ssid_len == 0) {
        TRACE(0, "Invalid ssid!\n");
        return BWIFI_R_INVALID_ARG;
    }

    TRACE(0, "quick connect to ssid: %s\n", TR_SSID(config->ssid, config->ssid_len));

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);
    ret = _bwifi_conn_config_network(iftype, config);
    if (ret) {
        TRACE(0, "%s fail, ret: %d", __func__, ret);
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
        return ret;
    }

    bwifi_sta_flush_scan_result(iftype);

    memcpy(scan_ssid.ssid, config->ssid, config->ssid_len);
    scan_ssid.ssid_len = config->ssid_len;
    scan_ssid.next = NULL;
    scan_config.ssids = &scan_ssid;
    scan_config.channels = scan_chs;

    for (; retry > 0; retry--) {
        ret = bwifi_sta_scan(iftype, &scan_config);
        if (ret > 0)
            break;
    }
    /* Ensure the target BSS is in the last scan results, and then start_connect;
     * otherwise return error. */
    if (retry <= 0) {
        ret = BWIFI_R_SCAN_NO_AP_FOUND;
        goto out;
    }

#if LWIP_SUPPORT
    struct ip_info *ip;
    ip = (struct ip_info *)(quick_config->ip);
    if (quick_config->ip[0] != IPADDR_ANY &&
        ((~quick_config->ip[0]) != IPADDR_ANY)) {
        bwifi_set_static_ip(WIFI_IF_STATION, ip);
    }
#endif

    ret = __bwifi_connect(iftype);

#if LWIP_SUPPORT
    if (ret)
        bwifi_set_static_ip(WIFI_IF_STATION, NULL);
#endif

out:
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);

    return ret;
}

int bwifi_quick_connect(struct bwifi_quick_connect_config *quick_config)
{
    return bwifi_sta_quick_connect(WIFI_IF_STATION, quick_config);
}

void bwifi_set_connect_timeout(uint32_t timeout)
{
    if (timeout > 0)
        g_wifi_connect_timeout = timeout;
}

void bwifi_set_reconnect_retries(uint8_t retry_cnt)
{
    g_wifi_reconnect_retries = retry_cnt;
}

uint8_t bwifi_get_reconnect_retries(void)
{
    return g_wifi_reconnect_retries;
}

#ifdef __WIFI_NVR_SUPPORT__
#if 0
int bwifi_save_config(struct bwifi_network_config *config)
{
    //int ret;

    if (config == NULL) {
        return BWIFI_R_INVALID_ARG;
    }
#if 0 //TODO: move out the nvrecord operations from supplicant
    ret = wpa_interface_nv_add_network(config);
    if (ret) {
        printf("save network to nvrecord fail\n");
        return BWIFI_R_COMMON_FAIL;
    }
#endif
    return BWIFI_R_OK;
}

int bwifi_get_saved_config(struct bwifi_network_config *config, int count)
{
    //int ret;

    if (config == NULL || ssid == NULL) {
        return BWIFI_R_INVALID_ARG;
    }
#if 0 //TODO: move out the nvrecord operations from supplicant
    ret = wpa_interface_nv_find_network_by_ssid(ssid, config);
#endif
    return BWIFI_R_COMMON_FAIL;
}

int bwifi_find_saved_config_by_ssid(const char *ssid, struct bwifi_network_config *config)
{
    //int ret;

    if (config == NULL || ssid == NULL) {
        return BWIFI_R_INVALID_ARG;
    }
#if 0 //TODO: move out the nvrecord operations from supplicant
    ret = wpa_interface_nv_find_network_by_ssid(ssid, config);
#endif
    return BWIFI_R_COMMON_FAIL;
}

int bwifi_del_config(struct bwifi_network_config *config)
{
    int ret;

    if (config == NULL) {
        TRACE(0, "%s all\n", __func__);
    } else {
        TRACE(0, "%s ssid:%s\n", __func__,
              TR_SSID((char *)config->ssid, strlen((char *)config->ssid)));
    }

    ret = BWIFI_HAL_API_CALL(del_config, config);
    if (ret) {
        TRACE(0, "delete network config fail\n");
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

int bwifi_find_record(const char *type, void *record_info)
{
#ifdef __WIFI_NVR_SUPPORT__
    int ret;
    uint32_t lock;
    nvrec_wifidevicerecord *record = (nvrec_wifidevicerecord *)record_info;

    if (record == NULL || (type == NULL) || (strlen(type) == 0) ||
        bwifi_unknown_record_type(type)) {
        return BWIFI_R_INVALID_ARG;
    }

    lock = int_lock();
    ret = nv_record_wifirec_find(type, record);
    int_unlock(lock);

    if (ret) {
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
#else
    return BWIFI_R_COMMON_FAIL;
#endif
}

int bwifi_add_record(void *record_info)
{
#ifdef __WIFI_NVR_SUPPORT__
    int ret;
    uint32_t lock;
    nvrec_wifidevicerecord *record = (nvrec_wifidevicerecord *)record_info;

    if ((record == NULL) || (strlen(record->type) == 0) ||
        bwifi_unknown_record_type(record->type)) {
        return BWIFI_R_INVALID_ARG;
    }

    lock = int_lock();
    ret = nv_record_wifirec_add(record);
    int_unlock(lock);
    if (ret) {
        return BWIFI_R_COMMON_FAIL;
    }

    nv_record_flash_flush();

    return BWIFI_R_OK;
#else
    return BWIFI_R_COMMON_FAIL;
#endif
}

int bwifi_del_record(char *type)
{
#ifdef __WIFI_NVR_SUPPORT__
    int ret;
    uint32_t lock;

    if ((type == NULL) || (strlen(type) == 0) ||
        bwifi_unknown_record_type(type)) {
        return BWIFI_R_INVALID_ARG;
    }

    lock = int_lock();
    ret = nv_record_wifirec_delete(type);
    int_unlock(lock);
    if (ret) {
        return BWIFI_R_COMMON_FAIL;
    }

    nv_record_flash_flush();

    return BWIFI_R_OK;
#else
    return BWIFI_R_COMMON_FAIL;
#endif
}
#endif
#endif

#ifdef __WIFI_NVR_SUPPORT__
int bwifi_get_quick_connect_config(struct bwifi_quick_connect_config *quick_config)
{
    int ret;
    nvrec_wifidevicerecord wifi_record;

    if (!quick_config)
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_find_record(BWIFI_RECORD_QUICK_CONNECT, &wifi_record);
    if (ret) {
        TRACE(0, "Couldn't find quick connect record\n");
        return ret;
    }
    memcpy(quick_config, &wifi_record.wifi_record.quick_config,
           sizeof(struct bwifi_quick_connect_config));
    return BWIFI_R_OK;
}

int bwifi_set_quick_connect_config(struct bwifi_quick_connect_config *quick_config)
{
    int ret;
    nvrec_wifidevicerecord wifi_record = {0};

    if (!quick_config)
        return BWIFI_R_INVALID_ARG;

    TRACE(0, "Set quick connect config to nvrecord, ssid:%s, ch:%d\n",
          TR_SSID(quick_config->config.ssid, quick_config->config.ssid_len),
          quick_config->channel);
#if LWIP_SUPPORT
    TRACE(0, "Set ip:%s\n", TR_IPV4(quick_config->ip[0]));
#endif
    strcpy((char *)wifi_record.type, BWIFI_RECORD_QUICK_CONNECT);
    memcpy(&wifi_record.wifi_record.quick_config, quick_config, sizeof(*quick_config));
    ret = bwifi_add_record(&wifi_record);
    if (ret) {
        TRACE(0, "Fail to add quick connect record\n");
        return ret;
    }

    ret = bwifi_save_config(&quick_config->config);
    if (ret) {
        TRACE(0, "Fail to save quick connect config\n");
        return ret;
    }
    return BWIFI_R_OK;
}

int bwifi_del_quick_connect_config(void)
{
    int ret;

    ret = bwifi_del_record(BWIFI_RECORD_QUICK_CONNECT);
    if (ret) {
        TRACE(0, "Fail to delete quick connect record\n");
        return ret;
    }

    return BWIFI_R_OK;
}
#endif

/********************************************************************************
 * Softap command
 *******************************************************************************/

#ifdef __AP_MODE__
static int _bwifi_softap_set_cfg(struct bwifi_ap_info *softap_cfg)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_SET_CFG, softap_cfg, NULL);
}

#ifdef __WIFI_SOFTAP_RECOVERY__
static struct bwifi_ap_info g_last_softap_cfg;
static bool g_softap_recovery_running = false;

static void softap_recovery_thread(void *arg)
{
    int ret = BWIFI_R_OK;
    bool softap_close = false;

    g_softap_recovery_running = true;

    /* Wait for the SoftAP to become idle */
    ret = bwifi_mgmt_send_req_wait(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_WAIT_IDLE,
                                   NULL,
                                   NULL,
                                   BIT(EVENT_SAPMODE_AP_STOPPED),
                                   bwifi_mgmt_softap_stopped_event_handler,
                                   &softap_close,
                                   1000);
    if (ret) {
        TRACE(0, "%s fail", __func__);
        goto out;
    }

    if (!softap_close) {
        TRACE(0, "%s softap status is still on", __func__);
        goto out;
    }

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, NET_HIGHEST_FREQ);
    ret = _bwifi_softap_set_cfg(&g_last_softap_cfg);
    if (ret)
        TRACE(0, "%s failure to set config", __func__);
#ifdef __WIFI_PM_EXTEND__
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
#endif
    if (ret)
        goto out;

    ret = bwifi_softap_start();

out:
    if (ret)
        TRACE(0, "softap recovery failed.\n");

    g_softap_recovery_running = false;

    osThreadExit();
}

static osThreadId_t softap_recovery_thread_create(void)
{
    osThreadId_t thread_id = NULL;
    osThreadAttr_t attr = {
        .name = "softap_recovery",
        .stack_size = 2 * 1024,
        .priority = osPriorityNormal,
    };

    thread_id = osThreadNew(softap_recovery_thread, NULL, &attr);
    if (thread_id == NULL) {
        TRACE(0, "%s, create %s fail\n", __func__, attr.name);
        return NULL;
    }

    return thread_id;
}
#endif /* __WIFI_SOFTAP_RECOVERY__ */

int bwifi_softap_start(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_START_AP, NULL, NULL);
}

int bwifi_softap_disconnect_sta(uint8_t *mac_addr)
{
    if (mac_addr == NULL) {
        TRACE(0, "Invalid peer MAC address\n");
        return BWIFI_R_INVALID_ARG;
    }

    return bwifi_mgmt_send_req(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_DISCONN_STA, mac_addr, NULL);
}

void bwifi_softap_stop(void)
{
    bwifi_mgmt_send_req(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_STOP_AP, NULL, NULL);
}

int bwifi_softap_set_config(char *ssid,
                            uint8_t channel, uint8_t bandwidth,
                            uint8_t hidden,
                            BWIFI_SEC_TYPE_T security,
                            char *passwd,
                            struct bwifi_softap_config_extra *extra)
{
    int ret;
    struct bwifi_ap_info ap_cfg = {0};
    size_t ssid_len;

#ifdef SOFTAP_USE_STA_MAC
    /* Shall call disconnect to close reconnect flow Wi-Fi when SoftAP use station mac address. */
    bwifi_disconnect();
#endif

    if (security <= BWIFI_SECURITY_UNSPEC || security >= BWIFI_SECURITY_MAX) {
        TRACE(0, "%s Unsupported security type %d", __func__, security);
        return BWIFI_R_INVALID_ARG;
    }

    if (!ssid)
        return BWIFI_R_INVALID_ARG;

    ssid_len = strlen(ssid);
    if (ssid_len == 0 || ssid_len > SSID_MAX_LEN ||
        (security != BWIFI_SECURITY_NONE && (!passwd || passwd[0] == '\0'))) {
        TRACE(0, "Invalid configuration arguments!\n");
        return BWIFI_R_INVALID_ARG;
    }

    ap_cfg.channel = channel;
    ap_cfg.bandwidth = bandwidth;
    ap_cfg.hidden = hidden;
    ap_cfg.security = security;
    memcpy(ap_cfg.ssid, ssid, ssid_len);
    ap_cfg.ssid_len = ssid_len;
    if (passwd != NULL && strlen(passwd) < 64)
        strcpy(ap_cfg.passwd, passwd);

    if (extra) {
        ap_cfg.bcn_int = extra->bcn_int;
        ap_cfg.dtim = extra->dtim;
        ap_cfg.adhoc_flags = extra->adhoc_flags;
        ap_cfg.is_6ghz = extra->is_6ghz;
    }

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, NET_HIGHEST_FREQ);
    ret = _bwifi_softap_set_cfg(&ap_cfg);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
    if (ret)
        return BWIFI_R_COMMON_FAIL;

#ifdef __WIFI_SOFTAP_RECOVERY__
    memcpy(&g_last_softap_cfg, &ap_cfg, sizeof(ap_cfg));
#endif

    return BWIFI_R_OK;
}

int bwifi_softap_set_max_client(int sta_num)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_SET_MAX_STA_NUM, &sta_num, NULL);
}

int bwifi_softap_add_vendor_elements(const uint8_t *ie, size_t ie_len)
{
#define SOFTAP_VENDOR_ELEMENTS_MAX_LEN 128

    if (!ie || ie_len >= SOFTAP_VENDOR_ELEMENTS_MAX_LEN)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_ADD_VDR_IE,
                               &BWIFI_ARGS((void *)ie, &ie_len), NULL);
}

int bwifi_softap_get_station_list(struct bwifi_mac_addr *mac_list, int *count)
{
    if (mac_list == NULL || count == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_GET_STA_LIST,
                               NULL, &BWIFI_ARGS(mac_list, count));
}

int bwifi_softap_get_sta_linkinfo(uint8_t *mac_addr, struct bwifi_station_linkinfo *info)
{
    if (!info || !mac_addr)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_GET_LINKINFO, mac_addr, info);
}

int bwifi_vendor_softap_change_beaconing(bool enable)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SOFTAP, BWIFI_REQ_SOFTAP_BCN_ONOFF, &enable, NULL);
}
#endif /* __AP_MODE__ */


/********************************************************************************
 * IP command
 *******************************************************************************/

#if !LWIP_SUPPORT
int bwifi_set_ip_addr(BWIFI_INTF_TYPE_T iftype, struct ip_info *ip)
{
    if (!ip)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_IP, BWIFI_REQ_IP_SET_IP_ADDR, &BWIFI_ARGS(&iftype, ip), NULL);
}
#endif


/********************************************************************************
 * PS command
 *******************************************************************************/

uint8_t bwifi_get_ifa_ps_cfg(BWIFI_INTF_TYPE_T iftype)
{
    int ret;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_GET_PS_CFG, &iftype, NULL);
    if (ret < 0)
        ret = 0xFF;

    return (uint8_t)ret;
}

int bwifi_noa_request(BWIFI_INTF_TYPE_T iftype, struct bwifi_noa_config *config)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_NOA_REQ, &BWIFI_ARGS(&iftype, config), NULL);
}

int bwifi_twt_setup(const uint8_t *addr, uint8_t setup_type,
                    struct bwifi_twt_config *config)
{
    if (!addr || !net_is_valid_mac(addr)) {
        TRACE(0, "Invalid peer address!\n");
        return BWIFI_R_INVALID_ARG;
    }

    return bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_TWT_SETUP,
                               &BWIFI_ARGS((void *)addr, &setup_type, config), NULL);
}

int bwifi_twt_teardown(const uint8_t *addr, uint8_t flow_id)
{
    if (addr == NULL || !net_is_valid_mac(addr)) {
        TRACE(0, "Invalid peer address!\n");
        return BWIFI_R_INVALID_ARG;
    }

    return bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_TWT_TEARDOWN,
                               &BWIFI_ARGS((void *)addr, &flow_id), NULL);
}

#ifdef __SET_ARP_OFFLOAD__
int bwifi_set_arp_offload(uint8_t enable, uint8_t ext_flag, uint32_t ipv4_addr)
{
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    return bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_SET_ARP_OFFLOAD,
                               &BWIFI_ARGS(&iftype, &enable, &ext_flag, &ipv4_addr), NULL);
}
#endif

#ifdef __SET_BROADCAST_FILTER__
int bwifi_set_broadcast_filter(uint8_t enable)
{
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    return bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_SET_BC_FILTER, &BWIFI_ARGS(&iftype, &enable), NULL);
}
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
int bwifi_set_arp_keep_alive(uint8_t iftype, uint8_t enable)
{
    if (iftype != WIFI_IF_STATION)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_SET_ARP_ALIVE,
                               &BWIFI_ARGS(&iftype, &enable), NULL);
}
#endif

#ifdef __SET_MULTICAST_FILTER__
int bwifi_set_multicast_filter(uint8_t mode, uint8_t *addr)
{
    int ret;
    struct multicast_filter_param paras = {0};

    paras.mode = mode;
    TRACE(0, "Set multicast filter mode[%d]\n", mode);
    if (addr) {
        memcpy(paras.addr, addr, ETH_ALEN);
        TRACE(0, "addr[" TR_MACSTR "]\n", TR_MAC2STR(addr));
    }

    ret = bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_SET_MC_FLT, &paras, NULL);
    if (ret) {
        TRACE(0, "Failed to set multicast filter!\n");
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}
#endif

#ifdef __SET_BEACON_FILTER__
int bwifi_set_beacon_filter(uint8_t enable)
{
    int ret = BWIFI_R_OK;

    TRACE(0, "Set beacon filter %s\n", enable ? "enable" : "disable");
    ret = bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_SET_BCN_FLT, &enable, NULL);
    if (ret) {
        TRACE(0, "Failed to set beacon filter %s!\n", enable ? "enable" : "disable");
        return BWIFI_R_COMMON_FAIL;
    }

    return ret;
}
#endif

#ifdef ENABLE_FW_KEEP_ALIVE
int bwifi_set_ip_alive(struct ip_alive_param *paras)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_PS, BWIFI_REQ_PS_SET_IP_ALIVE, paras, NULL);
}

int bwifi_enable_ip_alive(uint16_t period)
{
    struct ip_alive_param paras;

    memset(&paras, 0, sizeof(struct ip_alive_param));
    paras.period = period;
    paras.idx = 0x5a;

    return bwifi_set_ip_alive(&paras);
}
#endif /* ENABLE_FW_KEEP_ALIVE */


/********************************************************************************
 * Sniffer command
 *******************************************************************************/

#ifdef __SNIFFER_MODE__
void bwifi_reg_sniffer_recv_handler(sniffer_recv_handler cb)
{
    bwifi_mgmt_send_req(BWIFI_REQ_SNIFFER, BWIFI_REQ_SNIFFER_SET_RECV_CB, cb, NULL);
}

void bwifi_unreg_sniffer_recv_handler(void)
{
    sniffer_recv_handler cb = NULL;

    bwifi_mgmt_send_req(BWIFI_REQ_SNIFFER, BWIFI_REQ_SNIFFER_SET_RECV_CB, cb, NULL);
}

int bwifi_sniffer_cmd(int cmd, void *param)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SNIFFER, BWIFI_REQ_SNIFFER_CMD,
                               &BWIFI_ARGS(&cmd, param), NULL);
}
#endif /* __SNIFFER_MODE__ */


/********************************************************************************
 * Operation get command
 *******************************************************************************/

int bwifi_sta_get_current_ssid(BWIFI_INTF_TYPE_T iftype, uint8_t *ssid, uint8_t *ssid_len)
{
    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    if (ssid == NULL || !ssid_len)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_SSID, &iftype, &BWIFI_ARGS(ssid, ssid_len));
}

int bwifi_get_current_ssid(uint8_t *ssid, uint8_t *ssid_len)
{
    return bwifi_sta_get_current_ssid(WIFI_IF_STATION, ssid, ssid_len);
}

int bwifi_sta_get_current_bssid(BWIFI_INTF_TYPE_T iftype, uint8_t *bssid)
{
    if (!STA_CHECK_INTF(iftype))
        return BWIFI_R_INVALID_ARG;

    if (bssid == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_BSSID, &iftype, bssid);
}

int bwifi_get_current_bssid(uint8_t *bssid)
{
    return bwifi_sta_get_current_bssid(WIFI_IF_STATION, bssid);
}

int bwifi_get_current_bss_capa(struct bwifi_bss_capa *capa)
{
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    if (capa == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_BSS_CAPA, &iftype, capa);
}

uint8_t bwifi_sta_get_current_channel(BWIFI_INTF_TYPE_T iftype)
{
    int ret;

    if (!STA_CHECK_INTF(iftype))
        return 0;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_CHAN, &iftype, NULL);
    if (ret < 0)
        ret = 0;

    return (uint8_t)ret;
}

uint8_t bwifi_get_current_channel(void)
{
    return bwifi_sta_get_current_channel(WIFI_IF_STATION);
}

int bwifi_get_current_rate(void)
{
    int rate;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    rate = bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_RATE, &iftype, NULL);
    if (rate < 0)
        rate = 1;

    return rate;
}

void bwifi_sta_get_station_linkinfo(BWIFI_INTF_TYPE_T iftype, struct bwifi_station_linkinfo *info)
{
    uint8_t linkinfo_id = ALLINFO;

    if (info == NULL || !STA_CHECK_INTF(iftype))
        return;

    bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_LINKINFO,
                        &BWIFI_ARGS(&iftype, &linkinfo_id), info);
}

void bwifi_get_station_linkinfo(struct bwifi_station_linkinfo *info)
{
    bwifi_sta_get_station_linkinfo(WIFI_IF_STATION, info);
}

int8_t bwifi_sta_get_current_rssi(BWIFI_INTF_TYPE_T iftype)
{
    int8_t rssi = -128;
    uint8_t linkinfo_id = RSSI;

    if (!STA_CHECK_INTF(iftype))
        return rssi;

    bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_LINKINFO,
                        &BWIFI_ARGS(&iftype, &linkinfo_id), &rssi);

    return rssi;
}

int8_t bwifi_get_current_rssi(void)
{
    return bwifi_sta_get_current_rssi(WIFI_IF_STATION);
}

uint32_t bwifi_get_cca_busy_ratio(void)
{
    struct bwifi_tx_delay_stats tx_delay = {0};
    uint8_t linkinfo_id = TXDELAY;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_STATION;

    bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_LINKINFO,
                        &BWIFI_ARGS(&iftype, &linkinfo_id), &tx_delay);

    return tx_delay.cca_busy_ratio;
}

int bwifi_get_dev_mac(BWIFI_INTF_TYPE_T iftype, uint8_t *addr)
{
    if (addr == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_DEV_MAC, &iftype, addr);
}

int bwifi_get_country_code(char *country)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_COUNTRY, NULL, country);
}

int bwifi_get_supported_chan_list(int *chan_list)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_SUPP_CHAN_LIST, NULL, chan_list);
}

int bwifi_get_tp_dbg_stats(struct bwifi_tp_dbg_stats *stats)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_TP_DBG_STATS, NULL, stats);
}

int bwifi_get_lp_dbg_info(struct bwifi_lp_dbg_info *info)
{
    if (info == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_LP_DBG_INFO, NULL, info);
}


/********************************************************************************
 * Set callback command
 *******************************************************************************/

void bwifi_reg_mgmt_recv_handler(wifi_mgmt_recv_handler cb, uint16_t subscribe_types)
{
    if (cb != NULL && subscribe_types == 0)
        subscribe_types = 0xFFFF;

    bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_SET_MGMT_RECV_CB,
                        &BWIFI_ARGS(cb, &subscribe_types), NULL);
}

void bwifi_unreg_mgmt_recv_handler(void)
{
    wifi_mgmt_recv_handler cb = NULL;
    uint16_t subscribe_types = 0;

    bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_SET_MGMT_RECV_CB,
                        &BWIFI_ARGS(cb, &subscribe_types), NULL);
}

void bwifi_reg_eth_input_handler(eth_input_handler cb)
{
    bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_SET_ETH_INPUT_CB, cb, NULL);
}

void bwifi_unreg_eth_input_handler(void)
{
    eth_input_handler cb = NULL;

    bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_SET_ETH_INPUT_CB, cb, NULL);
}

#if WIFI_NET_TOOL_SUPPORT
extern bwifi_tcpdump_callback net_tool_tcpdump_hook;
void bwifi_reg_tcpdump_handler(bwifi_tcpdump_callback cb)
{
    if (cb)
        net_tool_tcpdump_hook = cb;
}

void bwifi_unreg_tcpdump_handler(void)
{
    net_tool_tcpdump_hook = NULL;
}
#endif

int bwifi_radar_detected_info_cb_set(radar_detected_info_recv_handler cb)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_SET_RADAR_DETECT_CB, cb, NULL);
}

#ifdef __WIFI_RM_EXTEND__
int bwifi_rm_result_cb_set(wifi_rm_result_recv_handler cb)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_RM_RESULT_CB, cb, NULL);
}
#endif

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
int bwifi_tx_data_frame_ack_cb_set(wifi_tx_data_frame_ack_handler cb)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_SET_TX_ACK_CB, cb, NULL);
}
#endif

#ifdef WIFI_TX_PKTLOSS_IND
int bwifi_tx_pktloss_cb_set(wifi_tx_pktloss_info_handler cb)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_SET_TX_PKTLOSS_CB, cb, NULL);
}
#endif

int bwifi_bcn_q_tx_done_cb_set(wifi_mac_bcn_q_tx_done_handler cb)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_SET_BCN_Q_TX_DONE_CB, cb, NULL);
}

#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
int bwifi_spurious_frame_recv_cb_set(spurious_frame_recv_handler cb)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SET_CB, BWIFI_REQ_SET_SPUR_FRM_RECV_CB, cb, NULL);
}
#endif


/********************************************************************************
 * Operation set command
 *******************************************************************************/

int bwifi_set_driver_log_level(char *module, int log_level)
{
    return net_set_drv_log_level(log_level);
}

int bwifi_set_ifa_ps_cfg(BWIFI_INTF_TYPE_T iftype, uint8_t ps)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_IF_PS_CFG,
                               &BWIFI_ARGS(&iftype, &ps), NULL);
}

int bwifi_set_country_code(char *country)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_COUNTRY, country, NULL);
}

int bwifi_set_txq_params(BWIFI_INTF_TYPE_T iftype, BWIFI_AC_TYPE_T ac, uint16_t txop,
                         uint16_t cwmin, uint16_t cwmax, uint8_t aifs)
{
    struct txq_params_set_req req = {0};

    req.hdr.cmd_id = SET_TXQ_PARAMS;
    req.hdr.cmd_len = sizeof(struct txq_params_set_req) - sizeof(struct ext_vendor_cmd_info_hdr);

    if (ac >= WIFI_AC_MAX || iftype >= WIFI_IF_MAX)
        return BWIFI_R_INVALID_ARG;

    TRACE(0, "%s AC%d params: txop: %d cwmin: %d cwmax: %d aifs: %d\n", __func__,
          ac, txop, cwmin, cwmax, aifs);

    req.iftype = iftype;
    /*
     * Align with the order of WPA supplicant conf->tx_queues,
     * since it will be uniformly processed in the driver.
     */
    req.ac = WIFI_AC_VO - ac;
    req.txop = txop;
    req.cwmin = cwmin ? 1 << (cwmin - 1) : 0;
    req.cwmax = cwmax ? 1 << (cwmax - 1) : 0;
    req.aifs = aifs;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_TXQ_PARAMS, &req, NULL);
}

int bwifi_set_ps_cfg(BWIFI_INTF_TYPE_T iftype, uint8_t ps)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_PS_CFG,
                               &BWIFI_ARGS(&iftype, &ps), NULL);
}

void bwifi_set_fix_rate(const uint8_t *addr, uint32_t fix_rate_idx)
{
    bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_FIX_RATE,
                        &BWIFI_ARGS((void *)addr, &fix_rate_idx), NULL);
}

int bwifi_set_wpa_log_level(char *level)
{
    int ret = 0;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_WPA_LOG_LVL, level, NULL);
    if (ret)
        return BWIFI_R_COMMON_FAIL;

    return BWIFI_R_OK;
}

int bwifi_set_probe_req_filter(uint8_t enable)
{
    int ret;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_PROBE_REQ_FLT, &enable, NULL);
    if (ret)
        return BWIFI_R_COMMON_FAIL;

    return BWIFI_R_OK;
}

int bwifi_set_bcn_prefin(uint8_t enable, uint8_t mode,
                         uint8_t vif_idx, uint32_t pretbtt_margin)
{
    struct bwifi_beacon_pre_finish_req req = {0};

    req.enable = enable;
    req.mode = mode;
    req.vif_idx = vif_idx;
    req.pretbtt_margin = pretbtt_margin;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_BCN_PREFIN, &req, NULL);
}

int bwifi_enable_rate_stats(bool enable)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_ENABLE_RATE_STATS, &enable, NULL);
}


/********************************************************************************
 * Init and event
 *******************************************************************************/

int bwifi_reg_user_evt_handler(uint32_t sub_events, user_evt_handler_t cb)
{
    uint8_t evt_id;
    uint32_t lock;
    uint32_t evt_failed = sub_events;
    user_evt_handler_t snapshot[WIFI_USER_EVT_MAX][WIFI_USER_EVT_SUBSCRIBER_CNT];

    if (!cb || sub_events == 0 || (sub_events & ~((1UL << WIFI_USER_EVT_MAX) - 1))) {
        TRACE(0, "%s: invalid args\n", __func__);
        return BWIFI_R_INVALID_ARG;
    }

    lock = int_lock();
    for (evt_id = 0; evt_id < WIFI_USER_EVT_MAX; evt_id++) {
        int user_idx = -1;

        if (!(sub_events & (1UL << evt_id)))
            continue;

        /* Find an available empty slot, and check whether the same evt_id and
         * cb have already been registered, clear them if they exist. */
        for (int i = 0; i < WIFI_USER_EVT_SUBSCRIBER_CNT; i++) {
            if (user_evt_cb[evt_id][i] == cb)
                user_evt_cb[evt_id][i] = NULL;

            if (user_idx < 0 && user_evt_cb[evt_id][i] == NULL)
                user_idx = i;
        }

        if (user_idx >= 0) {
            user_evt_cb[evt_id][user_idx] = cb;
            evt_failed &= ~(1UL << evt_id);
        } else {
            /* Store cb pointers for full evt_id and print them for debug. */
            memcpy(snapshot[evt_id], user_evt_cb[evt_id], sizeof(user_evt_cb[evt_id]));
        }
    }
    int_unlock(lock);

    /* Print for failed registrations. */
    if (evt_failed) {
        for (evt_id = 0; evt_id < WIFI_USER_EVT_MAX; evt_id++) {
            if (evt_failed & (1UL << evt_id)) {
                TRACE(0, "%s: evt_id %d subscribers reach maximum %d, dump current callbacks:",
                      __func__, evt_id, WIFI_USER_EVT_SUBSCRIBER_CNT);
                for (int i = 0; i < WIFI_USER_EVT_SUBSCRIBER_CNT; i++)
                    TRACE(0, "\t%p", snapshot[evt_id][i]);
            }
        }

        return BWIFI_R_NO_RESOURCE;
    }

    return BWIFI_R_OK;
}

int bwifi_unreg_user_evt_handler(uint32_t sub_events, user_evt_handler_t cb)
{
    uint8_t evt_id;
    uint8_t user_idx;
    uint32_t lock;

    if (!cb || sub_events == 0 || (sub_events & ~((1UL << WIFI_USER_EVT_MAX) - 1))) {
        TRACE(0, "%s: invalid args\n", __func__);
        return BWIFI_R_INVALID_ARG;
    }

    lock = int_lock();
    for (evt_id = 0; evt_id < WIFI_USER_EVT_MAX; evt_id++) {
        if (!(sub_events & (1UL << evt_id))) {
            continue;
        }

        for (user_idx = 0; user_idx < WIFI_USER_EVT_SUBSCRIBER_CNT; user_idx++) {
            if (user_evt_cb[evt_id][user_idx] == cb) {
                user_evt_cb[evt_id][user_idx] = NULL;
            }
        }
    }
    int_unlock(lock);

    return BWIFI_R_OK;
}

static int wifi_user_event_cb(WIFI_USER_EVT_ID evt_id, void *arg)
{
    user_evt_handler_t handlers[WIFI_USER_EVT_SUBSCRIBER_CNT];
    uint32_t lock;
    int cb_num = 0;

    if (evt_id < 0 || evt_id >= WIFI_USER_EVT_MAX) {
        TRACE(0, "%s: invalid event id %d", __func__, evt_id);
        return 0;
    }

    lock = int_lock();
    for (int i = 0; i < WIFI_USER_EVT_SUBSCRIBER_CNT; i++) {
        if (user_evt_cb[evt_id][i])
            handlers[cb_num++] = user_evt_cb[evt_id][i];
    }
    int_unlock(lock);

    for (int i = 0; i < cb_num; i++)
        handlers[i](evt_id, arg);

    return cb_num;
}

static void _bwifi_event_bh_handler(struct bwifi_bh_event *event_bh)
{
    int ret;
    int reset_type = 0;
    struct bwifi_event *event = NULL;
    bool sta_reconn;

    if (!event_bh || BWIFI_SYSTEM_EVENT_GET(event_bh->event.event_id) >= EVENT_MAX) {
        TRACE(0, "Invalid event!\n");
        return;
    }

    event = &event_bh->event;

    switch (event->event_id) {
    case EVENT_LMAC_FATAL_ERROR:
        TRACE(0, "Fatal error!!!\n");
        reset_type = FATAL_ERROR;
        wifi_user_event_cb(WIFI_USER_EVT_FATAL_ERROR, &event->event_info.fatal_err);

        if (wifi_user_event_cb(WIFI_USER_EVT_MAC_RESET_REQUEST, &reset_type) > 0) {
            /*
             * User layer take over the initiative of wifi reset.
             *
             * In the callback, user task should do:
             *  1. set tcpip(lwip) link down if it takes over;
             *  2. check reset reason if needed;
             *  3. call bwifi_reset(), which is blocked until wifi reset done;
             *  4. initiate reconnection;
             *  5. other user flow.
             */
            return;
        }

        /* Report Wi-Fi reset start event */
        wifi_user_event_cb(WIFI_USER_EVT_MAC_RESET_START, &reset_type);

        ret = _bwifi_reset(reset_type);

        /* Report Wi-Fi reset done event */
        wifi_user_event_cb(WIFI_USER_EVT_MAC_RESET_DONE, &ret);

#if LWIP_SUPPORT
        sta_reconn = event_bh->last_status[WIFI_IF_STATION] >= BWIFI_STATUS_GOT_IP;
#else
        sta_reconn = event_bh->last_status[WIFI_IF_STATION] >= BWIFI_STATUS_CONNECTED;
#endif
        if (sta_reconn && !ret && !g_reconnect_thread_running &&
            AUTO_CONNECT_CFG(WIFI_IF_STATION) && g_wifi_reconnect_retries) {
            if (wifi_reconn_thread_create() == NULL)
                TRACE(0, "create reconnect thread fail\n");
        }

#if defined(__AP_MODE__) && defined(__WIFI_SOFTAP_RECOVERY__)
        if ((event_bh->last_status[WIFI_IF_SOFTAP] == BWIFI_SOFTAP_STATUS_ON) &&
            !g_softap_recovery_running) {
            if (softap_recovery_thread_create() == NULL)
                TRACE(0, "create softap recovery thread fail\n");
        }
#endif

#if defined(__P2P_MODE_SUPPORT__) && defined(__WIFI_P2P_RECOVERY__)
        if ((event_bh->last_status[WIFI_IF_P2P] >= BWIFI_P2P_STATUS_CONNECTED) &&
            (event_bh->last_status[WIFI_IF_P2P] != BWIFI_P2P_STATUS_GO_STARTING))
            bwifi_p2p_recovery();
#endif
        break;

    case EVENT_STAMODE_SCAN_DONE:
        wifi_user_event_cb(WIFI_USER_EVT_SCAN_DONE, &event->event_info.scan_done.ap_num);
        break;

#ifdef WIFI_SCHED_SCAN
    case EVENT_STAMODE_SCHED_SCAN_DONE:
        wifi_user_event_cb(WIFI_USER_EVT_SCHED_SCAN_DONE, &event->event_info.sched_scan_done);
        break;
#endif /* WIFI_SCHED_SCAN */

    case EVENT_STAMODE_DISCONNECTED:
        wifi_user_event_cb(WIFI_USER_EVT_DISCONNECTED, &event->event_info.disconnected.reason);
#ifndef WIFI_SCHED_SCAN
        /* When sched scan is enabled, reconnection is taken over by the user: the application
         * is expected to trigger reconnection on its own (e.g. based on sched scan results). */
#if LWIP_SUPPORT
        sta_reconn = event_bh->last_status[WIFI_IF_STATION] >= BWIFI_STATUS_GOT_IP;
#else
        sta_reconn = event_bh->last_status[WIFI_IF_STATION] >= BWIFI_STATUS_CONNECTED;
#endif
        if (sta_reconn && !g_reconnect_thread_running &&
            AUTO_CONNECT_CFG(WIFI_IF_STATION) && g_wifi_reconnect_retries) {
            if (wifi_reconn_thread_create() == NULL)
                TRACE(0, "create reconnect thread fail\n");
        }
#endif /* !WIFI_SCHED_SCAN */
        break;

    case EVENT_STAMODE_CONNECTING:
        wifi_user_event_cb(WIFI_USER_EVT_CONN_INTER_STATE, &event->event_info.connecting);
        break;

    case EVENT_STAMODE_CONNECTED:
        wifi_user_event_cb(WIFI_USER_EVT_CONNECTED, event->event_info.connected.bssid);
        break;

#if LWIP_SUPPORT
    case EVENT_STAMODE_GOT_IP:
        {
            struct ip_info ip_info = {
                .ip = event->event_info.got_ip.ip,
                .netmask = event->event_info.got_ip.mask,
                .gw = event->event_info.got_ip.gw,
            };
            wifi_user_event_cb(WIFI_USER_EVT_GOT_IP, &ip_info);
        }
        break;
#endif

    case EVENT_STAMODE_WPS_CONNECTED:
        ret = _bwifi_disconnect(WIFI_IF_STATION);
        if (!ret && !g_reconnect_thread_running &&
            AUTO_CONNECT_CFG(WIFI_IF_STATION) && g_wifi_reconnect_retries) {
            if (wifi_reconn_thread_create() == NULL)
                TRACE(0, "wps create reconnect thread fail\n");
        }
        break;

    case EVENT_STAMODE_ROAM_COMPLETE:
        wifi_user_event_cb(WIFI_USER_EVT_ROAM_COMPLETE,
                           event->event_info.roam_complete.bssid);
        break;

#ifdef __AP_MODE__
    case EVENT_SAPMODE_AP_STARTED:
        wifi_user_event_cb(WIFI_USER_EVT_AP_ENABLED, NULL);
        break;

    case EVENT_SAPMODE_AP_STOPPED:
        wifi_user_event_cb(WIFI_USER_EVT_AP_DISABLED, NULL);
        break;

    case EVENT_SAPMODE_STA_CONNECTED:
        wifi_user_event_cb(WIFI_USER_EVT_AP_STA_CONNECTED,
                           &(event->event_info.sta_connected));
        break;

    case EVENT_SAPMODE_STA_DISCONNECTED:
        wifi_user_event_cb(WIFI_USER_EVT_AP_STA_DISCONNECTED,
                           &(event->event_info.sta_disconnected));
        break;
#endif

    case EVENT_COEX_MODE_CHANGE:
        wifi_user_event_cb(WIFI_USER_EVT_COEX_MODE_CHANGE,
                           &event->event_info.coex_mode.mode);
        break;

#ifdef __P2P_MODE_SUPPORT__
    case EVENT_P2PMODE_EVENT:
        wifi_user_event_cb(WIFI_USER_EVT_P2PMODE_EVENT,
                           &event->event_info.p2p_event);
        break;
#endif

#ifdef __AWARE_MODE_SUPPORT__
    case EVENT_NAN_EVENT:
        bwifi_aware_event_process(&event->event_info.nan_event);
        break;
#endif

    case EVENT_WORK_CHANNEL_NOTIFY:
        if (event->event_info.notify_channel.if_type == WIFI_IF_STATION) {
            wifi_user_event_cb(WIFI_USER_EVT_WORK_CHANNEL_CHANGE,
                               &event->event_info.notify_channel.channel);
        }
#ifdef __P2P_MODE_SUPPORT__
        else if (event->event_info.notify_channel.if_type == WIFI_IF_P2P) {
            wifi_user_event_cb(WIFI_USER_EVT_WORK_CHANNEL_CHANGE,
                               &event->event_info.notify_channel.channel);
        }
#endif
        break;

#ifdef __WIFI_RM_EXTEND__
    case EVENT_RADIO_MEASURE_NOTIFY:
        if (wifi_user_event_cb(WIFI_USER_EVT_RM_EXT_EVENT, &event->event_info.rm_event) == 0) {
            BWIFI_RADIO_MEASURE_EVENT_T *radio_event = &event->event_info.rm_event;
            if (radio_event->event_id == EVENT_RM_EXT_CCA_BUSY_IND) {
                BWIFI_EVENT_CCA_BUSY_IND_T *cca =
                    (BWIFI_EVENT_CCA_BUSY_IND_T *)&radio_event->event_info;
                TRACE(0, "%s, freq:%d busy_time:%d detect_time:%d ratio:%d/1000\n",
                      __func__, cca->freq, cca->cca_busy_us, cca->cca_detect_us,
                      cca->cca_detect_us ? (1000 * cca->cca_busy_us / cca->cca_detect_us) : 0);
            }
        }
        break;
#endif
#ifdef WIFI_WAKEUP_SRC_DIAG
    case EVENT_WAKEUP_SRC_NOTIFY:
        wifi_user_event_cb(WIFI_USER_EVT_WAKEUP_SRC, &event->event_info.wakeup_src);
        break;
#endif

    default:
        break;
    }
}

int bwifi_send_event(BWIFI_SYSTEM_EVENT_T *event)
{
    return bwifi_mgmt_send_event(event);
}

int bwifi_event_bh_send(struct bwifi_bh_event *event_bh)
{
    osStatus_t ret;

    if (event_bh == NULL)
        return BWIFI_R_INVALID_ARG;

    if (!net_link_add_msg(&g_wifi_event_link_mgr)) {
        TRACE(0, "%s, wifi is not init", __func__);
        return BWIFI_R_NOT_INITED;
    }

    ret = osMessageQueuePut(g_wifi_event_queue, &event_bh, 0, osWaitForever);
    if (ret) {
        TRACE(0, "bwifi send event fail\n");
        net_link_del_msg(&g_wifi_event_link_mgr);
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

static void wifi_event_bh_thread_stop(void)
{
    struct bwifi_bh_event *event_bh;

    /* Close the queue and handle the remaining messages */
    net_link_set_close(&g_wifi_event_link_mgr);

    while (!(net_link_check_idle(&g_wifi_event_link_mgr) &&
           (osMessageQueueGetCount(g_wifi_event_queue) == 0))) {
        osStatus_t status = osMessageQueueGet(g_wifi_event_queue, &event_bh, NULL, 100);
        if (status != osOK)
            continue;

        _bwifi_event_bh_handler(event_bh);
        free(event_bh);

        net_link_del_msg(&g_wifi_event_link_mgr);
    }
}

static void wifi_event_bh_thread(void *argument)
{
    struct bwifi_bh_event *event_bh;

    while (1) {
        osStatus_t status = osMessageQueueGet(g_wifi_event_queue, &event_bh, NULL, osWaitForever);
        if (status != osOK)
            continue;

        if (event_bh->event.event_id == EVENT_WIFI_DEINIT) {
            net_link_del_msg(&g_wifi_event_link_mgr);
            break;
        }

        _bwifi_event_bh_handler(event_bh);
        free(event_bh);
        net_link_del_msg(&g_wifi_event_link_mgr);
    }

    /* Stop the thread and handle the remaining messages */
    wifi_event_bh_thread_stop();

    TRACE(0, "wifi deinit event done event_thread Exit\n");

    osThreadExit();
}

static int _bwifi_event_task_init(void)
{
    int ret = BWIFI_R_MEMORY_ERROR;
    osThreadAttr_t attr = {
        .name = "wifi_event",
        .stack_size = BWIFI_EVENT_TASK_SZ,
        .priority = osPriorityAboveNormal,
    };

    if (net_link_mgr_init(&g_wifi_event_link_mgr)) {
        TRACE(0, "%s initialize link manager failed!", __func__);
        return BWIFI_R_MEMORY_ERROR;
    }

    g_wifi_event_queue = osMessageQueueNew(BWIFI_EVENT_QUEUE_SIZE, sizeof(struct bwifi_bh_event *), NULL);
    if (g_wifi_event_queue == NULL) {
        TRACE(0, "%s, create message queue fail\n", __func__);
        goto create_queue_fail;
    }

    g_wifi_event_bh_thread_id = osThreadNew(wifi_event_bh_thread, NULL, &attr);
    if (g_wifi_event_bh_thread_id == NULL) {
        TRACE(0, "%s, create wifi event thread fail\n", __func__);
        goto create_thread_fail;
    }

    net_link_mgr_start(&g_wifi_event_link_mgr);

    return BWIFI_R_OK;

create_thread_fail:
    osMessageQueueDelete(g_wifi_event_queue);
    g_wifi_event_queue = NULL;
create_queue_fail:
    net_link_mgr_deinit(&g_wifi_event_link_mgr);

    return ret;
}

static void _bwifi_event_task_deinit(void)
{
    int ret;
    struct bwifi_bh_event event_bh = { .event.event_id = EVENT_WIFI_DEINIT, };

    ret = bwifi_event_bh_send(&event_bh);
    if (ret) {
        TRACE(0,"%s send deinit event fail:%d\n", __func__, ret);
        return;
    }

    net_link_mgr_stop(&g_wifi_event_link_mgr);

    g_wifi_event_bh_thread_id = NULL;

    osMessageQueueDelete(g_wifi_event_queue);
    g_wifi_event_queue = NULL;

    net_link_mgr_deinit(&g_wifi_event_link_mgr);

    TRACE(0, "bwifi_event_task_deinit\n");
}

bool bwifi_init_done(void)
{
    return g_net_inited;
}

int bwifi_init(void)
{
    int ret;

    if (!g_init_mutex) {
        g_init_mutex = osMutexNew(&g_init_mutex_attr);
        ASSERT(g_init_mutex, "%s, wifi init mutex create fail", __func__);
    }

    osMutexAcquire(g_init_mutex, osWaitForever);

    if (g_net_inited)
        goto out;

    if (_bwifi_event_task_init()) {
        TRACE(0, "create wifi event thread fail\n");
        ret = BWIFI_R_MEMORY_ERROR;
        goto event_bh_thread_fail;
    }

    ret = bwifi_mgmt_thread_init();
    if (ret)
        goto mgmt_thread_fail;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_WIFI_INIT, 0, NULL, NULL);
    if (ret)
        goto init_fail;

#ifdef __AIOT_NET_DEBUG__
    ret = print_wifi_linkinfo();
    if (ret) {
        TRACE(0, "linkinfo init fail\n");
        goto linkinfo_init_fail;
    }
#endif

#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_init(COEX_SRV_USER_WIFI);
#endif

    g_net_inited = true;

out:
    osMutexRelease(g_init_mutex);

    return BWIFI_R_OK;

#ifdef __AIOT_NET_DEBUG__
    kill_linkinfo_thread();
linkinfo_init_fail:
#endif
init_fail:
    bwifi_mgmt_thread_deinit();
mgmt_thread_fail:
    _bwifi_event_task_deinit();
event_bh_thread_fail:
    osMutexRelease(g_init_mutex);

    return ret;
}

int bwifi_deinit(uint8_t flag)
{
    osMutexAcquire(g_init_mutex, osWaitForever);

    if (!g_net_inited)
        goto out;

    g_net_inited = false;

#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_deinit(COEX_SRV_USER_WIFI);
#endif

#ifdef __AIOT_NET_DEBUG__
    kill_linkinfo_thread();
#endif

    memset(&g_auto_connect, 0, sizeof(g_auto_connect));

    bwifi_mgmt_send_req(BWIFI_REQ_WIFI_DEINIT, 0, &flag, NULL);

    bwifi_mgmt_thread_deinit();

    _bwifi_event_task_deinit();

    TRACE(0, "bwifi deinit done.\n");

out:
    osMutexRelease(g_init_mutex);

    return BWIFI_R_OK;
}

static int _bwifi_reset(int type)
{
    int ret;

#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_deinit(COEX_SRV_USER_WIFI);
#endif

    ret = bwifi_mgmt_send_req(BWIFI_REQ_RESET, 0, &type, NULL);
    if (ret)
        return ret;

#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_init(COEX_SRV_USER_WIFI);
#endif

    return BWIFI_R_OK;
}

int bwifi_reset(void)
{
    if (!g_net_inited)
        return BWIFI_R_NOT_INITED;

    return _bwifi_reset(USER_REQUEST);
}

int bwifi_power_on(uint8_t onoff)
{
    int ret;
    bool notify_disconn = false;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_POWER_ON, 0, &onoff, &notify_disconn);

    if (!ret && notify_disconn) {
        uint16_t evt = 0x03;
        wifi_user_event_cb(WIFI_USER_EVT_DISCONNECTED, &evt);
    }

    return ret;
}


/********************************************************************************
 * Coex command
 *******************************************************************************/

#ifdef WIFI_BT_COEX_SUPPORT
static int _bwifi_do_coex_cmd(struct coex_cmd_param *param)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_COEX, 0, param, NULL);
}

void alsa_resample_hook(uint8_t state, void *user_arg)
{
    struct coex_cmd_param param;
    uint32_t epta_state[2] = {0};

    epta_state[COEX_NOTIFY_STAT_OFFSET] = state ? EPTA_STATE_WIFI_TTS_END : EPTA_STATE_WIFI_TTS_START;
    epta_state[COEX_NOTIFY_TYPE_OFFSET] = 0xff;
    param.id = COEX_EPTA_STAT_NOTIFY;
    param.value = epta_state;
    param.len = COEX_NOTIFY_MAX_LEN;

    TRACE(0, "alsa hook state = %d\n", state);

    _bwifi_do_coex_cmd(&param);
}

void bwifi_set_epta_param(int wifi_dur, int bt_dur, int mode)
{
    uint32_t value[3];
    struct coex_cmd_param param;

    /* Check if need to notify the BT */
    if (mode & (1 << 12)) {
        mode &= ~(1 << 12);
        uint8_t coex_mode = (mode & (1 << 10)) ? 1 : 0;
        wifi_user_event_cb(WIFI_USER_EVT_COEX_MODE_CHANGE, &coex_mode);
    }

    value[0] = wifi_dur;
    value[1] = bt_dur;
    value[2] = mode;

    param.id = COEX_EPTA_CONFIG;
    param.value = value;
    param.len = sizeof(value) / sizeof(value[0]);

    _bwifi_do_coex_cmd(&param);
}

void bwifi_bt_state_notify(int state)
{
    struct coex_cmd_param param;
    uint32_t epta_param[COEX_NOTIFY_MAX_LEN] = {0};

    TRACE(0, "BT state notify %d\n", state);

    epta_param[COEX_NOTIFY_STAT_OFFSET] = state;
    epta_param[COEX_NOTIFY_TYPE_OFFSET] = 0xff;
    param.id = COEX_EPTA_STAT_NOTIFY;
    param.value = epta_param;
    param.len = COEX_NOTIFY_MAX_LEN;

    _bwifi_do_coex_cmd(&param);
}

int bwifi_coex_test_cmd(uint32_t *value, uint8_t len)
{
    struct coex_cmd_param param;

    if (!value || !len)
        return BWIFI_R_INVALID_ARG;

    if (value[0] == COEX_EPTA_CONFIG && len == 4)
        bwifi_set_epta_param(value[1], value[2], value[3]);

    param.id = COEX_TEST;
    param.value = value;
    param.len = len;

    return _bwifi_do_coex_cmd(&param);
}

#if (WIFI_BT_COEX_VER == 2)
int bwifi_coex_set_wifi_pri_map(uint16_t type, uint8_t priority)
{
    struct coex_cmd_param param;
    uint32_t value[2];

    value[0] = type;
    value[1] = priority;

    param.id = COEX_SET_WIFI_PRI_MAP;
    param.value = value;
    param.len = sizeof(value) / sizeof(value[0]);

    return _bwifi_do_coex_cmd(&param);
}
#endif
#endif /* WIFI_BT_COEX_SUPPORT */

/********************************************************************************
 * No sub-id command
 *******************************************************************************/

int bwifi_switch_channel(BWIFI_INTF_TYPE_T iftype, uint8_t prim20_channel, uint8_t bandwidth,
                         uint8_t csa_count, bool is_6ghz)
{
    TRACE(0, "%s iftype:%d, csa_count:%d, prim20_channel:%d, bandwidth:%d, is_6ghz:%d\n",
          __func__, iftype, csa_count, prim20_channel, bandwidth, is_6ghz);

    return bwifi_mgmt_send_req(BWIFI_REQ_SWITCH_CHANNEL, 0,
                               &BWIFI_ARGS(&iftype, &prim20_channel, &bandwidth, &csa_count, &is_6ghz),
                               NULL);
}

int bwifi_send_mgmt_frame(BWIFI_INTF_TYPE_T iftype, const uint8_t *data,
                          size_t len, int noack, uint8_t chan)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_SEND_MGMT_FRAME, 0,
                               &BWIFI_ARGS(&iftype, (void *)data, &len, &noack, &chan),
                               NULL);
}

int bwifi_str_cmd(uint8_t type, char *cmd_buf, char *rsp_buf, size_t rsp_size)
{
    if (!cmd_buf || !rsp_buf)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_STR_CMD, 0,
                               &BWIFI_ARGS(&type, cmd_buf, rsp_buf, &rsp_size),
                               NULL);
}

int bwifi_dat_cmd(uint8_t type, uint8_t *data_buf, size_t buf_len)
{
    int ret;

    if (!data_buf || !buf_len)
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_DAT_CMD, 0, &BWIFI_ARGS(&type, data_buf, &buf_len), NULL);

    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_trigger_send(const uint8_t *data, int data_len, int info_oft)
{
#ifdef WIFI_LOW_LATENCY
    return BWIFI_HAL_API_CALL(trigger_send, WIFI_IF_SOFTAP, (uint32_t)data, data_len, info_oft);
#else
    return bwifi_mgmt_send_req(BWIFI_REQ_TRIGGER_SEND, 0,
                               &BWIFI_ARGS((void *)data, &data_len, &info_oft),
                               NULL);
#endif
}

int bwifi_burst_tx_send(void *list, uint64_t timestamp)
{
#ifdef WIFI_LOW_LATENCY
    return BWIFI_HAL_API_CALL(burst_tx_send, list, timestamp);
#else
    return bwifi_mgmt_send_req(BWIFI_REQ_BURST_TX_SEND, 0,
                               &BWIFI_ARGS(list, &timestamp), NULL);
#endif
}

#ifdef CSI_REPORT
int bwifi_csi_cap_req(struct bwifi_csi_cap_req *req)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_CSI_CAP_REQ, 0, req, NULL);
}
#endif

/********************************************************************************
 * Ext vendor command
 *******************************************************************************/

int bwifi_ext_vendor_cmd(struct ext_vendor_cmd_info_hdr *hdr)
{
    if (hdr == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_EXT_VDR_CMD, 0, hdr, NULL);
}

#ifdef ADVANCED_CSA_SUPPORT
int bwifi_set_csa_mode(uint8_t csa_mode, uint32_t sched_time)
{
    struct set_csa_mode cmd = {0};

    cmd.hdr.cmd_id = SET_CSA_MODE;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);
    cmd.csa_mode = csa_mode;
    cmd.sched_time = sched_time;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}
#endif

#ifdef WIFI_NARROW_BW_SUPPORT
int bwifi_vendor_set_narrow_bw(uint8_t bw, uint8_t mode)
{
    struct narrow_bw_cfg cmd = {0};

    cmd.hdr.cmd_id = SET_NARROW_BW;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.bw = bw;
    cmd.mode = mode;

#ifdef WIFI_LOW_LATENCY
    return BWIFI_HAL_API_CALL(ext_vendor_cmd, &cmd.hdr) ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
#else
    return bwifi_ext_vendor_cmd(&cmd.hdr);
#endif
}
#endif

int bwifi_vendor_set_hw_bssid(uint8_t *bssid)
{
    struct set_hw_bssid_cfg cmd = {0};

    if (!bssid)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = SET_HW_BSSID;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    memcpy(cmd.hw_bssid, bssid, ETH_ALEN);

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int bwifi_vendor_set_key(BWIFI_INTF_TYPE_T iftype, uint8_t key_idx, uint8_t cipher, uint8_t *key,
                        int key_len, uint8_t *seq, int seq_len, uint8_t *mac_addr)
{
    int ret = -1;
    struct set_key_cfg *cmd;

    if ((!key && key_len) || (key && !key_len) || (seq && !seq_len) || (!seq && seq_len))
        return BWIFI_R_INVALID_ARG;

    cmd = malloc(sizeof(struct set_key_cfg) + key_len + seq_len + ETH_ALEN);
    if (!cmd)
        return BWIFI_R_MEMORY_ERROR;

    cmd->hdr.cmd_id = SET_WIFI_KEY;
    cmd->hdr.cmd_len = sizeof(*cmd) - sizeof(cmd->hdr) + key_len + seq_len + ETH_ALEN;

    cmd->vif_type = iftype;
    cmd->mac = (uint8_t *)(cmd + 1);
    cmd->cipher = cipher;
    cmd->key_idx = key_idx;
    cmd->key = (uint8_t *)(cmd->mac + ETH_ALEN);
    cmd->key_len = key_len;
    cmd->seq = (uint8_t *)(cmd->key + key_len);
    cmd->seq_len = seq_len;
    if (mac_addr != NULL) {
        memcpy((uint8_t *)cmd->mac, mac_addr, ETH_ALEN);
    } else {
        cmd->mac = NULL;
    }
    if (key)
        memcpy((uint8_t *)cmd->key, key, key_len);
    if (seq)
        memcpy((uint8_t *)cmd->seq, seq, seq_len);

    ret = bwifi_ext_vendor_cmd(&cmd->hdr);
    free(cmd);
    return ret;
}

int bwifi_vendor_custom_ie_add(const uint8_t *ie_info, uint8_t ie_length, uint16_t trans_type)
{
    struct set_wifi_ext_custom_ie *cmd;
    int ret = -1;

    if (!ie_info || !ie_length)
        return BWIFI_R_INVALID_ARG;

    cmd = malloc(sizeof(struct set_wifi_ext_custom_ie) + ie_length);
    if (!cmd)
        return BWIFI_R_MEMORY_ERROR;

    cmd->hdr.cmd_id = SET_WIFI_EXT_CUSTOM_IE;
    cmd->hdr.cmd_len = sizeof(*cmd) - sizeof(cmd->hdr) + ie_length;

    cmd->trans_type = trans_type;
    cmd->ie_info_len = ie_length;
    memcpy(cmd->ie_info, ie_info, ie_length);

    ret = bwifi_ext_vendor_cmd(&cmd->hdr);
    free(cmd);

    return ret;
}

int bwifi_vendor_custom_ie_del(uint16_t trans_type)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = DEL_WIFI_EXT_CUSTOM_IE;
    hdr.val = (uint32_t)trans_type;

    return bwifi_ext_vendor_cmd(&hdr);
}

int bwifi_set_lmac_module_log_level(char *module, int level)
{
    struct lmac_log_level cmd = {0};

    if (!module || strlen(module) > LMAC_MAC_MODULE_LEN)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = SET_LMAC_LOG_LEVEL;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    strcpy(cmd.module, module);
    cmd.module[strlen(module)] = 0;
    cmd.level = level;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

#ifdef DUMP_DEV_LOG_TO_DRIVER
int bwifi_set_lmac_log_mode(uint8_t log_mode)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = SET_LMAC_LOG_MODE;
    hdr.val = log_mode;

    return bwifi_ext_vendor_cmd(&hdr);
}
#endif

int bwifi_set_vif_info(int vif_idx, size_t offset, size_t value_len, void *value)
{
    int ret = -1;
    struct set_lmac_vif_info *cmd;

    if (!value)
        return BWIFI_R_INVALID_ARG;

    cmd = malloc(sizeof(struct set_lmac_vif_info) + value_len);
    if (!cmd)
        return BWIFI_R_MEMORY_ERROR;

    cmd->hdr.cmd_id = SET_VIF_INFO;
    cmd->hdr.cmd_len = sizeof(*cmd) - sizeof(cmd->hdr) + value_len;

    cmd->vif_idx = vif_idx;
    cmd->offset = offset;
    cmd->len = value_len;
    memcpy(cmd->value, value, value_len);

    ret = bwifi_ext_vendor_cmd(&cmd->hdr);
    free(cmd);

    return ret;
}

#ifdef STA_HAS_P2P_CAPA
int bwifi_change_vif_type(int vif_idx, BWIFI_INTF_WORK_TYPE_T iftype)
{
    struct change_lmac_vif_type cmd = {0};
    int ret;

    if (bwifi_get_current_status() != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    cmd.hdr.cmd_id = CHANGE_VIF_TYPE;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.vif_idx = vif_idx;
    cmd.vif_type = iftype;

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);

#ifdef WIFI_ADD_EXT_VENDOR_IE
    if (ret == BWIFI_R_OK && iftype == WIFI_IF_WORK_P2P_GC) {
        // Add the WPS and P2P IE elements.
        wifi_ext_custom_set_wps_probe_ie(true);
        wifi_ext_custom_set_p2p_probe_ie(true);
        wifi_ext_custom_set_p2p_assoc_ie(true);
    } else if (ret == BWIFI_R_OK && iftype == WIFI_IF_WORK_STATION) {
        // Delete the WPS and P2P IE elements.
        wifi_ext_custom_set_wps_probe_ie(false);
        wifi_ext_custom_set_p2p_probe_ie(false);
        wifi_ext_custom_set_p2p_assoc_ie(false);
    }
#endif

    return ret;
}
#endif

int bwifi_vendor_get_mac_capa(struct bwifi_mac_config *info)
{
    struct get_wifi_mac_capa cmd = {0};
    int ret;

    if (!info)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = GET_WIFI_MAC_CAPA | VENDOR_CMD_GET_INFO;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);
    if (!ret)
        memcpy(info, &cmd.mac_config, sizeof(struct bwifi_mac_config));

    return ret;
}

int bwifi_set_debug_gpio(uint8_t enable, uint8_t *gpio_pin, int count)
{
    struct set_wifi_gpio cmd = {0};

    if (!gpio_pin || count <= 0)
        return BWIFI_R_INVALID_ARG;

    if (count > WIFI_DBG_GPIO_MAX_CNT)
        count = WIFI_DBG_GPIO_MAX_CNT;

    cmd.hdr.cmd_id = SET_WIFI_DBG_GPIO;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.enable = enable;
    memcpy(cmd.gpio, gpio_pin, count);
    cmd.valid_cnt = count;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

#ifdef __WIFI_RM_EXTEND__
int bwifi_radio_measure(BWIFI_INTF_TYPE_T iftype, struct radio_measure_param *param)
{
    struct radio_measure_req cmd = {0};

    if (iftype >= WIFI_IF_MAX)
        return BWIFI_R_INVALID_ARG;

    if (!param || (param->rm_type >= RADIO_MEASURE_MAX))
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = RADIO_MEASURE_EXTEND;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.iftype = iftype;
    cmd.param = *param;

#ifdef WIFI_LOW_LATENCY
    return BWIFI_HAL_API_CALL(ext_vendor_cmd, &cmd.hdr) ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
#else
    return bwifi_ext_vendor_cmd(&cmd.hdr);
#endif
}
#endif

int bwifi_trigger_lmac_crash(uint8_t ops)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = TRIGGER_LMAC_CRASH;
    hdr.val = ops;

    return bwifi_ext_vendor_cmd(&hdr);
}

int bwifi_fix_policy_table_set(uint8_t enable, uint32_t value)
{
    struct bwifi_fix_policy_table_req cmd = {0};
    int ret = 0;

    cmd.hdr.cmd_id = WIFI_FIX_POLICY_TABLE;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.cfg.enable = enable;
    cmd.cfg.policy_table_ptr = value;

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);
    return ret;
}

int bwifi_bss_color_phy_cfg_set(uint32_t cfg0, uint32_t cfg1, uint32_t cfg2)
{
    struct bwifi_bss_color_phy_cfg_req cmd = {0};
    int ret = 0;

    cmd.hdr.cmd_id = WIFI_BSS_COLOR_PHY_CFG;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.cfg.cfg0 = cfg0;
    cmd.cfg.cfg1 = cfg1;
    cmd.cfg.cfg2 = cfg2;

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);
    return ret;
}

int bwifi_nav_cfg_set(uint32_t cfg0, uint32_t cfg1, uint32_t cfg2)
{
    struct bwifi_nav_cfg_req cmd = {0};
    int ret = 0;

    cmd.hdr.cmd_id = WIFI_NAV_CFG;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.cfg.nav_cfg_dr = cfg0;
    cmd.cfg.nav_cfg_offset = cfg1;
    cmd.cfg.nav_cfg_offset_max = cfg2;

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);
    return ret;
}

#ifdef WIFI_HW_ADAPTIVE_CCA
int bwifi_enable_hw_adaptive_cca(uint8_t enable)
{
    struct hw_adaptive_cca_req cmd = {0};

    cmd.hdr.cmd_id = HW_ADAPT_CCA_REQ;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);
    cmd.hdr.val = HW_ADAPT_CCA_ENABLE;

    cmd.opt.enable = enable;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int bwifi_config_hw_adaptive_cca(struct hw_adaptive_cca_params *params)
{
    struct hw_adaptive_cca_req cmd = {0};

    if (!params)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = HW_ADAPT_CCA_REQ;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);
    cmd.hdr.val = HW_ADAPT_CCA_CONFIG;

    cmd.opt.params = *params;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}
#endif /* WIFI_HW_ADAPTIVE_CCA */

int bwifi_set_tsf_sw_update(uint8_t en)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = SET_TSF_SW_UPDATE;
    hdr.val = en;

    return bwifi_ext_vendor_cmd(&hdr);
}

int bwifi_set_freq_shift_1M(uint8_t en)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = SET_FREQ_SHIFT;
    hdr.val = en;

    return bwifi_ext_vendor_cmd(&hdr);
}

#ifdef WIFI_ACKINFO
int bwifi_enable_ackinfo(uint8_t mode)
{
    struct ackinfo_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_ACKINFO_REQ;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);
    cmd.hdr.val = ACKINFO_ENABLE;

    cmd.opt.mode = mode;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int bwifi_set_ackinfo(uint32_t val)
{
    struct ackinfo_req cmd = {0};

    cmd.hdr.cmd_id = WIFI_ACKINFO_REQ;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);
    cmd.hdr.val = ACKINFO_SET;

    cmd.opt.ackinfo = val;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}
#endif /* WIFI_ACKINFO */

#ifdef WIFI_HT_GF
int bwifi_set_ht_gf(uint8_t en)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = SET_HT_GF;
    hdr.val = en;

    return bwifi_ext_vendor_cmd(&hdr);
}
#endif

#ifdef WIFI_AGC_DYN_UPDATE
int bwifi_update_agc_bin(uint8_t idx)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = UPDATE_AGC_BIN;
    hdr.val = idx;

    return bwifi_ext_vendor_cmd(&hdr);
}
#endif

int bwifi_set_phy_misc_config(uint16_t type, uint16_t val)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = SET_PHY_MISC_CONFIG;
    hdr.val  = val;
    hdr.val |= (uint32_t)type << 16;

    return bwifi_ext_vendor_cmd(&hdr);
}

int bwifi_set_mac_misc_config(uint16_t type, uint16_t val)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = SET_MAC_MISC_CONFIG;
    hdr.val  = val;
    hdr.val |= (uint32_t)type << 16;

    return bwifi_ext_vendor_cmd(&hdr);
}

#ifdef WIFI_LOGIC_DBG
int bwifi_set_logic_dbg_param(bool start, uint8_t report_types)
{
    struct set_logic_dbg_cfg cmd = {0};

    cmd.hdr.cmd_id = SET_LOGIC_DBG_PARAM;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.start = start;
    cmd.report_types = report_types;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int bwifi_get_logic_dbg_param(bool *start, uint8_t *report_types)
{
    struct get_logic_dbg_cfg cmd = {0};
    int ret;

    if (!start || !report_types)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = GET_LOGIC_DBG_PARAM | VENDOR_CMD_GET_INFO;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);
    if (!ret) {
        *start = cmd.start;
        *report_types = cmd.report_types;
    }

    return ret;
}
#endif /* WIFI_LOGIC_DBG */

int bwifi_get_fw_sys_stats(struct bwifi_fw_sys_stats *info)
{
    struct get_fw_sys_stats cmd = {0};
    int ret;

    if (!info)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = GET_FW_SYS_STATS | VENDOR_CMD_GET_INFO;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);
    if (!ret)
        memcpy(info, &cmd.stats, sizeof(struct bwifi_fw_sys_stats));

    return ret;
}

int bwifi_get_chan_survey(struct bwifi_chan_survey_info *survey, int max_cnt)
{
    struct bwifi_chan_survey_req *cmd;
    int ret, cnt;
    size_t payload_len;

    if (survey == NULL || max_cnt <= 0 || max_cnt > BWIFI_SURVEY_MAX_CNT)
        return BWIFI_R_INVALID_ARG;

    /* payload_len = fixed part (excluding the shared hdr) + @max_cnt entries.
     * sizeof()/offsetof() are equivalent because survey[] is the trailing
     * flexible array; @max_cnt was validated above. */
    payload_len = (size_t)(sizeof(struct bwifi_chan_survey_req) -
                           sizeof(struct ext_vendor_cmd_info_hdr)) +
                  (size_t)max_cnt * sizeof(struct bwifi_chan_survey_info);

    /* zeroed buffer keeps any unfilled survey[] slot zeroed for the caller. */
    cmd = malloc(sizeof(struct ext_vendor_cmd_info_hdr) + payload_len);
    if (!cmd)
        return BWIFI_R_MEMORY_ERROR;

    memset(cmd, 0, sizeof(struct ext_vendor_cmd_info_hdr) + payload_len);
    cmd->hdr.cmd_id = GET_CHAN_SURVEY | VENDOR_CMD_GET_INFO;
    cmd->hdr.cmd_len = payload_len;
    cmd->max_cnt = max_cnt;
    cmd->out_cnt = 0;

    ret = bwifi_ext_vendor_cmd(&cmd->hdr);
    if (!ret) {
        cnt = cmd->out_cnt;
        if (cnt < 0)
            cnt = 0;
        else if (cnt > max_cnt)
            cnt = max_cnt;

        memcpy(survey, cmd->survey, (size_t)cnt * sizeof(struct bwifi_chan_survey_info));
        free(cmd);
        return cnt;
    }

    free(cmd);
    return ret;
}

int bwifi_diag(char *cmd_buf)
{
    struct set_wifi_diag cmd = {0};

    if (!cmd_buf || strlen(cmd_buf) > WIFI_DIAG_CMD_BUF_LEN)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = SET_WIFI_DIAG_CMD;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    strcpy(cmd.cmd_buf, cmd_buf);
    cmd.cmd_buf[strlen(cmd_buf)] = 0;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int bwifi_mib2_dbg_cfg(uint8_t cfg)
{
    struct mib2_dbg_cfg cmd = {0};
    int ret = 0;

    cmd.hdr.cmd_id = MIB2_DBG_CFG;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);
    cmd.cfg = cfg;

    if (cfg == 0)
        cmd.hdr.cmd_id |= VENDOR_CMD_GET_INFO;

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);
    if (cfg == 0)
        DUMP32("%08x ", cmd.mib2_dbginfo, 16);

    return ret;
}

int bwifi_read_fw_mem(uint32_t addr, uint32_t *value)
{
    struct fw_mem_access cmd = {0};
    int ret;

    if (!value)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = READ_FW_MEM | VENDOR_CMD_GET_INFO;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);
    cmd.addr = addr;

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);
    if (!ret)
        *value = cmd.value;

    return ret;
}

int bwifi_write_fw_mem(uint32_t addr, uint32_t value)
{
    struct fw_mem_access cmd = {0};

    cmd.hdr.cmd_id = WRITE_FW_MEM;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);
    cmd.addr = addr;
    cmd.value = value;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int bwifi_get_vif_tsf_offset(BWIFI_INTF_TYPE_T iftype, int64_t *tsf_oft)
{
    struct get_lmac_vif_tsf_oft cmd = {0};
    int ret;

    if (!tsf_oft)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = GET_VIF_TSF_OFFSET | VENDOR_CMD_GET_INFO;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);
    cmd.hdr.val = iftype;

    ret = bwifi_ext_vendor_cmd(&cmd.hdr);
    if (!ret)
        *tsf_oft = cmd.offset;

    return ret;
}

int bwifi_set_sleep_mode(enum wifi_sleep_config_item sleep_config_item, uint8_t val)
{
    struct wifi_set_sleep_mode cmd = {0};

    cmd.hdr.cmd_id = SET_WIFI_SLEEP_MODE;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.sleep_config_item = sleep_config_item;
    cmd.val = val;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int bwifi_set_user_sleep(bool enable, uint8_t ctrl_mode)
{
    struct wifi_user_sleep_cfg cmd = {0};

    cmd.hdr.cmd_id = SET_WIFI_USER_SLEEP;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.sleep_en = enable;
    cmd.fastctrl = ctrl_mode;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

#ifdef WIFI_PD_SLEEP
int bwifi_set_pd_sleep(uint8_t enable)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = SET_WIFI_PD_SLEEP;
    hdr.val = enable;

    return bwifi_ext_vendor_cmd(&hdr);
}
#endif

int bwifi_set_listen_interval(uint32_t value)
{
    int ret;
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = SET_LISTEN_INTERVAL;
    hdr.val = value;

    TRACE(0, "Set listen interval to %d\n", value);

    ret = bwifi_ext_vendor_cmd(&hdr);
    if (ret) {
        TRACE(0, "Failed to set listen interval!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

int bwifi_noa_gc_abs_extend(int abs_offset)
{
    struct noa_advanced_ps_req cmd = {0};

    cmd.hdr.cmd_id = NOA_ADVANCED_PS;
#ifdef STA_HAS_P2P_CAPA
    cmd.hdr.val = WIFI_IF_STATION;
#else
    cmd.hdr.val = WIFI_IF_P2P;
#endif
    cmd.hdr.cmd_len = sizeof(struct noa_advanced_ps_req) - sizeof(struct ext_vendor_cmd_info_hdr);

    cmd.param.abs_oft = abs_offset;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

#ifdef __AP_MODE__
int bwifi_vendor_softap_add_entry(struct bwifi_peer_info *info)
{
    struct wifi_adhoc_req cmd = {0};

    if (!info)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = SOFTAP_ADD_ENTRY;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    memcpy(&cmd.peer_info, info, sizeof(struct bwifi_peer_info));

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int bwifi_vendor_softap_del_entry(uint8_t *mac_addr)
{
    struct wifi_adhoc_req cmd = {0};

    if (!mac_addr)
        return BWIFI_R_INVALID_ARG;

    cmd.hdr.cmd_id = SOFTAP_DEL_ENTRY;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    memcpy(cmd.peer_info.mac_addr, mac_addr, ETH_ALEN);

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

int bwifi_vendor_switch_channel(const struct ch_switch_target *chs, uint8_t ch_cnt)
{
    struct wifi_adhoc_req cmd = {0};

    if (!chs || !ch_cnt) {
        return BWIFI_R_INVALID_ARG;
    }

    if (ch_cnt > WIFI_MAX_CHAN_SWITCH_NUM) {
        TRACE(0, "%s support maximum %d target channels at one time\n",
              __func__, WIFI_MAX_CHAN_SWITCH_NUM);
        return BWIFI_R_INVALID_ARG;
    }

    TRACE(0, "%s channel: %d bandwidth: %d is_6ghz: %d\n", __func__,
          chs[0].channel, chs[0].band_width, chs[0].is_6ghz);

    cmd.hdr.cmd_id = SWITCH_CHANNEL_BYPASS_CSA;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.switch_channel.ch_cnt = ch_cnt;
    memcpy(cmd.switch_channel.chs, chs, sizeof(struct ch_switch_target) * ch_cnt);

#ifdef WIFI_LOW_LATENCY
    return BWIFI_HAL_API_CALL(ext_vendor_cmd, &cmd.hdr) ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
#else
    return bwifi_ext_vendor_cmd(&cmd.hdr);
#endif
}

int bwifi_softap_tbtt_move(int32_t offset)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    if (offset == 0)
        return BWIFI_R_OK;

    hdr.cmd_id = SOFTAP_TBTT_MOVE;
    hdr.val = (uint32_t)offset;

    return bwifi_ext_vendor_cmd(&hdr);
}
#endif /* __AP_MODE__ */

#ifdef WIFI_BIGDATA_COLLECT
int bwifi_get_last_bss_info(struct bwifi_bss_bigdata *info)
{
    struct get_last_bss_info_req req = {0};
    int ret;

    if (!info)
        return BWIFI_R_INVALID_ARG;

    req.hdr.cmd_id = GET_LAST_BSS_INFO | VENDOR_CMD_GET_INFO;
    req.hdr.cmd_len = sizeof(req) - sizeof(req.hdr);

    ret = bwifi_ext_vendor_cmd(&req.hdr);
    if (!ret)
        memcpy(info, &req.info, sizeof(*info));

    return ret;
}
#endif

#ifdef WIFI_DIAG
int bwifi_get_fw_hang_info(struct bwifi_fw_hang_info *info)
{
    struct wifi_fw_info_req req = {0};
    int ret;

    if (!info)
        return BWIFI_R_INVALID_ARG;

    req.hdr.cmd_id = GET_FW_HANG_INFO | VENDOR_CMD_GET_INFO;
    req.hdr.cmd_len = sizeof(req) - sizeof(req.hdr);

    ret = bwifi_ext_vendor_cmd(&req.hdr);
    if (!ret)
        memcpy(info, &req.info, sizeof(*info));

    return ret;
}
#endif

#ifdef WIFI_BT_COEX_SUPPORT
int bwifi_dump_coex_win_stats(void)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = DUMP_COEX_WIN_STATS;

    return bwifi_ext_vendor_cmd(&hdr);
}
#endif

#ifdef WIFI_BT_P2P_TWS
int bwifi_tws_audio_switch(bool to_wifi)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = TWS_AUDIO_SWITCH;
    hdr.val = to_wifi;

    return bwifi_ext_vendor_cmd(&hdr);
}
#endif

#ifdef WIFI_WAKEUP_SRC_DIAG
int bwifi_set_wakeup_report(bool enable)
{
    struct ext_vendor_cmd_info_hdr hdr = {0};

    hdr.cmd_id = SET_WAKEUP_REPORT;
    hdr.val = enable ? 1 : 0;

    return bwifi_ext_vendor_cmd(&hdr);
}
#endif

int bwifi_add_ba(int vif_type, const uint8_t *mac_addr, uint8_t tid)
{
    struct set_add_ba_req req = {0};

    if (!mac_addr)
        return BWIFI_R_INVALID_ARG;

    req.hdr.cmd_id = ADD_BA;
    req.hdr.cmd_len = sizeof(req) - sizeof(req.hdr);
    req.vif_type = vif_type;
    req.tid = tid;
    memcpy(req.mac_addr, mac_addr, ETH_ALEN);

    return bwifi_ext_vendor_cmd(&req.hdr);
}

