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

#ifndef __EAUDIO_H__
#define __EAUDIO_H__

#include "eaudio_defines.h"
#include "eaudio_track.h"
#include "eaudio_stream.h"
#include "eaudio_device.h"

// platform
#include "hal_trace.h"

#if defined(__cplusplus)
extern "C" {
#endif

#define EAUDIO_LOGD(...) TRACE(2,__VA_ARGS__)
#define EAUDIO_ASSERT(cond,...) ASSERT(cond,__VA_ARGS__)

// eaudio API
int eaudio_init(void);
int eaudio_open(void);
int eaudio_close(void);
int eaudio_device_update(eaudio_device_type_t devices, int is_plug_in);

// track API
int eaudio_track_free(eaudio_track_t *track);
int eaudio_track_stop(eaudio_track_t *track);
int eaudio_track_start(eaudio_track_t *track);
const char *eaudio_track_event_2_str(eaudio_track_event_t event);
int eaudio_track_write(eaudio_track_t *track, unsigned char *buff, unsigned int buff_len);
eaudio_track_t *eaudio_track_alloc(eaudio_track_param_t *param, eaudio_track_callback_t cb, void *data);

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_H__ */