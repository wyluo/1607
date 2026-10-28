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
#ifndef _BATTS_H_
#define _BATTS_H_

#include "batt.h"

/**
 ****************************************************************************************
 * @addtogroup BATTERY Server
 * @ingroup BATTS
 * @brief Battery Profile Server
 *
 * Battery Profile Server provides functionalities to upper layer module
 * application. The device using this profile takes the role of Battery Server.
 *
 * @{
 ****************************************************************************************
 */


/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#ifdef __cplusplus
extern "C" {
#endif
/*
 * DEFINES
 ****************************************************************************************
 */

/*
 * TYPE DEFINITIONS
 ****************************************************************************************
 */

/*
 * GLOBAL VARIABLE DECLARATIONS
 ****************************************************************************************
 */


/*
 * FUNCTION DECLARATIONS
 ****************************************************************************************
 */
bool batt_server_init(bt_instance_t* inst);

void batt_server_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void batt_server_disconnect(bt_address_t* bd_addr);

void batt_server_send_batt_level(bt_address_t* addr, uint8_t);
#ifdef __cplusplus
    }
#endif
/// @} BATT

#endif /* _BATTS_H_ */