/***************************************************************************
 *
 * @copyright 2023-2030 BES.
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
 * @author bestechnic
 * @date 2023.06.15         v1.0
 *
 ****************************************************************************/
#include "app_speaker_api.h"
#include "app_sound_debug.h"
#include "SoundApi.h"
#include "speaker_prompt.h"
#include "speaker_adv_handle.h"
#include "app_bt_func.h"
#include "app_speaker_ui.h"
#include "speaker_keyevt_handle.h"
#include "app_audio_control.h"
#if defined(WIFI_SPEAKER_UI_ENABLE)
#include "AppWifiSoundCustom.h"
#endif

#ifdef MIOT_SERVER_ENABLED
#include "mible_api.h"
#endif

#ifdef APP_SPEAKER_UI_ENABLE

extern  osThreadId besbt_tid;

static speaker_enter_tws_mode_request_ind_t speaker_enter_tws_mode_request_ind = NULL;
void app_speaker_ui_register_tws_mode_request_ind(speaker_enter_tws_mode_request_ind_t cbs)
{
    speaker_enter_tws_mode_request_ind = cbs;
}

bool app_speaker_ui_request_tws_mode_ind(uint32_t local_product_info, uint32_t peer_product_info)
{
    bool ret = false;
    if (speaker_enter_tws_mode_request_ind)
    {
        ret = speaker_enter_tws_mode_request_ind(local_product_info, peer_product_info);
    }
    return ret;
}

void app_speaker_ui_event_queue_init(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    memset(&app_speaker_ctrl->event_q_manager, 0, sizeof(speaker_event_manager_t));
}

bool app_speaker_ui_event_queue_empty(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    speaker_event_manager_t *p_event_queue = &app_speaker_ctrl->event_q_manager;

    if (p_event_queue->rear == p_event_queue->front)
    {
        return true;
    }
    else
    {
        return false;
    }
}

SPEAKER_UI_ERROR_E app_speaker_ui_event_queue_insert(SPEAKER_UI_TYPE_E event)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    speaker_event_manager_t *p_event_queue = &app_speaker_ctrl->event_q_manager;
    uint8_t rear_queue = 0;
    if (p_event_queue->rear)
    {
        rear_queue = p_event_queue->rear - 1;
    }
    else
    {
        rear_queue = SPEAKER_EVENT_Q_LENGTH - 1;
    }

    if (((p_event_queue->rear+1)%SPEAKER_EVENT_Q_LENGTH) == p_event_queue->front)
    {
        //event queue full
        LOG_I("inster ibrt event queue error");
        return SPEAKER_UI_STATUS_ERROR;
    }
    else
    {
        if ((p_event_queue->speaker_event_q[rear_queue] == event) && !app_speaker_ui_event_queue_empty())
        {
            LOG_I("inster ibrt event queue duplicate!");
            return SPEAKER_UI_STATUS_ERROR;
        }
        p_event_queue->speaker_event_q[p_event_queue->rear] = event;
        p_event_queue->rear = (p_event_queue->rear+1)%SPEAKER_EVENT_Q_LENGTH;

        LOG_I("insert event queue, rear=%d, front=%d",
                                p_event_queue->rear, p_event_queue->front);

        return SPEAKER_UI_NO_ERROR;
    }
}

SPEAKER_UI_ERROR_E app_speaker_ui_event_queue_get_front(SPEAKER_UI_TYPE_E *p_event)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    speaker_event_manager_t *p_event_queue = &app_speaker_ctrl->event_q_manager;

    if (p_event_queue->rear == p_event_queue->front)
    {
        //event queue empty
        return SPEAKER_UI_STATUS_ERROR;
    }
    else
    {
        *p_event = p_event_queue->speaker_event_q[p_event_queue->front];
        return SPEAKER_UI_NO_ERROR;
    }
}

SPEAKER_UI_ERROR_E app_speaker_ui_event_queue_delete(SPEAKER_UI_TYPE_E *p_event)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    speaker_event_manager_t *p_event_queue = &app_speaker_ctrl->event_q_manager;
    if (!p_event)
    {
        return SPEAKER_UI_STATUS_ERROR;
    }
    if (p_event_queue->rear == p_event_queue->front)
    {
        //event queue empty
        LOG_I("delete event queue error");
        return SPEAKER_UI_STATUS_ERROR;
    }
    else
    {
        *p_event = p_event_queue->speaker_event_q[p_event_queue->front];
        p_event_queue->front = (p_event_queue->front+1)%SPEAKER_EVENT_Q_LENGTH;
        LOG_I("delete event queue, rear=%d, front=%d", p_event_queue->rear, p_event_queue->front);
        return SPEAKER_UI_NO_ERROR;
    }
}

static bool app_speaker_ui_event_has_been_queued(SPEAKER_UI_TYPE_E event)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    speaker_event_manager_t *p_event_queue = &app_speaker_ctrl->event_q_manager;
    uint8_t event_q_front = p_event_queue->front;
    uint8_t event_q_rear  = p_event_queue->rear;

    if (p_event_queue->rear == p_event_queue->front)
    {
        return false;
    }

    while (event_q_front != event_q_rear)
    {
        if (event == p_event_queue->speaker_event_q[event_q_front])
        {
            //hit the search event
            return true;
        }
        event_q_front = (event_q_front + 1)%SPEAKER_EVENT_Q_LENGTH;
    }
    //do not found the search event
    return false;
}

void app_speaker_ui_event_show_in_led(SPEAKER_EVENT_TYPE evt_type, SPEAKER_UI_ERROR_E status)
{

}

static bool app_speaker_ui_sync_send(uint8_t *buf, uint16_t len)
{
    if (!buf || (len == 0))
    {
        return false;
    }
    return soundTwsSendData(buf, len);
}

void app_speaker_ui_sync_active_event(SPEAKER_EVENT_TYPE event_type)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
    {
        struct app_speaker_sync_event_t sync_data;
        sync_data.opcode = 0xff;
        sync_data.data_len = 1;
        sync_data.event = event_type;
        app_speaker_ui_sync_send((uint8_t*)&sync_data, sizeof(struct app_speaker_sync_event_t));
    }
}

void app_speaker_sync_info_handle(uint8_t *buf, uint16_t len)
{
    if (!buf)
    {
        return;
    }

    if (len < 3)
    {
        LOG_I("%s:rec data len too short!", __func__);
        return;
    }

    if ((buf[0] != 0xff) || (buf[1] != 1))//opcode and data len
    {
        LOG_I("%s:The sync cmd format is incorrect!", __func__);
        return;
    }

    switch (buf[2])
    {
        case SPEAKER_UI_CLOSE_EVENT:
            app_speaker_ui_event_entry(SPEAKER_UI_CLOSE_EVENT);
            break;

        case SPEAKER_UI_TWS2FREEMAN_EVENT:
            app_speaker_ui_event_entry(SPEAKER_UI_TWS2FREEMAN_EVENT);
            break;

        case SPEAKER_UI_TWS2BIS_EVENT:
            app_speaker_ui_event_entry(SPEAKER_UI_TWS2BIS_EVENT);
            break;

        case SPEAKER_CUSTOM_CIRCLE_CLICK_EVENT:
            app_speaker_circle_click_handle();
            break;

        case SPEAKER_CUSTOM_CIRCLE_DOUBLE_CLICK_EVENT:
            app_speaker_circle_double_click_handle();
            break;

        case SPEAKER_CUSTOM_VOLUME_UP_EVENT:
            app_audio_control_streaming_volume_up();
            break;

        case SPEAKER_CUSTOM_VOLUME_DOWN_EVENT:
            app_audio_control_streaming_volume_down();
            break;

        case SPEAKER_CUSTOM_CONTROL_MEDIA_FORWARD_EVENT:
            app_audio_control_media_forward();
            break;

        case SPEAKER_CUSTOM_CONTROL_MEDIA_BACKWARD_EVENT:
            app_audio_control_media_backward();
            break;

        case SPEAKER_CUSTOM_BT_LONG_PRESS_EVENT:
            app_speaker_ui_clear_pairing_recoder_event(true);
            break;

        case SPEAKER_UI_NORMAL_TO_WT_EVENT:
            app_speaker_ui_event_entry(SPEAKER_UI_NORMAL_TO_WT_EVENT);
            break;

        case SPEAKER_UI_ENTER_PAIRING_EVENT:
            app_speaker_ui_enter_pairing_mode_event(true);
            break;

        case SPEAKER_UI_FACTORY_RESET_EVENT:
            app_speaker_ui_reset_factory(true);
            break;

        default:
            break;
    }

    return;
}

static void app_speaker_ui_set_bt_super_state(SPEAKER_UI_STATE_E state)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (SPEAKER_IS_BT_AND_WIFI_DEVICE(app_speaker_ctrl->business_device_type))
    {
        app_speaker_ctrl->sub_btsuper_state = state;
    }
    else
    {
        app_speaker_ctrl->super_state = state;
    }
}

static bool app_speaker_ui_tws_is_connected(void)
 {
    app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();
    bool ret = false;

    if ((p_tws_info->connect_status == SPEAKER_ACL_CONNECTED) ||
            (p_tws_info->connect_status == SPEAKER_ACL_PROFILES_CONNECTED))
    {
        ret = true;
    }
    return ret;
}

static bool app_speaker_ui_has_bt_mobile_connected(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;
    bool ret = false;

    for(uint8_t device_id = 0; device_id < BT_REMOTE_DEVICE_NUM; device_id++)
    {
        p_remote_info = &p_bt_device->remote_info[device_id];
        if (p_remote_info->bredr_acl_state >= SPEAKER_ACL_CONNECTED)
        {
            ret = true;
        }
    }
    return ret;
}

static device_addr_t *app_speaker_get_connected_mobile_addr(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;
    device_addr_t *p_device_addr = NULL;
    uint8_t device_id = 0;

    for(; device_id < BT_REMOTE_DEVICE_NUM; device_id++)
    {
        p_remote_info = &p_bt_device->remote_info[device_id];
        if (p_remote_info->bredr_acl_state >= SPEAKER_ACL_CONNECTED)
        {
            p_device_addr = &p_remote_info->remote_addr;
            break;
        }
    }
    return p_device_addr;
}

static uint8_t app_speaker_ui_get_nvrecord_count(void)
{
    bt_bdaddr_t device_list[10];
    uint8_t count = 0;
    soundBtGetPairedDeviceList(device_list, 10, &count);
    return count;
}

static bool app_speaker_reconnect_mobile_by_nvrecord(bool is_first_mobile)
{
    bool ret = false;
    bt_bdaddr_t device_list[10];
    uint8_t count = 0;
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    soundBtGetPairedDeviceList(device_list, 10, &count);
    LOG_I("record count=%d", count);
    if (count == 0)
    {
        return ret;
    }
    if (is_first_mobile)
    {
        p_bt_device->reconnect_cnt = 1;
        if (soundBtConnectDevice(&device_list[0]))
        {
            ret = true;
        }
    }
    else if (count >1)
    {
        p_bt_device->reconnect_cnt++;
        device_addr_t *p_connected_addr = app_speaker_get_connected_mobile_addr();
        if (p_connected_addr == NULL)
        {
            if (soundBtConnectDevice(&device_list[1]))
            {
                ret = true;
            }
        }
        else if (memcmp((uint8_t *)&device_list[0], (uint8_t *)p_connected_addr, sizeof(device_addr_t)) == 0)
        {
            if (soundBtConnectDevice(&device_list[1]))
            {
                ret = true;
            }
        }
        else
        {
            if (soundBtConnectDevice(&device_list[0]))
            {
                ret = true;
            }
        }
    }
    return ret;
}

void app_speaker_bt_ui_common_sm(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    bool new_event_selected = false;
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    TRACE(2,"active_event=%d, super_state=%d", app_speaker_ctrl->active_event, app_speaker_ctrl->super_state);
    switch (app_speaker_ctrl->super_state)
    {
        case SPEAKER_UI_IDLE:
            goto speaker_ui_common_sm_end;
            break;

        case SPEAKER_UI_W4_TWS_DISCONNECT:
            if (action == SPEAKER_ACTION_TWS_DISCONNECTED)
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_BT_DISABLE;
                soundBtDisable();
            }
            break;

        case SPEAKER_UI_W4_CLEAR_PAIRING:
            if (app_speaker_ctrl->active_event == SPEAKER_UI_CLEAR_PAIRING_EVENT)
            {
                goto speaker_ui_common_sm_end;
            }
            break;

        case SPEAKER_UI_W4_ENTER_FREEMAN:
            app_speaker_ctrl->bt_device_info.mode_type = SPEAKER_BT_FREEMAN_MODE;
            if (status != SPEAKER_UI_NO_ERROR)
            {
                goto speaker_ui_common_sm_end;
            }
            else
            {
                if (app_speaker_ui_has_bt_mobile_connected())
                {
                    goto speaker_ui_common_sm_end;
                }

                if (app_speaker_ui_get_nvrecord_count() == 0)
                {
                    soundBtPairing();
                    goto speaker_ui_common_sm_end;
                }

                if (app_speaker_reconnect_mobile_by_nvrecord(true))
                {
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_MOBILE_CONNECTED;
                }
                else
                {
                    goto speaker_ui_common_sm_end;
                }
            }
            break;

        case SPEAKER_UI_W4_MOBILE_CONNECTED:
            if (action == SPEAKER_ACTION_MOBILE_CONNECTED)
            {
                if (app_speaker_ui_get_nvrecord_count() > 1)
                {
                    if (p_bt_device->reconnect_cnt < SPEAKERS_RECONNECT_MOBILE_MAX_TIMES)
                    {
                        if (app_speaker_reconnect_mobile_by_nvrecord(false))
                        {
                            app_speaker_ctrl->super_state = SPEAKER_UI_W4_MOBILE_CONNECTED;
                            break;
                        }
                    }
                    goto speaker_ui_common_sm_end;
                }
                else
                {
                    goto speaker_ui_common_sm_end;
                }
            }
            break;

        default:
            break;

        speaker_ui_common_sm_end:
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=app_speaker_bt_ui_common_sm, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_open_event_handler
 Description  : Handles actions and states related to open events
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
                uint8_t device_type
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_open_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status, uint8_t device_type)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I(" open event:action=%d, super_state=%d status=%d", action,
            app_speaker_ctrl->super_state, status);
    LOG_I("open event:device_type=%d, mode_type=%d, connect_status=%d, device_type=%d",
            app_speaker_ctrl->business_device_type, p_bt_device->mode_type,
            p_bt_device->tws_info.connect_status, device_type);
    LOG_I("open event:ready_mode_type=%d", p_bt_device->ready_mode_type);

    switch (app_speaker_ctrl->super_state)
    {
        case SPEAKER_UI_IDLE:
            if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
            {
                goto speaker_ui_open_sm_end;
            }
            if (app_speaker_ctrl->business_device_type == BT_DEVICE_TYPE)
            {
                soundEnableMultipoint();
                if (app_speaker_ctrl->config_open_reset_freeman_mode && (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE))
                {
                    LOG_I("open event:speaker Enter Freeman");
                    p_bt_device->mode_type = SPEAKER_BT_TWS2FREEMAN_MODE;
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
                    soundEnterFreeman();
                    break;
                }
                LOG_I("open event::speaker bt enable");
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_BT_ENABLE;
                soundBtEnable();
            }
            else if (app_speaker_ctrl->business_device_type == WIFI_DEVICE_TYPE)
            {
                //call wifi power on
#ifdef WIFI_SPEAKER_UI_ENABLE
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_AIRPLAY_PAIRING, 0);
                soundWifiPowerOn();
#endif
                app_speaker_ctrl->onoff_status = SPEAKER_OPENED_STATE;
                goto speaker_ui_open_sm_end;
            }
            else
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_ALL_DEVICE_READY;
                soundEnableMultipoint();
                if (app_speaker_ctrl->config_open_reset_freeman_mode && p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
                {
                    p_bt_device->mode_type = SPEAKER_BT_TWS2FREEMAN_MODE;
                    app_speaker_ctrl->sub_btsuper_state = SPEAKER_UI_W4_ENTER_FREEMAN;
                    soundEnterFreeman();
                }
                else
                {
                    app_speaker_ctrl->sub_btsuper_state = SPEAKER_UI_W4_BT_ENABLE;
                    soundBtEnable();
                }
                app_speaker_ctrl->sub_wifisuper_state = SPEAKER_UI_W4_SM_STOP;
                //call wifi power on
#ifdef WIFI_SPEAKER_UI_ENABLE
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_AIRPLAY_PAIRING, 0);
                soundWifiPowerOn();
#endif
            }
            break;

        case SPEAKER_UI_W4_ENTER_FREEMAN:
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
            LOG_I("SPEAKER_UI_W4_BT_ENABLE");
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_BT_ENABLE;
            soundBtEnable();
            break;

        case SPEAKER_UI_W4_BT_ENABLE:
            {
                /* The initial mode may be tws, but the connection to tws fails(reason 0xf),
                 * and auto enter the freeman mode.
                 */
                if (p_bt_device->ready_mode_type == SPEAKER_BT_FREEMAN_MODE)
                {
                    LOG_I("mode_type:%d => 1", p_bt_device->mode_type);
                    p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                }

                uint8_t count = app_speaker_ui_get_nvrecord_count();
                LOG_I("nv count=%d", count);
                if (count == 0)
                {
                    soundBtPairing();
                    LOG_I("speakerEnterFreemana1");
                }
                goto speaker_ui_open_sm_end;
            }
            break;

        case SPEAKER_UI_W4_ALL_DEVICE_READY:
            if (device_type == BT_DEVICE_TYPE)
            {
                if (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_ENTER_FREEMAN)
                {
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_ENABLE);
                    soundBtEnable();
                }
                else if (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_BT_ENABLE)
                {
                    if (app_speaker_ui_get_nvrecord_count() == 0)
                    {
                        LOG_I("nv count=0 enter pairing mode");
                        soundBtPairing();
                    }
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_SM_STOP);
                }
            }
 
            if ((app_speaker_ctrl->sub_wifisuper_state == SPEAKER_UI_W4_SM_STOP) &&
                (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_SM_STOP))
            {
                goto speaker_ui_open_sm_end;
            }
            break;

        default:
            app_speaker_bt_ui_common_sm(action, status);
            break;

        speaker_ui_open_sm_end:
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            app_speaker_ctrl->onoff_status = SPEAKER_OPENED_STATE;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=open event, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d, sub_bt=%d, sub_wifi=%d ", super_state_enter, app_speaker_ctrl->super_state,
                app_speaker_ctrl->sub_btsuper_state, app_speaker_ctrl->sub_wifisuper_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_close_event_handler
 Description  : Handles actions and states related to close events
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
                uint8_t device_type
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_close_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status, uint8_t device_type)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I("close event:action=%d, super_state=%d status=%d", action,
            app_speaker_ctrl->super_state, status);
    LOG_I("close event:device_type=%d, mode_type=%d, connect_status=%d, device_type=%d",
            app_speaker_ctrl->business_device_type,
            p_bt_device->mode_type,
            p_tws_info->connect_status,
            device_type);

    switch (app_speaker_ctrl->super_state)
    {
        case SPEAKER_UI_IDLE:
            if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
            {
                //if zuwang,tui cu zu wang mo shi  //caobin
            }

            if (app_speaker_ctrl->business_device_type == BT_DEVICE_TYPE)
            {
                if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
                {
                    app_speaker_ui_sync_active_event(app_speaker_ctrl->active_event);
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_DISABLE);
                    soundBtDisable();
                }
                else if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
                {
                    p_bt_device->mode_type = SPEAKER_BT_TWS2FREEMAN_MODE;
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_ENTER_FREEMAN);
                    soundEnterFreeman();
                    break;
                }
                else
                {
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_DISABLE);
                    soundBtDisable();
                }
            }
            else if (app_speaker_ctrl->business_device_type == WIFI_DEVICE_TYPE)
            {
#ifdef WIFI_SPEAKER_UI_ENABLE
                speakerWifiPowerOff();
#endif
                app_speaker_ctrl->onoff_status = SPEAKER_SHOUTED_STATE;
                goto speaker_ui_close_sm_end;
            }
            else
            {
                if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
                {
                    app_speaker_ui_sync_active_event(app_speaker_ctrl->active_event);
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_DISABLE);
                    soundBtDisable();
                }
                else if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
                {
                    p_bt_device->mode_type = SPEAKER_BT_TWS2FREEMAN_MODE;
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_ENTER_FREEMAN);
                    soundEnterFreeman();
                }
                else
                {
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_DISABLE);
                    soundBtDisable();
                }
#ifdef WIFI_SPEAKER_UI_ENABLE
                speakerWifiPowerOff();
                app_speaker_ctrl->sub_wifisuper_state = SPEAKER_UI_W4_SM_STOP;
#endif
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_ALL_DEVICE_READY;
            }
            break;

        case SPEAKER_UI_W4_BT_DISABLE:
            app_speaker_ctrl->onoff_status = SPEAKER_SHOUTED_STATE;
            goto speaker_ui_close_sm_end;
            break;

        case SPEAKER_UI_W4_ENTER_FREEMAN:
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
            app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_DISABLE);
            soundBtDisable();
            break;

        case SPEAKER_UI_W4_ALL_DEVICE_READY:
            if (device_type == BT_DEVICE_TYPE)
            {
                if (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_ENTER_FREEMAN)
                {
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_DISABLE);
                    soundBtDisable();
                }
                else if (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_BT_DISABLE)
                {
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_SM_STOP);
                }
            }
            // check bt and wifi devices ready
            if (app_speaker_ctrl->sub_wifisuper_state == SPEAKER_UI_W4_SM_STOP &&
                    app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_SM_STOP)
            {
                app_speaker_ctrl->onoff_status = SPEAKER_SHOUTED_STATE;
                goto speaker_ui_close_sm_end;
            }
            break;

        default:
            app_speaker_bt_ui_common_sm(action, status);
            break;

        speaker_ui_close_sm_end:
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=close event, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d, sub_bt=%d, sub_wifi=%d ", super_state_enter, app_speaker_ctrl->super_state,
                app_speaker_ctrl->sub_btsuper_state, app_speaker_ctrl->sub_wifisuper_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_freeman_to_tws_event_handler
 Description  : Handles actions and states related to freeman2tws events
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_speaker_ui_freeman_to_tws_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I("freeman to tws:action=%d, super_state=%d status=%d", action, app_speaker_ctrl->super_state, status);
    LOG_I("freeman to tws:device_type=%d, mode_type=%d, connect_status=%d",
            app_speaker_ctrl->business_device_type,
            p_bt_device->mode_type,
            p_tws_info->connect_status);

    switch (app_speaker_ctrl->super_state)
    {
        case SPEAKER_UI_IDLE:
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_START, 0);
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN2TWS_MODE;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_DISCOVERY;
            speaker_adv_handle_start_init();
            speaker_adv_handle_start_adv_timer(10000);
            speaker_adv_handle_ble_adv_start(SPEAKER_DISCOVERY_ADV);
            speaker_adv_handle_scan_device_start(true);
            break;

        case SPEAKER_UI_W4_DISCOVERY:
            if (status == SPEAKER_UI_NO_ERROR)
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_FORMATION;
                speaker_adv_handle_start_adv_timer(10000);
                speaker_adv_handle_ble_adv_start(SPEAKER_FORMATION_ADV);
            }
            else
            {
                p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                goto speaker_ui_freeman_to_tws_sm_end;
            }
            break;
        case SPEAKER_UI_W4_TWS_FORMATION:
            if (status != SPEAKER_UI_NO_ERROR)
            {
                p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                goto speaker_ui_freeman_to_tws_sm_end;
            }
            else
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_TWS_MODE;
            }
            break;
        case SPEAKER_UI_W4_ENTER_TWS_MODE:
            if (p_tws_info->connect_status < SPEAKER_ACL_CONNECTED)
            {
                speaker_adv_handle_start_adv_timer(6000);
                speaker_adv_handle_ble_adv_start(SPEAKER_PERHANDLE_ADV);
                p_bt_device->mode_type = SPEAKER_BT_TWS_MODE;
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_PREHANDLE;
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END, 0);
                SPEAKER_UI_TYPE_E front_evt;
                SPEAKER_UI_ERROR_E status = app_speaker_ui_event_queue_get_front(&front_evt);

                if (SPEAKER_UI_NO_ERROR == status)
                {
                    if ((front_evt == SPEAKER_UI_FREEMAN2BIS_EVENT) ||(front_evt == SPEAKER_UI_TWS2BIS_EVENT))
                    {
                        goto speaker_ui_freeman_to_tws_sm_end;
                    }
                }
            }
            break;
        case SPEAKER_UI_W4_TWS_PREHANDLE:
            if (app_speaker_ui_tws_is_connected())
            {
                goto speaker_ui_freeman_to_tws_sm_end;
            }
            if (status != SPEAKER_UI_NO_ERROR)
            {
                goto speaker_ui_freeman_to_tws_sm_end;
            }
            else
            {
                speaker_adv_handle_start_adv_timer(6000);
                soundBtConnectTws();
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_CONNECT;
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END, 0);

                p_tws_info->tws_reconnect_cnt = 0;
                speaker_adv_handle_scan_device_stop();
                speaker_adv_handle_send_data_stop();
                LOG_I("freeman to tws:mode_type=%d, connect_status=%d", p_bt_device->mode_type, p_tws_info->connect_status);
            }
            break;
        case SPEAKER_UI_W4_TWS_CONNECT:
            p_bt_device->mode_type = SPEAKER_BT_TWS_MODE;
            speaker_adv_handle_stop_adv_timer();
            if (status != SPEAKER_UI_NO_ERROR)
            {
                if (status == SPEAKER_UI_NOT_ACCEPT)
                {
                    /* currently entering freeman mode */
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
                    break;
                }

                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_CONNECT;
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END, 0);
                if (++p_tws_info->tws_reconnect_cnt < SPEAKER_ENTER_TWS_MODE_RECONNECT_TWS_MAX_TIMES)
                {
                    speaker_adv_handle_start_adv_timer(6000);
                    soundBtConnectTws();
                }
                else
                {
                    p_bt_device->mode_type = SPEAKER_BT_FREEMAN2SHARE_MODE;
                    goto speaker_ui_freeman_to_tws_sm_end;
                }
            }
            else
            {
                goto speaker_ui_freeman_to_tws_sm_end;
            }
            break;

        case SPEAKER_UI_W4_ENTER_FREEMAN:
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
            goto speaker_ui_freeman_to_tws_sm_end;
            break;

        default:
            break;

        speaker_ui_freeman_to_tws_sm_end:
            LOG_I("freeman to tws:mode_type=%d, connect_status=%d",
                    p_bt_device->mode_type,
                    p_tws_info->connect_status);
            if (p_bt_device->mode_type == SPEAKER_BT_FREEMAN2TWS_MODE)
            {
                if (p_tws_info->connect_status == SPEAKER_ACL_CONNECTED)
                {
                    soundBtDisconnectDevice((const bt_bdaddr_t *)&p_tws_info->twsaddr);
                }
                if (p_bt_device->ready_mode_type == SPEAKER_BT_TWS_MODE)
                {
                    soundEnterFreeman();
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
                    break;
                }
                else
                {
                    p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                }
            }
            speaker_adv_handle_scan_device_stop();
            speaker_adv_handle_stop_adv_timer();
            speaker_adv_handle_send_data_stop();
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=freeman to tws, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_freeman_to_bis_event_handler
 Description  : Handles actions and states related to freeman2bis events
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_speaker_ui_freeman_to_bis_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I("freeman to bis:action=%d, super_state=%d status=%d", action, app_speaker_ctrl->super_state, status);

    switch (action)
    {
        case SPEAKER_ACTION_IDLE:
            if (p_bt_device->ready_mode_type == SPEAKER_BT_BIS_MODE)
            {
                goto speaker_ui_freeman_to_bis_sm_end;
            }
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_BIS_MODE_START, 0);
            speaker_adv_handle_scan_device_stop();
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_BIS;
            if (soundEnterBis() == false)
            {
                goto speaker_ui_freeman_to_bis_sm_end;
            }
            break;
        case SPEAKER_ACTION_ENTER_BIS:
            soundBtCloseAccessMode(true);
            p_bt_device->mode_type = SPEAKER_BT_BIS_MODE;
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_BIS_MODE_END, 0);
            goto speaker_ui_freeman_to_bis_sm_end;
            break;

        default:
            break;
        speaker_ui_freeman_to_bis_sm_end:
            LOG_I("freeman to bis:mode_type=%d", p_bt_device->mode_type);
            if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
            {
                speaker_adv_handle_register_adv_report();
                app_speaker_enter_bis_state_handle(SPEAKER_ENTER_BIS_IDLE);
                speaker_adv_handle_notify_nearby_devices(SPEAKER_BT_BIS_MODE, false, true);
            }
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=app_speaker_ui_freeman_to_bis_event_handler, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_freeman_to_share_event_handler
 Description  : Handles actions and states related to freeman2share events
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/9/18
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_speaker_ui_freeman_to_share_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I("freeman to share:action=%d, super_state=%d status=%d", action, app_speaker_ctrl->super_state, status);

    switch (app_speaker_ctrl->super_state)
    {
        case SPEAKER_UI_IDLE:
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_SHARE_MODE_START, 0);
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN2SHARE_MODE;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_DISCOVERY;
            soundBtCloseAccessMode(true);
            speaker_adv_handle_start_init();
            speaker_adv_handle_start_adv_timer(10000);
            speaker_adv_handle_ble_adv_start(SPEAKER_DISCOVERY_ADV);
            speaker_adv_handle_scan_device_start(true);
            break;

        case SPEAKER_UI_W4_DISCOVERY:
            if (status == SPEAKER_UI_NO_ERROR)
            {
                if (speaker_adv_handle_entry_bis_mode_need())
                {
                    goto speaker_ui_freeman_to_share_sm_end;
                }
                else
                {
                    soundBtCloseAccessMode(false);
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_FORMATION;
                    speaker_adv_handle_start_adv_timer(10000);
                    speaker_adv_handle_ble_adv_start(SPEAKER_FORMATION_ADV);
                }
            }
            else
            {
                soundBtCloseAccessMode(false);
                goto speaker_ui_freeman_to_share_sm_end;
            }
            break;
        case SPEAKER_UI_W4_TWS_FORMATION:
            if (status == SPEAKER_UI_NO_ERROR)
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_TWS_MODE;
            }
            else
            {
                p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                goto speaker_ui_freeman_to_share_sm_end;
            }
            break;
        case SPEAKER_UI_W4_ENTER_TWS_MODE:
            p_bt_device->mode_type = SPEAKER_BT_TWS_MODE;
            if (speaker_adv_handle_entry_bis_mode_need())
            {
                goto speaker_ui_freeman_to_share_sm_end;
            }
            else
            {
                speaker_adv_handle_start_adv_timer(6000);
                speaker_adv_handle_ble_adv_start(SPEAKER_PERHANDLE_ADV);
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_PREHANDLE;
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END, 0);
                SPEAKER_UI_TYPE_E front_evt;
                SPEAKER_UI_ERROR_E status = app_speaker_ui_event_queue_get_front(&front_evt);

                if ((SPEAKER_UI_NO_ERROR == status) && \
                        ((front_evt == SPEAKER_UI_FREEMAN2BIS_EVENT) || \
                        (front_evt == SPEAKER_UI_TWS2BIS_EVENT)))
                {
                    goto speaker_ui_freeman_to_share_sm_end;
                }
            }
            break;
        case SPEAKER_UI_W4_TWS_PREHANDLE:
            if ((p_tws_info->connect_status == SPEAKER_ACL_PROFILES_CONNECTED))
            {
                goto speaker_ui_freeman_to_share_sm_end;
            }
            // if (speaker_adv_handle_entry_bis_mode_need())
            // {
            //     goto speaker_ui_freeman_to_share_sm_end;
            // }
            if (status != SPEAKER_UI_NO_ERROR)
            {
                goto speaker_ui_freeman_to_share_sm_end;
            }
            else
            {
                speaker_adv_handle_scan_device_stop();
                speaker_adv_handle_scan_device_start(false);
                speaker_adv_handle_start_adv_timer(6000);
                if ((p_tws_info->connect_status < SPEAKER_ACL_CONNECTED))
                {
                    soundBtConnectTws();
                }
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_CONNECT;
                p_tws_info->tws_reconnect_cnt = 0;
                LOG_I("freeman to share:mode_type=%d, connect_status=%d", p_bt_device->mode_type, p_tws_info->connect_status);
            }
            break;

        case SPEAKER_UI_W4_TWS_CONNECT:
            speaker_adv_handle_stop_adv_timer();

            if (status != SPEAKER_UI_NO_ERROR)
            {
                if ((speaker_adv_handle_entry_bis_mode_need()) ||
                        (app_speaker_ui_event_has_been_queued(SPEAKER_UI_TWS2BIS_EVENT)))
                {
                    goto speaker_ui_freeman_to_share_sm_end;
                }
                if (status == SPEAKER_UI_NOT_ACCEPT)
                {
                    /* currently entering freeman mode */
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
                    break;
                }

                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_CONNECT;
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END, 0);
                if (++p_tws_info->tws_reconnect_cnt < SPEAKER_ENTER_TWS_MODE_RECONNECT_TWS_MAX_TIMES)
                {
                    speaker_adv_handle_start_adv_timer(6000);
                    soundBtConnectTws();
                }
                else
                {
                    goto speaker_ui_freeman_to_share_sm_end;
                }
            }
            else
            {
                goto speaker_ui_freeman_to_share_sm_end;
            }
            break;

        case SPEAKER_UI_W4_ENTER_FREEMAN:
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
            goto speaker_ui_freeman_to_share_sm_end;
            break;

        default:
            break;
        speaker_ui_freeman_to_share_sm_end:
            LOG_I("freeman to share:mode_type=%d, connect_status=%d",
                    p_bt_device->mode_type,
                    p_tws_info->connect_status);
            if (speaker_adv_handle_entry_bis_mode_need())
            {
                if (p_bt_device->ready_mode_type == SPEAKER_BT_TWS_MODE)
                {
                    if (p_tws_info->connect_status < SPEAKER_ACL_CONNECTED)
                    {
                        soundEnterFreeman();
                        app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
                        break;
                    }
                    else
                    {
                        app_speaker_ui_tws_to_bis_event();
                    }
                }
                else
                {
                    p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                    app_speaker_ui_freeman_to_bis_event();
                }
            }
            else
            {
                if ((p_bt_device->ready_mode_type == SPEAKER_BT_TWS_MODE) && \
                    (p_tws_info->connect_status < SPEAKER_ACL_CONNECTED) && \
                    (app_speaker_ui_event_has_been_queued(SPEAKER_UI_TWS2BIS_EVENT)))
                {
                    soundEnterFreeman();
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
                    break;
                }
            }

            if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && \
                    (p_tws_info->connect_status >= SPEAKER_ACL_CONNECTED))
            {
                if (speaker_adv_handle_get_tws_config_role() == SPEAKER_ROLE_SLAVE)
                {
                    speaker_adv_handle_scan_device_stop();
                    speaker_adv_handle_send_data_stop();
                }
                else
                {
                    speaker_adv_handle_scan_device_start(false);
                    speaker_adv_handle_stop_adv_timer();
                    speaker_adv_handle_notify_nearby_devices(SPEAKER_BT_TWS_MODE, false, true);
                }
            }
            else
            {
                speaker_adv_handle_scan_device_stop();
                speaker_adv_handle_stop_adv_timer();
                speaker_adv_handle_send_data_stop();
            }
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=freeman to share, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

/*****************************************************************************
 Prototype    : app_ibrt_ui_tws_to_freeman_event_handler
 Description  : Handles actions and states related to tws2freeman events
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_speaker_tws_to_freeman_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I("tws2freeman:action=%d, super_state=%d status=%d", action, app_speaker_ctrl->super_state, status);

    switch (action)
    {
        case SPEAKER_ACTION_IDLE:
            speaker_adv_handle_scan_device_stop();
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_FREEMAN_MODE_START, 0);
            app_speaker_ui_sync_active_event(app_speaker_ctrl->active_event);
            p_bt_device->mode_type = SPEAKER_BT_TWS2FREEMAN_MODE;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
            soundEnterFreeman();
            break;
        case SPEAKER_ACTION_ENTER_FREEMAN:
            {
                bool is_reconnecting = false;
                p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_FREEMAN_MODE_END, 0);

                if (app_speaker_ui_has_bt_mobile_connected())
                {
                    goto speaker_ui_tws2freeman_sm_end;
                }
                if (app_speaker_ui_get_nvrecord_count() == 0)
                {
                    soundBtPairing();
                    goto speaker_ui_tws2freeman_sm_end;
                }

                is_reconnecting = app_speaker_reconnect_mobile_by_nvrecord(true);
                if (is_reconnecting)
                {
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_MOBILE_CONNECTED;
                }
                else
                {
                    goto speaker_ui_tws2freeman_sm_end;
                }
            }
            break;

        default:
            app_speaker_bt_ui_common_sm(action, status);
            break;

        speaker_ui_tws2freeman_sm_end:
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=tws2freeman, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_tws_to_bis_event_handler
 Description  : Handles actions and states related to tws2bis events
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_speaker_ui_tws_to_bis_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I("tws2bis:action=%d, super_state=%d status=%d", action, app_speaker_ctrl->super_state, status);

    switch (action)
    {
        case SPEAKER_ACTION_IDLE:
            if (p_bt_device->mode_type == SPEAKER_BT_FREEMAN_MODE)
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_BIS;
                if (soundEnterBis() == false)
                {
                    goto speaker_ui_tws_to_bis_sm_end;
                }
                break;
            }
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_BIS_MODE_START, 0);
            speaker_adv_handle_scan_device_stop();
            app_speaker_ui_sync_active_event(app_speaker_ctrl->active_event);
            p_bt_device->mode_type = SPEAKER_BT_TWS2FREEMAN_MODE;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
            soundEnterFreeman();
            break;
        case SPEAKER_ACTION_ENTER_FREEMAN:
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_BIS;
            if (soundEnterBis() == false)
            {
                goto speaker_ui_tws_to_bis_sm_end;
            }
            break;
        case SPEAKER_UI_W4_ENTER_BIS:
            soundBtCloseAccessMode(true);
            p_bt_device->mode_type = SPEAKER_BT_BIS_MODE;
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_BIS_MODE_END, 0);
            goto speaker_ui_tws_to_bis_sm_end;
            break;

        default:
            break;
        speaker_ui_tws_to_bis_sm_end:
            LOG_I("tws2bis:mode_type=%d", p_bt_device->mode_type);
            if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
            {
                speaker_adv_handle_register_adv_report();
                app_speaker_enter_bis_state_handle(SPEAKER_ENTER_BIS_IDLE);
                speaker_adv_handle_notify_nearby_devices(SPEAKER_BT_BIS_MODE, false, true);
            }
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=tws2bis, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_bis_to_freeman_event_handler
 Description  : Handles actions and states related to bis2freeman events
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_speaker_ui_bis_to_freeman_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I("bis2freeman:action=%d, super_state=%d status=%d", action, app_speaker_ctrl->super_state, status);

    switch (action)
    {
        case SPEAKER_ACTION_IDLE:
            soundBtCloseAccessMode(false);
            speaker_adv_handle_deregister_adv_report();
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_FREEMAN_MODE_START, 0);
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
            soundEnterFreeman();
            break;
        case SPEAKER_ACTION_ENTER_FREEMAN:
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_FREEMAN_MODE_END, 0);
            goto speaker_ui_bis_to_freeman_sm_end;
            break;

        default:
            break;
        speaker_ui_bis_to_freeman_sm_end:
            LOG_I("bis2freeman:mode_type=%d", p_bt_device->mode_type);
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            app_speaker_enter_bis_state_handle(SPEAKER_EXIT_BIS_MODE);
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=bis2freeman, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_bis_to_tws_event_handler
 Description  : Handles actions and states related to bis2tws events
                (Note:Reseved, Not yet implemented)
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_speaker_ui_bis_to_tws_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    uint8_t mode_type_enter = p_bt_device->mode_type;
    bool new_event_selected = false;
    LOG_I("bis2tws:action=%d, super_state=%d status=%d", action, app_speaker_ctrl->super_state, status);

    switch (action)
    {
        case SPEAKER_ACTION_IDLE:
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
            p_bt_device->mode_type = SPEAKER_BT_BIS2FREEMAN_MODE;
            soundEnterFreeman();
            break;
        case SPEAKER_ACTION_ENTER_FREEMAN:
            if (mode_type_enter != SPEAKER_BT_BIS2FREEMAN_MODE)
            {
                LOG_I("bis2tws:mode_type_enter=%d, run complete!", mode_type_enter);
                p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                goto speaker_ui_bis_to_tws_sm_end;
            }

            app_speaker_enter_bis_state_handle(SPEAKER_EXIT_BIS_MODE);

            if (status == SPEAKER_UI_NO_ERROR)
            {
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_START, 0);
                p_bt_device->mode_type = SPEAKER_BT_FREEMAN2TWS_MODE;
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_DISCOVERY;
                speaker_adv_handle_start_init();
                speaker_adv_handle_start_adv_timer(10000);
                speaker_adv_handle_ble_adv_start(SPEAKER_DISCOVERY_ADV);
                speaker_adv_handle_scan_device_start(true);
            }
            else
            {
                p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                goto speaker_ui_bis_to_tws_sm_end;
            }
            break;
        case SPEAKER_ACTION_SHARE_DISCOVERY:
            if (status == SPEAKER_UI_NO_ERROR)
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_FORMATION;
                speaker_adv_handle_start_adv_timer(10000);
                speaker_adv_handle_ble_adv_start(SPEAKER_FORMATION_ADV);
            }
            else
            {
                p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                goto speaker_ui_bis_to_tws_sm_end;
            }
            break;
        case SPEAKER_ACTION_TWS_FORMATION:
            if (status == SPEAKER_UI_NO_ERROR)
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_PREHANDLE;
                speaker_adv_handle_start_adv_timer(6000);
                speaker_adv_handle_ble_adv_start(SPEAKER_PERHANDLE_ADV);
            }
            else
            {
                p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                goto speaker_ui_bis_to_tws_sm_end;
            }
            break;
        case SPEAKER_ACTION_TWS_PREHANDLE:
            if (app_speaker_ui_tws_is_connected())
            {
                p_bt_device->mode_type = SPEAKER_BT_TWS_MODE;
                goto speaker_ui_bis_to_tws_sm_end;
            }

            if (status == SPEAKER_UI_NO_ERROR)
            {
                if (p_bt_device->ready_mode_type == SPEAKER_BT_TWS_MODE)
                {
                    speaker_adv_handle_start_adv_timer(6000);
                    soundBtConnectTws();
                    p_bt_device->mode_type = SPEAKER_BT_TWS_MODE;
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_CONNECT;
                    app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END, 0);
                }
                else
                {
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_TWS_MODE;
                }
                p_tws_info->tws_reconnect_cnt = 0;
                speaker_adv_handle_scan_device_stop();
                speaker_adv_handle_send_data_stop();
                LOG_I("bis to tws:mode_type=%d, connect_status=%d", p_bt_device->mode_type, p_tws_info->connect_status);
            }
            else
            {
                goto speaker_ui_bis_to_tws_sm_end;
            }
            break;
        case SPEAKER_ACTION_W4_ENTER_TWS_MODE:
            if (p_tws_info->connect_status == SPEAKER_ACL_CONNECTED)
            {
                speaker_adv_handle_start_adv_timer(6000);
                soundBtConnectTws();
                p_bt_device->mode_type = SPEAKER_BT_TWS_MODE;
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_CONNECT;
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END, 0);
            }
            break;
        case SPEAKER_ACTION_TWS_CONNECTE_SIG:
            p_bt_device->mode_type = SPEAKER_BT_TWS_MODE;
            speaker_adv_handle_stop_adv_timer();
            if (status != SPEAKER_UI_NO_ERROR)
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_TWS_CONNECT;
                app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_TWS_MODE_END, 0);
                if (++p_tws_info->tws_reconnect_cnt < SPEAKER_ENTER_TWS_MODE_RECONNECT_TWS_MAX_TIMES)
                {
                    speaker_adv_handle_start_adv_timer(6000);
                    soundBtConnectTws();
                }
                else
                {
                    p_bt_device->mode_type = SPEAKER_BT_FREEMAN2TWS_MODE;
                    goto speaker_ui_bis_to_tws_sm_end;
                }
            }
            else
            {
                goto speaker_ui_bis_to_tws_sm_end;
            }
            break;

        default:
            break;
        speaker_ui_bis_to_tws_sm_end:
            LOG_I("bis2tws:mode_type=%d, connect_status=%d",
                   p_bt_device->mode_type, p_tws_info->connect_status);
            LOG_I("bis2tws:ready_mode_type=%d", p_bt_device->ready_mode_type);
            if (p_bt_device->mode_type == SPEAKER_BT_FREEMAN2TWS_MODE)
            {
                if (p_tws_info->connect_status == SPEAKER_ACL_CONNECTED)
                {
                    soundBtDisconnectDevice((const bt_bdaddr_t *)&p_tws_info->twsaddr);
                }

                if (p_bt_device->ready_mode_type == SPEAKER_BT_TWS_MODE)
                {
                    LOG_I("bis2tws:error status, enter freeman!");
                    soundEnterFreeman();
                    app_speaker_ctrl->super_state = SPEAKER_UI_W4_ENTER_FREEMAN;
                    break;
                }
                else
                {
                    p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                }
            }
            speaker_adv_handle_scan_device_stop();
            speaker_adv_handle_stop_adv_timer();
            speaker_adv_handle_send_data_stop();
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=bis2tws, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_factory_reset_event_handler
 Description  : Clear the pairing record of Bluetooth mode, WiFi mode,
                and TWS mode and shut down
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/27
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
bool app_speaker_ui_factory_reset_common_handler(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    bool end_handler = false;
    if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
    {
        p_bt_device->mode_type = SPEAKER_BT_TWS2FREEMAN_MODE;
        app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_ENTER_FREEMAN);
        soundEnterFreeman();
    }
    else if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
    {
        p_bt_device->mode_type = SPEAKER_BT_BIS2FREEMAN_MODE;
        app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_ENTER_FREEMAN);
        soundEnterFreeman();
    }
    else
    {
        if (app_speaker_ui_has_bt_mobile_connected() || app_speaker_ui_tws_is_connected())
        {
            app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_DISABLE);
            soundBtDisable();
        }
        else
        {
            if (app_speaker_ui_get_nvrecord_count())
            {
                soundBtCleanPairedDeviceList();
            }
            if (p_bt_device->access_mode != SPEAK_BT_GENERAL_ACCESSIBLE)
            {
                soundBtPairing();
            }
            app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_SM_STOP);
            end_handler = true;
        }
    }
    return end_handler;
}

void app_speaker_ui_factory_reset_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status, uint8_t device_type)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I("factory reset:action=%d, super_state=%d status=%d", action, app_speaker_ctrl->super_state, status);

    switch (app_speaker_ctrl->super_state)
    {
        case SPEAKER_UI_IDLE:
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_RESET_FACTORY_START, 0);
            if (app_speaker_ctrl->business_device_type == BT_DEVICE_TYPE)
            {
                if (app_speaker_ui_factory_reset_common_handler())
                {
                    goto speaker_ui_factory_reset_sm_end;
                }
            }
            else if (app_speaker_ctrl->business_device_type == WIFI_DEVICE_TYPE)
            {
                //call wifi power off
#ifdef WIFI_SPEAKER_UI_ENABLE
                speakerWifiPowerOff();
#endif
                app_speaker_ctrl->onoff_status = SPEAKER_OPENED_STATE;
                goto speaker_ui_factory_reset_sm_end;
            }
            else
            {
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_ALL_DEVICE_READY;
                app_speaker_ui_factory_reset_common_handler();
                //call wifi power off
#ifdef WIFI_SPEAKER_UI_ENABLE
                speakerWifiPowerOff();
#endif
            }
            break;
        case SPEAKER_UI_W4_ENTER_FREEMAN:
            p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
            if (app_speaker_ui_factory_reset_common_handler())
            {
                goto speaker_ui_factory_reset_sm_end;
            }
            break;
        case SPEAKER_UI_W4_BT_DISABLE:
            soundBtCleanPairedDeviceList();
            app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_ENABLE);
            soundBtEnable();
            break;

        case SPEAKER_UI_W4_BT_ENABLE:
            soundBtPairing();
            goto speaker_ui_factory_reset_sm_end;
            break;

        case SPEAKER_UI_W4_ALL_DEVICE_READY:
            // bt device event handle
            if (device_type == BT_DEVICE_TYPE)
            {
                if (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_ENTER_FREEMAN)
                {
                    p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
                    app_speaker_ui_factory_reset_common_handler();
                }
                else if (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_BT_DISABLE)
                {
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_ENABLE);
                    soundBtEnable();
                }
                else if (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_BT_ENABLE)
                {
                    soundBtPairing();
                    app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_SM_STOP);
                }
            }

            // check bt and wifi devices ready
            if ((app_speaker_ctrl->sub_wifisuper_state == SPEAKER_UI_W4_SM_STOP) && (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_SM_STOP))
            {
                goto speaker_ui_factory_reset_sm_end;
            }
            break;

        default:
            break;
        speaker_ui_factory_reset_sm_end:
            LOG_I("factory reset:mode_type=%d", p_bt_device->mode_type);
            app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_RESET_FACTORY_END, 0);
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=factory reset, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_normal_to_wt_event_handler
 Description  : bt normal switch to walkie talkie mode,
 Input        : SPEAKER_ACTION_E action
                SPEAKER_UI_ERROR_E status
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/7/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void app_speaker_ui_normal_to_wt_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    uint8_t super_state_enter = app_speaker_ctrl->super_state;
    bool new_event_selected = false;
    LOG_I("app_speaker_ui_normal_to_wt_event_handler:action=%d, super_state=%d status=%d", action, app_speaker_ctrl->super_state, status);

    switch (app_speaker_ctrl->super_state)
    {
        case SPEAKER_ACTION_IDLE:
            if (app_speaker_ctrl->business_device_type == BT_DEVICE_TYPE)
            {
                if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
                {
                    app_speaker_ui_sync_active_event(app_speaker_ctrl->active_event);
                }
                app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_DISABLE);
                soundBtDisable();
            }
            else if (app_speaker_ctrl->business_device_type == WIFI_DEVICE_TYPE)
            {
#ifdef WIFI_SPEAKER_UI_ENABLE
                speakerWifiPowerOff();
#endif
                app_speaker_ctrl->onoff_status = SPEAKER_SHOUTED_STATE;
                goto normal_to_wt_end;
            }
            else
            {
                if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
                {
                    app_speaker_ui_sync_active_event(app_speaker_ctrl->active_event);
                }
                app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_BT_DISABLE);
                soundBtDisable();

#ifdef WIFI_SPEAKER_UI_ENABLE
                speakerWifiPowerOff();
                app_speaker_ctrl->sub_wifisuper_state = SPEAKER_UI_W4_SM_STOP;
#endif
                app_speaker_ctrl->super_state = SPEAKER_UI_W4_ALL_DEVICE_READY;
            }
            break;

        case SPEAKER_UI_W4_BT_DISABLE:
            goto normal_to_wt_end;
            break;

        case SPEAKER_UI_W4_ALL_DEVICE_READY:
            // bt device event handle
            if (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_BT_DISABLE)
            {
                app_speaker_ui_set_bt_super_state(SPEAKER_UI_W4_SM_STOP);
            }
            // wifi device event handle reseved

            // check bt and wifi devices ready
            if ((app_speaker_ctrl->sub_wifisuper_state == SPEAKER_UI_W4_SM_STOP) && (app_speaker_ctrl->sub_btsuper_state == SPEAKER_UI_W4_SM_STOP))
            {
                goto normal_to_wt_end;
            }
            break;

        default:
            break;

        normal_to_wt_end:
            //call switch to wt function    caobin
            app_speaker_ctrl->sm_running = false;
            app_speaker_ctrl->super_state = SPEAKER_UI_W4_SM_STOP;
            new_event_selected = app_speaker_ui_execute_pending_event();
            break;
    }

    if (!new_event_selected)
    {
        LOG_I("entry=app_speaker_ui_normal_to_wt_event_handler, action=%d, status=0x%x", action, status);
        LOG_I("enter=%d, exit=%d", super_state_enter, app_speaker_ctrl->super_state);
    }
}

bool app_speaker_false_trigger_protect(SPEAKER_UI_TYPE_E evt_type)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    bool ret = false;
    if (app_speaker_ctrl->active_event == evt_type)
    {
        switch(evt_type)
        {
            case SPEAKER_UI_OPEN_EVENT:
            case SPEAKER_UI_CLOSE_EVENT:
            case SPEAKER_UI_FREEMAN2TWS_EVENT:
            case SPEAKER_UI_FREEMAN2BIS_EVENT:
            case SPEAKER_UI_TWS2FREEMAN_EVENT:
            case SPEAKER_UI_TWS2BIS_EVENT:
            case SPEAKER_UI_BIS2FREEMAN_EVENT:
            case SPEAKER_UI_BIS2TWS_EVENT:
            case SPEAKER_UI_NORMAL_TO_WT_EVENT:
            case SPEAKER_UI_FACTORY_RESET_EVENT:
                    ret = true;
                    break;
                default :
                    break;
        }
    }
    return ret;
}

void app_speaker_ui_start_resumes_event_timer(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    speaker_adv_handle_stop_adv_timer();
    speaker_adv_handle_start_adv_timer(1500);
    app_speaker_ctrl->hfp_pending_event = true;
}

bool app_speaker_ui_bt_is_calling_state(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;
    bool ret = false;
    for (uint8_t id = 0; id < BT_REMOTE_DEVICE_NUM; id++)
    {
        p_remote_info = &p_bt_device->remote_info[id];
        if ((p_remote_info->sco_state == SPEAKER_BT_SCO_CONNECTED) ||
                (p_remote_info->hfp_state > SPEAKER_BT_HFP_CONNECTED))
        {
            ret = true;
        }
    }
    return ret;
}

void app_speaker_ui_end_event_due_to_call_state(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    bool has_end_event = false;
    if (app_speaker_ctrl->active_event == SPEAKER_UI_FREEMAN2SHARE_EVENT)
    {
        if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_DISCOVERY)
        {
            app_speaker_ui_event_handler(SPEAKER_ACTION_SHARE_DISCOVERY,SPEAKER_UI_EARLY_END);
            has_end_event = true;
        }
        else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_FORMATION)
        {
            app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_FORMATION,SPEAKER_UI_EARLY_END);
            has_end_event = true;
        }
        else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_PREHANDLE)
        {
            app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_PREHANDLE,SPEAKER_UI_EARLY_END);
            has_end_event = true;
        }
        if (has_end_event)
        {
            app_speaker_ui_freeman_to_share_event();
        }
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_event_entry
 Description  : Speaker ui events handle
 Input        : SPEAKER_UI_TYPE_E event
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/219
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_ui_event_entry(SPEAKER_UI_TYPE_E event)
{
    if(osThreadGetId() != besbt_tid)
    {
        bt_defer_curr_func_1(app_speaker_ui_event_entry,
                                bt_fixed_param(event));
        return;
    }
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_false_trigger_protect(event))
    {
        LOG_I("entry event false trigger %d", event);
        return;
    }

    if ((event == SPEAKER_UI_CLOSE_EVENT) || \
        (event == SPEAKER_UI_FACTORY_RESET_EVENT) || \
        (event == SPEAKER_UI_CLEAR_PAIRING_EVENT))
    {
        app_speaker_ui_event_queue_init();
        if ((app_speaker_ctrl->sm_running) && (app_speaker_ctrl->active_event != event))
        {
            app_speaker_ctrl->sm_running = false;
            LOG_I("force reset,reason event=%d", event);
        }
    }

    if ((app_speaker_ctrl->sm_running) || (!app_speaker_ui_event_queue_empty()))
    {
        SPEAKER_UI_ERROR_E status = app_speaker_ui_event_queue_insert(event);
        LOG_I("entry return directly:sm_run=%d, event=%d, status=%d", app_speaker_ctrl->sm_running, event, status);
        return;
    }

    if (app_speaker_ui_bt_is_calling_state() &&
                ((event == SPEAKER_UI_FREEMAN2BIS_EVENT) ||
                (event == SPEAKER_UI_FREEMAN2SHARE_EVENT) ||
                (event == SPEAKER_UI_TWS2BIS_EVENT)))
    {
        SPEAKER_UI_ERROR_E status = app_speaker_ui_event_queue_insert(event);
        LOG_I("entry return directly:call_state,event=%d, status=%d", event, status);
        return;
    }

    app_speaker_ctrl->active_event = event;
    app_speaker_ctrl->super_state = SPEAKER_UI_IDLE;
    app_speaker_ctrl->wait_state = SPEAKER_UI_IDLE;
    app_speaker_ctrl->sm_running = true;
    app_speaker_ctrl->sub_btsuper_state = SPEAKER_UI_IDLE;
    app_speaker_ctrl->sub_wifisuper_state = SPEAKER_UI_IDLE;

    app_speaker_checker_timer_manager(SPEAKER_TIMER_UI_EVENT, 0, false);
    app_speaker_ui_event_show_in_led(event, SPEAKER_UI_NO_ERROR);
    LOG_I("entry event enter=%d", event);
    switch(event)
    {
        case SPEAKER_UI_OPEN_EVENT:
            app_speaker_ctrl->onoff_status = SPEAKER_OPENING_STATE;
            app_speaker_bt_init();
            app_speaker_open_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR, DEVICE_TYPE_NONE);
            break;
        case SPEAKER_UI_CLOSE_EVENT:
            app_speaker_ctrl->onoff_status = SPEAKER_SHOUTING_STATE;
            app_speaker_close_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR, DEVICE_TYPE_NONE);
            break;

        case SPEAKER_UI_FREEMAN2TWS_EVENT:
            app_speaker_ui_freeman_to_tws_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR);
            break;
        case SPEAKER_UI_FREEMAN2BIS_EVENT:
            app_speaker_ui_freeman_to_bis_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR);
            break;
        case SPEAKER_UI_FREEMAN2SHARE_EVENT:
            app_speaker_ui_freeman_to_share_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR);
            break;
        case SPEAKER_UI_TWS2FREEMAN_EVENT:
            app_speaker_tws_to_freeman_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR);
            break;
        case SPEAKER_UI_TWS2BIS_EVENT:
            app_speaker_ui_tws_to_bis_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR);
            break;
        case SPEAKER_UI_BIS2FREEMAN_EVENT:
            app_speaker_ui_bis_to_freeman_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR);
            break;
        case SPEAKER_UI_BIS2TWS_EVENT:
            app_speaker_ui_bis_to_tws_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR);
            break;

        case SPEAKER_UI_FACTORY_RESET_EVENT:
            app_speaker_ui_factory_reset_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR, DEVICE_TYPE_NONE);
            break;

        case SPEAKER_UI_NORMAL_TO_WT_EVENT:
            app_speaker_ui_normal_to_wt_event_handler(SPEAKER_ACTION_IDLE, SPEAKER_UI_NO_ERROR);
            break;

        default :
            break;
    }
}

static bool app_speaker_ui_action_state_mismatch_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    bool ret = true;
    switch (action)
    {
        case SPEAKER_ACTION_IDLE:
            break;
        case SPEAKER_ACTION_BT_ENABLE_EVENT:
            break;
        case SPEAKER_ACTION_BT_DISABLE_EVENT:
            break;
        case SPEAKER_ACTION_BT_DISCONNECT_ALL:
            break;
        case SPEAKER_ACTION_TWS_DISCONNECTED:
            break;
        case SPEAKER_ACTION_TWS_CONNECTE_SIG:
            if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_PREHANDLE)
            {
                ret = false;
            }
            break;
        case SPEAKER_ACTION_BT_ENTERPAIRING_EVENT:
            break;
        case SPEAKER_ACTION_BT_CLEAR_PAIRING_EVENT:
            break;
        case SPEAKER_ACTION_SHARE_DISCOVERY:
            break;
        case SPEAKER_ACTION_TWS_FORMATION:
            break;
        case SPEAKER_ACTION_TWS_PREHANDLE:
            break;
        case SPEAKER_ACTION_MOBILE_CONNECTED:
            break;
        case SPEAKER_ACTION_MOBILE_DISCONNECTED:
            break;
        case SPEAKER_ACTION_ENTER_FREEMAN:
            break;
        case SPEAKER_ACTION_ENTER_BIS:
            break;
        case SPEAKER_ACTION_W4_ALL_DEVICE_READY:
            break;
        case SPEAKER_ACTION_SM_STOP:
            break;
        default:
            break;
    }
    return ret;
}

void app_speaker_ui_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status, uint8_t device_type)
{
    LOG_I("app_speaker_ui_event_handler: action=%d status=%d!", action, status);
    if(osThreadGetId() != besbt_tid)
    {
        bt_defer_curr_func_3(app_speaker_ui_event_handler,
                                bt_fixed_param(action),
                                bt_fixed_param(status),
                                bt_fixed_param(device_type));
        return;
    }
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if ((app_speaker_ctrl->super_state != (SPEAKER_UI_STATE_E)action) && (app_speaker_ctrl->sub_btsuper_state != (SPEAKER_UI_STATE_E)action))
    {
        if (app_speaker_ui_action_state_mismatch_handler(action, status))
        {
            LOG_I("error action, action=%d, super_state=%d , sub_bt=%d, sub_wifi=%d",\
                              action, app_speaker_ctrl->super_state, app_speaker_ctrl->sub_btsuper_state, app_speaker_ctrl->sub_wifisuper_state);
            return;
        }
    }

    switch (app_speaker_ctrl->active_event)
    {
        case SPEAKER_UI_OPEN_EVENT:
            app_speaker_open_event_handler(action, status, device_type);
            break;

        case SPEAKER_UI_CLOSE_EVENT:
            app_speaker_close_event_handler(action, status, device_type);
            break;

        case SPEAKER_UI_FREEMAN2TWS_EVENT:
            app_speaker_ui_freeman_to_tws_event_handler(action,status);
            break;

        case SPEAKER_UI_FREEMAN2BIS_EVENT:
            app_speaker_ui_freeman_to_bis_event_handler(action,status);
            break;

        case SPEAKER_UI_FREEMAN2SHARE_EVENT:
            app_speaker_ui_freeman_to_share_event_handler(action,status);
            break;

        case SPEAKER_UI_TWS2FREEMAN_EVENT:
            app_speaker_tws_to_freeman_event_handler(action,status);
            break;
        case SPEAKER_UI_TWS2BIS_EVENT:
            app_speaker_ui_tws_to_bis_event_handler(action,status);
            break;
        case SPEAKER_UI_BIS2FREEMAN_EVENT:
            app_speaker_ui_bis_to_freeman_event_handler(action,status);
            break;
        case SPEAKER_UI_BIS2TWS_EVENT:
            app_speaker_ui_bis_to_tws_event_handler(action,status);
            break;

        case SPEAKER_UI_FACTORY_RESET_EVENT:
            app_speaker_ui_factory_reset_event_handler(action, status, device_type);
            break;

        case SPEAKER_UI_NORMAL_TO_WT_EVENT:
            app_speaker_ui_normal_to_wt_event_handler(action,status);
            break;

        default:
            LOG_I("UI event unknown %d", app_speaker_ctrl->active_event);
            break;
    }
}

bool app_speaker_ui_execute_pending_event(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    bool new_event_selected = false;

    app_speaker_ctrl->super_state = SPEAKER_UI_IDLE;
    app_speaker_ctrl->sm_running = false;
    app_speaker_ctrl->active_event = SPEAKER_ACTION_IDLE;

    //Go on do next pending event

    SPEAKER_UI_TYPE_E front_evt;
    SPEAKER_UI_ERROR_E status = app_speaker_ui_event_queue_get_front(&front_evt);

    if (SPEAKER_UI_NO_ERROR == status)
    {
        if (app_speaker_ui_bt_is_calling_state() &&
                    ((front_evt == SPEAKER_UI_FREEMAN2BIS_EVENT) ||
                    (front_evt == SPEAKER_UI_FREEMAN2SHARE_EVENT) ||
                    (front_evt == SPEAKER_UI_TWS2BIS_EVENT)))
        {
            return new_event_selected;
        }
        app_speaker_ui_event_queue_delete(&front_evt);
        LOG_I("[IO] execute_pending_event");
        app_speaker_ui_event_entry(front_evt);
        if (SPEAKER_UI_NONE_EVENT != front_evt)
        {
            //select new pending event
            new_event_selected = true;
            LOG_I("execute_pending_event,active event=%d", app_speaker_ctrl->active_event);
        }
    }

    return new_event_selected;
}

/*****************************************************************************
 Prototype    : app_speaker_ui_clear_pairing_mode_event
 Description  : clear pairing mode event handle
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_ui_clear_pairing_recoder_event(bool is_sync_event)
{
    LOG_I("app_speaker_ui_clear_pairing_recoder_event!");
    if (app_speaker_ui_has_bt_mobile_connected() || app_speaker_ui_tws_is_connected())
    {
        if (!is_sync_event)
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_BT_LONG_PRESS_EVENT);
        }
        soundBtDisconnectAll();
    }

    app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_CLEAR_PAIRING_MODE, 0);
    soundBtCleanPairedDeviceList();
}

/*****************************************************************************
 Prototype    : app_speaker_ui_enter_pairing_mode_event
 Description  : enter pairing mode event handle
 Input        : bool is_sync_evt
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_ui_enter_pairing_mode_event(bool is_sync_evt)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();

    app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_BT_ENTER_PAIRING_MODE, 0);
    if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->connect_status == SPEAKER_ACL_PROFILES_CONNECTED))
    {
        if (is_sync_evt == false)
        {
            app_speaker_ui_sync_active_event(SPEAKER_UI_ENTER_PAIRING_EVENT);
        }
        soundBtPairing();
    }
    else
    {
        soundBtPairing();
    }
}

/*****************************************************************************
 Prototype    : app_speaker_ui_freeman_to_tws_event
 Description  : exit freeman mode, enter tws mode
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_ui_freeman_to_tws_event(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    if (p_bt_device->mode_type != SPEAKER_BT_FREEMAN_MODE)
    {
        LOG_I("bt mode=%d error!", p_bt_device->mode_type);
        return;
    }

    app_speaker_ui_event_entry(SPEAKER_UI_FREEMAN2TWS_EVENT);
}

/*****************************************************************************
 Prototype    : app_speaker_ui_freeman_to_bis_event
 Description  : exit freeman mode, enter bis mode
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_ui_freeman_to_bis_event(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    if ((p_bt_device->mode_type != SPEAKER_BT_FREEMAN_MODE) &&
        (p_bt_device->mode_type != SPEAKER_BT_FREEMAN2SHARE_MODE))
    {
        LOG_I("bt mode=%d error!", p_bt_device->mode_type);
        return;
    }
    app_speaker_ui_event_entry(SPEAKER_UI_FREEMAN2BIS_EVENT);
}

/*****************************************************************************
 Prototype    : app_speaker_ui_tws_to_freeman_event
 Description  : exit tws mode, enter freeman mode
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_ui_tws_to_freeman_event(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    if (p_bt_device->mode_type != SPEAKER_BT_TWS_MODE)
    {
        LOG_I("bt mode=%d error!", p_bt_device->mode_type);
        return;
    }
    app_speaker_ui_event_entry(SPEAKER_UI_TWS2FREEMAN_EVENT);
}

/*****************************************************************************
 Prototype    : app_speaker_ui_tws_to_bis_event
 Description  : exit tws mode, enter bis mode
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_ui_tws_to_bis_event(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    if (p_bt_device->mode_type != SPEAKER_BT_TWS_MODE)
    {
        LOG_I("bt mode=%d error!", p_bt_device->mode_type);
        return;
    }
    app_speaker_ui_event_entry(SPEAKER_UI_TWS2BIS_EVENT);
}

/*****************************************************************************
 Prototype    : app_speaker_ui_bis_to_freeman_event
 Description  : exit bis mode, enter freeman mode
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_ui_bis_to_freeman_event(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    if (p_bt_device->mode_type != SPEAKER_BT_BIS_MODE)
    {
        LOG_I("bt mode=%d error!", p_bt_device->mode_type);
        return;
    }
    app_speaker_ui_event_entry(SPEAKER_UI_BIS2FREEMAN_EVENT);
}

/*****************************************************************************
 Prototype    : app_speaker_ui_bis_to_tws_event
 Description  : exit bis mode, enter tws mode
 Input        : None
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/6/20
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/

void app_speaker_ui_bis_to_tws_event(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    if (p_bt_device->mode_type != SPEAKER_BT_BIS_MODE)
    {
        LOG_I("bt mode=%d error!", p_bt_device->mode_type);
        return;
    }
    app_speaker_ui_event_entry(SPEAKER_UI_BIS2TWS_EVENT);
}

void app_speaker_ui_terminate_enter_team(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_DISCOVERY)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_SHARE_DISCOVERY,SPEAKER_UI_CUSTOM_END);
    }
    else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_FORMATION)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_FORMATION,SPEAKER_UI_CUSTOM_END);
    }
    else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_PREHANDLE)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_PREHANDLE,SPEAKER_UI_CUSTOM_END);
    }
    else if (app_speaker_ctrl->super_state == SPEAKER_UI_W4_TWS_CONNECT)
    {
        app_speaker_ui_event_handler(SPEAKER_ACTION_TWS_CONNECTE_SIG,SPEAKER_UI_CUSTOM_END);
    }
}

void app_speaker_ui_freeman_to_share_event(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    if (p_bt_device->mode_type != SPEAKER_BT_FREEMAN_MODE)
    {
        LOG_I("bt mode=%d error!", p_bt_device->mode_type);
        return;
    }

    app_speaker_ui_event_entry(SPEAKER_UI_FREEMAN2SHARE_EVENT);    
}

void app_speaker_ui_reset_factory(bool is_sync_evt)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_tws_info_t *p_tws_info = app_speaker_get_tws_info();

    if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->connect_status == SPEAKER_ACL_PROFILES_CONNECTED))
    {
        if (is_sync_evt == false)
        {
            app_speaker_ui_sync_active_event(SPEAKER_UI_FACTORY_RESET_EVENT);
        }
    }
    app_speaker_ui_event_entry(SPEAKER_UI_FACTORY_RESET_EVENT);
}

void app_speaker_ui_set_product_info(uint32_t product)
{
    speaker_adv_handle_reset_product_info(product);
}

void app_speaker_ui_bis_stream_change(bool state, uint8_t role)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;
    if (role == SPEAKER_BIS_TRAN_ROLE_SRC)
    {
        if (state)
        {
            speaker_adv_handle_notify_nearby_devices(SPEAKER_BT_BIS_MODE, false, false);
            // speaker_adv_handle_scan_device_start(false);
        }
        else
        {
            speaker_adv_handle_scan_device_stop();
        }
    }
    else
    {
        if (state && app_speaker_ctrl->config_bis_sink_stream_disconnect_mobile)
        {
            for(uint8_t device_id = 0; device_id < BT_REMOTE_DEVICE_NUM; device_id++)
            {
                p_remote_info = &p_bt_device->remote_info[device_id];
                if (p_remote_info->bredr_acl_state == SPEAKER_ACL_CONNECTED)
                {
                    soundBtDisconnectDevice((const bt_bdaddr_t *)&p_remote_info->remote_addr);
                }
            }
        }
    }
}
#endif //APP_SPEAKER_UI_ENABLE
