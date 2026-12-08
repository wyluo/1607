/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#ifndef __BWIFI_MGMT_H
#define __BWIFI_MGMT_H

#include "cmsis_os.h"
#include "bwifi_common.h"
#include "net_list.h"

#ifdef __STA_AUX_SUPPORT__
#define BWIFI_STA_STR(intf)   ((intf) == WIFI_IF_STATION ? "MAIN_STA " : "AUX_STA ")
#define STA_CHECK_INTF(intf)  \
        (((intf) == WIFI_IF_STATION) || ((intf) == WIFI_IF_STA_AUX))
#else
#define BWIFI_STA_STR(intf)   ""
#define STA_CHECK_INTF(intf)  ((intf) == WIFI_IF_STATION)
#endif

struct bwifi_bh_event;

/**
 * enum bwifi_req_id - BWIFI management request type IDs
 */
enum bwifi_req_id {
    BWIFI_REQ_WIFI_INIT = 0,
    BWIFI_REQ_WIFI_DEINIT,
    BWIFI_REQ_GET_STATUS,
    BWIFI_REQ_NETWORK,
    BWIFI_REQ_SCAN,
    BWIFI_REQ_CONN,
    BWIFI_REQ_OP_GET,
    BWIFI_REQ_OP_SET,
    BWIFI_REQ_SET_CB,
    BWIFI_REQ_SOFTAP,
    BWIFI_REQ_SWITCH_CHANNEL,
    BWIFI_REQ_SEND_MGMT_FRAME,
    BWIFI_REQ_PS,
    BWIFI_REQ_RESET,
    BWIFI_REQ_POWER_ON,
    BWIFI_REQ_P2P,
    BWIFI_REQ_EXT_VDR_CMD,
    BWIFI_REQ_COEX,
    BWIFI_REQ_SNIFFER,
    BWIFI_REQ_CSI_CAP_REQ,
    BWIFI_REQ_STR_CMD,
    BWIFI_REQ_DAT_CMD,
    BWIFI_REQ_TRIGGER_SEND,
    BWIFI_REQ_BURST_TX_SEND,
    BWIFI_REQ_IP,
    BWIFI_REQ_STA_AUX,
    BWIFI_REQ_AWARE,
    BWIFI_REQ_NONBLOCK_AND_FREE,
    BWIFI_REQ_DEL_PENDING_REQ,
    BWIFI_REQ_TERMINATE,

    BWIFI_REQ_NUM,
};


/*************************************************************
 * BWIFI request sub ids
 *************************************************************/

/******************** Manager status sub id *********************/
enum bwifi_req_get_status_id {
    BWIFI_REQ_CUR_STATUS = 0,
    BWIFI_REQ_STA_CONN_STATE,

    BWIFI_REQ_GET_STATUS_NUM,
};

/******************** Network sub id ********************/
enum bwifi_req_network_id {
    BWIFI_REQ_NETWORK_ADD = 0,
    BWIFI_REQ_NETWORK_MOD,
    BWIFI_REQ_NETWORK_GET,
    BWIFI_REQ_NETWORK_DEL,
    BWIFI_REQ_NETWORK_ENABLE,
    BWIFI_REQ_NETWORK_ENABLE_ANY,
    BWIFI_REQ_NETWORK_CONN_CFG,
    BWIFI_REQ_NETWORK_EAP_ADD,

    BWIFI_REQ_NETWORK_NUM,
};

/******************** Scan sub id *********************/
enum bwifi_req_scan_id {
    BWIFI_REQ_SCAN_SCAN = 0,
    BWIFI_REQ_SCAN_ABORT,
    BWIFI_REQ_SCAN_GET_RESULT,
    BWIFI_REQ_SCAN_FLUSH_RESULT,
    BWIFI_REQ_SCAN_SET_SCHED_SCAN,

    BWIFI_REQ_SCAN_NUM,
};

/********************* Connect sub id *********************/
enum bwifi_req_conn_id {
    BWIFI_REQ_CONN_DISCONNECT = 0,
    BWIFI_REQ_CONN_CONNECT,
    BWIFI_REQ_CONN_WPS,
    BWIFI_REQ_CONN_WPS_BSS_FIND,

    BWIFI_REQ_CONN_NUM,
};

/****************** Normal operation get sub id *****************/
enum bwifi_req_op_get_id {
    BWIFI_REQ_GET_SSID = 0,
    BWIFI_REQ_GET_BSSID,
    BWIFI_REQ_GET_CHAN,
    BWIFI_REQ_GET_RATE,
    BWIFI_REQ_GET_LINKINFO,
    BWIFI_REQ_GET_DEV_MAC,
    BWIFI_REQ_GET_COUNTRY,
    BWIFI_REQ_GET_SUPP_CHAN_LIST,
    BWIFI_REQ_GET_TP_DBG_STATS,
    BWIFI_REQ_GET_LP_DBG_INFO,
    BWIFI_REQ_GET_BSS_CAPA,

    BWIFI_REQ_GET_P2P_GO_CLIS,
    BWIFI_REQ_GET_P2P_GC_BSSID,
    BWIFI_REQ_GET_P2P_GO_RSSI,
    BWIFI_REQ_GET_P2P_LINKINFO,
    BWIFI_REQ_GET_P2P_ROLE,
    BWIFI_REQ_GET_P2P_BSS_CAPA,

    BWIFI_REQ_GET_NUM,
};

/*************** Normal operation set sub id ********************/
enum bwifi_req_set_cmd_id {
    BWIFI_REQ_SET_COUNTRY = 0,
    BWIFI_REQ_SET_IF_PS_CFG,
    BWIFI_REQ_SET_TXQ_PARAMS,
    BWIFI_REQ_SET_PS_CFG,
    BWIFI_REQ_SET_FIX_RATE,
    BWIFI_REQ_SET_WPA_LOG_LVL,
    BWIFI_REQ_SET_PROBE_REQ_FLT,
    BWIFI_REQ_SET_BCN_PREFIN,
    BWIFI_REQ_ENABLE_RATE_STATS,

    /* P2P start */
    BWIFI_REQ_SET_P2P_WD_SSID,
    BWIFI_REQ_SET_P2P_FLAG,
    BWIFI_REQ_SET_P2P_2G_HT40,
    BWIFI_REQ_SET_P2P_5G_HT40,
    BWIFI_REQ_SET_P2P_WPS_METHOD,
    BWIFI_REQ_SET_P2P_NAME,
    BWIFI_REQ_SET_P2P_DEV_TYPE,
    BWIFI_REQ_SET_P2P_SEC_DEV_TYPE,
    BWIFI_REQ_SET_P2P_MOD_NAME,
    BWIFI_REQ_SET_P2P_PERSIST_GO,
    /* P2P end */

    BWIFI_REQ_SET_NUM,
};

/********************** Callback sub id *********************/
enum bwifi_req_set_cb_id {
    BWIFI_REQ_SET_ETH_INPUT_CB = 0,
    BWIFI_REQ_SET_RADAR_DETECT_CB,
    BWIFI_REQ_SET_TX_ACK_CB,
    BWIFI_REQ_SET_TX_PKTLOSS_CB,
    BWIFI_REQ_RM_RESULT_CB,
    BWIFI_REQ_SET_BCN_Q_TX_DONE_CB,
    BWIFI_REQ_SET_SPUR_FRM_RECV_CB,
    BWIFI_REQ_SET_MGMT_RECV_CB,

    BWIFI_REQ_SET_CB_NUM,
};

/********************** SoftAP sub id *********************/
enum bwifi_req_softap_id {
    BWIFI_REQ_SOFTAP_START_AP = 0,
    BWIFI_REQ_SOFTAP_DISCONN_STA,
    BWIFI_REQ_SOFTAP_STOP_AP,
    BWIFI_REQ_SOFTAP_SET_CFG,
    BWIFI_REQ_SOFTAP_SET_MAX_STA_NUM,
    BWIFI_REQ_SOFTAP_ADD_VDR_IE,
    BWIFI_REQ_SOFTAP_BCN_ONOFF,
    BWIFI_REQ_SOFTAP_GET_STA_LIST,
    BWIFI_REQ_SOFTAP_GET_LINKINFO,
    BWIFI_REQ_SOFTAP_WAIT_IDLE,

    BWIFI_REQ_SOFTAP_NUM,
};

/********************** Power save sub id *********************/
enum bwifi_req_ps_id {
    BWIFI_REQ_PS_NOA_REQ = 0,
    BWIFI_REQ_PS_TWT_SETUP,
    BWIFI_REQ_PS_TWT_TEARDOWN,
    BWIFI_REQ_PS_SET_IP_ALIVE,
    BWIFI_REQ_PS_SET_MC_FLT,
    BWIFI_REQ_PS_SET_BCN_FLT,
    BWIFI_REQ_PS_SET_ARP_ALIVE,
    BWIFI_REQ_PS_SET_BC_FILTER,
    BWIFI_REQ_PS_SET_ARP_OFFLOAD,
    BWIFI_REQ_PS_GET_PS_CFG,

    BWIFI_REQ_PS_NUM,
};

/********************** P2P sub id *********************/
enum bwifi_req_p2p_id {
    BWIFI_REQ_P2P_CMD,
    BWIFI_REQ_P2P_INIT,
    BWIFI_REQ_P2P_DEINIT,
    BWIFI_REQ_P2P_OPEN,
    BWIFI_REQ_P2P_CLOSE,
    BWIFI_REQ_P2P_PARAMS_SET,
    BWIFI_REQ_P2P_PARAMS_GET,
    BWIFI_REQ_P2P_OP_SET,
    BWIFI_REQ_P2P_OP_GET,
    BWIFI_REQ_P2P_PEER,
    BWIFI_REQ_P2P_PEERS,
    BWIFI_REQ_P2P_PERSIST_GO_START,
    BWIFI_REQ_P2P_RM_CLIENT,
    BWIFI_REQ_P2P_PERS_GO_STOP,
    BWIFI_REQ_P2P_CONN_PERS_GO,
    BWIFI_REQ_P2P_DISCONN_PERS_GO,
    BWIFI_REQ_P2P_CONN,
    BWIFI_REQ_P2P_DISCONN,
    BWIFI_REQ_P2P_LISTEN,
    BWIFI_REQ_P2P_STOP_LISTEN,
    BWIFI_REQ_P2P_FIND,
    BWIFI_REQ_P2P_STOP_FIND,
    BWIFI_REQ_P2P_CLR_FORCE,
    BWIFI_REQ_P2P_FLUSH,
    BWIFI_REQ_P2P_CONCURRENT_CHK,
    BWIFI_REQ_P2P_JOIN,
    BWIFI_REQ_P2P_WPS_PBC_ACT,
    BWIFI_REQ_P2P_WPS_PIN_ACT,
    BWIFI_REQ_P2P_WPS_CANCEL,
    BWIFI_REQ_P2P_TIMER,
    BWIFI_REQ_P2P_RECOVERY,

    BWIFI_REQ_P2P_NUM,
};

/********************* Sniffer sub id *********************/
enum bwifi_req_sniffer_cmd_id {
    BWIFI_REQ_SNIFFER_SET_RECV_CB = 0,
    BWIFI_REQ_SNIFFER_CMD,

    BWIFI_REQ_SNIFFER_NUM,
};

/******************* IP sub id **********************************/
enum bwifi_req_ip_id {
    BWIFI_REQ_IP_SET_STATIC_IP = 0,
    BWIFI_REQ_IP_GET_CUR_IP,
    BWIFI_REQ_IP_SET_IP_ADDR,
    BWIFI_REQ_IP_SET_DHCPD_LAN_CFG,
    BWIFI_REQ_IP_GET_CLIENT_IP,
    BWIFI_REQ_IP_AUTOIP_EN,
    BWIFI_REQ_IP_USE_AUTOIP,
    BWIFI_REQ_IP_GET_NETIF,
    BWIFI_REQ_IP_NET_LINK_STATUS_CHG,
    BWIFI_REQ_IP_INTF_STATUS_CHG,

    BWIFI_REQ_IP_NUM,
};

/********************** STA auxiliary sub id *********************/
enum bwifi_req_sta_aux_id {
    BWIFI_REQ_STA_AUX_OPEN = 0,
    BWIFI_REQ_STA_AUX_CLOSE,

    BWIFI_REQ_STA_AUX_NUM,
};

/********************** aware sub id *********************/
enum bwifi_req_aware_id {
    BWIFI_REQ_AWARE_INIT = 0,
    BWIFI_REQ_AWARE_DEINIT,
    BWIFI_REQ_AWARE_GET_PAIRED_DEV_COUNT,
    BWIFI_REQ_AWARE_DELETE_ALL_PAIRED_DEV,
    BWIFI_REQ_AWARE_SET_CLUSTER_CONFIG,
    BWIFI_REQ_AWARE_SET_SCHEDULE_CONFIG,
    BWIFI_REQ_AWARE_ENABLE,
    BWIFI_REQ_AWARE_DISABLE,
    BWIFI_REQ_AWARE_PUBLISH,
    BWIFI_REQ_AWARE_PUBLISH_CANCEL,
    BWIFI_REQ_AWARE_SUBSCRIBE,
    BWIFI_REQ_AWARE_SUBSCRIBE_CANCEL,
    BWIFI_REQ_AWARE_TRANSMIT,
    BWIFI_REQ_AWARE_UPDATE_PUBLISH,
    BWIFI_REQ_AWARE_BOOTSTRAPPING_REQ,
    BWIFI_REQ_AWARE_BOOTSTRAPPING_RESP,
    BWIFI_REQ_AWARE_PAIRING_REQ,
    BWIFI_REQ_AWARE_PAIRING_RESP,
    BWIFI_REQ_AWARE_DATAPATH_REQ,
    BWIFI_REQ_AWARE_DATAPATH_RESP,
    BWIFI_REQ_AWARE_DATAPATH_END,

    BWIFI_REQ_AWARE_NUM,
};

/********************** Non-block and free sub id *********************/
enum bwifi_req_nonblock_and_free_id {
    BWIFI_REQ_EVENT = 0,

    BWIFI_REQ_NONBLOCK_NUM,
};

/**
 * struct bwifi_req_get_status_cfm - Confirm body of a get-status request
 *
 * @oft: Byte offset of the target field in the interface state
 * @data: Buffer that receives the queried data
 * @data_len: Length of the data buffer
 */
struct bwifi_req_get_status_cfm {
    uint16_t oft;
    uint8_t *data;
    uint8_t data_len;
};

/**
 * struct bwifi_req_set_status_req - Request body of a set-status request
 *
 * @oft: Byte offset of the target field in the interface state
 * @data: Buffer holding the data to be written
 * @data_len: Length of the data buffer
 */
struct bwifi_req_set_status_req {
    uint16_t oft;
    uint8_t *data;
    uint8_t data_len;
};

/**
 * struct bwifi_args - Variable argument list of a request
 *
 * @argv: Array of argument pointers, with a maximum of BWIFI_ARGS_MAX entries
 */
struct bwifi_args {
#define BWIFI_ARGS_MAX 5
    void *argv[BWIFI_ARGS_MAX];
};

#define BWIFI_ARGS(...)  ((struct bwifi_args){ .argv = { __VA_ARGS__ }})

/**
 * struct bwifi_req - BWIFI management request
 *
 * @id: Request type ID
 * @sub_id: Request subtype ID
 * @in: Input parameter
 * @out: Output parameter
 * @cmd_sem: Command semaphore for blocking synchronization
 * @cmd_ret: Command return error code
 * @wait_evts: Bit flags of the events to listen for
 * @evt_cb: Event callback function
 * @evt_ret: Event result value
 * @list: Node to append to a list
 * @self: Pointer to the sender's original request content.
 * Request content is copied into the message queue, and fetched by
 * the worker thread by copying it to its local variable.
 * For blocking request, the worker thread need to get the original
 * request pointer to:
 * 1. fill the cmd_ret in request struct to notify sender;
 * 2. link the request to the pending list if it needs waiting for event.
 */
struct bwifi_req {
    uint16_t id;
    uint16_t sub_id;
    void *in;
    void *out;
    osSemaphoreId_t cmd_sem;
    int cmd_ret;
    uint32_t wait_evts;
    bool (*evt_cb)(struct bwifi_req *req, void *arg);
    void *evt_ret;
    struct dlist list;
    struct bwifi_req *self;
};

typedef int (*bwifi_mgmt_req_fn_t)(struct bwifi_req *req);
typedef bool (*bwifi_mgmt_evt_cb_t)(struct bwifi_req *req, void *arg);

int bwifi_mgmt_send_nonblock(int id, int sub_id, void *in);

int bwifi_mgmt_send_req(int id, int sub_id, void *in, void *out);

int bwifi_mgmt_send_req_wait(int id, int sub_id, void *in, void *out,
                             uint32_t wait_evts, bwifi_mgmt_evt_cb_t cb,
                             void *evt_ret, uint32_t timeout);

int bwifi_mgmt_send_event(struct bwifi_event *event);

bool bwifi_mgmt_scan_event_handler(struct bwifi_req *req, void *arg);

bool bwifi_mgmt_abort_scan_event_handler(struct bwifi_req *req, void *arg);

bool bwifi_mgmt_connect_event_handler(struct bwifi_req *req, void *arg);

bool bwifi_mgmt_disconnect_event_handler(struct bwifi_req *req, void *arg);

#ifdef __AP_MODE__
bool bwifi_mgmt_softap_stopped_event_handler(struct bwifi_req *req, void *arg);
#endif

int bwifi_mgmt_thread_init(void);

void bwifi_mgmt_thread_deinit(void);

#endif /* __BWIFI_MGMT_H */
