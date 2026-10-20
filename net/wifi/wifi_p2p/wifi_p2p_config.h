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

#ifndef WIFI_P2P_CONFIG_H
#define WIFI_P2P_CONFIG_H

#include "plat_types.h"

enum {
    P2P_MODE_INVALID,
    /* P2P work as persisent GO */
    P2P_MODE_PST_GO,
    /* P2P work as persisent GC */
    P2P_MODE_PST_GC,
    /* P2P shall work GC by P2P nego */
    P2P_MODE_NEGO_GC,
    /* P2P shall work GO by P2P nego */
    P2P_MODE_NEGO_GO,
    /* P2P can work GO or GC by P2P nego */
    P2P_MODE_NEGO_GO_GC,
    P2P_MODE_MAX,
};

int wifi_p2p_cfg_get_flag(void);
void wifi_p2p_cfg_set_flag(u8 bit);
void wifi_p2p_cfg_clr_flag(u8 bit);
void wifi_p2p_cfg_clr_all_flag(void);
bool wifi_p2p_cfg_check_flag(u8 bit);
void wifi_p2p_cfg_set_persist_config(char *ssid, char *pwd);
char *wifi_p2p_cfg_get_persist_config_ssid(void);
char *wifi_p2p_cfg_get_persist_config_pwd(void);
void wifi_p2p_cfg_set_persist_go_param(char *param);
char *wifi_p2p_cfg_get_persist_go_param(void);
void wifi_p2p_cfg_set_p2p_mode(u8 mode);
u8 wifi_p2p_cfg_get_p2p_mode(void);
void wifi_p2p_cfg_set_go_intent(u8 intent);
u8 wifi_p2p_cfg_get_go_intent(void);
void wifi_p2p_cfg_set_listen_chan(u8 chan);
u8 wifi_p2p_cfg_get_listen_chan(void);
void wifi_p2p_cfg_set_op_chan(u8 chan);
u8 wifi_p2p_cfg_get_op_chan(void);
void wifi_p2p_cfg_set_sta_chan(u8 chan);
u8 wifi_p2p_cfg_get_sta_chan(void);
void wifi_p2p_cfg_set_wps_methods(u8 methods);
u8 wifi_p2p_cfg_get_wps_methods(void);
void wifi_p2p_cfg_set_wps_pin(char *pin);
char *wifi_p2p_cfg_get_wps_pin(void);
void wifi_p2p_cfg_set_peer_mac(u8 *peer_mac);
void wifi_p2p_cfg_set_p2p_name(char *p2p_name);
char *wifi_p2p_cfg_get_p2p_name(void);
u8 *wifi_p2p_cfg_get_peer_mac(void);
void wifi_p2p_cfg_set_wildcard_ssid(char *ssid);
char *wifi_p2p_cfg_get_wildcard_ssid(void);
void wifi_p2p_cfg_set_p2p_enhance(bool enable);
bool wifi_p2p_cfg_get_p2p_enhance(void);
void wifi_p2p_cfg_set_p2p_open(bool open);
u8 wifi_p2p_cfg_get_p2p_open(void);
void wifi_p2p_cfg_set_2g4_ht40(u8 ht40);
u8 wifi_p2p_cfg_get_2g4_ht40(void);
void wifi_p2p_cfg_set_5g_ht40(u8 ht40);
u8 wifi_p2p_cfg_get_5g_ht40(void);
int wifi_p2p_cfg_init_p2p_name(void);
int wifi_p2p_cfg_set_model_name(char *p2p_name);
char *wifi_p2p_cfg_get_model_name(void);
void wifi_p2p_cfg_set_pst_gc_connect_timeout(u32 timeout);
u32 wifi_p2p_cfg_get_pst_gc_connect_timeout(void);
int wifi_p2p_cfg_set_device_type(const char *device_type);
char *wifi_p2p_cfg_get_device_type(void);
void wifi_p2p_cfg_clear_device_type(void);
int wifi_p2p_cfg_set_sec_device_type(const char *sec_device_type);
char *wifi_p2p_cfg_get_sec_device_type(int id);
void wifi_p2p_cfg_clear_sec_device_type(void);
int wifi_p2p_cfg_init(void);
int wifi_p2p_cfg_deinit(void);
struct bwifi_p2p_connect_config *wifi_p2p_pst_gc_get_cfg(void);
#endif /* WIFI_P2P_CONFIG_H */
