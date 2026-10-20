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
#include <stdlib.h>
#include "wifi_p2p_main.h"

#define WIFI_P2P_INFO_PBC_MATH             "PBC"

#define WIFI_P2P_INFO_WPS_METHOD           "wps_method"
#define WIFI_P2P_INFO_OPER_FREQ            "oper_freq"
#define WIFI_P2P_INFO_OPER_SSID            "oper_ssid"
#define WIFI_P2P_INFO_DEV_CAPAB            "dev_capab"
#define WIFI_P2P_INFO_GROUP_CAPAB          "group_capab"

static int wifi_p2p_info_find_value_by_key(char *src, char *key, char *value)
{
    int len = 0;
    char *pos, *idx_start;

    if (!src || !key || !value)
        return -1;

    pos = strstr(src, key);
    if (pos) {
        idx_start = pos + strlen(key) + 1; // 1 means "="
        pos = strchr(idx_start, '\n');
        if (pos) {
            len = pos - idx_start;
            memcpy(value, idx_start, len);
            value[len] = '\0';
        }
    }

    return len;
}

int wifi_p2p_info_set_peer(u8 *mac_addr, char *info)
{
    p2p_global_params.peer_wps_stat = 0;
    p2p_global_params.peer_oper_freq = 0;
    p2p_global_params.peer_oper_ssid[0] = 0;
    p2p_global_params.peer_dev_capab = 0;
    p2p_global_params.peer_group_capab = 0;

    if (info != NULL) {
        char tmp_result[65] = { 0 };
        int len;

        #ifndef SENSITIVE_LOG_HIDE
        WIFI_P2P_TRACE("%s", info);
        #endif

        len = wifi_p2p_info_find_value_by_key(info, WIFI_P2P_INFO_WPS_METHOD, tmp_result);
        if (len > 0) {
            if (strncmp(tmp_result, WIFI_P2P_INFO_WPS_METHOD, strlen(WIFI_P2P_INFO_WPS_METHOD)) == 0)
                p2p_global_params.peer_wps_stat = 1;
        }
        WIFI_P2P_TRACE("peer_wps_stat %d", p2p_global_params.peer_wps_stat);

        len = wifi_p2p_info_find_value_by_key(info, WIFI_P2P_INFO_OPER_FREQ, tmp_result);
        if (len > 0) {
            p2p_global_params.peer_oper_freq = atoi(tmp_result);
        }
        WIFI_P2P_TRACE("peer_oper_freq %d", p2p_global_params.peer_oper_freq);

        len = wifi_p2p_info_find_value_by_key(info, WIFI_P2P_INFO_OPER_SSID, tmp_result);
        if (len > 0 && len < 65) {
            strcpy(p2p_global_params.peer_oper_ssid, tmp_result);
        }

        len = wifi_p2p_info_find_value_by_key(info, WIFI_P2P_INFO_DEV_CAPAB, tmp_result);
        if (len > 0) {
            p2p_global_params.peer_dev_capab = strtol(tmp_result, NULL, 0);
        }
        WIFI_P2P_TRACE("peer_dev_capab 0x%0x", p2p_global_params.peer_dev_capab);

        len = wifi_p2p_info_find_value_by_key(info, WIFI_P2P_INFO_GROUP_CAPAB, tmp_result);
        if (len > 0) {
            p2p_global_params.peer_group_capab = strtol(tmp_result, NULL, 0);
        }
        WIFI_P2P_TRACE("peer_group_capab 0x%0x", p2p_global_params.peer_group_capab);

    }

    if (mac_addr == NULL)
        memset(p2p_global_params.peer_mac, 0, 6);
    else
        memcpy(p2p_global_params.peer_mac, mac_addr, 6);
    return 0;
}

int wifi_p2p_info_get_peer_wps_stat(u8 *mac_addr)
{
    return p2p_global_params.peer_wps_stat;
}

char *wifi_p2p_info_get_peer_oper_ssid(u8 *mac_addr)
{
    return p2p_global_params.peer_oper_ssid;
}

int wifi_p2p_info_get_peer_oper_freq(u8 *mac_addr)
{
    return p2p_global_params.peer_oper_freq;
}

u8 *wifi_p2p_info_get_cur_peer_mac(void)
{
    return p2p_global_params.peer_mac;
}

u8 wifi_p2p_info_get_peer_dev_capab(void)
{
    return p2p_global_params.peer_dev_capab;
}

u8 wifi_p2p_info_get_peer_group_capab(void)
{
    return p2p_global_params.peer_group_capab;
}

int wifi_p2p_info_init(void)
{
    return wifi_p2p_info_set_peer(NULL, NULL);
}

int wifi_p2p_info_deinit(void)
{
    return wifi_p2p_info_init();
}
