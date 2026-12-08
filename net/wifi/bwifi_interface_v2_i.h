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

#ifndef __BWIFI_INTERFACE_V2_I_H
#define __BWIFI_INTERFACE_V2_I_H

#include "bwifi_common.h"
#include "bwifi_hal.h"

struct bwifi_bh_event {
    struct bwifi_event event;
    int8_t last_status[WIFI_IF_MAX];
};

int bwifi_sta_add_network(BWIFI_INTF_TYPE_T iftype, struct bwifi_network_config *config);

int bwifi_sta_modify_network(BWIFI_INTF_TYPE_T iftype, struct bwifi_config_item *item);

int bwifi_sta_del_network(BWIFI_INTF_TYPE_T iftype, struct bwifi_network_config *config);

int bwifi_sta_scan(BWIFI_INTF_TYPE_T iftype, struct bwifi_scan_config *scan_config);

int bwifi_sta_get_scan_result(BWIFI_INTF_TYPE_T iftype, struct bwifi_bss_info *result, int count);

void bwifi_sta_flush_scan_result(BWIFI_INTF_TYPE_T iftype);

int bwifi_sta_quick_connect(BWIFI_INTF_TYPE_T iftype,
                            struct bwifi_quick_connect_config *quick_config);

int bwifi_sta_connect_to_ssid(BWIFI_INTF_TYPE_T iftype, const char *ssid,
                              const char *passwd, int8_t wep_keyid, uint8_t hidden,
                              uint8_t *bssid, struct bwifi_connect_config_extra *extra);

int bwifi_sta_connect(BWIFI_INTF_TYPE_T iftype, struct bwifi_network_config *config);

int bwifi_sta_disconnect(BWIFI_INTF_TYPE_T iftype);

int bwifi_sta_get_current_bssid(BWIFI_INTF_TYPE_T iftype, uint8_t *bssid);

int bwifi_sta_get_current_ssid(BWIFI_INTF_TYPE_T iftype, uint8_t *ssid, uint8_t *ssid_len);

void bwifi_sta_get_station_linkinfo(BWIFI_INTF_TYPE_T iftype, struct bwifi_station_linkinfo *info);

int8_t bwifi_sta_get_current_rssi(BWIFI_INTF_TYPE_T iftype);

uint8_t bwifi_sta_get_current_channel(BWIFI_INTF_TYPE_T iftype);

int bwifi_event_bh_send(struct bwifi_bh_event *event_bh);

#ifdef __WIFI_P2P_RECOVERY__
/*
 * P2P interface recovery
 *     Persistent Group Owner (GO): Restart GO with previous configuration.
 *     Persistent Group Client (GC): Triggers reconnection to previous connected GO.
 *     Negotiated GO/GC: Only performs the P2P open operation (i.e., brings up the P2P interface),
 *                       It requires user to initiate the reconnection process on such case.
 * Returns: 0 on success, negative on failure
 */
int bwifi_p2p_recovery(void);
#endif

#ifdef __AWARE_MODE_SUPPORT__
/*
 * Dispatch a NAN (Wi-Fi Aware) event to the callbacks registered through
 * BWIFI_REQ_AWARE_INIT. Implemented in bwifi_mgmt/bwifi_mgmt_core.c.
 */
int bwifi_aware_event_process(BWIFI_EVENT_NAN_T *nan_event);
#endif /* __AWARE_MODE_SUPPORT__ */

#endif /* __BWIFI_INTERFACE_V2_I_H */
