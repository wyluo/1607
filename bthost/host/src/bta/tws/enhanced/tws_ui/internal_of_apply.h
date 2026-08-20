/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

enum apply_sync_state_t : uint8_t
{
    APPLY_UNSYNCED,
    APPLY_UNSYNCING,
    APPLY_UNSYNCING_WAIT_NV_MASTER,
    APPLY_SYNCING,
    APPLY_SYNCED,
};

void apply_sync_state_trans(enum apply_sync_state_t state);
bool apply_check_syncing();
bool apply_check_unsyncing();
bool apply_check_unsync_blocked();

// only CONSENSUS_L can initiate tws disconnection
void apply_update_unsync_initiator(bool value);
bool apply_check_unsync_initiator();
