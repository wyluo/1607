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
#ifndef __NEAR_HCI_H__
#define __NEAR_HCI_H__
#ifdef NEARLINK_HOST_SUPPORT
#include "bt_common_define.h"
#include "bt_stack_status.h"
#include "hci_service.h"
#include "co_timer.h"
#include "co_ppbuff.h"
#include "cobuf.h"
#include "bes_os.h"
#ifdef __cplusplus
extern "C" {
#endif

#define NEAR_HCI_CREATE_LINK                0xf001
#define NEAR_HCI_UPDATE_LINK                0xf002
#define NEAR_HCI_RELEASE_LINK               0xf003
#define NEAR_HCI_CHECK_LINK_STATUS          0xf004
#define NEAR_HCI_CANCEL_OPERATION           0xf005
#define NEAR_HCI_BROADCAST_CONFIG           0xf006
#define NEAR_HCI_BROADCAST_START            0xf007
#define NEAR_HCI_BROADCAST_STOP             0xf008
#define NEAR_HCI_SCAN_CONFIG                0xf009
#define NEAR_HCI_SCAN_START                 0xf00a
#define NEAR_HCI_SCAN_STOP                  0xf00b
#define NEAR_HCI_CONFIRM_LINK_STATUS        0xf00c
#define NEAR_HCI_SET_SLE_ADDRESS            0xf00d

#define NEAR_HCI_META_EVENT                 0xEF
#define NEAR_HCI_EVT_COMMAND_STATUS         0x01
#define NEAR_HCI_EVT_CREATE_LINK_RSP        0x01
#define NEAR_HCI_EVT_UPDATE_LINK_RSP        0x02
#define NEAR_HCI_EVT_RELEASE_LINK_RSP       0x03
#define NEAR_HCI_EVT_CHECK_LINK_STATUS_RSP  0x04
#define NEAR_HCI_EVT_CANCEL_OPERATION_RSP   0x05
#define NEAR_HCI_EVT_BROADCAST_CONFIG_RSP   0x06
#define NEAR_HCI_EVT_BROADCAST_START_RSP    0x07
#define NEAR_HCI_EVT_BROADCAST_STOP_RSP     0x08
#define NEAR_HCI_EVT_SCAN_CONFIG_RSP        0x09
#define NEAR_HCI_EVT_SCAN_START_RSP         0x0a
#define NEAR_HCI_EVT_SCAN_STOP_RSP          0x0b
#define NEAR_HCI_EVT_SET_SLE_ADDRESS_RSP    0x0d

#define NEAR_HCI_EVT_SCAN_RESULT_REPORT     0x0c
#define NEAR_HCI_EVT_LINK_STATUS_IND        0x0e
#define NEAR_HCI_EVT_NUM_COMPLETE           0x0f

#define NEAR_ERROR_NO_ERROR                             0x00
#define NEAR_ERROR_CREATE_LINK_FAILURE                  0x01
#define NEAR_ERROR_CREATE_LINK_PSK_ERROR_USE            0x02
#define NEAR_ERROR_CREATE_LINK_TARGET_NOT_FOUND         0x03
#define NEAR_ERROR_CREATE_LINK_IND_INFO_NOT_ENOUGH      0x04
#define NEAR_ERROR_CREATE_LINK_INVALID_PARAMS           0x05
#define NEAR_ERROR_UPDATE_LINK_FAILURE                  0x01
#define NEAR_ERROR_UPDATE_LINK_TARGET_NOT_FOUND         0x02
#define NEAR_ERROR_UPDATE_LINK_IND_INFO_NOT_ENOUGH      0x03
#define NEAR_ERROR_UPDATE_LINK_INVALID_PARAMS           0x04
#define NEAR_ERROR_CONN_USER_TERM                       0x13

#define NEAR_CREATE_LINK_OP_INDEX           0x00
#define NEAR_UPDATE_LINK_OP_INDEX           0x01
#define NEAR_RELEASE_LINK_OP_INDEX          0x02

struct near_conn_item_t;

typedef struct {
    struct pp_buff *ppb;
} near_dt_buf_t;

typedef struct {
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct near_conn_item_t *conn;
} near_conn_event_param_t;

typedef union {
    void *param_ptr;
    near_conn_event_param_t *conn_opened;
    near_conn_event_param_t *conn_closed;
} near_conn_callback_param_t;

typedef enum {
    NEAR_CONN_EVENT_OPENED = BT_EVENT_GAP_CONN_EVENT_START,
    NEAR_CONN_EVENT_CLOSED,
    NEAR_CONN_EVENT_MTU_EXCHANGED,
    NEAR_CONN_EVENT_USER_CONFIRM,
    NEAR_CONN_EVENT_ENCRYPTED,
    NEAR_CONN_EVENT_RECV_KEY_DIST,
    NEAR_CONN_EVENT_UPDATE_REQ,
    NEAR_CONN_EVENT_PARAMS_UPDATE,
    NEAR_CONN_EVENT_SUBRATE_CHANGE,
    NEAR_CONN_EVENT_PHY_UPDATE,
    NEAR_CONN_EVENT_TX_POWER_REPORT,
} near_conn_event_t;

typedef int (*near_conn_callback_t)(uintptr_t connhdl, near_conn_event_t event, near_conn_callback_param_t param);

/**
 * scanning
 *
*/

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint16_t relate_lcid; // optional
    uint16_t scan_window;
    uint16_t scan_interval;
    uint8_t scan_chn_map;
    // uint8_t active_scan;
    uint8_t scan_phy;
    uint16_t filter_condition;
    uint16_t filter_enable;
} __attribute__ ((packed)) near_scan_config_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint8_t result; // 0x00 success, 0x01 failed, others reserved
    uint16_t scan_id;
} __attribute__ ((packed)) near_scan_config_rsp_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint16_t scan_id;
    // uint8_t scan_data_len;
    // uint8_t scan_data[1]; // optional
} __attribute__ ((packed)) near_scan_start_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint8_t result; // 0x00 success, 0x01 failed, others reserved
} __attribute__ ((packed)) near_scan_start_rsp_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint16_t scan_id;
} __attribute__ ((packed)) near_scan_stop_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint8_t result; // 0x00 success, 0x01 failed, others reserved
} __attribute__ ((packed)) near_scan_stop_rsp_t;

typedef struct {
    uint8_t subcode; // 0x0C
    uint16_t cmd_opcode;
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    // uint16_t relate_lcid; // optional, broadcast transport channel related lcid if broadcast carry lcid info
    uint8_t peer_type;
    // bt_bdaddr_t peer_addr; // peer mac address
    uint16_t rssi;
    uint8_t broadcast_data_len;
    uint8_t broadcast_data[1];
    // uint8_t scan_rsp_data_len;
    // uint8_t scan_rsp_data[1];
} __attribute__ ((packed)) near_scan_result_ind_t;

typedef struct {
    bt_status_t error_code;
} near_scan_started_t;

typedef struct {
    bt_status_t error_code;
} near_scan_stopped_t;

typedef struct {
    uint16_t device_apperance; // valid when non-zero
    uint32_t adv_interval_slots; // >= 40.96s <<advertising interval - long>> data type shall be used
    uint8_t le_role; // 0x00 periph, 0x01 central, 0x02 both and periph preferred for conn, 0x03 both and central preferred for conn
    uint8_t num_srvc_16_uuids;
    uint8_t num_srvc_128_uuids;
    uint8_t num_public_target_addr;
    uint8_t num_random_target_addr;
    uint8_t device_name_len;
    uint8_t big_info_data_len;
    int8_t tx_power_level;
    bt_addr_type_t le_addr_type;
    uint16_t manufacturer_company_id;
    const uint8_t *manufacturer_data;
    const uint16_t *srvc_16_uuid_le;
    const uint8_t *device_name;
    uint32_t le_features;
    uint32_t high_le_features;
    bt_bdaddr_t *le_bdaddr;
    bt_bdaddr_t *public_target_addr;
    bt_bdaddr_t *random_target_addr;
    const uint8_t *chm_indication;
    const uint8_t *ascs_srvc_data;
    // Broadcast Audio Announcement: Broadcast ID
    const uint8_t *broadcast_id;
    const uint8_t *smp_tk;
    const uint8_t *big_info;
    const uint8_t *broadcast_code;
    const uint8_t *rsi; // resolvable set identifier - 6 bytes
} near_dt_parsed_t;

typedef struct {
    bt_bdaddr_t peer_addr;
    bt_addr_type_t peer_type;
    bt_addr_type_t direct_addr_type;
    bt_bdaddr_t direct_addr; // TargetA or Public IA or Random IA
    const uint8_t *data;
    uint8_t data_length;
    int8_t tx_power;
    int8_t rssi;
    void *extra_parsed;
    near_dt_parsed_t parsed;
} near_scan_result_t;

typedef union {
    void *param_ptr;
    near_scan_started_t *scan_started;
    near_scan_stopped_t *scan_stopped;
    const near_scan_result_t *scan_result;
} near_scan_callback_param_t;

typedef enum {
    NEAR_SCAN_EVENT_STARTED = BT_EVENT_GAP_SCAN_EVENT_START,
    NEAR_SCAN_EVENT_STOPPED,
    NEAR_SCAN_EVENT_RESULT,
} near_scan_event_t;

typedef int (*near_scan_callback_t)(uintptr_t scan, near_scan_event_t event, near_scan_callback_param_t param);

typedef struct {
    uint16_t scan_interval_ms;      // default 30ms~60ms    LE 1M PHY
    uint16_t scan_window_ms;        // default 30ms         LE 1M PHY
    uint32_t scan_duration_ms;      // default 30.72s
    uint16_t bg_scan_interval_ms;   // default 1.28s        LE 1M PHY
    uint16_t bg_scan_window_ms;     // default 11.25ms      LE 1M PHY
} near_scan_timing_t;

typedef struct {
    bt_addr_type_t own_addr_type;
    bool active_scan: 1;
    bool background_scan: 1;
    bool initiating_scan: 1;
    bool has_custom_timing: 1;
    bool dont_auto_start: 1;
    bool filter_enable: 1;
    uint16_t relate_lcid; // optional
    uint8_t scan_chn_map;
    uint8_t scan_phy;
    uint16_t filter_condition;
    near_scan_timing_t custom_timing;
} near_scan_param_t;

typedef struct {
    uint8_t scan_handle;
    uint8_t scan_configed: 1;
    uint8_t scan_id_received: 1;
    uint8_t scan_started: 1;
    uint8_t background_scan: 1;
    uint8_t initiating_scan: 1;
    uint8_t active_scan: 1;
    uint8_t filter_enable: 1;
    uint8_t immediately_start: 1;
    bt_addr_type_t own_addr_type;
    uint8_t scan_stop_timer;
    uint8_t scan_chn_map;
    uint8_t scan_phy;
    uint16_t filter_condition;
    uint16_t relate_lcid; // optional
    uint16_t scan_interval_ms;
    uint16_t scan_window_ms;
    uint16_t scan_id;
    uint32_t duration_ms;
    near_scan_timing_t scan_timing;
    near_scan_callback_t scan_callback;
} near_scanning_t;

bt_status_t near_config_scanning(const near_scan_param_t *param, near_scan_callback_t cb);
bt_status_t near_start_scanning(uint32_t duration_ms);
bt_status_t near_stop_scanning(void);
near_scan_timing_t near_default_scan_timing(void);

/**
 * create link
 *
*/

typedef enum {
    NEAR_LINK_TRANS_MODE_UNICAST,
    NEAR_LINK_TRANS_MODE_DATA_MULTICAST,
    NEAR_LINK_TRANS_MODE_FEEDBACK_MULTICAST,
    NEAR_LINK_TRANS_MODE_BIDIR_MULTICAST,
    NEAR_LINK_TRANS_MODE_BROADCAST,
} near_link_trans_mode_t;

typedef enum {
    NEAR_SLB_LINK_TYPE_AM,
    NEAR_SLB_LINK_TYPE_UM,
    NEAR_SLB_LINK_TYPE_TM,
} near_slb_link_type_t;

typedef enum {
    NEAR_SLE_LINK_TYPE_SCO,
    NEAR_SLE_LINK_TYPE_ISO,
    NEAR_SLE_LINK_TYPE_ACL,
} near_sle_link_type_t;

typedef enum {
    NEAR_TRANSPORT_DIR_ONLY_G_LINK,
    NEAR_TRANSPORT_DIR_ONLY_T_LINK,
    NEAR_TRANSPORT_BIDIRECTIONAL,
} near_transport_direction_t;

typedef enum {
    NEAR_SLE_LINK_CONNECTED,
    NEAR_SLE_LINK_UPDATED,
    NEAR_SLE_LINK_DISCONNECTED,
} near_sle_link_status_t;

typedef struct {
    uint8_t hci_type; // 0x04
    uint8_t sle_event; // 0xEF
    uint8_t data_len;
} __attribute__ ((packed)) near_evt_header_t;

typedef struct {
    uint8_t subcode;
    uint16_t cmd_opcode;
    uint8_t result;
} __attribute__ ((packed)) near_command_status_t;

typedef struct {
    uint8_t subcode; // 0x0F
    uint16_t lcid;
    uint16_t num_completed;
} __attribute__ ((packed)) near_num_tx_completed_t;

typedef struct {
    bt_bdaddr_t local_addr;
} __attribute__ ((packed)) near_set_sle_addr_req_t;

typedef struct {
    uint8_t result;
} __attribute__ ((packed)) near_set_sle_addr_rsp_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint16_t src_tcid;
    bt_bdaddr_t peer_addr; // peer mac address
    uint8_t expected_link_trans_mode; // optional, slb only support unicast
    uint8_t expected_link_type; // optional
    uint8_t expected_direction; // optional
    uint16_t xqi; // optional, only for slb, transaction quality index, 0~256
    uint16_t aid; // optional, 0~4095
    uint8_t exclusive; // optional, when true indication to establish exclusive logical link
    uint8_t scan_phy; // 0 1M, 1 2M, 2 3M, other dedicated access layer params (optional)
    uint16_t scan_interval; // 0x60
    uint16_t scan_window;   // 0x50
    uint16_t conn_interval; // 0x0190
    uint16_t sub_interval;  // 0 - no sub events
    uint16_t max_data_len;  // 0x32
} __attribute__ ((packed)) near_create_link_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index; // the local_index in the request
    uint8_t result;
    uint16_t lcid; // radio access created lcid for src_tcid in the request
    // uint16_t xqi_list; // optional, only for slb, the lcid supported xqi list
    uint16_t aid_list; // optional, the lcid supported aid list
} __attribute__ ((packed)) near_create_link_rsp_t;

typedef struct {
    uint16_t lcid;
    uint8_t status; // creating, working, release
    uint16_t xqi_list; // optional, only for slb, the lcid supported xqi list
    uint16_t aid_list; // optional, the lcid supported aid list
    uint8_t direction; // optional
} __attribute__ ((packed)) near_slb_lcid_status_t;

typedef struct {
    uint8_t subcode; // 0x0E
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    bt_bdaddr_t peer_addr; // peer mac address
    uint16_t lcid;
    uint8_t status; // connected, updated, realeased
    // uint8_t link_trans_mode; // optional, slb only support unicast
    uint8_t link_type; // optional
    uint8_t reason; // 0x00 normal release, 0x01 abnormal release, 2~255 reserved
} __attribute__ ((packed)) near_link_status_ind_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint16_t src_tcid;
    bt_bdaddr_t peer_addr; // peer mac address
    uint16_t lcid;
    uint16_t slqi; // current transport channel sparklink qos index
    // uint16_t xqi; // optional, only for slb, transaction quality index, 0~256
    uint16_t conn_interval; // other dedicated access layer params (optional)
    uint16_t max_data_len;
} __attribute__ ((packed)) near_update_link_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index; // the local_index in the request
    uint8_t result;
    uint16_t lcid; // raido access created lcid for src_tcid in the request
    // uint16_t xqi_list; // optional, only for slb, the lcid supported xqi list
    uint16_t aid_list; // optional, the lcid supported aid list
} __attribute__ ((packed)) near_update_link_rsp_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    // bt_bdaddr_t peer_addr; // peer mac address
    // uint16_t src_tcid;
    // uint8_t extension;
    uint16_t lcid;
    uint16_t reason;
} __attribute__ ((packed)) near_release_link_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index; // the local_index in the request
    uint8_t result;
} __attribute__ ((packed)) near_release_link_rsp_t;

typedef struct {
    //uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint16_t target_local_index; // the local index in establish/modify/release
} __attribute__ ((packed)) near_cancel_operation_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint8_t result; // 0x00 success, 0x01 failed, others reserved
} __attribute__ ((packed)) near_cancel_operation_rsp_t;

typedef struct {
    bt_status_t error_code;
} near_init_started_t;

typedef struct {
    bt_status_t error_code;
} near_init_stopped_t;

typedef union {
    void *param_ptr;
    near_scan_started_t *scan_started;
    near_scan_stopped_t *scan_stopped;
    const near_scan_result_t *scan_result;
    near_init_started_t *init_started;
    near_init_stopped_t *init_stopped;
    near_conn_event_param_t *conn_opened;
    near_conn_event_param_t *conn_closed;
} near_init_callback_param_t;

typedef enum {
    NEAR_INIT_EVENT_SCAN_STARTED = BT_EVENT_GAP_SCAN_EVENT_START,
    NEAR_INIT_EVENT_SCAN_STOPPED,
    NEAR_INIT_EVENT_SCAN_RESULT,
    NEAR_INIT_EVENT_INIT_STARTED, // initiating started to start creating connection
    NEAR_INIT_EVENT_INIT_STOPPED, // initiating stopped due to conn established or failed
    NEAR_INIT_EVENT_CONN_OPENED = BT_EVENT_GAP_CONN_EVENT_START,
    NEAR_INIT_EVENT_CONN_CLOSED,
    NEAR_INIT_EVENT_CONN_MTU_EXCHANGED,
    NEAR_INIT_EVENT_USER_CONFIRM,
    NEAR_INIT_EVENT_CONN_ENCRYPTED,
    NEAR_INIT_EVENT_RECV_KEY_DIST,
    NEAR_INIT_EVENT_CONN_UPDATE_REQ,
    NEAR_INIT_EVENT_CONN_PARAMS_UPDATE,
    NEAR_INIT_EVENT_CONN_SUBRATE_CHANGE,
    NEAR_INIT_EVENT_CONN_PHY_UPDATE,
    NEAR_INIT_EVENT_TX_POWER_REPORT,
} near_init_event_t;

typedef int (*near_init_callback_t)(uintptr_t handle, near_init_event_t event, near_init_callback_param_t param);

typedef struct {
    uint16_t scan_interval_ms;
    uint16_t scan_window_ms;
    uint16_t initial_conn_interval_1_25ms;
    uint16_t sub_interval;
    uint32_t initiating_timeout_ms; // default 30.72s
} near_init_timing_t;

typedef struct {
    uint16_t src_tcid;
    uint16_t aid;
    uint8_t continue_initiating: 1;
    uint8_t has_valid_aid: 1;
    uint8_t exclusive: 1;
    uint8_t has_custom_timing: 1;
    uint8_t scan_phy; // 0 1M, 1 2M, 2 3M, other dedicated access layer params (optional)
    uint16_t max_data_len;  // 0x32
    bt_bdaddr_t peer_addr;
    near_init_timing_t init_timing;
} near_conn_param_t;

typedef struct {
    uint8_t init_handle;
    uint8_t is_conn_creating: 1;
    uint8_t is_direct_initiating: 1;
    uint8_t continue_initiating: 1;
    uint8_t exclusive_link: 1;
    uint16_t src_tcid;
    uint16_t aid;
    uint16_t max_data_len;
    uint8_t init_stop_timer;
    uint8_t scan_phy; // 0 1M, 1 2M, 2 3M, other dedicated access layer params (optional)
    bt_bdaddr_t peer_addr;
    near_conn_callback_t conn_callback;
    near_init_timing_t init_timing;
} near_initiating_t;

bt_status_t near_start_initiating(const near_conn_param_t *param, near_conn_callback_t cb);
bt_status_t near_cancel_initiating(void);
bt_status_t near_cancel_all_pend_initiating(bool also_cancel_curr_initiating);
bt_status_t near_terminate_connection(uint16_t connhdl, uint8_t reason);
bt_status_t near_terminate_all_connection(void);

/**
 * broadcasting
 *
*/

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint16_t relate_lcid; // optional, broadcast transport channel related lcid, only used to publish info
    uint16_t broadcast_interval; // ms
    uint8_t immediately_start; // optional
    uint16_t duration; // s, optional
    uint8_t broadcast_type; // 0x00
    uint8_t broadcast_chn_map; // 0x07
    uint16_t own_addr_type; // public or random
    uint16_t peer_addr_type; // public or random
    bt_bdaddr_t peer_addr; // peer mac address
    uint8_t broadcast_data_len;
    // uint8_t broadcast_data[1];
    // uint8_t scan_rsp_data_len;
    // uint8_t scan_rsp_data[1]; // optional
} __attribute__ ((packed)) near_broadcast_config_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint8_t result; // 0x00 success, 0x01 failed, others reserved
    uint16_t broadcast_id; // optional
} __attribute__ ((packed)) near_broadcast_config_rsp_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint16_t broadcast_id;
} __attribute__ ((packed)) near_broadcast_start_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint8_t result; // 0x00 success, 0x01 failed, others reserved
} __attribute__ ((packed)) near_broadcast_start_rsp_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint16_t broadcast_id;
} __attribute__ ((packed)) near_broadcast_stop_req_t;

typedef struct {
    // uint8_t version; // 0~15, interface version, curr is 0
    // uint16_t local_index;
    uint8_t result; // 0x00 success, 0x01 failed, others reserved
} __attribute__ ((packed)) near_broadcast_stop_rsp_t;

typedef struct {
    uint8_t broadcast_handle;
    bt_status_t error_code;
} near_broadcast_started_t;

typedef struct {
    uint8_t broadcast_handle;
    bt_status_t error_code;
} near_broadcast_stopped_t;

typedef union {
    void *param_ptr;
    near_broadcast_started_t *broadcast_started;
    near_broadcast_stopped_t *broadcast_stopped;
} near_broadcast_callback_param_t;

typedef enum {
    NEAR_BROD_EVENT_STARTED = BT_EVENT_GAP_ADV_EVENT_START,
    NEAR_BROD_EVENT_STOPPED,
    NEAR_BROD_EVENT_CONN_OPENED = BT_EVENT_GAP_CONN_EVENT_START,
    NEAR_BROD_EVENT_CONN_CLOSED,
    NEAR_BROD_EVENT_CONN_MTU_EXCHANGED,
    NEAR_BROD_EVENT_USER_CONFIRM,
    NEAR_BROD_EVENT_CONN_ENCRYPTED,
    NEAR_BROD_EVENT_RECV_KEY_DIST,
    NEAR_BROD_EVENT_CONN_UPDATE_REQ,
    NEAR_BROD_EVENT_CONN_PARAMS_UPDATE,
    NEAR_BROD_EVENT_CONN_SUBRATE_CHANGE,
    NEAR_BROD_EVENT_CONN_PHY_UPDATE,
    NEAR_BROD_EVENT_TX_POWER_REPORT,
} near_broadcast_event_t;

typedef int (*near_broadcast_callback_t)(uintptr_t handle, near_broadcast_event_t event, near_broadcast_callback_param_t param);

typedef struct {
    uint32_t broadcast_seqn;
    uint8_t broadcast_handle;
    uint8_t own_addr_type: 2;
    uint8_t directed_broadcasting: 1;
    bt_bdaddr_t local_addr;
    near_broadcast_callback_t broadcast_callback;
} __attribute__ ((packed)) near_bc_param_for_conn_t;

typedef struct {
    uint8_t broadcast_fixed_handle;
    uint8_t broadcast_type;
    uint8_t immediately_start: 1;
    uint8_t use_custom_local_addr: 1;
    uint8_t force_start: 1;
    uint8_t activity_priority;
    uint8_t broadcast_chn_map; // 0x07
    uint16_t relate_lcid; // optional, broadcast transport channel related lcid, only used to publish info
    uint16_t broadcast_interval_ms;
    uint16_t duration_sec;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    bt_bdaddr_t custom_local_addr;;
    near_dt_buf_t broadcast_data;
    near_dt_buf_t scan_rsp_data;
} near_broadcast_param_t;

typedef struct {
    uint8_t broadcast_handle;
    uint8_t broadcast_configed: 1;
    uint8_t broadcast_id_received: 1;
    uint8_t broadcast_started: 1;
    uint8_t directed_broadcasting: 1;
    uint8_t immediately_start: 1;
    uint8_t scannable: 1;
    uint16_t broadcast_id;
    uint8_t activity_priority;
    uint8_t broadcast_stop_timer;
    uint8_t broadcast_type;
    uint8_t broadcast_chn_map; // 0x07
    uint16_t relate_lcid; // optional, broadcast transport channel related lcid, only used to publish info
    uint16_t broadcast_interval_ms;
    uint16_t duration_sec;
    bt_bdaddr_t local_addr;
    near_broadcast_callback_t broadcast_callback;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    near_dt_buf_t broadcast_data;
    near_dt_buf_t scan_rsp_data;
} near_broadcasting_t;

uint8_t near_config_broadcasting(const near_broadcast_param_t *param, near_broadcast_callback_t cb, bool refresh);
bt_status_t near_start_broadcasting(uint8_t broadcast_handle);
bt_status_t near_stop_broadcasting(uint8_t broadcast_handle);

/**
 * common interfaces
 *
*/

void near_hci_init(hci_rx_acl_data_callback_t near_rx_acl_data, hci_acl_tx_done_callback_t near_acl_tx_done);
void near_hci_reset(void);
void near_set_sle_address(const bt_bdaddr_t *sle_addr);
uint32_t near_timing_ms_to_slots(uint32_t ms);
bool near_dt_buf_is_empty(const near_dt_buf_t *buf);
const uint8_t *near_dt_buf_data(const near_dt_buf_t *buf);
uint16_t near_dt_buf_len(const near_dt_buf_t *buf);
bool near_dt_buf_init_if_empty(near_dt_buf_t *buf);
bool near_dt_add_data_type(near_dt_buf_t *buf, uint8_t type, const uint8_t *data, uint16_t len);
bool near_dt_add_raw_data(near_dt_buf_t *buf, const uint8_t *data, uint16_t len);
void near_dt_buf_clear(near_dt_buf_t *buf);
bool near_dt_buf_has_same_data(const near_dt_buf_t *a, const near_dt_buf_t *b);

#ifdef __cplusplus
}
#endif
#endif /* NEARLINK_HOST_SUPPORT */
#endif /* __NEAR_HCI_H__ */