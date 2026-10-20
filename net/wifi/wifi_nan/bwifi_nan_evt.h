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

#ifndef BWIFI_NAN_EVT_H
#define BWIFI_NAN_EVT_H

#ifdef  __cplusplus
extern "C"
{
#endif

#define NAN_IPV6_SIZE (50)

enum nan_protocol {
    NAN_PROT_UNKNOWN,
    NAN_PROT_UDP,
    NAN_PROT_TCP,
};

enum nan_link_role {
    NAN_LINK_UNKNOWN,
    NAN_LINK_SERVER,
    NAN_LINK_CLIENT,
};

typedef struct {
    uint8_t ndp_id;
    uint8_t local_role;
    uint8_t local_ndi[ETH_ALEN];
    uint8_t peer_ndi[ETH_ALEN];
    uint16_t peer_port;
    uint8_t peer_protocol;
} BWIFI_EVENT_NAN_DATA_CONFIRM_T;

typedef struct {
    enum nan_link_role role;
    uint8_t ndp_id;
    uint8_t initiator_ndi[ETH_ALEN];
    uint8_t reason;
} BWIFI_EVENT_NAN_DATA_TERMINATE_T;

typedef struct {
    enum nan_protocol protocol;
    char local_ipv6[NAN_IPV6_SIZE];
    uint16_t local_port;
} BWIFI_EVENT_NAN_SERVER_START_T;

typedef struct {
    int fd;
    void *recv_thread_id;
} BWIFI_EVENT_NAN_SERVER_STOP_T;

typedef struct {
    int ndp_id;
    enum nan_protocol protocol;
    uint8_t local_ndi[ETH_ALEN];
    char local_ipv6[NAN_IPV6_SIZE];
    uint16_t local_port;
    uint8_t peer_ndi[ETH_ALEN];
    char peer_ipv6[NAN_IPV6_SIZE];
    uint16_t peer_port;
} BWIFI_EVENT_NAN_CLIENT_START_T;

typedef struct {
    int fd;
    void *recv_thread_id;
} BWIFI_EVENT_NAN_CLIENT_STOP_T;

typedef struct {
    int time;
    int action;
} BWIFI_EVENT_NAN_TX_TEST_T;

typedef struct {
    int time;
} BWIFI_EVENT_NAN_RX_TEST_T;

typedef union {
    BWIFI_EVENT_NAN_DATA_CONFIRM_T data_confirm;
    BWIFI_EVENT_NAN_DATA_TERMINATE_T data_terminate;
    BWIFI_EVENT_NAN_SERVER_START_T server_start;
    BWIFI_EVENT_NAN_SERVER_STOP_T server_stop;
    BWIFI_EVENT_NAN_CLIENT_START_T client_start;
    BWIFI_EVENT_NAN_CLIENT_STOP_T client_stop;
    BWIFI_EVENT_NAN_TX_TEST_T tx_test;
    BWIFI_EVENT_NAN_RX_TEST_T rx_test;
} BWIFI_NAN_EVENT_INFO_U;

typedef enum {
    EVENT_NAN_DATA_CONFIRM,
    EVENT_NAN_DATA_TERMINATE,
    EVENT_NAN_SERVER_START,
    EVENT_NAN_SERVER_STOP,
    EVENT_NAN_CLIENT_START,
    EVENT_NAN_CLIENT_STOP,
    EVENT_NAN_TX_TEST,
    EVENT_NAN_RX_TEST,
} BWIFI_NAN_EVENT_ID;

typedef struct {
    BWIFI_NAN_EVENT_ID nan_evt_id;
    BWIFI_NAN_EVENT_INFO_U nan_evt_info;
} BWIFI_EVENT_NAN_T;

#ifdef  __cplusplus
}
#endif
#endif /* BWIFI_NAN_EVT_H */
