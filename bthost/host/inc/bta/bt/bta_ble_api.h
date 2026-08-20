/****************************************************************************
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

#pragma once

#include "bt_le_types.h"
#include "bta_lea_api.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 ****************************************************************************************
 *          ____  _           ____  _     _____      _    ____ ___
 *         | __ )| |_ __ _   | __ )| |   | ____|    / \  |  _ \_ _|
 *         |  _ \| __/ _` |  |  _ \| |   |  _|     / _ \ | |_) | |
 *         | |_) | || (_| |  | |_) | |___| |___   / ___ \|  __/| |
 *         |____/ \__\__,_|  |____/|_____|_____| /_/   \_\_|  |___|
 *
 ****************************************************************************************
 */

typedef struct
{
    /// Scan window
    uint16_t scan_window_ms;
    /// Scan Interval
    uint16_t scan_interval_ms;
    /// Scan Duration
    uint16_t scan_duration_ms;
} bta_ble_scan_param_t;

/// Host channel classification channel map
typedef struct
{
    uint8_t le_chn_map[5];
} bta_ble_chn_map_t;

/* --------------------------------------------------------------------------
 * BLE Core Event & Connection
 * ------------------------------------------------------------------------*/

/**
 * @brief       Register BLE core event callback
 * @param[in]   cb  Callback function to receive BLE core events
 */
void bta_ble_register_event_callback(bt_ble_core_evt_handler_func cb);

/**
 * @brief       Unregister BLE core event callback
 * @param[in]   cb  Previously registered callback function
 */
void bta_ble_unregister_event_callback(bt_ble_core_evt_handler_func cb);

/**
 * @brief       Get BLE device address by connection index
 * @param[in]   conidx  Connection index
 * @param[out]  addr    Pointer to address structure to fill
 * @return      true if address found, false otherwise
 */
bool bta_ble_get_addr_by_conidx(uint8_t conidx, ble_bdaddr_t *addr);

bool bta_ble_get_addr_by_conhdl(uint16_t conhdl, ble_bdaddr_t *addr);

/**
 * @brief       Get connection handle by connection index
 * @param[in]   conidx  Connection index
 * @return      Connection handle
 */
uint16_t bta_ble_get_conhdl_by_conidx(uint8_t conidx);

/**
 * @brief       Check if a BLE connection is active by device address
 * @param[in]   addr  BLE device address
 * @return      true if connected, false otherwise
 */
bool bta_ble_is_connection_on_by_addr(const ble_bdaddr_t *addr);

/**
 * @brief       Disconnect BLE device by address
 * @param[in]   addr  BLE device address
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_disconnect(const ble_bdaddr_t *addr);

/**
 * @brief       Disconnect all active BLE connections
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_disconnect_all(void);

/**
 * @brief       Set and update preferred BLE connection parameters for a given device or all connected devices
 * @param[in]   addr                  BLE device address, if addr == NULL, means all connected devices
 * @param[in]   min_intv_ms           Minimum connection interval in milliseconds
 * @param[in]   max_intv_ms           Maximum connection interval in milliseconds
 * @param[in]   superv_timeout_ms     Supervision timeout in milliseconds
 * @param[in]   max_latency           Maximum peripheral latency
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_update_conn_param(const ble_bdaddr_t *addr, uint32_t min_intv_ms, uint32_t max_intv_ms,
                              uint32_t superv_timeout_ms, uint16_t max_latency);

/**
 * @brief       Get current connection interval for a device
 * @param[in]   addr  BLE device address
 * @return      Connection interval in units
 */
uint16_t bta_ble_get_conn_interval(const ble_bdaddr_t *addr);

/**
 * @brief       Remove bonding information for a device
 * @param[in]   addr  BLE device address
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_remove_bond_info(const ble_bdaddr_t *addr);

/**
 * @brief       Send pairing response to a device
 *
 * @param[in] addr     BLE device address
 * @param[in] require  SMP Pairing requirements
 * @param[in] error    SMP Pairing failed code if upper want to reject request
 *
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_send_pairing_rsp(const ble_bdaddr_t *addr, const bt_pairing_reqiure_t *require, uint8_t error);

/**
 * @brief       Send pairing request/ enable link encryption or security request to a device
 *
 * @param[in] addr     BLE device address
 * @param[in] require  SMP Pairing requirements
 *
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_start_authentication(const ble_bdaddr_t *addr, const bt_pairing_reqiure_t *require);

/**
 * @brief       Send pairing user data cfm to a device
 *
 * @param[in] addr     BLE device address
 * @param[in] type     SMP Pairing user data type
 * @param[in] p_input  SMP Pairing user data input
 *
 */
int bta_ble_send_user_input_rsp(const ble_bdaddr_t *addr,
                                bt_ble_smp_input_type_e type, const bt_ble_smp_input_t *p_input);

/* --------------------------------------------------------------------------
 * BLE Local Device Info
 * ------------------------------------------------------------------------*/
/**
 * @brief       Set local BLE device configurations
 * @param[in]   p_cfg configurations
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_set_device_config(const bt_ble_dev_cfg_t *p_cfg);

/**
 * @brief       Set local BLE device name
 * @param[in]   name  Name string
 * @param[in]   len   Name length
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_set_local_name(const char *name, uint8_t len);

/**
 * @brief       Get local BLE device name
 * @param[out]  name_buf  Buffer to receive local name
 * @param[in]   buf_len   Buffer length
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_get_local_name(char *name_buf, uint8_t buf_len);

/**
 * @brief       Set local BLE address
 * @param[in]   addr  Local BLE address
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_set_local_addr(const ble_bdaddr_t *addr);

/**
 * @brief       Get local BLE address
 * @param[out]  addr  Pointer to address structure to fill
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_get_local_addr(ble_bdaddr_t *addr);

/**
 * @brief       Get local IRK (Identity Resolving Key)
 * @param[out]  irk  Pointer to IRK structure to fill
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_get_local_irk(bt_ble_gap_irk_t *irk);

/**
 * @brief       Get peer IRK by BLE address
 * @param[in]   addr  Peer device address
 * @param[out]  irk   Pointer to IRK structure to fill
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_get_peer_irk_by_addr(const ble_bdaddr_t *addr, bt_ble_gap_irk_t *irk);

/**
 * @brief       Add device to resolving list
 * @param[in]   count Resolving list item count
 * @param[in]   item_list Resolving list item
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_add_resolving_list(uint8_t count, const bt_ble_resolving_item_t *item_list);

/**
 * @brief       Remove all devices from resolving list
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_clear_resolving_list(void);

/**
 * @brief       Add device to filter accept list
 * @param[in]   count Filter list item count
 * @param[in]   addr_list  Peer device address list
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_add_filter_accept_list(uint8_t count, const ble_bdaddr_t *addr_list);

/**
 * @brief       Remove all devices from filter accept list
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_clear_filter_accept_list(void);

/* --------------------------------------------------------------------------
 * BLE Custom Advertising
 * ------------------------------------------------------------------------*/

/**
 * @brief       Write custom advertising data
 * @param[in]   param  Custom advertising parameter structure
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_custom_adv_write_info(bt_ble_gap_cus_adv_param_t *param);

/**
 * @brief       Start custom advertising
 * @param[in]   actv_user  Advertising activity type / user
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_custom_adv_start(bt_ble_gap_adv_activity_t actv_user);

/**
 * @brief       Stop custom advertising
 * @param[in]   actv_user  Advertising activity type / user
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_custom_adv_stop(bt_ble_gap_adv_activity_t actv_user);

/**
 * @brief       Check if custom advertising is enabled
 * @param[in]   actv_user  Advertising activity type / user
 * @return      true if advertising is active, false otherwise
 */
bool bta_ble_custom_adv_is_enabled(bt_ble_gap_adv_activity_t actv_user);

/**
 * @brief       Register a customer advertising event callback
 * @param[in]   cb  Customer advertising event callback
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_custom_adv_evt_cb_register(bt_ble_custom_adv_event_func cb);

/**
 * @brief       Deregister BLE advertising for a specific user
 * @param[in]   user  Advertising user identifier
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_deregister_adv(bt_ble_gap_adv_user_t user);

/**
 * @brief       Force enable or disable BLE advertising for a specific user
 * @param[in]   user    Advertising switch user identifier
 * @param[in]   enable  true to enable advertising, false to disable
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_force_switch_adv(bt_ble_adv_switch_user_t user, bool enable);

/* --------------------------------------------------------------------------
 * BLE Scan device API
 * ------------------------------------------------------------------------*/
/**
 * @brief       Start to scan peripheral devices advertising
 *
 * @param[in]   param   Scan parameters
 * @return      0 if successful, non-zero otherwise
 *
 */
int bta_ble_gap_start_scan(bta_ble_scan_param_t *param);

/**
 * @brief       Stop to scan peripheral devices advertising
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_gap_stop_scan(void);

/**
 * @brief       Set Host channel classification
 *
 * @param[in] channel_map
 *              Channel map value 37 bits valid, bit(n) = 0 is bad, 1 is unknown
 *
 * @return      0 if successful, non-zero otherwise
 */
int bta_ble_gap_set_chn_classification(bta_ble_chn_map_t channel_map);

#ifdef __cplusplus
}
#endif
