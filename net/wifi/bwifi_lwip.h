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

#ifndef BWIFI_LWIP_H
#define BWIFI_LWIP_H

#if LWIP_ETHERNETIF
#if LWIP_SUPPORT
#include "lwip/api.h"
#include "lwip/dhcp.h"
#include "lwip/dns.h"
#include "lwip/sockets.h"
#include "dhcpd/dhcpd.h"
#endif
#if LWIP_IPV6_DHCP6
#include "lwip/dhcp6.h"
#endif
#include "lwip/netifapi.h"
#include "lwip/inet.h"
#include "lwip/timeouts.h"
#include "lwip/ip6_static_route.h"
#include "wifi_def.h"
#include "bwifi_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    LINK_DOWN = 0,
    LINK_UP   = 1,
} NET_LINK_STATUS;

extern void ethernetif_input(uint8_t devnum, void *p_buf, int size);

/*
 * Get netif struct of wifi station, softap or P2P
 *
 * This function should be called when SDK inside LWIP is turned off
 * but ethernet interface is added and initialized by us.
 *
 * @type: Type of net interface
 *
 * Returns: The netif struct to user's LWIP stack for further management.
 */
struct netif *bwifi_lwip_get_netif(BWIFI_INTF_TYPE_T type);

#if LWIP_SUPPORT

#ifdef __AP_MODE__
/*
 * Set server IP for Softap/P2P GO
 *
 * @type: Type of net interface
 * @ip: IP address
 * @mask: Netmask
 * @start: Start of IP pool for allocation
 * @end: End of IP pool for allocation
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_dhcpd_lan_config(BWIFI_INTF_TYPE_T type, u32 ip, u32 mask, u32 start, u32 end);
#endif

/*
 * Enable or disable using the static IP for subsequent connection.
 *
 * The DHCP client is enabled by default and collides with the static IP.
 * If this API is called with a valid pointer to the ip_info struct,
 * DHCP client will be disabled and the static IP in ip_info will be used;
 * if this API is called with NULL, then DHCP client will be enabled.
 * It depends on the latest configuration.
 *
 * @type: Type of net interface
 * @ip: IP information pointer used to set, or NULL to disable static IP
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_static_ip(BWIFI_INTF_TYPE_T type, struct ip_info *ip);

/*
 * Get current ip addr of wifi station (dhcpc or static ip)
 *
 * @type: Type of net interface
 * @ip: Pointer to buffer to store the ip address
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_get_current_ip(BWIFI_INTF_TYPE_T type, struct ip_info *ip);

/*
 * Get softap(P2P GO)'s client ip address
 *
 * @type: Type of net interface
 * @mac: Client's mac address
 * @ip: Pointer to buffer to store the ip address
 *
 * Returns: 0 on success, negative on failure
 */
int bwifi_get_client_ip(BWIFI_INTF_TYPE_T type, struct bwifi_mac_addr mac, in_addr_t *ip);

/*
 * Change the network link status of the specified interface
 *
 * @type: Type of net interface
 * @status: Status to change
 */
void bwifi_net_link_status_change(BWIFI_INTF_TYPE_T type, NET_LINK_STATUS status);

#if LWIP_DHCP && LWIP_AUTOIP
/*
 * Enable or disable autoip
 *
 * @en: autoip enable flag, 0 - disable(false), other - enable(true)
 */
void bwifi_autoip_enable(uint8_t en);

/*
 * Determine if autoip is enabled
 *
 * Returns: autoip flag
 */
bool bwifi_use_autoip(void);
#endif
#endif /* LWIP_SUPPORT */

/********************************************************************************
 * WIFI_STACK_VER == 1
 *******************************************************************************/
#if (WIFI_STACK_VER == 1)
#if LWIP_SUPPORT
/*
 * Initialize lwip net interface
 *
 * @type: Type of net interface
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_lwip_netif_init(BWIFI_INTF_TYPE_T type);

/*
 * Deinitialize lwip net interface
 *
 * @type: Type of net interface
 */
void bwifi_lwip_netif_deinit(BWIFI_INTF_TYPE_T type);

/*
 * Initialize TCP/IP stack and the default net interface
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_lwip_init(void);

/*
 * Deinitialize the default net interface
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_lwip_deinit(void);

/*
 * Determine whether the specified interface uses static IP
 *
 * @type: Type of net interface
 *
 * Returns: true - static, false - dynamic
 */
bool bwifi_use_static_ip(BWIFI_INTF_TYPE_T type);

#if LWIP_DHCP
/*
 * Initialize dhcp timer
 *
 * @type: Type of net interface
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_dhcp_timer_init(BWIFI_INTF_TYPE_T type);

/*
 * Deinitialize dhcp timer
 *
 * @type: Type of net interface
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_dhcp_timer_deinit(BWIFI_INTF_TYPE_T type);

/*
 * Start dhcp timer
 *
 * @type: Type of net interface
 * @time_ms: The timeout time of the dhcp timer
 */
void bwifi_dhcp_timer_start(BWIFI_INTF_TYPE_T type, uint32_t time_ms);

/*
 * Stop dhcp timer if not using static IP
 *
 * @type: Type of net interface
 */
void bwifi_dhcp_timer_stop(BWIFI_INTF_TYPE_T type);

/*
 * Start dhcp if not using static IP
 *
 * @type: Type of net interface
 * @time_ms: The timeout time of the dhcp timer
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_dhcp_start(BWIFI_INTF_TYPE_T type, uint32_t time_ms);

/*
 * Stop dhcp if not using static IP
 *
 * @type: Type of net interface
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_dhcp_stop(BWIFI_INTF_TYPE_T type);

/*
 * set dhcp fine timer interval
 *
 * @timer_interval: dhcp fine timer timeouts in msecs
 */
void bwifi_dhcp_fine_timer_interval_set(u16_t timer_interval);

/*
 * set dhcp retry interval
 *
 * @retry_interval: dhcp retry timeouts in msecs
 */
void bwifi_dhcp_retry_interval_set(u16_t retry_interval);
#endif /* LWIP_DHCP */

#ifdef __AP_MODE__
/*
 * Start lwip dhcpd daemon
 *
 * @type: Type of net interface
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_dhcpd_start(BWIFI_INTF_TYPE_T type);

/*
 * Stop lwip dhcpd daemon
 *
 * @type: Type of net interface
 *
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_dhcpd_stop(BWIFI_INTF_TYPE_T type);
#endif /* __AP_MODE__ */
#endif /* LWIP_SUPPORT */

/*
 * Enable lwip cyclic timer
 */
void bwifi_lwip_cyclic_timer_enable(void);

/*
 * disable lwip cyclic timer
 */
void bwifi_lwip_cyclic_timer_disable(void);
#endif  /* WIFI_STACK_VER == 1 */

/********************************************************************************
 * WIFI_STACK_VER == 2
 *******************************************************************************/

#if (WIFI_STACK_VER == 2)

#endif  /* WIFI_STACK_VER == 2 */

#ifdef __cplusplus
}
#endif

#endif /* LWIP_ETHERNETIF */
#endif /* BWIFI_LWIP_H */
