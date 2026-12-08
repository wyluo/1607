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

#include "bwifi_mgmt_i.h"
#include "bwifi_mgmt.h"
#if LWIP_SUPPORT
#include "lwip/etharp.h"
#endif

extern int lwip_netif_is_link_up(struct netif *netif);
extern int lwip_netif_is_up(struct netif *netif);
extern int lwip_netif_ip_addr_isany(struct netif *netif);
extern void lwip_netif_mac_addr_init(struct netif *netif, uint8_t *mac, int mac_len);

extern struct netif if_wifi;
extern struct netif if_wifi_ap;
extern struct netif if_wifi_p2p;

#if LWIP_SUPPORT

#if LWIP_DHCP
#ifdef WIFI_FAST_DHCP_RETRANSMIT
#define DHCP_FAST_RETRY_INTERVAL          50
#define DHCP_FAST_FINE_RETRY_INTERVAL     50
#endif
#endif

static inline bool bwifi_mgmt_dhcp_check_intf(BWIFI_INTF_TYPE_T iftype)
{
    bool valid = iftype == WIFI_IF_STATION;

#ifdef __P2P_MODE_SUPPORT__
    valid |= iftype == WIFI_IF_P2P;
#endif
#ifdef __STA_AUX_SUPPORT__
    valid |= iftype == WIFI_IF_STA_AUX;
#endif

    return valid;
}

bool bwifi_mgmt_use_static_ip(BWIFI_INTF_TYPE_T iftype)
{
    if (bwifi_mgmt_dhcp_check_intf(iftype))
        return BWIFI_LWIP_STATIC_IP(iftype).ip != IPADDR_ANY ? true : false;

    return false;
}

int bwifi_mgmt_chk_static_ip(struct bwifi_req *req)
{
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);
    bool *static_ip = req->out;

    *static_ip = bwifi_mgmt_use_static_ip(iftype);

    return BWIFI_R_OK;
}

int bwifi_mgmt_set_static_ip(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct ip_info *ip = in->argv[1];

    if (!bwifi_mgmt_dhcp_check_intf(iftype)) {
        TRACE(0, "%s invalid interface type %d\n", __func__, iftype);
        return BWIFI_R_INVALID_ARG;
    }

    if (STA_CHECK_INTF(iftype)) {
        if (BWIFI_STATUS(sta, iftype) != BWIFI_STATUS_IDLE) {
            TRACE(0, "%s error state:%d\n", __func__, BWIFI_STATUS(sta, iftype));
            return BWIFI_R_STATUS_ERROR;
        }
#ifdef __P2P_MODE_SUPPORT__
    } else {
        if (BWIFI_STATUS(p2p, WIFI_IF_P2P) >= BWIFI_P2P_STATUS_CONNECTED) {
            TRACE(0, "%s error state:%d\n", __func__, BWIFI_STATUS(p2p, WIFI_IF_P2P));
            return BWIFI_R_STATUS_ERROR;
        }
#endif
    }

    if (ip)
        memcpy(&BWIFI_LWIP_STATIC_IP(iftype), ip, sizeof(struct ip_info));
    else
        memset(&BWIFI_LWIP_STATIC_IP(iftype), 0, sizeof(struct ip_info));

    return BWIFI_R_OK;
}

int bwifi_mgmt_get_current_ip(struct bwifi_req *req)
{
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);
    struct ip_info *ip = req->out;
    bool got_ip = false;

    memset(ip, 0, sizeof(*ip));

    if (!bwifi_mgmt_dhcp_check_intf(iftype))
        return BWIFI_R_INVALID_ARG;

    if (STA_CHECK_INTF(iftype)) {
        if (BWIFI_STATUS(sta, iftype) >= BWIFI_STATUS_GOT_IP)
            got_ip = true;
#ifdef __P2P_MODE_SUPPORT__
    } else {
        if (BWIFI_STATUS(p2p, WIFI_IF_P2P) >= BWIFI_P2P_STATUS_GOT_IP)
            got_ip = true;
#endif
    }

    if (got_ip) {
        if (bwifi_mgmt_use_static_ip(iftype))
            memcpy(ip, &BWIFI_LWIP_STATIC_IP(iftype), sizeof(*ip));
        else
            memcpy(ip, &BWIFI_CUR_IP(sta, iftype), sizeof(*ip));
    }

    return BWIFI_R_OK;
}

#if LWIP_DHCP
#ifdef WIFI_FAST_DHCP_RETRANSMIT
static void bwifi_mgmt_dhcp_fine_timer_interval_set(u16_t timer_interval)
{
    if (timer_interval == 0 || timer_interval == g_dhcp_fine_timer_msecs)
        return;

    for (int i = 0; i < lwip_num_cyclic_timers; i++) {
        if (lwip_cyclic_timers[i].handler == dhcp_fine_tmr) {
            g_dhcp_fine_timer_msecs = timer_interval;
            tcpip_untimeout(lwip_cyclic_timer, LWIP_CONST_CAST(void *, &lwip_cyclic_timers[i]));
            tcpip_timeout(g_dhcp_fine_timer_msecs, lwip_cyclic_timer, LWIP_CONST_CAST(void *,
                          &lwip_cyclic_timers[i]));
            break;
        }
    }
}

static void bwifi_mgmt_dhcp_retry_interval_set(u16_t retry_interval)
{
    if (retry_interval != 0 && retry_interval != g_dhcp_retry_interval)
        g_dhcp_retry_interval = retry_interval;
}
#endif

static void dhcp_timer_handler(void *arg)
{
    BWIFI_SYSTEM_EVENT_T event = {0};

    TRACE(0, "getting ip timeout\n");
    event.event_id = EVENT_STAMODE_DHCP_TIMEOUT;

    bwifi_mgmt_send_event(&event);
}

#ifdef __P2P_MODE_SUPPORT__
static void p2p_dhcp_timer_handler(void *arg)
{
    BWIFI_SYSTEM_EVENT_T event = {0};

    TRACE(0, "P2P GC getting ip timeout\n");
    event.event_info.p2p_event.p2p_event_id = EVENT_P2P_DHCP_TIMEOUT;
    bwifi_mgmt_send_event(&event);
}
#endif

#ifdef __STA_AUX_SUPPORT__
static void sta_aux_dhcp_timer_handler(void *arg)
{
    BWIFI_SYSTEM_EVENT_T event = {0};

    TRACE(0, "Auxiliary station getting ip timeout\n");
    event.event_id = EVENT_STAMODE_DHCP_TIMEOUT;
    BWIFI_SYSTEM_EVENT_SET_AUX_FLAG(event.event_id);
    bwifi_mgmt_send_event(&event);
}
#endif

static int _bwifi_mgmt_dhcp_timer_init(BWIFI_INTF_TYPE_T iftype,
                                       osTimerFunc_t func, char *intf_name)
{
    osTimerId_t *timer_id = &BWIFI_LWIP_DHCP_TIMER_ID(iftype);

    if (*timer_id == NULL) {
        *timer_id = osTimerNew(func, osTimerOnce, NULL, NULL);
        if (*timer_id == NULL) {
            TRACE(0, "%s create dhcp timer fail\n", intf_name);
            return BWIFI_R_MEMORY_ERROR;
        }
    }

    return BWIFI_R_OK;
}

int bwifi_mgmt_dhcp_timer_init(BWIFI_INTF_TYPE_T iftype)
{
    if (!bwifi_mgmt_dhcp_check_intf(iftype))
        return BWIFI_R_INVALID_ARG;

    if (iftype == WIFI_IF_STATION)
        return _bwifi_mgmt_dhcp_timer_init(iftype, dhcp_timer_handler, "STA");
#ifdef __P2P_MODE_SUPPORT__
    else if (iftype == WIFI_IF_P2P)
        return _bwifi_mgmt_dhcp_timer_init(iftype, p2p_dhcp_timer_handler, "P2P");
#endif
#ifdef __STA_AUX_SUPPORT__
    else if (iftype == WIFI_IF_STA_AUX)
        return _bwifi_mgmt_dhcp_timer_init(iftype, sta_aux_dhcp_timer_handler, "Auxiliary station");
#endif

    return BWIFI_R_OK;
}

int bwifi_mgmt_dhcp_timer_deinit(BWIFI_INTF_TYPE_T iftype)
{
    osTimerId_t *timer_id = NULL;

    if (!bwifi_mgmt_dhcp_check_intf(iftype))
        return BWIFI_R_INVALID_ARG;

    timer_id = &BWIFI_LWIP_DHCP_TIMER_ID(iftype);
    if (*timer_id) {
        osTimerStop(*timer_id);
        osTimerDelete(*timer_id);
        *timer_id = NULL;
    }

    return BWIFI_R_OK;
}

void bwifi_mgmt_dhcp_timer_start(BWIFI_INTF_TYPE_T iftype, uint32_t time_ms)
{
    osTimerId_t timer_id = NULL;

    if (!bwifi_mgmt_dhcp_check_intf(iftype))
        return;

    timer_id = BWIFI_LWIP_DHCP_TIMER_ID(iftype);
    if (timer_id) {
        osTimerStop(timer_id);
        osTimerStart(timer_id, time_ms);
    }

#ifdef WIFI_FAST_DHCP_RETRANSMIT
    /* Enable DHCP fast retransmission to speed up the DHCP process */
    bwifi_mgmt_dhcp_fine_timer_interval_set(DHCP_FAST_FINE_RETRY_INTERVAL);
    bwifi_mgmt_dhcp_retry_interval_set(DHCP_FAST_RETRY_INTERVAL);
#endif
}

void bwifi_mgmt_dhcp_timer_stop(BWIFI_INTF_TYPE_T iftype)
{
    osTimerId_t timer_id = NULL;

    if (!bwifi_mgmt_dhcp_check_intf(iftype))
        return;

    timer_id = BWIFI_LWIP_DHCP_TIMER_ID(iftype);
    if (timer_id && osTimerIsRunning(timer_id))
        osTimerStop(timer_id);

#ifdef WIFI_FAST_DHCP_RETRANSMIT
    /* Recover DHCP retransmission configuration */
    bwifi_mgmt_dhcp_fine_timer_interval_set(DHCP_FINE_TIMER_MSECS);
    bwifi_mgmt_dhcp_retry_interval_set(DHCP_RETRY_INTERVAL);
#endif
}

int bwifi_mgmt_dhcp_start(BWIFI_INTF_TYPE_T iftype, uint32_t time_ms)
{
    osTimerId_t timer_id = NULL;
    struct netif *netif = NULL;

    if (!bwifi_mgmt_dhcp_check_intf(iftype))
        return BWIFI_R_INVALID_ARG;

    timer_id = BWIFI_LWIP_DHCP_TIMER_ID(iftype);
    netif = BWIFI_LWIP_NETIF(iftype);

#ifdef WIFI_FAST_DHCP_RETRANSMIT
    /* Enable DHCP fast retransmission to speed up the DHCP process */
    bwifi_mgmt_dhcp_fine_timer_interval_set(DHCP_FAST_FINE_RETRY_INTERVAL);
    bwifi_mgmt_dhcp_retry_interval_set(DHCP_FAST_RETRY_INTERVAL);
#endif

    if (!netif || !timer_id)
        return BWIFI_R_COMMON_FAIL;

    netifapi_dhcp_start(netif);
    osTimerStop(timer_id);
    osTimerStart(timer_id, time_ms);

    return BWIFI_R_OK;
}

int bwifi_mgmt_dhcp_stop(BWIFI_INTF_TYPE_T iftype)
{
    osTimerId_t timer_id = NULL;
    struct netif *netif = NULL;

    if (!bwifi_mgmt_dhcp_check_intf(iftype))
        return BWIFI_R_INVALID_ARG;

    timer_id = BWIFI_LWIP_DHCP_TIMER_ID(iftype);
    netif = BWIFI_LWIP_NETIF(iftype);

#ifdef WIFI_FAST_DHCP_RETRANSMIT
    /* Recover DHCP retransmission configuration */
    bwifi_mgmt_dhcp_fine_timer_interval_set(DHCP_FINE_TIMER_MSECS);
    bwifi_mgmt_dhcp_retry_interval_set(DHCP_RETRY_INTERVAL);
#endif

    if (!netif || !timer_id)
        return BWIFI_R_COMMON_FAIL;

    osTimerStop(timer_id);
    netifapi_dhcp_stop(netif);

    return BWIFI_R_OK;
}

#if LWIP_AUTOIP
int bwifi_mgmt_autoip_enable(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    uint8_t en = *((uint8_t *)in->argv[1]);

    bwifi_mgr.intf[iftype].lwip.autoip_enable = !!en;

    return BWIFI_R_OK;
}

int bwifi_mgmt_use_autoip(struct bwifi_req *req)
{
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)req->in);
    bool *en = req->out;

    *en = bwifi_mgr.intf[iftype].lwip.autoip_enable;
    return BWIFI_R_OK;
}
#endif
#endif /* LWIP_DHCP */

void bwifi_mgmt_net_link_status_change(BWIFI_INTF_TYPE_T iftype, NET_LINK_STATUS status)
{
    struct ip_info *ip = NULL;
    struct netif *netif = NULL;
    static NET_LINK_STATUS link_status[WIFI_IF_MAX] = {0};
    char *netif_name = NULL;
    bool use_static_ip = bwifi_mgmt_use_static_ip(iftype);

    if (iftype >= WIFI_IF_MAX) {
        TRACE(0, "%s invalid interface type %d\n", __func__, iftype);
        return;
    }

    /* If nothing changed, do not do anything */
    if (link_status[iftype] == status)
        return;

    link_status[iftype] = status;
    netif = BWIFI_LWIP_NETIF(iftype);

    switch (iftype) {
    case WIFI_IF_STATION:
        netif_name = "STA";
#ifdef __STA_AUX_SUPPORT__
        /* fall through */
    case WIFI_IF_STA_AUX:
        if (iftype == WIFI_IF_STA_AUX)
            netif_name = "STA_AUX";
#endif
        if (use_static_ip)
            ip = (status == LINK_DOWN) ?
                 &BWIFI_CUR_IP(sta, iftype) : &BWIFI_LWIP_STATIC_IP(iftype);
        else
            ip = &BWIFI_CUR_IP(sta, iftype);

        break;
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
        if (use_static_ip)
            ip = (status == LINK_DOWN) ?
                 &BWIFI_CUR_IP(p2p, WIFI_IF_P2P) : &BWIFI_LWIP_STATIC_IP(iftype);
        else
            ip = &BWIFI_CUR_IP(p2p, WIFI_IF_P2P);

        netif_name = "P2P";
        break;
#endif
#ifdef __AWARE_MODE_SUPPORT__
    case WIFI_IF_SOFTAP:
        netif_name = "NAN";
        break;
#endif
    default:
        TRACE(0, "%s invalid interface type %d\n", __func__, iftype);
        return;
    }

    if (netif == NULL)
        return;

    if (status == LINK_DOWN) {
        TRACE(0, "%s link down\n", netif_name);
        netifapi_netif_set_link_down(netif);

#if LWIP_DHCP
        if (!use_static_ip && lwip_netif_is_up(netif))
            bwifi_mgmt_dhcp_stop(iftype);
#endif

        /* Clear the IP address in case that dhcp_stop does not do it */
        netifapi_netif_set_addr(netif, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4);
        if (ip)
            memset(ip, 0, sizeof(struct ip_info));

#if LWIP_IPV6
        for (int i = 0; i < LWIP_IPV6_NUM_ADDRESSES; i++) {
            netif_ip6_addr_set(netif, i, (ip6_addr_t *)IP6_ADDR_ANY);
            netif_ip6_addr_set_state(netif, i, IP6_ADDR_INVALID);
        }
#endif
        for (int i = 0; i < DNS_MAX_SERVERS; i++)
            dns_setserver(i, IP4_ADDR_ANY);

        /* Put the netif down at last, to ensure that the DHCP release is sent out and
         * we can clear the ARP table and all the remains.
         */
        netifapi_netif_set_down(netif);

    } else {
        TRACE(0, "%s link up\n", netif_name);

#if LWIP_IPV6
#ifdef __AWARE_MODE_SUPPORT__
        if (netif == BWIFI_LWIP_NETIF(WIFI_IF_SOFTAP)) {
            /* NAN use linklocal address and the index of the linklocal ipv6 address is 0.
             * NAN bypasses the NDP so here set IP6_ADDR_PREFERRED.
             */
            netif_create_ip6_linklocal_address(netif, 1);
            netif_ip6_addr_set_state(netif, 0, IP6_ADDR_PREFERRED);
        } else
#endif
        {
            netif_create_ip6_linklocal_address(netif, 1);
            netif_ip6_addr_set_state(netif, LWIP_IPV6_NUM_ADDRESSES - 1, IP6_ADDR_TENTATIVE);
        }
#endif
        netifapi_netif_set_link_up(netif);
        netifapi_netif_set_up(netif);
        if (use_static_ip) {
            netifapi_netif_set_addr(netif, (const ip4_addr_t *)&ip->ip,
                                    (const ip4_addr_t *)&ip->netmask,
                                    (const ip4_addr_t *)&ip->gw);
            TRACE(0, "**ip = %s\n", TR_IPV4(ip->ip));
            TRACE(0, "**netmask = %s\n", TR_IPV4(ip->netmask));
            TRACE(0, "**gw = %s\n", TR_IPV4(ip->gw));

            if (STA_CHECK_INTF(iftype))
                bwifi_mgmt_change_status(iftype, BWIFI_STATUS_GOT_IP);
#ifdef __P2P_MODE_SUPPORT__
            else if (iftype == WIFI_IF_P2P)
                bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_GOT_IP);
#endif
        } else {
#if LWIP_DHCP
            bwifi_mgmt_dhcp_start(iftype, 30 * 1000);

            if (STA_CHECK_INTF(iftype))
                bwifi_mgmt_change_status(iftype, BWIFI_STATUS_DHCPING);
#ifdef __P2P_MODE_SUPPORT__
            else if (iftype == WIFI_IF_P2P)
                bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_DHCPING);
#endif
#endif
        }
    }
}

int bwifi_mgmt_net_link_status_change_req(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T *iftype = in->argv[0];
    NET_LINK_STATUS *status = in->argv[1];

    bwifi_mgmt_net_link_status_change(*iftype, *status);
    return BWIFI_R_OK;
}

#ifdef __AP_MODE__
int bwifi_mgmt_set_dhcpd_lan_config(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    u32 *ip = in->argv[1];
    u32 *mask = in->argv[2];
    u32 *start = in->argv[3];
    u32 *end = in->argv[4];

    if (iftype != WIFI_IF_SOFTAP && iftype != WIFI_IF_P2P) {
        TRACE(0, "%s invalid interface type %d\n", __func__, iftype);
        return BWIFI_R_INVALID_ARG;
    }
    /* TODO:: In the scenario where softap and p2p coexist,
     * softap and p2p may require separate dhcpd configurations,
     * but currently they share ONE.
     */
    dhcpd_lan_config(*ip, *mask, *start, *end);
    return BWIFI_R_OK;
}

int bwifi_mgmt_get_client_ip(struct bwifi_req *req)
{
    struct bwifi_args *in = req->in;
    BWIFI_INTF_TYPE_T iftype = *((BWIFI_INTF_TYPE_T *)in->argv[0]);
    struct bwifi_mac_addr *mac = in->argv[1];
    in_addr_t *ip = req->out;
    struct dhcpOfferedAddr *lease = NULL;

    if (ip == NULL || iftype >= WIFI_IF_MAX)
        return BWIFI_R_INVALID_ARG;

    lease = DHCPD_FindLeaseByChaddr(mac->mac);
    if (!lease) {
        TRACE(0, "%s fail", __func__);
        return BWIFI_R_COMMON_FAIL;
    }

    memcpy(ip, &(lease->yiaddr.s_addr), sizeof(in_addr_t));

    return BWIFI_R_OK;
}

static inline bool bwifi_mgmt_dhcpd_check_intf(BWIFI_INTF_TYPE_T iftype)
{
    bool valid = iftype == WIFI_IF_SOFTAP;

#ifdef __P2P_MODE_SUPPORT__
    valid |= iftype == WIFI_IF_P2P;
#endif

    return valid;
}

int bwifi_mgmt_dhcpd_start(BWIFI_INTF_TYPE_T iftype)
{
    if (!bwifi_mgmt_dhcpd_check_intf(iftype))
        return BWIFI_R_INVALID_ARG;

    if (dhcpd_daemon_start(BWIFI_LWIP_NETIF(iftype)) != 0)
        return BWIFI_R_COMMON_FAIL;

    netifapi_netif_set_default(BWIFI_LWIP_NETIF(iftype));

    return BWIFI_R_OK;
}

int bwifi_mgmt_dhcpd_stop(BWIFI_INTF_TYPE_T iftype)
{
    if (!bwifi_mgmt_dhcpd_check_intf(iftype))
        return BWIFI_R_INVALID_ARG;

    if (dhcpd_daemon_stop(BWIFI_LWIP_NETIF(iftype)) != 0)
        return BWIFI_R_COMMON_FAIL;

    if (BWIFI_LWIP_NETIF(WIFI_IF_STATION))
        netifapi_netif_set_default(BWIFI_LWIP_NETIF(WIFI_IF_STATION));

    return BWIFI_R_OK;
}
#endif /* __AP_MODE__ */

int bwifi_mgmt_net_intf_status_change(struct bwifi_req *req)
{
    struct netif *netif = req->in;
    BWIFI_INTF_TYPE_T iftype = WIFI_IF_MAX;

    if (!lwip_netif_is_link_up(netif) || !lwip_netif_is_up(netif))
        return BWIFI_R_OK;

    if (netif == BWIFI_LWIP_NETIF(WIFI_IF_STATION))
        iftype = WIFI_IF_STATION;
#ifdef __P2P_MODE_SUPPORT__
    else if (netif == BWIFI_LWIP_NETIF(WIFI_IF_P2P))
        iftype = WIFI_IF_P2P;
#endif
#ifdef __STA_AUX_SUPPORT__
    else if (netif == BWIFI_LWIP_NETIF(WIFI_IF_STA_AUX))
        iftype = WIFI_IF_STA_AUX;
#endif

    if (lwip_netif_ip_addr_isany(netif)) {
        if (STA_CHECK_INTF(iftype)) {
            if (BWIFI_STATUS(sta, iftype) >= BWIFI_STATUS_GOT_IP) {
                dns_setserver(0, IP4_ADDR_ANY);
                memset(&BWIFI_CUR_IP(sta, iftype), 0, sizeof(struct ip_info));
                bwifi_mgmt_dhcp_timer_start(iftype, 30 * 1000);
                bwifi_mgmt_change_status(iftype, BWIFI_STATUS_DHCPING);
            }
#ifdef __P2P_MODE_SUPPORT__
        } else if (iftype == WIFI_IF_P2P) {
            if (BWIFI_STATUS(p2p, WIFI_IF_P2P) >= BWIFI_P2P_STATUS_GOT_IP) {
                dns_setserver(0, IP4_ADDR_ANY);
                memset(&BWIFI_CUR_IP(p2p, WIFI_IF_P2P), 0, sizeof(struct ip_info));
                bwifi_mgmt_dhcp_timer_start(WIFI_IF_P2P, 30 * 1000);
                bwifi_mgmt_p2p_change_status(BWIFI_P2P_STATUS_DHCPING);
            }
#endif
        }
    } else {
        BWIFI_SYSTEM_EVENT_T event = {0};

        if (STA_CHECK_INTF(iftype)) {
            event.event_id = EVENT_STAMODE_GOT_IP;
#ifdef __STA_AUX_SUPPORT__
            if (iftype == WIFI_IF_STA_AUX)
                BWIFI_SYSTEM_EVENT_SET_AUX_FLAG(event.event_id);
#endif
            event.event_info.got_ip.ip = ((ip4_addr_t *)&netif->ip_addr)->addr;
            event.event_info.got_ip.gw = ((ip4_addr_t *)&netif->gw)->addr;
            event.event_info.got_ip.mask = ((ip4_addr_t *)&netif->netmask)->addr;
            if (memcmp((ip4_addr_t *)&netif->ip_addr, (ip4_addr_t *)&BWIFI_CUR_IP(sta, iftype).ip, 4))
                bwifi_mgmt_send_event(&event);
#ifdef __P2P_MODE_SUPPORT__
        } else if ((iftype == WIFI_IF_P2P) && bwifi_mgmt_p2p_get_p2p_role() == BWIFI_P2P_GC_ID) {
            BWIFI_EVENT_P2P_T *p2p_event = &event.event_info.p2p_event;

            event.event_id = EVENT_P2PMODE_EVENT;
            p2p_event->p2p_event_id = EVENT_P2P_GOTIP;
            p2p_event->p2p_event.got_ip.ip = ((ip4_addr_t *)&netif->ip_addr)->addr;
            p2p_event->p2p_event.got_ip.gw = ((ip4_addr_t *)&netif->gw)->addr;
            p2p_event->p2p_event.got_ip.mask = ((ip4_addr_t *)&netif->netmask)->addr;
            if (memcmp((ip4_addr_t *)&netif->ip_addr, (ip4_addr_t *)&BWIFI_CUR_IP(p2p, WIFI_IF_P2P).ip, 4))
                bwifi_mgmt_send_event(&event);
#endif
        }
#ifdef __STA_AUX_SUPPORT__
#if LWIP_SUPPORT
        /*
         * etharp_gratuitous: Broadcasts a gratuitous ARP to update peer ARP caches.
         * Enable this for dual-station roaming to reduce ARP-reply latency after
         * the auxiliary station associates with a new AP.
         */
        etharp_gratuitous(netif);
#endif
#endif
    }

    return BWIFI_R_OK;
}

/** ATTENTION: called by tcp/ip thread */
static void net_intf_status_change_cb(struct netif *netif)
{
    int ret;

    /*
     * During disconnection, the upper-layer-initiated disconnect CFM arrives earlier than
     * the disconnection indication message. Due to system-scheduling effects, however,
     * the indication message is processed first. The net_if_down() is
     * then enqueued into the worker thread, while the worker thread is already
     * executing the disconnect procedure. This results in a task stall.
     */
    if (!lwip_netif_is_link_up(netif) || !lwip_netif_is_up(netif))
        return;

    ret = bwifi_mgmt_send_nonblock(BWIFI_REQ_IP, BWIFI_REQ_IP_INTF_STATUS_CHG, netif);
    if (ret)
        TRACE(0, "%s failure to send req, ret: %d", __func__, ret);
}
#endif /* LWIP_SUPPORT */

static struct netif *_bwifi_mgmt_lwip_get_netif(BWIFI_INTF_TYPE_T iftype)
{
#if defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG)
    if (iftype == WIFI_IF_STATION) {
        return &if_wifi;
    } else if (iftype == WIFI_IF_SOFTAP) {
#if defined(SOFTAP_USE_STA_MAC)
        return &if_wifi;
#else
        return &if_wifi_ap;
#endif
#ifdef __P2P_MODE_SUPPORT__
    } else if (iftype == WIFI_IF_P2P) {
        return &if_wifi_p2p;
#endif
#ifdef __STA_AUX_SUPPORT__
    } else if (iftype == WIFI_IF_STA_AUX) {
        return &if_wifi_p2p;
#endif
    }
#else
    struct get_net_if cmd = {0};

    cmd.hdr.cmd_id = GET_NET_IF | VENDOR_CMD_GET_INFO;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.type = iftype;
    cmd.net_if = NULL;

    bwifi_mgmt_ext_vendor_cmd(&cmd.hdr);

    return cmd.net_if;
#endif
    return NULL;
}

int bwifi_mgmt_lwip_get_netif(struct bwifi_req *req)
{
    BWIFI_INTF_TYPE_T *iftype = req->in;
    struct netif **netif = req->out;

    *netif = _bwifi_mgmt_lwip_get_netif(*iftype);

    return BWIFI_R_OK;
}

static bool bwifi_mgmt_lwip_init_check_intf(BWIFI_INTF_TYPE_T iftype)
{
    switch (iftype) {
    case WIFI_IF_STATION:
#if defined(__AP_MODE__) || defined(__AWARE_MODE_SUPPORT__)
    case WIFI_IF_SOFTAP:
#endif
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
#endif
#ifdef __STA_AUX_SUPPORT__
    case WIFI_IF_STA_AUX:
#endif
        return true;

    default:
        TRACE(0, "%s invalid interface type\n", __func__);
        return false;
    }
}

#if defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG)
extern err_t ethernetif_init(struct netif *netif);
#endif
int bwifi_mgmt_lwip_netif_init(BWIFI_INTF_TYPE_T iftype)
{
#if defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG)
    static uint8_t addr[ETH_ALEN];
#endif
    struct netif **netif_ptr = NULL;

    if (!bwifi_mgmt_lwip_init_check_intf(iftype))
        return BWIFI_R_INVALID_ARG;

    netif_ptr = &BWIFI_LWIP_NETIF(iftype);

#if defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG)
    if (*netif_ptr)
        netifapi_netif_remove(*netif_ptr);
#endif

    *netif_ptr = _bwifi_mgmt_lwip_get_netif(iftype);
    if (*netif_ptr == NULL) {
        TRACE(0, "%s get netif failed\n", __func__);
        return BWIFI_R_INIT_FAIL;
    }

#if defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG)
    bwifi_mgmt_get_dev_mac(iftype, addr);
    lwip_netif_mac_addr_init(*netif_ptr, addr, ETH_ALEN);

    if (netifapi_netif_add(*netif_ptr, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4,
                           NULL, ethernetif_init, tcpip_input) != 0) {
        TRACE(0, "netif add interface failed, type:%d\n", iftype);
        return BWIFI_R_INIT_FAIL;
    }
#endif

#if LWIP_SUPPORT
    if (iftype == WIFI_IF_STATION)
        netifapi_netif_set_default(*netif_ptr);

    if (iftype != WIFI_IF_SOFTAP)
        netif_set_status_callback(*netif_ptr, net_intf_status_change_cb);
#endif

    if (iftype == WIFI_IF_STATION) {
#if LWIP_IPV6
#if LWIP_IPV6_AUTOCONFIG
        netif_set_ip6_autoconfig_enabled(*netif_ptr, 1);
#endif
#if LWIP_IPV6_DHCP6
        dhcp6_enable_stateless(*netif_ptr);
#endif
#endif
    }

    return BWIFI_R_OK;
}

void bwifi_mgmt_lwip_netif_deinit(BWIFI_INTF_TYPE_T iftype)
{
    struct netif **netif_ptr = NULL;

    if (!bwifi_mgmt_lwip_init_check_intf(iftype))
        return;

    netif_ptr = &BWIFI_LWIP_NETIF(iftype);

    if (iftype == WIFI_IF_STATION && *netif_ptr) {
#if LWIP_SUPPORT
#if LWIP_DHCP
        netifapi_netif_common(*netif_ptr, dhcp_cleanup, NULL);
#endif

#if LWIP_IPV6_DHCP6
        netifapi_netif_common(*netif_ptr, dhcp6_cleanup, NULL);
#endif
#endif
    }

    if (*netif_ptr) {
#if defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG)
        netifapi_netif_remove(*netif_ptr);
#else
        netifapi_netif_set_addr(*netif_ptr, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4);
#endif
        *netif_ptr = NULL;
    }
}

static void bwifi_mgmt_lwip_cyclic_timer_enable(void)
{
    for (int i = (LWIP_TCP ? 1 : 0); i < lwip_num_cyclic_timers; i++) {
        tcpip_timeout(lwip_cyclic_timers[i].interval_ms, lwip_cyclic_timer,
                      LWIP_CONST_CAST(void *, &lwip_cyclic_timers[i]));
    }
}

static void bwifi_mgmt_lwip_cyclic_timer_disable(void)
{
    for (int i = (LWIP_TCP ? 1 : 0); i < lwip_num_cyclic_timers; i++)
        tcpip_untimeout(lwip_cyclic_timer, LWIP_CONST_CAST(void *, &lwip_cyclic_timers[i]));
}

int bwifi_mgmt_lwip_init(void)
{
    static bool tcpip_inited = false;

    if (tcpip_inited) {
        /* Only enable lwip cyclic timer after tcpip init done,
         * because tcpip_init will call sys_timeouts_init as well.
         */
        bwifi_mgmt_lwip_cyclic_timer_enable();
    }

#if defined(SDIO_WIFI_HOST) || (WIFI_HOST_RPMSG)
    if (!tcpip_inited) {
        tcpip_init(NULL, NULL);
        tcpip_inited = true;
    }
#else
    tcpip_inited = true;
#endif

    return bwifi_mgmt_lwip_netif_init(WIFI_IF_STATION);
}

int bwifi_mgmt_lwip_deinit(void)
{
    bwifi_mgmt_lwip_netif_deinit(WIFI_IF_STATION);

    bwifi_mgmt_lwip_cyclic_timer_disable();

    return BWIFI_R_OK;
}
