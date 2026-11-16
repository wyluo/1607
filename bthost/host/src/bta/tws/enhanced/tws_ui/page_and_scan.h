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

#define PAGE_ENTRY_NUM_MAX (1 + BT_LINK_NUM_MAX)

struct page_entry_t
{
    struct bdaddr_t addr;
    bool continuous;
};

struct page_and_scan_policy_t
{
    uint8_t bt_connected_limited;
    uint8_t ibrt_expected_num;

    enum scan_enable_t scan_enable;
    struct page_entry_t entries[PAGE_ENTRY_NUM_MAX];
};

void page_and_scan_init();

void page_and_scan_set_policy(const struct page_and_scan_policy_t *policy);
void page_and_scan_run();

void page_handle_tws_connect_fail();
void page_handle_tws_raw_connected();
void page_handle_bt_acl_connect_fail(const struct bdaddr_t *addr, uint8_t reason);
void page_handle_bt_acl_connected(const struct bdaddr_t *addr);
void page_handle_bt_acl_incoming(const struct bdaddr_t *addr);

void page_set_block(bool value);
void page_set_block_when_streaming(bool value4tws, bool value4device);

bool page_peek_paging_device();
bool page_peek_entry_exist(const struct bdaddr_t *addr);

void scan_set_preempt(bool value);
void scan_set_preempt_when_streaming(bool value4hfp, bool value4a2dp);

void scan_set_access_enable(bool value);

void scan_set_pscan_interval_default(bool tws_connected, uint16_t interval, uint16_t window);
void scan_set_pscan_interval_during_pairing_mode(bool tws_connected, uint16_t interval, uint16_t window);
void scan_set_pscan_interval_during_paging_device(bool tws_connected, uint16_t interval, uint16_t window);
void scan_set_pscan_interval_during_starting_ibrt(bool tws_connected, uint16_t interval, uint16_t window);
void scan_set_pscan_interval_during_a2dp_streaming(bool tws_connected, uint16_t interval, uint16_t window);
void scan_set_pscan_interval_during_hfp_streaming(bool tws_connected, uint16_t interval, uint16_t window);
void scan_set_pscan_interval_during_lea_streaming(bool tws_connected, uint16_t interval, uint16_t window);

void scan_set_pscan_interval_user_defined(uint16_t interval, uint16_t window);

bool scan_get_preempt();
bool scan_get_preempt_when_hfp_streaming();
bool scan_get_preempt_when_a2dp_streaming();

bool scan_get_access_enable();
