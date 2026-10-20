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

#ifndef BWIFI_P2P_EVT_H
#define BWIFI_P2P_EVT_H

#ifdef  __cplusplus
extern "C"
{
#endif

typedef struct {
    uint8_t dev_addr[ETH_ALEN];
    int new_device;
} BWIFI_EVENT_P2P_DEVICE_FIND_T;

typedef struct {
    uint8_t dev_addr[ETH_ALEN];
} BWIFI_EVENT_P2P_DEVICE_LOST_T;

typedef struct {
    uint8_t ssid[SSID_MAX_LEN];
    uint8_t ssid_len;
    uint8_t bssid[ETH_ALEN];
    char role[10];
} BWIFI_EVENT_P2P_GROUP_REMOVE_T;

typedef struct {
    uint8_t peer[ETH_ALEN];
    uint8_t go_intent;
    uint16_t dev_passwd_id;
} BWIFI_EVENT_P2P_GO_NEG_REQ_T;

typedef struct {
    int stat;
    int p2p_role;
} BWIFI_EVENT_P2P_GO_NEG_COMP_T;

typedef struct {
    int status;
    uint8_t bssid[ETH_ALEN];
} BWIFI_EVENT_P2P_INVITATION_RESULT_T;

typedef struct {
    int freq;
    uint8_t sa[ETH_ALEN];
    uint8_t token;
    uint16_t indic;
} BWIFI_EVENT_P2P_SD_REQ_T;

typedef struct {
    uint8_t sa[ETH_ALEN];
    uint16_t indic;
} BWIFI_EVENT_P2P_SD_RESP_T;

typedef struct {
    uint8_t dev_addr[ETH_ALEN];
    int req;
    int status;
    uint16_t config_methods;
    uint32_t generated_pin;
} BWIFI_EVENT_P2P_SD_PROVISION_DIS_T;

typedef struct {
    uint8_t ssid[SSID_MAX_LEN];
    uint8_t ssid_len;
    uint8_t bssid[ETH_ALEN];
    uint8_t persistent;
    uint8_t client;
    uint8_t ip[12];
    uint8_t ip_type; //ipv4 or ipv6
} BWIFI_EVENT_P2P_GROUP_STARTED_T;

typedef struct {
    char reason[30];
} BWIFI_EVENT_P2P_GROUP_FORMATION_FAILURE_T;

typedef struct {
    uint16_t reason;
} BWIFI_EVENT_P2P_WPS_FAIL_T;

typedef struct {
    uint8_t sa[ETH_ALEN];
    uint8_t go_dev_addr[ETH_ALEN];
    uint8_t bssid[ETH_ALEN];
    int id;
    int op_freq;
} BWIFI_EVENT_P2P_INVITAITON_RECV_T;

typedef struct {
    uint8_t mac[ETH_ALEN];               /**< MAC address of the station connecting to GO */
} BWIFI_EVENT_P2P_GC_AUTH_T;

typedef struct {
    uint8_t mac[ETH_ALEN];               /**< MAC address of the station disconnecting to GO */
    uint16_t reason;                     /* Reason of GC deauth */
} BWIFI_EVENT_P2P_GC_DEAUTH_T;

typedef BWIFI_EVENT_STAMODE_SCANDONE_T      BWIFI_EVENT_P2P_SCANDONE_T;
typedef BWIFI_EVENT_STAMODE_CONNECTING_T    BWIFI_EVENT_P2P_CONNECTING_T;
typedef BWIFI_EVENT_STAMODE_CONNECTED_T     BWIFI_EVENT_P2P_CONNECTED_T;
typedef BWIFI_EVENT_STAMODE_DISCONNECTED_T  BWIFI_EVENT_P2P_DISCONNECTED_T;
typedef BWIFI_EVENT_STAMODE_GOT_IP_T        BWIFI_EVENT_P2P_GOT_IP_T;

typedef union {
    BWIFI_EVENT_P2P_DEVICE_FIND_T               p2p_device_find;
    BWIFI_EVENT_P2P_DEVICE_LOST_T               p2p_device_lost;
    BWIFI_EVENT_P2P_GROUP_REMOVE_T              p2p_group_remove;
    BWIFI_EVENT_P2P_GO_NEG_REQ_T                p2p_go_neg_req;
    BWIFI_EVENT_P2P_GO_NEG_COMP_T               p2p_go_neg_comp;
    BWIFI_EVENT_P2P_INVITATION_RESULT_T         p2p_invitation_res;
    BWIFI_EVENT_P2P_SD_REQ_T                    p2p_sd_req;
    BWIFI_EVENT_P2P_SD_RESP_T                   p2p_sd_resp;
    BWIFI_EVENT_P2P_SD_PROVISION_DIS_T          p2p_provistion_dis;
    BWIFI_EVENT_P2P_GROUP_STARTED_T             p2p_group_start;
    BWIFI_EVENT_P2P_GROUP_FORMATION_FAILURE_T   p2p_group_formation_fail;
    BWIFI_EVENT_P2P_WPS_FAIL_T                  p2p_wps_fail;
    BWIFI_EVENT_P2P_INVITAITON_RECV_T           p2p_invitation_recv;
    BWIFI_EVENT_P2P_SCANDONE_T                  scan_done;
    BWIFI_EVENT_P2P_CONNECTING_T                connecting;
    BWIFI_EVENT_P2P_CONNECTED_T                 connected;
    BWIFI_EVENT_P2P_DISCONNECTED_T              disconnected;
    BWIFI_EVENT_P2P_GOT_IP_T                    got_ip;
    BWIFI_EVENT_P2P_GC_AUTH_T                   gc_auth;
    BWIFI_EVENT_P2P_GC_DEAUTH_T                 gc_deauth;
} BWIFI_P2P_EVENT_INFO_U;

/* modify this event, should adapt _p2p_event in the v1 and v2. */
typedef enum {
    EVENT_P2P_FIND_STOP                   = 0,
    EVENT_P2P_DEVICE_FIND                 = 1,
    EVENT_P2P_DEVICE_LOST                 = 2,
    EVENT_P2P_GROUP_REMOVE                = 3,
    EVENT_P2P_GO_NEG_REQ                  = 4,
    EVENT_P2P_GO_NEG_COMP                 = 5,
    EVENT_P2P_INVITATION_RESULT           = 6,
    EVENT_P2P_SD_REQ                      = 7,
    EVENT_P2P_SD_RESP                     = 8,
    EVENT_P2P_SD_PROVISION_DIS            = 9,
    EVENT_P2P_GROUP_STARTED               = 10,
    EVENT_P2P_GROUP_FORMATION_FAILURE     = 11,
    EVENT_P2P_GROUP_WPS_FAILED            = 12,
    EVENT_P2P_INVITAITON_RECV             = 13,
    EVENT_P2P_CONNECTING                  = 14,
    EVENT_P2P_WPS_CONNECTED               = 15,
    EVENT_P2P_CONNECTED                   = 16,
    EVENT_P2P_DISCONNECT                  = 17,
    EVENT_P2P_GOTIP                       = 18,
    EVENT_P2P_SCANDONE                    = 19,
    EVENT_P2P_GC_AUTHED                   = 20,
    EVENT_P2P_GC_DEAUTHED                 = 21,
    EVENT_P2P_DHCP_TIMEOUT                = 22,
    EVENT_P2P_PST_GC_CONNECT_FAIL         = 23,
    EVENT_P2P_MAX
} BWIFI_P2P_EVENT_ID;

typedef struct {
    BWIFI_P2P_EVENT_ID p2p_event_id;     /**< P2P event ID */
    BWIFI_P2P_EVENT_INFO_U p2p_event;    /**< P2P event info */
} BWIFI_EVENT_P2P_T;

#ifdef  __cplusplus
}
#endif
#endif /* BWIFI_P2P_EVT_H */
