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
#ifndef __PLATFORM_AUDIO_ADAPTER_H__
#define __PLATFORM_AUDIO_ADAPTER_H__
#include "platform_bt_types.h"
#ifdef __cplusplus
extern "C" {
#endif

void custom_audio_chain_start_function_register(void* function);
void custom_audio_chain_stop_function_register(void* function);
void custom_audio_allow_switch_focus_request_callback(void *function);
#ifdef __cplusplus
}
#endif
#endif//__PLATFORM_AUDIO_ADAPTER_H__
