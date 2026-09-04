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
#ifndef __NEAR_DTCP_H__
#define __NEAR_DTCP_H__
#include "near_hci.h"
#ifdef __cplusplus
extern "C" {
#endif

#if defined (BUILD_BTH_ROM)
#define __NEAR_STATIC
#else
#define __NEAR_STATIC static
#endif

#define NEAR_DEVICE_ID_BASE 0x50
#define NEAR_DEVICE_ID_1 (NEAR_DEVICE_ID_BASE + 0)
#define NEAR_DEVICE_ID_2 (NEAR_DEVICE_ID_BASE + 1)
#define NEAR_DEVICE_ID_3 (NEAR_DEVICE_ID_BASE + 2)

#define NEAR_CONN_ID_PREFIX 0x2000
#define NEAR_CONN_ID_1 (NEAR_CONN_ID_PREFIX|NEAR_DEVICE_ID_1)
#define NEAR_CONN_ID_2 (NEAR_CONN_ID_PREFIX|NEAR_DEVICE_ID_2)
#define NEAR_CONN_ID_3 (NEAR_CONN_ID_PREFIX|NEAR_DEVICE_ID_3)

#define NEAR_CONTINUE_LOOP (true)
#define NEAR_END_LOOP (false)

#define NEAR_UNKNOWN_TX_POWER           0x7F
#define NEAR_UNKNOWN_RSSI               0x7F
#define NEAR_INVALID_BROADCAST_HANDLE   0xFF
#define NEAR_INVALID_CONIDX             0xFF
#define NEAR_INVALID_CONN_HANDLE        0xFFFF
#define NEAR_INVALID_LCID               0xFFFF
#define NEAR_LCID_MASK                  0xFFFF
#define NEAR_MAX_CHAN_PER_LINK          (32)
#define NEAR_ALL_CONNS                  0xFFFFFFFF

#define NEAR_BASIC_MODE_PDU_HEADER_LEN (4)

typedef struct {
    uint16_t tcid; // peer tcid for unicast channel, local tcid for broadcast channel
    uint16_t length;
    uint8_t sdu[1];
} __attribute__ ((packed)) near_basic_pdu_t;

/**
 * CCBT only valid for SLE, the data transported in CCBT is directly formatted same as SLE data frame.
 * So the CCBT data is transported transparently, no need add TCID header info, therefor no need alloc fixed tcid.
 * CCBT uses SLE basic broadcast frame, SLE extended broadcast frame, or SLE discover rsp frame to transport.
 *
 * DTTC also is a transparent transport channel, no need to alloc a fixed tcid.
*/

#define NEAR_LAST_FIXED_TCID 0x00FF

typedef enum {
    NEAR_INVALID_TCID           = 0x0000, // not used
    NEAR_TCID_SLB_CMTC          = 0x0001, // common management transport channel - conn mgr/measure mgr/qos mgr pdu
    NEAR_TCID_SLE_CMTC          = 0x0002,
    NEAR_TCID_SLB_SMTC          = 0x0009, // service management transport channel - ssap pdu
    NEAR_TCID_SLE_SMTC          = 0x000A,
    NEAR_TCID_SLB_RSMT          = 0x0010, // SLB relay service management
    NEAR_TCID_MDCT              = 0x0011, // multi-domain control transport channel
    NEAR_TCID_5GIT              = 0x0012, // 5g interworking transport channel
    NEAR_TCID_CCBT              = 0x0000, // Common control broadcast transport channel (control plane broadcast data)
    NEAR_TCID_DTTC              = 0x0000, // service flow data transport channel (user plane data between nerlink devices, can be bc/mc/uc traffic)
    // 0x0013~0x00FF reserved fixed tcid
    NEAR_TCID_BROADCAST_START   = 0x0100,
    NEAR_TCID_BROADCAST_LAST    = 0x01FF,
    NEAR_TCID_MULTICAST_START   = 0x0200,
    NEAR_TCID_MULTICAST_LAST    = 0x02FF,
    NEAR_TCID_UNICAST_START     = 0x0300,
    NEAR_TCID_UNICAST_LAST      = 0x0FFF,
    // 0x1000~0xFFFF reserved dynamic tcid
} near_tcid_enum_t;

typedef enum {
    NEAR_CHAN_MODE_BASIC       = 0x00, // mandatory mode, no need query peer transport mode capbility before establish channel
    NEAR_CHAN_MODE_RELIABLE    = 0x01,
    NEAR_CHAN_MODE_STREAM      = 0x02,
    NEAR_CHAN_MODE_TRANSPARENT = 0x03,
} near_channel_mode_t;

typedef enum {
    NEAR_CHANNEL_CLOSED = 0,
    NEAR_CHANNEL_DISCONNECTING,
    NEAR_CHANNEL_RECONFIGING,
    NEAR_CHANNEL_CONNECTING,
    NEAR_CHANNEL_OPENED,
} near_channel_state_t;

typedef struct {
    uint16_t support_relay: 1;
    uint16_t support_measure: 1;
    uint16_t support_slb: 1;
    uint16_t support_sle: 1;
    uint16_t support_max_mtu: 1;
    uint16_t support_max_mps: 1;
    uint16_t support_reliable_mode: 1;
    uint16_t support_stream_mode: 1;
    uint16_t support_transparent_mode: 1;
} near_device_capabilities_t;

struct near_svc_node_t;
struct near_prf_node_t;
struct near_prf_reg_t;
struct near_desc_item_t;
struct near_notify_reg_t;
struct near_ssap_prep_write_t;
struct near_conn_item_t;
struct near_channel_port_t;
struct near_desc_list_attribute_t;

typedef struct {
    struct near_svc_node_t *next;
} near_svc_list_t;

typedef struct {
    struct near_prf_node_t *next;
} near_prf_list_t;

typedef struct {
    struct near_prf_reg_t *next;
} near_prf_reg_list_t;

typedef struct {
    bt_bdaddr_t peer_addr;
    bt_addr_type_t peer_type;
    uint8_t device_paired: 1; // pairing done successfully or prev bonded
    uint8_t device_bonded: 1; // device paired but may be not bonded due to bonding_type is non bonding or LE legacy pairing LTK not distributed
    uint8_t secure_pairing: 1;
    uint8_t bonded_with_num_compare: 1;
    uint8_t bonded_with_passkey_entry: 1;
    uint8_t bonded_with_oob_method: 1;
    uint8_t peer_irk_distributed: 1;
    uint8_t peer_csrk_distributed: 1;
    uint8_t peer_irk[16];
    uint8_t peer_csrk[16];
    uint8_t ltk[16];
    uint8_t local_ltk[16];
    uint8_t rand[8];
    uint8_t local_rand[8];
    uint8_t ediv[2];
    uint8_t local_ediv[2];
    uint8_t enc_key_size;
    uint8_t has_client_cache: 1;
} near_bond_sec_t;

typedef enum {
    NEAR_CHAN_EVENT_OPENED = BT_EVENT_L2CAP_OPENED,
    NEAR_CHAN_EVENT_CLOSED,
    NEAR_CHAN_EVENT_TX_DONE,
    NEAR_CHAN_EVENT_RX_DATA,
    NEAR_CHAN_EVENT_RX_DONE,
    NEAR_CHAN_EVENT_ACCEPT,
    NEAR_CHAN_EVENT_CREDIT_IND,
} near_channel_event_t;

typedef enum {
    NEAR_CHAN_ACCEPT_REQ = 0,
    NEAR_CHAN_REJECT_REQ,
    NEAR_CHAN_UPPER_ACCEPT,
} near_channel_accept_result_t;

typedef struct  {
    struct single_link_node_t node;
    struct near_channel_port_t *port;
    uint16_t target_profile;
    uint16_t remote_l2cap_psm;
    struct near_conn_item_t *conn;
} near_conn_open_req_t;

typedef struct {
    uint8_t error_code;
    uint8_t con_idx;
    bool is_initiator;
    bool dont_report_tx_done;
    hci_conn_type_t conn_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    uint16_t connhdl;
    uint16_t remote_mtu;
    int16_t free_credits;
    uint8_t channel_mode;
    uint32_t channel_handle;
    void *tx_priv_rx_ppb;
} near_channel_param_t;

typedef struct {
    hci_conn_type_t conn_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    uint16_t conn_handle;
    uint16_t remote_scid;
    uint16_t remote_req_psm;
    uint8_t con_idx;
    uint8_t identifier;
    uint16_t target_profile;
} near_channel_accept_t;

typedef union {
    void *param_ptr;
    near_channel_param_t *opened;
    near_channel_param_t *closed;
    near_channel_param_t *tx_done;
    near_channel_param_t *rx_data;
    near_channel_accept_t *accept;
    near_channel_param_t *credit_ind;
} near_channel_callback_param_t;

typedef int (*near_channel_callback_t)(uintptr_t connhdl, near_channel_event_t event, near_channel_callback_param_t param);

typedef struct near_channel_port_t {
    struct single_link_node_t node;
    uint16_t local_l2cap_psm;
    uint16_t expected_rx_mtu;
    uint8_t conn_count;
    bool is_in_listen;
    uint8_t initial_credits;
    uint8_t credit_give_step;
    near_channel_callback_t channel_callback;
} near_channel_port_t;

#define NEAR_MAX_CHANNELS_PER_LINK (32)
#define NEAR_MAX_QOS_FLOWS_PER_TCID (8)
#define NEAR_MAX_QOS_RULES_PER_FLOW (16)
#define NEAR_INVALID_QFI (0xFFFF)

typedef struct {
    uint16_t aid; // 0xF9F 3999 invalid
    uint16_t src_port; // 0x0000 invalid
    uint16_t dst_port; // 0x0000 invalid
} __attribute__ ((packed)) near_qos_rule_t; // contain one or more valid fields

typedef struct {
    uint8_t sample_rate; // enum 16, 24, 32, 48, 96, 128, khz, extended parameter
    uint8_t sample_bits; // enum 16, 24, 32, bits per sample, extended parameter
    uint16_t service_period; // 1~1000, ms, extended parameter
    uint16_t packet_size; // 0~4095, byte, extended parameter
} __attribute__ ((packed)) near_ext_qos_params_t;

typedef struct {
    uint8_t slqi; // index of standard qos parameters
    uint8_t reource_type; // enum gbr, non-gbr, spare2, spare1
    uint8_t priority_level; // 1 ~ 8
    uint16_t packet_delay_budget; // 0~1023, per 0.5ms
    uint8_t packet_error_rate; // 0~9, 10^(-packet_error_rate)
    uint16_t averaging_window; // 0 ~ 4095, ms
    uint16_t max_data_burst_size; // 0 ~ 4095, byte
} __attribute__ ((packed)) near_qos_params_t;

typedef struct {
    near_qos_params_t link_qos;
    uint32_t gfbr; // grant flow bit rate, kbit/s
    uint32_t mfbr; // maximum flow bit rate, kbit/s
    bool disable_dynamic_qos_control; // default is enable
} __attribute__ ((packed)) near_qos_info_t;

typedef struct {
    uint16_t qfi;
    near_qos_info_t qos_info;
    uint16_t num_qos_rule; // 1 ~ 256
} __attribute__ ((packed)) near_qos_flow_t;

typedef struct {
    struct single_link_head_t node;
    uint8_t local_initiate;
    uint8_t dedicated_qfi_and_tcid;
    uint8_t asynchronous;
    uint8_t broadcast;
    uint8_t disable_dynamic_qos_control;
    uint8_t disable_allocation_and_reserve;
    near_qos_flow_t qos_flow;
} near_qos_flow_node_t;

typedef struct {
    near_qos_params_t qos_param;
    near_ext_qos_params_t ext_param;
} near_qos_flow_param_t;

typedef struct {
    near_qos_flow_node_t *qos_flow;
} near_qos_flow_item_t;

typedef struct {
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t aid;
} __attribute__ ((packed)) near_port_config_t;

typedef struct {
    struct single_link_node_t node;
    struct near_conn_item_t *conn;
    uint32_t channel_handle;
    uint16_t src_tcid;
    uint16_t dst_tcid;
    uint16_t peer_rx_mtu;
    uint16_t peer_rx_mps;
    uint16_t attached_num_qos_flows;
    uint16_t src_port;
    uint16_t dst_port;
    uint16_t aid;
    uint8_t max_port_cfg_num;
    uint8_t curr_port_cfg_num;
    uint8_t channel_mode;
    near_channel_callback_t channel_callback;
    near_channel_state_t state;
    near_port_config_t *port;
    near_ext_qos_params_t ext_qos_param;
    near_qos_flow_item_t *qos_flow_array;
    near_qos_flow_param_t combined_qos_param; // if mult qos flow beared on the channel, multi nearlink qos param shall combined into one param

    uint8_t disconnect_req_timeout_timer;
    uint8_t disconnect_req_reason;
    uint8_t is_initiator: 1;
    uint8_t disc_req_pending: 1;
    uint8_t disc_channel_after_conn_rsp: 1;
    uint8_t dont_report_close_event: 1;

    /**
     * MTU is not a negotiated value, it is an infomational parameter that each device
     * can specify independently. It indicates to the remote device that the local
     * device can receive, in this channel, an MTU larger than the minimum required.
     * All l2cap shall support a min MTU of 48 octets over the ACL-U logical link and
     * 23 octets over the LE-U logical link. A request specify any MTU gerater than
     * or equal to the min MTU for the channel shall be accepted. A request specifying
     * an MTU smaller than the min MTU for the channel may be rejcted. The default value
     * is 672 octets.
     */
    uint16_t expected_mtu_size;
    uint16_t local_rx_mtu; // max transmission unit, max sdu size
    uint16_t remote_rx_mtu;

    struct single_link_head_t tx_pend_list;
    struct pp_buff *curr_l2cap_sdu;
    uint16_t local_rx_mps; // max pdu payload size
    uint16_t remote_rx_mps;
    uint16_t tx_credits;
    uint16_t rx_credits;
    uint8_t rx_initial_credits;
    uint8_t rx_credit_give_step;
} near_channel_t;

typedef struct {
    uint8_t is_initiator: 1;
    uint8_t is_mtu_exchanged: 1;
    uint8_t tx_pending: 1;
    uint8_t for_prep_write: 1;
} __attribute__ ((packed)) near_ssap_channel_flag_t;

typedef struct {
    near_channel_t head;
    uint16_t connhdl;
    uint16_t tcid;
    uint16_t peer_version;
    uint16_t peer_rx_mtu;
    uint16_t local_rx_mtu;
    uint8_t rsp_wait_timer;
    uint8_t curr_perp_num;
    near_ssap_channel_flag_t flag;
    struct near_conn_item_t *conn;
    struct near_ssap_prep_write_t *perp;
    struct single_link_head_t rx_req_pendq;
    struct single_link_head_t req_ind_tx_q;
    struct single_link_head_t cmd_ntf_tx_q;
} near_ssap_channel_t;

typedef struct {
    uint32_t is_in_use: 1;
    uint32_t is_opened: 1;
    uint32_t is_slb_link: 1;
    uint32_t grant_node: 1;
    uint32_t disconnecting: 1;
    uint32_t authenticated: 1;
    uint32_t encrypted: 1;
    uint32_t encrypt_wait_report: 1;
    uint32_t disconnect_by_acl: 1;
    uint32_t mtu_wait_report: 1;
    uint32_t is_mtu_exchanged: 1;
    uint32_t ssap_conn_initialized: 1;
    uint32_t ssap_tx_wait_rsp_sent: 1;
    uint32_t ssap_tx_sec_block: 1;
    uint32_t ssap_rx_sec_block: 1;
    uint32_t sec_let_app_confirm: 1;
    uint32_t auth_mitm_protection: 1;
} __attribute__ ((packed)) near_conn_flag_t;

typedef struct near_conn_item_t {
    uint16_t connhdl;
    uint8_t con_idx;
    hci_conn_type_t conn_type;
    bt_bdaddr_t peer_addr;
    bt_addr_type_t peer_type;
    near_conn_flag_t conn_flag;
    uint8_t ccsc_id_seed;
    uint8_t ccsc_req_tx_timer;
    uint8_t close_timer_when_no_chan;
    uint16_t qfi_seed;
    uint16_t peer_max_mtu;
    uint16_t peer_max_mps;
    bt_bdaddr_t peer_slb_address;
    bt_bdaddr_t peer_sle_address;
    near_conn_callback_t conn_callback;
    near_ssap_channel_t ssap_channel;
    struct single_link_head_t channel_list;
    struct single_link_head_t qos_flow_list;
    struct single_link_head_t ccsc_req_tx_list;
    struct single_link_head_t service_flow_req_list;
    near_device_capabilities_t peer_capabilities;
    near_svc_list_t svc_list;
    near_prf_list_t prf_list;
    struct co_list_node peer_service_cache;
    struct near_notify_reg_t *server_tx_ntf;
    uint16_t tx_reg_count;
} near_conn_item_t;

typedef struct {
    uint16_t service_uuid;
    uint16_t start_handle;
    uint16_t max_handles;
} near_service_uuid_handle_t;

typedef struct {
    near_service_uuid_handle_t (*get_service_uuid_handle)(uint16_t service_uuid);
    uint16_t custom_16_bit_service_start_handle;
    uint16_t custom_128_bit_service_start_handle;
    uint16_t custom_max_handles_per_service;
} near_service_handle_cfg_t;

typedef union {
    void *param_ptr;
} near_global_event_param_t;

typedef enum {
    NEAR_GLOBAL_EVENT_STACK_READY,
} near_global_event_t;

typedef int (*near_global_callback_t)(uintptr_t priv, near_global_event_t event, near_global_event_param_t param);

typedef struct {
    void (*parse_near_data_types)(near_scan_result_t *result);
    uint32_t (*get_near_desc_opflag)(const struct near_desc_item_t *desc_list, uint8_t desc_count);
} near_external_callback_t;

typedef struct {
    const bt_bdaddr_t *local_sle_address;
    const near_service_handle_cfg_t *handle_cfg;
    near_global_callback_t global_callback;
    near_external_callback_t *near_external_callback;
    const char *local_device_name;
    uint32_t local_appearance;
} near_stack_config_t;

#define NEAR_MAX_NUM_PEND_INIT (5)
#define NEAR_MAX_BROD_ACTIVITY (5)
#define NEAR_MAX_BC_PARAM_FOR_CONN (NEAR_MAX_BROD_ACTIVITY)
#define NEAR_DEVICE_NAME_MAX_LEN (63)

typedef struct {
    void (*conn_item_open_close)(hci_conn_item_t *conn_item, bool open, uint8_t error_code, near_conn_callback_t cb);
    near_external_callback_t *near_external_callback;
    near_global_callback_t global_callback;
    struct co_list_node local_service_database;
    near_service_handle_cfg_t service_handle_cfg;
    near_channel_callback_t ssap_callback;
    uint16_t nearlink_version; // 0x0100 v1.0
    uint16_t custom_16_bit_service_count;
    uint16_t custom_128_bit_service_count;
    uint8_t local_service_struct_hash[16];
    uint8_t init_handle_seed;
    uint8_t scan_handle_seed;
    uint8_t bc_handle_seed;
    uint32_t broadcast_seqn_seed;
    near_scanning_t curr_scan;
    near_initiating_t curr_init;
    near_initiating_t pend_init[NEAR_MAX_NUM_PEND_INIT];
    near_broadcasting_t broadcast_item[NEAR_MAX_BROD_ACTIVITY];
    near_bc_param_for_conn_t bc_param_for_conn[NEAR_MAX_BC_PARAM_FOR_CONN];
    uint8_t prf_id_seed;
    uint8_t ssap_proc_seqn_seed;
    uint8_t max_prep_write_item;
    near_prf_reg_list_t prf_reg_list;
    uint16_t local_index;
    uint16_t broadcast_tcid_seed;
    uint16_t multicast_tcid_seed;
    uint16_t unicast_tcid_seed;
    near_device_capabilities_t local_capabilities;
    bt_bdaddr_t local_slb_address;
    bt_bdaddr_t local_sle_address;
    uint16_t local_max_mtu;
    uint16_t local_max_mps;
    uint32_t near_stack_is_ready: 1;
    uint32_t send_sec_error_rsp_directly: 1;
    uint32_t stack_initialized: 1;
    uint32_t local_appearance;
    struct single_link_head_t conn_open_req_list;
    uint8_t near_acl_link_count;
    uint8_t device_name_len;
    char local_device_name[NEAR_DEVICE_NAME_MAX_LEN+1];
} near_global_t;

void near_dtcp_init(void);
void near_stack_init(const near_stack_config_t *cfg);
void near_stack_prepare_ready(void);
void near_callback_parse_data_types(near_scan_result_t *result);
uint32_t near_callback_get_desc_opflag(const struct near_desc_list_attribute_t *desc_list, uint8_t desc_count);

near_global_t *near_get_global(void);
void near_set_local_device_name(const char *name, uint8_t len);
const char *near_get_local_device_name(uint8_t *name_len);
const bt_bdaddr_t *near_get_local_sle_address(void);
void near_set_local_appearance(uint32_t appearance);
uint32_t near_get_local_appearance(void);

near_conn_item_t *near_get_conn_item(uint16_t connhdl);
uint32_t near_conn_bf(uint8_t con_idx);
uint16_t near_conn_idx_as_hdl(uint8_t con_idx);
void near_foreach_conn_item(hci_conn_type_t conn_type, int (*cb)(near_conn_item_t *conn, void *param), void *param);
void near_dtcp_defer_free_rx_buffer(struct pp_buff *ppb);
void near_dtcp_notify_rx_done_event(uint16_t connhdl, uint16_t tcid);

#ifdef __cplusplus
}
#endif
#endif /* __NEAR_DTCP_H__ */
