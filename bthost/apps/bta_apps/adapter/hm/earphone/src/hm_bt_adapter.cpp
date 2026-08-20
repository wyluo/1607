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

#include "bes_hm_adapt_svc_base.h"
#include "bes_hm_adapt_logger.h"

#include "bes_hm_adapt_if.h"

#include "nvrecord_bt.h"

#include "bt_a2dp_types.h"

#include "bt_types.h"
#include "bta_bt_api.h"
#include "bta_normal_audio_api.h"


#define HM_LOG_LEVEL HM_LOG_LEVEL_DEBUG
#define HM_LOG_TAG "HM_BT"


static void hm_adapt_bt_eir_manufacture_data_cb(uint8_t *buff, uint32_t *offset)
{
    const uint8_t hm_eir_data[ ] = { HM_EIR_DATA };
    memcpy(buff, hm_eir_data, sizeof(hm_eir_data));
    *offset = sizeof(hm_eir_data);
}


hm_adapt_bt_svc_info_t g_hm_adapt_bt_svc_info[BT_DEVICE_NUM];

static void hm_adapt_bt_acl_connection_state_cb(const bt_bdaddr_t *address, bt_connection_state_t state, uint8_t error_code)
{
    HM_ADAPT_SEND_MESSAGE_2(
        (state == BT_CONN_STATE_CONNECTED) ? HM_LIB_MSG_BT_ACL_CONNECTED : HM_LIB_MSG_BT_ACL_DISCONNECTED,
        ((address->address[5] << 24) | (address->address[4] << 16) | (address->address[3] << 8) | (address->address[2])),
        ((address->address[1] << 8) | (address->address[0]))
    );
}

static void hm_adapt_a2dp_connection_state_changed_cb(const bt_bdaddr_t *address, bt_a2dp_conn_state_t state, uint8_t error_code)
{
    uint8_t device_id = bta_get_device_id_by_addr(address);
    bool is_hfp_disconnected = HM_ADAPT_BT_SVC_IS_DISCONNECTED(device_id, HM_ADAPT_SVC_TYPE_HFP);

    switch (state)
    {
    case BT_A2DP_CONN_STATE_DISCONNECTED:
    {
        HM_ADAPT_BT_SVC_STATE_SET(device_id, HM_ADAPT_SVC_TYPE_A2DP, HM_ADAPT_SVC_STATE_DISCONNECTED);
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_MEDIA_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(device_id, error_code));
        if (is_hfp_disconnected)
        {
            // * bt disconnected only if a2dp disconnected and hfp disconnected
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(device_id, error_code));
        }
    }
    break;
    case BT_A2DP_CONN_STATE_CONNECTED:
    {
        if (is_hfp_disconnected)
        {
            // * only send once - a2dp connected or hfp connected
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_CONNECTED, device_id);
        }
        HM_ADAPT_BT_SVC_STATE_SET(device_id, HM_ADAPT_SVC_TYPE_A2DP, HM_ADAPT_SVC_STATE_CONNECTED);
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_MEDIA_CONNECTED, device_id);
    }
    break;
    }
}

static void hm_adapt_a2dp_audio_state_cb(const bt_bdaddr_t *address, bt_a2dp_audio_state_t state, uint8_t error_code)
{
    uint8_t device_id = bta_get_device_id_by_addr(address);

    switch (state)
    {
    case BT_A2DP_AUDIO_STATE_CLOSED:
    break;
    case BT_A2DP_AUDIO_STATE_SUSPEND:
    {
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_MEDIA_STATE_UPDATE, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(device_id, HM_LIB_BT_MEDIA_STATE_SUSPEND_STREAMING));
    }
    break;
    case BT_A2DP_AUDIO_STATE_STARTED:
    {
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_MEDIA_STATE_UPDATE, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(device_id, HM_LIB_BT_MEDIA_STATE_START_STREAMING));
    }
    break;
    }
}

static void hm_adapt_hf_connection_state_cb(const bt_bdaddr_t *address, bt_hfp_conn_state_t state, uint8_t error_code)
{
    uint8_t device_id = bta_get_device_id_by_addr(address);
    bool is_a2dp_disconnected = HM_ADAPT_BT_SVC_IS_DISCONNECTED(device_id, HM_ADAPT_SVC_TYPE_A2DP);

    switch (state)
    {
    case BT_HFP_CONN_STATE_DISCONNECTED:
    {
        HM_ADAPT_BT_SVC_STATE_SET(device_id, HM_ADAPT_SVC_TYPE_HFP, HM_ADAPT_SVC_STATE_DISCONNECTED);
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_CALL_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(device_id, error_code));
        if (is_a2dp_disconnected)
        {
            // * bt disconnected only if a2dp disconnected and hfp disconnected
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(device_id, error_code));
        }
    }
    break;
    case BT_HFP_CONN_STATE_CONNECTED:
    {
        if (is_a2dp_disconnected)
        {
            // * only send once - a2dp connected or hfp connected
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_CONNECTED, device_id);
        }
        HM_ADAPT_BT_SVC_STATE_SET(device_id, HM_ADAPT_SVC_TYPE_HFP, HM_ADAPT_SVC_STATE_CONNECTED);
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_CALL_CONNECTED, device_id);
    }
    break;
    }
}

static void hm_adapt_hf_audio_status_cb(const bt_bdaddr_t *address, bt_hfp_audio_state_t state, bt_hfp_audio_codec_t codec, uint8_t error_code)
{
    uint8_t device_id = bta_get_device_id_by_addr(address);

    HM_ADAPT_SEND_MESSAGE_1(
        HM_LIB_MSG_BT_CALL_STATE_UPDATE,
        HM_ADAPT_PARAM_2_8BITS_TO_16BITS(
            device_id,
            (state == BT_HFP_AUDIO_STATE_CONNECTED) ? HM_LIB_BT_CALL_STATE_START_STREAMING : HM_LIB_BT_CALL_STATE_SUSPEND_STREAMING
        )
    );
}

static void hm_adapt_hf_call_status_cb(const bt_bdaddr_t *address, bt_hfp_call_state_t call)
{
    uint16_t connhdl = bta_get_conhdl_by_addr(address);
    HM_ADAPT_SEND_MESSAGE_3(HM_LIB_MSG_BT_CALL_UPDATE, connhdl, HM_BT_CALL_IND_CALL, call);
}

static void hm_adapt_hf_callsetup_status_cb(const bt_bdaddr_t *address, bt_hfp_callsetup_state_t callsetup)
{
    uint16_t connhdl = bta_get_conhdl_by_addr(address);
    HM_ADAPT_SEND_MESSAGE_3(HM_LIB_MSG_BT_CALL_UPDATE, connhdl, HM_BT_CALL_IND_CALLSETUP, callsetup);
}

static void hm_adapt_hf_callheld_status_cb(const bt_bdaddr_t *address, bt_hfp_callheld_state_t callheld)
{
    uint16_t connhdl = bta_get_conhdl_by_addr(address);
    HM_ADAPT_SEND_MESSAGE_3(HM_LIB_MSG_BT_CALL_UPDATE, connhdl, HM_BT_CALL_IND_CALLHELD, callheld);
}

static void hm_adapt_avrcp_connection_state_cb(const bt_bdaddr_t *address, bt_avrcp_conn_state_t state, uint8_t error_code)
{
    uint8_t device_id = bta_get_device_id_by_addr(address);

    switch (state)
    {
    case BT_AVRCP_CONN_STATE_DISCONNECTED:
    {
        HM_ADAPT_BT_SVC_STATE_SET(device_id, HM_ADAPT_SVC_TYPE_AVRCP, HM_ADAPT_SVC_STATE_DISCONNECTED);
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_CONTROL_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(device_id, error_code));
    }
    break;
    case BT_AVRCP_CONN_STATE_CONNECTED:
    {
        HM_ADAPT_BT_SVC_STATE_SET(device_id, HM_ADAPT_SVC_TYPE_AVRCP, HM_ADAPT_SVC_STATE_CONNECTED);
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_CONTROL_CONNECTED, device_id);
    }
    break;
    }
}

static void hm_adapt_avrcp_ntf_rsp_cb(const bt_bdaddr_t *address, bool changed, const bt_avrcp_notification_params_t *params)
{
    uint8_t device_id = bta_get_device_id_by_addr(address);
    static bt_avrcp_playback_status_t playback_status = BT_AVRCP_PLAYSTATUS_ERROR;

    if (params->event == BT_AVRCP_EVENT_PLAY_STATUS_CHANGED)
    {
        if (params->params.playback_status >= BT_AVRCP_PLAYSTATUS_STOPPED
         && params->params.playback_status <= BT_AVRCP_PLAYSTATUS_PAUSED
         && params->params.playback_status != playback_status)
        {
            playback_status = params->params.playback_status;
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_CONTROL_PLAYBACK_STATE_UPDATE, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(device_id, playback_status));
        }
    }
}

static void hm_adapt_avrcp_recv_set_absolute_volume_cb(const bt_bdaddr_t *address, uint8_t volume)
{
    uint8_t device_id = bta_get_device_id_by_addr(address);

    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BT_CONTROL_VOLUME_UPDATE, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(device_id, volume));
}

static void hm_adapt_update_eir_data(void)
{
    char name[HM_DEVICE_NAME_MAX_LEN] = { 0 };

    bta_bt_get_local_name(name, HM_DEVICE_NAME_MAX_LEN);

    bta_register_eir_manufacture_data_callback(hm_adapt_bt_eir_manufacture_data_cb);

    bta_bt_set_local_name(name, strlen(name));
}

int hm_adapt_bt_setup(void)
{
    hm_adapt_update_eir_data();

    static bt_callbacks_t bt_callbacks =
    {
        .acl_connection_state_cb = hm_adapt_bt_acl_connection_state_cb,
    };
    bta_bt_register_callbacks(BT_CB_USER_CUSTOMER, &bt_callbacks);

    static bt_a2dp_sink_callbacks_t a2dp_sink_callbacks =
    {
        .connection_state_cb = hm_adapt_a2dp_connection_state_changed_cb,
        .audio_state_cb = hm_adapt_a2dp_audio_state_cb,
    };
    bta_a2dp_register_callbacks(BT_A2DP_SINK_CB_USER_CUSTOMER, &a2dp_sink_callbacks);

    static bt_hfp_hf_callbacks_t hf_callbacks =
    {
        .connection_state_cb = hm_adapt_hf_connection_state_cb,
        .audio_status_cb = hm_adapt_hf_audio_status_cb,
        .call_status_cb = hm_adapt_hf_call_status_cb,
        .callsetup_status_cb = hm_adapt_hf_callsetup_status_cb,
        .callheld_status_cb = hm_adapt_hf_callheld_status_cb,
    };
    bta_hf_register_callbacks(BT_HFP_HF_CB_USER_CUSTOMER, &hf_callbacks);

    static bt_avrcp_callbacks_t avrcp_callbacks =
    {
        .connection_state_cb = hm_adapt_avrcp_connection_state_cb,
        .set_absolute_volume_cb = hm_adapt_avrcp_recv_set_absolute_volume_cb,
        .notification_rsp_cb = hm_adapt_avrcp_ntf_rsp_cb,
    };
    bta_avrcp_register_callbacks(BT_AVRCP_CB_USER_CUSTOMER, &avrcp_callbacks);

    return 0;
}

/* >>>>>> >>>>>> HM Adapter API >>>>>> >>>>>> */

uint8_t hm_adapt_bt_get_addr_by_devid(uint8_t device_id, uint8_t *addr)
{
    return bta_get_addr_by_device_id(device_id, (bt_bdaddr_t *)addr);
}

uint16_t hm_adapt_bt_get_conhdl_by_devid(uint8_t device_id)
{
    uint16_t connhdl = BT_INVALID_HANDLE;
    bt_bdaddr_t btAddr;

    if (bta_get_addr_by_device_id(device_id, &btAddr))
    {
        connhdl = bta_get_conhdl_by_addr(&btAddr);
    }

    return connhdl;
}

uint8_t hm_adapt_bt_disconn(uint8_t *addr)
{
    HM_LOG_D("%s", __func__);
    bt_bdaddr_t btAddr;
    memcpy(btAddr.address, addr, BT_ADDRESS_LEN);
    hm_adapt_if_remove_bt_device(&btAddr);
    return 0;
}

uint8_t hm_adapt_bt_reconn(uint8_t *addr, uint8_t timeout)
{
    HM_LOG_D("%s", __func__);
    bt_bdaddr_t btAddr;
    memcpy(btAddr.address, addr, BT_ADDRESS_LEN);
    hm_adapt_if_connect_bt_device(&btAddr, 1, timeout);
    return 0;
}


static uint8_t hm_adapt_bt_music_operate(int (*func)(const bt_bdaddr_t *addr), const char *name)
{
    bt_bdaddr_t btAddr;
    int status = 0xFF;

    if (hm_adapt_if_get_active_bt_device(&btAddr))
    {
        status = func(&btAddr);
    }

    HM_LOG_D("%s %d", name, status);

    return status;
}

uint8_t hm_adapt_bt_music_play(void)
{
    return hm_adapt_bt_music_operate(bta_avrcp_send_play, __func__);
}

uint8_t hm_adapt_bt_music_pause(void)
{
    return hm_adapt_bt_music_operate(bta_avrcp_send_pause, __func__);
}

static uint8_t hm_adapt_bt_music_fast_forward_rewind(int (*func)(const bt_bdaddr_t *, bool), const char *name)
{
    bt_bdaddr_t btAddr;
    uint8_t status = 0xFF;

    if (hm_adapt_if_get_active_bt_device(&btAddr))
    {
        status = func(&btAddr, true);
        if (!status)
            status = func(&btAddr, false);
    }

    HM_LOG_D("%s %d", name, status);
    return status;
}

uint8_t hm_adapt_bt_music_forward(void)
{
    return hm_adapt_bt_music_fast_forward_rewind(bta_avrcp_send_fast_forward, __func__);
}

uint8_t hm_adapt_bt_music_backward(void)
{
    return hm_adapt_bt_music_fast_forward_rewind(bta_avrcp_send_rewind, __func__);
}

uint8_t hm_adapt_bt_next_track(void)
{
    return hm_adapt_bt_music_operate(bta_avrcp_send_forward, __func__);
}

uint8_t hm_adapt_bt_prev_track(void)
{
    return hm_adapt_bt_music_operate(bta_avrcp_send_backward, __func__);
}

uint8_t hm_adapt_bt_volume_up(void)
{
    HM_LOG_D("%s", __func__);
    bta_set_local_volume_up();
    return 0;
}

uint8_t hm_adapt_bt_volume_down(void)
{
    HM_LOG_D("%s", __func__);
    bta_set_local_volume_down();
    return 0;
}

/* <<<<<< <<<<<< HM Adapter API <<<<<< <<<<<< */

#endif // CUSTOMER_ADAPTER_HM_SUPPORT
