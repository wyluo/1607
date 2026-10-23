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
#include "bt_base_types.h"

typedef enum {
    BT_AUDIO_UNKNOWN = 0,
    /* Usage value to use when the usage is media, such as music.*/
    BT_AUDIO_MEDIA,
    /* Usage value to use when the usage is voice communications, such as AI VOICE */
    BT_AUDIO_AI_VOICE,
    BT_AUDIO_CALL,
    BT_AUDIO_RINGTONE,
    BT_AUDIO_FLEXIBLE,
    BT_AUDIO_BIS,
    BT_AUDIO_MAX,
} bt_audio_focus_type_t;

typedef enum {
    BTA_FOCUS_GAIN = 1,
    BTA_FOCUS_GAIN_TRANSIENT = 2,
    BTA_FOCUS_GAIN_TRANSIENT_MAY_DUCK = 3,
} bta_focus_grant_t;

typedef enum {
    BTA_UNDEFINED = 0,
    BTA_AUDIO_BT,
    BTA_AUDIO_LEA,
    BTA_AUDIO_WALKIE_TALKIE,
    BTA_AUDIO_BIS_TRANSPORT,
    BTA_AUDIO_LOCAL_AUDIO,
    BTA_AUDIO_PROMPT,
    BTA_AUDIO_UNSPECIFIED,
    BTA_AUDIO_USER,
    BTA_AUDIO_NUM,
} bta_audio_type_t;

typedef void (*bta_audio_listener)(uint8_t device_id, uint8_t media_type, int audio_focus_change);
typedef bool (*cust_base_allow_focus_switch)(bt_bdaddr_t *addr, bta_audio_type_t audio_type, bt_audio_focus_type_t media_type);

typedef struct {
    bt_bdaddr_t device_addr;
    bta_audio_type_t audio_type;
    bta_focus_grant_t focus_request_type;
    bta_audio_listener listener;
} bta_focus_info_t;

