/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

int32_t voice_assist_user_init(void)
{
    voice_assist_init();

    voice_assist_dsp_init();

    return 0;
}


int32_t voice_assist_init()
{
#if defined(ANC_ASSIST_ENABLED)
#ifdef VOICE_ASSIST_ANC_STREAM_ENABLED
    app_voice_assist_anc_init();
#endif
#ifdef VOICE_ASSIST_ECNS_STREAM_ENABLED
    app_voice_assist_ecns_stream_init();
#endif
#ifdef VOICE_ASSIST_BES_LOCAL_KWS_STREAM_ENABLED
    app_voice_assist_bes_local_kws_stream_init();
#endif
#ifdef VOICE_ASSIST_DEMO_STREAM_ENABLED
    app_voice_assist_demo_stream_init();
#endif
#ifdef VOICE_ASSIST_VPU_WSD_STANDALONE_STREAM_ENABLED
    app_voice_assist_vpu_wsd_standalone_stream_init();
#endif
#ifdef VOICE_ASSIST_DEMO_AP_STREAM_ENABLED
    app_voice_assist_demo_ap_stream_init();
#endif
#ifdef VOICE_ASSIST_ANC_STREAM_ENABLED
    app_voice_assist_anc_stream_init();
#endif
    app_voice_assist_wd_init();
#ifdef VOICE_ASSIST_PSAP_ENABLED
    app_voice_assist_psap_init();
#endif
#if defined(AUDIO_ADAPTIVE_VOLUME)
    app_voice_assist_adaptive_volume_init();
#endif
#ifdef VOICE_ASSIST_PSAP_SW_ENABLED
    app_voice_assist_psap_sw_init();
#endif
#ifdef VOICE_ASSIST_AUTO_EQ_SELECTION_ENABLED
    app_voice_assist_auto_eq_selection_init();
#endif
#if defined(VOICE_ASSIST_PILOT_ANC_ENABLED)
    app_voice_assist_pilot_anc_init();
#endif
#ifdef VOICE_ASSIST_AI_VOICE_ENABLED
    app_voice_assist_ai_voice_init();
#endif
#if defined(AUDIO_ADAPTIVE_EQ)
    app_voice_assist_adaptive_eq_init();
#endif
#if defined(AUDIO_ADJ_EQ)
    app_voice_assist_adj_eq_init();
#endif
#if defined(VOICE_ASSIST_STERO_WSD_ENABLED)
    app_voice_assist_stereo_wsd_init();
#endif
#if defined(AUDIO_ADJ_EQ_REV)
    app_voice_assist_adj_eq_rev_init();
#endif
#if defined(VOICE_ASSIST_CUSTOM_LEAK_DETECT)
    app_voice_assist_custom_leak_detect_init();
#endif
#if defined(VOICE_ASSIST_PROMPT_LEAK_DETECT_ENABLED)
    app_voice_assist_prompt_leak_detect_init();
#endif
#if defined(VOICE_ASSIST_NOISE_ADAPT_ANC_ENABLED)
    app_voice_assist_noise_adapt_anc_init();
#endif
#if defined(VOICE_ASSIST_ADAPTIVE_MODE_ENABLED)
    app_voice_assist_adaptive_mode_init();
#endif
#if defined(VOICE_ASSIST_FIR_LMS_ENABLED)
    app_voice_assist_fir_lms_init();
#endif
#if defined(VOICE_ASSIST_ONESHOT_ADAPT_ANC_ENABLED)
    app_voice_assist_oneshot_adapt_anc_init();
#endif
#ifdef VOICE_ASSIST_VPU_VAD_ENABLED
    app_voice_assist_vpu_vad_init();
#endif
#ifdef VOICE_ASSIST_CONVERSATION_AWARENESS_ENABLED
    app_voice_assist_conversation_awareness_init();
#endif
#ifdef VOICE_ASSIST_VPU_WSD_ENABLED
    app_voice_assist_vpu_wsd_init();
#endif
#ifdef VOICE_ASSIST_ASC_ENABLED
    app_voice_assist_asc_init();
#endif
#ifdef ANC_APP
    app_voice_assist_anc_sync_init();
#endif

    voice_assist_user_info_t *user_index = app_anc_assist_get_user_index();
    for (uint8_t i=0; i < ANC_ASSIST_USER_MAX ; ++i) {
        if (user_index[i].user_name != NULL) {
            TRACE(0,"[%s] USER_NAME : %s index : %d", __func__, user_index[i].user_name, i);
        }
    }
#endif

    return 0;
}

#include <string.h>
#include "plat_types.h"

int32_t voice_assist_dsp_init()
{
#ifdef VOICE_ASSIST_ANC_DSP_ENABLED
    assist_algo_dsp_init();
#endif

#ifdef VOICE_ASSIST_ECNS_DSP_ENABLED
    app_voice_assist_ecns_dsp_init();
#endif

#ifdef VOICE_ASSIST_BES_LOCAL_KWS_DSP_ENABLED
    app_voice_assist_bes_local_kws_dsp_init();
#endif

#ifdef VOICE_ASSIST_DEMO_DSP_ENABLED
    app_voice_assist_demo_dsp_init();
#endif

#ifdef VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED
    app_voice_assist_vpu_wsd_standalone_dsp_init();
#endif

#ifdef VOICE_ASSIST_DEMO_AP_DSP_ENABLED
    app_voice_assist_demo_ap_dsp_init();
#endif

    return 0;
}
