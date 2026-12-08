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

#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "net_debug.h"
#include "net_misc.h"
#include "net_system.h"
#include "bwifi_interface.h"
#include "bwifi_p2p_interface.h"
#include "bwifi_mgmt.h"
#include "wifi_p2p_main.h"

extern const char *p2p_status[BWIFI_P2P_STATUS_END_DEF];

const char *bwifi_p2p_status_str_get(BWIFI_P2P_STATUS_T status)
{
    if (status >= BWIFI_P2P_STATUS_IDLE && status < BWIFI_P2P_STATUS_END_DEF)
        return p2p_status[status];

    return NULL;
}

int bwifi_p2p_cmd(char *cmd_buf, char *resp, int *resp_len)
{
    if (cmd_buf == NULL)
        return BWIFI_R_COMMON_FAIL;

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_CMD,
                               &BWIFI_ARGS(cmd_buf, resp, resp_len), NULL);
}

BWIFI_P2P_STATUS_T bwifi_p2p_get_current_status(void)
{
    int ret;
    BWIFI_P2P_STATUS_T p2p_current_status = BWIFI_P2P_STATUS_INVALID;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_P2P;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_GET_STATUS, BWIFI_REQ_CUR_STATUS,
                              &iftype, &p2p_current_status);
    if (ret)
        TRACE(0, "%s, error: %d", __func__, ret);

    return p2p_current_status;
}

bool bwifi_p2p_is_open(void)
{
    int ret;
    bool open = false;
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, open),
    };

    cfm.data = (uint8_t *)&open;
    cfm.data_len = sizeof(open);

    ret = bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);
    if (ret)
        TRACE(0, "%s, get fail, ret: %d", __func__, ret);

    return open;
}

int bwifi_p2p_init(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_INIT, NULL, NULL);
}

int bwifi_p2p_deinit(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_DEINIT, NULL, NULL);
}

int bwifi_p2p_open(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_OPEN, NULL, NULL);
}

int bwifi_p2p_close(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_CLOSE, NULL, NULL);
}

int bwifi_p2p_timeslot_repartition(int sta_dur, int p2p_dur)
{
    struct set_station_p2p_dur param = {0};

    param.hdr.cmd_id = SET_TDD_STAION_P2P_DUR;
    param.hdr.cmd_len = sizeof(struct set_station_p2p_dur) - sizeof(struct ext_vendor_cmd_info_hdr);
    param.sta_dur = sta_dur;
    param.p2p_dur = p2p_dur;

    return bwifi_ext_vendor_cmd(&param.hdr);
}

#ifdef __P2P_WFD_MODE_SUPPORT__
int bwifi_p2p_set_wfd_subelem(uint8_t *ie, int len)
{
    uint8_t *cmd_buf;
    uint8_t *ptr;
    char str[16] = {"WFD_SUBELEM_SET "};
    int ret;

    if (!ie || len <= 0)
        return BWIFI_R_INVALID_ARG;

    cmd_buf = malloc(len + 18);
    if (cmd_buf == NULL)
        return BWIFI_R_MEMORY_ERROR;

    ptr = cmd_buf;
    memset(ptr, 0, (len + 18));
    memcpy((uint8_t *)ptr, (uint8_t *)str, sizeof(str));
    ptr += sizeof(str);
    memcpy((uint8_t *)ptr, (uint8_t *)ie, len);

    ret = bwifi_p2p_cmd((char *)cmd_buf, NULL, NULL);
    free(cmd_buf);
    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}

int bwifi_p2p_get_wfd_subelem(uint8_t *ie, int len, int *ret_len)
{
    uint8_t *cmd_buf;
    char str[16] = {"WFD_SUBELEM_GET "};
    int ret;

    if (!ie || !ret_len || len <= 0)
        return BWIFI_R_INVALID_ARG;

    cmd_buf = malloc(len + 18);
    if (cmd_buf == NULL)
        return BWIFI_R_MEMORY_ERROR;

    memset(cmd_buf, 0, (len + 18));
    memcpy((uint8_t *)cmd_buf, (uint8_t *)str, sizeof(str));
    strcpy((char *)(cmd_buf + sizeof(str)), (char *)ie);
    memset(ie, 0, len);

    ret = bwifi_p2p_cmd((char *)cmd_buf, (char *)ie, &len);
    if (ret == BWIFI_R_OK)
        *ret_len = len;

    free(cmd_buf);

    return ret ? BWIFI_R_COMMON_FAIL : BWIFI_R_OK;
}
#endif

/*----------------------- p2p set configuration interface -----------------------*/

int bwifi_p2p_set_p2p_enhance(bool enable)
{
    struct bwifi_req_set_status_req req = {
        .oft = offsetof(struct wifi_p2p_global_params, enhance_enable),
        .data = (uint8_t *)&enable,
        .data_len = sizeof(enable),
    };

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_SET, &req, NULL);
}

int bwifi_p2p_get_p2p_enhance(bool *enhance_enable)
{
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, enhance_enable),
    };

    if (!enhance_enable)
        return BWIFI_R_INVALID_ARG;

    cfm.data = (uint8_t *)enhance_enable;
    cfm.data_len = sizeof(*enhance_enable);

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);
}

int bwifi_p2p_set_wildcard_ssid(char *ssid)
{
    if (ssid == NULL || strlen(ssid) > WIFI_P2P_MAX_SSID_LEN)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_WD_SSID, ssid, NULL);
}

int bwifi_p2p_get_wildcard_ssid(char *ssid, uint8_t len)
{
    int ret;
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_wildcard_ssid),
        .data = (uint8_t *)ssid,
        .data_len = min(FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_wildcard_ssid), len),
    };

    if (!ssid || !cfm.data_len)
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);

    if (cfm.data_len)
        ssid[cfm.data_len - 1] = 0;

    return ret;
}

int bwifi_p2p_set_run_flag(uint8_t bit)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_FLAG, &bit, NULL);
}

int bwifi_p2p_get_run_flag(uint32_t *flag)
{
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_flag),
    };

    if (!flag)
        return BWIFI_R_INVALID_ARG;

    cfm.data = (uint8_t *)flag;
    cfm.data_len = sizeof(*flag);

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);
}

int bwifi_p2p_set_2g4_ht40(uint8_t ht40)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_2G_HT40, &ht40, NULL);
}

int bwifi_p2p_set_5g_ht40(uint8_t ht40)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_5G_HT40, &ht40, NULL);
}

int bwifi_p2p_set_wps_methods(uint8_t wps_methods)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_WPS_METHOD, &wps_methods, NULL);
}

int bwifi_p2p_get_wps_methods(uint8_t *methods)
{
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_wps_methods),
    };

    if (!methods)
        return BWIFI_R_INVALID_ARG;

    cfm.data = (uint8_t *)methods;
    cfm.data_len = sizeof(*methods);

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);
}

int bwifi_p2p_set_op_channel(uint8_t op_ch)
{
    struct bwifi_req_set_status_req req = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_op_chan),
        .data = (uint8_t *)&op_ch,
        .data_len = sizeof(op_ch),
    };

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_SET, &req, NULL);
}

int bwifi_p2p_get_op_channel(uint8_t *ch)
{
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_op_chan),
    };

    if (!ch)
        return BWIFI_R_INVALID_ARG;

    cfm.data = (uint8_t *)ch;
    cfm.data_len = sizeof(*ch);

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);
}

int bwifi_p2p_set_name(char *p2p_name)
{
    if (p2p_name == NULL || strlen(p2p_name) > WIFI_P2P_MAX_SSID_LEN)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_NAME, p2p_name, NULL);
}

int bwifi_p2p_get_name(char *name, uint8_t len)
{
    int ret;
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_p2p_name),
        .data = (uint8_t *)name,
        .data_len = min(FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_p2p_name), len),
    };

    if (!name || !cfm.data_len)
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);

    if (cfm.data_len)
        name[cfm.data_len - 1] = 0;

    return ret;
}

uint8_t bwifi_p2p_get_p2p_role(void)
{
    uint8_t id = BWIFI_P2P_UNKNOWN_ID;

    bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_P2P_ROLE, NULL, &id);

    return id;
}

int bwifi_p2p_get_peer_mac(uint8_t *mac, uint8_t len)
{
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_peer_mac),
        .data = mac,
        .data_len = len,
    };

    if (!mac || len != ETH_ALEN)
        return BWIFI_R_INVALID_ARG;

    memset(mac, 0, len);

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);
}

int bwifi_p2p_set_go_intent(uint8_t go_intent)
{
    struct bwifi_req_set_status_req req = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_intent),
        .data = (uint8_t *)&go_intent,
        .data_len = sizeof(go_intent),
    };

    if (go_intent > 15) {
        TRACE(0, "%s unsupport go_intent %d", __func__, go_intent);
        return BWIFI_R_INVALID_ARG;
    }

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_SET, &req, NULL);
}

int bwifi_p2p_get_go_intent(uint8_t *intent)
{
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_intent),
    };

    if (!intent)
        return BWIFI_R_INVALID_ARG;

    cfm.data = (uint8_t *)intent;
    cfm.data_len = sizeof(*intent);

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);
}

int bwifi_p2p_set_device_type(const char *device_type)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_DEV_TYPE,
                               (void *)device_type, NULL);
}

int bwifi_p2p_set_sec_device_type(const char *sec_device_type)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_SEC_DEV_TYPE,
                               (void *)sec_device_type, NULL);
}

int bwifi_p2p_set_module_name(char *module_name)
{
    if (module_name == NULL || strlen(module_name) > WIFI_P2P_MAX_SSID_LEN)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_MOD_NAME, module_name, NULL);
}

int bwifi_p2p_get_module_name(char *name, uint8_t len)
{
    int ret;
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_model_name),
        .data = (uint8_t *)name,
        .data_len = min(FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_model_name), len),
    };

    if (!name || !cfm.data_len)
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);

    if (cfm.data_len)
        name[cfm.data_len - 1] = 0;

    return ret;
}

int bwifi_p2p_set_wps_pin(char *pin)
{
    char pin_safe[FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_wps_pin)] = {0};
    struct bwifi_req_set_status_req req = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_wps_pin),
        .data = (uint8_t *)pin_safe,
        .data_len = FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_wps_pin),
    };

    if (!pin || strlen(pin) > WIFI_P2P_WPS_PIN_LEN) {
        TRACE(0, "%s: pin is NULL or invalid len.\n", __func__);
        return BWIFI_R_INVALID_ARG;
    }

    strncpy(pin_safe, pin, WIFI_P2P_WPS_PIN_LEN);

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_SET, &req, NULL);
}

int bwifi_p2p_get_wps_pin(char *wps_pin, uint8_t len)
{
    int ret;
    struct bwifi_req_get_status_cfm cfm = {
        .oft = offsetof(struct wifi_p2p_global_params, cfg_wps_pin),
        .data = (uint8_t *)wps_pin,
        .data_len = min(FIELD_SIZEOF(struct wifi_p2p_global_params, cfg_wps_pin), len),
    };

    if (!wps_pin || !cfm.data_len)
        return BWIFI_R_INVALID_ARG;

    ret = bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PARAMS_GET, NULL, &cfm);

    if (cfm.data_len)
        wps_pin[cfm.data_len - 1] = 0;

    return ret;
}

void bwifi_p2p_set_wps_active_async(void)
{
    bwifi_p2p_set_run_flag(WIFI_P2P_WPS_ACTIVE_ASYNC);
}

/*---------------------------------------------- p2p function interface ---------------------------------*/

int bwifi_p2p_peer(char *mac, char *buf, int len)
{
    if (mac == NULL || buf == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PEER,
                               &BWIFI_ARGS(mac, buf, &len), NULL);
}

int bwifi_p2p_peers(char *buf, int len)
{
    if (buf == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PEERS, &BWIFI_ARGS(buf, &len), NULL);
}

int bwifi_p2p_persist_go_set(char *ssid, char *pwd)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_OP_SET, BWIFI_REQ_SET_P2P_PERSIST_GO,
                               &BWIFI_ARGS(ssid, pwd), NULL);
}

int bwifi_p2p_persist_go_start(char *param)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PERSIST_GO_START, param, NULL);
}

int bwifi_p2p_remove_client(uint8_t *mac)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_RM_CLIENT, mac, NULL);
}

int bwifi_p2p_persist_go_stop(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_PERS_GO_STOP, NULL, NULL);
}

int bwifi_p2p_connect_persist_go(struct bwifi_p2p_connect_config *p2p_config, int timeout)
{
    if (!p2p_config) {
        TRACE(0, "%s: p2p_config is null\n", __func__);
        return BWIFI_R_INVALID_ARG;
    }

    if (p2p_config->config.ssid_len > WIFI_P2P_MAX_SSID_LEN)
        return BWIFI_R_INVALID_ARG;

    if (strlen((char *)p2p_config->config.passwd) > WIFI_P2P_MAX_PWD_LEN)
        return BWIFI_R_INVALID_PASSWORD;

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_CONN_PERS_GO,
                               &BWIFI_ARGS(p2p_config, &timeout), NULL);
}

int bwifi_p2p_disconnect_persist_go(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_DISCONN_PERS_GO, NULL, NULL);
}

int bwifi_p2p_connect(uint8_t *mac)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_CONN, mac, NULL);
}

int bwifi_p2p_disconnect(uint8_t *mac)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_DISCONN, mac, NULL);
}

int bwifi_p2p_listen(int timeout, bool force)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_LISTEN,
                               &BWIFI_ARGS(&timeout, &force), NULL);
}

int bwifi_p2p_stop_listen(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_STOP_LISTEN, NULL, NULL);
}

int bwifi_p2p_find(char *param, bool force)
{
    if (param == NULL || strlen(param) > WIFI_P2P_FIND_PARAM_LEN)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_FIND, &BWIFI_ARGS(param, &force), NULL);
}

int bwifi_p2p_stop_find(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_STOP_FIND, NULL, NULL);
}

int bwifi_p2p_clr_force(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_CLR_FORCE, NULL, NULL);
}

int bwifi_p2p_flush(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_FLUSH, NULL, NULL);
}

int bwifi_p2p_concurrent_check(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_CONCURRENT_CHK, NULL, NULL);
}

int bwifi_p2p_join(uint8_t *mac)
{
    if (!mac) {
        TRACE(0, "%s: mac is NULL.\n", __func__);
        return BWIFI_R_INVALID_ARG;
    }

    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_JOIN, mac, NULL);
}

int bwifi_p2p_wps_pbc_active(char *p2p_dev_addr)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_WPS_PBC_ACT, p2p_dev_addr, NULL);
}

int bwifi_p2p_wps_pin_active(char *p2p_dev_addr, char *pin)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_WPS_PIN_ACT,
                               &BWIFI_ARGS(p2p_dev_addr, pin), NULL);
}

int bwifi_p2p_wps_cancel(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_WPS_CANCEL, NULL, NULL);
}

int bwifi_p2p_go_get_client_list(struct bwifi_mac_addr *mac_list, int *count)
{
    if (mac_list == NULL || count == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_P2P_GO_CLIS,
                               NULL, &BWIFI_ARGS(mac_list, count));
}

int bwifi_p2p_gc_get_bssid(uint8_t *bssid)
{
    if (bssid == NULL)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_P2P_GC_BSSID, NULL, bssid);
}

int bwifi_p2p_gc_get_bss_capa(struct bwifi_bss_capa *capa)
{
    if (!capa)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_P2P_BSS_CAPA, NULL, capa);
}

int bwifi_p2p_gc_get_go_rssi(void)
{
    int8_t rssi = -128;

    bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_P2P_GO_RSSI, NULL, &rssi);

    return (int)rssi;
}

int bwifi_p2p_get_sta_linkinfo(uint8_t *mac_addr, struct bwifi_station_linkinfo *info)
{
    if (!info || !mac_addr)
        return BWIFI_R_INVALID_ARG;

    return bwifi_mgmt_send_req(BWIFI_REQ_OP_GET, BWIFI_REQ_GET_P2P_LINKINFO, mac_addr, info);
}

#ifdef __WIFI_P2P_RECOVERY__
int bwifi_p2p_recovery(void)
{
    return bwifi_mgmt_send_req(BWIFI_REQ_P2P, BWIFI_REQ_P2P_RECOVERY, NULL, NULL);
}
#endif
