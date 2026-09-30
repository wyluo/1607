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
#include "plat_types.h"
#include "hal_trace.h"
#include "stream_mcps.h"
#include "app_mcpp_algo.h"
#include "app_utils.h"
#include "hal_timer.h"
/***************************fir lms***************************/
#ifdef VOICE_ASSIST_ASC_ENABLED
#include "app_voice_assist_asc.h"
#include "voice_assist_asc_mcpp.h"
#include "nn_asc.h"

#define ASC_SAMPLE_RATE (VOICE_ASSIST_ASC_SAMPLE_RATE)
#define ASC_FRAME_LEN (VOICE_ASSIST_ASC_BLOCK_SIZE)

#define HEAP_BUFF_SIZE  (1024 * 147)
#define EXT_HEAP_ENABLE_MULTI_HEAP
static __attribute__((__aligned__(4))) uint8_t asc_ext_heap_buff[HEAP_BUFF_SIZE];
#include "ext_heap.h"

static SpeechNNAscState *asc_st = NULL;
static AscMode last_asc_mode_res = ASC_MODE_QTY;
static ASC_MCPP_INTERACT_DATA_T interact_data;

static uint32_t POSSIBLY_UNUSED codec_capture_cnt = 0;

static uint32_t POSSIBLY_UNUSED Commute_cnt = 0;
static uint32_t POSSIBLY_UNUSED Non_Commute_cnt = 0;
static uint32_t POSSIBLY_UNUSED Indoor_cnt = 0;
static uint32_t POSSIBLY_UNUSED Outdoor_cnt = 0;
static uint32_t POSSIBLY_UNUSED Shopping_Mall_cnt = 0;
static uint32_t POSSIBLY_UNUSED Default_cnt = 0;


static APP_MCPP_STREAM_PCM_INFO_T g_capture_cfg = {0};
static int32_t algo_process_voice_assist_asc_open(APP_MCPP_STREAM_PCM_INFO_T *alg_cfg)
{
    app_sysfreq_req(APP_SYSFREQ_USER_ASC, APP_SYSFREQ_104M);

    g_capture_cfg = *alg_cfg;
    uint32_t sample_rate = g_capture_cfg.in.sample_rate;
    uint32_t frame_len = g_capture_cfg.in.algo_frame_len;
    uint32_t channel_num = g_capture_cfg.in.channel_num;

    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mic_num=%d", __func__, sample_rate, frame_len, channel_num);

    ASSERT(sample_rate == ASC_SAMPLE_RATE, "[%s] sample_rate(%d) != %d", __func__, sample_rate, ASC_SAMPLE_RATE);
    ASSERT(frame_len % ASC_FRAME_LEN == 0, "[%s] frame_len(%d) %% %d != 0", __func__, frame_len, ASC_FRAME_LEN);

    ext_heap_init(asc_ext_heap_buff);
    asc_st = speech_asc_create(sample_rate, 250, &ext_allocator);
    last_asc_mode_res = ASC_MODE_QTY;

#if defined(CALC_MIPS_CNT_THD_MS)
    float frame_ms = (float)(frame_len * 1000) / (float)sample_rate;
    stream_mcps_start("ASC", frame_ms, CALC_MIPS_CNT_THD_MS);
    TRACE(4, "[%s] sample rate=%d, frams ms=%.2f, cnt_ms=%d", __func__,
                        sample_rate, (double)frame_ms, CALC_MIPS_CNT_THD_MS);
#endif

    codec_capture_cnt = 0;

    Commute_cnt = 0;
    Non_Commute_cnt = 0;
    Indoor_cnt = 0;
    Outdoor_cnt = 0;
    Shopping_Mall_cnt = 0;
    Default_cnt = 0;

    return 0;
}

static int32_t algo_process_voice_assist_asc_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    speech_asc_destroy(asc_st);
    ext_heap_deinit();
    asc_st = NULL;
    last_asc_mode_res = ASC_MODE_QTY;

    app_sysfreq_req(APP_SYSFREQ_USER_ASC, APP_SYSFREQ_32K);

#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_stop("ASC");
#endif
    return 0;
}

static int32_t algo_process_voice_assist_asc_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    return 0;
}

static int32_t algo_process_voice_assist_asc_ctl(uint32_t ctrl, uint8_t *ptr, uint32_t ptr_len)
{
    TRACE(0, "[%s] ctrl %d", __func__, ctrl);

    return 0;
}

static int32_t algo_process_voice_assist_asc_return_result(AscMode res)
{
    uint32_t ctl = ASC_MCPP_INTERACT_CMD_RETURN_RES;
    uint32_t ptr_len = sizeof(ASC_MCPP_INTERACT_DATA_T);

    interact_data.sub_cmd = ctl;
    interact_data.len = sizeof(AscMode);
    memcpy(interact_data.buf, &res, sizeof(AscMode));

    uint8_t *ptr = (uint8_t *)&interact_data;

    TRACE(0, "[%s] ctl: %d, ptr: %p, ptr_len: %d", __func__, ctl, ptr, ptr_len);

#if defined(APP_MCPP_CLI)
    pcm_process_send_ctl_to_client("ASC_Capture", ctl, ptr, ptr_len);
#endif
    return 0;
}

// static uint32_t tx_start_ticks = 0;
// static uint32_t tx_end_ticks = 0;

MCPP_TEXT_LOC
static int32_t algo_process_voice_assist_asc_detect(uint8_t *in, uint32_t frame_len, uint8_t **ptr, uint32_t *ptr_len)
{
#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_pre("ASC");
#endif

    // app_sysfreq_req(APP_SYSFREQ_USER_ASC, APP_SYSFREQ_104M);
    // TRACE(0, "[%s] sysfreq calc2 : %d", __FUNCTION__, hal_sys_timer_calc_cpu_freq(5, 0));
    int32_t ret = 0;
    int16_t *input_data = (int16_t *)in;
    ASSERT(((frame_len % ASC_FRAME_LEN) == 0), "[%s] the data_len is error ", __func__);

    AscMode asc_mode_res = MODE_COMMUTE;
    // tx_start_ticks = hal_fast_sys_timer_get();
    asc_mode_res = speech_asc_process(asc_st, input_data, frame_len);
    // tx_end_ticks = hal_fast_sys_timer_get();
    // TRACE(2,"[%s] takes %d us", __FUNCTION__, FAST_TICKS_TO_US(tx_end_ticks - tx_start_ticks));
    if(asc_mode_res == 10)
        asc_mode_res = last_asc_mode_res;
    else{
            TRACE(0, "- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - ");
            if((int)asc_mode_res==0){
                Commute_cnt += 1;
                TRACE(1, "%d : Commute",codec_capture_cnt);}
            else if((int)asc_mode_res==1){
                Non_Commute_cnt += 1;
                TRACE(1, "%d : Non_Commute",codec_capture_cnt);}
            // else if((int)asc_mode_res==2){
            //     Outdoor_cnt += 1;
            //     TRACE(1, "%d : outdoor",codec_capture_cnt);}
            // else if((int)asc_mode_res==3){
            //     Shopping_Mall_cnt += 1;
            //     TRACE(1, "%d : shopping_mall",codec_capture_cnt);}
            // else{
            //     Default_cnt += 1;
            //     TRACE(1, "%d : Default",codec_capture_cnt);}
            // TRACE(1, "asc_mode:%d",(int)asc_mode);
            TRACE(0, "- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - ");
            // TRACE(4, "Commute : %d,Indoor : %d,outdoor : %d,shopping_mall : %d,default : %d",Commute_cnt,Indoor_cnt,Outdoor_cnt,Shopping_Mall_cnt,Default_cnt);
            TRACE(4, "Commute : %d,Non_Commute : %d",Commute_cnt,Non_Commute_cnt);
            codec_capture_cnt++;
        }
    // return res
    if (asc_mode_res != last_asc_mode_res){
        TRACE(0, "[%s] asc_mode change to %d from %d", __func__, asc_mode_res, last_asc_mode_res);
        last_asc_mode_res = asc_mode_res;
        algo_process_voice_assist_asc_return_result(asc_mode_res);
    }
    // }

#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_post("ASC");
#endif
    return ret;
}

MCPP_DATA_LOC
const static algo_process_stream_t voice_assist_asc = {
    .open    = algo_process_voice_assist_asc_open,
    .close   = algo_process_voice_assist_asc_close,
    .set_cfg = algo_process_voice_assist_asc_set_cfg,
    .ctl     = algo_process_voice_assist_asc_ctl,
    .detection = algo_process_voice_assist_asc_detect,
};

APP_MCPP_ALGO_REGISTER("ASC_Capture", voice_assist_asc)
#endif