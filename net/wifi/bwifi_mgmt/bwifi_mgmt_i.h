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

#ifndef __BWIFI_MGMT_I_H
#define __BWIFI_MGMT_I_H

#include "bwifi_common.h"
#include "bwifi_hal.h"
#ifdef __P2P_MODE_SUPPORT__
#include "bwifi_mgmt_p2p.h"
#endif
#if LWIP_ETHERNETIF
#include "bwifi_mgmt_lwip.h"
#endif
#include "net_list.h"
#include "net_link_mgr.h"

/*************************************************************
 * Global variable declaration
 *************************************************************/

extern struct bwifi_mgr_ctxt bwifi_mgr;

/*************************************************************
 * Macro
 *************************************************************/

/* Interface current status */
#define BWIFI_STATUS(ifname, iftype)            (bwifi_mgr.intf[iftype].ifname.current_status)

/* Interface prev status */
#define BWIFI_PREV_STATUS(ifname, iftype)       (bwifi_mgr.intf[iftype].ifname.prev_status)

/* Interface connecting state, only STA */
#define BWIFI_CONN_STATE(ifname, iftype)        (bwifi_mgr.intf[iftype].ifname.connecting_state)

/* Interface current channel */
#define BWIFI_CUR_CHAN(ifname, iftype)          (bwifi_mgr.intf[iftype].ifname.current_ch)

/* Interface current IP */
#define BWIFI_CUR_IP(ifname, iftype)            (bwifi_mgr.intf[iftype].ifname.current_ip)

/* Interface low power */
#define BWIFI_BC_FILTER_CFG(iftype)             (bwifi_mgr.intf[iftype].sta.lp_cfg.bcast_filter)
#define BWIFI_ARP_OFFLOAD_CFG(iftype)           (bwifi_mgr.intf[iftype].sta.lp_cfg.arp_offload)
#define BWIFI_ARP_KEEP_ALIVE_CFG(iftype)        (bwifi_mgr.intf[iftype].sta.lp_cfg.arp_keep_alive)
#define BWIFI_PS_CFG(iftype)                    (bwifi_mgr.intf[iftype].ps_cfg)

/*************************************************************
 * Internal struct of BWIFI management
 *************************************************************/

/**
 * struct bwifi_intf_low_power_cfg - Interface low-power config
 * All switches: 0 - disable, 1 - enable, 0xFF - unset.
 *
 * @bcast_filter: Broadcast filter.
 * @arp_offload: ARP offload (0xFF also enabled with __WIFI_SLEEP_ENABLE__).
 * @arp_keep_alive: ARP keep-alive.
 */
struct bwifi_intf_low_power_cfg {
    uint8_t bcast_filter;
    uint8_t arp_offload;
    uint8_t arp_keep_alive;
};

/**
 * struct bwifi_intf_ctxt - Per-interface context of the manager,
 * indexed by interface type (WIFI_IF_*), one entry per interface.
 *
 * @sta: Station state, used for both the main (WIFI_IF_STATION) and the
 * auxiliary (WIFI_IF_STA_AUX) station interfaces
 * @ap: SoftAP state (WIFI_IF_SOFTAP)
 * @p2p: P2P state (WIFI_IF_P2P)
 * @ps_cfg: PS setting of the interface
 * @lwip: LWIP-related state of the interface (netif pointer, static IP
 * configuration, DHCP timer and AUTOIP setting)
 *
 * The station block contains the following fields:
 * - prev_status: Previous status
 * - current_status: Current status
 * - connecting_state: Intermediate connecting state
 * - current_ch: Current working channel
 * - current_ip: Current IP configuration
 * - lp_cfg: Low-power config, see bwifi_intf_low_power_cfg
 *
 * The SoftAP block only carries the current status, while the P2P block
 * additionally tracks the current channel and IP configuration.
 */
struct bwifi_intf_ctxt {
    union {
        struct {
            BWIFI_STATUS_T prev_status;
            BWIFI_STATUS_T current_status;
            BWIFI_CONNECT_INTER_STATE connecting_state;
            uint8_t current_ch;
            struct ip_info current_ip;
            struct bwifi_intf_low_power_cfg lp_cfg;
        } sta;
        struct {
            BWIFI_SOFTAP_STATUS_T current_status;
        } ap;
#ifdef __P2P_MODE_SUPPORT__
        struct {
            BWIFI_P2P_STATUS_T current_status;
            uint8_t current_ch;
            struct ip_info current_ip;
        } p2p;
#endif
    };
    uint8_t ps_cfg;
#if LWIP_ETHERNETIF
    struct bwifi_mgmt_lwip lwip;
#endif
};

/**
 * struct bwifi_mgr_ctxt - BWIFI manager context
 *
 * @inited: Wi-Fi initialized state
 * @terminate: Running status of the BWIFI management thread
 * @pending_reqs: List of requests waiting for events
 * @thread_id: Thread ID of the BWIFI management thread
 * @link_mgr: Common link manager to monitor the link status
 * @queue: BWIFI request queue
 * @intf: Per-interface status, indexed by WIFI_IF_* (WIFI_IF_MAX)
 */
struct bwifi_mgr_ctxt {
    bool inited;
    bool terminate;
    struct dlist pending_reqs;
    osThreadId_t thread_id;
    struct net_link_mgr link_mgr;
    osMessageQueueId_t queue;
    struct bwifi_intf_ctxt intf[WIFI_IF_MAX];
};

/*************************************************************
 * Internal API of BWIFI management
 *************************************************************/

int bwifi_mgmt_set_ps_cfg(BWIFI_INTF_TYPE_T iftype, uint8_t ps);

void bwifi_mgmt_change_status(BWIFI_INTF_TYPE_T iftype, BWIFI_STATUS_T new_status);

int bwifi_mgmt_ext_vendor_cmd(struct ext_vendor_cmd_info_hdr *hdr);

int bwifi_mgmt_get_dev_mac(BWIFI_INTF_TYPE_T iftype, uint8_t *addr);

void bwifi_mgmt_req_handler(struct bwifi_req *req);

void bwifi_mgmt_process_pending_req(struct bwifi_event *event);

#endif /* __BWIFI_MGMT_I_H */
