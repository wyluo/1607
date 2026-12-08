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

#include "bwifi_rxf.h"
#include "bwifi_interface.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "errno.h"
#include "hal_trace.h"

static int bwifi_rxf_set_common_item(struct bwifi_rxf_common_item *item, uint8_t type, int len,
                                     uint8_t vif_idx, uint8_t match_mode, uint8_t action)
{
    /* Check if the rxf common parameters is valid */
    if ((!item) ||
        (type > BWIFI_RXF_TYPE_MAX) ||
        (len <= 0) ||
        (vif_idx >= WIFI_IF_MAX) ||
        (match_mode >= BWIFI_RXF_MATCH_MODE_MAX) ||
        (action >= BWIFI_RXF_ACTION_TYPE_ACTION_MAX)) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Update the rxf common parameters */
    item->type = type;
    item->len = len;
    item->vif_idx = vif_idx;
    item->match_mode = match_mode;
    item->action = action;

    return BWIFI_R_OK;
}

int bwifi_rxf_add_mac_addr(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                           struct bwifi_mac_addr *addr, uint8_t match_mode, uint8_t action)
{
    const int cur_size = sizeof(BWIFI_RXF_ITEM_MAC_ADDR_T);
    BWIFI_RXF_ITEM_MAC_ADDR_T *rxf_item = (BWIFI_RXF_ITEM_MAC_ADDR_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if ((rxf_type != BWIFI_RXF_TYPE_MAC_DA &&
         rxf_type != BWIFI_RXF_TYPE_MAC_SA) ||
        !addr) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    memcpy(&rxf_item->addr, addr, ETH_ALEN);

    return cur_size;
}

int bwifi_rxf_add_eth_type(uint8_t *buf, const int max_size, uint8_t if_type,
                           uint16_t eth_type, uint8_t match_mode, uint8_t action)
{
    const uint8_t rxf_type = BWIFI_RXF_TYPE_ETH_TYPE;
    const int cur_size = sizeof(BWIFI_RXF_ITEM_ETH_TYPE_T);
    BWIFI_RXF_ITEM_ETH_TYPE_T *rxf_item = (BWIFI_RXF_ITEM_ETH_TYPE_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    rxf_item->eth_type = eth_type;

    return cur_size;
}

int bwifi_rxf_add_ipv4_addr(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                            uint32_t ip, uint8_t match_mode, uint8_t action)
{
    const int cur_size = sizeof(BWIFI_RXF_ITEM_IPV4_ADDR_T);
    BWIFI_RXF_ITEM_IPV4_ADDR_T *rxf_item = (BWIFI_RXF_ITEM_IPV4_ADDR_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if (rxf_type != BWIFI_RXF_TYPE_IPV4_SRC &&
        rxf_type != BWIFI_RXF_TYPE_IPV4_DST) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    rxf_item->ip = ip;

    return cur_size;
}

int bwifi_rxf_add_ipv4_proto(uint8_t *buf, const int max_size, uint8_t if_type,
                             uint8_t proto, uint8_t match_mode, uint8_t action)
{
    const uint8_t rxf_type = BWIFI_RXF_TYPE_IPV4_PROTO;
    const int cur_size = sizeof(BWIFI_RXF_ITEM_IPV4_PROTO_T);
    BWIFI_RXF_ITEM_IPV4_PROTO_T *rxf_item = (BWIFI_RXF_ITEM_IPV4_PROTO_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    rxf_item->proto = proto;

    return cur_size;
}

int bwifi_rxf_add_ipv4_arp(uint8_t *buf, const int max_size, uint8_t if_type, uint16_t arp_op,
                           uint8_t offload_idx, uint32_t ip, uint8_t match_mode, uint8_t action)
{
    const uint8_t rxf_type = BWIFI_RXF_TYPE_IPV4_ARP;
    const int cur_size = sizeof(BWIFI_RXF_ITEM_ARP_T);
    BWIFI_RXF_ITEM_ARP_T *rxf_item = (BWIFI_RXF_ITEM_ARP_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if ((offload_idx >= BWIFI_RXF_OFFLOAD_FUNC_MAX ||
         arp_op != BWIFI_ARPOP_REQUEST ||
         ip == 0 ||
         match_mode != BWIFI_RXF_MATCH_MODE_EQUAL ||
         action != BWIFI_RXF_ACTION_TYPE_ACCEPT) &&
        (offload_idx != BWIFI_RXF_INVALID_OFFLOAD_IDX ||
         ip == 0)) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    rxf_item->arp_op = arp_op;
    rxf_item->offload_idx = offload_idx;
    rxf_item->ip = ip;

    return cur_size;
}

int bwifi_rxf_add_ipv4_igmp_offload(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t offload_idx,
                                    struct bwifi_igmp_offload_cfg *cfg)
{
    const uint8_t rxf_type = BWIFI_RXF_TYPE_IPV4_IGMP_OFFLOAD;
    const int cur_size = sizeof(BWIFI_RXF_ITEM_IPV4_IGMP_OFFLOAD_T);
    BWIFI_RXF_ITEM_IPV4_IGMP_OFFLOAD_T *rxf_item = (BWIFI_RXF_ITEM_IPV4_IGMP_OFFLOAD_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if (offload_idx >= BWIFI_RXF_OFFLOAD_FUNC_MAX ||
        !cfg || cfg->num_groups > BWIFI_IGMP_OFFLOAD_MAX_GROUPS) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type,
                                    BWIFI_RXF_MATCH_MODE_EQUAL,
                                    BWIFI_RXF_ACTION_TYPE_ACCEPT);
    if (ret) {
        return ret;
    }

    rxf_item->offload_idx = offload_idx;
    memcpy(&rxf_item->cfg, cfg, sizeof(struct bwifi_igmp_offload_cfg));

    return cur_size;
}

int bwifi_rxf_add_ipv4_port_single(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                                   uint16_t port, uint8_t match_mode, uint8_t action)
{
    const int cur_size = sizeof(BWIFI_RXF_ITEM_IPV4_PORT_SINGLE_T);
    BWIFI_RXF_ITEM_IPV4_PORT_SINGLE_T *rxf_item = (BWIFI_RXF_ITEM_IPV4_PORT_SINGLE_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if (rxf_type != BWIFI_RXF_TYPE_IPV4_UDP_DST_SINGLE &&
        rxf_type != BWIFI_RXF_TYPE_IPV4_UDP_SRC_SINGLE &&
        rxf_type != BWIFI_RXF_TYPE_IPV4_TCP_DST_SINGLE &&
        rxf_type != BWIFI_RXF_TYPE_IPV4_TCP_SRC_SINGLE) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    rxf_item->port = port;

    return cur_size;
}

int bwifi_rxf_add_ipv4_port_range(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                                  uint16_t s_port, uint16_t d_port, uint8_t match_mode, uint8_t action)
{
    const int cur_size = sizeof(BWIFI_RXF_ITEM_IPV4_PORT_RANGE_T);
    BWIFI_RXF_ITEM_IPV4_PORT_RANGE_T *rxf_item = (BWIFI_RXF_ITEM_IPV4_PORT_RANGE_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if ((rxf_type != BWIFI_RXF_TYPE_IPV4_UDP_DST_RANGE &&
         rxf_type != BWIFI_RXF_TYPE_IPV4_UDP_SRC_RANGE &&
         rxf_type != BWIFI_RXF_TYPE_IPV4_TCP_DST_RANGE &&
         rxf_type != BWIFI_RXF_TYPE_IPV4_TCP_SRC_RANGE) ||
        s_port >= d_port) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    rxf_item->s_port = s_port;
    rxf_item->d_port = d_port;

    return cur_size;
}

int bwifi_rxf_add_ipv4_port_srt_and_dst(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                                        uint16_t s_port, uint16_t d_port, uint8_t match_mode, uint8_t action)
{
    const int cur_size = sizeof(BWIFI_RXF_ITEM_IPV4_PORT_SRC_AND_DST_T);
    BWIFI_RXF_ITEM_IPV4_PORT_SRC_AND_DST_T *rxf_item = (BWIFI_RXF_ITEM_IPV4_PORT_SRC_AND_DST_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if (rxf_type != BWIFI_RXF_TYPE_IPV4_UDP_SRC_AND_DST_SINGLE &&
        rxf_type != BWIFI_RXF_TYPE_IPV4_TCP_SRC_AND_DST_SINGLE) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    rxf_item->s_port = s_port;
    rxf_item->d_port = d_port;

    return cur_size;
}

int bwifi_rxf_add_multicast(uint8_t *buf, const int max_size, uint8_t if_type, uint8_t rxf_type,
                            uint8_t match_mode, uint8_t action)
{
    const int cur_size = sizeof(BWIFI_RXF_ITEM_MULTICAST_T);
    BWIFI_RXF_ITEM_MULTICAST_T *rxf_item = (BWIFI_RXF_ITEM_MULTICAST_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if (((rxf_type != BWIFI_RXF_TYPE_IPV4_MULTICAST &&
          rxf_type != BWIFI_RXF_TYPE_IPV6_MULTICAST &&
          rxf_type != BWIFI_RXF_TYPE_ALL_MULTICAST) ||
         match_mode >= BWIFI_RXF_MATCH_MODE_MAX) &&
        (rxf_type != BWIFI_RXF_TYPE_ALL_MULTICAST_EXCLUDE_BOARDCAST ||
         match_mode != BWIFI_RXF_MATCH_MODE_EQUAL)) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item((struct bwifi_rxf_common_item *)rxf_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    return cur_size;
}

int bwifi_rxf_add_magic_pkt(uint8_t *buf, const int max_size, uint8_t if_type, struct bwifi_mac_addr *addr,
                            uint8_t match_mode, uint8_t action)
{
    const uint8_t rxf_type = BWIFI_RXF_TYPE_MAGIC_PACKET;
    const int cur_size = sizeof(BWIFI_RXF_ITEM_MAGIC_PKT_T);
    BWIFI_RXF_ITEM_MAGIC_PKT_T *rxf_item = (BWIFI_RXF_ITEM_MAGIC_PKT_T *)buf;
    int ret = 0;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if (match_mode != BWIFI_RXF_MATCH_MODE_EQUAL || !addr) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item(&rxf_item->common_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    memcpy(&rxf_item->addr, addr, ETH_ALEN);

    return cur_size;
}

int bwifi_rxf_add_pattern(uint8_t *buf, const int max_size, uint8_t if_type, int pkt_offset, int pattern_len,
                          const uint8_t *mask, const uint8_t *pattern, uint8_t match_mode, uint8_t action)
{
    const uint8_t rxf_type = BWIFI_RXF_TYPE_PATTERN;
    const int cur_size = sizeof(BWIFI_RXF_ITEM_PATTERN_T) + (pattern_len << 1);
    BWIFI_RXF_ITEM_PATTERN_T *rxf_item = (BWIFI_RXF_ITEM_PATTERN_T *)buf;
    uint8_t *mask_and_pattern = (uint8_t *)(rxf_item + 1);
    int ret = 0;

    /* Check if the rxf private parameters is valid */
    if (pkt_offset < 0 || pattern_len <= 0 || !mask || !pattern) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Set the content of rx filter item */
    ret = bwifi_rxf_set_common_item((struct bwifi_rxf_common_item *)rxf_item, rxf_type,
                                    cur_size, if_type, match_mode, action);
    if (ret) {
        return ret;
    }

    rxf_item->pkt_offset = pkt_offset;
    rxf_item->pattern_len = pattern_len;
    memcpy(mask_and_pattern, mask, pattern_len);
    memcpy(mask_and_pattern + pattern_len, pattern, pattern_len);

    return cur_size;
}

int bwifi_rxf_change_mismatch_action(uint8_t *buf, const int max_size, uint8_t mismatch_action)
{
    const uint8_t rxf_type = BWIFI_RXF_TYPE_MISMATCH_ACTION;
    const int cur_size = sizeof(BWIFI_RXF_ITEM_MISMATCH_ACTION_T);
    BWIFI_RXF_ITEM_MISMATCH_ACTION_T *rxf_item = (BWIFI_RXF_ITEM_MISMATCH_ACTION_T *)buf;

    /* Check if the rxf buffer is invalid */
    if (!buf || max_size <= 0) {
        return BWIFI_R_INVALID_ARG;
    }
    if (cur_size > max_size) {
        return BWIFI_R_MEMORY_ERROR;
    }

    /* Check if the rxf private parameters is valid */
    if (mismatch_action != BWIFI_FILTER_ACTION_TYPE_DISCARD &&
        mismatch_action != BWIFI_FILTER_ACTION_TYPE_ACCEPT) {
        return BWIFI_R_INVALID_ARG;
    }

    /* Set the content of rx filter item */
    rxf_item->common_item.type = rxf_type;
    rxf_item->common_item.len = cur_size;
    rxf_item->mismatch_action = mismatch_action;

    return cur_size;
}

int bwifi_rxf_enable(uint8_t en)
{
    return BWIFI_HAL_API_CALL(rxf_enable, en);
}

int bwifi_rxf_update(uint8_t *buf, uint16_t len)
{
    if ((!buf || !len) && (buf || len)) {
        return BWIFI_R_INVALID_ARG;
    }

    return BWIFI_HAL_API_CALL(rxf_update, buf, len);
}
