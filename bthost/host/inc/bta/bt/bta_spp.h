/****************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#include "bt_spp_types.h"
#include "bta_types.h"

/**
 ****************************************************************************************
 *      ____ _____  _      ____  ____  ____
 *     | __ )_   _|/ \    / ___||  _ \|  _ \
 *     |  _ \ | | / _ \   \___ \| |_) | |_) |
 *     | |_) || |/ ___ \   ___) |  __/|  __/
 *     |____/ |_/_/   \_\ |____/|_|   |_|
 *
 ****************************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 ****************************************************************************************
 * @brief       Initialize a spp server.
 * @param[in]   local_server_channel: Indicate rfcomm channel used by spp server.
 * @param[in]   uuid: Spp server uuid.
 * @param[in]   callbacks: Indicate which channel the connection request come from.
 * @param[in]   lang: Sdp record language.
 * @param[in]   name: Sdp record name.
 * @param[in]   name_len: Sdp record name length.
 * @param[in]   rx_buff_size: Indicate which channel the connection request come from.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_spp_init(bt_rfcomm_channel_t local_server_channel, const bta_uuid_t *uuid, const bt_spp_callbacks_t *callbacks,
                 const bt_spp_language_base_params_t *lang, const char *name, uint8_t name_len, uint16_t rx_buff_size);

/**
 ****************************************************************************************
 * @brief       Deinitialize a spp server.
 * @param[in]   local_server_channel: Indicate rfcomm channel used by spp server.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_spp_deinit(bt_rfcomm_channel_t local_server_channel);

/**
 ****************************************************************************************
 * @brief       Set whether credits are sent by the upper layer.
 * @param[in]   local_server_channel: Indicate rfcomm channel used by spp server.
 * @param[in]   enable: Indicate whether the credits will be sent by yourself.
 *              - true: credits will be sent after data is processed by upper layer,
 *              call@bta_spp_send_credit.
 *              - false: credits are automatically sent by lower layer after data received.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_spp_control_credit_by_self(bt_rfcomm_channel_t local_server_channel, bool enable);

/**
 ****************************************************************************************
 * @brief       Initiate a connection use uuid.
 * @param[in]   addr: Pointer to the Bluetooth address of the remote spp.
 * @param[in]   local_server_channel: Indicate rfcomm channel used by spp server.
 * @param[in]   uuid: Indicate rfcomm channel used by spp server.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_spp_initiate_connect(const bt_bdaddr_t *addr, bt_rfcomm_channel_t local_server_channel, const bta_uuid_t *uuid);

/**
 ****************************************************************************************
 * @brief       Initiate a disconnection.
 * @param[in]   connhdl: Spp connection handle.
 * @param[in]   reason: Disconnect reason.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_spp_initiate_disconnect(bt_spp_connhdl_t connhdl, uint8_t reason);

/**
 ****************************************************************************************
 * @brief       Send spp data.
 * @param[in]   connhdl: spp connection handle.
 * @param[in]   data: Pointer to the data.
 * @param[in]   size: Data length.
 * @return      Status of the operation.
 ****************************************************************************************
 */
bool bta_spp_send_data(bt_spp_connhdl_t connhdl, const uint8_t *data, uint16_t size);

/**
 ****************************************************************************************
 * @brief       Get free send buffer size(how many packages can be cached).
 * @note        If free buffer is 0, upper layer cannot continue to send packets.
 * @param[in]   connhdl: spp connection handle.
 * @return      Free send buffer size.
 ****************************************************************************************
 */
uint16_t bta_spp_get_free_send_buf_size(bt_spp_connhdl_t connhdl);

/**
 ****************************************************************************************
 * @brief       Credits can be sent when the received data is processed.
 *              - see@bta_spp_control_credit_by_self
 * @param[in]   connhdl: Spp connection handle.
 * @param[in]   credits: Credits that need to be sent.
 * @return      Status of the operation.
 ****************************************************************************************
 */
bool bta_spp_send_credit(bt_spp_connhdl_t connhdl, uint8_t credits);

#ifdef __cplusplus
}
#endif
