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

typedef void (*consensus_tws_msg_sender_t)(uint8_t *buf, uint16_t len);
typedef void (*tws_synced_callback_t)();
typedef void (*request_destructor_t)(void *buf, uint16_t len);
typedef void (*consensus_handled_callback_t)(const struct ui_summary_t *summary, void *context);
typedef void (*preview_of_master_expected_t)(bool master_expected);

struct request_entry_t
{
    const char *str;
    uint16_t len;

    bool (*compare)(const struct ui_request_header_t *pre_header, const struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode);
    bool (*merge)(struct ui_request_header_t *pre_header, struct ui_request_header_t *suc_header, enum ui_request_opcode_t suc_opcode);
    void (*_2consensus)(struct ui_request_header_t *msg);
    void (*handle_consensus)(const struct consensus_header_t *consensus);
    void (*post_target)(const struct consensus_header_t *consensus, const struct ui_summary_t *summary);
};

void consensus_init(consensus_tws_msg_sender_t tws_msg_sender,
                    tws_synced_callback_t tws_synced_callback,
                    request_destructor_t request_destructor,
                    consensus_handled_callback_t consensus_handled_callback,
                    preview_of_master_expected_t preview_of_master_expected,
                    const struct request_entry_t *request_entries);

void consensus_send_sync_tws_msg();
void consensus_handle_tws_unsynced(uint8_t reason);
void consensus_handle_tws_msg(const uint8_t *buf, uint16_t len);

uint8_t move_request_and_handle(enum ui_request_opcode_t opcode, struct ui_request_header_t *msg, uint16_t len, void *context);

void consensus_dbg_sync_nvrec(const struct bdaddr_t *addr);
void consensus_dbg_security_check(bool reply, uint16_t connhdl, const struct bdaddr_t *addr);
void consensus_unsync_ack();
