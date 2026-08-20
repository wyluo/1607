/****************************************************************************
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

#include "bt_a2dp_types.h"
#include "bta_types.h"

/**
 ****************************************************************************************
 *      ____ _____  _         _    ____  ____  ____
 *     | __ )_   _|/ \       / \  |___ \|  _ \|  _ \
 *     |  _ \ | | / _ \     / _ \   __) | | | | |_) |
 *     | |_) || |/ ___ \   / ___ \ / __/| |_| |  __/
 *     |____/ |_/_/   \_\ /_/   \_\_____|____/|_|
 *
 ****************************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    BTA_A2DP_IDLE             = 0,
    BTA_A2DP_CODEC_CONFIGURED = 1,
    BTA_A2DP_OPEN             = 2,
    BTA_A2DP_STREAMING        = 3,
    BTA_A2DP_CLOSED           = 4,
} bta_a2dp_state_t;

#ifdef __cplusplus
}
#endif
