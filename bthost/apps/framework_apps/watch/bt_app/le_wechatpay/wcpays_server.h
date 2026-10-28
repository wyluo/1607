/***************************************************************************
 *
 * Copyright 2020-2024 BES.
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
#ifndef __WCPAYS_SERVER_H__
#define __WCPAYS_SERVER_H__

#include <stdint.h>
#include <bt.h>

#ifdef __cplusplus
extern "C" {
#endif
#define WCPAYS_NOTIFICATION_ENABLED                            (0x01)
#define WCPAYS_INDICATION_ENABLED                              (0x02)

#define WCPAYS_MAX_CONNECTIONS CONFIG_BLUETOOTH_GATTS_MAX_CONNECTIONS

bool wcpays_server_init(bt_instance_t* inst);

void wcpays_server_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void wcpays_server_disconnect(bt_address_t* bd_addr);

void wcpays_server_send_data(bt_address_t* addr, uint8_t* data, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif /* __WCPAYS_SERVER_H__ */
