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

#include "bwifi_interface.h"
#include "bwifi_interface_v1_i.h"
#include "net_debug.h"

#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "hal_timer.h"
#include "hal_bootmode.h"
#include "net_misc.h"
#include "net_system.h"
#if LWIP_ETHERNETIF
#include "bwifi_lwip.h"
#endif
#ifdef __P2P_MODE_SUPPORT__
#include "bwifi_p2p_interface.h"
#endif
#ifdef __WIFI_NVR_SUPPORT__
#include "nvrecord_wifi.h"
#endif

#if defined(WIFI_BT_COEX_SERVICE)
#include "coex_service_main.h"
#endif

#ifdef __AIOT_NET_DEBUG__
#include "wifi_linkinfo.h"
#endif
#include "bwifi_rxf.h"

#ifdef WIFI_ADD_EXT_VENDOR_IE
#include "wifi_ext.h"
#endif

#ifndef WIFI_CONNECT_RETRIES
#define WIFI_CONNECT_RETRIES   1
#endif

#ifndef WIFI_RECONNECT_RETRIES
#define WIFI_RECONNECT_RETRIES 100
#endif

#ifdef CUSTOM_FEATURE
#ifndef CUSTOM_FEATURE_MAC
#define CUSTOM_FEATURE_MAC
#endif
#endif

#ifdef CUSTOM_FEATURE_MAC /* To use macaddr of customers */
#define PATH_WIFI_MACADDR		"/efs/wifi/.mac.info"
#define PATH_WIFI_MACADDR_TMP	"/data/.mac.info"
#endif

#ifndef BWIFI_RECONN_TASK_SZ
#define BWIFI_RECONN_TASK_SZ (4*1024)
#endif

#ifndef BWIFI_EVENT_TASK_SZ
#define BWIFI_EVENT_TASK_SZ  (4*1024)
#endif

static bool _wifi_deinit = false;
static int  _wifi_reset = 0;
static bool _net_inited = false;
static int  _scan_result;
static bool _auto_connect = false;

static uint8_t _wifi_reconnect_retries = WIFI_RECONNECT_RETRIES;
static uint32_t _wifi_connect_timeout = 20000;
static bool _reconnect_thread_running = false;
static struct bwifi_network_config _last_network = {0};
struct ip_info _sta_current_ip;

static BWIFI_STATUS_T        _current_status = BWIFI_STATUS_IDLE;
static BWIFI_SOFTAP_STATUS_T _softap_status = BWIFI_SOFTAP_STATUS_OFF;
static BWIFI_CONNECT_INTER_STATE _wifi_connecting_state = INTER_STATE_INVALID;
static uint8_t _current_ch;
#if WIFI_NET_TOOL_SUPPORT
static int _bt_duration_set = 0xFFFF;
static int _wlan_duration_set = 0xFFFF;
#endif

static osSemaphoreId _scan_wait_sem = NULL;
osSemaphoreDef(_scan_wait_sem);

static osSemaphoreId _connect_wait_sem = NULL;
osSemaphoreDef(_connect_wait_sem);

static osSemaphoreId _disconnect_wait_sem = NULL;
osSemaphoreDef(_disconnect_wait_sem);

static osSemaphoreId _wifi_evt_task_exit_sem = NULL;
osSemaphoreDef(_wifi_evt_task_exit_sem);

static osThreadId     _wifi_event_thread_id = NULL;
osMailQDef(wifi_event_mail_q, 12, BWIFI_SYSTEM_EVENT_T);
static osMailQId      _wifi_event_mail_q_id = NULL;

static osMutexId_t  _wifi_status_change_mutex = NULL;
const  osMutexAttr_t wifi_status_change_mutex_attr = {
    "wifi_status_change_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

static osMutexId_t _wifi_reset_mutex = NULL;
const osMutexAttr_t _wifi_reset_mutex_attr = {
    "wifi_reset_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

static user_evt_handler_t user_evt_cb[WIFI_USER_EVT_MAX][WIFI_USER_EVT_SUBSCRIBER_CNT];

static const char *status2str[BWIFI_STATUS_END_DEF] = {
    "IDLE",
    "DISCONNECTING",
    "SCANNING",
    "CONNECTING",
    "WPS_CONNECTING",
    "CONNECTED",
    "DHCPING",
    "GOT_IP",
    "ONLINE_SCANNING"
};

#define PRINT_STATE_INFO do { \
            TRACE(0, "%s error state:%s\n", __func__, status2str[_current_status]); \
        } while (0)

static const char *interstate2str[INTER_STATE_END_DEF] = {
    "INVALID",
    "SCANNING",
    "AUTHENTICATING",
    "AUTH_REJECT",
    "AUTH_TIMEOUT",
    "ASSOCIATING",
    "ASSOC_REJECT",
    "ASSOC_TIMEOUT",
    "ASSOCIATED",
    "4WAY_HANDSHAKE",
    "HANDSHAKE_FAIL",
    "GROUP_HANDSHAKE"
};

static uint8_t _wifi_ps_cfg[4] = {0xFF, 0xFF, 0xFF, 0xFF}; /* Default PM config, unset value */

#ifdef __SET_BROADCAST_FILTER__
static uint8_t _wifi_lp_bcast_filter = 0xFF;
#endif
#ifdef __SET_ARP_OFFLOAD__
static uint8_t _wifi_lp_arp_offload = 0xFF;
#endif

#if defined(CUSTOM_FEATURE_MAC) || defined(CUSTOM_FEATURE)
int access_file(char *path, char *buffer, int size, int isRead);
#endif

static int wifi_user_event_cb(WIFI_USER_EVT_ID evt_id, void *arg)
{
    user_evt_handler_t handlers[WIFI_USER_EVT_SUBSCRIBER_CNT];
    uint32_t lock;
    int cb_num = 0;

    if (evt_id < WIFI_USER_EVT_MAX) {
        lock = int_lock();
        for (int i = 0; i < WIFI_USER_EVT_SUBSCRIBER_CNT; i++) {
            if (user_evt_cb[evt_id][i]) {
                handlers[cb_num++] = user_evt_cb[evt_id][i];
            }
        }
        int_unlock(lock);

        for (int i = 0; i < cb_num; i++) {
            handlers[i](evt_id, arg);
        }
    } else {
        TRACE(0, "%s: invalid event id %d", __func__, evt_id);
    }

    return cb_num;
}

static int wifi_send_event(BWIFI_SYSTEM_EVENT_T *event)
{
    BWIFI_SYSTEM_EVENT_T *data;
    if (event == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (_net_inited == false) {
        TRACE(0, "wifi is not ready! evt:%d\n", event->event_id);
        return BWIFI_R_NOT_INITED;
    }

    data = (BWIFI_SYSTEM_EVENT_T *)osMailAlloc(_wifi_event_mail_q_id, 0);
    if (data == NULL) {
        TRACE(0, "bwifi send event fail!! osMailAlloc fail\n");
        return BWIFI_R_COMMON_FAIL;
    }
    memcpy(data, event, sizeof(BWIFI_SYSTEM_EVENT_T));
    if (osMailPut(_wifi_event_mail_q_id, (void *)data)) {
        TRACE(0, "bwifi send event fail!! large probability is queue full\n");
        osMailFree(_wifi_event_mail_q_id, data);
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

int bwifi_send_event(BWIFI_SYSTEM_EVENT_T *event)
{
    return wifi_send_event(event);
}

static void _bwifi_change_status(BWIFI_STATUS_T new_status)
{
    TRACE(0, "[WIFI] change status: %s->%s\n", status2str[_current_status], status2str[new_status]);
    _current_status = new_status;
}

void bwifi_change_status(BWIFI_STATUS_T new_status)
{
    struct coex_cmd_param param;
    uint32_t epta_param[COEX_NOTIFY_MAX_LEN] = {0};

    _bwifi_change_status(new_status);

#ifdef __WIFI_PM__
    if (new_status == BWIFI_STATUS_GOT_IP)
        bwifi_set_ps_cfg(WIFI_IF_STATION, _wifi_ps_cfg[WIFI_IF_STATION]);
    else if (new_status ==  BWIFI_STATUS_IDLE)
        bwifi_set_ps_cfg(WIFI_IF_STATION, 1);
    else if (new_status ==  BWIFI_STATUS_CONNECTED || new_status ==  BWIFI_STATUS_DHCPING)
        bwifi_set_ps_cfg(WIFI_IF_STATION, 0);
#endif
    if (new_status == BWIFI_STATUS_IDLE) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_DISCONNECTED;
    } else if (new_status == BWIFI_STATUS_SCANNING || new_status == BWIFI_STATUS_ONLINE_SCANNING) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_SCANNING;
    } else if (new_status == BWIFI_STATUS_CONNECTING) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTING;
    } else if (new_status == BWIFI_STATUS_CONNECTED) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTED;
    } else if (new_status == BWIFI_STATUS_GOT_IP) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_GOT_IP;
    } else {
        return;
    }

    epta_param[COEX_NOTIFY_TYPE_OFFSET] = WIFI_IF_STATION;
    param.id = COEX_EPTA_STAT_NOTIFY;
    param.value = epta_param;
    param.len = COEX_NOTIFY_MAX_LEN;

    BWIFI_HAL_API_CALL(coex_cmd, &param);
}

#if WIFI_NET_TOOL_SUPPORT
extern bwifi_tcpdump_callback net_tool_tcpdump_hook;
void bwifi_reg_tcpdump_handler(bwifi_tcpdump_callback cb)
{
    if (cb) {
        net_tool_tcpdump_hook = cb;
    }
}

void bwifi_unreg_tcpdump_handler(void)
{
    net_tool_tcpdump_hook = NULL;
}
#endif

int bwifi_add_network(struct bwifi_network_config *config)
{
    int ret;

    if (config == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    TRACE(0, "%s ssid:%s, passwd:%s, hidden:%d\n", __func__,
          TR_SSID(config->ssid, config->ssid_len),
          TR_PASSWD(config->passwd), config->hidden);

    ret = BWIFI_HAL_API_CALL(add_network, WIFI_IF_STATION, config);
    if (ret < 0) {
        TRACE(0, "add network config fail\n");
        return BWIFI_R_COMMON_FAIL;
    }

    TRACE(0, "add network config success, net_id:%d\n", ret);

    /* Save the network config to local, in case that SSIDs stored in supplicant
     * have been flushed after wifi reset, use this cache to do reconnect.
     */
    memcpy(&_last_network, config, sizeof(struct bwifi_network_config));

    return BWIFI_R_OK;
}

int bwifi_modify_network(struct bwifi_config_item *item)
{
    int ret = -1;

    ret = BWIFI_HAL_API_CALL(modify_network, WIFI_IF_STATION, item);
    if (ret == -1) {
        TRACE(0, "modify network config fail\n");
        return BWIFI_R_COMMON_FAIL;
    }

    return ret;
}

int bwifi_get_configured_networks(struct bwifi_network_info *network, int count)
{
    if ((count < 0) || (count > 0 && network == NULL)) {
        return BWIFI_R_INVALID_ARG;
    }

    return BWIFI_HAL_API_CALL(get_networks, WIFI_IF_STATION, network, count);
}

int bwifi_del_network(struct bwifi_network_config *config)
{
    int ret;

    if (config == NULL) {
        TRACE(0, "%s all\n", __func__);
    } else {
        TRACE(0, "%s ssid:%s\n", __func__, TR_SSID(config->ssid, config->ssid_len));
    }

    ret = BWIFI_HAL_API_CALL(del_network, WIFI_IF_STATION, config);
    if (ret) {
        TRACE(0, "delete network config fail, ret:%d\n", ret);
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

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

static void _bwifi_stop_auto_reconnect(void)
{
    _auto_connect = false;
    BWIFI_HAL_API_CALL(disconnect, WIFI_IF_STATION);
    while (_reconnect_thread_running) {
        osDelay(10);
    }
}

static int _bwifi_scan(struct bwifi_scan_config *scan_config)
{
    int ret;
    BWIFI_STATUS_T prev_state = _current_status;

    _scan_wait_sem = osSemaphoreCreate(osSemaphore(_scan_wait_sem), 0);
    if (_scan_wait_sem == NULL) {
        TRACE(0, "create scan wait semaphore fail\n");
        return BWIFI_R_MEMORY_ERROR;
    }

    if (_current_status == BWIFI_STATUS_IDLE) {
        bwifi_change_status(BWIFI_STATUS_SCANNING);
    } else {
        bwifi_change_status(BWIFI_STATUS_ONLINE_SCANNING);
    }

    if (scan_config) {
        ret = BWIFI_HAL_API_CALL(config_scan, WIFI_IF_STATION, scan_config);
    } else {
        ret = BWIFI_HAL_API_CALL(start_scan, WIFI_IF_STATION);
    }
    if (ret < 0) {
        TRACE(0, "%sscan request failed\n", scan_config ? "config " : "");
        bwifi_change_status(prev_state);
        osSemaphoreDelete(_scan_wait_sem);
        _scan_wait_sem = NULL;
        return BWIFI_R_SCAN_REQ_FAIL;
    }

    osSemaphoreWait(_scan_wait_sem, osWaitForever);
    osSemaphoreDelete(_scan_wait_sem);
    _scan_wait_sem = NULL;

    if (_current_status != BWIFI_STATUS_IDLE) {
        /* In case that fatal error occurs during scan */
        bwifi_change_status(prev_state);
    }

    TRACE(0, "%sscan complete, scan result %d\n", scan_config ? "config " : "", _scan_result);

    return _scan_result ? _scan_result : BWIFI_R_SCAN_NO_AP_FOUND;
}

int bwifi_scan(void)
{
    if (_reconnect_thread_running) {
        /* Terminate reconnect thread when start a new scan request */
        _bwifi_stop_auto_reconnect();
    }

    if (_current_status != BWIFI_STATUS_IDLE &&
        _current_status != BWIFI_STATUS_CONNECTED &&
        _current_status != BWIFI_STATUS_GOT_IP) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

#ifdef __P2P_MODE_SUPPORT__
    /* Station connect AP shall stop p2p find,
       not support station scan and p2p listen/find concurrent */
    bwifi_p2p_stop_find();
    /* Low memory flush p2p scan result */
    bwifi_p2p_flush();
#endif

    return _bwifi_scan(NULL);
}

static int _bwifi_scan_config_ext(struct bwifi_scan_config *scan_config)
{
    struct set_scan_param_ext cmd = {0};

    if (!scan_config) {
        return BWIFI_R_INVALID_ARG;
    }

    cmd.hdr.cmd_id  = SET_SCAN_PARAM_EXT;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.max_probes        = scan_config->max_probes;
    cmd.probe_interval_ms = scan_config->probe_interval_ms;
    cmd.duration_ms       = scan_config->duration_ms;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}

static void _bwifi_set_current_channel(uint8_t chan)
{
    _current_ch = chan;
#ifdef __P2P_MODE_SUPPORT__
    bwifi_p2p_set_sta_channel(chan);
#endif
    BWIFI_HAL_API_CALL(work_channel_notify, WIFI_IF_STATION, chan);
}

static uint8_t _bwifi_get_current_channel(void)
{
   return _current_ch;
}

int bwifi_config_scan(struct bwifi_scan_config *scan_config)
{
#define MAX_PROBE_REQ_NUM  5   //maximum probe req send out on each channel
#define MIN_CH_DWELL_TIME  30  //minimum channel dwell time

    int ret;

    if (scan_config == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (scan_config->passive && scan_config->ssids) {
        return BWIFI_R_INVALID_ARG;
    }

    if ((scan_config->max_probes > MAX_PROBE_REQ_NUM) ||
        (scan_config->max_probes <= 1 && scan_config->probe_interval_ms) ||
        (scan_config->max_probes > 1 && scan_config->probe_interval_ms == 0)) {
        return BWIFI_R_INVALID_ARG;
    }

    if (scan_config->duration_ms) {
        if (scan_config->duration_ms < MIN_CH_DWELL_TIME ||
            scan_config->max_probes * scan_config->probe_interval_ms > scan_config->duration_ms) {
            return BWIFI_R_INVALID_ARG;
        }
    } else if (scan_config->max_probes * scan_config->probe_interval_ms > 100) {
        return BWIFI_R_INVALID_ARG;
    }

    if (_reconnect_thread_running) {
        /* Terminate reconnect thread when start a new scan request */
        _bwifi_stop_auto_reconnect();
    }

    if (_current_status != BWIFI_STATUS_IDLE &&
        _current_status != BWIFI_STATUS_CONNECTED &&
        _current_status != BWIFI_STATUS_GOT_IP) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    /* Check if any extra parameters need to be set before scan */
    if (scan_config->max_probes || scan_config->probe_interval_ms || scan_config->duration_ms) {
        ret = _bwifi_scan_config_ext(scan_config);
        if (ret != BWIFI_R_OK) {
            TRACE(0, "set extend scan param failed\n");
            return ret;
        }
    }

    return _bwifi_scan(scan_config);
}

int bwifi_get_scan_result(struct bwifi_bss_info *result, int count)
{
    int ret = 0;

    if (result == NULL) {
        return BWIFI_R_INVALID_ARG;
    }
    ret = BWIFI_HAL_API_CALL(get_scan_result, WIFI_IF_STATION, result, count);
#ifdef WIFI_SCAN_DUMP
    if (ret > 0) {
        int i;
        struct bwifi_bss_info * bss;
        bss = result;
        for (i = 0; i < ret; i++) {
            TRACE(0, "scan result%d:(ch:%d, secu:%d, \"%s\", %d, \""TR_MACSTR"\")\n", i,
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

void bwifi_flush_scan_result(void)
{
    BWIFI_HAL_API_CALL(flush_scan_result, WIFI_IF_STATION);
}

static int _bwifi_connect(void)
{
    int ret;

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);
    /* reset current status before start connecting */
    osMutexAcquire(_wifi_status_change_mutex, osWaitForever);
    bwifi_change_status(BWIFI_STATUS_IDLE);
    osMutexRelease(_wifi_status_change_mutex);
    /*
     * Generally, we should do scan first before trying to connect,
     * but this step can be skipped under below conditions:
     * 1. Upper layer user will call bwifi_scan (or bwifi_config_scan)
     *    before attempt to connect, and do not expect a redundant
     *    scan procedure in bwifi_connect interface;
     * 2. wpa_supplicant will schedule scan request internally if no
     *    fresh scan results for fast association.
     */
#ifndef WIFI_CONNECT_WITHOUT_SCAN
    ret = _bwifi_scan(NULL);
    if (ret < 0) {
        goto err;
    }
#endif
    _connect_wait_sem = osSemaphoreCreate(osSemaphore(_connect_wait_sem), 0);
    if (_connect_wait_sem == NULL) {
        TRACE(0, "create connect wait semaphore fail\n");
        ret = BWIFI_R_MEMORY_ERROR;
        goto err;
    }

    osMutexAcquire(_wifi_status_change_mutex, osWaitForever);
    bwifi_change_status(BWIFI_STATUS_CONNECTING);
    osMutexRelease(_wifi_status_change_mutex);

    ret = BWIFI_HAL_API_CALL(start_connect, WIFI_IF_STATION);
    if (ret != 1) {
        bwifi_change_status(BWIFI_STATUS_IDLE);
        osSemaphoreDelete(_connect_wait_sem);
        _connect_wait_sem = NULL;
        if (ret == 0) {
            TRACE(0, "connect request failed -- no suitable network to connect!!\n");
            ret = BWIFI_R_NO_SUITABLE_NETWORK;
        } else if (ret == -2) {
            TRACE(0, "connect request failed -- security mismatch!!\n");
            ret = BWIFI_R_INVALID_PASSWORD;
        } else {
            TRACE(0, "connect request failed\n");
            ret = BWIFI_R_CONN_REQ_FAIL;
        }
        goto err;
    }

    /*
     * Wait 20 sec for connection complete.
     * The timeout value is considered to be larger than
     * one scan (~4.5s) + association (reserve 0.5s for WPA2) + 4way authentication timeout (10s) +
     * one more connection retry,
     * so that we can cover the case that two networks with the same SSID but different
     * passwords in the vicinity, to add one into blacklist after authentication timeout
     * and make another one can be selected on next retry.
     * Notice that WPA3 connection will get failed early in auth stage and directly return
     * assoc reject in such case.
     */
    ret = osSemaphoreWait(_connect_wait_sem, _wifi_connect_timeout);
    osSemaphoreDelete(_connect_wait_sem);
    _connect_wait_sem = NULL;
    if (ret <= 0) {
        if (_wifi_connecting_state == INTER_STATE_SCANNING) {
            ret = BWIFI_R_NO_SUITABLE_NETWORK;
        }
        _auto_connect = false;
        BWIFI_HAL_API_CALL(disconnect, WIFI_IF_STATION);
        while (bwifi_get_current_status() != BWIFI_STATUS_IDLE) {
            osDelay(10);
        }
        _auto_connect = true;
    }

    if (ret != BWIFI_R_NO_SUITABLE_NETWORK) {
#if LWIP_SUPPORT
        ret = (_current_status == BWIFI_STATUS_GOT_IP) ? BWIFI_R_OK : BWIFI_R_CONN_FAIL;
#else
        ret = (_current_status >= BWIFI_STATUS_CONNECTED) ? BWIFI_R_OK : BWIFI_R_CONN_FAIL;
#endif
    }
    TRACE(0, "connect %s\n", (ret == BWIFI_R_OK) ? "success" : "fail");
err:
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
    return ret;
}

int bwifi_auto_connect(void)
{
    int ret, nid = -1;
    int retry = 0;

    if (_reconnect_thread_running) {
        /* Terminate reconnect thread when start a new connection request */
        _bwifi_stop_auto_reconnect();
    }

    if (_current_status != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_networks, WIFI_IF_STATION, NULL, 0);
    if (ret == 0) {
        TRACE(0, "No saved network config, stop auto connect\n");
        return BWIFI_R_CONN_NO_SSID_CONFIG;
    }

    BWIFI_HAL_API_CALL(enable_network, WIFI_IF_STATION, nid);
    _auto_connect = true;
    while (_auto_connect && (retry++ < WIFI_CONNECT_RETRIES)) {
        ret = _bwifi_connect();
        if (ret == BWIFI_R_OK) {
            break;
        }
    }

    return ret;
}

int bwifi_connect(struct bwifi_network_config *config)
{
    int ret, nid = -1;
    int retry = 0;

    if (config == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (_reconnect_thread_running) {
        /* Terminate reconnect thread when start a new connection request */
        _bwifi_stop_auto_reconnect();
    }

    if (_current_status != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

#ifdef __P2P_MODE_SUPPORT__
    ret = bwifi_p2p_concurrent_check();
    if (ret != BWIFI_R_OK)
        return ret;
#endif

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);

    BWIFI_HAL_API_CALL(disable_network, WIFI_IF_STATION, nid);
    ret = bwifi_add_network(config);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
    if (ret < 0) {
        return ret;
    }

    _auto_connect = true;
    while (_auto_connect && (retry++ < WIFI_CONNECT_RETRIES)) {
        ret = _bwifi_connect();
        if (ret == BWIFI_R_OK) {
            break;
        }
    }

    return ret;
}

int bwifi_connect_wps_pbc(void)
{
    int i;
    int ret, temp;
    int scan_retry = 10;
    struct bwifi_bss_info *scan_result = NULL;
    uint8_t BSSID[ETH_ALEN];

    if (_current_status != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    while (scan_retry--) {
        ret = bwifi_scan();
        if (ret < 0) {
            continue;
        }

        scan_result = (struct bwifi_bss_info *)malloc(ret * sizeof(struct bwifi_bss_info));
        if (scan_result == NULL) {
            TRACE(0, "malloc scan result buf fail\n");
            return BWIFI_R_MEMORY_ERROR;
        }
        ret = bwifi_get_scan_result(scan_result, ret);
        for (i = 0; i < ret; ++i) {
            TRACE(0, "scan result(%d):%s, chan:%d, ie_len:%d\n", i,
                  TR_SSID(scan_result[i].ssid, scan_result[i].ssid_len),
                  scan_result[i].channel, (int)scan_result[i].ie_length);
            temp = BWIFI_HAL_API_CALL(wps_bss_find, WIFI_IF_STATION, &scan_result[i]);
            if (temp == 1) {
                TRACE(0, "find wps ssid:%s\n", TR_SSID(scan_result[i].ssid, scan_result[i].ssid_len));
                memcpy(BSSID, scan_result[i].bssid, ETH_ALEN);
                free(scan_result);
                scan_result = NULL;
                goto wps_connect;
            }
        }
        free(scan_result);
        scan_result = NULL;
    }

    if (scan_retry <= 0) {
        TRACE(0, "Couldn't find an AP in WPS state\n");
        return BWIFI_R_WPS_NOT_FOUND;
    }
wps_connect:
    bwifi_change_status(BWIFI_STATUS_WPS_CONNECTING);
    ret = BWIFI_HAL_API_CALL(wps_connect, WIFI_IF_STATION, BSSID);
    if (ret) {
        return BWIFI_R_WPS_REQ_FAIL;
    }

    return BWIFI_R_OK;
}

int bwifi_connect_to_nid(int nid)
{
    int ret;
    int retry = 0;

    if (_reconnect_thread_running) {
        /* Terminate reconnect thread when start a new connection request */
        _bwifi_stop_auto_reconnect();
    }

    if (_current_status != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(enable_network, WIFI_IF_STATION, nid);
    if (ret) {
        TRACE(0, "enable network %d fail\n", nid);
        return BWIFI_R_INVALID_ARG;
    }

    _auto_connect = true;
    while (_auto_connect && (retry++ < WIFI_CONNECT_RETRIES)) {
        ret = _bwifi_connect();
        if (ret == BWIFI_R_OK) {
            break;
        }
    }
    return ret;
}

int bwifi_connect_to_ssid(const char *ssid, const char *passwd,
                          int8_t wep_keyid, uint8_t hidden, uint8_t *bssid,
                          struct bwifi_connect_config_extra *extra)
{
    struct bwifi_network_config config;

    memset(&config, 0, sizeof(config));

    if (ssid == NULL ||
        strlen(ssid) == 0 || strlen(ssid) > SSID_MAX_LEN) {
        TRACE(0, "Invalid ssid!\n");
        return BWIFI_R_INVALID_ARG;
    }
    TRACE(0, "connect to ssid: %s\n", TR_SSID((uint8_t *)ssid, strlen(ssid)));

    config.ssid_len = strlen(ssid);
    memcpy(config.ssid, ssid, strlen(ssid));

    if (passwd) {
        size_t passwd_len = strlen(passwd);

        if ((passwd_len < 8 && passwd_len != 0 && passwd_len != 5) ||
            (passwd_len > 64)) {
            TRACE(0, "Invalid password length!\n");
            return BWIFI_R_INVALID_PASSWORD;
        }
        strcpy((char *)config.passwd, passwd);
    }

    config.wep_keyid = wep_keyid;
    config.hidden = hidden;

    if (bssid) {
        memcpy(config.bssid, bssid, ETH_ALEN);
    }

    config.mfp = BWIFI_MFP_DEFAULT;
    config.sec_type = BWIFI_SECURITY_UNSPEC;

    if (extra) {
        if (extra->mfp >= BWIFI_MFP_DISABLE && extra->mfp <= BWIFI_MFP_DEFAULT)
            config.mfp = extra->mfp;
        if (extra->sec_type >= BWIFI_SECURITY_UNSPEC && extra->sec_type < BWIFI_SECURITY_MAX)
            config.sec_type = extra->sec_type;
    }

    return bwifi_connect(&config);
}

#ifdef IEEE8021X_SUPPORT
int bwifi_set_eap_config(uint8_t *client_cert, uint32_t client_cert_len,
                         uint8_t *private_key, uint32_t private_key_len)
{
    if (!client_cert || !private_key || client_cert_len <= 0 || private_key_len <= 0)
        return -1;

    return BWIFI_HAL_API_CALL(eap_config_set, client_cert, client_cert_len, private_key,
                              private_key_len);
}

int bwifi_connect_to_ssid_with_enterprise(const char *ssid, const char *identity,
                                          const char *passwd, BWIFI_EAP_TYPE_T eap_type,
                                          BWIFI_EAP_TYPE_T phase2_type)
{
    struct bwifi_network_config config;

    memset(&config, 0, sizeof(config));

    if (!ssid || !identity) {
        TRACE(0, "Invalid argument!\n");
        return BWIFI_R_INVALID_ARG;
    }

    if (eap_type != BWIFI_EAP_PEAP && eap_type != BWIFI_EAP_TLS) {
        TRACE(0, "Unsupport eap type!\n");
        return BWIFI_R_INVALID_ARG;
    }

    if (ssid == NULL || strlen(ssid) == 0 || strlen(ssid) > SSID_MAX_LEN) {
        TRACE(0, "Invalid ssid!\n");
        return BWIFI_R_INVALID_ARG;
    }

    TRACE(0, "connect to enterprise ssid: %s, identity: %s, eap_type: %d\n",
          TR_SSID((uint8_t *)ssid, strlen(ssid)), identity, eap_type);
    memcpy(config.ssid, ssid, strlen(ssid));
    config.ssid_len = strlen(ssid);

    if (passwd && eap_type == BWIFI_EAP_PEAP) {
        size_t passwd_len = strlen(passwd);

        if ((passwd_len < 8 && passwd_len != 0 && passwd_len != 5) || (passwd_len > 64)) {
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
            (passwd_len > 64)) {
            TRACE(0, "Invalid password length!\n");
            return BWIFI_R_INVALID_PASSWORD;
        }
        strcpy((char *)config.passwd, passwd);
    }

    config.mfp = BWIFI_MFP_DEFAULT;
    config.sec_type = BWIFI_SECURITY_UNSPEC;

    return bwifi_connect(&config);
}

int bwifi_disconnect(void)
{
    int ret;
    uint8_t conn_wait = 0;
    BWIFI_STATUS_T prev_status;

    _auto_connect = false;
    while (_current_status == BWIFI_STATUS_ONLINE_SCANNING) {
        osDelay(100);
    }

    if (_current_status < BWIFI_STATUS_CONNECTING) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    if (_current_status == BWIFI_STATUS_CONNECTING ||
        _current_status == BWIFI_STATUS_DHCPING) {
        conn_wait = 1;
    }

    _disconnect_wait_sem = osSemaphoreCreate(osSemaphore(_disconnect_wait_sem), 0);
    if (_disconnect_wait_sem == NULL) {
        TRACE(0, "create disconnect wait semaphore fail\n");
        return BWIFI_R_MEMORY_ERROR;
    }

    osMutexAcquire(_wifi_status_change_mutex, osWaitForever);
    prev_status = bwifi_get_current_status();
    bwifi_change_status(BWIFI_STATUS_DISCONNECTING);
    /* If disconnect cmd send success, wait _disconnect_wait_sem, else set wifi_status back. */
    ret = BWIFI_HAL_API_CALL(disconnect, WIFI_IF_STATION);
    if (ret < 0) {
        TRACE(0, "disconnect request failed\n");
        bwifi_change_status(prev_status);
        osMutexRelease(_wifi_status_change_mutex);
        osSemaphoreDelete(_disconnect_wait_sem);
        _disconnect_wait_sem = NULL;
        return BWIFI_R_DISC_FAIL;
    }

    osMutexRelease(_wifi_status_change_mutex);
    osSemaphoreWait(_disconnect_wait_sem, osWaitForever);
    osSemaphoreDelete(_disconnect_wait_sem);
    _disconnect_wait_sem = NULL;

#if LWIP_SUPPORT
    bwifi_net_link_status_change(WIFI_IF_STATION, LINK_DOWN);
#endif
    ret = (_current_status == BWIFI_STATUS_IDLE) ? BWIFI_R_OK : BWIFI_R_DISC_FAIL;
    TRACE(0, "disconnect %s\n", (ret == BWIFI_R_OK) ? "success" : "fail");

    if (conn_wait && _connect_wait_sem) {
        osSemaphoreRelease(_connect_wait_sem);
    }

    return ret;
}

#ifdef __WIFI_NVR_SUPPORT__
int bwifi_get_quick_connect_config(struct bwifi_quick_connect_config *quick_config)
{
    int ret;
    nvrec_wifidevicerecord wifi_record;

    if (!quick_config) {
        return BWIFI_R_INVALID_ARG;
    }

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
    nvrec_wifidevicerecord wifi_record;

    if (!quick_config) {
        return BWIFI_R_INVALID_ARG;
    }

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

int bwifi_quick_connect(struct bwifi_quick_connect_config *quick_config)
{
#ifndef WIFI_QUICK_CONN_SCAN_RETRIES
#define WIFI_QUICK_CONN_SCAN_RETRIES 3
#endif
    int ret, nid = -1;
    uint8_t scan_chs[2] = {0, 0};
    struct bwifi_network_config *config;
    struct bwifi_ssid scan_ssid;
    struct bwifi_scan_config scan_config = {0};
    int retry = WIFI_QUICK_CONN_SCAN_RETRIES;

    if (!quick_config) {
        return BWIFI_R_INVALID_ARG;
    }

    config = &quick_config->config;
    config->mfp = BWIFI_MFP_DEFAULT;
    config->sec_type = BWIFI_SECURITY_UNSPEC;

    scan_chs[0] = quick_config->channel;

    if (config->ssid_len == 0) {
        TRACE(0, "Invalid ssid!\n");
        return BWIFI_R_INVALID_ARG;
    }
    TRACE(0, "quick connect to ssid: %s\n", TR_SSID(config->ssid, config->ssid_len));

#ifdef __P2P_MODE_SUPPORT__
        ret = bwifi_p2p_concurrent_check();
        if (ret != BWIFI_R_OK)
            return ret;
#endif

    if (_current_status != BWIFI_STATUS_IDLE) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, NET_HIGHEST_FREQ);

    BWIFI_HAL_API_CALL(disable_network, WIFI_IF_STATION, nid);
    ret = bwifi_add_network(config);
    if (ret < 0) {
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
        return ret;
    }

    memcpy(scan_ssid.ssid, config->ssid, config->ssid_len);
    scan_ssid.ssid_len = config->ssid_len;
    scan_ssid.next = NULL;
    scan_config.ssids = &scan_ssid;
    scan_config.channels = scan_chs;

    bwifi_flush_scan_result();

    while (retry-- > 0) {
        ret = bwifi_config_scan(&scan_config);
        if (ret > 0) {
            break;
        }
    }
    // Ensure the target BSS is in the last scan results, and then start_connect;
    // otherwise return error.
    if (retry < 0) {
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
        return BWIFI_R_SCAN_NO_AP_FOUND;
    }

    _connect_wait_sem = osSemaphoreCreate(osSemaphore(_connect_wait_sem), 0);
    if (_connect_wait_sem == NULL) {
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
        TRACE(0, "create connect wait semaphore fail\n");
        return BWIFI_R_MEMORY_ERROR;
    }

#if LWIP_SUPPORT
    struct ip_info *ip;
    ip = (struct ip_info *)(quick_config->ip);
    if (quick_config->ip[0] != IPADDR_ANY &&
        ((~quick_config->ip[0]) != IPADDR_ANY)) {
            bwifi_set_static_ip(WIFI_IF_STATION, ip);
        }
#endif

    bwifi_change_status(BWIFI_STATUS_CONNECTING);
    ret = BWIFI_HAL_API_CALL(start_connect, WIFI_IF_STATION);
    if (ret != 1) {
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);
        bwifi_change_status(BWIFI_STATUS_IDLE);
#if LWIP_SUPPORT
        bwifi_set_static_ip(WIFI_IF_STATION, NULL);
#endif
        osSemaphoreDelete(_connect_wait_sem);
        _connect_wait_sem = NULL;
        if (ret == 0) {
            TRACE(0, "connect request failed -- no suitable network to connect!!\n");
            return BWIFI_R_NO_SUITABLE_NETWORK;
        } else {
            TRACE(0, "connect request failed\n");
            return BWIFI_R_CONN_REQ_FAIL;
        }
    }

    ret = osSemaphoreWait(_connect_wait_sem, _wifi_connect_timeout);
    osSemaphoreDelete(_connect_wait_sem);
    _connect_wait_sem = NULL;
    if (ret <= 0) {
        if (_wifi_connecting_state == INTER_STATE_SCANNING) {
            ret = BWIFI_R_NO_SUITABLE_NETWORK;
        }
        _auto_connect = false;
        BWIFI_HAL_API_CALL(disconnect, WIFI_IF_STATION);
        while (bwifi_get_current_status() != BWIFI_STATUS_IDLE) {
            osDelay(10);
        }
        _auto_connect = true;
    }

    if (ret != BWIFI_R_NO_SUITABLE_NETWORK) {
#if LWIP_SUPPORT
        ret = (_current_status == BWIFI_STATUS_GOT_IP) ? BWIFI_R_OK : BWIFI_R_CONN_FAIL;
#else
        ret = (_current_status >= BWIFI_STATUS_CONNECTED) ? BWIFI_R_OK : BWIFI_R_CONN_FAIL;
#endif
    }

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_STA, HAL_CMU_FREQ_32K);

    TRACE(0, "quick connect %s\n", (ret == BWIFI_R_OK) ? "success" : "fail");
    return ret;
}

void bwifi_set_connect_timeout(uint32_t timeout)
{
    if (timeout > 0) {
        _wifi_connect_timeout = timeout;
    }
}

void bwifi_set_reconnect_retries(uint8_t retry_cnt)
{
    _wifi_reconnect_retries = retry_cnt;
}

uint8_t bwifi_get_reconnect_retries(void)
{
    return _wifi_reconnect_retries;
}

BWIFI_STATUS_T bwifi_get_current_status(void)
{
    return _current_status;
}

int bwifi_get_current_ssid(uint8_t *ssid, uint8_t *ssid_len)
{
    int ret;
    if (ssid == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (_current_status < BWIFI_STATUS_CONNECTED) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_current_ssid, WIFI_IF_STATION, ssid, ssid_len);
    return (ret) ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_get_current_bssid(uint8_t *bssid)
{
    int ret;
    if (bssid == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (_current_status < BWIFI_STATUS_CONNECTED) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_current_bssid, WIFI_IF_STATION, bssid);
    return (ret) ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_get_current_bss_capa(struct bwifi_bss_capa *capa)
{
    int ret;

    if (capa == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (_current_status < BWIFI_STATUS_CONNECTED) {
        PRINT_STATE_INFO;
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_current_bss_capa, WIFI_IF_STATION, capa);

    return (ret) ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

uint8_t bwifi_get_current_channel(void)
{
    if (_current_status >= BWIFI_STATUS_CONNECTED) {
        return _bwifi_get_current_channel();
    } else {
        return 0;
    }
}

int bwifi_get_current_rate(void)
{
    if (_current_status >= BWIFI_STATUS_CONNECTED) {
        return BWIFI_HAL_API_CALL(get_current_rate);
    } else {
        return 1;
    }
}

void bwifi_get_station_linkinfo(struct bwifi_station_linkinfo *info)
{
    if (info == NULL) {
        return;
    }

    if (_current_status >= BWIFI_STATUS_CONNECTED) {
        BWIFI_HAL_API_CALL(get_station_linkinfo, NULL, ALLINFO, info);
    }
}

int8_t bwifi_get_current_rssi(void)
{
    int ret = BWIFI_R_COMMON_FAIL;
    int8_t rssi = 0;

    if (_current_status >= BWIFI_STATUS_CONNECTED) {
        ret = BWIFI_HAL_API_CALL(get_station_linkinfo, NULL, RSSI, &rssi);
    }

    if (ret == BWIFI_R_OK) {
        return rssi;
    } else {
        return -128;
    }
}

uint32_t bwifi_get_cca_busy_ratio(void)
{
    struct bwifi_tx_delay_stats tx_delay = {0};
    int ret = BWIFI_R_COMMON_FAIL;

    if (_current_status >= BWIFI_STATUS_CONNECTED) {
        ret = BWIFI_HAL_API_CALL(get_station_linkinfo, NULL, TXDELAY, &tx_delay);
    }

    if (ret == BWIFI_R_OK) {
        return tx_delay.cca_busy_ratio;
    } else {
        return 0;
    }
}

int bwifi_get_dev_mac(BWIFI_INTF_TYPE_T type, uint8_t *addr)
{
    int ret;

    if (addr == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    ret = BWIFI_HAL_API_CALL(get_dev_mac, type, addr);
    if (ret) {
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

#ifdef __SET_BROADCAST_FILTER__
int _bwifi_set_broadcast_filter(uint8_t enable);
#endif
#ifdef __SET_ARP_OFFLOAD__
int _bwifi_set_arp_offload(uint8_t enable);
#endif
static void wifi_low_power_config(bool set)
{
    static bool cfg_status = false;

    if (cfg_status == set) {
        return;
    }
    cfg_status = set;

    if (set == true)
    {
#ifdef __SET_BROADCAST_FILTER__
        if (_wifi_lp_bcast_filter == 1) {
            _bwifi_set_broadcast_filter(1);
        }
#endif
#ifdef __SET_ARP_OFFLOAD__
        if (_wifi_lp_arp_offload == 1
#ifdef __WIFI_SLEEP_ENABLE__
         || _wifi_lp_arp_offload == 0xFF
#endif
           ) {
            _bwifi_set_arp_offload(1);
        }
#endif
    }
    else //clear
    {
#ifdef __SET_BROADCAST_FILTER__
        if (_wifi_lp_bcast_filter == 1) {
            _bwifi_set_broadcast_filter(0);
        }
#endif
#ifdef __SET_ARP_OFFLOAD__
        if (_wifi_lp_arp_offload == 1
#ifdef __WIFI_SLEEP_ENABLE__
         || _wifi_lp_arp_offload == 0xFF
#endif
           ) {
            _bwifi_set_arp_offload(0);
        }
#endif
    }
}

static int _bwifi_set_ifa_addr(BWIFI_INTF_TYPE_T type, uint32_t *addr)
{
    int ret;

    ret = BWIFI_HAL_API_CALL(set_ifa_ip, type, addr);
    if (ret) {
        return BWIFI_R_COMMON_FAIL;
    }

    if (type == WIFI_IF_STATION) {
        bwifi_change_status(BWIFI_STATUS_GOT_IP);
        wifi_low_power_config(true);
    }
#ifdef __P2P_MODE_SUPPORT__
    else if (type == WIFI_IF_P2P) {
        bwifi_p2p_change_status(BWIFI_P2P_STATUS_GOT_IP);
    }
#endif

    return BWIFI_R_OK;
}

#if !LWIP_SUPPORT
int bwifi_set_ip_addr(BWIFI_INTF_TYPE_T type, struct ip_info *ip)
{
    if (!ip) {
        return BWIFI_R_INVALID_ARG;
    }

    if (type == WIFI_IF_STATION) {
        if (_current_status < BWIFI_STATUS_CONNECTED) {
            return BWIFI_R_STATUS_ERROR;
        }
        memcpy(&_sta_current_ip, ip, sizeof(struct ip_info));
    } else if (type == WIFI_IF_SOFTAP) {
        if (_softap_status == BWIFI_SOFTAP_STATUS_OFF) {
            return BWIFI_R_STATUS_ERROR;
        }
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        if (bwifi_p2p_get_current_status() < BWIFI_P2P_STATUS_CONNECTED) {
            return BWIFI_R_STATUS_ERROR;
        }
#endif
    } else {
        return BWIFI_R_INVALID_ARG;
    }

    TRACE(0, "set ip: %s\n", TR_IPV4(ip->ip));
    TRACE(0, "set mask: %s\n", TR_IPV4(ip->netmask));
    TRACE(0, "set gw: %s\n", TR_IPV4(ip->gw));
    return _bwifi_set_ifa_addr(type, &ip->ip);
}
#endif

int bwifi_set_ps_cfg(BWIFI_INTF_TYPE_T type, uint8_t ps)
{
    int ret;

    TRACE(0, "Set iftype=%d PS mode %d\n", type, ps);
    ret = BWIFI_HAL_API_CALL(ps_mode_set, type, ps);
    if (ret) {
        TRACE(0, "Failed to set PS mode!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

uint8_t bwifi_get_ifa_ps_cfg(BWIFI_INTF_TYPE_T type)
{
    return _wifi_ps_cfg[type];
}

int bwifi_set_ifa_ps_cfg(BWIFI_INTF_TYPE_T type, uint8_t ps)
{
    bool allow_set = false;
    int ret = BWIFI_R_OK;

    if (type == WIFI_IF_STATION && _current_status == BWIFI_STATUS_GOT_IP) {
        allow_set = true;
#if defined(__AP_MODE__) && defined(__WIFI_PM_EXTEND__)
    } else if (type == WIFI_IF_SOFTAP && _softap_status == BWIFI_SOFTAP_STATUS_ON) {
        allow_set = true;
#endif
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P &&
               (bwifi_p2p_get_current_status() == BWIFI_P2P_STATUS_GO_DHCPD ||
                bwifi_p2p_get_current_status() == BWIFI_P2P_STATUS_GOT_IP)) {
        allow_set = true;
#endif
    }

    if (allow_set)
        ret = bwifi_set_ps_cfg(type, ps);
    if (ret == BWIFI_R_OK)
        _wifi_ps_cfg[type] = ps;

    return ret;
}

static void wifi_reconnect_thread(void const *arg)
{
    int ret = -1, retry = 0, count = 0;
    bool try_other_networks = true;
    int last_network_retries = 10;

    /* Try to reconnect to last network at least 10 times, then we can
     * enable all saved networks for reconnection, this is a better
     * experience for roaming scenario.
     * If the total retry count (_wifi_reconnect_retries) is already
     * insufficient (<= 10), only reserve the last attempt for other
     * networks. If the total retry count is 1, no need to consider others.
     */
    if (_wifi_reconnect_retries > 1 && _wifi_reconnect_retries <= 10) {
        last_network_retries = _wifi_reconnect_retries - 1;
    }

    _reconnect_thread_running = true;
    osDelay(1000); //wait to ignore redundant disconnect event

    while (_auto_connect && (retry < _wifi_reconnect_retries)) {
        if (!_wifi_reset) {
            count = BWIFI_HAL_API_CALL(get_networks, WIFI_IF_STATION, NULL, 0);
            if (count == 0) {
                TRACE(0, "No saved network config, add last connected network for reconnection\n");
                try_other_networks = false;
                ret = BWIFI_HAL_API_CALL(add_network, WIFI_IF_STATION, &_last_network);
                if (ret >= 0) {
                    ret = _bwifi_connect();
                    if (ret == BWIFI_R_OK) {
                        break;
                    }
                } else {
                    TRACE(0, "Add last network config failed, retry later\n");
                }
            } else {
                if ((retry >= last_network_retries) && try_other_networks) {
                    /* Allow all network configs for reconnection */
                    ret = BWIFI_HAL_API_CALL(enable_network, WIFI_IF_STATION, -1);
                    if (!ret) {
                        try_other_networks = false;
                    }
                }
                ret = _bwifi_connect();
                if (ret == BWIFI_R_OK) {
                    break;
                }
            }
            retry++;
        }
        osDelay(1000);
    }

    if (ret == BWIFI_R_OK) {
        TRACE(0, "wifi reconnect success\n");
    } else {
        TRACE(0, "wifi reconnect fail\n");
    }

    _reconnect_thread_running = false;
    osThreadExit();
}
osThreadDef(wifi_reconnect_thread, osPriorityNormal, 1, BWIFI_RECONN_TASK_SZ, "wifi_reconnect");

static void wifi_release_all_semaphores(void)
{
    if (_scan_wait_sem != NULL) {
        _scan_result = 0;
        osSemaphoreRelease(_scan_wait_sem);
    }

    if (_disconnect_wait_sem != NULL) {
        osSemaphoreRelease(_disconnect_wait_sem);
    }

    if (_connect_wait_sem != NULL) {
        osSemaphoreRelease(_connect_wait_sem);
    }
}

#ifdef __AP_MODE__
#ifdef __WIFI_SOFTAP_RECOVERY__
static struct bwifi_ap_info _last_softap_cfg;
static bool _softap_recovery_running = false;
static void softap_recovery_thread(void const *arg)
{
    int ret;

    _softap_recovery_running = true;

    while (_softap_status != BWIFI_SOFTAP_STATUS_OFF) {
        osDelay(100);
    }

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, NET_HIGHEST_FREQ);
    ret = BWIFI_HAL_API_CALL(softap_config_set, &_last_softap_cfg);
#ifdef __WIFI_PM_EXTEND__
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
#endif
    if (ret) {
        goto out;
    }

    ret = bwifi_softap_start();
out:
    if (ret) {
        TRACE(0, "softap recovery failed.\n");
    }
    _softap_recovery_running = false;
    osThreadExit();
}
osThreadDef(softap_recovery_thread, osPriorityNormal, 1, 2*1024, "softap_recovery");
#endif
static void _bwifi_softap_stop(void);
#endif
extern int _bwifi_reset(void);
static void _bwifi_event_handler_cb(BWIFI_SYSTEM_EVENT_T *event)
{
    int ret;
    BWIFI_STATUS_T last_status = _current_status;
#if defined(__AP_MODE__) && defined(__WIFI_SOFTAP_RECOVERY__)
    BWIFI_SOFTAP_STATUS_T last_softap_status = _softap_status;
#endif
#if defined(__P2P_MODE_SUPPORT__) && defined(__WIFI_P2P_RECOVERY__)
    BWIFI_P2P_STATUS_T last_p2p_status = bwifi_p2p_get_current_status();
#endif
    bool auto_connect = _auto_connect;

    if (!event) {
        TRACE(0, "Invalid event!\n");
        return;
    }

#ifdef __STA_AUX_SUPPORT__
    if (BWIFI_SYSTEM_EVENT_CHECK_AUX_FLAG(event->event_id)) {
        BWIFI_SYSTEM_EVENT_CLR_AUX_FLAG(event->event_id);
        if (event->event_id <= EVENT_STAMODE_WPS_CONNECTED) {
            bwifi_sta_aux_event_handler_cb(event);
            return;
        }
    }
#endif

#ifdef __WIFI_RM_EXTEND__
    if (event->event_id != EVENT_RADIO_MEASURE_NOTIFY)
#endif
    {
        TRACE(0, "[WIFI] status %s, event %d\n", status2str[_current_status], event->event_id);
    }

    switch (event->event_id) {

    case EVENT_LMAC_FATAL_ERROR:
        TRACE(0, "Fatal error!!!\n");
        wifi_user_event_cb(WIFI_USER_EVT_FATAL_ERROR, &event->event_info.fatal_err);

        _wifi_reset = FATAL_ERROR;
        /* fall through */

    case EVENT_UMAC_CRASH:
        if (!_wifi_reset) {
            TRACE(0, "wifi stack crashed!!!\n");
            _wifi_reset = UMAC_CRASH;
        }

        if (wifi_user_event_cb(WIFI_USER_EVT_MAC_RESET_REQUEST, &_wifi_reset) > 0) {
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

        /* Report wifi reset start event */
        wifi_user_event_cb(WIFI_USER_EVT_MAC_RESET_START, &_wifi_reset);

        osMutexAcquire(_wifi_reset_mutex, osWaitForever);
        if (!_wifi_deinit) {
            ret = _bwifi_reset();
        } else {
            TRACE(0, "During wifi deinit process, abort reset action\n");
            _wifi_reset = 0;
            ret = BWIFI_R_COMMON_FAIL;
        }
        osMutexRelease(_wifi_reset_mutex);

        /* Report wifi reset done event */
        wifi_user_event_cb(WIFI_USER_EVT_MAC_RESET_DONE, &ret);

        /* Reset wifi status and semaphores */
        bwifi_change_status(BWIFI_STATUS_IDLE);
        wifi_release_all_semaphores();

#if LWIP_SUPPORT
        if (last_status >= BWIFI_STATUS_GOT_IP)
#else
        if (last_status >= BWIFI_STATUS_CONNECTED)
#endif
        {
            if (!ret && !_reconnect_thread_running && auto_connect && _wifi_reconnect_retries) {
                if (osThreadCreate(osThread(wifi_reconnect_thread), NULL) == NULL) {
                    TRACE(0, "create reconnect thread fail\n");
                }
            }
        }

#if defined(__AP_MODE__) && defined(__WIFI_SOFTAP_RECOVERY__)
        if (!ret && last_softap_status == BWIFI_SOFTAP_STATUS_ON && !_softap_recovery_running) {
            if (osThreadCreate(osThread(softap_recovery_thread), NULL) == NULL) {
                TRACE(0, "create softap recovery thread fail\n");
            }
        }
#endif

#if defined(__P2P_MODE_SUPPORT__) && defined(__WIFI_P2P_RECOVERY__)
        if (!ret && last_p2p_status >= BWIFI_P2P_STATUS_CONNECTED &&
            last_p2p_status != BWIFI_P2P_STATUS_GO_STARTING) {
            bwifi_p2p_recovery();
        }
#endif

        break;

    case EVENT_STAMODE_SCAN_DONE:
        if (_scan_wait_sem != NULL) {
            TRACE(0, "scan reports %d APs\n", event->event_info.scan_done.ap_num);
            _scan_result = event->event_info.scan_done.ap_num;
            osSemaphoreRelease(_scan_wait_sem);
        }
        wifi_user_event_cb(WIFI_USER_EVT_SCAN_DONE,
                           &event->event_info.scan_done.ap_num);
        break;

    case EVENT_STAMODE_DISCONNECTED:
        if (last_status == BWIFI_STATUS_IDLE ||
            last_status == BWIFI_STATUS_SCANNING) {
           /* DISCONNECTED event reported when supplicant state switch from
            * SCANNING to DISCONNECTED, if this is triggered by a manual scan
            * (bwifi_scan/config_scan) before connecting, just ignore it.
            */
           break;
        }

#if LWIP_SUPPORT
        if (last_status >= BWIFI_STATUS_CONNECTED) {
            bwifi_net_link_status_change(WIFI_IF_STATION, LINK_DOWN);
        }
#endif

        if (last_status == BWIFI_STATUS_DISCONNECTING ||
            last_status >= BWIFI_STATUS_CONNECTED) {
            TRACE(0, "disconnected from AP, reason:%04x\n", event->event_info.disconnected.reason);
            wifi_user_event_cb(WIFI_USER_EVT_DISCONNECTED, &event->event_info.disconnected.reason);
        }

        if (last_status == BWIFI_STATUS_ONLINE_SCANNING) {
            BWIFI_HAL_API_CALL(abort_scan, WIFI_IF_STATION);
        }

        /* clear working channel */
        _bwifi_set_current_channel(0);

        /* clear low power config */
        wifi_low_power_config(false);

        osMutexAcquire(_wifi_status_change_mutex, osWaitForever);
        if (last_status == BWIFI_STATUS_CONNECTING ||
            last_status == BWIFI_STATUS_DHCPING) {
            /* If we are renewing dhcp after roamed, no _connect_wait_sem */
            if (_connect_wait_sem) {
                osSemaphoreRelease(_connect_wait_sem);
            }
        }

        bwifi_change_status(BWIFI_STATUS_IDLE);
        _wifi_connecting_state = INTER_STATE_INVALID;
        osMutexRelease(_wifi_status_change_mutex);

        if (last_status == BWIFI_STATUS_DISCONNECTING) {
            osSemaphoreRelease(_disconnect_wait_sem);
        }

#if LWIP_SUPPORT
        if (last_status >= BWIFI_STATUS_GOT_IP)
#else
        if (last_status >= BWIFI_STATUS_CONNECTED)
#endif
        {
            if (!_reconnect_thread_running && auto_connect && _wifi_reconnect_retries) {
                if (osThreadCreate(osThread(wifi_reconnect_thread), NULL) == NULL) {
                    TRACE(0, "create reconnect thread fail\n");
                }
            }
        }
        break;

    case EVENT_STAMODE_CONNECTING:
        if (_current_status == BWIFI_STATUS_CONNECTING) {
            _wifi_connecting_state = event->event_info.connecting.state;
            TRACE(0, "wifi connecting state: %s\n", interstate2str[event->event_info.connecting.state]);
            wifi_user_event_cb(WIFI_USER_EVT_CONN_INTER_STATE, &event->event_info.connecting);
        }
        break;

    case EVENT_STAMODE_CONNECTED:
        osMutexAcquire(_wifi_status_change_mutex, osWaitForever);
        if (_current_status == BWIFI_STATUS_CONNECTING) {
            TRACE(0, "wifi mac connected to %s, " TR_MACSTR ", ch:%d\n",
                  TR_SSID(event->event_info.connected.ssid,
                          event->event_info.connected.ssid_len),
                  TR_MAC2STR(event->event_info.connected.bssid),
                  event->event_info.connected.channel);

            bwifi_change_status(BWIFI_STATUS_CONNECTED);

#if LWIP_SUPPORT
            bwifi_net_link_status_change(WIFI_IF_STATION, LINK_UP);
#endif
            last_status = bwifi_get_current_status();
            osMutexRelease(_wifi_status_change_mutex);
            if (last_status == BWIFI_STATUS_CONNECTED) {
                if (_connect_wait_sem) {
                    osSemaphoreRelease(_connect_wait_sem);
                }
            }

            _bwifi_set_current_channel(event->event_info.connected.channel);

            wifi_user_event_cb(WIFI_USER_EVT_CONNECTED, event->event_info.connected.bssid);
#ifdef WIFI_FLUSH_SCAN_RES_ON_CONNECTED
            BWIFI_HAL_API_CALL(flush_scan_result, WIFI_IF_STATION);
#endif
        } else {
            osMutexRelease(_wifi_status_change_mutex);
        }
        break;

#if LWIP_SUPPORT
#if LWIP_DHCP
    case EVENT_STAMODE_DHCP_TIMEOUT:
#if LWIP_AUTOIP
        if (bwifi_use_autoip()) {
            TRACE(0, "lwip start autoip...\n");
            break;
        }
#endif
        if (_current_status == BWIFI_STATUS_DHCPING) {
            BWIFI_HAL_API_CALL(disconnect, WIFI_IF_STATION);
        }
        break;
#endif
    case EVENT_STAMODE_GOT_IP:
        if (_current_status == BWIFI_STATUS_DHCPING ||
            _current_status == BWIFI_STATUS_CONNECTED ||
            _current_status == BWIFI_STATUS_GOT_IP) {/* static ip or re-rquest ip */
#if LWIP_DHCP
            if (!bwifi_use_static_ip(WIFI_IF_STATION)) {
                bwifi_dhcp_timer_stop(WIFI_IF_STATION);
            }
#endif
            memcpy(&_sta_current_ip, &(event->event_info.got_ip), sizeof(struct ip_info));
            TRACE(0, "get ip:%s\n", TR_IPV4(_sta_current_ip.ip));
            TRACE(0, "get mask:%s\n", TR_IPV4(_sta_current_ip.netmask));
            TRACE(0, "get gw:%s\n", TR_IPV4(_sta_current_ip.gw));
            _bwifi_set_ifa_addr(WIFI_IF_STATION, (uint32_t *)&_sta_current_ip.ip);

            wifi_user_event_cb(WIFI_USER_EVT_GOT_IP, &_sta_current_ip);

            /* If we are renewing dhcp after roamed, no _connect_wait_sem */
            if (_connect_wait_sem)
                osSemaphoreRelease(_connect_wait_sem);
        }
        break;
#endif

    case EVENT_STAMODE_WPS_CONNECTED:
        if (_current_status == BWIFI_STATUS_WPS_CONNECTING) {
            TRACE(0, "WPS connected to %s success\n",
                  TR_SSID(event->event_info.connected.ssid,
                          event->event_info.connected.ssid_len));
            BWIFI_HAL_API_CALL(disconnect, WIFI_IF_STATION);
            bwifi_change_status(BWIFI_STATUS_IDLE);
            osDelay(1000);
            if (!_reconnect_thread_running && _auto_connect && _wifi_reconnect_retries) {
                if (osThreadCreate(osThread(wifi_reconnect_thread), NULL) == NULL) {
                    TRACE(0, "wps create reconnect thread fail\n");
                }
            }
        }
        break;

    case EVENT_STAMODE_ROAM_COMPLETE:
        if (_current_status >= BWIFI_STATUS_CONNECTED)
        {
            TRACE(0, "wifi mac roamed to %s, " TR_MACSTR ", ch:%d, renew_dhcp:%d\n",
                  TR_SSID(event->event_info.roam_complete.ssid,
                          event->event_info.roam_complete.ssid_len),
                  TR_MAC2STR(event->event_info.roam_complete.bssid),
                  event->event_info.roam_complete.channel,
                  event->event_info.roam_complete.renew_dhcp);
            wifi_user_event_cb(WIFI_USER_EVT_ROAM_COMPLETE, event->event_info.roam_complete.bssid);
#if LWIP_SUPPORT
#if LWIP_DHCP
            if (!bwifi_use_static_ip(WIFI_IF_STATION)) {
                if (_current_status == BWIFI_STATUS_DHCPING) {
                    bwifi_dhcp_stop(WIFI_IF_STATION);
                    bwifi_dhcp_start(WIFI_IF_STATION, 30 * 1000);
                } else if (_current_status == BWIFI_STATUS_GOT_IP) {
                    if (event->event_info.roam_complete.renew_dhcp) {
                        wifi_low_power_config(false);
                        bwifi_dhcp_start(WIFI_IF_STATION, 30 * 1000);
                        bwifi_change_status(BWIFI_STATUS_DHCPING);
                    }
                }
            }
#endif
#endif
            if (_bwifi_get_current_channel() != event->event_info.roam_complete.channel) {
                /* associated freq changed */
                _bwifi_set_current_channel(event->event_info.roam_complete.channel);
            }
        }
        break;

#ifdef __AP_MODE__
    case EVENT_SAPMODE_AP_STARTED:
        TRACE(0, "AP started on ch%d\n",
              event->event_info.ap_started.channel);

        wifi_user_event_cb(WIFI_USER_EVT_AP_ENABLED, NULL);
        _softap_status = BWIFI_SOFTAP_STATUS_ON;
#ifdef __WIFI_PM_EXTEND__
        /* Set config PS when AP started */
        bwifi_set_ps_cfg(WIFI_IF_SOFTAP, _wifi_ps_cfg[WIFI_IF_SOFTAP]);
        /* No need to hold high cpu freq on PM extend mode */
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
        TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
#endif
        /* AP started event need config dpd */
        BWIFI_HAL_API_CALL(work_channel_notify, WIFI_IF_SOFTAP, event->event_info.ap_started.channel);
        break;

    case EVENT_SAPMODE_AP_STOPPED:
        TRACE(0, "AP stopped\n");
        wifi_user_event_cb(WIFI_USER_EVT_AP_DISABLED, NULL);
        /* Start AP fail, to close some config enabled when start */
        if (_softap_status == BWIFI_SOFTAP_STATUS_OFF) {
            _bwifi_softap_stop();
        } else {
            _softap_status = BWIFI_SOFTAP_STATUS_OFF;
#ifdef __WIFI_PM_EXTEND__
            /* enable ps */
            bwifi_set_ps_cfg(WIFI_IF_SOFTAP, 1);
#endif
        }
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
        TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
        break;

    case EVENT_SAPMODE_STA_CONNECTED:
        if (_softap_status == BWIFI_SOFTAP_STATUS_ON) {
            TRACE(0, "STA " TR_MACSTR " connected\n", TR_MAC2STR(event->event_info.sta_connected.mac));
            wifi_user_event_cb(WIFI_USER_EVT_AP_STA_CONNECTED, &(event->event_info.sta_connected));
        }
        break;

    case EVENT_SAPMODE_STA_DISCONNECTED:
        if (_softap_status == BWIFI_SOFTAP_STATUS_ON) {
            TRACE(0, "STA " TR_MACSTR " disconnected reason=%d\n",
                  TR_MAC2STR(event->event_info.sta_disconnected.mac),
                  event->event_info.sta_disconnected.reason);
            wifi_user_event_cb(WIFI_USER_EVT_AP_STA_DISCONNECTED, &(event->event_info.sta_disconnected));
        }
        break;
#endif

    case EVENT_COEX_MODE_CHANGE:
        TRACE(0, "%s coex mode change %d\n",
              COEX_METRICS_PREFIX, event->event_info.coex_mode.mode);
        wifi_user_event_cb(WIFI_USER_EVT_COEX_MODE_CHANGE, &event->event_info.coex_mode.mode);
        break;
#ifdef __P2P_MODE_SUPPORT__
    case EVENT_P2PMODE_EVENT:
        if (bwifi_p2p_event_handle(&(event->event_info.p2p_event))) {
            wifi_user_event_cb(WIFI_USER_EVT_P2PMODE_EVENT, &event->event_info.p2p_event);
        }
        break;
#endif

    case EVENT_WORK_CHANNEL_NOTIFY:
        TRACE(0, "wifi working channel changed, iftype=%d, new_ch=%d\n",
              event->event_info.notify_channel.if_type, event->event_info.notify_channel.channel);
        if (event->event_info.notify_channel.if_type == WIFI_IF_STATION) {
            if (_current_status >= BWIFI_STATUS_CONNECTED &&
                _bwifi_get_current_channel() != event->event_info.notify_channel.channel) {

                _bwifi_set_current_channel(event->event_info.notify_channel.channel);

                wifi_user_event_cb(WIFI_USER_EVT_WORK_CHANNEL_CHANGE,
                                   &event->event_info.notify_channel.channel);
            }
        }
#ifdef __P2P_MODE_SUPPORT__
        else if (event->event_info.notify_channel.if_type == WIFI_IF_P2P) {
            wifi_user_event_cb(WIFI_USER_EVT_WORK_CHANNEL_CHANGE,
                               &event->event_info.notify_channel.channel);
        }
#endif
#ifdef __STA_AUX_SUPPORT__
        else if (event->event_info.notify_channel.if_type == WIFI_IF_STA_AUX) {
            bwifi_sta_aux_event_handler_cb(event);
        }
#endif
        break;
    default:
        break;
    }
}

static void wifi_event_thread(void const *argument)
{
    BWIFI_SYSTEM_EVENT free_id = EVENT_MAX;

    while (1) {
        osEvent evt = osMailGet(_wifi_event_mail_q_id, osWaitForever);
        //TRACE(0, "receive event, status:0x%x\n", evt.status);
        if (evt.status == osEventMail) {
            BWIFI_SYSTEM_EVENT_T *event = (BWIFI_SYSTEM_EVENT_T *)evt.value.p;
            free_id = event->event_id;
            _bwifi_event_handler_cb(event);
            osMailFree(_wifi_event_mail_q_id, event);
            if (_wifi_evt_task_exit_sem != NULL && free_id == EVENT_WIFI_DEINIT) {
                TRACE(0, "wifi deinit event done event_thread Exit\n");
                osSemaphoreRelease(_wifi_evt_task_exit_sem);
                break;
            }
        }
    }

    osThreadExit();
}
osThreadDef(wifi_event_thread, osPriorityAboveNormal, 1, BWIFI_EVENT_TASK_SZ, "wifi_event");

void bwifi_trans_stat_en(uint8_t en, uint8_t interval_sec)
{
    BWIFI_HAL_API_CALL(traffic_stat_en, en, interval_sec);
}

void bwifi_trans_stat_get(struct bwifi_trans_stat *stat, int8_t clear)
{
    if (stat == NULL) {
        return;
    }

    BWIFI_HAL_API_CALL(traffic_stat_get, stat, clear);
}

/* leverage resample hook to identify the bt or wifi streaming */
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

    BWIFI_HAL_API_CALL(coex_cmd, &param);
}

#if defined(CUSTOM_FEATURE_MAC) || defined(CUSTOM_FEATURE) /* To use macaddr and ps mode of customers */
int access_file(char *path, char *buffer, int size, int isRead)
{
    int ret = 0;
    struct file *fp;
    mm_segment_t old_fs = get_fs();

    if (isRead) {
        fp = filp_open(path, O_RDONLY, S_IRUSR);
    } else {
        fp = filp_open(path, O_CREAT | O_WRONLY, S_IRUSR);
    }

    if (IS_ERR(fp)) {
        printk(KERN_ERR, "CW1200 : can't open %s\n", path);
        return -1;
    }

    if (isRead) {
        if (fp->f_op->read == NULL) {
            printk(KERN_ERR, "CW1200 : Not allow to read\n");
            return -2;
        } else {
            fp->f_pos = 0;
            set_fs(KERNEL_DS);
            ret = vfs_read(fp, buffer, size, &fp->f_pos);
            set_fs(old_fs);
        }
    } else {
        if (fp->f_op->write == NULL) {
            printk(KERN_ERR, "CW1200 : Not allow to write\n");
            return -2;
        } else {
            fp->f_pos = 0;
            set_fs(KERNEL_DS);
            ret = vfs_write(fp, buffer, size, &fp->f_pos);
            set_fs(old_fs);
        }
    }
    filp_close(fp, NULL);

    printk(KERN_DEBUG, "CW1200 : access_file return code(%d)\n", ret);
    return ret;
}
#endif

/*
 * _bwifi_net_init
 * mode: @ref enum ENUM_WIFI_RUN_MODE in wifi_def.h
 */
static int _bwifi_net_init(uint8_t mode)
{
    BWIFI_HAL_API_CALL(event_cb_set, wifi_send_event);
    BWIFI_HAL_API_CALL(init, mode);
    BWIFI_HAL_API_CALL(add_if, WIFI_IF_STATION);

    /* start tx/rx statistics task */
#if !WIFI2002_SLEEP_TEST
#if (defined OHOS_LIB) || (defined OHOS_SDK)
    bwifi_trans_stat_en(1, 2);
#else
    bwifi_trans_stat_en(1, 10);
#endif
#endif
    return BWIFI_R_OK;
}

static int _bwifi_net_deinit(uint8_t flag)
{
    BWIFI_HAL_API_CALL(del_if, WIFI_IF_STATION);
    BWIFI_HAL_API_CALL(deinit, flag);

    return BWIFI_R_OK;
}

#ifdef __SNIFFER_MODE__
extern void bes_sniffer_rx_handler(const u8 *data, u32 length, int signal);
#endif
#ifdef CSI_REPORT
extern void csi_info_enqueue(const void *buf, uint32_t size, uint8_t isStbc);
#endif

uint32_t g_wifi_hal_cap = 0;
static void wifi_hal_capability_init(void)
{
#ifdef __AP_MODE__
    g_wifi_hal_cap |= (1 << 0);
#endif

#ifdef ENABLE_FW_KEEP_ALIVE
    g_wifi_hal_cap |= (1 << 1);
#endif

#ifdef __SNIFFER_MODE__
    g_wifi_hal_cap |= (1 << 2);
#endif

#ifdef CSI_REPORT
    g_wifi_hal_cap |= (1 << 3);
#endif

#ifdef __P2P_MODE_SUPPORT__
    g_wifi_hal_cap |= (1 << 4);
#endif

#ifdef __SET_MULTICAST_FILTER__
    g_wifi_hal_cap |= (1 << 5);
#endif

#ifdef __SET_BROADCAST_FILTER__
    g_wifi_hal_cap |= (1 << 6);
#endif

#ifdef __SET_ARP_OFFLOAD__
    g_wifi_hal_cap |= (1 << 7);
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
    g_wifi_hal_cap |= (1 << 8);
#endif

#ifdef __SET_BEACON_FILTER__
    g_wifi_hal_cap |= (1 << 9);
#endif
}

int bwifi_init(void)
{
    if (_net_inited == true) {
        return BWIFI_R_OK;
    }

    wifi_hal_capability_init();

#if LWIP_ETHERNETIF
    bwifi_reg_eth_input_handler(ethernetif_input);
#endif
#ifdef __SNIFFER_MODE__
    bwifi_reg_sniffer_recv_handler(bes_sniffer_rx_handler);
#endif
#ifdef CSI_REPORT
    BWIFI_HAL_API_CALL(csi_recv_cb_set, csi_info_enqueue);
#endif

    if (_wifi_event_mail_q_id == NULL) {
        _wifi_event_mail_q_id = osMailCreate(osMailQ(wifi_event_mail_q), NULL);
    }

    if (_wifi_event_mail_q_id == NULL) {
        TRACE(0, "create wifi event mail queue fail\n");
        return BWIFI_R_MEMORY_ERROR;
    }

    if (_wifi_event_thread_id == NULL) {
        _wifi_event_thread_id = osThreadCreate(osThread(wifi_event_thread), NULL);
    }

    if (_wifi_event_thread_id == NULL) {
        TRACE(0, "create wifi event thread fail\n");
        return BWIFI_R_MEMORY_ERROR;
    }

    if (_wifi_status_change_mutex == NULL) {
        _wifi_status_change_mutex = osMutexNew(&wifi_status_change_mutex_attr);
        if (_wifi_status_change_mutex == NULL) {
            TRACE(0, "Create wifi_status_change_mutex failed!");
            return BWIFI_R_MEMORY_ERROR;
        }
    }

    if (_wifi_reset_mutex == NULL) {
        _wifi_reset_mutex = osMutexNew(&_wifi_reset_mutex_attr);
        if (_wifi_reset_mutex == NULL) {
            TRACE(0, "Create wifi_reset_mutex failed!");
            return BWIFI_R_MEMORY_ERROR;
        }
    }

#if LWIP_SUPPORT
#if LWIP_DHCP
    if (bwifi_dhcp_timer_init(WIFI_IF_STATION) != BWIFI_R_OK) {
        return BWIFI_R_MEMORY_ERROR;
    }
#endif
#endif

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, NET_HIGHEST_FREQ);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());

    if (hal_sw_bootmode_get() & (HAL_SW_BOOTMODE_TEST_MODE | HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE))
        _bwifi_net_init(WIFI_RUN_TEST_MODE);
    else
        _bwifi_net_init(WIFI_RUN_NORMAL_MODE);

#if LWIP_ETHERNETIF
    bwifi_lwip_init();
#endif

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_INIT, HAL_CMU_FREQ_32K);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    bwifi_change_status(BWIFI_STATUS_IDLE);

#ifdef __P2P_MODE_SUPPORT__
    bwifi_p2p_init();
#endif

#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_init(COEX_SRV_USER_WIFI);
#endif

#ifdef __AIOT_NET_DEBUG__
    print_wifi_linkinfo();
#endif

#ifdef WIFI_ADD_EXT_VENDOR_IE
    wifi_ext_custom_ie_dev_cfg_init();
#endif

    _net_inited = true;

    return BWIFI_R_OK;
}

static int bwifi_event_task_deinit(void)
{
    int ret = 0;
    BWIFI_SYSTEM_EVENT_T deinit_evt;
    BWIFI_SYSTEM_EVENT_T *event;

    TRACE(0, "bwifi_event_task_deinit\n");
    if (_wifi_evt_task_exit_sem== NULL)
        _wifi_evt_task_exit_sem= osSemaphoreCreate(osSemaphore(_wifi_evt_task_exit_sem), 0);
    if (_wifi_evt_task_exit_sem== NULL) {
        TRACE(0, "create net_deinit wait semaphore fail\n");
        return BWIFI_R_MEMORY_ERROR;
    }

    deinit_evt.event_id = EVENT_WIFI_DEINIT;
    bwifi_send_event(&deinit_evt);

    ret = osSemaphoreWait(_wifi_evt_task_exit_sem, osWaitForever);
    if (ret <= 0) {
        TRACE(0,"%s _wifi_evt_task_exit_semfail:%d\n", __func__, ret);
        return BWIFI_R_COMMON_FAIL;
    }
    osSemaphoreDelete(_wifi_evt_task_exit_sem);
    _wifi_evt_task_exit_sem= NULL;
    _wifi_event_thread_id = NULL;

    if (_wifi_event_mail_q_id != NULL && osMailGetCount(_wifi_event_mail_q_id)) {
        for (uint8_t i = 0; i < osMailGetCount(_wifi_event_mail_q_id); i++) {
            osEvent evt = osMailGet(_wifi_event_mail_q_id, 0);
            if (evt.status == osEventMail) {
                event = (BWIFI_SYSTEM_EVENT_T *)evt.value.p;
                TRACE(0, "dump wifi event mailq, event id:0x%x\n", event->event_id);
                osMailFree(_wifi_event_mail_q_id, event);
            }
        }
    }
    return 0;
}

bool bwifi_init_done(void)
{
    return _net_inited;
}

int bwifi_deinit(uint8_t flag)
{
    if (_net_inited == false) {
        return BWIFI_R_OK;
    }

    osMutexAcquire(_wifi_reset_mutex, osWaitForever);
    _auto_connect = false;
    _wifi_deinit = true;

#ifdef __AIOT_NET_DEBUG__
    kill_linkinfo_thread();
#endif

#ifdef __P2P_MODE_SUPPORT__
    bwifi_p2p_close();
    bwifi_p2p_deinit();
#endif

#ifdef __AP_MODE__
    if (_softap_status == BWIFI_SOFTAP_STATUS_ON) {
        bwifi_softap_stop();
    }
#endif
#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
    if (_current_status >= BWIFI_STATUS_CONNECTED) {
        bwifi_net_link_status_change(WIFI_IF_STATION, LINK_DOWN);
    }
#if LWIP_DHCP
    bwifi_dhcp_timer_deinit(WIFI_IF_STATION);
#endif
#endif
    bwifi_lwip_deinit();
#endif

    _bwifi_net_deinit(flag);

    osMutexRelease(_wifi_reset_mutex);

    /* Reset wifi status and semaphores */
    _bwifi_change_status(BWIFI_STATUS_IDLE);
    wifi_release_all_semaphores();

    if (bwifi_event_task_deinit()) {
        TRACE(0, "bwifi event deinit fail\n");
    }
    // COEX service deinit should after bwifi_event_task_deinit.
#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_deinit(COEX_SRV_USER_WIFI);
#endif
    osMutexDelete(_wifi_status_change_mutex);
    _wifi_status_change_mutex = NULL;

    osMutexDelete(_wifi_reset_mutex);
    _wifi_reset_mutex = NULL;

    _net_inited = false;
    _wifi_deinit = false;

    TRACE(0, "bwifi deinit done.\n");

    return BWIFI_R_OK;
}

int bwifi_set_country_code(char *country)
{
    int ret;

    if (_current_status != BWIFI_STATUS_IDLE
#ifdef __AP_MODE__
        || _softap_status != BWIFI_SOFTAP_STATUS_OFF
#endif
#ifdef __P2P_MODE_SUPPORT__
        || bwifi_p2p_is_open()
#endif
    ) {
        TRACE(0, "STA or SoftAP or P2P is not IDLE, reject to set country code!\n");
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(set_country_code, country);
    if (ret) {
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

int bwifi_get_country_code(char *country)
{
    int ret;
    ret = BWIFI_HAL_API_CALL(get_country_code, country);
    if (ret) {
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

int bwifi_get_supported_chan_list(int *chan_list)
{
    return BWIFI_HAL_API_CALL(get_supported_chan_list, chan_list);
}

int bwifi_set_wpa_log_level(char *level)
{
    int ret = 0;
    ret = BWIFI_HAL_API_CALL(set_wpa_log_level, level);
    if (ret) {
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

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

        if (!(sub_events & (1UL << evt_id))) {
            continue;
        }

        // Find an available empty slot, and check whether the same evt_id and
        // cb have already been registered, clear them if they exist.
        for (int i = 0; i < WIFI_USER_EVT_SUBSCRIBER_CNT; i++) {
            if (user_evt_cb[evt_id][i] == cb) {
                user_evt_cb[evt_id][i] = NULL;
            }

            if (user_idx < 0 && user_evt_cb[evt_id][i] == NULL) {
                user_idx = i;
            }
        }

        if (user_idx >= 0) {
            user_evt_cb[evt_id][user_idx] = cb;
            evt_failed &= ~(1UL << evt_id);
        } else {
            // Store cb pointers for full evt_id and print them for debug.
            memcpy(snapshot[evt_id], user_evt_cb[evt_id], sizeof(user_evt_cb[evt_id]));
        }
    }
    int_unlock(lock);

    // Print for failed registrations.
    if (evt_failed) {
        for (evt_id = 0; evt_id < WIFI_USER_EVT_MAX; evt_id++) {
            if (evt_failed & (1UL << evt_id)) {
                TRACE(0, "%s: evt_id %d subscribers reach maximum %d, dump current callbacks:",
                      __func__, evt_id, WIFI_USER_EVT_SUBSCRIBER_CNT);
                for (int i = 0; i < WIFI_USER_EVT_SUBSCRIBER_CNT; i++) {
                    TRACE(0, "\t%p", snapshot[evt_id][i]);
                }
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

void bwifi_reg_mgmt_recv_handler(wifi_mgmt_recv_handler cb, uint16_t subscribe_types)
{
    if (cb != NULL && subscribe_types == 0)
        subscribe_types = 0xFFFF;

    BWIFI_HAL_API_CALL(mgmt_recv_cb_set, cb, subscribe_types);
}

void bwifi_unreg_mgmt_recv_handler(void)
{
    BWIFI_HAL_API_CALL(mgmt_recv_cb_set, NULL, 0);
}

void bwifi_reg_eth_input_handler(eth_input_handler cb)
{
    BWIFI_HAL_API_CALL(data_recv_cb_set, cb);
}

void bwifi_unreg_eth_input_handler(void)
{
    BWIFI_HAL_API_CALL(data_recv_cb_set, NULL);
}

#ifdef __SNIFFER_MODE__
void bwifi_reg_sniffer_recv_handler(sniffer_recv_handler cb)
{
    BWIFI_HAL_API_CALL(sniffer_recv_cb_set, cb);
}

void bwifi_unreg_sniffer_recv_handler(void)
{
    BWIFI_HAL_API_CALL(sniffer_recv_cb_set, NULL);
}

int bwifi_sniffer_cmd(int cmd, void *param)
{
    return BWIFI_HAL_API_CALL(sniffer_cmd, cmd, param);
}
#endif

#ifdef __AP_MODE__
int bwifi_softap_start(void)
{
    int ret;
#ifdef __P2P_MODE_SUPPORT__
    /* Open softap shall close p2p mode, softap and p2p are not concurrent */
    if (bwifi_p2p_is_open()) {
        TRACE(0, "Softap start rejected since P2P is open!\n");
        return BWIFI_R_STATUS_ERROR;
    }
#endif

    if (_softap_status != BWIFI_SOFTAP_STATUS_OFF) {
        TRACE(0, "Softap already started!\n");
        return BWIFI_R_STATUS_ERROR;
    }

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, NET_HIGHEST_FREQ);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    ret = BWIFI_HAL_API_CALL(softap_start);
    if (ret) {
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
        return BWIFI_R_COMMON_FAIL;
    }

#if LWIP_ETHERNETIF
    bwifi_lwip_netif_init(WIFI_IF_SOFTAP);
#if LWIP_SUPPORT
    bwifi_dhcpd_start(WIFI_IF_SOFTAP);
#endif
#endif

    return BWIFI_R_OK;
}

int bwifi_softap_disconnect_sta(uint8_t *mac_addr)
{
    if (mac_addr == NULL) {
        TRACE(0, "Invalid peer MAC address\n");
        return BWIFI_R_INVALID_ARG;
    }

    if (_softap_status == BWIFI_SOFTAP_STATUS_OFF) {
        TRACE(0, "Softap is not start!\n");
        return BWIFI_R_STATUS_ERROR;
    }

    if (!BWIFI_HAL_API_CALL(softap_disconnect_sta, mac_addr)) {
        TRACE(0, "bwifi softap disconnect station success\n");
        return BWIFI_R_OK;
    }
    return BWIFI_R_OK;
}

static void _bwifi_softap_stop(void)
{
#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
    bwifi_dhcpd_stop(WIFI_IF_SOFTAP);
#endif
    bwifi_lwip_netif_deinit(WIFI_IF_SOFTAP);
#endif

    BWIFI_HAL_API_CALL(softap_stop);
}

void bwifi_softap_stop(void)
{
    if (_softap_status != BWIFI_SOFTAP_STATUS_ON) {
        TRACE(0, "Softap already stopped!\n");
        return;
    }

    _bwifi_softap_stop();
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

    if (security <= BWIFI_SECURITY_UNSPEC || security >= BWIFI_SECURITY_MAX) {
        TRACE(0, "%s Unsupported security type %d", __func__, security);
        return BWIFI_R_INVALID_ARG;
    }

    if (!ssid || strlen(ssid) == 0 || strlen(ssid) > SSID_MAX_LEN ||
        (security != BWIFI_SECURITY_NONE && (!passwd || passwd[0] == '\0'))) {
        TRACE(0, "Invalid configuration arguments!\n");
        return BWIFI_R_INVALID_ARG;
    }

    ap_cfg.channel = channel;
    ap_cfg.bandwidth = bandwidth;
    ap_cfg.hidden = hidden;
    ap_cfg.security = security;
    memcpy(ap_cfg.ssid, ssid, strlen(ssid));
    ap_cfg.ssid_len = strlen(ssid);
    if (passwd != NULL && strlen(passwd) < 64) {
        strcpy(ap_cfg.passwd, passwd);
    }

    if (extra) {
        ap_cfg.bcn_int = extra->bcn_int;
        ap_cfg.dtim = extra->dtim;
        ap_cfg.adhoc_flags = extra->adhoc_flags;
        ap_cfg.is_6ghz = extra->is_6ghz;
    }
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, NET_HIGHEST_FREQ);
    ret = BWIFI_HAL_API_CALL(softap_config_set, &ap_cfg);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_SAP, HAL_CMU_FREQ_32K);
    if (ret) {
        return BWIFI_R_COMMON_FAIL;
    }

#ifdef __WIFI_SOFTAP_RECOVERY__
    memcpy(&_last_softap_cfg, &ap_cfg, sizeof(struct bwifi_ap_info));
#endif

    return BWIFI_R_OK;
}

int bwifi_softap_set_max_client(int sta_num)
{
    if (_softap_status == BWIFI_SOFTAP_STATUS_ON) {
        return BWIFI_R_STATUS_ERROR;
    }
    return BWIFI_HAL_API_CALL(softap_peer_num_set, sta_num);
}

int bwifi_softap_add_vendor_elements(const uint8_t *ie, size_t ie_len)
{
#define SOFTAP_VENDOR_ELEMENTS_MAX_LEN 128

    if (ie_len >= SOFTAP_VENDOR_ELEMENTS_MAX_LEN) {
        return BWIFI_R_INVALID_ARG;
    }
    return BWIFI_HAL_API_CALL(softap_vendor_elements_set, ie, ie_len);
}

int bwifi_softap_get_station_list(struct bwifi_mac_addr *mac_list, int *count)
{
    int num;

    if (mac_list == NULL || count == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (_softap_status != BWIFI_SOFTAP_STATUS_ON) {
        return BWIFI_R_STATUS_ERROR;
    }

    num = BWIFI_HAL_API_CALL(softap_peer_query, mac_list, *count);
    if (num < 0) {
        TRACE(0, "Failed to get softap's station list!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    *count = num;
    return BWIFI_R_OK;
}

int bwifi_softap_get_sta_linkinfo(uint8_t *mac_addr, struct bwifi_station_linkinfo *info)
{
    int ret = -1;

    if (!info) {
        return BWIFI_R_INVALID_ARG;
    }

    if (_softap_status != BWIFI_SOFTAP_STATUS_ON) {
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_station_linkinfo, mac_addr, ALLINFO, info);
    if (ret != 0) {
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}
#endif

BWIFI_SOFTAP_STATUS_T bwifi_softap_get_current_status(void)
{
    return _softap_status;
}

int bwifi_switch_channel(BWIFI_INTF_TYPE_T type, uint8_t prim20_channel, uint8_t bandwidth,
                         uint8_t csa_count, bool is_6ghz)
{
    int ret;

    TRACE(0, "%s iftype:%d, csa_count:%d, prim20_channel:%d, bandwidth:%d, is_6ghz:%d\n",
          __func__, type, csa_count, prim20_channel, bandwidth, is_6ghz);

    ret = BWIFI_HAL_API_CALL(channel_switch, type, prim20_channel, bandwidth, csa_count, is_6ghz);
    if (ret) {
        TRACE(0, "Failed to switch channel\n");
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

int bwifi_send_mgmt_frame(BWIFI_INTF_TYPE_T type, const uint8_t *data, size_t len, int noack, uint8_t chan)
{
    int ret;

    if (type == WIFI_IF_STATION) {
        if (_current_status < BWIFI_STATUS_CONNECTED) {
            return BWIFI_R_STATUS_ERROR;
        }
    } else if (type == WIFI_IF_SOFTAP) {
        if (_softap_status == BWIFI_SOFTAP_STATUS_OFF) {
            return BWIFI_R_STATUS_ERROR;
        }
    } else {
        return BWIFI_R_INVALID_ARG;
    }

    ret = BWIFI_HAL_API_CALL(send_mgmt_frame, type, data, len, noack, chan);
    if (ret) {
        TRACE(0, "Failed to send mgmt frame!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

void bwifi_set_fix_rate(const uint8_t *addr, uint32_t fix_rate_idx)
{
    BWIFI_HAL_API_CALL(data_rate_set, addr, fix_rate_idx);
}

#ifdef ENABLE_FW_KEEP_ALIVE
int bwifi_set_ip_alive(struct ip_alive_param *paras)
{
    return BWIFI_HAL_API_CALL(set_ip_alive, paras);
}

int bwifi_enable_ip_alive(uint16_t period)
{
    struct ip_alive_param paras;

    memset(&paras, 0, sizeof(struct ip_alive_param));
    paras.period = period;
    paras.idx = 0x5a;

    return BWIFI_HAL_API_CALL(set_ip_alive, &paras);
}
#endif

#ifdef __SET_MULTICAST_FILTER__
int bwifi_set_multicast_filter(uint8_t mode, uint8_t *addr)
{
    struct multicast_filter_param paras = {0};
    int ret;

    paras.mode = mode;
    TRACE(0, "Set multicast filter mode[%d]\n", mode);
    if (addr) {
        memcpy(paras.addr, addr, ETH_ALEN);
        TRACE(0, "                     addr[" TR_MACSTR "]\n", TR_MAC2STR(addr));
    }
    ret = BWIFI_HAL_API_CALL(set_multicast_filter, &paras);
    if (ret) {
        TRACE(0, "Failed to set multicast filter!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}
#endif

#ifdef __SET_BROADCAST_FILTER__
int _bwifi_set_broadcast_filter(uint8_t enable)
{
    int ret;

    TRACE(0, "Set broadcast filter %s\n", enable ? "enable" : "disable");
    ret = BWIFI_HAL_API_CALL(set_broadcast_filter, enable);
    if (ret) {
        TRACE(0, "Failed to set broadcast filter!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

int bwifi_set_broadcast_filter(uint8_t enable)
{
    int ret = BWIFI_R_OK;

    if (_current_status == BWIFI_STATUS_GOT_IP) {
        ret = _bwifi_set_broadcast_filter(enable);
    } else {
        /* skip set, just save user configuration */
    }

    if (ret == BWIFI_R_OK) {
        _wifi_lp_bcast_filter = enable;
    }

    return ret;
}
#endif

#ifdef __SET_ARP_OFFLOAD__
int _bwifi_set_arp_offload(uint8_t enable)
{
    uint32_t ipv4_addr;
    int ret;

    if (enable) {
        ipv4_addr = _sta_current_ip.ip;
    } else {
        ipv4_addr = 0;
    }

    TRACE(0, "Set ARP offload addr[%s]\n", TR_IPV4(ipv4_addr));
    ret = BWIFI_HAL_API_CALL(set_arp_offload, ipv4_addr);
    if (ret) {
        TRACE(0, "Failed to set ARP offload!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

int bwifi_set_arp_offload(uint8_t enable, uint8_t ext_flag, uint32_t ipv4_addr)
{
    int ret = BWIFI_R_OK;

    if (ext_flag) {
        TRACE(0, "Set ARP offload addr[%s]\n", TR_IPV4(ipv4_addr));
        ret = BWIFI_HAL_API_CALL(set_arp_offload, ipv4_addr);
        if (ret) {
            TRACE(0, "Failed to set ARP offload!\n");
        }
        return ret;
    }

    if (_current_status == BWIFI_STATUS_GOT_IP) {
        ret = _bwifi_set_arp_offload(enable);
    } else {
        /* skip set, just save user configuration */
    }

    if (ret == BWIFI_R_OK) {
        _wifi_lp_arp_offload = enable;
    }

    return ret;
}
#endif

#ifdef WIFI_BT_COEX_SUPPORT
/* Recover epta parameter after wifi reset done */
static void _bwifi_epta_param_recovery(void)
{
#if WIFI_NET_TOOL_SUPPORT
    if (_wlan_duration_set != 0xFFFF || _bt_duration_set != 0xFFFF) {
        bwifi_set_epta_param(_wlan_duration_set, _bt_duration_set, 0);
    }
#endif
}
#endif

#if WIFI_NET_TOOL_SUPPORT
float bwifi_get_epta_ratio(void)
{
    float pta;
    if(_bt_duration_set == 0) {
        return 1;
    } else {
        pta =  (float)_wlan_duration_set/_bt_duration_set;
        _wlan_duration_set = _wlan_duration_set;
        return pta;
    }
}
#endif

#ifdef WIFI_ON_CP
int bwifi_reinit(void)
{
    if (_net_inited == false) {
        return BWIFI_R_NOT_INITED;
    }

#if LWIP_SUPPORT
    /* In case that cp_reboot is not triggered by wifi
     * and we have no chance to set link down. */
    bwifi_net_link_status_change(WIFI_IF_STATION, LINK_DOWN);
#endif
    /* reset bwifi state */
    bwifi_change_status(BWIFI_STATUS_IDLE);

    _bwifi_net_init(WIFI_RUN_RESET_MODE);

    wifi_release_all_semaphores();

    return BWIFI_R_OK;
}
#endif

int _bwifi_reset(void)
{
    int ret;

#ifdef __AIOT_NET_DEBUG__
    kill_linkinfo_thread();
#endif

#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_deinit(COEX_SRV_USER_WIFI);
#endif

#ifdef __AP_MODE__
    if (_softap_status == BWIFI_SOFTAP_STATUS_ON) {
        _bwifi_softap_stop();
    }
#endif

#ifdef __P2P_MODE_SUPPORT__
    bwifi_p2p_close();
#endif

#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
    if (_current_status >= BWIFI_STATUS_CONNECTED) {
        bwifi_net_link_status_change(WIFI_IF_STATION, LINK_DOWN);
    }
#endif
#endif

    /* Stack v1 do not disturb supplicant during reset, so
     * initiate disconnection before reset if we can do it.
     */
    if (_wifi_reset != UMAC_CRASH) {
        BWIFI_HAL_API_CALL(disconnect, WIFI_IF_STATION);
    } else {
        //TODO: report DISCONNECTED event directly?
    }

    BWIFI_HAL_API_CALL(del_if, WIFI_IF_STATION);
    ret = BWIFI_HAL_API_CALL(reset);
    BWIFI_HAL_API_CALL(add_if, WIFI_IF_STATION);

#ifdef WIFI_BT_COEX_SUPPORT
    _bwifi_epta_param_recovery();
#endif

#if defined(WIFI_BT_COEX_SERVICE)
    coex_service_init(COEX_SRV_USER_WIFI);
#endif

#ifdef __AIOT_NET_DEBUG__
    print_wifi_linkinfo();
#endif

    _wifi_reset = 0;

    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_reset(void)
{
    int ret;

    osMutexAcquire(_wifi_reset_mutex, osWaitForever);

    if (_net_inited == false) {
        ret = BWIFI_R_NOT_INITED;
        goto out;
    }
    if (_wifi_deinit) {
        TRACE(0, "During wifi deinit process, abort reset action\n");
        ret = BWIFI_R_STATUS_ERROR;
        goto out;
    }
    _wifi_reset = USER_REQUEST;

    ret = _bwifi_reset();

out:
    osMutexRelease(_wifi_reset_mutex);

    return ret;
}

int bwifi_power_on(uint8_t onoff)
{
    int ret;

    if (_net_inited == false) {
        return BWIFI_R_NOT_INITED;
    }

    if ((onoff && _current_status != BWIFI_STATUS_IDLE) || _wifi_reset) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (!onoff && _current_status >= BWIFI_STATUS_CONNECTED) {
        uint16_t evt = 0x03;
        _current_status = BWIFI_STATUS_IDLE;
#if LWIP_SUPPORT
        bwifi_net_link_status_change(WIFI_IF_STATION, LINK_DOWN);
#endif
        wifi_user_event_cb(WIFI_USER_EVT_DISCONNECTED, &evt);
    }

    ret = BWIFI_HAL_API_CALL(power_on, onoff);
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_str_cmd(uint8_t type, char *cmd_buf, char *rsp_buf, size_t rsp_size)
{
    int ret;

    if (!cmd_buf || !rsp_buf) {
        return BWIFI_R_INVALID_ARG;
    }

    ret = BWIFI_HAL_API_CALL(str_cmd, type, cmd_buf, rsp_buf, rsp_size);
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_dat_cmd(uint8_t type, uint8_t *data_buf, size_t buf_len)
{
    int ret;

    if (!data_buf || !buf_len) {
        return BWIFI_R_INVALID_ARG;
    }

    ret = BWIFI_HAL_API_CALL(dat_cmd, type, data_buf, buf_len);
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_ext_vendor_cmd(struct ext_vendor_cmd_info_hdr *hdr)
{
    int ret = -1;

    if (hdr == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    ret = BWIFI_HAL_API_CALL(ext_vendor_cmd, hdr);
    if (ret) {
        TRACE(0, "Failed to execute vendor cmd, id=%d ret=%d\n", hdr->cmd_id, ret);
    }
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_vendor_custom_ie_add(const uint8_t *ie_info, uint8_t ie_length, uint16_t trans_type)
{
    struct set_wifi_ext_custom_ie *cmd;
    int ret = -1;

    if (!ie_info || !ie_length) {
        return BWIFI_R_INVALID_ARG;
    }

    cmd = malloc(sizeof(struct set_wifi_ext_custom_ie) + ie_length);
    if (!cmd) {
        return BWIFI_R_MEMORY_ERROR;
    }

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

int bwifi_set_driver_log_level(char *module, int log_level)
{
    return net_set_drv_log_level(log_level);
}

#ifdef WIFI_BT_COEX_SUPPORT
void bwifi_set_epta_param(int wifi_dur, int bt_dur, int mode)
{
    uint32_t value[3];
    struct coex_cmd_param param;

#if WIFI_NET_TOOL_SUPPORT
    _wlan_duration_set = wifi_dur;
    _bt_duration_set = bt_dur;
#endif

    /* check if need to notify bt */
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

    BWIFI_HAL_API_CALL(coex_cmd, &param);
}

void bwifi_bt_state_notify(int state)
{
    struct coex_cmd_param param;
    uint32_t epta_param[COEX_NOTIFY_MAX_LEN] = {0};

    TRACE(0, "BT state notify %d\n", state);

    if (state == NOTIFY_BT_STATE_ACTIVE) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_BT_ACTIVE;
    } else if (state == NOTIFY_BT_STATE_A2DP) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_BT_A2DP;
    } else if (state == NOTIFY_BT_STATE_SCO) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_BT_SCO;
    } else {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_BT_INACTIVE;
    }

    epta_param[COEX_NOTIFY_TYPE_OFFSET] = 0xff;
    param.id = COEX_EPTA_STAT_NOTIFY;
    param.value = epta_param;
    param.len = COEX_NOTIFY_MAX_LEN;

    BWIFI_HAL_API_CALL(coex_cmd, &param);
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

    return BWIFI_HAL_API_CALL(coex_cmd, &param);
}
#endif
