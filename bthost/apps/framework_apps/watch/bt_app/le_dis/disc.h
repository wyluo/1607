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
#ifndef __DISC_H__
#define __DISC_H__
#include "dis.h"
#ifdef __cplusplus
extern "C" {
#endif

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
 * ble_disc Application Functions
 *
 ****************************************************************************************
 */

void dis_client_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void dis_client_disconnect(uint16_t conn_id);

void dis_client_read(uint16_t conn_id, uint16_t hdl);

void dis_client_discover(uint16_t conn_id);

/**
 ****************************************************************************************
 * @brief Inialize application and enable ble_disc profile.
 *
 ****************************************************************************************
 */
bool dis_client_init(bt_instance_t* inst);

#ifdef __cplusplus
    }
#endif
/// @} DISC

#endif  /* __DISC_H__ */