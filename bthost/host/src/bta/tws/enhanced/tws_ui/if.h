/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#pragma once

#include "common.h"

struct ui_request_modifier_t
{
    bool (*bt_incoming)(const struct bdaddr_t *addr, const uint8_t cod[3], struct bdaddr_t *preempt_hint, struct bdaddr_t *reserve_hint);
    bool (*lea_incoming)(const struct bdaddr_t *addr, struct bdaddr_t *preempt_hint, struct bdaddr_t *reserve_hint);
};
typedef void (*ui_summary_changed_callback_t)(const struct ui_summary_t *before, const struct ui_summary_t *after);
typedef void (*trigger_changed_handler_t)(const struct bdaddr_t *addr);
typedef void (*trigger_changed_handler_registrar_t)(trigger_changed_handler_t handler);

void preview_ui_init(const struct ui_attribute_t *attribute, const struct ui_request_modifier_t *ui_request_modifier,
                     ui_summary_changed_callback_t summary_changed_callback, trigger_changed_handler_registrar_t trigger_changed_handler_registrar);

typedef void (*ui_lowerlayer_listener_t)(const void *data);
void preview_ui_set_listener(ui_lowerlayer_listener_t lowerlayer_listener);

void preview_ui_request_config(void *context, enum ui_config_id_t id, uint8_t value);
void preview_ui_request_device_num_max(void *context, uint8_t device_num_max, const struct bdaddr_t *reserved, uint8_t count);
void preview_ui_request_device_flag_num_max(void *context, enum ui_device_flag_t flag, uint8_t value);

void preview_ui_request_box_state_with_addrs(
    void *context, const struct bdaddr_t *bt_addrs, uint8_t bt_count, const struct bdaddr_t *le_addrs, uint8_t le_count,
    enum box_state_t box_state, uint16_t device_page_count, uint16_t tws_page_count);
void preview_ui_request_box_state(void *context, enum box_state_t box_state, uint16_t device_page_count, uint16_t tws_page_count);
void preview_ui_request_access_mode(void *context, enum ui_access_mode_t access_mode);
void preview_ui_request_roleswitch(void *context, bool master_expected);

void preview_ui_request_touch_device(void *context, const struct bdaddr_t *addr);
void preview_ui_request_prefer_device(void *context, const struct bdaddr_t *addr);

void preview_ui_request_add_device_soft(void *context, const struct bdaddr_t *addr, enum ui_device_flag_t flag, uint8_t reason, uint16_t page_count, uint16_t adv_duration);
void preview_ui_request_add_device_hard(void *context, const struct bdaddr_t *addr, enum ui_device_flag_t flag, uint8_t reason, uint16_t page_count, uint16_t adv_duration);
void preview_ui_request_remove_device(void *context, const struct bdaddr_t *addrs, uint8_t count, uint8_t flags);
void preview_ui_request_remove_all_device(void *context, const struct bdaddr_t *reserved, uint8_t count, uint8_t flags);

void preview_ui_request_remove_tws(void *context);

void preview_ui_request_page_all(void *context, uint8_t reason, uint8_t count);
void preview_ui_request_page_tws(void *context, uint8_t reason, uint8_t count);
void preview_ui_request_adv_all(void *context, uint8_t reason, uint8_t duration);

void preview_ui_request_remove_bond(void *context, const struct bdaddr_t *addrs, uint8_t count);
void preview_ui_request_active_device(void *context, const struct bdaddr_t *addr);
void preview_ui_request_streaming_device(void *context, const struct bdaddr_t *addr, enum ui_stream_type_t type);

const struct ui_summary_t *preview_ui_peek_summary();

void preview_ui_request_clear_all_device_page(void *context);
void preview_ui_request_clear_tws_page(void *context);

bool preview_ui_peek_page_entry_exist(const struct bdaddr_t *addr);

void preivew_ui_set_block_page(bool value);
void preivew_ui_set_block_page_when_streaming(bool value4tws, bool value4device);

void preivew_ui_set_preempt_for_bt(bool value);
void preivew_ui_set_preempt_when_streaming_for_bt(bool value4hfp, bool value4a2dp);

void preview_ui_set_access_enable(bool value);
bool preview_ui_get_access_enable();

void preivew_ui_set_preempt_for_lea(bool value);

void preivew_ui_set_pscan_interval_default(bool tws_connected, uint16_t interval, uint16_t window);
void preivew_ui_set_pscan_interval_during_pairing_mode(bool tws_connected, uint16_t interval, uint16_t window);
void preivew_ui_set_pscan_interval_during_paging_device(bool tws_connected, uint16_t interval, uint16_t window);
void preivew_ui_set_pscan_interval_during_starting_ibrt(bool tws_connected, uint16_t interval, uint16_t window);
void preivew_ui_set_pscan_interval_during_a2dp_streaming(bool tws_connected, uint16_t interval, uint16_t window);
void preivew_ui_set_pscan_interval_during_hfp_streaming(bool tws_connected, uint16_t interval, uint16_t window);
void preivew_ui_set_pscan_interval_during_lea_streaming(bool tws_connected, uint16_t interval, uint16_t window);

void preivew_ui_set_pscan_interval_user_defined(uint16_t interval, uint16_t window);

void app_ui_register_ui_secure_request_callback(bool (*cb)(void *bdaddr, uint8_t local_initiate, bool is_bt_acl, bool conn_req));

void preview_ui_set_streaming_predicted(const struct bdaddr_t *addr, bool value);
