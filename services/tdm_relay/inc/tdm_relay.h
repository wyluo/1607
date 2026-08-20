/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __TDM_RELAY_H__
#define __TDM_RELAY_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_aud.h"

typedef enum {
    TDM_RELAY_ROLE_PRIMARY = 0,
    TDM_RELAY_ROLE_SECONDARY,
    TDM_RELAY_ROLE_QTY
} tdm_relay_role_t;

typedef enum {
    TDM_RELAY_CMD_TYPE_START = 0,
    TDM_RELAY_CMD_TYPE_STOP,
    TDM_RELAY_CMD_TYPE_QTY
} tdm_relay_cmd_type_t;

typedef struct {
    tdm_relay_cmd_type_t    type;
    int32_t                 ret;
} tdm_relay_cmd_t;

int32_t tdm_relay_stream_init(tdm_relay_role_t role);

int32_t tdm_relay_stream_deinit(void);

int32_t tdm_relay_stream_open(void *alloc(uint32_t));

int32_t tdm_relay_stream_start(void);

int32_t tdm_relay_stream_stop(void);

int32_t tdm_relay_stream_close(void);

#ifdef __cplusplus
}
#endif

#endif
