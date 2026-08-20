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
#include "nvrecord_ble.h"
#include "nvrecord_bt.h"

#include "bta_normal_ux_api.h"

#include "app_headset.h"

#include "bt_le_types.h"

#include "bta_ble_api.h"

#define HM_LOG_LEVEL HM_LOG_LEVEL_DEBUG
#define HM_LOG_TAG "HM_UNI"


extern "C" {
int app_switch_mode(int mode, bool reboot);
}


static void hm_adapt_subsys_state_changed_cb(bta_subsys_state_t state)
{
    bool enabled = (state == BTA_SUBSYS_ENABLED);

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

void hm_adapt_page_state_changed(const bt_bdaddr_t *addr, bool page_started)
{
    HM_ADAPT_SEND_MESSAGE_0(page_started ? HM_LIB_MSG_BT_ENTRY_RECONNECTING : HM_LIB_MSG_BT_EXIT_RECONNECTING);
}

int hm_adapt_ui_setup(void)
{
    const bta_ui_state_changed_t ui_state_callbacks = {
        .bt_subsys_state_changed = hm_adapt_subsys_state_changed_cb,
        .pairing_mode_changed = hm_adapt_pairing_mode_changed_cb,
        .page_state_changed = hm_adapt_page_state_changed,
    };
    bta_register_ui_state_changed_hook(BTA_UX_USER_CUSTOMER, &ui_state_callbacks);

    return 0;
}

uint8_t hm_adapt_bluetooth_reconn_pair(uint8_t cnt, uint8_t timeout)
{
    HM_LOG_D("%s", __func__);
    bta_ux_open(cnt, 1, timeout * 1000, 20 * 1000);
    return 0;
}

uint8_t hm_adapt_bluetooth_entry_manual_pairing(uint8_t timeout)
{
    HM_LOG_D("%s", __func__);
    bta_enable_pairing_mode(true);
    return 0;
}

uint8_t hm_adapt_bluetooth_disconn(hm_adapt_bluetooth_record_t *record, uint8_t record_cnt)
{
    bt_bdaddr_t addr;

    HM_LOG_D("%s", __func__);

    for (int i = 0; i < record_cnt; i++)
    {
        memcpy(addr.address, record->remote_addr, sizeof(bt_bdaddr_t));
        if (record->link_type == HM_LINK_TYPE_BT)
        {
            bta_remove_bt_device(&addr);
        }
        else if (record->link_type == HM_LINK_TYPE_BLE)
        {
            bta_remove_lea_device(&addr);
        }
    }

    return 0;
}

uint8_t hm_adapt_bluetooth_reconn(hm_adapt_bluetooth_record_t *record, uint8_t record_cnt, uint8_t timeout)
{
    bt_bdaddr_t addr;

    HM_LOG_D("%s", __func__);

    for (int i = 0; i < record_cnt; i++)
    {
        memcpy(addr.address, record->remote_addr, sizeof(bt_bdaddr_t));
        if (record->link_type == HM_LINK_TYPE_BT)
        {
            bta_connect_bt_device(&addr, 1, timeout);
        }
        else if (record->link_type == HM_LINK_TYPE_BLE)
        {
            bta_connect_lea_device(&addr, timeout);
        }
    }

    return 0;
}

void app_headset_init_hook(bt_am_attributes_t *am_attributes, bta_ux_attributes_t *ux_attributes, app_headset_attributes_t *headset_attributes)
{
    ux_attributes->enter_pairing_on_reconnect_mobile_failed = true;
    ux_attributes->lea_reconnect_adv_duration_on_link_loss = HM_BLUETOOTH_LINK_LOST_RECONN_TIMEOUT;
}

#if BLE_AUDIO_ENABLED
static void hm_adapt_lea_mode_switch(bool enable)
{
    nvrec_appmode_e app_mode = enable ? NV_APP_HEADSET_STEREO_ONE_CIS : NV_APP_LEA_DISABLE_MODE;
    // * impl low layer lea switch operations
    bta_lea_enable_le_audio_feature(enable);
    // * remove all bt pairing records
    nv_record_ddbrec_clear();
    // * remove all ble pairing records
    nv_record_ble_delete_all_entry();
    // * switch app mode, and reboot is necessary for lea switch
    app_switch_mode(app_mode, true);
}
#endif

uint8_t hm_adapt_bluetooth_set_mode(hm_bluetooth_mode_e mode)
{
    switch (mode)
    {
#if BLE_AUDIO_ENABLED
        case HM_BLUETOOTH_DEFAULT_MODE:
            hm_adapt_lea_mode_switch(false);
            break;
        case HM_BLUETOOTH_DUAL_MODE:
            hm_adapt_lea_mode_switch(true);
            break;
#endif
        case HM_BLUETOOTH_BLE_ONLY_MODE:
            bta_ux_enable_lea_advertiser(false);
            bta_ux_enable_br_edr_supported(false);
            /// TODO: Disable BT mode
            HM_LOG_W("BT off TBD");
            break;
        default:
            HM_LOG_E("Invalid mode: %d", mode);
            break;
    }

    bta_ux_open(0, 0, 0, 0);

    return 0;
}

void hm_adapt_a2dp_set_codec_param(uint32_t aac_bitrate,uint32_t sbc_boitpool,uint32_t aac_audio_latency,uint32_t sbc_audio_latency)
{
    // TODO
}

void hm_adapt_if_connect_bt_device(const bt_bdaddr_t *addr, uint8_t page_count, uint16_t page_timeout)
{
    bta_connect_bt_device(addr, page_count, page_timeout);
}

void hm_adapt_if_remove_bt_device(const bt_bdaddr_t *addr)
{
    bta_remove_bt_device(addr);
}

void hm_adapt_if_connect_lea_device(const bt_bdaddr_t *addr, uint32_t duration)
{
    bta_connect_lea_device(addr, duration);
}

void hm_adapt_if_remove_lea_device(const bt_bdaddr_t *addr)
{
    bta_remove_lea_device(addr);
}

bool hm_adapt_if_get_active_bt_device(bt_bdaddr_t *out_addr)
{
    // TODO
    return false;
}

bool hm_adapt_if_get_active_lea_device(ble_bdaddr_t *out_addr)
{
    // TODO
    return false;
}

#endif // CUSTOMER_ADAPTER_HM_SUPPORT
