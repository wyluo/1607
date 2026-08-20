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

#include "bthost_logger.h"
#include "app_pts_bthost.h"
#include <stdlib.h>

#if defined(BQB_PROFILE_TEST) && defined(BT_AVRCP_SUPPORT)
#include "a2dp_api.h"
#include "avrcp_api.h"

#define AR_STREAM_TO_UINT16(u16, p)                                              \
    {                                                                            \
        (u16) = (uint16_t) (((uint16_t) (*(p)) << 8) + (uint16_t) (*((p) + 1))); \
        (p) += 2;                                                                \
    }
#define AR_STREAM_TO_UINT24(u32, p)                                           \
    {                                                                         \
        (u32) = (((uint32_t) (*((p) + 2))) + ((uint32_t) (*((p) + 1)) << 8) + \
                 ((uint32_t) (*(p)) << 16));                                  \
        (p) += 3;                                                             \
    }
#define AR_STREAM_TO_UINT32(u32, p)                                            \
    {                                                                          \
        (u32) = ((uint32_t) (*((p) + 3)) + ((uint32_t) (*((p) + 2)) << 8) +    \
                 ((uint32_t) (*((p) + 1)) << 16) + ((uint32_t) (*(p)) << 24)); \
        (p) += 4;                                                              \
    }

#define AR_STREAM_TO_ARRAY(p, a, len)                                \
  {                                                                  \
    int ijk;                                                         \
    for (ijk = 0; ijk < (len); ijk++) ((uint8_t*)(a))[ijk] = *(p)++; \
  }

static uint8_t ar_track_change_lable = 0;

static void* ar_malloc(uint16_t size)
{
    return malloc(size);
}

static void ar_free(void *size)
{
    free(size);
}

static btif_avrcp_channel_t *app_pts_avrcp_get_channel(void)
{
    return btif_get_avrcp_channel_by_addr((const uint8_t *)app_bt_get_pts_address());
}

static void app_pts_avrcp_connect_test(const char* param, uint32_t param_len)
{
    btif_avrcp_connect(app_bt_get_pts_address());
}

static void app_pts_avrcp_disconnect(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_disconnect(channel);
}

static void app_pts_avrcp_panel_play(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_PLAY,TRUE);
    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_PLAY,FALSE);
}

static void app_pts_avrcp_panel_pause(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_PAUSE,TRUE);
    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_PAUSE,FALSE);
}

static void app_pts_avrcp_panel_stop(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_STOP,TRUE);
    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_STOP,FALSE);
}

static void app_pts_avrcp_panel_forward(const char* param, uint32_t param_le)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_FORWARD,TRUE);
    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_FORWARD,FALSE);
}

static void app_pts_avrcp_panel_backward(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_BACKWARD,TRUE);
    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_BACKWARD,FALSE);
}

static void app_pts_avrcp_volume_up(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_VOLUME_UP,TRUE);
    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_VOLUME_UP,FALSE);
}

static void app_pts_avrcp_volume_down(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_VOLUME_DOWN,TRUE);
    btif_avrcp_set_panel_key(channel, BTIF_AVRCP_POP_VOLUME_DOWN,FALSE);
}

static void app_pts_avrcp_set_num(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    uint32_t cur_buttom = 0;
    sscanf(param, "%x", &cur_buttom);
    LOG_I("input key is %x", cur_buttom);
    btif_avrcp_set_panel_key(channel, cur_buttom,TRUE);
    btif_avrcp_set_panel_key(channel, cur_buttom,FALSE);
}

static void app_pts_avrcp_volume_notify(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_ct_register_volume_change_notification(channel, 0);
}

static void app_pts_avrcp_volume_change(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    int vol = atoi(param);
    if (!channel)
    {
        return;
    }
    if (vol > (0x7f-1))
        vol = 0x7f;
    btif_avrcp_tg_send_volume_change_actual_rsp(channel, vol);
}

static void app_pts_avrcp_track_change(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    avrcp_gen_adv_rsp_params_t send_rsp = {0};
    uint8_t track_value[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    uint8_t *track_value_ptr = track_value;
    if (!channel)
    {
        return;
    }
    if (param[0] > '0')
    {
        memset(&track_value[1], 0xff, 8);
    }
    else
    {
        memset(&track_value[1], 0, 8);
    }
    send_rsp.is_browsing = false;
    send_rsp.trans_id = ar_track_change_lable;
    send_rsp.op = BTIF_AVRCP_OP_REGISTER_NOTIFY;
    send_rsp.buf = btif_avrcp_get_rsp_buf(ar_malloc, ar_free, 9);
    send_rsp.res_type = BTIF_AVCTP_RESPONSE_CHANGED;
    AR_STREAM_TO_ARRAY(track_value_ptr, &send_rsp.buf[0], 9);
    btif_avrcp_tg_send_general_adv_rsp(channel, &send_rsp);
}

static void app_pts_avrcp_track_notify(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    avrcp_gen_adv_rsp_params_t send_rsp = {0};
    uint8_t track_value[] = {0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    uint8_t *track_value_ptr = track_value;
    if (!channel || !param)
    {
        return;
    }
    if (param[0] > '0')
    {
        memset(&track_value[1], 0xff, 8);
    }
    else
    {
        memset(&track_value[1], 0, 8);
    }
    send_rsp.is_browsing = false;
    send_rsp.trans_id = ar_track_change_lable;
    send_rsp.op = BTIF_AVRCP_OP_REGISTER_NOTIFY;
    send_rsp.buf = btif_avrcp_get_rsp_buf(ar_malloc, ar_free, 9);
    send_rsp.res_type = BTIF_AVCTP_RESPONSE_INTERIM;
    AR_STREAM_TO_ARRAY(track_value_ptr, &send_rsp.buf[0], 9);
    btif_avrcp_tg_send_general_adv_rsp(channel, &send_rsp);
}

static void app_pts_avrcp_set_absolute_volume(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    int vol = atoi(param);
    if (!channel)
    {
        return;
    }
    if (vol > (0x7f-1))
        vol = 0x7f;
    btif_avrcp_ct_set_absolute_volume(channel, vol);
}

static void app_pts_avrcp_send_thumbnail_cmd(const char* param, uint32_t param_len)
{
    btif_avrcp_send_obex_get_link_thumbnail(app_bt_get_pts_address());
}

static void app_pts_avrcp_get_cover_art_att(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }

    btif_avrcp_ct_get_media_Info(channel, BTIF_AVRCP_ENABLE_MEDIA_ATTR_COVER_ART);
}

static void app_pts_avrcp_connect_obex_channel(const char* param, uint32_t param_len)
{
    btif_avrcp_connect_obex_channel(app_bt_get_pts_address());
}

static void app_pts_avrcp_connect_browsing_channel(const char* param, uint32_t param_len)
{
    btif_avrcp_connect_browsing_channel(app_bt_get_pts_address());
}

static void app_pts_avrcp_send_folder_cmd(const char* param, uint32_t param_len)
{
    bt_avrcp_get_folder_items_t folder_item = {0};
    folder_item.scope = 0;
    folder_item.start_item = 0x00000000;
    folder_item.end_item = 0x00000006;
    folder_item.mediaMask = 0x83;

    btif_avrcp_ct_get_folder_items(app_bt_get_pts_address(), &folder_item);
}

static void app_pts_avrcp_get_play_status(const char* param, uint32_t param_len)
{
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    if (!channel)
    {
        return;
    }
    btif_avrcp_ct_get_play_status(channel);
}

static app_bt_host_cmd_table_t app_avrcp_test_cmd_table[] =
{
    {"ar_connect",              app_pts_avrcp_connect_test},
    {"ar_disconnect",           app_pts_avrcp_disconnect},
    {"ar_panel_play",           app_pts_avrcp_panel_play},
    {"ar_panel_pause",          app_pts_avrcp_panel_pause},
    {"ar_panel_stop",           app_pts_avrcp_panel_stop},
    {"ar_panel_forward",        app_pts_avrcp_panel_forward},
    {"ar_panel_backward",       app_pts_avrcp_panel_backward},
    {"ar_volume_up",            app_pts_avrcp_volume_up},
    {"ar_volume_down",          app_pts_avrcp_volume_down},
    {"ar_num_buttom",           app_pts_avrcp_set_num},
    {"ar_volume_notify",        app_pts_avrcp_volume_notify},
    {"ar_volume_change",        app_pts_avrcp_volume_change},
    {"ar_track_change",         app_pts_avrcp_track_change},
    {"ar_track_notify",         app_pts_avrcp_track_notify},
    {"ar_set_absolute_volume",  app_pts_avrcp_set_absolute_volume},
    {"ar_send_thumbnail_cmd",   app_pts_avrcp_send_thumbnail_cmd},
    {"ar_get_cover_art_att",    app_pts_avrcp_get_cover_art_att},
    {"ar_obex_connect",         app_pts_avrcp_connect_obex_channel},
    {"ar_browsing_connect",     app_pts_avrcp_connect_browsing_channel},
    {"ar_send_folder_cmd",      app_pts_avrcp_send_folder_cmd},
    {"ar_get_play_status",      app_pts_avrcp_get_play_status},
};

static void app_pts_avrcp_process_cap_callback(const avrcp_callback_parms_t* params)
{
    avrcp_adv_rsp_parms_t* rsp = btif_get_avrcp_adv_rsp(params);
    uint8_t event_id = 0;
    btif_avrcp_channel_t *channel = app_pts_avrcp_get_channel();
    LOG_I("arpts: pro cap %d %04x", rsp->capability.type, rsp->capability.info.eventMask);
    if (!channel)
    {
        return;
    }
    if (rsp->capability.type == BTIF_AVRCP_CAPABILITY_EVENTS_SUPPORTED)
    {
        for (uint8_t i = 0; i < 16; i++)
        {
            if (rsp->capability.info.eventMask & 1 << i)
            {
                event_id = i + 1;
                switch (event_id)
                {
                    case BTIF_AVRCP_EID_VOLUME_CHANGED:
                        btif_avrcp_ct_register_volume_change_notification(channel, 0);
                        break;
                    case BTIF_AVRCP_EID_MEDIA_STATUS_CHANGED:
                        btif_avrcp_ct_register_media_status_notification(channel, 0);
                        break;
                    case BTIF_AVRCP_EID_PLAY_POS_CHANGED:
                        btif_avrcp_ct_register_play_pos_notification(channel, 1);
                        break;
                    default:
                        break;
                }
            }
        }
    }
}

static void app_pts_avrcp_handle_status_cmd(bt_bdaddr_t* peer_addr, uint8_t event, uint8 label,
                                    const uint8_t* op_data, uint16_t op_data_len)
{
    uint8_t pdu_id = op_data[3];
    btif_avrcp_channel_t *channel = btif_get_avrcp_channel_by_addr((uint8_t *)peer_addr->address);
    avrcp_gen_adv_rsp_params_t send_rsp = {0};
    LOG_I("arpts: hdl status cmd %02x %d", pdu_id, event);
    if (!channel)
    {
        return;
    }
    switch (pdu_id)
    {
        case BTIF_AVRCP_OP_GET_CAPABILITIES: 
        {
            if(event == BTIF_AVRCP_CAPABILITY_COMPANY_ID)
            {
                btif_avrcp_tg_send_capability_company_id_rsp(channel, label);
            }
            else if (event == BTIF_AVRCP_CAPABILITY_EVENTS_SUPPORTED)
            {
            }
            else
            {
                btif_avrcp_tg_send_error_rsp_for_specific_avc_commands(channel, label, BTIF_AVRCP_OP_GET_CAPABILITIES, BTIF_AVRCP_ERR_INVALID_PARM);
            }
            break;
        }
        case BTIF_AVRCP_OP_GET_MEDIA_INFO:
        {
            char art_hdl[] = {"1234567"};
            uint8_t attr_id[] = {0, 0, 0, 8};
            uint8_t *tmp_attr_value = NULL;
            send_rsp.is_browsing = false;
            send_rsp.trans_id = label;
            send_rsp.op = pdu_id;
            send_rsp.buf = btif_avrcp_get_rsp_buf(ar_malloc, ar_free, 16);
            send_rsp.buf[0] = 0x01; // one elem
            tmp_attr_value = attr_id;
            AR_STREAM_TO_ARRAY(tmp_attr_value, &send_rsp.buf[1], 4);
            send_rsp.buf[5] = 0x00;
            send_rsp.buf[6] = 0x6a;
            send_rsp.buf[7] = 0x00;
            send_rsp.buf[8] = 0x07;
            tmp_attr_value = (uint8_t*)art_hdl;
            AR_STREAM_TO_ARRAY(tmp_attr_value, &send_rsp.buf[9], 7);
            btif_avrcp_tg_send_general_adv_rsp(channel, &send_rsp);
            break;
        }
        case BTIF_AVRCP_OP_GET_PLAY_STATUS:
        {
            btif_avrcp_send_play_status_rsp(channel, 0, 0 ,0);
            break;
        }
        default:
            break;
    }
}

static void app_pts_avrcp_handle_control_cmd(bt_bdaddr_t* peer_addr, uint8 label,
                                     const uint8_t* op_data, uint16_t op_data_len)
{
    if (op_data == NULL)
    {
        LOG_E("op_data is NULL.");
        return;
    }

    if (peer_addr == NULL) {
        LOG_E("peer_addr is NULL.");
        return;
    }

    btif_avrcp_channel_t *channel = btif_get_avrcp_channel_by_addr(peer_addr->address);
    avrcp_gen_adv_rsp_params_t send_rsp = {0};
    POSSIBLY_UNUSED const uint8_t *start = op_data;
    POSSIBLY_UNUSED uint32_t company_id = op_data[2] | op_data[1] << 8 | op_data[0] << 16;
    POSSIBLY_UNUSED uint16_t params_len = op_data[5] << 8 | op_data[6];
    POSSIBLY_UNUSED uint8_t pdu_id = op_data[3];

    LOG_I("arpts: handle con cmd:%d", pdu_id);
    switch (pdu_id)
    {
        case 0xff:
        {
            btif_avrcp_tg_send_error_rsp_for_specific_avc_commands(channel, label, 0xff, BTIF_AVRCP_ERR_INVALID_CMD);
        }
        break;
        case BTIF_AVRCP_OP_SET_ABSOLUTE_VOLUME:
        {
            uint8_t vol = 0;
            if (params_len == 0)
            {
                btif_avrcp_tg_send_error_rsp_for_specific_avc_commands(channel, label, pdu_id, BTIF_AVRCP_ERR_PARM_CONTENT_ERR);
                return ;
            }
            vol = op_data[7] & 0x7f;
            btif_avrcp_tg_send_absolute_volume_rsp(channel, vol, label);
        }
        break;
        case BTIF_AVRCP_OP_SET_ADDRESSED_PLAYER:
        {
            send_rsp.is_browsing = false;
            send_rsp.trans_id = label;
            send_rsp.op = pdu_id;
            send_rsp.buf = btif_avrcp_get_rsp_buf(ar_malloc, ar_free, 1);
            send_rsp.buf[0] = 0x11;
            if ((op_data[7] << 8 | op_data[8]) == 0xffff)
            {
                send_rsp.res_type = BTIF_AVCTP_RESPONSE_REJECTED;
                send_rsp.buf[0] = 0x11;
            }
            else
            {
                send_rsp.res_type = BTIF_AVCTP_RESPONSE_ACCEPTED;
                send_rsp.buf[0] = 0x16;
            }
            btif_avrcp_tg_send_general_adv_rsp(channel, &send_rsp);
            break;
        }
        break;
        default:
        break;
    }
}

static void app_pts_avrcp_handle_browsing_cmd(bt_bdaddr_t* peer_addr, btif_avrcp_callback_parms_t *params)
{
    if (peer_addr == NULL || params == NULL)
    {
        LOG_E("Invalid params!");
        return;
    }

    avrcp_adv_rsp_parms_t* adv_rsp = btif_get_avrcp_adv_rsp((avrcp_callback_parms_t*)params);
    avrcp_gen_adv_rsp_params_t send_rsp = {0};
    if (adv_rsp == NULL)
    {
        LOG_E("remote response is NULL");
        return;
    }

    uint8_t* br_data = adv_rsp->borwsing_info.buffer;
    uint16_t br_len = adv_rsp->borwsing_info.buffer_len;
    uint8_t label = adv_rsp->borwsing_info.cmd_trans_id;
    uint8_t pdu_id = 0;
    POSSIBLY_UNUSED uint16_t data_len = 0;

    if (br_data == NULL || br_len == 0)
    {
        LOG_E("Invalid browsing data!");
        return;
    }
    btif_avrcp_channel_t *channel = btif_get_avrcp_channel_by_addr(peer_addr->address);
    pdu_id = br_data[0];
    LOG_I("arpts: brw pdu %x", pdu_id);
    switch (pdu_id)
    {
    case 0xff:
        {
            send_rsp.is_browsing = true;
            send_rsp.trans_id = label;
            send_rsp.op = BTIF_AVRCP_OP_GENERAL_REJECT;
            send_rsp.buf = btif_avrcp_get_rsp_buf(ar_malloc, ar_free, 1);
            send_rsp.buf[0] = BTIF_AVRCP_ERR_INVALID_CMD;
            btif_avrcp_tg_send_general_adv_rsp(channel, &send_rsp);
        }
        break;
    case BTIF_AVRCP_OP_GET_FOLDER_ITEMS:
        {
            uint8_t fl_item[] = {0x04, 0x00, 0x00, 0x00, 0x01,
                0x01, 0x00 ,0x1d ,0x00,
                0x01, 0x03 ,0x00 ,0x00,
                0x00,0x01,0x00,0xff,0xff,
                0xff,0xff,0xff,0xff,0xff,
                0x7f,0x1f,0x00,0x00,0x00,0x00,
                0x00,0x00,0x00,0x00,0x6a,0x00,0x01,
                0x42,0xe8,0x82};
            uint8_t *fl_item_ptr = fl_item;
            send_rsp.is_browsing = true;
            send_rsp.trans_id = label;
            send_rsp.op = BTIF_AVRCP_OP_GET_FOLDER_ITEMS;
            send_rsp.buf = btif_avrcp_get_rsp_buf(ar_malloc, ar_free, 37);
            AR_STREAM_TO_ARRAY(fl_item_ptr, &send_rsp.buf[0], 37);
            btif_avrcp_tg_send_general_adv_rsp(channel, &send_rsp);
        }
        break;
    case BTIF_AVRCP_OP_GET_TOTAL_ITEM:
        {
            uint8_t total_item[] = {0x04, 0x10, 0x56, 0x00, 0x00, 0x00, 0x01};
            uint8_t *total_item_ptr = total_item;
            send_rsp.is_browsing = true;
            send_rsp.trans_id = label;
            send_rsp.op = BTIF_AVRCP_OP_GET_TOTAL_ITEM;
            send_rsp.buf = btif_avrcp_get_rsp_buf(ar_malloc, ar_free, 7);
            AR_STREAM_TO_ARRAY(total_item_ptr, &send_rsp.buf[0], 7);
            btif_avrcp_tg_send_general_adv_rsp(channel, &send_rsp);
        }
        break;
    default:
        break;
    }
}

static void app_pts_avrcp_handle_notify_cmd(bt_bdaddr_t* peer_addr, uint8 label,
                                    const uint8_t* op_data, uint16_t op_data_len)
{
    uint8_t event_id = op_data[7];
    btif_avrcp_channel_t *channel = btif_get_avrcp_channel_by_addr((uint8_t *)peer_addr->address);
    if (channel == NULL)
    {
        return ;
    }
    LOG_I("arpts: hdl nfy %0x", event_id);
    if (event_id == BTIF_AVRCP_EID_VOLUME_CHANGED){
        btif_avrcp_tg_send_volume_change_interim_rsp(channel, 0);
    }
    else if (event_id == BTIF_AVRCP_EID_BATT_STATUS_CHANGED)
    {
        btif_avrcp_tg_send_battery_change_interim_rsp(channel, 0x00, label);
    }
    else if (event_id == BTIF_AVRCP_EID_TRACK_CHANGED)
    {
        ar_track_change_lable = label;
    }
    else if(event_id == 0xff)
    {
       btif_avrcp_tg_send_error_rsp_for_specific_avc_commands(channel, label, BTIF_AVRCP_OP_REGISTER_NOTIFY, BTIF_AVRCP_ERR_INVALID_PARM);
    }
}

static void app_pts_avrcp_callback(uint8_t device_id, btif_avrcp_channel_t* btif_avrcp, const avrcp_callback_parms_t* params)
{
    btif_avctp_event_t event = btif_avrcp_get_callback_event(params);
    btif_avrcp_callback_parms_t *param  = (btif_avrcp_callback_parms_t *)params;
    bt_bdaddr_t peer_addr = {0};
    memcpy(peer_addr.address, param->remote.address, BT_ADDRESS_LEN);
    LOG_I("arpts: cb %d", event);
    switch (event)
    {
        case BTIF_AVRCP_EVENT_CONNECT_IND:
            // peer initiate connection
            LOG_D("peer initiate avrcp connection");
            break;
        case BTIF_AVRCP_EVENT_CONNECT:
            btif_avrcp_ct_get_capabilities(btif_avrcp, BTIF_AVRCP_CAPABILITY_EVENTS_SUPPORTED);
            break;
        case BTIF_AVRCP_EVENT_ADV_RESPONSE:
        case BTIF_AVRCP_EVENT_ADV_NOTIFY:
        {
            btif_avrcp_operation_t op_pdu = btif_get_avrcp_cb_channel_advOp(params);
            LOG_I("arpts: nfy/rsp %d", op_pdu);
            switch (op_pdu)
            {
                case BTIF_AVRCP_OP_GET_CAPABILITIES:
                {
                    app_pts_avrcp_process_cap_callback(params);
                }
                    break;
                default:
                    break;
            }
            break;
        }
        case BTIF_AVRCP_EVENT_COMMAND:
        {
            avctp_cmd_frame_t* cmd_frame = btif_get_avrcp_cmd_frame(params);
            LOG_I("arpts: ec %d", cmd_frame->ctype);
            switch (cmd_frame->ctype)
            {
                case BTIF_AVCTP_CTYPE_STATUS:
                {
                    uint8_t event_id = cmd_frame->operands[7];
                    app_pts_avrcp_handle_status_cmd(&peer_addr, event_id, cmd_frame->transId,
                                            cmd_frame->operands, cmd_frame->operandLen);
                }
                break;
                case BTIF_AVCTP_CTYPE_CONTROL:
                {
                    app_pts_avrcp_handle_control_cmd(&peer_addr, cmd_frame->transId,
                                     cmd_frame->operands, cmd_frame->operandLen);
                }
                break;
                case BTIF_AVCTP_CTYPE_NOTIFY:
                {
                    app_pts_avrcp_handle_notify_cmd(&peer_addr, cmd_frame->transId,
                                     cmd_frame->operands, cmd_frame->operandLen);
                }
                break;
            }
            break;
        }
        case BTIF_AVRCP_EVENT_BROWSE_CMD:
        {
            app_pts_avrcp_handle_browsing_cmd(&peer_addr, param);
        }
        break;
        case BTIF_AVRCP_EVENT_PANEL_CNF:
        {

        }
        break;
        default:
            break;
    }
}

void app_pts_avrcp_stack_init(void)
{
    btif_avrcp_set_tg_callback(app_pts_avrcp_callback);
    btif_avrcp_set_ct_callback(app_pts_avrcp_callback);
}

#endif /* BQB_PROFILE_TEST && BT_AVRCP_TEST_SUPPORT */

void app_pts_avrcp_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST) && defined(BT_AVRCP_SUPPORT)
    app_bt_host_add_cmd_table(sizeof(app_avrcp_test_cmd_table)/sizeof(app_avrcp_test_cmd_table[0]),
        app_avrcp_test_cmd_table);
#endif /* BT_AVRCP_SUPPORT */
}
