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

#include "bta_types.h"
#include "bta_hfp.h"

/**
 ****************************************************************************************
 *      ____ _____  _      _   _ _____ ____       _    ____
 *     | __ )_   _|/ \    | | | |  ___|  _ \     / \  / ___|
 *     |  _ \ | | / _ \   | |_| | |_  | |_) |   / _ \| |
 *     | |_) || |/ ___ \  |  _  |  _| |  __/   / ___ \ |_| |
 *     |____/ |_/_/   \_\ |_| |_|_|   |_|     /_/   \_\____|
 *
 ****************************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

int bta_hfp_ag_register_callbacks(bt_hfp_ag_callback_user_t user, bt_hfp_ag_callbacks_t *callbacks);
int bta_hfp_ag_unregister_callbacks(bt_hfp_ag_callback_user_t user);

int bta_hfp_ag_connect(const bt_bdaddr_t *addr);

int bta_hfp_ag_disconnect(const bt_bdaddr_t *addr);

int bta_hfp_ag_connect_audio_link(const bt_bdaddr_t *addr);

int bta_hfp_ag_disconnect_audio_link(const bt_bdaddr_t *addr);

#ifdef __cplusplus
}
#endif
