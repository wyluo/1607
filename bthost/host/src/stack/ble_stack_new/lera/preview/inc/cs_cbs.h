/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __CHANNEL_SOUNDING_CALLBACKS_H__
#define __CHANNEL_SOUNDING_CALLBACKS_H__

#include "cs_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct cs_result {
    uint16_t connhdl;
    uint8_t config_id;
    const cs_sub_res_t *p_sub_res;
} cs_result_t;

typedef void (*cs_connected_cb_t)(void *ctx, uint16_t connhdl);
typedef void (*cs_disconnected_cb_t)(void *ctx, uint16_t connhdl);
typedef void (*cs_configured_cb_t)(void *ctx, cs_configure_t *p_configured);
typedef void (*cs_on_result_cb_t)(void *ctx, cs_result_t *p_result);

typedef struct cs_callbacks
{
    cs_connected_cb_t connected;
    cs_disconnected_cb_t disconnected;
    cs_configured_cb_t configured;
    cs_on_result_cb_t on_result;
} cs_callbacks_t;

typedef uint32_t cs_cbs_hdl_t;
#define CS_HDL_INVALID        0xFFFFFFFF

cs_cbs_hdl_t cs_register_callbacks(const cs_callbacks_t *p_cbs, void *ctx);
int cs_unregister_callbacks(cs_cbs_hdl_t hdl);

#ifdef __cplusplus
}
#endif

#endif
