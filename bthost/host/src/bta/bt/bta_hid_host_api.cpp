/***************************************************************************
 *
 * Copyright 2015-2025 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#define TAG "BTA_HIDH"

#ifdef BT_HID_HOST

#include "bta_hid_host_api.h"
#include "bt_common_addr.h"
#include "bts_hid_api.h"
#include "bthost_logger.h"

int bta_hid_host_init(void)
{
    DEBUG_INFO(0, "%s", __func__);

    bts_status_t ret = bts_hid_host_init();
    if (ret != BTS_ST_SUCCESS)
    {
        DEBUG_ERROR(0, "%s: bts_hid_host_init failed, ret=%d", __func__, ret);
        return -1;
    }

    return 0;
}

void bta_hid_host_register_callbacks(bt_hid_callbacks_t *callbacks)
{
    DEBUG_INFO(0, "%s", __func__);

    if (!callbacks)
    {
        DEBUG_WARNING(0, "%s: null callbacks", __func__);
        return;
    }

    bts_hid_register_callbacks(BTS_HID_CB_USER_APP, callbacks);
}

void bta_hid_host_deregister_callbacks(void)
{
    DEBUG_INFO(0, "%s", __func__);
    bts_hid_deregister_callbacks(BTS_HID_CB_USER_APP);
}

int bta_hid_host_connect(const bt_bdaddr_t *addr)
{
    if (!addr)
    {
        DEBUG_WARNING(0, "%s: null address", __func__);
        return -1;
    }

    DEBUG_INFO(8, "%s: addr=" BT_ADDR_PRINT_FMT,
        __func__, BT_ADDR_PRINT_ARG(addr));

    bts_status_t ret = bts_hid_host_connect(addr);
    return (ret == BTS_ST_SUCCESS) ? 0 : -1;
}

int bta_hid_host_disconnect(const bt_bdaddr_t *addr)
{
    if (!addr)
    {
        DEBUG_WARNING(0, "%s: null address", __func__);
        return -1;
    }

    DEBUG_INFO(8, "%s: addr=" BT_ADDR_PRINT_FMT,
        __func__, BT_ADDR_PRINT_ARG(addr));

    bts_status_t ret = bts_hid_host_disconnect(addr);
    return (ret == BTS_ST_SUCCESS) ? 0 : -1;
}

int bta_hid_host_send_virtual_cable_unplug(const bt_bdaddr_t *addr)
{
    if (!addr)
    {
        DEBUG_WARNING(0, "%s: null address", __func__);
        return -1;
    }

    DEBUG_INFO(8, "%s: addr=" BT_ADDR_PRINT_FMT,
        __func__, BT_ADDR_PRINT_ARG(addr));

    bts_status_t ret = bts_hid_host_send_virtual_cable_unplug(addr);
    return (ret == BTS_ST_SUCCESS) ? 0 : -1;
}

#endif /* BT_HID_HOST */
