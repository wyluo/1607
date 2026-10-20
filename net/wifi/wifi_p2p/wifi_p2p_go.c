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

int wifi_p2p_go_get_flag(void)
{
    return p2p_global_params.go_flag;
}

void wifi_p2p_go_set_flag(u8 bit)
{
    WIFI_P2P_GO_DBG("%s bit=%d\n", __func__, bit);
    atomic_set32(&p2p_global_params.go_flag, BIT(bit));
}

void wifi_p2p_go_clr_flag(u8 bit)
{
    WIFI_P2P_GO_DBG("%s bit=%d\n", __func__, bit);
    atomic_clr32(&p2p_global_params.go_flag, BIT(bit));
}

void wifi_p2p_go_clr_all_flag(void)
{
    WIFI_P2P_GO_DBG("%s\n", __func__);
    p2p_global_params.go_flag = 0;
}

bool wifi_p2p_go_check_flag(u8 bit)
{
    return !!(p2p_global_params.go_flag & BIT(bit));
}

int wifi_p2p_go_connect(int delay)
{
    WIFI_P2P_GO_DBG("%s delay=%d\n", __func__, delay);

    wifi_p2p_go_set_flag(WIFI_P2P_GO_ENABLD);

    if (wifi_p2p_go_check_flag(WIFI_P2P_GO_PERSISTENT)) {
        if (wifi_p2p_go_check_flag(WIFI_P2P_GO_START) == 0) {
            wifi_p2p_go_set_flag(WIFI_P2P_GO_START);
            wifi_p2p_cmd_set_persistent_apinfo(wifi_p2p_cfg_get_persist_config_ssid(),
                                               wifi_p2p_cfg_get_persist_config_pwd());
            // Persist GO modified the p2p name
            wifi_p2p_cmd_set_p2p_name(wifi_p2p_cfg_get_persist_config_ssid());
            wifi_p2p_cmd_group_add(wifi_p2p_cfg_get_persist_go_param());
        } else {
            if (!wifi_p2p_cfg_check_flag(WIFI_P2P_WPS_ACTIVE_ASYNC))
                wifi_p2p_cmd_wps_pbc(NULL);
        }
    } else {
        if (!wifi_p2p_cfg_check_flag(WIFI_P2P_WPS_ACTIVE_ASYNC))
            wifi_p2p_cmd_wps_pbc(NULL);
    }
    return 0;
}

int wifi_p2p_go_stop(void)
{
    WIFI_P2P_GO_DBG("%s\n", __func__);

    wifi_p2p_go_clr_flag(WIFI_P2P_GO_ENABLD);
    wifi_p2p_go_clr_flag(WIFI_P2P_GO_START);
    wifi_p2p_cmd_disconnect();
    wifi_p2p_cmd_group_remove("*");
    // Reconfigure P2P name because persist GO modified the p2p name.
    wifi_p2p_cmd_set_p2p_name(wifi_p2p_cfg_get_p2p_name());
    return 0;
}

int wifi_p2p_go_del_station(u8 *mac)
{
    return wifi_p2p_cmd_remove_client(mac);
}

int wifi_p2p_go_init(void)
{
    WIFI_P2P_GO_DBG("%s\n", __func__);
    wifi_p2p_go_clr_all_flag();
    wifi_p2p_go_stop();
    return 0;
}

int wifi_p2p_go_deinit(void)
{
    WIFI_P2P_GO_DBG("%s\n", __func__);
    wifi_p2p_go_clr_all_flag();
    wifi_p2p_go_stop();
    return 0;
}
