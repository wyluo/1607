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

#ifndef WIFI_P2P_CMD_H
#define WIFI_P2P_CMD_H

#include "plat_types.h"
#include "bwifi_hal.h"

#define P2P_GO_BCN_INT_100TU  (100)
#define P2P_GO_BCN_INT_200TU  (200)

int wifi_p2p_cmd_disconnect(void);
int wifi_p2p_cmd_send_init(void);
int wifi_p2p_cmd_send_deinit(void);
int wifi_p2p_cmd_stop_find(void);
int wifi_p2p_cmd_cancel(void);
int wifi_p2p_cmd_peers(char *buf, int len);
int wifi_p2p_cmd_peer(char *mac, char *buf, int len);
int wifi_p2p_cmd_wps_cancel(char *p2p_dev_addr);
int wifi_p2p_cmd_wps_pbc(char *p2p_dev_addr);
int wifi_p2p_cmd_wps_pin(char *p2p_dev_addr, char *pin);
int wifi_p2p_cmd_find(char *find_params);
int wifi_p2p_cmd_listen(int time);
int wifi_p2p_cmd_remove_client(u8 *mac);
int wifi_p2p_cmd_p2p_flush(void);
int wifi_p2p_cmd_bss_flush(void);
int wifi_p2p_cmd_group_add(char *cmd);
int wifi_p2p_cmd_group_remove(char *cmd);
int wifi_p2p_cmd_set_persistent_apinfo(char *ssid, char *psk);
int wifi_p2p_cmd_clear_persistent_apinfo(void);
int wifi_p2p_cmd_persistent_connect(struct bwifi_p2p_connect_config *p2p_config);
int wifi_p2p_cmd_set_listen_ch(int reg_class, int listen_ch);
int wifi_p2p_cmd_set_op_ch(int reg_class, int op_ch);
int wifi_p2p_cmd_set_wps_methods(int wps_methods);
int wifi_p2p_cmd_set_ssid_postfix(char *ssid_postfix);
int wifi_p2p_cmd_connect(char *cmd);
int wifi_p2p_cmd_invite(char *cmd);
int wifi_p2p_cmd_go_peer_query(struct bwifi_mac_addr *mac_list, int count);
int wifi_p2p_cmd_gc_get_bssid(uint8_t *bssid);
int wifi_p2p_cmd_set_2g4_ht40(int ht40);
int wifi_p2p_cmd_set_go_ht40(int ht40);
int wifi_p2p_cmd_set_go_vht(int ht40);
int wifi_p2p_cmd_set_wildcard_ssid(char *ssid);
int wifi_p2p_cmd_set_p2p_name(char *p2p_name);
int wifi_p2p_cmd_set_model_name(char *p2p_name);
int wifi_p2p_cmd_set_device_type(const char *device_type);
int wifi_p2p_cmd_set_sec_device_type(const char *sec_device_type);
int wifi_p2p_cmd_ext_connect(u8 *peer, int freq, int go_intent, int method, int join, int provdisc);
int wifi_p2p_cmd_reinvoke(int nid, u8 *peer, int freq);
int wifi_p2p_cmd_reconnect(void);
int wifi_p2p_cmd_set_no_group_iface(void);
int wifi_p2p_cmd_disable_ip_addr_req(void);
int wifi_p2p_cmd_init(void);
int wifi_p2p_cmd_deinit(void);

/**
 * Set P2P GO beacon interval.
 *
 * @bcn_int: Beacon interval only support P2P_GO_BCN_INT_100TU and P2P_GO_BCN_INT_200TU.
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_cmd_set_beacon_int(int bcn_int);
#endif /* WIFI_P2P_CMD_H */
