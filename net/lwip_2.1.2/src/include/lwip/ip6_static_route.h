/**
 * @file
 * IPv6 static neighbor binding interface for lwIP
 */

#ifndef LWIP_HDR_IP6_STATIC_ROUTE_H
#define LWIP_HDR_IP6_STATIC_ROUTE_H

#include "lwip/opt.h"

#if LWIP_IPV6 && LWIP_IPV6_STATIC_ROUTE

#include "lwip/ip6_addr.h"
#include "lwip/netif.h"
#include "lwip/err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Add a static neighbor (IPv6 -> MAC) binding to the ND6 neighbor cache.
 * Bypasses NDP neighbor discovery by setting the entry to permanent REACHABLE state.
 *
 * @param ip6addr    the IPv6 address to bind
 * @param hwaddr     the hardware (MAC) address
 * @param hwaddr_len length of hwaddr in bytes (e.g. 6 for Ethernet)
 * @param netif      the network interface
 * @return ERR_OK on success, ERR_ARG if invalid params, ERR_MEM if cache full
 */
err_t ip6_static_neighbor_add(const ip6_addr_t *ip6addr, const u8_t *hwaddr,
                              u8_t hwaddr_len, struct netif *netif);

/**
 * Remove a static neighbor binding from the ND6 neighbor cache.
 * Only removes entries that were previously added by ip6_static_neighbor_add().
 *
 * @param ip6addr the IPv6 address to unbind
 * @return ERR_OK on success, ERR_ARG if invalid params, ERR_VAL if not found
 */
err_t ip6_static_neighbor_remove(const ip6_addr_t *ip6addr);

#ifdef __cplusplus
}
#endif

#endif /* LWIP_IPV6 && LWIP_IPV6_STATIC_ROUTE */

#endif /* LWIP_HDR_IP6_STATIC_ROUTE_H */
