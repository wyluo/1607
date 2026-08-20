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
#ifndef __LE_APCF_H__
#define __LE_APCF_H__

#include "bt_stack_status.h"

#if defined(__cplusplus)
extern "C" {
#endif

#define APCF_BD_ADDRESS_LEN             (6)
#define APCF_MAX_UUID_DATA_LEN          (16)
#define APCF_MAX_SERV_DATA_LEN          (29)

typedef enum le_apcf_opcode
{
    /// 0x00 - APCF Enable
    LE_APCF_OP_ENABLE = 0x00,
    /// 0x01 - APCF Set Filtering parameters
    LE_APCF_OP_SET_FILTERING_PARAMETERS = 0X01,
    /// 0x02 - APCF Broadcaster Address
    LE_APCF_OP_BROADCASTER_ADDRESS = 0X02,
    /// 0x03 - APCF Service UUID
    LE_APCF_OP_SERVICE_UUID = 0X03,
    /// 0x04 - APCF Service Solicitation UUID
    LE_APCF_OP_SERVICE_SOLICITATION_UUID = 0X04,
    /// 0x05 - APCF Local Name
    LE_APCF_OP_LOCAL_NAME = 0X05,
    /// 0x06 - APCF Manufacturer Data
    LE_APCF_OP_MANUFACTURER_DATA = 0X06,
    /// 0x07 - APCF Service Data
    LE_APCF_OP_SERVICE_DATA = 0X07,
    /// 0x08 - APCF Transport Discovery Service
    LE_APCF_OP_TRANSPORT_DISCOVERY_SERVICE = 0X08,
    /// 0x09 - APCF AD Type Filter
    LE_APCF_OP_AD_TYPE_FILTER = 0X09,
    /// 0x10 ~ 0xAF - Reserved for future use
    /// 0xB0 ~ 0xDF - Reserved for vendor
    /// 0xE0 ~ 0xFE - Reserved for future use
    /// 0xFF - APCF Read extended Features
    LE_APCF_OP_READ_EXTENDED_FEATURES = 0XFF,
} le_apcf_op_e;

/// Delete will clear the specific filter along with associated feature entries in other tables.
/// Clear will clear all the filters and associated entries in other tables.
typedef enum le_apcf_action
{
    /// 0x00 - Ignored
    LE_APCF_ACTION_IGNORE = 0x00,
    /// 0x00 - Add
    LE_APCF_ACTION_ADD = 0x00,
    /// 0x01 - Delete
    LE_APCF_ACTION_DEL = 0x01,
    /// 0x02 - Clear
    LE_APCF_ACTION_CLR = 0x02,
} le_apcf_action_e;

typedef enum le_apcf_feat_bf
{
    /// 0x0001 - APCF Set Filtering parameters
    LE_APCF_FEAT_BF_SET_FILTERING_PARAMETERS = (1 << 0),
    /// 0x0002 - APCF Broadcaster Address
    LE_APCF_FEAT_BF_BROADCASTER_ADDRESS = (1 << 1),
    /// 0x0004 - APCF Service UUID
    LE_APCF_FEAT_BF_SERVICE_UUID = (1 << 2),
    /// 0x0008 - APCF Service Solicitation UUID
    LE_APCF_FEAT_BF_SERVICE_SOLICITATION_UUID = (1 << 3),
    /// 0x0010 - APCF Local Name
    LE_APCF_FEAT_BF_LOCAL_NAME = (1 << 4),
    /// 0x0020 - APCF Manufacturer Data
    LE_APCF_FEAT_BF_MANUFACTURER_DATA = (1 << 5),
    /// 0x0040 - APCF Service Data
    LE_APCF_FEAT_BF_SERVICE_DATA = (1 << 6),
    /// 0x0080 - APCF Transport Discovery Service
    LE_APCF_FEAT_BF_TRANSPORT_DISCOVERY_SERVICE = (1 << 7),
    /// 0x0100 - APCF AD Type Filter
    LE_APCF_FEAT_BF_AD_TYPE_FILTER = (1 << 8),
} le_apcf_feat_bf_e;

typedef enum le_apcf_delivery_mode
{
    /// 0x00 - immediate
    LE_APCF_DELIVERY_MODE_IMMEDIATE = 0x00,
    /// 0x01 - on_found
    LE_APCF_DELIVERY_MODE_ON_FOUND = 0x01,
    /// 0x02 - batched
    LE_APCF_DELIVERY_MODE_BATCHED = 0x02,
} le_apcf_delivery_mode_e;

// 0x00: Enable
typedef struct
{
    uint8_t enable;
} le_apcf_enable_param_t;

// 0x01: Set Filtering Parameters
typedef struct
{
    /// @see le_apcf_feat_bf_e
    uint16_t feature_selection_bf;
    /// Per bit represent le_apcf_feat_bf_e and 0b00 = OR, 0b01 = AND
    uint16_t logic_type_bf;
    /// 0x00 = OR, 0x01 = AND
    uint8_t filter_logic_type;
    /// RSSI threshold high in dBm
    uint8_t rssi_high_thres_dbm;
    /// RSSI threshold low in dBm
    uint8_t rssi_low_thres_dbm;
    /// @see le_apcf_delivery_mode_e
    uint8_t delivery_mode;
    /// Below only valid if on_found mode
    /// Onfound Timeout in ms
    uint16_t onfound_timeout_ms;
    /// Number of found before timeout to report
    uint8_t onfound_timeout_cnt;
    /// On lost Timeout in ms
    uint16_t onlost_timeout_ms;
    /// Number of tracking entries
    uint16_t num_of_tracking_entries;
} le_apcf_filter_param_param_t;

// 0x02: Broadcaster Address
typedef struct
{
    uint8_t broadcaster_address[APCF_BD_ADDRESS_LEN];
    uint8_t broadcaster_address_type;
} le_apcf_broadcaster_addr_param_t;

// 0x03: Service UUID
typedef struct
{
    uint8_t uuid_len; // 2, 4, or 16
    uint8_t uuid[APCF_MAX_UUID_DATA_LEN];
    uint8_t uuid_mask[APCF_MAX_UUID_DATA_LEN];
} le_apcf_service_uuid_param_t;

// 0x04: Solicitation UUID
typedef struct
{
    uint8_t uuid_len; // 2, 4, or 16
    uint8_t uuid[APCF_MAX_UUID_DATA_LEN];
    uint8_t uuid_mask[APCF_MAX_UUID_DATA_LEN];
} le_apcf_solicitation_uuid_param_t;

// 0x05: Local Name
typedef struct
{
    uint8_t name_len;
    uint8_t name[APCF_MAX_SERV_DATA_LEN];
} le_apcf_local_name_param_t;

// 0x06: Manufacturer Data
typedef struct
{
    uint8_t data_len;
    uint8_t data[APCF_MAX_SERV_DATA_LEN];
    uint8_t data_mask[APCF_MAX_SERV_DATA_LEN];
} le_apcf_manufacturer_data_param_t;

// 0x07: Service Data
typedef struct
{
    uint8_t data_len;
    uint8_t data[APCF_MAX_SERV_DATA_LEN];
    uint8_t data_mask[APCF_MAX_SERV_DATA_LEN];
} le_apcf_service_data_param_t;

// 0x09: AD Type Filter
typedef struct
{
    uint8_t ad_type;
    uint8_t data_len;
    const uint8_t *data;
    const uint8_t *data_mask;
} le_apcf_ad_type_param_t;

// Union of all APCF parameters
typedef union
{
    le_apcf_enable_param_t              enable;
    le_apcf_filter_param_param_t        filter_param;
    le_apcf_broadcaster_addr_param_t    broadcaster_addr;
    le_apcf_service_uuid_param_t        service_uuid;
    le_apcf_solicitation_uuid_param_t   solicitation_uuid;
    le_apcf_local_name_param_t          local_name;
    le_apcf_manufacturer_data_param_t   manufacturer_data;
    le_apcf_service_data_param_t        service_data;
    le_apcf_ad_type_param_t             ad_type;
} le_apcf_params_u;

typedef struct le_apcf_cmd_cmpl
{
    uint8_t status;
    /// @see le_apcf_op_e
    uint8_t apcf_opcode;
    /// Different opcode return params
    union
    {
        /// @see LE_APCF_OP_ENABLE
        uint8_t enable;
        /// @see le_apcf_action_e
        struct
        {
            uint8_t action;
            uint8_t ava_space;
        };
        /// @see LE_APCF_OP_READ_EXTENDED_FEATURES
        uint16_t ext_features;
    };
} le_apcf_cmd_cmpl_t;

/**
 * @brief An AOSP cmd event callback for all aosp cmd(s)
 *
 */
typedef void (*le_apcf_cmd_cmpl_cb)(const le_apcf_cmd_cmpl_t *cmpl);

/**
 * @brief Register AOSP command complete callabck for receiving complete event
 *
 * @param[in] cmpl_cb  @see le_apcf_cmd_cmpl_cb
 *
 * @return bt_status_t Register status
 */
bt_status_t le_apcf_cmd_complete_cb_register(le_apcf_cmd_cmpl_cb cmpl_cb);

/**
 * @brief Use this to enable/disable/setup the Advertising Packet Content Filter (APCF) in the controller.
 *
 * @param[in] op       @see le_apcf_op_e, opcode
 * @param[in] action   @see le_apcf_action_e, action
 * @param[in] filter_index
 *                     Filter index to action, up to num max filter
 * @param[in] params   Parameters
 *
 * @return bt_status_t Cmd send status
 */
bt_status_t le_apcf_cmd_send(le_apcf_op_e op, le_apcf_action_e action,
                             uint8_t filter_index, const le_apcf_params_u *params);

#if defined(__cplusplus)
}
#endif

#endif /* __LE_APCF_H__ */