/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __PLATFORM_AUDIO_TYPES_H__
#define __PLATFORM_AUDIO_TYPES_H__

#include "platform_bt_types.h"
#include "platform_audio_types.h"

#if defined(__cplusplus)
extern "C" {
#endif

typedef enum {
    CUSTOM_AUDIO_PROFILE_NONE       = 0,
    CUSTOM_AUDIO_PROFILE_A2DP       = 1,
    CUSTOM_AUDIO_PROFILE_LE_UNICAST = 2,
    CUSTOM_AUDIO_PROFILE_LE_BROCAST = 3,
    CUSTOM_AUDIO_PROFILE_HFP        = 4,
    CUSTOM_AUDIO_PROFILE_USB        = 5,
    CUSTOM_AUDIO_PROFILE_LINE_IN    = 6,
    CUSTOM_AUDIO_PROFILE_LOCAL      = 7,
    CUSTOM_AUDIO_PROFILE_MAX
} custom_base_audio_protocol_type_e;

typedef bool (*sdk_custom_allow_focus_switch)(custom_base_bt_std_addr_t* addr);
typedef void (*custom_report_bt_stream_start_callback_t)(custom_base_bt_std_addr_t addr, custom_base_audio_protocol_type_e type);
typedef void (*custom_report_bt_stream_stop_callback_t)(custom_base_bt_std_addr_t addr, custom_base_audio_protocol_type_e type);
#ifdef __cplusplus
}
#endif

#endif//__PLATFORM_AUDIO_TYPES_H__
