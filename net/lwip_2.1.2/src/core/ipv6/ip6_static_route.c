/**
 * @file
 * IPv6 static neighbor (MAC address) binding for lwIP 2.1.2
 *
 * Provides APIs to statically bind IPv6 addresses to MAC addresses
 * in the ND6 neighbor cache and destination cache, bypassing the
 * NDP neighbor discovery process.
 */

#include "lwip/opt.h"

#if LWIP_IPV6 && LWIP_IPV6_STATIC_ROUTE

#include "lwip/ip6_static_route.h"
#include "lwip/ip6_addr.h"
#include "lwip/netif.h"
#include "lwip/priv/nd6_priv.h"
#include <string.h>

#define ND6_STATIC_REACHABLE_TIME   0xFFFFFFFFUL

static s8_t
ip6_static_nd6_find_neighbor(const ip6_addr_t *ip6addr)
{
  s8_t i;
  for (i = 0; i < LWIP_ND6_NUM_NEIGHBORS; i++) {
    if (neighbor_cache[i].state != ND6_NO_ENTRY &&
        ip6_addr_cmp(&neighbor_cache[i].next_hop_address, ip6addr)) {
      return i;
    }
  }
  return -1;
}

static s8_t
ip6_static_nd6_new_neighbor(void)
{
  s8_t i;
  s8_t oldest = -1;
  u32_t oldest_time = 0;

  for (i = 0; i < LWIP_ND6_NUM_NEIGHBORS; i++) {
    if (neighbor_cache[i].state == ND6_NO_ENTRY) {
      return i;
    }
    if (neighbor_cache[i].state == ND6_STALE &&
        neighbor_cache[i].counter.stale_time >= oldest_time) {
      oldest = i;
      oldest_time = neighbor_cache[i].counter.stale_time;
    }
  }
  return oldest;
}

static s16_t
ip6_static_dst_find(const ip6_addr_t *ip6addr)
{
  s16_t i;
  for (i = 0; i < LWIP_ND6_NUM_DESTINATIONS; i++) {
    if (ip6_addr_cmp(ip6addr, &destination_cache[i].destination_addr)) {
      return i;
    }
  }
  return -1;
}

static s16_t
ip6_static_dst_new(void)
{
  s16_t i;
  s16_t oldest = -1;
  u32_t oldest_age = 0;

  for (i = 0; i < LWIP_ND6_NUM_DESTINATIONS; i++) {
    if (ip6_addr_isany(&destination_cache[i].destination_addr)) {
      return i;
    }
    if (destination_cache[i].age > oldest_age) {
      oldest = i;
      oldest_age = destination_cache[i].age;
    }
  }
  return (oldest >= 0) ? oldest : (LWIP_ND6_NUM_DESTINATIONS - 1);
}

err_t
ip6_static_neighbor_add(const ip6_addr_t *ip6addr, const u8_t *hwaddr,
                        u8_t hwaddr_len, struct netif *netif)
{
  s8_t nc_idx;
  s16_t dst_idx;

  if (ip6addr == NULL || hwaddr == NULL || hwaddr_len == 0 || netif == NULL) {
    return ERR_ARG;
  }

  nc_idx = ip6_static_nd6_find_neighbor(ip6addr);
  if (nc_idx < 0) {
    nc_idx = ip6_static_nd6_new_neighbor();
    if (nc_idx < 0) {
      return ERR_MEM;
    }
  }

  ip6_addr_set(&neighbor_cache[nc_idx].next_hop_address, ip6addr);
  neighbor_cache[nc_idx].netif = netif;
  MEMCPY(neighbor_cache[nc_idx].lladdr, hwaddr, hwaddr_len);
  neighbor_cache[nc_idx].state = ND6_REACHABLE;
  neighbor_cache[nc_idx].counter.reachable_time = ND6_STATIC_REACHABLE_TIME;
  neighbor_cache[nc_idx].isrouter = 0;
  neighbor_cache[nc_idx].q = NULL;

  dst_idx = ip6_static_dst_find(ip6addr);
  if (dst_idx < 0) {
    dst_idx = ip6_static_dst_new();
  }
  ip6_addr_set(&destination_cache[dst_idx].destination_addr, ip6addr);
  ip6_addr_set(&destination_cache[dst_idx].next_hop_addr, ip6addr);
  destination_cache[dst_idx].pmtu = netif_mtu6(netif);
  destination_cache[dst_idx].age = 0;

  return ERR_OK;
}

err_t
ip6_static_neighbor_remove(const ip6_addr_t *ip6addr)
{
  s8_t nc_idx;
  s16_t dst_idx;

  if (ip6addr == NULL) {
    return ERR_ARG;
  }

  nc_idx = ip6_static_nd6_find_neighbor(ip6addr);
  if (nc_idx >= 0 &&
      neighbor_cache[nc_idx].counter.reachable_time == ND6_STATIC_REACHABLE_TIME) {
    neighbor_cache[nc_idx].state = ND6_NO_ENTRY;
    ip6_addr_set_any(&neighbor_cache[nc_idx].next_hop_address);
  } else {
    return ERR_VAL;
  }

  dst_idx = ip6_static_dst_find(ip6addr);
  if (dst_idx >= 0) {
    ip6_addr_set_any(&destination_cache[dst_idx].destination_addr);
    ip6_addr_set_any(&destination_cache[dst_idx].next_hop_addr);
  }

  return ERR_OK;
}

#endif /* LWIP_IPV6 && LWIP_IPV6_STATIC_ROUTE */
