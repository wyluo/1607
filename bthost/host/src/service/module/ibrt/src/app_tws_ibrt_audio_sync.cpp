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
#include <stdio.h>
#include "string.h"
#include "cmsis_os.h"
#include "bluetooth_bt_api.h"
#include "bthost_logger.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_tws_ibrt_audio_analysis.h"
#include "app_tws_ibrt_audio_sync.h"
#include "audioflinger.h"
#include "a2dp_decoder.h"
#include "app_bt_stream.h"
#include "app_bt.h"
#include "btapp.h"
#include "hal_dma.h"
#include "audio_policy.h"
#include "bts_bt_if.h"
#include "bts_bt_conn.h"
#include "bts_tws_api.h"
#include "bts_core_if.h"
#include "bts_ibrt_conn.h"


/*for audio sync start*/
//#define TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(sampleRate, samples, diff_us) ((float)(((sampleRate)*(diff_us*1e-6))/(samples*TWS_IBRT_AUDIO_SYNC_SAMPLEING_FACTOR)))
//#define TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(sampleRate, samples, diff_us) ((float)((samples)/(samples - (diff_us*1e-6)*sampleRate)))
#define TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(sampleRate, samples, diff_us) ((float)((float)(diff_us)*(1e-6))*(float)(sampleRate))/(float)(samples)


#define TWS_IBRT_AUDIO_SYNC_STABLE_COUNT     (10)
#define TWS_IBRT_AUDIO_SYNC_SWITCH_STABLE_MODE_DIFFUS_THRESHOLD   (30)
#define TWS_IBRT_AUDIO_SYNC_SWITCH_FAST_MODE_DIFFUS_THRESHOLD   (60)

#define TWS_IBRT_AUDIO_SYNC_STABLE_MODE_FRAMES_THRESHOLD  (200)

#define TWS_IBRT_AUDIO_SYNC_SAMPLEING_INTERFERE_THRESHOLD (800)
#define TWS_IBRT_AUDIO_SYNC_SAMPLEING_INTERFERE_CNT_THRESHOLD (3)

#define SLOT_SIZE 625

#define TWS_IBRT_AUDIO_SYNC_FIX_INIT_FACTOR_FAST_LIMIT    ( 0.006f)
#define TWS_IBRT_AUDIO_SYNC_FIX_INIT_FACTOR_SLOW_LIMIT    (-0.006f)
#define TWS_IBRT_AUDIO_SYNC_FIX_INIT_FACTOR_INTERVAL      (12)
#define TWS_IBRT_AUDIO_SYNC_FIX_INIT_US_THRESHOLD         (50)

enum TWS_IBRT_AUDIO_SYNC_PID_MODE{
    TWS_IBRT_AUDIO_SYNC_PID_MODE_NULL,
    TWS_IBRT_AUDIO_SYNC_PID_MODE_FAST,
    TWS_IBRT_AUDIO_SYNC_PID_MODE_STABLE,
};

typedef A2DP_AUDIO_SYNC_PID_T IBRT_AUDIO_SYNC_PID_T;

typedef struct {
    uint16_t curSubSequenceNumber;
    uint16_t totalSubSequenceNumber;
    uint16_t frame_samples;
    uint32_t decoded_frames;
    uint32_t sample_rate;
    int32_t  prev_diff_us[TWS_IBRT_AUDIO_SYNC_STABLE_COUNT];
    int32_t  interval_cnt;
    int32_t  abs_avg_diff_us;
    int32_t  avg_diff_us;
    uint32_t  bad_sampleing_cnt;
    bool     sync_init_done;
    bool     init_done;
    uint16_t handler_cnt;
} IBRT_AUDIO_SYNC_PLAYBACK_INFO_T;

typedef struct {
    uint32_t tick;
    uint32_t need;
    uint32_t start_btclk;
    uint16_t start_btcnt;
    int32_t  dest_us;
    int32_t  diff_us;
}APP_TWS_IBRT_AUDIO_SYNC_FIX_INITDIFF_T;

typedef struct {
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T config;
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T default_config;
    TWS_IBRT_AUDIO_SYNC_PID_MODE pid_mode;
    IBRT_AUDIO_SYNC_PID_T pid;
    IBRT_AUDIO_SYNC_PLAYBACK_INFO_T playback_info;
    float factor;
    uint32_t flag;
}APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T;

static osMutexId ibrt_audio_sync_mutex_id = NULL;
osMutexDef(ibrt_audio_sync_mutex);

extern int app_bt_stream_ibrt_audio_mismatch_stopaudio(uint8_t device_id);
extern uint32_t app_bt_stream_get_dma_buffer_delay_us(void);
extern uint32_t app_bt_stream_get_dma_buffer_samples(void);

static int app_tws_ibrt_audio_sync_mismatch_resume_request(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ req);
static APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ app_tws_ibrt_audio_sync_mismatch_resume_request_get(void);
static int app_tws_ibrt_audio_sync_mismatch_flag_set(uint32_t flag);
static int app_tws_ibrt_audio_sync_fix_initdiff_stop(void);

static APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T app_tws_ibrt_audio_sync_context;

static APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ ibrt_audio_sync_mismatch_resume_req =
                                                             APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_DISABLE;
static uint32_t ibrt_audio_mismatch_resume_flag = 0;

static APP_TWS_IBRT_AUDIO_SYNC_TUNE_REQ_T ibrt_audio_audio_sync_tune_req;

static APP_TWS_IBRT_AUDIO_SYNC_FIX_INITDIFF_T ibrt_audio_sync_fix_initdiff;

static int audio_sync_tune_skip_next_cnt = APP_TWS_IBRT_AUDIO_SYNC_TUNE_SKIP_NEXT_CNT;

int app_tws_ibrt_audio_sync_sampleing_set_flag(uint32_t flag)
{
    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    app_tws_ibrt_audio_sync_context.flag = flag;
    osMutexRelease(ibrt_audio_sync_mutex_id);
    return 0;
}

int app_tws_ibrt_audio_sync_sampleing_get_flag(uint32_t *flag)
{
    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    *flag = app_tws_ibrt_audio_sync_context.flag;
    osMutexRelease(ibrt_audio_sync_mutex_id);
    return 0;
}

inline static IBRT_AUDIO_SYNC_PLAYBACK_INFO_T *app_tws_ibrt_audio_sync_playback_info_get(void)
{
    return &app_tws_ibrt_audio_sync_context.playback_info;
}

bool app_tws_ibrt_audio_sync_playback_info_initdone(void)
{
    return app_tws_ibrt_audio_sync_context.playback_info.init_done;
}

inline static IBRT_AUDIO_SYNC_PID_T *app_tws_ibrt_audio_sync_pid_get(void)
{
    return &app_tws_ibrt_audio_sync_context.pid;
}

inline static APP_TWS_IBRT_AUDIO_SYNC_CFG_T *app_tws_ibrt_audio_sync_config_get(void)
{
    return &app_tws_ibrt_audio_sync_context.config;
}

APP_TWS_IBRT_AUDIO_SYNC_CFG_T *app_tws_ibrt_audio_sync_config_default_get(void)
{
    return &app_tws_ibrt_audio_sync_context.default_config;
}

float app_tws_ibrt_audio_sync_config_factor_reference_get(void)
{
    return app_tws_ibrt_audio_sync_context.config.factor_reference;
}

inline static APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T *app_tws_ibrt_audio_sync_context_get(void)
{
    return &app_tws_ibrt_audio_sync_context;
}

static enum TWS_IBRT_AUDIO_SYNC_PID_MODE app_tws_ibrt_audio_sync_pid_mode_get(void)
{
    APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T *audio_sync_context = app_tws_ibrt_audio_sync_context_get();
    return audio_sync_context->pid_mode;
}

static int app_tws_ibrt_audio_sync_pid_mode_set(enum TWS_IBRT_AUDIO_SYNC_PID_MODE mode)
{
    APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T *audio_sync_context = app_tws_ibrt_audio_sync_context_get();
    audio_sync_context->pid_mode = mode;
    return 0;
}

static int app_tws_ibrt_audio_sync_pid_setup(enum TWS_IBRT_AUDIO_SYNC_PID_MODE mode, bool need_reset)
{
    IBRT_AUDIO_SYNC_PID_T *pid = app_tws_ibrt_audio_sync_pid_get();
    LOG_I("%s mode:%d", __func__, mode);
    if (app_tws_ibrt_audio_sync_pid_mode_get() != mode){
        app_tws_ibrt_audio_sync_pid_mode_set(mode);
    }

    switch(mode)
    {
        case TWS_IBRT_AUDIO_SYNC_PID_MODE_FAST:
            pid->proportiongain = 0.25f;
            pid->integralgain =   0.002f;
            pid->derivativegain = 0.4f;
            break;
        case TWS_IBRT_AUDIO_SYNC_PID_MODE_STABLE:
            pid->proportiongain = 0.25f;
            pid->integralgain =   0.002f;
            pid->derivativegain = 0.4f;
            break;

        default:

        break;
    }
    if (need_reset){
        pid->error[0] = 0.f;
        pid->error[1] = 0.f;
        pid->error[2] = 0.f;
        pid->result = 0.f;
    }

    return 0;
}

enum TWS_IBRT_AUDIO_SYNC_PID_MODE app_tws_ibrt_audio_sync_pid_try_modechange(void)
{
    IBRT_AUDIO_SYNC_PLAYBACK_INFO_T *sync_playback_info_info = app_tws_ibrt_audio_sync_playback_info_get();
    enum TWS_IBRT_AUDIO_SYNC_PID_MODE old_pid_mode = app_tws_ibrt_audio_sync_pid_mode_get();

    if (sync_playback_info_info->interval_cnt < TWS_IBRT_AUDIO_SYNC_STABLE_COUNT){
        return old_pid_mode;
    }

    switch(old_pid_mode)
    {
        case TWS_IBRT_AUDIO_SYNC_PID_MODE_FAST:
            if (ABS(sync_playback_info_info->avg_diff_us) <= TWS_IBRT_AUDIO_SYNC_SWITCH_STABLE_MODE_DIFFUS_THRESHOLD){
                app_tws_ibrt_audio_sync_pid_setup(TWS_IBRT_AUDIO_SYNC_PID_MODE_STABLE, false);
            }
            break;
        case TWS_IBRT_AUDIO_SYNC_PID_MODE_STABLE:
            if (ABS(sync_playback_info_info->avg_diff_us) >= TWS_IBRT_AUDIO_SYNC_SWITCH_FAST_MODE_DIFFUS_THRESHOLD){
                app_tws_ibrt_audio_sync_pid_setup(TWS_IBRT_AUDIO_SYNC_PID_MODE_FAST, false);
            }
            break;
        default:

        break;
    }
    return app_tws_ibrt_audio_sync_pid_mode_get();
}

int app_tws_ibrt_audio_sync_tune_sample_rate(float ratio)
{
    a2dp_audio_sync_tune_sample_rate(ratio);
    app_tws_ibrt_audio_analysis_skipnext();
    return 0;
}

int app_tws_ibrt_audio_sync_new_reference(float factor_reference)
{
    APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T *audio_sync_context = app_tws_ibrt_audio_sync_context_get();
    float old_factor = audio_sync_context->factor;
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();
    float old_factor_reference = sync_config->factor_reference;

    audio_sync_context->factor = old_factor - old_factor_reference + factor_reference;

    sync_config->factor_reference = factor_reference;
    LOG_I("%s ratio:%08d-->%08d ref:%08d-->%08d", __func__, (int32_t)(old_factor * 10000000),
                                                            (int32_t)(audio_sync_context->factor * 10000000),
                                                            (int32_t)(old_factor_reference * 10000000),
                                                            (int32_t)(factor_reference * 10000000));

    app_tws_ibrt_audio_sync_tune_sample_rate(audio_sync_context->factor);

    return 0;
}

int app_tws_ibrt_audio_sync_reconfig(APP_TWS_IBRT_AUDIO_SYNC_CFG_T *config)
{
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config_default = app_tws_ibrt_audio_sync_config_default_get();

    APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T *audio_sync_context = app_tws_ibrt_audio_sync_context_get();
    LOG_I("%s ratio:%08d", __func__, (int32_t)(audio_sync_context->factor * 10000000));

    sync_config->factor_reference = config->factor_reference;
    sync_config->factor_fast_limit = config->factor_fast_limit;
    sync_config->factor_slow_limit = config->factor_slow_limit;
    sync_config->dead_zone_us = config->dead_zone_us;

    sync_config_default->factor_reference = config->factor_reference;
    sync_config_default->factor_fast_limit = config->factor_fast_limit;
    sync_config_default->factor_slow_limit = config->factor_slow_limit;
    sync_config_default->dead_zone_us = config->dead_zone_us;

    audio_sync_context->factor = sync_config->factor_reference;
    app_tws_ibrt_audio_sync_tune_sample_rate(audio_sync_context->factor);

    return 0;
}

int app_tws_ibrt_audio_sync_init(void)
{
    if (!ibrt_audio_sync_mutex_id){
        ibrt_audio_sync_mutex_id = osMutexCreate((osMutex(ibrt_audio_sync_mutex)));
    }

    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();
    APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T *audio_sync_context = app_tws_ibrt_audio_sync_context_get();
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config_default = app_tws_ibrt_audio_sync_config_default_get();

    sync_config->factor_reference = TWS_IBRT_AUDIO_SYNC_FACTOR_REFERENCE;
    sync_config->factor_fast_limit = TWS_IBRT_AUDIO_SYNC_FACTOR_FAST_LIMIT;
    sync_config->factor_slow_limit = TWS_IBRT_AUDIO_SYNC_FACTOR_SLOW_LIMIT;
    sync_config->dead_zone_us     = TWS_IBRT_AUDIO_SYNC_DEAD_ZONE_US;

    sync_config_default->factor_reference = sync_config->factor_reference;
    sync_config_default->factor_fast_limit = sync_config->factor_fast_limit;
    sync_config_default->factor_slow_limit = sync_config->factor_slow_limit;
    sync_config_default->dead_zone_us = sync_config->dead_zone_us;

    audio_sync_context->factor = sync_config->factor_reference;

    IBRT_AUDIO_SYNC_PLAYBACK_INFO_T *sync_playback_info_info = app_tws_ibrt_audio_sync_playback_info_get();
    memset(sync_playback_info_info, 0, sizeof(IBRT_AUDIO_SYNC_PLAYBACK_INFO_T));

    app_tws_ibrt_audio_sync_pid_setup(TWS_IBRT_AUDIO_SYNC_PID_MODE_FAST, TRUE);
    app_tws_ibrt_audio_sync_sampleing_set_flag(APP_TWS_IBRT_AUDIO_SYNC_SAMPLEING_FLAG_NULL);
    app_tws_ibrt_audio_sync_mismatch_resume_request(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_DISABLE);
    app_tws_ibrt_audio_sync_mismatch_flag_set(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NULL);
    app_tws_ibrt_audio_sync_tune_request(NULL);
    app_tws_ibrt_audio_sync_tune_cancel();
    a2dp_audio_sync_reset_data();

    return 0;
}

int app_tws_ibrt_audio_sync_start(void)
{
    IBRT_AUDIO_SYNC_PLAYBACK_INFO_T *sync_playback_info_info = app_tws_ibrt_audio_sync_playback_info_get();
    APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T *audio_sync_context = app_tws_ibrt_audio_sync_context_get();
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();

    memset(sync_playback_info_info, 0, sizeof(IBRT_AUDIO_SYNC_PLAYBACK_INFO_T));

    app_tws_ibrt_audio_sync_pid_setup(TWS_IBRT_AUDIO_SYNC_PID_MODE_FAST, TRUE);
    app_tws_ibrt_audio_sync_sampleing_set_flag(APP_TWS_IBRT_AUDIO_SYNC_SAMPLEING_FLAG_NULL);
    app_tws_ibrt_audio_sync_mismatch_resume_request(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_NULL);
    app_tws_ibrt_audio_sync_mismatch_flag_set(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NULL);
    app_tws_ibrt_audio_sync_tune_request(NULL);
    app_tws_ibrt_audio_sync_tune_cancel();
    a2dp_audio_sync_reset_data();
    app_tws_ibrt_audio_sync_fix_initdiff_stop();

    audio_sync_context->factor = sync_config->factor_reference;
    app_tws_ibrt_audio_sync_tune_sample_rate(audio_sync_context->factor);
    app_tws_ibrt_audio_sync_tune_skip_next_cnt(APP_TWS_IBRT_AUDIO_SYNC_TUNE_SKIP_NEXT_CNT);

    return 0;
}

int app_tws_ibrt_audio_sync_restart(void)
{
    bool need_retrigger = false;
    APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T *audio_sync_context = app_tws_ibrt_audio_sync_context_get();
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config_default = app_tws_ibrt_audio_sync_config_default_get();
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();

    if (app_tws_ibrt_sync_audio_mismatch_flag_get() & APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NEEDRETRIGGER){
        need_retrigger = true;
    }

    sync_config->factor_reference = sync_config_default->factor_reference;
    audio_sync_context->factor = sync_config_default->factor_reference;
    a2dp_audio_sync_direct_tune_sample_rate(audio_sync_context->factor);

    app_tws_ibrt_audio_sync_start();

    if (need_retrigger){
        app_ibrt_if_force_audio_retrigger(RETRIGGER_BY_SYNC_MISMATCH);
    }

    return 0;
}

int app_tws_ibrt_audio_sync_stop(void)
{
    IBRT_AUDIO_SYNC_PLAYBACK_INFO_T *sync_playback_info_info = app_tws_ibrt_audio_sync_playback_info_get();
    memset(sync_playback_info_info, 0, sizeof(IBRT_AUDIO_SYNC_PLAYBACK_INFO_T));

    app_tws_ibrt_audio_sync_pid_setup(TWS_IBRT_AUDIO_SYNC_PID_MODE_FAST, TRUE);
    app_tws_ibrt_audio_sync_sampleing_set_flag(APP_TWS_IBRT_AUDIO_SYNC_SAMPLEING_FLAG_NULL);
    app_tws_ibrt_audio_sync_mismatch_resume_request(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_DISABLE);
    app_tws_ibrt_audio_sync_mismatch_flag_set(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NULL);
    app_tws_ibrt_audio_sync_tune_request(NULL);
    app_tws_ibrt_audio_sync_tune_cancel();
    a2dp_audio_sync_reset_data();
    app_tws_ibrt_audio_sync_tune_skip_next_cnt(APP_TWS_IBRT_AUDIO_SYNC_TUNE_SKIP_NEXT_CNT);

    return 0;
}


bool app_tws_ibrt_audio_sync_sampleing(float diff_factor,APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *local_info)
{
    bool need_update = false;

    if (bts_ibrt_conn_is_ibrt_link_connected(&local_info->mobile_addr) &&
        bts_tws_if_is_tws_link_connected()){
        IBRT_AUDIO_SYNC_PID_T *pid = app_tws_ibrt_audio_sync_pid_get();
        a2dp_audio_sync_pid_calc(pid, diff_factor);
        need_update = true;
    }
    return need_update;
}

static int32_t app_tws_ibrt_audio_sync_fix_initdiff_start(uint32_t tick,
                                                       APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T *audio_analysis_result,
                                                       APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *local_info)
{
    uint32_t dma_buffer_samples, samples, dma_interval;
    float ratio = 1.0, limit_ratio = 1.0;
    float sampleRate, ref_ratio;
    float ref_us  = 0;
    float dest_us  = 0;

    dma_buffer_samples = app_bt_stream_get_dma_buffer_samples()/2;
    dma_interval = TWS_IBRT_AUDIO_SYNC_FIX_INIT_FACTOR_INTERVAL;

    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();
    ref_ratio = sync_config->factor_reference;

    samples = dma_interval*dma_buffer_samples;
    sampleRate = local_info->playback_info.sample_rate * ref_ratio;

    ref_us = 1e6 / sampleRate * (float)samples;
    dest_us = ref_us - (float)audio_analysis_result->mobile_diff_us;

    ratio = ref_us/dest_us*ref_ratio;

    if (ratio > (ref_ratio + TWS_IBRT_AUDIO_SYNC_FIX_INIT_FACTOR_FAST_LIMIT)){
        limit_ratio = ref_ratio + TWS_IBRT_AUDIO_SYNC_FIX_INIT_FACTOR_FAST_LIMIT;
    }else if (ratio < (ref_ratio + TWS_IBRT_AUDIO_SYNC_FIX_INIT_FACTOR_SLOW_LIMIT)){
        limit_ratio = ref_ratio + TWS_IBRT_AUDIO_SYNC_FIX_INIT_FACTOR_SLOW_LIMIT;
    }else{
        limit_ratio = ratio;
    }
    LOG_I("audio_sync_tick fix_initdiff sampleRate:%d ref_ratio:%d samples:%d %d->%d",
            (int32_t)sampleRate,
            (int32_t)(ref_ratio * 10000000),
            samples,
            (int32_t)ref_us,
            (int32_t)dest_us);

#if 0
    LOG_I("audio_sync_tick fix_initdiff :%10.9f->%10.9f ref:%10.9f", (double)ratio,
                                                                     (double)limit_ratio,
                                                                     (double)sync_config->factor_reference);

    LOG_I("audio_sync_tick fix_initdiff diff:%d samples:%d dest_us:%d SampleRatio ppb:%08d/%08d/%08d",
                                                                   audio_analysis_result->mobile_diff_us,
                                                                   samples,
                                                                   (int32_t)dest_us,
                                                                   (int32_t)(ratio * 10000000),
                                                                   (int32_t)(limit_ratio * 10000000),
                                                                   (int32_t)(ref_ratio * 10000000)
                                                                   );
#endif
    app_tws_ibrt_audio_sync_tune_sample_rate(limit_ratio);

    return (int32_t)dest_us;
}

static int app_tws_ibrt_audio_sync_fix_initdiff_proc(uint32_t tick)
{
    if (ibrt_audio_sync_fix_initdiff.need){
        LOG_I("%s tick:%d/%d", __func__, tick, ibrt_audio_sync_fix_initdiff.tick);
        if (tick >= ibrt_audio_sync_fix_initdiff.tick){
            app_tws_ibrt_audio_sync_fix_initdiff_stop();
        }
    }
    return 0;
}

static int app_tws_ibrt_audio_sync_fix_initdiff_stop(void)
{
    uint32_t btclk = 0;
    uint16_t btcnt = 0;
    int32_t  diff_clk = 0;
    uint16_t diff_bit = 0;
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();

    LOG_I("%s status:%d", __func__, ibrt_audio_sync_fix_initdiff.need);

    if (ibrt_audio_sync_fix_initdiff.need){
        ibrt_audio_sync_fix_initdiff.need = false;
        ibrt_audio_sync_fix_initdiff.tick = 0;
        app_tws_ibrt_audio_sync_tune_sample_rate(sync_config->factor_reference);
#if defined(MULTI_DMA_TC)
        uint8_t adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        uint32_t dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
        }
#else
        bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif
        ibrt_audio_sync_fix_initdiff.diff_us = btdrv_clkcnt_diff(btclk, btcnt,
                                                                 ibrt_audio_sync_fix_initdiff.start_btclk,
                                                                 ibrt_audio_sync_fix_initdiff.start_btcnt,
                                                                 &diff_clk, &diff_bit);
        LOG_I("%s spent_us:%d diff:%d", __func__, ibrt_audio_sync_fix_initdiff.diff_us,
                                         ibrt_audio_sync_fix_initdiff.diff_us- ibrt_audio_sync_fix_initdiff.dest_us);
    }
    return 0;
}

static int app_tws_ibrt_audio_sync_fix_initdiff_init( uint32_t tick,
                                                      APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T *audio_analysis_result,
                                                      APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *local_info)
{
    uint32_t btclk = 0;
    uint16_t btcnt = 0;

    if (ABS(audio_analysis_result->mobile_diff_us) > TWS_IBRT_AUDIO_SYNC_FIX_INIT_US_THRESHOLD){
#if defined(MULTI_DMA_TC)
        uint8_t adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        uint32_t dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
        }
#else
        bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif
        ibrt_audio_sync_fix_initdiff.need = true;
        ibrt_audio_sync_fix_initdiff.tick = tick+TWS_IBRT_AUDIO_SYNC_FIX_INIT_FACTOR_INTERVAL;
        ibrt_audio_sync_fix_initdiff.start_btclk = btclk;
        ibrt_audio_sync_fix_initdiff.start_btcnt = btcnt;
        ibrt_audio_sync_fix_initdiff.dest_us = app_tws_ibrt_audio_sync_fix_initdiff_start(tick, audio_analysis_result, local_info);
    }
    return 0;
}

int app_tws_ibrt_audio_sync_fix_initdiff_need(void)
{
    return (int)ibrt_audio_sync_fix_initdiff.need;
}

int app_tws_ibrt_audio_sync_tick(uint32_t tick)
{
    float diff_factor = 0;
    uint32_t sampleing_flag = 0;
    bool sampleing_valid = false;
    bool need_update = false;
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();
    uint32_t dma_samples = 0;
    uint16_t tick_diff = 0;

    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    app_tws_ibrt_audio_sync_fix_initdiff_proc(tick);
    app_tws_ibrt_audio_sync_sampleing_get_flag(&sampleing_flag);
    if (sampleing_flag & APP_TWS_IBRT_AUDIO_SYNC_SAMPLEING_FLAG_DETECTER){
        APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T *audio_analysis_result = app_tws_ibrt_audio_analysis_result_get();
        APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *local_info = app_tws_ibrt_audio_analysis_local_info_get();
        APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *remote_info = app_tws_ibrt_audio_analysis_remote_info_get();
        IBRT_AUDIO_SYNC_PLAYBACK_INFO_T *sync_playback_info_info = app_tws_ibrt_audio_sync_playback_info_get();

        app_tws_ibrt_audio_sync_sampleing_set_flag(APP_TWS_IBRT_AUDIO_SYNC_SAMPLEING_FLAG_NULL);

        sync_playback_info_info->init_done = true;

        if (!sync_playback_info_info->sync_init_done){
            sync_playback_info_info->sync_init_done = true;
            sync_playback_info_info->interval_cnt = 0;
            sync_playback_info_info->bad_sampleing_cnt = 0;
            sync_playback_info_info->abs_avg_diff_us = ABS(audio_analysis_result->mobile_diff_us);
            sync_playback_info_info->avg_diff_us = audio_analysis_result->mobile_diff_us;
            sync_playback_info_info->curSubSequenceNumber = remote_info->playback_info.curSubSequenceNumber;
            sync_playback_info_info->totalSubSequenceNumber = remote_info->playback_info.totalSubSequenceNumber;
            sync_playback_info_info->frame_samples = remote_info->playback_info.frame_samples;
            sync_playback_info_info->decoded_frames = remote_info->playback_info.decoded_frames;
            sync_playback_info_info->sample_rate = remote_info->playback_info.sample_rate;
            sync_playback_info_info->handler_cnt = remote_info->handler_cnt;
            for (uint8_t i=0; i<TWS_IBRT_AUDIO_SYNC_STABLE_COUNT; i++){
                sync_playback_info_info->prev_diff_us[i] = audio_analysis_result->mobile_diff_us;
            }
            sampleing_valid = false;
            LOG_I("audio_sync_tick init tws_diff_us:%d mobile_diff:%d", audio_analysis_result->tws_diff_us, audio_analysis_result->mobile_diff_us);
            app_tws_ibrt_audio_sync_fix_initdiff_init(tick, audio_analysis_result, local_info);
            if (app_tws_ibrt_audio_sync_fix_initdiff_need()){
                sync_playback_info_info->sync_init_done = false;
            }
        }else{
            if (ABS(ABS(audio_analysis_result->mobile_diff_us)- (int32_t)(sync_playback_info_info->abs_avg_diff_us)) >= TWS_IBRT_AUDIO_SYNC_SAMPLEING_INTERFERE_THRESHOLD){
                LOG_I("audio_sync_tick skip frame bad_sampleing:%d tws_diff:%dus mobile_diff:%dus avg_diff:%d badcnt:%d",
                                                                                        sync_playback_info_info->bad_sampleing_cnt ,
                                                                                        audio_analysis_result->tws_diff_us,
                                                                                        audio_analysis_result->mobile_diff_us,
                                                                                        sync_playback_info_info->avg_diff_us,
                                                                                        sync_playback_info_info->bad_sampleing_cnt);
                sync_playback_info_info->bad_sampleing_cnt++;
                if (sync_playback_info_info->bad_sampleing_cnt > TWS_IBRT_AUDIO_SYNC_SAMPLEING_INTERFERE_CNT_THRESHOLD){
                    sync_playback_info_info->bad_sampleing_cnt = 0;
                    LOG_I("audio_sync_tick sync_mismatch need resume");
                    sampleing_valid = false;
                    app_tws_ibrt_audio_sync_mismatch_tick(true);
                }
            }else{
                int32_t valid_cnt = 0;
                uint32_t abs_avg_diff_us = 0;
                int32_t avg_diff_us = 0;
                sync_playback_info_info->bad_sampleing_cnt = 0;
                sync_playback_info_info->prev_diff_us[sync_playback_info_info->interval_cnt++%TWS_IBRT_AUDIO_SYNC_STABLE_COUNT] =
                                                                                                    audio_analysis_result->mobile_diff_us;

                if (sync_playback_info_info->interval_cnt >= TWS_IBRT_AUDIO_SYNC_STABLE_COUNT){
                    valid_cnt = TWS_IBRT_AUDIO_SYNC_STABLE_COUNT;
                }else{
                    valid_cnt = sync_playback_info_info->interval_cnt;
                }
                for (uint8_t i=0; i<valid_cnt; i++){
                    abs_avg_diff_us += ABS(sync_playback_info_info->prev_diff_us[i]);
                    avg_diff_us += sync_playback_info_info->prev_diff_us[i];
                }
                sync_playback_info_info->abs_avg_diff_us = abs_avg_diff_us / valid_cnt;
                sync_playback_info_info->avg_diff_us = avg_diff_us / valid_cnt;
                LOG_I("audio_sync_tick mobile avg_diff:(abs)%d/%d mobile_diff:%d", sync_playback_info_info->abs_avg_diff_us,
                                                                                   sync_playback_info_info->avg_diff_us,
                                                                                   audio_analysis_result->mobile_diff_us);
                switch(app_tws_ibrt_audio_sync_pid_try_modechange())
                {
                    case TWS_IBRT_AUDIO_SYNC_PID_MODE_FAST:
                        sampleing_valid = true;
                        break;
                    case TWS_IBRT_AUDIO_SYNC_PID_MODE_STABLE:
                        tick_diff = (remote_info->handler_cnt >= sync_playback_info_info->handler_cnt) ?
                                    (remote_info->handler_cnt - sync_playback_info_info->handler_cnt) :
                                    (UINT16_MAX - sync_playback_info_info->handler_cnt + remote_info->handler_cnt + 1);
                        if (tick_diff >= TWS_IBRT_AUDIO_SYNC_STABLE_MODE_FRAMES_THRESHOLD){
                            sampleing_valid = true;
                        }
                        break;
                    default:

                    break;
                }
            }
        }

        if (sampleing_valid){
            dma_samples = app_bt_stream_get_dma_buffer_samples()/2;
            tick_diff = (remote_info->handler_cnt >= sync_playback_info_info->handler_cnt) ?
                        (remote_info->handler_cnt - sync_playback_info_info->handler_cnt) :
                        (UINT16_MAX - sync_playback_info_info->handler_cnt + remote_info->handler_cnt + 1);
            diff_factor = TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(local_info->playback_info.sample_rate,
                                                             dma_samples * tick_diff,
                                                             audio_analysis_result->mobile_diff_us);
#if 0
            LOG_I("audio_sync_tick input smpRate:%d smp:%d tick_diff:%d base:%d us:%d diff:%08d", local_info->playback_info.sample_rate,
                                                                             dma_samples,
                                                                             tick_diff,
                                                                             dma_samples * tick_diff,
                                                                             audio_analysis_result->mobile_diff_us,
                                                                             (int32_t)(diff_factor*10000000));
            {
                float diff_factor_tmp = 0;
                float diff_factor_tmp2 = 0;
                uint32_t samples;
                samples = dma_samples * tick_diff;
                diff_factor_tmp = (float)(audio_analysis_result->mobile_diff_us)/((float)(samples*1e6)/(float)local_info->playback_info.sample_rate);
                diff_factor_tmp2 = (float)(audio_analysis_result->mobile_diff_us*1e-6)*(float)local_info->playback_info.sample_rate/(float)samples;
                LOG_I("audio_sync_tick tmp %10.9f %10.9f %10.9f", (double)diff_factor_tmp, (double)diff_factor_tmp2, (double)diff_factor);
            }
#endif

            sync_playback_info_info->curSubSequenceNumber = remote_info->playback_info.curSubSequenceNumber;
            sync_playback_info_info->totalSubSequenceNumber = remote_info->playback_info.totalSubSequenceNumber;
            sync_playback_info_info->frame_samples = remote_info->playback_info.frame_samples;
            sync_playback_info_info->decoded_frames = remote_info->playback_info.decoded_frames;
            sync_playback_info_info->sample_rate = remote_info->playback_info.sample_rate;
            sync_playback_info_info->handler_cnt = remote_info->handler_cnt;

            need_update = true;
        }
        if (need_update){
            if (app_tws_ibrt_audio_sync_sampleing(diff_factor,local_info)){
                IBRT_AUDIO_SYNC_PID_T *pid = app_tws_ibrt_audio_sync_pid_get();
                APP_TWS_IBRT_AUDIO_SYNC_CONTEXT_T *audio_sync_context = app_tws_ibrt_audio_sync_context_get();
                audio_sync_context->factor += (pid->result/2.f);
                if (audio_sync_context->factor >
                    (sync_config->factor_reference + sync_config->factor_fast_limit)){
                    audio_sync_context->factor = sync_config->factor_reference + sync_config->factor_fast_limit;
                }else if (audio_sync_context->factor <
                    (sync_config->factor_reference + sync_config->factor_slow_limit)){
                    audio_sync_context->factor = sync_config->factor_reference + sync_config->factor_slow_limit;
                }

                //LOG_I("audio_sync_tick diff_factor:%10.9f pid:%10.9f context_factor:%10.9f",  (double)diff_factor, (double)pid->result, audio_sync_context->factor);
                LOG_I("audio_sync_tick tws_diff:%dus mobile_diff:%dus samples:%d tick_diff:%d refppb:%08d/%08d",
                                                                   audio_analysis_result->tws_diff_us,
                                                                   audio_analysis_result->mobile_diff_us,
                                                                   dma_samples, tick_diff,
                                                                   (int32_t)(sync_config->factor_reference * 10000000),
                                                                   (int32_t)(audio_sync_context->factor * 10000000)
                                                                   );
                app_tws_ibrt_audio_sync_tune_sample_rate(audio_sync_context->factor);
            }
        }
    }
    app_tws_ibrt_audio_sync_tune_handle(tick);
    osMutexRelease(ibrt_audio_sync_mutex_id);

    return 0;
}

void app_ibrt_cmd_need_retrigger(uint8_t *p_buff, uint16_t length)
{
    LOG_I("app_ibrt_cmd_need_retrigger");
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_NEED_RETRIGGER, p_buff, length);
}

void app_ibrt_cmd_need_retrigger_handler(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    LOG_I("app_ibrt_cmd_need_retrigger_handler");
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config_default = NULL;

    a2dp_audio_sysfreq_boost_start(app_tws_ibrt_audio_analysis_interval_get()*5);

    app_tws_ibrt_audio_sync_tune_skip_next_cnt(APP_TWS_IBRT_AUDIO_SYNC_TUNE_SKIP_NEXT_CNT);
    if (app_tws_ibrt_audio_sync_tune_onprocess()){
        app_tws_ibrt_audio_sync_tune_cancel();
    }
    a2dp_audio_sync_reset_data();
    sync_config_default = app_tws_ibrt_audio_sync_config_default_get();
    a2dp_audio_sync_init(sync_config_default->factor_reference);
    app_tws_ibrt_audio_sync_reconfig(sync_config_default);
    app_tws_ibrt_audio_sync_mismatch_flag_set(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NEEDRETRIGGER);
}

static int app_tws_ibrt_audio_sync_mismatch_resume_request(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ req)
{
    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    if (ibrt_audio_sync_mismatch_resume_req != req){
        LOG_I("[%s][%d]->[%d]", __func__, ibrt_audio_sync_mismatch_resume_req, req);
        ibrt_audio_sync_mismatch_resume_req = req;
    }
    osMutexRelease(ibrt_audio_sync_mutex_id);
    return 0;
}

static APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ app_tws_ibrt_audio_sync_mismatch_resume_request_get(void)
{
    return ibrt_audio_sync_mismatch_resume_req;
}

int app_tws_ibrt_audio_sync_mismatch_resume_notify(uint8_t device_id)
{
    APP_TWS_IBRT_AUDIO_NEED_RETRIGGER_T retrigger;
    int nRet = -1;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (bts_ibrt_conn_is_ibrt_link_connected(&curr_device->remote) && bts_ibrt_conn_a2dp_profile_is_exchanged(&curr_device->remote)){
        retrigger.reseved = 0;
        tws_ctrl_send_cmd(APP_TWS_CMD_NEED_RETRIGGER, (uint8_t*)&retrigger, sizeof(APP_TWS_IBRT_AUDIO_NEED_RETRIGGER_T));
        app_tws_ibrt_audio_sync_mismatch_resume_request(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_WAITRESUME);
        nRet = 0;
    }

    LOG_I("[%s] nRet:%d", __func__, nRet);

    return nRet;
}

int app_tws_ibrt_audio_sync_mismatch_tick(bool mismatch)
{
    if (app_tws_ibrt_audio_sync_mismatch_resume_request_get() == APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_DISABLE){
        return 0;
    }

    if (app_tws_ibrt_audio_sync_mismatch_resume_request_get() == APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_WAITRESUME){
        return 0;
    }

    if (mismatch){
        if (app_tws_ibrt_audio_sync_mismatch_resume_request_get() == APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_NULL){
            app_tws_ibrt_audio_sync_mismatch_resume_request(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_REQUEST);
            app_bt_stream_ibrt_audio_mismatch_stopaudio(app_bt_audio_get_curr_a2dp_device());
        }
    }else{
        app_tws_ibrt_audio_sync_mismatch_resume_request(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_RESUME_REQ_NULL);
    }
    return 0;
}

int app_tws_ibrt_audio_sync_mismatch_flag_set(uint32_t flag)
{
    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    ibrt_audio_mismatch_resume_flag = flag;
    osMutexRelease(ibrt_audio_sync_mutex_id);
    return 0;
}

uint32_t app_tws_ibrt_sync_audio_mismatch_flag_get(void)
{
    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    uint32_t flag = ibrt_audio_mismatch_resume_flag;
    osMutexRelease(ibrt_audio_sync_mutex_id);
    return flag;
}

bool app_tws_ibrt_sync_audio_mismatch_onprocess(void)
{
    bool nRet = false;

    if (app_tws_ibrt_sync_audio_mismatch_flag_get() & APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NEEDRETRIGGER){
        nRet = true;
    }else{
        nRet = false;
    }
    return nRet;
}

static int get_decoder_delay_frames(void)
{
      return a2dp_audio_frame_delay_get();
}


int app_tws_ibrt_audio_sync_mismatch_resume_handle_v1(uint8_t device_id, uint32_t tick)
{
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    A2DP_AUDIO_LASTFRAME_INFO_T lastframe_info;
    if (!(app_tws_ibrt_sync_audio_mismatch_flag_get() & APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NEEDRETRIGGER) ||
         a2dp_audio_refill_packet()){
        return 0;
    }
    app_tws_ibrt_audio_sync_mismatch_flag_set(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NULL);

    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    if (bts_bt_conn_dev_acl_link_connected(&curr_device->remote)
        && bts_ibrt_conn_a2dp_profile_is_exchanged(&curr_device->remote)
        && !a2dp_audio_lastframe_info_get(&lastframe_info)){

        APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T sync_trigger;
        int analysis_interval = app_tws_ibrt_audio_analysis_interval_get();
        float factor_reference = 1.0f;

        uint32_t btclk = 0;
        uint16_t btcnt = 0;
        uint32_t mobile_master_clk = 0;
        uint16_t mobile_master_cnt = 0;
        uint32_t tg_clk;
        uint32_t dma_samples;
        int decoder_delay_frames =  get_decoder_delay_frames();

        APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config_default = NULL;

        app_tws_ibrt_audio_sync_tune_skip_next_cnt(APP_TWS_IBRT_AUDIO_SYNC_TUNE_SKIP_NEXT_CNT);
        if (app_tws_ibrt_audio_sync_tune_onprocess()){
            app_tws_ibrt_audio_sync_tune_cancel();
        }
        a2dp_audio_sync_reset_data();
        sync_config_default = app_tws_ibrt_audio_sync_config_default_get();
        a2dp_audio_sync_init(sync_config_default->factor_reference);
        app_tws_ibrt_audio_sync_reconfig(sync_config_default);
        factor_reference = sync_config_default->factor_reference;

#if defined(MULTI_DMA_TC)
        uint8_t adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        uint32_t dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
        }
#else
        bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif
        app_tws_ibrt_audio_mobile_clkcnt_get(device_id, btclk, btcnt,
                                             &mobile_master_clk, &mobile_master_cnt);

        tg_clk = mobile_master_clk * 2 - 1;

        tg_clk += US_TO_BTCLKS((analysis_interval - decoder_delay_frames -1)*
                  (app_bt_stream_get_dma_buffer_delay_us()/2)/
                  (double)factor_reference);

        tg_clk &= 0x0fffffff;

        dma_samples = app_bt_stream_get_dma_buffer_samples()/2;
        sync_trigger.trigger_time = tg_clk;
        sync_trigger.trigger_skip_frame = 0;
        sync_trigger.trigger_type = APP_TWS_IBRT_AUDIO_TRIGGER_TYPE_RESUME;
        if (lastframe_info.totalSubSequenceNumber){
            sync_trigger.audio_info.sequenceNumber =
                                lastframe_info.sequenceNumber +
                                app_bt_stream_ibrt_trigger_seq_diff_calc(dma_samples, lastframe_info.frame_samples,
                                                                         lastframe_info.totalSubSequenceNumber, analysis_interval);
            uint32_t dma_frame_num = dma_samples/lastframe_info.frame_samples;
            LOG_I("[mismatch_resume_handle] SubSeq:%d frame_num:%d", lastframe_info.curSubSequenceNumber, dma_frame_num);
            if (lastframe_info.curSubSequenceNumber > dma_frame_num){
                LOG_D("[mismatch_resume_handle] > SubSeq:%d frame_num:%d",  lastframe_info.curSubSequenceNumber, dma_frame_num);
                sync_trigger.audio_info.timestamp =
                    lastframe_info.timestamp - (dma_samples - (lastframe_info.curSubSequenceNumber-dma_frame_num + 1)* lastframe_info.frame_samples) + (analysis_interval+1)*dma_samples;
            }else{
                LOG_D("[mismatch_resume_handle] <= SubSeq:%d frame_num:%d",  lastframe_info.curSubSequenceNumber, dma_frame_num);
                sync_trigger.audio_info.timestamp =
                    lastframe_info.timestamp - (dma_samples - (lastframe_info.curSubSequenceNumber + 1)* lastframe_info.frame_samples) + analysis_interval*dma_samples;
            }
        }else{
            sync_trigger.audio_info.sequenceNumber = lastframe_info.sequenceNumber +
                                                     app_bt_stream_ibrt_trigger_seq_diff_calc(dma_samples, lastframe_info.frame_samples,
                                                                                              lastframe_info.totalSubSequenceNumber, analysis_interval);
            sync_trigger.audio_info.timestamp =
                lastframe_info.timestamp - (dma_samples - (lastframe_info.curSubSequenceNumber + 1)* lastframe_info.frame_samples) + analysis_interval*dma_samples;
        }
        sync_trigger.audio_info.curSubSequenceNumber = 0;
        sync_trigger.audio_info.totalSubSequenceNumber = lastframe_info.totalSubSequenceNumber;
        sync_trigger.audio_info.frame_samples = lastframe_info.frame_samples;
        sync_trigger.a2dp_session = bta_tws_a2dp_get_ibrt_session(device_id);
        sync_trigger.factor_reference = factor_reference;


        sync_trigger.handler_cnt = tick + analysis_interval -decoder_delay_frames;

        sync_trigger.mobile_addr = curr_device->remote;

        tws_ctrl_send_cmd(APP_TWS_CMD_SET_TRIGGER_TIME, (uint8_t*)&sync_trigger, sizeof(APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T));
        LOG_I("[mismatch_resume_handle]seq:%d/%d/%d tstp:%d tg(%d) ref:%d", sync_trigger.audio_info.sequenceNumber,
                                                                                   sync_trigger.audio_info.curSubSequenceNumber,
                                                                                   sync_trigger.audio_info.totalSubSequenceNumber,
                                                                                   sync_trigger.audio_info.timestamp,
                                                                                   sync_trigger.trigger_time,
                                                                                   (int32_t)(factor_reference * 10000000));
        osMutexRelease(ibrt_audio_sync_mutex_id);
        return 1;
    }
    osMutexRelease(ibrt_audio_sync_mutex_id);

    return 0;
}

int app_tws_ibrt_audio_sync_mismatch_resume_handle_v2(uint8_t device_id, uint32_t tick)
{
    A2DP_AUDIO_LASTFRAME_INFO_T lastframe_info;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (!(app_tws_ibrt_sync_audio_mismatch_flag_get() & APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NEEDRETRIGGER) ||
         a2dp_audio_refill_packet()){
        return 0;
    }
    app_tws_ibrt_audio_sync_mismatch_flag_set(APP_TWS_IBRT_AUDIO_SYNC_MISMATCH_FLAG_NULL);

    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    if (bts_bt_conn_dev_acl_link_connected(&curr_device->remote)
        && bts_ibrt_conn_a2dp_profile_is_exchanged(&curr_device->remote)
        && !a2dp_audio_lastframe_info_get(&lastframe_info)){

        APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T sync_trigger;
        float factor_reference = 1.0f;

        uint32_t btclk = 0;
        uint16_t btcnt = 0;
        uint32_t mobile_master_clk = 0;
        uint16_t mobile_master_cnt = 0;
        APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config_default = NULL;

        app_tws_ibrt_audio_sync_tune_skip_next_cnt(APP_TWS_IBRT_AUDIO_SYNC_TUNE_SKIP_NEXT_CNT);
        if (app_tws_ibrt_audio_sync_tune_onprocess()){
            app_tws_ibrt_audio_sync_tune_cancel();
        }
        a2dp_audio_sync_reset_data();
        sync_config_default = app_tws_ibrt_audio_sync_config_default_get();
#if defined(MULTI_DMA_TC)
        uint8_t adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        uint32_t dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
        }
#else
        bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif
        app_tws_ibrt_audio_sync_reconfig(sync_config_default);
        factor_reference = sync_config_default->factor_reference;

#if defined(MULTI_DMA_TC)
        adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        if(adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
        }
#else
        bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif
        app_tws_ibrt_audio_mobile_clkcnt_get(device_id, btclk, btcnt,
                                             &mobile_master_clk, &mobile_master_cnt);

        sync_trigger.trigger_time = 0;
        sync_trigger.trigger_skip_frame = 0;
        sync_trigger.trigger_type = APP_TWS_IBRT_AUDIO_TRIGGER_TYPE_RESUME;
        sync_trigger.audio_info.timestamp = lastframe_info.timestamp;
        sync_trigger.audio_info.sequenceNumber = lastframe_info.sequenceNumber;
        sync_trigger.audio_info.curSubSequenceNumber = lastframe_info.curSubSequenceNumber;
        sync_trigger.audio_info.totalSubSequenceNumber = lastframe_info.totalSubSequenceNumber;
        sync_trigger.audio_info.frame_samples = lastframe_info.frame_samples;
        sync_trigger.a2dp_session = bta_tws_a2dp_get_ibrt_session(device_id);
        sync_trigger.factor_reference = factor_reference;

        sync_trigger.handler_cnt = tick;
        sync_trigger.trigger_bt_clk = mobile_master_clk;
        sync_trigger.trigger_bt_cnt = mobile_master_cnt;

        sync_trigger.mobile_addr = curr_device->remote;
        sync_trigger.custom_delay_ms = a2dp_audio_custom_delay_ms_get();
        app_ibrt_send_mobile_link_playback_info((uint8_t*)&sync_trigger, sizeof(APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T));
        LOG_I("[mismatch_resume_handle]seq:%d/%d/%d tstp:%d tg(%d) ref:%d", sync_trigger.audio_info.sequenceNumber,
                                                                                   sync_trigger.audio_info.curSubSequenceNumber,
                                                                                   sync_trigger.audio_info.totalSubSequenceNumber,
                                                                                   sync_trigger.audio_info.timestamp,
                                                                                   sync_trigger.trigger_time,
                                                                                   (int32_t)(factor_reference * 10000000));
        osMutexRelease(ibrt_audio_sync_mutex_id);
        return 1;
    }
    osMutexRelease(ibrt_audio_sync_mutex_id);

    return 0;
}

int app_tws_ibrt_audio_sync_mismatch_resume_handle(uint8_t device_id, uint32_t tick)
{
    ibrt_ctrl_t *p_ibrt_ctrl = app_tws_ibrt_get_bt_ctrl_ctx();

    switch(p_ibrt_ctrl->config.audio_sync_mismatch_resume_version)
    {
        case 2:
            return app_tws_ibrt_audio_sync_mismatch_resume_handle_v2(device_id, tick);
            break;
        case 1:
        default:
            return app_tws_ibrt_audio_sync_mismatch_resume_handle_v1(device_id, tick);
        break;
    }
    return 0;
}
void app_tws_ibrt_audio_sync_tune_skip_next_cnt(int32_t bypass_next_cnt)
{
    LOG_I("%s cnt:%d->%d", __func__, audio_sync_tune_skip_next_cnt, bypass_next_cnt);
    audio_sync_tune_skip_next_cnt = bypass_next_cnt;
}

int app_tws_ibrt_audio_sync_tune_need_skip(void)
{
    LOG_D("%s cnt:%d", __func__, audio_sync_tune_skip_next_cnt);
    return audio_sync_tune_skip_next_cnt;
}

int app_tws_ibrt_audio_sync_tune_skip_next_cnt_proc(void)
{
    if (audio_sync_tune_skip_next_cnt > 0){
        audio_sync_tune_skip_next_cnt--;
    }
    return 0;
}

int app_tws_ibrt_audio_sync_tune_request(APP_TWS_IBRT_AUDIO_SYNC_TUNE_REQ_T *sync_tune)
{
    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    if (sync_tune){
        ibrt_audio_audio_sync_tune_req = *sync_tune;
    }else{
        memset(&ibrt_audio_audio_sync_tune_req, 0, sizeof(APP_TWS_IBRT_AUDIO_SYNC_TUNE_REQ_T));
    }
    osMutexRelease(ibrt_audio_sync_mutex_id);
    return 0;
}

bool app_tws_ibrt_audio_sync_tune_onprocess(void)
{
    return ibrt_audio_audio_sync_tune_req.new_reference_flag ? TRUE : FALSE;
}

int app_tws_ibrt_audio_sync_tune_handle(uint32_t tick)
{
    APP_TWS_IBRT_AUDIO_SYNC_TUNE_T *sync_tune = &ibrt_audio_audio_sync_tune_req.sync_tune;

    if (!ibrt_audio_audio_sync_tune_req.new_reference_flag){
        return 0;
    }

    if ((int32_t)(tick - sync_tune->handler_cnt) >= 0){
        ibrt_audio_audio_sync_tune_req.new_reference_flag = false;
        app_tws_ibrt_audio_sync_new_reference(sync_tune->factor_reference);
    }

    return 0;
}

int app_tws_ibrt_audio_sync_tune_cancel(void)
{
    osMutexWait(ibrt_audio_sync_mutex_id, osWaitForever);
    ibrt_audio_audio_sync_tune_req.new_reference_flag = false;
    a2dp_audio_sync_tune_cancel();
    osMutexRelease(ibrt_audio_sync_mutex_id);
    return 0;
}

#if 0
static APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T next_sync_trigger;
uint32_t test_clk;
uint16_t test_cnt;

void app_tws_ibrt_audio_sync_mismatch_resume_tester(void)
{
    if (bts_bt_conn_dev_acl_link_connected() &&
        app_ibrt_ui_is_profile_exchanged()){

        A2DP_AUDIO_LASTFRAME_INFO_T lastframe_info;
        int analysis_interval = app_tws_ibrt_audio_analysis_interval_get();
        float factor_reference = a2dp_audio_get_output_config()->factor_reference;

        uint32_t btclk;
        uint16_t btcnt;
        uint32_t mobile_master_clk = 0;
        uint16_t mobile_master_cnt = 0;
        uint32_t tg_clk;
        uint32_t dma_samples;

        a2dp_audio_lastframe_info_get(&lastframe_info);

        bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
        app_tws_ibrt_audio_mobile_clkcnt_get(btclk, btcnt,
                                             &mobile_master_clk, &mobile_master_cnt);

        tg_clk = mobile_master_clk * 2 - 1;
        tg_clk += US_TO_BTCLKS((analysis_interval - 1)*
                               (app_bt_stream_get_dma_buffer_delay_us()/2)*
                               (double)factor_reference);
        tg_clk &= 0x0fffffff;

        {
            int32_t diff_clk = 0;
            uint16_t diff_bit = 0;
            int diff_us = 0;;
            int32_t tg_clk_diff;
            tg_clk_diff = (int64_t)(mobile_master_clk * 2 - 1) - (next_sync_trigger.trigger_time);

            diff_us = btdrv_clkcnt_diff(mobile_master_clk, mobile_master_cnt,
                                             test_clk, test_cnt,
                                           &diff_clk, &diff_bit);
            LOG_I("[resume_tester] curr clk:%d cnt:%d clk:%d cnt:%d :%dus",
                mobile_master_clk, mobile_master_cnt,
                test_clk, test_cnt,
                diff_us);

            LOG_I("[resume_tester] curr diff:%d seq_diff:%d seq:%d/%d step:%d", tg_clk_diff,
                next_sync_trigger.audio_info.sequenceNumber - lastframe_info.sequenceNumber,
                next_sync_trigger.audio_info.sequenceNumber, lastframe_info.sequenceNumber,
                US_TO_BTCLKS(app_bt_stream_get_dma_buffer_delay_us()/2));

            test_clk = mobile_master_clk;
            test_cnt = mobile_master_cnt;
        }

        dma_samples = app_bt_stream_get_dma_buffer_samples()/2;
        next_sync_trigger.trigger_time = tg_clk;
        next_sync_trigger.trigger_skip_frame = 0;
        next_sync_trigger.trigger_type = APP_TWS_IBRT_AUDIO_TRIGGER_TYPE_RESUME;
        next_sync_trigger.audio_info.sequenceNumber = lastframe_info.sequenceNumber + analysis_interval;
        next_sync_trigger.audio_info.timestamp =
            lastframe_info.timestamp - (dma_samples - (lastframe_info.curSubSequenceNumber + 1)* lastframe_info.frame_samples) + analysis_interval*dma_samples;
        next_sync_trigger.audio_info.curSubSequenceNumber = 0;
        next_sync_trigger.audio_info.totalSubSequenceNumber = lastframe_info.totalSubSequenceNumber;
        next_sync_trigger.audio_info.frame_samples = lastframe_info.frame_samples;
        next_sync_trigger.audio_info.decoded_frames = lastframe_info.decoded_frames;
        next_sync_trigger.audio_info.sample_rate = lastframe_info.stream_info->sample_rate;
        next_sync_trigger.factor_reference = factor_reference;
        LOG_I("[%s] next seq:%d %d/%d trigger(%d)-->tg(%d)", __func__, next_sync_trigger.audio_info.sequenceNumber,
                                                                  next_sync_trigger.audio_info.curSubSequenceNumber,
                                                                  next_sync_trigger.audio_info.totalSubSequenceNumber,
                                                                  mobile_master_clk * 2, next_sync_trigger.trigger_time);
    }
}

#define LIM_STEP (500)
#define REF_US (23000*25)
#define RMT_CLK_DFT (8)
#define LOC_CLK_DFT (0)
#define INIT_DIFF_US (0)

#define TWS_IBRT_SLAVE_REF_US (REF_US * (1.0f - ((float)LOC_CLK_DFT * 1e-6 )))

int pid_test_a2dp(void)
{
    A2DP_AUDIO_SYNC_PID_T pid;
    float next_ref = 1.0f;
    float next_us;
    long long rmt_us = 0;
    long long loc_us = 0;
    float diff;
    int i;
    float diff_factor = 0;

    memset(&pid, 0, sizeof(pid));

    pid.proportiongain = 0.25f;
    pid.integralgain =   0.002f;
    pid.derivativegain = 0.4f;
    pid.out_max = 0.00008f;
    pid.out_min = -0.00008f;

    loc_us = INIT_DIFF_US;
    rmt_us  = 0;
    next_ref = 1.0f;
    next_us = TWS_IBRT_SLAVE_REF_US;

    //  printf("PID_INIT: next_ref:%f output:%f diff:%f\n\n", next_ref, pid_out, diff);
    for (i = 0; i<100; i++){
    rmt_us  += (long long)(REF_US * (1.0f - (RMT_CLK_DFT*1E-6)));
    loc_us += (int32_t)next_us;
    diff = loc_us - rmt_us;

    LOG_I("input: curr_ref:%f diff:%f\n", (double)next_ref, (double)diff);
    diff_factor = TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(44100, 1024*25, diff);
    a2dp_audio_sync_pid_calc(&pid, -diff_factor);
    next_ref += pid.result;
    next_us = TWS_IBRT_SLAVE_REF_US * next_ref;

    LOG_I("PID_OP: next_ref:%f output:%f diff:%f\n\n", (double)next_ref, (double)pid.result, (double)diff);
    }


//    LOG_I("all done Kp:%f Ki:%f Kd:%f loc:%f rmt:%f", pid.proportiongain, pid.integralgain, pid.derivativegain, next_ref, REF_US * (1.0f + (RMT_CLK_DFT*1E-6)));
    while(1);
}

bool app_tws_ibrt_audio_sync_sampleing_v2_test(float diff_factor)
{
    bool need_update = false;

    IBRT_AUDIO_SYNC_PID_T *pid = &ibrt_audio_sync_pid;
    app_tws_ibrt_audio_sync_pid_proc(pid, diff_factor);
    need_update = true;

    return need_update;
}

int app_tws_ibrt_audio_sync_test_v2(int32_t diff_us)
{
    float diff_factor;
    float curr_diff_us;
    IBRT_AUDIO_SYNC_PID_T *pid = &ibrt_audio_sync_pid;
    int32_t mobile_diff_us = 100;
    uint32_t cnt = 0;
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();
    float factor = sync_config->factor_reference;

    pid->proportiongain = 0.5f;
    pid->integralgain =   0.0f;
    pid->derivativegain = 0.0f;
    pid->deltaDev_last = 0.f;
    pid->alpha = 1.f;
    pid->error[0] = 0.f;
    pid->error[1] = 0.f;
    pid->error[2] = 0.f;
    pid->result = 0.f;

    mobile_diff_us = diff_us;
    diff_factor = TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(44100,
                                                     1024*500,
                                                     mobile_diff_us);
    diff_factor = sync_config->factor_reference * (1 - diff_factor);
    if (app_tws_ibrt_audio_sync_sampleing_v2_test(diff_factor)){
        factor = sync_config->factor_reference;
        IBRT_AUDIO_SYNC_PID_T *pid = &ibrt_audio_sync_pid;
        factor += pid->result;
        if (factor > sync_config->factor_reference + sync_config->factor_limit){
            factor = sync_config->factor_reference + sync_config->factor_limit;
        }else if (factor < sync_config->factor_reference - sync_config->factor_limit){
            factor = sync_config->factor_reference - sync_config->factor_limit;
        }
        LOG_I("audio_sync_tick init mobile_diff_us:%dus", mobile_diff_us);

        LOG_I("audio_sync_tick diff %10.9f->%10.9f end", (double)diff_factor, (double) pid->result);
        LOG_I("audio_sync_tick real factor %10.9f->%10.9f end", (double)factor, (double)factor*44100);
        curr_diff_us = ((1.f/44100.f) - (1/(factor * 44100)))*1024*50;
        mobile_diff_us = (int32_t)((float)(mobile_diff_us) + ((float)curr_diff_us*1e6));
    }

    do{
        diff_factor = TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(44100,
                                                         1024*50,
                                                         mobile_diff_us);
        diff_factor = sync_config->factor_reference * (1 - diff_factor);
        if (app_tws_ibrt_audio_sync_sampleing_v2_test(diff_factor)){
            factor = sync_config->factor_reference;
            IBRT_AUDIO_SYNC_PID_T *pid = &ibrt_audio_sync_pid;
            factor += pid->result;
            if (factor > sync_config->factor_reference + sync_config->factor_limit){
                factor = sync_config->factor_reference + sync_config->factor_limit;
            }else if (factor < sync_config->factor_reference - sync_config->factor_limit){
                factor = sync_config->factor_reference - sync_config->factor_limit;
            }
            LOG_I("audio_sync_tick mobile_diff_us:%dus", mobile_diff_us);

            LOG_I("audio_sync_tick diff %10.9f->%10.9f end", (double)diff_factor, (double) pid->result);
            LOG_I("audio_sync_tick real factor %10.9f->%10.9f end", (double)factor, (double)factor*44100);
            curr_diff_us = ((1.f/44100.f) - (1/(factor * 44100)))*1024*50;
            mobile_diff_us = (int32_t)((float)(mobile_diff_us) + ((float)curr_diff_us*1e6));
        }
        cnt++;
    }while(ABS(mobile_diff_us)>5);
    LOG_I("\n\ncnt:%d spent:%fs, diff_us:%d sampleRate:%f\n\n", cnt, (double)(1.0/44100*1e6*1024*50*cnt/1e6), mobile_diff_us, (double)(44100*factor));

    cnt = 50;
    do{
        diff_factor = TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(44100,
                                                         1024*500,
                                                         mobile_diff_us);
        diff_factor = sync_config->factor_reference * (1 - diff_factor);
        if (app_tws_ibrt_audio_sync_sampleing_v2_test(diff_factor)){
            factor = sync_config->factor_reference;
            IBRT_AUDIO_SYNC_PID_T *pid = &ibrt_audio_sync_pid;
            factor += pid->result;
            if (factor > sync_config->factor_reference + sync_config->factor_limit){
                factor = sync_config->factor_reference + sync_config->factor_limit;
            }else if (factor < sync_config->factor_reference - sync_config->factor_limit){
                factor = sync_config->factor_reference - sync_config->factor_limit;
            }
            LOG_I("audio_sync_tick mobile_diff_us:%dus", mobile_diff_us);

            LOG_I("audio_sync_tick diff %10.9f->%10.9f end", (double)diff_factor, (double) pid->result);
            LOG_I("audio_sync_tick real factor %10.9f->%10.9f end", (double)factor, (double)factor*44100);
            curr_diff_us = ((1.f/44100.f) - (1/(factor * 44100)))*1024*50;
            mobile_diff_us = (int32_t)((float)(mobile_diff_us) + ((float)curr_diff_us*1e6));
        }
    }while(cnt--);
    return 0;
}

int app_tws_ibrt_audio_sync_test(void)
{
    float diff_factor;
    int32_t mobile_diff_us = 100;
    IBRT_AUDIO_SYNC_PID_T *pid = &ibrt_audio_sync_pid;
    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config = app_tws_ibrt_audio_sync_config_get();

    pid->proportiongain = 1.f;
    pid->integralgain =  0.3f;
    pid->derivativegain = 0.f;
    pid->deltaDev_last = 0.f;
    pid->alpha = 1.f;
    pid->error[0] = 0.f;
    pid->error[1] = 0.f;
    pid->error[2] = 0.f;
    pid->result = sync_config->factor_reference;

    diff_factor = TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(44100,
                                                     50*1024,
                                                     mobile_diff_us);
    LOG_I("mobile_diff_us:%d diff_factor:%09d", mobile_diff_us, (int32_t)(diff_factor*1e9));
    app_tws_ibrt_audio_sync_sampleing(diff_factor);
    LOG_I("%s diff_factor*1e9:%09d ", __func__, (int32_t)(diff_factor*1e9));
    app_tws_ibrt_audio_sync_pid_proc(pid, diff_factor);
    LOG_I("%s fix pid->result*1e9:%09d ", __func__, (int32_t)(pid->result*1e9));


    mobile_diff_us = -100;
    pid->proportiongain = 10.f;
    pid->integralgain =  2.f;
    pid->derivativegain = 0.f;
    pid->deltaDev_last = 0.f;
    pid->alpha = 1.f;
    pid->error[0] = 0.f;
    pid->error[1] = 0.f;
    pid->error[2] = 0.f;
    pid->result = sync_config->factor_reference;

    diff_factor = TWS_IBRT_AUDIO_SYNC_DIFF_US2FACTOR(44100,
                                                     50*1024,
                                                     mobile_diff_us);
    LOG_I("mobile_diff_us:%d diff_factor:%09d", mobile_diff_us, (int32_t)(diff_factor*1e9));
    app_tws_ibrt_audio_sync_sampleing(diff_factor);
    LOG_I("%s diff_factor*1e9:%09d ", __func__, (int32_t)(diff_factor*1e9));
    app_tws_ibrt_audio_sync_pid_proc(pid, diff_factor);
    LOG_I("%s fix pid->result*1e9:%09d ", __func__, (int32_t)(pid->result*1e9));
    while(1);
    return 0;
}
#endif
