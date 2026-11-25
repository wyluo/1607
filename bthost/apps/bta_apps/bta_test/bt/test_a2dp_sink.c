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
#define MODULE_TAG "a2dp_sink"


#include "test.h"
#include "test_a2dp_sink.h"

#include "bta_a2dp_sink.h"


static void bta_test_a2dp_sink_connection_state_cb(const bt_bdaddr_t *address, bt_a2dp_conn_state_t state, uint8_t error_code)
{
    const char *p_state_s = "UNKNOWN";

    switch (state)
    {
    case BT_A2DP_CONN_STATE_DISCONNECTED:   p_state_s = "DISCONNECTED"; break;
    case BT_A2DP_CONN_STATE_CONNECTED:      p_state_s = "CONNECTED"; break;
    default: break;
    }

    LOG_I(
        "%s connection state {addr:0x%02x%02x%02x%02x%02x%02x,state:%s,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s, error_code
    );
}

static void bta_test_a2dp_sink_audio_state_cb(const bt_bdaddr_t *address, bt_a2dp_audio_state_t state, uint8_t error_code)
{
    const char *p_state_s = "UNKNOWN";

    switch (state)
    {
    case BT_A2DP_AUDIO_STATE_CLOSED:  p_state_s = "CLOSED"; break;
    case BT_A2DP_AUDIO_STATE_SUSPEND: p_state_s = "SUSPEND"; break;
    case BT_A2DP_AUDIO_STATE_STARTED: p_state_s = "STARTED"; break;
    default: break;
    }

    LOG_I(
        "%s audio state {addr:0x%02x%02x%02x%02x%02x%02x,state:%s,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s, error_code
    );
}

static void bta_test_a2dp_sink_audio_config_cb(const bt_bdaddr_t *address, const bt_a2dp_audio_config_t *config)
{
    const char *p_codec_s = "NONE";
    const char *p_sample_rate_s = "NONE";
    const char *p_frame_duration_s = "NONE";
    const char *p_bits_per_sample_s = "NONE";
    const char *p_channel_mode_s = "NONE";

    switch (config->codec)
    {
    case BT_A2DP_CODEC_SBC:      p_codec_s = "SBC"; break;
    case BT_A2DP_CODEC_AAC:      p_codec_s = "AAC"; break;
    case BT_A2DP_CODEC_LHDC:     p_codec_s = "LHDC"; break;
    case BT_A2DP_CODEC_LHDCV5:   p_codec_s = "LHDCV5"; break;
    case BT_A2DP_CODEC_LDAC:     p_codec_s = "LDAC"; break;
    case BT_A2DP_CODEC_SCALABLE: p_codec_s = "SCALABLE"; break;
    case BT_A2DP_CODEC_LC3:      p_codec_s = "LC3"; break;
    case BT_A2DP_CODEC_L2HC:     p_codec_s = "L2HC"; break;
    case BT_A2DP_CODEC_MIHC:     p_codec_s = "MIHC"; break;
    default: break;
    }

    switch (config->sample_rate)
    {
    case BT_A2DP_SAMPLE_RATE_16000:  p_sample_rate_s = "16K"; break;
    case BT_A2DP_SAMPLE_RATE_24000:  p_sample_rate_s = "24K"; break;
    case BT_A2DP_SAMPLE_RATE_32000:  p_sample_rate_s = "32K"; break;
    case BT_A2DP_SAMPLE_RATE_44100:  p_sample_rate_s = "44.1K"; break;
    case BT_A2DP_SAMPLE_RATE_48000:  p_sample_rate_s = "48K"; break;
    case BT_A2DP_SAMPLE_RATE_88200:  p_sample_rate_s = "88.2K"; break;
    case BT_A2DP_SAMPLE_RATE_96000:  p_sample_rate_s = "96K"; break;
    case BT_A2DP_SAMPLE_RATE_176400: p_sample_rate_s = "176.4K"; break;
    case BT_A2DP_SAMPLE_RATE_192000: p_sample_rate_s = "192K"; break;
    default: break;
    }

    switch (config->frame_duration)
    {
    case BT_A2DP_FRAME_DURATION_2D5ms: p_frame_duration_s = "2.5ms"; break;
    case BT_A2DP_FRAME_DURATION_5ms:   p_frame_duration_s = "5ms"; break;
    case BT_A2DP_FRAME_DURATION_7D5ms: p_frame_duration_s = "5ms"; break;
    case BT_A2DP_FRAME_DURATION_10ms:  p_frame_duration_s = "5ms"; break;
    default: break;
    }

    switch (config->bits_per_sample)
    {
    case BT_A2DP_BITS_PER_SAMPLE_16: p_bits_per_sample_s = "16bits"; break;
    case BT_A2DP_BITS_PER_SAMPLE_24: p_bits_per_sample_s = "24bits"; break;
    case BT_A2DP_BITS_PER_SAMPLE_32: p_bits_per_sample_s = "32bits"; break;
    default: break;
    }

    switch (config->channel_mode)
    {
    case BT_A2DP_CHANNEL_MODE_MONO:   p_channel_mode_s = "MONO"; break;
    case BT_A2DP_CHANNEL_MODE_STEREO: p_channel_mode_s = "STEREO"; break;
    default: break;
    }

    LOG_I(
        "%s audio config {addr:0x%02x%02x%02x%02x%02x%02x,codec:%s,sample_rate:%s,frame_duration:%s,bits:%s,mode:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_codec_s, p_sample_rate_s, p_frame_duration_s, p_bits_per_sample_s, p_channel_mode_s
    );
}

static void bta_test_a2dp_sink_cmd_req_cb(const bt_bdaddr_t *address, const bt_a2dp_unknown_cmd_t *param)
{
    LOG_I(
        "%s cmd req cb {addr:0x%02x%02x%02x%02x%02x%02x,trans_lable:%d,cmd_id:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        param->trans_lable, param->cmd_id
    );
}


static void cmd_a2dp_sink_connect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_a2dp_connect(&btAddr);
}

static void cmd_a2dp_sink_disconnect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_a2dp_disconnect(&btAddr);
}

static const cmd_table_item_t cmd_table[  ] = {
    { "a2dp_sink_connect", cmd_a2dp_sink_connect },
    { "a2dp_sink_disconnect", cmd_a2dp_sink_disconnect },
};


void cmd_bta_a2dp_sink_init(void)
{
    static bt_a2dp_sink_callbacks_t callbacks = {
        .connection_state_cb = bta_test_a2dp_sink_connection_state_cb,
        .audio_state_cb = bta_test_a2dp_sink_audio_state_cb,
        .audio_config_cb = bta_test_a2dp_sink_audio_config_cb,
        .cmd_req_cb = bta_test_a2dp_sink_cmd_req_cb,
    };
    bta_a2dp_sink_register_callbacks(BT_PROFILE_CB_USER_TEST, &callbacks);

    test_register_cmd_table(MODULE_TAG, cmd_table, sizeof(cmd_table) / sizeof(cmd_table[0]));
}
