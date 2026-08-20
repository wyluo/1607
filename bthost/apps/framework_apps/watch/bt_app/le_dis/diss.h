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
#ifndef __DISS_H__
#define __DISS_H__

#include <stdint.h>
#include "dis.h"

void dis_server_connect(bt_address_t* bd_addr, ble_addr_type_t type);

void dis_server_disconnect(bt_address_t* bd_addr);

bool dis_server_init(bt_instance_t* inst);

#endif /* __DISS_H__ */

