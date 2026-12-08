/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#include "bwifi_lwip.h"
#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
#include "lwip/etharp.h"
#endif
#include "bwifi_interface.h"
#include "bwifi_interface_v1_i.h"
#include "wifi_mac_ind.h"
#ifdef __P2P_MODE_SUPPORT__
#include "bwifi_p2p_interface.h"
#endif
#include "net_debug.h"

extern struct netif if_wifi;
extern struct netif if_wifi_ap;

static struct netif *p_netif = NULL;
#ifdef __AP_MODE__
static struct netif *p_netif_ap = NULL;
#endif
#ifdef __P2P_MODE_SUPPORT__
static struct netif *p_netif_p2p = NULL;
#endif

extern int lwip_netif_is_link_up(struct netif *netif);
extern int lwip_netif_is_up(struct netif *netif);
extern int lwip_netif_ip_addr_isany(struct netif *netif);
extern void lwip_netif_mac_addr_init(struct netif *netif, uint8_t *mac, int mac_len);

#if LWIP_SUPPORT

extern struct ip_info _sta_current_ip;
#ifdef __P2P_MODE_SUPPORT__
extern struct ip_info _p2p_current_ip;
#endif

static struct ip_info _sta_static_ip = {0};
#ifdef __P2P_MODE_SUPPORT__
static struct ip_info _p2p_static_ip = {0};
#endif

#if LWIP_DHCP
static osTimerId _sta_dhcp_timer_id = NULL;
#ifdef __P2P_MODE_SUPPORT__
static osTimerId _p2p_dhcp_timer_id = NULL;
#endif

#ifdef WIFI_FAST_DHCP_RETRANSMIT
#define DHCP_FAST_RETRY_INTERVAL          50
#define DHCP_FAST_FINE_RETRY_INTERVAL     50
#endif

#if LWIP_AUTOIP
static bool      _autoip_enable = false;
#endif /* LWIP_AUTOIP */
#endif /* LWIP_DHCP */

bool bwifi_use_static_ip(BWIFI_INTF_TYPE_T type)
{
    if (type == WIFI_IF_STATION) {
        return _sta_static_ip.ip != IPADDR_ANY ? true : false;
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        return _p2p_static_ip.ip != IPADDR_ANY ? true : false;
#endif
    } else {
        return false;
    }
}

int bwifi_set_static_ip(BWIFI_INTF_TYPE_T type, struct ip_info *ip)
{
    switch (type) {
    case WIFI_IF_STATION:
        if (bwifi_get_current_status() != BWIFI_STATUS_IDLE) {
            TRACE(0, "%s error state:%d\n", __func__, bwifi_get_current_status());
            return BWIFI_R_STATUS_ERROR;
        }
        if (ip) {
            memcpy(&_sta_static_ip, ip, sizeof(struct ip_info));
        } else {
            memset(&_sta_static_ip, 0, sizeof(struct ip_info));
        }
        break;
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
        if (bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_CONNECTED) {
            TRACE(0, "%s error state:%d\n", __func__, bwifi_p2p_get_current_status());
            return BWIFI_R_STATUS_ERROR;
        }
        if (ip) {
            memcpy(&_p2p_static_ip, ip, sizeof(struct ip_info));
        } else {
            memset(&_p2p_static_ip, 0, sizeof(struct ip_info));
        }
        break;
#endif
    default:
        TRACE(0, "%s invalid interface type %d\n", __func__, type);
        return BWIFI_R_INVALID_ARG;
    }

    return BWIFI_R_OK;
}

int bwifi_get_current_ip(BWIFI_INTF_TYPE_T type, struct ip_info *ip)
{
    if (ip == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (type == WIFI_IF_STATION) {
        if (bwifi_get_current_status() >= BWIFI_STATUS_GOT_IP) {
            if (bwifi_use_static_ip(type)) {
                memcpy(ip, &_sta_static_ip, sizeof(_sta_static_ip));
            } else {
                memcpy(ip, &_sta_current_ip, sizeof(_sta_current_ip));
            }
        }
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        if (bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_GOT_IP) {
            if (bwifi_use_static_ip(type)) {
                memcpy(ip, &_p2p_static_ip, sizeof(_p2p_static_ip));
            } else {
                memcpy(ip, &_p2p_current_ip, sizeof(_p2p_current_ip));
            }
        }
#endif
    } else {
        return BWIFI_R_INVALID_ARG;
    }

    return BWIFI_R_OK;
}

int bwifi_get_client_ip(BWIFI_INTF_TYPE_T type, struct bwifi_mac_addr mac, in_addr_t *ip)
{
    struct dhcpOfferedAddr *lease = 0;

    if (ip == NULL) {
        return BWIFI_R_INVALID_ARG;
    }

    if (type == WIFI_IF_STATION
#ifndef __AP_MODE__
        || type == WIFI_IF_SOFTAP
#endif
#ifndef __P2P_MODE_SUPPORT__
        || type == WIFI_IF_P2P
#endif
    )
        return BWIFI_R_INVALID_ARG;

    if ((lease = DHCPD_FindLeaseByChaddr(mac.mac)) != NULL) {
        memcpy(ip, &(lease->yiaddr.s_addr), sizeof(in_addr_t));
    }

    return BWIFI_R_OK;
}

#if LWIP_DHCP
static void dhcp_timer_handler(void const *arg)
{
    BWIFI_SYSTEM_EVENT_T event;

    TRACE(0, "getting ip timeout\n");
    event.event_id = EVENT_STAMODE_DHCP_TIMEOUT;
    bwifi_send_event(&event);
}
osTimerDef(dhcp_timer, dhcp_timer_handler);

#ifdef __P2P_MODE_SUPPORT__
static void p2p_dhcp_timer_handler(void const *arg)
{
    BWIFI_SYSTEM_EVENT_T event;

    TRACE(0, "P2P GC getting ip timeout\n");
    event.event_info.p2p_event.p2p_event_id = EVENT_P2P_DHCP_TIMEOUT;
    bwifi_p2p_event_handle(&(event.event_info.p2p_event));
}
osTimerDef(p2p_dhcp_timer, p2p_dhcp_timer_handler);
#endif

int bwifi_dhcp_timer_init(BWIFI_INTF_TYPE_T type)
{
    switch (type) {
    case WIFI_IF_STATION:
        if (_sta_dhcp_timer_id == NULL) {
            _sta_dhcp_timer_id = osTimerCreate(osTimer(dhcp_timer), osTimerOnce, NULL);
            if (_sta_dhcp_timer_id == NULL) {
                TRACE(0, "STA create dhcp timer fail\n");
                return BWIFI_R_MEMORY_ERROR;
            }
        }
        break;
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
        if (_p2p_dhcp_timer_id == NULL) {
            _p2p_dhcp_timer_id = osTimerCreate(osTimer(p2p_dhcp_timer), osTimerOnce, NULL);
            if (_p2p_dhcp_timer_id == NULL) {
                TRACE(0, "P2P create dhcp timer fail\n");
                return BWIFI_R_MEMORY_ERROR;
            }
        }
        break;
#endif
    default:
        return BWIFI_R_INVALID_ARG;
    }

    return BWIFI_R_OK;
}

int bwifi_dhcp_timer_deinit(BWIFI_INTF_TYPE_T type)
{
    osTimerId *timer_id = NULL;

    if (type == WIFI_IF_STATION) {
        timer_id = &_sta_dhcp_timer_id;
    }
#ifdef __P2P_MODE_SUPPORT__
    else if (type == WIFI_IF_P2P) {
        timer_id = &_p2p_dhcp_timer_id;
    }
#endif
    else {
        return BWIFI_R_INVALID_ARG;
    }

    if (*timer_id) {
        osTimerStop(*timer_id);
        osTimerDelete(*timer_id);
        *timer_id = NULL;
    }

    return BWIFI_R_OK;
}

void bwifi_dhcp_timer_start(BWIFI_INTF_TYPE_T type, uint32_t time_ms)
{
    osTimerId timer_id = NULL;

    if (type == WIFI_IF_STATION) {
        timer_id = _sta_dhcp_timer_id;
    }
#ifdef __P2P_MODE_SUPPORT__
    else if (type == WIFI_IF_P2P) {
        timer_id = _p2p_dhcp_timer_id;
    }
#endif
    else {
        return;
    }

    if (timer_id) {
        osTimerStop(timer_id);
        osTimerStart(timer_id, time_ms);
    }

#ifdef WIFI_FAST_DHCP_RETRANSMIT
    /* enable dhcp fast retransmission to speed up dhcp process */
    bwifi_dhcp_fine_timer_interval_set(DHCP_FAST_FINE_RETRY_INTERVAL);
    bwifi_dhcp_retry_interval_set(DHCP_FAST_RETRY_INTERVAL);
#endif
}

void bwifi_dhcp_timer_stop(BWIFI_INTF_TYPE_T type)
{
    osTimerId timer_id = NULL;

    if (type == WIFI_IF_STATION) {
        timer_id = _sta_dhcp_timer_id;
    }
#ifdef __P2P_MODE_SUPPORT__
    else if (type == WIFI_IF_P2P) {
        timer_id = _p2p_dhcp_timer_id;
    }
#endif
    else {
        return;
    }

    if (timer_id && osTimerIsRunning(timer_id)) {
        osTimerStop(timer_id);
    }

#ifdef WIFI_FAST_DHCP_RETRANSMIT
    /* recover dhcp retransmission config */
    bwifi_dhcp_fine_timer_interval_set(DHCP_FINE_TIMER_MSECS);
    bwifi_dhcp_retry_interval_set(DHCP_RETRY_INTERVAL);
#endif
}

int bwifi_dhcp_start(BWIFI_INTF_TYPE_T type, uint32_t time_ms)
{
    osTimerId timer_id = NULL;
    struct netif *netif = NULL;

    if (type == WIFI_IF_STATION) {
        netif = p_netif;
        timer_id = _sta_dhcp_timer_id;
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        netif = p_netif_p2p;
        timer_id = _p2p_dhcp_timer_id;
#endif
    } else {
        return BWIFI_R_INVALID_ARG;
    }

#ifdef WIFI_FAST_DHCP_RETRANSMIT
    /* enable dhcp fast retransmission to speed up dhcp process */
    bwifi_dhcp_fine_timer_interval_set(DHCP_FAST_FINE_RETRY_INTERVAL);
    bwifi_dhcp_retry_interval_set(DHCP_FAST_RETRY_INTERVAL);
#endif

    if (!netif || !timer_id) {
        return BWIFI_R_COMMON_FAIL;
    }

    netifapi_dhcp_start(netif);
    osTimerStop(timer_id);
    osTimerStart(timer_id, time_ms);

    return BWIFI_R_OK;
}

int bwifi_dhcp_stop(BWIFI_INTF_TYPE_T type)
{
    osTimerId timer_id = NULL;
    struct netif *netif = NULL;

    if (type == WIFI_IF_STATION) {
        netif = p_netif;
        timer_id = _sta_dhcp_timer_id;
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        netif = p_netif_p2p;
        timer_id = _p2p_dhcp_timer_id;
#endif
    } else {
        return BWIFI_R_INVALID_ARG;
    }

#ifdef WIFI_FAST_DHCP_RETRANSMIT
    /* recover dhcp retransmission config */
    bwifi_dhcp_fine_timer_interval_set(DHCP_FINE_TIMER_MSECS);
    bwifi_dhcp_retry_interval_set(DHCP_RETRY_INTERVAL);
#endif

    if (!netif || !timer_id) {
        return BWIFI_R_COMMON_FAIL;
    }

    osTimerStop(timer_id);
    netifapi_dhcp_stop(netif);

    return BWIFI_R_OK;
}

#if LWIP_AUTOIP
void bwifi_autoip_enable(uint8_t en)
{
    _autoip_enable = en ? true : false;
}

bool bwifi_use_autoip(void)
{
    return _autoip_enable;
}
#endif

void bwifi_dhcp_fine_timer_interval_set(u16_t timer_interval)
{
    if (timer_interval == 0 || timer_interval == g_dhcp_fine_timer_msecs) {
        return;
    }

    for (int i = 0; i < lwip_num_cyclic_timers; i++) {
        if (lwip_cyclic_timers[i].handler == dhcp_fine_tmr) {
            g_dhcp_fine_timer_msecs = timer_interval;
            tcpip_untimeout(lwip_cyclic_timer, LWIP_CONST_CAST(void *, &lwip_cyclic_timers[i]));
            tcpip_timeout(g_dhcp_fine_timer_msecs, lwip_cyclic_timer,
                          LWIP_CONST_CAST(void *, &lwip_cyclic_timers[i]));
            break;
        }
    }
}

void bwifi_dhcp_retry_interval_set(u16_t retry_interval)
{
    if (retry_interval != 0 && retry_interval != g_dhcp_retry_interval) {
        g_dhcp_retry_interval = retry_interval;
    }
}
#endif //LWIP_DHCP

void bwifi_net_link_status_change(BWIFI_INTF_TYPE_T type, NET_LINK_STATUS status)
{
    struct ip_info *ip = NULL;
    struct netif *netif = NULL;
    static NET_LINK_STATUS sta_link_status = 0;
#ifdef __P2P_MODE_SUPPORT__
    static NET_LINK_STATUS p2p_link_status = 0;
#endif
    char *netif_name = NULL;

    switch (type) {
    case WIFI_IF_STATION:
        /* If nothing changed, not do anything */
        if (sta_link_status == status) {
            return;
        }
        sta_link_status = status;
        netif = p_netif;
        if (bwifi_use_static_ip(type)) {
            ip = (status == LINK_DOWN) ? &_sta_current_ip : &_sta_static_ip;
        } else {
            ip = &_sta_current_ip;
        }
        netif_name = "STA";
        break;
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
        /* If nothing changed, not do anything */
        if (p2p_link_status == status) {
            return;
        }
        p2p_link_status = status;
        netif = p_netif_p2p;
        if (bwifi_use_static_ip(type)) {
            ip = (status == LINK_DOWN) ? &_p2p_current_ip : &_p2p_static_ip;
        } else {
            ip = &_p2p_current_ip;
        }
        netif_name = "P2P";
        break;
#endif
    default:
        TRACE(0, "%s invalid interface type %d\n", __func__, type);
        return;
    }

    if (netif == NULL) {
        return;
    }

    if (status == LINK_DOWN) {
        if (netif_name) {
            TRACE(0, "%s link down\n", netif_name);
        }

        netifapi_netif_set_link_down(netif);

        if (!bwifi_use_static_ip(type) && lwip_netif_is_up(netif)) {
#if LWIP_DHCP
            bwifi_dhcp_stop(type);
#endif
        }
        /* clear IP address in case that dhcp_stop not do it */
        netifapi_netif_set_addr(netif, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4);
        memset(ip, 0, sizeof(struct ip_info));

#if LWIP_IPV6
        for (int i = 0; i < LWIP_IPV6_NUM_ADDRESSES; i++) {
            netif_ip6_addr_set(netif, i, (ip6_addr_t *)IP6_ADDR_ANY);
            netif_ip6_addr_set_state(netif, i, IP6_ADDR_INVALID);
        }
#endif
        for (int i = 0; i < DNS_MAX_SERVERS; i++) {
            dns_setserver(i, IP4_ADDR_ANY);
        }

        /* netif down at last, to ensure that dhcp release is sent out and
         * we can clear the arp_table and all the remains.
         */
        netifapi_netif_set_down(netif);

    } else {
        if (netif_name) {
            TRACE(0, "%s link up\n", netif_name);
        }

#if LWIP_IPV6
        netif_create_ip6_linklocal_address(netif, 1);
        netif_ip6_addr_set_state(netif, LWIP_IPV6_NUM_ADDRESSES-1, IP6_ADDR_TENTATIVE);
#endif
        netifapi_netif_set_link_up(netif);
        netifapi_netif_set_up(netif);
        if (bwifi_use_static_ip(type)) {
            netifapi_netif_set_addr(netif, (const ip4_addr_t *)&ip->ip,
                (const ip4_addr_t *)&ip->netmask,
                (const ip4_addr_t *)&ip->gw);
            TRACE(0, "**ip = %s\n", TR_IPV4(ip->ip));
            TRACE(0, "**netmask = %s\n", TR_IPV4(ip->netmask));
            TRACE(0, "**gw = %s\n", TR_IPV4(ip->gw));
            if (type == WIFI_IF_STATION) {
                bwifi_change_status(BWIFI_STATUS_GOT_IP);
            }
#ifdef __P2P_MODE_SUPPORT__
            else if (type == WIFI_IF_P2P) {
                bwifi_p2p_change_status(BWIFI_P2P_STATUS_GOT_IP);
            }
#endif
        } else {
#if LWIP_DHCP
            bwifi_dhcp_start(type, 30 * 1000);
            if (type == WIFI_IF_STATION) {
                bwifi_change_status(BWIFI_STATUS_DHCPING);
            }
#ifdef __P2P_MODE_SUPPORT__
            else if (type == WIFI_IF_P2P) {
                bwifi_p2p_change_status(BWIFI_P2P_STATUS_DHCPING);
            }
#endif
#endif
        }
    }
}

static void net_intf_status_change_cb(struct netif *netif)
{
    if (lwip_netif_is_link_up(netif) && lwip_netif_is_up(netif)) {
        if (lwip_netif_ip_addr_isany(netif)) {
            if (netif == p_netif) {
                if (bwifi_get_current_status() >= BWIFI_STATUS_GOT_IP) {
                    dns_setserver(0, IP4_ADDR_ANY);
                    memset(&_sta_current_ip, 0, sizeof(struct ip_info));
                    bwifi_dhcp_timer_start(WIFI_IF_STATION, 30 * 1000);
                    bwifi_change_status(BWIFI_STATUS_DHCPING);
                }
#ifdef __P2P_MODE_SUPPORT__
            } else if (netif == p_netif_p2p) {
                if (bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_GOT_IP) {
                    dns_setserver(0, IP4_ADDR_ANY);
                    memset(&_p2p_current_ip, 0, sizeof(struct ip_info));
                    bwifi_dhcp_timer_start(WIFI_IF_P2P, 30 * 1000);
                    bwifi_p2p_change_status(BWIFI_P2P_STATUS_DHCPING);
                }
#endif
            }
        } else {
            BWIFI_SYSTEM_EVENT_T event;
            memset(&event, 0, sizeof(event));
            if (netif == p_netif) {
                event.event_id = EVENT_STAMODE_GOT_IP;
                event.event_info.got_ip.ip = ((ip4_addr_t *)&netif->ip_addr)->addr;
                event.event_info.got_ip.gw = ((ip4_addr_t *)&netif->gw)->addr;
                event.event_info.got_ip.mask = ((ip4_addr_t *)&netif->netmask)->addr;
                if (memcmp((ip4_addr_t *)&netif->ip_addr, (ip4_addr_t *)&_sta_current_ip.ip, 4)) {
                    bwifi_send_event(&event);
                }
#ifdef __P2P_MODE_SUPPORT__
            } else if ((netif == p_netif_p2p) && bwifi_p2p_get_p2p_role() == BWIFI_P2P_GC_ID) {
                event.event_id = EVENT_P2PMODE_EVENT;
                event.event_info.p2p_event.p2p_event_id = EVENT_P2P_GOTIP;
                event.event_info.p2p_event.p2p_event.got_ip.ip =
                                                ((ip4_addr_t *)&netif->ip_addr)->addr;
                event.event_info.p2p_event.p2p_event.got_ip.gw =
                                                ((ip4_addr_t *)&netif->gw)->addr;
                event.event_info.p2p_event.p2p_event.got_ip.mask =
                                                ((ip4_addr_t *)&netif->netmask)->addr;
                if (memcmp((ip4_addr_t *)&netif->ip_addr, (ip4_addr_t *)&_p2p_current_ip.ip, 4)) {
                    bwifi_send_event(&event);
                }
#endif
            }
        }
    }
}

#ifdef __AP_MODE__
int bwifi_set_dhcpd_lan_config(BWIFI_INTF_TYPE_T type, u32 ip, u32 mask, u32 start, u32 end)
{
    if (type != WIFI_IF_SOFTAP && type != WIFI_IF_P2P) {
        TRACE(0, "%s invalid interface type %d\n", __func__, type);
        return BWIFI_R_INVALID_ARG;
    }
    /* TODO:: In the scenario where softap and p2p coexist,
     * softap and p2p may require separate dhcpd configurations,
     * but currently they share ONE.
     */
    dhcpd_lan_config(ip, mask, start, end);
    return BWIFI_R_OK;
}

int bwifi_dhcpd_start(BWIFI_INTF_TYPE_T type)
{
    if (type == WIFI_IF_SOFTAP) {
        if (dhcpd_daemon_start(p_netif_ap) != 0)
            return BWIFI_R_COMMON_FAIL;
        netifapi_netif_set_default(p_netif_ap);
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        if (dhcpd_daemon_start(p_netif_p2p) != 0)
            return BWIFI_R_COMMON_FAIL;
        netifapi_netif_set_default(p_netif_p2p);
#endif
    } else {
        return BWIFI_R_INVALID_ARG;
    }

    return BWIFI_R_OK;
}

int bwifi_dhcpd_stop(BWIFI_INTF_TYPE_T type)
{
    if (type == WIFI_IF_SOFTAP) {
        if (dhcpd_daemon_stop(p_netif_ap) != 0)
            return BWIFI_R_COMMON_FAIL;
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        if (dhcpd_daemon_stop(p_netif_p2p) != 0)
            return BWIFI_R_COMMON_FAIL;
#endif
    } else {
        return BWIFI_R_INVALID_ARG;
    }

    if (p_netif) {
        netifapi_netif_set_default(p_netif);
    }

    return BWIFI_R_OK;
}
#endif /* __AP_MODE__ */
#endif /* LWIP_SUPPORT */

struct netif *bwifi_lwip_get_netif(BWIFI_INTF_TYPE_T type)
{
    if (type == WIFI_IF_STATION) {
        return &if_wifi;
    } else if (type == WIFI_IF_SOFTAP) {
        return &if_wifi_ap;
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        return &if_wifi_ap;
#endif
    }
    return NULL;
}

extern err_t ethernetif_init(struct netif *netif);
int bwifi_lwip_netif_init(BWIFI_INTF_TYPE_T type)
{
    static uint8_t addr[ETH_ALEN];
    struct netif **netif_ptr = NULL;

    if (type == WIFI_IF_STATION) {
        netif_ptr = &p_netif;
#ifdef __AP_MODE__
    } else if (type == WIFI_IF_SOFTAP) {
        netif_ptr = &p_netif_ap;
#endif
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        netif_ptr = &p_netif_p2p;
#endif
    } else {
        TRACE(0, "%s invalid interface type\n", __func__);
        return BWIFI_R_INVALID_ARG;
    }

    if (*netif_ptr) {
        netifapi_netif_remove(*netif_ptr);
    }

    *netif_ptr = bwifi_lwip_get_netif(type);
    if (*netif_ptr == NULL) {
        TRACE(0, "%s get netif failed\n", __func__);
        return BWIFI_R_INIT_FAIL;
    }

    bwifi_get_dev_mac(type, addr);
    lwip_netif_mac_addr_init(*netif_ptr, addr, ETH_ALEN);

    if (netifapi_netif_add(*netif_ptr, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4,
                           NULL, ethernetif_init, tcpip_input) != 0) {
        TRACE(0, "netif add interface failed, type:%d\n", type);
        return BWIFI_R_INIT_FAIL;
    }

#if LWIP_SUPPORT
    if (type == WIFI_IF_STATION) {
        netifapi_netif_set_default(*netif_ptr);
    }

    if (type != WIFI_IF_SOFTAP) {
        netif_set_status_callback(*netif_ptr, net_intf_status_change_cb);
    }
#endif

    if (type == WIFI_IF_STATION) {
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

void bwifi_lwip_netif_deinit(BWIFI_INTF_TYPE_T type)
{
    struct netif **netif_ptr = NULL;

    if (type == WIFI_IF_STATION) {
        netif_ptr = &p_netif;
#if defined(__AP_MODE__) || defined(__AWARE_MODE_SUPPORT__)
    } else if (type == WIFI_IF_SOFTAP) {
        netif_ptr = &p_netif_ap;
#endif
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        netif_ptr = &p_netif_p2p;
#endif
    } else {
        TRACE(0, "%s invalid interface type\n", __func__);
        return;
    }

    if (type == WIFI_IF_STATION && *netif_ptr) {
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
        netifapi_netif_remove(*netif_ptr);
        *netif_ptr = NULL;
    }
}

int bwifi_lwip_init(void)
{
    static bool tcpip_inited = false;

    if (tcpip_inited) {
        /* Only enable lwip cyclic timer after tcpip init done,
         * because tcpip_init will call sys_timeouts_init as well.
         */
        bwifi_lwip_cyclic_timer_enable();
    }

    if (!tcpip_inited) {
        tcpip_init(NULL, NULL);
        tcpip_inited = true;
    }

    return bwifi_lwip_netif_init(WIFI_IF_STATION);
}

int bwifi_lwip_deinit(void)
{
    bwifi_lwip_netif_deinit(WIFI_IF_STATION);

    bwifi_lwip_cyclic_timer_disable();

    return BWIFI_R_OK;
}

void bwifi_lwip_cyclic_timer_enable(void)
{
    size_t i;
    for (i = (LWIP_TCP ? 1 : 0); i < lwip_num_cyclic_timers; i++) {
        tcpip_timeout(lwip_cyclic_timers[i].interval_ms, lwip_cyclic_timer, LWIP_CONST_CAST(void *, &lwip_cyclic_timers[i]));
    }
}

void bwifi_lwip_cyclic_timer_disable(void)
{
    size_t i;
    for (i = (LWIP_TCP ? 1 : 0); i < lwip_num_cyclic_timers; i++) {
        tcpip_untimeout(lwip_cyclic_timer, LWIP_CONST_CAST(void *, &lwip_cyclic_timers[i]));
    }
}

#endif /* LWIP_ETHERNETIF */
