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

#include "bt_dip_types.h"
#include "bta_types.h"

/**
 ****************************************************************************************
 *      ____ _____  _      ____ ___ ____
 *     | __ )_   _|/ \    |  _ \_ _|  _ \
 *     |  _ \ | | / _ \   | | | | || |_) |
 *     | |_) || |/ ___ \  | |_| | ||  __/
 *     |____/ |_/_/   \_\ |____/___|_|
 *
 ****************************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 ****************************************************************************************
 * @brief       Initialize DIP profile with local PnP information.
 * @param[in]   info: Pointer to local PnP info. Fields set to 0 will be skipped
 *                    and corresponding SDP attributes will use default values.
 * @return      None
 * @note        This function saves the PnP info internally. SDP record will be
 *              registered on first call; subsequent calls only update the info.
 ****************************************************************************************
 */
void bta_dip_init(const bt_dip_pnp_info_t *info);

/**
 ****************************************************************************************
 * @brief       Query the PnP (Plug and Play) information of a remote Bluetooth device.
 * @param[in]   address: Pointer to the Bluetooth address of the remote device.
 * @return      None
 * @note        The result of the query will be delivered through the registered callback.
 ****************************************************************************************
 */
void bta_dip_query_pnp_info(const bt_bdaddr_t *address);

/**
 ****************************************************************************************
 * @brief       Get pnp info, need wait query complete.
 * @param[in]   address: Pointer to the Bluetooth address of the peer device
 * @param[in]   info: Pointer to dip pnp info
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_dip_get_pnp_info(const bt_bdaddr_t *address, bt_dip_pnp_info_t *info);

/**
 ****************************************************************************************
 * @brief       Check the device at this address whether is ios device.
 * @param[in]   address: Pointer to the Bluetooth address of the peer device.
 * @return      Indicate whether is an ios device
 ****************************************************************************************
 */
bool bta_dip_check_is_ios_device(const bt_bdaddr_t *address);

/**
 ****************************************************************************************
 * @brief       Determine whether it is an ios device by the obtained vend_id.
 * @param[in]   vend_id: see @bt_dip_pnp_info_t
 * @param[in]   vend_id_source: see @bt_dip_pnp_info_t
 * @return      Indicate whether is an ios device
 ****************************************************************************************
 */
bool bta_dip_check_is_ios_device_by_vend_id(uint16_t vend_id, uint16_t vend_id_source);

/**
 ****************************************************************************************
 * @brief       Register dip info queried callback handler.
 * @param[in]   func: see @bt_dip_info_queried_callback
 * @return      None
 ****************************************************************************************
 */
void bta_register_dip_info_queried_callback(bt_dip_info_queried_callback func);

#ifdef __cplusplus
}
#endif
