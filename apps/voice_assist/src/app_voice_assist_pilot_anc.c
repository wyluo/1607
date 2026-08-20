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
#ifdef VOICE_ASSIST_PILOT_ANC_ENABLED
#include <string.h>
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "anc_assist.h"
#include "app_anc.h"
#include "app_anc_assist.h"
#include "app_voice_assist_anc_assist.h"
#include "app_voice_assist_pilot_anc.h"
#include "cmsis_os.h"

#define ANC_ASSIST_TIMING_PEROID_MS (1000 * 20)

static uint32_t _index;
static const uint8_t* const user_name = (const uint8_t*)"pilot_anc";

static void pilot_anc_handler(void const *param);
osTimerDef(pilot_anc, pilot_anc_handler);
static osTimerId pilot_anc_id = NULL;
static void pilot_anc_handler(void const *param)
{
	TRACE(0, "[%s]", __FUNCTION__);

	if (app_anc_work_status()) {
		app_voice_assist_pilot_anc_open();
	}
}

static void app_voice_assist_pilot_anc_checker_start(void)
{
    pilot_anc_id = osTimerCreate(osTimer(pilot_anc), osTimerPeriodic, NULL);
    if (pilot_anc_id != NULL) {
        osTimerStart(pilot_anc_id, ANC_ASSIST_TIMING_PEROID_MS);
    }
}

static int32_t last_stop_flag = 0;

static uint32_t _voice_assist_pilot_anc_callback(anc_assist_frame_data_t *buf);


int32_t app_voice_assist_pilot_anc_open(void)
{
    app_anc_assist_open(_index);
    assist_enable_algo(_index, ASSIST_ALGO_PILOT);
    app_voice_assist_open_anc_assist(_index);

    // need a ctrl cmd sync the below cfg
    // AncAssistConfig *cfg = app_voice_assist_get_anc_cfg();
    // cfg->pilot_cfg.adaptive_anc_en = 1;
    // cfg->pilot_cfg.playback_ms = 10000;
    // cfg->pilot_cfg.wd_en = 0;
    // cfg->pilot_cfg.custom_leak_detect_en = 0;

    last_stop_flag = 0;

    return 0;
}

int32_t app_voice_assist_pilot_anc_close(void)
{
    app_anc_assist_close(_index);
    assist_disable_algo(_index, ASSIST_ALGO_PILOT);
    app_voice_assist_close_anc_assist(_index);

    return 0;
}

extern int32_t get_pilot_stop_flag(void);

static uint32_t _voice_assist_pilot_anc_callback(anc_assist_frame_data_t *buf)
{
    // TRACE(0, "[%s] len = %d", __func__, len);
    static const uint8_t* const ptr_name = (const uint8_t*)"anc";
    AncAssistRes *assist_res = ((voice_anc_msg_t *)voice_assist_get_user_ptr(ptr_name))->res;
    ASSERT(assist_res != NULL, "[%s] assist_res is NULL", __func__);

    // close pilot anc when pilot stops
    if (last_stop_flag == 0 && get_pilot_stop_flag()) {
        TRACE(0, "[%s] pilot finished, %d/%d", __FUNCTION__, last_stop_flag, get_pilot_stop_flag());
        app_voice_assist_pilot_anc_close();
    }

    if (assist_res->curve_changed[0] == 1 && assist_res->curve_id[0] == ANC_ASSIST_ALGO_ID_PILOT) {
        TRACE(0,"!!!!!!!!!!!!!!!!!!!!!!!! current state is %d",assist_res->curve_index[0]);
    }

    last_stop_flag = get_pilot_stop_flag();

    return 0;
}

anc_assist_user_mic_cfg_t app_voice_assist_pilot_anc_get_mic_cfg(void)
{
    uint32_t pilot_anc_mic_map = 0;
    anc_assist_user_mic_cfg_t pilot_anc_mic_cfg;

    pilot_anc_mic_map |= ANC_FB_MIC_CH_L | ANC_REF_MIC_CH_L;
#if !defined(IBRT)
    pilot_anc_mic_map |= ANC_FB_MIC_CH_R;
#endif
  //  TRACE(0, "[%s] ANC_ASSIST_USER_PILOT_ANC", __func__);

    pilot_anc_mic_cfg.mic_ch_map = pilot_anc_mic_map;
    pilot_anc_mic_cfg.fs = 16000;

    return pilot_anc_mic_cfg;
}

static const voice_assist_algo_callback_t voice_assist_pilot_anc_algo = {
    .cap_process = _voice_assist_pilot_anc_callback,
};

static const voice_assist_stream_callback_t voice_assist_pilot_anc_stream = {
    .get_mic_cfg = app_voice_assist_pilot_anc_get_mic_cfg,
};

int32_t app_voice_assist_pilot_anc_init(void)
{
    _index = app_voice_assist_stream_register(user_name, &voice_assist_pilot_anc_stream, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_pilot_anc_algo);
    app_voice_assist_pilot_anc_checker_start();

    return 0;
}
#endif
