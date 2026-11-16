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

#define ADV_ENTRY_NUM_MAX 4

struct lea_advertiser_policy_t
{
    uint8_t lea_connected_limited;

    enum adv_type_t type;
    struct bdaddr_t addrs[ADV_ENTRY_NUM_MAX];
};

void lea_advertiser_init();

void lea_advertiser_set_policy(const struct lea_advertiser_policy_t *policy);

void lea_advertiser_set_duration(const struct bdaddr_t *addr, uint16_t duration, uint8_t reason);
void lea_advertiser_set_all_duration(uint16_t duration, uint8_t reason);

void lea_advertiser_run();

void lea_advertiser_compensate_all_duration_by_box_state();

void lea_advertiser_set_preempt(bool value);

void lea_advertiser_set_access_enable(bool value);
