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

#ifndef NET_DEF_H_
#define NET_DEF_H_

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include "net_list.h"
#include "net_memory.h"
#include "lwip/tcpip.h"
#include "lwip/stats.h"
#include "lwip/prot/ethernet.h"
#include "lwip/prot/ip4.h"
#include "hal_location.h"

#ifdef NET_BUF_IN_PSRAM
#define NET_BUF_LOC PSRAM_NC_BSS_LOC __ALIGNED(64)
#else
#define NET_BUF_LOC SRAM_BSS_LOC
#endif

/*
 * DEFINITIONS
 ****************************************************************************************
 */
/// Net interface
typedef struct netif        net_if_t;

/// Net buffer
struct net_buf_struct {
#if defined(WIFI_NETBUF_PREALLOC)
    struct pbuf_custom p;
#else
    struct pbuf p;
#endif

    /// Customized control field, inside PBUF_LINK_ENCAPSULATION_HLEN for TX packet.
    struct qlist_hdr hdr;
    uint16_t used_len;
    uint16_t tx_headroom;
    uint32_t hostid;
#ifdef RNDIS_V2
    uint32_t reserved;
#endif
    /// Packet data starts at contiguous memory after reserved headroom,
    /// pointed by pbuf->payload.
};

typedef struct net_buf_struct net_buf_tx_t;
typedef struct net_buf_struct net_buf_rx_t;

static __inline net_buf_tx_t *net_buf_tx_alloc(uint16_t size)
{
    net_buf_tx_t *buf;

    buf = (net_buf_tx_t *)pbuf_alloc(PBUF_RAW_TX, size, PBUF_RAM);
    if (buf)
        buf->used_len = 0;
    return buf;
}

#if defined(WIFI_NETBUF_PREALLOC)
#define NETBUF_RX_ALLOC_LEN ((u16_t)(LWIP_MEM_ALIGN_SIZE(sizeof(net_buf_rx_t)) + WIFI_RX_NETBUF_PREALLOC_SIZE))
#define NETBUF_CTRLFLD      (sizeof(struct net_buf_struct) - sizeof(struct pbuf_custom))

typedef net_buf_rx_t *(*rxbuf_alloc_cb)(void);
typedef void (*rxbuf_free_cb)(net_buf_rx_t *buf);

extern rxbuf_alloc_cb rxbuf_alloc;
extern rxbuf_free_cb rxbuf_free;

#define NETBUF_RX_REGISTER_CB(alloc, free)           \
({                                                   \
    rxbuf_alloc = alloc;                             \
    rxbuf_free = free;                               \
})
#define NETBUF_RX_UNREGISTER_CB()                    \
({                                                   \
    rxbuf_alloc = NULL;                              \
    rxbuf_free = NULL;                               \
})

static __inline void net_buf_rx_free(struct pbuf *buf)
{
    if (rxbuf_free)
        rxbuf_free((net_buf_rx_t *)buf);
}

static __inline net_buf_rx_t *net_buf_rx_alloc(uint16_t size)
{
    net_buf_rx_t *buf;

    if (!rxbuf_alloc)
        return NULL;

    buf = rxbuf_alloc();
    if (buf) {
        pbuf_alloced_custom(PBUF_RAW, size, PBUF_RAM, &buf->p,
                            LWIP_MEM_ALIGN((void *)(buf + 1)),
                            NETBUF_RX_ALLOC_LEN - LWIP_MEM_ALIGN_SIZE(sizeof(net_buf_rx_t)));
        buf->p.custom_free_function = net_buf_rx_free;
        buf->used_len = 0;
    }
    return buf;
}
#else
#define NETBUF_CTRLFLD (sizeof(struct net_buf_struct) - sizeof(struct pbuf))

static __inline net_buf_rx_t *net_buf_rx_alloc(uint16_t size)
{
    net_buf_rx_t *buf;

    buf = (net_buf_rx_t *)pbuf_alloc(PBUF_RAW, size + NETBUF_CTRLFLD, PBUF_RAM);
    if (buf) {
        pbuf_remove_header((struct pbuf *)buf, NETBUF_CTRLFLD);
        buf->used_len = 0;
    }
    return buf;
}
#endif

static __inline void *net_buf_pull(struct net_buf_struct *buf, uint16_t len)
{
    struct pbuf *p_buf = (struct pbuf *)buf;
    if (pbuf_remove_header(p_buf, len) == 0)
        buf->used_len -= len;
    return p_buf->payload;
}

static __inline void *net_buf_push(struct net_buf_struct *buf, uint16_t len)
{
    struct pbuf *p_buf = (struct pbuf *)buf;
    if (pbuf_add_header(p_buf, len) == 0)
        buf->used_len += len;
    return p_buf->payload;
}

static __inline void *net_buf_put(struct net_buf_struct *buf, uint16_t len)
{
    void *p = (uint8_t *)(((struct pbuf *)buf)->payload) + buf->used_len;
    buf->used_len += len;
    return p;
}

static __inline struct net_buf_struct *net_buf_copy(const struct net_buf_struct *buf)
{
    struct net_buf_struct *n = (struct net_buf_struct *)pbuf_alloc(PBUF_TRANSPORT, buf->used_len, PBUF_RAM);
    err_t err;

    if (!n)
        return NULL;

    n->used_len = buf->used_len;
    err = pbuf_copy((struct pbuf *)n, (struct pbuf *)buf);
    if (err != ERR_OK) {
        pbuf_free((struct pbuf *)n);
        LWIP_ASSERT("err != ERR_OK", err != ERR_OK);
    }

    return n;
}

static __inline net_buf_tx_t *net_buf_linklayer_alloc(uint16_t size)
{
    net_buf_tx_t *buf;

    buf = (net_buf_tx_t *)pbuf_alloc(PBUF_LINK, size, PBUF_RAM);
    if (buf)
        buf->used_len = 0;
    return buf;
}

static __inline void net_buf_update_len(const struct net_buf_struct *buf, u16_t len)
{
    ((struct pbuf *)buf)->tot_len = len;
    ((struct pbuf *)buf)->len = len;
}

#define NETBUF_PAYLOAD(buf) (((struct pbuf *)buf)->payload)
#define NETBUF_PAYLOAD_SIZE(buf) ((struct pbuf *)buf)->len
#define NETBUF_PAYLOAD_LEN(buf) (buf)->used_len

#define NETBUF_PAYLOAD_UPDATE(buf, ptr) (((struct pbuf *)buf)->payload = ptr)
#define NETBUF_PAYLOAD_LEN_UPDATE(buf, len) ((buf)->used_len = len)

#define NETBUF_HDR(buf) &((buf)->hdr)
#define NETBUF_GET_PTR(list) container_of(list, struct net_buf_struct, hdr)
#define NETBUF_ID(buf) (buf)->hostid
#define NETBUF_TX_HEADROOM(buf) (buf)->tx_headroom

#define NETBUF_TX_ALLOC(size) net_buf_tx_alloc(size)
#define NETBUF_TX_LINKLAYER_ALLOC(size) net_buf_linklayer_alloc(size)
#define NETBUF_RX_ALLOC(size) net_buf_rx_alloc(size)
#define NETBUF_FREE(buf) pbuf_free((struct pbuf *)buf)

#define NETBUF_RESERVE(buf, len) pbuf_remove_header((struct pbuf *)buf, len)
#define NETBUF_PULL(buf, len) net_buf_pull(buf, len)
#define NETBUF_PUSH(buf, len) net_buf_push(buf, len)
#define NETBUF_PUT(buf, len) net_buf_put(buf, len)
#define NETBUF_COPY(buf) net_buf_copy(buf)
#define NETBUF_TRIM(buf, len) net_buf_update_len(buf, len)

/// Traffic flow control
#define NETBUF_MEM_USED (STATS_GET(mem).used)
#ifdef LWIP_MEM_USER_TRACK
#define NETBUF_MEM_TASK_USED (STATS_GET(mem).task_used)
#endif

#ifndef NETBUF_RX_THRESHOLD
#define NETBUF_RX_THRESHOLD (200*1024)
#endif

#ifndef NETBUF_TX_THRESHOLD
#define NETBUF_TX_THRESHOLD (200*1024)
#endif

#ifndef NETBUF_RX_ALLOC_RETRY
#define NETBUF_RX_ALLOC_RETRY    10
#endif

#ifndef NETBUF_TX_ALLOC_RETRY
#define NETBUF_TX_ALLOC_RETRY    50
#endif

#ifndef NETBUF_RX_ALLOC_WAIT_MS
#define NETBUF_RX_ALLOC_WAIT_MS   5
#endif

#ifndef NETBUF_TX_ALLOC_WAIT_MS
#define NETBUF_TX_ALLOC_WAIT_MS  10
#endif

/// Ethernet header adaption
#define NET_AL_ETHER_HDR_LEN      SIZEOF_ETH_HDR
#define NET_AL_LINKLAYER_LEN      (40)

/// 802.2 Ethernet definitions
/// Ethernet MTU
#define LLC_ETHER_MTU                1500
/// EtherType values
#define LLC_ETHERTYPE_IP             0x0800
#define LLC_ETHERTYPE_ARP            0x0806
#define LLC_ETHERTYPE_TDLS           0x890D
#define LLC_ETHERTYPE_PAE            0x888E
#define LLC_ETHERTYPE_IPX            0x8137

struct llc_snap_short
{
    /// DSAP + SSAP fieldsr
    uint16_t dsap_ssap;
    /// LLC control + OUI byte 0
    uint16_t control_oui0;
    /// OUI bytes 1 and 2
    uint16_t oui1_2;
};

/// LLC/SNAP structure
struct llc_snap
{
    /// DSAP + SSAP fieldsr
    uint16_t dsap_ssap;
    /// LLC control + OUI byte 0
    uint16_t control_oui0;
    /// OUI bytes 1 and 2
    uint16_t oui1_2;
    /// Protocol
    uint16_t proto_id;
};

/// Maximum size of a interface name (including null character)
#define NET_AL_MAX_IFNAME 6

/**
 ****************************************************************************************
 * @brief Align val on the multiple of 4 equal or nearest higher.
 * @param[in] val Value to align.
 * @return Value aligned.
 ****************************************************************************************
 */
#define CO_ALIGN4_HI(val) (((val) + 3U) & ~(3U))

enum net_tx_result {
    NET_TX_OK    = 0,    /* driver took care of packet */
    NET_TX_BUSY  = 1,    /* driver tx path was busy*/
};



#endif // NET_DEF_H_
