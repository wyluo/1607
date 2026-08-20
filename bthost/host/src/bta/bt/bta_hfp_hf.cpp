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

#include "bta_hfp_hf.h"

#include "bts_bt_api.h"
#include "bts_hfp_api.h"

#include "btapp.h"
// TODO: this include need remove
#include "app_ibrt_keyboard.h"
#ifdef BT_SVC_MODULE_BT_ENABLED
#include "besux_cfg.h"
#endif


void bta_hf_register_callbacks(bt_hfp_hf_callback_user_t user, bt_hfp_hf_callbacks_t *callbacks)
{
    bts_hfp_hf_register_callbacks(user, callbacks);
}

void bta_hf_deinit(void)
{
    bts_hfp_deinit();
}

void bta_hf_get_local_caps(bt_hfp_local_caps_t *out_caps)
{
    return bts_hfp_hf_get_local_caps(out_caps);
}

int bta_hf_connect(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_connect(addr);
}

int bta_hf_disconnect(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_disconnect(addr);
}

bool bta_hf_is_connected(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_is_connected(addr);
}

int bta_hf_connect_audio_link(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_connect_audio(addr);
}

int bta_hf_disconnect_audio_link(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_disconnect_audio(addr);
}

bool bta_hf_is_audio_link_connected(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_is_audio_connected(addr);
}

int bta_hf_call_redial(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_redial(addr);
}

int bta_hf_call_answer(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_answer_call(addr);
}

int bta_hf_call_hangup(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_hungup_call(addr);
}

int bta_hf_call_hold(const bt_bdaddr_t *addr)
{
    // TODO
    uint8_t device_id = bts_bt_get_device_id(addr);
    app_bt_call_func_in_bt_thread((uint32_t)device_id, (uint32_t)IBRT_ACTION_HOLD_ACTIVE_CALL, 0, 0, \
                                  (uint32_t) app_ibrt_if_start_user_action_v2);
    return 0;
}

int bta_hf_3way_hungup_incoming(const bt_bdaddr_t *addr)
{
    // TODO
    uint8_t device_id = bts_bt_get_device_id(addr);
    app_bt_call_func_in_bt_thread((uint32_t)device_id, (uint32_t)IBRT_ACTION_3WAY_HUNGUP_INCOMING, 0, 0, \
                                  (uint32_t) app_ibrt_if_start_user_action_v2);
    return 0;
}

int bta_hf_3way_hungup_active_accept_incomming(const bt_bdaddr_t *addr)
{
    // TODO
    uint8_t device_id = bts_bt_get_device_id(addr);
    app_bt_call_func_in_bt_thread((uint32_t)device_id, (uint32_t)IBRT_ACTION_RELEASE_ACTIVE_ACCEPT_ANOTHER, 0, 0, \
                                  (uint32_t) app_ibrt_if_start_user_action_v2);
    return 0;
}

int bta_hf_battery_report(uint8_t level)
{
    app_bt_call_func_in_bt_thread((uint32_t)level, 0, 0, 0, (int)bta_hfp_battery_report);

    return 0;
}

int bta_hf_control_voice_assistant(bool is_enable)
{
#ifdef BT_SVC_MODULE_BT_ENABLED
    if (btservice_cfg.ux_hf_siri_support)
    {
        app_bt_call_func_in_bt_thread((uint32_t)is_enable, 0, 0, 0, (uint32_t)btservice_hfp_siri_voice);
    }
#endif

    return 0;
}

bt_hfp_call_state_t bta_hf_get_ciev_call_state(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_get_ciev_call_state(addr);
}

bt_hfp_callsetup_state_t bta_hf_get_ciev_callsetup_state(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_get_ciev_callsetup_state(addr);
}

bt_hfp_callheld_state_t bta_hf_get_ciev_callheld_state(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_get_ciev_callheld_state(addr);
}

bta_profile_status_t bta_hf_get_hfp_state(const bt_bdaddr_t *addr, bta_hfp_state_t *hfp_state)
{
#if defined(BT_HFP_SUPPORT)
#if defined(BT_SVC_MODULE_BT_ENABLED)
    if (btservice_cfg.ux_hfp_support == false)
    {
        return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
    }
#endif
    uint8_t device_id = btif_me_get_device_id_from_addr(addr);
    if (NULL == hfp_state)
    {
        return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
    }
    if (0xff != device_id)
    {
        struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
        if (btif_get_hf_chan_state(curr_device->hf_channel) == BT_HFP_CHAN_STATE_OPEN)
        {
            *hfp_state = BTA_HFP_SLC_OPEN;
        }
        else
        {
            *hfp_state = BTA_HFP_SLC_DISCONNECTED;
        }
    }
    else
    {
        *hfp_state = BTA_HFP_SLC_DISCONNECTED;
        return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
    }
    return BTA_PROFILE_STATUS_SUCCESS;
#else
    return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
#endif
}

bta_profile_status_t bta_hf_get_hfp_call_status(const bt_bdaddr_t *addr, bta_call_status_t *call_status)
{
#if defined(BT_HFP_SUPPORT)
#if defined(BT_SVC_MODULE_BT_ENABLED)
    if (btservice_cfg.ux_hfp_support == false)
    {
        return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
    }
#endif
    if (call_status == NULL)
    {
        return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
    }

    uint8_t device_id = btif_me_get_device_id_from_addr(addr);
    if (0xff != device_id)
    {
        struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
        if (curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN)
        {
            *call_status = BTA_SETUP_INCOMMING;
        }
        else if (curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_OUT)
        {
            *call_status = BTA_SETUP_OUTGOING;
        }
        else if (curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_ALERT)
        {
            *call_status = BTA_SETUP_ALERT;
        }
        else if ((curr_device->hfchan_call == BT_HFP_CALL_ACTIVE) \
                 && (curr_device->hf_audio_state == BT_HFP_AUDIO_CON))
        {
            *call_status = BTA_CALL_ACTIVE;
        }
        else if (curr_device->hf_callheld == BT_HFP_CALL_HELD_ACTIVE)
        {
            *call_status = BTA_CALL_HOLD;
        }
        else
        {
            *call_status = BTA_NO_CALL;
        }
    }
    else
    {
        *call_status = BTA_NO_CALL;
        return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
    }
    return BTA_PROFILE_STATUS_SUCCESS;
#else
    return BTA_PROFILE_STATUS_ERROR_INVALID_PARAMETERS;
#endif
}

int bta_hfp_hf_send_battery_level(const bt_bdaddr_t *addr, uint8_t level)
{
    return bts_hfp_hf_send_battery_level(addr, level);
}

int bta_hf_send_at_cmd(const bt_bdaddr_t *bd_addr, const char *at_cmd_str)
{
    return bts_hfp_hf_send_at_cmd(bd_addr, at_cmd_str);
}

bool bta_hf_is_voice_rec_active(const bt_bdaddr_t *addr)
{
    return bts_hfp_hf_is_voice_rec_active(addr);
}
