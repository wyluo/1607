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

#if defined(BQB_PROFILE_TEST) && defined(BT_A2DP_SUPPORT)
#include "a2dp_api.h"
#include "bt_if.h"
#include "a2dp_i.h"

static void* stream_id = NULL;
static a2dp_stream_t *cur_stream = NULL;
static uint8_t sbc_packet[] = {0x80, 0x65, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00,
    0x01,
    0xad, 0x00, 0x00, 0x3a, 0xda};

static btif_a2dp_stream_t *app_pts_a2dp_get_stream(void)
{
    uint8_t device_id = btif_me_get_device_id_from_addr((bt_bdaddr_t *)app_bt_get_pts_address());
    return btif_a2dp_get_stream(device_id);
}

static void app_pts_a2dp_create_av_channel_test(const char* param, uint32_t param_len)
{
    enum A2DP_ROLE role = A2DP_ROLE_SNK;
    if (param != NULL && param_len != 0)
    {
        role = param[0] - '0' != 0 ? A2DP_ROLE_SRC : A2DP_ROLE_SNK;
    }
    btif_a2dp_open_stream(NULL, app_bt_get_pts_address(), role);
}

static void app_pts_a2dp_disc_channel_test(const char* param, uint32_t param_len)
{
    btif_a2dp_stream_t *p_a2dp_stream =app_pts_a2dp_get_stream();
    if (!p_a2dp_stream)
    {
        return;
    }
    btif_a2dp_close_stream(p_a2dp_stream->a2dp_stream);
}

static void app_pts_a2dp_disable_aac_codec_test(const char* param, uint32_t param_len)
{
    btif_a2dp_disable_aac_codec(true);
}

static void app_pts_a2dp_disable_vendor__codec_test(const char* param, uint32_t param_len)
{
    btif_a2dp_disable_vendor_codec(true);
}

static void app_pts_a2dp_create_media_channel_test(const char* param, uint32_t param_len)
{
    uint8_t device_id = btif_me_get_device_id_from_addr((bt_bdaddr_t *)app_bt_get_pts_address());
    stream_id = btif_avdtp_create_media_channel(device_id);
}

static void app_pts_a2dp_close_channel_test(const char* param, uint32_t param_len)
{
    btif_avdtp_send_cmd(stream_id, AVDTP_CLOSE, NULL, 0);
}

static void app_pts_a2dp_send_discover_test(const char* param, uint32_t param_len)
{
    btif_avdtp_send_cmd(stream_id, AVDTP_DISCOVER, NULL, 0);
}

static void app_pts_a2dp_send_getcap_test(const char* param, uint32_t param_len)
{
    btif_avdtp_send_cmd(stream_id, AVDTP_GET_CAPABILITIES, NULL, 0);
}

static void app_pts_a2dp_send_setconf_test(const char* param, uint32_t param_len)
{
    uint8_t conf_data_flag[10] = {0x01,0x00,0x07,0x06,0x00,0x00,0x11,0x15,0x02,0x35};

    btif_avdtp_send_cmd(stream_id, AVDTP_SET_CONFIGURATION, conf_data_flag, 10);
}

static void app_pts_a2dp_send_getconf_test(const char* param, uint32_t param_len)
{
    btif_avdtp_send_cmd(stream_id, AVDTP_GET_CONFIGURATION, NULL, 0);
}

static void app_pts_a2dp_send_reconf_test(const char* param, uint32_t param_len)
{
    uint8_t reconf_data_flag[8] = {0x07,0x06,0x00,0x00,0x33,0x37,0x02,0x35};
    btif_avdtp_send_cmd(stream_id, AVDTP_RECONFIGURE, reconf_data_flag, 8);
}

static void app_pts_a2dp_send_open_test(const char* param, uint32_t param_len)
{
    btif_avdtp_send_cmd(stream_id, AVDTP_OPEN, NULL, 0);
}

static void app_pts_a2dp_send_abort_test(const char* param, uint32_t param_len)
{
    btif_avdtp_send_cmd(stream_id, AVDTP_ABORT, NULL, 0);
}

static void app_pts_a2dp_send_delay_test(const char* param, uint32_t param_len)
{
    uint8_t device_id = btif_me_get_device_id_from_addr((bt_bdaddr_t *)app_bt_get_pts_address());
    btif_a2dp_set_sink_delay(device_id, 10);
}

static void app_pts_a2dp_send_getallcap_test(const char* param, uint32_t param_len)
{
    btif_avdtp_send_cmd(stream_id, AVDTP_GET_ALL_CAPABILITIES, NULL, 0);
}

static void app_pts_a2dp_send_start_test(const char* param, uint32_t param_len)
{
    btif_avdtp_send_cmd(stream_id, AVDTP_START, NULL, 0);
}

static void app_pts_a2dp_send_suspend_test(const char* param, uint32_t param_len)
{
    btif_avdtp_send_cmd(stream_id, AVDTP_SUSPEND, NULL, 0);
}

static void app_pts_a2dp_send_security_control_test(const char* param, uint32_t param_len)
{
    uint8_t cp_data = 0x02;
    btif_avdtp_send_cmd(stream_id, AVDTP_RECONFIGURE, &cp_data, 1);
}

static void app_pts_a2dp_send_sbc_test(const char* param, uint32_t param_len)
{
    btif_a2dp_stream_send_general_packet(cur_stream, sbc_packet, sizeof(sbc_packet), NULL);
}

static void app_pts_a2dp_callback(uint8_t device_id, a2dp_stream_t *stream, const a2dp_callback_parms_t *info)
{
    btif_a2dp_callback_parms_t *params  = (btif_a2dp_callback_parms_t *)info;

    if (params->event != BTIF_A2DP_EVENT_STREAM_DATA_IND)
    {
        LOG_I("address[%d]: event[%d], status: %u",
              device_id, params->event, params->status);
    }

    switch(params->event)
    {
        case BTIF_A2DP_EVENT_STREAM_DATA_IND: // Avoid frequent logging
        {
            break;
        }
        case BTIF_A2DP_REMOTE_NOT_SUPPORT:
        {
            break;
        }

        case BTIF_A2DP_EVENT_AVDTP_DISCONNECT:
        {
            cur_stream = NULL;
            break;
        }

        case BTIF_A2DP_EVENT_AVDTP_CONNECT:
        {
            cur_stream = stream;
            break;
        }
        case BTIF_A2DP_EVENT_STREAM_OPEN:
        {
            cur_stream = stream;
            break;
        }
        case BTIF_A2DP_EVENT_STREAM_STARTED:
        {
            break;
        }
        case BTIF_A2DP_EVENT_STREAM_SUSPENDED:
        {
            break;
        }
        case BTIF_A2DP_EVENT_STREAM_CLOSED:
        {
            break;
        }
        case BTIF_A2DP_EVENT_CODEC_INFO:
        {
            break;
        }
        case BTIF_A2DP_EVENT_STREAM_PACKET_SENT:
        {
            break;
        }
        default:
        {
            LOG_D("Unsupported event: [%d]", params->event);
            break;
        }
    }
}

void app_pts_a2dp_stack_init(void)
{
    btif_a2dp_init(app_pts_a2dp_callback);
}

static app_bt_host_cmd_table_t app_a2dp_test_cmd_table[] =
{
    {"av_create_channel",       app_pts_a2dp_create_av_channel_test},
    {"av_disc_channel",         app_pts_a2dp_disc_channel_test},
    {"av_de_aac_codec",         app_pts_a2dp_disable_aac_codec_test},
    {"av_de_vnd_codec",         app_pts_a2dp_disable_vendor__codec_test},
    {"av_create_media_channel", app_pts_a2dp_create_media_channel_test},
    {"av_close_channel",        app_pts_a2dp_close_channel_test},
    {"av_send_getconf",         app_pts_a2dp_send_getconf_test},
    {"av_send_reconf",          app_pts_a2dp_send_reconf_test},
    {"av_send_open",            app_pts_a2dp_send_open_test},
    {"av_send_start",           app_pts_a2dp_send_start_test},
    {"av_send_discover",        app_pts_a2dp_send_discover_test},
    {"av_send_getcap",          app_pts_a2dp_send_getcap_test},
    {"av_send_setconf",         app_pts_a2dp_send_setconf_test},
    {"av_send_delay",           app_pts_a2dp_send_delay_test},
    {"av_send_getallcap",       app_pts_a2dp_send_getallcap_test},
    {"av_send_suspend",         app_pts_a2dp_send_suspend_test},
    {"av_send_abort",           app_pts_a2dp_send_abort_test},
    {"av_send_security_control", app_pts_a2dp_send_security_control_test},
    {"av_send_sbc",             app_pts_a2dp_send_sbc_test},
};

#endif /* BQB_PROFILE_TEST && BT_A2DP_SUPPORT */

void app_pts_a2dp_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST) && defined(BT_A2DP_SUPPORT)
    app_bt_host_add_cmd_table(sizeof(app_a2dp_test_cmd_table)/sizeof(app_a2dp_test_cmd_table[0]),
        app_a2dp_test_cmd_table);
#endif /* BT_A2DP_SUPPORT */
}
