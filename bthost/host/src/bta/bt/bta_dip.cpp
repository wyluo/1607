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
#include "bta_dip.h"

#include "bts_dip_api.h"

#include "bts_bt_api.h"


void bta_dip_init(const bt_dip_pnp_info_t *info)
{
    bts_dip_init(info);
}

void bta_dip_query_pnp_info(const bt_bdaddr_t *address)
{
    bts_dip_start_query_pnp_info(address);
}

int bta_dip_get_pnp_info(const bt_bdaddr_t *address, bt_dip_pnp_info_t *info)
{
    return bts_dip_get_pnp_info(address, info);
}

bool bta_dip_check_is_ios_device(const bt_bdaddr_t *address)
{
    return bts_dip_check_is_ios_device(address);
}

bool bta_dip_check_is_ios_device_by_vend_id(uint16_t vend_id, uint16_t vend_id_source)
{
    return bts_dip_check_is_ios_device_by_vend_id(vend_id, vend_id_source);
}

void bta_register_dip_info_queried_callback(bt_dip_info_queried_callback func)
{
    bts_register_dip_info_queried_callback(func);
}
