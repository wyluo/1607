/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __AUDIO_MC_STREAM_H__
#define __AUDIO_MC_STREAM_H__

#ifdef __cplusplus
extern "C" {
#endif
#include "plat_types.h"
#include "audioflinger.h"

int audio_mc_stream_open(
    enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
    struct AF_STREAM_CONFIG_T *codec_stream_cfg,
    uint8_t *buf, uint32_t buf_size);

int audio_mc_stream_start(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream);

int audio_mc_stream_stop(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream);

int audio_mc_stream_close(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream);

int audio_mc_stream_set_volume(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, uint8_t vol);

int audio_mc_stream_update(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream,
    struct AF_STREAM_CONFIG_T *new_cfg);

#ifdef __cplusplus
}
#endif

#endif /* __AUDIO_MC_STREAM_H__ */
