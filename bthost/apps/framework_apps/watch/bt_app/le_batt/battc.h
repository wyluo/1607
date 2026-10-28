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
#ifndef __BATTC_H__
#define __BATTC_H__
#include "batt.h"
#ifdef __cplusplus
extern "C" {
#endif


typedef struct {
    /// Connection index
    uint8_t conidx;
    /// Attribute handle
    uint16_t hdl;
    /// Value length
    uint16_t len;
    /// Value to transmit
    uint8_t *data;
} ble_battc_srv_param;

/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */

/**
 ****************************************************************************************
 *
 * ble_battc Application Functions
 *
 ****************************************************************************************
 */

void batt_client_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void batt_client_disconnect(uint16_t conn_id);

void batt_client_read(uint16_t conn_id, uint16_t hdl);

void batt_client_write(uint16_t conn_id, uint16_t hdl, uint8_t* data, uint16_t len);

void batt_client_discover(uint16_t conn_id);

void batt_client_enable_ntf(uint16_t conn_id);

/**
 ****************************************************************************************
 * @brief Inialize application and enable ble_battc profile.
 *
 ****************************************************************************************
 */
bool batt_client_init(bt_instance_t* inst);

#ifdef __cplusplus
    }
#endif
/// @} BATTC

#endif  /* __BATTC_H__ */