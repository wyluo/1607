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
#include "wifi_mac_ind.h"
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
#include "bwifi_p2p_interface.h"
#else
#include "bwifi_sta_aux.h"
#endif
#endif
#include "net_debug.h"

extern struct ip_info _sta_current_ip;
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
extern struct ip_info _p2p_current_ip;
#else
extern struct ip_info _sta_aux_current_ip;
#endif
#endif

#if LWIP_SUPPORT
static struct ip_info _sta_static_ip = {0};
#ifdef __SEC_NETIF_SUPPORT__
static struct ip_info _sec_static_ip = {0};
#endif
#if LWIP_DHCP
static osTimerId _sta_dhcp_timer_id = NULL;
#ifdef __SEC_NETIF_SUPPORT__
static osTimerId _sec_dhcp_timer_id = NULL;
#endif
#ifdef WIFI_FAST_DHCP_RETRANSMIT
#define DHCP_FAST_RETRY_INTERVAL          50
#define DHCP_FAST_FINE_RETRY_INTERVAL     50
#endif
#if LWIP_AUTOIP
static bool      _autoip_enable = false;
#endif
#endif
#endif
extern struct netif if_wifi;
extern struct netif if_wifi_ap;
#if (WIFI_STACK_VER == 2)
extern struct netif if_wifi_p2p;
#endif
//todo static
struct netif *p_netif = NULL;
struct netif *p_netif_ap = NULL;
struct netif *p_netif_sec = NULL;

extern int lwip_netif_is_link_up(struct netif *netif);
extern int lwip_netif_is_up(struct netif *netif);
extern int lwip_netif_ip_addr_isany(struct netif *netif);
extern void lwip_netif_mac_addr_init(struct netif *netif, uint8_t *mac, int mac_len);

#if LWIP_SUPPORT
int bwifi_set_dhcpd_lan_config(BWIFI_INTF_TYPE_T type, u32 ip, u32 mask, u32 start, u32 end)
{
    if (type != WIFI_IF_SOFTAP && type != WIFI_IF_P2P
#ifdef __STA_AUX_SUPPORT__
        && type != WIFI_IF_STA_AUX
#endif
    ) {
        TRACE(0, "%s: type %d not supported.\n", __func__, type);
        return BWIFI_R_INVALID_ARG;
    }
    /* TODO:: In the scenario where softap and p2p coexist,
     * softap and p2p may require separate dhcpd configurations,
     * but currently they share ONE.
     */
    dhcpd_lan_config(ip, mask, start, end);
    return BWIFI_R_OK;
}

bool bwifi_use_static_ip(BWIFI_INTF_TYPE_T type)
{
    if (type == WIFI_IF_STATION) {
        return _sta_static_ip.ip != IPADDR_ANY ? true : false;
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
#else
    } else if (type == WIFI_IF_STA_AUX) {
#endif
        return _sec_static_ip.ip != IPADDR_ANY ? true : false;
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
            TRACE(0, "%s error state:%d\n", __FUNCTION__, bwifi_get_current_status());
            return BWIFI_R_STATUS_ERROR;
        }
        if (ip) {
            memcpy(&_sta_static_ip, ip, sizeof(struct ip_info));
        } else {
            memset(&_sta_static_ip, 0, sizeof(struct ip_info));
        }
        break;
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
        if (bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_CONNECTED) {
            TRACE(0, "%s error state:%d\n", __FUNCTION__, bwifi_p2p_get_current_status());
            return BWIFI_R_STATUS_ERROR;
        }
#else
    case WIFI_IF_STA_AUX:
        if (bwifi_get_sta_aux_current_status() != BWIFI_STATUS_IDLE) {
            TRACE(0, "%s error state:%d\n", __FUNCTION__, bwifi_get_sta_aux_current_status());
            return BWIFI_R_STATUS_ERROR;
        }
#endif
        if (ip) {
            memcpy(&_sec_static_ip, ip, sizeof(struct ip_info));
        } else {
            memset(&_sec_static_ip, 0, sizeof(struct ip_info));
        }
        break;
#endif
    default:
        TRACE(0, "%s, unsupported interface type %d\n", __FUNCTION__, type);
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
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
        if (bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_GOT_IP) {
#else
    } else if (type == WIFI_IF_STA_AUX) {
        if (bwifi_get_sta_aux_current_status() >= BWIFI_STATUS_GOT_IP) {
#endif
            if (bwifi_use_static_ip(type)) {
                memcpy(ip, &_sec_static_ip, sizeof(_sec_static_ip));
            } else {
#ifdef __P2P_MODE_SUPPORT__
                memcpy(ip, &_p2p_current_ip, sizeof(_p2p_current_ip));
#else
                memcpy(ip, &_sta_aux_current_ip, sizeof(_sta_aux_current_ip));
#endif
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
#ifdef __STA_AUX_SUPPORT__
        || type == WIFI_IF_STA_AUX
#endif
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

#ifdef __SEC_NETIF_SUPPORT__
static void sec_dhcp_timer_handler(void const *arg)
{
    BWIFI_SYSTEM_EVENT_T event;
    TRACE(0, "sec sta getting ip timeout\n");
#ifdef __P2P_MODE_SUPPORT__
    event.event_info.p2p_event.p2p_event_id = EVENT_P2P_DHCP_TIMEOUT;
    bwifi_p2p_event_handle(WIFI_USER_EVT_P2PMODE_EVENT, &(event.event_info.p2p_event));
#else
    event.vif_type = WIFI_IF_STA_AUX;
    event.event_id = EVENT_STAMODE_DHCP_TIMEOUT;
    bwifi_send_event(&event);
#endif
}
osTimerDef(sec_dhcp_timer, sec_dhcp_timer_handler);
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
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
#else
    case WIFI_IF_STA_AUX:
#endif
        if (_sec_dhcp_timer_id == NULL) {
            _sec_dhcp_timer_id = osTimerCreate(osTimer(sec_dhcp_timer), osTimerOnce, NULL);
            if (_sec_dhcp_timer_id == NULL) {
                TRACE(0, "sec sta create dhcp timer fail\n");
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
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    else if (type == WIFI_IF_P2P) {
#else
    else if (type == WIFI_IF_STA_AUX) {
#endif
        timer_id = &_sec_dhcp_timer_id;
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
    switch (type) {
    case WIFI_IF_STATION:
        if (_sta_dhcp_timer_id) {
            osTimerStop(_sta_dhcp_timer_id);
            osTimerStart(_sta_dhcp_timer_id, time_ms);
        }
        break;
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
#else
    case WIFI_IF_STA_AUX:
#endif
        if (_sec_dhcp_timer_id) {
            osTimerStop(_sec_dhcp_timer_id);
            osTimerStart(_sec_dhcp_timer_id, time_ms);
        }
        break;
#endif
    default:
        return;
    }

#ifdef WIFI_FAST_DHCP_RETRANSMIT
    /* enable dhcp fast retransmission to speed up dhcp process */
    bwifi_dhcp_fine_timer_interval_set(DHCP_FAST_FINE_RETRY_INTERVAL);
    bwifi_dhcp_retry_interval_set(DHCP_FAST_RETRY_INTERVAL);
#endif
}

void bwifi_dhcp_timer_stop(BWIFI_INTF_TYPE_T type)
{
    if (type == WIFI_IF_STATION && _sta_dhcp_timer_id && osTimerIsRunning(_sta_dhcp_timer_id)) {
        osTimerStop(_sta_dhcp_timer_id);
    }
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    else if (type == WIFI_IF_P2P) {
        if (_sec_dhcp_timer_id && osTimerIsRunning(_sec_dhcp_timer_id)) {
            osTimerStop(_sec_dhcp_timer_id);
        }
    }
#else
    else if (type == WIFI_IF_STA_AUX) {
        if (_sec_dhcp_timer_id && osTimerIsRunning(_sec_dhcp_timer_id)) {
            osTimerStop(_sec_dhcp_timer_id);
        }
    }
#endif
#endif
    else {
        return;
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
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
#else
    } else if (type == WIFI_IF_STA_AUX) {
#endif
        netif = p_netif_sec;
        timer_id = _sec_dhcp_timer_id;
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
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
#else
    } else if (type == WIFI_IF_STA_AUX) {
#endif
        netif = p_netif_sec;
        timer_id = _sec_dhcp_timer_id;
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
#ifdef __SEC_NETIF_SUPPORT__
    static NET_LINK_STATUS sec_link_status = 0;
#endif
#ifdef WIFI_NAN_SUPPORT
    static NET_LINK_STATUS nan_link_status = 0;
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
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
        /* If nothing changed, not do anything */
        if (sec_link_status == status) {
            return;
        }
        sec_link_status = status;
        netif = p_netif_sec;
        if (bwifi_use_static_ip(type)) {
            ip = (status == LINK_DOWN) ? &_p2p_current_ip : &_sec_static_ip;
        } else {
            ip = &_p2p_current_ip;
        }
        netif_name = "P2P";
        break;
#else
    case WIFI_IF_STA_AUX:
        /* If nothing changed, not do anything */
        if (sec_link_status == status) {
            return;
        }
        sec_link_status = status;
        netif = p_netif_sec;
        if (bwifi_use_static_ip(type)) {
            ip = (status == LINK_DOWN) ? &_sta_aux_current_ip : &_sec_static_ip;
        } else {
            ip = &_sta_aux_current_ip;
        }
        netif_name = "STA_AUX";
        break;
#endif  /* __P2P_MODE_SUPPORT__ */
#endif  /* __SEC_NETIF_SUPPORT__ */
#ifdef WIFI_NAN_SUPPORT
    case WIFI_IF_SOFTAP:
        if (nan_link_status == status) {
            return;
        }
        nan_link_status = status;
        netif = p_netif_ap;
        netif_name = "NAN";
        break;
#endif
    default:
        TRACE(0, "%s: unsupported interface type %d\n", __FUNCTION__, type);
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
#ifdef WIFI_NAN_SUPPORT
        if (ip)
#endif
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
#ifdef WIFI_NAN_SUPPORT
        if (netif == p_netif_ap) {
            /* NAN use linklocal address and the index of the linklocal ipv6 address is 0.
             * NAN bypasses the NDP so here set IP6_ADDR_PREFERRED.
             */
            netif_create_ip6_linklocal_address(netif, 1);
            netif_ip6_addr_set_state(netif, 0, IP6_ADDR_PREFERRED);
        } else
#endif
        {
            netif_create_ip6_linklocal_address(netif, 1);
            netif_ip6_addr_set_state(netif, LWIP_IPV6_NUM_ADDRESSES-1, IP6_ADDR_TENTATIVE);
        }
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
                bwifi_change_current_status(BWIFI_STATUS_GOT_IP);
            }
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
            else if (type == WIFI_IF_P2P) {
                bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_GOT_IP);
            }
#else
            else if (type == WIFI_IF_STA_AUX) {
                bwifi_change_sta_aux_current_status(BWIFI_STATUS_GOT_IP);
            }
#endif
#endif
        } else {
#if LWIP_DHCP
            bwifi_dhcp_start(type, 30 * 1000);
            if (type == WIFI_IF_STATION) {
                bwifi_change_current_status(BWIFI_STATUS_DHCPING);
            }
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
            else if (type == WIFI_IF_P2P) {
                bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_DHCPING);
            }
#else
            else if (type == WIFI_IF_STA_AUX) {
                bwifi_change_sta_aux_current_status(BWIFI_STATUS_DHCPING);
            }
#endif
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
                    bwifi_change_current_status(BWIFI_STATUS_DHCPING);
                }
#ifdef __SEC_NETIF_SUPPORT__
            } else if (netif == p_netif_sec) {
#ifdef __P2P_MODE_SUPPORT__
                if (bwifi_p2p_get_current_status() >= BWIFI_P2P_STATUS_GOT_IP) {
                    dns_setserver(0, IP4_ADDR_ANY);
                    memset(&_p2p_current_ip, 0, sizeof(struct ip_info));
                    bwifi_dhcp_timer_start(WIFI_IF_P2P, 30 * 1000);
                    bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_DHCPING);
                }
#else
                if (bwifi_get_sta_aux_current_status() >= BWIFI_STATUS_GOT_IP) {
                    dns_setserver(0, IP4_ADDR_ANY);
                    memset(&_sta_aux_current_ip, 0, sizeof(struct ip_info));
                    bwifi_dhcp_timer_start(WIFI_IF_STA_AUX, 30 * 1000);
                    bwifi_change_sta_aux_current_status(BWIFI_STATUS_DHCPING);
                }
#endif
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
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
            } else if ((netif == p_netif_sec) && bwifi_p2p_get_p2p_role() == BWIFI_P2P_GC_ID) {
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
#else
            } else if (netif == p_netif_sec) {
                event.vif_type = WIFI_IF_STA_AUX;
                event.event_id = EVENT_STAMODE_GOT_IP;
                event.event_info.got_ip.ip = ((ip4_addr_t *)&netif->ip_addr)->addr;
                event.event_info.got_ip.gw = ((ip4_addr_t *)&netif->gw)->addr;
                event.event_info.got_ip.mask = ((ip4_addr_t *)&netif->netmask)->addr;
                if (memcmp((ip4_addr_t *)&netif->ip_addr, (ip4_addr_t *)&_sta_aux_current_ip.ip, 4)) {
                    bwifi_send_event(&event);
                }
#endif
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
    }
}

int bwifi_dhcpd_start(BWIFI_INTF_TYPE_T type)
{
    if (type == WIFI_IF_SOFTAP) {
        if (dhcpd_daemon_start(p_netif_ap) != 0)
            return BWIFI_R_COMMON_FAIL;
        netifapi_netif_set_default(p_netif_ap);
    } else if (type == WIFI_IF_P2P) {
#ifdef __P2P_MODE_SUPPORT__
        if (dhcpd_daemon_start(p_netif_sec) != 0)
            return BWIFI_R_COMMON_FAIL;
#endif
        netifapi_netif_set_default(p_netif_sec);
    }

    return BWIFI_R_OK;
}

int bwifi_dhcpd_stop(BWIFI_INTF_TYPE_T type)
{
    if (type == WIFI_IF_SOFTAP) {
        if (dhcpd_daemon_stop(p_netif_ap) != 0)
            return BWIFI_R_COMMON_FAIL;
    } else if (type == WIFI_IF_P2P) {
#ifdef __P2P_MODE_SUPPORT__
        if (dhcpd_daemon_stop(p_netif_sec) != 0)
            return BWIFI_R_COMMON_FAIL;
#endif
    }

    if (p_netif) {
        netifapi_netif_set_default(p_netif);
    }

    return BWIFI_R_OK;
}
#endif /* LWIP_SUPPORT */

struct netif *bwifi_lwip_get_netif(BWIFI_INTF_TYPE_T type)
{
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
    if (type == WIFI_IF_STATION) {
        return &if_wifi;
    } else if (type == WIFI_IF_SOFTAP) {
#if defined(SOFTAP_USE_STA_MAC) && (WIFI_STACK_VER == 2)
        return &if_wifi;
#else
        return &if_wifi_ap;
#endif
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P) {
#else
    } else if (type == WIFI_IF_STA_AUX) {
#endif
#endif
#if (WIFI_STACK_VER == 2)
        return &if_wifi_p2p; /* sta_aux reuses p2p vif, same netif instance */
#else
        return &if_wifi_ap; /* version_1 p2p use ap netif, softap and p2p not support concurrent */
#endif
    }
#else
    struct get_net_if cmd = {0};

    cmd.hdr.cmd_id = GET_NET_IF | VENDOR_CMD_GET_INFO;
    cmd.hdr.cmd_len = sizeof(cmd) - sizeof(cmd.hdr);

    cmd.type = type;
    cmd.net_if = NULL;

    bwifi_ext_vendor_cmd(&cmd.hdr);

    return cmd.net_if;
#endif
    return NULL;
}

#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
extern err_t ethernetif_init(struct netif *netif);
#endif
int bwifi_lwip_netif_init(BWIFI_INTF_TYPE_T type)
{
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
    static uint8_t addr[ETH_ALEN];
#endif

    switch (type) {
    case WIFI_IF_STATION:
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
        if (p_netif) {
            netifapi_netif_remove(p_netif);
        }
#endif
        p_netif = bwifi_lwip_get_netif(WIFI_IF_STATION);
        if (p_netif == NULL) {
            TRACE(0, "%s %d get netif failed\n", __func__, __LINE__);
            return BWIFI_R_INIT_FAIL;
        }
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
        /* Set MAC hardware address */
        bwifi_get_dev_mac(WIFI_IF_STATION, addr);
        lwip_netif_mac_addr_init(p_netif, addr, ETH_ALEN);

        if (netifapi_netif_add(p_netif, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4, NULL, ethernetif_init, tcpip_input) != 0) {
            TRACE(0, "netif add wifi interface failed\n");
            return BWIFI_R_INIT_FAIL;
        }
#endif

#if LWIP_SUPPORT
        netifapi_netif_set_default(p_netif);
        netif_set_status_callback(p_netif, net_intf_status_change_cb);
#endif

#if LWIP_IPV6
#if LWIP_IPV6_AUTOCONFIG
        netif_set_ip6_autoconfig_enabled(p_netif, 1);
#endif
#if LWIP_IPV6_DHCP6
        dhcp6_enable_stateless(p_netif);
#endif
#endif
        break;
#ifdef __AP_MODE__
    case WIFI_IF_SOFTAP:
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
        if (p_netif_ap) {
            netifapi_netif_remove(p_netif_ap);
        }
#endif

        p_netif_ap = bwifi_lwip_get_netif(WIFI_IF_SOFTAP);
        if (p_netif_ap == NULL) {
            TRACE(0, "%s %d get netif failed\n", __func__, __LINE__);
            return BWIFI_R_INIT_FAIL;
        }
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
        bwifi_get_dev_mac(WIFI_IF_SOFTAP, addr);
        lwip_netif_mac_addr_init(p_netif_ap, addr, ETH_ALEN);

        if (netifapi_netif_add(p_netif_ap, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4, NULL, ethernetif_init, tcpip_input) != 0) {
            TRACE(0, "netif add ap interface failed\n");
            return BWIFI_R_INIT_FAIL;
        }
        //todo remove
#ifdef __SEC_NETIF_SUPPORT__
        netif_set_status_callback(p_netif_ap, net_intf_status_change_cb);
        p_netif_sec = p_netif_ap;
#endif
#endif
        break;
#endif
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    case WIFI_IF_P2P:
#else
    case WIFI_IF_STA_AUX:
#endif
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
        if (p_netif_sec) {
            netifapi_netif_remove(p_netif_sec);
        }
#endif
#ifdef __P2P_MODE_SUPPORT__
        p_netif_sec = bwifi_lwip_get_netif(WIFI_IF_P2P);
#else
        p_netif_sec = bwifi_lwip_get_netif(WIFI_IF_STA_AUX);
#endif
        if (p_netif_sec == NULL) {
            TRACE(0, "%s %d get netif failed\n", __func__, __LINE__);
            return BWIFI_R_INIT_FAIL;
        }
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
#ifdef __P2P_MODE_SUPPORT__
        bwifi_get_dev_mac(WIFI_IF_P2P, addr);
#else
        bwifi_get_dev_mac(WIFI_IF_STA_AUX, addr);
#endif
        lwip_netif_mac_addr_init(p_netif_sec, addr, ETH_ALEN);

        if (netifapi_netif_add(p_netif_sec, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4, NULL, ethernetif_init, tcpip_input) != 0) {
            TRACE(0, "netif add sec sta interface failed\n");
            return BWIFI_R_INIT_FAIL;
        }
#endif
#if LWIP_SUPPORT
        netif_set_status_callback(p_netif_sec, net_intf_status_change_cb);
#endif
        break;
#endif
    default:
        TRACE(0, "%s invalid interface type\n", __func__);
        break;
    }

    return BWIFI_R_OK;
}

void bwifi_lwip_netif_deinit(BWIFI_INTF_TYPE_T type)
{
    if (type == WIFI_IF_STATION && p_netif) {
#if LWIP_SUPPORT
#if LWIP_DHCP
        netifapi_netif_common(p_netif, dhcp_cleanup, NULL);
#endif

#if LWIP_IPV6_DHCP6
        netifapi_netif_common(p_netif, dhcp6_cleanup, NULL);
#endif
#endif

#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
        netifapi_netif_remove(p_netif);
#else
        netifapi_netif_set_addr(p_netif, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4);
#endif
        p_netif = NULL;
    } else if (type == WIFI_IF_SOFTAP && p_netif_ap) {
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
        netifapi_netif_remove(p_netif_ap);
#else
        netifapi_netif_set_addr(p_netif_ap, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4);
#endif
        p_netif_ap = NULL;
#ifdef __SEC_NETIF_SUPPORT__
#ifdef __P2P_MODE_SUPPORT__
    } else if (type == WIFI_IF_P2P && p_netif_sec) {
#else
    } else if (type == WIFI_IF_STA_AUX && p_netif_sec) {
#endif
#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
        netifapi_netif_remove(p_netif_sec);
#else
        netifapi_netif_set_addr(p_netif_sec, IP4_ADDR_ANY4, IP4_ADDR_ANY4, IP4_ADDR_ANY4);
#endif
        p_netif_sec = NULL;
#endif
    } else {
        return;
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

#if defined(SDIO_WIFI_HOST) || (WIFI_STACK_VER == 1) || (WIFI_HOST_RPMSG)
    if (!tcpip_inited) {
        tcpip_init(NULL, NULL);
        tcpip_inited = true;
    }
#else
    tcpip_inited = true;
#endif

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
