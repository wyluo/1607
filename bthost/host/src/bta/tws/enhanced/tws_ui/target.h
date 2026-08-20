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

void target_init(enum consensus_id_t master_expected);

void get_target_context(struct target_context_t *out);
void merge_target_contexts(const struct target_context_t target_contexts[CONSENSUS_ID_MAX], struct target_context_t *out);

void just_make_target(enum consensus_id_t local_id, struct ui_target_t *out_target);
void just_make_summary(enum consensus_id_t local_id, struct ui_summary_t *out_summary);

void switch_consensus_id();

void handle_consensus_completed();

void handle_consensus_TWS_SYNCED(const struct consensus_header_t *consensus);
void handle_consensus_TWS_UNSYNCED(const struct consensus_header_t *consensus);
void handle_consensus_CONFIG(const struct consensus_header_t *consensus);
void handle_consensus_DEVICE_NUM_MAX(const struct consensus_header_t *consensus);
void handle_consensus_DEVICE_FLAG_NUM_MAX(const struct consensus_header_t *consensus);
void handle_consensus_BOX_STATE_WITH_ADDRS(const struct consensus_header_t *consensus);
void handle_consensus_BOX_STATE(const struct consensus_header_t *consensus);
void handle_consensus_ACCESS_MODE(const struct consensus_header_t *consensus);
void handle_consensus_ROLESWITCH(const struct consensus_header_t *consensus);
void handle_consensus_TOUCH_DEVICE(const struct consensus_header_t *consensus);
void handle_consensus_PREFER_DEVICE(const struct consensus_header_t *consensus);
void handle_consensus_ADD_DEVICE_SOFT(const struct consensus_header_t *consensus);
void handle_consensus_ADD_DEVICE_HARD(const struct consensus_header_t *consensus);
void handle_consensus_REMOVE_DEVICE(const struct consensus_header_t *consensus);
void handle_consensus_REMOVE_ALL_DEVICE(const struct consensus_header_t *consensus);
void handle_consensus_REMOVE_TWS(const struct consensus_header_t *consensus);
void handle_consensus_PAGE_ALL(const struct consensus_header_t *consensus);
void handle_consensus_PAGE_TWS(const struct consensus_header_t *consensus);
void handle_consensus_CLEAR_ALL_DEVICE_PAGE(const struct consensus_header_t *consensus);
void handle_consensus_CLEAR_TWS_PAGE(const struct consensus_header_t *consensus);
void handle_consensus_REMOVE_BOND(const struct consensus_header_t *consensus);
void handle_consensus_STREAMING_DEVICE(const struct consensus_header_t *consensus);
void handle_consensus_TWS_UNSYNC_CHECKING_TIMEOUT(const struct consensus_header_t *consensus);
void handle_consensus_TWS_UNSYNC_DELAYING_TIMEOUT(const struct consensus_header_t *consensus);
void handle_consensus_BT_ACL_RAW_CONNECTED(const struct consensus_header_t *consensus);
void handle_consensus_BT_ACL_AUTH(const struct consensus_header_t *consensus);
void handle_consensus_BT_ACL_DISCONNECTED(const struct consensus_header_t *consensus);
void handle_consensus_DEVICE_PAGE_TIMEOUT(const struct consensus_header_t *consensus);
void handle_consensus_TWS_PAGE_TIMEOUT(const struct consensus_header_t *consensus);
void handle_consensus_LE_ACL_CONNECTED(const struct consensus_header_t *consensus);
void handle_consensus_LE_ACL_DISCONNECTED(const struct consensus_header_t *consensus);
void handle_consensus_BT_INCOMING(const struct consensus_header_t *consensus);

bool consensus_check_flag(const struct bdaddr_t *addr, enum ui_device_flag_t flag);
bool consensus_bt_connected(const struct bdaddr_t *addr);
bool consensus_any_le_connected(const struct bdaddr_t *addr);

uint8_t consensus_peek_devices(struct bdaddr_t out[BT_LINK_NUM_MAX]);
uint8_t consensus_peek_count_of_devices();
uint8_t consensus_peek_count_of_bt_links();
