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
#ifndef __HRPC_H__
#define __HRPC_H__

#include <bt.h>
#include "hrp.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    HRPC_STATE_IDLE = 0,
    HRPC_STATE_STARTING,
    HRPC_STATE_WAITING_AUTH,
    HRPC_STATE_AUTH_DONE,
    HRPC_STATE_PENDING,
    HRPC_STATE_STARTED,
} HRPC_STATE_E;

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
 * ble_hrpc Application Functions
 *
 ****************************************************************************************
 */

void hrp_client_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void hrp_client_disconnect(uint16_t conn_id);

void hrp_client_read(uint16_t conn_id, uint16_t hdl);

void hrp_client_write(uint16_t conn_id, uint16_t hdl, uint8_t *data, uint16_t len);

bool hrp_client_read_sensor_location(uint16_t conn_id);

bool hrp_client_write_ctrl_point(uint16_t conn_id, uint8_t value);

void hrp_client_enable(uint16_t conn_id);

void hrp_client_enable_ntf(uint16_t conn_id);
/**
 ****************************************************************************************
 * @brief Inialize application and enable ble_hrpc profile.
 *
 ****************************************************************************************
 */
bool hrp_client_init(bt_instance_t* inst);

#ifdef __cplusplus
    }
#endif
/// @} HRPC

#endif  /* __HRPC_H__ */
