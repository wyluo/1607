/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __HCI_I_H__
#define __HCI_I_H__

#include "hci_transport.h"
#include "hci_service.h"
#include "co_hci.h"

#if defined(__cplusplus)
extern "C" {
#endif

struct hci_conn_flag_t {
    uint16_t is_in_use: 1;
    uint16_t conn_type: 3;
    uint16_t stream_type: 1;
    uint16_t addr_type: 3;
    uint16_t is_central: 1;
    uint16_t is_opened: 1;
    uint16_t is_tx_streaming: 1;
    uint16_t out_disconnecting: 1;
    uint16_t cannot_continue_send: 1;
    uint16_t acl_rx_flow_is_stopped: 1;
    uint16_t is_near_link_type: 1;
} __attribute__ ((packed));

typedef struct hci_conn_item_t {
    struct hci_conn_flag_t flag;
    bt_bdaddr_t peer_addr;
    uint16_t connhdl;
    /// Only valid when type is sco/iso
    uint16_t associate_acl_handle;
    uint8_t host_completed_rx_packets;
    uint8_t controller_pend_tx_packets;
    uint8_t group_id;
    uint8_t stream_id;
    void *priv_param;
} __attribute__ ((packed)) hci_conn_item_t;


typedef struct hci_global_t {
    bool initialized;
    bt_bdaddr_t bt_addr;
    bt_bdaddr_t le_addr;
    bt_bdaddr_t random_addr;
    osMutexId hci_buffer_mutex_id;
    struct hci_config_t hci_config;
    struct hci_bt_callback_t bt_callback;
    struct hci_conn_item_t conn_item[HCI_MAX_NUM_CONN_HANDLE];
    struct hci_event_wait_t cmpl_evt_wait;
    /**
     * fc config
     */
    hci_rx_flow_control_enable_t rx_fc_enable;
    hci_tx_flow_control_mode_t tx_fc_mode; // acl tx fc is always on
#ifdef CFG_SCO_OVER_HCI
    hci_sco_tx_flow_control_enable_t sco_tx_fc_enable;
#endif
    /**
     * iso rx
     */
#ifdef ISO_BEARER_SUPPORT
    struct single_link_head_t iso_rx_list;
    uint16_t rx_iso_host_alloced_max;
#endif
    /**
     * sco rx
     */
#ifdef CFG_SCO_OVER_HCI
    struct single_link_head_t sco_rx_list;
    uint16_t rx_sco_host_packet_left;
    uint16_t rx_sco_host_alloced_max;
#endif
    /**
     * evt & acl (bt and le ) rx
     */
    struct single_link_head_t evt_acl_rx_list; // evt and acl shall be handled in the order they received
    uint16_t rx_acl_host_packet_left;
    uint16_t rx_acl_host_alloced;
    uint16_t rx_acl_host_alloced_max;
    uint16_t rx_evt_host_alloced;
    uint16_t rx_evt_host_alloced_max;
    uint16_t rx_trace_host_alloced;
    uint16_t rx_trace_host_alloced_max;
    /**
     * cmd tx fc, cmd tx steps:
     * 1. cmd queued to cmd_pend_list and sent one by one or directly move to cmd_tx_list if no need wait
     * 2. cmd become outstanding_cmd and moved to cmd_tx_list
     * 3. hci_tx_buff_process send commands in cmd_tx_list
     * 4. wait outstanding_cmd's command complete or command status event
     * 5. do cmpl_status_cb() and finish curr outstanding_cmd
     * 6. move next cmd from cmd_pend_list to cmd_tx_list
     */
    struct single_link_head_t cmd_pend_list;
    struct single_link_head_t cmd_tx_list;
    struct pp_buff *outstanding_cmd;
    uint8_t cmd_wait_complete_timer;
    uint16_t tx_cmd_controller_left;
    uint16_t tx_cmd_host_alloced;
    uint16_t tx_cmd_host_alloced_max;
    /**
     * sco tx fc
     */
#ifdef CFG_SCO_OVER_HCI
    struct single_link_head_t sco_tx_list;
    uint16_t tx_sco_host_alloced_max;
    uint16_t tx_sco_packet_length;
    uint16_t tx_sco_controller_left;
    uint16_t tx_sco_controller_total;
#endif
    /**
     * bt acl tx fc
     */
    struct single_link_head_t bt_acl_tx_list;
    uint16_t bt_tx_acl_host_alloced_max;
    uint16_t bt_tx_acl_packet_length;
    uint16_t bt_tx_acl_controller_left;
    uint16_t bt_tx_acl_controller_total;
    bool acl_tx_wait_controller_cmpl;
    /**
     * le acl tx fc
     */
#if defined(BLE_HOST_SUPPORT)
    struct hci_le_callback_t le_callback;
#endif
#if defined(BLE_HOST_SUPPORT) || defined(NEARLINK_HOST_SUPPORT)
    struct single_link_head_t le_acl_tx_list;
    uint16_t le_tx_acl_host_alloced_max;
    uint16_t le_tx_acl_packet_length;
    uint16_t le_tx_acl_controller_left;
    uint16_t le_tx_acl_controller_total;
    bool le_share_bt_acl_tx_buffer;
#endif /* BLE_HOST_SUPPORT */
    /**
     * iso tx fc
     */
#ifdef ISO_BEARER_SUPPORT
    bool iso_tx_wait_controller_cmpl;
    struct single_link_head_t iso_tx_list;
    uint16_t tx_iso_host_alloced_max;
    uint16_t tx_iso_packet_length;
    uint16_t tx_iso_controller_left;
    uint16_t tx_iso_controller_total;
#endif

    btif_hci_trace_param_t trace_param;
} hci_global_t;

hci_global_t *hci_get_global(void);

bool hci_tx_buff_process(void);
void hci_rx_handle(struct hci_rx_desc_t *rx_desc);
struct pp_buff *hci_fc_each_link_has_tx_chance(hci_conn_type_t conn_type);

bt_status_t hci_simulate_event(const uint8_t *buff, uint16_t buff_len);
bt_status_t hci_send_cmd_direct(const uint8_t *cmd_packet, uint8_t packet_len);
struct hci_conn_item_t *hci_find_conn_by_address(hci_conn_type_t conn_type, bt_addr_type_t addr_type, const bt_bdaddr_t *peer_addr);
uint16_t hci_find_connhdl_by_address(hci_conn_type_t conn_type, bt_addr_type_t addr_type, const bt_bdaddr_t *peer_addr);
void hci_foreach_acl_conn_item(hci_conn_type_t conn_type, int (*cb)(void *priv_param, void *param), void *param);
struct hci_conn_item_t *hci_find_conn_by_handle(hci_conn_type_t type, uint16_t connhdl);
struct hci_conn_item_t *hci_find_acl_conn_item(hci_conn_type_t type, uint16_t connhdl);
struct hci_conn_item_t *hci_alloc_le_conn_and_report(uint16_t connhdl, uint8_t is_central,
                                                        uint8_t peer_addr_type, const bt_bdaddr_t *peer_addr);
void hci_handle_fc_on_disconnect(hci_conn_type_t conn_type, struct hci_conn_item_t *item, uint16_t connhdl);
struct hci_conn_item_t *hci_find_conn_by_priv_param(hci_conn_type_t type, void *priv_param);
struct hci_conn_item_t *hci_alloc_conn_item(hci_conn_type_t conn_type, uint8_t addr_type, const bt_bdaddr_t *peer_addr, uint16_t connhdl);
struct hci_conn_item_t *hci_find_conn_of_all_type(uint16_t connhdl);

#if defined(__cplusplus)
}
#endif
#endif /* __HCI_I_H__ */
