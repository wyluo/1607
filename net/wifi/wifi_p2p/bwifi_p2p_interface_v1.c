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
#include "hal_timer.h"
#include "bwifi_interface.h"
#include "bwifi_p2p_interface.h"
#include "bwifi_interface_v1_i.h"
#if LWIP_ETHERNETIF
#include "bwifi_lwip.h"
#endif
#include "wifi_p2p_main.h"

struct ip_info _p2p_current_ip = {0};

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

const char *bwifi_p2p_status_str_get(BWIFI_P2P_STATUS_T status)
{
    if (status >= BWIFI_P2P_STATUS_IDLE && status < BWIFI_P2P_STATUS_END_DEF)
        return p2p_status[status];

    return NULL;
}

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

void bwifi_p2p_change_status(BWIFI_P2P_STATUS_T new_status)
{
    struct coex_cmd_param param;
    uint32_t epta_param[COEX_NOTIFY_MAX_LEN] = {0};

    TRACE(0, "p2p status: %s -> %s\n", p2p_status[_p2p_current_status], p2p_status[new_status]);
    _p2p_current_status = new_status;

    if (new_status == BWIFI_P2P_STATUS_IDLE || new_status == BWIFI_P2P_STATUS_GOT_IP)
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, HAL_CMU_FREQ_32K);
    else
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, NET_HIGHEST_FREQ);

#ifdef __WIFI_PM__
    if (new_status == BWIFI_P2P_STATUS_GOT_IP || new_status == BWIFI_P2P_STATUS_GO_DHCPD)
        bwifi_set_ps_cfg(WIFI_IF_P2P, bwifi_get_ifa_ps_cfg(WIFI_IF_P2P));
    else if (new_status == BWIFI_P2P_STATUS_IDLE)
        bwifi_set_ps_cfg(WIFI_IF_P2P, 1);
    else if (new_status == BWIFI_P2P_STATUS_CONNECTED)
        bwifi_set_ps_cfg(WIFI_IF_P2P, 0);
#endif

    if (new_status == BWIFI_P2P_STATUS_IDLE) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_DISCONNECTED;
    } else if (new_status == BWIFI_P2P_STATUS_P2P_CONNECTING) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTING;
    } else if (new_status == BWIFI_P2P_STATUS_CONNECTED) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTED;
    } else if (new_status == BWIFI_P2P_STATUS_GOT_IP) {
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_GOT_IP;
    } else {
        return;
    }

    epta_param[COEX_NOTIFY_TYPE_OFFSET] = WIFI_IF_P2P;
    param.id = COEX_EPTA_STAT_NOTIFY;
    param.value = epta_param;
    param.len = COEX_NOTIFY_MAX_LEN;

    BWIFI_HAL_API_CALL(coex_cmd, &param);
}

bool bwifi_p2p_is_open(void)
{
    return wifi_p2p_cfg_get_p2p_open();
}

int bwifi_p2p_init(void)
{
    char device_name[100] = {0};
    uint32_t data;
    int ret = 0;
    uint8 mac[6] = {0};

    ASSERT(!bwifi_p2p_is_open(), "%s", __func__);

    wifi_p2p_cfg_init();
    data = (rand() % 255);
    if (bwifi_get_dev_mac(WIFI_IF_STATION, mac) == BWIFI_R_OK)
        ret = snprintf(device_name, sizeof(device_name), "bes_p2p_%02x_%02x_%02x", mac[0], mac[4], mac[5]);
    else
        ret = snprintf(device_name, sizeof(device_name), "bes_p2p_%d", data);
    if (ret < 0 || ret >= sizeof(device_name))
        return BWIFI_R_INIT_FAIL;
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
    ret = wifi_p2p_cmd_init();
    if (ret)
        goto out;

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

    bwifi_p2p_change_status(BWIFI_P2P_STATUS_IDLE);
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
    WARN_ON(ret != BWIFI_R_OK);

    bwifi_p2p_change_status(BWIFI_P2P_STATUS_IDLE);
    wifi_p2p_cfg_set_p2p_open(false);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, HAL_CMU_FREQ_32K);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    osMutexRelease(p2p_mutex);
    return ret;
}

int bwifi_p2p_reconnect(void)
{
    return wifi_p2p_cmd_reconnect();
}

#ifdef __P2P_WFD_MODE_SUPPORT__
int bwifi_p2p_set_wfd_subelem(uint8_t *ie, int len)
{
    uint8_t *cmd_buf = malloc(len + 18);
    uint8_t *ptr = cmd_buf;
    char str[16] = {"WFD_SUBELEM_SET "};
    int ret;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (cmd_buf == NULL) {
        return BWIFI_R_COMMON_FAIL;
    }

    memset(ptr, 0, (len + 18));
    memcpy((uint8_t *)ptr, (uint8_t *)str, sizeof(str));
    ptr += sizeof(str);
    memcpy((uint8_t *)ptr, (uint8_t *)ie, len);

    ret = BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen((char *)cmd_buf), NULL, NULL);
    free(cmd_buf);
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_p2p_get_wfd_subelem(uint8_t *ie, int len, int *ret_len)
{
    uint8_t *cmd_buf = malloc(len + 18);
    char str[16] = {"WFD_SUBELEM_GET "};
    int ret;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (cmd_buf == NULL) {
        return BWIFI_R_COMMON_FAIL;
    }

    memset(cmd_buf, 0, (len + 18));
    memcpy((uint8_t *)cmd_buf, (uint8_t *)str, sizeof(str));
    strcpy((char *)(cmd_buf + sizeof(str)), (char *)ie);
    memset(ie, 0, len);
    ret = BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen((char *)cmd_buf), (char *)ie, &len);
    if (ret == BWIFI_R_OK) {
        *ret_len = len;
    }
    free(cmd_buf);
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}
#endif

/*----------------------- p2p set configuration interface -----------------------*/

int bwifi_p2p_set_p2p_enhance(bool enable)
{
    ASSERT(!bwifi_p2p_is_open(), "%s", __func__);
    wifi_p2p_cfg_set_p2p_enhance(enable);

    return BWIFI_R_OK;
}

int bwifi_p2p_get_p2p_enhance(bool *enhance_enable)
{
    if (!enhance_enable)
        return BWIFI_R_INVALID_ARG;

    *enhance_enable = wifi_p2p_cfg_get_p2p_enhance();

    return BWIFI_R_OK;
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

int bwifi_p2p_get_wildcard_ssid(char *ssid, uint8_t len)
{
    uint8_t data_len;

    if (!ssid || len == 0)
        return BWIFI_R_INVALID_ARG;

    data_len = min(FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_wildcard_ssid), len);
    memcpy(ssid, wifi_p2p_cfg_get_wildcard_ssid(), data_len);
    ssid[data_len - 1] = 0;

    return BWIFI_R_OK;
}

int bwifi_p2p_set_run_flag(uint8_t bit)
{
    wifi_p2p_cfg_set_flag(bit);

    return BWIFI_R_OK;
}

int bwifi_p2p_get_run_flag(uint32_t *flag)
{
    if (!flag)
        return BWIFI_R_INVALID_ARG;

    *flag = wifi_p2p_cfg_get_flag();

    return BWIFI_R_OK;
}

int bwifi_p2p_set_2g4_ht40(uint8_t ht40)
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

int bwifi_p2p_set_5g_ht40(uint8_t ht40)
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

int bwifi_p2p_set_wps_methods(uint8_t wps_methods)
{
    wifi_p2p_cfg_set_wps_methods(wps_methods);

    if (wifi_p2p_cfg_get_p2p_open()) {
        return wifi_p2p_cmd_set_wps_methods(wps_methods);
    } else {
        BWIFI_P2P_CFG_APPLY_WARN(wps_methods);
        return BWIFI_R_OK;
    }
}

int bwifi_p2p_get_wps_methods(uint8_t *methods)
{
    if (!methods)
        return BWIFI_R_INVALID_ARG;

    *methods = wifi_p2p_cfg_get_wps_methods();

    return BWIFI_R_OK;
}

int bwifi_p2p_set_op_channel(uint8_t op_ch)
{
    wifi_p2p_cfg_set_op_chan(op_ch);
    BWIFI_P2P_CFG_APPLY_WARN(op_channel);

    return BWIFI_R_OK;
}

int bwifi_p2p_get_op_channel(uint8_t *ch)
{
    if (!ch)
        return BWIFI_R_INVALID_ARG;

    *ch = wifi_p2p_cfg_get_op_chan();

    return BWIFI_R_OK;
}

void bwifi_p2p_set_sta_channel(uint8_t chan)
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

int bwifi_p2p_get_name(char *name, uint8_t len)
{
    uint8_t data_len;

    if (!name || len == 0)
        return BWIFI_R_INVALID_ARG;

    data_len = min(FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_p2p_name), len);
    memcpy(name, wifi_p2p_cfg_get_p2p_name(), data_len);
    name[data_len - 1] = 0;

    return BWIFI_R_OK;
}

uint8_t bwifi_p2p_get_p2p_role(void)
{
    if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC || wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GC)
        return BWIFI_P2P_GC_ID;
    else if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GO || wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO)
        return BWIFI_P2P_GO_ID;

    return BWIFI_P2P_UNKNOWN_ID;
}

int bwifi_p2p_get_peer_mac(uint8_t *mac, uint8_t len)
{
    if (!mac || len != ETH_ALEN)
        return BWIFI_R_INVALID_ARG;

    memcpy(mac, wifi_p2p_cfg_get_peer_mac(), len);

    return BWIFI_R_OK;
}

int bwifi_p2p_set_go_intent(uint8_t go_intent)
{
    if (go_intent > 15) {
        TRACE(0, "%s unsupport go_intent %d", __func__, go_intent);
        return -1;
    }
    wifi_p2p_cfg_set_go_intent(go_intent);
    BWIFI_P2P_CFG_APPLY_WARN(go_intent);
    return 0;
}

int bwifi_p2p_get_go_intent(uint8_t *intent)
{
    if (!intent)
        return BWIFI_R_INVALID_ARG;

    *intent = wifi_p2p_cfg_get_go_intent();

    return BWIFI_R_OK;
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

int bwifi_p2p_get_module_name(char *name, uint8_t len)
{
    uint8_t data_len;

    if (!name || len == 0)
        return BWIFI_R_INVALID_ARG;

    data_len = min(FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_model_name), len);
    memcpy(name, wifi_p2p_cfg_get_model_name(), data_len);
    name[data_len - 1] = 0;

    return BWIFI_R_OK;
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

int bwifi_p2p_get_wps_pin(char *wps_pin, uint8_t len)
{
    uint8_t data_len;

    if (!wps_pin || len == 0)
        return BWIFI_R_INVALID_ARG;

    data_len = min(FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_wps_pin), len);
    memcpy(wps_pin, wifi_p2p_cfg_get_wps_pin(), data_len);
    wps_pin[data_len - 1] = 0;

    return BWIFI_R_OK;
}

void bwifi_p2p_set_wps_active_async(void)
{
    wifi_p2p_cfg_set_flag(WIFI_P2P_WPS_ACTIVE_ASYNC);
}

/*-----------------------------------------------------p2p function interface -------------  --------------------*/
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
    BWIFI_P2P_STATUS_T prev_state = _p2p_current_status;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    /* To accelerate GO startup, the GO_STARTING state is set here for frequency boosting */
    bwifi_p2p_change_status(BWIFI_P2P_STATUS_GO_STARTING);

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_persist_go_start(param);
    } else {
        ret = wifi_p2p_cmd_group_add(param);
    }

    if (ret != 0) {
        bwifi_p2p_change_status(prev_state);
    } else {
        bwifi_p2p_change_status(BWIFI_P2P_STATUS_GO_STARTED);
    }

    return ret;
}

int bwifi_p2p_remove_client(uint8_t *mac)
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

    if (_p2p_current_status == BWIFI_P2P_STATUS_IDLE || _p2p_current_status == BWIFI_P2P_STATUS_P2P_DISCONNECTING) {
        return BWIFI_R_STATUS_ERROR;
    }

    bwifi_p2p_change_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);
    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_persist_go_stop();
    } else {
        ret = wifi_p2p_cmd_group_remove("*");
    }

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
    int ret = 0;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (_p2p_current_status == BWIFI_P2P_STATUS_IDLE || _p2p_current_status == BWIFI_P2P_STATUS_P2P_DISCONNECTING) {
        return BWIFI_R_STATUS_ERROR;
    }

    bwifi_p2p_change_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);
    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_disconnect_persist_go();
    } else {
        ret = wifi_p2p_cmd_disconnect();
    }

    return ret;
}

int bwifi_p2p_connect(uint8_t *mac)
{
    int ret = 0;
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_connect(mac);
    } else {
        uint8_t ch = wifi_p2p_cfg_get_op_chan();
        ret = wifi_p2p_cmd_ext_connect(mac, wifi_p2p_channel_to_freq(ch),
                                       wifi_p2p_cfg_get_go_intent(), WIFI_P2P_DEV_PW_PUSHBUTTON, 0, 1);
    }
    if (ret == BWIFI_R_OK)
        bwifi_p2p_change_status(BWIFI_P2P_STATUS_P2P_CONNECTING);
    return ret;
}

int bwifi_p2p_disconnect(uint8_t *mac)
{
    int ret = 0;

    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (_p2p_current_status == BWIFI_P2P_STATUS_IDLE || _p2p_current_status == BWIFI_P2P_STATUS_P2P_DISCONNECTING) {
        return BWIFI_R_STATUS_ERROR;
    }

    bwifi_p2p_change_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);
    if (wifi_p2p_cfg_get_p2p_enhance()) {
        ret = wifi_p2p_disconnect(mac);
    } else {
        ret = wifi_p2p_cmd_disconnect();
    }

    return ret;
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
        bwifi_p2p_change_status(BWIFI_P2P_STATUS_P2P_LISTEN);

    return ret;
}

int bwifi_p2p_stop_listen(void)
{
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (_p2p_current_status < BWIFI_P2P_STATUS_CONNECTED)
        bwifi_p2p_change_status(BWIFI_P2P_STATUS_IDLE);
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
        bwifi_p2p_change_status(BWIFI_P2P_STATUS_P2P_FIND);

    return ret;
}

int bwifi_p2p_stop_find(void)
{
    if (bwifi_p2p_is_open() == false) {
        return BWIFI_R_STATUS_ERROR;
    }

    if (_p2p_current_status < BWIFI_P2P_STATUS_CONNECTED)
        bwifi_p2p_change_status(BWIFI_P2P_STATUS_IDLE);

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

    if (_p2p_current_status < BWIFI_P2P_STATUS_CONNECTED)
        bwifi_p2p_change_status(BWIFI_P2P_STATUS_IDLE);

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

    /* if P2P is on, wifi connect return fail. */
    if (_p2p_current_status >= BWIFI_P2P_STATUS_CONNECTED) {
        TRACE(0, "%s P2P is on, reject wifi connect\n", __func__);
        return BWIFI_R_STATUS_ERROR;
    }

    if (_p2p_current_status == BWIFI_P2P_STATUS_P2P_CONNECTING) {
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

int bwifi_p2p_join(uint8_t *mac)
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

int bwifi_p2p_gc_get_bss_capa(struct bwifi_bss_capa *capa)
{
    int ret;

    if (!capa) {
        return BWIFI_R_INVALID_ARG;
    }

    if (bwifi_p2p_get_p2p_role() != BWIFI_P2P_GC_ID ||
        bwifi_p2p_get_current_status() < BWIFI_P2P_STATUS_CONNECTED) {
        return BWIFI_R_STATUS_ERROR;
    }

    ret = BWIFI_HAL_API_CALL(get_current_bss_capa, WIFI_IF_P2P, capa);

    return (ret) ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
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
         _p2p_current_status >= BWIFI_P2P_STATUS_CONNECTED) ||
        (bwifi_p2p_get_p2p_role() == BWIFI_P2P_GO_ID &&
         _p2p_current_status >= BWIFI_P2P_STATUS_GO_DHCPD)) {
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

static int wifi_p2p_event_to_conn_stat(BWIFI_P2P_EVENT_ID evt_id)
{
    switch (evt_id) {
    case EVENT_P2P_GROUP_REMOVE:
        return WIFI_P2P_CONN_GROUP_REMOVE;
    case EVENT_P2P_GO_NEG_REQ:
        return WIFI_P2P_CONN_GO_NEG_REQ;
    case EVENT_P2P_GO_NEG_COMP:
        return WIFI_P2P_CONN_GO_NEG_COMP;
    case EVENT_P2P_INVITATION_RESULT:
        return WIFI_P2P_CONN_INVITATION_RESULT;
    case EVENT_P2P_SD_REQ:
        return WIFI_P2P_CONN_SD_REQ;
    case EVENT_P2P_SD_RESP:
        return WIFI_P2P_CONN_SD_RESP;
    case EVENT_P2P_SD_PROVISION_DIS:
        return WIFI_P2P_CONN_SD_PROVISION_DIS;
    case EVENT_P2P_GROUP_STARTED:
        return WIFI_P2P_CONN_GROUP_STARTED;
    case EVENT_P2P_GROUP_FORMATION_FAILURE:
        return WIFI_P2P_CONN_GROUP_FORMATION_FAILURE;
    case EVENT_P2P_GROUP_WPS_FAILED:
        return WIFI_P2P_CONN_GROUP_WPS_FAILED;
    case EVENT_P2P_INVITAITON_RECV:
        return WIFI_P2P_CONN_INVITAITON_RECV;
    case EVENT_P2P_CONNECTING:
        return WIFI_P2P_CONN_CONNECTING;
    case EVENT_P2P_WPS_CONNECTED:
        return WIFI_P2P_CONN_WPS_CONNECTED;
    case EVENT_P2P_CONNECTED:
        return WIFI_P2P_CONN_CONNECTED;
    case EVENT_P2P_DISCONNECT:
        return WIFI_P2P_CONN_DISCONNECT;
    case EVENT_P2P_GOTIP:
        return WIFI_P2P_CONN_GOTIP;
    case EVENT_P2P_SCANDONE:
        return WIFI_P2P_CONN_SCANDONE;
    case EVENT_P2P_GC_AUTHED:
        return WIFI_P2P_CONN_GC_AUTHED;
    case EVENT_P2P_GC_DEAUTHED:
        return WIFI_P2P_CONN_GC_DEAUTHED;
    default:
        return -1;
    }
    return -1;
}

static int wifi_p2p_stat_update(BWIFI_P2P_EVENT_ID evt_id)
{
    int con_stat = wifi_p2p_event_to_conn_stat(evt_id);

    if (con_stat != -1)
        wifi_p2p_conn_set_stat(con_stat);

    return 0;
}

static void wifi_p2p_send_event(BWIFI_P2P_EVENT_ID event_id)
{
    BWIFI_SYSTEM_EVENT_T event;

    memset(&event, 0, sizeof(event));
    event.event_id = EVENT_P2PMODE_EVENT;

    if (event_id == EVENT_P2P_GROUP_STARTED) {
        event.event_info.p2p_event.p2p_event_id = EVENT_P2P_GROUP_STARTED;
        event.event_info.p2p_event.p2p_event.p2p_group_start.client = 1;
    } else if (event_id == EVENT_P2P_GROUP_REMOVE) {
        event.event_info.p2p_event.p2p_event_id = EVENT_P2P_GROUP_REMOVE;
        strcpy(event.event_info.p2p_event.p2p_event.p2p_group_remove.role, "client");
    } else {
        TRACE(0, "%s: Invalid event_id=%d\n", __func__, event_id);
        return;
    }
    bwifi_send_event(&event);
}

bool bwifi_p2p_event_handle(BWIFI_EVENT_P2P_T *event)
{
    bool notify = true;
    BWIFI_P2P_EVENT_ID evt_id;
    BWIFI_P2P_EVENT_INFO_U *p2p_event;

    if (!event)
        return false;

    evt_id = event->p2p_event_id;
    p2p_event = &event->p2p_event;

    TRACE(0, "%s P2P_MODE_EVENT=%d\n", __func__, evt_id);
    wifi_p2p_stat_update(evt_id);

    switch (evt_id) {
    case EVENT_P2P_CONNECTED:
        TRACE(0, "EVENT_P2P_CONNECTED p2p_mode=%d\n", wifi_p2p_cfg_get_p2p_mode());
        wifi_p2p_conn_finish();
        if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_NEGO_GO &&
            wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO) {
            /* When PTK rekey success, wpa_supplicant send EVENT_P2P_CONNECTED to P2P service */
            if (bwifi_p2p_get_current_status() == BWIFI_P2P_STATUS_GOT_IP)
            {
                TRACE(0, "got_ip stat drop connected evt\n");
                return false;
            }
            wifi_p2p_gc_set_flag(WIFI_P2P_GC_CONNECTED);
            bwifi_p2p_change_status(BWIFI_P2P_STATUS_CONNECTED);
#if LWIP_SUPPORT
            bwifi_net_link_status_change(WIFI_IF_P2P, LINK_UP);
#endif
            wifi_p2p_cmd_p2p_flush();
            wifi_p2p_cmd_bss_flush();
        } else if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO) {
            wifi_p2p_go_set_flag(WIFI_P2P_GO_START);
        }
        break;

    case EVENT_P2P_CONNECTING:
        WIFI_P2P_EVENT_DBG("EVENT_P2P_CONNECTING state = %d\n", p2p_event->connecting.state);
        if (p2p_event->connecting.state == INTER_STATE_AUTH_REJECT ||
            p2p_event->connecting.state == INTER_STATE_AUTH_TIMEOUT ||
            p2p_event->connecting.state == INTER_STATE_ASSOC_REJECT ||
            p2p_event->connecting.state == INTER_STATE_ASSOC_TIMEOUT ||
            p2p_event->connecting.state == INTER_STATE_HANDSHAKE_FAIL) {
            /* Do nothing */
        }
        /* When PTK rekey start, wpa_supplicant will send INTER_STATE_GROUP_HANDSHAKE to P2P service */
        if (bwifi_p2p_get_current_status() == BWIFI_P2P_STATUS_GOT_IP &&
            p2p_event->connecting.state == INTER_STATE_GROUP_HANDSHAKE)
        {
            TRACE(0, "got_ip stat drop 4-way evt\n");
            return false;
        }
        /*
         * Currently, since there is no role negotiation process when connecting through
         * persistent GC, there is no EVENT_P2P_GROUP_STARTED event generated.
         * In order to be consistent with NEGO GC, this event needs to be manually triggered
         */
        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC)
            wifi_p2p_send_event(EVENT_P2P_GROUP_STARTED);
        break;

    case EVENT_P2P_GROUP_REMOVE:
    case EVENT_P2P_GROUP_FORMATION_FAILURE:
        /* Add status check, prevent bwifi_p2p_iface_reset repeatedly. */
        if (wifi_p2p_cfg_get_p2p_mode() > P2P_MODE_PST_GC) {
#if LWIP_SUPPORT
            if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO ||
                wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GO) {
                bwifi_p2p_change_status(BWIFI_P2P_STATUS_IDLE);
                bwifi_dhcpd_stop(WIFI_IF_P2P);
            }
#endif
            if (evt_id == EVENT_P2P_GROUP_FORMATION_FAILURE)
                wifi_p2p_conn_stop();
        }
        break;

    case EVENT_P2P_DISCONNECT:
        bwifi_p2p_change_status(BWIFI_P2P_STATUS_IDLE);
        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GC ||
            wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC) {
#if LWIP_SUPPORT
            bwifi_net_link_status_change(WIFI_IF_P2P, LINK_DOWN);
#endif
        }
        if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO) {
            if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_CONNECTED))
                wifi_p2p_conn_stop();
        }
        /*
         * Currently, since there is no role negotiation process when connecting through
         * persistent GC, there is no EVENT_P2P_GROUP_REMOVE event generated.
         * In order to be consistent with NEGO GC, this event needs to be manually triggered
         */
        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC) {
            wifi_p2p_send_event(EVENT_P2P_GROUP_REMOVE);
            if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_ENABLD)) {
                /* Attempt to reconnect */
                wifi_p2p_gc_set_flag(WIFI_P2P_GC_RECONNECT);
                notify = false;
            }
        }
        break;

#if LWIP_SUPPORT
#if LWIP_DHCP
    case EVENT_P2P_DHCP_TIMEOUT:
        if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO)
            wifi_p2p_conn_stop();
        break;
#endif

    case EVENT_P2P_GOTIP:
#if LWIP_DHCP
        if (!bwifi_use_static_ip(WIFI_IF_P2P)) {
            bwifi_dhcp_timer_stop(WIFI_IF_P2P);
        }
#endif
        memcpy(&_p2p_current_ip, &(p2p_event->got_ip), sizeof(struct ip_info));
        TRACE(0, "P2P got ip:%s\n", TR_IPV4(_p2p_current_ip.ip));
        TRACE(0, "P2P got mask:%s\n", TR_IPV4(_p2p_current_ip.netmask));
        TRACE(0, "P2P got gw:%s\n", TR_IPV4(_p2p_current_ip.gw));

        /* Notify P2P got ip event to lmac */
        if (BWIFI_HAL_API_CALL(set_ifa_ip, WIFI_IF_P2P, (uint32_t *)&_p2p_current_ip.ip)) {
            TRACE(0, "P2P notify lmac got ip event fail!\n");
        }

        bwifi_p2p_change_status(BWIFI_P2P_STATUS_GOT_IP);
        break;
#endif
    case EVENT_P2P_SD_PROVISION_DIS:
    case EVENT_P2P_INVITAITON_RECV:
    case EVENT_P2P_GO_NEG_REQ:
        if (wifi_p2p_go_check_flag(WIFI_P2P_GO_START)) {
            wifi_p2p_conn_start(0);
            break;
        }

        /* When p2p gc conneted, drop p2p connect flow by other p2p device */
        if (bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_CONNECTED &&
            (wifi_p2p_gc_check_flag(WIFI_P2P_GC_CONNECTED))) {
            if (wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_CONNECT) == 0)
                break;
        }

        if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_CONNECTED) &&
            wifi_p2p_gc_check_flag(WIFI_P2P_GC_PERSISTENT) == 0) {
            wifi_p2p_conn_stop();
        }

        if (evt_id == EVENT_P2P_GO_NEG_REQ)
            wifi_p2p_conn_set_peer_mac(p2p_event->p2p_go_neg_req.peer);
        else if (evt_id == EVENT_P2P_SD_PROVISION_DIS)
            wifi_p2p_conn_set_peer_mac(p2p_event->p2p_provistion_dis.dev_addr);
        else if (evt_id == EVENT_P2P_INVITAITON_RECV)
            wifi_p2p_conn_set_peer_mac(p2p_event->p2p_invitation_recv.sa);

        if (wifi_p2p_cfg_check_flag(WIFI_P2P_ALLOW_CONNECT) == 0)
            break;

        bwifi_p2p_change_status(BWIFI_P2P_STATUS_P2P_CONNECTING);
        if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_ACTIVE_CONNECT) == 0 &&
            wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_CONNECTTING) == 0) {
            if (evt_id == EVENT_P2P_GO_NEG_REQ)
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_NEGO_REQ);
            else if (evt_id == EVENT_P2P_INVITAITON_RECV) {
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_INVITATION);
                wifi_p2p_conn_set_inv_nid(p2p_event->p2p_invitation_recv.id);
                wifi_p2p_conn_set_inv_op_freq(p2p_event->p2p_invitation_recv.op_freq);
            } else
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION);
            wifi_p2p_conn_start(WIFI_P2P_CONN_PASSIVE_CONN_DELAY);
        } else {
            if (evt_id == EVENT_P2P_GO_NEG_REQ)
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_NEGO_REQ);
            else if (evt_id == EVENT_P2P_INVITAITON_RECV)
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_INVITATION);
            else
                wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION);
        }
        break;

    case EVENT_P2P_GROUP_STARTED:
        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GO ||
            wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO) {
#if LWIP_SUPPORT
            if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO ||
                wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GO)
                bwifi_dhcpd_start(WIFI_IF_P2P);
#endif
            wifi_p2p_cmd_p2p_flush();
            wifi_p2p_cmd_bss_flush();

            bwifi_p2p_change_status(BWIFI_P2P_STATUS_GO_DHCPD);
        }
        break;

    case EVENT_P2P_SCANDONE:
        WIFI_P2P_EVENT_DBG("P2P find scan done, ap_num: %d\n", p2p_event->scan_done.ap_num);
        break;

    case EVENT_P2P_GO_NEG_COMP:
        TRACE(0, "GO neg confirm status: %d local role=%s flag=0x%08x\n", p2p_event->p2p_go_neg_comp.stat,
              p2p_event->p2p_go_neg_comp.p2p_role ? "GO" : "GC", wifi_p2p_conn_get_flag());
        if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_CONNECTTING)) {
            if (wifi_p2p_cfg_get_p2p_mode() > P2P_MODE_PST_GC) {
                if (p2p_event->p2p_go_neg_comp.p2p_role)
                    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GO);
                else
                    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GC);
            }
        }

        if (p2p_event->p2p_go_neg_comp.stat == 0) {
            wifi_p2p_conn_finish();
            if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO)
                wifi_p2p_go_connect(0);
        }
        break;
    case EVENT_P2P_INVITATION_RESULT:
        TRACE(0, "P2P-INVITATION-RESULT status=%d "TR_MACSTR"\n",
              p2p_event->p2p_invitation_res.status,
              TR_MAC2STR(p2p_event->p2p_invitation_res.bssid));
        break;

    case EVENT_P2P_GC_AUTHED:
        p2p_global_params.go_connect_gc_num++;

        TRACE(0, "[P2P GC AUTHE EVENT] New linked add group, linked GC num: %d mac="TR_MACSTR"\n",
              p2p_global_params.go_connect_gc_num, TR_MAC2STR(p2p_event->gc_auth.mac));
        break;

    case EVENT_P2P_GC_DEAUTHED:
        if (p2p_global_params.go_connect_gc_num > 0) {
            p2p_global_params.go_connect_gc_num--;
            TRACE(0, "[P2P GC DEAUTHE EVENT], linked GC num: %d mac="TR_MACSTR" reason: 0x%04x\n",
                  p2p_global_params.go_connect_gc_num, TR_MAC2STR(p2p_event->gc_deauth.mac),
                  p2p_event->gc_deauth.reason);

            if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO && p2p_global_params.go_connect_gc_num == 0)
                wifi_p2p_conn_stop();
            else {
                if (!net_is_zero_mac(p2p_event->gc_deauth.mac) &&
                    !net_is_multicast_mac(p2p_event->gc_deauth.mac)) {
                    wifi_p2p_conn_set_peer_mac(p2p_event->gc_deauth.mac);
                    wifi_p2p_del_station(p2p_event->gc_deauth.mac);
                }
            }
        }
        break;

    case EVENT_P2P_FIND_STOP:
        break;
    case EVENT_P2P_WPS_CONNECTED:
        wifi_p2p_cmd_reconnect();
        break;
    default:
        break;
    }

    if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_TERMINATE) && evt_id != EVENT_P2P_PST_GC_CONNECT_FAIL) {
        notify = false;
    }
    if (!notify) {
        TRACE(0, "p2p_evt_id %d not notify", evt_id);
    }
    return notify;
}
