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

#ifndef __SPEAKER_APP_UI_H__
#define __SPEAKER_APP_UI_H__

#include <stdint.h>
#include "cmsis_os.h"
#include "hal_timer.h"
#include "speaker_common_define.h"

typedef bool (*speaker_enter_tws_mode_request_ind_t)(uint32_t local_product_info, uint32_t peer_product_info);

void app_speaker_ui_register_tws_mode_request_ind(speaker_enter_tws_mode_request_ind_t* cbs);

bool app_speaker_ui_request_tws_mode_ind(uint32_t local_product_info, uint32_t peer_product_info);

void app_speaker_ui_event_queue_init(void);

void app_speaker_sync_info_handle(uint8_t *buf, uint16_t len);

void app_speaker_ui_freeman_to_tws_event(void);

void app_speaker_ui_freeman_to_bis_event(void);

void app_speaker_ui_tws_to_freeman_event(void);

void app_speaker_ui_tws_to_bis_event(void);

void app_speaker_ui_bis_to_freeman_event(void);

void app_speaker_ui_bis_to_tws_event(void);

void app_speaker_ui_freeman_to_share_event(void);

void app_speaker_ui_event_handler(SPEAKER_ACTION_E action, SPEAKER_UI_ERROR_E status, uint8_t device_type = DEVICE_TYPE_NONE);

void app_speaker_ui_event_entry(SPEAKER_UI_TYPE_E event);

void app_speaker_ui_enter_pairing_mode_event(bool is_sync_evt);

void app_speaker_ui_clear_pairing_recoder_event(bool is_sync_event);

void app_speaker_ui_sync_active_event(SPEAKER_EVENT_TYPE event_type);

void app_speaker_ui_reset_factory(bool is_sync_evt);

void app_speaker_ui_set_product_info(uint32_t product);

void app_speaker_ui_bis_stream_change(bool state, uint8_t role);

void app_speaker_ui_start_resumes_event_timer(void);

void app_speaker_ui_end_event_due_to_call_state(void);

bool app_speaker_ui_execute_pending_event(void);

void app_speaker_ui_terminate_enter_team(void);
#endif

