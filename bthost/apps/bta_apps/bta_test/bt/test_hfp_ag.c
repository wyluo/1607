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
#define MODULE_TAG "hfp_ag"


#include "test.h"

#include "bta_hfp_ag.h"

#include "test_hfp_ag.h"


static void cmd_hfp_ag_connect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_hfp_ag_connect(&btAddr);
}

static void cmd_hfp_ag_disconnect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_hfp_ag_disconnect(&btAddr);
}

static void cmd_hfp_ag_connect_audio(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_hfp_ag_connect_audio_link(&btAddr);
}

static void cmd_hfp_ag_disconnect_audio(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_hfp_ag_disconnect_audio_link(&btAddr);
}

static const cmd_table_item_t cmd_item[  ] = {
    { "hfp_ag_connect", cmd_hfp_ag_connect },
    { "hfp_ag_disconnect", cmd_hfp_ag_disconnect },
    { "hfp_ag_connect_audio", cmd_hfp_ag_connect_audio },
    { "hfp_ag_disconnect_audio", cmd_hfp_ag_disconnect_audio },
};


static void bta_test_hfp_ag_connection_state_cb(const bt_bdaddr_t *address, bt_hfp_conn_state_t state, uint8_t error_code)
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

static void bta_test_hfp_ag_audio_status_cb(const bt_bdaddr_t *address, bt_hfp_audio_state_t state, bt_hfp_audio_codec_t codec, uint8_t error_code)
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

static void bta_test_hfp_ag_voice_recognition_status_cb(const bt_bdaddr_t *address, bt_hfp_voice_recog_state_t state)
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

static void bta_test_hfp_ag_answer_call_cb(const bt_bdaddr_t *address)
{
    LOG_I(
        "%s answer call {addr:0x%02x%02x%02x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]
    );
}

static void bta_test_hfp_ag_hangup_call_cb(const bt_bdaddr_t *address)
{
    LOG_I(
        "%s hangup call {addr:0x%02x%02x%02x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]
    );
}

static void bta_test_hfp_ag_spk_volume_change_cb(const bt_bdaddr_t *address, uint8_t volume)
{
    LOG_I(
        "%s speaker volume change {addr:0x%02x%02x%02x%02x%02x%02x,volume:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        volume
    );
}

static void bta_test_hfp_ag_mic_volume_change_cb(const bt_bdaddr_t *address, uint8_t volume)
{
    LOG_I(
        "%s microphone volume change {addr:0x%02x%02x%02x%02x%02x%02x,volume:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        volume
    );
}

static void bta_test_hfp_ag_dial_cb(const bt_bdaddr_t *address, const char *number)
{
    LOG_I(
        "%s dial {addr:0x%02x%02x%02x%02x%02x%02x,number:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        number
    );
}

static void bta_test_hfp_ag_dial_memory_cb(const bt_bdaddr_t *address, uint32_t location)
{
    LOG_I(
        "%s dial memory {addr:0x%02x%02x%02x%02x%02x%02x,location:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        location
    );
}

static void bta_test_hfp_ag_redial_cb(const bt_bdaddr_t *address)
{
    LOG_I(
        "%s redial {addr:0x%02x%02x%02x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]
    );
}

static void bta_test_hfp_ag_noise_reduction_cb(const bt_bdaddr_t *address, bool enable)
{
    LOG_I(
        "%s noise reduction {addr:0x%02x%02x%02x%02x%02x%02x,enable:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        enable
    );
}

static void bta_test_hfp_ag_wbs_cb(const bt_bdaddr_t *address, bool enable, bt_hfp_audio_codec_t codec)
{
    const char *p_codec_s = "UNKNOWN";

     switch (codec)
    {
    case BT_HFP_AUDIO_CODEC_NONE: p_codec_s = "NONE"; break;
    case BT_HFP_AUDIO_CODEC_CVSD: p_codec_s = "CVSD"; break;
    case BT_HFP_AUDIO_CODEC_MSBC: p_codec_s = "MSBC"; break;
    case BT_HFP_AUDIO_CODEC_LC3:  p_codec_s = "LC3"; break;
    default: break;
    }

    LOG_I(
        "%s wbs {addr:0x%02x%02x%02x%02x%02x%02x,enable:%d,codec:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        enable, p_codec_s
    );
}

static void bta_test_hfp_ag_dtmf_req_cb(const bt_bdaddr_t *address, char tone)
{
    LOG_I(
        "%s dtmf req {addr:0x%02x%02x%02x%02x%02x%02x,tone:%c}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        tone
    );
}

static void bta_test_hfp_ag_at_cnum_req_cb(const bt_bdaddr_t *address)
{
    LOG_I(
        "%s cnum req {addr:0x%02x%02x%02x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]
    );
}

static void bta_test_hfp_ag_at_cind_req_cb(const bt_bdaddr_t *address)
{
    LOG_I(
        "%s cind req {addr:0x%02x%02x%02x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]
    );
}

static void bta_test_hfp_ag_at_cops_req_cb(const bt_bdaddr_t *address)
{
    LOG_I(
        "%s cops req {addr:0x%02x%02x%02x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]
    );
}

static void bta_test_hfp_ag_at_clcc_req_cb(const bt_bdaddr_t *address)
{
    LOG_I(
        "%s clcc req {addr:0x%02x%02x%02x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]
    );
}

static void bta_test_hfp_ag_at_bind_req_cb(const bt_bdaddr_t *address, const char* at_string)
{
    LOG_I(
        "%s at bind req {addr:0x%02x%02x%02x%02x%02x%02x,at_string:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        at_string
    );
}

static void bta_test_hfp_ag_at_biev_req_cb(const bt_bdaddr_t *address, bt_hfp_hf_indicator_t ind_id, int ind_value)
{
    const char *p_ind_id_s = "UNKNOWN";

    switch (ind_id)
    {
    case BT_HFP_HF_INDICATOR_ENHANCED_DRIVER_SAFETY: p_ind_id_s = "ENHANCED_DRIVER_SAFETY"; break;
    case BT_HFP_HF_INDICATOR_BATTERY_LEVEL_STATUS:   p_ind_id_s = "BATTERY_LEVEL_STATUS"; break;
    default: break;
    }

    LOG_I(
        "%s at biev req {addr:0x%02x%02x%02x%02x%02x%02x,ind_id:%s,ind_value:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_ind_id_s, ind_value
    );
}

static void bta_test_hfp_ag_at_bia_req_cb(const bt_bdaddr_t *address, bool service, bool roam, bool signal, bool battery)
{
    LOG_I(
        "%s at biev req {addr:0x%02x%02x%02x%02x%02x%02x,svc:%d,roam:%d,signal:%d,battery:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        service, roam, signal, battery
    );
}

#if 0
static void bta_test_hfp_ag_custom_at_req_cb(const bt_bdaddr_t *address, const char *req_str)
{
    LOG_I(
        "%s custom at req {addr:0x%02x%02x%02x%02x%02x%02x,at:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        req_str
    );
}
#endif

void cmd_bta_hfp_ag_init(void)
{
    static bt_hfp_ag_callbacks_t callbacks = {
        .connection_state_cb = bta_test_hfp_ag_connection_state_cb,
        .audio_status_cb = bta_test_hfp_ag_audio_status_cb,
        .voice_recog_status_cb = bta_test_hfp_ag_voice_recognition_status_cb,
        .answer_call_cb = bta_test_hfp_ag_answer_call_cb,
        .hangup_call_cb = bta_test_hfp_ag_hangup_call_cb,
        .spk_volume_cb = bta_test_hfp_ag_spk_volume_change_cb,
        .mic_volume_cb = bta_test_hfp_ag_mic_volume_change_cb,
        .dial_cb = bta_test_hfp_ag_dial_cb,
        .dial_memory_cb = bta_test_hfp_ag_dial_memory_cb,
        .redial_cb = bta_test_hfp_ag_redial_cb,
        .noise_reduction_cb = bta_test_hfp_ag_noise_reduction_cb,
        .wbs_cb = bta_test_hfp_ag_wbs_cb,
        .dtmf_cmd_cb = bta_test_hfp_ag_dtmf_req_cb,
        .at_cnum_cb = bta_test_hfp_ag_at_cnum_req_cb,
        .at_cind_cb = bta_test_hfp_ag_at_cind_req_cb,
        .at_cops_cb = bta_test_hfp_ag_at_cops_req_cb,
        .at_clcc_cb = bta_test_hfp_ag_at_clcc_req_cb,
        .at_bind_cb = bta_test_hfp_ag_at_bind_req_cb,
        .at_biev_cb = bta_test_hfp_ag_at_biev_req_cb,
        .at_bia_cb = bta_test_hfp_ag_at_bia_req_cb,
        // .custom_at_req_cb = bta_test_hfp_ag_custom_at_req_cb, // TODO
    };
    bta_hfp_ag_register_callbacks(BT_HFP_AG_CB_USER_TEST, &callbacks);
    test_register_cmd_table(MODULE_TAG, cmd_item, ARRAY_SIZE(cmd_item));
}
