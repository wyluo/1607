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

#include "bwifi_mgmt_i.h"
#include "bwifi_mgmt.h"
#include "wifi_p2p_main.h"
#include "net_system.h"

typedef void (*wifi_p2p_timer_fn_t)(void *param);

const char *p2p_status[BWIFI_P2P_STATUS_END_DEF] = {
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

#define BWIFI_P2P_CFG_APPLY_WARN(cfg) \
        TRACE(0, "%s: %s config is saved, restart P2P to apply it.\n", __func__, #cfg)

static int bwifi_mgmt_p2p_cmd(struct bwifi_req *req)
{
    int ret;
    struct bwifi_args *in = req->in;
    char *cmd_buf = in->argv[0];
    char *resp = in->argv[1];
    int *resp_len = in->argv[2];

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    ret = BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), resp, resp_len);

    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

void bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_T new_status)
{
    struct coex_cmd_param param;
    uint32_t epta_param[COEX_NOTIFY_MAX_LEN] = {0};

    if (new_status >= BWIFI_P2P_STATUS_END_DEF)
        return;

    TRACE(0, "[WIFI] P2P change status: %s->%s\n",
          p2p_status[BWIFI_STATUS(p2p, WIFI_IF_P2P)], p2p_status[new_status]);

    BWIFI_STATUS(p2p, WIFI_IF_P2P) = new_status;

    if (new_status == BWIFI_P2P_STATUS_IDLE || new_status == BWIFI_P2P_STATUS_GOT_IP)
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, HAL_CMU_FREQ_32K);
    else
        net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, NET_HIGHEST_FREQ);

#ifdef __WIFI_PM__
    if (new_status == BWIFI_P2P_STATUS_GOT_IP || new_status == BWIFI_P2P_STATUS_GO_DHCPD)
        bwifi_mgmt_set_ps_cfg(WIFI_IF_P2P, BWIFI_PS_CFG(WIFI_IF_P2P));
    else if (new_status == BWIFI_P2P_STATUS_IDLE)
        bwifi_mgmt_set_ps_cfg(WIFI_IF_P2P, 1);
    else if (new_status == BWIFI_P2P_STATUS_CONNECTED)
        bwifi_mgmt_set_ps_cfg(WIFI_IF_P2P, 0);
#endif

    if (new_status == BWIFI_P2P_STATUS_IDLE)
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_DISCONNECTED;
    else if (new_status == BWIFI_P2P_STATUS_P2P_CONNECTING)
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTING;
    else if (new_status == BWIFI_P2P_STATUS_CONNECTED)
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_CONNECTED;
    else if (new_status == BWIFI_P2P_STATUS_GOT_IP)
        epta_param[COEX_NOTIFY_STAT_OFFSET] = EPTA_STATE_WIFI_GOT_IP;
    else
        return;

    epta_param[COEX_NOTIFY_TYPE_OFFSET] = WIFI_IF_P2P;
    param.id = COEX_EPTA_STAT_NOTIFY;
    param.value = epta_param;
    param.len = COEX_NOTIFY_MAX_LEN;

    BWIFI_HAL_API_CALL(coex_cmd, &param);
}

int bwifi_mgmt_p2p_init(struct bwifi_req *req)
{
    char device_name[100] = {0};
    uint32_t data;
    int ret = 0;
    uint8_t mac[6] = {0};

    ASSERT(!wifi_p2p_cfg_get_p2p_open(), "%s", __func__);

    wifi_p2p_cfg_init();
    data = (rand() % 256);

    if (bwifi_mgmt_get_dev_mac(WIFI_IF_P2P, mac) == BWIFI_R_OK)
        ret = snprintf(device_name, sizeof(device_name),
                       "bes_p2p_%02x_%02x_%02x", mac[0], mac[4], mac[5]);
    else
        ret = snprintf(device_name, sizeof(device_name), "bes_p2p_%d", data);

    if (ret < 0 || ret > WIFI_P2P_MAX_SSID_LEN)
        return BWIFI_R_INIT_FAIL;

    wifi_p2p_cfg_set_p2p_name(device_name);

    return BWIFI_R_OK;
}

int bwifi_mgmt_p2p_deinit(struct bwifi_req *req)
{
    return wifi_p2p_cfg_deinit();
}

static int _bwifi_mgmt_p2p_open(void)
{
    int ret = BWIFI_R_OK;

    if (wifi_p2p_cfg_get_p2p_open() == true)
        return ret;

    wifi_p2p_cfg_set_p2p_open(true);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, NET_HIGHEST_FREQ);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());
    if (wifi_p2p_cmd_init() != BWIFI_R_OK) {
        ret = BWIFI_R_COMMON_FAIL;
        goto out;
    }

#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
#if LWIP_DHCP
    if (bwifi_mgmt_dhcp_timer_init(WIFI_IF_P2P) != BWIFI_R_OK) {
        ret = BWIFI_R_MEMORY_ERROR;
        goto out;
    }
#endif
#endif
    bwifi_mgmt_lwip_netif_init(WIFI_IF_P2P);
#if LWIP_SUPPORT
    bwifi_mgmt_net_link_status_change(WIFI_IF_P2P, LINK_DOWN);
    bwifi_mgmt_dhcpd_stop(WIFI_IF_P2P);
#endif
#endif

    bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_IDLE);
    if (wifi_p2p_cfg_get_p2p_enhance())
        wifi_p2p_init();

    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GO_GC);

out:
    if (ret != BWIFI_R_OK)
        wifi_p2p_cfg_set_p2p_open(false);

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, HAL_CMU_FREQ_32K);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());

    return ret;
}

int bwifi_mgmt_p2p_open(struct bwifi_req *req)
{
    return _bwifi_mgmt_p2p_open();
}

int bwifi_mgmt_p2p_close(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
#if LWIP_ETHERNETIF && LWIP_SUPPORT
    int prev_state = BWIFI_STATUS(p2p, WIFI_IF_P2P);
#endif

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_OK;

    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, NET_HIGHEST_FREQ);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());

    wifi_p2p_cmd_stop_find();
    wifi_p2p_cmd_group_remove("*");

    if (wifi_p2p_cfg_get_p2p_enhance())
        wifi_p2p_deinit();

#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
#if LWIP_DHCP
    bwifi_mgmt_dhcpd_stop(WIFI_IF_P2P);
#endif
    /*
     * When the disconnection event is received, P2P has already
     * been removed; therefore, it is necessary to trigger link down.
     */
    if (prev_state == BWIFI_P2P_STATUS_GOT_IP)
        bwifi_mgmt_net_link_status_change(WIFI_IF_P2P, LINK_DOWN);
#endif

    bwifi_mgmt_lwip_netif_deinit(WIFI_IF_P2P);
#endif

    ret = wifi_p2p_cmd_deinit();
    WARN_ON(ret != BWIFI_R_OK);

    bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_IDLE);
    wifi_p2p_cfg_set_p2p_open(false);
    net_sysfreq_req(NET_SYSFREQ_USER_WIFI_P2P, HAL_CMU_FREQ_32K);
    TRACE(0, "sys freq calc: %d\n", net_sysfreq_get());

    return ret;
}

/*----------------------- p2p set configuration interface -----------------------*/

static int bwifi_mgmt_p2p_global_param_set(struct bwifi_req *req)
{
    struct bwifi_req_set_status_req *req_set = req->in;

    memcpy((uint8_t *)&p2p_global_params + req_set->oft, req_set->data, req_set->data_len);

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_global_param_get(struct bwifi_req *req)
{
    struct bwifi_req_get_status_cfm *cfm = req->out;

    memcpy(cfm->data, (uint8_t *)&p2p_global_params + cfm->oft, cfm->data_len);

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_set_wildcard_ssid(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    char *ssid = req->in;

    wifi_p2p_cfg_set_wildcard_ssid(ssid);

    if (wifi_p2p_cfg_get_p2p_open())
        ret = wifi_p2p_cmd_set_wildcard_ssid(ssid);
    else
        BWIFI_P2P_CFG_APPLY_WARN(wildcard_ssid);

    return ret;
}

static int bwifi_mgmt_p2p_set_run_flag(struct bwifi_req *req)
{
    uint8_t bit = *((uint8_t *)req->in);

    wifi_p2p_cfg_set_flag(bit);

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_set_2g4_ht40(struct bwifi_req *req)
{
    uint8_t ht40 = *((uint8_t *)req->in);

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

static int bwifi_mgmt_p2p_set_5g_ht40(struct bwifi_req *req)
{
    uint8_t ht40 = *((uint8_t *)req->in);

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

static int bwifi_mgmt_p2p_set_wps_methods(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    uint8_t wps_methods = *((uint8_t *)req->in);

    wifi_p2p_cfg_set_wps_methods(wps_methods);

    if (wifi_p2p_cfg_get_p2p_open())
        ret = wifi_p2p_cmd_set_wps_methods(wps_methods);
    else
        BWIFI_P2P_CFG_APPLY_WARN(wps_methods);

    return ret;
}

static int bwifi_mgmt_p2p_set_p2p_name(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    char *p2p_name = req->in;

    wifi_p2p_cfg_set_p2p_name(p2p_name);

    if (wifi_p2p_cfg_get_p2p_open())
        ret = wifi_p2p_cmd_set_p2p_name(p2p_name);
    else
        BWIFI_P2P_CFG_APPLY_WARN(p2p_name);

    return ret;
}

uint8_t bwifi_mgmt_p2p_get_p2p_role(void)
{
    uint8_t id = BWIFI_P2P_UNKNOWN_ID;
    uint8_t mode = wifi_p2p_cfg_get_p2p_mode();

    if (mode == P2P_MODE_PST_GC || mode == P2P_MODE_NEGO_GC)
        id = BWIFI_P2P_GC_ID;
    else if (mode == P2P_MODE_PST_GO || mode == P2P_MODE_NEGO_GO)
        id = BWIFI_P2P_GO_ID;

    return id;
}

static int bwifi_mgmt_p2p_get_p2p_role_req(struct bwifi_req *req)
{
    uint8_t *id = req->out;

    *id = bwifi_mgmt_p2p_get_p2p_role();

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_gc_get_bss_capa(struct bwifi_req *req)
{
    int ret;
    struct bwifi_bss_capa *capa = req->out;

    if (bwifi_mgmt_p2p_get_p2p_role() != BWIFI_P2P_GC_ID ||
        BWIFI_STATUS(p2p, WIFI_IF_P2P) < BWIFI_P2P_STATUS_CONNECTED)
        return BWIFI_R_STATUS_ERROR;

    ret = BWIFI_HAL_API_CALL(get_current_bss_capa, WIFI_IF_P2P, capa);

    return (ret) ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_set_device_type(struct bwifi_req *req)
{
    char *device_type = req->in;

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

static int bwifi_mgmt_p2p_set_sec_device_type(struct bwifi_req *req)
{
    char *sec_device_type = req->in;

    if (!sec_device_type || strcmp(sec_device_type, "") == 0) {
        wifi_p2p_cfg_clear_sec_device_type();
        TRACE(0, "%s: sec_device_type is cleared. Please reconfigure and restart P2P to apply it.",
              __func__);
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

static int bwifi_mgmt_p2p_set_module_name(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    char *module_name = req->in;

    wifi_p2p_cfg_set_model_name(module_name);

    if (wifi_p2p_cfg_get_p2p_open())
        ret = wifi_p2p_cmd_set_model_name(module_name);
    else
        BWIFI_P2P_CFG_APPLY_WARN(module_name);

    return ret;
}

/*--------------------------------------- p2p function interface -------------------------------*/

static int bwifi_mgmt_p2p_peer(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    char *mac = in->argv[0];
    char *buf = in->argv[1];
    int *len = in->argv[2];

    return wifi_p2p_cmd_peer(mac, buf, *len);
}

static int bwifi_mgmt_p2p_peers(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    char *buf = in->argv[0];
    int *len = in->argv[1];

    return wifi_p2p_cmd_peers(buf, *len);
}

static int bwifi_mgmt_p2p_persist_go_set(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    struct bwifi_args *in = req->in;
    char *ssid = in->argv[0];
    char *pwd = in->argv[1];

    if (wifi_p2p_cfg_get_p2p_enhance())
        ret = wifi_p2p_persist_go_set(ssid, pwd);
    else
        ret = wifi_p2p_cmd_set_persistent_apinfo(ssid, pwd);

    return ret;
}

static int _bwifi_mgmt_p2p_persist_go_start(char *param)
{
    int ret = BWIFI_R_OK;
    BWIFI_P2P_STATUS_T prev_state = BWIFI_STATUS(p2p, WIFI_IF_P2P);

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    /* To accelerate GO startup, the GO_STARTING state is set here for frequency boosting */
    bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_GO_STARTING);

    if (wifi_p2p_cfg_get_p2p_enhance())
        ret = wifi_p2p_persist_go_start(param);
    else
        ret = wifi_p2p_cmd_group_add(param);

    if (ret)
        bwifi_mgmt_p2p_change_status(prev_state);
    else
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_GO_STARTED);

    return ret;
}

static int bwifi_mgmt_p2p_persist_go_start(struct bwifi_req *req)
{
    return _bwifi_mgmt_p2p_persist_go_start(req->in);
}

static int bwifi_mgmt_p2p_remove_client(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    uint8_t *mac = req->in;

    if (wifi_p2p_cfg_get_p2p_open() == false)
        ret = BWIFI_R_STATUS_ERROR;
    else
        ret = wifi_p2p_cmd_remove_client(mac);

    return ret;
}

static int bwifi_mgmt_p2p_persist_go_stop(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    if (wifi_p2p_cfg_get_p2p_enhance())
        ret = wifi_p2p_persist_go_stop();
    else
        ret = wifi_p2p_cmd_group_remove("*");

    if (ret == BWIFI_R_OK)
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);

    return ret;
}

static int
_bwifi_mgmt_p2p_connect_persist_go(struct bwifi_p2p_connect_config *p2p_config,
                                   int timeout)
{
    int ret = BWIFI_R_OK;

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    if (wifi_p2p_cfg_get_p2p_enhance())
        ret = wifi_p2p_connect_persist_go(p2p_config, timeout);
    else
        ret = wifi_p2p_cmd_persistent_connect(p2p_config);

    return ret;
}

static int bwifi_mgmt_p2p_connect_persist_go(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    struct bwifi_p2p_connect_config *p2p_config = in->argv[0];
    int *timeout = in->argv[1];

    return _bwifi_mgmt_p2p_connect_persist_go(p2p_config, *timeout);
}

static int bwifi_mgmt_p2p_disconnect_persist_go(struct bwifi_req *req)
{
    int ret;
#if LWIP_ETHERNETIF && LWIP_SUPPORT
    int prev_state = BWIFI_STATUS(p2p, WIFI_IF_P2P);
#endif

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);

    if (wifi_p2p_cfg_get_p2p_enhance())
        ret = wifi_p2p_disconnect_persist_go();
    else
        ret = wifi_p2p_cmd_disconnect();

#if LWIP_ETHERNETIF && LWIP_SUPPORT
    /*
     * When the disconnection event is received, P2P has already
     * been removed; therefore, it is necessary to trigger link down.
     */
    if (prev_state == BWIFI_P2P_STATUS_GOT_IP)
        bwifi_mgmt_net_link_status_change(WIFI_IF_P2P, LINK_DOWN);
#endif

    return ret;
}

static int _bwifi_mgmt_p2p_connect(struct bwifi_req *req)
{
    uint8_t *mac = req->in;
    int ret = BWIFI_R_OK;

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    if (wifi_p2p_cfg_get_p2p_enhance())
        ret = wifi_p2p_connect(mac);
    else
        ret = wifi_p2p_cmd_ext_connect(mac,
                                       wifi_p2p_channel_to_freq(wifi_p2p_cfg_get_op_chan()),
                                       wifi_p2p_cfg_get_go_intent(),
                                       WIFI_P2P_DEV_PW_PUSHBUTTON, 0, 1);

    if (ret == BWIFI_R_OK)
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_P2P_CONNECTING);

    return ret;
}

static int bwifi_mgmt_p2p_connect(struct bwifi_req *req)
{
    return _bwifi_mgmt_p2p_connect(req);
}

static int bwifi_mgmt_p2p_disconnect(struct bwifi_req *req)
{
    int ret;
    uint8_t *mac = req->in;
#if LWIP_ETHERNETIF && LWIP_SUPPORT
    int prev_state = BWIFI_STATUS(p2p, WIFI_IF_P2P);
#endif

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_P2P_DISCONNECTING);

    if (wifi_p2p_cfg_get_p2p_enhance())
        ret = wifi_p2p_disconnect(mac);
    else
        ret = wifi_p2p_cmd_disconnect();

#if LWIP_ETHERNETIF && LWIP_SUPPORT
    /*
     * When the disconnection event is received, P2P has already
     * been removed; therefore, it is necessary to trigger link down.
     */
    if (prev_state == BWIFI_P2P_STATUS_GOT_IP)
        bwifi_mgmt_net_link_status_change(WIFI_IF_P2P, LINK_DOWN);
#endif

    return ret;
}

static int bwifi_mgmt_p2p_listen(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    struct bwifi_args *in = req->in;
    int *timeout = in->argv[0];
    bool *force = in->argv[1];

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    wifi_p2p_cfg_clr_flag(WIFI_P2P_FORCE_LISTEN);

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        if (*force)
            ret = wifi_p2p_force_listen();
        else
            ret = wifi_p2p_listen(*timeout);
    } else {
        ret = wifi_p2p_cmd_listen(*timeout);
    }

    if (ret == BWIFI_R_OK)
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_P2P_LISTEN);

    return ret;
}

static int bwifi_mgmt_p2p_stop_listen(struct bwifi_req *req)
{
    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    if (BWIFI_STATUS(p2p, WIFI_IF_P2P) < BWIFI_P2P_STATUS_CONNECTED)
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_IDLE);

    if (wifi_p2p_cfg_get_p2p_enhance())
        return wifi_p2p_stop_listen();
    else
        return wifi_p2p_cmd_listen(1);
}

static int bwifi_mgmt_p2p_find(struct bwifi_req *req)
{
    int ret = BWIFI_R_OK;
    struct bwifi_args *args = req->in;
    char *param = args->argv[0];
    bool *force = args->argv[1];

    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    wifi_p2p_cfg_clr_flag(WIFI_P2P_FORCE_FIND);

    if (wifi_p2p_cfg_get_p2p_enhance()) {
        if (*force)
            ret = wifi_p2p_force_find(param);
        else
            ret = wifi_p2p_find(param);
    } else {
        ret = wifi_p2p_cmd_find(param);
    }

    if (ret == BWIFI_R_OK)
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_P2P_FIND);

    return ret;
}

int bwifi_mgmt_p2p_stop_find(struct bwifi_req *req)
{
    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    if (BWIFI_STATUS(p2p, WIFI_IF_P2P) < BWIFI_P2P_STATUS_CONNECTED)
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_IDLE);

    if (wifi_p2p_cfg_get_p2p_enhance())
        return wifi_p2p_stop_find();
    else
        return wifi_p2p_cmd_stop_find();
}

static int bwifi_mgmt_p2p_clr_force(struct bwifi_req *req)
{
    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_STATUS_ERROR;

    if (BWIFI_STATUS(p2p, WIFI_IF_P2P) < BWIFI_P2P_STATUS_CONNECTED)
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_IDLE);

    if (wifi_p2p_cfg_get_p2p_enhance())
        return wifi_p2p_force_clr();
    else
        return BWIFI_R_COMMON_FAIL;
}

int bwifi_mgmt_p2p_flush(struct bwifi_req *req)
{
    int ret = wifi_p2p_cmd_p2p_flush();

    if (ret != BWIFI_R_OK)
        return ret;

    return wifi_p2p_cmd_bss_flush();
}

int bwifi_mgmt_p2p_concurrent_check(struct bwifi_req *req)
{
    if (wifi_p2p_cfg_get_p2p_open() == false)
        return BWIFI_R_OK;

    if (BWIFI_STATUS(p2p, WIFI_IF_P2P) == BWIFI_P2P_STATUS_P2P_CONNECTING) {
        TRACE(0, "%s P2P is connecting, reject wifi connect\n", __func__);
        return BWIFI_R_STATUS_ERROR;
    }

    /* Stop P2P find before wifi connect, don't support
     * wifi connect and P2P listen/find concurrently.
     */
    bwifi_mgmt_p2p_stop_find(NULL);
    /* Flush P2P scan result in low memory */
    bwifi_mgmt_p2p_flush(NULL);

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_join(struct bwifi_req *req)
{
    wifi_p2p_cfg_set_flag(WIFI_P2P_CONNECT_WITH_JOIN);

    if (_bwifi_mgmt_p2p_connect(req) != BWIFI_R_OK) {
        TRACE(0, "%s: p2p connect FAILED.\n", __func__);
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_wps_pbc_active(struct bwifi_req *req)
{
    return wifi_p2p_cmd_wps_pbc(req->in);
}

static int bwifi_mgmt_p2p_wps_pin_active(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    char *p2p_dev_addr = in->argv[0];
    char *pin = in->argv[1];

    return wifi_p2p_cmd_wps_pin(p2p_dev_addr, pin);
}

static int bwifi_mgmt_p2p_timer_handler(struct bwifi_req *req)
{
    wifi_p2p_timer_fn_t timer_handler = (wifi_p2p_timer_fn_t)req->in;

    timer_handler(NULL);

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_wps_cancel(struct bwifi_req *req)
{
    return wifi_p2p_cmd_wps_cancel(NULL);
}

static int bwifi_mgmt_p2p_go_get_client_list(struct bwifi_req *req)
{
    int num;
    struct bwifi_args *out = req->out;
    struct bwifi_mac_addr *mac_list = out->argv[0];
    int *count = out->argv[1];

    num = wifi_p2p_cmd_go_peer_query(mac_list, *count);
    if (num < 0) {
        TRACE(0, "Failed to get GO client list!\n");
        return BWIFI_R_COMMON_FAIL;
    }

    *count = num;

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_gc_get_bssid(struct bwifi_req *req)
{
    uint8_t *bssid = req->out;

    if (wifi_p2p_cmd_gc_get_bssid(bssid)) {
        TRACE(0, "Failed to get GC bssid!\n");
        return BWIFI_R_COMMON_FAIL;
    }

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_gc_get_go_rssi(struct bwifi_req *req)
{
    int8_t *rssi = req->out;
    uint8_t bssid[6];

    *rssi = -128;

    if (wifi_p2p_cmd_gc_get_bssid(bssid))
        return BWIFI_R_COMMON_FAIL;

    if (BWIFI_HAL_API_CALL(get_station_linkinfo, bssid, RSSI, rssi))
        return BWIFI_R_COMMON_FAIL;

    return BWIFI_R_OK;
}

static int bwifi_mgmt_p2p_get_sta_linkinfo(struct bwifi_req *req)
{
    int ret = -1;
    uint8_t *mac_addr = req->in;
    struct bwifi_station_linkinfo *info = req->out;
    uint8_t p2p_role = bwifi_mgmt_p2p_get_p2p_role();

    if ((p2p_role == BWIFI_P2P_GC_ID &&
         BWIFI_STATUS(p2p, WIFI_IF_P2P) >= BWIFI_P2P_STATUS_CONNECTED) ||
        (p2p_role == BWIFI_P2P_GO_ID &&
         BWIFI_STATUS(p2p, WIFI_IF_P2P) >= BWIFI_P2P_STATUS_GO_DHCPD)) {
        ret = BWIFI_HAL_API_CALL(get_station_linkinfo, mac_addr, ALLINFO, info);
        if (!ret)
            return BWIFI_R_OK;
    } else {
        return BWIFI_R_STATUS_ERROR;
    }

    return BWIFI_R_COMMON_FAIL;
}

/**
 * bwifi_mgmt_p2p_op_set - operation commands related to WPA and driver settings
 *
 * @req: operation setting commands
 */
int bwifi_mgmt_p2p_op_set(struct bwifi_req *req)
{
    int ret = BWIFI_R_COMMON_FAIL;

    switch (req->sub_id) {
    case BWIFI_REQ_SET_P2P_WD_SSID:
        ret = bwifi_mgmt_p2p_set_wildcard_ssid(req);
        break;
    case BWIFI_REQ_SET_P2P_FLAG:
        ret = bwifi_mgmt_p2p_set_run_flag(req);
        break;
    case BWIFI_REQ_SET_P2P_2G_HT40:
        ret = bwifi_mgmt_p2p_set_2g4_ht40(req);
        break;
    case BWIFI_REQ_SET_P2P_5G_HT40:
        ret = bwifi_mgmt_p2p_set_5g_ht40(req);
        break;
    case BWIFI_REQ_SET_P2P_WPS_METHOD:
        ret = bwifi_mgmt_p2p_set_wps_methods(req);
        break;
    case BWIFI_REQ_SET_P2P_NAME:
        ret = bwifi_mgmt_p2p_set_p2p_name(req);
        break;
    case BWIFI_REQ_SET_P2P_DEV_TYPE:
        ret = bwifi_mgmt_p2p_set_device_type(req);
        break;
    case BWIFI_REQ_SET_P2P_SEC_DEV_TYPE:
        ret = bwifi_mgmt_p2p_set_sec_device_type(req);
        break;
    case BWIFI_REQ_SET_P2P_MOD_NAME:
        ret = bwifi_mgmt_p2p_set_module_name(req);
        break;
    case BWIFI_REQ_SET_P2P_PERSIST_GO:
        ret = bwifi_mgmt_p2p_persist_go_set(req);
        break;

    default:
        break;
    }

    return ret;
}

/**
 * bwifi_mgmt_p2p_op_get - operation commands related to WPA and driver settings
 *
 * @req: operation get commands
 */
int bwifi_mgmt_p2p_op_get(struct bwifi_req *req)
{
    int ret = BWIFI_R_COMMON_FAIL;

    switch (req->sub_id) {
    case BWIFI_REQ_GET_P2P_GO_CLIS:
        ret = bwifi_mgmt_p2p_go_get_client_list(req);
        break;
    case BWIFI_REQ_GET_P2P_GC_BSSID:
        ret = bwifi_mgmt_p2p_gc_get_bssid(req);
        break;
    case BWIFI_REQ_GET_P2P_GO_RSSI:
        ret = bwifi_mgmt_p2p_gc_get_go_rssi(req);
        break;
    case BWIFI_REQ_GET_P2P_LINKINFO:
        ret = bwifi_mgmt_p2p_get_sta_linkinfo(req);
        break;
    case BWIFI_REQ_GET_P2P_ROLE:
        ret = bwifi_mgmt_p2p_get_p2p_role_req(req);
        break;
    case BWIFI_REQ_GET_P2P_BSS_CAPA:
        ret = bwifi_mgmt_p2p_gc_get_bss_capa(req);
        break;

    default:
        break;
    }

    return ret;
}

#ifdef __WIFI_P2P_RECOVERY__
static int bwifi_mgmt_p2p_recovery(struct bwifi_req *req)
{
    int ret;
    uint8_t p2p_mode = wifi_p2p_cfg_get_p2p_mode();

    if (p2p_mode == P2P_MODE_INVALID)
        return BWIFI_R_STATUS_ERROR;

    ret = _bwifi_mgmt_p2p_open();
    if (ret == BWIFI_R_OK) {
        if (p2p_mode == P2P_MODE_PST_GO) {
            ret = _bwifi_mgmt_p2p_persist_go_start(wifi_p2p_cfg_get_persist_go_param());
        } else if (p2p_mode == P2P_MODE_PST_GC) {
            struct bwifi_p2p_connect_config *p2p_config = wifi_p2p_pst_gc_get_cfg();
            int timeout = wifi_p2p_cfg_get_pst_gc_connect_timeout();

            ret = _bwifi_mgmt_p2p_connect_persist_go(p2p_config, timeout);
        }
    }

    TRACE(0, "P2P mode=%d, recovery status=%d\n", p2p_mode, ret);

    return ret;
}
#endif

static int bwifi_mgmt_p2p_event_to_conn_stat(BWIFI_P2P_EVENT_ID evt_id)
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

static int bwifi_mgmt_p2p_stat_update(BWIFI_P2P_EVENT_ID evt_id)
{
    int con_stat = bwifi_mgmt_p2p_event_to_conn_stat(evt_id);

    if (con_stat != -1)
        wifi_p2p_conn_set_stat(con_stat);

    return 0;
}

static void bwifi_mgmt_p2p_send_event(BWIFI_P2P_EVENT_ID event_id)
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

    bwifi_mgmt_send_event(&event);
}

bool bwifi_mgmt_p2p_event_process(BWIFI_P2P_EVENT_ID evt_id, BWIFI_P2P_EVENT_INFO_U *p2p_event)
{
    bool notify = true;
    POSSIBLY_UNUSED struct ip_info *current_ip = NULL;

    TRACE(0, "[WIFI] P2P status %s, sub_evt %d\n", p2p_status[BWIFI_STATUS(p2p, WIFI_IF_P2P)], evt_id);
    bwifi_mgmt_p2p_stat_update(evt_id);

    switch (evt_id) {
    case EVENT_P2P_CONNECTED:
        TRACE(0, "EVENT_P2P_CONNECTED p2p_mode=%d\n", wifi_p2p_cfg_get_p2p_mode());
        wifi_p2p_conn_finish();
        if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_NEGO_GO &&
            wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO) {
            /* When PTK rekey success, wpa_supplicant send EVENT_P2P_CONNECTED to P2P service */
            if (BWIFI_STATUS(p2p, WIFI_IF_P2P) == BWIFI_P2P_STATUS_GOT_IP) {
                TRACE(0, "got_ip stat drop connected evt\n");
                return false;
            }
            wifi_p2p_gc_set_flag(WIFI_P2P_GC_CONNECTED);
            bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_CONNECTED);
#if LWIP_SUPPORT
            bwifi_mgmt_net_link_status_change(WIFI_IF_P2P, LINK_UP);
#endif
            wifi_p2p_cmd_p2p_flush();
            wifi_p2p_cmd_bss_flush();
        } else if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO) {
            wifi_p2p_go_set_flag(WIFI_P2P_GO_START);
        }
        break;

    case EVENT_P2P_CONNECTING:
        WIFI_P2P_EVENT_DBG("EVENT_P2P_CONNECTING state = %d\n", p2p_event->connecting.state);
        /* When PTK rekey start, wpa_supplicant will send INTER_STATE_GROUP_HANDSHAKE to P2P service */
        if (BWIFI_STATUS(p2p, WIFI_IF_P2P) == BWIFI_P2P_STATUS_GOT_IP &&
            p2p_event->connecting.state == INTER_STATE_GROUP_HANDSHAKE) {
            TRACE(0, "got_ip stat drop 4-way evt\n");
            return false;
        }
        /*
         * Currently, since there is no role negotiation process when connecting through
         * persistent GC, there is no EVENT_P2P_GROUP_STARTED event generated.
         * In order to be consistent with NEGO GC, this event needs to be manually triggered
         */
        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC)
            bwifi_mgmt_p2p_send_event(EVENT_P2P_GROUP_STARTED);
        break;

    case EVENT_P2P_GROUP_REMOVE:
    case EVENT_P2P_GROUP_FORMATION_FAILURE:
        /* Add status check to prevent repeated bwifi_p2p_iface_reset. */
        if (wifi_p2p_cfg_get_p2p_mode() > P2P_MODE_PST_GC) {
#if LWIP_SUPPORT
            if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GO ||
                wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GO) {
                bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_IDLE);
                bwifi_mgmt_dhcpd_stop(WIFI_IF_P2P);
            }
#endif
            if (evt_id == EVENT_P2P_GROUP_FORMATION_FAILURE)
                wifi_p2p_conn_stop();
        }
        break;

    case EVENT_P2P_DISCONNECT:
        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_IDLE);
        if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_NEGO_GC ||
            wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC) {
#if LWIP_SUPPORT
            bwifi_mgmt_net_link_status_change(WIFI_IF_P2P, LINK_DOWN);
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
            bwifi_mgmt_p2p_send_event(EVENT_P2P_GROUP_REMOVE);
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
        if (!bwifi_mgmt_use_static_ip(WIFI_IF_P2P))
            bwifi_mgmt_dhcp_timer_stop(WIFI_IF_P2P);
#endif
        current_ip = &BWIFI_CUR_IP(p2p, WIFI_IF_P2P);
        memcpy(current_ip, &(p2p_event->got_ip), sizeof(struct ip_info));
        TRACE(0, "P2P got ip:%s\n", TR_IPV4(current_ip->ip));
        TRACE(0, "P2P got mask:%s\n", TR_IPV4(current_ip->netmask));
        TRACE(0, "P2P got gw:%s\n", TR_IPV4(current_ip->gw));

        /* Notify the got ip event to lmac */
        if (BWIFI_HAL_API_CALL(set_ifa_ip, WIFI_IF_P2P, (uint32_t *)&current_ip->ip)) {
            TRACE(0, "P2P notify lmac got ip event fail!\n");
        }

        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_GOT_IP);
        break;
#endif
    case EVENT_P2P_SD_PROVISION_DIS:
    case EVENT_P2P_INVITAITON_RECV:
    case EVENT_P2P_GO_NEG_REQ:
        if (wifi_p2p_go_check_flag(WIFI_P2P_GO_START)) {
            wifi_p2p_conn_start(0);
            break;
        }

        /* When P2P GC is connected, drop the P2P connection flow from other P2P devices */
        if (BWIFI_STATUS(p2p, WIFI_IF_P2P) >= BWIFI_P2P_STATUS_CONNECTED &&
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

        bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_P2P_CONNECTING);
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
                bwifi_mgmt_dhcpd_start(WIFI_IF_P2P);
#endif
            wifi_p2p_cmd_p2p_flush();
            wifi_p2p_cmd_bss_flush();

            bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_GO_DHCPD);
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

    if (wifi_p2p_gc_check_flag(WIFI_P2P_GC_TERMINATE) && evt_id != EVENT_P2P_PST_GC_CONNECT_FAIL)
        notify = false;

    if (!notify)
        TRACE(0, "p2p_evt_id %d not notify", evt_id);

    return notify;
}

void bwifi_mgmt_p2p_set_current_channel(uint8_t chan)
{
    wifi_p2p_cfg_set_sta_chan(chan);
}

bool bwifi_mgmt_p2p_is_open(void)
{
    return wifi_p2p_cfg_get_p2p_open();
}

int bwifi_mgmt_p2p(struct bwifi_req *req)
{
    int ret = BWIFI_R_COMMON_FAIL;

    switch (req->sub_id) {
    case BWIFI_REQ_P2P_CMD:
        ret = bwifi_mgmt_p2p_cmd(req);
        break;
    case BWIFI_REQ_P2P_INIT:
        ret = bwifi_mgmt_p2p_init(req);
        break;
    case BWIFI_REQ_P2P_DEINIT:
        ret = bwifi_mgmt_p2p_deinit(req);
        break;
    case BWIFI_REQ_P2P_OPEN:
        ret = bwifi_mgmt_p2p_open(req);
        break;
    case BWIFI_REQ_P2P_CLOSE:
        ret = bwifi_mgmt_p2p_close(req);
        break;
    case BWIFI_REQ_P2P_PARAMS_SET:
        ret = bwifi_mgmt_p2p_global_param_set(req);
        break;
    case BWIFI_REQ_P2P_PARAMS_GET:
        ret = bwifi_mgmt_p2p_global_param_get(req);
        break;
    case BWIFI_REQ_P2P_PEER:
        ret = bwifi_mgmt_p2p_peer(req);
        break;
    case BWIFI_REQ_P2P_PEERS:
        ret = bwifi_mgmt_p2p_peers(req);
        break;
    case BWIFI_REQ_P2P_PERSIST_GO_START:
        ret = bwifi_mgmt_p2p_persist_go_start(req);
        break;
    case BWIFI_REQ_P2P_RM_CLIENT:
        ret = bwifi_mgmt_p2p_remove_client(req);
        break;
    case BWIFI_REQ_P2P_PERS_GO_STOP:
        ret = bwifi_mgmt_p2p_persist_go_stop(req);
        break;
    case BWIFI_REQ_P2P_CONN_PERS_GO:
        ret = bwifi_mgmt_p2p_connect_persist_go(req);
        break;
    case BWIFI_REQ_P2P_DISCONN_PERS_GO:
        ret = bwifi_mgmt_p2p_disconnect_persist_go(req);
        break;
    case BWIFI_REQ_P2P_CONN:
        ret = bwifi_mgmt_p2p_connect(req);
        break;
    case BWIFI_REQ_P2P_DISCONN:
        ret = bwifi_mgmt_p2p_disconnect(req);
        break;
    case BWIFI_REQ_P2P_LISTEN:
        ret = bwifi_mgmt_p2p_listen(req);
        break;
    case BWIFI_REQ_P2P_STOP_LISTEN:
        ret = bwifi_mgmt_p2p_stop_listen(req);
        break;
    case BWIFI_REQ_P2P_FIND:
        ret = bwifi_mgmt_p2p_find(req);
        break;
    case BWIFI_REQ_P2P_STOP_FIND:
        ret = bwifi_mgmt_p2p_stop_find(req);
        break;
    case BWIFI_REQ_P2P_CLR_FORCE:
        ret = bwifi_mgmt_p2p_clr_force(req);
        break;
    case BWIFI_REQ_P2P_FLUSH:
        ret = bwifi_mgmt_p2p_flush(req);
        break;
    case BWIFI_REQ_P2P_CONCURRENT_CHK:
        ret = bwifi_mgmt_p2p_concurrent_check(req);
        break;
    case BWIFI_REQ_P2P_JOIN:
        ret = bwifi_mgmt_p2p_join(req);
        break;
    case BWIFI_REQ_P2P_WPS_PBC_ACT:
        ret = bwifi_mgmt_p2p_wps_pbc_active(req);
        break;
    case BWIFI_REQ_P2P_WPS_PIN_ACT:
        ret = bwifi_mgmt_p2p_wps_pin_active(req);
        break;
    case BWIFI_REQ_P2P_WPS_CANCEL:
        ret = bwifi_mgmt_p2p_wps_cancel(req);
        break;
    case BWIFI_REQ_P2P_TIMER:
        ret = bwifi_mgmt_p2p_timer_handler(req);
        break;
#ifdef __WIFI_P2P_RECOVERY__
    case BWIFI_REQ_P2P_RECOVERY:
        ret = bwifi_mgmt_p2p_recovery(req);
        break;
#endif

    default:
        break;
    }

    return ret;
}
