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

int wifi_p2p_cfg_get_flag(void)
{
    return p2p_global_params.cfg_flag;
}

void wifi_p2p_cfg_set_flag(u8 bit)
{
    WIFI_P2P_CFG_DBG("%s bit=%d\n", __func__, bit);
    atomic_set32(&p2p_global_params.cfg_flag, BIT(bit));
}

void wifi_p2p_cfg_clr_flag(u8 bit)
{
    WIFI_P2P_CFG_DBG("%s bit=%d\n", __func__, bit);
    atomic_clr32(&p2p_global_params.cfg_flag, BIT(bit));

}

void wifi_p2p_cfg_clr_all_flag(void)
{
    WIFI_P2P_CFG_DBG("%s\n", __func__);
    p2p_global_params.cfg_flag = 0;
}

bool wifi_p2p_cfg_check_flag(u8 bit)
{
    return !!(p2p_global_params.cfg_flag & BIT(bit));
}


void wifi_p2p_cfg_set_persist_config(char *ssid, char *pwd)
{
    WIFI_P2P_CFG_DBG("%s\n", __func__);
    if (ssid != NULL) {
        strncpy(p2p_global_params.cfg_persist_ssid, ssid, WIFI_P2P_MAX_SSID_LEN);
        p2p_global_params.cfg_persist_ssid[WIFI_P2P_MAX_SSID_LEN] = '\0';
    } else {
        p2p_global_params.cfg_persist_ssid[0] = '\0';
    }
    if (pwd != NULL) {
        strncpy(p2p_global_params.cfg_persist_pwd, pwd, WIFI_P2P_MAX_PWD_LEN);
        p2p_global_params.cfg_persist_pwd[WIFI_P2P_MAX_PWD_LEN] = '\0';
    } else {
        p2p_global_params.cfg_persist_pwd[0] = '\0';
    }
}

void wifi_p2p_cfg_set_persist_go_param(char *param)
{
    WIFI_P2P_CFG_DBG("%s %s\n", __func__, param);
    if (param != NULL) {
        strncpy(p2p_global_params.go_param, param, WIFI_P2P_GO_PARAM_LEN);
        p2p_global_params.go_param[WIFI_P2P_GO_PARAM_LEN] = '\0';
    } else {
        p2p_global_params.go_param[0] = '\0';
    }
}

char *wifi_p2p_cfg_get_persist_go_param(void)
{
    return p2p_global_params.go_param;
}


char *wifi_p2p_cfg_get_persist_config_ssid(void)
{
    return p2p_global_params.cfg_persist_ssid;
}

char *wifi_p2p_cfg_get_persist_config_pwd(void)
{
    return p2p_global_params.cfg_persist_pwd;
}

void wifi_p2p_cfg_set_p2p_mode(u8 mode)
{
    p2p_global_params.cfg_mode = mode;
    WIFI_P2P_CFG_DBG("%s mode=%d\n", __func__, mode);

    switch (mode) {
    case P2P_MODE_PST_GO:
    case P2P_MODE_PST_GC:
    case P2P_MODE_NEGO_GC:
    case P2P_MODE_NEGO_GO:
    case P2P_MODE_NEGO_GO_GC:
        wifi_p2p_go_clr_all_flag();
        wifi_p2p_gc_clr_all_flag();
        break;
    default:
        break;
    }

    if (mode == P2P_MODE_PST_GO) {
        wifi_p2p_go_set_flag(WIFI_P2P_GO_PERSISTENT);
    } else if (mode == P2P_MODE_PST_GC) {
        wifi_p2p_gc_set_flag(WIFI_P2P_GC_PERSISTENT);
    }
}

u8 wifi_p2p_cfg_get_p2p_mode(void)
{
    return p2p_global_params.cfg_mode;
}

void wifi_p2p_cfg_set_go_intent(u8 intent)
{
    p2p_global_params.cfg_intent = intent;
}

u8 wifi_p2p_cfg_get_go_intent(void)
{
    return p2p_global_params.cfg_intent;
}

void wifi_p2p_cfg_set_listen_chan(u8 chan)
{
    p2p_global_params.cfg_lis_chan = chan;
}

u8 wifi_p2p_cfg_get_listen_chan(void)
{
    return p2p_global_params.cfg_lis_chan;
}

void wifi_p2p_cfg_set_op_chan(u8 chan)
{
    p2p_global_params.cfg_op_chan = chan;
}

u8 wifi_p2p_cfg_get_op_chan(void)
{
    return p2p_global_params.cfg_op_chan;
}

void wifi_p2p_cfg_set_sta_chan(u8 chan)
{
    p2p_global_params.cfg_sta_chan = chan;
}

u8 wifi_p2p_cfg_get_sta_chan(void)
{
    return p2p_global_params.cfg_sta_chan;
}

void wifi_p2p_cfg_set_wps_methods(u8 methods)
{
    p2p_global_params.cfg_wps_methods = methods;
}

u8 wifi_p2p_cfg_get_wps_methods()
{
    return p2p_global_params.cfg_wps_methods;
}

void wifi_p2p_cfg_set_wps_pin(char *pin)
{
    strncpy(p2p_global_params.cfg_wps_pin, pin, WIFI_P2P_WPS_PIN_LEN);
    p2p_global_params.cfg_wps_pin[WIFI_P2P_WPS_PIN_LEN] = '\0';
}

char *wifi_p2p_cfg_get_wps_pin(void)
{
    return p2p_global_params.cfg_wps_pin;
}

void wifi_p2p_cfg_set_peer_mac(u8 *peer_mac)
{
    if (peer_mac != NULL)
        memcpy(p2p_global_params.cfg_peer_mac, peer_mac, 6);
    else
        memset(p2p_global_params.cfg_peer_mac, 0, 6);
}

void wifi_p2p_cfg_set_p2p_name(char *p2p_name)
{
    strncpy(p2p_global_params.cfg_p2p_name, p2p_name, WIFI_P2P_MAX_SSID_LEN);
    p2p_global_params.cfg_p2p_name[WIFI_P2P_MAX_SSID_LEN] = '\0';
}

char *wifi_p2p_cfg_get_p2p_name(void)
{
    return p2p_global_params.cfg_p2p_name;
}

u8 *wifi_p2p_cfg_get_peer_mac(void)
{
    return p2p_global_params.cfg_peer_mac;
}

void wifi_p2p_cfg_set_wildcard_ssid(char *ssid)
{
    strncpy(p2p_global_params.cfg_wildcard_ssid, ssid, WIFI_P2P_MAX_SSID_LEN);
    p2p_global_params.cfg_wildcard_ssid[WIFI_P2P_MAX_SSID_LEN] = '\0';
}

char *wifi_p2p_cfg_get_wildcard_ssid(void)
{
    return p2p_global_params.cfg_wildcard_ssid;
}

void wifi_p2p_cfg_set_p2p_enhance(bool enable)
{
    p2p_global_params.enhance_enable = enable;
}

bool wifi_p2p_cfg_get_p2p_enhance(void)
{
    return p2p_global_params.enhance_enable;
}

void wifi_p2p_cfg_set_p2p_open(bool open)
{
    p2p_global_params.open = open;
}

u8 wifi_p2p_cfg_get_p2p_open(void)
{
    return p2p_global_params.open;
}

void wifi_p2p_cfg_set_2g4_ht40(u8 ht40)
{
    p2p_global_params.cfg_p2p_2g4_ht40 = ht40;
}

u8 wifi_p2p_cfg_get_2g4_ht40(void)
{
    return p2p_global_params.cfg_p2p_2g4_ht40;
}

void wifi_p2p_cfg_set_5g_ht40(u8 ht40)
{
    p2p_global_params.cfg_p2p_5g_ht40 = ht40;
}

u8 wifi_p2p_cfg_get_5g_ht40(void)
{
    return  p2p_global_params.cfg_p2p_5g_ht40;
}

int wifi_p2p_cfg_set_model_name(char *model_name)
{
    strcpy(p2p_global_params.cfg_model_name, model_name);
    return WIFI_P2P_R_OK;
}

char *wifi_p2p_cfg_get_model_name(void)
{
    return p2p_global_params.cfg_model_name;
}

void wifi_p2p_cfg_set_pst_gc_connect_timeout(u32 timeout)
{
    p2p_global_params.pst_gc_conn_timeout = timeout;
}

u32 wifi_p2p_cfg_get_pst_gc_connect_timeout(void)
{
    return p2p_global_params.pst_gc_conn_timeout;
}

int wifi_p2p_cfg_set_device_type(const char *device_type)
{
    if (!device_type || strlen(device_type) > WIFI_P2P_MAX_DEV_TYPE_LEN) {
        return WIFI_P2P_R_INVALID_ARG;
    }

    if (!strchr(device_type, '-')) {
        return WIFI_P2P_R_INVALID_ARG;
    }

    strcpy(p2p_global_params.cfg_p2p_device_type, device_type);
    return 0;
}

char *wifi_p2p_cfg_get_device_type(void)
{
    return p2p_global_params.cfg_p2p_device_type;
}

void wifi_p2p_cfg_clear_device_type(void)
{
    p2p_global_params.cfg_p2p_device_type[0] = '\0';
}

int wifi_p2p_cfg_set_sec_device_type(const char *sec_device_type)
{
    if (!sec_device_type || strlen(sec_device_type) > WIFI_P2P_MAX_DEV_TYPE_LEN) {
        return WIFI_P2P_R_INVALID_ARG;
    }

    if (!strchr(sec_device_type, '-')) {
        return WIFI_P2P_R_INVALID_ARG;
    }

    if (p2p_global_params.cfg_p2p_sec_device_type_id >= WIFI_P2P_MAX_SEC_DEV_TYPE_COUNT) {
        WIFI_P2P_CFG_DBG("%s : too many sec_device_type items exceed %d, please enter an empty "
                         "string to clear the old configuration.\n", __func__,
                         WIFI_P2P_MAX_SEC_DEV_TYPE_COUNT);
        return WIFI_P2P_R_INVALID_ARG;
    }

    strcpy(p2p_global_params.cfg_p2p_sec_device_type[p2p_global_params.cfg_p2p_sec_device_type_id],
           sec_device_type);
    p2p_global_params.cfg_p2p_sec_device_type_id++;

    return 0;
}

char *wifi_p2p_cfg_get_sec_device_type(int id)
{
    if (id < 0 || id >= WIFI_P2P_MAX_SEC_DEV_TYPE_COUNT) {
        return NULL;
    }

    return p2p_global_params.cfg_p2p_sec_device_type[id];
}

void wifi_p2p_cfg_clear_sec_device_type(void)
{
    for (int i = 0; i < 5; i++)
        p2p_global_params.cfg_p2p_sec_device_type[i][0] = '\0';

    p2p_global_params.cfg_p2p_sec_device_type_id = 0;
}

struct bwifi_p2p_connect_config *wifi_p2p_pst_gc_get_cfg(void)
{
    return &p2p_global_params.p2p_config;
}

int wifi_p2p_cfg_init(void)
{
    WIFI_P2P_CFG_DBG("%s\n", __func__);
    memset((void *)&p2p_global_params, 0, sizeof(struct wifi_p2p_global_params));
    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GO_GC);
    wifi_p2p_cfg_set_flag(WIFI_P2P_ALLOW_CONNECT);
    wifi_p2p_cfg_set_wps_methods(WIFI_P2P_WPS_CONFIG_PUSHBUTTON);
    wifi_p2p_cfg_set_p2p_name("bes_p2p");
    wifi_p2p_cfg_set_wildcard_ssid(WIFI_P2P_WILDCARD_SSID);
    wifi_p2p_cfg_set_listen_chan(1);
    wifi_p2p_cfg_set_op_chan(1);
    wifi_p2p_cfg_set_go_intent(7);
    wifi_p2p_cfg_set_peer_mac(NULL);
    wifi_p2p_cfg_set_p2p_enhance(true);
    return 0;
}

int wifi_p2p_cfg_deinit(void)
{
    WIFI_P2P_CFG_DBG("%s\n", __func__);
    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_INVALID);
    wifi_p2p_cfg_set_peer_mac(NULL);
    return 0;
}
