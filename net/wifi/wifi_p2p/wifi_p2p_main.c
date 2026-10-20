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
#include "wifi_p2p_main.h"

struct wifi_p2p_global_params p2p_global_params = {0};

int wifi_p2p_channel_to_freq(u8 chan)
{
    int freq = 0;

    if (chan >= 1 && chan <= 13)
        freq = 2407 + chan * 5;
    else if (chan == 14)
        freq = 2484;
    else if (chan >= 182 && chan <= 196)
        freq = 4000 + chan * 5;
    else if (chan >= 36 && chan <= 169)
        freq = 5000 + chan * 5;

    return freq;
}

static int wifi_p2p_pre_search(char *param, int len)
{
    int ret = 0;

    WIFI_P2P_MAIN_DBG("%s time flag=0x%08x cfg_mode=%d\n", __func__, wifi_p2p_conn_get_flag(),
                      wifi_p2p_cfg_get_p2p_mode());
    if (!wifi_p2p_search_can_search()) {
        ret = WIFI_P2P_R_STATUS_ERROR;
        goto err;
    }

    if (wifi_p2p_cfg_get_p2p_mode() <= P2P_MODE_PST_GC) {
        ret = WIFI_P2P_R_NOT_INITED;
        goto err;
    }

    if (len > 0 && strlen(param) > len) {
        ret = WIFI_P2P_R_COMMON_FAIL;
        goto err;
    }

    wifi_p2p_search_clr_all_flag();

    if (wifi_p2p_conn_check_flag(WIFI_P2P_CONN_FLAG_CONNECTTING)) {
        wifi_p2p_conn_stop();
    }

    return WIFI_P2P_R_OK;
err:
    WIFI_P2P_TRACE("%s err=%d\n", __func__, ret);
    return ret;
}

int wifi_p2p_persist_go_set(char *ssid, char *pwd)
{
    if (wifi_p2p_cfg_get_p2p_mode() <= P2P_MODE_PST_GC) {
        WIFI_P2P_MAIN_DBG("%s p2p_mode=%d\n", __func__, wifi_p2p_cfg_get_p2p_mode());
        return WIFI_P2P_R_STATUS_ERROR;
    }
    wifi_p2p_cfg_set_persist_config(ssid, pwd);

    return WIFI_P2P_R_OK;
}

int wifi_p2p_persist_go_start(char *param)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);

    if (wifi_p2p_cfg_get_p2p_mode() <= P2P_MODE_PST_GC) {
        WIFI_P2P_MAIN_DBG("%s p2p_mode=%d\n", __func__, wifi_p2p_cfg_get_p2p_mode());
        return WIFI_P2P_R_STATUS_ERROR;
    }

    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_PST_GO);
    wifi_p2p_conn_stop();
    wifi_p2p_cfg_set_persist_go_param(param);
    wifi_p2p_conn_start(0);
    return WIFI_P2P_R_OK;
}

int wifi_p2p_persist_go_stop(void)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);
    wifi_p2p_cmd_clear_persistent_apinfo();

    if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GO) {
        WIFI_P2P_MAIN_DBG("%s p2p_mode=%d\n", __func__, wifi_p2p_cfg_get_p2p_mode());
        return WIFI_P2P_R_STATUS_ERROR;
    }

    wifi_p2p_conn_stop();
    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GO_GC);
    return WIFI_P2P_R_OK;
}

int wifi_p2p_connect_persist_go(struct bwifi_p2p_connect_config *p2p_config, int timeout)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);

    if (wifi_p2p_cfg_get_p2p_mode() < P2P_MODE_PST_GC) {
        WIFI_P2P_MAIN_DBG("%s p2p_mode=%d\n", __func__, wifi_p2p_cfg_get_p2p_mode());
        return WIFI_P2P_R_STATUS_ERROR;
    }
    if (timeout < WIFI_P2P_CONN_PST_GC_CONNECT_TIMEOUT) {
        WIFI_P2P_MAIN_DBG("%s timeout %ds is too short, modify to %ds", __func__, timeout, WIFI_P2P_CONN_PST_GC_CONNECT_TIMEOUT/1000);
        timeout = WIFI_P2P_CONN_PST_GC_CONNECT_TIMEOUT;
    }
    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_PST_GC);
    wifi_p2p_conn_stop();
    memcpy(&p2p_global_params.p2p_config, p2p_config, sizeof(struct bwifi_p2p_connect_config));
    wifi_p2p_conn_start(timeout);
    return WIFI_P2P_R_OK;
}

int wifi_p2p_disconnect_persist_go(void)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);

    if (wifi_p2p_cfg_get_p2p_mode() != P2P_MODE_PST_GC) {
        WIFI_P2P_MAIN_DBG("%s p2p_mode=%d\n", __func__, wifi_p2p_cfg_get_p2p_mode());
        return WIFI_P2P_R_STATUS_ERROR;
    }

    wifi_p2p_conn_stop();
    wifi_p2p_cfg_set_persist_config(NULL, NULL);
    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GO_GC);
    return WIFI_P2P_R_OK;
}

int wifi_p2p_connect(u8 *mac)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);
    if (wifi_p2p_cfg_get_p2p_mode() <= P2P_MODE_PST_GC) {
        WIFI_P2P_MAIN_DBG("%s p2p_mode=%d\n", __func__, wifi_p2p_cfg_get_p2p_mode());
        return WIFI_P2P_R_STATUS_ERROR;
    }
    wifi_p2p_conn_init();
    wifi_p2p_conn_set_flag(WIFI_P2P_CONN_FLAG_ACTIVE_CONNECT);
    wifi_p2p_cfg_set_p2p_mode(wifi_p2p_cfg_check_flag(WIFI_P2P_CONNECT_WITH_JOIN) ?
                              P2P_MODE_NEGO_GC : P2P_MODE_NEGO_GO_GC);
    wifi_p2p_conn_set_peer_mac(mac);
    wifi_p2p_conn_start(0);
    return WIFI_P2P_R_OK;
}

int wifi_p2p_disconnect(u8 *mac)
{
    WIFI_P2P_MAIN_DBG("%s %d\n", __func__, wifi_p2p_cfg_get_p2p_mode());
    if (wifi_p2p_cfg_get_p2p_mode() == P2P_MODE_PST_GC)
        return WIFI_P2P_R_STATUS_ERROR;

    wifi_p2p_conn_set_peer_mac(mac);
    wifi_p2p_conn_stop();
    wifi_p2p_conn_clr_flag(WIFI_P2P_CONN_FLAG_ACTIVE_CONNECT);

    wifi_p2p_conn_set_peer_mac(NULL);
    wifi_p2p_cfg_set_p2p_mode(P2P_MODE_NEGO_GO_GC);
    return WIFI_P2P_R_OK;
}

int wifi_p2p_del_station(u8 *mac)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);
    return wifi_p2p_go_del_station(mac);
}

int wifi_p2p_listen(int listen_time)
{
    int ret = wifi_p2p_pre_search(NULL, 0);
    if (ret == WIFI_P2P_R_OK) {
        wifi_p2p_search_set_flag(WIFI_P2P_SEARCH_FLAG_LISTEN);
        p2p_global_params.p2p_listen_time = listen_time;
        wifi_p2p_search_start_listen();
        return ret;
    }
    return ret;
}

int wifi_p2p_stop_listen(void)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);
    if (wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_FIND) ||
        wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_LISTEN))
        return WIFI_P2P_R_STATUS_ERROR;

    wifi_p2p_search_clr_all_flag();
    p2p_global_params.p2p_listen_time = WIFI_P2P_LISTEN_INVALID_VALUE;
    wifi_p2p_search_stop_listen();
    return WIFI_P2P_R_OK;
}

int wifi_p2p_find(char *param)
{
    int ret = wifi_p2p_pre_search(param, WIFI_P2P_FIND_PARAM_LEN);
    if (ret == WIFI_P2P_R_OK) {
        wifi_p2p_search_set_flag(WIFI_P2P_SEARCH_FLAG_FIND);
        strcpy(p2p_global_params.p2p_find_cmd, param);
        wifi_p2p_search_start_find();
        return ret;
    }
    return ret;
}


int wifi_p2p_stop_find(void)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);
    if (wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_FIND) ||
        wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_LISTEN))
        return WIFI_P2P_R_STATUS_ERROR;
    wifi_p2p_search_clr_all_flag();
    wifi_p2p_search_stop_find();
    return WIFI_P2P_R_OK;
}

int wifi_p2p_force_listen(void)
{
    wifi_p2p_cfg_set_flag(WIFI_P2P_FORCE_LISTEN);
    wifi_p2p_listen(WIFI_P2P_FORCE_LISTEN_FIND_TIME_PERIOD / 1000);
    return WIFI_P2P_R_OK;
}

int wifi_p2p_force_find(char *param)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);

    wifi_p2p_cfg_set_flag(WIFI_P2P_FORCE_FIND);
    wifi_p2p_find(param);
    return WIFI_P2P_R_OK;
}

int wifi_p2p_force_clr(void)
{
    WIFI_P2P_MAIN_DBG("%s\n", __func__);
    wifi_p2p_cfg_clr_flag(WIFI_P2P_FORCE_FIND);
    wifi_p2p_cfg_clr_flag(WIFI_P2P_FORCE_LISTEN);
    wifi_p2p_stop_listen();
    return WIFI_P2P_R_OK;
}

int wifi_p2p_process_disconnect(void)
{
    WIFI_P2P_MAIN_DBG("%s search=0x%08x\n", __func__, wifi_p2p_search_get_flag());

    wifi_p2p_search_clr_flag(WIFI_P2P_SEARCH_FLAG_TIME_SELF_TRIGGER);
    if (wifi_p2p_search_check_flag(WIFI_P2P_SEARCH_FLAG_FIND)) {
        wifi_p2p_search_start_find();
    } else if (wifi_p2p_search_check_flag(WIFI_P2P_SEARCH_FLAG_LISTEN)) {
        wifi_p2p_search_start_listen();
    } else {
        wifi_p2p_search_clr_all_flag();
        /* Re-connect to the peer */
        if (wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_LISTEN))
            wifi_p2p_force_listen();
        else if (wifi_p2p_cfg_check_flag(WIFI_P2P_FORCE_FIND))
            wifi_p2p_force_find(p2p_global_params.p2p_find_cmd);
    }
    return WIFI_P2P_R_OK;
}

void wifi_p2p_init(void)
{
    if (p2p_global_params.init == 0) {
        wifi_p2p_info_init();
        wifi_p2p_search_init();
        wifi_p2p_conn_init();
        p2p_global_params.init = 1;
        WIFI_P2P_MAIN_DBG("%s", __func__);
    }
}

void wifi_p2p_deinit(void)
{
    if (p2p_global_params.init == 1) {
        wifi_p2p_conn_deinit();
        wifi_p2p_search_deinit();
        wifi_p2p_info_deinit();
        p2p_global_params.init = 0;
        WIFI_P2P_MAIN_DBG("%s", __func__);
    }
}
