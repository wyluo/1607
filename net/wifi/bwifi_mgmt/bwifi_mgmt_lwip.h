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

#ifndef __BWIFI_MGMT_LWIP_H
#define __BWIFI_MGMT_LWIP_H

#include "bwifi_common.h"
#include "bwifi_lwip.h"

extern struct bwifi_mgr_ctxt bwifi_mgr;

#define BWIFI_LWIP_NETIF(iftype)          (bwifi_mgr.intf[iftype].lwip.netif)
#define BWIFI_LWIP_STATIC_IP(iftype)      (bwifi_mgr.intf[iftype].lwip.static_ip)
#if LWIP_DHCP
#define BWIFI_LWIP_DHCP_TIMER_ID(iftype)  (bwifi_mgr.intf[iftype].lwip.dhcp_timer_id)
#if LWIP_AUTOIP
#define BWIFI_LWIP_AUTOIP_ENABLE(iftype)  (bwifi_mgr.intf[iftype].lwip.autoip_enable)
#endif
#endif

/**
 * struct bwifi_mgmt_lwip - LWIP-related state of a network interface,
 * one instance per interface, embedded in bwifi_intf_ctxt (indexed by
 * WIFI_IF_*, see BWIFI_LWIP_* access macros).
 *
 * @netif: Network interface (netif) of the interface
 * @link_status: Network link status (LINK_UP/LINK_DOWN) of the interface
 * @static_ip: Static IP configuration of the interface
 * @dhcp_timer_id: DHCP timer of the interface
 * @autoip_enable: Whether the AUTOIP feature is enabled.
 */
struct bwifi_mgmt_lwip {
    struct netif *netif;
    NET_LINK_STATUS link_status;
    struct ip_info static_ip;
#if LWIP_DHCP
    osTimerId_t dhcp_timer_id;
#if LWIP_AUTOIP
    bool autoip_enable;
#endif
#endif
};

struct bwifi_req;

bool bwifi_mgmt_use_static_ip(BWIFI_INTF_TYPE_T iftype);

int bwifi_mgmt_set_static_ip(struct bwifi_req *req);

int bwifi_mgmt_chk_static_ip(struct bwifi_req *req);

int bwifi_mgmt_get_current_ip(struct bwifi_req *req);

void bwifi_mgmt_net_link_status_change(BWIFI_INTF_TYPE_T iftype, NET_LINK_STATUS status);

int bwifi_mgmt_net_link_status_change_req(struct bwifi_req *req);

int bwifi_mgmt_net_intf_status_change(struct bwifi_req *req);

#if defined(__AP_MODE__)
int bwifi_mgmt_set_dhcpd_lan_config(struct bwifi_req *req);

int bwifi_mgmt_get_client_ip(struct bwifi_req *req);

int bwifi_mgmt_dhcpd_start(BWIFI_INTF_TYPE_T iftype);

int bwifi_mgmt_dhcpd_stop(BWIFI_INTF_TYPE_T iftype);
#endif

#if LWIP_DHCP
#if LWIP_AUTOIP
int bwifi_mgmt_autoip_enable(struct bwifi_req *req);

int bwifi_mgmt_use_autoip(struct bwifi_req *req);
#endif

int bwifi_mgmt_dhcp_timer_init(BWIFI_INTF_TYPE_T iftype);

int bwifi_mgmt_dhcp_timer_deinit(BWIFI_INTF_TYPE_T iftype);

int bwifi_mgmt_dhcp_start(BWIFI_INTF_TYPE_T iftype, uint32_t time_ms);

int bwifi_mgmt_dhcp_stop(BWIFI_INTF_TYPE_T iftype);

void bwifi_mgmt_dhcp_timer_stop(BWIFI_INTF_TYPE_T iftype);
#endif /* LWIP_DHCP */

int bwifi_mgmt_lwip_get_netif(struct bwifi_req *req);

int bwifi_mgmt_lwip_netif_init(BWIFI_INTF_TYPE_T iftype);

void bwifi_mgmt_lwip_netif_deinit(BWIFI_INTF_TYPE_T iftype);

int bwifi_mgmt_lwip_init(void);

int bwifi_mgmt_lwip_deinit(void);

#endif /* __BWIFI_MGMT_LWIP_H */
