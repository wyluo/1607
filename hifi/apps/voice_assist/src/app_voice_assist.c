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
#include <stddef.h>
#include "hal_trace.h"
#include "app_voice_assist.h"

int32_t voice_assist_dsp_init(void)
{
#ifdef VOICE_ASSIST_DEMO_DSP_ENABLED
    app_voice_assist_demo_dsp_init();
#endif

#ifdef VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED
    app_voice_assist_vpu_wsd_standalone_dsp_init();
#endif

    return 0;
}
