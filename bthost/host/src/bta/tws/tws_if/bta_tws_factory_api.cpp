
/****************************************************************************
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
#include "bta_tws_factory_api.h"
#include "bts_bt_api.h"

bool bta_tws_factory_page_with_page_timeout(const bt_bdaddr_t *address, uint32_t page_timeout, uint32_t time_to_next_page)
{
    return bts_bt_acl_connect_with_page_timeout(address, page_timeout, time_to_next_page) == BTS_ST_SUCCESS;
}
bool bta_tws_factory_cancel_page(const bt_bdaddr_t *addr)
{
    return bts_bt_acl_cancel_connect(addr) == BTS_ST_SUCCESS;
}
