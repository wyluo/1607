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
#ifndef __AUDIO_RELAY_H__
#define __AUDIO_RELAY_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_aud.h"
#include "app_utils.h"

#define CODEC_STREAM_ID     AUD_STREAM_ID_0
#define TDM_STREAM_ID       AUD_STREAM_ID_3

typedef enum {
    AUDIO_RELAY_ROLE_PRIMARY = 0,
    AUDIO_RELAY_ROLE_SECONDARY,
    AUDIO_RELAY_ROLE_QTY
} audio_relay_role_t;

typedef enum {
    AUDIO_RELAY_MODE_TDM = 0,
    AUDIO_RELAY_MODE_QTY
} audio_relay_mode_t;

typedef void *(*audio_sync_alloc_t)(uint32_t);

// Set role before call any other API
int32_t audio_relay_set_role(audio_relay_role_t role);
bool audio_relay_role_is_primary(void);
bool audio_relay_role_is_secondary(void);

audio_relay_mode_t audio_relay_get_mode(void);

int32_t audio_relay_init(audio_relay_mode_t mode, audio_sync_alloc_t alloc);
int32_t audio_relay_deinit(void);

int32_t audio_relay_open(void);
int32_t audio_relay_close(void);
int32_t audio_relay_start(void);
int32_t audio_relay_stop(void);

#ifdef __cplusplus
}
#endif

#endif
