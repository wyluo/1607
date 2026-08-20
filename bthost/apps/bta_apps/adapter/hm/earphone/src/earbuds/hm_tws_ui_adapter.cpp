/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifdef CUSTOMER_ADAPTER_HM_SUPPORT

#include "bes_hm_lib_adapter.h"

#include "bes_hm_adapt_logger.h"

#include "plat_types.h"

#include "nvrecord_appmode.h"

#include "bta_tws_ux_api.h"

#include "app_earbuds.h"


#define HM_LOG_TAG "HM_TWS"


static void hm_adapt_subsys_state_changed_cb(bta_tws_subsys_state_t state)
{
    bool enabled = (state == BTA_TWS_SUBSYS_ENABLED);

    bool is_bt_enabled = false;
    bool is_lea_supported = false;
    bool is_auracast_supported = false;

#ifndef BLE_ONLY_ENABLED
    is_bt_enabled = true;
#endif

#if BLE_AUDIO_ENABLED
    is_lea_supported = (nv_record_appmode_get() != NV_APP_LEA_DISABLE_MODE);
#endif

#ifdef BIS_SELFSCAN_ENABLED
    is_auracast_supported = true;
#endif

    if (is_bt_enabled)
    {
        HM_ADAPT_SEND_MESSAGE_0(enabled ? HM_LIB_MSG_BT_ENABLED : HM_LIB_MSG_BT_DISABLED);
    }

    if (is_lea_supported)
    {
        HM_ADAPT_SEND_MESSAGE_0(enabled ? HM_LIB_MSG_LEA_ENABLED : HM_LIB_MSG_LEA_DISABLED);
    }

    if (is_auracast_supported)
    {
        HM_ADAPT_SEND_MESSAGE_0(enabled ? HM_LIB_MSG_AURACAST_ENABLED : HM_LIB_MSG_AURACAST_DISABLED);
    }
}

static void hm_adapt_pairing_mode_changed_cb(bool enabled)
{
    HM_ADAPT_SEND_MESSAGE_0(enabled ? HM_LIB_MSG_BT_ENTRY_PAIRING : HM_LIB_MSG_BT_EXIT_PAIRING);
    HM_ADAPT_SEND_MESSAGE_0(enabled ? HM_LIB_MSG_LEA_ENTRY_PAIRING : HM_LIB_MSG_LEA_EXIT_PAIRING);
}

static void hm_adapt_link_state_changed_cb(const bt_bdaddr_t *addr, bta_tws_bt_link_event_t event, bt_ibrt_role_t role, uint8_t reason)
{
    switch (event)
    {
    case BTA_TWS_BT_CONNECTING_EVENT:
    {
        HM_ADAPT_SEND_MESSAGE_0(HM_LIB_MSG_BT_ENTRY_RECONNECTING);
    }
    break;
    case BTA_TWS_BT_CONNECTING_CANCELLED_EVENT:
    case BTA_TWS_BT_CONNECTING_FAILURE_EVENT:
    case BTA_TWS_BT_CONNECTED_EVENT:
    {
        HM_ADAPT_SEND_MESSAGE_0(HM_LIB_MSG_BT_EXIT_RECONNECTING);
    }
    break;
    default:
    break;
    }
}

int hm_adapt_ui_setup(void)
{
    const bta_tws_ui_state_changed_t ui_state_callbacks = {
        .bt_subsys_state_changed = hm_adapt_subsys_state_changed_cb,
        .pairing_mode_changed = hm_adapt_pairing_mode_changed_cb,
    };
    bta_tws_register_ui_state_changed_hook(BTA_TWS_UX_USER_CUSTOMER, &ui_state_callbacks);

    const bta_tws_bt_link_state_changed_t link_state_callbacks = {
        .bt_link_state_changed = hm_adapt_link_state_changed_cb,
    };
    bta_tws_register_bt_link_state_changed_hook(BTA_TWS_UX_USER_CUSTOMER, &link_state_callbacks);

    return 0;
}

void hm_adapt_reconnect_and_pair(void)
{
    bta_tws_box_event_entry(BTA_TWS_OPEN);
}

void hm_adapt_if_connect_bt_device(const bt_bdaddr_t *addr, uint8_t page_count, uint16_t page_timeout)
{
    // TODO
}

void hm_adapt_if_remove_bt_device(const bt_bdaddr_t *addr)
{
    bta_tws_remove_bt_device(addr);
}

void hm_adapt_if_connect_lea_device(const bt_bdaddr_t *addr, uint32_t duration)
{
    bta_tws_connect_lea_device(addr, duration);
}

void hm_adapt_if_remove_lea_device(const bt_bdaddr_t *addr)
{
    // TODO
}

#endif // CUSTOMER_ADAPTER_HM_SUPPORT
