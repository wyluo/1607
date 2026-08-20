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

#pragma once

#include "cmsis_os2.h"
#include "bta_normal_ux_api.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint32_t pairing_timeout_value;

    uint16_t open_reconnect_mobile_max_times;
} app_speaker_attributes_t;

typedef enum
{
    APP_SPEAKER_OPEN = 0,
    APP_SPEAKER_CLOSE,
} app_speaker_box_event_t;

void app_bta_init(void);
bool app_bta_bootmode_handler(void);

void app_bta_box_event_entry(app_speaker_box_event_t event);

#ifdef __cplusplus
}
#endif
