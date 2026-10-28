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
#ifndef __APP_ASSIST_ANC_H__
#define __APP_ASSIST_ANC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

int32_t voice_assist_user_init(void);

#if defined(ANC_ASSIST_ENABLED)
#include "app_anc_assist.h"
#ifdef VOICE_ASSIST_ANC_STREAM__ENABLED
#include "app_voice_assist_anc_assist.h"
#endif
#if defined(VOICE_ASSIST_ECNS_STREAM_ENABLED)
#include "app_voice_assist_ecns.h"
#endif
#ifdef VOICE_ASSIST_BES_LOCAL_KWS_STREAM_ENABLED
#include "app_voice_assist_bes_local_kws.h"
#endif
#ifdef VOICE_ASSIST_DEMO_STREAM_ENABLED
#include "app_voice_assist_demo.h"
#endif
#ifdef VOICE_ASSIST_VPU_WSD_STANDALONE_STREAM_ENABLED
#include "app_voice_assist_vpu_wsd_standalone.h"
#endif
#ifdef VOICE_ASSIST_DEMO_AP_STREAM_ENABLED
#include "app_voice_assist_demo_ap.h"
#endif
#include "app_voice_assist_ai_voice.h"
#include "app_voice_assist_wd.h"
#include "app_voice_assist_anc.h"
#include "app_voice_assist_pilot_anc.h"
#include "app_voice_assist_custom_leak_detect.h"
#include "app_voice_assist_prompt_leak_detect.h"
#include "app_voice_assist_noise_adapt_anc.h"
#include "app_voice_assist_oneshot_adapt_anc.h"
#include "app_voice_assist_anc_assist.h"
#include "app_voice_assist_auto_eq_selection.h"
#include "app_voice_assist_psap.h"
#include "app_voice_assist_psap_sw.h"
#include "app_voice_assist_fir_lms.h"
#ifdef ANC_APP
#include "app_voice_assist_anc_sync.h"
#endif
#if defined(AUDIO_ADAPTIVE_EQ)
#include "app_voice_assist_adaptive_eq.h"
#endif
#if defined(VOICE_ASSIST_STERO_WSD_ENABLED)
#include "app_voice_assist_stereo_wsd.h"
#endif
#if defined(AUDIO_ADJ_EQ)
#include "app_voice_assist_adj_eq.h"
#endif
#if defined(VOICE_ASSIST_VPU_VAD_ENABLED)
#include "app_voice_assist_vpu_vad.h"
#endif
#if defined(VOICE_ASSIST_CONVERSATION_AWARENESS_ENABLED)
#include "app_voice_assist_conversation_awareness.h"
#endif
#if defined(AUDIO_ADJ_EQ_REV)
#include "app_voice_assist_adj_eq_rev.h"
#endif
#if defined(VOICE_ASSIST_VPU_WSD_ENABLED)
#include "app_voice_assist_vpu_wsd.h"
#endif
#if defined(VOICE_ASSIST_ASC_ENABLED)
#include "app_voice_assist_asc.h"
#endif
#if defined(VOICE_ASSIST_ADAPTIVE_MODE_ENABLED)
#include "app_voice_assist_adaptive_mode.h"
#endif
#if defined(AUDIO_ADAPTIVE_VOLUME)
#include "app_voice_assist_adaptive_volume.h"
#endif
#endif
int32_t voice_assist_init();

#ifdef VOICE_ASSIST_ANC_DSP_ENABLED
#include "app_voice_assist_anc_assist.h"
#endif
#ifdef VOICE_ASSIST_BES_LOCAL_KWS_DSP_ENABLED
#include "app_voice_assist_bes_local_kws.h"
#endif
#ifdef VOICE_ASSIST_ECNS_DSP_ENABLED
#include "app_voice_assist_ecns.h"
#endif
#ifdef VOICE_ASSIST_DEMO_DSP_ENABLED
#include "app_voice_assist_demo.h"
#include "app_voice_assist_demo_ap.h"
#endif
#ifdef VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED
#include "app_voice_assist_vpu_wsd_standalone.h"
#endif
int32_t voice_assist_dsp_init();

#ifdef __cplusplus
}
#endif

#endif