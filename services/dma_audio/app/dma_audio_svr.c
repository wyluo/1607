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
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "string.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_aud.h"
#include "stream_dma_rpc.h"
#include "dma_audio_host.h"
#include "dma_audio_def.h"
#include "dma_audio_svr.h"
#ifdef DMA_AUDIO_TEST
#include "dma_audio_test.h"
#endif

static int daud_click_state = 0;

int dma_audio_svr_start(enum DAUD_DSP_CORE_T dsp_core, int start);

int dma_audio_svr_open(int op_flag, const void *param[])
{
    int r = 0;

    dma_audio_init();

    if (op_flag & DAUD_OP_FLAG_SUBSYS) {
#ifdef NOAPP
        TRACE(0, "[%s]: skip server start for NOAPP", __func__);
#else
        enum DAUD_DSP_CORE_T dsp_core = daud_dsp_core_get();
        r = dma_audio_svr_start(dsp_core, 1);
#endif
    }
    if (op_flag & DAUD_OP_FLAG_APP) {
        struct DAUD_STREAM_CONFIG_T *cap_cfg = NULL;
        struct DAUD_STREAM_CONFIG_T *play_cfg = NULL;
        if (param) {
            cap_cfg = (struct DAUD_STREAM_CONFIG_T *)param[0];
            play_cfg = (struct DAUD_STREAM_CONFIG_T *)param[1];
        }
        dma_audio_on(true, cap_cfg, play_cfg);
    }

    TRACE(0, "[%s]: done, r=%d", __func__, r);
    return r;
}

int dma_audio_svr_close(int op_flag)
{
    int r = 0;

    if (op_flag & DAUD_OP_FLAG_APP) {
        dma_audio_on(false, NULL, NULL);
    }
    if (op_flag & DAUD_OP_FLAG_SUBSYS) {
#ifdef NOAPP
        TRACE(0, "[%s]: skip server stop for NOAPP", __func__);
#else
        enum DAUD_DSP_CORE_T dsp_core = daud_dsp_core_get();
        r = dma_audio_svr_start(dsp_core, 0);
#endif
    }
    TRACE(0, "[%s]: done, r=%d", __func__, r);
    return r;
}

static void dma_audio_normal_key_click(void)
{
    int flag = DAUD_OP_FLAG_SUBSYS | DAUD_OP_FLAG_APP;

    daud_click_state ^= 1;

    if (daud_click_state) {
        dma_audio_svr_open(flag, NULL);
    } else {
        dma_audio_svr_close(flag);
    }
}

static void dma_audio_normal_key_on(void)
{
    int flag = DAUD_OP_FLAG_SUBSYS | DAUD_OP_FLAG_APP;

    daud_click_state = 1;
    dma_audio_svr_open(flag, NULL);
}

static void dma_audio_normal_key_off(void)
{
    int flag = DAUD_OP_FLAG_SUBSYS | DAUD_OP_FLAG_APP;

    daud_click_state = 0;
    dma_audio_svr_close(flag);
}

void dma_audio_key_click(enum DAUD_KEY_CODE_T code)
{
    if (code == DAUD_KEY_NORMAL) {
        dma_audio_normal_key_click();
    }
}

static void dma_audio_key_onoff(enum DAUD_KEY_CODE_T code, int on)
{
    switch (code) {
    case DAUD_KEY_NORMAL:
        if (on) {
            dma_audio_normal_key_on();
        } else {
            dma_audio_normal_key_off();
        }
        break;
#ifdef DMA_AUDIO_TEST
    case DAUD_KEY_TEST_LOOP:
        if (on) {
            dma_audio_app_test_by_cmd(DMA_AUD_TEST_CMD_ADDA_LOOP_ON);
        } else {
            dma_audio_app_test_by_cmd(DMA_AUD_TEST_CMD_ADDA_LOOP_OFF);
        }
        break;
    case DAUD_KEY_TEST_PLAY1:
        if (on) {
            dma_audio_app_test_by_cmd(DMA_AUD_TEST_CMD_PLAYBACK1_ON);
        } else {
            dma_audio_app_test_by_cmd(DMA_AUD_TEST_CMD_PLAYBACK1_OFF);
        }
        break;
    case DAUD_KEY_TEST_PLAY2:
        if (on) {
            dma_audio_app_test_by_cmd(DMA_AUD_TEST_CMD_PLAYBACK2_ON);
        } else {
            dma_audio_app_test_by_cmd(DMA_AUD_TEST_CMD_PLAYBACK2_OFF);
        }
        break;
    case DAUD_KEY_TEST_CAP1:
        if (on) {
            dma_audio_app_test_by_cmd(DMA_AUD_TEST_CMD_CAPTURE1_ON);
        } else {
            dma_audio_app_test_by_cmd(DMA_AUD_TEST_CMD_CAPTURE1_OFF);
        }
        break;
#endif
    default:
        TRACE(1, "[%s]: unkonwn key=%d", __func__, code);
        break;
    }
}

void dma_audio_key_on(enum DAUD_KEY_CODE_T code)
{
    dma_audio_key_onoff(code, 1);
}

void dma_audio_key_off(enum DAUD_KEY_CODE_T code)
{
    dma_audio_key_onoff(code, 0);
}
