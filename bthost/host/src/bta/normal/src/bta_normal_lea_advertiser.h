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

#include "bta_normal_internal.h"

#define ADV_ENTRY_NUM_MAX DEVICE_NUM_MAX

typedef enum
{
    LEA_ADVERTISER_DISABLED,
    LEA_ADVERTISER_CONNECTABLE_ONLY,
    LEA_ADVERTISER_HIGH_DUTY_CONNECTABLE,
    LEA_ADVERTISER_DISCOVERABLE_CONNECTABLE,
} lea_advertiser_type_t;

typedef struct
{
    bool br_edr_supported;
    lea_advertiser_type_t type;
    bt_bdaddr_t addrs[ADV_ENTRY_NUM_MAX];
} lea_advertiser_policy_t;

void lea_advertiser_init();

void lea_advertiser_set_policy(const lea_advertiser_policy_t *policy);

void lea_advertiser_set_duration(const bt_bdaddr_t *addr, uint8_t reason, uint16_t duration);
void lea_advertiser_set_all_duration(uint8_t reason, uint16_t duration);

void lea_advertiser_run();
