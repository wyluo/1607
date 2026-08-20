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
#ifndef __AUDIO_RELAY_FRM_DEFS_H__
#define __AUDIO_RELAY_FRM_DEFS_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

#define FRAME_BUFF_MS               (5)

#define CODEC_SAMPLE_RATE           (48000)
#define CODEC_CHAN_NUM              (2)
#define CODEC_FRAME_LEN_SAMP        (CODEC_SAMPLE_RATE / 1000 * FRAME_BUFF_MS)
#define TDM_SAMPLE_RATE             (48000)
#define TDM_FRAME_LEN_SAMP          (TDM_SAMPLE_RATE / 1000 * FRAME_BUFF_MS)
#define TDM_CHAN_NUM                (2)

#ifdef __cplusplus
}
#endif

#endif
