#include "adapter_service.h"
#include "hfp_service.h"
#include "app_bt.h"
#include "besbt.h"
#include "app_bt_func.h"
#include "app_hfp.h"
#ifdef BT_HFP_AG_ROLE
#include "bt_source.h"
#include "app_hfp_ag.h"
#endif
#ifdef BT_SVC_MODULE_IBRT_ENABLED
#include "app_ibrt_keyboard.h"
#include "bts_bt_if.h"
#endif
#include "hfp_api.h"
#include "bts_hfp_api.h"
#include "bthost_logger.h"
#include "bt_callback_func.h"
#include "buf_porting.h"

/**
 ****************************************************************************************
 *    _   _ _____ ____       _   _ _____
 *   | | | |  ___|  _ \     | | | |  ___|
 *   | |_| | |_  | |_) |    | |_| | |_
 *   |  _  |  _| |  __/     |  _  |  _|
 *   |_| |_|_|   |_|        |_| |_|_|
 *
 ****************************************************************************************
 */

static bt_hfp_hf_callbacks_t* hf_callbacks[BT_HFP_HF_CB_USER_MAX];
static bool g_waiting_deinit = false;

#define HFP_HF_CBACK(P_CBACK, ...)                              \
    do                                                          \
    {                                                           \
        for (uint8_t i = 0; i < BT_HFP_HF_CB_USER_MAX; i++)    \
        {                                                       \
            if (hf_callbacks[i] && hf_callbacks[i]->P_CBACK)    \
            {                                                   \
                hf_callbacks[i]->P_CBACK(__VA_ARGS__);          \
            }                                                   \
        }                                                       \
    } while(0)

static int hfp_hf_event_callback(const bt_bdaddr_t *address, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    DEBUG_INFO(0, "%s event=%d", __func__, event);

#ifdef BT_HFP_SUPPORT
    switch (event)
    {
        case BT_EVENT_HF_OPENED:
        {
            bt_hf_opened_param_t *opened = param.hf.opened;
            HFP_HF_CBACK(connection_state_cb, address, BT_HFP_CONN_STATE_CONNECTED, opened->error_code);
        } break;
        case BT_EVENT_HF_CLOSED:
        {
            bt_hf_closed_param_t *closed = param.hf.closed;
            HFP_HF_CBACK(connection_state_cb, address, BT_HFP_CONN_STATE_DISCONNECTED, closed->error_code);
            if (g_waiting_deinit)
            {
                bts_hfp_deinit();
            }
        } break;
        case BT_EVENT_HF_AUDIO_OPENED:
        {
            bt_hf_audio_opened_param_t *audio_opened = param.hf.audio_opened;
            bt_hfp_audio_codec_t codec = (bt_hfp_audio_codec_t)audio_opened->codec;
            HFP_HF_CBACK(audio_status_cb, address, BT_HFP_AUDIO_STATE_CONNECTED, codec, audio_opened->error_code);
        } break;
        case BT_EVENT_HF_AUDIO_CLOSED:
        {
            bt_hf_audio_closed_param_t *audio_closed = param.hf.audio_closed;
            HFP_HF_CBACK(audio_status_cb, address, BT_HFP_AUDIO_STATE_DISCONNECTED, BT_HFP_AUDIO_CODEC_NONE, audio_closed->error_code);
        } break;
        case BT_EVENT_HF_VOICE_RECOGNITION_STATE:
        {
            bt_hf_vr_state_change_param_t *vr_state = param.hf.vr_state;
            bt_hfp_voice_recog_state_t state = (bt_hfp_voice_recog_state_t)vr_state->state;
            HFP_HF_CBACK(voice_recog_status_cb, address, state);
        } break;
        case BT_EVENT_HF_NETWORK_STATE:
        {
            bt_hf_network_state_param_t *network_state = param.hf.network_state;
            bt_hfp_service_avail_state_t state = (bt_hfp_service_avail_state_t)network_state->state;
            HFP_HF_CBACK(service_availability_cb, address, state);
        } break;
        case BT_EVENT_HF_NETWORK_ROAMING:
        {
            bt_hf_network_roaming_param_t *network_roaming = param.hf.network_roaming;
            bt_hfp_roam_state_t type = (bt_hfp_roam_state_t)network_roaming->type;
            HFP_HF_CBACK(roaming_status_cb, address, type);
        } break;
        case BT_EVENT_HF_NETWORK_SIGNAL:
        {
            bt_hf_network_signal_param_t *network_signal = param.hf.network_signal;
            HFP_HF_CBACK(signal_strength_cb, address, network_signal->signal_strength);
        } break;
        case BT_EVENT_HF_BATTERY_LEVEL:
        {
            bt_hf_battery_level_param_t *battery_level = param.hf.battery_level;
            HFP_HF_CBACK(battery_level_cb, address, battery_level->battery_level);
        } break;
        case BT_EVENT_HF_CALL_IND:
        {
            bt_hf_call_ind_param_t *call_ind = param.hf.call_ind;
            bt_hfp_call_state_t call = ( bt_hfp_call_state_t)call_ind->call;
            HFP_HF_CBACK(call_status_cb, address, call);
        } break;
        case BT_EVENT_HF_CALLSETUP_IND:
        {
            bt_hf_callsetup_ind_param_t *callsetup_ind = param.hf.callsetup_ind;
            bt_hfp_callsetup_state_t callsetup = (bt_hfp_callsetup_state_t)callsetup_ind->callsetup;
            HFP_HF_CBACK(callsetup_status_cb, address, callsetup);
        } break;
        case BT_EVENT_HF_CALLHELD_IND:
        {
            bt_hf_callheld_ind_param_t *callheld_ind = param.hf.callheld_ind;
            bt_hfp_callheld_state_t callheld = (bt_hfp_callheld_state_t)callheld_ind->callheld;
            HFP_HF_CBACK(callheld_status_cb, address, callheld);
        } break;
        case BT_EVENT_HF_RING_IND:
        {
            HFP_HF_CBACK(ring_indication_cb, address);
        } break;
        case BT_EVENT_HF_CLIP_IND:
        {
            bt_hf_clip_ind_param_t *clip_ind = param.hf.clip_ind;
            HFP_HF_CBACK(calling_line_id_cb, address, clip_ind->number);
        } break;
        case BT_EVENT_HF_CURRENT_CALLS:
        {
            bt_hf_current_calls_param_t *current_calls = param.hf.current_calls;
            bt_hfp_curr_call_direction_t dir = (bt_hfp_curr_call_direction_t)current_calls->dir;
            bt_hfp_curr_call_state_t state = (bt_hfp_curr_call_state_t)current_calls->state;
            bt_hfp_curr_call_mrty_t mpty = (bt_hfp_curr_call_mrty_t)current_calls->mpty;
            HFP_HF_CBACK(current_calls_cb, address, current_calls->index, dir, state, mpty, current_calls->number);
        } break;
        case BT_EVENT_HF_VOLUME_CHANGE:
        {
            bt_hf_volume_change_param_t *volume_change = param.hf.volume_change;
            if (volume_change->type == BT_HF_VOLUME_TYPE_SPK)
            {
                HFP_HF_CBACK(spk_volume_change_cb, address, volume_change->volume);
            }
            else if (volume_change->type == BT_HF_VOLUME_TYPE_MIC)
            {
                HFP_HF_CBACK(mic_volume_change_cb, address, volume_change->volume);
            }
            DEBUG_INFO(1, "bts_hfp_event_set_vol:%d", volume_change->volume);
        } break;
        case BT_EVENT_HF_CALL_WAITING_IND:
        {
            bt_hf_call_waiting_ind_param_t *call_waiting = param.hf.call_waiting;
            HFP_HF_CBACK(call_waiting_cb, address, call_waiting->number);
        } break;
        case BT_EVENT_HF_RESP_AND_HOLD:
        {
            bt_hf_resp_and_hold_param_t *rsp_and_hold = param.hf.rsp_and_hold;
            bt_hfp_rsp_and_hold_state_t state = (bt_hfp_rsp_and_hold_state_t)rsp_and_hold->resp_and_hold;
            HFP_HF_CBACK(rsp_and_hold_cb, address, state);
        } break;
        case BT_EVENT_HF_AT_CMD_COMPLETE:
        {
            bt_hf_at_cmd_complete_param_t *cmd_complete = param.hf.cmd_complete;
            HFP_HF_CBACK(at_cmd_result_cb, address, (bt_hfp_at_response_t)cmd_complete->type);
        } break;
        case BT_EVENT_HF_CURRENT_OPERATOR:
        {
            bt_hf_current_operator_param_t *current_operator = param.hf.current_operator;
            HFP_HF_CBACK(current_operator_cb, address, current_operator->name);
        } break;
        case BT_EVENT_HF_SUBSCRIBER_INFO:
        {
            bt_hf_subscriber_info_param_t *subscriber_info = param.hf.subscriber_info;
            bt_hfp_sub_service_type_t service_type = (bt_hfp_sub_service_type_t)subscriber_info->service;
            HFP_HF_CBACK(subscriber_info_cb, address, subscriber_info->number, service_type);
        } break;
        case BT_EVENT_HF_IN_BAND_RING_STATE:
        {
            bt_hf_in_band_ring_state_param_t *in_band_ring_state = param.hf.in_band_ring_state;
            bt_hfp_in_band_ringtone_setting_t state = (bt_hfp_in_band_ringtone_setting_t)in_band_ring_state->state;
            HFP_HF_CBACK(in_band_ringtone_setting_cb, address, state);
        } break;
        case BT_EVENT_HF_LAST_VOICE_TAG_NUMBER:
        {
            bt_hf_last_voice_tag_number_param_t *last_voice_tag_number = param.hf.last_voice_tag_number;
            HFP_HF_CBACK(last_voice_tag_number_cb, address, last_voice_tag_number->number);
        } break;
        case BT_EVENT_HF_RECEIVE_UNKNOWN:
        {
            bt_hf_receive_unknown_param_t *receive_unknown = param.hf.receive_unknown;
            HFP_HF_CBACK(custom_at_cmd_cb, address, receive_unknown->remote_unknown_event);
        } break;
        default:
            break;
    }
#endif
    return 0;
}

void bts_hfp_hf_register_callbacks(bt_hfp_hf_callback_user_t user, bt_hfp_hf_callbacks_t *callbacks)
{
    static bool hf_init = false;

    if (callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s invalid callbacks!", __func__);
        return;
    }

    if (user >= BT_HFP_HF_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    hf_callbacks[user] = callbacks;

    if (hf_init == false)
    {
        bt_add_event_callback(hfp_hf_event_callback, BT_EVENT_MASK_HFP_HF_GROUP);
        hf_init = true;
    }
}

void bts_hfp_hf_deregister_callbacks(bt_hfp_hf_callback_user_t user)
{
    if (user >= BT_HFP_HF_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    hf_callbacks[user] = NULL;
}

void bts_hfp_deinit(void)
{
    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        struct BT_DEVICE_T *curr_device = app_bt_get_device(i);
        if (curr_device && bts_hfp_hf_is_connected(&curr_device->remote))
        {
            bts_hfp_hf_disconnect(&curr_device->remote);
            g_waiting_deinit = true;
            return;
        }
    }
    g_waiting_deinit = false;
    btif_hfp_deinit();
}

void bts_hfp_hf_get_local_caps(bt_hfp_local_caps_t *out_caps)
{
    out_caps->version = btif_hfp_get_local_version();
    out_caps->sdp_features = btif_hf_get_sdp_features();
    out_caps->support_features = btif_hf_get_support_features();
    out_caps->server_channel = btif_hf_get_local_server_channel();
}

bts_status_t bts_hfp_hf_connect(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        DEBUG_WARNING(0, "%s invalid addr!", __func__);
        return BTS_ST_FAILED;
    }
    bts_bt_if_profile_connect(curr_device->device_id, APP_IBRT_HFP_PROFILE_ID, 0);
#else
    app_bt_reconnect_hfp_profile(address);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_disconnect(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    bts_bt_if_profile_disconnect(curr_device->device_id, APP_IBRT_HFP_PROFILE_ID);
#else
    app_bt_disconnect_hfp_profile(curr_device->hf_channel);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bool bts_hfp_hf_is_connected(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device && curr_device->hf_conn_flag == 1)
    {
        return true;
    }
#endif /* BT_HFP_SUPPORT */
    return false;
}

bool bts_hfp_hf_is_initiator(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    return btif_hfp_is_profile_initiator(address);
#else
    return false;
#endif /* BT_HFP_SUPPORT */
}

bts_status_t bts_hfp_hf_connect_audio(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_HFSCO_CREATE, 0, 0);
#else
    status = btif_hf_create_audio_link(curr_device->hf_channel);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_disconnect_audio(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_HFSCO_DISC, 0, 0);
#else
    status = btif_hf_disc_audio_link(curr_device->hf_channel);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bool bts_hfp_hf_is_audio_connected(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return false;
    }

    return (curr_device->hf_audio_state == BT_HFP_AUDIO_CON ? true : false);
#else
    return false;
#endif /* BT_HFP_SUPPORT */
}

bts_status_t bts_hfp_hf_start_voice_recognition(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_OPEN_VOICE_ASSISTANT, 0, 0);
#else
    status = btif_hf_enable_voice_recognition(curr_device->hf_channel, true);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_stop_voice_recognition(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_CLOSE_VOICE_ASSISTANT, 0, 0);
#else
    status = btif_hf_enable_voice_recognition(curr_device->hf_channel, false);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bt_hfp_voice_recog_state_t bts_hfp_hf_get_voice_recognition_state(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BT_HFP_VOICE_RECOG_STATE_STOPPED;
    }
    if (btif_hf_is_voice_rec_active(curr_device->hf_channel))
    {
        return BT_HFP_VOICE_RECOG_STATE_STARTED;
    }
#endif /* BT_HFP_SUPPORT */
    return BT_HFP_VOICE_RECOG_STATE_STOPPED;
}

bts_status_t bts_hfp_hf_spk_volume_control(const bt_bdaddr_t *address, uint8_t volume)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);

    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    status = btif_hf_report_speaker_volume(curr_device->hf_channel, (uint8_t)volume);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_mic_volume_control(const bt_bdaddr_t *address, uint8_t volume)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);

    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    status = btif_hf_report_mic_volume(curr_device->hf_channel, (uint8_t)volume);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_dial(const bt_bdaddr_t *address, const char *number)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    // TODO
#else
    status = btif_hf_dial_number(curr_device->hf_channel, (uint8_t *)number, strlen(number));
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_dial_memory(const bt_bdaddr_t *address, int location)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    // TODO
#else
    status = btif_hf_dial_memory(curr_device->hf_channel, location);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_redial(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_REDIAL, 0, 0);
#else
    status = btif_hf_redial_call(curr_device->hf_channel);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_answer_call(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_ANSWER, 0, 0);
#else
    status = btif_hf_answer_call(curr_device->hf_channel);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_hungup_call(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_HANGUP, 0, 0);
#else
    status = btif_hf_hang_up_call(curr_device->hf_channel);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hf_call_hold(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_HOLD_ACTIVE_CALL, 0, 0);
#else
    status = btif_hf_call_hold(curr_device->hf_channel, BTIF_HF_HOLD_HOLD_ACTIVE_CALLS, 0);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hf_3way_hungup_incoming(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_3WAY_HUNGUP_INCOMING, 0, 0);
#else
    status = btif_hf_call_hold(curr_device->hf_channel, BTIF_HF_HOLD_RELEASE_HELD_CALLS, 0);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hf_3way_hungup_active_accept_incomming(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_RELEASE_ACTIVE_ACCEPT_ANOTHER, 0, 0);
#else
    status = btif_hf_call_hold(curr_device->hf_channel, BTIF_HF_HOLD_RELEASE_ACTIVE_CALLS, 0);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_handle_call_action(const bt_bdaddr_t *address, bts_hfp_call_action_t action, int idx)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_FAILED;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);

    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }

    if (action == BTS_HFP_CALL_ACTION_ATA)
    {
        // status = btif_hf_answer_call(curr_device->hf_channel);
        return bts_hfp_hf_answer_call(address);
    }
    else if (action == BTS_HFP_CALL_ACTION_CHUP)
    {
        // status = btif_hf_hang_up_call(curr_device->hf_channel);
        return bts_hfp_hf_hungup_call(address);
    }
    else if (action == BTS_HFP_CALL_ACTION_REDIAL)
    {
        // status = btif_hf_redial_call(curr_device->hf_channel);
        return bts_hfp_hf_redial(address);
    }
    else if (action >= BTS_HFP_CALL_ACTION_CHLD_0 && action <= BTS_HFP_CALL_ACTION_CHLD_4)
    {
        status = btif_hf_call_hold(curr_device->hf_channel, (btif_hf_hold_call_t)(action - BTS_HFP_CALL_ACTION_CHLD_0), 0);
    }
    else if (action == BTS_HFP_CALL_ACTION_CHLD_1x || action == BTS_HFP_CALL_ACTION_CHLD_2x)
    {
        status = btif_hf_call_hold(curr_device->hf_channel,
                action == BTS_HFP_CALL_ACTION_CHLD_1x ? BTIF_HF_HOLD_RELEASE_ACTIVE_CALLS : BTIF_HF_HOLD_HOLD_ACTIVE_CALLS, idx);
    }
    else if (action >= BTS_HFP_CALL_ACTION_BTRH_0 && action <= BTS_HFP_CALL_ACTION_BTRH_2)
    {
        char at_cmd[] = {'A', 'T', '+', 'B', 'T', 'R', 'H', '=', (char)('0' + (action - BTS_HFP_CALL_ACTION_BTRH_0)), '\r', 0};
        status = bts_hfp_hf_send_at_cmd(address, at_cmd);
    }

    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_query_current_calls(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);

    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    app_hf_send_current_call_at_command(curr_device->hf_channel);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif /* BT_HFP_SUPPORT */
}

bts_status_t bts_hfp_hf_query_current_operator_name(const bt_bdaddr_t *address)
{
    return bts_hfp_hf_send_at_cmd(address, "AT+COPS?\r");
}

bts_status_t bts_hfp_hf_retrieve_subscriber_info(const bt_bdaddr_t *address)
{
    return bts_hfp_hf_send_at_cmd(address, "AT+CNUM\r");
}

bts_status_t bts_hfp_hf_send_dtmf(const bt_bdaddr_t *address, char code)
{
    char at_cmd[] = {'A', 'T', '+', 'V', 'T', 'S', '=', code, '\r', 0};
    return bts_hfp_hf_send_at_cmd(address, at_cmd);
}

bts_status_t bts_hfp_hf_request_last_voice_tag_number(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);

    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    status = btif_hf_attach_voice_tag(curr_device->hf_channel);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_turning_off_ec_and_nr(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);

    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    status = btif_hf_disable_nrec(curr_device->hf_channel);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_HFP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_hf_send_battery_level(const bt_bdaddr_t *address, uint8_t level)
{
#ifdef BT_HFP_SUPPORT
    return app_hfp_battery_report_by_address(address, level);
#else
    return BTS_ST_FAILED;
#endif /* BT_HFP_SUPPORT */
}

void bts_hfp_hf_report_speaker_gain()
{
#ifdef BT_HFP_SUPPORT
    btapp_hfp_report_speak_gain();
#endif /* BT_HFP_SUPPORT */
}

void bts_hfp_hf_report_microphone_gain()
{
    // TODO
}

void bts_hfp_hf_set_local_volume(const bt_bdaddr_t *address, uint8_t local_volume)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return;
    }
    hfp_volume_local_set(curr_device->device_id, local_volume);
#endif /* BT_HFP_SUPPORT */
}

void bts_hfp_hf_set_btvolume(const bt_bdaddr_t *address, uint8_t bt_volume)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return;
    }
    hfp_volume_set(curr_device->device_id, bt_volume);
#endif /* BT_HFP_SUPPORT */
}

uint8_t bts_hfp_hf_get_local_volume(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return 0;
    }
    return hfp_volume_local_get(curr_device->device_id);
#else
    return 0;
#endif /* BT_HFP_SUPPORT */
}

uint8_t bts_hfp_hf_get_bt_volume(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return 0;
    }
    return hfp_volume_get(curr_device->device_id);
#else
    return 0;
#endif /* BT_HFP_SUPPORT */
}

uint8_t bts_hfp_hf_convert_bt_volume_to_local_volume(uint8_t bt_volume)
{
#ifdef BT_HFP_SUPPORT
    return hfp_convert_bt_vol_to_local_vol(bt_volume);
#else
    return 0;
#endif /* BT_HFP_SUPPORT */
}

uint8_t bts_hfp_hf_convert_local_volume_to_bt_volume(uint8_t local_volume)
{
#ifdef BT_HFP_SUPPORT
    return hfp_convert_local_vol_to_bt_vol(local_volume);
#else
    return 0;
#endif /* BT_HFP_SUPPORT */
}

bt_hfp_call_state_t bts_hfp_hf_get_ciev_call_state(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BT_HFP_NO_CALLS;
    }

    return (bt_hfp_call_state_t)curr_device->hfchan_call;
#else
    return BT_HFP_NO_CALLS;
#endif /* BT_HFP_SUPPORT */
}

bt_hfp_callsetup_state_t bts_hfp_hf_get_ciev_callsetup_state(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BT_HFP_CALLSETUP_NONE;
    }

    return (bt_hfp_callsetup_state_t)curr_device->hfchan_callSetup;
#else
    return BT_HFP_CALLSETUP_NONE;
#endif /* BT_HFP_SUPPORT */
}

bt_hfp_callheld_state_t bts_hfp_hf_get_ciev_callheld_state(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BT_HFP_CALLHELD_NONE;
    }

    return (bt_hfp_callheld_state_t)curr_device->hf_callheld;
#else
    return BT_HFP_CALLHELD_NONE;
#endif /* BT_HFP_SUPPORT */
}

uint8_t bts_hfp_hf_get_reject_dev(void)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_hf_get_reject_dev();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

void bts_hfp_hf_set_reject_dev(uint8_t device_id)
{
#ifdef BT_HFP_SUPPORT
    app_bt_hf_set_reject_dev(device_id);
#endif
}

bool bts_hfp_hf_is_voice_rec_active(const bt_bdaddr_t *addr)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(addr);
    if (!curr_device)
    {
        return false;
    }

    if(!curr_device->hf_conn_flag)
    {
        return false;
    }

    return btif_hf_is_voice_rec_active(curr_device->hf_channel);
}

/**
 ****************************************************************************************
 *    _   _ _____ ____          _    ____
 *   | | | |  ___|  _ \        / \  / ___|
 *   | |_| | |_  | |_) |      / _ \| |  _
 *   |  _  |  _| |  __/      / ___ \ |_| |
 *   |_| |_|_|   |_|        /_/   \_\____|
 *
 ****************************************************************************************
 */

static bt_hfp_ag_callbacks_t* ag_callbacks[BT_HFP_AG_CB_USER_MAX];

#define HFP_AG_CBACK(P_CBACK, ...)                              \
    do                                                          \
    {                                                           \
        for (uint8_t i = 0; i < BT_HFP_AG_CB_USER_MAX; i++)    \
        {                                                       \
            if (ag_callbacks[i] && ag_callbacks[i]->P_CBACK)    \
            {                                                   \
                ag_callbacks[i]->P_CBACK(__VA_ARGS__);          \
            }                                                   \
        }                                                       \
    } while(0)


static int hfp_ag_event_callback(const bt_bdaddr_t *address, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    DEBUG_INFO(0, "%s event=%d", __func__, event);
#ifdef BT_HFP_AG_ROLE
    switch (event)
    {
        case BT_EVENT_AG_OPENED:
        {
            bt_hf_opened_param_t *opened = param.ag.opened;
            HFP_AG_CBACK(connection_state_cb, address, BT_HFP_CONN_STATE_CONNECTED, opened->error_code);
        } break;
        case BT_EVENT_AG_CLOSED:
        {
            bt_hf_closed_param_t *closed = param.ag.closed;
            HFP_AG_CBACK(connection_state_cb, address, BT_HFP_CONN_STATE_DISCONNECTED, closed->error_code);
        } break;
        case BT_EVENT_AG_AUDIO_OPENED:
        {
            bt_hf_audio_opened_param_t *audio_opened = param.ag.audio_opened;
            bt_hfp_audio_codec_t codec = (bt_hfp_audio_codec_t)audio_opened->codec;
            HFP_AG_CBACK(audio_status_cb, address, BT_HFP_AUDIO_STATE_CONNECTED, codec, audio_opened->error_code);
        } break;
        case BT_EVENT_AG_AUDIO_CLOSED:
        {
            bt_hf_audio_closed_param_t *audio_closed = param.ag.audio_closed;
            HFP_AG_CBACK(audio_status_cb, address, BT_HFP_AUDIO_STATE_DISCONNECTED, BT_HFP_AUDIO_CODEC_NONE, audio_closed->error_code);
        } break;
        case BT_EVENT_AG_VOLUME_CONTROL:
        {
            bt_hf_volume_change_param_t *volume_change = param.ag.volume_change;
            if (volume_change->type == BT_HF_VOLUME_TYPE_SPK)
            {
                HFP_AG_CBACK(spk_volume_cb, address, volume_change->volume);
            }
            else if (volume_change->type == BT_HF_VOLUME_TYPE_MIC)
            {
                HFP_AG_CBACK(mic_volume_cb, address, volume_change->volume);
            }
        } break;
        case BT_EVENT_AG_WBS_STATE:
        {
            bt_hf_wbs_state_param_t *wbs_state = param.ag.wbs_state;
            bt_hfp_audio_codec_t codec = (bt_hfp_audio_codec_t)wbs_state->codec;
            HFP_AG_CBACK(wbs_cb, address, wbs_state->wbs_enable, codec);
        } break;
        case BT_EVENT_AG_BIA_IND:
        {
            bt_hf_bia_ind_param_t *bia_ind = param.ag.bia_ind;
            HFP_AG_CBACK(at_bia_cb, address, bia_ind->service, bia_ind->roam, bia_ind->signal, bia_ind->battery);
        } break;
        case BT_EVENT_AG_BIEV_IND:
        {
            bt_hf_biev_ind_param_t *biev_ind = param.ag.biev_ind;
            bt_hfp_hf_indicator_t ind_id = (bt_hfp_hf_indicator_t)biev_ind->ind_type;
            HFP_AG_CBACK(at_biev_cb, address, ind_id, biev_ind->ind_value);
        } break;
        case BT_EVENT_AG_DIAL_CALL_REQ:
        {
            bt_hf_dial_call_param_t *dial_call_req = param.ag.dial_call_req;
            HFP_AG_CBACK(dial_cb, address, dial_call_req->number);
        } break;
        case BT_EVENT_AG_DIAL_MEMORY_REQ:
        {
            bt_hf_dial_memory_param_t *dial_memory_req = param.ag.dial_memory_req;
            HFP_AG_CBACK(dial_memory_cb, address, dial_memory_req->location);
        } break;
        case BT_EVENT_AG_CALL_ACTION_REQ:
        {
            bt_hf_call_action_req_param_t *call_action_req = param.ag.call_action_req;
            if (call_action_req->action == BT_HF_CALL_ACTION_ATA)
            {
                HFP_AG_CBACK(answer_call_cb, address);
            }
            else if (call_action_req->action == BT_HF_CALL_ACTION_CHUP)
            {
                HFP_AG_CBACK(hangup_call_cb, address);
            }
        } break;
        case BT_EVENT_AG_AT_DTMF_REQ:
        {
            bt_hf_dtmf_req_param_t *dtmf_req = param.ag.dtmf_req;
            HFP_AG_CBACK(dtmf_cmd_cb, address, dtmf_req->dtmf);
        } break;
        case BT_EVENT_AG_AT_BVRA_REQ:
        {
            bt_hf_at_bvra_req_param_t *bvra_req = param.ag.bvra_req;
            bt_hfp_voice_recog_state_t state = BT_HFP_VOICE_RECOG_STATE_STOPPED;
            if (bvra_req->start_voice_recognition == true)
            {
                state = BT_HFP_VOICE_RECOG_STATE_STARTED;
            }
            HFP_AG_CBACK(voice_recog_status_cb, address, state);
        } break;
        case BT_EVENT_AG_AT_NREC_REQ:
        {
            bt_hf_at_nrec_req_param_t *nrec_req = param.ag.nrec_req;
            HFP_AG_CBACK(noise_reduction_cb, address, nrec_req->enable_nrec);
        } break;
        case BT_EVENT_AG_AT_CNUM_REQ:

            break;
        case BT_EVENT_AG_AT_CIND_REQ:

            break;
        case BT_EVENT_AG_AT_COPS_REQ:

            break;
        case BT_EVENT_AG_AT_CLCC_REQ:

            break;
        case BT_EVENT_AG_AT_CKPD_REQ:

            break;
        case BT_EVENT_AG_AT_BIND_REQ:
        {
            bt_hf_at_bind_req_param_t *bind_req = param.ag.bind_req;
            HFP_AG_CBACK(at_bind_cb, address, bind_req->at_string);
        } break;
        case BT_EVENT_AG_UNKNOWN_AT_REQ:
        {
            // bt_hf_unknown_at_req_param_t *unknown_at_req = param.ag.unknown_at_req;
        } break;
        default:
            break;
    }
#endif
    return 0;
}

void bts_hfp_ag_register_callbacks(bt_hfp_ag_callback_user_t user, bt_hfp_ag_callbacks_t *callbacks)
{
    static bool ag_init = false;

    if (callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s invalid callbacks!", __func__);
        return;
    }

    if (user >= BT_HFP_AG_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    ag_callbacks[user] = callbacks;

    if (ag_init == false)
    {
        bt_add_event_callback(hfp_ag_event_callback, BT_EVENT_MASK_HFP_AG_GROUP);
        ag_init = true;
    }
}

void bts_hfp_ag_deregister_callbacks(bt_hfp_ag_callback_user_t user)
{
    if (user >= BT_HFP_AG_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    ag_callbacks[user] = NULL;
}

bts_status_t bts_hfp_ag_connect(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_AG_ROLE
    bt_source_reconnect_hfp_profile(address);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_disconnect(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_AG_ROLE
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    app_bt_HF_DisconnectServiceLink(curr_device->hf_channel);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_connect_audio(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_AG_ROLE
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    app_bt_HF_CreateAudioLink(curr_device->hf_channel);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_disconnect_audio(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_AG_ROLE
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    app_bt_HF_DisconnectAudioLink(curr_device->hf_channel);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bool bts_hfp_ag_is_ec_and_nr_supported(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_AG_ROLE
    uint32_t hf_features = 0;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return false;
    }
    hf_features = btif_ag_get_hf_features(curr_device->hf_channel);
    return (hf_features & BT_HF_FEAT_ECNR) != 0;
#else
    return false;
#endif
}

bool bts_hfp_ag_is_voice_recognition_supported(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_AG_ROLE
    uint32_t hf_features = 0;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return false;
    }
    hf_features = btif_ag_get_hf_features(curr_device->hf_channel);
    return (hf_features & BT_HF_FEAT_VR) != 0;
#else
    return false;
#endif
}

bts_status_t bts_hfp_ag_start_voice_recognition(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_AG_ROLE
    return bts_hfp_ag_send_at_result(address, "\r\nBVRA: 1\r\n");
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_stop_voice_recognition(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_AG_ROLE
    return bts_hfp_ag_send_at_result(address, "\r\nBVRA: 0\r\n");
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_set_speaker_volume(const bt_bdaddr_t *address, uint8_t volume)
{
#ifdef BT_HFP_AG_ROLE
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }

    status = btif_ag_set_speaker_gain(curr_device->hf_channel, volume);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_ag_set_microphone_volume(const bt_bdaddr_t *address, uint8_t volume)
{
#ifdef BT_HFP_AG_ROLE
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }

    status = btif_ag_set_microphone_gain(curr_device->hf_channel, volume);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_ag_set_in_band_ringtone_enable(const bt_bdaddr_t *address, bool enable)
{
#ifdef BT_HFP_AG_ROLE
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }

    status = btif_ag_set_inband_ring_tone(curr_device->hf_channel, enable);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_ag_device_status_change(const bt_bdaddr_t *address, const bts_hfp_ag_device_status_t *status)
{
#ifdef BT_HFP_AG_ROLE
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }

    bt_ag_ind_status_t ag_status = btif_ag_get_ind_status(curr_device->hf_channel);
    if (status->service != ag_status.service)
    {
        btif_ag_send_service_status(curr_device->hf_channel, status->service);
    }
    if (status->signal != ag_status.signal)
    {
        btif_ag_send_mobile_signal_level(curr_device->hf_channel, status->signal);
    }
    if (status->roam != ag_status.roam)
    {
        btif_ag_send_mobile_roam_status(curr_device->hf_channel, status->roam);
    }
    if (status->battery_level != ag_status.battchg)
    {
        btif_ag_send_mobile_battery_level(curr_device->hf_channel, status->battery_level);
    }

    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_phone_status_change(const bt_bdaddr_t *address, const bts_hfp_ag_phone_status_t *status)
{
#ifdef BT_HFP_AG_ROLE
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }

    bt_ag_ind_status_t ag_status = btif_ag_get_ind_status(curr_device->hf_channel);
    bt_hf_call_ind_t call = BT_HF_CALL_NO_CALLS_IN_PROGRESS;
    bt_hf_callsetup_ind_t callsetup = BT_HF_CALLSETUP_NONE;
    bt_hf_callheld_ind_t callheld = BT_HF_CALLHELD_NONE;

    if (status->num_active || status->num_held)
    {
        call = BT_HF_CALL_CALLS_IN_PROGRESS;
    }
    if (status->call_state == BT_HFP_CALL_STATE_INCOMING || status->call_state == BT_HFP_CALL_STATE_WAITING)
    {
        callsetup = BT_HF_CALLSETUP_INCOMING;
    }
    else if (status->call_state == BT_HFP_CALL_STATE_DIALING)
    {
        callsetup = BT_HF_CALLSETUP_OUTGOING;
    }
    else if (status->call_state == BT_HFP_CALL_STATE_ALERTING)
    {
        callsetup = BT_HF_CALLSETUP_ALERTING;
    }
    if (status->num_active && status->num_held)
    {
        callheld = BT_HF_CALLHELD_HOLD_AND_ACTIVE;
    }
    else if (status->num_held)
    {
        callheld = BT_HF_CALLHELD_HOLD;
    }
    if (callsetup == BT_HF_CALLSETUP_INCOMING)
    {
        if (ag_status.call)
        {
            btif_ag_send_calling_ring(curr_device->hf_channel, status->number);
        }
        else
        {
            btif_ag_send_call_waiting_notification(curr_device->hf_channel, status->number);
        }
    }
    if (call != ag_status.call)
    {
        btif_ag_send_call_active_status(curr_device->hf_channel, call);
    }
    if (callsetup != ag_status.callsetup)
    {
        btif_ag_send_callsetup_status(curr_device->hf_channel, callsetup);
    }
    if (callheld != ag_status.callheld)
    {
        btif_ag_send_callheld_status(curr_device->hf_channel, callheld);
    }

    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_cops_response(const bt_bdaddr_t *address, const char *operator_name)
{
#ifdef BT_HFP_AG_ROLE
    char result[32] = {0};

    if (operator_name && operator_name[0])
    {
        snprintf(result, sizeof(result), "\r\n+COPS: 1,0,\"%s\"\r\n", operator_name);
    }
    else
    {
        snprintf(result, sizeof(result), "\r\n+COPS: 0\r\n");
    }

    bts_hfp_ag_send_at_result(address, result);
    // Maybe let upper layer response result code
    bts_hfp_ag_send_at_response_code(address, BT_HFP_AT_RESPONSE_OK, 0);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_cind_response(const bt_bdaddr_t *address, const bts_hfp_ag_cind_status_t *status)
{
#ifdef BT_HFP_AG_ROLE
    char result[40] = {0};
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);

    if (!curr_device)
    {
        return BTS_ST_FAILED;
    }

    bt_ag_ind_status_t ag_status;
    bt_hf_call_ind_t call = BT_HF_CALL_NO_CALLS_IN_PROGRESS;
    bt_hf_callsetup_ind_t callsetup = BT_HF_CALLSETUP_NONE;
    bt_hf_callheld_ind_t callheld = BT_HF_CALLHELD_NONE;

    if (status->num_active || status->num_held)
    {
        call = BT_HF_CALL_CALLS_IN_PROGRESS;
    }
    if (status->call_state == BT_HFP_CALL_STATE_INCOMING || status->call_state == BT_HFP_CALL_STATE_WAITING)
    {
        callsetup = BT_HF_CALLSETUP_INCOMING;
    }
    else if (status->call_state == BT_HFP_CALL_STATE_DIALING)
    {
        callsetup = BT_HF_CALLSETUP_OUTGOING;
    }
    else if (status->call_state == BT_HFP_CALL_STATE_ALERTING)
    {
        callsetup = BT_HF_CALLSETUP_ALERTING;
    }
    if (status->num_active && status->num_held)
    {
        callheld = BT_HF_CALLHELD_HOLD_AND_ACTIVE;
    }
    else if (status->num_held)
    {
        callheld = BT_HF_CALLHELD_HOLD;
    }

    ag_status.service = status->service;
    ag_status.call = call;
    ag_status.callsetup = callsetup;
    ag_status.callheld = callheld;
    ag_status.signal = status->signal;
    ag_status.roam = status->roam;
    ag_status.battchg = status->battery_level;

    snprintf(result, sizeof(result), "\r\n+CIND: %d,%d,%d,%d,%d,%d,%d\r\n",
             ag_status.service, ag_status.call, ag_status.callsetup, ag_status.callheld,
             ag_status.signal, ag_status.roam, ag_status.battchg);

    btif_ag_set_ind_status(curr_device->hf_channel, &ag_status);
    bts_hfp_ag_send_at_result(address, result);
    bts_hfp_ag_send_at_response_code(address, BT_HFP_AT_RESPONSE_OK, 0);
    return BTS_ST_SUCCESS;
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_clcc_response(const bt_bdaddr_t *address, const bts_hfp_ag_clcc_status_t *status)
{
#ifdef BT_HFP_AG_ROLE
    char clcc[128] = {0};

    snprintf(clcc, sizeof(clcc), "\r\n+CLCC: %d,%d,%d,%d,%d,\"%s\",%d\r\n",
             status->index, status->dir, status->state, status->mode,
             status->mpty, status->number, status->number_type);

    return bts_hfp_ag_send_at_result(address, clcc);
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_send_at_response_code(const bt_bdaddr_t *address, bt_hfp_at_response_t error_code, int cme_error)
{
#ifdef BT_HFP_AG_ROLE
    const char *at_result = NULL;

    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (!curr_device)
    {
        return BTS_ST_FAILED;
    }

    if (error_code == BT_HFP_AT_RESPONSE_ERROR_CME)
    {
        if (btif_ag_cmee_enabled(curr_device->hf_channel))
        {
            char result[32] = {0};
            snprintf(result, sizeof(result), "\r\n+CME ERROR: %d\r\n", cme_error);
            return bts_hfp_ag_send_at_result(address, result);
        }
        error_code = BT_HFP_AT_RESPONSE_ERROR;
    }

    switch (error_code)
    {
        case BT_HFP_AT_RESPONSE_OK: at_result = "\r\nOK\r\n"; break;
        case BT_HFP_AT_RESPONSE_ERROR: at_result = "\r\nERROR\r\n"; break;
        case BT_HFP_AT_RESPONSE_ERROR_NO_CARRIER: at_result = "\r\nNO CARRIER\r\n"; break;
        case BT_HFP_AT_RESPONSE_ERROR_BUSY: at_result = "\r\nBUSY\r\n"; break;
        case BT_HFP_AT_RESPONSE_ERROR_NO_ANSWER: at_result = "\r\nNO ANSWER\r\n"; break;
        case BT_HFP_AT_RESPONSE_ERROR_DELAYED: at_result = "\r\nDELAYED\r\n"; break;
        case BT_HFP_AT_RESPONSE_ERROR_BLACKLISTED: at_result = "\r\nBLACKLISTED\r\n"; break;
        default: DEBUG_ERROR(0, "%s: invalid code %d", __func__, error_code); break;
    }

    if (at_result == NULL)
    {
        return BTS_ST_FAILED;
    }

    return bts_hfp_ag_send_at_result(address, at_result);
#else
    return BTS_ST_FAILED;
#endif
}

bts_status_t bts_hfp_ag_send_at_result(const bt_bdaddr_t *address, const char *at_result)
{
#ifdef BT_HFP_AG_ROLE
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (!curr_device)
    {
        return BTS_ST_FAILED;
    }

    status = btif_ag_send_result_code(curr_device->hf_channel, at_result, at_result ? strlen(at_result) : 0);

    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif
    return BTS_ST_FAILED;
}

bts_status_t bts_hfp_ag_set_curr_at_upper_handle(const bt_bdaddr_t *address)
{
#ifdef BT_HFP_AG_ROLE
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (!curr_device)
    {
        return BTS_ST_FAILED;
    }

    status = btif_ag_set_curr_at_upper_handle(curr_device->hf_channel);

    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif
    return BTS_ST_FAILED;
}

#ifdef BT_HFP_SUPPORT
static void _bts_hf_send_at_cmd(btif_hf_channel_t* chan_h, unsigned char *ppb)
{
    uintptr_t ca = (uintptr_t)__builtin_return_address(0);
    btif_hf_send_at_cmd(chan_h, (const char *)ppb);
    DEBUG_INFO(0, "bts_hf_send ppb len=%d str:%s", strlen((const char *)ppb), ppb);
    bt_app_buf_free(ppb, ca, __LINE__);
}
#endif

bts_status_t bts_hfp_hf_send_at_cmd(const bt_bdaddr_t *bd_addr, const char *at_cmd_str)
{
#ifdef BT_HFP_SUPPORT
    bt_status_t status = BT_STS_FAILED;
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    if (bts_bt_if_is_dev_link_connected(bd_addr) == false)
    {
        DEBUG_INFO(0, "Warning ibrt role is slave,cannot send at cmd !!!");
        return BTS_ST_FAILED;
    }
#endif
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(bd_addr);
    if (!curr_device)
    {
        DEBUG_ERROR(0, "bts hfp send at cmd remote is disconnected!");
        return BTS_ST_FAILED;
    }

    if (!bt_callback_is_bt_thread())
    {
        uintptr_t ca = (uintptr_t)__builtin_return_address(0);
        uint16_t size = strlen(at_cmd_str) + 1;
        unsigned char *ppb = bt_app_buf_malloc(size, ca, __LINE__);
        if (ppb == NULL || size == 0)
        {
            DEBUG_INFO(0, "bts_hf_send_at_cmd: alloc buffer failed ca=%p", (void *)ca);
            return BTS_ST_FAILED;
        }
        memcpy(ppb, at_cmd_str, size - 1);
        ppb[size - 1] = '\0';
        bt_exec_async_2(true, _bts_hf_send_at_cmd,
                                bt_fixed_param(curr_device->hf_channel),
                                bt_fixed_param(ppb));
        return BTS_ST_SUCCESS;
    }

    status = btif_hf_send_at_cmd(curr_device->hf_channel, at_cmd_str);
    if (status == BT_STS_SUCCESS || status == BT_STS_PENDING)
    {
        return BTS_ST_SUCCESS;
    }
    DEBUG_ERROR(0, "bts hfp send at cmd failed!");
    return BTS_ST_FAILED;
#else
    return BTS_ST_FAILED;
#endif /* BT_HFP_SUPPORT */
}
