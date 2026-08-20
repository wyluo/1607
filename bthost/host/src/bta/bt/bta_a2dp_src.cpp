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
#include "bta_a2dp_src.h"

#include "bts_a2dp_api.h"

#include "bts_bt_api.h"


int bta_a2dp_src_register_callbacks(bt_a2dp_src_callback_user_t user, bt_a2dp_src_callbacks_t *callbacks)
{
    bts_a2dp_src_register_callbacks(user, callbacks);
    return 0;
}

int bta_a2dp_src_unregister_callbacks(bt_a2dp_src_callback_user_t user)
{
    bts_a2dp_src_deregister_callbacks(user);
    return 0;
}

int bta_a2dp_src_connect(const bt_bdaddr_t *addr)
{
    return bts_a2dp_src_connect(addr);
}

int bta_a2dp_src_disconnect(const bt_bdaddr_t *addr)
{
    return bts_a2dp_src_disconnect(addr);
}

int bta_a2dp_src_start_stream(const bt_bdaddr_t *addr)
{
    return bts_a2dp_src_stream_start(addr);
}

int bta_a2dp_src_suspend_stream(const bt_bdaddr_t *addr)
{
    return bts_a2dp_src_stream_suspend(addr);
}
