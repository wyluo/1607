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
#define MODULE_TAG "avrcp"


#include "test.h"
#include "test_avrcp.h"

#include "bta_avrcp.h"


static void bta_test_avrcp_connection_state_cb(const bt_bdaddr_t *address, bt_avrcp_conn_state_t state, uint8_t error_code)
{
    const char *p_state_s = "UNKNOWN";

    switch (state)
    {
    case BT_AVRCP_CONN_STATE_DISCONNECTED: p_state_s = "DISCONNECTED"; break;
    case BT_AVRCP_CONN_STATE_CONNECTED:    p_state_s = "CONNECTED"; break;
    default: break;
    }

    LOG_I(
        "%s connection state {addr:0x%02x%02x%02x%02x%02x%02x,state:%s,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s, error_code
    );
}

static void bta_test_avrcp_recv_capabilities_cb(const bt_bdaddr_t *address, const bt_avrcp_capabilities_params_t *params)
{
    LOG_I(
        "%s recv capabilities {addr:0x%02x%02x%02x%02x%02x%02x,id:%d,mask:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        params->capability_id, params->params.supported_event_mask
    );
}

static void bta_test_avrcp_recv_element_attrs_cb(const bt_bdaddr_t *address, uint8_t num_attrs, const bt_avrcp_element_attr_t *attr_params)
{
    LOG_I(
        "%s recv element attrs {addr:0x%02x%02x%02x%02x%02x%02x,num_attrs:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        num_attrs
    );

    for (int i = 0; i < num_attrs; i++)
    {
        LOG_I("%s recv element attrs {attr_id:%d,char_set_id:%d}", __func__, attr_params[i].attr_id, attr_params[i].char_set_id);
        DUMP8_I(attr_params[i].attr_value, attr_params[i].attr_value_len);
    }
}

static void bta_test_avrcp_recv_play_status_cb(const bt_bdaddr_t *address, uint32_t song_length, uint32_t song_position, bt_avrcp_playback_status_t status)
{
    const char *p_playback_s = "NONE";

    switch (status)
    {
    case BT_AVRCP_PLAYSTATUS_STOPPED:  p_playback_s = "STOPED"; break;
    case BT_AVRCP_PLAYSTATUS_PLAYING:  p_playback_s = "PLAYING"; break;
    case BT_AVRCP_PLAYSTATUS_PAUSED:   p_playback_s = "PAUSED"; break;
    case BT_AVRCP_PLAYSTATUS_FWD_SEEK: p_playback_s = "FWD_SEEK"; break;
    case BT_AVRCP_PLAYSTATUS_REV_SEEK: p_playback_s = "REV_SEEK"; break;
    case BT_AVRCP_PLAYSTATUS_ERROR:    p_playback_s = "ERROR"; break;
    default: break;
    }

    LOG_I(
        "%s recv play status {addr:0x%02x%02x%02x%02x%02x%02x,song_length:%d,song_position:%d,status:%s}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        song_length, song_position, p_playback_s
    );
}

static void bta_test_avrcp_set_absolute_volume_cb(const bt_bdaddr_t *address, uint8_t volume)
{
    LOG_I(
        "%s recv set abs vol {addr:0x%02x%02x%02x%02x%02x%02x,vol:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        volume
    );
}

static void bta_test_avrcp_recv_notification_rsp_cb(const bt_bdaddr_t *address, bool changed, const bt_avrcp_notification_params_t *params)
{
    const char *p_event_s = "UNKNOWN";

    switch (params->event)
    {
    case BT_AVRCP_EVENT_PLAY_STATUS_CHANGED: p_event_s = "PLAY_STATUS_CHANGED"; break;
    case BT_AVRCP_EVENT_TRACK_CHANGED: p_event_s = "TRACK_CHANGED"; break;
    case BT_AVRCP_EVENT_TRACK_REACHED_END: p_event_s = "TRACK_REACHED_END"; break;
    case BT_AVRCP_EVENT_TRACK_REACHED_START: p_event_s = "TRACK_REACHED_START"; break;
    case BT_AVRCP_EVENT_PLAY_POS_CHANGED: p_event_s = "PLAY_POS_CHANGED"; break;
    case BT_AVRCP_EVENT_BATT_STATUS_CHANGED: p_event_s = "BATT_STATUS_CHANGED"; break;
    case BT_AVRCP_EVENT_SYSTEM_STATUS_CHANGED: p_event_s = "SYSTEM_STATUS_CHANGED"; break;
    case BT_AVRCP_EVENT_PLAYER_APP_SETTINGS_CHANGED: p_event_s = "PLAYER_APP_SETTINGS_CHANGED"; break;
    case BT_AVRCP_EVENT_NOW_PLAYING_CONTENT_CHANGED: p_event_s = "NOW_PLAYING_CONTENT_CHANGED"; break;
    case BT_AVRCP_EVENT_AVAL_PLAYER_CHANGED: p_event_s = "AVAL_PLAYER_CHANGED"; break;
    case BT_AVRCP_EVENT_ADDR_PLAYER_CHANGED: p_event_s = "ADDR_PLAYER_CHANGED"; break;
    case BT_AVRCP_EVENT_UIDS_CHANGED: p_event_s = "UIDS_CHANGED"; break;
    case BT_AVRCP_EVENT_VOL_CHANGED: p_event_s = "VOL_CHANGED"; break;
    default: break;
    }

    LOG_I(
        "%s recv ntf rsp {addr:0x%02x%02x%02x%02x%02x%02x,changed:%d,event:%s,%lld}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        changed, p_event_s, params->params.track_id
    );
}

static void bta_test_avrcp_recv_passthrough_dump(const bt_bdaddr_t *address, bt_avrcp_key_t key, bool is_press, bool is_cmd)
{
    const char *p_key_s = "UNKNOWN";

    switch (key)
    {
    case BT_AVRCP_KEY_NULL:               p_key_s = "NULL"; break;
    case BT_AVRCP_KEY_VOLUME_UP:          p_key_s = "VOLUME_UP"; break;
    case BT_AVRCP_KEY_VOLUME_DOWN:        p_key_s = "VOLUME_DOWN"; break;
    case BT_AVRCP_KEY_MUTE:               p_key_s = "MUTE"; break;
    case BT_AVRCP_KEY_PLAY:               p_key_s = "PLAY"; break;
    case BT_AVRCP_KEY_STOP:               p_key_s = "STOP"; break;
    case BT_AVRCP_KEY_PAUSE:              p_key_s = "PAUSE"; break;
    case BT_AVRCP_KEY_RECORD:             p_key_s = "RECORD"; break;
    case BT_AVRCP_KEY_REWIND:             p_key_s = "REWIND"; break;
    case BT_AVRCP_KEY_FAST_FORWARD:       p_key_s = "FAST_FORWARD"; break;
    case BT_AVRCP_KEY_EJECT:              p_key_s = "EJECT"; break;
    case BT_AVRCP_KEY_FORWARD:            p_key_s = "FORWARD"; break;
    case BT_AVRCP_KEY_BACKWARD:           p_key_s = "BACKWARD"; break;
    case BT_AVRCP_KEY_FAST_FORWARD_START: p_key_s = "FAST_FORWARD_START"; break;
    case BT_AVRCP_KEY_FAST_FORWARD_STOP:  p_key_s = "FAST_FORWARD_STOP"; break;
    case BT_AVRCP_KEY_REWIND_START:       p_key_s = "REWIND_START"; break;
    case BT_AVRCP_KEY_REWIND_STOP:        p_key_s = "REWIND_STOP"; break;
    default: break;
    }

    LOG_I(
        "%s recv passthrough %s {addr:0x%02x%02x%02x%02x%02x%02x,is_press:%d,key:%s}", LOG_TAG,
        is_cmd ? "cmd" : "rsp",
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        is_press, p_key_s
    );
}

static void bta_test_avrcp_recv_passthrough_cmd_cb(const bt_bdaddr_t *address, bt_avrcp_key_t key, bool is_press)
{
    bta_test_avrcp_recv_passthrough_dump(address, key, is_press, true);
}

static void bta_test_avrcp_recv_passthrough_rsp_cb(const bt_bdaddr_t *address, bt_avrcp_key_t key, bool is_press)
{
    bta_test_avrcp_recv_passthrough_dump(address, key, is_press, false);
}

static void bta_test_avrcp_browsing_connection_state_cb(const bt_bdaddr_t *address, bt_avrcp_conn_state_t state, uint8_t error_code)
{
    const char *p_state_s = "UNKNOWN";

    switch (state)
    {
    case BT_AVRCP_CONN_STATE_DISCONNECTED: p_state_s = "DISCONNECTED"; break;
    case BT_AVRCP_CONN_STATE_CONNECTED:    p_state_s = "CONNECTED"; break;
    default: break;
    }

    LOG_I(
        "%s browsing connection state {addr:0x%02x%02x%02x%02x%02x%02x,state:%s,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s, error_code
    );
}

static void bta_test_avrcp_recv_browsing_cmd_cb(const bt_bdaddr_t *address, const bt_avrcp_browsing_cmd_t *cmd)
{
    LOG_I(
        "%s recv browsing cmd {addr:0x%02x%02x%02x%02x%02x%02x,trans_id:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        cmd->cmd_trans_id
    );
    DUMP8_I(cmd->data, cmd->data_len);
}

static void bta_test_avrcp_recv_browsing_rsp_cb(const bt_bdaddr_t *address, const bt_avrcp_browsing_rsp_t *rsp)
{
    LOG_I(
        "%s recv browsing rsp {addr:0x%02x%02x%02x%02x%02x%02x}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5]
    );
    DUMP8_I(rsp->data, rsp->data_len);
}

static void bta_test_avrcp_obex_connection_state_cb(const bt_bdaddr_t *address, bt_avrcp_conn_state_t state, uint8_t error_code)
{
    const char *p_state_s = "UNKNOWN";

    switch (state)
    {
    case BT_AVRCP_CONN_STATE_DISCONNECTED: p_state_s = "DISCONNECTED"; break;
    case BT_AVRCP_CONN_STATE_CONNECTED:    p_state_s = "CONNECTED"; break;
    default: break;
    }

    LOG_I(
        "%s obex connection state {addr:0x%02x%02x%02x%02x%02x%02x,state:%s,status:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        p_state_s, error_code
    );
}

static void bta_test_avrcp_obex_get_image_done_cb(const bt_bdaddr_t *address, const bt_avrcp_obex_info_t *info)
{
    LOG_I(
        "%s obex get image done {addr:0x%02x%02x%02x%02x%02x%02x,status:%d,is_final:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        info->error_code, info->is_final_packet
    );
    DUMP8_I(info->body_data, info->body_data_length);
}

static void bta_test_avrcp_obex_get_thm_done_cb(const bt_bdaddr_t *address, const bt_avrcp_obex_info_t *info)
{
    LOG_I(
        "%s obex get thm done {addr:0x%02x%02x%02x%02x%02x%02x,status:%d,is_final:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        info->error_code, info->is_final_packet
    );
    DUMP8_I(info->body_data, info->body_data_length);
}

static void bta_test_avrcp_obex_get_image_properties_cb(const bt_bdaddr_t *address, const bt_avrcp_obex_info_t *info)
{
    LOG_I(
        "%s obex get image properties done {addr:0x%02x%02x%02x%02x%02x%02x,status:%d,is_final:%d}", LOG_TAG,
        address->address[0], address->address[1], address->address[2],
        address->address[3], address->address[4], address->address[5],
        info->error_code, info->is_final_packet
    );
    DUMP8_I(info->body_data, info->body_data_length);
}


static void cmd_avrcp_connect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_avrcp_connect(&btAddr);
}

static void cmd_avrcp_disconnect(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_avrcp_disconnect(&btAddr);
}

static void cmd_avrcp_ct_play(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_avrcp_send_play(&btAddr);
}

static void cmd_avrcp_ct_pause(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_avrcp_send_pause(&btAddr);
}

static void cmd_avrcp_ct_forward(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_avrcp_send_forward(&btAddr);
}

static void cmd_avrcp_ct_backward(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);
    bta_avrcp_send_backward(&btAddr);
}

static void cmd_avrcp_ct_send_abs_vol(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);

    uint8_t volume = 0;

    const field_desc_t schema[] = {
        {"vol", TYPE_U8, &volume},
    };

    int schema_count = ARRAY_SIZE(schema);

    parse_config_t log_conf = { .kv_sep = "\r\n", .assigner = "=" };

    // Execute and Validate
    int parsed_count = universal_parser(p, schema, schema_count, log_conf);

    if (parsed_count == schema_count) {
        LOG_I("%s [Success] Parsed all %d parameters.\n", __func__, parsed_count);
        bta_avrcp_send_set_abs_volume(&btAddr, volume);
    } else {
        LOG_E("%s [Error] Parameter mismatch! Expected %d, but parsed %d.\n", __func__, schema_count, parsed_count);
        // Handle error (e.g., send error response to UART)
    }
}

static void cmd_avrcp_ct_register_ntf(const char *p, uint32_t p_len)
{
    bt_bdaddr_t btAddr;
    get_test_btAddr(&btAddr);

    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_PLAY_STATUS_CHANGED, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_TRACK_CHANGED, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_TRACK_REACHED_END, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_TRACK_REACHED_START, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_PLAY_POS_CHANGED, 1);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_BATT_STATUS_CHANGED, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_SYSTEM_STATUS_CHANGED, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_PLAYER_APP_SETTINGS_CHANGED, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_NOW_PLAYING_CONTENT_CHANGED, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_AVAL_PLAYER_CHANGED, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_ADDR_PLAYER_CHANGED, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_UIDS_CHANGED, 0);
    bta_avrcp_ct_register_notification(&btAddr, BT_AVRCP_EVENT_VOL_CHANGED, 0);
}

static const cmd_table_item_t cmd_item[  ] = {
    { "avrcp_connect",              cmd_avrcp_connect },
    { "avrcp_disconnect",           cmd_avrcp_disconnect },

    { "avrcp_ct_play",              cmd_avrcp_ct_play },
    { "avrcp_ct_pause",             cmd_avrcp_ct_pause },
    { "avrcp_ct_forward",           cmd_avrcp_ct_forward },
    { "avrcp_ct_backward",          cmd_avrcp_ct_backward },
    { "avrcp_ct_send_set_abs_vol",  cmd_avrcp_ct_send_abs_vol },
    { "avrcp_ct_register_ntf",      cmd_avrcp_ct_register_ntf },
};


void cmd_bta_avrcp_init(void)
{
    static bt_avrcp_callbacks_t callbacks = {
        .connection_state_cb = bta_test_avrcp_connection_state_cb,
        .recv_capabilities_cb = bta_test_avrcp_recv_capabilities_cb,
        .recv_element_attrs_cb = bta_test_avrcp_recv_element_attrs_cb,
        .recv_play_status_cb = bta_test_avrcp_recv_play_status_cb,
        .set_absolute_volume_cb = bta_test_avrcp_set_absolute_volume_cb,
        .notification_rsp_cb = bta_test_avrcp_recv_notification_rsp_cb,
        .recv_passthrough_cmd_cb = bta_test_avrcp_recv_passthrough_cmd_cb,
        .recv_passthrough_rsp_cb = bta_test_avrcp_recv_passthrough_rsp_cb,
        .brosing_connection_state_cb = bta_test_avrcp_browsing_connection_state_cb,
        .recv_brosing_cmd_cb = bta_test_avrcp_recv_browsing_cmd_cb,
        .recv_brosing_rsp_cb = bta_test_avrcp_recv_browsing_rsp_cb,
        .obex_connection_state_cb = bta_test_avrcp_obex_connection_state_cb,
        .obex_get_image_done_cb = bta_test_avrcp_obex_get_image_done_cb,
        .obex_get_thm_done_cb = bta_test_avrcp_obex_get_thm_done_cb,
        .obex_get_image_properties_cb = bta_test_avrcp_obex_get_image_properties_cb,
    };
    bta_avrcp_register_callbacks(BT_PROFILE_CB_USER_TEST, &callbacks);

    test_register_cmd_table(MODULE_TAG, cmd_item, ARRAY_SIZE(cmd_item));
}

