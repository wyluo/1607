/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include <string.h>
#include "hal_aud.h"
#include "hal_chipid.h"
#include "hal_timer.h"
#include "apps.h"
#include "bluetooth_bt_api.h"
#include "app_utils.h"
#include "app_thread.h"
#include "app_status_ind.h"
#include "bluetooth.h"
#include "me_api.h"
#include "spp_api.h"
#include "nvrecord_bt.h"
#include "besbt.h"
#include "me_api.h"
#include "a2dp_api.h"
#include "a2dp_i.h"
#include "sco_api.h"
#include "hci_api.h"
#include "l2cap_api.h"
#include "hfp_api.h"
#include "dip_api.h"
#include "btapp.h"
#include "app_bt.h"
#include "app_hfp.h"
#include "bts_bt_conn.h"
#include "app_bt_func.h"
#include "bt_drv_interface.h"
#include "bt_if.h"
#include "bt_drv_reg_op.h"
#include "app_a2dp.h"
#include "app_dip.h"
#include "audio_player_adapter.h"
#include "audio_policy.h"
#include "ap_porting.h"
#include "app_bt_sync.h"
#include "bts_tws_api.h"
#include "bts_tws_channel.h"
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#include "app_tws_ibrt.h"
// #include "app_ibrt_internal.h"
#include "app_tws_profile_sync.h"
#include "app_tws_ibrt_cmd_handler.h"
// #include "bts_module_if.h"
// #include "bts_ibrt_tws_switch.h"
#include "app_ibrt_tws_ext_cmd.h"
#include "app_ibrt_keyboard.h"
#include "bts_bt_conn.h"
#endif

#ifdef __AI_VOICE__
#include "app_ai_voice.h"
#endif

#ifdef BT_USB_AUDIO_DUAL_MODE
#include "btusb_audio.h"
#endif

#include "app_audio_bt_device.h"
#include "app_audio_active_device_manager.h"
#include "app_audio_control.h"
#include "app_media_player.h"

#ifdef SASS_ENABLED
#include "gfps.h"
#include "gfps_sass.h"
#endif

#if BLE_AUDIO_ENABLED
#include "bes_aob_api.h"
#include "aob_stream_handler.h"
#include "app_gaf_common.h"
#include "ble_aob_common.h"
#endif // End of BLE_AUDIO_ENABLED

#include "btm_i.h"

#include "bthost_logger.h"

/*
 * SDK support different audio policy configuration.Each configration should folow different audio focus request rule.
*/
static void app_bt_audio_stream_check_timer_callback(void const *param);
static void app_bt_audio_abandon_audio_focus(struct BT_DEVICE_T *device,AUDIO_USAGE_TYPE_E stream_type);
static bt_bdaddr_t pc_addr = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
sco_preempted_time_t sco_preempted_time[BT_DEVICE_NUM];
static app_bt_audio_adapter_player bt_audio_player = NULL;
static app_bt_audio_event_callback app_bt_audio_event_cb = NULL;
#ifdef BT_A2DP_SUPPORT
static bool isInA2dpSwitch = false;
static void a2dp_bt_audio_switch_timer_handler(void const *param);
osTimerDef (A2DP_BT_AUDIO_SWITCH_TIMER, a2dp_bt_audio_switch_timer_handler);
osTimerId a2dp_switch_timer_id = NULL;
static void a2dp_bt_audio_switch_timer_start(void);
static void app_bt_stop_audio_focus_timer(uint8_t device_id);
static void app_bt_audio_a2dp_request_to_play(struct BT_DEVICE_T *device);
static void app_bt_audio_start_a2dp_playing(uint8_t device_id);
static void app_bt_audio_a2dp_stream_recheck_timer_callback(void const *param);
static void app_bt_audio_check_a2dp_restreaming_timer_handler(void const *param);
static void app_bt_audio_delay_play_a2dp_timer_handler(void const *param);
static void app_bt_audio_abandon_focus_timer_handler(void const *param);
static void app_bt_on_a2dp_audio_focus_change(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change);
static int app_bt_audio_music_ext_policy(focus_device_info_t* cdevice_info, focus_device_info_t *rdevice_info);
static void app_bt_audio_select_a2dp_behavior_handler(uint8_t device_id);
extern void app_bt_avrcp_auto_connect_timer_callback(void const *param);
static void(*a2dp_switch_cmp_cb)(uint8_t device_id);
static void(*a2dp_cis_toggle_cmp_cb)(uint8_t device_id);
#endif
#ifdef BT_HFP_SUPPORT
static uint8_t ringtone_cnt[BT_DEVICE_NUM] = {0};
#define BT_AUDIO_RINGTONE_MAX_CNT 12
bool app_bt_audio_check_switch_mute_streaming_sco(void);
static void app_bt_audio_start_sco_playing(uint8_t device_id);
static uint8_t app_bt_audio_create_sco_for_another_call_active_device(uint8_t device_id);
static uint8_t app_bt_audio_select_hfp_call_activity_device(void);
static void app_bt_delay_send_hfp_hold_callback(void const *param);
static void app_bt_on_call_audio_focus_change(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change);
static void app_bt_on_ring_audio_focus_change(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change);
static bool app_bt_audio_route_sco_path_back_to_earbud(uint8_t device_id, bool create_sco_in_normal_way);
static int app_bt_audio_ringtone_stream_ext_policy(focus_device_info_t* cdevice_info, focus_device_info_t *rdevice_info);
static int app_bt_audio_virtual_call_ext_policy(focus_device_info_t* cdevice_info, focus_device_info_t *rdevice_info);
POSSIBLY_UNUSED static int app_bt_audio_hfp_stream_ext_policy(focus_device_info_t* cdevice_info, focus_device_info_t *rdevice_info);
static void app_bt_audio_self_ring_tone_play_timer_handler(void const *param);
static void app_bt_audio_select_hfp_behavior_handler(uint8_t device_id);
static void app_bt_audio_hfp_get_clcc_timeout_handler(void const *param);
static void app_bt_audio_abandon_call_focus(struct BT_DEVICE_T *device);
static void app_bt_audio_self_ring_tone_play_check(struct BT_DEVICE_T *curr_device);
POSSIBLY_UNUSED static void app_bt_audio_ringtone_request_focus(struct BT_DEVICE_T *device);
static void app_bt_audio_check_hf_pause_a2dp_timer_handler(void const *param);
#endif
#ifdef BT_HFP_SUPPORT
osTimerDef (APP_HFP_DELAY_SEND_HOLD_TIMER0, app_bt_delay_send_hfp_hold_callback);
osTimerDef (APP_HFP_GET_CLCC_TIMER0, app_bt_audio_hfp_get_clcc_timeout_handler);
osTimerDef (APP_SELF_RING_TONE_PLAY_TIMER0, app_bt_audio_self_ring_tone_play_timer_handler);
osTimerDef (APP_CHECK_HF_PAUSE_A2DP_TIMER0, app_bt_audio_check_hf_pause_a2dp_timer_handler);
#if BT_DEVICE_NUM > 1
osTimerDef (APP_HFP_DELAY_SEND_HOLD_TIMER1, app_bt_delay_send_hfp_hold_callback);
osTimerDef (APP_HFP_GET_CLCC_TIMER1, app_bt_audio_hfp_get_clcc_timeout_handler);
osTimerDef (APP_SELF_RING_TONE_PLAY_TIMER1, app_bt_audio_self_ring_tone_play_timer_handler);
osTimerDef (APP_CHECK_HF_PAUSE_A2DP_TIMER1, app_bt_audio_check_hf_pause_a2dp_timer_handler);
#endif
#if BT_DEVICE_NUM > 2
osTimerDef (APP_HFP_DELAY_SEND_HOLD_TIMER2, app_bt_delay_send_hfp_hold_callback);
osTimerDef (APP_HFP_GET_CLCC_TIMER2, app_bt_audio_hfp_get_clcc_timeout_handler);
osTimerDef (APP_SELF_RING_TONE_PLAY_TIMER2, app_bt_audio_self_ring_tone_play_timer_handler);
osTimerDef (APP_CHECK_HF_PAUSE_A2DP_TIMER2, app_bt_audio_check_hf_pause_a2dp_timer_handler);
#endif
#endif

#ifdef BT_A2DP_SUPPORT
osTimerDef (APP_A2DP_STREAM_RECHECK_TIMER0, app_bt_audio_a2dp_stream_recheck_timer_callback);
osTimerDef (APP_A2DP_ABANDON_FOCUS_TIMER0, app_bt_audio_abandon_focus_timer_handler);
osTimerDef (APP_CHECK_A2DP_RESTERAMING_TIMER0, app_bt_audio_check_a2dp_restreaming_timer_handler);
osTimerDef (APP_A2DP_DELAY_PLAY_A2DP_TIMER0, app_bt_audio_delay_play_a2dp_timer_handler);
osTimerDef (APP_AVRCP_AUTO_CONNECT_TIMER0, app_bt_avrcp_auto_connect_timer_callback);
#if BT_DEVICE_NUM > 1
osTimerDef (APP_A2DP_STREAM_RECHECK_TIMER1, app_bt_audio_a2dp_stream_recheck_timer_callback);
osTimerDef (APP_CHECK_A2DP_RESTERAMING_TIMER1, app_bt_audio_check_a2dp_restreaming_timer_handler);
osTimerDef (APP_A2DP_DELAY_PLAY_A2DP_TIMER1, app_bt_audio_delay_play_a2dp_timer_handler);
osTimerDef (APP_A2DP_ABANDON_FOCUS_TIMER1, app_bt_audio_abandon_focus_timer_handler);
osTimerDef (APP_AVRCP_AUTO_CONNECT_TIMER1, app_bt_avrcp_auto_connect_timer_callback);
#endif
#if BT_DEVICE_NUM > 2
osTimerDef (APP_A2DP_STREAM_RECHECK_TIMER2, app_bt_audio_a2dp_stream_recheck_timer_callback);
osTimerDef (APP_A2DP_ABANDON_FOCUS_TIMER2, app_bt_audio_abandon_focus_timer_handler);
osTimerDef (APP_CHECK_A2DP_RESTERAMING_TIMER2, app_bt_audio_check_a2dp_restreaming_timer_handler);
osTimerDef (APP_A2DP_DELAY_PLAY_A2DP_TIMER2, app_bt_audio_delay_play_a2dp_timer_handler);
osTimerDef (APP_AVRCP_AUTO_CONNECT_TIMER2, app_bt_avrcp_auto_connect_timer_callback);
#endif
#endif
osTimerDef (APP_BT_DEVICE_STREAM_AVALIABLE_TIMER0, app_bt_audio_stream_check_timer_callback);
#if BT_DEVICE_NUM > 1
osTimerDef (APP_BT_DEVICE_STREAM_AVALIABLE_TIMER1, app_bt_audio_stream_check_timer_callback);
#endif
#if BT_DEVICE_NUM > 2
osTimerDef (APP_BT_DEVICE_STREAM_AVALIABLE_TIMER2, app_bt_audio_stream_check_timer_callback);
#endif

uint8_t app_bt_audio_get_curr_playing_sco()
{
#ifdef BT_HFP_SUPPORT
    return app_bt_manager.curr_playing_sco_id;
#endif
    return BT_DEVICE_INVALID_ID;
}

uint8_t app_bt_audio_count_connected_sco()
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t count = 0;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
        {
            count += 1;
        }
    }
    return count;
#endif
    return 0;
}

static void app_bt_audio_player(app_bt_audio_action_t action, uint8_t device_id, uint32_t aud_id)
{
    if(bt_audio_player)
    {
        bt_audio_player(action, device_id, aud_id);
    }
}

static void app_bt_audio_streaming_ava_timer_start(uint8_t device_id)
{
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);
    if(curr_device->bt_policy.streaming_ava_check_timer == NULL)
    {
        if(device_id == 0)
        {
            curr_device->bt_policy.streaming_ava_check_timer = osTimerCreate(osTimer(APP_BT_DEVICE_STREAM_AVALIABLE_TIMER0), osTimerOnce, curr_device);
        }
#if BT_DEVICE_NUM > 1
        else if(device_id == 1)
        {
            curr_device->bt_policy.streaming_ava_check_timer = osTimerCreate(osTimer(APP_BT_DEVICE_STREAM_AVALIABLE_TIMER1), osTimerOnce, curr_device);
        }
#endif
#if BT_DEVICE_NUM > 2
        else if(device_id == 3)
        {
            curr_device->bt_policy.streaming_ava_check_timer = osTimerCreate(osTimer(APP_BT_DEVICE_STREAM_AVALIABLE_TIMER2), osTimerOnce, curr_device);
        }
#endif
    }
    osTimerStart(curr_device->bt_policy.streaming_ava_check_timer, APP_BT_AUDIO_STREAM_AVA_CHECK_MS);
    DEBUG_INFO(1,"[d%x] ava streaming timer start", device_id);
}

static void app_bt_audio_streaming_ava_timer_stop(uint8_t device_id)
{
    struct BT_DEVICE_T* curr_device = app_bt_get_device(device_id);
    if(curr_device->bt_policy.streaming_ava_check_timer)
    {
        osTimerStop(curr_device->bt_policy.streaming_ava_check_timer);
        osTimerDelete(curr_device->bt_policy.streaming_ava_check_timer);
        curr_device->bt_policy.streaming_ava_check_timer = NULL;
        DEBUG_INFO(1,"[d%x] ava streaming timer stop", device_id);
    }
}

static void app_bt_audio_stream_check_timer_callback(void const *param)
{
    struct BT_DEVICE_T* curr_device = (struct BT_DEVICE_T *)param;
    audio_focus_req_info_t* top_focus = app_audio_get_curr_audio_focus();
    if(top_focus)
    {
        bool is_call = (top_focus->device_info.stream_type == USAGE_CALL);
        bool is_music = (top_focus->device_info.stream_type == USAGE_MEDIA);
        if(top_focus->device_info.audio_type == AUDIO_TYPE_BT && top_focus->device_info.device_idx == curr_device->device_id)
        {
            DEBUG_INFO(4,"[STREAM][CHK]music[%d/%d], call[%d/%d]",is_music, curr_device->a2dp_streamming, is_call, curr_device->hf_audio_state);
            if(is_music && curr_device->a2dp_streamming == false)
            {
                app_bt_audio_abandon_audio_focus(curr_device, USAGE_MEDIA);
            }
            if(is_call && curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON)
            {
                app_bt_audio_abandon_audio_focus(curr_device, USAGE_CALL);
            }
        }
    }
    app_bt_audio_streaming_ava_timer_stop(curr_device->device_id);
    DEBUG_INFO(1, "%s", __func__);
}

void app_bt_audio_event_callback_init(int(*cb)(bt_bdaddr_t *addr, enum app_bt_base_event_t event, uint32_t data))
{
    app_bt_audio_event_cb = cb;
}

void app_bt_audio_profile_timer_init(void)
{
    for (int i = 0; i < BT_DEVICE_NUM; i++ )
    {
        struct BT_DEVICE_T* curr_device = app_bt_get_device(i);
        if (i == 0)
        {
#ifdef BT_HFP_SUPPORT
            curr_device->bt_policy.clcc_timer =  osTimerCreate(osTimer(APP_HFP_GET_CLCC_TIMER0), osTimerOnce, curr_device);
            curr_device->bt_policy.hfp_delay_send_hold_timer = osTimerCreate(osTimer(APP_HFP_DELAY_SEND_HOLD_TIMER0), osTimerOnce, curr_device);
            curr_device->bt_policy.self_ring_tone_play_timer = osTimerCreate(osTimer(APP_SELF_RING_TONE_PLAY_TIMER0), osTimerOnce, curr_device);
            curr_device->bt_policy.delay_abandon_a2dp_focus_timer = osTimerCreate(osTimer(APP_CHECK_HF_PAUSE_A2DP_TIMER0), osTimerOnce, curr_device);
#endif
#ifdef BT_A2DP_SUPPORT
            curr_device->bt_policy.abandon_focus_timer = osTimerCreate(osTimer(APP_A2DP_ABANDON_FOCUS_TIMER0), osTimerOnce, curr_device);
            curr_device->bt_policy.check_a2dp_restreaming_timer = osTimerCreate(osTimer(APP_CHECK_A2DP_RESTERAMING_TIMER0), osTimerOnce, curr_device);
            curr_device->bt_policy.delay_play_a2dp_timer = osTimerCreate(osTimer(APP_A2DP_DELAY_PLAY_A2DP_TIMER0), osTimerOnce, curr_device);
            curr_device->bt_policy.a2dp_stream_recheck_timer = osTimerCreate(osTimer(APP_A2DP_STREAM_RECHECK_TIMER0), osTimerOnce, curr_device);
            curr_device->bt_policy.avrcp_auto_connect_timer = osTimerCreate(osTimer(APP_AVRCP_AUTO_CONNECT_TIMER0), osTimerOnce, curr_device);
#endif
        }
#if BT_DEVICE_NUM > 1
        else if (i == 1)
        {
#ifdef BT_HFP_SUPPORT
            curr_device->bt_policy.clcc_timer =  osTimerCreate(osTimer(APP_HFP_GET_CLCC_TIMER1), osTimerOnce, curr_device);
            curr_device->bt_policy.hfp_delay_send_hold_timer = osTimerCreate(osTimer(APP_HFP_DELAY_SEND_HOLD_TIMER1), osTimerOnce, curr_device);
            curr_device->bt_policy.self_ring_tone_play_timer = osTimerCreate(osTimer(APP_SELF_RING_TONE_PLAY_TIMER1), osTimerOnce, curr_device);
            curr_device->bt_policy.delay_abandon_a2dp_focus_timer = osTimerCreate(osTimer(APP_CHECK_HF_PAUSE_A2DP_TIMER1), osTimerOnce, curr_device);
#endif
#ifdef BT_A2DP_SUPPORT
            curr_device->bt_policy.abandon_focus_timer = osTimerCreate(osTimer(APP_A2DP_ABANDON_FOCUS_TIMER1), osTimerOnce, curr_device);
            curr_device->bt_policy.check_a2dp_restreaming_timer = osTimerCreate(osTimer(APP_CHECK_A2DP_RESTERAMING_TIMER1), osTimerOnce, curr_device);
            curr_device->bt_policy.delay_play_a2dp_timer = osTimerCreate(osTimer(APP_A2DP_DELAY_PLAY_A2DP_TIMER1), osTimerOnce, curr_device);
            curr_device->bt_policy.a2dp_stream_recheck_timer = osTimerCreate(osTimer(APP_A2DP_STREAM_RECHECK_TIMER1), osTimerOnce, curr_device);
            curr_device->bt_policy.avrcp_auto_connect_timer = osTimerCreate(osTimer(APP_AVRCP_AUTO_CONNECT_TIMER1), osTimerOnce, curr_device);
#endif
        }
#endif
#if BT_DEVICE_NUM > 2
        else if (i == 2)
        {
#ifdef BT_HFP_SUPPORT
            curr_device->bt_policy.clcc_timer = osTimerCreate(osTimer(APP_HFP_GET_CLCC_TIMER2), osTimerOnce, curr_device);
            curr_device->bt_policy.hfp_delay_send_hold_timer = osTimerCreate(osTimer(APP_HFP_DELAY_SEND_HOLD_TIMER2),osTimerOnce, curr_device);
            curr_device->bt_policy.self_ring_tone_play_timer = osTimerCreate(osTimer(APP_SELF_RING_TONE_PLAY_TIMER2),osTimerOnce, curr_device);
            curr_device->bt_policy.delay_abandon_a2dp_focus_timer = osTimerCreate(osTimer(APP_CHECK_HF_PAUSE_A2DP_TIMER2), osTimerOnce, curr_device);
#endif
#ifdef BT_A2DP_SUPPORT
            curr_device->bt_policy.abandon_focus_timer = osTimerCreate(osTimer(APP_A2DP_ABANDON_FOCUS_TIMER2), osTimerOnce, curr_device);
            curr_device->bt_policy.check_a2dp_restreaming_timer = osTimerCreate(osTimer(APP_CHECK_A2DP_RESTERAMING_TIMER2), osTimerOnce, curr_device);
            curr_device->bt_policy.delay_play_a2dp_timer = osTimerCreate(osTimer(APP_A2DP_DELAY_PLAY_A2DP_TIMER2), osTimerOnce, curr_device);
            curr_device->bt_policy.a2dp_stream_recheck_timer = osTimerCreate(osTimer(APP_A2DP_STREAM_RECHECK_TIMER2), osTimerOnce, curr_device);
            curr_device->bt_policy.avrcp_auto_connect_timer = osTimerCreate(osTimer(APP_AVRCP_AUTO_CONNECT_TIMER2), osTimerOnce, curr_device);
#endif
        }
#endif
    }
}

void app_bt_audio_profile_timer_deinit(void)
{
    for (int i = 0; i < BT_DEVICE_NUM; i++ )
    {
        struct BT_DEVICE_T* curr_device = app_bt_get_device(i);

#ifdef BT_HFP_SUPPORT
        osTimerDelete(curr_device->bt_policy.clcc_timer);
        osTimerDelete(curr_device->bt_policy.hfp_delay_send_hold_timer);
        osTimerDelete(curr_device->bt_policy.self_ring_tone_play_timer);
        curr_device->bt_policy.clcc_timer = NULL;
        curr_device->bt_policy.hfp_delay_send_hold_timer = NULL;
        curr_device->bt_policy.self_ring_tone_play_timer = NULL;
#endif
#ifdef BT_A2DP_SUPPORT
        osTimerDelete(curr_device->bt_policy.abandon_focus_timer);
        osTimerDelete(curr_device->bt_policy.check_a2dp_restreaming_timer);
        osTimerDelete(curr_device->bt_policy.delay_play_a2dp_timer);
        osTimerDelete(curr_device->bt_policy.a2dp_stream_recheck_timer);
        curr_device->bt_policy.abandon_focus_timer = NULL;
        curr_device->bt_policy.check_a2dp_restreaming_timer = NULL;
        curr_device->bt_policy.delay_play_a2dp_timer = NULL;
        curr_device->bt_policy.a2dp_stream_recheck_timer = NULL;
#endif
    }
}

#ifdef APP_SOUND_ENABLE
static local_stream_status_changed bt_local_stream_changed = NULL;
void app_bt_audio_register_local_stream_callback(local_stream_status_changed cb)
{
    bt_local_stream_changed = cb;
}
#endif

void app_bt_audio_init_config_postphase(const bt_am_attributes_t *config)
{
    if (config->music_preempt_play_mode)
    {
        DEBUG_INFO(7, "%s ori a2dp prompt action %d,call_pause_a2dp:%d sco %d%d a2dp:%d", __func__,
                config->bg_a2dp_action,
                config->pause_a2dp_when_call_exist,
                config->call_preempt_play_mode,
                config->second_sco_handle_mode,
                config->a2dp_prompt_delay_ms);
    }
    else
    {
        DEBUG_INFO(6, "%s ori a2dp non-prompt action %d,call_pause_a2dp:%d sco %d%d%d", __func__,
                config->bg_a2dp_action,
                config->pause_a2dp_when_call_exist,
                config->call_preempt_play_mode,
                config->keep_only_one_stream_close_connected_a2dp,
                config->second_sco_handle_mode);
    }
}

uint32_t app_bt_audio_create_new_prio(void)
{
    return ++app_bt_manager.audio_prio_seed;
}

static inline void app_bt_audio_set_audio_focus(struct BT_DEVICE_T *device,AUDIO_USAGE_TYPE_E stream_type,int focus_state)
{
    if(stream_type == USAGE_MEDIA)
    {
        device->bt_policy.a2dp_audio_focus = focus_state;
    }
    else if(stream_type == USAGE_CALL)
    {
        device->bt_policy.call_audio_focus = focus_state;
    }
    else if((stream_type == USAGE_RINGTONE))
    {
        device->bt_policy.ring_audio_focus = focus_state;
    }
}

uint8_t app_bt_audio_get_streaming_device_num(void)
{
    uint8_t count = 0;
    struct BT_DEVICE_T* curr_device = NULL;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (curr_device)
        {
            if ((curr_device->a2dp_streamming) || curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
            {
                count += 1;
            }
        }
    }

    return count;
}

uint8_t app_bt_audio_select_connected_device(void)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t device_id = BT_DEVICE_INVALID_ID;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (curr_device->acl_is_connected)
        {
            device_id = i;
        }
    }

    return device_id;
}

uint8_t app_bt_audio_select_another_connected_device(uint8_t device_id)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t dev_id = BT_DEVICE_INVALID_ID;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        if(i == device_id)
        {
            continue;
        }
        curr_device = app_bt_get_device(i);
        if (curr_device->acl_is_connected)
        {
            dev_id = i;
        }
    }

    return dev_id;
}

// TODO:  use common interface
uint8_t app_bt_audio_get_device_for_user_action(void)
{
    uint8_t device_id = BT_DEVICE_INVALID_ID;
#ifdef BT_HFP_SUPPORT
    device_id = app_bt_audio_select_hfp_call_activity_device();
#endif
    if (device_id == BT_DEVICE_INVALID_ID)
    {
#ifdef BT_A2DP_SUPPORT
        device_id = app_bt_audio_get_curr_a2dp_device();
#endif
        if(device_id == BT_DEVICE_INVALID_ID)
        {
            device_id = app_bt_audio_select_connected_device();
        }
    }
    return device_id;
}

static uint8_t app_bt_audio_get_stream_event(struct BT_DEVICE_T *device)
{
    uint8_t stream_event = AUDIO_STATUS_DEVICE_IDLE;
#ifdef BT_HFP_SUPPORT
    bool hfp_idle = app_bt_audio_device_is_hfp_idle_state(device->device_id);
    bt_hfp_call_setup_t    current_callSetup  = device->hfchan_callSetup;
    bt_hfp_call_active_t   current_call       = device->hfchan_call;
    DEBUG_INFO(0, "(d%d)get_stream_event: callSetup:%d, call:%d", device->device_id, current_callSetup, current_call);
    if(hfp_idle)
    {
#endif
        if(!device->a2dp_streamming)
        {
            stream_event = AUDIO_STATUS_DEVICE_IDLE;
        }

        if(device->a2dp_streamming)
        {
            //TO DO:distingnish music\live\prompt\game
            stream_event = AUDIO_STATUS_DEVICE_A2DP_MUSIC;
        }
#ifdef BT_HFP_SUPPORT
    }
    else
    {
        if(current_callSetup == BT_HFP_CALL_SETUP_IN
           && current_call == BT_HFP_CALL_NONE)
        {
            stream_event = AUDIO_STATUS_DEVICE_HFP_INCOMING;
        }
        else if(current_callSetup >= BT_HFP_CALL_SETUP_OUT
                && current_call == BT_HFP_CALL_NONE)
        {
            stream_event = AUDIO_STATUS_DEVICE_HFP_OUTGOING;
        }
        else
        {
            stream_event = AUDIO_STATUS_DEVICE_HFP_CALL;
        }
    }
#endif
    return stream_event;
}

static int app_bt_audio_request_audio_focus(struct BT_DEVICE_T *device,int request_type,AUDIO_USAGE_TYPE_E stream_type,bool allow_delay)
{
    audio_focus_req_info_t request_info;
    int ret;
    int audio_focus_change;
    memset(&request_info, 0, sizeof(audio_focus_req_info_t));
    memcpy((uint8_t*)&request_info.device_info.device_addr.address[0],(void*)&device->remote,sizeof(bt_bdaddr_t));
    request_info.device_info.device_idx = device->device_id;
    request_info.device_info.audio_type = AUDIO_TYPE_BT;
    request_info.device_info.focus_request_type = request_type;
    request_info.device_info.stream_type = stream_type;
    request_info.device_info.delayed_focus_allow = allow_delay;
    request_info.device_info.stream_event = (AUDIO_STATUS_DEVICE_EVNET)app_bt_audio_get_stream_event(device);
    if(stream_type == USAGE_MEDIA)
    {
#ifdef BT_A2DP_SUPPORT
        request_info.focus_changed_listener = device->bt_policy.a2dp_focus_changed_listener;
        request_info.ext_policy = app_bt_audio_music_ext_policy;
#endif
    }
    else if(stream_type == USAGE_CALL)
    {
#ifdef BT_HFP_SUPPORT
        request_info.focus_changed_listener = device->bt_policy.sco_focus_changed_listener;
        if(app_bt_manager.config.virtual_call_handle == VIRTUAL_HANDLE_NON_PROMPT ||
           app_bt_manager.config.virtual_call_handle == VIRTUAL_HANDLE_NON_PROMPTED)
        {
            request_info.ext_policy = app_bt_audio_virtual_call_ext_policy;
        }else{
            request_info.ext_policy = app_bt_audio_hfp_stream_ext_policy;
        }
    }
    else if(stream_type == USAGE_RINGTONE)
    {
        request_info.focus_changed_listener = device->bt_policy.ring_focus_changed_listener;
        request_info.ext_policy = app_bt_audio_ringtone_stream_ext_policy;
#endif
    }
    ret = app_audio_request_focus(&request_info);
    if(ret == AUDIOFOCUS_REQUEST_GRANTED)
    {
        audio_focus_change = AUDIOFOCUS_GAIN;
        DEBUG_INFO(0,"audio_policy:bt request audio focus sucess!");
    }
    else if(ret == AUDIOFOCUS_REQUEST_DELAYED)
    {
        audio_focus_change = AUDIOFOCUS_LOSS_TRANSIENT;
        DEBUG_INFO(0,"audio_policy:bt request audio focus delay!");
    }
    else /* AUDIOFOCUS_REQUEST_FAILED */
    {
        audio_focus_change = AUDIOFOCUS_LOSS;
        DEBUG_INFO(0,"audio_policy:bt request audio focus fail!");
    }
#if defined(BT_BLEAUDIO_COEXIST)
    request_info.focus_changed_listener(device->device_id, stream_type, audio_focus_change);
#else
    app_bt_audio_set_audio_focus(device,stream_type, audio_focus_change);
#endif
    return ret;
}

static void app_bt_audio_abandon_audio_focus(struct BT_DEVICE_T *device,AUDIO_USAGE_TYPE_E stream_type)
{
    audio_focus_req_info_t removed_fouces;

    memcpy((uint8_t*)&removed_fouces.device_info.device_addr,(void*)&device->remote,sizeof(bt_bdaddr_t));
    removed_fouces.device_info.device_idx = device->device_id;
    removed_fouces.device_info.audio_type = AUDIO_TYPE_BT;
    removed_fouces.device_info.stream_type = stream_type;

    if(stream_type == USAGE_MEDIA)
    {
#ifdef BT_A2DP_SUPPORT
        removed_fouces.focus_changed_listener = device->bt_policy.a2dp_focus_changed_listener;
        removed_fouces.ext_policy = app_bt_audio_music_ext_policy;
#endif
    }
    else if(stream_type == USAGE_CALL)
    {
#ifdef BT_HFP_SUPPORT
        removed_fouces.focus_changed_listener = device->bt_policy.sco_focus_changed_listener;
        removed_fouces.ext_policy = app_bt_audio_hfp_stream_ext_policy;
    }
    else if(stream_type == USAGE_RINGTONE)
    {
        removed_fouces.focus_changed_listener = device->bt_policy.ring_focus_changed_listener;
        removed_fouces.ext_policy = app_bt_audio_ringtone_stream_ext_policy;
#endif
    }
    app_audio_abandon_focus(&removed_fouces);
    app_bt_audio_set_audio_focus(device,stream_type, AUDIOFOCUS_NONE);
}

static void app_bt_audio_abanon_focus(struct BT_DEVICE_T *device)
{
    AUDIO_USAGE_TYPE_E focus_type = app_audio_get_curr_audio_stream_type(AUDIO_TYPE_BT, device->device_id);
    if(focus_type != USAGE_UNKNOWN)
    {
        app_bt_audio_abandon_audio_focus(device, focus_type);
    }
}

bool app_bt_audio_allow_send_profile_immediate(void *remote)
{
    if(remote == NULL)
    {
        return false;
    }
    if(app_bt_count_connected_device() < 2 || app_bt_manager.curr_playing_a2dp_id == BT_DEVICE_INVALID_ID)
    {
        return true;
    }
    struct BT_DEVICE_T *curr_play_device = app_bt_get_device(app_bt_manager.curr_playing_a2dp_id);
    uint8_t device_id = app_bt_get_device_id_byaddr((bt_bdaddr_t *)remote);
    if(device_id == app_bt_manager.curr_playing_a2dp_id)
    {
        return true;
    }
    else
    {
        if(ap_is_a2dp_profile_exchanged(&curr_play_device->remote))
        {
            return true;
        }
        else
        {
            DEBUG_INFO(1,"(d%x)waiting another device send profile fristlly",device_id);
            return false;
        }
    }
}

POSSIBLY_UNUSED static void app_bt_audio_push_request_blow_top_focus(struct BT_DEVICE_T *device)
{
    audio_focus_req_info_t request_info;
    memcpy((uint8_t*)&request_info.device_info.device_addr,(void*)&device->remote,sizeof(bt_bdaddr_t));
    request_info.device_info.device_idx = device->device_id;
    request_info.device_info.audio_type = AUDIO_TYPE_BT;
    request_info.device_info.focus_request_type = AUDIOFOCUS_GAIN;
    request_info.device_info.stream_type = USAGE_MEDIA;
    request_info.device_info.delayed_focus_allow = false;
#ifdef BT_A2DP_SUPPORT
    request_info.focus_changed_listener = device->bt_policy.a2dp_focus_changed_listener;
    request_info.ext_policy = app_bt_audio_music_ext_policy;
#endif
    app_audio_focus_insert_blow_top_focus(&request_info);
}

static void app_bt_audio_focus_empty_check_valid_stream(uint8_t device_id)
{
    struct BT_DEVICE_T* device = NULL;
    uint8_t another_device_id = BT_DEVICE_INVALID_ID;
#ifdef BT_HFP_SUPPORT
    bt_bdaddr_t zero_addr = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    if(memcmp(&pc_addr.address[0], &zero_addr.address[0], 6))
    {
        ap_connect_acl(&pc_addr);
        memcpy(&pc_addr.address[0], &zero_addr.address[0], 6);
        DEBUG_INFO(0,"audio_pc_policy:reconnected pc frist");
        return;
    }
#endif
    if(app_bt_manager.config.auto_resume_stream_when_focus_empty)
    {
#ifdef BT_HFP_SUPPORT
        another_device_id = app_bt_audio_select_another_call_active_hfp(device_id);
        if(another_device_id != BT_DEVICE_INVALID_ID)
        {
            app_bt_audio_route_sco_path_back_to_earbud(another_device_id, true);
            DEBUG_INFO(2,"d%x %s", another_device_id, __func__);
            return;
        }
        another_device_id = app_bt_audio_select_another_call_setup_hfp(device_id);
        if(another_device_id != BT_DEVICE_INVALID_ID)
        {
            device = app_bt_get_device(another_device_id);
            if(device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN &&
            !btif_hf_is_inbandring_enabled(device->hf_channel))
            {
                app_bt_audio_self_ring_tone_play_check(device);
                DEBUG_INFO(1,"d%x focus_empty_request_ringtone", another_device_id);
            }
            else
            {
                app_bt_audio_route_sco_path_back_to_earbud(another_device_id, true);
            }
            return;
        }
        another_device_id = app_bt_audio_select_another_connected_device(device_id);
        if (another_device_id != BT_DEVICE_INVALID_ID)
        {
            device = app_bt_get_device(another_device_id);
            if (device == NULL)
            {
                DEBUG_INFO(0, "device NULL, another_device_id %d", another_device_id);
                return;
            }
            if (device->acl_is_connected == false || device->hf_conn_flag == false)
            {
                DEBUG_INFO(0, "d(%d) acl or hfp not conn acl:%d hfp: %d", another_device_id, device->acl_is_connected, device->hf_conn_flag);
                app_audio_policy_set_bt_ble_active_link(INVALID_MODE, 0xFFFF);
                return;
            }
            // Guide the SCO back to the headset for some software(eg. zoom) in PC
            if (device->bt_policy.is_need_recon_hfp_after_hfp_dis == true)
            {
                DEBUG_INFO(0, "disc hfp for SCO back to headset");
                if (ap_is_acl_disconnecting(&device->remote))
                {
                    DEBUG_INFO(2,"(d%x) disconnecting", device->device_id);
                }
                else
                {
                    app_bt_disconnect_hfp_profile(device->hf_channel);
                    if (device->bt_policy.reconn_hfp_timer != NULL)
                    {
                        osTimerStart(device->bt_policy.reconn_hfp_timer, APP_BT_AUDIO_HFP_RECONN_MS);
                    }
                    else
                    {
                        DEBUG_INFO(2,"(d%x) plz check time NULL", device->device_id);
                    }
                    device->bt_policy.is_need_recon_hfp_after_hfp_dis = false;
                }
            }
        }
#endif // BT_HFP_SUPPORT
#ifdef BT_A2DP_SUPPORT
        another_device_id = app_bt_audio_select_another_streaming_a2dp(device_id);
        if(another_device_id != BT_DEVICE_INVALID_ID)
        {
            device = app_bt_get_device(another_device_id);
            DEBUG_INFO(1,"d%x Tiktok or tencent request focus again!",another_device_id);
            app_bt_audio_a2dp_request_to_play(device);
            return;
        }
#endif
    }
    app_audio_policy_set_bt_ble_active_link(INVALID_MODE, 0xFFFF);
}

void app_bt_audio_init_focus_listener(void* device)
{
    struct BT_DEVICE_T* bt_device = (struct BT_DEVICE_T*)device;

    bt_device->bt_policy.a2dp_streaming_available = false;
    bt_device->bt_policy.sco_streaming_available = false;
    bt_device->bt_policy.a2dp_audio_focus  = AUDIOFOCUS_NONE;
    bt_device->bt_policy.call_audio_focus  = AUDIOFOCUS_NONE;
#ifdef BT_A2DP_SUPPORT
    bt_device->bt_policy.a2dp_focus_changed_listener = app_bt_on_a2dp_audio_focus_change;
#endif
#ifdef BT_HFP_SUPPORT
    bt_device->bt_policy.sco_focus_changed_listener = app_bt_on_call_audio_focus_change;
    bt_device->bt_policy.ring_focus_changed_listener = app_bt_on_ring_audio_focus_change;
#endif
}

POSSIBLY_UNUSED static void app_bt_audio_tws_sync_info_report(uint32_t opCode, uint8_t *buf, uint8_t len)
{
    bt_bdaddr_t * addr = (bt_bdaddr_t *)buf;
    if (opCode == APP_BT_SYNC_OP_ABANDON_DELAY)
    {
        DEBUG_INFO(0,"app_bt_audio_tws_sync_info_report addr:%02x:%02x:*:*:*:%02x",
            addr->address[0], addr->address[1], addr->address[5]);
#ifdef BT_HFP_SUPPORT
        if (!app_bt_audio_operate_abandon_device_addr(true, (bt_bdaddr_t *)buf))
        {
            DEBUG_INFO(0, "audio_policy:push abandon_device_addr fail!!!");
        }
#endif
    }
}

void app_bt_audio_strategy_init(void)
{
    DEBUG_INFO(0, "%s", __func__);
    ap_a2dp_send_allow_init(app_bt_audio_allow_send_profile_immediate);
    app_af_empty_search_init(app_bt_audio_focus_empty_check_valid_stream);
#ifdef BT_SVC_MODULE_TWS_ENABLED
    app_bt_sync_register_report_info_callback(app_bt_audio_tws_sync_info_report);
#endif
    memset(&pc_addr, 0, sizeof(pc_addr));
}

void app_bt_audio_strategy_deinit(void)
{
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    app_tws_ibrt_allow_send_profile_init(NULL);
#endif
    app_af_empty_search_init(NULL);
    memset(&pc_addr, 0, sizeof(pc_addr));
}

void app_bt_audio_handle_profile_exchanged_done(void)
{
    uint8_t focus_buff[APP_BT_AUDIO_FOCOUS_DATA_SIZE];
    focus_buff[0] = (uint8_t)app_audio_focus_ctrl_stack_length();
    if(focus_buff[0] == 0)
    {
        DEBUG_INFO(1,"audio_policy:no any device in streaming!!!");
        return;
    }
    uint16_t length = app_audio_focus_get_device_info(&focus_buff[1]);
    ap_ext_cmd_send_focus_info(focus_buff, length+1, false);
}

bool app_bt_audio_all_profile_exchanged(void)
{
    uint8_t num = 0;
    struct BT_DEVICE_T *curr_device = NULL;

    for(uint8_t i=0; i<BT_DEVICE_NUM; i++)
    {
        curr_device = app_bt_get_device(i);
        if(ap_is_profile_exchanged(&curr_device->remote))
        {
            num++;
        }
    }
    DEBUG_INFO(1,"audio_policy profile exchanged num:%d", num);
    return num == BT_DEVICE_NUM;
}

static int app_bt_audio_slave_request_focus(focus_device_info_t *device_info, bool top)
{
    audio_focus_req_info_t request_info;
    memset(&request_info, 0, sizeof(audio_focus_req_info_t));
    memcpy((uint8_t*)&request_info.device_info.device_addr.address[0],(void*)&device_info->device_addr, sizeof(bt_bdaddr_t));
    request_info.device_info.device_idx = device_info->device_idx;
    request_info.device_info.audio_type = device_info->audio_type;
    request_info.device_info.focus_request_type = device_info->focus_request_type;
    request_info.device_info.stream_type = device_info->stream_type;
    request_info.device_info.delayed_focus_allow = false;

    if(device_info->audio_type == AUDIO_TYPE_BT)
    {
        struct BT_DEVICE_T* device = app_bt_get_device(device_info->device_idx);
        if(device_info->stream_type == USAGE_MEDIA)
        {
#ifdef BT_A2DP_SUPPORT
            request_info.focus_changed_listener = device->bt_policy.a2dp_focus_changed_listener;
            request_info.ext_policy = app_bt_audio_music_ext_policy;
#endif
        }
#ifdef BT_HFP_SUPPORT
        else if(device_info->stream_type == USAGE_CALL)
        {
            request_info.focus_changed_listener = device->bt_policy.sco_focus_changed_listener;
            if(app_bt_manager.config.virtual_call_handle == VIRTUAL_HANDLE_NON_PROMPT ||
               app_bt_manager.config.virtual_call_handle == VIRTUAL_HANDLE_NON_PROMPTED)
            {
                request_info.ext_policy = app_bt_audio_virtual_call_ext_policy;
            }else{
                request_info.ext_policy = app_bt_audio_hfp_stream_ext_policy;
            }
        }
        else if(device_info->stream_type == USAGE_RINGTONE)
        {
            request_info.focus_changed_listener = device->bt_policy.ring_focus_changed_listener;
            request_info.ext_policy = app_bt_audio_ringtone_stream_ext_policy;
        }
#endif
    }
    else
    {
        DEBUG_INFO(0,"bt audio cant handle other audio device");
        return AUDIOFOCUS_REQUEST_FAILED;
    }
    return app_audio_handle_peer_focus(&request_info, top);
}

bool app_bt_audio_handle_peer_focus_info(uint8_t *buff, uint16_t length)
{
    uint8_t offset = 0;
    uint8_t local_device_id = BT_DEVICE_INVALID_ID;
    uint8_t peer_stack_len = buff[0];
    struct BT_DEVICE_T* curr_device = NULL;
    focus_device_info_t device_info;
    offset = offset + 1;
    audio_focus_req_info_t* top_focus = app_audio_get_curr_audio_focus();
    if(top_focus == NULL)
    {
        return false;
    }
    memcpy(&device_info, &buff[offset], sizeof(focus_device_info_t));
    offset = offset + sizeof(focus_device_info_t);
    DEBUG_INFO(1,"focus stack audio type:%s", app_audio_audio_type_to_string(device_info.audio_type));
    DEBUG_INFO(1,"focus stack request type:%d", device_info.focus_request_type);
    DEBUG_INFO(1,"focus stack media type:%s", app_audio_media_type_to_string(device_info.stream_type));
    DUMP8("%02x ",&device_info.device_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);
    if(device_info.audio_type == top_focus->device_info.audio_type &&
       device_info.stream_type == top_focus->device_info.stream_type &&
       memcmp(&top_focus->device_info.device_addr.address[0], &device_info.device_addr.address[0], 6) == 0)
    {
        DEBUG_INFO(0,"audio_policy:curr_focus == peer focus!!!");
    }
    else
    {
        if(device_info.audio_type == AUDIO_TYPE_BT)
        {
            local_device_id = app_bt_get_device_id_byaddr((const bt_bdaddr_t *)&device_info.device_addr);
            if(local_device_id != device_info.device_idx){
                device_info.device_idx = local_device_id;
            }
            curr_device = app_bt_get_device(local_device_id);
            if(!curr_device ||
              (!curr_device->a2dp_streamming && device_info.stream_type == USAGE_MEDIA) ||
              (curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON && device_info.stream_type == USAGE_CALL))
            {
                DEBUG_INFO(0,"audio_policy:dont known how to decise");
                return false;
            }
            if(app_bt_audio_slave_request_focus(&device_info, true) == AUDIOFOCUS_REQUEST_GRANTED)
            {
                if(device_info.stream_type == USAGE_MEDIA)
                {
#ifdef BT_A2DP_SUPPORT
                    app_bt_audio_start_a2dp_playing(device_info.device_idx);
#endif
                }
                else if(device_info.stream_type == USAGE_CALL)
                {
#ifdef BT_HFP_SUPPORT
                    app_bt_audio_start_sco_playing(device_info.device_idx);
#endif
                }
                DEBUG_INFO(0,"focus mismatch!!!");
            }
            peer_stack_len = peer_stack_len - 1;
            while(peer_stack_len)
            {
                memcpy(&device_info, &buff[offset], sizeof(focus_device_info_t));
                if(device_info.audio_type == AUDIO_TYPE_BT)
                {
                    local_device_id = app_bt_get_device_id_byaddr(&device_info.device_addr);
                    if(local_device_id != BT_DEVICE_INVALID_ID)
                    {
                        if(local_device_id != device_info.device_idx){
                            device_info.device_idx = local_device_id;
                        }
                        app_bt_audio_slave_request_focus(&device_info, false);
                    }
                    else
                    {
                        DEBUG_INFO(0,"focus mismatch cant find valid device id");
                    }
                }
                else
                {
                    DEBUG_INFO(0,"focus mismatch ble cant handle");
                }
                offset = offset + sizeof(focus_device_info_t);
                peer_stack_len = peer_stack_len - 1;
            }
        }
        else if(device_info.audio_type == AUDIO_TYPE_LE_AUDIO)
        {
            DEBUG_INFO(0,"focus mismatch dont konw how handle");
            return false;
            //TODO:check peer and local in stack,and switch focus if need
        }

        /* Resync focus info */
        uint8_t focus_buff[APP_BT_AUDIO_FOCOUS_DATA_SIZE];
        focus_buff[0] = (uint8_t)app_audio_focus_ctrl_stack_length();
        if (focus_buff[0] == 0)
        {
            DEBUG_INFO(1,"audio_policy:no any device in streaming!!!");
            return false;
        }
        uint16_t focus_buff_len = app_audio_focus_get_device_info(&focus_buff[1]);
        ap_ext_cmd_send_focus_info(focus_buff, focus_buff_len + 1, true);
    }

    return true;
}

bool app_bt_audio_handle_peer_focus_info_rsp(uint8_t *buff, uint16_t length)
{
    uint8_t offset = 0;
    focus_device_info_t device_info;
    audio_focus_req_info_t* top_focus = app_audio_get_curr_audio_focus();
    if(top_focus == NULL)
    {
        return false;
    }

    offset += 1;
    memcpy(&device_info, &buff[offset], sizeof(focus_device_info_t));
    offset = offset + sizeof(focus_device_info_t);

    DEBUG_INFO(1,"focus stack audio type: %s", app_audio_audio_type_to_string(device_info.audio_type));
    DEBUG_INFO(1,"focus stack request type: %d", device_info.focus_request_type);
    DEBUG_INFO(1,"focus stack media type: %s", app_audio_media_type_to_string(device_info.stream_type));
    DUMP8("%02x ",&device_info.device_addr.address, BT_ADDR_OUTPUT_PRINT_NUM);

    if(device_info.audio_type == top_focus->device_info.audio_type &&
       device_info.stream_type == top_focus->device_info.stream_type &&
       memcmp(&top_focus->device_info.device_addr.address[0], &device_info.device_addr.address[0], 6) == 0)
    {
        DEBUG_INFO(0,"audio_policy:curr_focus == peer focus!!!");
    }
    else
    {
        DEBUG_INFO(0,"audio_policy:retry sync focus info!!!");
        uint8_t focus_buff[APP_BT_AUDIO_FOCOUS_DATA_SIZE];
        focus_buff[0] = (uint8_t)app_audio_focus_ctrl_stack_length();
        if(focus_buff[0] == 0)
        {
            DEBUG_INFO(1,"audio_policy:no any device in streaming!!!");
            return false;
        }
        uint16_t focus_buff_len = app_audio_focus_get_device_info(&focus_buff[1]);
        ap_ext_cmd_send_focus_info(focus_buff, focus_buff_len + 1, false);
    }
    return true;
}

bool app_bt_audio_judge_is_pc_by_device_id(uint8 devid)
{
    struct btm_conn_item_t * btm_conn = btm_conn_search_by_device_id(devid);

    if (!btm_conn)
    {
        DEBUG_INFO(0, "btm_conn NULL");
        return false;
    }
    DEBUG_INFO(0, "COD 0X %X %X %X", btm_conn->cod[0], btm_conn->cod[1], btm_conn->cod[2]);
    if ((btm_conn->cod[1]) & 0X01)
    {
        return true;
    }
    else
    {
        return false;
    }
}

#ifdef BT_A2DP_SUPPORT
//To do:sync to peer side
void app_bt_switch_to_prompt_a2dp_mode(void)
{
    app_bt_manager.config.music_preempt_play_mode = true;
}

void app_bt_switch_to_delay_abandon_a2dp_focus_depends_hfp_status(void)
{
    app_bt_manager.config.delay_abandon_a2dp_focus_depends_hfp_status = true;
}

void app_bt_audio_switch_to_non_prompt_disc_a2dp_play_mode(void)
{
    DEBUG_INFO(1, "%s", __func__);

    /* BT_KEEP_ONE_STREAM_CLOSE_CONNECTED_A2DP */
    app_bt_manager.config.music_preempt_play_mode = false;
    app_bt_manager.config.keep_only_one_stream_close_connected_a2dp = true;
    app_bt_manager.config.bg_a2dp_action = CLOSE_BG_A2DP;
    app_bt_manager.config.pause_a2dp_when_call_exist = true;
}

void app_bt_audio_switch_to_multi_a2dp_quick_switch_play_mode(void)
{
    DEBUG_INFO(1, "%s", __func__);

    /* BT_MUTE_NEW_A2DP */
    app_bt_manager.config.music_preempt_play_mode = false;
    app_bt_manager.config.bg_a2dp_action = MUTE_BG_A2DP;

    // disable other modes
    app_bt_manager.config.keep_only_one_stream_close_connected_a2dp = false;
    app_bt_manager.config.pause_a2dp_when_call_exist = true;
}

uint8_t app_bt_audio_select_another_streaming_a2dp(uint8_t curr_device_id)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t device_id = BT_DEVICE_INVALID_ID;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        if (i == curr_device_id)
        {
            continue;
        }
        curr_device = app_bt_get_device(i);
        if (curr_device->a2dp_streamming )
        {
            device_id = i;
        }
    }

    return device_id;
}

uint8_t app_bt_audio_select_streaming_a2dp(void)
{
    return app_bt_audio_select_another_streaming_a2dp(BT_DEVICE_INVALID_ID);
}

uint8_t app_bt_audio_count_streaming_a2dp(void)
{
    uint8_t count = 0;
    struct BT_DEVICE_T* curr_device = NULL;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (curr_device->a2dp_streamming)
        {
            count += 1;
        }
    }

    return count;
}

uint8_t app_bt_audio_count_connected_a2dp(void)
{
    uint8_t count = 0;
    struct BT_DEVICE_T* curr_device = NULL;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (curr_device->a2dp_conn_flag)
        {
            count += 1;
        }
    }

    return count;
}

uint8_t app_bt_audio_get_curr_playing_a2dp(void)
{
    return app_bt_manager.curr_playing_a2dp_id;
}

static uint8_t app_bt_audio_select_connected_a2dp_device(void)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t device_id = BT_DEVICE_INVALID_ID;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (curr_device->a2dp_conn_flag)
        {
            device_id = i;
        }
    }
    return device_id;
}

uint8_t app_bt_audio_select_last_paused_a2dp_device(void)
{
    return app_bt_manager.a2dp_last_paused_device;
}

static void app_bt_a2dp_set_curr_stream(uint8_t device_id, avdtp_state_t state)
{
    uint8_t a2dp_id = BT_DEVICE_ID_1;
    switch (state)
    {
        case AVDTP_STATE_STREAMING:
        case AVDTP_STATE_IDLE:
            a2dp_id = device_id;
            break;
        case AVDTP_STATE_OPEN:
            a2dp_id = app_bt_audio_get_curr_playing_a2dp();
            if(a2dp_id == BT_DEVICE_INVALID_ID)
            {
                a2dp_id = app_bt_audio_select_streaming_a2dp();
                if(a2dp_id == BT_DEVICE_INVALID_ID)
                {
                    a2dp_id = device_id;
                }
            }
            break;
        case AVDTP_STATE_CLOSING:
            a2dp_id = app_bt_audio_get_curr_playing_a2dp();
            if(a2dp_id == BT_DEVICE_INVALID_ID)
            {
                a2dp_id = app_bt_audio_select_streaming_a2dp();
                if(a2dp_id == BT_DEVICE_INVALID_ID)
                {
                    a2dp_id = app_bt_audio_select_connected_a2dp_device();
                    if(a2dp_id == BT_DEVICE_INVALID_ID)
                    {
                        a2dp_id = BT_DEVICE_ID_1;
                    }
                }
            }
            break;
        default:
            break;
    }
    app_bt_manager.curr_a2dp_stream_id = a2dp_id;
    DEBUG_INFO(1, "%s curr_a2dp_stream_id:%d state:%d", __func__, app_bt_manager.curr_a2dp_stream_id, state);
}

static void app_bt_audio_enable_active_link(bool enable, uint8_t active_id)
{
    btif_remote_device_t* active_rem = NULL;
    btif_remote_device_t* inactive_rem = NULL;
    struct BT_DEVICE_T* active_device = NULL;
    struct BT_DEVICE_T* inactive_device = NULL;
    uint8_t active_role = 0;
    uint16_t active_handle = 0;
    uint8_t inactive_role = 0;
    uint16_t inactive_handle = 0;
    uint8_t link_id[BT_DEVICE_NUM];
    uint8_t active[BT_DEVICE_NUM];
    uint8_t num = 0;
    if (BT_DEVICE_NUM <= 1)
    {
        return;
    }

    if (enable && active_id == BT_DEVICE_INVALID_ID)
    {
        return;
    }

    if (enable && active_id == BT_DEVICE_AUTO_CHOICE_ID)
    {
        uint8_t curr_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
        if (app_bt_audio_count_connected_a2dp() >= 2 && curr_playing_a2dp != BT_DEVICE_INVALID_ID)
        {
            active_id = curr_playing_a2dp;
        }
        else
        {
            enable = false;
            active_id = BT_DEVICE_INVALID_ID;
        }
    }

    DEBUG_INFO(4, "%s %d active_id %x prev_id %x", __func__, enable, active_id, app_bt_manager.prev_active_audio_link);

    if (!enable)
    {
        if(active_id != app_bt_manager.prev_active_audio_link)//disable bg device
        {
            inactive_device = app_bt_get_device(active_id);
            inactive_rem = btif_me_get_remote_device_by_addr(&inactive_device->remote);
        }
        else //disable active device
        {
            inactive_device = app_bt_get_device(app_bt_manager.prev_active_audio_link);
            inactive_rem = btif_a2dp_get_remote_device(inactive_device->a2dp_connected_stream);
            app_bt_manager.prev_active_audio_link = BT_DEVICE_INVALID_ID;
        }

        if (inactive_rem)
        {
            inactive_role = btif_me_get_link_bt_role(&inactive_device->remote); // bt role
            inactive_handle = inactive_device->acl_conn_hdl;
            if (inactive_role == 0) // MASTER
            {
                bt_drv_reg_op_set_tpoll(inactive_handle-0x80, 0x40); // restore default tpoll
            }
            if(inactive_handle-0x80 >= bt_drv_reg_op_get_max_acl_nb())
            {
                DEBUG_INFO(4, "%s restore ERROR handle %x, rem %x!!!", __func__, inactive_handle,(uint32_t)inactive_rem);
            }
            link_id[num] = inactive_handle-0x80;
            active[num] = 0;
            num++;
        }
        if(num > 0)
        {
            app_bt_multi_ibrt_music_config(link_id,active,num);
        }
        if(app_bt_manager.prev_active_audio_link == BT_DEVICE_INVALID_ID)
        {
            bt_drv_reg_op_set_music_link(BT_DEVICE_INVALID_ID);
        }
        return;
    }

    if (enable)
    {
        //if pre active is not disable,disable it frist.
        if (app_bt_manager.prev_active_audio_link != BT_DEVICE_INVALID_ID &&
            active_id != app_bt_manager.prev_active_audio_link)
        {
            inactive_device = app_bt_get_device(app_bt_manager.prev_active_audio_link);
            inactive_rem = btif_a2dp_get_remote_device(inactive_device->a2dp_connected_stream);
            if (inactive_rem)
            {
                inactive_role = btif_me_get_link_bt_role(&inactive_device->remote);
                inactive_handle = inactive_device->acl_conn_hdl;
                if (inactive_role == 0) // MASTER
                {
                    bt_drv_reg_op_set_tpoll(inactive_handle-0x80, 0x40); // restore default tpoll
                }
                if(inactive_handle-0x80 >= bt_drv_reg_op_get_max_acl_nb())
                {
                    DEBUG_INFO(4, "%s restore ERROR handle %x, rem %x!!!", __func__, inactive_handle,(uint32_t)inactive_rem);
                }
                link_id[num] = inactive_handle-0x80;
                active[num] = 0;
                num++;
            }
            app_bt_manager.prev_active_audio_link = BT_DEVICE_INVALID_ID;
        }
        //enable active
        active_device = app_bt_get_device(active_id);
        active_rem = btif_a2dp_get_remote_device(active_device->a2dp_connected_stream);
        if (active_rem)
        {
            active_role = btif_me_get_link_bt_role(&active_device->remote);
            active_handle = active_device->acl_conn_hdl;

            bt_drv_reg_op_set_music_link(active_handle-0x80);

            if (active_role == 0) // MASTER
            {
                bt_drv_reg_op_set_tpoll(active_handle-0x80, 0x10); // use smaller tpoll
            }
            if(active_handle-0x80 >= bt_drv_reg_op_get_max_acl_nb())
            {
                DEBUG_INFO(4, "%s use ERROR handle %x, rem %x!!!", __func__, active_handle,(uint32_t)active_rem);
            }
            link_id[num] = active_handle-0x80;
            active[num] = 1;
            num++;
            app_bt_multi_ibrt_music_config(link_id,active,num);
            app_bt_manager.prev_active_audio_link = active_id;
            return;
        }
    }
}

static void app_bt_audio_start_a2dp_playing(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if(!curr_device->acl_is_connected || !curr_device->a2dp_conn_flag)
    {
        return;
    }

    app_bt_a2dp_set_curr_stream(device_id, AVDTP_STATE_STREAMING);
    app_bt_audio_enable_active_link(true, device_id); // let current playing a2dp get more timing

    DEBUG_INFO(0, "set active link a2dp mode dev_id %d handle 0x%x", device_id, curr_device->acl_conn_hdl);
    app_audio_policy_set_bt_ble_active_link(A2DP_MODE, curr_device->acl_conn_hdl);

    bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
    if (bt_host_cfg->a2dp_play_stop_media_first)
    {
#ifndef AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED
        for (int i = 0; i < BT_DEVICE_NUM; i += 1) // stop media if any
        {
            if (ap_media_manager_is_device_media_active(i)
#ifdef __AI_VOICE__
                && (!app_ai_voice_is_need2block_a2dp())
#endif
                )
            {
                app_bt_audio_player(APP_BT_AUDIO_MEDIA_STOP, i, 0);
            }
        }
#endif
    }

    if(curr_device->a2dp_streamming)
    {
        if (app_bt_manager.curr_playing_a2dp_id != device_id || app_bt_manager.sco_trigger_a2dp_replay)
        {
            app_bt_manager.sco_trigger_a2dp_replay = false;
            app_bt_manager.curr_playing_a2dp_id = device_id;
            ap_a2dp_player_sysfreq_update_normalfreq();
            app_audio_adm_ibrt_handle_action(device_id,A2DP_STREAMING_CHANGED,STRAEMING_START);
            app_audio_ctrl_update_bt_music_state(device_id, STRAEMING_START);
#ifdef APP_SOUND_ENABLE
            if(bt_local_stream_changed)
            {
                if(bt_local_stream_changed(&curr_device->remote, BTA_A2DP_LOCAL_PLAY))
                {
                    app_bt_audio_player(APP_BT_AUDIO_A2DP_START, device_id, 0);
                }
                else
                {
                    DEBUG_INFO(0,"Wait sound source to start playing");
                }
            }
#else
            app_bt_audio_player(APP_BT_AUDIO_A2DP_START, device_id, 0);
#endif
        }
    }
}

void app_bt_audio_stop_a2dp_playing(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = NULL;
    if (app_bt_manager.curr_playing_a2dp_id == device_id)
    {
        curr_device = app_bt_get_device(device_id);
        app_bt_manager.curr_playing_a2dp_id = BT_DEVICE_INVALID_ID;
        app_audio_adm_ibrt_handle_action(device_id,A2DP_STREAMING_CHANGED,STRAEMING_STOP);
        app_audio_ctrl_update_bt_music_state(device_id, STRAEMING_STOP);
#ifdef APP_SOUND_ENABLE
        if(bt_local_stream_changed){
            bt_local_stream_changed(&curr_device->remote, BTA_A2DP_LOCAL_STOP);
        }
#endif
        app_bt_audio_player(APP_BT_AUDIO_A2DP_STOP, device_id, 0);
        if(curr_device->bt_policy.a2dp_audio_focus == AUDIOFOCUS_LOSS)
        {
            DEBUG_INFO(0,"[audio_policy]skip set music link!");
        }
        else
        {
            app_bt_audio_enable_active_link(false,device_id);
        }
        app_bt_a2dp_set_curr_stream(device_id, AVDTP_STATE_IDLE);
        a2dp_bt_audio_switch_timer_start();
    }
    else
    {
        DEBUG_INFO(2, "stop a2dp (d%x) fail,curr playing id: %d", device_id,app_bt_manager.curr_playing_a2dp_id);
    }
}

/******************************************************************************
1��if prompt return false,and top focus maybe loss.
2��if non-prompt return true,and do handler to handle current request.
********************************************************************************/
static int app_bt_audio_music_ext_policy(focus_device_info_t* cdevice_info, focus_device_info_t *rdevice_info)
{
    DEBUG_INFO(1,"%s start",__func__);
    struct BT_DEVICE_T *curr_device = app_bt_get_device(cdevice_info->device_idx);

    if(!curr_device->a2dp_streamming)
    {
        return AUDIOFOCUS_REQUEST_GRANTED;
    }

    if (rdevice_info->audio_type == AUDIO_TYPE_LOCAL_AUDIO)
    {
        DEBUG_INFO(0, "allow local req play");
        return AUDIOFOCUS_REQUEST_GRANTED;
    }

    if(rdevice_info->stream_type == USAGE_CALL || rdevice_info->stream_type == USAGE_RINGTONE)
    {
        DEBUG_INFO(1,"call always prompt media");
        return AUDIOFOCUS_REQUEST_GRANTED;
    }

    if(app_bt_manager.config.music_preempt_play_mode)
    {
        if(cdevice_info->stream_type == USAGE_MEDIA && (rdevice_info->stream_type == USAGE_MEDIA))
        {
            DEBUG_INFO(1,"(d%x)a2dp is streaming",cdevice_info->device_idx);
            return AUDIOFOCUS_REQUEST_GRANTED;
        }
        if(curr_device->bt_policy.a2dp_audio_focus != AUDIOFOCUS_GAIN)
        {
            return AUDIOFOCUS_REQUEST_GRANTED;
        }
    }
    else
    {
        if ((cdevice_info->audio_type == AUDIO_TYPE_BT) && (rdevice_info->audio_type == AUDIO_TYPE_LE_AUDIO))
        {
#ifdef SASS_ENABLED
            DEBUG_INFO(0, "SASS: LEA cant prompt BT, delayed");
            return AUDIOFOCUS_REQUEST_DELAYED;
#endif
        }

        if(cdevice_info->stream_type == USAGE_MEDIA && (rdevice_info->stream_type == USAGE_MEDIA))
        {
#ifdef A2DP_STREAM_DETECT_NO_DECODE
            if (curr_device->stream_detect.result == APP_BT_A2DP_STREAM_DETECT_STOP
                && curr_device->a2dp_streamming == true
                && curr_device->bt_policy.bt_policy.is_pc_device)
            {
                DEBUG_INFO(1,"(d%x) is PC, and detect stoped, let d(%d) play", cdevice_info->device_idx, rdevice_info->device_idx);
                return AUDIOFOCUS_REQUEST_GRANTED;
            }
#endif  // A2DP_STREAM_DETECT_NO_DECODE
            DEBUG_INFO(1,"(d%x)don't allow play", rdevice_info->device_idx);
            return AUDIOFOCUS_REQUEST_DELAYED;
        }
        else
        {
            DEBUG_INFO(2,"a2dp is not playing (%d)/streming (%d)",curr_device->a2dp_streamming,curr_device->avrcp_playback_status);
            return AUDIOFOCUS_REQUEST_GRANTED;
        }
    }
    return AUDIOFOCUS_REQUEST_FAILED;
}

static void app_bt_audio_a2dp_streaming_recheck_timer_handler(void const *param)
{
    struct BT_DEVICE_T *recheck_device = (struct BT_DEVICE_T *)param;
    uint8_t curr_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
    struct BT_DEVICE_T *curr_playing_device = app_bt_get_device(curr_playing_a2dp);
    uint8_t reselected_a2dp = BT_DEVICE_INVALID_ID;

    if (app_bt_manager.a2dp_stream_play_recheck)
    {
        app_bt_manager.a2dp_stream_play_recheck = false;

        reselected_a2dp = app_bt_audio_select_streaming_a2dp();
    }
    else if (recheck_device->a2dp_stream_recheck_context == APP_BT_AUDIO_A2DP_WAIT_PAUSED_STREAM_SUSPEND)
    {
        recheck_device->a2dp_stream_recheck_context = APP_BT_AUDIO_A2DP_RECHECK_CONTEXT_NULL;

        if (curr_playing_a2dp != BT_DEVICE_INVALID_ID)
        {
            return;
        }

        if (recheck_device->a2dp_streamming)
        {
            reselected_a2dp = recheck_device->device_id;
        }
    }
    else if (recheck_device->a2dp_stream_recheck_context == APP_BT_AUDIO_A2DP_WAIT_PHONE_AUTO_START_STREAM)
    {
        recheck_device->a2dp_stream_recheck_context = APP_BT_AUDIO_A2DP_RECHECK_CONTEXT_NULL;

        if (curr_playing_a2dp != BT_DEVICE_INVALID_ID)
        {
            if (curr_playing_device->a2dp_streamming)
            {
                return;
            }

            app_bt_audio_stop_a2dp_playing(curr_playing_a2dp);
            curr_playing_a2dp = BT_DEVICE_INVALID_ID;
        }

        if (curr_playing_a2dp == BT_DEVICE_INVALID_ID)
        {
            reselected_a2dp = app_bt_audio_select_streaming_a2dp();
        }
    }

    DEBUG_INFO(4, "(d%x) a2dp streaming recheck: curr_playing_a2dp %x strming %d reselect %x", recheck_device->device_id,
        curr_playing_a2dp, curr_playing_device ? curr_playing_device->a2dp_streamming : 0, reselected_a2dp);

    if (reselected_a2dp != BT_DEVICE_INVALID_ID)
    {
        struct BT_DEVICE_T *curr_device = app_bt_get_device(reselected_a2dp);
        if(app_bt_audio_request_audio_focus(curr_device,AUDIOFOCUS_GAIN,USAGE_MEDIA,true) != AUDIOFOCUS_REQUEST_GRANTED)
        {
            app_bt_audio_select_a2dp_behavior_handler(reselected_a2dp);
        }
    }
}

static void app_bt_audio_a2dp_stream_recheck_timer_callback(void const *param)
{
    app_bt_start_custom_function_in_bt_thread((uint32_t)(uintptr_t)param, 0, (uint32_t)(uintptr_t)app_bt_audio_a2dp_streaming_recheck_timer_handler);
}

void app_bt_audio_recheck_a2dp_streaming(void)
{
    app_bt_manager.a2dp_stream_play_recheck = true;
    app_bt_audio_a2dp_stream_recheck_timer_callback((void *)app_bt_get_device(BT_DEVICE_ID_1));
}

static void app_bt_audio_start_a2dp_recheck(uint8_t device_id, uint32_t delay_ms)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (curr_device && curr_device->bt_policy.a2dp_stream_recheck_timer)
    {
        osTimerStop(curr_device->bt_policy.a2dp_stream_recheck_timer);

        osTimerStart(curr_device->bt_policy.a2dp_stream_recheck_timer, delay_ms);
    }
}

static void app_bt_audio_a2dp_streaming_recheck_timer_start(uint8_t device_id, app_bt_audio_a2dp_recheck_enum_t ctx)
{
    uint32_t wait_ms = 0;

    if (app_bt_manager.config.dont_auto_play_bg_a2dp && ctx == APP_BT_AUDIO_A2DP_WAIT_PAUSED_STREAM_SUSPEND)
    {
        return;
    }

    if (app_bt_manager.config.keep_only_one_stream_close_connected_a2dp && app_bt_audio_count_connected_sco())
    {
        // dont try to recheck a2dp when sco exist in case a2dp auto disc under mode
        // of keep_only_one_stream_close_connected_a2dp
        return;
    }

    if (ctx == APP_BT_AUDIO_A2DP_WAIT_PAUSED_STREAM_SUSPEND)
    {
        wait_ms = APP_BT_AUDIO_A2DP_WAIT_AVRCP_PAUSED_STREAM_SUSPEND_MS;
    }
    else
    {
        wait_ms = APP_BT_AUDIO_A2DP_WAIT_PHONE_AUTO_START_STREAM_MS;
    }

    app_bt_get_device(device_id)->a2dp_stream_recheck_context = ctx;
    app_bt_audio_start_a2dp_recheck(device_id, wait_ms);
}

void app_bt_audio_play_a2dp_stream(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (ap_tws_is_connected())
    {
        if (ap_is_mobile_link_connected(&curr_device->remote) &&
            curr_device->avrcp_conn_flag)
        {
            // only ibrt master need to trigger action
            app_bt_a2dp_send_key_request(device_id, AVRCP_KEY_PLAY);
        }
    }
    else
    {
        app_bt_a2dp_send_key_request(device_id, AVRCP_KEY_PLAY);
    }
}

void app_bt_audio_pause_a2dp_stream(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (ap_tws_is_connected())
    {
        bool mobile_connected = ap_is_mobile_link_connected(&curr_device->remote);
        DEBUG_INFO(3, "(d%x) %s mobile_connected:%d", device_id, __func__, mobile_connected);
        if (mobile_connected)
        {
            // only ibrt master need to trigger action
            app_bt_a2dp_send_key_request(device_id, AVRCP_KEY_PAUSE);
        }
    }
    else
    {
        app_bt_a2dp_send_key_request(device_id, AVRCP_KEY_PAUSE);
    }
}

uint8_t app_bt_audio_select_bg_a2dp_to_resume()
{
    struct BT_DEVICE_T* curr_device = NULL;
    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if(curr_device->bt_policy.this_is_bg_a2dp)
        {
            return i;
        }
    }
    return BT_DEVICE_INVALID_ID;
}

typedef enum {
    APP_KILL_OLD_A2DP = 0x01,
    APP_OLD_SCO_A2DP_PLAYING_KILL_NEW_A2DP = 0x10,
    APP_OLD_SCO_PLAYING_KILL_NEW_A2DP,
    APP_OLD_A2DP_PLAYING_KILL_NEW_A2DP,
    APP_NO_A2DP_PLAYING_KILL_CONNECTED_A2DP,
    APP_OLD_A2DP_PLAYING_NEW_SCO_COME_KILL_OLD_A2DP,
    APP_NO_A2DP_PLAYING_NEW_SCO_COME_KILL_CONNECTED_A2DP,
} app_bt_audio_a2dp_behavior_ctx_enum;

void app_bt_audio_a2dp_close_this_profile(uint8_t device_id)
{
#if BT_DEVICE_NUM > 1
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    bool tws_connect = ap_tws_is_connected();
    bool mob_connect = ap_is_mobile_link_connected(&curr_device->remote);
    bool a2dp_profile_exchanged = ap_is_a2dp_profile_exchanged(&curr_device->remote);
    curr_device->bt_policy.this_is_closed_bg_a2dp = true;
    curr_device->bt_policy.auto_make_remote_play = false;
    if (tws_connect)
    {
        if (!mob_connect)
        {
            DEBUG_INFO(2, "(d%x) %s not master", device_id, __func__);
            curr_device->bt_policy.this_is_closed_bg_a2dp = false; // ibrt slave only set to true when master disc profile request received
            return;
        }
        if (!a2dp_profile_exchanged)
        {
            DEBUG_INFO(2, "(d%x) %s profile not exchanged", device_id, __func__);
            curr_device->bt_policy.this_is_closed_bg_a2dp = false;
            return;
        }
    }
    ap_disconnect_a2dp_prfoile(device_id);
#endif
}

bool app_bt_audio_a2dp_disconnect_self_check(uint8_t device_id)
{
#if BT_DEVICE_NUM > 1
    if (app_bt_manager.config.keep_only_one_stream_close_connected_a2dp && app_bt_a2dp_policy_is_close())
    {
        struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
        uint8_t another_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
        uint8_t another_playing_sco = app_bt_audio_get_curr_playing_sco();
        bool a2dp_profile_exchanged = ap_is_a2dp_profile_exchanged(&curr_device->remote);
        if (another_playing_sco != BT_DEVICE_INVALID_ID && device_id != another_playing_sco && a2dp_profile_exchanged)
        {
            // another profile exchanged sco device is playing, dont allow current a2dp connect req
            curr_device->bt_policy.this_is_closed_bg_a2dp = true;
            DEBUG_INFO(1, "(d%x) another sco device playing, not allow a2dp connect req", device_id);
            return true;
        }

        if (another_playing_a2dp != BT_DEVICE_INVALID_ID && device_id != another_playing_a2dp && a2dp_profile_exchanged)
        {
            // another profile exchanged a2dp device is playing, dont allow current a2dp connect req
            curr_device->bt_policy.this_is_closed_bg_a2dp = true;
            DEBUG_INFO(1, "(d%x) another a2dp device playing, not allow a2dp connect req", device_id);
            return true;
        }
    }
#endif

    return false;
}

void app_bt_audio_a2dp_resume_this_profile(uint8_t device_id)
{
#if BT_DEVICE_NUM > 1
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    bool tws_connect = ap_tws_is_connected();
    bool mob_connect = ap_is_mobile_link_connected(&curr_device->remote);
    if (app_bt_a2dp_policy_is_pause() || app_bt_manager.config.pause_a2dp_when_call_exist)
    {
        if (curr_device->a2dp_conn_flag && (!curr_device->a2dp_streamming || curr_device->bt_policy.waiting_pause_suspend
            || curr_device->avrcp_playback_status != BTIF_AVRCP_MEDIA_PLAYING) && curr_device->bt_policy.this_is_paused_bg_a2dp)
        {
            curr_device->bt_policy.waiting_pause_suspend = false;
            app_bt_audio_play_a2dp_stream(device_id);
        }
        else
        {
            DEBUG_INFO(5, "%s d%x a2dp %d strm %d playstat %d paused_bg_a2dp %d", __func__,
                device_id, curr_device->a2dp_conn_flag, curr_device->a2dp_streamming,
                curr_device->avrcp_playback_status, curr_device->bt_policy.this_is_paused_bg_a2dp);
        }
    }
    else if(app_bt_a2dp_policy_is_close())
    {
        if (!mob_connect && tws_connect)
        {
            DEBUG_INFO(2, "(d%x) %s not master", device_id, __func__);
            return;
        }
        ap_connect_a2dp_prfoile(device_id);
    }
#endif
}

void app_bt_audio_update_local_a2dp_playing_device(uint8_t device_id)
{
    if (app_bt_audio_count_connected_a2dp() > 1)
    {
        ap_ext_send_a2dp_playing_device(device_id, false);
    }
}

void app_bt_audio_receive_peer_a2dp_playing_device(bool is_response, uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    uint8_t curr_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
    bool a2dp_profile_exchanged = ap_is_a2dp_profile_exchanged(&curr_device->remote);
    if (!is_response)
    {
        if (a2dp_profile_exchanged && curr_playing_a2dp != BT_DEVICE_INVALID_ID && curr_device->a2dp_streamming)
        {
            if (curr_playing_a2dp != device_id)
            {
                app_bt_audio_stop_a2dp_playing(curr_playing_a2dp);
                app_bt_audio_start_a2dp_playing(device_id);
                ap_ext_send_a2dp_playing_device(device_id, true);
            }
        }
    }
    else
    {
        if (app_bt_audio_count_connected_a2dp() > 1 && curr_playing_a2dp != BT_DEVICE_INVALID_ID && curr_playing_a2dp != device_id)
        {
            ap_ext_send_a2dp_playing_device(curr_playing_a2dp, false);
        }
    }
}

static bool app_bt_audio_execute_switch_streaming_a2dp(void)
{
    uint8_t curr_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
    uint8_t selected_streaming_a2dp = BT_DEVICE_INVALID_ID;

    if (curr_playing_a2dp == BT_DEVICE_INVALID_ID)
    {
        DEBUG_INFO(1,"%s no playing a2dp", __func__);
        app_bt_manager.trigger_a2dp_switch = false;
        return false;
    }

    selected_streaming_a2dp = app_bt_audio_select_another_streaming_a2dp(curr_playing_a2dp);
    if (selected_streaming_a2dp == BT_DEVICE_INVALID_ID)
    {
        DEBUG_INFO(1,"%s no other streaming a2dp", __func__);
        app_bt_manager.trigger_a2dp_switch = false;
        return false;
    }

    app_bt_audio_event_handler(selected_streaming_a2dp, APP_BT_AUDIO_EVENT_A2DP_STREAM_SWITCH, 0);
    if(a2dp_switch_cmp_cb)
    {
        a2dp_switch_cmp_cb(selected_streaming_a2dp);
        DEBUG_INFO(1,"d%x switch a2dp cmp", selected_streaming_a2dp);
    }
    return true;
}

static bool app_bt_audio_execute_toggle_a2dp_cis(void)
{
    audio_focus_req_info_t* top_foucs = NULL;
    audio_focus_req_info_t* second_focus = NULL;
    int focus_stack_length = 0;
    int req_result = 0XFF;
    focus_stack_length = app_audio_focus_ctrl_stack_length();
    if (focus_stack_length < 2)
    {
        DEBUG_INFO(0, "warning, stack length error");
        app_bt_manager.trigger_a2dp_cis_toggle = false;
        return false;
    }

    top_foucs = app_audio_focus_ctrl_stack_top();
    second_focus = app_audio_focus_ctrl_stack_find_specific_focus(1);

    if (top_foucs == NULL || second_focus == NULL)
    {
        DEBUG_INFO(0, "top_foucs 0x%p second_focus 0x%p", top_foucs, second_focus);
        app_bt_manager.trigger_a2dp_cis_toggle = false;
        return false;
    }

    DEBUG_INFO(0, "top_devid %d req_devid %d", top_foucs->device_info.device_idx, second_focus->device_info.device_idx);
    if (top_foucs->device_info.audio_type == AUDIO_TYPE_LE_AUDIO && second_focus->device_info.audio_type == AUDIO_TYPE_BT)
    {
        req_result = app_bt_audio_event_handler(second_focus->device_info.device_idx, APP_BT_AUDIO_EVENT_A2DP_STREAM_SWITCH, 0);
    }
    else if (top_foucs->device_info.audio_type == AUDIO_TYPE_BT && second_focus->device_info.audio_type == AUDIO_TYPE_LE_AUDIO)
    {
#if BLE_AUDIO_ENABLED
        app_ble_audio_sink_streaming_handle_event(second_focus->device_info.device_idx, second_focus->device_info.stream_type,
                                                                BES_BLE_GAF_DIRECTION_SINK, BLE_AUDIO_TOGGLE_A2DP_CIS_REQ);
        req_result = AUDIOFOCUS_REQUEST_GRANTED;
#endif  // End of BLE_AUDIO_ENABLED
    }
    else
    {
        DEBUG_INFO(0, "Warning, something wrong");
        app_bt_manager.trigger_a2dp_cis_toggle = false;
        return false;
    }

    if (req_result == AUDIOFOCUS_REQUEST_GRANTED)
    {
        if (a2dp_cis_toggle_cmp_cb)
        {
            uint8_t notify_devid = second_focus->device_info.device_idx;
            if (second_focus->device_info.audio_type == AUDIO_TYPE_BT)
            {
                // Used to distinguish between BT and BLE
#ifdef SASS_ENABLED
                notify_devid = SET_BT_ID(notify_devid);
#endif
            }
            a2dp_cis_toggle_cmp_cb(notify_devid);
        }
    }
    return true;
}

#define A2DP_SWITCH_DELAY_TICKS (80*32) // 800ms - 32 * 312.5 is 10ms
#define A2DP_CIS_TOGGLE_DELAY_TICKS (80*32) // 800ms - 32 * 312.5 is 10ms

void app_bt_audio_check_switch_streaming_a2dp(void)
{
    struct BT_DEVICE_T *curr_device = NULL;
    uint8_t curr_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
    uint8_t selected_streaming_a2dp = BT_DEVICE_INVALID_ID;
    uint32_t curr_btclk = 0;
    bool time_reached = false;

    if (!app_bt_manager.trigger_a2dp_switch)
    {
        goto switch_fail;
    }

    if (curr_playing_a2dp == BT_DEVICE_INVALID_ID)
    {
        DEBUG_WARNING(1,"%s no playing a2dp", __func__);
        goto switch_fail;
    }

    selected_streaming_a2dp = app_bt_audio_select_another_streaming_a2dp(curr_playing_a2dp);
    if (selected_streaming_a2dp == BT_DEVICE_INVALID_ID)
    {
        DEBUG_WARNING(1,"%s no other streaming a2dp", __func__);
        if(a2dp_switch_cmp_cb)
        {
            a2dp_switch_cmp_cb(curr_playing_a2dp);
            DEBUG_WARNING(1,"d%x switch a2dp cmp", curr_playing_a2dp);
        }
        goto switch_fail;
    }

    if (curr_playing_a2dp != app_bt_manager.a2dp_switch_trigger_device)
    {
        DEBUG_WARNING(3,"%s trigger device not match %x %x", __func__, curr_playing_a2dp, app_bt_manager.a2dp_switch_trigger_device);
        goto switch_fail;
    }

    curr_device = app_bt_get_device(curr_playing_a2dp);
    curr_btclk = bt_syn_get_curr_ticks(curr_device->acl_conn_hdl);

    DEBUG_INFO(3,"%s playing_a2dp %x selected_a2dp %x", __func__, curr_playing_a2dp, selected_streaming_a2dp);
    DEBUG_INFO(2,"tgtclk %x curclk %x", app_bt_manager.a2dp_switch_trigger_btclk, curr_btclk);

    if (curr_btclk < app_bt_manager.a2dp_switch_trigger_btclk)
    {
        if (app_bt_manager.a2dp_switch_trigger_btclk - curr_btclk > A2DP_SWITCH_DELAY_TICKS * 2)
        {
            DEBUG_INFO(3,"%s btclk may wrapped %d %d", __func__, app_bt_manager.a2dp_switch_trigger_btclk, curr_btclk);
            time_reached = true; // bt clock may wrapped
        }
        else
        {
            time_reached = false;
        }
    }
    else
    {
        time_reached = true;
    }

    if (time_reached)
    {
        app_bt_audio_execute_switch_streaming_a2dp();
        app_bt_manager.trigger_a2dp_switch = false;
        app_bt_manager.a2dp_switch_trigger_btclk = 0;
        app_bt_manager.a2dp_switch_trigger_device = BT_DEVICE_INVALID_ID;
    }
    return;
switch_fail:
    app_bt_manager.trigger_a2dp_switch = false;
    app_bt_manager.a2dp_switch_trigger_btclk = 0;
    app_bt_manager.a2dp_switch_trigger_device = BT_DEVICE_INVALID_ID;

}

void app_bt_audio_check_toggle_a2dp_cis(void)
{
    uint32_t curr_btclk = 0;
    bool time_reached = false;
    audio_focus_req_info_t* top_foucs = NULL;
    audio_focus_req_info_t* second_focus = NULL;
    struct BT_DEVICE_T *curr_device = NULL;
    int focus_stack_length = 0;
    uint8_t a2dp_cis_toggle_trigger_device = 0XFF;
    if (!app_bt_manager.trigger_a2dp_cis_toggle)
    {
        return;
    }

    focus_stack_length = app_audio_focus_ctrl_stack_length();
    if (focus_stack_length < 2)
    {
        DEBUG_INFO(0, "warning, stack length error");
        app_bt_manager.trigger_a2dp_cis_toggle = false;
        return;
    }

    top_foucs = app_audio_focus_ctrl_stack_top();
    second_focus = app_audio_focus_ctrl_stack_find_specific_focus(1);

    if (top_foucs == NULL || second_focus == NULL)
    {
        DEBUG_INFO(0, "top_foucs 0x%p second_focus 0x%p", top_foucs, second_focus);
        app_bt_manager.trigger_a2dp_cis_toggle = false;
        return;
    }

    if ((top_foucs->device_info.audio_type == AUDIO_TYPE_BT && top_foucs->device_info.stream_type == USAGE_MEDIA)
         && second_focus->device_info.audio_type == AUDIO_TYPE_LE_AUDIO)
    {
        a2dp_cis_toggle_trigger_device = top_foucs->device_info.device_idx;
    }
    else if( top_foucs->device_info.audio_type == AUDIO_TYPE_LE_AUDIO
             && (second_focus->device_info.audio_type == AUDIO_TYPE_BT && second_focus->device_info.stream_type == USAGE_MEDIA))
    {
        a2dp_cis_toggle_trigger_device = second_focus->device_info.device_idx;
    }
    else
    {
        DEBUG_INFO(0, "top and second are not a2dp and cis");
        app_bt_manager.trigger_a2dp_cis_toggle = false;
        if (a2dp_cis_toggle_cmp_cb)
        {
            uint8_t notify_devid = top_foucs->device_info.device_idx;
            if (top_foucs->device_info.audio_type == AUDIO_TYPE_BT)
            {
                // Used to distinguish between BT and BLE
#ifdef SASS_ENABLED
                notify_devid = SET_BT_ID(notify_devid);
#endif
            }
            a2dp_cis_toggle_cmp_cb(notify_devid);
        }
        return;
    }

    if (a2dp_cis_toggle_trigger_device == BT_DEVICE_INVALID_ID || a2dp_cis_toggle_trigger_device != app_bt_manager.a2dp_cis_toggle_trigger_device)
    {
        DEBUG_INFO(3, "trigger device not match %x %x",a2dp_cis_toggle_trigger_device, app_bt_manager.a2dp_cis_toggle_trigger_device);
        if (a2dp_cis_toggle_cmp_cb)
        {
            uint8_t notify_devid = top_foucs->device_info.device_idx;
            if (top_foucs->device_info.audio_type == AUDIO_TYPE_BT)
            {
                // Used to distinguish between BT and BLE
#ifdef SASS_ENABLED
                notify_devid = SET_BT_ID(notify_devid);
#endif
            }
            a2dp_cis_toggle_cmp_cb(notify_devid);
        }
        app_bt_manager.trigger_a2dp_cis_toggle = false;
        return;
    }

    curr_device = app_bt_get_device(a2dp_cis_toggle_trigger_device);
    curr_btclk = bt_syn_get_curr_ticks(curr_device->acl_conn_hdl);

    DEBUG_INFO(2, "tgtclk %x curclk %x", app_bt_manager.a2dp_cis_toggle_trigger_btclk, curr_btclk);

    if (curr_btclk < app_bt_manager.a2dp_cis_toggle_trigger_btclk)
    {
        if (app_bt_manager.a2dp_cis_toggle_trigger_btclk - curr_btclk > A2DP_CIS_TOGGLE_DELAY_TICKS * 2)
        {
            DEBUG_INFO(3, "btclk may wrapped %d %d", app_bt_manager.a2dp_cis_toggle_trigger_btclk, curr_btclk);
            time_reached = true; // bt clock may wrapped
        }
        else
        {
            time_reached = false;
        }
    }
    else
    {
        time_reached = true;
    }

    if (time_reached)
    {
        app_bt_audio_execute_toggle_a2dp_cis();
        app_bt_manager.trigger_a2dp_cis_toggle = false;
        app_bt_manager.a2dp_cis_toggle_trigger_btclk = 0;
        app_bt_manager.a2dp_cis_toggle_trigger_device = BT_DEVICE_INVALID_ID;
    }
}

static uint32_t app_bt_audio_trigger_switch_streaming_a2dp(uint32_t btclk)
{
    uint8_t curr_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
    uint8_t selected_streaming_a2dp = BT_DEVICE_INVALID_ID;
    struct BT_DEVICE_T *curr_device = NULL;
    uint32_t curr_btclk = 0;
    uint32_t trigger_btclk = 0;

    if (app_bt_manager.trigger_a2dp_switch)
    {
        DEBUG_WARNING(2,"%s already has a a2dp switch trigger %x", __func__, app_bt_manager.a2dp_switch_trigger_device);
        return 0;
    }

    if (curr_playing_a2dp == BT_DEVICE_INVALID_ID)
    {
        DEBUG_WARNING(1,"%s no playing a2dp", __func__);
        return 0;
    }

    selected_streaming_a2dp = app_bt_audio_select_another_streaming_a2dp(curr_playing_a2dp);
    if (selected_streaming_a2dp == BT_DEVICE_INVALID_ID)
    {
        DEBUG_WARNING(1,"%s no other streaming a2dp", __func__);
        return 0;
    }

    curr_device = app_bt_get_device(curr_playing_a2dp);
    if (btclk == 0)
    {
        curr_btclk = bt_syn_get_curr_ticks(curr_device->acl_conn_hdl);
        trigger_btclk = curr_btclk + A2DP_SWITCH_DELAY_TICKS;
    }
    else
    {
        trigger_btclk = btclk;
    }

    app_bt_manager.trigger_a2dp_switch = true;
    app_bt_manager.a2dp_switch_trigger_btclk = trigger_btclk;
    app_bt_manager.a2dp_switch_trigger_device = curr_playing_a2dp;

    app_bt_audio_check_switch_streaming_a2dp();

    return trigger_btclk;
}

//func: set the trigger time
static uint32_t app_bt_audio_trigger_toggle_a2dp_cis(uint32_t btclk)
{
    uint32_t curr_btclk = 0;
    uint32_t trigger_btclk = 0;
    int focus_stack_length = 0;
    audio_focus_req_info_t* top_foucs = NULL;
    audio_focus_req_info_t* second_focus = NULL;
    uint8_t a2dp_cis_toggle_trigger_device = 0XFF;
    struct BT_DEVICE_T *curr_device = NULL;
    if (app_bt_manager.trigger_a2dp_cis_toggle)
    {
        DEBUG_WARNING(2,"%s already has a a2dp_cis_toggle %x", __func__, app_bt_manager.a2dp_cis_toggle_trigger_device);
        return 0;
    }

    focus_stack_length = app_audio_focus_ctrl_stack_length();
    if (focus_stack_length < 2)
    {
        DEBUG_WARNING(0, "warning, stack length error");
        return 0;
    }

    top_foucs = app_audio_focus_ctrl_stack_top();
    second_focus = app_audio_focus_ctrl_stack_find_specific_focus(1);

    if (top_foucs == NULL || second_focus == NULL)
    {
        DEBUG_WARNING(0, "top_foucs 0x%p second_focus 0x%p", top_foucs, second_focus);
        return 0;
    }

    if ((top_foucs->device_info.audio_type == AUDIO_TYPE_BT && top_foucs->device_info.stream_type == USAGE_MEDIA)
         && second_focus->device_info.audio_type == AUDIO_TYPE_LE_AUDIO)
    {
        a2dp_cis_toggle_trigger_device = top_foucs->device_info.device_idx;
    }
    else if( top_foucs->device_info.audio_type == AUDIO_TYPE_LE_AUDIO
             && (second_focus->device_info.audio_type == AUDIO_TYPE_BT && second_focus->device_info.stream_type == USAGE_MEDIA))
    {
        a2dp_cis_toggle_trigger_device = second_focus->device_info.device_idx;
    }
    else
    {
        DEBUG_WARNING(0, "top and second are not a2dp and cis");
        return 0;
    }

    curr_device = app_bt_get_device(a2dp_cis_toggle_trigger_device);

    if (btclk == 0)
    {
        curr_btclk = bt_syn_get_curr_ticks(curr_device->acl_conn_hdl);
        trigger_btclk = curr_btclk + A2DP_CIS_TOGGLE_DELAY_TICKS;
    }
    else
    {
        trigger_btclk = btclk;
    }

    app_bt_manager.trigger_a2dp_cis_toggle = true;
    app_bt_manager.a2dp_cis_toggle_trigger_btclk = trigger_btclk;
    app_bt_manager.a2dp_cis_toggle_trigger_device = a2dp_cis_toggle_trigger_device;

    return trigger_btclk;
}

void app_bt_audio_switch_streaming_a2dp()
{
    uint32_t trigger_btclk = 0;

    if (ap_tws_is_connected())
    {
        trigger_btclk = app_bt_audio_trigger_switch_streaming_a2dp(0);
        if (trigger_btclk)
        {
            ap_start_switch_a2dp_action(trigger_btclk, SWITCH_A2DP_NO_ERROR);
        }
        else
        {
            DEBUG_WARNING(0,"%s invalid trigger_btclk!", __func__);
        }
    }
    else
    {
        app_bt_audio_execute_switch_streaming_a2dp();
    }
}

void app_bt_audio_switch_streaming_a2dp_handler(uint32_t btclk, uint8_t error_code)
{
    uint32_t trigger_btclk = 0;

    if (error_code == SWITCH_A2DP_NO_ERROR)
    {
        trigger_btclk = app_bt_audio_trigger_switch_streaming_a2dp(btclk);
        if (trigger_btclk == btclk)
        {
            DEBUG_INFO(0,"switch a2dp ok!"); //slave receive
        }
        else
        {
            ap_start_switch_a2dp_action(0, SWITCH_A2DP_RSP_ERROR); //slave send
        }
    }
    else if (error_code == SWITCH_A2DP_RSP_ERROR)
    {
        if (app_bt_manager.a2dp_switch_trigger_device != BT_DEVICE_INVALID_ID)
        {
            app_bt_manager.trigger_a2dp_switch = false;
            app_bt_manager.a2dp_switch_trigger_btclk = 0;
            app_bt_manager.a2dp_switch_trigger_device = BT_DEVICE_INVALID_ID;
            DEBUG_INFO(0, "Cancel switch trigger peer not ok!");
        }
        else
        {
            ap_start_switch_a2dp_action(0, SWITCH_A2DP_NOW);
        }
    }
    else if (error_code == SWITCH_A2DP_NOW)
    {
        app_bt_audio_execute_switch_streaming_a2dp();
    }
}

void app_bt_audio_toggle_a2dp_cis(void)
{
    uint32_t trigger_btclk = 0;

    if (ap_tws_is_connected())
    {
        trigger_btclk = app_bt_audio_trigger_toggle_a2dp_cis(0);
        if (trigger_btclk)
        {
            ap_start_toggle_a2dp_cis_action(trigger_btclk, SWITCH_A2DP_NO_ERROR);
        }
        else
        {
            DEBUG_WARNING(0,"%s invalid trigger_btclk!", __func__);
        }
    }
    else
    {
        app_bt_audio_execute_toggle_a2dp_cis();
    }
}

void app_bt_audio_toggle_a2dp_cis_handler(uint32_t btclk, uint8_t error_code)
{
    DEBUG_INFO(0, "%s", __func__);
    uint32_t trigger_btclk = 0;

    if (error_code == TOGGLE_A2DP_CIS_NO_ERROR)
    {
        trigger_btclk = app_bt_audio_trigger_toggle_a2dp_cis(btclk);
        if (trigger_btclk == btclk )
        {
            DEBUG_INFO(0,"toggle a2dp cis ok!"); //slave receive
        }
        else
        {
            ap_start_toggle_a2dp_cis_action(0, TOGGLE_A2DP_CIS_RSP_ERROR); //slave send
        }
    }
    else if (error_code == TOGGLE_A2DP_CIS_RSP_ERROR)
    {
        if (app_bt_manager.a2dp_cis_toggle_trigger_device != BT_DEVICE_INVALID_ID)
        {
            app_bt_manager.trigger_a2dp_cis_toggle = false;
            app_bt_manager.a2dp_cis_toggle_trigger_btclk = 0;
            app_bt_manager.a2dp_cis_toggle_trigger_device = BT_DEVICE_INVALID_ID;
            DEBUG_INFO(0, "Cancel toggle a2dp_cis peer not ok!");
        }
        else
        {
            ap_start_toggle_a2dp_cis_action(0, TOGGLE_A2DP_CIS_NOW);
        }
    }
    else if (error_code == TOGGLE_A2DP_CIS_NOW)
    {
        app_bt_audio_execute_toggle_a2dp_cis();
    }
}

uint8_t app_bt_audio_get_curr_a2dp_device(void)
{
    uint8_t device_id = ap_media_manager_get_current_music();
    return (device_id != BT_DEVICE_INVALID_ID ? device_id : app_bt_manager.curr_a2dp_stream_id);
}

static void app_bt_audio_check_a2dp_restreaming_timer_handler(void const *param)
{
    DEBUG_INFO(0, "check_a2dp_restreaming_timer_handler");
    struct BT_DEVICE_T* curr_device = (struct BT_DEVICE_T *)param;
    audio_focus_req_info_t* top_focus_info = NULL;
    top_focus_info = app_audio_focus_ctrl_stack_top();

    if (curr_device == NULL || curr_device->acl_is_connected == false || top_focus_info == NULL)
    {
        DEBUG_INFO(0, "acl_dis curr %p top %p", curr_device, top_focus_info);
        return;
    }

    if ( (top_focus_info->device_info.audio_type  == AUDIO_TYPE_BT)
         && (top_focus_info->device_info.stream_type == USAGE_MEDIA)
         && (top_focus_info->device_info.device_idx == curr_device->device_id)
         && (curr_device->a2dp_streamming == false))
    {
        DEBUG_INFO(0, "d(%d) not streaming after granted, aband focus", curr_device->device_id);
        app_bt_audio_stop_a2dp_playing(curr_device->device_id);
        app_bt_audio_abandon_audio_focus(curr_device, USAGE_MEDIA);
    }
}

static bool app_bt_audio_assume_play_status_notify_rsp_event_received(
    struct BT_DEVICE_T *curr_device, uint32_t curr_play_status, bool is_real_event, uint32_t *result_play_status)
{
    if (!is_real_event) // the timer is timeout before NOTIFY RSP event come
    {
        curr_device->avrcp_play_status_wait_to_handle = false;
        *result_play_status = curr_device->avrcp_playback_status;
        return true;
    }
    else
    {
        // the NOTIFY RSP event come before timer timeout

        if (curr_device->avrcp_play_status_wait_to_handle)
        {
            curr_device->avrcp_play_status_wait_to_handle = false;
            *result_play_status = curr_play_status;
            return true;
        }
        else
        {
            return false;
        }
    }
}

static void app_bt_audio_event_avrcp_play_status_changed(struct BT_DEVICE_T *curr_device, uint32_t play_status)
{
    DEBUG_INFO(2, "(d%x) avrcp play status timer generated event %d", curr_device->device_id, play_status);
    app_bt_audio_event_handler(curr_device->device_id, APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS, play_status);
}

void app_bt_audio_avrcp_play_status_wait_timer_callback(void const *param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;
    uint32_t play_status = 0;
    if (app_bt_audio_assume_play_status_notify_rsp_event_received(curr_device, curr_device->avrcp_playback_status, false, &play_status))
    {
        app_bt_start_custom_function_in_bt_thread((uint32_t)curr_device, play_status, (uint32_t)app_bt_audio_event_avrcp_play_status_changed);
    }
}

static bool app_bt_audio_event_judge_avrcp_play_status(
    uint8_t device_id, enum app_bt_audio_event_t event, uint32_t curr_play_status, uint32_t *result_play_status)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    bool handle_play_status_event = false;

    if (event == APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_CHANGED)
    {
        curr_device->avrcp_play_status_wait_to_handle = false;

        if (curr_play_status == BTIF_AVRCP_MEDIA_PAUSED)
        {
            // this pause play status may be incorrectly sent by phone, wait and recheck it
            curr_device->avrcp_play_status_wait_to_handle = true;
            osTimerStart(curr_device->bt_policy.avrcp_play_status_wait_timer, APP_BT_AUDIO_AVRCP_PLAY_STATUS_WAIT_TIMER_MS);
            handle_play_status_event = false;
        }
        else
        {
            *result_play_status = curr_play_status;
            handle_play_status_event = true;
        }
    }
    else
    {
        // the play status register NOTIFY RSP event come, stop the timer
        osTimerStop(curr_device->bt_policy.avrcp_play_status_wait_timer);
        handle_play_status_event = app_bt_audio_assume_play_status_notify_rsp_event_received(curr_device, curr_play_status, true, result_play_status);
    }

    DEBUG_INFO(4, "(d%x) %s %d result %d", device_id, __func__, handle_play_status_event, *result_play_status);

    return handle_play_status_event;
}


void app_bt_audio_avrcp_status_quick_switch_filter_timer_callback(void const *param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T *)param;
    curr_device->filter_avrcp_pause_play_quick_switching = false;
    bool tws_connect = ap_tws_is_connected();
    bool mob_connect = ap_is_mobile_link_connected(&curr_device->remote);
    DEBUG_INFO(3, "(d%x) avrcp pause/play status quick switch filtered %d %d",
            curr_device->device_id, curr_device->a2dp_streamming, curr_device->avrcp_playback_status);

    if (curr_device->a2dp_streamming && curr_device->avrcp_playback_status != BTIF_AVRCP_MEDIA_PLAYING)
    {
#if defined(A2DP_MUTE_FRAME_DETECT)
        struct btm_conn_item_t * btm_conn = btm_conn_search((struct bdaddr_t *)&curr_device->remote);
        struct remote_version_t* rmt_vs = NULL;
        bool is_compatibility_devices = false;

        if (btm_conn != NULL)
        {
            rmt_vs = (struct remote_version_t*)btm_conn->remote_version;
            DEBUG_INFO(0, "lmp_ver 0x%x  manu_name 0x%x lmp_sub 0x%x",
                rmt_vs->lmp_version, rmt_vs->manufacturer_name, rmt_vs->lmp_subversion);
        }
        else
        {
            DEBUG_INFO(0, "btm_conn NULL ");
        }

        if (rmt_vs
            && rmt_vs->lmp_version == 0x09
            && rmt_vs->manufacturer_name == 0x000f
            && rmt_vs->lmp_subversion == 0x4307)
        {
            is_compatibility_devices = true;
            DEBUG_INFO(0, "curr is iphone, avrcp_playback_status is valid");
        }

        if (is_compatibility_devices == true
            && app_bt_manager.curr_playing_a2dp_id != BT_DEVICE_INVALID_ID
            && app_bt_manager.curr_playing_a2dp_id != curr_device->device_id)
        {
            return;
        }
#endif // A2DP_MUTE_FRAME_DETECT

        if (app_bt_manager.config.only_use_avrcp_to_preempt_a2dp == true)
        {
            // if curr is avrcp_pause but a2dp streaming, and has another dev in stack
            // abandon focus, let another play
            int focus_stack_length = 0;
            focus_stack_length = app_audio_focus_ctrl_stack_length();

            if (focus_stack_length > 1)
            {
                audio_focus_req_info_t* top_focus = app_audio_focus_ctrl_stack_top();
                if (top_focus->device_info.device_idx == curr_device->device_id
                    && top_focus->device_info.stream_type == USAGE_MEDIA
                    && top_focus->device_info.audio_type == AUDIO_TYPE_BT)
                {
                    curr_device->bt_policy.this_is_bg_a2dp = false;
                    DEBUG_INFO(0, "another media streaming, abandon foc");
                    app_bt_audio_stop_a2dp_playing(curr_device->device_id);
                    app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
                    return;
                }
            }
        }
        if (tws_connect)
        {
            if(mob_connect)
            {
                app_bt_audio_switch_streaming_a2dp();
            }

        }
        else
        {
            app_bt_audio_execute_switch_streaming_a2dp();
        }
        app_bt_manager.a2dp_last_paused_device = curr_device->device_id;
    }
}

static bool app_bt_aduio_a2dp_start_filter_avrcp_quick_switch_timer(struct BT_DEVICE_T *curr_device)
{
    uint8_t curr_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
    bool timer_started = false;

    if (curr_playing_a2dp == curr_device->device_id)
    {
        osTimerStop(curr_device->bt_policy.avrcp_pause_play_quick_switch_filter_timer);

        osTimerStart(curr_device->bt_policy.avrcp_pause_play_quick_switch_filter_timer, APP_BT_AUDIO_AVRCP_STATUS_QUICK_SWITCH_FILTER_TIMER_MS);

        timer_started = true;
    }

    return timer_started;
}

static void app_bt_aduio_a2dp_stop_avrcp_pause_status_wait_timer(struct BT_DEVICE_T *curr_device)
{
    if (curr_device->filter_avrcp_pause_play_quick_switching)
    {
        curr_device->filter_avrcp_pause_play_quick_switching = false;
        osTimerStop(curr_device->bt_policy.avrcp_pause_play_quick_switch_filter_timer);
    }
}

static void app_bt_audio_a2dp_request_to_play(struct BT_DEVICE_T *device)
{
    int req_focus_ret = AUDIOFOCUS_REQUEST_FAILED;

    if (device->bt_policy.a2dp_audio_focus == AUDIOFOCUS_GAIN)
    {
#if defined(BT_SVC_MODULE_TWS_ENABLED)
        ibrt_mobile_info_t *p_mobile_info = bts_bt_sink_conn_get_mobile_info_by_addr(&device->remote);
        if (p_mobile_info &&
            app_ibrt_any_basic_profiles_established(p_mobile_info) &&
            (app_bt_audio_count_connected_sco() == 0) &&
            (bt_is_playback_triggered() == 0))
        {
            bts_tws_if_request_modify_tws_bandwidth(TWS_TIMING_CONTROL_USER_FAST_COMMUNICATION, true);
        }
#endif
        app_bt_audio_start_a2dp_playing(device->device_id);
        return;
    }

    if (app_bt_a2dp_policy_is_mute())
    {
        req_focus_ret = app_bt_audio_request_audio_focus(device, AUDIOFOCUS_GAIN_TRANSIENT, USAGE_MEDIA, true);

    }
    else
    {
        req_focus_ret = app_bt_audio_request_audio_focus(device, AUDIOFOCUS_GAIN, USAGE_MEDIA, true);
    }

#if defined(BT_BLEAUDIO_COEXIST)
    DEBUG_INFO(1,"audio_policy:let listener to handle! result:%d", req_focus_ret);
#else
    if(req_focus_ret == AUDIOFOCUS_REQUEST_GRANTED)
    {
        app_bt_audio_start_a2dp_playing(device->device_id);
        device->bt_policy.this_is_bg_a2dp = false;
		device->bt_policy.this_is_paused_bg_a2dp = false;
        if (device->a2dp_streamming == false)
        {
            app_bt_audio_start_check_a2dp_restreaming_timer(device->device_id, APP_BT_AUDIO_A2DP_STREAMING_CHECK_MS);
        }
    }
    else
    {
        if(req_focus_ret == AUDIOFOCUS_REQUEST_DELAYED)
        {
            device->bt_policy.this_is_bg_a2dp = true;
            device->bt_policy.a2dp_audio_focus = AUDIOFOCUS_LOSS_TRANSIENT;
            DEBUG_INFO(1,"audio_policy:delay play,set device %d as the bg a2dp",device->device_id);
        }
        else if(req_focus_ret == AUDIOFOCUS_REQUEST_FAILED)
        {
            device->bt_policy.a2dp_audio_focus = AUDIOFOCUS_LOSS;
        }
        DEBUG_INFO(1,"d(%d) not allow play this time,disconnect/pause/mute on going",device->device_id);
        app_bt_audio_select_a2dp_behavior_handler(device->device_id);
    }
#endif
}

static int app_bt_audio_switch_a2dp_focus(struct BT_DEVICE_T *device)
{
    audio_focus_req_info_t request_info;
    int ret;

    memcpy((uint8_t*)&request_info.device_info.device_addr.address[0],(void*)&device->remote,sizeof(bt_bdaddr_t));
    request_info.device_info.device_idx = device->device_id;
    request_info.device_info.audio_type = AUDIO_TYPE_BT;
    request_info.device_info.focus_request_type = AUDIOFOCUS_GAIN;
    request_info.device_info.stream_type = USAGE_MEDIA;
    request_info.device_info.delayed_focus_allow = false;
    request_info.focus_changed_listener = device->bt_policy.a2dp_focus_changed_listener;
    request_info.ext_policy = app_bt_audio_music_ext_policy;

    if (app_bt_a2dp_policy_is_mute())
    {
        request_info.device_info.focus_request_type = AUDIOFOCUS_GAIN_TRANSIENT;
    }
    else
    {
        request_info.device_info.focus_request_type = AUDIOFOCUS_GAIN;
    }

    ret = app_audio_request_switch_focus(&request_info);
    if(ret == AUDIOFOCUS_REQUEST_GRANTED)
    {
        device->bt_policy.a2dp_audio_focus = AUDIOFOCUS_REQUEST_GRANTED;
        device->bt_policy.this_is_bg_a2dp = false;
        device->bt_policy.this_is_paused_bg_a2dp = false;
        app_bt_audio_start_a2dp_playing(device->device_id);
    }
    return ret;
}

bool ap_bt_audio_only_use_avrcp_to_prompt_arbitrator(uint8_t dev_id)
{
    if (app_bt_manager.config.only_use_avrcp_to_preempt_a2dp == false)
    {
        return false;
    }

    uint8_t a2dp_conn_count = app_bt_audio_count_connected_a2dp();
    if (a2dp_conn_count < 2)
    {
        return false;
    }

    audio_focus_req_info_t* top_focus = app_audio_focus_ctrl_stack_top();
    if (top_focus
        && top_focus->device_info.device_idx != dev_id
        && top_focus->device_info.stream_type == USAGE_MEDIA
        && top_focus->device_info.audio_type == AUDIO_TYPE_BT)
    {
        return true;
    }

    /*
    if(pc)
    return false
    */

   return false;
}

#ifdef A2DP_STREAM_DETECT_NO_DECODE
void app_bt_audio_reset_a2dp_stream_detect(uint8_t dev_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(dev_id);
    if (curr_device == NULL)
    {
        return;
    }

    curr_device->stream_detect.pre_packet_state = NORMAL_STREAM;
    curr_device->stream_detect.mute_sample_count = 0;
    curr_device->stream_detect.normal_sample_count = 0;
    curr_device->stream_detect.can_start_detect = false;
    curr_device->stream_detect.result = APP_BT_A2DP_STREAM_DETECT_INVALID;
    DEBUG_INFO(0, "reset_a2dp_stream_detect d(%d)", dev_id);
}

void app_bt_audio_detect_stream_result_handle(uint8_t device_id, uint32_t data)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    uint32_t detect_result = data;
    audio_focus_req_info_t* audio_focus = NULL;
 //   int audio_focus_stack_length = 0;
    uint8_t curr_focus_devid = 0xFF;
    uint8_t curr_steam_type = 0xFF;
    // if device can send right avrcp play status, then ignore detect result
    if (!curr_device || !curr_device->a2dp_streamming)
    {
        DEBUG_INFO(0, "d(%d) Now action for reasons", device_id);
        return;
    }

    audio_focus = app_audio_get_curr_audio_focus();

    if (audio_focus == NULL)
    {
        DEBUG_INFO(0, "no need to handle audio_focus %p", audio_focus);
        return;
    }
    app_bt_audio_init_config_postphase(&app_bt_manager.config);
    DEBUG_INFO(0, "curr dev_id %d stream_type %d data %d", audio_focus->device_info.device_idx, audio_focus->device_info.stream_type, data);
    curr_focus_devid = audio_focus->device_info.device_idx;
    curr_steam_type = audio_focus->device_info.stream_type;
    switch (detect_result)
    {
    case APP_BT_A2DP_STREAM_DETECT_STOP:
        if (curr_focus_devid == device_id && curr_steam_type == USAGE_MEDIA && curr_device->a2dp_streamming == true)
        {
            DEBUG_INFO(0, "No action now");
        }
        break;
    case APP_BT_A2DP_STREAM_DETECT_PLAYING:
        if (curr_focus_devid != device_id || curr_steam_type != USAGE_MEDIA)
        {
            // req focus
            if (app_bt_a2dp_policy_is_close())
            {
                return;
            }
            if (app_bt_a2dp_policy_is_mute())
            {
                app_bt_audio_switch_streaming_a2dp();
                return;
            }
            if (app_bt_a2dp_policy_is_pause())
            {
                curr_device->bt_policy.this_is_bg_a2dp = false;
                curr_device->bt_policy.this_is_paused_bg_a2dp = false;
                app_bt_audio_switch_streaming_a2dp();
                return;
            }
        }
        break;
    default:
        DEBUG_INFO(0, "invalid detect result %d", detect_result);
        break;
    }

    return;
}
#endif //A2DP_STREAM_DETECT_NO_DECODE

static void app_bt_audio_check_clear_toggle_flag(uint8_t device_id)
{
#ifdef SASS_ENABLED
    if(app_bt_manager.trigger_a2dp_cis_toggle == true &&
       app_bt_manager.a2dp_cis_toggle_trigger_btclk != 0 &&
       app_audio_focus_ctrl_stack_length() > 1 &&
       app_bt_manager.a2dp_cis_toggle_trigger_device != BT_DEVICE_INVALID_ID)
    {
        audio_focus_req_info_t* top_focus = app_audio_focus_ctrl_stack_top();
        audio_focus_req_info_t* second_focus = app_audio_focus_ctrl_stack_find_specific_focus(1);
        DEBUG_INFO(2,"close a2dp toggle_check:d%x process:%d", app_bt_manager.a2dp_cis_toggle_trigger_device,
                app_bt_manager.trigger_a2dp_cis_toggle);

        if(top_focus->device_info.device_idx == device_id &&
           top_focus->device_info.audio_type == AUDIO_TYPE_BT &&
           second_focus->device_info.audio_type == AUDIO_TYPE_LE_AUDIO)
        {
            app_bt_manager.trigger_a2dp_cis_toggle = false;
            app_bt_manager.a2dp_cis_toggle_trigger_btclk = 0;
            app_bt_manager.a2dp_cis_toggle_trigger_device = BT_DEVICE_INVALID_ID;
            if(a2dp_cis_toggle_cmp_cb)
            {
                uint8_t notify_devid = second_focus->device_info.device_idx;
                // Used to distinguish between BT and BLE
                notify_devid = SET_BT_ID(notify_devid);
                a2dp_cis_toggle_cmp_cb(notify_devid);
            }
        }
    }
#endif
}

static void app_bt_check_a2dp_cis_toggle(uint8_t device_id)
{
#ifdef SASS_ENABLED
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    uint32_t curr_btclk = bt_syn_get_curr_ticks(curr_device->acl_conn_hdl);
    DEBUG_INFO(3,"toggle_check:d%x process:%d,tick:%d", app_bt_manager.a2dp_cis_toggle_trigger_device,
           app_bt_manager.trigger_a2dp_cis_toggle, curr_btclk);

    if(app_bt_manager.trigger_a2dp_cis_toggle == true &&
       curr_btclk < app_bt_manager.a2dp_cis_toggle_trigger_btclk &&
       app_bt_manager.a2dp_cis_toggle_trigger_device != BT_DEVICE_INVALID_ID)
    {
        app_bt_manager.trigger_a2dp_cis_toggle = false;
        app_bt_manager.a2dp_cis_toggle_trigger_btclk = 0;
        app_bt_manager.a2dp_cis_toggle_trigger_device = BT_DEVICE_INVALID_ID;
        if(a2dp_cis_toggle_cmp_cb)
        {
            uint8_t notify_devid = device_id;
            // Used to distinguish between BT and BLE
            notify_devid = SET_BT_ID(notify_devid);
            a2dp_cis_toggle_cmp_cb(notify_devid);
        }
    }
#endif
}

uint8 app_bt_audio_a2dp_close_req_allow(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    bool mob_connect = ap_is_mobile_link_connected(&curr_device->remote);
    bool a2dp_profile_exchanged = ap_is_a2dp_profile_exchanged(&curr_device->remote);
    if(!a2dp_profile_exchanged && mob_connect){
        return FAILURE;
    }else{
        return SUCCESS;
    }
}

void app_bt_audio_register_switch_streaming_a2dp_cmp_cb(void (*cb)(uint8_t device_id))
{
    a2dp_switch_cmp_cb = cb;
}

void app_bt_audio_register_toggle_a2dp_cis_cmp_cb(void (*cb)(uint8_t device_id))
{
    a2dp_cis_toggle_cmp_cb = cb;
}

void app_bt_start_audio_focus_timer(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(curr_device->bt_policy.abandon_focus_timer && curr_device->bt_policy.a2dp_audio_focus == AUDIOFOCUS_LOSS){
        osTimerStop(curr_device->bt_policy.abandon_focus_timer);
        osTimerStart(curr_device->bt_policy.abandon_focus_timer, APP_BT_AUDIO_ABANDON_FOCUS_MS);
    }
}

void app_bt_stop_audio_focus_timer(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(curr_device && curr_device->bt_policy.abandon_focus_timer && curr_device->bt_policy.a2dp_audio_focus == AUDIOFOCUS_LOSS){
        DEBUG_INFO(1,"d%x,stop audio focus timer", device_id);
        osTimerStop(curr_device->bt_policy.abandon_focus_timer);
        curr_device->bt_policy.a2dp_audio_focus = AUDIOFOCUS_NONE;
    }
}

void app_bt_audio_stop_check_a2dp_restreaming_timer(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (curr_device && curr_device->bt_policy.check_a2dp_restreaming_timer)
    {
        if (osTimerIsRunning(curr_device->bt_policy.check_a2dp_restreaming_timer))
        {
            osTimerStop(curr_device->bt_policy.check_a2dp_restreaming_timer);
        }
    }
}

void app_bt_audio_start_check_a2dp_restreaming_timer(uint8_t device_id, uint32_t timeout)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (curr_device && curr_device->bt_policy.check_a2dp_restreaming_timer)
    {
        if (osTimerIsRunning(curr_device->bt_policy.check_a2dp_restreaming_timer))
        {
            osTimerStop(curr_device->bt_policy.check_a2dp_restreaming_timer);
        }

        osTimerStart(curr_device->bt_policy.check_a2dp_restreaming_timer, timeout);
        DEBUG_INFO(0, "start_check_a2dp_restreaming_timer d(%d) %d", device_id, timeout);
    }
}

static void app_bt_audio_stop_delay_play_a2dp_timer(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (curr_device && curr_device->bt_policy.delay_play_a2dp_timer)
    {
        if (osTimerIsRunning(curr_device->bt_policy.delay_play_a2dp_timer))
        {
            osTimerStop(curr_device->bt_policy.delay_play_a2dp_timer);
        }
    }
}

static void app_bt_audio_start_delay_play_a2dp_timer(uint8_t device_id, uint32_t timeout)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (curr_device && curr_device->bt_policy.delay_play_a2dp_timer)
    {
        if (osTimerIsRunning(curr_device->bt_policy.delay_play_a2dp_timer))
        {
            osTimerStop(curr_device->bt_policy.delay_play_a2dp_timer);
        }

        osTimerStart(curr_device->bt_policy.delay_play_a2dp_timer, timeout);
        DEBUG_INFO(0, "bt_policy.delay_play_a2dp_timer d(%d) %d", device_id, timeout);
    }
}

static void app_bt_audio_abandon_focus_timer_handler(void const *param)
{
    struct BT_DEVICE_T* curr_device = (struct BT_DEVICE_T *)param;
    if(curr_device && curr_device->bt_policy.abandon_focus_timer && curr_device->bt_policy.a2dp_audio_focus == AUDIOFOCUS_LOSS)
    {
        if(app_bt_a2dp_policy_is_mute() && curr_device->a2dp_streamming)
        {
            DEBUG_INFO(0,"[audio_policy]dont abandon focus in there");
            return;
        }
        curr_device->bt_policy.this_is_bg_a2dp = false;
        curr_device->bt_policy.a2dp_audio_focus = AUDIOFOCUS_NONE;
        app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
        DEBUG_INFO(1,"[d%x][audio_policy]abandon focus",curr_device->device_id);
    }
}

static void app_bt_audio_delay_play_a2dp_timer_handler(void const *param)
{
    struct BT_DEVICE_T* curr_device = (struct BT_DEVICE_T *)param;
    if (curr_device == NULL)
    {
        DEBUG_INFO(0, "app_bt_audio_delay_play_a2dp_timer_handler NULL");
        return;
    }
    DEBUG_INFO(0, "d(%d) con %d streaming %d avrcp_playback_status %d",
              curr_device->device_id, curr_device->a2dp_conn_flag, curr_device->a2dp_streamming, curr_device->avrcp_playback_status);
    if (!curr_device->a2dp_conn_flag == true || !curr_device->a2dp_streamming)
    {
        return;
    }
    bool is_curdev_pc = app_bt_audio_judge_is_pc_by_device_id(curr_device->device_id);
    //Two scenarios
    // 1?PC play music, it wont send avrcp notify message, so play directy
    // 2?Phone play music, need to judge the avrcp_play status
    if (is_curdev_pc || curr_device->avrcp_playback_status == BTIF_AVRCP_MEDIA_PLAYING)
    {
        curr_device->bt_policy.this_is_bg_a2dp = false;
        curr_device->bt_policy.a2dp_streaming_available = true;
        app_bt_stop_audio_focus_timer(curr_device->device_id);
        app_bt_audio_a2dp_request_to_play(curr_device);
        if(app_bt_audio_count_streaming_a2dp() > 1 && app_bt_manager.curr_playing_a2dp_id != BT_DEVICE_INVALID_ID)
        {
            ap_a2dp_player_sysfreq_update_normalfreq();
            DEBUG_INFO(0, "audio_policy:more than one a2dp streaming increase freq");
        }
    }
    else
    {
        DEBUG_INFO(0, "This maybe prompt tone, return");
        return;
    }
}

static void app_bt_audio_select_a2dp_behavior_handler(uint8_t device_id)
{
#if BT_DEVICE_NUM > 1
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    AUDIO_USAGE_TYPE_E stream_type = app_audio_get_curr_audio_focus_type();
    bool bis_pause_a2dp = (stream_type == USAGE_BIS);
    bool call_prompt_a2dp = (stream_type == USAGE_RINGTONE || stream_type == USAGE_CALL) &&
                             app_bt_manager.config.pause_a2dp_when_call_exist;

    if (app_bt_a2dp_policy_is_pause() || call_prompt_a2dp || bis_pause_a2dp)
    {
#if defined(A2DP_STREAM_DETECT_NO_DECODE)
        DEBUG_INFO(0, "d(%d) detect result %d is_pc %d", device_id, curr_device->stream_detect.result, curr_device->bt_policy.is_pc_device);
        // clear normal_sample_count
        // case: PC is playing music and normal_sample_count almost reaching maximum value
        // then earbud send avrcp_pause, but PC will send normal stream for a little while, and normal_sample_count
        // reach maximum value, so PC prompt mobile incorrectly
        curr_device->stream_detect.normal_sample_count = 0;
        if (curr_device->stream_detect.result == APP_BT_A2DP_STREAM_DETECT_STOP
            && curr_device->bt_policy.is_pc_device)
        {
            DEBUG_INFO(0, "The PC maybe pause now");
            return;
        }
#endif // A2DP_STREAM_DETECT_NO_DECODE
        curr_device->bt_policy.this_is_paused_bg_a2dp = true;
        app_bt_audio_pause_a2dp_stream(device_id);
        curr_device->bt_policy.waiting_pause_suspend = true;
    }
    else if (app_bt_a2dp_policy_is_close())
    {
        app_bt_audio_a2dp_close_this_profile(device_id);
    }
#endif
}

void app_bt_on_a2dp_audio_focus_change(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    DEBUG_INFO(3,"audio_policy:(d%x) bt_policy.a2dp_audio_focus_change:focus changed %s,streaming = %d",
         device_id,app_audio_focus_change_to_string(audio_focus_change),curr_device->bt_policy.a2dp_streaming_available);
    DUMP8("%02x ",curr_device->remote.address, BT_ADDR_OUTPUT_PRINT_NUM);

    // AUDIO_USAGE_TYPE_E curr_stream_type = app_audio_get_curr_audio_focus_type();
    // uint8_t curr_audio_type = app_audio_get_curr_audio_focus_audio_type();

    curr_device->bt_policy.a2dp_audio_focus = audio_focus_change;
    ASSERT(media_type == USAGE_MEDIA,"bt_policy.a2dp_audio_focus change type error %d",media_type);
    switch (audio_focus_change)
    {
        case AUDIOFOCUS_GAIN:
            curr_device->bt_policy.a2dp_audio_focus = AUDIOFOCUS_GAIN;
            DEBUG_INFO(4,"audio_policy:a2dp_focus_granted:acl state = %d,stream = %d,bt_policy.this_is_bg_a2dp = %d,bg_flag:%d",
                        curr_device->acl_is_connected,curr_device->bt_policy.a2dp_streaming_available, curr_device->bt_policy.this_is_bg_a2dp,
                        curr_device->bt_policy.this_is_paused_bg_a2dp || curr_device->bt_policy.this_is_closed_bg_a2dp);
            /*
             * ACL link disconnected,don't maintain this focus in stack.
            */
            app_bt_audio_streaming_ava_timer_start(device_id);
            if(curr_device->acl_is_connected)
            {
                if(curr_device->bt_policy.a2dp_streaming_available || (curr_device->bt_policy.this_is_bg_a2dp == true))
                {
                    app_bt_audio_a2dp_resume_this_profile(device_id);
                    app_bt_audio_start_a2dp_playing(device_id);
                }
                if (curr_device->a2dp_streamming == false)
                {
                    app_bt_audio_start_check_a2dp_restreaming_timer(curr_device->device_id, APP_BT_AUDIO_A2DP_STREAMING_CHECK_MS);
                }
            }
            else
            {
                app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
            }
            app_bt_check_a2dp_cis_toggle(device_id);
            break;
        case AUDIOFOCUS_LOSS:
            DEBUG_INFO(1,"[d%x][audio_policy]start waiting abandon focus",device_id);
            curr_device->bt_policy.a2dp_audio_focus = AUDIOFOCUS_LOSS;
            curr_device->bt_policy.this_is_bg_a2dp = true;
            app_bt_audio_stop_a2dp_playing(device_id);
            app_bt_audio_select_a2dp_behavior_handler(device_id);
            app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
//             if (app_bt_manager.config.dont_resume_music_when_preempted_by_another_music == true
//                 && curr_stream_type == USAGE_MEDIA
//                 && curr_audio_type == AUDIO_TYPE_BT)
//             {

// #if defined(BT_BLEAUDIO_COEXIST)
//                 app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
//             }
//             else
//             {
// #endif /* BT_BLEAUDIO_COEXIST */
//                 app_bt_start_audio_focus_timer(device_id);
//             }
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT:
            curr_device->bt_policy.a2dp_audio_focus = AUDIOFOCUS_LOSS_TRANSIENT;
            if(curr_device->bt_policy.a2dp_streaming_available)
            {
                curr_device->bt_policy.this_is_bg_a2dp = true;
                app_bt_audio_stop_a2dp_playing(device_id);
#if !defined(BT_BLEAUDIO_COEXIST)
                app_bt_audio_select_a2dp_behavior_handler(device_id);
#endif // BT_BLEAUDIO_COEXIST
            }
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
            break;
        default:
            break;
    }
}

static void a2dp_bt_audio_switch_timer_handler(void const *param)
{
    DEBUG_INFO(0, "%s", __func__);
    isInA2dpSwitch = false;
}

static void a2dp_bt_audio_switch_timer_start(void)
{
    if (NULL == a2dp_switch_timer_id)
    {
        a2dp_switch_timer_id =
            osTimerCreate(osTimer(A2DP_BT_AUDIO_SWITCH_TIMER), osTimerOnce, NULL);
        ASSERT(a2dp_switch_timer_id, "os timer is not enough!");
    }

    DEBUG_INFO(0, "%s", __func__);
    isInA2dpSwitch = true;
    osTimerStart(a2dp_switch_timer_id, 300);
}

bool a2dp_bt_audio_is_in_switch(void)
{
    return isInA2dpSwitch;
}
#endif //BT_A2DP_SUPPORT

#ifdef BT_HFP_SUPPORT
bool app_bt_audio_current_device_is_hfp_idle_state(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON && curr_device->hfchan_call == BT_HFP_CALL_NONE
       && curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_NONE && curr_device->hf_callheld == BT_HFP_CALL_HELD_NONE){
        return true;
    }
    return false;
}

uint8_t app_bt_audio_count_connected_hfp(void)
{
    uint8_t count = 0;
    struct BT_DEVICE_T* curr_device = NULL;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        if (curr_device->hf_conn_flag)
        {
            count += 1;
        }
    }
    return count;
}

static uint8_t app_bt_audio_select_another_streaming_sco(uint8_t curr_device_id)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t device_id = BT_DEVICE_INVALID_ID;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        if (i == curr_device_id)
        {
            continue;
        }
        curr_device = app_bt_get_device(i);
        if (curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
        {
            device_id = i;
        }
    }

    return device_id;
}

static uint8_t app_bt_audio_select_streaming_sco(void)
{
    return app_bt_audio_select_another_streaming_sco(BT_DEVICE_INVALID_ID);
}

uint8_t app_bt_audio_count_request_waiting_sco(void)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t count = 0;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        uint8_t sco_conn_state = btif_get_sco_conn_status((const struct bdaddr_t *)&curr_device->remote);
        curr_device->waiting_sco_accept = (sco_conn_state == BTIF_SCO_STATE_INCOMING_REQ);
        if (curr_device->waiting_sco_accept)
        {
            count += 1;
        }
    }

    return count;
}

uint8_t app_bt_audio_count_request_accepting_sco(void)
{
       struct BT_DEVICE_T* curr_device = NULL;
    uint8_t count = 0;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        uint8_t sco_conn_state = btif_get_sco_conn_status((const struct bdaddr_t *)&curr_device->remote);
        if (sco_conn_state == BTIF_SCO_STATE_INCOMING_ACCEPT)
        {
            count += 1;
        }
    }

    return count;
}

uint8_t app_bt_audio_get_another_request_waiting_sco(uint8_t skip_device_id)
{
    struct BT_DEVICE_T* curr_device = NULL;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        if (i == skip_device_id)
        {
            continue;
        }
        curr_device = app_bt_get_device(i);
        uint8_t sco_conn_state = btif_get_sco_conn_status((const struct bdaddr_t *)&curr_device->remote);
        curr_device->waiting_sco_accept = (sco_conn_state == BTIF_SCO_STATE_INCOMING_REQ);
        if (curr_device->waiting_sco_accept)
        {
            return i;
        }
    }

    return BT_DEVICE_INVALID_ID;
}

bool app_bt_get_if_sco_audio_connected(uint8_t curr_device_id)
{
    struct BT_DEVICE_T* curr_device = NULL;
    bool status = false;

    if (curr_device_id < BT_DEVICE_NUM)
    {
        curr_device = app_bt_get_device(curr_device_id);
        if (curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
        {
            status = true;
        }
    }

    return status;
}

uint8_t app_bt_audio_select_another_connected_hfp(uint8_t curr_device_id)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t device_id = BT_DEVICE_INVALID_ID;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        if (i == curr_device_id)
        {
            continue;
        }
        curr_device = app_bt_get_device(i);
        if (curr_device->hf_conn_flag)
        {
            device_id = i;
        }
    }

    return device_id;
}

uint8_t app_bt_audio_select_connected_hfp(void)
{
    return app_bt_audio_select_another_connected_hfp(BT_DEVICE_INVALID_ID);
}

uint8_t app_bt_audio_select_another_call_setup_hfp(uint8_t curr_device_id)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t device_id = BT_DEVICE_INVALID_ID;
    uint8_t count =0;
    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        if (i == curr_device_id)
        {
            continue;
        }
        curr_device = app_bt_get_device(i);
        if (curr_device->hfchan_callSetup)
        {
            device_id = i;
            count++;
        }
    }

    if(count > 1)
    {
        BT_AUDIO_DEVICE_T* active_device = app_audio_adm_get_active_device();
        if(active_device->device_id != device_id){
            curr_device = app_bt_get_device(active_device->device_id);
            if(curr_device->hfchan_callSetup)
                device_id = active_device->device_id;
        }
    }
    return device_id;
}

uint8_t app_bt_audio_select_call_setup_hfp(void)
{
    return app_bt_audio_select_another_call_setup_hfp(BT_DEVICE_INVALID_ID);
}

static const char* app_bt_audio_get_active_calls_state(void)
{
    struct BT_DEVICE_T* curr_device = NULL;
    static char buff[64] = {0};
    int len = 0;
    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        len += sprintf(buff+len, "%d", curr_device->hfchan_call);
    }
    return buff;
}

static uint8_t app_bt_audio_choice_other_call_active_device(uint8_t sco_disconnected_device_id)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint8_t found_id = BT_DEVICE_INVALID_ID;
    uint8_t first_call_active_device = BT_DEVICE_INVALID_ID;

    DEBUG_INFO(2, "(d%x) active calls state: %s", sco_disconnected_device_id, app_bt_audio_get_active_calls_state());

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        if (i == sco_disconnected_device_id)
        {
            continue;
        }
        curr_device = app_bt_get_device(i);
        if (curr_device->hfchan_call)
        {
            if (first_call_active_device == BT_DEVICE_INVALID_ID)
            {
                first_call_active_device = i;
            }
            found_id = i;
        }
    }

    if (found_id == BT_DEVICE_INVALID_ID)
    {
        found_id = first_call_active_device;
    }

    return found_id;
}

uint8_t app_bt_audio_select_another_device_to_create_sco(uint8_t curr_device_id)
{
    uint8_t found_id = BT_DEVICE_INVALID_ID;
    struct BT_DEVICE_T* curr_device = NULL;

    found_id = app_bt_audio_choice_other_call_active_device(curr_device_id);

    if (found_id == BT_DEVICE_INVALID_ID) // continue check call callsetup status
    {
        found_id = app_bt_audio_select_another_call_setup_hfp(curr_device_id);
        if (found_id != BT_DEVICE_INVALID_ID)
        {
            curr_device = app_bt_get_device(found_id);
            if (curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN && !btif_hf_is_inbandring_enabled(curr_device->hf_channel))
            {
                found_id = BT_DEVICE_INVALID_ID; // only create sco for in-band ring incoming call
            }
        }
    }

    return found_id;
}

uint8_t app_bt_audio_select_another_call_active_hfp(uint8_t curr_device_id)
{
    return app_bt_audio_choice_other_call_active_device(curr_device_id);
}

uint8_t app_bt_audio_select_call_active_hfp(void)
{
    return app_bt_audio_select_another_call_active_hfp(BT_DEVICE_INVALID_ID);
}

#define APP_BT_AUDIO_WAIT_BLOCKED_SCO_BECOME_CONNECTED_TIME_MS (1000)
static void app_bt_audio_wait_blocked_sco_handler(void const *n);
osTimerDef (APP_BT_AUDIO_WAIT_BLOCKED_SCO_BECOME_CONNECTED_TIMER, app_bt_audio_wait_blocked_sco_handler);
#define APP_BT_AUDIO_WAIT_BLOCKED_SCO_MAX_TIMES (2)
static uint8_t g_app_bt_audio_sco_connect_times_count = 0;

static void app_bt_audio_wait_this_sco_become_connected(uint8_t device_id, bool first_time)
{
    if (!app_bt_manager.wait_sco_connected_timer)
    {
        app_bt_manager.wait_sco_connected_timer = osTimerCreate(osTimer(APP_BT_AUDIO_WAIT_BLOCKED_SCO_BECOME_CONNECTED_TIMER), osTimerOnce, NULL);
    }

    if (app_bt_manager.wait_sco_connected_device_id != BT_DEVICE_INVALID_ID &&
        app_bt_manager.wait_sco_connected_device_id != device_id)
    {
        DEBUG_INFO(1, "(d%x) already has a sco waiting device", device_id);
        g_app_bt_audio_sco_connect_times_count = 0;
        return;
    }

    if (first_time)
    {
        g_app_bt_audio_sco_connect_times_count = 1;
    }
    else
    {
        g_app_bt_audio_sco_connect_times_count += 1;
    }

    app_bt_manager.wait_sco_connected_device_id = device_id;

    osTimerStop(app_bt_manager.wait_sco_connected_timer);

    osTimerStart(app_bt_manager.wait_sco_connected_timer, APP_BT_AUDIO_WAIT_BLOCKED_SCO_BECOME_CONNECTED_TIME_MS);
}

static void app_bt_audio_route_sco_path_to_phone(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if (curr_device)
    {
        app_bt_manager.device_routed_sco_to_phone = device_id;
        DEBUG_INFO(2,"%s d%x", __func__, device_id);
        app_bt_HF_DisconnectAudioLink(curr_device->hf_channel);
        app_bt_audio_set_audio_focus(curr_device, USAGE_CALL, AUDIOFOCUS_LOSS_TRANSIENT);
    }
}

static bool app_bt_audio_route_sco_path_back_to_earbud(uint8_t device_id, bool create_sco_in_normal_way)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (!curr_device->hf_conn_flag)
    {
        return false;
    }

    if (curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
    {
        return false;
    }

    if (curr_device->hfchan_call == BT_HFP_CALL_ACTIVE  || curr_device->hfchan_callSetup != BT_HFP_CALL_SETUP_NONE)
    {
        if (create_sco_in_normal_way)
        {
            app_bt_HF_CreateAudioLink(curr_device->hf_channel);
        }
        else
        {
            app_bt_hf_create_sco_directly(device_id);
        }

        if (device_id == app_bt_manager.device_routed_sco_to_phone)
        {
            app_bt_manager.device_routed_sco_to_phone = BT_DEVICE_INVALID_ID;
        }

        app_bt_manager.device_routing_sco_back = device_id;

        return true;
    }
    else
    {
        return false;
    }
}

#define APP_BT_AUDIO_DELAY_SEND_HOLD_TIME (1000)
static bool app_bt_send_hold_command_to_phone(uint8_t device_id, bool hold_to_active)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(hold_to_active)
    {
        if(curr_device->hf_callheld == BT_HFP_CALL_HELD_NO_ACTIVE)
        {
            ap_hold_active_call(device_id);
            DEBUG_INFO(1,"d%x switch hold to call active",device_id);
            return true;
        }
    }
    else
    {
        if(curr_device->hfchan_call == BT_HFP_CALL_ACTIVE)
        {
            osTimerStart(curr_device->bt_policy.hfp_delay_send_hold_timer, APP_BT_AUDIO_DELAY_SEND_HOLD_TIME);
            DEBUG_INFO(1,"d%x switch call active to hold",device_id);
            return true;
        }
    }
    return false;
}

static bool app_bt_audio_resume_sco_to_earbud(uint8_t device_id)
{
    bool resume_result = false;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(ap_is_mobile_link_connected(&curr_device->remote)){
        if(app_bt_manager.config.second_sco_bg_action == IBRT_ACTION_ROUTE_SCO_TO_PHONE)
        {
            resume_result = app_bt_audio_route_sco_path_back_to_earbud(device_id, true);
        }
        else if(app_bt_manager.config.second_sco_bg_action == IBRT_ACTION_HOLD_ACTIVE_SCO)
        {
            resume_result = app_bt_send_hold_command_to_phone(device_id, true);
            DEBUG_INFO(1,"d%x resume send hold cmd", device_id);
        }
    }
    return resume_result;
}

static void app_bt_audio_wait_blocked_sco_handler(void const *n)
{
    uint8_t device_id = app_bt_manager.wait_sco_connected_device_id;
    uint8_t another_connected_sco = app_bt_audio_select_another_streaming_sco(device_id);
    struct BT_DEVICE_T *curr_device = NULL;
    bool wait_sco_conn_failed = false;

    app_bt_manager.wait_sco_connected_device_id = BT_DEVICE_INVALID_ID;

    curr_device = app_bt_get_device(device_id);
    if (curr_device == NULL)
    {
        return ;
    }

    DEBUG_INFO(7, "(d%x) %s %d conn %d call %d callsetup %d sco %d", device_id, __func__, g_app_bt_audio_sco_connect_times_count,
        curr_device->hf_conn_flag, curr_device->hfchan_call, curr_device->hfchan_callSetup, curr_device->hf_audio_state);

    if (!curr_device->hf_conn_flag)
    {
        wait_sco_conn_failed = true;
        goto wait_finished;
    }

    if (curr_device->hfchan_call != BT_HFP_CALL_ACTIVE  && curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_NONE)
    {
        wait_sco_conn_failed = true;
        goto wait_finished;
    }

    if (curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
    {
        goto wait_finished;
    }

    if (another_connected_sco != BT_DEVICE_INVALID_ID)
    {
        // route exist connected sco path to phone
        app_bt_audio_route_sco_path_to_phone(another_connected_sco); // after this sco disc, it will auto create sco for call active device
        goto wait_finished;
    }

    if (app_bt_audio_route_sco_path_back_to_earbud(device_id, (g_app_bt_audio_sco_connect_times_count == 1) ? true : false))
    {
        if (g_app_bt_audio_sco_connect_times_count < APP_BT_AUDIO_WAIT_BLOCKED_SCO_MAX_TIMES)
        {
            goto continue_wait;
        }
    }

wait_finished:
    g_app_bt_audio_sco_connect_times_count = 0;
    if (wait_sco_conn_failed)
    {
        audio_focus_req_info_t* top_focus_info = app_audio_focus_ctrl_stack_top();
        if (top_focus_info && top_focus_info->device_info.audio_type == AUDIO_TYPE_BT
            && top_focus_info->device_info.stream_type == USAGE_CALL
            && top_focus_info->device_info.device_idx == device_id)
        {
            app_bt_audio_abandon_call_focus(curr_device);
        }
        /* wait blocked sco connected failed, may be due to call already hangup normal cases.
            we need check other call active device to replay because we just disc its sco link */
        app_bt_audio_create_sco_for_another_call_active_device(device_id);
    }
    return;

continue_wait:
    app_bt_audio_wait_this_sco_become_connected(device_id, false);
    return;
}

static void app_bt_delay_send_hfp_hold_handler(void const *param)
{
   struct BT_DEVICE_T *curr_device =(struct BT_DEVICE_T*)param;
   DEBUG_INFO(1,"%s",__func__);
   if((curr_device->bt_policy.call_audio_focus == AUDIOFOCUS_LOSS || curr_device->bt_policy.call_audio_focus == AUDIOFOCUS_LOSS_TRANSIENT) &&
       curr_device->hfchan_call == BT_HFP_CALL_ACTIVE && ap_is_mobile_link_connected(&curr_device->remote))
   {
        ap_hold_active_call(curr_device->device_id);
   }
}

void app_bt_delay_send_hfp_hold_callback(void const *param)
{
    app_bt_start_custom_function_in_bt_thread((uint32_t)(uintptr_t)param, 0, (uint32_t)(uintptr_t)app_bt_delay_send_hfp_hold_handler);
}

static uint8_t app_bt_audio_hfp_machine_convert(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    uint8_t status = HF_FOCUS_MACHINE_CURRENT_IDLE_ANOTHER_IDLE;
    uint8_t another_device_id =(device_id == BT_DEVICE_ID_2) ? BT_DEVICE_ID_1:BT_DEVICE_ID_2;
    struct BT_DEVICE_T *another_device = app_bt_get_device(another_device_id);
    app_bt_hfp_state_checker();
    bt_hfp_call_setup_t    current_callSetup  = curr_device->hfchan_callSetup;
    bt_hfp_call_active_t   current_call       = curr_device->hfchan_call;
    bt_hfp_call_held_t current_callheld   = curr_device->hf_callheld;
    bt_hfp_call_setup_t    another_callSetup  = another_device->hfchan_callSetup;
    bt_hfp_call_active_t   another_call       = another_device->hfchan_call;
    bt_hfp_call_held_t another_callheld   = another_device->hf_callheld;

    if(!another_device->hf_conn_flag || app_bt_audio_device_is_hfp_idle_state(another_device_id))
    {
        if( current_callSetup ==BT_HFP_CALL_SETUP_NONE &&
            current_call == BT_HFP_CALL_NONE &&
            curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON)
        {
            DEBUG_INFO(0,"[FM]:IDLE");
            status = HF_FOCUS_MACHINE_CURRENT_IDLE;
        }
        // current AG is incomming.
        else if( current_callSetup == BT_HFP_CALL_SETUP_IN &&
                 current_call == BT_HFP_CALL_NONE)
        {
            DEBUG_INFO(0,"[FM]:incoming");
            status = HF_FOCUS_MACHINE_CURRENT_INCOMING;
        }
        // current AG is outgoing.
        else if( (current_callSetup >= BT_HFP_CALL_SETUP_OUT) &&
            current_call == BT_HFP_CALL_NONE)
        {
            DEBUG_INFO(0,"[FM]:outgoing");
            status = HF_FOCUS_MACHINE_CURRENT_OUTGOING;
        }
        // current AG is calling.
        else if( (current_callSetup ==BT_HFP_CALL_SETUP_NONE) &&
                current_call == BT_HFP_CALL_ACTIVE &&
                current_callheld != BT_HFP_CALL_HELD_ACTIVE)
        {
            DEBUG_INFO(0,"[FM]:calling");
            status = HF_FOCUS_MACHINE_CURRENT_CALLING;
        }
        // current AG is 3way incomming.
        else if( current_callSetup ==BT_HFP_CALL_SETUP_IN &&
                current_call == BT_HFP_CALL_ACTIVE &&
                current_callheld == BT_HFP_CALL_HELD_NONE)
        {
            DEBUG_INFO(0,"[FM]:3way incoming");
            status = HF_FOCUS_MACHINE_CURRENT_3WAY_INCOMING;
        }
        // current AG is 3way hold calling.
        else if( current_callSetup ==BT_HFP_CALL_SETUP_NONE &&
                current_call == BT_HFP_CALL_ACTIVE &&
                current_callheld == BT_HFP_CALL_HELD_ACTIVE)
        {
            DEBUG_INFO(0,"[FM]:3way hold calling");
            status = HF_FOCUS_MACHINE_CURRENT_3WAY_HOLD_CALING;
        }
    }
    else
    {
        if( current_callSetup == BT_HFP_CALL_SETUP_IN &&
            current_call == BT_HFP_CALL_NONE &&
            current_callheld == BT_HFP_CALL_HELD_NONE&&
            another_callSetup == BT_HFP_CALL_SETUP_IN &&
            another_call == BT_HFP_CALL_NONE &&
            another_callheld == BT_HFP_CALL_HELD_NONE)
        {
            DEBUG_INFO(0,"[FM]:incoming_incoming");
            status = HF_FOCUS_MACHINE_CURRENT_INCOMMING_ANOTHER_INCOMMING;
        }
        else if( current_callSetup == BT_HFP_CALL_SETUP_IN &&
                current_call == BT_HFP_CALL_NONE &&
                current_callheld == BT_HFP_CALL_HELD_NONE&&
                another_callSetup >= BT_HFP_CALL_SETUP_OUT &&
                another_call == BT_HFP_CALL_NONE &&
                another_callheld == BT_HFP_CALL_HELD_NONE)
        {
            DEBUG_INFO(0,"[FM]:incoming_outgoing");
            status = HF_FOCUS_MACHINE_CURRENT_INCOMMING_ANOTHER_OUTGOING;
        }
        else if(current_callSetup == BT_HFP_CALL_SETUP_IN &&
                current_call == BT_HFP_CALL_NONE &&
                current_callheld == BT_HFP_CALL_HELD_NONE &&
                another_call == BT_HFP_CALL_ACTIVE)
        {
            DEBUG_INFO(0,"[FM]:incoming_calling");
            status = HF_FOCUS_MACHINE_CURRENT_INCOMMING_ANOTHER_CALLING;
        }
        else if( current_callSetup >= BT_HFP_CALL_SETUP_OUT &&
                current_call == BT_HFP_CALL_NONE &&
                another_callSetup == BT_HFP_CALL_SETUP_IN &&
                another_call == BT_HFP_CALL_NONE)
        {
            DEBUG_INFO(0,"[FM]:outgoing_incoming");
            status = HF_FOCUS_MACHINE_CURRENT_OUTGOING_ANOTHER_INCOMMING;
        }
        else if( current_callSetup >= BT_HFP_CALL_SETUP_OUT &&
                 current_call == BT_HFP_CALL_NONE &&
                 another_call == BT_HFP_CALL_ACTIVE)

        {
            DEBUG_INFO(0,"[FM]:outgoing_calling");
            status = HF_FOCUS_MACHINE_CURRENT_OUTGOING_ANOTHER_CALLING;
        }
        else if(current_call == BT_HFP_CALL_NONE &&
                another_call == BT_HFP_CALL_NONE &&
                current_callSetup >= BT_HFP_CALL_SETUP_OUT &&
                another_callSetup >= BT_HFP_CALL_SETUP_OUT)
        {
            DEBUG_INFO(0,"[FM]:outgoing_outgoing");
            status = HF_FOCUS_MACHINE_CURRENT_OUTGOING_ANOTHER_OUTGOING;
        }
        else if(current_call == BT_HFP_CALL_ACTIVE &&
                another_callSetup == BT_HFP_CALL_SETUP_IN &&
                another_call != BT_HFP_CALL_ACTIVE)
        {
            DEBUG_INFO(0,"[FM]:calling_incoming");
            status = HF_FOCUS_MACHINE_CURRENT_CALLING_ANOTHER_INCOMING;
        }
        else if(current_call == BT_HFP_CALL_ACTIVE &&
                another_callSetup >= BT_HFP_CALL_SETUP_OUT &&
                another_call != BT_HFP_CALL_ACTIVE)
        {
            DEBUG_INFO(0,"[FM]:calling_outgoing");
            status = HF_FOCUS_MACHINE_CURRENT_CALLING_ANOTHER_OUTGOING;
        }
        else if(current_call == BT_HFP_CALL_ACTIVE &&
                current_callheld == BT_HFP_CALL_HELD_NONE &&
                another_call == BT_HFP_CALL_ACTIVE &&
                another_callheld == BT_HFP_CALL_HELD_NONE)
        {
            DEBUG_INFO(0,"[FM]:calling_calling");
            status = HF_FOCUS_MACHINE_CURRENT_CALLING_ANOTHER_CALLING;
        }
        else if(current_call == BT_HFP_CALL_ACTIVE &&
                current_callSetup == BT_HFP_CALL_SETUP_NONE &&
                current_callheld == BT_HFP_CALL_HELD_NONE &&
                another_callheld == BT_HFP_CALL_HELD_NO_ACTIVE)
        {
            status = HF_FOCUS_MACHINE_CURRENT_ACTIVE_ANOTHER_HOLD;
            DEBUG_INFO(0,"[FM]:calling_hold");
        }
        else if(current_callheld != BT_HFP_CALL_HELD_NONE &&
                another_call == BT_HFP_CALL_ACTIVE)
        {
            DEBUG_INFO(0,"[FM]:hold_calling");
            status = HF_FOCUS_MACHINE_CURRENT_HOLD_ANOTHER_ACTIVE;
        }
    }
    return status;
}

hf_call_focus_machine_t app_bt_audio_get_current_hfp_machine()
{
    audio_focus_req_info_t *audio_focus = app_audio_get_curr_audio_focus();
    hf_call_focus_machine_t hf_focus_machine = HF_FOCUS_MACHINE_CURRENT_IDLE_ANOTHER_IDLE;
    if(audio_focus && (audio_focus->device_info.stream_type == USAGE_RINGTONE || audio_focus->device_info.stream_type == USAGE_CALL))
    {
        hf_focus_machine = (hf_call_focus_machine_t)app_bt_audio_hfp_machine_convert(audio_focus->device_info.device_idx);
    }
    else
    {
        hf_focus_machine = HF_FOCUS_MACHINE_CURRENT_IDLE_ANOTHER_IDLE;
        DEBUG_INFO(1,"%s error!!!", __func__);
    }
    DEBUG_INFO(2,"%s:%d",__func__,hf_focus_machine);
    return hf_focus_machine;
}

POSSIBLY_UNUSED static int app_bt_audio_hfp_stream_ext_policy(focus_device_info_t* cdevice_info, focus_device_info_t *rdevice_info)
{
    bool disallow_prompt = false;
#ifdef SASS_ENABLED
    if(rdevice_info->stream_type == USAGE_CALL)
    {
        DEBUG_INFO(0, "sass: reject a new call");
        return AUDIOFOCUS_REQUEST_FAILED;
    }
    if (rdevice_info->audio_type == AUDIO_TYPE_LE_AUDIO)
    {
        DEBUG_INFO(0, "sass: Let LE delayed");
        return AUDIOFOCUS_REQUEST_DELAYED;
    }
#endif
    if(rdevice_info->stream_type == USAGE_MEDIA)
    {
        return AUDIOFOCUS_REQUEST_DELAYED;
    }
#if defined(AUTO_ACCEPT_SECOND_SCO)
    if(app_bt_manager.config.call_preempt_play_mode){
        disallow_prompt = false;
    }
    else
    {
        uint8_t focus_machine = app_bt_audio_hfp_machine_convert(cdevice_info->device_idx);
        DEBUG_INFO(2,"%s focus_machine:%d", __func__, focus_machine);
        switch(focus_machine)
        {
            case HF_FOCUS_MACHINE_CURRENT_INCOMMING_ANOTHER_INCOMMING:
                    disallow_prompt = true;
            break;
            case HF_FOCUS_MACHINE_CURRENT_INCOMMING_ANOTHER_CALLING:
            case HF_FOCUS_MACHINE_CURRENT_INCOMMING_ANOTHER_OUTGOING:
            case HF_FOCUS_MACHINE_CURRENT_OUTGOING_ANOTHER_INCOMMING:
            case HF_FOCUS_MACHINE_CURRENT_CALLING_ANOTHER_OUTGOING:
            case HF_FOCUS_MACHINE_CURRENT_OUTGOING_ANOTHER_OUTGOING:
            case HF_FOCUS_MACHINE_CURRENT_CALLING_ANOTHER_CALLING:
                disallow_prompt = true;
            break;
            case HF_FOCUS_MACHINE_CURRENT_OUTGOING_ANOTHER_CALLING:
                if(app_bt_get_device(rdevice_info->device_idx)->hfchan_callSetup >= 2)
                {
                    disallow_prompt = true;
                }
                else{
                    btif_hf_hang_up_call(app_bt_get_device(cdevice_info->device_idx)->hf_channel);
                    disallow_prompt = false;
                }
            break;
            case HF_FOCUS_MACHINE_CURRENT_CALLING_ANOTHER_INCOMING:
            case HF_FOCUS_MACHINE_CURRENT_HOLD_ANOTHER_ACTIVE:
                disallow_prompt = false;
            break;
            default:
            break;
        }
    }
#else
    if(app_bt_manager.config.call_preempt_play_mode == false &&
       app_bt_manager.config.second_sco_handle_mode == IBRT_HOST_DECIDE_SECONED_SCO){
        return AUDIOFOCUS_REQUEST_DELAYED;
    }else{
        disallow_prompt = (app_bt_manager.config.call_preempt_play_mode == true) ? false : true;
    }
#endif
    if(disallow_prompt){
        return AUDIOFOCUS_REQUEST_DELAYED;
    }else{
        return AUDIOFOCUS_REQUEST_GRANTED;
    }
}

static int app_bt_audio_virtual_call_ext_policy(focus_device_info_t* cdevice_info, focus_device_info_t *rdevice_info)
{
    DEBUG_INFO(1,"%s start", __func__);

    if(rdevice_info->stream_type == USAGE_MEDIA)
    {
        return AUDIOFOCUS_REQUEST_FAILED;
    }

#ifdef BT_HFP_SUPPORT
    bool virtual_call_r = false;
    bool virtual_call_c = btapp_hfp_current_is_virtual_call(cdevice_info->device_idx);
    if(app_bt_manager.config.virtual_call_handle == VIRTUAL_HANDLE_NON_PROMPTED)
    {
        return virtual_call_c ? AUDIOFOCUS_REQUEST_FAILED : AUDIOFOCUS_REQUEST_GRANTED;
    }
    else
    {
        if(rdevice_info->audio_type == AUDIO_TYPE_BT)
        {
            virtual_call_r = btapp_hfp_current_is_virtual_call(rdevice_info->device_idx);
        }
        if(virtual_call_c)
        {
            return AUDIOFOCUS_REQUEST_GRANTED;
        }
        if(virtual_call_r)
        {
            return AUDIOFOCUS_REQUEST_FAILED;
        }
    }
#endif

    return AUDIOFOCUS_REQUEST_GRANTED;
}

static int app_bt_audio_ringtone_stream_ext_policy(focus_device_info_t* cdevice_info, focus_device_info_t *rdevice_info)
{
    DEBUG_INFO(1, "%s start", __func__);

    if (rdevice_info->stream_type == USAGE_CALL)
    {
        return AUDIOFOCUS_REQUEST_GRANTED;
    }
    else
    {
        DEBUG_INFO(0, "Current ringtone has the highest priority, req fail!");
        return AUDIOFOCUS_REQUEST_FAILED;
    }
}

static int app_bt_audio_switch_call_focus(struct BT_DEVICE_T *device, int request_type,AUDIO_USAGE_TYPE_E stream_type,bool allow_delay)
{
    audio_focus_req_info_t request_info;
    int ret;

    memcpy((uint8_t*)&request_info.device_info.device_addr,(void*)&device->remote,sizeof(bt_bdaddr_t));
    request_info.device_info.device_idx = device->device_id;
    request_info.device_info.audio_type = AUDIO_TYPE_BT;
    request_info.device_info.focus_request_type = request_type;
    request_info.device_info.stream_type = stream_type;
    request_info.device_info.delayed_focus_allow = false;
    if((stream_type == USAGE_CALL))
    {
        request_info.focus_changed_listener = device->bt_policy.sco_focus_changed_listener;
        request_info.ext_policy = app_bt_audio_hfp_stream_ext_policy;
    }
    ret = app_audio_switch_sco_audio_focus_get(&request_info);
    return ret;
}

static void app_bt_audio_call_force_route_to_phone(struct BT_DEVICE_T *device)
{
    audio_focus_req_info_t focus_ower;
    AUDIO_USAGE_TYPE_E curr_media_usage_type = app_audio_get_curr_audio_stream_type(AUDIO_TYPE_BT,device->device_id);

    if (!app_audio_is_this_curr_play_src(AUDIO_TYPE_BT,device->device_id,curr_media_usage_type))
    {
        DEBUG_INFO(1,"audio_policy:d(%d) already is not play source",device->device_id);
        return;
    }

    DEBUG_INFO(1,"audio_policy:d(%d) route call to phone",device->device_id);
    memcpy((uint8_t*)&focus_ower.device_info.device_addr,(void*)&device->remote,sizeof(bt_bdaddr_t));
    focus_ower.device_info.device_idx = device->device_id;
    focus_ower.device_info.audio_type = AUDIO_TYPE_BT;
    if(app_audio_get_curr_audio_stream_type(AUDIO_TYPE_BT,device->device_id) == USAGE_RINGTONE)
    {
         focus_ower.device_info.stream_type = USAGE_RINGTONE;
    }
    else
    {
        focus_ower.device_info.stream_type = USAGE_CALL;
    }

    if(app_audio_hands_over_audio_focus(&focus_ower))
    {
        device->bt_policy.call_audio_focus = AUDIOFOCUS_NONE;
    }
}

static void app_bt_audio_abandon_call_focus(struct BT_DEVICE_T *device)
{
    if(app_audio_get_curr_audio_stream_type(AUDIO_TYPE_BT,device->device_id) == USAGE_RINGTONE)
    {
         app_bt_audio_abandon_audio_focus(device,USAGE_RINGTONE);
    }
    else
    {
        app_bt_audio_abandon_audio_focus(device,USAGE_CALL);
    }
}

POSSIBLY_UNUSED static void app_bt_audio_ringtone_request_focus(struct BT_DEVICE_T *device)
{
    uint8_t focus_result = 0;     /* A failed focus change request.*/
    POSSIBLY_UNUSED audio_focus_req_info_t* audio_focus = app_audio_get_curr_audio_focus();
    if (device->hf_audio_state == BT_HFP_AUDIO_CON)
    {
        DEBUG_INFO(2, "audio_policy:d%x sco already connected", device->device_id);
        return;
    }
    if (audio_focus && memcmp(&audio_focus->device_info.device_addr.address[0], &device->remote.address[0], BD_ADDR_LEN) == 0)
    {
        DEBUG_INFO(2, "audio_policy:d%x device already in playing", device->device_id);
        return;
    }
    if (device->bt_policy.ring_audio_focus == AUDIOFOCUS_GAIN)
    {
#ifdef MEDIA_PLAYER_SUPPORT
        if (audio_focus)
        {
            if (audio_focus->device_info.stream_type == USAGE_RINGTONE)
            {
                app_bt_audio_player(APP_BT_AUDIO_MEDIA_START, device->device_id, AUD_ID_BT_CALL_INCOMING_CALL);
            }
            else
            {
                if (app_bt_manager.config.allow_duck_ringtone)
                {
                    DEBUG_INFO(0,"[audio_policy] mix ringtone");
                    app_bt_audio_player(APP_BT_AUDIO_MEDIA_START, device->device_id, AUD_ID_BT_CALL_INCOMING_CALL);
                }
            }
        }
#endif
    }
    if (audio_focus && audio_focus->device_info.stream_type != USAGE_CALL)
    {
        focus_result = app_bt_audio_request_audio_focus(device, AUDIOFOCUS_GAIN_TRANSIENT, USAGE_RINGTONE, false);
    }
    else
    {
        focus_result = app_bt_audio_request_audio_focus(device, AUDIOFOCUS_GAIN_TRANSIENT_MAY_DUCK, USAGE_RINGTONE, false);
    }
#if defined(BT_BLEAUDIO_COEXIST)
    DEBUG_INFO(1,"audio_policy:let listener to handle! result:%d", focus_result);
#else
    if (focus_result == AUDIOFOCUS_REQUEST_GRANTED)
    {
        DEBUG_INFO(0,"[audio_policy] request ring focus granted!!!");
        if (app_bt_manager.config.bt_update_active_device_when_incoming_call)
        {
            app_audio_adm_ibrt_handle_action(device->device_id, RINGTONE_CHANGED, RINGTONE_START);
            app_audio_bt_update_call_state(device->device_id, false);
        }
        device->bt_policy.ring_audio_focus = AUDIOFOCUS_GAIN;
#ifdef MEDIA_PLAYER_SUPPORT
        audio_focus = app_audio_get_curr_audio_focus();
        if (audio_focus->device_info.stream_type == USAGE_RINGTONE){
            app_bt_audio_player(APP_BT_AUDIO_MEDIA_START, device->device_id, AUD_ID_BT_CALL_INCOMING_CALL);
        }
        else
        {
            if (app_bt_manager.config.allow_duck_ringtone)
            {
                DEBUG_INFO(0,"[audio_policy] mix ringtone");
                app_bt_audio_player(APP_BT_AUDIO_MEDIA_START, device->device_id, AUD_ID_BT_CALL_INCOMING_CALL);
            }
        }
#endif
    }
    else
    {
        DEBUG_INFO(0,"audio_policy:ringtone request focus fail/delay");
    }
#endif
}

void app_bt_audio_switch_streaming_sco(void)
{
    uint8_t playing_sco = app_bt_audio_get_curr_playing_sco();
    uint8_t sco_count = app_bt_audio_count_connected_sco();
    uint8_t another_call_active_device = BT_DEVICE_INVALID_ID;

    if (playing_sco == BT_DEVICE_INVALID_ID)
    {
        playing_sco = app_bt_audio_select_call_active_hfp();
    }

    if (playing_sco != BT_DEVICE_INVALID_ID)
    {
        another_call_active_device = app_bt_audio_select_another_device_to_create_sco(playing_sco);
    }

    DEBUG_INFO(0, "%s playing sco d%x sco count %d active call d%x", __func__,
        playing_sco, sco_count, another_call_active_device);

    if (playing_sco != BT_DEVICE_INVALID_ID && (sco_count > 1 ||
        another_call_active_device != BT_DEVICE_INVALID_ID))
    {
        if (ap_tws_is_connected())
        {
            ap_start_switch_sco_action();
        }
        else
        {
            app_bt_audio_switch_streaming_sco_handler();
        }
    }
}

void app_bt_audio_switch_streaming_sco_handler(void)
{
    uint8_t curr_playing_sco = app_bt_audio_get_curr_playing_sco();
    uint8_t sco_count = app_bt_audio_count_connected_sco();
    uint8_t active_call_device = BT_DEVICE_INVALID_ID;

    if (curr_playing_sco != BT_DEVICE_INVALID_ID)
    {
        if (sco_count > 1)
        {
            app_bt_audio_route_sco_path_to_phone(curr_playing_sco); // after this sco disc, it will auto play other straming sco
            return;
        }

        active_call_device = app_bt_audio_select_another_device_to_create_sco(curr_playing_sco);

        if (active_call_device == BT_DEVICE_INVALID_ID)
        {
            DEBUG_INFO(1,"%s no another active call", __func__);
            return;
        }
        if (app_bt_manager.config.call_preempt_play_mode)
        {
            app_bt_audio_route_sco_path_back_to_earbud(active_call_device, true);
        }
        else
        {
            app_bt_audio_route_sco_path_to_phone(curr_playing_sco); // after this sco disc, it will auto create sco for call active device
        }
    }
    else
    {
        uint8_t curr_active_call = app_bt_audio_select_call_active_hfp();

        if (curr_active_call == BT_DEVICE_INVALID_ID)
        {
            return;
        }

        // consider curr_active_call is current sco, route other call active sco path back
        active_call_device = app_bt_audio_select_another_device_to_create_sco(curr_active_call);
        if (active_call_device != BT_DEVICE_INVALID_ID)
        {
            app_bt_audio_route_sco_path_back_to_earbud(active_call_device, true);
        }
    }
}

static void app_bt_hf_set_curr_stream(uint8_t device_id)
{
    app_bt_manager.curr_hf_channel_id = device_id;
}

uint8_t app_bt_audio_get_curr_hfp_device(void)
{
    uint8_t device_id = app_bt_audio_get_curr_playing_sco();
    return (device_id != BT_DEVICE_INVALID_ID ? device_id : app_bt_manager.curr_hf_channel_id);
}

uint8_t app_bt_audio_get_curr_sco_device(void)
{
    uint8_t device_id = ap_media_manager_get_current_sco();
    return (device_id != BT_DEVICE_INVALID_ID ? device_id : app_bt_manager.curr_hf_channel_id);
}

static uint8_t app_bt_audio_select_hfp_call_activity_device(void)
{
    /** device priority for user action
     *      1. device has call in setup flow    ---> answer, reject, hold
     *      2. current sco playing device       ---> hungup, hold, sco path switch
     *      3. other sco connected device       ---> hungup, hold, sco path switch
     *      4. device has active/held call      ---> hungup, hold/active switch
     */
    uint8_t device_id = app_bt_audio_select_call_setup_hfp();
    if (device_id == BT_DEVICE_INVALID_ID)
    {
        device_id = app_bt_audio_get_curr_playing_sco();
        if (device_id == BT_DEVICE_INVALID_ID)
        {
            device_id = app_bt_audio_select_streaming_sco();
            if (device_id == BT_DEVICE_INVALID_ID)
            {
                device_id = app_bt_audio_select_call_active_hfp();
            }
        }
    }
    return device_id;
}

// TODO:  use common interface
uint8_t app_bt_audio_get_hfp_device_for_user_action(void)
{
    uint8_t device_id = app_bt_audio_select_hfp_call_activity_device();
    if (device_id == BT_DEVICE_INVALID_ID)
    {
        device_id = app_bt_audio_select_connected_hfp();
        if (device_id == BT_DEVICE_INVALID_ID)
        {
            device_id = BT_DEVICE_ID_1;
        }
    }
    return device_id;
}

uint8_t app_bt_audio_get_another_hfp_device_for_user_action(uint8_t curr_device_id)
{
//need considration
    return (curr_device_id == BT_DEVICE_ID_1) ? BT_DEVICE_ID_2 : BT_DEVICE_ID_1;
}

uint8_t app_bt_audio_get_low_prio_sco_device(uint8_t device_id)
{
    struct BT_DEVICE_T* curr_device = NULL;
    uint32_t stream_prio = app_bt_get_device(device_id)->bt_policy.sco_audio_prio;
    uint8_t low_device_id = BT_DEVICE_INVALID_ID;

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        if(i== device_id)
        {
            continue;
        }
        curr_device = app_bt_get_device(i);
        if (curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
        {
            if(curr_device->bt_policy.sco_audio_prio < stream_prio)
            {
                stream_prio = curr_device->bt_policy.sco_audio_prio;
                low_device_id = i;
            }
        }
    }
    DEBUG_INFO(3,"(d%x)%s,sco_prio:%d", low_device_id, __func__, stream_prio);
    return low_device_id;
}

#define SCO_PLAY_BLOCKED_BY_SYNC_CODEC 0x01
#define SCO_PLAY_BLOCKED_BY_ACTIVE_LINK 0x02

static void app_bt_audio_start_sco_playing(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    const bt_ble_active_link_info_t *curr_info = app_audio_policy_get_bt_ble_active_link_info();
    uint16_t curr_scohandle = btif_sco_get_handle_by_addr(&curr_device->remote);

    DEBUG_INFO(3,"(d%x)%s,hf_audio_state:%d", device_id, __func__, curr_device->hf_audio_state);

    if (curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON ||
        curr_scohandle == 0 || curr_scohandle == BT_INVALID_CONN_HANDLE)
    {
        DEBUG_ERROR(0, "(d%d)audio_policy: invalid sco conn 0x%x", device_id, curr_scohandle);
        return;
    }

    if (bt_drv_is_support_set_bt_ble_active_link_switch() &&
        (curr_info->link_handle != curr_scohandle || curr_info->traffic_mode != ESCO_MODE))
    {
        DEBUG_WARNING(0, "(d%d)audio_policy: wait set active link esco mode, handle 0x%x", device_id, curr_scohandle);
        app_audio_policy_set_bt_ble_active_link(ESCO_MODE, curr_scohandle);
        curr_device->bt_policy.this_sco_wait_to_play |= SCO_PLAY_BLOCKED_BY_ACTIVE_LINK;
        return;
    }

    if (btif_hf_is_sco_wait_codec_sync(curr_device->hf_channel) && bts_ibrt_if_is_ibrt_link_connected(&curr_device->remote))
    {
        DEBUG_WARNING(0, "(d%d)audio_policy: wait codec sync", device_id);
        curr_device->bt_policy.this_sco_wait_to_play |= SCO_PLAY_BLOCKED_BY_SYNC_CODEC;
        return;
    }

    app_bt_hf_set_curr_stream(device_id);

#ifndef AUDIO_PROMPT_USE_DAC2ORDAC3_ENABLED
    for (int i = 0; i < BT_DEVICE_NUM; i += 1) // stop media if any
    {
        if (ap_media_manager_is_device_media_active(i))
        {
            app_bt_audio_player(APP_BT_AUDIO_MEDIA_STOP, i, 0);
        }
    }
#endif

    if (app_bt_manager.curr_playing_sco_id != device_id)
    {
        app_bt_manager.curr_playing_sco_id = device_id;
        //reject sniff req from remote dev
        bt_drv_reg_op_set_ibrt_reject_sniff_req(true);
        app_audio_adm_ibrt_handle_action(device_id,HFP_STREAMING_CHANGED,STRAEMING_START);
        app_audio_bt_update_call_state(device_id,false);
        app_bt_audio_player(APP_BT_AUDIO_SCO_START, device_id, 0);
    }
}

void app_bt_audio_peer_sco_codec_received(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    DEBUG_INFO(0, "(d%d)peer_sco_codec_received: %d %d", device_id, curr_device->bt_policy.this_sco_wait_to_play, curr_device->hf_audio_state);

    if (curr_device->bt_policy.this_sco_wait_to_play & (uint8_t)SCO_PLAY_BLOCKED_BY_SYNC_CODEC)
    {
        curr_device->bt_policy.this_sco_wait_to_play &= ~(uint8_t)SCO_PLAY_BLOCKED_BY_SYNC_CODEC;

        if (!curr_device->bt_policy.this_sco_wait_to_play)
        {
            if (curr_device->bt_policy.call_audio_focus != AUDIOFOCUS_GAIN)
            {
                DEBUG_WARNING(0, "(d%d)sco wait to play, but not audio_focus!", device_id);
                return;
            }

            app_bt_audio_start_sco_playing(device_id);
        }
        else
        {
            DEBUG_WARNING(0, "(d%d)sco play still blocked %d", device_id, curr_device->bt_policy.this_sco_wait_to_play);
        }
    }
}

void app_bt_audio_restart_sco_player(uint8_t device_id)
{
    app_bt_audio_stop_sco_playing(device_id);
    app_bt_audio_start_sco_playing(device_id);
}

void app_bt_audio_set_bt_ble_active_link_completed(uint8_t status)
{
    struct BT_DEVICE_T *curr_device = NULL;
    uint16_t curr_scohandle = BT_INVALID_CONN_HANDLE;
    const bt_ble_active_link_info_t *curr_info = app_audio_policy_get_bt_ble_active_link_info();

    DEBUG_INFO(0,"set_active_link_complete %x, %d", curr_info->link_handle, curr_info->traffic_mode);

    for (int i = 0; i < BT_DEVICE_NUM; ++i)
    {
        curr_device = app_bt_get_device(i);
        curr_scohandle = btif_sco_get_handle_by_addr(&curr_device->remote);

        if (curr_device->bt_policy.this_sco_wait_to_play & (uint8_t)SCO_PLAY_BLOCKED_BY_ACTIVE_LINK)
        {
            curr_device->bt_policy.this_sco_wait_to_play &= ~(uint8_t)SCO_PLAY_BLOCKED_BY_ACTIVE_LINK;

            if (!curr_device->bt_policy.this_sco_wait_to_play)
            {
                if (curr_info->link_handle != curr_scohandle || curr_info->traffic_mode != ESCO_MODE)
                {
                    DEBUG_WARNING(0, "(d%d)sco wait to play, but not active_link!", i);
                    continue;
                }

                if (curr_device->bt_policy.call_audio_focus != AUDIOFOCUS_GAIN)
                {
                    DEBUG_WARNING(0, "(d%d)sco wait to play, but not audio_focus!", i);
                    continue;
                }

                app_bt_audio_start_sco_playing(i);
                return;
            }
            else
            {
                DEBUG_WARNING(0, "(d%d)sco play still blocked %d", i, curr_device->bt_policy.this_sco_wait_to_play);
            }
        }
    }
}

void app_bt_audio_stop_sco_playing(uint8_t device_id)
{
    if (app_bt_manager.curr_playing_sco_id == device_id)
    {
        app_bt_manager.curr_playing_sco_id = BT_DEVICE_INVALID_ID;
        bt_drv_reg_op_set_ibrt_reject_sniff_req(false);
        app_audio_adm_ibrt_handle_action(device_id,HFP_STREAMING_CHANGED,STRAEMING_STOP);
        app_audio_bt_update_call_state(device_id,false);
        app_bt_audio_player(APP_BT_AUDIO_SCO_STOP, device_id, 0);
    }
}

static uint8_t app_bt_audio_create_sco_for_another_call_active_device(uint8_t device_id)
{
    uint8_t device_with_active_call = BT_DEVICE_INVALID_ID;

    device_with_active_call = app_bt_audio_select_another_device_to_create_sco(device_id);

    if (device_with_active_call != BT_DEVICE_INVALID_ID)
    {
        if (app_bt_audio_route_sco_path_back_to_earbud(device_with_active_call, true))
        {
            DEBUG_INFO(2, "(d%x) %s create sco for waiting active call", device_with_active_call, __func__);
            return device_with_active_call;
        }
    }

    return BT_DEVICE_INVALID_ID;
}

#define CHECK_HF_PAUSE_A2DP_TIME                      (2000)
void app_bt_audio_check_hf_pause_a2dp_timer_handler(void const *param)
{
    struct BT_DEVICE_T* curr_device = (struct BT_DEVICE_T *)param;
    audio_focus_req_info_t* top_focus_info = NULL;
    top_focus_info = app_audio_focus_ctrl_stack_top();
    if (curr_device == NULL || curr_device->acl_is_connected == false)
    {
        DEBUG_INFO(0, "check_hf_pause_a2dp_timer_handler acl_dis ");
        return;
    }

    if (top_focus_info == NULL)
    {
        DEBUG_INFO(0, "check_hf_pause_a2dp_timer_handler top_focus_info NULL");
        return;
    }

    bool is_curr_dev_usage_call_on_top = false;
    if ((top_focus_info->device_info.audio_type  == AUDIO_TYPE_BT) &&
        (top_focus_info->device_info.stream_type == USAGE_CALL || top_focus_info->device_info.stream_type == USAGE_RINGTONE))
    {
        is_curr_dev_usage_call_on_top = true;
    }

    if (is_curr_dev_usage_call_on_top == true)
    {
        DEBUG_INFO(0, "HF pause its own A2DP, dont aband a2dp focus");
    }
    else
    {
        DEBUG_INFO(0, "User pause A2DP, aband a2dp focus");
        app_bt_audio_delay_abandon_focus(curr_device->device_id);
    }
}

static bool app_bt_audio_accept_new_call_active_sco(uint8_t device_id)
{
    // another device is sco connected, and current device is call active, it can accept current sco and disc other sco now
    uint8_t another_streaming_sco = app_bt_audio_select_another_streaming_sco(device_id);
    if (another_streaming_sco != BT_DEVICE_INVALID_ID)
    {
        app_bt_audio_route_sco_path_to_phone(another_streaming_sco); // after this sco disc, it will auto create sco for call active device
        app_bt_audio_wait_this_sco_become_connected(device_id, true);
        return true;
    }
    else
    {
        return false;
    }
}

void app_bt_audio_new_sco_is_rejected_by_controller(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if ((!app_bt_manager.config.call_preempt_play_mode) ||
        (app_bt_manager.config.second_sco_handle_mode != IBRT_ACCEPT_SECOND_SCO_DISC_FIRST_SCO))
    {
        return;
    }

    if (!curr_device || curr_device->hfchan_call != BT_HFP_CALL_ACTIVE)
    {
        return;
    }

    DEBUG_INFO(4, "(d%x) sco rejected by controller: config %d%d sco_connect_times %d",
        device_id,
        app_bt_manager.config.call_preempt_play_mode,
        app_bt_manager.config.second_sco_handle_mode,
        g_app_bt_audio_sco_connect_times_count);

    if (app_bt_manager.config.call_preempt_play_mode && app_bt_manager.config.second_sco_handle_mode)
    {
        if (app_bt_audio_select_another_streaming_sco(device_id) == BT_DEVICE_INVALID_ID)
        {
            return;
        }
        if (!ap_is_profile_exchanged(&curr_device->remote))
        {
            return; // dont accept new sco before profile exchanged
        }
        if (g_app_bt_audio_sco_connect_times_count != 0)
        {
            return;
        }
        app_bt_audio_accept_new_call_active_sco(device_id);
    }
}

static void app_bt_audio_sco_request_to_play(struct BT_DEVICE_T *device)
{
    int req_focus_result = AUDIOFOCUS_REQUEST_FAILED;
    req_focus_result = app_bt_audio_request_audio_focus(device, AUDIOFOCUS_GAIN_TRANSIENT,USAGE_CALL,true);
#if defined(BT_BLEAUDIO_COEXIST)
    DEBUG_INFO(1,"audio_policy:let listener to handle! result:%d", req_focus_result);
#else
    if(req_focus_result == AUDIOFOCUS_REQUEST_GRANTED)
    {
        app_bt_audio_start_sco_playing(device->device_id);
        device->bt_policy.call_audio_focus = AUDIOFOCUS_GAIN;
    }
    else
    {
        app_bt_audio_select_hfp_behavior_handler(device->device_id);
        device->bt_policy.call_audio_focus = AUDIOFOCUS_LOSS_TRANSIENT;
    }
#endif
}

static void app_bt_audio_self_ring_tone_play_timer_handler(void const *param)
{
    struct BT_DEVICE_T* curr_device = (struct BT_DEVICE_T *)param;
    if(curr_device == NULL)
    {
        return;
    }
    if(ringtone_cnt[curr_device->device_id] >= BT_AUDIO_RINGTONE_MAX_CNT)
    {
        ringtone_cnt[curr_device->device_id] = 0;
        curr_device->bt_policy.ring_focus_changed_listener(curr_device->device_id, USAGE_RINGTONE, AUDIOFOCUS_LOSS);
        curr_device->bt_policy.ignore_ring_and_play_tone_self = false;
        DEBUG_INFO(1,"[d%x]Self ringtone clear timeout!", curr_device->device_id);
        return;
    }
    if(curr_device->bt_policy.ignore_ring_and_play_tone_self)
    {
        DEBUG_INFO(0,"app_bt_audio_self_ring_tone_play");
        ringtone_cnt[curr_device->device_id] = ringtone_cnt[curr_device->device_id] + 1;
        app_bt_audio_ringtone_request_focus(curr_device);
        osTimerStop(curr_device->bt_policy.self_ring_tone_play_timer);
        osTimerStart(curr_device->bt_policy.self_ring_tone_play_timer, APP_BT_AUDIO_RINGTONE_MS);
    }
}

static void app_bt_audio_stop_self_ring_tone_play(void* device, bool stop_all)
{
    struct BT_DEVICE_T *other_device = NULL;
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T*)device;
    ringtone_cnt[curr_device->device_id] = 0;
    DEBUG_INFO(2,"[audio_policy] d%x tigger stop ring %d", curr_device->device_id, curr_device->bt_policy.ignore_ring_and_play_tone_self);
    if(curr_device->bt_policy.ignore_ring_and_play_tone_self)
    {
        curr_device->bt_policy.ignore_ring_and_play_tone_self =false;
        osTimerStop(curr_device->bt_policy.self_ring_tone_play_timer);
        app_audio_adm_ibrt_handle_action(curr_device->device_id, RINGTONE_CHANGED, RINGTONE_STOP);
        app_bt_audio_player(APP_BT_AUDIO_MEDIA_STOP, curr_device->device_id, 0);
    }
    if(stop_all)
    {
        for (int i = 0; i < BT_DEVICE_NUM; ++i)
        {
            if (i == curr_device->device_id)
            {
                continue;
            }
            other_device = app_bt_get_device(i);
            if (other_device->bt_policy.ignore_ring_and_play_tone_self)
            {
                other_device->bt_policy.ignore_ring_and_play_tone_self =false;
                osTimerStop(other_device->bt_policy.self_ring_tone_play_timer);
                app_audio_adm_ibrt_handle_action(curr_device->device_id, RINGTONE_CHANGED, RINGTONE_STOP);
                app_bt_audio_player(APP_BT_AUDIO_MEDIA_STOP, i, 0);
            }
        }
    }
}

static void app_bt_audio_self_ring_tone_play_check(struct BT_DEVICE_T *curr_device)
{
    if(curr_device && curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON && curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN)
    {
        curr_device->bt_policy.ignore_ring_and_play_tone_self = true;
        app_bt_audio_self_ring_tone_play_timer_handler(curr_device);
    }
}

bool app_bt_audio_device_is_hfp_idle_state(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON && curr_device->hfchan_call == BT_HFP_CALL_NONE
       && curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_NONE && curr_device->hf_callheld == BT_HFP_CALL_HELD_NONE){
        return true;
    }
    return false;
}

static void app_bt_audio_hfp_get_clcc_timeout_handler(void const *param)
{
    struct BT_DEVICE_T *curr_device = (struct BT_DEVICE_T*)param;
    uint8_t sco_conn_state = btif_get_sco_conn_status((const struct bdaddr_t *)&curr_device->remote);
    curr_device->waiting_sco_accept = (sco_conn_state == BTIF_SCO_STATE_INCOMING_REQ);
    if(curr_device && curr_device->waiting_sco_accept)
    {
        if(!app_bt_audio_count_connected_sco())
        {
            DEBUG_INFO(1,"d%x get clcc timeout accept sco", curr_device->device_id);
            bes_bt_sco_response(curr_device->device_id, 1);
        }
        else
        {
            app_bt_audio_sco_request_to_play(curr_device);
            DEBUG_INFO(2,"d%x clcc_timeout_focus_gain:%d", curr_device->device_id, curr_device->bt_policy.call_audio_focus);
            if (curr_device->bt_policy.call_audio_focus == AUDIOFOCUS_GAIN)
            {
                app_bt_audio_wait_this_sco_become_connected(curr_device->device_id, true);
            }
            else
            {
                bes_bt_sco_response(curr_device->device_id, 0);
            }
        }
    }
}

static int app_bt_handle_second_sco_request(uint8_t device_id)
{
    BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    bool is_pc = app_bt_audio_judge_is_pc_by_device_id(device_id);
#if IBRT
    uint8_t curr_sco_device_id = app_bt_audio_get_curr_playing_sco();
    struct BT_DEVICE_T *curr_sco_device = app_bt_get_device(curr_sco_device_id);
    //current focus has been SCO link
    if (curr_sco_device != NULL)
    {
        if (bts_bt_sink_conn_get_ibrt_role(&curr_sco_device->remote) == BT_IBRT_SLAVE)
        {
            DEBUG_INFO(0,"audio_policy:reject sco when current play sco is ibrt slave!");
            return APP_BT_SCO_REJECT_REQUEST;
        }
    }
#endif

    if (app_bt_manager.config.call_preempt_play_mode)
    {
       if (curr_device->hfchan_call != BT_HFP_CALL_ACTIVE &&
           curr_device->hfchan_callSetup != BT_HFP_CALL_SETUP_OUT &&
           curr_device->hfchan_callSetup != BT_HFP_CALL_SETUP_ALERT)
       {
            if (app_bt_manager.config.resume_pc_sco_by_dis_then_conn_hfp && is_pc == true)
            {
                curr_device->bt_policy.is_need_recon_hfp_after_hfp_dis = true;
            }
           if(app_bt_manager.config.pc_second_sco_discon_acl &&
              app_bt_device_is_computer(device_id))
           {
                memcpy((uint8_t*)&pc_addr.address[0],(uint8_t*)&curr_device->remote.address[0], sizeof(bt_bdaddr_t));
                ap_disconnect_acl(&curr_device->remote);
                DEBUG_INFO(0,"audio_pc_policy[1]:disconnect pc when sco exist!");
           }
           return APP_BT_SCO_REJECT_REQUEST; // reject new sco before call active, let user to choice answer the new call or not
       }
       else
       {
           osTimerStop(curr_device->bt_policy.clcc_timer);
           app_hf_send_current_call_at_command(curr_device->hf_channel);
           osTimerStart(curr_device->bt_policy.clcc_timer, APP_BT_HFP_GET_CLCC_TIMEOUT);
           return APP_BT_SCO_LET_UPPER_LAYER_HANDLE;
       }
    }
    else
    {
        return APP_BT_SCO_REJECT_REQUEST; // older sco is not interrupted, reject new sco
    }
}

static int app_bt_audio_handle_sco_req(uint8_t device_id)
{
    POSSIBLY_UNUSED BT_DEVICE_T *curr_device = app_bt_get_device(device_id);;
    if(ap_is_role_switch_on())
    {
        DEBUG_INFO(0,"audio_policy:reject sco when rs on!");
        return APP_BT_SCO_REJECT_REQUEST;
    }
    uint8_t sco_request_id = 0xff;
    sco_request_id = app_bt_get_remote_sync_id_by_bdaddr(&curr_device->remote);
    if(app_bt_manager.config.host_reject_unexcept_sco_packet)
    {
        uint8_t sco_type = bt_drv_reg_op_get_sco_type(sco_request_id);
        if (sco_type == APP_BT_AUDIO_SCO_PACKET_HV3 || sco_type == APP_BT_AUDIO_SCO_PACKET_EV3)
        {
            /* If it is a PTS test device (device name starts with PTS),
               do not reject the HV3/EV3 SCO request */
            bool is_pts_device = false;
            btif_device_record_t record;
            if (app_bt_find_record_device(&curr_device->remote, &record))
            {
                if (strncmp(record.remote_dev_name, "PTS", 3) == 0)
                {
                    is_pts_device = true;
                    DEBUG_INFO(0,"###host: pts device, sco do not reject");
                }
            }
            if (!is_pts_device)
            {
                DEBUG_INFO(0,"###host reject hv3 or ev3=%d packet sco", sco_type);
                return APP_BT_SCO_REJECT_REQUEST;
            }
        }
    }
#ifdef SASS_ENABLED
    if(app_bt_hf_get_reject_dev() == device_id)
    {
        return APP_BT_SCO_REJECT_REQUEST;
    }
#endif
    if (!app_bt_audio_count_connected_sco())
    {
        if (app_bt_audio_count_request_accepting_sco() >= 1)
        {
             goto handle_2nd_sco_request;
        }
        return APP_BT_SCO_ACCEPT_REQUEST;
    }
#ifdef BLE_AUDIO_CENTRAL_APP_ENABLED
        if(app_audio_get_curr_audio_focus_type() == USAGE_FLEXIBLE)
        {
            DEBUG_INFO(1, "d%x dongle dev handle sco_request!", device_id);
            app_bt_audio_sco_request_to_play(curr_device);
            app_bt_audio_wait_this_sco_become_connected(device_id, true);
            return APP_BT_SCO_LET_UPPER_LAYER_HANDLE;
        }
#endif
handle_2nd_sco_request:
    return app_bt_handle_second_sco_request(device_id);
}

static void app_bt_audio_handle_sco_connected_event(uint8_t device_id)
{
    BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    DEBUG_INFO(1,"d%x audio_handle_evt: sco connect", device_id);
    if(app_bt_audio_count_connected_sco() > 1)
    {
        /**
         * When directly create SCO(01 28 04) to device 0(such as remote not support codec negotiation),
         * another device 1 to connect SCO too, and faster than device 0, maybe two SCO exist simultaneously.
         */
        if (app_bt_manager.config.second_sco_bg_action == IBRT_ACTION_ROUTE_SCO_TO_PHONE)
        {
            DEBUG_INFO(1,"d%x not support second sco, disconnect it!", device_id);
            app_bt_audio_route_sco_path_to_phone(device_id);
            return;
        }
        ap_sco_player_switch_trigger_init(app_bt_audio_check_switch_mute_streaming_sco);
    }

    if (app_bt_manager.device_routed_sco_to_phone == device_id)
    {
        app_bt_manager.device_routed_sco_to_phone = BT_DEVICE_INVALID_ID;
    }
    if (app_bt_manager.device_routing_sco_back == device_id)
    {
        app_bt_manager.device_routing_sco_back = BT_DEVICE_INVALID_ID;
    }
    if(app_bt_manager.wait_sco_connected_device_id == device_id)
    {
        app_bt_manager.wait_sco_connected_device_id = BT_DEVICE_INVALID_ID;
    }
    if (curr_device->disc_sco_when_it_connected)
    {
        DEBUG_INFO(0, "(d%x) sco connected and disc_sco_when_it_connected", device_id);
        app_bt_audio_route_sco_path_to_phone(device_id);
    }

    curr_device->disc_sco_when_it_connected = false;
    if(app_bt_manager.curr_playing_sco_id != BT_DEVICE_INVALID_ID &&
       curr_device->bt_policy.ignore_ring_and_play_tone_self &&
       curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN){
        DEBUG_INFO(0,"dont request sco focus when incoming_incoming");
        return;
    }
    if(app_bt_audio_count_connected_hfp() < 1){
        app_bt_audio_sco_request_to_play(curr_device);
    }else{
        if(app_bt_audio_get_curr_playing_sco() != BT_DEVICE_INVALID_ID){
            if(curr_device->hfchan_call == BT_HFP_CALL_NONE &&
               curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_NONE){
                DEBUG_INFO(0,"dont allow request focus when call not invalid");
                return;
            }
            app_bt_audio_sco_request_to_play(curr_device);
        }else{
            app_bt_audio_sco_request_to_play(curr_device);
        }
    }
}

void app_bt_audio_handle_hfp_callsetup_event(uint8_t device_id)
{
    BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    DEBUG_INFO(2,"d%x audio_handle_evt:hfp_callsetup: %d", device_id, curr_device->hfchan_callSetup);
    if (!app_bt_is_hfp_connected(device_id))
    {
        return;
    }
    if (curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN)
    {
        sco_preempted_time[device_id].time_valid = false;
        sco_preempted_time[device_id].time_of_sco_preempted = 0;
#ifdef BT_USB_AUDIO_DUAL_MODE
        if(!btusb_is_bt_mode())
        {
            DEBUG_INFO(0,"audio_policy:btusb_usbaudio_close doing.");
            btusb_usbaudio_close();
        }
#endif
#if !defined(FPGA) && defined(MEDIA_PLAYER_SUPPORT)
        audio_focus_req_info_t *curr_focus = app_audio_get_curr_audio_focus();
        if(curr_focus)
        {
            if(curr_focus->device_info.stream_type == USAGE_CALL && curr_focus->device_info.device_idx != device_id)
            {
                ringtone_cnt[device_id] = 0;
                app_bt_audio_self_ring_tone_play_check(curr_device);
            }
            else if(btif_hf_is_inbandring_enabled(curr_device->hf_channel) == false)
            {
                /*A play music,A incoming call but A2DP suspend slowly*/
                ringtone_cnt[device_id] = 0;
                app_bt_audio_self_ring_tone_play_check(curr_device);
            }
        }
        else
        {
            if(!btif_hf_is_inbandring_enabled(curr_device->hf_channel))
            {
                ringtone_cnt[device_id] = 0;
                app_bt_audio_self_ring_tone_play_check(curr_device);
                DEBUG_INFO(0,"audio_policy:start outbandring normally");
            }
            else
            {
                DEBUG_INFO(0,"audio_policy:waiting sco connected");
            }
        }
#endif
    }
    else if (curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_NONE)
    {
        curr_device->bt_policy.ring_audio_focus = AUDIOFOCUS_NONE;
        if (curr_device->hfchan_call == BT_HFP_CALL_ACTIVE)
        {
            // call is answered,frist call active,then callsetup none
            app_bt_audio_stop_self_ring_tone_play(curr_device, false);
            DEBUG_INFO(1,"audio_policy:(d%x) !!!HF_EVENT_CALLSETUP_IND ANSWERCALL\n", device_id);
        }
        else
        {
            // call is refused,call is none,now callsetup none
            btif_hf_set_virtual_call_disable(curr_device->hf_channel);
            app_bt_audio_stop_self_ring_tone_play(curr_device,false);
            DEBUG_INFO(1,"audio_policy:(d%x) !!!HF_EVENT_CALLSETUP_IND REFUSECALL\n", device_id);
            if(curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON)
            {
                app_bt_audio_abandon_call_focus(curr_device);
            }
        }
    }
#ifdef BT_BLEAUDIO_COEXIST
    if(curr_device->hfchan_callSetup != BT_HFP_CALL_SETUP_NONE && curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
    {
        app_bt_audio_sco_request_to_play(curr_device);
    }
#endif
}

void app_bt_audio_handle_hfp_call_event(uint8_t device_id)
{
    BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    DEBUG_INFO(2,"d%x audio_handle_evt:hfp_call:%d", device_id, curr_device->hfchan_call);
    if (!app_bt_is_hfp_connected(device_id))
    {
        return;
    }

    if(curr_device->hfchan_call == BT_HFP_CALL_ACTIVE)
    {
        if(app_audio_get_curr_audio_stream_type(AUDIO_TYPE_BT,curr_device->device_id) == USAGE_RINGTONE){
            app_bt_audio_stop_self_ring_tone_play(curr_device, true);
            DEBUG_INFO(1, "audio_policy:(d%x) ANSWERCALL, stop no in-band ring\n", device_id);
        }
        if (curr_device->hf_audio_state) {
            curr_device->bt_policy.hfp_call_active_time = hal_sys_timer_get();
            app_bt_audio_sco_request_to_play(curr_device);
        }
        if(app_bt_manager.config.call_preempt_play_mode && curr_device->hf_audio_state == BT_HFP_AUDIO_DISCON &&
           app_bt_manager.config.create_sco_for_call_active_device && btif_hf_is_inbandring_enabled(curr_device->hf_channel)){
            //codec negotiation to avoid LMP collision
            if(btif_hfp_remote_support_codec_negotiation(curr_device->hf_channel))
            {
                app_bt_audio_route_sco_path_back_to_earbud(device_id, true);
            }
            else
            {
                app_bt_audio_wait_this_sco_become_connected(device_id, true);
            }
        }
    }
    else if(app_bt_audio_device_is_hfp_idle_state(device_id))
    {
        DEBUG_INFO(1,"audio_policy:(d%x) !!!HF_EVENT_CALL_IND HANGUPCALL\n", device_id);
        /* sco disconnected doesn't means call is not end */
        app_bt_audio_abandon_call_focus(curr_device);
        app_audio_bt_update_call_state(device_id,false);
    }
}

#define PHONE_AUTO_DISC_SCO_AFTER_CALL_ACTIVE_TIME_DIFF 1000
void app_bt_audio_handle_sco_disconnect_event(uint8_t device_id)
{
    BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    DEBUG_INFO(2, "(d%x) sco disconnected wait connect sco d%x", device_id, app_bt_manager.wait_sco_connected_device_id);
    curr_device->disc_sco_when_it_connected = false;
    osTimerStop(curr_device->bt_policy.clcc_timer);
    if(app_bt_audio_count_connected_sco() < 2)
    {
        ap_sco_player_switch_trigger_deinit();
    }
    if (app_bt_manager.wait_sco_connected_device_id != BT_DEVICE_INVALID_ID && app_bt_manager.wait_sco_connected_device_id != device_id)
    {
        bes_bt_sco_response(app_bt_manager.wait_sco_connected_device_id, 1);
    }
    app_bt_audio_stop_sco_playing(device_id);
    if(curr_device->bt_policy.call_audio_focus == AUDIOFOCUS_GAIN)
    {
        app_bt_audio_abandon_call_focus(curr_device);
        DEBUG_INFO(0,"route sco by phone abandon it!");
    }
    else if(!app_bt_audio_device_is_hfp_idle_state(device_id) &&
             app_audio_focus_ctrl_stack_length() >= 2)
    {
        app_bt_audio_call_force_route_to_phone(curr_device);
    }
    else
    {
        // such as wechat ...
        if(app_bt_audio_device_is_hfp_idle_state(device_id) &&
           (app_audio_get_curr_audio_stream_type(AUDIO_TYPE_BT,curr_device->device_id) == USAGE_CALL ||
            app_audio_get_curr_audio_stream_type(AUDIO_TYPE_BT,curr_device->device_id) == USAGE_RINGTONE))
        {
            DEBUG_INFO(3,"audio_policy:d(%d) call status = %d,setup = %d,stack len = %d",
            curr_device->device_id,curr_device->hfchan_call,curr_device->hfchan_callSetup,app_audio_focus_ctrl_stack_length());
            app_bt_audio_abandon_call_focus(curr_device);
        }
    }

    if (app_bt_manager.config.reconn_sco_if_fast_disc_after_call_active_for_iphone_auto_mode &&
        curr_device->hfchan_call && !app_bt_audio_count_connected_sco() && !app_bt_audio_count_request_waiting_sco()) {
        uint32_t diff_time = TICKS_TO_MS(hal_sys_timer_get() - curr_device->bt_policy.hfp_call_active_time);
        DEBUG_INFO(0, "(d%x) sco disconnected with time diff %dms", device_id, diff_time);
        if (diff_time < PHONE_AUTO_DISC_SCO_AFTER_CALL_ACTIVE_TIME_DIFF) {
            app_bt_audio_route_sco_path_back_to_earbud(device_id, true);
        }
    }
}

/**
 * Maybe more than one device need delay abandon focus.
 */
static bt_bdaddr_t abandon_device_addr[BT_DEVICE_NUM] = {0};
static osMutexId abandon_device_mutex_id = NULL;
osMutexDef(abandon_device_mutex);
bool app_bt_audio_operate_abandon_device_addr(bool push, bt_bdaddr_t *addr)
{
    static uint8_t head_index = 0;
    static uint8_t tail_index = 0;
    static bool full = false;

    if (!addr)
    {
        return false;
    }

    if (abandon_device_mutex_id == NULL)
    {
        abandon_device_mutex_id = osMutexCreate((osMutex(abandon_device_mutex)));
    }
    osMutexWait(abandon_device_mutex_id, osWaitForever);

    if (push)
    {
        if (full)
        {
            DEBUG_INFO(0, "audio_policy:operate_abandon full!");
            osMutexRelease(abandon_device_mutex_id);
            return false;
        }

        memcpy(&abandon_device_addr[tail_index], addr, sizeof(bt_bdaddr_t));
        tail_index = (tail_index + 1) % BT_DEVICE_NUM;
        full = (head_index == tail_index);
    }
    else
    {
        if (!full && (head_index == tail_index))
        {
            DEBUG_INFO(0, "audio_policy:operate_abandon null!");
            osMutexRelease(abandon_device_mutex_id);
            return false;
        }

        memcpy(addr, &abandon_device_addr[head_index], sizeof(bt_bdaddr_t));
        head_index = (head_index + 1) % BT_DEVICE_NUM;
        full = false;
    }

    osMutexRelease(abandon_device_mutex_id);

    DEBUG_INFO(0, "audio_policy:operate_abandon push:%d, head_index:%d, tail_index:%d, full:%d", push, head_index, tail_index, full);
    DEBUG_INFO(0, "operate_abandon addr:%02x:%02x:*:*:*:%02x", addr->address[0], addr->address[1], addr->address[5]);
    return true;
}

void app_bt_audio_delay_abandon_focus_clear()
{
    bt_bdaddr_t addr;
    struct BT_DEVICE_T *curr_device = NULL;

    DEBUG_INFO(0, "%s", __func__);

    for (uint8_t i = 0; i < BT_DEVICE_NUM; i++)
    {
        app_bt_audio_operate_abandon_device_addr(false, &addr);
    }

    for (uint8_t i = 0; i < BT_DEVICE_NUM; i++)
    {
        curr_device = app_bt_get_device(i);
        if (curr_device && curr_device->bt_policy.delay_abandon_focus == true)
        {
            curr_device->bt_policy.delay_abandon_focus = false;
            app_bt_audio_abandon_audio_focus(curr_device, USAGE_MEDIA);
        }
    }
}

void app_bt_audio_delay_abandon_focus(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    uint8_t btRole = bts_tws_if_get_tws_link_bt_role();

    DEBUG_INFO(0, "%s %d", __func__, btRole);

    if (BTIF_BCR_MASTER  == btRole)
    {
        if (!app_bt_audio_operate_abandon_device_addr(true, &curr_device->remote))
        {
            DEBUG_INFO(0, "audio_policy:push abandon_device_addr fail!!!");
            return;
        }
        app_bt_sync_enable(APP_BT_SYNC_OP_ABANDON_DELAY, sizeof(bt_bdaddr_t), (uint8_t *)&curr_device->remote, APP_BT_SYNC_POLICY_DEFAULT);
    }

    if ((!bts_tws_channel_is_connected() || btRole != BTIF_BCR_MASTER ) && curr_device->bt_policy.delay_abandon_focus == true)
    {
        app_bt_audio_abandon_audio_focus(curr_device, USAGE_MEDIA);
        curr_device->bt_policy.delay_abandon_focus = false;
    }
}

void app_bt_audio_delay_abandon_focus_handler(void)
{
    bt_bdaddr_t addr = {0};
    uint8_t device_id = BT_DEVICE_INVALID_ID;
    struct BT_DEVICE_T *curr_device = NULL;

    if (!app_bt_audio_operate_abandon_device_addr(false, &addr))
    {
        DEBUG_INFO(0, "audio_policy:pop abandon_device_addr fail!!!");
        return;
    }

    device_id = app_bt_get_connected_device_id_byaddr(&addr);
    curr_device = app_bt_get_device(device_id);
    if (curr_device == NULL)
    {
        return;
    }
    DEBUG_INFO(0, "%s d%d, %d", __func__, curr_device->device_id, curr_device->bt_policy.delay_abandon_focus);
    if (curr_device->bt_policy.delay_abandon_focus == true)
    {
        app_bt_audio_abandon_audio_focus(curr_device, USAGE_MEDIA);
        curr_device->bt_policy.delay_abandon_focus = false;
    }
}

APP_BT_SYNC_COMMAND_TO_ADD(APP_BT_SYNC_OP_ABANDON_DELAY, app_bt_audio_delay_abandon_focus_handler, NULL);

static void app_bt_request_switch_sco_background(struct BT_DEVICE_T *device)
{
    int req_focus_ret = AUDIOFOCUS_REQUEST_FAILED;
    if(device->bt_policy.a2dp_audio_focus != AUDIOFOCUS_GAIN && app_audio_get_curr_audio_focus_type() == USAGE_CALL)
    {
        req_focus_ret = app_bt_audio_switch_call_focus(device,AUDIOFOCUS_GAIN_TRANSIENT,USAGE_CALL,true);
    }
    if(req_focus_ret == AUDIOFOCUS_REQUEST_GRANTED)
    {
        //app_bt_audio_start_sco_playing(device->device_id); //wait switch complete event to start play
        app_bt_send_hold_command_to_phone(device->device_id, true);
    }
}

uint32_t app_bt_audio_trigger_switch_mute_streaming_sco(uint32_t btclk)
{
    uint8_t curr_playing_sco = app_bt_audio_get_curr_playing_sco();
    uint8_t selected_streaming_sco = BT_DEVICE_INVALID_ID;
    struct BT_DEVICE_T *curr_device = NULL;
    uint32_t curr_btclk = 0;
    uint32_t trigger_btclk = 0;

    if (app_bt_manager.trigger_sco_device_id != BT_DEVICE_INVALID_ID)
    {
        DEBUG_INFO(2,"%s already has a sco switch trigger %x", __func__, app_bt_manager.a2dp_switch_trigger_device);
        return 0;
    }

    if (curr_playing_sco == BT_DEVICE_INVALID_ID)
    {
        DEBUG_INFO(1,"%s no playing sco", __func__);
        return 0;
    }

    selected_streaming_sco = app_bt_audio_select_another_streaming_sco(curr_playing_sco);
    if (selected_streaming_sco == BT_DEVICE_INVALID_ID)
    {
        DEBUG_INFO(1,"%s no other streaming sco", __func__);
        return 0;
    }

    curr_device = app_bt_get_device(curr_playing_sco);
    if (btclk == 0)
    {
        curr_btclk = bt_syn_get_curr_ticks(curr_device->acl_conn_hdl);
        trigger_btclk = curr_btclk + APP_BT_AUDIO_SWITCH_MS;
    }
    else
    {
        trigger_btclk = btclk;
    }

    app_bt_manager.sco_switch_trigger_btclk = trigger_btclk;
    app_bt_manager.trigger_sco_device_id = curr_playing_sco;

    app_bt_audio_check_switch_mute_streaming_sco();

    return trigger_btclk;
}

bool app_bt_audio_check_switch_mute_streaming_sco(void)
{
    struct BT_DEVICE_T *curr_device = NULL;
    uint8_t curr_playing_sco = app_bt_audio_get_curr_playing_sco();
    uint8_t selected_streaming_sco = BT_DEVICE_INVALID_ID;
    uint32_t curr_btclk = 0;
    bool time_reached = false;

    if (app_bt_manager.trigger_sco_device_id == BT_DEVICE_INVALID_ID || app_bt_manager.sco_switch_trigger_btclk == 0)
    {
        return false;
    }

    if (curr_playing_sco == BT_DEVICE_INVALID_ID)
    {
        DEBUG_INFO(1,"%s no playing sco", __func__);
        app_bt_manager.trigger_a2dp_switch = false;
        return false;
    }

    selected_streaming_sco = app_bt_audio_select_another_streaming_sco(curr_playing_sco);
    if (selected_streaming_sco == BT_DEVICE_INVALID_ID)
    {
        DEBUG_INFO(1,"%s no other streaming sco", __func__);
        app_bt_manager.trigger_a2dp_switch = false;
        return false;
    }

    if (curr_playing_sco != app_bt_manager.trigger_sco_device_id)
    {
        DEBUG_INFO(3,"%s trigger device not match %x %x", __func__, curr_playing_sco, app_bt_manager.trigger_sco_device_id);
        app_bt_manager.trigger_sco_device_id = BT_DEVICE_INVALID_ID;
        return false;
    }

    curr_device = app_bt_get_device(curr_playing_sco);
    curr_btclk = bt_syn_get_curr_ticks(curr_device->acl_conn_hdl);

    DEBUG_INFO(5,"%s playing_sco %x selected_sco %x tgtclk %x curclk %x", __func__,
            curr_playing_sco, selected_streaming_sco, app_bt_manager.sco_switch_trigger_btclk, curr_btclk);

    if (curr_btclk < app_bt_manager.sco_switch_trigger_btclk)
    {
        time_reached = false;
    }
    else
    {
        time_reached = true;
    }

    if (time_reached)
    {
       struct BT_DEVICE_T *trigger_device = app_bt_get_device(app_bt_manager.curr_playing_sco_id);
       uint16_t scohandle = btif_hf_get_sco_hcihandle(trigger_device->hf_channel);
       app_bt_Me_switch_sco(scohandle);
       app_bt_audio_event_handler(selected_streaming_sco, APP_BT_AUDIO_HOLD_SWICTH_BACKGROUND, 0);
       app_bt_manager.trigger_sco_device_id = BT_DEVICE_INVALID_ID;
       return true;
    }
    return false;
}

static void app_bt_audio_select_hfp_behavior_handler(uint8_t device_id)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    if(curr_device && ap_is_mobile_link_connected(&curr_device->remote) && curr_device->hf_conn_flag)
    {
        if(app_bt_manager.config.second_sco_bg_action == IBRT_ACTION_ROUTE_SCO_TO_PHONE)
        {
            if(curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
            {
                app_bt_audio_route_sco_path_to_phone(device_id);
            }
        }
        else if(app_bt_manager.config.second_sco_bg_action == IBRT_ACTION_HOLD_ACTIVE_SCO)
        {
            if(curr_device->hfchan_call && curr_device->hf_callheld == BT_HFP_CALL_HELD_NONE){
                app_bt_send_hold_command_to_phone(device_id, false);
                DEBUG_INFO(1,"d%x hold active call",device_id);
            }else{
                DEBUG_INFO(0,"d%x wait call active or hungup", device_id);
            }
        }
    }
}


void app_bt_on_call_audio_focus_change(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change)
{
#ifdef BT_HFP_SUPPORT
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    DEBUG_INFO(3,"audio_policy:(d%x) sco_audio_focus_change:stream_type:%d,focus changed %s",
                    device_id,media_type,app_audio_focus_change_to_string(audio_focus_change));
    DUMP8("%02x ",curr_device->remote.address, BT_ADDR_OUTPUT_PRINT_NUM);

    switch (audio_focus_change)
    {
        case AUDIOFOCUS_GAIN:
            curr_device->bt_policy.call_audio_focus = AUDIOFOCUS_GAIN;
            app_bt_audio_streaming_ava_timer_start(device_id);
            if (app_bt_manager.wait_sco_connected_device_id == device_id)
            {
                bes_bt_sco_response(curr_device->device_id, 1);
                break;
            }

            if(media_type == USAGE_RINGTONE)
            {
                if(app_bt_audio_device_is_hfp_idle_state(device_id))
                {
                    app_bt_audio_abandon_call_focus(curr_device);
                    DEBUG_INFO(1,"(d%x)maybe hungup gain should abanon",device_id);
                }
                break;
            }
            if (media_type == USAGE_CALL && app_bt_audio_resume_sco_to_earbud(device_id))
            {
                DEBUG_INFO(2, "audio_policy:(d%x) %s resume active call", device_id, __func__);
            }
            else
            {
                if (curr_device->hf_audio_state != BT_HFP_AUDIO_CON)
                {
                    DEBUG_INFO(4, "audio_policy:(d%x) route sco backto earbuds fail,%d,%d,%d",
                        device_id,curr_device->hf_conn_flag,curr_device->hf_audio_state,curr_device->hfchan_call);
                    app_bt_audio_abandon_call_focus(curr_device);
                }
            }
            if(curr_device->hf_audio_state == BT_HFP_AUDIO_CON && app_bt_manager.config.second_sco_bg_action == IBRT_ACTION_HOLD_ACTIVE_SCO)
            {
                if(app_bt_manager.curr_playing_sco_id != BT_DEVICE_INVALID_ID && device_id != app_bt_manager.curr_playing_sco_id)
                {
                    app_bt_audio_stop_sco_playing(app_bt_manager.curr_playing_sco_id);
                }
            }
            app_bt_audio_start_sco_playing(device_id);
            break;
        case AUDIOFOCUS_LOSS:
            curr_device->bt_policy.call_audio_focus = AUDIOFOCUS_LOSS;
            if(media_type == USAGE_CALL)
            {
                app_bt_audio_stop_sco_playing(device_id);
                app_bt_audio_abandon_audio_focus(curr_device, USAGE_CALL);
                app_bt_audio_select_hfp_behavior_handler(device_id);
            }
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT:  // call + call
            curr_device->bt_policy.call_audio_focus = AUDIOFOCUS_LOSS_TRANSIENT;
            if(media_type == USAGE_CALL)
            {
                if(app_bt_manager.config.pc_second_sco_discon_acl &&
                   app_bt_device_is_computer(device_id))
                {
                     memcpy((uint8_t*)&pc_addr.address[0],(uint8_t*)&curr_device->remote.address[0], sizeof(bt_bdaddr_t));
                     ap_disconnect_acl(&curr_device->remote);
                     DEBUG_INFO(0,"audio_pc_policy[1]:disconnect pc when sco exist!");
                }
                app_bt_audio_stop_sco_playing(device_id);
                app_bt_audio_select_hfp_behavior_handler(device_id);
            }
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
            break;
        default:
            break;
    }
#endif // BT_HFP_SUPPORT
}

void app_bt_on_ring_audio_focus_change(uint8_t device_id,AUDIO_USAGE_TYPE_E media_type,int audio_focus_change)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    DEBUG_INFO(3,"audio_policy:(d%x) bt_policy.ring_audio_focus_change:stream_type:%d,focus changed %s",
                    device_id,media_type,app_audio_focus_change_to_string(audio_focus_change));
    DUMP8("%02x ",curr_device->remote.address, BT_ADDR_OUTPUT_PRINT_NUM);

    switch (audio_focus_change)
    {
        case AUDIOFOCUS_GAIN:
            if(curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN)
            {
                curr_device->bt_policy.ring_audio_focus = AUDIOFOCUS_GAIN;
                app_bt_audio_self_ring_tone_play_check(curr_device);
            }
            else
            {
                app_bt_audio_abandon_audio_focus(curr_device, USAGE_RINGTONE);
            }
            break;
        case AUDIOFOCUS_LOSS:
        case AUDIOFOCUS_LOSS_TRANSIENT:
            if(curr_device->hfchan_call == BT_HFP_CALL_ACTIVE ||
               curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
            {
                app_bt_audio_abandon_audio_focus(curr_device, USAGE_RINGTONE);
            }
            app_bt_audio_player(APP_BT_AUDIO_MEDIA_STOP, device_id, 0);
            break;
        case AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK:
            break;
        default:
            break;
    }
}
#endif // BT_HFP_SUPPORT

int app_bt_audio_event_handler(uint8_t device_id, enum app_bt_audio_event_t event, uint32_t data)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);
    POSSIBLY_UNUSED uint8_t btRole = BTIF_BCR_UNKNOWN;

    if (!curr_device)
    {
        DEBUG_ERROR(0, "d(%d) device NULL", device_id);
        return 0;
    }

    uint8_t sco_conn_state = BTIF_SCO_STATE_INVALID;
    uint32_t avrcp_play_status = data;
    POSSIBLY_UNUSED bool ignore_a2dp_event = false;
#if defined(AUTO_ACCEPT_SECOND_SCO)
    uint8_t another_call_device = BT_DEVICE_INVALID_ID;
#endif

    if (event == APP_BT_AUDIO_EVENT_HFP_SCO_CONNECT_REQ ||
        event == APP_BT_AUDIO_EVENT_HFP_SCO_CONNECTED   ||
        event == APP_BT_AUDIO_EVENT_HFP_SCO_DISCONNECTED)
    {
        sco_conn_state = btif_get_sco_conn_status((const struct bdaddr_t *)&curr_device->remote);
        curr_device->waiting_sco_accept = (sco_conn_state == BTIF_SCO_STATE_INCOMING_REQ);
    }

#ifdef BT_AVRCP_SUPPORT
    if (event == APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_CHANGED ||
        event == APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_NOTIFY_RSP)
    {
        uint32_t play_status = 0;
        if (!app_bt_audio_event_judge_avrcp_play_status(device_id, event, data, &play_status))
        {
            return 0; // skip this avrcp status event
        }
        else
        {
            event = APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS;
            avrcp_play_status = play_status; // continue handle the avrcp status event
        }
    }
#endif

    DEBUG_INFO(2, "app_bt_audio_event_handler event :d(%d),event:0x%x status %d",device_id,event, avrcp_play_status);

    switch (event)
    {
#ifdef BT_A2DP_SUPPORT
    case APP_BT_AUDIO_EVENT_A2DP_STREAM_OPEN:
        {
            BT_AUDIO_DEVICE_T *active_device = app_audio_adm_get_active_device();
            if (active_device->device_id == device_id)
            {
                app_audio_ctrl_update_bt_music_state(device_id,event);
            }

            app_bt_a2dp_set_curr_stream(device_id, AVDTP_STATE_OPEN);

            if (app_bt_a2dp_policy_is_close() && (!curr_device->a2dp_streamming) \
                && curr_device->bt_policy.auto_make_remote_play && \
                curr_device->bt_policy.a2dp_audio_focus == AUDIOFOCUS_GAIN)
            {
                curr_device->bt_policy.auto_make_remote_play = false;
                app_bt_audio_play_a2dp_stream(device_id);
            }
        }
        app_audio_adm_ibrt_handle_action(device_id, DEVICE_CONN_STATUS_CHANGED, STATE_CONNECTED);
        break;
    case APP_BT_AUDIO_EVENT_A2DP_STREAM_MOCK_START:
        /* fall through */
    case APP_BT_AUDIO_EVENT_A2DP_STREAM_START:
        if(app_bt_manager.config.delay_abandon_a2dp_focus_depends_hfp_status)
        {
            if(osTimerIsRunning(curr_device->bt_policy.delay_abandon_a2dp_focus_timer))
            {
                osTimerStop(curr_device->bt_policy.delay_abandon_a2dp_focus_timer);
            }
        }
        if(app_bt_audio_count_streaming_a2dp() > 1 && app_bt_manager.curr_playing_a2dp_id != BT_DEVICE_INVALID_ID)
        {
            ap_a2dp_player_sysfreq_update_normalfreq();
            DEBUG_INFO(0,"audio_policy:more than one a2dp streaming increase freq");
        }
        curr_device->bt_policy.a2dp_streaming_available = true;
        app_bt_audio_stop_check_a2dp_restreaming_timer(curr_device->device_id);
        ignore_a2dp_event = ap_bt_audio_only_use_avrcp_to_prompt_arbitrator(device_id);
        if (ignore_a2dp_event)
        {
            DEBUG_INFO(0, "d(%d) ignore_a2dp_event",curr_device->device_id);
            return 0;
        }
music_player_status_is_playing:
#if defined(A2DP_STREAM_DETECT_NO_DECODE)
        curr_device->stream_detect.a2dp_start_time = Plt_GetTicks();
        app_bt_audio_reset_a2dp_stream_detect(device_id);
        DEBUG_INFO(0, "[mute_detect_result_01] %d", curr_device->stream_detect.result);
#endif // A2DP_STREAM_DETECT_NO_DECODE
        if(curr_device->bt_policy.this_is_bg_a2dp &&
           app_audio_focus_ctrl_stack_length() > 0 &&
           event == APP_BT_AUDIO_EVENT_A2DP_STREAM_MOCK_START)
        {
            DEBUG_INFO(1,"audio_policy:dont allow prmopt bg a2dp");
            app_bt_audio_push_request_blow_top_focus(curr_device);
            break;
        }
        if (app_bt_manager.config.prompt_tone_cant_preempt_music == true)
        {
            uint8_t curr_playing_a2dp = app_bt_audio_get_curr_playing_a2dp();
            if (curr_playing_a2dp != BT_DEVICE_INVALID_ID && curr_playing_a2dp != device_id)
            {
                DEBUG_INFO(0, "another music play, delay play");
                app_bt_audio_start_delay_play_a2dp_timer(curr_device->device_id, APP_BT_AUDIO_DELAY_A2DP_PLAY_MS);
                return 0;
            }
        }
        curr_device->bt_policy.this_is_bg_a2dp = false;
        curr_device->bt_policy.this_is_paused_bg_a2dp = false;
        app_bt_stop_audio_focus_timer(device_id);
        if(app_bt_manager.config.delay_abandon_a2dp_focus_depends_hfp_status)
        {
            if(curr_device->bt_policy.delay_abandon_focus == true)
            {
                curr_device->bt_policy.delay_abandon_focus = false;
            }
        }
        app_bt_audio_a2dp_request_to_play(curr_device);
        break;
    case APP_BT_AUDIO_EVENT_A2DP_STREAM_CLOSE:
#ifdef A2DP_STREAM_DETECT_NO_DECODE
        app_bt_audio_reset_a2dp_stream_detect(device_id);
#endif // A2DP_STREAM_DETECT_NO_DECODE
        app_bt_a2dp_set_curr_stream(device_id, AVDTP_STATE_CLOSING);
        app_bt_audio_check_clear_toggle_flag(device_id);
        curr_device->bt_policy.a2dp_streaming_available = false;
        app_bt_audio_stop_delay_play_a2dp_timer(device_id);
        app_bt_stop_audio_focus_timer(device_id);
        ap_a2dp_player_sysfreq_update_normalfreq();
        // if select close new a2dp,don't abandon this audio focus
        if(app_bt_a2dp_policy_is_close() && curr_device->bt_policy.this_is_bg_a2dp)
        {
            DEBUG_INFO(1, "audio_policy:(d%x) don't abandon this focus from stack",device_id);
        }
        else
        {
            curr_device->bt_policy.this_is_bg_a2dp = false;
            app_bt_audio_stop_a2dp_playing(device_id);
            app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
        }
#ifdef SASS_ENABLED
        app_bt_audio_check_switch_streaming_a2dp();
#endif
        break;
    case APP_BT_AUDIO_EVENT_A2DP_STREAM_SUSPEND:
#if defined(A2DP_STREAM_DETECT_NO_DECODE)
        app_bt_audio_reset_a2dp_stream_detect(device_id);
#endif // A2DP_STREAM_DETECT_NO_DECODE
        curr_device->bt_policy.a2dp_streaming_available = false;
        ap_a2dp_player_sysfreq_update_normalfreq();
        app_bt_aduio_a2dp_stop_avrcp_pause_status_wait_timer(curr_device);
music_player_status_is_paused:
        app_bt_audio_stop_a2dp_playing(device_id);
        app_bt_audio_stop_check_a2dp_restreaming_timer(device_id);
        app_bt_audio_stop_delay_play_a2dp_timer(device_id);
        DEBUG_INFO(0,"a2dp focus delay abondon config: %d", app_bt_manager.config.delay_abandon_a2dp_focus_depends_hfp_status);
        if(event == APP_BT_AUDIO_EVENT_A2DP_STREAM_SUSPEND)
        {
            app_bt_audio_stop_a2dp_playing(device_id);
            if(app_bt_a2dp_policy_is_mute())
            {
                if(app_bt_manager.config.pause_a2dp_when_call_exist &&
                   curr_device->bt_policy.this_is_paused_bg_a2dp)
                {
                    DEBUG_INFO(0,"dont abandon focus when call exist");
                    break;
                }
                btRole = bts_tws_if_get_tws_link_bt_role();
#ifdef BT_HFP_SUPPORT
                if(app_bt_manager.config.delay_abandon_a2dp_focus_depends_hfp_status)
                {
                    if(BTIF_BCR_SLAVE != btRole)
                    {
                        if( osTimerIsRunning(curr_device->bt_policy.delay_abandon_a2dp_focus_timer))
                        {
                            osTimerStop(curr_device->bt_policy.delay_abandon_a2dp_focus_timer);
                        }
                        osTimerStart(curr_device->bt_policy.delay_abandon_a2dp_focus_timer, CHECK_HF_PAUSE_A2DP_TIME);
                    }
                    curr_device->bt_policy.delay_abandon_focus = true;
                }
                else
#endif
                {
                    curr_device->bt_policy.this_is_bg_a2dp = false;
                    app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
                }
                DEBUG_INFO(0,"delay abandon focus role=%d!", btRole);
                DEBUG_INFO(0,"a2dp focus delay abondon focus: %d", curr_device->bt_policy.delay_abandon_focus);
            }
            else if((app_bt_a2dp_policy_is_pause() ||
                     app_bt_manager.config.pause_a2dp_when_call_exist) &&
                     (!curr_device->bt_policy.this_is_paused_bg_a2dp))
            {
                DEBUG_INFO(0,"Phone auto suspend abandon focus!");
#ifdef BT_HFP_SUPPORT
                if(app_bt_manager.config.delay_abandon_a2dp_focus_depends_hfp_status)
                {
                    curr_device->bt_policy.delay_abandon_focus = true;
                    if (bts_tws_if_get_tws_link_bt_role() != BTIF_BCR_SLAVE)
                    {
                        if( osTimerIsRunning(curr_device->bt_policy.delay_abandon_a2dp_focus_timer))
                        {
                            osTimerStop(curr_device->bt_policy.delay_abandon_a2dp_focus_timer);
                        }
                        osTimerStart(curr_device->bt_policy.delay_abandon_a2dp_focus_timer, CHECK_HF_PAUSE_A2DP_TIME);
                    }
                }
                else
#endif
                {
                    curr_device->bt_policy.this_is_bg_a2dp = false;
                    app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
                }
                DEBUG_INFO(0,"a2dp focus delay abondon focus: %d", curr_device->bt_policy.delay_abandon_focus);
            }
            else if(app_bt_a2dp_policy_is_close())
            {
                curr_device->bt_policy.this_is_bg_a2dp = false;
                app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
            }
        }
        else
        {
            if (curr_device->bt_policy.a2dp_audio_focus == AUDIOFOCUS_GAIN &&
                app_bt_audio_count_connected_a2dp() > 1 &&
                app_audio_focus_ctrl_stack_length() > 1)
            {
                curr_device->bt_policy.this_is_bg_a2dp = false;
                app_bt_audio_stop_a2dp_playing(device_id);
                app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
            }
        }
        app_bt_audio_check_switch_streaming_a2dp();
        break;
    case APP_BT_AUDIO_EVENT_A2DP_STREAM_SWITCH:
            app_bt_audio_switch_a2dp_focus(curr_device);
        break;
#ifdef A2DP_MUTE_FRAME_DETECT
    case APP_BT_AUDIO_EVENT_A2DP_MUTE_FRAME:
#ifndef SASS_ENABLED
        if (app_bt_audio_count_streaming_a2dp() > 1 &&
            app_bt_manager.curr_playing_a2dp_id == device_id)
        {
            if (ap_tws_is_connected())
            {
                if (ap_is_mobile_link_connected(&curr_device->remote) &&
                    ap_is_a2dp_profile_exchanged(&curr_device->remote))
                {
                    app_bt_audio_switch_streaming_a2dp();
                }
            }
            else
            {
                app_bt_audio_execute_switch_streaming_a2dp();
            }
        }
#endif
        break;
#endif // A2DP_MUTE_FRAME_DETECT
#ifdef A2DP_STREAM_DETECT_NO_DECODE
    case APP_BT_AUDIO_EVENT_MUTE_STREAM_DETECT_NOTIFY:
        app_bt_audio_detect_stream_result_handle(device_id, data);
        break;
#endif // A2DP_STREAM_DETECT_NO_DECODE
#endif // BT_A2DP_SUPPORT
#ifdef BT_AVRCP_SUPPORT
    case APP_BT_AUDIO_EVENT_AVRCP_CONNECTED:
    case APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_CHANGED_MOCK:
#if BLE_AUDIO_ENABLED
         app_audio_ctrl_update_bt_music_state(device_id, STATE_CONNECTED);
#endif
         break;
    case APP_BT_AUDIO_EVENT_AVRCP_IS_REALLY_PAUSED:
        if(app_bt_a2dp_policy_is_mute() || app_bt_a2dp_policy_is_close())
        {
            app_bt_audio_stop_a2dp_playing(device_id);
            app_bt_audio_abandon_audio_focus(curr_device,USAGE_MEDIA);
        }
        break;
    case APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS:
        /* fall through */
    case APP_BT_AUDIO_EVENT_AVRCP_PLAY_STATUS_MOCK:
        if (avrcp_play_status == BTIF_AVRCP_MEDIA_PAUSED)
        {
            /**
             * after pause iphone music player, it takes very long to suspend a2dp stream,
             * but the playback pause status is updated very soon via avrcp, use this info
             * can speed up the switch to other playing a2dp stream.
             *
             * music_player_status_is_paused is used to switch between multiple a2dp quickly,
             * if there is only one a2dp stream, no need to use it due to the phone may send
             * wrong media paused status.
             *
             * If there is a2dp need to resume, we may trigger this event in order to
             * resume quickly: `app_bt_audio_select_bg_a2dp_to_resume() != BT_DEVICE_INVALID_ID`.
             * But there is a compatibility issue case:
             * 1. d0 play music, and d1 play music
             * 2. stop d0 playing and pause d0
             * 3. but d1 send incorrect avrcp PAUSE status
             * 4. this will resume to play d0 and d1 is still playing
             */
            app_audio_ctrl_update_bt_music_state(device_id, AVRCP_PAUSED);
            if (app_bt_count_connected_device() < 2)
            {
                break;
            }
			curr_device->bt_policy.waiting_pause_suspend = false;

            if (app_bt_audio_count_streaming_a2dp() > 1 || app_bt_manager.config.only_use_avrcp_to_preempt_a2dp)
            {
                DEBUG_INFO(1, "(d%x) music_player_status_is_paused", device_id);

                // filter avrcp puase/play quick status switching, such as select to play next song on the phone
                if (app_bt_aduio_a2dp_start_filter_avrcp_quick_switch_timer(curr_device))
                {
                    curr_device->filter_avrcp_pause_play_quick_switching = true;
                }
                else
                {
                    curr_device->filter_avrcp_pause_play_quick_switching = false;
                }

                if (app_bt_manager.config.keep_only_one_stream_close_connected_a2dp)
                {
                    // If phone send wrong pause status, and the a2dp is not suspended in N seconds, this a2dp will replay
                    // The waiting time shall be long enough, because if it is too short, it will replay quickly before it suspended,
                    // d1 is try reconnecting a2dp profile, this will lead disconnect d1's connecting profile, and d1 music played on the phone
                    app_bt_audio_a2dp_streaming_recheck_timer_start(device_id, APP_BT_AUDIO_A2DP_WAIT_PAUSED_STREAM_SUSPEND);
                }

                if (false == curr_device->filter_avrcp_pause_play_quick_switching)
                {
                    goto music_player_status_is_paused;
                }
            }
        }
        else if (avrcp_play_status == BTIF_AVRCP_MEDIA_PLAYING)
        {
            if(app_bt_manager.config.delay_abandon_a2dp_focus_depends_hfp_status)
            {
                if(osTimerIsRunning(curr_device->bt_policy.delay_abandon_a2dp_focus_timer))
                {
                    osTimerStop(curr_device->bt_policy.delay_abandon_a2dp_focus_timer);
                }
                curr_device->bt_policy.delay_abandon_focus = false;
            }

            app_audio_ctrl_update_bt_music_state(device_id, AVRCP_PLAYING);
            app_bt_aduio_a2dp_stop_avrcp_pause_status_wait_timer(curr_device);
            if(curr_device->a2dp_streamming || app_bt_manager.config.only_use_avrcp_to_preempt_a2dp)
            {
                goto music_player_status_is_playing;
            }
        }
        break;
#endif // BT_AVRCP_SUPPORT
#ifdef BT_HFP_SUPPORT
    case APP_BT_AUDIO_EVENT_HFP_SERVICE_CONNECTED:
        curr_device->bt_policy.is_need_recon_hfp_after_hfp_dis = false;
        curr_device->bt_policy.ignore_ring_and_play_tone_self =false;
        curr_device->bt_policy.sco_audio_prio = 0;
        if(!btif_hf_is_inbandring_enabled(curr_device->hf_channel))
        {
            app_bt_audio_self_ring_tone_play_check(curr_device);
        }
        app_audio_adm_ibrt_handle_action(device_id, DEVICE_CONN_STATUS_CHANGED, STATE_CONNECTED);
        break;
    case APP_BT_AUDIO_EVENT_HFP_SERVICE_MOCK_CONNECTED:
        {
            BT_AUDIO_DEVICE_T *active_device = app_audio_adm_get_active_device();
            if (active_device->device_id == device_id)
            {
                app_audio_bt_update_call_state(device_id, false);
            }
        }
        break;
    case APP_BT_AUDIO_EVENT_HFP_SCO_CONNECT_REQ:
    {
        if (app_bt_manager.config.reject_sco_req_within_a_certain_time_after_it_be_preempted
            && sco_preempted_time[device_id].time_valid)
        {
            uint32_t time_diff = TICKS_TO_MS(hal_sys_timer_get() - sco_preempted_time[device_id].time_of_sco_preempted);
            DEBUG_INFO(2,"(d%x) timediff %d ms %d",device_id, time_diff, APP_BT_AUDIO_SCO_REQ_DIFF_MS);
            if (time_diff < APP_BT_AUDIO_SCO_REQ_DIFF_MS)
            {
                return APP_BT_SCO_REJECT_REQUEST;
            }
            else
            {
                sco_preempted_time[device_id].time_valid = false;
                sco_preempted_time[device_id].time_of_sco_preempted = 0;
            }
        }
        curr_device->bt_policy.is_need_recon_hfp_after_hfp_dis = false;
        if (osTimerIsRunning(curr_device->bt_policy.reconn_hfp_timer))
        {
            osTimerStop(curr_device->bt_policy.reconn_hfp_timer);
        }
        int sco_handle_result = app_bt_audio_handle_sco_req(device_id);
        DEBUG_INFO(2,"(d%x)sco_req_result: %d",device_id, sco_handle_result);
        return sco_handle_result;
    }
    case APP_BT_AUDIO_EVENT_HFP_SCO_CONNECTED:
        if(!curr_device->hf_conn_flag)
        {
            DEBUG_INFO(0,"audio_policy:hfp not connected");
            return 0;
        }
        sco_preempted_time[device_id].time_valid = false;
        sco_preempted_time[device_id].time_of_sco_preempted = 0;
        curr_device->bt_policy.is_need_recon_hfp_after_hfp_dis = false;
        if (osTimerIsRunning(curr_device->bt_policy.reconn_hfp_timer))
        {
            osTimerStop(curr_device->bt_policy.reconn_hfp_timer);
        }
        curr_device->bt_policy.sco_audio_prio = app_bt_audio_create_new_prio();
        DEBUG_INFO(2,"audio_policy:d(%d)call setup status = %d",curr_device->device_id,curr_device->hfchan_callSetup);
        if(curr_device->hf_conn_flag == false)
        {
            return 0;
        }
        app_bt_audio_handle_sco_connected_event(device_id);
        break;
    case APP_BT_AUDIO_EVENT_HFP_SERVICE_DISCONNECTED:
        if (app_bt_manager.device_routed_sco_to_phone == device_id)
        {
            app_bt_manager.device_routed_sco_to_phone = BT_DEVICE_INVALID_ID;
        }
        if (app_bt_manager.device_routing_sco_back == device_id)
        {
            app_bt_manager.device_routing_sco_back = BT_DEVICE_INVALID_ID;
        }
        app_bt_audio_stop_self_ring_tone_play(curr_device, false);
        app_bt_audio_abandon_call_focus(curr_device);
        /* fall through */
    case APP_BT_AUDIO_EVENT_HFP_SCO_DISCONNECTED:
        curr_device->bt_policy.sco_audio_prio = 0;
        app_bt_audio_handle_sco_disconnect_event(device_id);
        break;
    case APP_BT_AUDIO_EVENT_HFP_SCO_CON_FAIL_IND:
        break;
    case APP_BT_AUDIO_EVENT_HFP_CCWA_IND:
        break;
    case APP_BT_AUDIO_EVENT_HFP_RING_IND:
        if(curr_device->bt_policy.ignore_ring_and_play_tone_self)
        {
            break;
        }
        else
        {
            if(app_bt_audio_count_connected_hfp() < 1)
            {
                if(!btif_hf_is_inbandring_enabled(curr_device->hf_channel))
                {
                    app_bt_audio_self_ring_tone_play_check(curr_device);
                }
            }
            else
            {
                if((curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN &&
                    curr_device->hf_audio_state != BT_HFP_AUDIO_CON &&
                    !btif_hf_is_inbandring_enabled(curr_device->hf_channel) &&
                    app_bt_audio_select_another_call_active_hfp(device_id) == BT_DEVICE_INVALID_ID))
                {
                    DEBUG_INFO(1,"d%x use phone ring play tone", device_id);
                    app_bt_audio_self_ring_tone_play_check(curr_device);
                }
            }
        }
        break;
    case APP_BT_AUDIO_EVENT_HFP_CLCC_IND:
#if !defined(FPGA) && defined(MEDIA_PLAYER_SUPPORT) && defined(__BT_WARNING_TONE_MERGE_INTO_STREAM_SBC__)
        if (curr_device->hfchan_callSetup == BT_HFP_CALL_SETUP_IN)
        {
            app_bt_audio_player(APP_BT_AUDIO_MEDIA_START, device_id, AUD_ID_RING_WARNING);
        }
#endif
        osTimerStop(curr_device->bt_policy.clcc_timer);
        sco_conn_state = btif_get_sco_conn_status((const struct bdaddr_t *)&curr_device->remote);
        curr_device->waiting_sco_accept = (sco_conn_state == BTIF_SCO_STATE_INCOMING_REQ);
        if(curr_device->waiting_sco_accept)
        {
            app_bt_audio_sco_request_to_play(curr_device);
            if (curr_device->bt_policy.call_audio_focus == AUDIOFOCUS_GAIN)
            {
                if(!app_bt_audio_count_connected_sco())
                {
                    bes_bt_sco_response(device_id, 1);
                }
                else
                {
                    uint8_t another_connected_sco = app_bt_audio_select_another_streaming_sco(device_id);
                    DEBUG_INFO(2,"(d%x)disconnect another SCO:%d",device_id, another_connected_sco);
                    if (another_connected_sco != BT_DEVICE_INVALID_ID)
                    {
                        app_bt_audio_route_sco_path_to_phone(another_connected_sco);
                    }

                    app_bt_audio_wait_this_sco_become_connected(device_id, true);
                }
            }
            else
            {
                bes_bt_sco_response(curr_device->device_id, 0);
            }
        }
        break;
    case APP_BT_AUDIO_EVENT_HFP_CALLSETUP_IND:
    case APP_BT_AUDIO_EVENT_HFP_CALLSETUP_MOCK:
        app_bt_audio_handle_hfp_callsetup_event(device_id);
        app_audio_bt_update_call_state(device_id,true);
        break;
    case APP_BT_AUDIO_EVENT_HFP_CALL_IND:
    case APP_BT_AUDIO_EVENT_HFP_CALL_MOCK:
        app_bt_audio_handle_hfp_call_event(device_id);
        app_audio_bt_update_call_state(device_id,false);
        break;
    case APP_BT_AUDIO_EVENT_HFP_CALLHELD_IND:
    case APP_BT_AUDIO_EVENT_HFP_CALLHOLD_MOCK:
#if defined(AUTO_ACCEPT_SECOND_SCO)
        another_call_device = app_bt_audio_select_another_call_setup_hfp(device_id);
        if(curr_device->bt_policy.call_audio_focus == AUDIOFOCUS_GAIN)
        {
            if(curr_device->hf_callheld == BT_HFP_CALL_HELD_NO_ACTIVE && another_call_device != BT_DEVICE_INVALID_ID)
            {
                app_bt_audio_stop_sco_playing(device_id);
                if(app_bt_get_device(another_call_device)->hfchan_callSetup == BT_HFP_CALL_SETUP_IN)
                {
                    btif_hf_answer_call(app_bt_get_device(another_call_device)->hf_channel);
                }
            }
        }
#endif
        app_audio_bt_update_call_state(device_id,false);
        break;
    case APP_BT_AUDIO_EVENT_HUNGUP_ACTIVE_CALL:
    case APP_BT_AUDIO_EVENT_HUNGUP_INCOMING_CALL:
        app_audio_bt_update_call_state(device_id,true);
        break;
    case APP_BT_AUDIO_HOLD_SWICTH_BACKGROUND:
        app_bt_request_switch_sco_background(curr_device);
        break;
    case APP_BT_AUDIO_BG_TO_FG_COMPLETE:
        if(app_bt_manager.curr_playing_sco_id != BT_DEVICE_INVALID_ID)
        {
            app_bt_audio_stop_sco_playing(app_bt_manager.curr_playing_sco_id);
        }
        if(curr_device->hf_audio_state == BT_HFP_AUDIO_CON)
        {
            curr_device->bt_policy.sco_audio_prio = 0;
            app_bt_audio_start_sco_playing(device_id);
        }
        break;
#endif // BT_HFP_SUPPORT
    case APP_BT_AUDIO_EVENT_PROFILE_EXCHANGED:
        if((app_bt_audio_all_profile_exchanged() ||
            app_audio_focus_ctrl_stack_length() >= 2) &&
            ap_is_mobile_link_connected(&curr_device->remote))
        {
            app_bt_audio_handle_profile_exchanged_done();
#ifdef SASS_ENABLED
            gfps_sass_set_profile_exchanged(SET_BT_ID(device_id), true);
#endif
        }

        if(ap_is_mobile_link_connected(&curr_device->remote) &&
           (curr_device->hfchan_call != BT_HFP_CALL_NONE || curr_device->hfchan_callSetup != BT_HFP_CALL_SETUP_NONE))
        {
            app_hf_send_current_call_at_command(curr_device->hf_channel);
        }
        break;
    case APP_BT_AUDIO_EVENT_IBRT_STARTED:
        curr_device->bt_policy.is_need_recon_hfp_after_hfp_dis = false;
        app_audio_adm_ibrt_handle_action(device_id,DEVICE_CONN_STATUS_CHANGED,IBRT_CONNECTED);
#ifdef BT_A2DP_SUPPORT
        if (app_bt_manager.curr_playing_a2dp_id != BT_DEVICE_INVALID_ID)
        {
            if (app_bt_manager.curr_playing_a2dp_id != device_id)
            {
                //device id set as background
                app_bt_audio_enable_active_link(false, device_id);
            }
            ap_a2dp_stream_modify_tws_bandwith(true);
        }
#endif
        break;
    case APP_BT_AUDIO_EVENT_ROUTE_CALL_TO_LE:
#if defined(BLE_AUDIO_ENABLED) && defined(BT_HFP_SUPPORT)
        app_bt_audio_abandon_call_focus(curr_device);
#endif
        break;
    case APP_BT_AUDIO_EVENT_ACL_CONNECTED:
        curr_device->bt_policy.is_need_recon_hfp_after_hfp_dis = false;
        sco_preempted_time[device_id].time_valid = false;
        sco_preempted_time[device_id].time_of_sco_preempted = 0;
        {
            bool is_pc_dev = app_bt_audio_judge_is_pc_by_device_id(device_id);
            if (is_pc_dev)
            {
                curr_device->bt_policy.is_pc_device = true;
            }
            else
            {
                curr_device->bt_policy.is_pc_device = false;
            }
        }
#ifdef A2DP_STREAM_DETECT_NO_DECODE
        app_bt_audio_reset_a2dp_stream_detect(device_id);
#endif // A2DP_STREAM_DETECT_NO_DECODE
        break;
    case APP_BT_AUDIO_EVENT_ACL_DISC:
        app_audio_adm_ibrt_handle_action(device_id,DEVICE_CONN_STATUS_CHANGED,STATE_DISCONNECTED);
        osTimerStop(curr_device->bt_policy.avrcp_auto_connect_timer);
        //fall through
    case APP_BT_AUDIO_EVENT_SNOOP_DISC:
        if (osTimerIsRunning(curr_device->bt_policy.reconn_hfp_timer))
        {
            osTimerStop(curr_device->bt_policy.reconn_hfp_timer);
        }

        curr_device->bt_policy.is_need_recon_hfp_after_hfp_dis = false;
#ifdef BT_HFP_SUPPORT
        app_bt_audio_stop_sco_playing(device_id);
#endif
#ifdef BT_A2DP_SUPPORT
        app_bt_audio_stop_a2dp_playing(device_id);
#endif
        app_bt_audio_abanon_focus(curr_device);
        break;
    case APP_BT_AUDIO_EVENT_AUTHENTICATED:
        //app_audio_adm_ibrt_handle_action(device_id, DEVICE_CONN_STATUS_CHANGED, STATE_CONNECTED);
        break;
#ifdef BT_HFP_SUPPORT
    case APP_BT_AUDIO_EVENT_SET_BT_BLE_ACTIVE_LINK_COMPLETE:
        app_bt_audio_set_bt_ble_active_link_completed((uint8_t)data);
        break;
#endif
    default:
        DEBUG_INFO(0, "%s unhandled event %d", __func__, event);
        break;
    }
    if(app_bt_audio_event_cb && curr_device)
    {
        app_bt_audio_event_cb((bt_bdaddr_t*)&curr_device->remote, (app_bt_base_event_t)event, data);
    }
    return 0;
}

uint8_t app_bt_audio_get_curr_audio_focus_type(void)
{
    return (uint8_t)app_audio_get_curr_audio_focus_type();
}

void app_bt_audio_adapter_player_init(app_bt_audio_adapter_player player)
{
    bt_audio_player = player;
}
