#include "adapter_service.h"
#include "btapp.h"
#include "app_bt.h"
#include "app_a2dp.h"
#include "besbt.h"
#ifdef BT_A2DP_SRC_ROLE
#include "bt_source.h"
#include "app_a2dp_source.h"
#endif
#ifdef BT_SVC_MODULE_IBRT_ENABLED
#include "app_ibrt_keyboard.h"
#include "bts_bt_if.h"
#endif
#include "bts_a2dp_api.h"
#include "bthost_logger.h"

bt_a2dp_codec_type_t upgrade_codec_type(uint8_t raw_codec_type, uint8_t raw_a2dp_non_type)
{
    bt_a2dp_codec_type_t ret = BT_A2DP_CODEC_NONE;

    if (raw_codec_type == BT_A2DP_CODEC_TYPE_SBC)
    {
        ret = BT_A2DP_CODEC_SBC;
    }
    else if (raw_codec_type == BT_A2DP_CODEC_TYPE_MPEG2_4_AAC)
    {
        ret = BT_A2DP_CODEC_AAC;
    }
    else if (raw_codec_type == BT_A2DP_CODEC_TYPE_NON_A2DP)
    {
        if (raw_a2dp_non_type == BT_A2DP_CODEC_NONE_TYPE_LHDC)
        {
            ret = BT_A2DP_CODEC_LHDC;
        }
        else if (raw_a2dp_non_type == BT_A2DP_CODEC_NONE_TYPE_LHDCV5)
        {
            ret = BT_A2DP_CODEC_LHDCV5;
        }
        else if (raw_a2dp_non_type == BT_A2DP_CODEC_NONE_TYPE_LDAC)
        {
            ret = BT_A2DP_CODEC_LDAC;
        }
        else if (raw_a2dp_non_type == BT_A2DP_CODEC_NONE_TYPE_SCALABLE)
        {
            ret = BT_A2DP_CODEC_SCALABLE;
        }
        else if (raw_a2dp_non_type == BT_A2DP_CODEC_NONE_TYPE_LC3)
        {
            ret = BT_A2DP_CODEC_LC3;
        }
        else if (raw_a2dp_non_type == BT_A2DP_CODEC_NONE_TYPE_L2HC)
        {
            ret = BT_A2DP_CODEC_L2HC;
        }
        else if (raw_a2dp_non_type == BT_A2DP_CODEC_NONE_TYPE_MIHC)
        {
            ret = BT_A2DP_CODEC_MIHC;
        }
    }

    return ret;
}

/**
 ****************************************************************************************
 *       _    ____  ____  ____       ____ ___ _   _ _  __
 *      / \  |___ \|  _ \|  _ \     / ___|_ _| \ | | |/ /
 *     / _ \   __) | | | | |_) |    \___ \| ||  \| | ' /
 *    / ___ \ / __/| |_| |  __/      ___) | || |\  | . \
 *   /_/   \_\_____|____/|_|        |____/___|_| \_|_|\_\
 *
****************************************************************************************
 */

static bt_a2dp_sink_callbacks_t *a2dp_sink_cbs[BT_A2DP_SINK_CB_USER_MAX];

#define A2DP_SNK_CBACK(P_CBACK, ...)                                \
    do                                                              \
    {                                                               \
        for (uint8_t i = 0; i < BT_A2DP_SINK_CB_USER_MAX; i++)     \
        {                                                           \
            if (a2dp_sink_cbs[i] && a2dp_sink_cbs[i]->P_CBACK)      \
            {                                                       \
                a2dp_sink_cbs[i]->P_CBACK(__VA_ARGS__);             \
            }                                                       \
        }                                                           \
    } while(0)

static int a2dp_sink_event_callback(const bt_bdaddr_t *address, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    DEBUG_INFO(0, "%s event=%d", __func__, event);

#ifdef BT_A2DP_SUPPORT
    switch (event)
    {
        case BT_EVENT_A2DP_OPENED:
        {
            bt_a2dp_opened_param_t *opened = param.av.opened;
            A2DP_SNK_CBACK(connection_state_cb, address, BT_A2DP_CONN_STATE_CONNECTED, opened->error_code);
        } break;
        case BT_EVENT_A2DP_CLOSED:
        {
            bt_a2dp_closed_param_t *closed = param.av.closed;
            A2DP_SNK_CBACK(connection_state_cb, address, BT_A2DP_CONN_STATE_DISCONNECTED, closed->error_code);
        } break;
        case BT_EVENT_A2DP_STREAM_START:
        {
            bt_a2dp_stream_start_param_t *stream_start = param.av.stream_start;
            bt_a2dp_audio_config_t bts_audio_cfg;
            bts_a2dp_sink_get_audio_config(address, &bts_audio_cfg);
            A2DP_SNK_CBACK(audio_config_cb, address, &bts_audio_cfg);

            A2DP_SNK_CBACK(audio_state_cb, address, BT_A2DP_AUDIO_STATE_STARTED, stream_start->error_code);
        } break;
        case BT_EVENT_A2DP_STREAM_RECONFIG:
        {
            bt_a2dp_audio_config_t bts_audio_cfg;
            bts_a2dp_sink_get_audio_config(address, &bts_audio_cfg);
            A2DP_SNK_CBACK(audio_config_cb, address, &bts_audio_cfg);
        } break;
        case BT_EVENT_A2DP_STREAM_SUSPEND:
        {
            bt_a2dp_stream_suspend_param_t *stream_suspend = param.av.stream_suspend;
            A2DP_SNK_CBACK(audio_state_cb, address, BT_A2DP_AUDIO_STATE_SUSPEND, stream_suspend->error_code);
        } break;
        case BT_EVENT_A2DP_STREAM_CLOSE:
        {
            bt_a2dp_stream_close_param_t *stream_close = param.av.stream_close;
            A2DP_SNK_CBACK(audio_state_cb, address, BT_A2DP_AUDIO_STATE_CLOSED, stream_close->error_code);
        } break;
        case BT_EVENT_A2DP_STREAM_DATA_IND:
            break;
        case BT_EVENT_A2DP_CUSTOM_CMD_REQ:
        {
            bt_a2dp_custom_cmd_req_param_t *req = param.av.custom_cmd_req;
            A2DP_SNK_CBACK(cmd_req_cb, address, (bt_a2dp_unknown_cmd_t*)req);
        }
            break;
        case BT_EVENT_A2DP_CUSTOM_CMD_RSP:
        {
            bt_a2dp_custom_cmd_rsp_param_t *rsp = param.av.custom_cmd_rsp;
            A2DP_SNK_CBACK(cmd_rsp_cb, address, (bt_a2dp_unknown_rsp_t*)rsp);
        }
            break;
        case BT_EVENT_A2DP_CODEC_INFO:
        {
            POSSIBLY_UNUSED bt_a2dp_stream_reconfig_param_t *stream_reconfig = param.av.stream_reconfig;
            bt_a2dp_audio_config_t bts_audio_cfg;
            bts_a2dp_sink_get_audio_config(address, &bts_audio_cfg);
            if (stream_reconfig != NULL && stream_reconfig->codec_info != NULL)
            {
                bts_audio_cfg.codec = bts_a2dp_get_codec_type((uint8_t *)stream_reconfig);
                if (stream_reconfig->codec_info_len > 3 && BT_A2DP_CODEC_TYPE_SBC == stream_reconfig->codec_type) // only for sbc
                {
                    bts_audio_cfg.specific_params.sbc.bitpool = stream_reconfig->codec_info[3];
                    DEBUG_INFO(0, "%s: codec type:%d bit pool=%d", __func__, bts_audio_cfg.codec, bts_audio_cfg.specific_params.sbc.bitpool);
                }
                else
                {
                    DEBUG_INFO(0, "%s: codec type:%d", __func__, bts_audio_cfg.codec);
                }
            }
            A2DP_SNK_CBACK(audio_config_cb, address, &bts_audio_cfg);
        }
            break;
        default:
        {
            DEBUG_WARNING(0, "%s unknow event=%d", __func__, event);
        } break;
    }
#endif

    return 0;
}

void bts_a2dp_sink_register_callbacks(bt_a2dp_sink_callback_user_t user, bt_a2dp_sink_callbacks_t *callbacks)
{
    static bool sink_init = false;

    if (callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s invalid callbacks!", __func__);
        return;
    }

    if (user >= BT_A2DP_SINK_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    a2dp_sink_cbs[user] = callbacks;

    if (sink_init == false)
    {
        bt_add_event_callback(a2dp_sink_event_callback, BT_EVENT_MASK_A2DP_SNK_GROUP);
        sink_init = true;
    }
}

void bts_a2dp_sink_deregister_callbacks(bt_a2dp_sink_callback_user_t user)
{
    if (user >= BT_A2DP_SINK_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    a2dp_sink_cbs[user] = NULL;
}

void bts_a2dp_register_req_delay_rsp_callback(bt_a2dp_cmd_req_delay_rsp_cb req_delay_cb)
{
    btif_a2dp_register_req_delay_rsp_cb(req_delay_cb);
}

bts_status_t bts_a2dp_sink_connect(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SUPPORT
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        DEBUG_WARNING(0, "%s invalid addr!", __func__);
        return BTS_ST_FAILED;
    }
    bts_bt_if_profile_connect(curr_device->device_id, APP_IBRT_A2DP_PROFILE_ID, 0);
#else
    app_bt_reconnect_a2dp_profile(address, A2DP_ROLE_SNK);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_A2DP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_a2dp_sink_disconnect(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    bts_bt_if_profile_disconnect(curr_device->device_id, APP_IBRT_A2DP_PROFILE_ID);
#else
    app_bt_disconnect_a2dp_profile(curr_device->a2dp_connected_stream);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_A2DP_SUPPORT */
    return BTS_ST_FAILED;
}

bool bts_a2dp_sink_is_connected(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device && curr_device->a2dp_conn_flag == 1)
    {
        return true;
    }
#endif
    return false;
}

bool bts_a2dp_sink_is_initiator(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SUPPORT
    return btif_a2dp_is_profile_initiator(address);
#else
    return false;
#endif
}

bool bts_a2dp_sink_is_streaming(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return false;
    }
    return curr_device->a2dp_streamming;
#else
    return false;
#endif
}

bts_status_t bts_a2dp_sink_delay_report(const bt_bdaddr_t *address, uint16_t delay_ms)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    app_bt_call_func_in_bt_thread((uint32_t)curr_device->device_id, (uint32_t)delay_ms, 0, 0, \
                                  (uint32_t)btif_a2dp_set_sink_delay);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_a2dp_sink_control_local_codec(bt_a2dp_codec_type_t codec_type, bool enable)
{
#ifdef BT_A2DP_SUPPORT
    uint8_t stack_codec_type = BT_A2DP_CODEC_TYPE_INVALID;
    uint8_t stack_codec_nontype = BT_A2DP_CODEC_NONE_TYPE_INVALID;
    if(codec_type >= BT_A2DP_CODEC_TYPE_MAX)
    {
        DEBUG_INFO(0, "%s: codec_type is invalid(%x)", __func__, codec_type);
        return BTS_ST_FAILED;
    }

    switch(codec_type)
    {
        case BT_A2DP_CODEC_NONE:
            DEBUG_INFO(0, "%s: codec_type is none", __func__);
            break;
        case BT_A2DP_CODEC_SBC:
            app_bt_a2dp_disable_sbc_codec(!enable);
            break;
        case BT_A2DP_CODEC_AAC:
            app_bt_a2dp_disable_aac_codec(!enable);
            break;
        default: // to control vendor codec
            bts_a2dp_parse_codec_type_to_stack_codec_format(codec_type, &stack_codec_type, &stack_codec_nontype);
            app_bt_a2dp_updata_specific_vendor_codec_discoverable(enable, stack_codec_nontype);
            break;
    }
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_a2dp_sink_switch_codec(const bt_bdaddr_t *address, bt_a2dp_codec_type_t codec_type)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    uint8_t stack_codec_type = BT_A2DP_CODEC_TYPE_INVALID;
    uint8_t stack_codec_nontype = BT_A2DP_CODEC_NONE_TYPE_INVALID;

    if(codec_type >= BT_A2DP_CODEC_TYPE_MAX)
    {
        DEBUG_INFO(0, "%s: codec_type is invalid(%x)", __func__, codec_type);
        return BTS_ST_FAILED;
    }

    if (curr_device == NULL)
    {
        DEBUG_ERROR(0, "%s invalid address", __func__);
        return BTS_ST_FAILED;
    }

    switch (codec_type)
    {
        case BT_A2DP_CODEC_NONE:
        {
            DEBUG_INFO(0, "%s codec_type is none", __func__);
        } break;
        case BT_A2DP_CODEC_SBC:
        {
            app_bt_a2dp_reconfig_to_sbc(curr_device->a2dp_connected_stream);
        } break;
        case BT_A2DP_CODEC_AAC:
        {
            app_bt_a2dp_reconfig_to_aac(curr_device->a2dp_connected_stream);
        } break;
        default: // to swtich vendor codec
        {
            bts_a2dp_parse_codec_type_to_stack_codec_format(codec_type, &stack_codec_type, &stack_codec_nontype);
            app_bt_a2dp_reconfig_to_vendor_codec(curr_device->a2dp_connected_stream, stack_codec_type, stack_codec_nontype);
        } break;
    }

    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bool bts_a2dp_sink_remote_codec_support(const bt_bdaddr_t *address, bt_a2dp_codec_type_t codec)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);

    if (curr_device == NULL)
    {
        DEBUG_ERROR(0, "%s invalid address", __func__);
        return BTS_ST_FAILED;
    }

    if (codec == BT_A2DP_CODEC_SBC)
    {
        return true;
    }
    else if (codec == BT_A2DP_CODEC_AAC)
    {
        return app_bt_a2dp_is_remote_suport_aac(curr_device->device_id);
    }
    else if (codec == BT_A2DP_CODEC_LDAC)
    {
#ifdef A2DP_LDAC_ON
        return app_bt_a2dp_is_remote_suport_ldac(curr_device->device_id);
#endif
    }

    DEBUG_WARNING(0, "%s unknown codec", __func__);
#endif
    return false;
}

int bts_a2dp_get_local_sep_info(uint8_t index, bt_a2dp_local_sep_info_t *sep_info)
{
    if (!sep_info)
    {
        return -1;
    }
#ifdef BT_A2DP_SUPPORT
    return app_a2dp_get_codec_set_info_by_index(index, sep_info);
#else
    return -1;
#endif
}

int bts_a2dp_get_config_codec_info(const bt_bdaddr_t *address, bt_a2dp_codec_info_t *codec_info)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    bt_a2dp_audio_config_t a2dp_audio_config;
    btif_avdtp_codec_t *codec = NULL;

    if (curr_device == NULL)
    {
        DEBUG_ERROR(0, "%s invalid address", __func__);
        return -1;
    }

    if (codec_info == NULL)
    {
        DEBUG_ERROR(0, "%s invalid config", __func__);
        return -1;
    }

    if (!bts_a2dp_sink_is_connected(address))
    {
        DEBUG_ERROR(0, "%s The A2DP profile is not connected.", __func__);
        return -1;
    }

    if (bts_a2dp_sink_get_audio_config(address, &a2dp_audio_config) == BTS_ST_SUCCESS)
    {
        codec_info->codec = a2dp_audio_config.codec;
        codec_info->sample_rate = a2dp_audio_config.sample_rate;
        codec_info->frame_duration = a2dp_audio_config.frame_duration;
        codec_info->bits_per_sample = a2dp_audio_config.bits_per_sample;
        codec_info->channel_mode = a2dp_audio_config.channel_mode;
    }
    else
    {
        return -1;
    }

    codec = btif_a2dp_get_stream_codec(curr_device->a2dp_connected_stream);
    if (codec)
    {
        codec_info->elements = (uint8_t *)&(codec->elements);
        codec_info->elem_len = codec->elemLen;
        return 0;
    }
    else
    {
        return -1;
    }
#else
    return -1;
#endif
}

bts_status_t bts_a2dp_sink_get_audio_config(const bt_bdaddr_t *address, bt_a2dp_audio_config_t *config)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);

    if (curr_device == NULL)
    {
        DEBUG_ERROR(0, "%s invalid address", __func__);
        return BTS_ST_FAILED;
    }

    if (config == NULL)
    {
        DEBUG_ERROR(0, "%s invalid config", __func__);
        return BTS_ST_FAILED;
    }

    memset(config, 0, sizeof(bt_a2dp_audio_config_t));

    config->codec = upgrade_codec_type(curr_device->codec_type, curr_device->a2dp_non_type);

    if (curr_device->sample_rate == A2D_SBC_IE_SAMP_FREQ_44)
    {
        config->sample_rate = BT_A2DP_SAMPLE_RATE_44100;
    }
    else if (curr_device->sample_rate == A2D_SBC_IE_SAMP_FREQ_48)
    {
        config->sample_rate = BT_A2DP_SAMPLE_RATE_48000;
    }
    else if (curr_device->sample_rate == A2D_SBC_IE_SAMP_FREQ_88D2)
    {
        config->sample_rate = BT_A2DP_SAMPLE_RATE_88200;
    }
    else if (curr_device->sample_rate == A2D_SBC_IE_SAMP_FREQ_96)
    {
        config->sample_rate = BT_A2DP_SAMPLE_RATE_96000;
    }
    else if (curr_device->sample_rate == A2D_SBC_IE_SAMP_FREQ_192)
    {
        config->sample_rate = BT_A2DP_SAMPLE_RATE_192000;
    }
    else
    {
        DEBUG_WARNING(0, "%s unknown sample rate %d", __func__, curr_device->sample_rate);
    }

    // a2dp_frame_dr uint: 1/10ms
    if (curr_device->a2dp_frame_dr == 25)
    {
        config->frame_duration = BT_A2DP_FRAME_DURATION_2D5ms;
    }
    else if (curr_device->a2dp_frame_dr == 50)
    {
        config->frame_duration = BT_A2DP_FRAME_DURATION_5ms;
    }
    else if (curr_device->a2dp_frame_dr == 75)
    {
        config->frame_duration = BT_A2DP_FRAME_DURATION_7D5ms;
    }
    else if (curr_device->a2dp_frame_dr == 100)
    {
        config->frame_duration = BT_A2DP_FRAME_DURATION_10ms;
    }
    else
    {
        DEBUG_WARNING(0, "%s unknown frame duration %d", __func__, curr_device->a2dp_frame_dr);
    }

    if (curr_device->sample_bit == 16)
    {
        config->bits_per_sample = BT_A2DP_BITS_PER_SAMPLE_16;
    }
    else if (curr_device->sample_bit == 24)
    {
        config->bits_per_sample = BT_A2DP_BITS_PER_SAMPLE_24;
    }
    else if (curr_device->sample_bit == 32)
    {
        config->bits_per_sample = BT_A2DP_BITS_PER_SAMPLE_32;
    }
    else
    {
        DEBUG_WARNING(0, "%s unknown bits per sample %d", __func__, curr_device->sample_bit);
    }

    if (curr_device->a2dp_channel_num == 1)
    {
        config->channel_mode = BT_A2DP_CHANNEL_MODE_MONO;
    }
    else if (curr_device->a2dp_channel_num == 2)
    {
        config->channel_mode = BT_A2DP_CHANNEL_MODE_STEREO;
    }
    else
    {
        DEBUG_WARNING(0, "%s unknown channel num %d", __func__, curr_device->a2dp_channel_num);
    }

    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

void bts_a2dp_sink_report_speaker_gain(void)
{
#ifdef BT_A2DP_SUPPORT
    btapp_a2dp_report_speak_gain();
#endif
}

void bts_a2dp_sink_set_local_volume(const bt_bdaddr_t *address, uint8_t local_volume)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return;
    }
    a2dp_volume_set_local_vol(curr_device->device_id, local_volume);
#endif
}

void bts_a2dp_sink_set_bt_volume(const bt_bdaddr_t *address, uint8_t bt_volume)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return;
    }
    a2dp_volume_set(curr_device->device_id, bt_volume);
#endif
}

uint8_t bts_a2dp_sink_get_local_volume(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return 0;
    }
    return a2dp_volume_local_get(curr_device->device_id);
#else
    return 0;
#endif
}

uint8_t bts_a2dp_sink_get_bt_volume(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return 0;
    }
    return a2dp_abs_volume_get(curr_device->device_id);
#else
    return 0;
#endif
}

bt_a2dp_codec_type_t bts_a2dp_get_codec_type(uint8_t *_stream_reconfig)
{
    bt_a2dp_stream_reconfig_param_t *stream_reconfig = (bt_a2dp_stream_reconfig_param_t*)_stream_reconfig;
    bt_a2dp_codec_type_t codec_type = BT_A2DP_CODEC_NONE;
    uint8_t non_codec_type = BT_A2DP_CODEC_NONE_TYPE_INVALID;
    switch(stream_reconfig->codec_type)
    {
        case BT_A2DP_CODEC_TYPE_SBC:
            codec_type = BT_A2DP_CODEC_SBC;
            break;
        case BT_A2DP_CODEC_TYPE_MPEG2_4_AAC:
            codec_type = BT_A2DP_CODEC_AAC;
            break;
        case BT_A2DP_CODEC_TYPE_NON_A2DP:
            non_codec_type = btif_a2dp_get_codec_non_type(stream_reconfig->codec_info);
            if(non_codec_type != BT_A2DP_CODEC_NONE_TYPE_INVALID)
            {
                // BT_A2DP_CODEC_NONE_TYPE_LHDC == 0x01 | BT_A2DP_CODEC_LHDC == 0x03
                // so, from NONE_TYPE_LHDC to LHDC, only need set offset: (0x03 - 0x01) = 0x02
                codec_type = (bt_a2dp_codec_type_t)(non_codec_type + 2);
            }
            else
            {
                DEBUG_INFO(0, "%s: stream non codec is invalid(%d)", __func__, non_codec_type);
            }
            break;
        default:
            DEBUG_INFO(0, "%s: stream codec is invalid(%d)", __func__, stream_reconfig->codec_type);
            break;
    }
    return codec_type;
}

void bts_a2dp_parse_codec_type_to_stack_codec_format(bt_a2dp_codec_type_t codec_type, uint8_t *codectype, uint8_t *nonetype)
{
    *codectype = BT_A2DP_CODEC_TYPE_INVALID;
    *nonetype  = BT_A2DP_CODEC_NONE_TYPE_INVALID;
    switch(codec_type)
    {
        case BT_A2DP_CODEC_NONE:
            DEBUG_INFO(0, "a2dp_parse_codec_type: codec_type is invalid(0)");
            break;
        case BT_A2DP_CODEC_SBC:
            *codectype = BT_A2DP_CODEC_TYPE_SBC;
            break;
        case BT_A2DP_CODEC_AAC:
            *codectype = BT_A2DP_CODEC_TYPE_MPEG2_4_AAC;
            break;
        default:
            *codectype = BT_A2DP_CODEC_TYPE_NON_A2DP;
            *nonetype  = ((uint8_t)codec_type - 2);
            break;
    }
    DEBUG_INFO(0, "a2dp_parse_codec_type: parse %d to (%d|%d)", codec_type, *codectype, *nonetype);
}

uint8_t bts_a2dp_sink_convert_bt_volume_to_local_volume(uint8_t bt_volume)
{
#ifdef BT_A2DP_SUPPORT
    return a2dp_convert_bt_vol_to_local_vol(bt_volume);
#else
    return 0;
#endif
}

uint8_t bts_a2dp_sink_convert_local_volume_to_bt_volume(uint8_t local_volume)
{
#ifdef BT_A2DP_SUPPORT
    return a2dp_convert_local_vol_to_bt_vol(local_volume);
#else
    return 0;
#endif
}

bool bts_a2dp_sink_remote_is_support_delay_report(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return false;
    }
    return btif_a2dp_is_stream_device_has_delay_reporting(curr_device->a2dp_connected_stream);
#else
    return false;
#endif
}

bts_status_t bts_a2dp_sink_accept_unknown_cmd(const bt_bdaddr_t *bd_addr, const bt_a2dp_unknown_cmd_t *cmd, bool accept)
{
    bt_status_t status;
    status = bt_a2dp_accept_unknown_cmd(bd_addr, (bt_a2dp_custom_cmd_req_param_t*)cmd, accept);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
    return BTS_ST_FAILED;
}

int bts_a2dp_codec_init(bt_a2dp_codec_type_t codec_type, uint8_t sep_priority, uint8_t *elements, uint8_t len)
{
#ifdef BT_A2DP_SUPPORT
    return app_a2dp_codec_init(codec_type, sep_priority, elements, len);
#else
    return -1;
#endif
}

/**
 ****************************************************************************************
 *       _    ____  ____  ____       ____   ___  _   _ ____   ____ _____
 *      / \  |___ \|  _ \|  _ \     / ___| / _ \| | | |  _ \ / ___| ____|
 *     / _ \   __) | | | | |_) |    \___ \| | | | | | | |_) | |   |  _|
 *    / ___ \ / __/| |_| |  __/      ___) | |_| | |_| |  _ <| |___| |___
 *   /_/   \_\_____|____/|_|        |____/ \___/ \___/|_| \_\\____|_____|
 *
 ****************************************************************************************
 */

static bt_a2dp_src_callbacks_t *a2dp_src_cbs[BT_A2DP_SRC_CB_USER_MAX];

#define A2DP_SRC_CBACK(P_CBACK, ...)                                \
    do                                                              \
    {                                                               \
        for (uint8_t i = 0; i < BT_A2DP_SRC_CB_USER_MAX; i++)   \
        {                                                           \
            if (a2dp_src_cbs[i] && a2dp_src_cbs[i]->P_CBACK)        \
            {                                                       \
                a2dp_src_cbs[i]->P_CBACK(__VA_ARGS__);              \
            }                                                       \
        }                                                           \
    } while(0)

static int a2dp_src_event_callback(const bt_bdaddr_t *address, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    DEBUG_INFO(0, "%s event=%d", __func__, event);

#ifdef BT_A2DP_SRC_ROLE
    switch (event)
    {
        case BT_EVENT_A2DP_SOURCE_OPENED:
        {
            bt_a2dp_opened_param_t *opened = param.av.opened;
            A2DP_SRC_CBACK(connection_state_cb, address, BT_A2DP_CONN_STATE_CONNECTED, opened->error_code);
        } break;
        case BT_EVENT_A2DP_SOURCE_CLOSED:
        {
            bt_a2dp_closed_param_t *closed = param.av.closed;
            A2DP_SRC_CBACK(connection_state_cb, address, BT_A2DP_CONN_STATE_DISCONNECTED, closed->error_code);
        } break;
        case BT_EVENT_A2DP_SOURCE_STREAM_START:
        {
            bt_a2dp_stream_start_param_t *stream_start = param.av.stream_start;
            A2DP_SRC_CBACK(audio_state_cb, address, BT_A2DP_AUDIO_STATE_STARTED, stream_start->error_code);
        } break;
        case BT_EVENT_A2DP_SOURCE_STREAM_RECONFIG:
        {
            POSSIBLY_UNUSED bt_a2dp_stream_reconfig_param_t *stream_reconfig = param.av.stream_reconfig;
            bt_a2dp_audio_config_t bts_audio_cfg;
            bts_a2dp_sink_get_audio_config(address, &bts_audio_cfg);
            A2DP_SRC_CBACK(audio_config_cb, address, &bts_audio_cfg);
        } break;
        case BT_EVENT_A2DP_SOURCE_STREAM_SUSPEND:
        {
            bt_a2dp_stream_suspend_param_t *stream_suspend = param.av.stream_suspend;
            A2DP_SRC_CBACK(audio_state_cb, address, BT_A2DP_AUDIO_STATE_SUSPEND, stream_suspend->error_code);
        } break;
        case BT_EVENT_A2DP_SOURCE_STREAM_CLOSE:
        {
            bt_a2dp_stream_close_param_t *stream_close = param.av.stream_close;
            A2DP_SRC_CBACK(audio_state_cb, address, BT_A2DP_AUDIO_STATE_CLOSED, stream_close->error_code);
        } break;
        default:
        {
            DEBUG_WARNING(0, "%s unknow event=%d", __func__, event);
        } break;
    }
#endif

    return 0;
}

void bts_a2dp_src_register_callbacks(bt_a2dp_src_callback_user_t user, bt_a2dp_src_callbacks_t *callbacks)
{
    static bool source_init = false;

    if (callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s invalid callbacks!", __func__);
        return;
    }

    if (user >= BT_A2DP_SRC_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    a2dp_src_cbs[user] = callbacks;

    if (source_init == false)
    {
        bt_add_event_callback(a2dp_src_event_callback, BT_EVENT_MASK_A2DP_SRC_GROUP);
        source_init = true;
    }
}

void bts_a2dp_src_deregister_callbacks(bt_a2dp_src_callback_user_t user)
{
    if (user >= BT_A2DP_SRC_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    a2dp_src_cbs[user] = NULL;
}

bts_status_t bts_a2dp_src_connect(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SRC_ROLE
    bt_source_reconnect_a2dp_profile(address);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_a2dp_src_disconnect(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SRC_ROLE
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    app_bt_disconnect_a2dp_profile(curr_device->a2dp_connected_stream);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_a2dp_src_stream_start(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SRC_ROLE
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    app_a2dp_source_start_stream(curr_device->device_id);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_a2dp_src_stream_suspend(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SRC_ROLE
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    app_a2dp_source_suspend_stream(curr_device->device_id);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_a2dp_src_stream_toggle(const bt_bdaddr_t *address)
{
#ifdef BT_A2DP_SRC_ROLE
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    app_a2dp_source_toggle_stream(curr_device->device_id);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}
