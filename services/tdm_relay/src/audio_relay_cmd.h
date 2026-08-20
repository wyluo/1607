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
#ifndef __AUDIO_RELAY_CMD_H__
#define __AUDIO_RELAY_CMD_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_aud.h"
#include "app_utils.h"

typedef int32_t (*audio_relay_cmd_common_handler_t)(uint8_t*, uint32_t);

typedef struct {
    audio_relay_cmd_common_handler_t        rcv_cmd_handler;
    audio_relay_cmd_common_handler_t        async_cmd_timeout_handler;
    audio_relay_cmd_common_handler_t        async_rsp_handler;
} audio_relay_cmd_handler_t;

int32_t audio_relay_cmd_register_handler(audio_relay_cmd_handler_t *handler);

int32_t audio_relay_cmd_send_sync_msg(uint8_t *buf, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif
