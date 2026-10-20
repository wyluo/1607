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
#include <stdio.h>
#include <stdlib.h>
#include "wifi_p2p_main.h"
#include "bwifi_hal.h"
#include "net_misc.h"

#define ALLOC_REPLY_SIZE               2048

int wifi_p2p_cmd_disconnect(void)
{
    char *cmd_buf = "P2P_DISCONN";

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_send_init(void)
{
    return BWIFI_HAL_API_CALL(add_if, WIFI_IF_P2P);
}

int wifi_p2p_cmd_send_deinit(void)
{
    return BWIFI_HAL_API_CALL(del_if, WIFI_IF_P2P);
}

int wifi_p2p_cmd_stop_find(void)
{
    char *cmd_buf = "P2P_STOP_FIND";

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_cancel(void)
{
    char *cmd_buf = "P2P_CANCEL";

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_peer(char *mac, char *buf, int len)
{
    char cmd_buf[50] = { 0 };
    int ret;

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_PEER %s", mac);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;
    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), buf, &len);
}

int wifi_p2p_cmd_peers(char *buf, int len)
{
    char *cmd_buf = "P2P_PEERS";
    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), buf, &len);
}

int wifi_p2p_cmd_wps_cancel(char *p2p_dev_addr)
{
    char *cmd_buf = "WPS_CANCEL";

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_wps_pbc(char *p2p_dev_addr)
{
    char cmd_buf[64] = { 0 };
    int ret = WIFI_P2P_R_OK;

    wifi_p2p_cmd_wps_cancel(NULL);

    if (p2p_dev_addr == NULL)
        ret = snprintf(cmd_buf, sizeof(cmd_buf), "WPS_PBC");
    else
        ret = snprintf(cmd_buf, sizeof(cmd_buf), "WPS_PBC %s", p2p_dev_addr);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_wps_pin(char *p2p_dev_addr, char *pin)
{
    char cmd_buf[64] = { 0 };
    int ret = WIFI_P2P_R_OK;

    if (!pin)
        return WIFI_P2P_R_INVALID_ARG;

    wifi_p2p_cmd_wps_cancel(NULL);

    if (p2p_dev_addr == NULL)
        ret = snprintf(cmd_buf, sizeof(cmd_buf), "WPS_PIN any %s", pin);
    else
        ret = snprintf(cmd_buf, sizeof(cmd_buf), "WPS_PIN %s %s", p2p_dev_addr, pin);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_find(char *find_params)
{
    char cmd_buf[100];
    int ret;

    if (find_params == NULL)
        ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_FIND");
    else
        ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_FIND %s", find_params);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_listen(int time)
{
    char cmd_buf[100] = { 0 };
    int ret;

    if (time != 0) {
        ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_LISTEN %d", time);
    } else {
        ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_LISTEN");
    }
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_remove_client(u8 *mac)
{
    char cmd_buf[50] = { 0 };
    int ret;
    u8 zero[6] = { 0 };
    if (mac == NULL || memcmp(zero, mac, 6) == 0) {
        return WIFI_P2P_R_STATUS_ERROR;
    }

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_REMOVE_CLIENT "MACSTR, MAC2STR(mac));
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_p2p_flush(void)
{
    char *cmd_buf = "P2P_FLUSH";
    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_bss_flush(void)
{
    char *cmd_buf = "BSS_FLUSH 0";
    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_group_add(char *cmd)
{
    char cmd_buf[100] = { 0 };
    int ret;

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_GROUP_ADD %s", cmd);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_group_remove(char *cmd)
{
    char cmd_buf[100] = { 0 };
    int ret;

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_GROUP_REMOVE %s", cmd);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    ret = BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
    return ret ? WIFI_P2P_R_COMMON_FAIL : WIFI_P2P_R_OK;
}

int wifi_p2p_cmd_set_persistent_apinfo(char *ssid, char *psk)
{
    int ret = 0;
    char cmd_buf[100] = { 0 };

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_SET fix_passphrase %s", psk);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    ret = BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
    if (ret == WIFI_P2P_R_COMMON_FAIL) {
        return ret;
    }

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_SET fix_ssid %s", ssid);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_clear_persistent_apinfo(void)
{
    return wifi_p2p_cmd_set_persistent_apinfo("", "");
}

int wifi_p2p_cmd_persistent_connect(struct bwifi_p2p_connect_config *p2p_config)
{
    return BWIFI_HAL_API_CALL(p2p_persistent_connect, p2p_config);
}

int wifi_p2p_cmd_set_listen_ch(int reg_class, int listen_ch)
{
    char cmd_buf[80] = { 0 };
    int ret = 0;

    if (reg_class == 0 || reg_class == 81) {
        reg_class = 81;
    } else {
        return WIFI_P2P_R_INVALID_ARG;
    }

    if (listen_ch < 0 || listen_ch > 180) {
        return WIFI_P2P_R_INVALID_ARG;
    }

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_SET listen_channel %d %d", listen_ch, reg_class);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;
    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_op_ch(int reg_class, int op_ch)
{
    char cmd_buf[80] = { 0 };
    int ret = 0;

    if (reg_class == 0 || reg_class == 81) {
        reg_class = 81;
    } else {
        return WIFI_P2P_R_INVALID_ARG;
    }

    if (op_ch < 0 || op_ch > 180) {
        return WIFI_P2P_R_INVALID_ARG;
    }
    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_SET override_pref_op_chan %d:%d", reg_class, op_ch);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;
    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_wps_methods(int wps_methods)
{
    int ret;
    char cmd_buf[80] = { 0 };
    char *config_methods = "push_button";

    if (wps_methods != WIFI_P2P_WPS_CONFIG_PIN && wps_methods != WIFI_P2P_WPS_CONFIG_PUSHBUTTON) {
        TRACE(0, "%s: Only support pbc or pin", __func__);
        return -1;
    }

    if (wps_methods == WIFI_P2P_WPS_CONFIG_PIN)
        config_methods = "display";

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "SET config_methods %s", config_methods);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

#if (WIFI_STACK_VER == 1)
int wifi_p2p_cmd_set_ssid_postfix(char *ssid_postfix)
{
    char cmd_buf[80] = { 0 };
    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_SET ssid_postfix %s", ssid_postfix);

    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}
#endif

int wifi_p2p_cmd_connect(char *cmd)
{
    char cmd_buf[100] = { 0 };
    int ret;

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_CONNECT %s", cmd);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_invite(char *cmd)
{
    char cmd_buf[100] = { 0 };
    int ret;

    ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_INVITE %s", cmd);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_go_peer_query(struct bwifi_mac_addr *mac_list, int count)
{
    int ret;
    int client_num = 0;
    char mac_str[18];
    char cmd_buf[100];
    char *res;
    int res_len = 4096;

    if (!mac_list || count <= 0) {
        TRACE(0, "%s: invalid param.\n", __func__);
        return -1;
    }

    res = malloc(res_len);
    if (!res) {
        TRACE(0, "%s: Failed to malloc reply buffer\n", __func__);
        return -1;
    }

    strcpy(cmd_buf, "STA-FIRST");
    if (BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), res, &res_len)) {
        free(res);
        return -1;
    }

    while (res_len >= 17 && client_num < count) {
        memcpy(mac_str, res, 17);
        mac_str[17] = '\0';
        str2mac((const char *)mac_str, mac_list[client_num].mac);
        client_num++;

        res_len = 4096;
        ret = snprintf(cmd_buf, sizeof(cmd_buf), "STA-NEXT %s", mac_str);
        if (ret < 0 || ret >= sizeof(cmd_buf)) {
            break;
        }
        if (BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), res, &res_len))
            break;
    }

    free(res);
    return client_num;
}

static int find_value_by_key(char *src, char *key, char *value)
{
    int len = 0;
    char *pos, *idx_start;

    if (!src || !key || !value)
        return -1;

    pos = strstr(src, key);
    if (pos) {
        idx_start = pos + strlen(key);
        pos = strchr(idx_start, '\n');
        if (pos) {
            len = pos - idx_start;
            memcpy(value, idx_start, len);
            value[len] = '\0';
        }
    }

    return len;
}

int wifi_p2p_cmd_gc_get_bssid(uint8_t *bssid)
{
    int ret;
    char bssid_str[18];
    char *res;
    int res_len = ALLOC_REPLY_SIZE - 1;

    res = malloc(ALLOC_REPLY_SIZE);
    if (!res) {
        TRACE(0, "%s: Failed to malloc reply buffer\n", __func__);
        return -1;
    }

    if (BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)"STATUS", strlen("STATUS"), res, &res_len)) {
        free(res);
        return -1;
    }

    res[res_len] = '\0';
    ret = find_value_by_key(res, "bssid=", bssid_str);
    if (ret > 0)
        str2mac(bssid_str, bssid);

    free(res);
    return (ret > 0) ? 0 : -1;
}

int wifi_p2p_cmd_set_2g4_ht40(int ht40)
{
    char cmd_buf[80] = { 0 };
    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "SET p2p_ht40_2g4 %d", ht40);

    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_go_ht40(int ht40)
{
    char cmd_buf[80] = { 0 };
    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "SET p2p_go_ht40 %d", ht40);

    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_go_vht(int ht40)
{
    char cmd_buf[80] = { 0 };
    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "SET p2p_go_vht %d", ht40);

    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_wildcard_ssid(char *ssid)
{
    char cmd_buf[100] = { 0 };
    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "P2P_SET wildcard_ssid %s", ssid);

    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_p2p_name(char *p2p_name)
{
    char cmd_buf[100] = { 0 };
    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "SET device_name %s", p2p_name);

    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_model_name(char *model_name)
{
    char cmd_buf[80] = { 0 };
    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "SET model_name %s", model_name);

    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_device_type(const char *device_type)
{
    char cmd_buf[80] = { 0 };

    if (!device_type) {
        return WIFI_P2P_R_INVALID_ARG;
    }

    if (!strchr(device_type, '-')) {
        return WIFI_P2P_R_INVALID_ARG;
    }

    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "SET device_type %s", device_type);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_sec_device_type(const char *sec_device_type)
{
    char cmd_buf[80] = { 0 };

    if (!sec_device_type) {
        return WIFI_P2P_R_INVALID_ARG;
    }

    if (!strchr(sec_device_type, '-')) {
        return WIFI_P2P_R_INVALID_ARG;
    }

    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "SET sec_device_type %s", sec_device_type);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_ext_connect(u8 *peer, int freq, int go_intent, int method, int join, int provdisc)
{
    char cmd[100] = { 0 };
    char *pos, *end;
    int ret = 0;

    pos = cmd;
    end = cmd + 100;
    WIFI_P2P_CMD_DBG("%s\n", __func__);

    ret = snprintf(cmd, end - pos, MACSTR, MAC2STR(peer));
    if (ret < 0 || ret >= (end - pos))
        return WIFI_P2P_R_INVALID_ARG;
    pos += ret;

    if (method & WIFI_P2P_DEV_PW_PUSHBUTTON) {
        strcpy(pos, " pbc");
        pos += 4;
    } else if (method & WIFI_P2P_DEV_PW_PIN) {
        ret = snprintf(pos, end - pos, " %s", wifi_p2p_cfg_get_wps_pin());
        if (ret < 0 || ret >= (end - pos))
            return WIFI_P2P_R_INVALID_ARG;
        pos += ret;
    } else {
        WIFI_P2P_TRACE("%s error, only support wps pbc\n", __func__);
        return WIFI_P2P_R_INVALID_ARG;
    }

    if (join) {
        strcpy(pos, " join");
        pos += 5;
    }

    if (provdisc) {
        strcpy(pos, " provdisc");
        pos += 9;
    }
    ret = snprintf(pos, end - pos, " go_intent=%d", go_intent);
    if (ret < 0 || ret >= (end - pos))
        return WIFI_P2P_R_INVALID_ARG;
    pos += ret;


    if (freq != 0) {
        ret = snprintf(pos, end - pos, " freq=%d", freq);
        if (ret < 0 || ret >= (end - pos))
            return WIFI_P2P_R_INVALID_ARG;
        pos += ret;
    }

    return wifi_p2p_cmd_connect(cmd);
}

int wifi_p2p_cmd_reinvoke(int nid, u8 *peer, int freq)
{
    char cmd[100] = { 0 };
    char *pos, *end;
    int ret = 0;

    pos = cmd;
    end = cmd + 100;
    WIFI_P2P_CMD_DBG("%s\n", __func__);

    if (nid <= 0) {
        WIFI_P2P_TRACE("%s nid %d error\n", __func__, nid);
        return WIFI_P2P_R_INVALID_ARG;
    }

    ret = snprintf(pos, end - pos, "persistent=%d", nid);
    if (ret < 0 || ret >= (end - pos))
        return WIFI_P2P_R_INVALID_ARG;
    pos += ret;

    ret = snprintf(pos, end - pos, " peer=" MACSTR, MAC2STR(peer));
    if (ret < 0 || ret >= (end - pos))
        return WIFI_P2P_R_INVALID_ARG;
    pos += ret;

    if (freq != 0) {
        ret = snprintf(pos, end - pos, " freq=%d", freq);
        if (ret < 0 || ret >= (end - pos))
            return WIFI_P2P_R_INVALID_ARG;
        pos += ret;
    }

    return wifi_p2p_cmd_invite(cmd);
}

int wifi_p2p_cmd_reconnect(void)
{
#if (WIFI_STACK_VER == 1)
    int ret;
    char *cmd_buf = "P2P_RECONNECT";

    ret = BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);

    return ret ? WIFI_P2P_R_CONN_FAIL : WIFI_P2P_R_OK;
#else
    return WIFI_P2P_R_CONN_FAIL;
#endif
}

int wifi_p2p_cmd_disable_ip_addr_req(void)
{
#if (WIFI_STACK_VER == 2)
    char *cmd_buf = "P2P_SET disable_ip_addr_req 1";

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
#else
    return WIFI_P2P_R_CONN_FAIL;
#endif
}

int wifi_p2p_cmd_set_no_group_iface(void)
{
    char *cmd_buf = "SET p2p_no_group_iface 1";

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_set_beacon_int(int bcn_int)
{
    char cmd_buf[32] = {0};

    if (bcn_int != P2P_GO_BCN_INT_100TU && bcn_int != P2P_GO_BCN_INT_200TU)
        return WIFI_P2P_R_INVALID_ARG;

    int ret = snprintf(cmd_buf, sizeof(cmd_buf), "SET beacon_int %d", bcn_int);
    if (ret < 0 || ret >= sizeof(cmd_buf))
        return WIFI_P2P_R_INVALID_ARG;

    return BWIFI_HAL_API_CALL(p2p_cmd, (uint8_t *)cmd_buf, strlen(cmd_buf), NULL, NULL);
}

int wifi_p2p_cmd_init(void)
{
    int i;

    if (wifi_p2p_cmd_send_init() != WIFI_P2P_R_OK)
        return WIFI_P2P_R_COMMON_FAIL;
    wifi_p2p_cmd_set_wps_methods(wifi_p2p_cfg_get_wps_methods());
    wifi_p2p_cmd_set_listen_ch(81, wifi_p2p_cfg_get_listen_chan());
    wifi_p2p_cmd_set_op_ch(81, wifi_p2p_cfg_get_op_chan());
    wifi_p2p_cmd_disable_ip_addr_req();
    wifi_p2p_cmd_group_remove("*");
    wifi_p2p_cmd_set_no_group_iface();
    wifi_p2p_cmd_set_p2p_name(wifi_p2p_cfg_get_p2p_name());
    wifi_p2p_cmd_set_model_name(wifi_p2p_cfg_get_model_name());
    wifi_p2p_cmd_set_2g4_ht40(wifi_p2p_cfg_get_2g4_ht40());
    wifi_p2p_cmd_set_go_ht40(wifi_p2p_cfg_get_2g4_ht40());
    wifi_p2p_cmd_set_go_vht(wifi_p2p_cfg_get_2g4_ht40());
    wifi_p2p_cmd_set_wildcard_ssid(wifi_p2p_cfg_get_wildcard_ssid());
#if (WIFI_STACK_VER == 1)
    wifi_p2p_cmd_set_ssid_postfix(wifi_p2p_cfg_get_p2p_name());
#endif
    wifi_p2p_cmd_set_device_type(wifi_p2p_cfg_get_device_type());
    for (i = 0; i < 5; i++) {
        wifi_p2p_cmd_set_sec_device_type(wifi_p2p_cfg_get_sec_device_type(i));
    }

    return WIFI_P2P_R_OK;
}

int wifi_p2p_cmd_deinit(void)
{
    return wifi_p2p_cmd_send_deinit();
}
