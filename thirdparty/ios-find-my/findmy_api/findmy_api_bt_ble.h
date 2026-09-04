/***************************************************************************
 *
 * Copyright 2020-2030 BES.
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
#ifndef THIRDPARTY_IOS_FIND_MY_FINDMY_API_FINDMY_API_BT_BLE_H_
#define THIRDPARTY_IOS_FIND_MY_FINDMY_API_FINDMY_API_BT_BLE_H_

#include <stdint.h>
#include <stdbool.h>
#include "bt_common_addr.h"

enum FINDMY_BT_ACCESS_MODE_E {
    FINDMY_BT_NOT_ACCESSIBLE        = 0x00,
    FINDMY_BT_DISCOVERABLE_ONLY     = 0x01,
    FINDMY_BT_CONNECTABLE_ONLY      = 0x02,
    FINDMY_BT_GENERAL_ACCESSIBLE    = 0x03,
    FINDMY_BT_LIMITED_ACCESSIBLE    = 0x13,
    FINDMY_BT_INVALID_MODE          = 0xFF,
};

#ifdef __cplusplus
extern "C" {
#endif

/**********************************BLE API***********************************/

void findmy_api_ble_start_disconnect(uint8_t conidx);
void findmy_api_ble_refresh_adv(void);
int findmy_api_ble_get_peer_solved_addr(uint8_t conidx, uint8_t *addr_type, uint8_t *addr);
uint8_t *findmy_api_ble_get_local_name(void);
uint8_t *findmy_api_ble_get_local_addr(void);
void findmy_api_ble_delete_all_entry(void);
void findmy_api_update_conn_ltk(uint8_t conidx, uint8_t *ltk);
void findmy_api_ble_send_debug_data(uint8_t condix, uint8_t *data, uint16_t data_len);
void findmy_api_bleadv_add_service_data(void *buf, uint16_t service_uuid, uint8_t *data, uint16_t data_len);
void findmy_api_bleadv_add_name(void *buf, bool use_legacy_pdu, const char *name);
void findmy_api_bleadv_add_manu_data(void *buf, uint16_t company_id, uint8_t *data, uint16_t data_len);
bool findmy_api_bleadv_is_allowed(void);

/***********************************BT API***********************************/

void findmy_api_bt_set_access_mode(enum FINDMY_BT_ACCESS_MODE_E access_mode);
bool findmy_api_bt_update_name(void);
void findmy_api_bt_update_name_directly(const char *name, uint8_t len);
bool findmy_api_bt_is_mobile_android(const bt_bdaddr_t *addr);

#ifdef __cplusplus
}
#endif

#endif  // THIRDPARTY_IOS_FIND_MY_FINDMY_API_FINDMY_API_BT_BLE_H_
