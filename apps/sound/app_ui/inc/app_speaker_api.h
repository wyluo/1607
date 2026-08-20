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

#ifndef __APP_SPEAKER_H__
#define __APP_SPEAKER_H__

#include <stdint.h>
#include "cmsis_os.h"
#include "hal_timer.h"
#include "speaker_common_define.h"

#ifdef APP_SPEAKER_UI_ENABLE

#ifdef __cplusplus
extern "C" {
#endif

struct app_speaker_ctrl_t *app_speaker_get_ctrl(void);

struct app_speaker_bt_device_info_t *app_speaker_get_bt_device_info(void);

struct app_speaker_wifi_device_info_t *app_speaker_get_wifi_device_info(void);

struct app_speaker_tws_info_t *app_speaker_get_tws_info(void);

void app_speaker_set_business_device_type(uint8_t device_type);

uint8_t app_speaker_get_business_device_type(void);

void app_speaker_checker_timer_manager(SPEAKER_CHECK_TIMER_EVENT_E type, uint8_t device_id, bool status);

void app_speaker_wifi_acl_state_handle(SPEAKER_ACL_STATUS_TYPE_E status);

void app_speaker_airplay_state_handle(SPEAKER_WIFI_AIRPLAY_STATUS_TYPE_E status);

void app_speaker_bt_role_switch_state_handle(uint8_t device_id, SPEAKER_ROLE_CHANGE_STATUS_TYPE_E status, SPEAKER_ROLE_E role);

void app_speaker_bt_acl_state_handle(uint8_t device_id, device_addr_t *addr, SPEAKER_ACL_STATUS_TYPE_E status, uint8_t reason_code);

void app_speaker_a2dp_state_handle(uint8_t device_id, device_addr_t *addr, SPEAKER_BT_A2DP_STATUS_TYPE_E status);

void app_speaker_hfp_state_handle(uint8_t device_id, device_addr_t *addr, SPEAKER_BT_HFP_STATUS_TYPE_E status);

void app_speaker_sco_state_handle(uint8_t device_id, device_addr_t *addr, SPEAKER_BT_SCO_STATUS_TYPE_E status);

void app_speaker_bt_access_mode_callback(uint8_t access_mode);

void app_speaker_enter_bis_state_handle(SPEAKER_BIS_STATUS_TYPE_E status);

void app_speaker_bis_stream_state_handle(bool status);

void app_speaker_init(void);

void app_speaker_bt_init(void);

void app_speaker_ui_test_key_init(void);

void app_speaker_ui_wt_build_evt_cb(uint8_t reason_code);


void app_speaker_power_on(void);

void app_speaker_power_off(void);

void app_speaker_vol_up(uint8_t level);

void app_speaker_vol_down(uint8_t level);

void app_speaker_media_playback_forward(void);

void app_speaker_media_playback_backward(void);

void app_speaker_media_start(void);

void app_speaker_media_stop(void);

void app_speaker_hfp_huangup(void);

void app_speaker_hfp_answer(void);

void app_speaker_call_switch_to_remote(void);

void app_speaker_enter_pairing_mode(void);

void app_speaker_clear_pairing_recoder(void);

void app_speaker_reset_factory(void);

void app_speaker_set_product_info(uint32_t product);

void app_speaker_enter_bis_mode(void);

void app_speaker_enter_tws_mode(void);

void app_speaker_enter_share_mode(void);

void app_speaker_exit_share_mode(void);

void app_speaker_set_scan_rssi_min(int8_t rssi);

void app_speaker_walkie_to_normal(void);

void app_speaker_normal_to_walkie(void);

void app_speaker_walkie_build_net_start(void);

void app_speaker_walkie_entry_standby(void);

void app_speaker_walkie_build_net_conform(void);

void app_speaker_ble_adv_state_changed(bool is_broadcasting);

void app_speaker_exit_pairing_mode(void);

void app_speaker_set_input_streaming_type(uint8_t type);

uint8_t app_speaker_get_input_streaming_type(void);

#ifdef AUDIO_LINEIN
void app_speaker_linein_start(void);

void app_speaker_linein_stop(void);
#endif

#ifdef BT_USB_AUDIO_DUAL_MODE
void app_speaker_uac_switch_bt(void);

void app_speaker_uac_switch_usb(void);

void app_speaker_uac_stream_start(void);

void app_speaker_uac_stream_stop(void);
#endif

#ifdef __cplusplus
}
#endif

#endif //APP_SPEAKER_UI_ENABLE

#endif

