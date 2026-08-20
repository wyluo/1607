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
#include "SoundSmBis.h"
#include "app_speaker_ui.h"
#include "speaker_prompt.h"

#if defined(NEW_NV_RECORD_ENABLED)
#include "nvrecord_env.h"
#endif
#include "app_key.h"
#include "apps.h"

#if defined(WIFI_SPEAKER_UI_ENABLE)
#include "AppWifiSoundCustom.h"
#endif

#include "audio_player_adapter.h"
#include "app_audio_control.h"
#include "app_audio_active_device_manager.h"
#include "app_bt_media_manager.h"

#ifdef BT_USB_AUDIO_DUAL_MODE
#include "btusb_audio.h"
#endif

#ifdef APP_SPEAKER_UI_ENABLE

static struct app_speaker_ctrl_t g_speaker_ctrl = {0};
static bool speaker_is_initialized = false;

struct app_speaker_ctrl_t *app_speaker_get_ctrl(void)
{
    return &g_speaker_ctrl;
}

struct app_speaker_bt_device_info_t *app_speaker_get_bt_device_info(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    return &app_speaker_ctrl->bt_device_info;
}

struct app_speaker_wifi_device_info_t *app_speaker_get_wifi_device_info(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    return &app_speaker_ctrl->wifi_device_info;
}

struct app_speaker_tws_info_t *app_speaker_get_tws_info(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    return &app_speaker_ctrl->bt_device_info.tws_info;
}

void app_speaker_set_business_device_type(uint8_t device_type)
{
    app_speaker_get_ctrl()->business_device_type = device_type;
}

uint8_t app_speaker_get_business_device_type(void)
{
    return app_speaker_get_ctrl()->business_device_type;
}

static void app_speaker_timer_checker_callback(void* param)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->business_device_type == BT_DEVICE_TYPE)
    {
        soundShutdown();
    }
    else if (app_speaker_ctrl->business_device_type == WIFI_DEVICE_TYPE)
    {

    }
    else
    {

    }
}

void app_speaker_updata_checker_timer(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->speaker_timer)
    {
        osTimerStop(app_speaker_ctrl->speaker_timer);
        osTimerStart(app_speaker_ctrl->speaker_timer, SPEAKER_WAIT_SHUTDOWN_TIMEOUT);
        app_speaker_ctrl->speaker_timer_start = true;
    }
}

void app_speaker_checker_timer_manager(SPEAKER_CHECK_TIMER_EVENT_E type, uint8_t device_id, bool status)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    LOG_I("speaker_timer_status=%04x type=%d device_id=%d status=%d", app_speaker_ctrl->speaker_timer_status, type, device_id, status);

    if (type == SPEAKER_TIMER_BT_A2DP_STREAMING)
    {
        if (device_id < BT_REMOTE_DEVICE_NUM)
        {
            uint16_t state = 0;
            state = BT_REMOTE_DEVICE_NUM * (1 << (device_id * 4));
            if (status)
            {
                app_speaker_ctrl->speaker_timer_status |= state;
            }
            else
            {
                app_speaker_ctrl->speaker_timer_status &= (~state);
            }
        }
    }
    else if (type == SPEAKER_TIMER_BT_HFP_CALL)
    {
        if (device_id < BT_REMOTE_DEVICE_NUM)
        {
            uint16_t state = 0;
            state = BT_REMOTE_DEVICE_NUM * (1 << (device_id * 4));
            if (status)
            {
                app_speaker_ctrl->speaker_timer_status |= state;
            }
            else
            {
                app_speaker_ctrl->speaker_timer_status &= (~state);
            }
        }
    }
    else if (type == SPEAKER_TIMER_WIFI_STREAMING)
    {
        if (status)
        {
            app_speaker_ctrl->speaker_timer_status |= SPEAKER_TIMER_WIFI_STREAMING;
        }
        else
        {
            app_speaker_ctrl->speaker_timer_status &= (~SPEAKER_TIMER_WIFI_STREAMING);
        }
    }
    else if (type == SPEAKER_TIMER_AUX_STREAMING)
    {
        if (status)
        {
            app_speaker_ctrl->speaker_timer_status |= SPEAKER_TIMER_AUX_STREAMING;
        }
        else
        {
            app_speaker_ctrl->speaker_timer_status &= (~SPEAKER_TIMER_AUX_STREAMING);
        }
    }
    else if (type == SPEAKER_TIMER_WT_STREAMING)
    {
        if (status)
        {
            app_speaker_ctrl->speaker_timer_status |= SPEAKER_TIMER_WT_STREAMING;
        }
        else
        {
            app_speaker_ctrl->speaker_timer_status &= (~SPEAKER_TIMER_WT_STREAMING);
        }
    }
    else if (type == SPEAKER_TIMER_BIS_MODE_STREAMING)
    {
        if (status)
        {
            app_speaker_ctrl->speaker_timer_status |= SPEAKER_TIMER_BIS_MODE_STREAMING;
        }
        else
        {
            app_speaker_ctrl->speaker_timer_status &= (~SPEAKER_TIMER_BIS_MODE_STREAMING);
        }
    }
    else if (type == SPEAKER_TIMER_BIS_STREAMING)
    {
        if (status)
        {
            app_speaker_ctrl->speaker_timer_status |= SPEAKER_TIMER_BIS_STREAMING;
        }
        else
        {
            app_speaker_ctrl->speaker_timer_status &= (~SPEAKER_TIMER_BIS_STREAMING);
        }
    }
    LOG_I("speaker_timer_status=%04x timer_start=%d", app_speaker_ctrl->speaker_timer_status, app_speaker_ctrl->speaker_timer_start);
    if (app_speaker_ctrl->config_idle_check_timer_enable == false)
    {
        if (app_speaker_ctrl->speaker_timer)
        {
            osTimerStop(app_speaker_ctrl->speaker_timer);
            app_speaker_ctrl->speaker_timer_start = false;
        }
        return;
    }
    if (app_speaker_ctrl->speaker_timer_status == 0)
    {
        app_speaker_updata_checker_timer();
    }
    else
    {
        if (app_speaker_ctrl->speaker_timer)
        {
            osTimerStop(app_speaker_ctrl->speaker_timer);
            app_speaker_ctrl->speaker_timer_start = false;
        }
    }
}

void app_speaker_updata_bt_active_device(void)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    p_bt_device->active_device_id = app_audio_adm_get_bt_active_device();
}

void app_speaker_wifi_acl_state_handle(SPEAKER_ACL_STATUS_TYPE_E status)
{
    app_speaker_wifi_device_info_t *p_wifi_device = app_speaker_get_wifi_device_info();
    LOG_I("app_speaker_wifi_acl_state_handle: status %d=>%d!", p_wifi_device->acl_state, status);
    p_wifi_device->acl_state = status;
    if (status == SPEAKER_ACL_CONNECTED)
    {
    }
    else if(status == SPEAKER_ACL_DISCONNECTED)
    {
    }
}

void app_speaker_airplay_state_handle(SPEAKER_WIFI_AIRPLAY_STATUS_TYPE_E status)
{
    app_speaker_wifi_device_info_t *p_wifi_device = app_speaker_get_wifi_device_info();

    LOG_I("app_speaker_airplay_state_handle: status %d=>%d!", p_wifi_device->profile_state, status);
    p_wifi_device->profile_state = status;
    if (status == SPEAKER_WIFI_AIRPLAY_STREAM_STARTED)
    {
        app_speaker_checker_timer_manager(SPEAKER_TIMER_WIFI_STREAMING, 0, true);
    }
    else if (status == SPEAKER_WIFI_AIRPLAY_STREAM_CLOSE)
    {
        app_speaker_checker_timer_manager(SPEAKER_TIMER_WIFI_STREAMING, 0, false);
    }
}

void app_speaker_bt_role_switch_state_handle(uint8_t device_id, SPEAKER_ROLE_CHANGE_STATUS_TYPE_E status, SPEAKER_ROLE_E role)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = &p_bt_device->remote_info[device_id];
    LOG_I("app_speaker_role_switch: device %d, status %d, role %d", device_id, status, role);

    if (status == SPEAKER_IBRT_CONN_ROLE_SWAP_COMPLETE)
    {
        if (role == SPEAKER_ROLE_MASTER)
        {
            if (p_remote_info->bt_acl_state != SPEAKER_ACL_CONNECTED)
            {
                p_remote_info->bt_acl_state = SPEAKER_ACL_CONNECTED;
            }
            else
            {
                LOG_I("app_speaker_role_switch: error bt_acl_state!");
            }
        }
        else
        {
            if (p_remote_info->bt_acl_state == SPEAKER_ACL_CONNECTED)
            {
                p_remote_info->bt_acl_state = SPEAKER_ACL_DISCONNECTED;
            }
            else
            {
                LOG_I("app_speaker_role_switch: error bt_acl_state!");
            }
        }
    }

    LOG_D("app_speaker_role_switch(d%d): bt_acl_state=%d, ibrt_acl_state=%d, bredr_acl_state=%d",
            device_id, p_remote_info->bt_acl_state, p_remote_info->ibrt_acl_state, p_remote_info->bredr_acl_state);
}

void app_speaker_bt_acl_state_handle(uint8_t device_id, device_addr_t *addr, SPEAKER_ACL_STATUS_TYPE_E status, uint8_t reason_code)
{
    LOG_D("app_speaker_bt_acl_state_handle(d%d) start status:%d reason_code:%d", 
        device_id,status,reason_code);
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;

    if (device_id >= BT_REMOTE_DEVICE_NUM)
    {
        for (uint8_t i = 0; i < BT_REMOTE_DEVICE_NUM; i++)
        {
            device_addr_t *local_bt_addr = &p_bt_device->remote_info[i].remote_addr;
            if (memcmp((uint8_t *)local_bt_addr, (uint8_t *)addr, sizeof(device_addr_t)) == 0)
            {
                p_remote_info = &p_bt_device->remote_info[i];
                device_id = i;
                break;
            }
        }
    }
    else
    {
        p_remote_info = &p_bt_device->remote_info[device_id];
    }

    if (device_id >= BT_REMOTE_DEVICE_NUM)
    {
        if ((status == SPEAKER_ACL_CONNECTED) && reason_code)
        {
            app_speaker_ui_event_handler(SPEAKER_ACTION_MOBILE_CONNECTED, SPEAKER_UI_CONNECT_FAILED);
        }
        LOG_I("app_speaker_acl_state_handle: Warning!");
        return;
    }
    if ((status == SPEAKER_IBRT_ACL_CONNECTED) || (status == SPEAKER_IBRT_ACL_DISCONNECTED))
    {
        p_remote_info->ibrt_acl_state = status;
    }
    else
    {
        p_remote_info->bt_acl_state = status;
    }

    if ((status == SPEAKER_ACL_CONNECTED) || (status == SPEAKER_IBRT_ACL_CONNECTED))
    {
        if (p_remote_info->bredr_acl_state != SPEAKER_ACL_CONNECTED)
        {
            LOG_I("app_speaker_acl_state_handle(%d): reason_code %d", device_id, reason_code);
            if (reason_code)
            {
                app_speaker_ui_event_handler(SPEAKER_ACTION_MOBILE_CONNECTED, SPEAKER_UI_CONNECT_FAILED);
                p_remote_info->bredr_acl_state = SPEAKER_ACL_DISCONNECTED;
            }
            else
            {
                if (p_remote_info->is_used == false)
                {
                    p_remote_info->is_used = true;
                }
                memcpy((uint8_t *)&p_remote_info->remote_addr, (uint8_t *)addr, sizeof(device_addr_t));
                app_speaker_ui_event_handler(SPEAKER_ACTION_MOBILE_CONNECTED, SPEAKER_UI_NO_ERROR);
                p_remote_info->bredr_acl_state = SPEAKER_ACL_CONNECTED;
            }
        }
        else
        {
            LOG_I("app_speaker_acl_state_handle(%d): bredr_acl_state %d is_used:%d", device_id, 
            p_remote_info->bredr_acl_state,p_remote_info->is_used);
        }
    }
    else if ((status == SPEAKER_ACL_DISCONNECTED) || (status == SPEAKER_IBRT_ACL_DISCONNECTED))
    {
        if ((p_remote_info->bt_acl_state == SPEAKER_ACL_DISCONNECTED) &&
            (p_remote_info->ibrt_acl_state == SPEAKER_IBRT_ACL_DISCONNECTED))
        {
            p_remote_info->is_used = false;
            memset((uint8_t *)&p_remote_info->remote_addr, 0, sizeof(device_addr_t));
            app_speaker_ui_event_handler(SPEAKER_ACTION_MOBILE_DISCONNECTED, SPEAKER_UI_NO_ERROR);
            p_remote_info->bredr_acl_state = SPEAKER_ACL_DISCONNECTED;
        }
    }
    else
    {
        p_remote_info->bredr_acl_state = status;
    }

    LOG_D("app_speaker_bt_acl_state_handle(d%d): bt_acl=%d ibrt_acl=%d bredr_acl=%d end!", device_id,
           p_remote_info->bt_acl_state, p_remote_info->ibrt_acl_state, p_remote_info->bredr_acl_state);
    app_speaker_updata_bt_active_device();
}

void app_speaker_a2dp_state_handle(uint8_t device_id, device_addr_t *addr, SPEAKER_BT_A2DP_STATUS_TYPE_E status)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;

    LOG_I("app_speaker_a2dp_state_handle: device_id=%d status=%d!", device_id, status);

    if (!addr)
    {
        TRACE(0,"%s err addr is NULL",__func__);
        return;
    }

    if (device_id >= BT_REMOTE_DEVICE_NUM)
    {
        TRACE(0,"%s err device_id:%x",__func__,device_id);
        return;
    }
    p_remote_info = &p_bt_device->remote_info[device_id];
    if (p_remote_info->is_used == false)
    {
        TRACE(0,"%s err is_used:%x",__func__,p_remote_info->is_used);
        return;
    }

    if (memcmp((void *)&p_remote_info->remote_addr, (void *)addr, sizeof(device_addr_t)))
    {
        TRACE(0,"%s err memcmp remote addr",__func__);
        DUMP8("%02x",p_remote_info->remote_addr.addr,6);
        DUMP8("%02x",addr->addr,6);
        return;
    }

    p_remote_info->a2dp_state = status;
    if (status == SPEAKER_BT_A2DP_STREAM_STARTED)
    {
        app_speaker_set_input_streaming_type(SPEAKER_AUDIO_PCM_INPUT_BT);
        app_speaker_checker_timer_manager(SPEAKER_TIMER_BT_A2DP_STREAMING,device_id,  true);
    }
    else if (status == SPEAKER_BT_A2DP_STREAM_CLOSE)
    {
        app_speaker_set_input_streaming_type(SPEAKER_AUDIO_PCM_INPUT_UNKNOWN);
        app_speaker_checker_timer_manager(SPEAKER_TIMER_BT_A2DP_STREAMING,device_id,  false);
    }
    app_speaker_updata_bt_active_device();
}

void app_speaker_hfp_state_handle(uint8_t device_id, device_addr_t *addr, SPEAKER_BT_HFP_STATUS_TYPE_E status)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;
    LOG_I("app_speaker_hfp_state_handle: device_id=%d status=%d!", device_id, status);

    if (!addr)
    {
        return;
    }

    if (device_id >= BT_REMOTE_DEVICE_NUM)
    {
        return;
    }
    p_remote_info = &p_bt_device->remote_info[device_id];

    if (p_remote_info->is_used == false)
    {
        return;
    }

    if (memcmp((void *)&p_remote_info->remote_addr, (void *)addr, sizeof(device_addr_t)))
    {
        return;
    }

    p_remote_info->hfp_state = status;
    if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
    {
        if (status > SPEAKER_BT_HFP_CONNECTED)
        {
            speaker_adv_handle_scan_device_stop();
            speaker_adv_handle_send_data_stop();
            app_speaker_ui_bis_to_freeman_event();
            app_speaker_ui_event_entry(SPEAKER_UI_FREEMAN2BIS_EVENT);
        }
    }
    if (status == SPEAKER_BT_HFP_CONNECTED)
    {
        app_speaker_ui_start_resumes_event_timer();
    }
    else if (status > SPEAKER_BT_HFP_CONNECTED)
    {
        app_speaker_ui_end_event_due_to_call_state();
    }
    app_speaker_updata_bt_active_device();
}

void app_speaker_sco_state_handle(uint8_t device_id, device_addr_t *addr, SPEAKER_BT_SCO_STATUS_TYPE_E status)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    app_speaker_bt_remote_info_t *p_remote_info = NULL;

    LOG_I("app_speaker_sco_state_handle: device_id=%d status=%d!", device_id, status);

    if (!addr)
    {
        return;
    }

    if (device_id >= BT_REMOTE_DEVICE_NUM)
    {
        return;
    }
    p_remote_info = &p_bt_device->remote_info[device_id];

    if (p_remote_info->is_used == false)
    {
        return;
    }

    if (memcmp((void *)&p_remote_info->remote_addr, (void *)addr, sizeof(device_addr_t)))
    {
        return;
    }

    p_remote_info->sco_state = status;
    if (status == SPEAKER_BT_SCO_CONNECTED)
    {
        app_speaker_checker_timer_manager(SPEAKER_TIMER_BT_HFP_CALL,device_id,  true);
        app_speaker_ui_end_event_due_to_call_state();
    }
    else if (status == SPEAKER_BT_SCO_DISCONNECTED)
    {
        app_speaker_checker_timer_manager(SPEAKER_TIMER_BT_HFP_CALL,device_id,  false);
        app_speaker_ui_start_resumes_event_timer();
    }
    app_speaker_updata_bt_active_device();
    if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
    {
        if (status == SPEAKER_BT_SCO_CONNECTED)
        {
            speaker_adv_handle_scan_device_stop();
            speaker_adv_handle_send_data_stop();
            app_speaker_ui_bis_to_freeman_event();
            app_speaker_ui_event_entry(SPEAKER_UI_FREEMAN2BIS_EVENT);;
        }
    }
}

void app_speaker_bt_access_mode_callback(uint8_t access_mode)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    p_bt_device->access_mode = access_mode & 0x03;
}

void app_speaker_enter_bis_state_handle(SPEAKER_BIS_STATUS_TYPE_E status)
{
    if (SPEAKER_EXIT_BIS_MODE == status)
    {
        app_speaker_checker_timer_manager(SPEAKER_TIMER_BIS_MODE_STREAMING, 0, false);
    }
    else
    {
        app_speaker_checker_timer_manager(SPEAKER_TIMER_BIS_MODE_STREAMING, 0, true);
    }
}

void app_speaker_bis_stream_state_handle(bool status)
{
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();
    if (status && (p_bt_device->mode_type != SPEAKER_BT_BIS_MODE))
    {
        app_speaker_checker_timer_manager(SPEAKER_TIMER_BIS_STREAMING, 0, true);
    }
    else
    {
        app_speaker_checker_timer_manager(SPEAKER_TIMER_BIS_STREAMING, 0, false);
    }
}

void app_speaker_bt_init(void)
{
    app_speaker_bt_remote_info_t *p_remote_info = NULL;

    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;

    for (uint8_t i = 0 ; i < BT_REMOTE_DEVICE_NUM; i++)
    {
        p_remote_info = &p_bt_device->remote_info[i];
        p_remote_info->is_used = false;
        memset(&p_remote_info->remote_addr, 0, sizeof(device_addr_t));
        p_remote_info->bredr_acl_state = SPEAKER_ACL_DISCONNECTED;
        p_remote_info->a2dp_state = SPEAKER_BT_A2DP_DISCONNECTED;
        p_remote_info->hfp_state = SPEAKER_BT_HFP_DISCONNECTED;
        p_remote_info->sco_state = SPEAKER_BT_SCO_DISCONNECTED;
    }
#if defined(NEW_NV_RECORD_ENABLED)
    if (nv_record_tws_is_enabled() == false)
    {
        p_bt_device->mode_type = SPEAKER_BT_FREEMAN_MODE;
    }
    else
    {
        p_bt_device->mode_type = SPEAKER_BT_TWS_MODE;
    }
#endif
    p_bt_device->active_device_id = BT_DEVICE_ID_UNKNOWN;

    p_tws_info->connect_status = SPEAKER_ACL_DISCONNECTED;
    p_tws_info->role = SPEAKER_ROLE_UNKNOW;

    if (app_speaker_ctrl->bt_business_mode == SPEAKER_NORMAL_MODE)
    {
        soundTwsRegisterRecvDataCallback(app_speaker_sync_info_handle);
    }

    speaker_adv_handle_record_factory_info();
    LOG_I("app_speaker_bt_init: mode_type is=%d!", p_bt_device->mode_type);
}

void app_speaker_init(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_wifi_device_info_t *p_wifi_device = app_speaker_get_wifi_device_info();
    app_speaker_audio_input_info_t *audio_input_info = &app_speaker_ctrl->audio_input_info;
    osTimerAttr_t timerattr;

    if (speaker_is_initialized)
    {
        return;
    }
    speaker_is_initialized = true;

#if defined(APP_SOUND_ENABLE) && defined(WIFI_SPEAKER_UI_ENABLE)
    app_speaker_ctrl->business_device_type = BT_AND_WIFI_DEVICE_TYPE;
    app_speaker_ctrl->business_mode = WIFI_DEVICE_TYPE;
#elif  defined(APP_SOUND_ENABLE)
    app_speaker_ctrl->business_device_type = BT_DEVICE_TYPE;
    app_speaker_ctrl->business_mode = BT_DEVICE_TYPE;
#elif  defined(WIFI_SPEAKER_UI_ENABLE)
    app_speaker_ctrl->business_device_type = WIFI_DEVICE_TYPE;
    app_speaker_ctrl->business_mode = WIFI_DEVICE_TYPE;
#endif

    app_speaker_ctrl->onoff_status = SPEAKER_SHOUTED_STATE;
    app_speaker_ctrl->tws_connect_fail_enter_freeman = true;

    app_speaker_ctrl->config_share_mode_support_type = SPEAKER_SHARE_MODE_SUPPORT_BIS_AND_TWS;
    app_speaker_ctrl->config_open_reset_freeman_mode = true;
    app_speaker_ctrl->config_idle_check_timer_enable = true;
    app_speaker_ctrl->config_bis_sink_stream_disconnect_mobile = false;
    audio_input_info->use_audio_type = SPEAKER_AUDIO_PCM_INPUT_UNKNOWN;
    p_wifi_device->acl_state = SPEAKER_ACL_DISCONNECTED;
    p_wifi_device->profile_state = SPEAKER_WIFI_AIRPLAY_DISCONNECTED;
    speaker_adv_handle_init();
    app_speaker_set_product_info(SPEAKER_PRODUCT_TYPE_BOARD_BASE);
    app_speaker_bt_init();

    memset(&timerattr, 0, sizeof(timerattr));
    timerattr.name = "SPEAKER_CHECKER_TIMER";
    app_speaker_ctrl->speaker_timer = osTimerNew(app_speaker_timer_checker_callback, osTimerOnce, NULL, &timerattr);
    app_speaker_ctrl->speaker_timer_start = false;
    if (app_speaker_ctrl->speaker_timer)
    {
        osTimerStart(app_speaker_ctrl->speaker_timer, SPEAKER_WAIT_SHUTDOWN_TIMEOUT);
        app_speaker_ctrl->speaker_timer_start = true;
    }

    app_speaker_ui_event_queue_init();
    app_speaker_ctrl->sys_boot_rtc_time = TICKS_TO_MS(hal_sys_timer_get());
}

void app_speaker_ui_wt_build_evt_cb(uint8_t reason_code)
{
    app_speaker_ui_state_changed_evt_cb(SPEAKER_PROMPT_WT_BUILD_CB, reason_code);
}

void app_speaker_power_on(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    uint8_t speaker_status = app_speaker_ctrl->onoff_status;
    uint8_t device_type = app_speaker_ctrl->business_device_type;
 
    if (speaker_status > SPEAKER_SHOUTING_STATE)
    {
        LOG_I("error event, onoff_status=%d", speaker_status);
        return;
    }

    if (SPEAKER_IS_BT_DEVICE(device_type) || SPEAKER_IS_WIFI_DEVICE(device_type))
    {
        app_speaker_ui_event_entry(SPEAKER_UI_OPEN_EVENT);
        return;
    }
}

void app_speaker_power_off(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    uint8_t speaker_status = app_speaker_ctrl->onoff_status;
    uint8_t device_type = app_speaker_ctrl->business_device_type;

    if (speaker_status < SPEAKER_OPENING_STATE)
    {
        LOG_I("error event, onoff_status=%d", speaker_status);
        return;       
    }

    if (SPEAKER_IS_BT_DEVICE(device_type) || SPEAKER_IS_WIFI_DEVICE(device_type))
    {
        app_speaker_ui_event_entry(SPEAKER_UI_CLOSE_EVENT);
        return;
    }
}

void app_speaker_vol_up(uint8_t level)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s speaker is shut down status!", __func__);
        return;
    }

    if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
    {
#ifdef BLE_WALKIE_TALKIE
        apps_walkie_volume_up();
#endif
        return;
    }

    if (app_speaker_ctrl->aux_in)
    {
        //call aux playback api
        LOG_I("%s:current aux_in insert status!", __func__);
        audio_player_volume_up();
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_VOLUME_UP_EVENT);
        }
        else
        {
            app_audio_control_streaming_volume_up();
        }
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
#ifdef WIFI_SPEAKER_UI_ENABLE
        speakerWifiAirplayVolUp();
#endif
    }
}

void app_speaker_vol_down(uint8_t level)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s speaker is shut down status!", __func__);
        return;
    }

    if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
    {
#ifdef BLE_WALKIE_TALKIE
        apps_walkie_volume_down();
#endif
        return;
    }

    if (app_speaker_ctrl->aux_in)
    {
        LOG_I("%s:current aux_in insert status!", __func__);
        audio_player_volume_down();
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_VOLUME_DOWN_EVENT);
        }
        else
        {
            app_audio_control_streaming_volume_down();
        }
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
#ifdef WIFI_SPEAKER_UI_ENABLE
        speakerWifiAirplayVolDown();
#endif
    }
}

void app_speaker_media_playback_forward(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s speaker is shut down status!", __func__);
        return;
    }

    if (app_speaker_ctrl->aux_in)
    {
        //call aux playback api
        LOG_I("%s:current aux_in insert status!", __func__);
        return;
    }
    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CONTROL_MEDIA_FORWARD_EVENT);
        }
        else
        {
            app_audio_control_media_forward();
        }
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
#ifdef WIFI_SPEAKER_UI_ENABLE
        speakWifiAirplayPrevious();
#endif
    }
}

void app_speaker_media_playback_backward(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s speaker is shut down status!", __func__);
        return;
    }

    if (app_speaker_ctrl->aux_in)
    {
        //call aux playback api
        LOG_I("%s:current aux_in insert status!", __func__);
        return;
    }
    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CONTROL_MEDIA_BACKWARD_EVENT);
        }
        else
        {
            app_audio_control_media_backward();
        }
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
#ifdef WIFI_SPEAKER_UI_ENABLE
        speakerWifiAirplayNext();
#endif
    }
}

void app_speaker_media_start(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_wifi_device_info_t *p_wifi_device_info = &app_speaker_ctrl->wifi_device_info;
    uint8_t active_id = p_bt_device->active_device_id;
    app_speaker_bt_remote_info_t *p_remote_info = &p_bt_device->remote_info[active_id];
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;
    uint8_t a2dp_play_pause_flag = soundBtGetA2dpPlayPauseState(p_bt_device->active_device_id);
    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        LOG_I("active_device_id=%d hfp_state=%d a2dp_state=%d!", p_bt_device->active_device_id,
                                p_remote_info->hfp_state,
                                p_remote_info->a2dp_state);

        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CIRCLE_CLICK_EVENT);
        }
        if ((a2dp_play_pause_flag == 0) || (p_remote_info->a2dp_state == SPEAKER_BT_A2DP_CONNECTED))
        {
            app_audio_control_media_play();
        }
    }
    else if (SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
        LOG_I("state=%d !", p_wifi_device_info->profile_state);
        if (p_wifi_device_info->profile_state == SPEAKER_WIFI_AIRPLAY_STREAM_CLOSE)
        {
#ifdef WIFI_SPEAKER_UI_ENABLE
            speakerWifiAirplayPlay();
#endif
        }
    }
}

void app_speaker_media_stop(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_wifi_device_info_t *p_wifi_device_info = &app_speaker_ctrl->wifi_device_info;
    uint8_t active_id = p_bt_device->active_device_id;
    app_speaker_bt_remote_info_t *p_remote_info = &p_bt_device->remote_info[active_id];
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;
    uint8_t a2dp_play_pause_flag = soundBtGetA2dpPlayPauseState(p_bt_device->active_device_id);

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        LOG_I("active_device_id=%d hfp_state=%d a2dp_state=%d!", p_bt_device->active_device_id,
                                p_remote_info->hfp_state,
                                p_remote_info->a2dp_state);

        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CIRCLE_CLICK_EVENT);
        }

        if (a2dp_play_pause_flag)
        {
            //call bt music play API

            app_audio_control_media_pause();
        }
    }
    else if ((SPEAKER_IS_WIFI_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == WIFI_DEVICE_TYPE))
    {
        LOG_I("state=%d !", p_wifi_device_info->profile_state);
        if (p_wifi_device_info->profile_state == SPEAKER_WIFI_AIRPLAY_STREAM_STARTED)
        {
            //call wifi music stop API
#ifdef WIFI_SPEAKER_UI_ENABLE
            speakerWifiAirplayPause();
#endif
        }
    }
}

void app_speaker_hfp_huangup(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;
    app_speaker_bt_remote_info_t *p_remote_info = &p_bt_device->remote_info[p_bt_device->active_device_id];

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CIRCLE_DOUBLE_CLICK_EVENT);
        }

        if (p_remote_info->hfp_state > SPEAKER_BT_HFP_CONNECTED)
        {
            app_audio_control_call_terminate();
        }
    }
}

void app_speaker_hfp_answer(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    uint8_t active_id = p_bt_device->active_device_id;
    app_speaker_bt_remote_info_t *p_remote_info = &p_bt_device->remote_info[active_id];
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        LOG_I("active_device_id=%d hfp_state=%d a2dp_state=%d!", p_bt_device->active_device_id,
                                p_remote_info->hfp_state,
                                p_remote_info->a2dp_state);

        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            app_speaker_ui_sync_active_event(SPEAKER_CUSTOM_CIRCLE_CLICK_EVENT);
        }

        if (p_remote_info->hfp_state == SPEAKER_BT_HFP_INCOMING_CALL)
        {
            //call bt hfp answer API
            app_audio_control_call_answer();
        }
    }
}

void app_speaker_call_switch_to_remote(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = &app_speaker_ctrl->bt_device_info;
    uint8_t active_id = p_bt_device->active_device_id;
    app_speaker_bt_remote_info_t *p_remote_info = &p_bt_device->remote_info[active_id];
    app_speaker_tws_info_t *p_tws_info = &p_bt_device->tws_info;

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) && (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        LOG_I("active_device_id=%d hfp_state=%d sco_state=%d!", active_id,
                                p_remote_info->hfp_state,
                                p_remote_info->sco_state);
        if ((p_bt_device->mode_type == SPEAKER_BT_TWS_MODE) && (p_tws_info->role == SPEAKER_ROLE_SLAVE))
        {
            return;
        }

        if (p_remote_info->sco_state == SPEAKER_BT_SCO_CONNECTED)
        {
            // app_audio_control_call_switch_to_remote();
        }
    }
}

void app_speaker_enter_pairing_mode(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) &&
            (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        app_speaker_ui_enter_pairing_mode_event(false);
    }
}

void app_speaker_exit_pairing_mode(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    soundBtExitPairing();
}

void app_speaker_clear_pairing_recoder(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }

    if ((SPEAKER_IS_BT_DEVICE(app_speaker_ctrl->business_device_type)) &&
            (app_speaker_ctrl->business_mode == BT_DEVICE_TYPE))
    {
        app_speaker_ui_clear_pairing_recoder_event(false);
    }
}

void app_speaker_reset_factory(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    app_speaker_ui_reset_factory(false);
}

void app_speaker_set_product_info(uint32_t product)
{
    app_speaker_ui_set_product_info(product);
}

void app_speaker_register_tws_mode_request_ind(speaker_enter_tws_mode_request_ind_t* handle)
{
    app_speaker_ui_register_tws_mode_request_ind(handle);
}

void app_speaker_enter_tws_mode(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    if (p_bt_device->mode_type == SPEAKER_BT_FREEMAN_MODE)
    {
        app_speaker_ui_freeman_to_tws_event();
        return;
    } 
    else if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
    {
        LOG_I("%s: bis to tws", __func__);
        app_speaker_ui_bis_to_tws_event();
        return;
    }
}

void app_speaker_enter_bis_mode(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
    {
        LOG_I("%s: tws to bis", __func__);
        app_speaker_ui_tws_to_bis_event();
        return;
    }
    else
    {
        app_speaker_ui_freeman_to_bis_event();
    }
}

void app_speaker_enter_share_mode(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    if (app_speaker_ctrl->config_share_mode_support_type == SPEAKER_SHARE_MODE_ONLY_SUPPORT_BIS)
    {
        app_speaker_ui_freeman_to_bis_event();
        return;
    }
    else
    {
        app_speaker_ui_freeman_to_share_event();
    }
}

void app_speaker_exit_share_mode(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_bt_device_info_t *p_bt_device = app_speaker_get_bt_device_info();

    if (app_speaker_ctrl->onoff_status == SPEAKER_SHOUTED_STATE)
    {
        LOG_I("%s: speaker is shut down status!", __func__);
        return;
    }
    if (p_bt_device->mode_type == SPEAKER_BT_BIS_MODE)
    {
        app_speaker_ui_bis_to_freeman_event();
    }
    else if (p_bt_device->mode_type == SPEAKER_BT_TWS_MODE)
    {
        app_speaker_ui_tws_to_freeman_event();
    }
    else if ((p_bt_device->mode_type == SPEAKER_BT_FREEMAN2SHARE_MODE) || (p_bt_device->mode_type == SPEAKER_BT_FREEMAN2TWS_MODE))
    {
        app_speaker_ui_terminate_enter_team();
    }
}

void app_speaker_set_scan_rssi_min(int8_t rssi)
{
    speaker_adv_handle_updata_scan_range(rssi);
}

void app_speaker_walkie_to_normal(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->bt_business_mode == SPEAKER_NORMAL_MODE)
    {
        app_switch_mode(NV_APP_EARBUDS_MONO, true);
    }
    else
    {
        LOG_D("%s: Warning mode error=%d!", __func__, app_speaker_ctrl->bt_business_mode);
    }
}

void app_speaker_set_input_streaming_type(uint8_t input_type)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    app_speaker_audio_input_info_t *audio_input_info = &app_speaker_ctrl->audio_input_info;
    LOG_I("%s: speaker input_type %d ", __func__, input_type);
    audio_input_info->use_audio_type = input_type;
}

uint8_t app_speaker_get_input_streaming_type(void)
{
#ifdef APP_SPEAKER_UI_ENABLE
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    return app_speaker_ctrl->audio_input_info.use_audio_type;
#else
    return 0xff;
#endif
}

void app_speaker_normal_to_walkie(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->bt_business_mode == SPEAKER_NORMAL_MODE)
    {
#ifdef BLE_WALKIE_TALKIE
        app_switch_mode(NV_APP_WALKIE_TALKIE, true);
#endif
    }
    else
    {
        LOG_D("%s: Warning mode error=%d!", __func__, app_speaker_ctrl->bt_business_mode);
    }   
}

void app_speaker_walkie_build_net_start(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
    {
#ifdef BLE_WALKIE_TALKIE
        apps_wakie_talke_register_speaker_call_back(app_speaker_ui_wt_build_evt_cb);
        app_speaker_checker_timer_manager(SPEAKER_TIMER_WT_STREAMING, 0, true);
        apps_walkie_build_net_start();
#endif
    }
}

void app_speaker_walkie_entry_standby(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
    {
#ifdef BLE_WALKIE_TALKIE
        apps_wakie_talke_register_speaker_call_back(app_speaker_ui_wt_build_evt_cb);
        app_speaker_checker_timer_manager(SPEAKER_TIMER_WT_STREAMING, 0, false);
        apps_walkie_build_net_quit();
#endif
    }
}

void app_speaker_walkie_build_net_conform(void)
{
    struct app_speaker_ctrl_t *app_speaker_ctrl = app_speaker_get_ctrl();
    if (app_speaker_ctrl->bt_business_mode == SPEAKER_WT_MODE)
    {
#ifdef BLE_WALKIE_TALKIE
        apps_walkie_build_net_confirm();
#endif
    }
}

void app_speaker_ble_adv_state_changed(bool is_broadcasting)
{
    LOG_I("app_speaker_ble_adv_state: status %d!", is_broadcasting);

}

#ifdef AUDIO_LINEIN
#include "app_bt_media_manager.h"
#include "SoundSmBis.h"
void app_speaker_linein_start(void)
{
    LOG_I("%s", __func__);
#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
    app_speaker_set_input_streaming_type(SPEAKER_AUDIO_PCM_INPUT_LINEIN);
    if (soundGetCurrMode() == MODE_BIS)
    {
        saBisLineinStreamOnoff(true);
        bt_media_set_current_media(BT_STREAM_LINEIN);
    }
    else
#endif
    {
        app_audio_manager_sendrequest(APP_BT_STREAM_MANAGER_START, BT_STREAM_LINEIN, BT_DEVICE_ID_1, 0);
    }
}

void app_speaker_linein_stop(void)
{
    LOG_I("%s", __func__);
#ifdef BT_SVC_LEA_BC_SRC_INPUT_LINEIN
    app_speaker_set_input_streaming_type(SPEAKER_AUDIO_PCM_INPUT_UNKNOWN);
    if (soundGetCurrMode() == MODE_BIS)
    {
        saBisLineinStreamOnoff(false);
        bt_media_clear_current_media(BT_STREAM_LINEIN);
    }
    else
#endif
    {
        app_audio_manager_sendrequest(APP_BT_STREAM_MANAGER_STOP, BT_STREAM_LINEIN, BT_DEVICE_ID_1, 0);
    }
}
#endif

#ifdef BT_USB_AUDIO_DUAL_MODE
void app_speaker_uac_switch_bt(void)
{
    LOG_I("%s", __func__);
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
    app_speaker_set_input_streaming_type(SPEAKER_AUDIO_PCM_INPUT_UNKNOWN);
    if (soundGetCurrMode() == MODE_BIS)
    {
        saBisUsbAudioStreamOnoff(false);
        osDelay(200);

    }
#endif
    btusb_switch(BTUSB_MODE_BT);
}

void app_speaker_uac_switch_usb(void)
{
    LOG_I("%s", __func__);
    btusb_switch(BTUSB_MODE_USB);
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
    app_speaker_set_input_streaming_type(SPEAKER_AUDIO_PCM_INPUT_USB);
    if (soundGetCurrMode() == MODE_BIS)
    {
        osDelay(200);
        saBisUsbAudioStreamOnoff(true);
    }
#endif
}

void app_speaker_uac_stream_start(void)
{
    LOG_I("%s", __func__);
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
    app_speaker_set_input_streaming_type(SPEAKER_AUDIO_PCM_INPUT_USB);
    if (soundGetCurrMode() == MODE_BIS)
    {
        saBisUsbAudioStreamOnoff(true);
    }
    else
#endif
    {
        btusb_audio_stream_start();
    }
}

void app_speaker_uac_stream_stop(void)
{
    LOG_I("%s", __func__);
#ifdef BT_SVC_LEA_BC_SRC_INPUT_USB
    app_speaker_set_input_streaming_type(SPEAKER_AUDIO_PCM_INPUT_UNKNOWN);
    if (soundGetCurrMode() == MODE_BIS)
    {
        saBisUsbAudioStreamOnoff(false);
    }
    else
#endif
    {
        btusb_audio_stream_stop();
    }
}
#endif

#endif //APP_SPEAKER_UI_ENABLE
