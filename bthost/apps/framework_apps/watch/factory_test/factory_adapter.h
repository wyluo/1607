/***************************************************************************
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

#ifndef __FACTORY_ADAPTER_H__
#define __FACTORY_ADAPTER_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>

void bt_enter_signalingtest_mode(void);

void bt_enter_non_signalingtest_mode(void);

void bt_vco_test_start(uint8_t chnl);

void bt_vco_test_stop(void);

void bt_rf_set_xtal_fcap(uint32_t fcap, uint8_t is_direct);

int bt_factory_section_xtal_fcap_set(unsigned int xtal_fcap);

int bt_factory_section_xtal_fcap_get(unsigned int *xtal_fcap);

bt_status_t bt_factory_nosignal_test_send_data(const uint8_t *data, uint8_t len);

bt_status_t bts_device_disconnect_bt(void);

bt_status_t bt_disconnect_all_ble_links(void);

int8_t bt_device_get_rssi(void *ins, bt_bdaddr_t* addr);

int8_t bt_device_get_ble_rssi(const ble_bdaddr_t *p_addr);

bt_status_t bts_device_set_bt_addr(uint8_t *addr);

bt_status_t bt_device_set_ble_addr(uint8_t *addr);

uint8_t *bt_device_get_local_addr(void);

#ifdef __cplusplus
}
#endif

#endif
