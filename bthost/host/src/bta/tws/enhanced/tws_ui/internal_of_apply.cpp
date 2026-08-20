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

#include "internal_of_apply.h"

#include "bthost_logger.h"

static enum apply_sync_state_t g_sync_state;
static bool g_unsync_initiator;

void apply_sync_state_trans(enum apply_sync_state_t state)
{
    LOG_I("apply: sync_state %d -> %d", g_sync_state, state);
    g_sync_state = state;
}

enum apply_sync_state_t get_apply_sync_state()
{
    return g_sync_state;
}

bool apply_check_syncing()
{
    return APPLY_SYNCING == g_sync_state;
}

bool apply_check_unsyncing()
{
    return APPLY_UNSYNCING == g_sync_state ||
           APPLY_UNSYNCING_WAIT_NV_MASTER == g_sync_state;
}

bool apply_check_unsync_blocked()
{
    return APPLY_UNSYNCING_WAIT_NV_MASTER == g_sync_state;
}

void apply_update_unsync_initiator(bool value)
{
    g_unsync_initiator = value;
}

bool apply_check_unsync_initiator()
{
    return g_unsync_initiator;
}
