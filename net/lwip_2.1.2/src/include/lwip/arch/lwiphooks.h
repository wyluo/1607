/**
  ******************************************************************************
  * Copyright 2015-2019 BES.
  * All rights reserved. All unpublished rights reserved.
  *
  * @file    lwip_hooks.h
  * @author  BES Firm Team(Shanghai, China)
  * @version V1.0.0
  * @date    7/20/2022
  * @brief   lwIP Hooks Configuration.
  *          Hooks are undefined by default, define them to a function if you need them. Declare
  *          your hook function prototypes in there, you may also \#include all headers providing
  *          data types that are need in this file.
  ******************************************************************************
  */

#ifndef __LWIPHOOKS_H__
#define __LWIPHOOKS_H__

#if (WIFI_STACK_VER == 2) && !defined(FHOST_MASTER)
#define LWIP_HOOK_UNKNOWN_ETH_PROTOCOL  net_eth_receive

/**
 ****************************************************************************************
 * @brief LWIP hook to process ethernet packet not supported.
 *
 * Check if a socket has been created for this (netif, ethertype) couple.
 * If so push the buffer in the socket buffer list. (no buffer copy is done)
 *
 * @param[in] pbuf  Buffer containing the ethernet frame
 * @param[in] netif Pointer to the network interface that received the frame
 *
 * @return ERR_OK if a L2 socket exist for this frame and buffer has been successfully
 * pushed, ERR_MEM/ERR_VAL otherwise.
 ****************************************************************************************
 */
err_t net_eth_receive(struct pbuf *pbuf, struct netif *netif);
#endif /* WIFI_STACK_VER == 2 */

#ifdef LWIP_HOOK_SOCKET
#include "lwip/sockets.h"
#include "lwip/priv/sockets_priv.h"

int lwip_hook_sockets_setsockopt(int s, struct lwip_sock *sock, int level, int optname,
                                 const void *optval, socklen_t optlen, int *err);

#define LWIP_HOOK_SOCKETS_SETSOCKOPT(s, sock, level, optname, optval, optlen, err) \
        lwip_hook_sockets_setsockopt(s, sock, level, optname, optval, optlen, err)
#endif /* LWIP_HOOK_SOCKET */

#ifdef LWIP_HOOK_IP4_ROUTE_SRC
struct netif *
lwip_hook_ip4_route_src(const ip4_addr_t *src, const ip4_addr_t *dest);
#endif

#endif /* __LWIPHOOKS_H__ */
