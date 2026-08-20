/**
 * @brief Bluetooth Service Low Energy Audio Unicast Client
 *
 * @copyright Copyright (c) 2015-20223 BES Technic.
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
 */
#ifndef __BT_SVC_LEA_BC_SOURCE_INPUT_MGR_H__
#define __BT_SVC_LEA_BC_SOURCE_INPUT_MGR_H__
/*****************************header include********************************/
#include <stdint.h>
#include "bt_svc_lea_bc_source_api.h"

/******************************macro defination*****************************/

/******************************type defination******************************/

/**
 * @brief LEA BIS roles enumeration
 */
typedef enum
{
    // Unknow role
    LEA_BC_ROLE_UNKNOW = 0,
    // BIS Source role
    LEA_BC_ROLE_SRC,
    // BIS Sink role
    LEA_BC_ROLE_SINK,
} bt_svc_lea_bis_role;

/**
 * @brief Bluetooth service input audio type enumeration
 */
typedef enum
{
    BTS_AUDIO_TYPE_UNKONW = 0,
    BTS_AUDIO_TYPE_LINEIN,
    BTS_AUDIO_TYPE_USB,
    BTS_AUDIO_TYPE_WIFI,
    BTS_AUDIO_TYPE_A2DP,
    BTS_AUDIO_TYPE_SMF,
    BTS_AUDIO_TYPE_MAX,
} bt_svc_input_audio_type;

/**
 * @brief BIS information structure
 *
 * This structure holds information about the BIS transport module including state, role, and input type.
 */
typedef struct
{
    /// bis transport module state
    uint8_t state;
    /// bis transport role
    uint8_t role;
    /// bis transport module input_type
    uint8_t input_type;
} bt_svc_bis_info_t;

/**
 * @brief Bluetooth service BIS configuration parameters structure
 *
 * This structure holds the configuration parameters for Bluetooth service BIS operations,
 * including broadcast settings, encryption parameters, advertising data, and callback functions.
 */
typedef struct bt_svc_bis_cfg_param_t
{
    uint8_t broadcast_id[3];                    /**< Broadcast identifier */
    uint8_t encrypt_enable;                     /**< Encryption enable flag */
    uint8_t encrypt_key[16];                    /**< Encryption key */
    uint8_t adv_mfrs_data_len;                  /**< Advertising manufacturer data length */
    uint8_t *adv_mfrs_data;                     /**< Advertising manufacturer data */
    uint8_t sync_policy;                        /**< Synchronization policy */
    uint16_t company_id;                        /**< Company identifier */
    const char* bcast_name;                     /**< Broadcast name */
    void (*bt_svc_bis_stream_state_cb)(bool state, uint8_t role); /**< Stream state callback function */
    void (*bt_svc_bis_param_set_cb)(struct bt_svc_bis_cfg_param_t *param); /**< Parameter set callback function */
} bt_svc_bis_cfg_param_t;

/**
 * @brief Global BIS source configuration parameter
 *
 * This global variable stores the current BIS source configuration parameters.
 */
extern bt_svc_bis_cfg_param_t g_bis_src_cfg_param;

/**
 * @brief Set audio type for Bluetooth service LEA BIS source
 *
 * Configures the audio type for the Bluetooth service LEA BIS source.
 *
 * @param audio_type The audio type to be set
 * @return void
 */
void bts_lea_bis_src_set_audio_type(bt_svc_input_audio_type audio_type);

/**
 * @brief Open Bluetooth service LEA BIS source
 *
 * Opens a Bluetooth service LEA BIS (Broadcast Isochronous Streams) source connection
 * with the specified configuration parameters.
 *
 * @param cfg_param Pointer to Bluetooth service BIS configuration parameters
 * @return uint8_t BT_SVC_ERROR_NO on success, other value on failure
 */
uint8_t bts_lea_bis_src_open(bt_svc_bis_cfg_param_t *cfg_param);

/**
 * @brief Close Bluetooth service LEA BIS source
 *
 * Closes the Bluetooth service LEA BIS source connection and releases associated resources.
 *
 * @return uint8_t BT_SVC_ERROR_NO on success, other value on failure
 */
uint8_t bts_lea_bis_src_close();
#endif