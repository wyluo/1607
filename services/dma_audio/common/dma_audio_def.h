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
#ifndef __DMA_AUDIO_DEF_H__
#define __DMA_AUDIO_DEF_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_aud.h"
#include "hal_sysfreq.h"

/* The DMA audio stream ID value */
#define DAUD_STREAM_ID              (AUD_STREAM_ID_4)

/* The DMA normal stream ID value */
#define DAUD_NORM_STREAM_ID         (AUD_STREAM_ID_1)

/* The DMA audio stream fade default time */
#ifndef DAUD_STREAM_FADE_MS
#define DAUD_STREAM_FADE_MS         (20)
#endif

#ifndef DAUD_STREAM_FADE_OUT_EXT_MS
#define DAUD_STREAM_FADE_OUT_EXT_MS (10)
#endif

/* The DMA audio stream skip fade default time */
#define DAUD_STREAM_SKIP_FADE_MS    (100)

#ifndef DAUD_ADDA_INTV_US
#define DAUD_ADDA_INTV_US           (0)
#endif

/* DMA audio DSP clock user */
#define DAUD_FREQ_USER       (HAL_SYSFREQ_USER_APP_1)

/* DMA audio DSP clock frequency */
#if (DAUD_DSP_MHZ == 24)
#define DAUD_FREQ_CLOCK      (HAL_CMU_FREQ_24M)
#elif (DAUD_DSP_MHZ == 26)
#define DAUD_FREQ_CLOCK      (HAL_CMU_FREQ_26M)
#elif (DAUD_DSP_MHZ == 48)
#define DAUD_FREQ_CLOCK      (HAL_CMU_FREQ_48M)
#elif (DAUD_DSP_MHZ == 52)
#define DAUD_FREQ_CLOCK      (HAL_CMU_FREQ_52M)
#elif (DAUD_DSP_MHZ == 96)
#define DAUD_FREQ_CLOCK      (HAL_CMU_FREQ_96M)
#elif (DAUD_DSP_MHZ == 104)
#define DAUD_FREQ_CLOCK      (HAL_CMU_FREQ_104M)
#elif (DAUD_DSP_MHZ == 192)
#define DAUD_FREQ_CLOCK      (HAL_CMU_FREQ_192M)
#elif (DAUD_DSP_MHZ == 208)
#define DAUD_FREQ_CLOCK      (HAL_CMU_FREQ_208M)
#else
#define DAUD_FREQ_CLOCK      (HAL_CMU_FREQ_208M)
#endif

/* DMA audio host APP clock frequency */
#if (DAUD_APP_MHZ == 24)
#define DAUD_HOST_FREQ_CLOCK (HAL_CMU_FREQ_24M)
#elif (DAUD_APP_MHZ == 26)
#define DAUD_HOST_FREQ_CLOCK (HAL_CMU_FREQ_26M)
#elif (DAUD_APP_MHZ == 48)
#define DAUD_HOST_FREQ_CLOCK (HAL_CMU_FREQ_48M)
#elif (DAUD_APP_MHZ == 52)
#define DAUD_HOST_FREQ_CLOCK (HAL_CMU_FREQ_52M)
#elif (DAUD_APP_MHZ == 96)
#define DAUD_HOST_FREQ_CLOCK (HAL_CMU_FREQ_96M)
#elif (DAUD_APP_MHZ == 104)
#define DAUD_HOST_FREQ_CLOCK (HAL_CMU_FREQ_104M)
#elif (DAUD_APP_MHZ == 192)
#define DAUD_HOST_FREQ_CLOCK (HAL_CMU_FREQ_192M)
#elif (DAUD_APP_MHZ == 208)
#define DAUD_HOST_FREQ_CLOCK (HAL_CMU_FREQ_208M)
#else
#define DAUD_HOST_FREQ_CLOCK (HAL_CMU_FREQ_26M)
#endif

/* DMA audio APP clock user */
#ifdef NOAPP
#define DAUD_HOST_FREQ_USER  (HAL_SYSFREQ_USER_APP_1)
#else
#define DAUD_HOST_FREQ_USER  (APP_SYSFREQ_USER_PSAP_SW)
#endif

#ifdef __cplusplus
}
#endif

#endif

