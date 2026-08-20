#include "adapter_service.h"
#include "app_bt.h"
#include "app_a2dp.h"
#ifdef BT_AVRCP_TG_ROLE
#include "app_avrcp_target.h"
#endif
#ifdef BT_SVC_MODULE_IBRT_ENABLED
#include "app_ibrt_keyboard.h"
#include "bts_bt_if.h"
#endif
#include "bts_avrcp_api.h"
#include "bthost_logger.h"
#include "avrcp_api.h"

static bt_avrcp_callbacks_t *avrcp_cbs[BT_AVRCP_CB_USER_MAX];

#define BT_AVRCP_MAX_MEDIA_ATTRIBUTES 8

#define AVRCP_CBACK(P_CBACK, ...)                                   \
    do                                                              \
    {                                                               \
        for (uint8_t i = 0; i < BT_AVRCP_CB_USER_MAX; i++)         \
        {                                                           \
            if (avrcp_cbs[i] && avrcp_cbs[i]->P_CBACK)              \
            {                                                       \
                avrcp_cbs[i]->P_CBACK(__VA_ARGS__);                 \
            }                                                       \
        }                                                           \
    } while(0)

static int avrcp_event_callback(const bt_bdaddr_t *address, BT_EVENT_T event, BT_CALLBACK_PARAM_T param)
{
    DEBUG_INFO(0, "%s event=%d", __func__, event);

#ifdef BT_AVRCP_SUPPORT
    switch (event)
    {
        case BT_EVENT_AVRCP_OPENED:
        {
            bt_avrcp_opened_t *opened = param.ar.opened;
            AVRCP_CBACK(connection_state_cb, address, BT_AVRCP_CONN_STATE_CONNECTED, opened->error_code);
        } break;
        case BT_EVENT_AVRCP_CLOSED:
        {
            bt_avrcp_closed_t *closed = param.ar.closed;
            AVRCP_CBACK(connection_state_cb, address, BT_AVRCP_CONN_STATE_DISCONNECTED, closed->error_code);
        } break;
        case BT_EVENT_AVRCP_VOLUME_CHANGE:
        {
            bt_avrcp_volume_change_t *volume_change = param.ar.volume_change;
            if (volume_change->is_set_abs_vol)
            {
                AVRCP_CBACK(set_absolute_volume_cb, address, volume_change->volume);
            }
            else
            {
                bt_avrcp_notification_params_t notify_params;
                notify_params.event = BT_AVRCP_EVENT_VOL_CHANGED;
                notify_params.params.volume = volume_change->volume;
                AVRCP_CBACK(notification_rsp_cb, address, (volume_change->interim ? false : true), &notify_params);
            }
        } break;
        case BT_EVENT_AVRCP_PLAY_STATUS_CHANGE:
        {
            bt_avrcp_play_status_change_t *play_status_change = param.ar.play_status_change;
            bt_avrcp_notification_params_t notify_params;
            notify_params.event = BT_AVRCP_EVENT_PLAY_STATUS_CHANGED;
            notify_params.params.playback_status = (bt_avrcp_playback_status_t)play_status_change->play_status;
            AVRCP_CBACK(notification_rsp_cb, address, (play_status_change->interim ? false : true), &notify_params);
        } break;
        case BT_EVENT_AVRCP_PLAY_POS_CHANGE:
        {
            bt_avrcp_play_pos_change_t *play_pos_change = param.ar.play_pos_change;
            bt_avrcp_notification_params_t notify_params;
            notify_params.event = BT_AVRCP_EVENT_PLAY_POS_CHANGED;
            notify_params.params.position = play_pos_change->position;
            AVRCP_CBACK(notification_rsp_cb, address, (play_pos_change->interim ? false : true), &notify_params);
        } break;
        case BT_EVENT_AVRCP_TRACK_CHANGE:
        {
            bt_avrcp_track_change_t *track_change = param.ar.track_change;
            bt_avrcp_notification_params_t notify_params;
            notify_params.event = BT_AVRCP_EVENT_TRACK_CHANGED;
            notify_params.params.track_id = track_change->track_id;
            AVRCP_CBACK(notification_rsp_cb, address, (track_change->interim ? false : true), &notify_params);
        } break;
        case BT_EVENT_AVRCP_BATTERY_CHANGE:
        {
            bt_avrcp_battery_change_t *battery_change = param.ar.battery_change;
            bt_avrcp_notification_params_t notify_params;
            notify_params.event = BT_AVRCP_EVENT_BATT_STATUS_CHANGED;
            notify_params.params.battery_status = (bt_avrcp_battery_status_t)battery_change->battery;
            AVRCP_CBACK(notification_rsp_cb, address, (battery_change->interim ? false : true), &notify_params);
        } break;
        case BT_EVENT_AVRCP_RECV_PASSTHROUGH_CMD:
        {
            bt_avrcp_recv_passthrough_cmd_t *passthrough_cmd = param.ar.passthrough_cmd;
            bt_avrcp_key_t key = (bt_avrcp_key_t)passthrough_cmd->key_code;
            bool is_press = (passthrough_cmd->key_state == BT_AVRCP_KEY_STATE_PRESS ? true : false);
            AVRCP_CBACK(recv_passthrough_cmd_cb, address, key, is_press);
        } break;
        case BT_EVENT_AVRCP_RECV_PLAY_STATUS:
        {
            bt_avrcp_recv_play_status_t *recv_play_status = param.ar.recv_play_status;
            bt_avrcp_playback_status_t status = (bt_avrcp_playback_status_t)recv_play_status->play_status;
            AVRCP_CBACK(recv_play_status_cb, address, recv_play_status->song_length, recv_play_status->song_position, status);
        } break;
        case BT_EVENT_AVRCP_RECV_MEDIA_STATUS:
        {
            bt_avrcp_recv_media_status_t *recv_media_status = param.ar.recv_media_status;
            bt_avrcp_elem_attr_value_t *src_attrs = recv_media_status->attrs;
            uint8_t num_attrs = recv_media_status->num_attrs;

            bt_avrcp_element_attr_t dst_attrs[BT_AVRCP_MAX_MEDIA_ATTRIBUTES] ;
            for (uint8_t i = 0; i < num_attrs && i < BT_AVRCP_MAX_MEDIA_ATTRIBUTES; i++) {
                dst_attrs[i].attr_id      = (bt_avrcp_media_attr_id_t)src_attrs[i].attr_id;
                dst_attrs[i].char_set_id  = src_attrs[i].charset;
                dst_attrs[i].attr_value_len = src_attrs[i].length;
                dst_attrs[i].attr_value   = src_attrs[i].attr_value;
            }
            AVRCP_CBACK(recv_element_attrs_cb, address, num_attrs, dst_attrs);
        } break;
        case BT_EVENT_AVRCP_SEND_KEY_INFO:
        {
            bt_avrcp_key_info_t *key_info = param.ar.key_info;
            bt_avrcp_key_t key = (bt_avrcp_key_t)key_info->key_code;
            bool is_press = key_info->is_pressed;
            AVRCP_CBACK(recv_passthrough_rsp_cb, address, key, is_press);
        } break;
        case BT_EVENT_AVRCP_GET_COMPANY_ID:
        {
            bt_avrcp_get_companyid_t *companyid = param.ar.companyid;
            bt_avrcp_capabilities_params_t cap_params;
            cap_params.capability_id = BT_AVRCP_CAPABILITY_COMPANY_ID;
            cap_params.params.company_id.num = companyid->company_num;
            memcpy(cap_params.params.company_id.id, companyid->companyid, sizeof(cap_params.params.company_id.id));
            AVRCP_CBACK(recv_capabilities_cb, address, &cap_params);
        } break;
        case BT_EVENT_AVRCP_GET_CAPABILITY:
        {
            bt_avrcp_support_mask_t *support_mask = param.ar.support_mask;
            bt_avrcp_capabilities_params_t cap_params;
            cap_params.capability_id = BT_AVRCP_CAPABILITY_EVENTS_SUPPORTED;
            cap_params.params.supported_event_mask = support_mask->eventMask;
            AVRCP_CBACK(recv_capabilities_cb, address, &cap_params);
        } break;
        case BT_EVENT_AVRCP_NOTIFY_CHANGE:
        {
            bt_avrcp_adv_notify_parms_t *notify_info = param.ar.notify_info;
            bt_avrcp_notification_params_t notify_params;
            memset(&notify_params, 0, sizeof(notify_params));
            if (notify_info->event == BTIF_AVRCP_EID_MEDIA_STATUS_CHANGED)
            {
                notify_params.event = BT_AVRCP_EVENT_PLAY_STATUS_CHANGED;
                notify_params.params.playback_status = (bt_avrcp_playback_status_t)notify_info->p.mediaStatus;
            }
            else if (notify_info->event == BTIF_AVRCP_EID_TRACK_CHANGED)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_TRACK_END)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_TRACK_START)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_PLAY_POS_CHANGED)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_BATT_STATUS_CHANGED)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_SYS_STATUS_CHANGED)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_APP_SETTING_CHANGED)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_NOW_PLAYING_CONTENT_CHANGED)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_AVAILABLE_PLAYERS_CHANGED)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_ADDRESSED_PLAYER_CHANGED)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_UIDS_CHANGED)
            {

            }
            else if (notify_info->event == BTIF_AVRCP_EID_VOLUME_CHANGED)
            {
                notify_params.event = BT_AVRCP_EVENT_VOL_CHANGED;
            }
            AVRCP_CBACK(notification_rsp_cb, address, true, &notify_params);
        } break;
        case BT_EVENT_AVRCP_ADDRESSED_PLAYER_CHANGED:
        {

        } break;
        case BT_EVENT_AVRCP_BROSING_OPENED:
        {
            bt_avrcp_opened_t *opened = param.ar.opened;
            AVRCP_CBACK(brosing_connection_state_cb, address, BT_AVRCP_CONN_STATE_CONNECTED, opened->error_code);
        } break;
        case BT_EVENT_AVRCP_BROSING_CMD_INFO:
        {
            btif_avrcp_browsing_cmd_t *browsing_cmd = param.ar.browsing_cmd;
            bt_avrcp_browsing_cmd_t cmd = {0};
            cmd.cmd_trans_id = browsing_cmd->cmd_trans_id;
            cmd.data_len = browsing_cmd->data_len;
            cmd.data = browsing_cmd->data;
            AVRCP_CBACK(recv_brosing_cmd_cb, address, &cmd);
        } break;
        case BT_EVENT_AVRCP_BROSING_RSP_INFO:
        {
            btif_avrcp_browsing_rsp_t *browsing_rsp = param.ar.browsing_rsp;
            bt_avrcp_browsing_rsp_t rsp = {0};
            rsp.data = browsing_rsp->data;
            rsp.data_len = browsing_rsp->data_len;
            AVRCP_CBACK(recv_brosing_rsp_cb, address, &rsp);
        } break;
        case BT_EVENT_AVRCP_BROSING_CLOSED:
        {
            bt_avrcp_closed_t *closed = param.ar.closed;
            AVRCP_CBACK(brosing_connection_state_cb, address, BT_AVRCP_CONN_STATE_DISCONNECTED, closed->error_code);
        } break;
        case BT_EVENT_AVRCP_OBEX_OPENED:
        {
            bt_avrcp_opened_t *opened = param.ar.opened;
            AVRCP_CBACK(obex_connection_state_cb, address, BT_AVRCP_CONN_STATE_CONNECTED, opened->error_code);
        } break;
        case BT_EVENT_AVRCP_OBEX_CLOSED:
        {
            bt_avrcp_closed_t *closed = param.ar.closed;
            AVRCP_CBACK(obex_connection_state_cb, address, BT_AVRCP_CONN_STATE_CONNECTED, closed->error_code);
        } break;
        case BT_EVENT_AVRCP_OBEX_GET_IMAGE_DONE:
        {
            bt_avrcp_obex_get_info_t *get_context = param.ar.get_context;
            bt_avrcp_obex_info_t info = {0};
            info.error_code = get_context->error_code;
            info.is_final_packet = get_context->is_final_packet;
            info.body_data_length = get_context->body_data_length;
            info.body_data = get_context->body_data;
            AVRCP_CBACK(obex_get_image_done_cb, address, &info);
        } break;
        case BT_EVENT_AVRCP_OBEX_GET_THM_DONE:
        {
            bt_avrcp_obex_get_info_t *get_context = param.ar.get_context;
            bt_avrcp_obex_info_t info = {0};
            info.error_code = get_context->error_code;
            info.is_final_packet = get_context->is_final_packet;
            info.body_data_length = get_context->body_data_length;
            info.body_data = get_context->body_data;
            AVRCP_CBACK(obex_get_thm_done_cb, address, &info);
        } break;
        case BT_EVENT_AVRCP_OBEX_GET_IMAGE_PROPERTIES_DONE:
        {
            bt_avrcp_obex_get_info_t *get_context = param.ar.get_context;
            bt_avrcp_obex_info_t info = {0};
            info.error_code = get_context->error_code;
            info.is_final_packet = get_context->is_final_packet;
            info.body_data_length = get_context->body_data_length;
            info.body_data = get_context->body_data;
            AVRCP_CBACK(obex_get_image_properties_cb, address, &info);
        } break;
        case BT_EVENT_AVRCP_OBEX_EVENT_INFO:
        {

        } break;
        default:
        {

        } break;
    }
#endif

    return 0;
}

void bts_avrcp_register_callbacks(bt_avrcp_callback_user_t user, bt_avrcp_callbacks_t *callbacks)
{
    static bool avrcp_init = false;

    if (callbacks == NULL)
    {
        DEBUG_WARNING(0, "%s invalid callbacks!", __func__);
        return;
    }

    if (user >= BT_AVRCP_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    avrcp_cbs[user] = callbacks;

    if (avrcp_init == false)
    {
        bt_add_event_callback(avrcp_event_callback, BT_EVENT_MASK_AVRCP_GROUP);
        avrcp_init = true;
    }
}

void bts_avrcp_deregister_callbacks(bt_avrcp_callback_user_t user)
{
    if (user >= BT_AVRCP_CB_USER_MAX)
    {
        DEBUG_WARNING(0, "%s invalid user!", __func__);
        return;
    }

    avrcp_cbs[user] = NULL;
}

/**
 ****************************************************************************************
 *       ___     ______   ____ ____        ____ _____
 *      / \ \   / /  _ \ / ___|  _ \      / ___|_   _|
 *     / _ \ \ / /| |_) | |   | |_) |    | |     | |
 *    / ___ \ V / |  _ <| |___|  __/     | |___  | |
 *   /_/   \_\_/  |_| \_\\____|_|         \____| |_|
 *
 ****************************************************************************************
 */

bts_status_t bts_avrcp_connect(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (!curr_device)
    {
        return BTS_ST_FAILED;
    }
    bts_bt_if_profile_connect(curr_device->device_id, APP_IBRT_AVRCP_PROFILE_ID, 0);
#else
    app_bt_reconnect_avrcp_profile(address);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_disconnect(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (!curr_device)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    bts_bt_if_profile_disconnect(curr_device->device_id, APP_IBRT_AVRCP_PROFILE_ID);
#else
    app_bt_disconnect_avrcp_profile(curr_device->avrcp_channel);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bool bts_avrcp_is_connected(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device && curr_device->avrcp_conn_flag == 1)
    {
        return true;
    }
#endif
    return false;
}

bool bts_avrcp_is_initiator(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    return btif_avrcp_is_profile_initiator(address);
#else
    return false;
#endif
}

bts_status_t bts_avrcp_ct_send_passthrough_cmd(const bt_bdaddr_t *address, bt_avrcp_key_t key, bool is_press)
{
#ifdef BT_AVRCP_SUPPORT
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    // TODO: tws product don't call this, see@bts_avrcp_ct_send_play/pause...
#else
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    status = btif_avrcp_set_panel_key(curr_device->avrcp_channel, (avrcp_panel_operation_t)key, is_press);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_get_capabilities(const bt_bdaddr_t *address, bt_avrcp_capability_t capability_id)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    status = btif_avrcp_ct_get_capabilities(curr_device->avrcp_channel, (btif_avrcp_capabilityId)capability_id);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_get_element_attributes(const bt_bdaddr_t *address, bts_avrcp_media_attr_id_mask_t attr_mask)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    status = btif_avrcp_ct_get_media_Info(curr_device->avrcp_channel, attr_mask == 0 ? 0xff : attr_mask);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_get_play_status(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
    status = btif_avrcp_ct_get_play_status(curr_device->avrcp_channel);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_register_notification(const bt_bdaddr_t *address, bt_avrcp_event_id_t event_id, uint32_t interval)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = BT_STS_FAILED;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }

    DEBUG_INFO(0, "%s %d %d", __func__, event_id, interval);

    switch (event_id)
    {
        case BT_AVRCP_EVENT_VOL_CHANGED:
            status = btif_avrcp_ct_register_volume_change_notification(curr_device->avrcp_channel, interval);
            break;
        case BT_AVRCP_EVENT_PLAY_STATUS_CHANGED:
            status = btif_avrcp_ct_register_media_status_notification(curr_device->avrcp_channel, interval);
            break;
        case BT_AVRCP_EVENT_PLAY_POS_CHANGED:
            status = btif_avrcp_ct_register_play_pos_notification(curr_device->avrcp_channel, interval);
            break;
        case BT_AVRCP_EVENT_TRACK_CHANGED:
            status = btif_avrcp_ct_register_track_change_notification(curr_device->avrcp_channel, interval);
            break;
        default:
            break;
    }

    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_set_addressed_player(const bt_bdaddr_t *address, uint16_t player_id)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_ct_set_addressed_player(address, player_id);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_set_browsed_player(const bt_bdaddr_t *address, uint16_t player_id)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_ct_set_browsed_player(address, player_id);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_change_path(const bt_bdaddr_t *address, const bts_avrcp_change_path_params_t *params)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_ct_send_change_patch(address, (bt_avrcp_change_patch_t *)params);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_get_folder_items(const bt_bdaddr_t *address, const bts_avrcp_get_folder_items_params_t *params)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_ct_get_folder_items(address, (bt_avrcp_get_folder_items_t *)params);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_get_item_attributes(const bt_bdaddr_t *address, const bts_avrcp_get_item_attrs_params_t *params)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_ct_send_get_item_attributes(address, (bt_avrcp_get_item_att_t *)params);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_get_total_number_of_items(const bt_bdaddr_t *address, bts_avrcp_scope_t scope)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_ct_get_total_number_of_items(address, scope);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_search(const bt_bdaddr_t *address, const char *str, uint16_t len)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_ct_send_search(address, str, len);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_play_item(const bt_bdaddr_t *address, bts_avrcp_scope_t scope, uint8_t uid, uint16_t uid_counter)
{
#ifdef BT_AVRCP_SUPPORT
    // TODO
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_add_to_now_playing(const bt_bdaddr_t *address, bts_avrcp_scope_t scope, uint8_t uid, uint16_t uid_counter)
{
#ifdef BT_AVRCP_SUPPORT
    // TODO
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_next_group(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    // TODO
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_previous_group(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    // TODO
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_send_cover_art_get_image_properties(const bt_bdaddr_t *address, const char *image_handle)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_get_image_properties(address, image_handle);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_send_cover_art_get_image(const bt_bdaddr_t *address, const char *image_handle, const char *descriptor, uint16_t descriptor_len)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_send_obex_get_image_by_art_handle(address, image_handle, descriptor, descriptor_len);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_send_cover_art_get_linked_thumbnail(const bt_bdaddr_t *address, const char *image_handle)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = btif_avrcp_send_obex_get_link_thumbnail_by_art_handle(address, image_handle);
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_set_absolute_volume(const bt_bdaddr_t *address, uint8_t volume)
{
#ifdef BT_AVRCP_SUPPORT
    bt_status_t status = BT_STS_SUCCESS;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_AVRCP_ABS_VOL, (uint32_t)volume, 0);
#else
    status = btif_avrcp_ct_set_absolute_volume(curr_device->avrcp_channel, volume);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_send_play(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_PLAY, 0, 0);
#else
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_PLAY, TRUE);
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_PLAY, FALSE);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}


bts_status_t bts_avrcp_ct_send_pause(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_PAUSE, 0, 0);
#else
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_PAUSE, TRUE);
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_PAUSE, FALSE);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_send_forward(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_FORWARD, 0, 0);
#else
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_FORWARD, TRUE);
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_FORWARD, FALSE);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_send_backward(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_BACKWARD, 0, 0);
#else
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_BACKWARD, TRUE);
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_BACKWARD, FALSE);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_send_volume_up(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_AVRCP_VOLUP, 0, 0);
#else
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_VOLUME_UP, TRUE);
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_VOLUME_UP, FALSE);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_send_volume_down(const bt_bdaddr_t *address)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id, IBRT_ACTION_AVRCP_VOLDN, 0, 0);
#else
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_VOLUME_DOWN, TRUE);
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_VOLUME_DOWN, FALSE);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_send_fast_forward(const bt_bdaddr_t *address, bool press)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id,
        press ? IBRT_ACTION_AVRCP_FAST_FORWARD_START : IBRT_ACTION_AVRCP_FAST_FORWARD_STOP, 0, 0);
#else
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_FAST_FORWARD, press);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

bts_status_t bts_avrcp_ct_send_rewind(const bt_bdaddr_t *address, bool press)
{
#ifdef BT_AVRCP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }
#ifdef BT_SVC_MODULE_IBRT_ENABLED
    app_ibrt_if_start_user_action_v2(curr_device->device_id,
        press ? IBRT_ACTION_AVRCP_REWIND_START : IBRT_ACTION_AVRCP_REWIND_STOP, 0, 0);
#else
    btif_avrcp_set_panel_key(curr_device->avrcp_channel, BTIF_AVRCP_POP_REWIND, press);
#endif /* BT_SVC_MODULE_IBRT_ENABLED */
    return BTS_ST_SUCCESS;
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

/**
 ****************************************************************************************
 *       ___     ______   ____ ____       _____ ____
 *      / \ \   / /  _ \ / ___|  _ \     |_   _/ ___|
 *     / _ \ \ / /| |_) | |   | |_) |      | || |  _
 *    / ___ \ V / |  _ <| |___|  __/       | || |_| |
 *   /_/   \_\_/  |_| \_\\____|_|          |_| \____|
 *
 ****************************************************************************************
 */

bts_status_t bts_avrcp_tg_send_register_notification_rsp(const bt_bdaddr_t *address, bool changed, const bt_avrcp_notification_params_t *params)
{
#ifdef BT_AVRCP_TG_ROLE
    bt_status_t status = BT_STS_FAILED;
    struct BT_DEVICE_T *curr_device = app_bt_get_connected_device_byaddr(address);
    if (curr_device == NULL)
    {
        return BTS_ST_FAILED;
    }

    switch (params->event)
    {
        case BT_AVRCP_EVENT_PLAY_STATUS_CHANGED:
            if (changed)
            {
                status = btif_avrcp_send_play_status_change_actual_rsp(curr_device->avrcp_channel, params->params.playback_status);
            }
            else
            {
                status = btif_avrcp_send_play_status_change_interim_rsp(curr_device->avrcp_channel, params->params.playback_status);
            }
            break;
        case BT_AVRCP_EVENT_BATT_STATUS_CHANGED:
            if (changed)
            {
                // TODO: need get trans_id
                // status = btif_avrcp_tg_send_battery_change_actual_rsp(curr_device->avrcp_channel, params->params.battery_status, trans_id);
            }
            else
            {
                // status = btif_avrcp_tg_send_battery_change_interim_rsp(curr_device->avrcp_channel, params->params.battery_status);
            }
            break;
        case BT_AVRCP_EVENT_VOL_CHANGED:
            if (changed)
            {
                status = btif_avrcp_tg_send_volume_change_actual_rsp(curr_device->avrcp_channel, params->params.volume);
            }
            else
            {
                status = btif_avrcp_tg_send_volume_change_interim_rsp(curr_device->avrcp_channel, params->params.volume);
            }
            break;
        default:
            break;
    }

    if (status == BT_STS_PENDING || status == BT_STS_SUCCESS)
    {
        return BTS_ST_SUCCESS;
    }
#endif /* BT_AVRCP_SUPPORT */
    return BTS_ST_FAILED;
}

void bts_avrcp_init(const bt_avrcp_init_params_t *params)
{
    const bt_sdp_record_attr_t *ct_attrs = NULL;
    int ct_count = 0;
    const bt_sdp_record_attr_t *tg_attrs = NULL;
    int tg_count = 0;

    if (params != NULL) {
        if (params->ct_sdp_attrs != NULL && params->ct_sdp_attrs_count > 0) {
            ct_attrs = (const bt_sdp_record_attr_t *)params->ct_sdp_attrs;
            ct_count = params->ct_sdp_attrs_count;
        }
        if (params->tg_sdp_attrs != NULL && params->tg_sdp_attrs_count > 0) {
            tg_attrs = (const bt_sdp_record_attr_t *)params->tg_sdp_attrs;
            tg_count = params->tg_sdp_attrs_count;
        }
    }

    DEBUG_INFO(0, "%s ct_attrs=%p ct_count=%d tg_attrs=%p tg_count=%d",
        __func__, ct_attrs, ct_count, tg_attrs, tg_count);

    btif_avrcp_init(ct_attrs, ct_count, tg_attrs, tg_count);
}
