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
#ifndef __HRPS_H__
#define __HRPS_H__

#include <stdint.h>
#include "hrp.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint8_t                 conidx;
    uint8_t                 is_ntf_enabled;
    uint8_t                 flag;
    uint32_t                energy_expend_value;
} ble_hrps_info_t;


bool hrp_server_init(bt_instance_t* inst);

void hrp_server_meas_send(bt_address_t* addr, const hrp_meas_t* meas_data);

void hrp_server_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void hrp_server_disconnect(bt_address_t* bd_addr);

#ifdef __cplusplus
}
#endif

#endif /* __HRPC_H__ */
