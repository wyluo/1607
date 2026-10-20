/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef WIFI_RPMSG_MSG_H
#define WIFI_RPMSG_MSG_H

#include "os/list.h"
#include "hal_cmu.h"

#define WIFI_ENTER_NORMAL_MODE   (1 << 0)
#define WIFI_ENTER_RF_TEST_MODE  (1 << 1)

/* The length of rpmsg data header
 * 2 Bytes for data real len,
 * 1 Byte for msg type,
 * 1 Byte reserved now,
 * 4 Byte for msg and its type.
 */
#define RPMSG_DATA_HEADER_LEN   (8)

/* The length of rpmsg control header
 * 4 bits for control type,
 * 12 bits for totol length of rpmsg header,
 */
#define RPMSG_CTRL_HDR_LEN      (4)

/* The length of rpmsg management header,
 * which consists of data header and control header
 */
#define RPMSG_TOTAL_HDR_LEN     (RPMSG_CTRL_HDR_LEN + RPMSG_DATA_HEADER_LEN)

/* The size of rpmsg management data buffer */
#define RPMSG_IF_MGMT_SIZE      (512)

/* The maximum count of management messages concurrently sent by the rpmsg device */
#define RPMSG_IF_DEVICE_MGMT_QUOTA       (RPMSG_DEVICE_MGMT_QUOTA)

/* The maximum count of data transmission and reception that rpmsg can process concurrently */
#define RPMSG_IF_HOST_RING_FIFO_CNT      (RPMSG_HOST_RING_FIFO_CNT)

#if defined(CONFIG_BES_WIFI_RPMSG_ZERO_COPY)
/* The rpmsg data transmission buffer structural diagram
 *
 * |<--------CONFIG_IOB_BUFSIZE--------->|
 * |<--CONFIG_NET_LL_GUARDSIZE-->|
 *                       <--14--->       |
 * |    net_buf_struct   |eth_hdr|payload|
 */

/* The maximum aggregation count for host and device rpmsg transmission */
#define RPMSG_IF_HOST_AGGR_TX_CNT_MAX     (60)
#define RPMSG_IF_DEVICE_AGGR_TX_CNT_MAX   (60)

/* The count of rpmsg management transmission buffer */
#define RPMSG_IF_MGMT_CNT                 (2)

/* The count of rpmsg data transmission buffer */
#define RPMSG_IF_DATA_CNT                 (RPMSG_DEVICE_IF_DATA_CNT)

/* The size of rpmsg data buffer */
#define RPMSG_IF_DATA_SIZE                (RPMSG_IOB_BUFSIZE)
#elif defined(WIFI_RPMSG_DEVICE_TX_PREALLOC)
/* The rpmsg data transmission buffer structural diagram
 *
 * |<-----------------------CONFIG_IOB_BUFSIZE------------------------------------------------>|
 * |<--CONFIG_NET_LL_GUARDSIZE-->|
 *                       <--14--->       |<-------4------->|<-------2------->|<------8-------->|
 * |    net_buf_struct   |eth_hdr|payload|   pkt_pointer   |rpmsg_ctrl_header|rpmsg_data_header|
 * ↑(apc1_oft = 0)       ↑(apc0_oft = 0)
 */

/* The count of rpmsg management transmission buffer */
#define RPMSG_IF_MGMT_CNT                 (4)

/* The count of rpmsg data transmission buffer */
#define RPMSG_IF_DATA_CNT                 (8)

/* The offset of the data buffer in rpmsg data transmission buffer,
   with the offset based apc1_oft */
#define RPMSG_IF_DATA_BUF_OFT             (RPMSG_NET_LL_GUARDSIZE - 14)

/* The size of rpmsg data buffer */
#define RPMSG_IF_DATA_SIZE                (RPMSG_IOB_BUFSIZE - RPMSG_IF_DATA_BUF_OFT)

/* The offset of the stored pkt_pointer in the rpmsg data transmission buffer,
   with the offset based apc0_oft */
#define RPMSG_IF_APC0_PKT_PTR_OFT_TO_TAIL (RPMSG_IF_DATA_SIZE - (RPMSG_TOTAL_HDR_LEN + 4))

/* The offset of the stored pkt_pointer in the rpmsg data transmission buffer,
   with the offset based apc1_oft*/
#define RPMSG_IF_APC1_PKT_PTR_OFT_TO_TAIL (RPMSG_IOB_BUFSIZE - (RPMSG_TOTAL_HDR_LEN + 4))

#define RPMSG_BUF_OFFSET(buf, oft)        ((uint8_t *)buf + oft)
#else
/* The rpmsg data transmission buffer structural diagram
 *
 * |<-----------------------CONFIG_IOB_BUFSIZE------------------------------>|
 * |<--CONFIG_NET_LL_GUARDSIZE-->|
 *                       <--14--->       |<-------2------->|<------8-------->|
 * |    net_buf_struct   |eth_hdr|payload|rpmsg_ctrl_header|rpmsg_data_header|
 */

/* The count of rpmsg management transmission buffer */
#define RPMSG_IF_MGMT_CNT                 (4)

/* The count of rpmsg data transmission buffer */
#define RPMSG_IF_DATA_CNT                 (8)

#if (WIFI_STACK_VER == 2)
/* The size of rpmsg data buffer */
#define RPMSG_IF_DATA_SIZE                (1600 + RPMSG_TOTAL_HDR_LEN)
#else
#define RPMSG_IF_DATA_SIZE                (1546 + RPMSG_TOTAL_HDR_LEN)
#endif
#endif

/*
 * rpmsg data header control type
 */
enum IF_RMPSG_DATA_HDR_CTRL_TYPE {
    /* Not used */
    IF_RMPSG_DATA_HDR_CTRL_TYPE_UNUSED = 0,
    /* Tx data */
    IF_RMPSG_DATA_HDR_CTRL_TYPE_TX_DATA,
    /* Tx reuse rx buffer,
       e.g. icmp reply use the rx buf of icmp request */
    IF_RMPSG_DATA_HDR_CTRL_TYPE_TX_REUSE_RX_BUF,
    /* Rx buffer free */
    IF_RMPSG_DATA_HDR_CTRL_TYPE_FREE_RX_BUF,
};

/*
 * rpmsg control header type
 */
enum IF_RPMSG_CTRL_HDR_TYPE {
    IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND = 0,
    IF_RPMSG_CTRL_HDR_TYPE_DATA_DONE,
    IF_RPMSG_CTRL_HDR_TYPE_EVT_DONE,
    IF_RPMSG_CTRL_HDR_TYPE_WAKEUP_TX,
    IF_RPMSG_CTRL_HDR_TYPE_SLEEP_TX,
    IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND,
    IF_RPMSG_CTRL_HDR_TYPE_MAX,
};

enum IF_RMPSG_MSG_TYPE {
    /* rpmsg data type transfer device type:
     * only for wifi data frame now!
     * must match BWIFI_INTF_TYPE_T
    */
    IF_RMPSG_DEV_STATION = 0,
    IF_RMPSG_DEV_SOFTAP,
    IF_RMPSG_DEV_P2P,

    /* rpmsg mgmt type transfer device type. It includes:
     * 1. wifi mgmt
     * 2. bt mgmt/data
     * 3. custom mgmt/data
     * 4. sys mgmt
    */
    IF_RMPSG_MGMT_FIRST                  = 4,

    /* rpmsg wifi mgmt type transfer device type */
    IF_RMPSG_WIFI_MGMT_FIRST             = 10,
    IF_RMPSG_MGMT_NET_INIT               = 11,
    IF_RMPSG_MGMT_NET_DEINIT             = 12,
    IF_RMPSG_MGMT_ADD_NETWORK            = 13,
    IF_RMPSG_MGMT_MODIFY_NETWORK         = 14,
    IF_RMPSG_MGMT_CNT_NETWORK            = 15,
    IF_RMPSG_MGMT_GET_NETWORK            = 16,
    IF_RMPSG_MGMT_DEL_NETWORK            = 17,
    IF_RMPSG_MGMT_EN_NETWORK             = 18,
    IF_RMPSG_MGMT_DIS_NETWORK            = 19,
    IF_RMPSG_MGMT_SCAN                   = 20,
    IF_RMPSG_MGMT_CFG_SCAN               = 21,
    IF_RMPSG_MGMT_GET_SCAN_RES           = 22,
    IF_RMPSG_MGMT_FLUSH_SCAN_RES         = 23,
    IF_RMPSG_MGMT_CONN                   = 24,
    IF_RMPSG_MGMT_WPS_WILD_OK            = 25,
    IF_RMPSG_MGMT_WPS_PBC                = 26,
    IF_RMPSG_MGMT_DISC                   = 27,
    IF_RMPSG_MGMT_GET_SSID               = 28,
    IF_RMPSG_MGMT_GET_BSSID              = 29,
    IF_RMPSG_MGMT_GET_MAC                = 30,
    IF_RMPSG_MGMT_GET_CURR_RATE          = 31,
    IF_RMPSG_MGMT_GET_LINKINFO           = 32,
    IF_RMPSG_MGMT_GET_RSSI               = 33,
    IF_RMPSG_MGMT_IFA_ADDR               = 34,
    IF_RMPSG_MGMT_WORK_CHANNEL           = 35,
    IF_RMPSG_MGMT_STAT_EN                = 36,
    IF_RMPSG_MGMT_STAT_GET               = 37,
    IF_RMPSG_MGMT_PS                     = 38,
    IF_RMPSG_MGMT_AP_UP                  = 39,
    IF_RMPSG_MGMT_AP_DISCONN_STA         = 40,
    IF_RMPSG_MGMT_AP_DOWN                = 41,
    IF_RMPSG_MGMT_AP_CFG                 = 42,
    IF_RMPSG_MGMT_AP_SET_STA_NUM         = 43,
    IF_RMPSG_MGMT_AP_ADD_VENDOR_IE       = 44,
    IF_RMPSG_MGMT_AP_GET_STA_INFO        = 45,
    IF_RMPSG_MGMT_SW_CH                  = 46,
    IF_RMPSG_MGMT_SET_COUNTRY            = 47,
    IF_RMPSG_MGMT_GET_COUNTRY            = 48,
    IF_RMPSG_MGMT_WPA_LOG                = 49,
    IF_RMPSG_MGMT_PROBE_REQ_FILTER       = 50,
    IF_RMPSG_MGMT_SEND_MLME              = 51,
    IF_RMPSG_MGMT_SET_FIX_RATE           = 52,
    IF_RMPSG_MGMT_TWT_SETUP              = 53,
    IF_RMPSG_MGMT_TWT_TEARDOWN           = 54,
    IF_RMPSG_MGMT_COEX_CMD               = 55,
    IF_RMPSG_MGMT_WIFI_RESET             = 56,
    IF_RMPSG_MGMT_SNIFFER_CMD            = 57,
    IF_RMPSG_MGMT_STR_CMD                = 58,
    IF_RMPSG_MGMT_DAT_CMD                = 59,
    IF_RMPSG_MGMT_IP_ALIVE               = 60,

    /* p2p related msg */
    IF_RMPSG_P2P_CMD                     = 70,
    IF_RMPSG_P2P_PERSISTENT_CONNECT      = 71,
    IF_RMPSG_MGMT_NOA_REQUEST            = 72,

    IF_RMPSG_MGMT_EXT_VENDOR_CMD         = 75,

    /* powersave filter msg */
    IF_RMPSG_MGMT_RXF_ENABLE             = 80,
    IF_RMPSG_MGMT_RXF_UPDATE             = 81,
    IF_RMPSG_MGMT_MULTICAST_FILTER       = 82,
    IF_RMPSG_MGMT_BROADCAST_FILTER       = 83,
    IF_RMPSG_MGMT_ARP_OFFLOAD            = 84,
    IF_RMPSG_MGMT_ARP_KEEPALIVE          = 85,
    IF_RMPSG_MGMT_BEACON_FILTER          = 86,
    IF_RMPSG_MGMT_RATE_STATS_EN          = 87,
    IF_RMPSG_MGMT_GET_TP_DGB_STATS       = 88,
    IF_RMPSG_MGMT_GET_LP_DBG_INFO        = 89,

    IF_RMPSG_MGMT_EVENT_UPLOAD           = 117,
    IF_RMPSG_MGMT_SNIFFER                = 118,
    /* last wifi management msg */
    IF_RMPSG_WIFI_MGMT_LAST              = 119,

    /* bt */
    IF_RMPSG_MGMT_BT_MGMT                = 120,
    /* custom */
    IF_RMPSG_MGMT_CUSTOM_MGMT            = 121,

    /* rpmsg sys mgmt type transfer device type */
    IF_RMPSG_MGMT_DEVICE_READY           = 160,
    IF_RMPSG_MGMT_DEV_REBOOT             = 161,
    IF_RMPSG_MGMT_DEV_DEINIT             = 162,
    IF_RMPSG_MGMT_GET_DEV_DATA_CNT       = 163,
    IF_RMPSG_MGMT_HEARTBEAT              = 164,
    IF_RMPSG_MGMT_HANDLE_DAT_DONE        = 165,
    IF_RMPSG_MGMT_HANDLE_EVT_DONE        = 166,
    IF_RMPSG_MGMT_WAKEUP_TX              = 167,

    /* last management msg */
    IF_RMPSG_MGMT_LAST,

    /* last message */
    IF_RMPSG_MSG_LAST,
};

enum RPMSG_BUF_TYPE {
    BUF_TYPE_MGMT,
    BUF_TYPE_DATA,
    BUF_TYPE_MAX,
};

/* support MGMT/DATA , BT data belong to MGMT */
#define RPMSG_BUF_TYPE_OFFSET_IN_REGADDR (7)
#define RPMSG_BUF_TYPE_MASK_IN_REGADDR   (0x80)

/* The last RPMSG_LOCAL_RETU_LEN bytes is assumed to hold the
 * return value of the remote function's.
 */
#define RPMSG_LOCAL_RETU_LEN        (4)
#define RPMSG_LOCAL_RESP_LEN        (4)

#define PADDING_NULL                ("NULL")
#define PADDING_LEN                 (4)

struct rpmsg_ctrl_header {
    /// enum IF_RPMSG_CTRL_HDR_TYPE type
    uint16_t type:4;
    /// length of the payload(rpmsg_data_header included)
    uint16_t len:12;
    /// reserved
    uint16_t reserved;
};

struct rpmsg_data_header {
    /// enum IF_RMPSG_MSG_TYPE msg
    uint8_t msg_type;
    /// enum IF_RMPSG_DATA_HDR_CTRL_TYPE type
    uint8_t ctrl_type;
    /// length of the payload(rpmsg_data_header unincluded)
    uint16_t msg_len;
    /// address of the payload(rpmsg_data_header included)
    uint32_t payload_addr;
};

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
struct rpmsg_host_tx_header {
    struct rpmsg_ctrl_header ctrl_hdr;
    uint8_t data_hdr[RPMSG_IF_HOST_AGGR_TX_CNT_MAX * RPMSG_DATA_HEADER_LEN];
};

struct rpmsg_device_tx_header {
    struct rpmsg_ctrl_header ctrl_hdr;
    uint8_t data_hdr[RPMSG_IF_DEVICE_AGGR_TX_CNT_MAX * RPMSG_DATA_HEADER_LEN];
};
#endif

struct rpmsg_buf_desc
{
    struct list_head head;
    enum RPMSG_BUF_TYPE buf_type;
    enum IF_RMPSG_MSG_TYPE msg;
    uint32_t pattern;
    uint32_t real_len;
    void *buf_src;  /* may be uint8_t *, uint8_t ** or struct net_buf_tx_t * pointer */
    uint8_t *buf;   /* recv rpmsg data, buf is from buf_src */
    uint32_t buf_idx;
    uint32_t in_use;
};

struct rpmsg_if_buf
{
    struct rpmsg_buf_desc rpmsg_if_mgmt_buf[RPMSG_IF_MGMT_CNT];
    struct rpmsg_buf_desc rpmsg_if_data_buf[RPMSG_IF_DATA_CNT];
#ifndef WIFI_RPMSG_WAKEUP_V2
    uint32_t tx_used_cnt;
    uint32_t host_ref_cnt;
#endif
};

static __INLINE bool rpmsg_ctrl_header_is_valid(struct rpmsg_ctrl_header *ctrl_hdr)
{
    if (ctrl_hdr->type >= IF_RPMSG_CTRL_HDR_TYPE_MAX)
        return false;

#ifdef CONFIG_BES_WIFI_RPMSG_ZERO_COPY
    if (ctrl_hdr->type == IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND) {
        return ctrl_hdr->len && !(ctrl_hdr->len % RPMSG_DATA_HEADER_LEN);
    } else if (ctrl_hdr->type == IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND) {
        return ctrl_hdr->len == RPMSG_DATA_HEADER_LEN;
    } else {
        return !ctrl_hdr->len;
    }
#else
    if (ctrl_hdr->type == IF_RPMSG_CTRL_HDR_TYPE_DATA_SEND ||
        ctrl_hdr->type == IF_RPMSG_CTRL_HDR_TYPE_MGMT_SEND) {
        return ctrl_hdr->len == RPMSG_DATA_HEADER_LEN;
    } else {
        return ctrl_hdr->len == 0;
    }
#endif
}

static __INLINE void rpmsg_ctrl_header_fill(struct rpmsg_ctrl_header *ctrl_hdr,
                                       uint8_t type, uint16_t len)
{
    ctrl_hdr->type = type;
    ctrl_hdr->len = len;
}

static __INLINE void rpmsg_data_header_fill(enum IF_RMPSG_MSG_TYPE msg,
                                            uint16_t len,
                                            struct rpmsg_data_header *data_hdr,
                                            uint8_t *payload)
{
    data_hdr->msg_len = len;
    data_hdr->msg_type = msg;
    data_hdr->payload_addr = ADDR_CPU_TO_DEV((uint32_t)payload);
}
#endif
