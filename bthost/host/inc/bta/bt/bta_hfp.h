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

#include "bt_hfp_types.h"
#include "bta_types.h"

/**
 ****************************************************************************************
 *      ____ _____  _      _   _ _____ ____
 *     | __ )_   _|/ \    | | | |  ___|  _ \
 *     |  _ \ | | / _ \   | |_| | |_  | |_) |
 *     | |_) || |/ ___ \  |  _  |  _| |  __/
 *     |____/ |_/_/   \_\ |_| |_|_|   |_|
 *
 ****************************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    BTA_HFP_SLC_DISCONNECTED = 0,
    BTA_HFP_CLOSED           = 1,
    BTA_HFP_SCO_CLOSED       = 2,
    BTA_HFP_PENDING          = 3,
    BTA_HFP_SLC_OPEN         = 4,
    BTA_HFP_NEGOTIATE        = 5,
    BTA_HFP_CODEC_CONFIGURED = 6,
    BTA_HFP_SCO_OPEN         = 7,
    BTA_HFP_INCOMING_CALL    = 8,
    BTA_HFP_OUTGOING_CALL    = 9,
    BTA_HFP_RING_INDICATION  = 10,
} bta_hfp_state_t;


typedef enum
{
    BTA_NO_CALL             = 0,
    BTA_CALL_ACTIVE         = 1,
    BTA_CALL_HOLD           = 2,
    BTA_SETUP_INCOMMING     = 3,
    BTA_SETUP_OUTGOING      = 4,
    BTA_SETUP_ALERT         = 5,
} bta_call_status_t;

#ifdef __cplusplus
}
#endif
