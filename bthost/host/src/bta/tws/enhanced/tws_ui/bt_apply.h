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
#include "internal.h"

void bt_apply_init();
void bt_apply_set_target(const struct ui_target_t *target, uint8_t transaction_id);

void bt_apply_run();
void bt_apply_set_transaction_waiting(const struct bdaddr_t *addr, uint8_t transaction_id);

void ui_event_bt_acl_connect_fail(const struct bdaddr_t *addr, uint8_t reason);
void ui_event_bt_acl_incoming(const struct bdaddr_t *addr, const uint8_t *cod);
void ui_event_bt_acl_raw_connected(const struct bdaddr_t *addr);
void ui_event_bt_acl_encrypted(const struct bdaddr_t *addr);
void ui_event_bt_acl_disconnected(const struct bdaddr_t *addr);

void ui_event_tws_connect_fail();
void ui_event_tws_raw_connected();

void ui_event_ibrt_connected(const struct bdaddr_t *addr);
void ui_event_ibrt_disconnected(const struct bdaddr_t *addr);

uint8_t bt_apply_count_link_status_quo();
void bt_apply_set_ibrt_whitelist(enum whitelist_slot_t slot, const struct bdaddr_t *addr);
void bt_apply_set_block_page(bool value);
void bt_apply_set_block_page_when_streaming(bool value4tws, bool value4device);

bool bt_apply_peek_entry_exist(const struct bdaddr_t *addr);

void bt_apply_set_preempt(bool value);
void bt_apply_set_preempt_when_streaming(bool value4hfp, bool value4a2dp);
void bt_apply_set_pscan_interval_default(uint16_t value);
void bt_apply_set_pscan_interval_during_tws_syncing(uint16_t value);
void bt_apply_set_pscan_interval_during_reconnecting(uint16_t value);
void bt_apply_set_pscan_interval_during_a2dp_streaming(uint16_t value);
void bt_apply_set_pscan_interval_during_sco(uint16_t value);
void bt_apply_set_pscan_interval_during_lea_streaming(uint16_t value);

bool bt_apply_get_preempt();
bool bt_apply_get_preempt_when_hfp_streaming();
bool bt_apply_get_preempt_when_a2dp_streaming();

void bt_apply_remove_bond(const struct bdaddr_t *addr);
