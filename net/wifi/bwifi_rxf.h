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

#ifndef BWIFI_RXF_H
#define BWIFI_RXF_H

#include "bwifi_hal.h"

/* This macro is consistent with RXF_INVALID_OFFLOAD_IDX in rwnx_filter.h */
#define BWIFI_RXF_INVALID_OFFLOAD_IDX             (0xff)
/* This macro is consistent with RXF_OFFLOAD_FUNC_MAX in rwnx_filter.h */
#define BWIFI_RXF_OFFLOAD_FUNC_MAX                (8)
/* This macro is consistent with ARP_OFFLOAD_FUNC_IDX in rwnx_filter.h */
#define BWIFI_ARP_OFFLOAD_FUNC_IDX                (0)
/* This macro is consistent with NS_OFFLOAD_FUNC_IDX in rwnx_filter.h */
#define BWIFI_NS_OFFLOAD_FUNC_IDX                 (1)
/* This macro is consistent with GTK_OFFLOAD_FUNC_IDX in rwnx_filter.h */
#define BWIFI_GTK_OFFLOAD_FUNC_IDX                (2)
/* This macro is consistent with IGMP_OFFLOAD_FUNC_IDX in rwnx_filter.h */
#define BWIFI_IGMP_OFFLOAD_FUNC_IDX               (3)

/* This macro is consistent with IGMP_OFFLOAD_MAX_GROUPS in rwnx_filter.h */
#define BWIFI_IGMP_OFFLOAD_MAX_GROUPS             (3)

/* IP protocol type
 * BWIFI_IP_PROT_ICMP: ICMP protocol
 * BWIFI_IP_PROT_IGMP: IGMP protocol
 * BWIFI_IP_PROT_TCP: TCP protocol
 * BWIFI_IP_PROT_UDP: UDP protocol
 * BWIFI_IP_PROT_GRE: GRE protocol
 * BWIFI_IP_PROT_ICMP6: ICMPv6 protocol
 */
#define BWIFI_IP_PROT_ICMP        0x1
#define BWIFI_IP_PROT_IGMP        0x2
#define BWIFI_IP_PROT_TCP         0x6
#define BWIFI_IP_PROT_UDP         0x11
#define BWIFI_IP_PROT_GRE         0x2f
#define BWIFI_IP_PROT_ICMP6       0x3a

/* ARP protocol opcodes
 * BWIFI_ARPOP_REQUEST：ARP request
 * BWIFI_ARPOP_REPL：ARP reply
 * BWIFI_ARPOP_RREQUEST: RARP request
 * BWIFI_ARPOP_RREPLY: RARP reply
 * BWIFI_ARPOP_InREQUEST: InARP request
 * BWIFI_ARPOP_InREPLY: InARP reply
 * BWIFI_ARPOP_NAK: (ATM)ARP NAK
 */
#define BWIFI_ARPOP_REQUEST       1
#define BWIFI_ARPOP_REPL          2
#define BWIFI_ARPOP_RREQUEST      3
#define BWIFI_ARPOP_RREPLY        4
#define BWIFI_ARPOP_InREQUEST     8
#define BWIFI_ARPOP_InREPLY       9
#define BWIFI_ARPOP_NAK           10

/* The rx filter type */
enum bwifi_rxf_type {
    BWIFI_RXF_TYPE_MAC_DA = 0,
    BWIFI_RXF_TYPE_MAC_SA,
    BWIFI_RXF_TYPE_ETH_TYPE,
    BWIFI_RXF_TYPE_IPV4_SRC,
    BWIFI_RXF_TYPE_IPV4_DST,
    BWIFI_RXF_TYPE_IPV4_PROTO,
    BWIFI_RXF_TYPE_IPV4_ARP,
    BWIFI_RXF_TYPE_IPV4_IGMP_OFFLOAD,
    BWIFI_RXF_TYPE_IPV4_UDP_DST_SINGLE,
    BWIFI_RXF_TYPE_IPV4_UDP_DST_RANGE,
    BWIFI_RXF_TYPE_IPV4_UDP_SRC_SINGLE,
    BWIFI_RXF_TYPE_IPV4_UDP_SRC_RANGE,
    BWIFI_RXF_TYPE_IPV4_TCP_DST_SINGLE,
    BWIFI_RXF_TYPE_IPV4_TCP_DST_RANGE,
    BWIFI_RXF_TYPE_IPV4_TCP_SRC_SINGLE,
    BWIFI_RXF_TYPE_IPV4_TCP_SRC_RANGE,
    BWIFI_RXF_TYPE_IPV4_UDP_SRC_AND_DST_SINGLE,
    BWIFI_RXF_TYPE_IPV4_TCP_SRC_AND_DST_SINGLE,
    BWIFI_RXF_TYPE_IPV4_MULTICAST,
    BWIFI_RXF_TYPE_IPV6_MULTICAST,
    BWIFI_RXF_TYPE_ALL_MULTICAST,
    BWIFI_RXF_TYPE_ALL_MULTICAST_EXCLUDE_BOARDCAST,
    BWIFI_RXF_TYPE_MAGIC_PACKET,
    BWIFI_RXF_TYPE_PATTERN,
    BWIFI_RXF_TYPE_MISMATCH_ACTION,
    BWIFI_RXF_TYPE_MAX
};

/* This enumeration is consistent with enum rwnx_filter_match_mode in rwnx_filter.h */
enum bwifi_rxf_match_mode {
    BWIFI_RXF_MATCH_MODE_EQUAL = 0,
    BWIFI_RXF_MATCH_MODE_NOT_EQUAL,
    BWIFI_RXF_MATCH_MODE_RANGE,
    BWIFI_RXF_MATCH_MODE_OUT_OF_RANGE,
    BWIFI_RXF_MATCH_MODE_MAX,
};

/* This enumeration is consistent with enum bwifi_rxf_action_type in rwnx_filter.h */
enum bwifi_rxf_action_type {
    BWIFI_RXF_ACTION_TYPE_ACCEPT = 0,
    BWIFI_RXF_ACTION_TYPE_REJECT,
    BWIFI_RXF_ACTION_TYPE_CONTINUE,
    BWIFI_RXF_ACTION_TYPE_MISMATCH,
    BWIFI_RXF_ACTION_TYPE_ACTION_MAX,
};

/* This enumeration is consistent with enum bwifi_filter_action_type in rwnx_filter.h */
enum bwifi_filter_action_type {
    BWIFI_FILTER_ACTION_TYPE_DISCARD,
    BWIFI_FILTER_ACTION_TYPE_COALESCING,
    BWIFI_FILTER_ACTION_TYPE_WAKEONLAN,
    BWIFI_FILTER_ACTION_TYPE_ACCEPT
};

/* This structure is consistent with struct igmp_offload_cfg in rwnx_filter.h */
struct bwifi_igmp_offload_cfg {
    uint32_t local_ip;
    uint8_t num_groups;
    uint32_t groups[BWIFI_IGMP_OFFLOAD_MAX_GROUPS];
};

/* The common part of rx filter item */
struct bwifi_rxf_common_item {
    uint8_t type;
    uint16_t len;
    uint8_t vif_idx;
    uint8_t match_mode;
    uint8_t action;
};

/* The rx filter item for mac da/sa address */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    struct bwifi_mac_addr addr;
} BWIFI_RXF_ITEM_MAC_ADDR_T;

/* The rx filter item for ethernet header type */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    uint16_t eth_type;
} BWIFI_RXF_ITEM_ETH_TYPE_T;

/* The rx filter item for ipv4 ip da/sa address */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    uint32_t ip;
} BWIFI_RXF_ITEM_IPV4_ADDR_T;

/* The rx filter item for ipv4 protocol */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    uint8_t proto;
} BWIFI_RXF_ITEM_IPV4_PROTO_T;

/* The rx filter item for arp frame, such as arp request offload,
 * dropping arp frames with specified operation, etc
 */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    uint16_t arp_op;
    uint8_t offload_idx;
    uint32_t ip;
} BWIFI_RXF_ITEM_ARP_T;

/* The rx filter item for IGMP offload */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    uint8_t offload_idx;
    struct bwifi_igmp_offload_cfg cfg;
} BWIFI_RXF_ITEM_IPV4_IGMP_OFFLOAD_T;

/* The rx filter item for ipv4 tcp/udp src/dst port single match
 */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    uint16_t port;
} BWIFI_RXF_ITEM_IPV4_PORT_SINGLE_T;

/* The rx filter item for ipv4 tcp/udp src/dst port range match
 */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    uint16_t s_port;
    uint16_t d_port;
} BWIFI_RXF_ITEM_IPV4_PORT_RANGE_T;

/* The rx filter item for ipv4 tcp/udp src and dst port match
 */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    uint16_t s_port;
    uint16_t d_port;
} BWIFI_RXF_ITEM_IPV4_PORT_SRC_AND_DST_T;

/* The rx filter item for multicast */
typedef struct bwifi_rxf_common_item BWIFI_RXF_ITEM_MULTICAST_T;

/* The rx filter item for magic packets */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    struct bwifi_mac_addr addr;
} BWIFI_RXF_ITEM_MAGIC_PKT_T;

/* The rx filter item for packet pattern */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    int pkt_offset; // packet offset (in bytes)
    int pattern_len; // length of pattern (in bytes)
    // sequentially containing of mask and pattern:
    // 1. mask: bitmask where to match pattern and where to ignore bytes,
    // one bit per byte, in same format as nl80211
    // 2. pattern: bytes to match where bitmask is 1
} BWIFI_RXF_ITEM_PATTERN_T;

/* The rx filter item for changing mismatch action */
typedef struct {
    struct bwifi_rxf_common_item common_item;
    uint8_t mismatch_action;
} BWIFI_RXF_ITEM_MISMATCH_ACTION_T;

#ifdef __RXF_HELPER__
/* Rx filter add item */
int bwifi_rxf_add_mac_addr(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                           struct bwifi_mac_addr *addr, uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_eth_type(uint8_t *buf, const int max_size, uint8_t if_type,
                           uint16_t eth_type, uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_ipv4_addr(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                            uint32_t ip, uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_ipv4_proto(uint8_t *buf, const int max_size, uint8_t if_type,
                             uint8_t proto, uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_ipv4_arp(uint8_t *buf, const int max_size, uint8_t if_type, uint16_t arp_op,
                           uint8_t offload_idx, uint32_t ip, uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_ipv4_igmp_offload(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t offload_idx,
                                    struct bwifi_igmp_offload_cfg *cfg);
int bwifi_rxf_add_ipv4_port_single(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                                   uint16_t port, uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_ipv4_port_range(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                                  uint16_t s_port, uint16_t d_port, uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_ipv4_port_srt_and_dst(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                                        uint16_t s_port, uint16_t d_port, uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_multicast(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                            uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_magic_pkt(uint8_t *buf, const int max_size, uint8_t if_type, struct bwifi_mac_addr *addr,
                            uint8_t match_mode, uint8_t action);
int bwifi_rxf_add_pattern(uint8_t *buf, const int max_size, uint8_t if_type, int pkt_offset, int pattern_len,
                          const uint8_t *mask, const uint8_t *pattern, uint8_t match_mode, uint8_t action);
int bwifi_rxf_change_mismatch_action(uint8_t *buf, const int max_size, uint8_t mismatch_action);

/* Rx filter control */
int bwifi_rxf_enable(uint8_t en);
int bwifi_rxf_update(uint8_t *buf, uint16_t len);
#endif

#endif /* BWIFI_RXF_H */
