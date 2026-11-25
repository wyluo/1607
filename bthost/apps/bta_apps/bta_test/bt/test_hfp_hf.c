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
#undef MODULE_TAG
#define MODULE_TAG "hfp_hf"


#include "test.h"

#include "bta_hfp_hf.h"

#include "test_hfp_hf.h"


static void cmd_hfp_hf_connect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_hf_connect(&btAddr);
}

static void cmd_hfp_hf_disconnect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_hf_disconnect(&btAddr);
}

static void cmd_hfp_hf_connect_audio(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_hf_connect_audio_link(&btAddr);
}

static void cmd_hfp_hf_disconnect_audio(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_hf_disconnect_audio_link(&btAddr);
}

static void cmd_hfp_hf_send_at_cmd(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    char at_req[64] = { 0 };
    if (p_len > 62)
    {
        LOG_E("%s cmd str %s too long %d, should be less than %d", __func__, p, p_len, 62);
        return;
    }
    memcpy(at_req, p, 62);
    at_req[p_len] = '\r';
    bta_hf_send_at_cmd(&btAddr, at_req);
}

static const cmd_table_item_t cmd_item[  ] = {
    { "hfp_hf_connect", cmd_hfp_hf_connect },
    { "hfp_hf_disconnect", cmd_hfp_hf_disconnect },
    { "hfp_hf_connect_audio", cmd_hfp_hf_connect_audio },
    { "hfp_hf_disconnect_audio", cmd_hfp_hf_disconnect_audio },
    { "hfp_hf_send_at_cmd", cmd_hfp_hf_send_at_cmd }
};

static void bta_test_hfp_hf_connection_state_cb(const bt_bdaddr_t *address, bt_hfp_conn_state_t state, uint8_t error_code)
{
    const char *p_state_s = "UNKNOWN";

    switch (state)
    {
    case BT_HFP_CONN_STATE_DISCONNECTED:   p_state_s = "DISCONNECTED"; break;
    case BT_HFP_CONN_STATE_CONNECTED:      p_state_s = "CONNECTED"; break;
    default: break;
    }

    LOG_I(
        "%s connection state {addr:0x%02x%02x%02x%02x%02x%02x,state:%s,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s, error_code
    );
}

static void bta_test_hfp_hf_audio_status_cb(const bt_bdaddr_t *address, bt_hfp_audio_state_t state, bt_hfp_audio_codec_t codec, uint8_t error_code)
{
    const char *p_state_s = "UNKNOWN";
    const char *p_codec_s = "UNKNOWN";

    switch (state)
    {
    case BT_HFP_AUDIO_STATE_DISCONNECTED:   p_state_s = "DISCONNECTED"; break;
    case BT_HFP_AUDIO_STATE_CONNECTED:      p_state_s = "CONNECTED"; break;
    default: break;
    }

    switch (codec)
    {
    case BT_HFP_AUDIO_CODEC_NONE: p_codec_s = "NONE"; break;
    case BT_HFP_AUDIO_CODEC_CVSD: p_codec_s = "CVSD"; break;
    case BT_HFP_AUDIO_CODEC_MSBC: p_codec_s = "MSBC"; break;
    case BT_HFP_AUDIO_CODEC_LC3:  p_codec_s = "LC3"; break;
    default: break;
    }

    LOG_I(
        "%s audio status {addr:0x%02x%02x%02x%02x%02x%02x,state:%s,codec:%s,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s, p_codec_s, error_code
    );
}

static void bta_test_hfp_hf_voice_recognition_status_cb(const bt_bdaddr_t *address, bt_hfp_voice_recog_state_t state)
{
    const char *p_str = "UNKNOWN";

    switch (state)
    {
    case BT_HFP_VOICE_RECOG_STATE_STOPPED: p_str = "STOPPED"; break;
    case BT_HFP_VOICE_RECOG_STATE_STARTED: p_str = "STARTED"; break;
    default: break;
    }

    LOG_I(
        "%s voice recognition status {addr:0x%02x%02x%02x%02x%02x%02x,state:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_str
    );
}

static void bta_test_hfp_hf_service_availability_cb(const bt_bdaddr_t *address, bt_hfp_service_avail_state_t state)
{
    const char *p_str = "UNKNOWN";

    switch (state)
    {
    case BT_HFP_SERVICE_UNAVAILABLE:    p_str = "SERVICE_UNAVAILABLE"; break;
    case BT_HFP_SERVICE_AVAILABLE:      p_str = "SERVICE_AVAILABLE"; break;
    default: break;
    }

    LOG_I(
        "%s service availability {addr:0x%02x%02x%02x%02x%02x%02x,state:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_str
    );
}

static void bta_test_hfp_hf_signal_strength_cb(const bt_bdaddr_t *address, uint8_t signal_strength)
{
    LOG_I(
        "%s signal strength {addr:0x%02x%02x%02x%02x%02x%02x,signal_strength:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        signal_strength
    );
}

static void bta_test_hfp_hf_roaming_status_cb(const bt_bdaddr_t *address, bt_hfp_roam_state_t type)
{
    const char *p_roam_state_s = "UNKNOWN";

    switch (type)
    {
    case BT_HFP_ROAM_TYPE_HOME:     p_roam_state_s = "HOME"; break;
    case BT_HFP_ROAM_TYPE_ROAMING:  p_roam_state_s = "ROAMING"; break;
    default: break;
    }

    LOG_I(
        "%s roaming status {addr:0x%02x%02x%02x%02x%02x%02x,type:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_roam_state_s
    );
}

static void bta_test_hfp_hf_battery_level_cb(const bt_bdaddr_t *address, uint8_t battery_level)
{
    LOG_I(
        "%s battery level {addr:0x%02x%02x%02x%02x%02x%02x,level:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        battery_level
    );
}

static void bta_test_hfp_hf_current_operator_cb(const bt_bdaddr_t *address, const char *name)
{
    LOG_I(
        "%s current operator {addr:0x%02x%02x%02x%02x%02x%02x,name:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        name
    );
}

static void bta_test_hfp_hf_call_status_cb(const bt_bdaddr_t *address, bt_hfp_call_state_t call)
{
    const char *p_call_s = "UNKNOWN";

    switch (call)
    {
    case BT_HFP_NO_CALLS:       p_call_s = "NO_CALLS"; break;
    case BT_HFP_CALL_PRESENT:   p_call_s = "CALL_PRESENT"; break;
    default: break;
    }

    LOG_I(
        "%s call status {addr:0x%02x%02x%02x%02x%02x%02x,call_state:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_call_s
    );
}

static void bta_test_hfp_hf_callsetup_status_cb(const bt_bdaddr_t *address, bt_hfp_callsetup_state_t callsetup)
{
    const char *p_callsetup_s = "UNKNOWN";

    switch (callsetup)
    {
    case BT_HFP_CALLSETUP_NONE:     p_callsetup_s = "NONE"; break;
    case BT_HFP_CALLSETUP_INCOMING: p_callsetup_s = "INCOMING"; break;
    case BT_HFP_CALLSETUP_OUTGOING: p_callsetup_s = "OUTGOING"; break;
    case BT_HFP_CALLSETUP_ALERTING: p_callsetup_s = "ALERTING"; break;
    default: break;
    }

    LOG_I(
        "%s callsetup status {addr:0x%02x%02x%02x%02x%02x%02x,callsetup_state:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_callsetup_s
    );
}

static void bta_test_hfp_hf_callheld_status_cb(const bt_bdaddr_t *address, bt_hfp_callheld_state_t callheld)
{
    const char *p_callheld_s = "UNKNOWN";

    switch (callheld)
    {
    case BT_HFP_CALLHELD_NONE:            p_callheld_s = "NONE"; break;
    case BT_HFP_CALLHELD_HOLD_AND_ACTIVE: p_callheld_s = "HOLD_&_ACTIVE"; break;
    case BT_HFP_CALLHELD_HOLD:            p_callheld_s = "HOLD"; break;
    default: break;
    }

    LOG_I(
        "%s callheld status {addr:0x%02x%02x%02x%02x%02x%02x,callheld_state:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_callheld_s
    );
}

static void bta_test_hfp_hf_response_and_hold_cb(const bt_bdaddr_t *address, bt_hfp_rsp_and_hold_state_t rsp_and_hold)
{
    const char *p_rsp_and_hold_s = "UNKNOWN";

    switch (rsp_and_hold)
    {
    case BT_HFP_RSP_AND_HOLD_HELD:   p_rsp_and_hold_s = "HELD"; break;
    case BT_HFP_RSP_AND_HOLD_ACCEPT: p_rsp_and_hold_s = "ACCEPT"; break;
    case BT_HFP_RSP_AND_HOLD_REJECT: p_rsp_and_hold_s = "REJECT"; break;
    default: break;
    }

    LOG_I(
        "%s rsp & hold {addr:0x%02x%02x%02x%02x%02x%02x,rsp&hold:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_rsp_and_hold_s
    );
}

static void bta_test_hfp_hf_calling_line_identification_cb(const bt_bdaddr_t *address, const char *number)
{
    LOG_I(
        "%s calling line id {addr:0x%02x%02x%02x%02x%02x%02x,number:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        number
    );
}

static void bta_test_hfp_hf_call_waiting_cb(const bt_bdaddr_t *address, const char *number)
{
    LOG_I(
        "%s call waiting {addr:0x%02x%02x%02x%02x%02x%02x,number:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        number
    );
}

static void bta_test_hfp_hf_query_current_calls_cb(
    const bt_bdaddr_t *address, int index,
    bt_hfp_curr_call_direction_t dir,
    bt_hfp_curr_call_state_t state,
    bt_hfp_curr_call_mrty_t mpty,
    const char *number)
{
    const char *p_dir_s = "UNKNOWN";
    const char *p_state_s = "UNKNOWN";
    const char *p_mpty_s = "UNKNOWN";

    switch (dir)
    {
    case BT_HFP_CALL_DIRECTION_OUTGOING: p_dir_s = "OUTGOING"; break;
    case BT_HFP_CALL_DIRECTION_INCOMING: p_dir_s = "INCOMING"; break;
    default: break;
    }

    switch (state)
    {
    case BT_HFP_CALL_STATE_ACTIVE:            p_state_s = "ACTIVE"; break;
    case BT_HFP_CALL_STATE_HELD:              p_state_s = "HELD"; break;
    case BT_HFP_CALL_STATE_DIALING:           p_state_s = "DIALING"; break;
    case BT_HFP_CALL_STATE_ALERTING:          p_state_s = "ALERTING"; break;
    case BT_HFP_CALL_STATE_INCOMING:          p_state_s = "INCOMING"; break;
    case BT_HFP_CALL_STATE_WAITING:           p_state_s = "WAITING"; break;
    case BT_HFP_CALL_STATE_HELD_BY_RESP_HOLD: p_state_s = "HELD_BY_RESP_HOLD"; break;
    default: break;
    }

    switch (mpty)
    {
    case BT_HFP_CALL_MPTY_SINGLE: p_mpty_s = "SINGLE"; break;
    case BT_HFP_CALL_MPTY_MULTI:  p_mpty_s = "MULTIPLE"; break;
    default: break;
    }

    LOG_I(
        "%s query curr calls {addr:0x%02x%02x%02x%02x%02x%02x,idx:%d,dir:%s,state:%s,mpty:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        index, p_dir_s, p_state_s, p_mpty_s
    );
}

static void bta_test_hfp_hf_spk_volume_change_cb(const bt_bdaddr_t *address, uint8_t volume)
{
    LOG_I(
        "%s speaker volume change {addr:0x%02x%02x%02x%02x%02x%02x,volume:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        volume
    );
}

static void bta_test_hfp_hf_mic_volume_change_cb(const bt_bdaddr_t *address, uint8_t volume)
{
    LOG_I(
        "%s micphone volume change {addr:0x%02x%02x%02x%02x%02x%02x,volume:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        volume
    );
}

static void bta_test_hfp_hf_subscriber_number_info_cb(const bt_bdaddr_t *address, const char *number, bt_hfp_sub_service_type_t type)
{
    const char *p_type_s = "UNKNOWN";

    switch (type)
    {
    case BT_HFP_SUB_SERVICE_UNKNOWN: p_type_s = "UNKNOWN"; break;
    case BT_HFP_SUB_SERVICE_VOICE:   p_type_s = "VOICE"; break;
    case BT_HFP_SUB_SERVICE_FAX:     p_type_s = "FAX"; break;
    default: break;
    }

    LOG_I(
        "%s subscriber number info {addr:0x%02x%02x%02x%02x%02x%02x,number:%s,type:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        number, p_type_s
    );
}

static void bta_test_hfp_hf_in_band_ringtone_setting_cb(const bt_bdaddr_t *address, bt_hfp_in_band_ringtone_setting_t state)
{
    const char *p_state_s = "UNKNOWN";

    switch (state)
    {
    case BT_HFP_IN_BAND_RINGTONE_NOT_PROVIDED: p_state_s = "NOT_PROVIDED"; break;
    case BT_HFP_IN_BAND_RINGTONE_PROVIDED:     p_state_s = "PROVIDED"; break;
    default: break;
    }

    LOG_I(
        "%s in band ringtone setting {addr:0x%02x%02x%02x%02x%02x%02x,ringtone:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s
    );
}

static void bta_test_hfp_hf_ring_indication_cb(const bt_bdaddr_t *address)
{
    LOG_I(
        "%s ringtone indication {addr:0x%02x%02x%02x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]
    );
}

static void bta_test_hfp_hf_last_voice_tag_number_cb(const bt_bdaddr_t *address, const char *number)
{
    LOG_I(
        "%s last voice tag number {addr:0x%02x%02x%02x%02x%02x%02x,ringtone:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        number
    );
}

static void bta_test_hfp_hf_at_cmd_result_cb(const bt_bdaddr_t *address, bt_hfp_at_response_t result)
{
    const char *p_result_s = "UNKNOWN";

    switch (result)
    {
    case BT_HFP_AT_RESPONSE_OK:                p_result_s = "OK"; break;
    case BT_HFP_AT_RESPONSE_ERROR:             p_result_s = "ERROR"; break;
    case BT_HFP_AT_RESPONSE_ERROR_NO_CARRIER:  p_result_s = "NO_CARRIER"; break;
    case BT_HFP_AT_RESPONSE_ERROR_BUSY:        p_result_s = "BUSY"; break;
    case BT_HFP_AT_RESPONSE_ERROR_NO_ANSWER:   p_result_s = "NO_ANSWER"; break;
    case BT_HFP_AT_RESPONSE_ERROR_DELAYED:     p_result_s = "DELAYED"; break;
    case BT_HFP_AT_RESPONSE_ERROR_BLACKLISTED: p_result_s = "BLACKLISTED"; break;
    case BT_HFP_AT_RESPONSE_ERROR_CME:         p_result_s = "CME"; break;
    default: break;
    }

    LOG_I(
        "%s at cmd result {addr:0x%02x%02x%02x%02x%02x%02x,result:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_result_s
    );
}

static void bta_test_hfp_hf_custom_at_cmd_cb(const bt_bdaddr_t *address, const char *data)
{
    LOG_I(
        "%s custom at cmd {addr:0x%02x%02x%02x%02x%02x%02x,data:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        data
    );
}

void cmd_bta_hfp_hf_init(void)
{
    static bt_hfp_hf_callbacks_t callbacks = {
        .connection_state_cb = bta_test_hfp_hf_connection_state_cb,
        .audio_status_cb = bta_test_hfp_hf_audio_status_cb,
        .voice_recog_status_cb = bta_test_hfp_hf_voice_recognition_status_cb,
        .service_availability_cb = bta_test_hfp_hf_service_availability_cb,
        .signal_strength_cb = bta_test_hfp_hf_signal_strength_cb,
        .roaming_status_cb = bta_test_hfp_hf_roaming_status_cb,
        .battery_level_cb = bta_test_hfp_hf_battery_level_cb,
        .current_operator_cb = bta_test_hfp_hf_current_operator_cb,
        .call_status_cb = bta_test_hfp_hf_call_status_cb,
        .callsetup_status_cb = bta_test_hfp_hf_callsetup_status_cb,
        .callheld_status_cb = bta_test_hfp_hf_callheld_status_cb,
        .rsp_and_hold_cb = bta_test_hfp_hf_response_and_hold_cb,
        .calling_line_id_cb = bta_test_hfp_hf_calling_line_identification_cb,
        .call_waiting_cb = bta_test_hfp_hf_call_waiting_cb,
        .current_calls_cb = bta_test_hfp_hf_query_current_calls_cb,
        .spk_volume_change_cb = bta_test_hfp_hf_spk_volume_change_cb,
        .mic_volume_change_cb = bta_test_hfp_hf_mic_volume_change_cb,
        .subscriber_info_cb = bta_test_hfp_hf_subscriber_number_info_cb,
        .in_band_ringtone_setting_cb = bta_test_hfp_hf_in_band_ringtone_setting_cb,
        .ring_indication_cb = bta_test_hfp_hf_ring_indication_cb,
        .last_voice_tag_number_cb = bta_test_hfp_hf_last_voice_tag_number_cb,
        .at_cmd_result_cb = bta_test_hfp_hf_at_cmd_result_cb,
        .custom_at_cmd_cb = bta_test_hfp_hf_custom_at_cmd_cb,
    };
    bta_hfp_hf_register_callbacks(BT_PROFILE_CB_USER_CUSTOMER, &callbacks);
    test_register_cmd_table(MODULE_TAG, cmd_item, ARRAY_SIZE(cmd_item));
}
