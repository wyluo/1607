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

#ifndef WIFI_P2P_CONNECT_H
#define WIFI_P2P_CONNECT_H

#define WIFI_P2P_CONN_PASSIVE_CONN_DELAY        400       //unit ms
#define WIFI_P2P_CONN_CONNNECT_TIMEOUT          20000     //unit ms
#define WIFI_P2P_CONN_NEGO_TIMEOUT              40000     //unit ms
#define WIFI_P2P_CONN_JOIN_TIMEOUT              30000     //unit ms
#define WIFI_P2P_CONN_ACTIVE_CONNECT_TIMEOUT    30000     //unit ms
#define WIFI_P2P_CONN_PST_GC_CONNECT_TIMEOUT    10000     //unit ms
#define WIFI_P2P_CONN_PST_GC_CONNECT_TIMER_PERIOD 1000    //unit ms

enum {
    WIFI_P2P_CONN_DISCONNECT                  = 0,
    WIFI_P2P_CONN_GROUP_REMOVE                = 1,
    WIFI_P2P_CONN_GO_NEG_REQ                  = 2,
    WIFI_P2P_CONN_GO_NEG_COMP                 = 3,
    WIFI_P2P_CONN_INVITATION_RESULT           = 4,
    WIFI_P2P_CONN_SD_REQ                      = 5,
    WIFI_P2P_CONN_SD_RESP                     = 6,
    WIFI_P2P_CONN_SD_PROVISION_DIS            = 7,
    WIFI_P2P_CONN_GROUP_STARTED               = 8,
    WIFI_P2P_CONN_GROUP_FORMATION_FAILURE     = 9,
    WIFI_P2P_CONN_GROUP_WPS_FAILED            = 10,
    WIFI_P2P_CONN_INVITAITON_RECV             = 11,
    WIFI_P2P_CONN_CONNECTING                  = 12,
    WIFI_P2P_CONN_CONNECTED                   = 13,
    WIFI_P2P_CONN_WPS_CONNECTED               = 14,
    WIFI_P2P_CONN_SCANDONE                    = 15,
    WIFI_P2P_CONN_GC_AUTHED                   = 16,
    WIFI_P2P_CONN_GC_DEAUTHED                 = 17,
    WIFI_P2P_CONN_DHCP                        = 18,
    WIFI_P2P_CONN_GOTIP                       = 19,
    WIFI_P2P_CONN_MAX                         = 20,
};

enum {
    WIFI_P2P_CONN_FLAG_ACTIVE_CONNECT                   = 0,   /* Evb start p2p connect */
    WIFI_P2P_CONN_FLAG_ACTIVE_CONNECT_SEND              = 1,
    WIFI_P2P_CONN_FLAG_CONNECTTING                      = 2,
    WIFI_P2P_CONN_FLAG_RX_EVENT_NEGO_REQ                = 3,
    WIFI_P2P_CONN_FLAG_RX_EVENT_PROVISION               = 4,
    WIFI_P2P_CONN_FLAG_RX_EVENT_INVITATION              = 5,
    WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_JOIN         = 6,
    WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_JOIN       = 7,
    WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_NO_PROVDISC     = 8,
    WIFI_P2P_CONN_FLAG_SEND_P2P_CONNECT_WITH_PROVDISC   = 9,
    WIFI_P2P_CONN_FLAG_SEND_P2P_REINVOKE                = 10,
};

void wifi_p2p_conn_set_stat(u8 stat);
int wifi_p2p_conn_get_stat(void);
void wifi_p2p_conn_set_flag(u8 bit);
int wifi_p2p_conn_get_flag(void);
void wifi_p2p_conn_clr_flag(u8 bit);
void wifi_p2p_conn_clr_all_flag(void);
bool wifi_p2p_conn_check_flag(u8 bit);
void wifi_p2p_conn_set_peer_mac(u8 *mac);
u8 *wifi_p2p_conn_get_peer_mac(void);
void wifi_p2p_conn_set_inv_nid(int nid);
int wifi_p2p_conn_get_inv_nid(void);
void wifi_p2p_conn_set_inv_op_freq(int inv_op_freq);
int wifi_p2p_conn_get_inv_op_freq(void);
int wifi_p2p_conn_start(int delay);
int wifi_p2p_conn_finish(void);
int wifi_p2p_conn_cancel(void);
int wifi_p2p_conn_stop(void);
int wifi_p2p_conn_init(void);
int wifi_p2p_conn_deinit(void);
#endif /* WIFI_P2P_CONNECT_H */
