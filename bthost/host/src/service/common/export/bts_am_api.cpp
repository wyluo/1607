#include "bts_common_types.h"
#include "bts_am_api.h"
#ifndef BLE_ONLY_ENABLED
#include "audio_policy.h"
#endif

#include "app_audio_active_device_manager.h"
#include "app_audio_focus_control.h"

#include "app_bt.h"


uint8_t bts_am_get_streaming_device_num(void)
{
#ifndef BLE_ONLY_ENABLED
    return app_bt_audio_get_streaming_device_num();
#endif
    return 0;
}

uint8_t bts_am_get_curr_audio_focus_type(void)
{
#ifndef BLE_ONLY_ENABLED
    return app_bt_audio_get_curr_audio_focus_type();
#endif
    return 0;
}

uint8_t bts_am_get_device_for_user_action(void)
{
#ifndef BLE_ONLY_ENABLED
    return app_bt_audio_get_device_for_user_action();
#endif
    return 0;
}

uint8_t bts_am_get_curr_playing_a2dp(void)
{
#ifdef BT_A2DP_SUPPORT
    return app_bt_audio_get_curr_playing_a2dp();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_am_get_curr_playing_sco(void)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_audio_get_curr_playing_sco();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_am_get_curr_a2dp_device(void)
{
#ifdef BT_A2DP_SUPPORT
    return app_bt_audio_get_curr_a2dp_device();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_am_get_curr_hfp_device(void)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_audio_get_curr_hfp_device();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_am_get_curr_sco_device(void)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_audio_get_curr_sco_device();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_am_count_streaming_a2dp(void)
{
#ifdef BT_A2DP_SUPPORT
    return app_bt_audio_count_streaming_a2dp();
#else
    return 0;
#endif
}

uint8_t bts_am_count_connected_hfp(void)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_audio_count_connected_hfp();
#else
    return 0;
#endif
}

uint8_t bts_am_count_connected_sco(void)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_audio_count_connected_sco();
#else
    return 0;
#endif
}

void bts_am_switch_streaming_sco(void)
{
#ifdef BT_HFP_SUPPORT
    app_bt_audio_switch_streaming_sco();
#endif
}

void bts_am_switch_streaming_sco_handler(void)
{
#ifdef BT_HFP_SUPPORT
    app_bt_audio_switch_streaming_sco_handler();
#endif
}

uint8_t bts_am_select_another_device_to_create_sco(uint8_t curr_device_id)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_audio_select_another_device_to_create_sco(curr_device_id);
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_am_get_hfp_device_for_user_action(void)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_audio_get_hfp_device_for_user_action();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_am_get_another_hfp_device_for_user_action(uint8_t curr_device_id)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_audio_get_another_hfp_device_for_user_action(curr_device_id);
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

void bts_am_switch_streaming_a2dp(void)
{
#ifdef BT_A2DP_SUPPORT
    return app_bt_audio_switch_streaming_a2dp();
#endif
}

void bts_am_switch_streaming_a2dp_handler(uint32_t btclk, uint8_t error_code)
{
#ifdef BT_A2DP_SUPPORT
    return app_bt_audio_switch_streaming_a2dp_handler(btclk, error_code);
#endif
}

void bts_am_check_switch_streaming_a2dp(void)
{
#ifdef BT_A2DP_SUPPORT
    app_bt_audio_check_switch_streaming_a2dp();
#endif
}

void bts_am_register_switch_streaming_a2dp_cmp_cb(void (*cb)(uint8_t device_id))
{
#ifdef BT_A2DP_SUPPORT
    app_bt_audio_register_switch_streaming_a2dp_cmp_cb(cb);
#endif
}

void bts_am_toggle_a2dp_cis()
{
#ifdef BT_A2DP_SUPPORT
    app_bt_audio_toggle_a2dp_cis();
#endif
}

void bts_am_toggle_a2dp_cis_handler(uint32_t btclk, uint8_t error_code)
{
#ifdef BT_A2DP_SUPPORT
    app_bt_audio_toggle_a2dp_cis_handler(btclk, error_code);
#endif
}

void bts_am_check_toggle_a2dp_cis(void)
{
#ifdef BT_A2DP_SUPPORT
    app_bt_audio_check_toggle_a2dp_cis();
#endif
}

void bts_am_register_toggle_a2dp_cis_cmp_cb(void (*cb)(uint8_t device_id))
{
#ifdef BT_A2DP_SUPPORT
    app_bt_audio_register_toggle_a2dp_cis_cmp_cb(cb);
#endif
}

uint32_t bts_am_trigger_switch_mute_streaming_sco(uint32_t btclk)
{
#ifdef BT_HFP_SUPPORT
    return app_bt_audio_trigger_switch_mute_streaming_sco(btclk);
#else
    return 0;
#endif
}

void bts_am_play_a2dp_stream(uint8_t device_id)
{
#ifdef BT_A2DP_SUPPORT
    app_bt_audio_play_a2dp_stream(device_id);
#endif
}

void bts_am_pause_a2dp_stream(uint8_t device_id)
{
#ifdef BT_A2DP_SUPPORT
    app_bt_audio_pause_a2dp_stream(device_id);
#endif
}

void bts_am_resume_a2dp_music_player(uint8_t device_id)
{
#ifdef BT_A2DP_SUPPORT
    app_bt_resume_music_player(device_id);
#endif
}

uint8_t bts_am_lea_get_active_conlid(void)
{
#if BLE_AUDIO_ENABLED
    return app_audio_adm_get_le_audio_active_device();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_am_lea_get_curr_playing_conlid(void)
{
#if BLE_AUDIO_ENABLED
    return app_audio_get_curr_playing_le_devid();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

uint8_t bts_am_lea_get_music_streaming_conlid(void)
{
#if BLE_AUDIO_ENABLED
    return app_audio_adm_get_le_audio_music_stream_device();
#else
    return BT_INVALID_DEVICE_ID;
#endif
}

void bts_am_stop_a2dp_player()
{
#ifdef BT_A2DP_SUPPORT
    uint8_t device_id = bts_am_get_curr_playing_a2dp();
    app_bt_audio_stop_a2dp_playing(device_id);
#endif
}

void bts_am_stop_sco_player()
{
#ifdef BT_HFP_SUPPORT
    uint8_t device_id = bts_am_get_curr_playing_sco();
    app_bt_audio_stop_sco_playing(device_id);
#endif
}
