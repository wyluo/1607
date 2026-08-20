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

#include "bluetooth_bt_api.h"
#include "bts_ibrt_conn.h"
#include "app_tws_profile_sync.h"
#include "bthost_logger.h"

uint32_t bts_ibrt_if_get_ibrt_constate(void* addr)
{
    return bts_ibrt_conn_get_ibrt_constate(addr);
}

uint16_t bts_ibrt_if_get_dev_ibrt_handle(const bt_bdaddr_t *p_bd_addr)
{
    return bts_ibrt_conn_get_ibrt_handle(p_bd_addr);
}

ibrt_status_t bts_ibrt_if_dev_connect_ibrt_link(const bt_bdaddr_t *addr)
{
    return bts_ibrt_conn_connect_ibrt(addr);
}

ibrt_status_t bts_ibrt_if_dev_disconnect_ibrt_link(const bt_bdaddr_t *addr)
{
    return bts_ibrt_conn_disconnect_ibrt(addr);
}

bool bts_ibrt_if_is_ibrt_idle(const bt_bdaddr_t *addr)
{
    return bts_ibrt_conn_is_ibrt_idle(addr);
}

bool bts_ibrt_if_a2dp_profile_is_exchanged(const bt_bdaddr_t *addr)
{
    return bts_ibrt_conn_a2dp_profile_is_exchanged(addr);
}

bool bts_ibrt_if_hfp_profile_is_exchanged(const bt_bdaddr_t *addr)
{
    return bts_ibrt_conn_hfp_profile_is_exchanged(addr);
}

bool bts_ibrt_if_is_profile_exchanged(const bt_bdaddr_t *addr)
{
    return bts_ibrt_conn_is_profile_exchanged(addr);
}

uint8_t bts_ibrt_if_get_dev_ibrt_connected_count()
{
    return bts_ibrt_conn_get_snoop_mobile_count();
}

extern "C" bool bts_ibrt_if_is_ibrt_link_connected(const bt_bdaddr_t *p_dev_addr)
{
    return bts_ibrt_conn_is_ibrt_link_connected(p_dev_addr);
}

bool bts_ibrt_if_is_sync_a2dp_status_onprocess(const bt_bdaddr_t *bdaddr)
{
    return app_ibrt_sync_a2dp_status_onprocess(bdaddr);
}
