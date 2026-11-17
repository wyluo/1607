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
#ifndef __APP_VOICE_ASSIST_H__
#define __APP_VOICE_ASSIST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#ifdef VOICE_ASSIST_DEMO_DSP_ENABLED
#include "app_voice_assist_demo.h"
#endif

#ifdef VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED
#include "app_voice_assist_vpu_wsd_standalone.h"
#endif

int32_t voice_assist_dsp_init(void);

#ifdef __cplusplus
}
#endif

#endif
