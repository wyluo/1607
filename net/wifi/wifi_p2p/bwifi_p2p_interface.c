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

#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "net_debug.h"
#include "net_misc.h"
#include "net_system.h"
#include "net_defs.h"
#ifdef __WIFI_NVR_SUPPORT__
#include "nvrecord_wifi.h"
#endif
#include "bwifi_interface.h"
#include "bwifi_p2p_interface.h"
#include "hal_timer.h"
#if LWIP_ETHERNETIF
#include "bwifi_lwip.h"
#endif
#include "wifi_p2p_main.h"

static osMutexId_t  p2p_mutex = NULL;
const  osMutexAttr_t p2p_mutex_attr = {
    "p2p_mutex",
    osMutexPrioInherit,
    NULL,
    0
};

const char p2p_status[BWIFI_P2P_STATUS_END_DEF][18] = {
    "P2P_IDLE",
    "P2P_FIND",
    "P2P_LISTEN",
    "P2P_CONNECTTING",
    "P2P_DISCONNECTING",
    "P2P_CONNECTED",
    "P2P_DHCPING",
    "P2P_GOT_IP",
    "P2P_GO_STARTING",
    "P2P_GO_STARTED",
    "P2P_GO_DHCPD",
    "P2P_ONLINE_FIND",
    "P2P_ONLINE_LISTEN",
};

#define PRINT_P2P_STATE_INFO TRACE(0, "%s status error, current state: %s\n", __func__, p2p_status[_p2p_current_status]);

#define BWIFI_P2P_CFG_APPLY_WARN(cfg) \
        TRACE(0, "%s: %s config is saved, restart P2P to apply it.\n", __func__, #cfg)

static uint8 _p2p_current_status = 0;
int bwifi_p2p_cmd(char *cmd_buf, char *resp, int *resp_len)
{
    int ret = BWIFI_R_COMMON_FAIL;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (cmd_buf == NULL) {
        return ret;
    }

    ret = BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), resp, resp_len);
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

BWIFI_P2P_STATUS_T bwifi_p2p_get_current_status(void)
{
    return _p2p_current_status;
}

void bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_T stat)
{
    struct coex_cmd_param param;
    uint32_t epta_param[COEX_NOTIFY_MAX_LEN] = {0};

    TRACE(0, "p2p status: %s -> %s\n", p2p_status[_p2p_current_status], p2p_status[stat]);
    _p2p_current_status = stat;

    if (stat == BWIFI_P2P_STATUS_IDLE || stat == BWIFI_P2P_STATUS_GOT_IP)
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, HAL_CMU_FREQ_32K);
    else
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, NET_HIGHEST_FREQ);

#ifdef __WIFI_PM__
    if (stat == BWIFI_P2P_STATUS_GOT_IP || stat == BWIFI_P2P_STATUS_GO_DHCPD)
        bwifi_set_ps_cfg(WIFI_IF_P2P, bwifi_get_ifa_ps_cfg(WIFI_IF_P2P));
    else if (stat ==  BWIFI_P2P_STATUS_IDLE)
        bwifi_set_ps_cfg(WIFI_IF_P2P, 1);
    else if (stat == BWIFI_P2P_STATUS_CONNECTED)
        bwifi_set_ps_cfg(WIFI_IF_P2P, 0);
#endif

    if (stat == BWIFI_P2P_STATUS_IDLE) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_DISCONNECTED;
    } else if (stat == BWIFI_P2P_STATUS_P2P_CONNECTING) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTING;
    } else if (stat == BWIFI_P2P_STATUS_CONNECTED) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTED;
    } else if (stat == BWIFI_P2P_STATUS_GOT_IP) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_GOT_IP;
    } else {
        return;
    }

    epta_param[COEX_NOTIFY_TYPE_OFFSET] = WIFI_IF_P2P;
    param.id = COEX_EPTA_STAT_NOTIFY;
    param.value = epta_param;
    param.len = COEX_NOTIFY_MAX_LEN;

    BWIFI_HAL_API_CALL(coex_cmd, param);
}

bool bwifi_p2p_event_handle(int evt_id, void *arg)
{
    BWIFI_EVENT_P2P_T *event = (BWIFI_EVENT_P2P_T *)arg;

    if (!event)
        return false;

    return wifi_p2p_event_process(event->p2p_event_id, &event->p2p_event);
}

bool bwifi_p2p_is_open(void)
{
    return wifi_p2p_cfg_get_p2p_open();
}

int bwifi_p2p_init(void)
{
    char device_name[100] = {0};
    u32 data;
    int ret = 0;
    uint8 mac[6] = {0};

    ASSERT(!bwifi_p2p_is_open(), "%s", __func__);

    wifi_p2p_cfg_init();
    data = (rand() % 255);
    if (bwifi_get_dev_mac(WIFI_IF_STATION, mac) == WIFI_P2P_R_OK)
        ret = snprintf(device_name, sizeof(device_name), "bes_p2p_%02x_%02x_%02x", mac[0], mac[4], mac[5]);
    else
        ret = snprintf(device_name, sizeof(device_name), "bes_p2p_%d", data);
    if (ret < 0 || ret >= sizeof(device_name))
        return WIFI_P2P_R_INIT_FAIL;
    wifi_p2p_cfg_set_p2p_name(device_name);
    p2p_mutex = osMutexNew(&p2p_mutex_attr);

    return BWIFI_R_OK;
}

int bwifi_p2p_deinit(void)
{
    osMutexDelete(p2p_mutex);
    p2p_mutex = NULL;
    return wifi_p2p_cfg_deinit();
}

int bwifi_p2p_open(void)
{
    int ret = BWIFI_R_OK;

    if (bwifi_init_done() == false)
        return BWIFI_R_INIT_FAIL;

    if (bwifi_p2p_is_open() == true) {
        return ret;
    }

    osMutexAcquire(p2p_mutex, osWaitForever);
    wifi_p2p_cfg_set_p2p_open(true);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, NET_HIGHEST_FREQ);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    if (wifi_p2p_cmd_init() != WIFI_P2P_R_OK) {
        ret = BWIFI_R_COMMON_FAIL;
        goto out;
    }

#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
#if LWIP_DHCP
    if (bwifi_dhcp_timer_init(WIFI_IF_P2P) != BWIFI_R_OK) {
        ret = BWIFI_R_MEMORY_ERROR;
        goto out;
    }
#endif
#endif
    bwifi_lwip_netif_init(WIFI_IF_P2P);
#if LWIP_SUPPORT
    bwifi_net_link_status_change(WIFI_IF_P2P, LINK_DOWN);
    bwifi_dhcpd_stop(WIFI_IF_P2P);
#endif
#endif

    bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_IDLE);
    if (wifi_p2p_cfg_get_p2p_enhance()) {
        wifi_p2p_init();
    }
    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GO_GC);

out:
    if (ret != BWIFI_R_OK)
        wifi_p2p_cfg_set_p2p_open(false);

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, HAL_CMU_FREQ_32K);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    osMutexRelease(p2p_mutex);
    return ret;
}

int bwifi_p2p_close(void)
{
    int ret = BWIFI_R_OK;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_OK;
    }

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, NET_HIGHEST_FREQ);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());

    /* take p2p mutex */
    osMutexAcquire(p2p_mutex, osWaitForever);
    wifi_p2p_cmd_stop_find();
    wifi_p2p_cmd_group_remove("*");
    if (wifi_p2p_cfg_get_p2p_enhance()) {
        wifi_p2p_deinit();
    }

#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
#if LWIP_DHCP
    bwifi_dhcpd_stop(WIFI_IF_P2P);
#endif
#endif
    bwifi_lwip_netif_deinit(WIFI_IF_P2P);
#endif

    ret = wifi_p2p_cmd_deinit();
    WARN_ON(ret != WIFI_P2P_R_OK);

    bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_IDLE);
    wifi_p2p_cfg_set_p2p_open(false);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, HAL_CMU_FREQ_32K);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    osMutexRelease(p2p_mutex);
    return ret;
}

#if (WIFI_STACK_VER == 1)
int bwifi_p2p_reconnect(void)
{
    return wifi_p2p_cmd_reconnect();
}
#endif
#if (WIFI_STACK_VER == 2)
int bwifi_p2p_timeslot_repartition(int sta_dur, int p2p_dur)
{
    struct set_station_p2p_dur cmd;

    cmd.hdr.cmd_id = SET_TDD_STAION_P2P_DUR;
    cmd.hdr.cmd_len = sizeof(struct set_station_p2p_dur) - sizeof(struct ext_vendor_cmd_info_hdr);
    cmd.sta_dur = sta_dur;
    cmd.p2p_dur = p2p_dur;

    return bwifi_ext_vendor_cmd(&cmd.hdr);
}
#endif

#ifdef __P2P_WFD_MODE_SUPPORT__
int bwifi_p2p_set_wfd_subelem(u8 *ie, int len)
{
    u8 *cmd_buf = malloc(len + 18);
    u8 *ptr = cmd_buf;
    char str[16] = {"WFD_SUBELEM_SET "};
    int ret;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (cmd_buf == NULL) {
        return BWIFI_R_COMMON_FAIL;
    }

    memset(ptr, 0, (len + 18));
    memcpy((u8 *)ptr, (u8 *)str, sizeof(str));
    ptr += sizeof(str);
    memcpy((u8 *)ptr, (u8 *)ie, len);

    ret = BWIFI_HAL_API_CALL(p2p_cmd, (u8 *)cmd_buf, strlen((char *)cmd_buf), NULL, NULL);
    free(cmd_buf);
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_p2p_get_wfd_subelem(u8 *ie, int len, int *ret_len)
{
    u8 *cmd_buf = malloc(len + 18);
    char str[16] = {"WFD_SUBELEM_GET "};
    int ret;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (cmd_buf == NULL) {
        return BWIFI_R_COMMON_FAIL;
    }

    memset(cmd_buf, 0, (len + 18));
    memcpy((u8 *)cmd_buf, (u8 *)str, sizeof(str));
    strcpy((char *)(cmd_buf + sizeof(str)), (char *)ie);
    memset(ie, 0, len);
    ret = BWIFI_HAL_API_CALL(p2p_cmd, (u8 *)cmd_buf, strlen((char *)cmd_buf), (char *)ie, &len);
    if (ret == BWIFI_R_OK) {
        *ret_len = len;
    }
    free(cmd_buf);
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}
#endif

/*----------------------- p2p set configuration interface -----------------------*/

void bwifi_p2p_set_p2p_enhance(bool enable)
{
    ASSERT(!bwifi_p2p_is_open(), "%s", __func__);
    wifi_p2p_cfg_set_p2p_enhance(enable);
}

bool bwifi_p2p_get_p2p_enhance(void)
{
    return wifi_p2p_cfg_get_p2p_enhance();
}

int bwifi_p2p_set_wildcard_ssid(char *ssid)
{
    if (ssid == NULL || strlen(ssid) > WIFI_P2P_MAX_SSID_LEN)
        return BWIFI_R_INVALID_ARG;

    wifi_p2p_cfg_set_wildcard_ssid(ssid);

    if (wifi_p2p_cfg_get_p2p_open()) {
        return wifi_p2p_cmd_set_wildcard_ssid(ssid);
    } else {
        BWIFI_P2P_CFG_APPLY_WARN(wildcard_ssid);
        return BWIFI_R_OK;
    }
}

char *bwifi_p2p_get_wildcard_ssid(void)
{
    return wifi_p2p_cfg_get_wildcard_ssid();
}

void bwifi_p2p_set_run_flag(u8 bit)
{
    wifi_p2p_cfg_set_flag(bit);
}

int bwifi_p2p_get_run_flag(void)
{
    return wifi_p2p_cfg_get_flag();
}

int bwifi_p2p_set_2g4_ht40(u8 ht40)
{
    wifi_p2p_cfg_set_2g4_ht40(ht40);

    if (wifi_p2p_cfg_get_p2p_open()) {
        if ((wifi_p2p_cmd_set_go_ht40(ht40) == 0) &&
            (wifi_p2p_cmd_set_go_vht(ht40) == 0) &&
            (wifi_p2p_cmd_set_2g4_ht40(ht40) == 0))
            return BWIFI_R_OK;
        else
            return BWIFI_R_COMMON_FAIL;
    } else {
        BWIFI_P2P_CFG_APPLY_WARN(ht40_2g4);
        return BWIFI_R_OK;
    }
}

int bwifi_p2p_set_5g_ht40(u8 ht40)
{
    wifi_p2p_cfg_set_5g_ht40(ht40);

    if (wifi_p2p_cfg_get_p2p_open()) {
        if ((wifi_p2p_cmd_set_go_ht40(ht40) == 0) &&
            (wifi_p2p_cmd_set_go_vht(ht40) == 0))
            return BWIFI_R_OK;
        else
            return BWIFI_R_COMMON_FAIL;
    } else {
        BWIFI_P2P_CFG_APPLY_WARN(ht40_5g);
        return BWIFI_R_OK;
    }
}

int bwifi_p2p_set_wps_methods(u8 wps_methods)
{
    wifi_p2p_cfg_set_wps_methods(wps_methods);

    if (wifi_p2p_cfg_get_p2p_open()) {
        return wifi_p2p_cmd_set_wps_methods(wps_methods);
    } else {
        BWIFI_P2P_CFG_APPLY_WARN(wps_methods);
        return BWIFI_R_OK;
    }
}

u8 bwifi_p2p_get_wps_methods(void)
{
    return wifi_p2p_cfg_get_wps_methods();
}

void bwifi_p2p_set_op_channel(u8 op_ch)
{
    wifi_p2p_cfg_set_op_chan(op_ch);
    BWIFI_P2P_CFG_APPLY_WARN(op_channel);
}

u8 bwifi_p2p_get_op_channel(void)
{
    return wifi_p2p_cfg_get_op_chan();
}

void bwifi_p2p_set_sta_channel(u8 chan)
{
    wifi_p2p_cfg_set_sta_chan(chan);
    BWIFI_P2P_CFG_APPLY_WARN(sta_channel);
}

int bwifi_p2p_set_name(char *p2p_name)
{
    if (p2p_name == NULL || strlen(p2p_name) > WIFI_P2P_MAX_SSID_LEN)
        return BWIFI_R_INVALID_ARG;

    wifi_p2p_cfg_set_p2p_name(p2p_name);

    if (wifi_p2p_cfg_get_p2p_open()) {
        return wifi_p2p_cmd_set_p2p_name(p2p_name);
    } else {
        BWIFI_P2P_CFG_APPLY_WARN(p2p_name);
        return BWIFI_R_OK;
    }
}

char *bwifi_p2p_get_name(void)
{
    return wifi_p2p_cfg_get_p2p_name();
}

u8 bwifi_p2p_get_p2p_role(void)
{
    if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC || wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GC)
        return BWIFI_P2P_GC_ID;
    else if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GO || wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO)
        return BWIFI_P2P_GO_ID;

    return BWIFI_P2P_UNKNOWN_ID;
}

u8 *bwifi_p2p_get_peer_mac(void)
{
    return wifi_p2p_cfg_get_peer_mac();
}

int bwifi_p2p_set_go_intent(u8 go_intent)
{
    if (go_intent > 15) {
        TRACE(0, "%s unsupport go_intent %d", __func__, go_intent);
        return -1;
    }
    wifi_p2p_cfg_set_go_intent(go_intent);
    BWIFI_P2P_CFG_APPLY_WARN(go_intent);
    return 0;
}

u8 bwifi_p2p_get_go_intent(void)
{
    return wifi_p2p_cfg_get_go_intent();
}

int bwifi_p2p_set_device_type(const char *device_type)
{
    if (!device_type || strcmp(device_type, "") == 0) {
        wifi_p2p_cfg_clear_device_type();
        TRACE(0, "%s : device_type is cleared. Please reconfigure "
              "and restart P2P to apply it.", __func__);
        return BWIFI_R_OK;
    }

    if (wifi_p2p_cfg_set_device_type(device_type) == 0) {
        if (wifi_p2p_cfg_get_p2p_open())
            return wifi_p2p_cmd_set_device_type(device_type);

        BWIFI_P2P_CFG_APPLY_WARN(device_type);
        return BWIFI_R_OK;
    }

    return BWIFI_R_INVALID_ARG;
}

int bwifi_p2p_set_sec_device_type(const char *sec_device_type)
{
    if (!sec_device_type || strcmp(sec_device_type, "") == 0) {
        wifi_p2p_cfg_clear_sec_device_type();
        TRACE(0, "%s : sec_device_type is cleared. Please reconfigure "
              "and restart P2P to apply it.", __func__);
        return BWIFI_R_OK;
    }

    if (wifi_p2p_cfg_set_sec_device_type(sec_device_type) == 0) {
        if (wifi_p2p_cfg_get_p2p_open())
            return wifi_p2p_cmd_set_sec_device_type(sec_device_type);

        BWIFI_P2P_CFG_APPLY_WARN(sec_device_type);
        return BWIFI_R_OK;
    }

    return BWIFI_R_INVALID_ARG;
}

int bwifi_p2p_set_module_name(char *module_name)
{
    if (module_name == NULL || strlen(module_name) > WIFI_P2P_MAX_SSID_LEN)
        return BWIFI_R_INVALID_ARG;

    wifi_p2p_cfg_set_model_name(module_name);

    if (wifi_p2p_cfg_get_p2p_open())
        return wifi_p2p_cmd_set_model_name(module_name);
    else {
        BWIFI_P2P_CFG_APPLY_WARN(module_name);
        return BWIFI_R_OK;
    }
}

char *bwifi_p2p_get_module_name(void)
{
    return wifi_p2p_cfg_get_model_name();
}

int bwifi_p2p_set_wps_pin(char *pin)
{
    if (!pin || strlen(pin) > WIFI_P2P_WPS_PIN_LEN) {
        TRACE(0, "%s: pin is NULL or invalid len.\n", __func__);
        return BWIFI_R_INVALID_ARG;
    }

    wifi_p2p_cfg_set_wps_pin(pin);
    BWIFI_P2P_CFG_APPLY_WARN(wps_pin);
    return BWIFI_R_OK;
}

char *bwifi_p2p_get_wps_pin(void)
{
    return wifi_p2p_cfg_get_wps_pin();
}

void bwifi_p2p_set_wps_active_async(void)
{
    wifi_p2p_cfg_set_flag(WIFI_P2P_WPS_ACTIVE_ASYNC);
}

/*-----------------------------------------------------p2p fucntion interface -------------  --------------------*/
int bwifi_p2p_peer(char *mac, char *buf, int len)
{
    if (mac == NULL || buf == NULL)
        return BWIFI_R_INVALID_ARG;
    return wifi_p2p_cmd_peer(mac, buf, len);
}

int bwifi_p2p_peers(char *buf, int len)
{
    if (buf == NULL)
        return BWIFI_R_INVALID_ARG;

    return wifi_p2p_cmd_peers(buf, len);
}

int bwifi_p2p_persist_go_set(char *ssid, char *pwd)
{
    int ret = 0;

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_persist_go_set(ssid, pwd);
    } else {
        ret = wifi_p2p_cmd_set_persistent_apinfo(ssid, pwd);
    }
    return ret;
}

int bwifi_p2p_persist_go_start(char *param)
{
    int ret = 0;
    BWIFI_P2P_STATUS_T prev_state = bwifi_p2p_get_current_status();

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    /* To accelerate GO startup, the GO_STARTING state is set here for frequency boosting */
    bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_GO_STARTING);

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_persist_go_start(param);
    } else {
        ret = wifi_p2p_cmd_group_add(param);
    }

    if (ret != 0) {
        bwifi_p2p_set_current_status(prev_state);
    } else {
        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_GO_STARTED);
    }

    return ret;
}

int bwifi_p2p_remove_client(u8 *mac)
{
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    return wifi_p2p_cmd_remove_client(mac);
}

int bwifi_p2p_persist_go_stop(void)
{
    int ret = 0;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_persist_go_stop();
    } else {
        ret = wifi_p2p_cmd_group_remove("*");
    }
    if (ret == 0)
        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);

    return ret;

}

int bwifi_p2p_connect_persist_go(struct bwifi_p2p_connect_config *p2p_config, int timeout)
{
    int ret = 0;

    if (!p2p_config) {
        TRACE(0, "%s: p2p_config is null\n", __func__);
        return BWIFI_R_INVALID_ARG;
    }

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (p2p_config->config.ssid_len > WIFI_P2P_MAX_SSID_LEN) {
        return BWIFI_R_INVALID_ARG;
    }

    if (strlen((char*)p2p_config->config.passwd) > WIFI_P2P_MAX_PWD_LEN) {
        return BWIFI_R_INVALID_PASSWORD;
    }

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_connect_persist_go(p2p_config, timeout);
    } else {
        ret = wifi_p2p_cmd_persistent_connect(p2p_config);
    }

    return ret;

}


int bwifi_p2p_disconnect_persist_go(void)
{
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);
    if (wifi_p2p_cfg_get_p2p_enhance()) {
        return wifi_p2p_disconnect_persist_go();
    } else {
        return wifi_p2p_cmd_disconnect();
    }
}

int bwifi_p2p_connect(u8 *mac)
{
    int ret = 0;
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_connect(mac);
    } else {
        ret = wifi_p2p_cmd_ext_connect(mac, wifi_p2p_channel_to_freq(bwifi_p2p_get_op_channel()),
                                       wifi_p2p_cfg_get_go_intent(), WIFI_P2P_DEV_PW_PUSHBUTTON, 0, 1);
    }
    if (ret == BWIFI_R_OK)
        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_P2P_CONNECTING);
    return ret;
}

int bwifi_p2p_disconnect(u8 *mac)
{
    bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        return wifi_p2p_disconnect(mac);
    } else {
        return wifi_p2p_cmd_disconnect();
    }
}

int bwifi_p2p_listen(int timeout, bool force)
{
    int ret = 0;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    wifi_p2p_cfg_clr_flag(WIFI_P2P_FORCE_LISTEN);

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        if (force)
            ret = wifi_p2p_force_listen();
        else
            ret = wifi_p2p_listen(timeout);
    } else {
        ret = wifi_p2p_cmd_listen(timeout);
    }
    if (ret == 0)
        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_P2P_LISTEN);

    return ret;
}

int bwifi_p2p_stop_listen(void)
{
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (bwifi_p2p_get_current_status() < BWIFI_P2P_STATUS_CONNECTED )
        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_IDLE);
    if (wifi_p2p_cfg_get_p2p_enhance()) {
        return wifi_p2p_stop_listen();
    } else {
        return wifi_p2p_cmd_listen(1);
    }
}
int bwifi_p2p_find(char *param, bool force)
{
    int ret = 0;
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (param == NULL || strlen(param) > WIFI_P2P_FIND_PARAM_LEN)
        return BWIFI_R_INVALID_ARG;

    wifi_p2p_cfg_clr_flag(WIFI_P2P_FORCE_FIND);

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        if (force)
            ret = wifi_p2p_force_find(param);
        else
            ret = wifi_p2p_find(param);
    } else {
        ret = wifi_p2p_cmd_find(param);
    }

    if (ret == 0)
        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_P2P_FIND);

    return ret;
}

int bwifi_p2p_stop_find(void)
{
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (bwifi_p2p_get_current_status() < BWIFI_P2P_STATUS_CONNECTED )
        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_IDLE);

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        return wifi_p2p_stop_find();
    } else {
        return wifi_p2p_cmd_stop_find();
    }
}

int bwifi_p2p_clr_force(void)
{
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (bwifi_p2p_get_current_status() < BWIFI_P2P_STATUS_CONNECTED )
        bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_IDLE);

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        return wifi_p2p_force_clr();
    } else {
        return BWIFI_R_COMMON_FAIL;
    }
}

int bwifi_p2p_flush(void)
{
    int ret = wifi_p2p_cmd_p2p_flush();

    if (ret != BWIFI_R_OK)
        return ret;

    return wifi_p2p_cmd_bss_flush();
}

int bwifi_p2p_concurrent_check(void)
{
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_OK;
    }

#if (WIFI_STACK_VER == 1)
    /* WIFI_STACK_VER = 1 don't support multi-channel,
     * if P2P is on, wifi connect return fail.
     */
    if (bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_CONNECTED) {
        TRACE(0, "%s P2P is on, reject wifi connect\n", __func__);
        return BWIFI_R_STATUS_ERROR;
    }
#endif
    if (bwifi_p2p_get_current_status() == BWIFI_P2P_STATUS_P2P_CONNECTING) {
        TRACE(0, "%s P2P is connecting, reject wifi connect\n", __func__);
        return BWIFI_R_STATUS_ERROR;
    }

    /* Stop P2P find before wifi connect, don't support
     * wifi connect and P2P listen/find concurrently.
     */
    bwifi_p2p_stop_find();
    /* Low memory flush p2p scan result */
    bwifi_p2p_flush();
    return BWIFI_R_OK;
}

int bwifi_p2p_join(u8 *mac)
{
    if (!mac) {
        TRACE(0, "%s: mac is NULL.\n", __func__);
        return BWIFI_R_INVALID_ARG;
    }

    wifi_p2p_cfg_set_flag(WIFI_P2P_CONNECT_WITH_JOIN);
    if (bwifi_p2p_connect(mac) != BWIFI_R_OK) {
        TRACE(0, "%s: p2p connect FAILED.\n", __func__);
        return BWIFI_R_COMMON_FAIL;
    }
    return BWIFI_R_OK;
}

int bwifi_p2p_wps_pbc_active(char *p2p_dev_addr)
{
    return wifi_p2p_cmd_wps_pbc(p2p_dev_addr);
}

int bwifi_p2p_wps_pin_active(char *p2p_dev_addr, char *pin)
{
    return wifi_p2p_cmd_wps_pin(p2p_dev_addr, pin);
}

int bwifi_p2p_wps_cancel(void)
{
    return wifi_p2p_cmd_wps_cancel(NULL);
}

int bwifi_p2p_go_get_client_list(struct bwifi_mac_addr *mac_list, int *count)
{
    int num;

    if (mac_list == NULL || count == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    num = wifi_p2p_cmd_go_peer_query(mac_list, *count);
    if (num < 0) {
        TRACE(0, "Failed to get GO client list!\n");
        return BWIFI_R_COMMON_FAIL;
    }
    *count = num;
    return BWIFI_R_OK;
}

int bwifi_p2p_gc_get_bssid(uint8_t *bssid)
{
    if (bssid == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (wifi_p2p_cmd_gc_get_bssid(bssid)) {
        TRACE(0, "Failed to get GC bssid!\n");
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

int bwifi_p2p_gc_get_go_rssi(void)
{
    uint8_t bssid[6];
    int8_t rssi = 0;

    if (bwifi_p2p_gc_get_bssid(bssid))
        return -128;

    if (BWIFI_HAL_API_CALL(get_station_linkinfo, bssid, RSSI, &rssi))
        return -128;

    return rssi;
}

int bwifi_p2p_get_sta_linkinfo(uint8_t *mac_addr, struct bwifi_station_linkinfo *info)
{
    int ret = -1;

    if (!info || !mac_addr)
        return BWIFI_R_INVALID_ARG;

    if ((bwifi_p2p_get_p2p_role() == BWIFI_P2P_GC_ID &&
         bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_CONNECTED) ||
        (bwifi_p2p_get_p2p_role() == BWIFI_P2P_GO_ID &&
         bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_GO_DHCPD)) {
        ret = BWIFI_HAL_API_CALL(get_station_linkinfo, mac_addr, ALLINFO, info);
        if (!ret)
            return BWIFI_R_OK;
    } else {
        return BWIFI_R_STATUS_ERROR;
    }

    return BWIFI_R_COMMON_FAIL;
}

#ifdef __WIFI_P2P_RECOVERY__
int bwifi_p2p_recovery(void)
{
    int ret;
    uint8_t p2p_mode = wifi_p2p_cfg_get_p2p_mode();

    if (p2p_mode == P2P_MODE_INVALID) {
        return BWIFI_R_STATUS_ERROR;
    }

    ret = bwifi_p2p_open();
    if (ret == BWIFI_R_OK) {
        if (p2p_mode == P2P_MODE_PST_GO) {
            ret = bwifi_p2p_persist_go_start(wifi_p2p_cfg_get_persist_go_param());
        } else if (p2p_mode == P2P_MODE_PST_GC) {
            ret = bwifi_p2p_connect_persist_go(wifi_p2p_pst_gc_get_cfg(),
                                               wifi_p2p_cfg_get_pst_gc_connect_timeout());
        }
    }

    TRACE(0, "P2P mode=%d, recovery status=%d\n", p2p_mode, ret);

    return ret;
}
#endif
