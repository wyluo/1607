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

#ifndef __EAUDIO_DEVICE_A2DP_SOURCE_THREAD_DELAY_H__
#define __EAUDIO_DEVICE_A2DP_SOURCE_THREAD_DELAY_H__

#include "eaudio_device.h"
#include "bt_service.h"

#if defined(__cplusplus)
extern "C" {
#endif

extern eaudio_device_t eaudio_device_a2dp_source_thread_delay;

// backend API
int eaudio_device_astd_set_a2dp_source(bts_a2dp_source_t *source);
int eaudio_device_astd_reconfig_a2dp_source(bts_a2dp_source_t *source, int sample_rate, int channel_bum, int bits);

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_DEVICE_H__ */