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
#include "bta_hfp_ag.h"

#include "bts_hfp_api.h"

#include "bts_bt_api.h"


int bta_hfp_ag_register_callbacks(bt_hfp_ag_callback_user_t user, bt_hfp_ag_callbacks_t *callbacks)
{
    bts_hfp_ag_register_callbacks(user, callbacks);
    return 0;
}


int bta_hfp_ag_unregister_callbacks(bt_hfp_ag_callback_user_t user)
{
    bts_hfp_ag_deregister_callbacks(user);
    return 0;
}

int bta_hfp_ag_connect(const bt_bdaddr_t *addr)
{
    return bts_hfp_ag_connect(addr);
}

int bta_hfp_ag_disconnect(const bt_bdaddr_t *addr)
{
    return bts_hfp_ag_disconnect(addr);
}

int bta_hfp_ag_connect_audio_link(const bt_bdaddr_t *addr)
{
    return bts_hfp_ag_connect_audio(addr);
}

int bta_hfp_ag_disconnect_audio_link(const bt_bdaddr_t *addr)
{
    return bts_hfp_ag_disconnect_audio(addr);
}
