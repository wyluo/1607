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

void le_apply_init();
void le_apply_set_target(const struct ui_target_t *target, uint8_t transaction_id);

void le_apply_run();
void le_apply_set_transaction_waiting(const struct bdaddr_t *addr, uint8_t transaction_id);

void ui_event_le_acl_connected(const struct bdaddr_t *addr);
void ui_event_le_acl_disconnected(const struct bdaddr_t *addr);

void le_apply_set_adv(const struct bdaddr_t *addr, uint16_t duration, uint8_t reason);
void le_apply_set_all_adv(uint8_t duration, uint8_t reason);

void le_apply_compensate_all_adv_by_box_state();

void le_apply_set_preempt(bool value);

void le_apply_set_access_enable(bool value);
