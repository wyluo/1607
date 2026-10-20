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

#include "lwip/opt.h"
#include "lwip/arch.h"
#include "lwip/ip4_addr.h"
#include "lwip/netif.h"
#include "lwip/ip.h"

#if LWIP_HOOK_SOCKET
#if LWIP_SOCKET /* don't build if not configured for use in lwipopts.h */
#include "lwip/sockets.h"
#include "lwip/priv/sockets_priv.h"
#include "lwip/api.h"
#include "lwip/igmp.h"
#include "lwip/inet.h"
#include "lwip/tcp.h"
#include "lwip/raw.h"
#include "lwip/udp.h"
#include "lwip/memp.h"
#include "lwip/pbuf.h"
#include "lwip/priv/tcpip_priv.h"
#include "lwip/mld6.h"
#if LWIP_CHECKSUM_ON_COPY
#include "lwip/inet_chksum.h"
#endif

#if __SET_MULTICAST_FILTER__ && __LWIP_SET_MUL_FILTER__
#include "bwifi_interface.h"
#endif

#define LWIP_SOCKOPT_CHECK_OPTLEN(sock, optlen, opttype) do { \
  if ((optlen) < sizeof(opttype)) { done_socket(sock); return EINVAL; } }while(0)
#define LWIP_SOCKOPT_CHECK_OPTLEN_CONN(sock, optlen, opttype) do { \
  LWIP_SOCKOPT_CHECK_OPTLEN(sock, optlen, opttype); \
  if ((sock)->conn == NULL) { done_socket(sock); return EINVAL; } }while(0)
#define LWIP_SOCKOPT_CHECK_OPTLEN_CONN_PCB(sock, optlen, opttype) do { \
  LWIP_SOCKOPT_CHECK_OPTLEN(sock, optlen, opttype); \
  if (((sock)->conn == NULL) || ((sock)->conn->pcb.tcp == NULL)) \
  { done_socket(sock); return EINVAL; } }while(0)
#define LWIP_SOCKOPT_CHECK_OPTLEN_CONN_PCB_TYPE(sock, optlen, opttype, netconntype) do { \
  LWIP_SOCKOPT_CHECK_OPTLEN_CONN_PCB(sock, optlen, opttype); \
  if (NETCONNTYPE_GROUP(netconn_type((sock)->conn)) != netconntype) \
  { done_socket(sock); return ENOPROTOOPT; } }while(0)

#if LWIP_NETCONN_FULLDUPLEX
/** Free a socket (under lock)
 *
 * @param sock the socket to free
 * @param is_tcp != 0 for TCP sockets, used to free lastdata
 * @param conn the socekt's netconn is stored here, must be freed externally
 * @param lastdata lastdata is stored here, must be freed externally
 */
static int
free_socket_locked(struct lwip_sock *sock, int is_tcp, struct netconn **conn,
                   union lwip_sock_lastdata *lastdata)
{
#if LWIP_NETCONN_FULLDUPLEX
  LWIP_ASSERT("sock->fd_used > 0", sock->fd_used > 0);
  sock->fd_used--;
  if (sock->fd_used > 0) {
    sock->fd_free_pending = LWIP_SOCK_FD_FREE_FREE | (is_tcp ? LWIP_SOCK_FD_FREE_TCP : 0);
    return 0;
  }
#else /* LWIP_NETCONN_FULLDUPLEX */
  LWIP_UNUSED_ARG(is_tcp);
#endif /* LWIP_NETCONN_FULLDUPLEX */

  *lastdata = sock->lastdata;
  sock->lastdata.pbuf = NULL;
  *conn = sock->conn;
  sock->conn = NULL;
  return 1;
}

/** Free a socket's leftover members.
 */
static void
free_socket_free_elements(int is_tcp, struct netconn *conn, union lwip_sock_lastdata *lastdata)
{
  if (lastdata->pbuf != NULL) {
    if (is_tcp) {
      pbuf_free(lastdata->pbuf);
    } else {
      netbuf_delete(lastdata->netbuf);
    }
  }
  if (conn != NULL) {
    /* netconn_prepare_delete() has already been called, here we only free the conn */
    netconn_delete(conn);
  }
}

static void
done_socket(struct lwip_sock *sock)
{
  int freed = 0;
  int is_tcp = 0;
  struct netconn *conn = NULL;
  union lwip_sock_lastdata lastdata;
  SYS_ARCH_DECL_PROTECT(lev);
  LWIP_ASSERT("sock != NULL", sock != NULL);

  SYS_ARCH_PROTECT(lev);
  LWIP_ASSERT("sock->fd_used > 0", sock->fd_used > 0);
  if (--sock->fd_used == 0) {
    if (sock->fd_free_pending) {
      /* free the socket */
      sock->fd_used = 1;
      is_tcp = sock->fd_free_pending & LWIP_SOCK_FD_FREE_TCP;
      freed = free_socket_locked(sock, is_tcp, &conn, &lastdata);
    }
  }
  SYS_ARCH_UNPROTECT(lev);

  if (freed) {
    free_socket_free_elements(is_tcp, conn, &lastdata);
  }
}
#else /* LWIP_NETCONN_FULLDUPLEX */
#define done_socket(sock)
#endif /* LWIP_NETCONN_FULLDUPLEX */

int lwip_hook_sockets_setsockopt(int s, struct lwip_sock *sock, int level, int optname,
                                 const void *optval, socklen_t optlen, int *err)
{
  int ret = 1;
#if defined(LWIP_HOOK_SETSOCKOPT_ADD) || (__SET_MULTICAST_FILTER__ && __LWIP_SET_MUL_FILTER__)
  switch (level) {
#if LWIP_IPV6
    /* Level: IPPROTO_IPV6 */
    case IPPROTO_IPV6:
      switch (optname) {
#if LWIP_NETBUF_RECVINFO
        case IPV6_RECVPKTINFO: {
          LWIP_SOCKOPT_CHECK_OPTLEN_CONN_PCB_TYPE(sock, optlen, int, NETCONN_UDP);
          if (*(const int *)optval) {
            sock->conn->flags |= NETCONN_FLAG_PKTINFO;
          } else {
            sock->conn->flags &= ~NETCONN_FLAG_PKTINFO;
          }
          LWIP_DEBUGF(SOCKETS_DEBUG, ("lwip_hook_setsockopt(%d, IPPROTO_IPV6, IPV6_RECVPKTINFO) \
                                      NETCONN_FLAG_PKTINFO: %s FLAG\n", s, *(const int *)optval \
                                      ? "Enalbe" : "Disable"));
          break;
        }
#endif /* LWIP_NETBUF_RECVINFO */
#if LWIP_MULTICAST_TX_OPTIONS && LWIP_UDP
        case IPV6_MULTICAST_HOPS: {
          int ttl;
          LWIP_SOCKOPT_CHECK_OPTLEN_CONN_PCB(sock, optlen, int);
          ttl = *(const int *)optval;
          /* RFC3493 section 5.2 specifies that argument to IPV6_MULTICAST_HOPS must be
           * (pointer to) int. -1 Is a valid option meaning "use system default"
           */
          if (ttl < -1 || ttl > 255) {
              LWIP_DEBUGF(SOCKETS_DEBUG, ("lwip_hook_setsockopt(%d, IPPROTO_IPV6, \
                                          IPV6_MULTICAST_HOPS), ttl->%d\n", s, ttl));
              done_socket(sock);
              *err = EINVAL;
              break;
          }

          if (NETCONNTYPE_GROUP(netconn_type((sock)->conn)) == NETCONN_UDP) {
              if (ttl == -1)
                  ttl = UDP_TTL;
              udp_set_multicast_ttl(sock->conn->pcb.udp, (u8_t)ttl);
          } else {
              done_socket(sock);
              *err = ENOPROTOOPT;
          }
          break;
        }
        case IPV6_MULTICAST_IF: {
          unsigned int opt;
          LWIP_SOCKOPT_CHECK_OPTLEN_CONN_PCB(sock, optlen, unsigned int);
          /* RFC3493 section 5.2 specifies that argument to IPV6_MULTICAST_IF
           * must be (pointer to) unsigned int.
           */
          opt = *(const unsigned int *)optval;
          if (opt > 255 ||
              opt == NETIF_NO_INDEX ||
              netif_get_by_index(opt) == NULL) {
              done_socket(sock);
              *err = EINVAL;
              LWIP_DEBUGF(SOCKETS_DEBUG, ("lwip_hook_setsockopt(%d, IPPROTO_IPV6, \
                                          IPV6_MULTICAST_IF), NETIF INDEX ERROR %d\n", s, opt));
              break;
          }
          if (NETCONNTYPE_GROUP(netconn_type((sock)->conn)) == NETCONN_UDP) {
              udp_set_multicast_netif_index(sock->conn->pcb.udp, (u8_t)opt);
          } else {
              done_socket(sock);
              *err = ENOPROTOOPT;
          }
          break;
        }
        case IPV6_MULTICAST_LOOP: {
          int opt;
          LWIP_SOCKOPT_CHECK_OPTLEN_CONN_PCB(sock, optlen, int);
          /* RFC3493 section 5.2 specifies that argument to IPV6_MULTICAST_LOOP
           * must be (pointer to) int. It also states explicitly that any other
           * value than 0 or 1 must be refused.
           */
          opt = *(const int *)optval;
          if (opt != 0 && opt != 1) {
              done_socket(sock);
              *err = EINVAL;
              LWIP_DEBUGF(SOCKETS_DEBUG, ("lwip_hook_setsockopt(%d, IPPROTO_IPV6, \
                                          IPV6_MULTICAST_LOOP), OPTVAL %d\n", s, opt));
              break;
          }
          if (NETCONNTYPE_GROUP(netconn_type((sock)->conn)) == NETCONN_UDP) {
              if (opt) {
                udp_set_flags(sock->conn->pcb.udp, UDP_FLAGS_MULTICAST_LOOP);
              } else {
                udp_clear_flags(sock->conn->pcb.udp, UDP_FLAGS_MULTICAST_LOOP);
              }
          } else {
              done_socket(sock);
              *err = ENOPROTOOPT;
          }
          break;
        }
        default: {
          LWIP_DEBUGF(SOCKETS_DEBUG, ("lwip_hook_setsockopt(%d, IPPROTO_IPV6, UNIMPL: \
                                      optname=0x%x, ..)\n", s, optname));
          ret = 0;
          break;
        }
#endif /* LWIP_MULTICAST_TX_OPTIONS && LWIP_UDP */
      }
      break;
#endif /* LWIP_IPV6 */

#if __SET_MULTICAST_FILTER__ && __LWIP_SET_MUL_FILTER__
    case IPPROTO_IP:
      switch (optname) {
#if LWIP_IGMP
        case IP_ADD_MEMBERSHIP:
        case IP_DROP_MEMBERSHIP: {
          /* If this is a TCP or a RAW socket, ignore these options. */
          err_t igmp_err;
          const struct ip_mreq *imr = (const struct ip_mreq *)optval;
          ip4_addr_t if_addr;
          ip4_addr_t multi_addr;
          LWIP_SOCKOPT_CHECK_OPTLEN_CONN_PCB_TYPE(sock, optlen, struct ip_mreq, NETCONN_UDP);
          inet_addr_to_ip4addr(&if_addr, &imr->imr_interface);
          inet_addr_to_ip4addr(&multi_addr, &imr->imr_multiaddr);
          if (optname == IP_ADD_MEMBERSHIP) {
            if (!lwip_socket_register_membership(s, &if_addr, &multi_addr)) {
              /* cannot track membership (out of memory) */
              *err = ENOMEM;
              igmp_err = ERR_OK;
            } else {
              igmp_err = igmp_joingroup(&if_addr, &multi_addr);
              u8_t addr[6];
              /* Hash IP multicast address to MAC address.*/
              addr[0] = 0x01;
              addr[1] = 0x00;
              addr[2] = 0x5e;
              addr[3] = ip4_addr2(&multi_addr) & 0x7f;
              addr[4] = ip4_addr3(&multi_addr);
              addr[5] = ip4_addr4(&multi_addr);
              bwifi_set_multicast_filter(4, addr);
            }
          } else {
            igmp_err = igmp_leavegroup(&if_addr, &multi_addr);
            lwip_socket_unregister_membership(s, &if_addr, &multi_addr);
            u8_t addr[6];
            /* Hash IP multicast address to MAC address.*/
            addr[0] = 0x01;
            addr[1] = 0x00;
            addr[2] = 0x5e;
            addr[3] = ip4_addr2(&multi_addr) & 0x7f;
            addr[4] = ip4_addr3(&multi_addr);
            addr[5] = ip4_addr4(&multi_addr);
            bwifi_set_multicast_filter(5, addr);
          }
          if (igmp_err != ERR_OK) {
            *err = EADDRNOTAVAIL;
          }
          break;
        }
#endif /* LWIP_IGMP */
        default: {
          LWIP_DEBUGF(SOCKETS_DEBUG, ("lwip_hook_setsockopt(%d, IPPROTO_IPV6, UNIMPL: \
                                      optname=0x%x, ..)\n", s, optname));
          ret = 0;
          break;
        }
      }  /* switch (optname) */
      break;
#endif /* __SET_MULTICAST_FILTER__ && __LWIP_SET_MUL_FILTER__ */

    default: {
      LWIP_DEBUGF(SOCKETS_DEBUG, ("lwip_hook_setsockopt(%d, level=0x%x, UNIMPL: \
                                  optname=0x%x, ..)\n", s, level, optname));
      ret = 0;
      break;
    }
  }
  return ret;
#endif /* LWIP_HOOK_SETSOCKOPT_ADD || (__SET_MULTICAST_FILTER__ && __LWIP_SET_MUL_FILTER__) */
  return 0;
}
#endif /* LWIP_SOCKET */
#endif /* LWIP_HOOK_SOCKET */

#ifdef LWIP_HOOK_IP4_ROUTE_SRC
/** Hook function for IP4 route source address matching
 *  Iterates through all network interfaces to find the one whose IP address
 *  matches the specified source address and is in a valid link state.
 *  Called by the lwIP stack during IP routing decisions to determine
 *  which network interface to use for sending packets from the given source.
 *
 * @param src   source IP address to match against netif IP addresses;
 *              must not be NULL, returns NULL if NULL
 * @param dest  destination IP address (reserved for future use, unused
 *              in current implementation)
 *
 * @return matching netif pointer on success, NULL if no match or invalid params
 */
struct netif *
lwip_hook_ip4_route_src(const ip4_addr_t *src, const ip4_addr_t *dest)
{
  struct netif *netif;

  LWIP_UNUSED_ARG(dest);

  /* Validate parameter: cannot perform route matching with NULL src */
  if (src == NULL) {
    return NULL;
  }

  /* Iterate through the global netif list, checking each interface for a match */
  for (netif = netif_list; netif != NULL; netif = netif->next) {
    /* Skip loopback interfaces; they are not used for actual packet transmission */
    if (ip4_addr_isloopback(netif_ip4_addr(netif))) {
      continue;
    }
    /* Check if the interface meets all of the following conditions:
     * 1. Link layer is up (netif_is_link_up)
     * 2. Interface is enabled (netif_is_up)
     * 3. Interface has a non-zero IP address configured (!ip4_addr_isany_val)
     */
    if (netif_is_link_up(netif) && netif_is_up(netif) && !ip4_addr_isany_val(netif->ip_addr)) {
      /* Compare source address with current interface IP; if matched, this is the route egress */
      if (ip4_addr_cmp(src, netif_ip4_addr(netif))) {
        return netif;
      }
    }
  }

  /* No matching interface found after traversing all netifs */
  return NULL;
}
#endif /* LWIP_HOOK_IP4_ROUTE_SRC */
