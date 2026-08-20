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

#include "bta_a2dp.h"

/**
 ****************************************************************************************
 *      ____ _____  _         _    ____  ____  ____    ____  ____   ____
 *     | __ )_   _|/ \       / \  |___ \|  _ \|  _ \  / ___||  _ \ / ___|
 *     |  _ \ | | / _ \     / _ \   __) | | | | |_) | \___ \| |_) | |
 *     | |_) || |/ ___ \   / ___ \ / __/| |_| |  __/   ___) |  _ <| |___
 *     |____/ |_/_/   \_\ /_/   \_\_____|____/|_|     |____/|_| \_\\____|
 *
 ****************************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

int bta_a2dp_src_register_callbacks(bt_a2dp_src_callback_user_t user, bt_a2dp_src_callbacks_t *callbacks);
int bta_a2dp_src_unregister_callbacks(bt_a2dp_src_callback_user_t user);

int bta_a2dp_src_connect(const bt_bdaddr_t *addr);
int bta_a2dp_src_disconnect(const bt_bdaddr_t *addr);

int bta_a2dp_src_start_stream(const bt_bdaddr_t *addr);
int bta_a2dp_src_suspend_stream(const bt_bdaddr_t *addr);

#ifdef __cplusplus
}
#endif
