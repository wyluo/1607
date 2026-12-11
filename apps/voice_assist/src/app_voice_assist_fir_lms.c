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
#ifdef VOICE_ASSIST_FIR_LMS_ENABLED
#include "hal_trace.h"
#include "tgt_hardware.h"
#include "app_anc_assist.h"
#include "anc_assist.h"
#include "anc_assist_anc.h"
#include "anc_process.h"
#include "audio_dump.h"
#include "app_utils.h"
#include "ae_math.h"
#include "hal_timer.h"
#include "app_anc.h"
#include "app_anc_table.h"
#include "cmsis.h"
#include "anc_ff_fir_lms.h"
#include "anc_mc_fir_lms.h"
#include "anc_fir_lms_aec.h"
#include "anc_fir_lms_eq.h"
#include "event_detection.h"
#include "tt_noise_reduction.h"
#include "feedback_canceller.h"
#include "hal_codec.h"
#include "cmsis_os.h"
#include "app_voice_assist_anc_assist.h"
#include "app_voice_assist_optimal_tf.h"
#include "app_voice_assist_fir_lms.h"
#include "app_voice_assist_anc_sync.h"
#include "anc_fir_coeff_config.h"
#include "app_voice_assist_fir_lms_thread.h"
#include "app_voice_assist_event_detection_thread.h"
#include "app_voice_assist_fir_heap.h"
#include "sensor_hub_core.h"
#include "app_anc_sync.h"
#if defined(FIR_ADAPT_ANC_DSP)
#include "app_mcpp_comm.h"
#include "app_mcpp.h"
#include "mcpp_server.h"
#include "voice_assist_fir_lms_mcpp.h"
#endif

// #define TT_NOISE_REDUCTION
// #define TT_AFC

// #define VOICE_FIR_LMS_DUMP_REMOTE
// #define VOICE_FIR_LMS_DUMP_LOCAL
#if defined(VOICE_FIR_LMS_DUMP_LOCAL) || defined(VOICE_FIR_LMS_DUMP_REMOTE)
static short tmp_data[FIR_BLOCK_SIZE];
#endif

extern const struct_anc_cfg * anc_coef_list_50p7k[];
extern ANC_FF_FIR_LMS_CFG_T fir_lms_cfg;
// will copy fir_lms_cfg to algo_init_cfg
static ANC_FF_FIR_LMS_CFG_T algo_init_cfg;

static uint32_t _index;
static POSSIBLY_UNUSED const uint8_t* const user_name = (const uint8_t*)"fir_lms";

#define ANC_ASSIST_USER_FIR_LMS  (_index)

#define FIR_LMS_TEXT_LOCATION

static int32_t _fir_tool_debug = 0;
static EventDetectionState *event_st = NULL;
#ifdef MC_FIR_LMS_ENABLED
static ANCMCFirLmsSt *mc_fir_st[FIR_CHANNEL_NUM] = {NULL, };
#endif
static ANCFFFirLmsSt *fir_st[FIR_CHANNEL_NUM]= {NULL, };
#ifdef FIR_LMS_AEC_ENABLED
static ANCFFFIRlmsAecSt *aec_st[FIR_CHANNEL_NUM]= {NULL, };
#endif

#if defined(RTOS)
#if (FIR_CHANNEL_NUM == 2)  // STEREO
// stereo
#define FREQ_FIR_LOW       (HAL_CMU_FREQ_52M)
#define FREQ_FIR_MID       (HAL_CMU_FREQ_104M)
#if (ADAPT_FF_MIC_NUM == 2) // DUAL FIR
// NEED 290M/288M, asking FAE how to configure the FREQ
#define FREQ_FIR_HIGH      (HAL_CMU_FREQ_208M)
#else
#define FREQ_FIR_HIGH      (HAL_CMU_FREQ_208M)
#endif
#else                       // TWS
#if defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
// tws dual core
#define FREQ_FIR_LOW       (HAL_CMU_FREQ_52M)
#define FREQ_FIR_MID       (HAL_CMU_FREQ_104M)
#define FREQ_FIR_HIGH      (HAL_CMU_FREQ_104M)
#else
// tws single core
#define FREQ_FIR_LOW       (HAL_CMU_FREQ_52M)
#define FREQ_FIR_MID       (HAL_CMU_FREQ_104M)
#define FREQ_FIR_HIGH      (HAL_CMU_FREQ_208M)
#endif
#endif
typedef enum {
    SET_FREQ_NONE = 0,
    SET_FREQ_FIR_LOW,
    SET_FREQ_FIR_MID,
    SET_FREQ_FIR_HIGH,
    SET_FREQ_TT_LOW,
    SET_FREQ_TT_HIGH,
    SET_FREQ_NUM,
} set_freq_enum_t;
static set_freq_enum_t _set_freq_state = SET_FREQ_NONE;
#endif

#if defined(__NuttX__)
typedef enum {
    SENSOR_CPU0 = 0,
    SENSOR_CPU1 = 1,
    SENSOR_CPU_QTY
} _SENSOR_CPU_T;

static int _thread_switch_to_cpu(osThreadId thread_id, _SENSOR_CPU_T cpu_id)
{
    int thread;
    int ret = 0;
    osThreadDef_t *p_thread_def = NULL;

    p_thread_def = (osThreadDef_t *)thread_id;
    thread = p_thread_def->thread;
    if (thread < 0) {
        TRACE(1, "thread:%d error please check!!!!!\n", thread);
        return 2;
    }

    cpu_set_t cpu_set = 1 << 0;
    cpu_set_t cpu_set_curr;
    if (SENSOR_CPU1 == cpu_id) {
        cpu_set = 1 << 1;
    }
    nxsched_get_affinity(thread, sizeof(cpu_set_curr), &cpu_set_curr);
    if (cpu_set != cpu_set_curr) {
        sched_setaffinity(thread, sizeof(cpu_set), &cpu_set);
        TRACE(2, "thread:%d switch to cpu:%d", thread, cpu_id);
    } else {
        ret = 1;
    }

    return ret;
}
#endif

#if defined(RTOS)
static osMutexId _set_freq_mutex_id = NULL;
osMutexDef(_set_freq_mutex);

static void _set_freq_create_lock(void)
{
    if (_set_freq_mutex_id == NULL) {
        _set_freq_mutex_id = osMutexCreate((osMutex(_set_freq_mutex)));
    }
}

static void _set_freq_destroy_lock(void)
{
    if (_set_freq_mutex_id != NULL) {
        osMutexRelease(_set_freq_mutex_id);
        _set_freq_mutex_id = NULL;
    }
}

static void _set_freq_lock(void)
{
    osMutexWait(_set_freq_mutex_id, osWaitForever);
}

static void _set_freq_unlock(void)
{
    osMutexRelease(_set_freq_mutex_id);
}
#endif

#ifdef TT_NOISE_REDUCTION
static TtNsState *ns_st[FIR_CHANNEL_NUM] = {NULL,};
static int32_t _voice_assist_tt_noise_reduction_handler(float *coeffs, uint32_t num, enum AUD_CHANNEL_MAP_T map);
#endif

#ifdef TT_AFC
static AfcState *afc_st = NULL;
static int32_t _voice_assist_afc_handler(float *coeffs, uint32_t num);
#endif

WEAK void anc_dehowl_enable(bool en)
{
}

WEAK void anc_tt_pass_mc_enable(bool en)
{
}

WEAK void anc_fir_open(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T anc_type)
{
}

static struct_anc_fir_cfg fir_stream_cfg;

void app_voice_assist_fir_lms_set_fir_HW_work_mode(int mode)
{
    if (mode == ANC_CUSTOM_MODE_ANC) {
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_len = 0;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0] = 0 * 32768 * 256;

#if !defined(CHIP_BEST1605)
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_len = 0;
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_tt_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_coef[0] = 0 * 32768 * 256;
#endif

#if (FIR_CHANNEL_NUM == 2)
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_len = 0;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0] = 0 * 32768 * 256;

        fir_stream_cfg.anc_fir_cfg_tt_r.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_tt_r.fir_len = 0;
        fir_stream_cfg.anc_fir_cfg_tt_r.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_tt_r.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_tt_r.fir_coef[0] = 0 * 32768 * 256;
#endif

        anc_fir_open(&fir_stream_cfg, ANC_FEEDFORWARD);
        anc_fir_open(&fir_stream_cfg, ANC_TALKTHRU);

        anc_tt_pass_mc_enable(false);
        anc_dehowl_enable(false);
    }else if (mode == ANC_CUSTOM_MODE_FIR_ANC || mode == ANC_CUSTOM_MODE_ADAPTIVE_DEEP_ANC) {
#if (ADAPT_FF_MIC_NUM == 1)
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0] = FIR_COEF_0 * 32767 * 256;

#if (FIR_CHANNEL_NUM == 2)
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0] = FIR_COEF_0 * 32767 * 256;
#endif

        anc_fir_open(&fir_stream_cfg, ANC_FEEDFORWARD);
        anc_set_fir_cfg(&fir_stream_cfg, ANC_FEEDFORWARD);
#endif

#if (ADAPT_FF_MIC_NUM == 2) // dual FIR
#if (FIR_CHANNEL_NUM == 1) && defined(CHIP_BEST1605)
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0] = FIR_COEF_0 * 32767 * 256;

        fir_stream_cfg.anc_fir_cfg_ff_r.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0] = FIR_COEF_0 * 32767 * 256;

        anc_fir_open(&fir_stream_cfg, ANC_FEEDFORWARD);
        anc_set_fir_cfg(&fir_stream_cfg, ANC_FEEDFORWARD);
#endif

#if (FIR_CHANNEL_NUM == 1) && defined(CHIP_BEST1702)
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0] = FIR_COEF_0 * 32767 * 256;

        anc_fir_open(&fir_stream_cfg, ANC_FEEDFORWARD);
        anc_set_fir_cfg(&fir_stream_cfg, ANC_FEEDFORWARD);

        fir_stream_cfg.anc_fir_cfg_tt_r.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_tt_r.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_tt_r.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_tt_r.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_tt_r.fir_coef[0] = FIR_COEF_0 * 32767 * 256;

        anc_fir_open(&fir_stream_cfg, ANC_TALKTHRU);
        anc_set_fir_cfg(&fir_stream_cfg, ANC_TALKTHRU);
#endif

#if (FIR_CHANNEL_NUM == 2) && defined(CHIP_BEST1702)
        fir_stream_cfg.anc_fir_cfg_ff1_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff1_l.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff1_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff1_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff1_l.fir_coef[0] = FIR_COEF_0 * 32767 * 256;
        
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0] = FIR_COEF_0 * 32767 * 256;

        anc_fir_open(&fir_stream_cfg, ANC_FEEDFORWARD);
        anc_set_fir_cfg(&fir_stream_cfg, ANC_FEEDFORWARD);
        anc_fir_open(&fir_stream_cfg, ANC_FEEDFORWARD1);
        anc_set_fir_cfg(&fir_stream_cfg, ANC_FEEDFORWARD1);

        fir_stream_cfg.anc_fir_cfg_tt_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_tt_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_coef[0] = FIR_COEF_0 * 32767 * 256;

        fir_stream_cfg.anc_fir_cfg_tt_r.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_tt_r.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_tt_r.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_tt_r.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_tt_r.fir_coef[0] = FIR_COEF_0 * 32767 * 256;

        anc_fir_open(&fir_stream_cfg, ANC_TALKTHRU);
        anc_set_fir_cfg(&fir_stream_cfg, ANC_TALKTHRU);
#endif
#endif

        anc_tt_pass_mc_enable(false);
        anc_dehowl_enable(false);
    } else if (mode == ANC_CUSTOM_MODE_TT) {
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_len = 0;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0] = 0 * 32768 * 256;

#if !defined(CHIP_BEST1605)
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_len = 0;
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_tt_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_tt_l.fir_coef[0] = 0 * 32768 * 256;
#endif

        anc_fir_open(&fir_stream_cfg, ANC_FEEDFORWARD);
        anc_fir_open(&fir_stream_cfg, ANC_TALKTHRU);

        anc_tt_pass_mc_enable(true);
        anc_dehowl_enable(false);
    } else if (mode == ANC_CUSTOM_MODE_FIR_TT || mode == ANC_CUSTOM_MODE_ADAPTIVE) {
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0] = (int32_t)(FIR_COEF_0 * 32767 * 256);

#if (FIR_CHANNEL_NUM == 2)
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0], AUD_COEF_LEN);
        fir_stream_cfg.anc_fir_cfg_ff_r.fir_coef[0] = (int32_t)(FIR_COEF_0 * 32767 * 256);
#endif

        anc_fir_open(&fir_stream_cfg, ANC_FEEDFORWARD);
        anc_tt_pass_mc_enable(true);
        anc_dehowl_enable(false);

        anc_set_fir_cfg(&fir_stream_cfg, ANC_FEEDFORWARD);
    }else if (mode == ANC_CUSTOM_MODE_DEBUG) {
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_bypass_flag = 0;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_len = LOCAL_FIR_LEN / 12;
        fir_stream_cfg.anc_fir_cfg_ff_l.fir_step = 12;
        arm_fill_q31(0, &fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[0], AUD_COEF_LEN);
        for (size_t i = 0; i < LOCAL_FIR_LEN / 12; i++){
            fir_stream_cfg.anc_fir_cfg_ff_l.fir_coef[i] = (int32_t)(0*32767*256);
        }

        anc_fir_open(&fir_stream_cfg, ANC_FEEDFORWARD);
        anc_set_fir_cfg(&fir_stream_cfg, ANC_FEEDFORWARD);
    }
}

void app_voice_assist_fir_lms_init_fir_gain(void)
{
#ifdef SERIES_FIR
    anc_fir_set_gain(-12);
#else
    anc_fir_set_gain(0);
#endif
}

bool app_voice_assist_fir_lms_need_run_fir(uint32_t custom_mode)
{
    if (custom_mode == ANC_CUSTOM_MODE_FIR_ANC) {
        return true;
    }
    if (custom_mode == ANC_CUSTOM_MODE_FIR_TT) {
        return true;
    }
    if (custom_mode == ANC_CUSTOM_MODE_ADAPTIVE) {
        return true;
    }
    if (custom_mode == ANC_CUSTOM_MODE_ADAPTIVE_DEEP_ANC) {
        return true;
    }

    return false;
}

#if !defined(FIR_ADAPT_ANC_M55) && !defined(FIR_ADAPT_ANC_DSP)
static struct_anc_fir_cfg fir_cache_cfg = {
    .anc_fir_cfg_ff_l.fir_bypass_flag = 0,
    .anc_fir_cfg_ff_l.fir_len = LOCAL_FIR_LEN,
    .anc_fir_cfg_ff_l.fir_coef[0] = 0 * 32768 * 256,
    .anc_fir_cfg_mc_l.fir_bypass_flag = 0,
    .anc_fir_cfg_mc_l.fir_len = LOCAL_FIR_LEN,
    .anc_fir_cfg_mc_l.fir_coef[0] = 0.5 * 32768 * 256,
};

static int stop_flag = 0;
int32_t *fir_coeff_cache = NULL;
int32_t *fir_coeff_cache2 = NULL;
int32_t *mc_fir_coeff_cache = NULL;
#endif

/*
lijiayi1         -11.599780
zhoujiayi1       -11.944938        -11.7

menglinkui2       -10.130689
zhouruolin2       -10.970635
lvyuyan2         -10.493400      -10.5

lixiaojuan2       -8.845212
wangqinsheng2     -8.763390
zhuzhihao2        -9.058938     -8.9
*/

static EventDetectionRes event_res;
typedef struct
{
    ANCFFFirLmsSt *anc_inst[FIR_CHANNEL_NUM];
    ANC_FF_FIR_LMS_STAGE last_stage;
    ANC_FF_FIR_LMS_STAGE stage;
    uint32_t frame_count;
    uint32_t pnc_total_frame;
    uint32_t switch_total_frame;
    uint32_t anc_total_frame;
    uint32_t switch_mode_frame;
    uint32_t adapt_iir_frame;
    int32_t mips_needed;
    app_anc_mode_t mode;
    FIR_LMS_CALIB_GAIN calib_gain[FIR_CHANNEL_NUM];
    FIR_LMS_CALIB_GAIN adc_gain[FIR_CHANNEL_NUM];
    bool fir_enable;
    bool fir_status;
    int32_t tt_algo_status;
    uint32_t ff_iir_ind;
    float choose_mode_feat;
    fir_adapt_mode_t fir_adapt_mode;
    int32_t fir_adapt_mode_change;
    float adapt_ctrl_HT_gain;
    float Dscale;
    FIR_LMS_FILTER_CACHE_T cache_cfg[FIR_CHANNEL_NUM];
} voice_assist_fir_lms_inst;

void app_voice_assist_fir_lms_set_bth_cfg(void* cfg)
{
    if (memcmp(cfg, &fir_lms_cfg, sizeof(ANC_FF_FIR_LMS_CFG_T)) == 0) {
        TRACE(0, "[%s] cfg is the same, no need to set", __FUNCTION__);
        return;
    }

    TRACE(0, "[%s] update cfg", __FUNCTION__);
    memcpy(&fir_lms_cfg, cfg, sizeof(ANC_FF_FIR_LMS_CFG_T));
}

static voice_assist_fir_lms_inst ctx =
{
    .fir_enable = true,
    .fir_status = true,
    .ff_iir_ind = 0,
    .choose_mode_feat = 0,
    .Dscale = 1.0f,
    .adapt_ctrl_HT_gain = 1.0f,
};

static void app_voice_assist_fir_lms_reset_adapt_ctrl_gain(void)
{
    ctx.adapt_ctrl_HT_gain = 1.0;
    ctx.Dscale = 1.0;
}

static voice_assist_fir_lms_inst *voice_assist_get_ctx(void)
{
    return &ctx;
}

uint32_t voice_assist_get_ctx_ff_iir_ind(void)
{
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();
    return ctx->ff_iir_ind;
}

static void app_voice_assist_fir_lms_return_adapt_ctrl_handler(float gain)
{
    //not support switching anc mode by defalut
#if 0
    if (app_anc_get_curr_mode() != APP_ANC_MODE_OFF){
        if (ctx.adapt_ctrl_HT_gain > EPS && gain <= EPS){
            app_anc_switch(APP_ANC_MODE_ADAPT_DEEP_ANC);
        }else if(ctx.adapt_ctrl_HT_gain <= EPS && gain > EPS){
            app_anc_switch(APP_ANC_MODE_ADAPT);
        }else{
            app_voice_assist_fir_lms_update_HT_gain(gain);
        }
    }
#else
    app_voice_assist_fir_lms_update_HT_gain(gain);
#endif
}

void app_voice_assist_fir_lms_update_HT_gain(float gain)
{
    app_anc_set_gain_f32(ANC_GAIN_USER_ADAPT_CONTROL, ANC_TALKTHRU, gain, 1);
    ctx.adapt_ctrl_HT_gain = gain;
    TRACE(0,"noise adapt control gain :%de-2",(int)(gain*100));
    app_voice_assist_fir_lms_set_d_scale(gain);
}

typedef enum
{
    ANC_FF_FIR_LMS_CMD_SET_CFG = 0,
    ANC_FF_FIR_LMS_CMD_SET_FIR_CFG,
    ANC_FF_FIR_LMS_CMD_RETURN_RES,
    ANC_FF_FIR_LMS_CMD_SET_IIR,
    ANC_FF_FIR_LMS_CMD_RETURN_ADAPT_CTRL_GAIN,
    ANC_FF_FIR_LMS_CMD_RETURN_DENOISE,
    ANC_FF_FIR_LMS_CMD_STAGE_CHANGED,
} ANC_FF_FIR_LMS_CMD;

typedef enum
{
    ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_OFF = 0,
    ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_ON,
    ANC_FF_FIR_LMS_CTRL_SET_ANC_MODE,
    ANC_FF_FIR_LMS_CTRL_START_FIR,
    ANC_FF_FIR_LMS_CTRL_STOP_FIR,
    ANC_FF_FIR_LMS_CTRL_SET_FIR_FLAG,
    ANC_FF_FIR_LMS_CTRL_SET_CALIB_GAIN,
    ANC_FF_FIR_LMS_CTRL_SET_ADC_GAIN,
    ANC_FF_FIR_LMS_CTRL_SET_FB_GAIN,
    ANC_FF_FIR_LMS_CTRL_SET_TT_NS_CFG,
    ANC_FF_FIR_LMS_CTRL_SET_TT_ALGO_STATUS,
    ANC_FF_FIR_LMS_CTRL_RESET_EVENT,
    ANC_FF_FIR_LMS_CTRL_SET_NOISE_STATUS,
    ANC_FF_FIR_LMS_CTRL_SET_ADAPT_CONTROL_MODE,
    ANC_FF_FIR_LMS_CTRL_SET_D,
    ANC_FF_FIR_LMS_CTRL_GET_ADAPT_CONTROL_GAIN,
    ANC_FF_FIR_LMS_CTRL_DESTROY_FIR_STATE,
    ANC_FF_FIR_LMS_CTRL_RECREATE_FIR_STATE,
    ANC_FF_FIR_LMS_CTRL_NUM,
} ANC_FF_FIR_LMS_CTRL;

typedef struct
{
    enum ANC_TYPE_T type;
    aud_fir_item cfg;
} voice_assist_anc_fir_cfg;

typedef struct
{
    app_anc_mode_t mode;
    enum ANC_TYPE_T type;
    ANC_GAIN_TIME gain_delay;
} voice_assist_anc_cfg;

typedef struct
{
    ANC_FF_FIR_LMS_STAGE last_stage;
    ANC_FF_FIR_LMS_STAGE stage;
} voice_assist_fir_lms_stage_info;

#define MAX_ADAPT_IIR_BAND (6)

typedef struct
{
    enum ANC_TYPE_T type;
    uint32_t index;
    int32_t coeffs[6*MAX_ADAPT_IIR_BAND];
    int32_t coeffs_len;
    enum AUD_CHANNEL_MAP_T map;
} voice_assist_anc_iir_cfg;

int32_t fir_lms_anc_set_cfg(app_anc_mode_t mode, enum ANC_TYPE_T anc_type, ANC_GAIN_TIME anc_gain_delay);

static void app_voice_assist_fir_lms_get_adc_gain_impl(FIR_LMS_CALIB_GAIN *adc_gain);

WEAK int32_t event_detection_set_fir_flag(EventDetectionState* st, uint32_t flag)
{
    return 0;
}

#define STAGE_NUM (3)
const static float faet_thd[STAGE_NUM] = {1000, -10.5, -8.9};
int32_t app_voice_assist_fir_lms_choose_mode(float feat, bool update_flag)
{
    if (isnan(feat)) {
        TRACE(2, "[%s] One or more mic data errors, the feature is NAN", __FUNCTION__);
        return 0;
    }
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();
    int32_t best_mode = STAGE_NUM;
    ctx->ff_iir_ind = STAGE_NUM;

    // float feat = anc_ff_fir_lms_get_TF_feature(ctx->anc_inst[0]);

    float ff_calib_gain_db = LIN2DB(ctx->calib_gain[0].ff_gain/512.0);
    feat -= ff_calib_gain_db;
    for (int32_t i = 0; i < STAGE_NUM; i++){
        if(feat < faet_thd[i]){
            best_mode = i;
            ctx->ff_iir_ind = i;
            break;
        }
    }
    // // best_mode = best_mode + 6; //20 mode, starting at 6
    // float dist = 0.0;
    // float dist_min = 100.0;
    // for (int32_t i = 0; i < STAGE_NUM; i++){
    //     dist = ABS(feat - faet_thd[i]);
    //     if (dist_min > dist){
    //         dist_min = dist;
    //         best_mode = i + 7;
    //     }
    // }

    TRACE(2, "[%s] ff_calib=%ddB feat = %de-2 best_mode = mode %d", __FUNCTION__,(int)ff_calib_gain_db, (int)(feat * 100), best_mode);

    if (best_mode != 0 && update_flag) {
        fir_lms_anc_set_cfg(best_mode, ANC_FEEDFORWARD, ANC_GAIN_NO_DELAY);
        // fir_lms_anc_set_cfg(best_mode, ANC_FEEDFORWARD | ANC_TALKTHRU, ANC_GAIN_NO_DELAY);  // update for multi channel

        anc_ff_fir_lms_update_choose_mode_index(ctx->anc_inst[0], best_mode);
    }

    return 0;
}

static fir_adapt_mode_t app_voice_assist_get_fir_adapt_mode(app_anc_mode_t anc_mode)
{
    anc_custom_mode_t custom_mode = app_anc_table_get_custom_mode(anc_mode);
    fir_adapt_mode_t  fir_adapt_mode = FIR_ADAPT_INVALID;
    if (custom_mode == ANC_CUSTOM_MODE_FIR_ANC){
        fir_adapt_mode = FIR_ADAPT_ANC;
    }else if(custom_mode == ANC_CUSTOM_MODE_FIR_TT){
        fir_adapt_mode = FIR_ADAPT_HT;
    }else if(custom_mode == ANC_CUSTOM_MODE_ADAPTIVE){
        fir_adapt_mode = FIR_ADAPT_CTRL;
    }else{
        TRACE(0,"%s: Invalid custom mode: %d", __func__, custom_mode);
    }

    return fir_adapt_mode;
}

static struct_anc_cfg iir_cfg;
static void app_voice_assist_init_iir_cfg(const struct_anc_cfg *cfg)
{
    TRACE(0,"[%s]...",__func__);
    memcpy(&iir_cfg, cfg, sizeof(struct_anc_cfg));
}

#ifdef ADAPT_ANC_TEST_MODE
static POSSIBLY_UNUSED const int32_t iir_10db_100hz_peak_coeff[78] = {
#include "iir_10db_100hz_peak_coeff.txt"
};
#endif
       
static void app_voice_assist_set_iir_coeffs(enum ANC_TYPE_T anc_type, uint32_t index, int32_t *coeffs, int32_t len, enum AUD_CHANNEL_MAP_T map)
{
#ifdef ANC_TARGET_CMD_01
    // ada_iir update coeff on tt_r
    map = AUD_CHANNEL_MAP_CH1;
    anc_type = ANC_TALKTHRU;
#endif

#ifdef ADAPT_ANC_TEST_MODE
    memcpy(coeffs, &iir_10db_100hz_peak_coeff[0], len * sizeof(int32_t));
#endif
    if(map == AUD_CHANNEL_MAP_CH0) {
        if (anc_type & ANC_FEEDFORWARD) {
            memcpy(&iir_cfg.anc_cfg_ff_l.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
#if defined(CHIP_BEST1702)
        if (anc_type & ANC_FEEDFORWARD1) {
            memcpy(&iir_cfg.anc_cfg_ff1_l.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
        if (anc_type & ANC_FEEDFORWARD2) {
            memcpy(&iir_cfg.anc_cfg_ff2_l.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
        if (anc_type & ANC_FEEDFORWARD3) {
            memcpy(&iir_cfg.anc_cfg_ff3_l.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
#endif
        if (anc_type & ANC_FEEDBACK) {
            memcpy(&iir_cfg.anc_cfg_fb_l.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
#if defined(CHIP_BEST1702)
        if (anc_type & ANC_FEEDBACK1) {
            memcpy(&iir_cfg.anc_cfg_fb1_l.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
#endif
        if (anc_type & ANC_TALKTHRU) {
            memcpy(&iir_cfg.anc_cfg_tt_l.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
    }
    if(map == AUD_CHANNEL_MAP_CH1) {
        if (anc_type & ANC_FEEDFORWARD) {
            memcpy(&iir_cfg.anc_cfg_ff_r.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
#if defined(CHIP_BEST1702)
        if (anc_type & ANC_FEEDFORWARD1) {
            memcpy(&iir_cfg.anc_cfg_ff1_r.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
        if (anc_type & ANC_FEEDFORWARD2) {
            memcpy(&iir_cfg.anc_cfg_ff2_r.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
        if (anc_type & ANC_FEEDFORWARD3) {
            memcpy(&iir_cfg.anc_cfg_ff3_r.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
#endif
        if (anc_type & ANC_FEEDBACK) {
            memcpy(&iir_cfg.anc_cfg_fb_r.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
#if defined(CHIP_BEST1702)
        if (anc_type & ANC_FEEDBACK1) {
            memcpy(&iir_cfg.anc_cfg_fb1_r.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
#endif
        if (anc_type & ANC_TALKTHRU) {
            memcpy(&iir_cfg.anc_cfg_tt_r.iir_coef[index], coeffs, len * sizeof(int32_t));
        }
    }
    anc_set_cfg(&iir_cfg, anc_type, 0);
    // TRACE(0,"coeffs[0]=0x%x coeffs[2]=0x%x coeffs[4]=0x%x len=%d",coeffs[0],coeffs[2],coeffs[4],len);
}

static POSSIBLY_UNUSED int32_t _assist_anc_dsp_result_callback(void *buf, uint32_t len, void *other, uint32_t sub_cmd)
{
    // TRACE(0,"[%s] get data is %d and %d", __func__, ((struct_anc_fir_cfg *)buf)->anc_fir_cfg_ff_l.fir_len, sub_cmd);
    // TRACE(0, "[%s] sub_cmd = %d", __FUNCTION__, sub_cmd);

    switch (sub_cmd) {
    case ANC_FF_FIR_LMS_CMD_SET_CFG:
    {
        voice_assist_anc_cfg *iir_cfg = (voice_assist_anc_cfg *)buf;
        if (iir_cfg->mode > APP_ANC_MODE_OFF && iir_cfg->mode < APP_ANC_MODE_QTY) {
            /* Temporarily comment out to resolve the 1605 FIR_LMS crash issue. A formal fix will be submitted later. */
            // anc_set_cfg(anc_coef_list_50p7k[iir_cfg->mode], iir_cfg->type, iir_cfg->gain_delay);
            app_voice_assist_init_iir_cfg(anc_coef_list_50p7k[iir_cfg->mode]);
        } else {
            TRACE(0, "[%s] invalid mode %d", __FUNCTION__, iir_cfg->mode);
        }
        break;
    }
    case ANC_FF_FIR_LMS_CMD_SET_IIR:
    {
        voice_assist_anc_iir_cfg *iir_cfg = (voice_assist_anc_iir_cfg *)buf;
        app_voice_assist_set_iir_coeffs(iir_cfg->type, iir_cfg->index, iir_cfg->coeffs, iir_cfg->coeffs_len / sizeof(int32_t), iir_cfg->map);
        break;
    }
    case ANC_FF_FIR_LMS_CMD_RETURN_ADAPT_CTRL_GAIN:
    {
        if (app_anc_get_curr_mode() != APP_ANC_MODE_OFF){
            float gain_new = *(float *)buf;
            app_voice_assist_fir_lms_return_adapt_ctrl_handler(gain_new);
        }
        break;
    }
    case ANC_FF_FIR_LMS_CMD_RETURN_DENOISE:
    {
        POSSIBLY_UNUSED denoise_res_t *res = (denoise_res_t *)buf;
        TRACE(0,"return denoise :%de-2 %de-2 %de-2", (int)(res->base_denoise*100),(int)(res->iir_denoise*100),(int)(res->fir_denoise*100));
        break;
    }
    case ANC_FF_FIR_LMS_CMD_RETURN_RES:
    {
        uint32_t ff_ch_num = MAX_FF_CHANNEL_NUM, fb_ch_num = MAX_FB_CHANNEL_NUM;
        EventDetectionRes *res = (EventDetectionRes *)buf;
        if (any_of_u32(res->ff_gain_changed, ff_ch_num, ANC_ASSIST_ALGO_STATUS_CHANGED) ||
            any_of_u32(res->fb_gain_changed, fb_ch_num, ANC_ASSIST_ALGO_STATUS_CHANGED)) {
            anc_assist_anc_set_gain_coef(res->ff_gain_changed, res->ff_gain_id, res->ff_gain, ff_ch_num, res->fb_gain_changed, res->fb_gain_id, res->fb_gain, fb_ch_num);
        }

        // TODO: deal with stereo headphone
        if (res->curve_changed[0]) {
            anc_assist_anc_switch_curve(res->curve_id[0], res->curve_index[0]);
        }

        if (res->fir_flag_changed) {
            anc_assist_anc_switch_fir_flag(res->fir_flag_id, res->fir_flag); //to do
        }

        if (res->curve_changed[0]) {
            if (res->noise_status[0] == NOISE_STATUS_STRONG_ANC) {
                TRACE(4, "[noise_status]change to strong");
            } else if (res->noise_status[0] == NOISE_STATUS_MIDDLE_ANC) {
                TRACE(3, "[noise_status]change to middle");
            } else if (res->noise_status[0] == NOISE_STATUS_LOWER_ANC) {
                TRACE(2, "[noise_status]change to low");
            } else if (res->noise_status[0] == NOISE_STATUS_QUIET_ANC) {
                TRACE(1, "[noise_status]change to quiet");
            } else {
                TRACE(1, "[noise_status]change to quiet extremely");
            }
        }

        if (res->noise_level_changed[0]) {
            TRACE(0,"noise_level :%d",res->noise_level[0]);
        }

        if (res->wind_level_changed[0]) {
            TRACE(0,"wind_level :%d",res->wind_level);
        }

        break;
    }
    case ANC_FF_FIR_LMS_CMD_STAGE_CHANGED:
    {
        voice_assist_fir_lms_stage_info *stage_info = (voice_assist_fir_lms_stage_info *)buf;
        TRACE(2, "[%s] stage changed, last_stage=%d, stage=%d", __FUNCTION__, stage_info->last_stage, stage_info->stage);
        break;
    }
    default:
        TRACE(0, "[%s] cmd  = %d,is invalid", __FUNCTION__, sub_cmd);
        break;
    }

    return 0;
}

static POSSIBLY_UNUSED int32_t app_voice_assist_fir_lms_ctrl(anc_assist_user_t user, uint32_t ctrl, uint8_t *buf, uint32_t len)
{
#if defined(FIR_ADAPT_ANC_DSP) && defined(MCPP_VERSION_STRING)
    return fir_lms_mcpp_capture_ctrl(ctrl, buf, len);
#elif defined(FIR_ADAPT_ANC_DSP)
	return app_mcpp_capture_algo_ctl(APP_MCPP_USER_VOICE_ASSIST_FIR_LMS, ctrl, buf, len, APP_MCPP_SYNC);
#elif defined(FIR_ADAPT_ANC_M55)
    return app_anc_assist_ctrl(user, ctrl, buf, len);
#else
    return voice_assist_fir_lms_set_cfg(ctrl, buf, len);
#endif
}

static POSSIBLY_UNUSED int32_t app_voice_assist_fir_lms_ctrl_async(anc_assist_user_t user, uint32_t ctrl, uint8_t *buf, uint32_t len)
{
#if defined(FIR_ADAPT_ANC_DSP) && defined(MCPP_VERSION_STRING)
    return fir_lms_mcpp_capture_ctrl(ctrl, buf, len);
#elif defined(FIR_ADAPT_ANC_DSP)
	return app_mcpp_capture_algo_ctl(APP_MCPP_USER_VOICE_ASSIST_FIR_LMS, ctrl, buf, len, APP_MCPP_NOTIFY);
#elif defined(FIR_ADAPT_ANC_M55)
    return app_anc_assist_ctrl(user, ctrl, buf, len);
#else
    return voice_assist_fir_lms_set_cfg(ctrl, buf, len);
#endif
}

#if defined(FIR_ADAPT_ANC_DSP)
static POSSIBLY_UNUSED void app_voice_assist_fir_lms_receive_data_handler(uint8_t* ptr, short len)
{
    app_voice_assist_core_interact_data_t *receive_data = (app_voice_assist_core_interact_data_t *)ptr;
    //TRACE(2, "<receive data>assist_user:%d len:%d", receive_data->user, receive_data->len);
    _assist_anc_dsp_result_callback(receive_data->buf, receive_data->len,
                                                                NULL, receive_data->sub_cmd);
}
#endif

int32_t voice_assist_fir_lms_set_echo_cfg(void)
{
    TRACE(0, "[%s]", __FUNCTION__);
#if(FIR_CHANNEL_NUM == 1)
#if defined(CODEC_ECHO_PATH_VER) && (CODEC_ECHO_PATH_VER >= 2)
    //ref_l:music data;ref_r:music+anc
    TRACE(1,"[%s] set echo1 after anc", __func__);
    hal_codec_set_echo_ch1(HAL_CODEC_ECHO_CHAN_DAC_DATA_DBG_OUT_L); //on the one channel mode, need to use another echo ch
    hal_codec_set_echo_ch1_rate(HAL_CODEC_ECHO_RATE_384K);
    hal_codec_set_echo1_path(HAL_CODEC_ECHO_PATH_HBF4_DATA_IN);

#ifdef ANC_TARGET_CMD_01
    hal_codec_set_echo_rate(HAL_CODEC_ECHO_RATE_384K);
    hal_codec_set_echo_ch(HAL_CODEC_ECHO_CHAN_DAC_DATA_OUT_L);
    hal_codec_set_echo_path(HAL_CODEC_ECHO_PATH_DAC_2_6_UP_OUT);  //default chan L: EQ+DAC2
#endif
#else
    //ref_l:music+anc data;ref_r:music
    hal_codec_set_echo_path(HAL_CODEC_ECHO_PATH_ALL);
    hal_codec_set_echo1_path(HAL_CODEC_ECHO_PATH_DAC1_DAC2_PSAP);
#endif
#elif (FIR_CHANNEL_NUM == 2)
#if defined(CODEC_ECHO_PATH_VER) && (CODEC_ECHO_PATH_VER >= 2)
    hal_codec_set_echo_path(HAL_CODEC_ECHO_PATH_HBF4_DATA_IN);
    hal_codec_set_echo1_path(HAL_CODEC_ECHO_PATH_HBF4_DATA_IN);
#else
    hal_codec_set_echo_path(HAL_CODEC_ECHO_PATH_ALL);
    hal_codec_set_echo1_path(HAL_CODEC_ECHO_PATH_ALL);
#endif
#endif
    TRACE(0, "[%s]", __FUNCTION__);
    // anc_adc_data_select(ANC_ADC_ADC_ADD_MC); //fb DAM data

    return 0;
}

int32_t app_voice_assist_fir_lms_reset(void)
{
#if defined(FIR_ADAPT_ANC_DSP) || defined(FIR_ADAPT_ANC_M55)
    // TODO: Add app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS);
#else
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        anc_ff_fir_lms_reset(fir_st[i], 0, AUD_CHANNEL_MAP_CH0 << i);
    }
#endif
    return 0;
}

void set_fixed_fir_filter(void)
{
#if defined(FIR_ADAPT_ANC_DSP) || defined(FIR_ADAPT_ANC_M55)
    // TODO: Add fir_lms_mcpp_capture_ctrl(ANC_ASSIST_USER_FIR_LMS);
#elif defined(FREEMAN_ENABLED_STERO)
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        anc_ff_fir_lms_reset(fir_st[i], 0, AUD_CHANNEL_MAP_CH0 << i);
    }
#else
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        anc_ff_fir_lms_reset(fir_st[i], 1, AUD_CHANNEL_MAP_CH0 << i);
    }
#endif
}

int32_t app_voice_assist_fir_lms_enable_fir(bool enable)
{
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();

    ctx->fir_enable = enable;

    app_voice_assist_fir_lms_set_fir_status(ctx->fir_status);

    return 0;
}

int32_t app_voice_assist_fir_lms_set_fir_status(bool enable)
{
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();

    ctx->fir_status = enable;

    if (ctx->fir_enable & ctx->fir_status) {
        app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_ON, NULL, 0);
    } else {
        app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_OFF, NULL, 0);
    }

    return 0;
}

int32_t app_voice_assist_fir_lms_set_tt_algo_status(int32_t enable)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_TT_ALGO_STATUS, (uint8_t *)&enable, sizeof(int32_t));

    return 0;
}

int32_t app_voice_assist_fir_lms_set_adapt_control_status(noise_adapt_control_mode_t algo_mode, bool init_flag)
{
    uint32_t mode;
    if (init_flag) {
        mode = algo_mode | NOISE_ADAPT_CONTROL_INIT_MODE_FLAG;
    }else{
        mode = algo_mode;
    }
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_ADAPT_CONTROL_MODE, (uint8_t *)&mode, sizeof(uint32_t));

    return 0;
}

int32_t app_voice_assist_fir_lms_set_d_scale(float value)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_D, (uint8_t *)&value, sizeof(value));
    return 0;
}

int32_t app_voice_assist_fir_lms_get_adapt_control_gain(float *gain)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_GET_ADAPT_CONTROL_GAIN, (uint8_t *)gain, sizeof(float));

    return 0;
}

int32_t app_voice_assist_fir_lms_destroy_fir_state(void)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_DESTROY_FIR_STATE, NULL, 0);

    return 0;
}

int32_t app_voice_assist_fir_lms_create_fir_state(void)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_RECREATE_FIR_STATE, NULL, 0);

    return 0;
}

int32_t app_voice_assist_fir_lms_reset_event(void)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_RESET_EVENT, NULL,0);

    return 0;
}

int32_t app_voice_assist_fir_lms_set_anc_mode(app_anc_mode_t mode)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_ANC_MODE, &mode, sizeof(mode));

    return 0;
}

int32_t app_voice_assist_fir_lms_update_adc_gain(void)
{
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();
    app_voice_assist_fir_lms_get_adc_gain_impl(ctx->adc_gain);

    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_ADC_GAIN, (uint8_t *)&ctx->adc_gain, sizeof(ctx->adc_gain));

    return 0;
}

int32_t app_voice_assist_fir_lms_set_fir_flag(uint32_t fir_flag)
{
    app_voice_assist_fir_lms_ctrl_async(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_FIR_FLAG, (uint8_t *)&fir_flag, sizeof(fir_flag));

    return 0;
}

int32_t app_voice_assist_fir_lms_set_fb_gain(float gain)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_FB_GAIN, (uint8_t *)&gain, sizeof(gain));

    return 0;
}

int32_t app_voice_assist_fir_lms_set_noise_status(noise_status_t noise_status)
{
    app_voice_assist_fir_lms_ctrl(_index, ANC_FF_FIR_LMS_CTRL_SET_NOISE_STATUS, (uint8_t *)&noise_status, sizeof(noise_status));

    return 0;
}

int32_t app_voice_assist_fir_lms_set_tt_ns_cfg(void *cfg)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_TT_NS_CFG, (uint8_t *)cfg, sizeof(TtNsConfig));

    return 0;
}

int32_t app_voice_assist_fir_lms_start_fir(void)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_START_FIR, NULL, 0);

    return 0;
}

int32_t app_voice_assist_fir_lms_stop_fir(void)
{
    app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_STOP_FIR, NULL, 0);

    return 0;
}

#if defined(FIR_ADAPT_ANC_DSP) || defined(FIR_ADAPT_ANC_M55)
int32_t _voice_assist_fir_lms_return_res_handler(EventDetectionRes *res);
#endif

int32_t fir_lms_return_res_handler(EventDetectionRes *res)
{
#if defined(FIR_ADAPT_ANC_DSP) || defined(FIR_ADAPT_ANC_M55)
    return _voice_assist_fir_lms_return_res_handler(res);
#else
    return _assist_anc_dsp_result_callback(res, sizeof(EventDetectionRes), NULL, ANC_FF_FIR_LMS_CMD_RETURN_RES);
#endif
}

#if defined(FIR_ADAPT_ANC_DSP) || defined(FIR_ADAPT_ANC_M55)
int32_t _voice_assist_anc_set_cfg_handler(app_anc_mode_t mode, enum ANC_TYPE_T anc_type, ANC_GAIN_TIME anc_gain_delay);
#endif

int32_t fir_lms_anc_set_cfg(app_anc_mode_t mode, enum ANC_TYPE_T anc_type, ANC_GAIN_TIME anc_gain_delay)
{
    if (mode <= APP_ANC_MODE_OFF || mode >= APP_ANC_MODE_QTY) {
        TRACE(0, "[%s] invalid mode %d", __FUNCTION__, mode);
        return -1;
    }

#if defined(FIR_ADAPT_ANC_DSP) || defined(FIR_ADAPT_ANC_M55)
    return _voice_assist_anc_set_cfg_handler(mode, anc_type, anc_gain_delay);
#else
    return anc_set_cfg(anc_coef_list_50p7k[mode - 1], anc_type, anc_gain_delay);
#endif
}

#if defined(FIR_ADAPT_ANC_DSP) || defined(FIR_ADAPT_ANC_M55)
int32_t _voice_assist_set_iir_handler(enum ANC_TYPE_T anc_type, uint32_t index, uint8_t *coeffs, int32_t len, enum AUD_CHANNEL_MAP_T map);
#endif

FIR_LMS_TEXT_LOCATION
int32_t fir_lms_anc_set_iir(enum ANC_TYPE_T anc_type, uint32_t index, int32_t *coeffs, int32_t len, enum AUD_CHANNEL_MAP_T map)
{
#if defined(FIR_ADAPT_ANC_DSP) || defined(FIR_ADAPT_ANC_M55)
    ASSERT(len % 6 == 0, "[%s] Each stage must contains 6 coeffs", __FUNCTION__);
    ASSERT(len / 6 <= MAX_ADAPT_IIR_BAND, "[%s] max support 6 band", __FUNCTION__);
    return _voice_assist_set_iir_handler(anc_type, index, (uint8_t *)coeffs, len * sizeof(int32_t), map);
#else
    app_voice_assist_set_iir_coeffs(anc_type, index, coeffs, len, map);
    return 0;
#endif
}

#if defined(APP_MCPP_CLI) || defined(FIR_ADAPT_ANC_M55)
static int32_t _voice_assist_app_anc_adapt_control_set_gain_handler(float gain);
#endif
FIR_LMS_TEXT_LOCATION
static int32_t app_anc_adapt_control_set_gain(float gain)
{
#if defined(APP_MCPP_CLI) || defined(FIR_ADAPT_ANC_M55)
    return _voice_assist_app_anc_adapt_control_set_gain_handler(gain);
#else
    return _assist_anc_dsp_result_callback(&gain, sizeof(float), NULL, ANC_FF_FIR_LMS_CMD_RETURN_ADAPT_CTRL_GAIN);
#endif
}
#if defined(CHIP_BEST1702)

#if (FIR_CHANNEL_NUM == 2)
#if (ADAPT_FF_MIC_NUM == 2)
#define DEFAULT_ANC_FIR_CH0_L   ANC_FIR_CHANNEL_FF1_L
#define DEFAULT_ANC_FIR_CH0_R   ANC_FIR_CHANNEL_FF_R
#define DEFAULT_ANC_FIR_CH1_L   ANC_FIR_CHANNEL_TT_L
#define DEFAULT_ANC_FIR_CH1_R   ANC_FIR_CHANNEL_TT_R
#else
#define DEFAULT_ANC_FIR_CH0_L   ANC_FIR_CHANNEL_FF_L
#define DEFAULT_ANC_FIR_CH0_R   ANC_FIR_CHANNEL_FF_R
#endif
#elif (FIR_CHANNEL_NUM == 1)
#if (ADAPT_FF_MIC_NUM == 2)
#define DEFAULT_ANC_FIR_CH0_L   ANC_FIR_CHANNEL_FF_L
#define DEFAULT_ANC_FIR_CH1_L   ANC_FIR_CHANNEL_TT_R
#else
#define DEFAULT_ANC_FIR_CH0_L   ANC_FIR_CHANNEL_FF_L
#endif
#endif

#elif defined(CHIP_BEST1607) || defined(CHIP_BEST1605)

// only support 1ch/2ch on tws
STATIC_ASSERT(FIR_CHANNEL_NUM == 1,
    "CHIP_BEST1607/CHIP_BEST1605 only support tws");

#define DEFAULT_ANC_FIR_CH0_L   ANC_FIR_CHANNEL_FF_L
#if (ADAPT_FF_MIC_NUM == 2)
#define DEFAULT_ANC_FIR_CH1_L   ANC_FIR_CHANNEL_FF_R
#endif

#elif defined(CHIP_BEST1502P)

// only support 1ch on tws or stereo
STATIC_ASSERT(ADAPT_FF_MIC_NUM == 1,
    "CHIP_BEST1502P only support mono channel");

#define DEFAULT_ANC_FIR_CH0_L   ANC_FIR_CHANNEL_FF_L
#if (FIR_CHANNEL_NUM == 2)
#define DEFAULT_ANC_FIR_CH0_R   ANC_FIR_CHANNEL_FF_R
#endif

#else

#error "Unsupported chip for anc fir path config"

#endif

#ifndef DEFAULT_ANC_FIR_CH0_L
#define DEFAULT_ANC_FIR_CH0_L   ANC_FIR_CHANNEL_QTY
#endif

#ifndef DEFAULT_ANC_FIR_CH1_L
#define DEFAULT_ANC_FIR_CH1_L   ANC_FIR_CHANNEL_QTY
#endif

#ifndef DEFAULT_ANC_FIR_CH0_R
#define DEFAULT_ANC_FIR_CH0_R   ANC_FIR_CHANNEL_QTY
#endif

#ifndef DEFAULT_ANC_FIR_CH1_R
#define DEFAULT_ANC_FIR_CH1_R   ANC_FIR_CHANNEL_QTY
#endif

static ANC_FIR_CHANNEL_T anc_fir_path[FIR_CHANNEL_NUM][ADAPT_FF_MIC_NUM] = {
    {
        DEFAULT_ANC_FIR_CH0_L,
#if (ADAPT_FF_MIC_NUM > 1)
        DEFAULT_ANC_FIR_CH1_L,
#endif
    },
#if (FIR_CHANNEL_NUM > 1)
    {
        DEFAULT_ANC_FIR_CH0_R,
#if (ADAPT_FF_MIC_NUM > 1)
        DEFAULT_ANC_FIR_CH1_R,
#endif
    },
#endif
};

#ifdef ADAPT_ANC_TEST_MODE
#ifdef SERIES_FIR
#define FIR_COEF_SCALE (0.25)
#else
#define FIR_COEF_SCALE (1.0)
#endif
static POSSIBLY_UNUSED const float fir_10db_800hz_notch_coeff[320] = {
#include "fir_10db_800hz_notch_coeff.txt"
};
#endif

FIR_LMS_TEXT_LOCATION
int32_t dsp_set_anc_fir_cfg(const float *coeff, uint32_t num, uint32_t ch, enum AUD_CHANNEL_MAP_T map)
{
#ifdef ADAPT_ANC_TEST_MODE
    static float fir_coef[LOCAL_FIR_LEN / 12];
    arm_scale_f32(fir_10db_800hz_notch_coeff, FIR_COEF_SCALE, fir_coef, LOCAL_FIR_LEN / 12);
    coeff = fir_coef;
#endif

    ASSERT(ch < ADAPT_FF_MIC_NUM, "invalid ch(%d), max %d", ch, ADAPT_FF_MIC_NUM - 1);
    ASSERT(map < (1 << FIR_CHANNEL_NUM), "invalid map(%d), max %d", map, (1 << (FIR_CHANNEL_NUM - 1)));

#if defined(FIR_ADAPT_ANC_DSP)
    ANC_FIR_CHANNEL_T fir_channel = anc_fir_path[map >> 1][ch];

    anc_fir_set_coeff(fir_channel, coeff, num);
#elif defined(FIR_ADAPT_ANC_M55)
    static voice_assist_anc_fir_cfg fir_cfg;

    uint8_t user = ANC_ASSIST_USER_FIR_LMS;
    uint8_t cmd = ANC_FF_FIR_LMS_CMD_SET_FIR_CFG;

    fir_cfg.type = anc_type;
    memcpy(&fir_cfg.cfg, cfg, sizeof(struct_anc_fir_cfg));
    anc_assist_dsp_send_result_to_bth_via_fifo(user, (uint8_t *)&fir_cfg, sizeof(voice_assist_anc_fir_cfg), (uint8_t)cmd);
#else
    anc_set_fir_cfg(cfg, anc_type);
#endif
    return 0;
}

WEAK int32_t app_anc_get_calib_gain(FIR_LMS_CALIB_GAIN *calib_gain)
{
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        calib_gain[i].ff_gain = 512;
        calib_gain[i].fb_gain = 512;
        calib_gain[i].mc_gain = 512;
    }
    TRACE(0, "[%s] Warning: please impl this function", __FUNCTION__);

    return 0;
}

static void _voice_assist_ff_fir_convergence(void)
{
    TRACE(0, "[%s] Warning: please impl this function", __FUNCTION__);
}

#if defined(ANC_ASSIST_VPU)
#define ANC_FIR_CH_NUM (MAX_FF_CHANNEL_NUM + MAX_FB_CHANNEL_NUM + MAX_TALK_CHANNEL_NUM + MAX_REF_CHANNEL_NUM + 1)
#else
#define ANC_FIR_CH_NUM (MAX_FF_CHANNEL_NUM + MAX_FB_CHANNEL_NUM + MAX_TALK_CHANNEL_NUM + MAX_REF_CHANNEL_NUM)
#endif

//map from hal_codec_apply_anc_adc_gain_offset
static void app_voice_assist_fir_lms_get_adc_gain_impl(FIR_LMS_CALIB_GAIN *adc_gain)
{
    float gain = 1.f;
#if ANC_FF_MIC_CH_L & AUD_CHANNEL_MAP_ANA_ALL
    hal_codec_get_adc_gain(ANC_FF_MIC_CH_L, &gain);
#endif
    adc_gain[0].ff_gain = gain;
    gain = 1.f;
#if ANC_FB_MIC_CH_L & AUD_CHANNEL_MAP_ANA_ALL
    hal_codec_get_adc_gain(ANC_FB_MIC_CH_L, &gain);
#endif
    adc_gain[0].fb_gain = gain;
    TRACE(0,"[%s] ff_l gain:%de-2 ,fb_l gain:%de-2", __func__, (int)(adc_gain[0].ff_gain*100),(int)(adc_gain[0].fb_gain*100));
#if (FIR_CHANNEL_NUM == 2)
    gain = 1.f;
#if ANC_FF_MIC_CH_R & AUD_CHANNEL_MAP_ANA_ALL
    hal_codec_get_adc_gain(ANC_FF_MIC_CH_R, &gain);
#endif
    adc_gain[1].ff_gain = gain;
    gain = 1.f;
#if ANC_FB_MIC_CH_R & AUD_CHANNEL_MAP_ANA_ALL
    hal_codec_get_adc_gain(ANC_FB_MIC_CH_R, &gain);
#endif
    adc_gain[1].fb_gain = gain;
    TRACE(0,"[%s] ff_r gain:%de-2 ,fb_r gain:%de-2", __func__, (int)(adc_gain[1].ff_gain*100),(int)(adc_gain[1].fb_gain*100));
#endif
}

int32_t app_voice_assist_fir_lms_open(app_anc_mode_t mode)
{
    TRACE(0, "[%s] fir lms start stream", __func__);

#if defined(FIR_ADAPT_ANC_DSP)
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();
#endif

#if !defined(FIR_ADAPT_ANC_DSP) && !defined(FIR_ADAPT_ANC_M55)
    stop_flag = 0;
    voice_assist_fir_lms_open(share_list);
#elif defined(FIR_ADAPT_ANC_DSP)
#if defined(VOICE_ASSIST_FF_FIR_LMS_M55_HIFI)
    app_sysfreq_req(APP_SYSFREQ_USER_FIR_LMS, APP_SYSFREQ_104M);
#else
    app_sysfreq_req(APP_SYSFREQ_USER_FIR_LMS, APP_SYSFREQ_52M);
#endif
#endif

#if defined(FIR_ADAPT_ANC_DSP)
//todo
    static FIR_LMS_MCPP_PCM_INFO_T pcm_info;
    pcm_info.sample_rate = FIR_SAMPLE_RATE;
    pcm_info.sample_bytes = sizeof(uint32_t);
    pcm_info.frame_len = FIR_BLOCK_SIZE;
    pcm_info.algo_frame_len = FIR_BLOCK_SIZE;
    pcm_info.channel_num = ANC_FIR_CH_NUM;

    fir_lms_mcpp_enable(true);
    fir_lms_mcpp_capture_open(&pcm_info, mode, &fir_lms_cfg);

#ifdef ANC_ASSIST_SUPPORT_FOUR_REF
    int m55_alloc_mem = malloc_dsp_mem_size();
    int ctl_data = m55_alloc_mem;
    app_mcpp_capture_algo_ctl(APP_MCPP_USER_VOICE_ASSIST_FIR_LMS, MCPP_FRAMEWORK_ALLOC_MEM_CTL, &ctl_data, sizeof(int), true);
    POSSIBLY_UNUSED uint8_t *alloc_buffer = (uint8_t *)ctl_data;
    malloc_dsp_mem_addr(alloc_buffer);
#endif

    if (ctx->fir_enable) {
        app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_RECREATE_FIR_STATE, NULL, 0);
        app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_ON, NULL, 0);
    }
    app_voice_assist_fir_lms_set_anc_mode(mode);
#endif

    anc_fir_lms_eq_init(FIR_SAMPLE_RATE, FIR_BLOCK_SIZE);
    app_anc_assist_open(ANC_ASSIST_USER_FIR_LMS);
#ifdef ANC_APP
    app_voice_assist_anc_sync_open();
#endif

    //fir_coeff_cache = fir_lms_coeff_cache(fir_st);
    //mc_fir_coeff_cache = mc_fir_lms_coeff_cache(fir_st);

#ifdef VOICE_FIR_LMS_DUMP_LOCAL
    audio_dump_init(FIR_BLOCK_SIZE, sizeof(short), 3);
#endif

    // close fb anc for adaptive anc, it is better not to open it during the init state
    // anc_set_gain(0, 0, ANC_FEEDBACK);

#if defined(FIR_ADAPT_ANC_M55)
    if (ctx->fir_enable) {
        app_anc_assist_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_ON, NULL, 0);
    } else {
        app_anc_assist_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_OFF, NULL, 0);
    }
    app_voice_assist_fir_lms_set_anc_mode(mode);
    app_anc_assist_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_CALIB_GAIN, (uint8_t *)&calib_gain, sizeof(calib_gain));
    app_sysfreq_req(APP_SYSFREQ_USER_FIR_LMS, APP_SYSFREQ_26M);
#endif

    app_voice_assist_init_iir_cfg(anc_coef_list_50p7k[0]);

    return 0;
}

extern uint8_t is_a2dp_or_sco_on_starting(void);
int32_t app_anc_assist_fir_lms_open(app_anc_mode_t mode)
{
    TRACE(3, "[%s]  Starting:%d ", __func__, is_a2dp_or_sco_on_starting());
    app_voice_assist_fir_lms_open(mode);

    return 0;
}

int32_t app_anc_assist_fir_lms_close(void)
{
    app_voice_assist_fir_lms_close();
    return 0;
}

int32_t app_voice_assist_fir_lms_close(void)
{
    TRACE(0, "[%s] fir lms close stream", __func__);

    app_anc_assist_close(ANC_ASSIST_USER_FIR_LMS);
#ifdef ANC_APP
    app_voice_assist_anc_sync_close();
#endif

#if defined(FIR_ADAPT_ANC_DSP)
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();

    if (ctx->fir_enable) {
        app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_OFF, NULL, 0);
        app_voice_assist_fir_lms_ctrl(ANC_ASSIST_USER_FIR_LMS, ANC_FF_FIR_LMS_CTRL_DESTROY_FIR_STATE, NULL, 0);
    }

    fir_lms_mcpp_capture_close();
#elif defined(FIR_ADAPT_ANC_M55)
#else
    voice_assist_fir_lms_close();
#endif

    anc_fir_lms_eq_destroy();
    app_voice_assist_fir_lms_reset_adapt_ctrl_gain();
    app_sysfreq_req(APP_SYSFREQ_USER_FIR_LMS, APP_SYSFREQ_32K);

#ifdef VOICE_FIR_LMS_DUMP_LOCAL
    audio_dump_deinit();
#endif
    return 0;
}

static POSSIBLY_UNUSED inline bool any_of_lms_state(ANCFFFirLmsSt **status, uint32_t len, void *expected_status)
{
	for (uint32_t i = 0; i < len; i++) {
		if (status[i] == expected_status)
			return true;
	}

	return false;
}

int32_t _voice_assist_fir_lms_return_res_handler(EventDetectionRes *res);

int32_t voice_assist_event_detection_process(process_frame_data_t *buf, EventController* event_control)
{
    if (event_st != NULL) {
// uint32_t start_time = hal_fast_sys_timer_get();
        voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();
        if (ctx->stage > ANC_FF_FIR_LMS_STAGE_IDLE) {
            event_detection_process(event_st, buf, FIR_BLOCK_SIZE, &event_res, event_control);
            // TRACE(0,"------------event_st--------%d us",FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start_time));
        // static uint32_t cnt2 = 0;
        // TRACE(0,"[event_detection_done] cnt = %d", cnt2++);
            if (any_of_u32(event_res.ff_gain_changed, MAX_FF_CHANNEL_NUM, ANC_ASSIST_ALGO_STATUS_CHANGED) ||
                any_of_u32(event_res.fb_gain_changed, MAX_FB_CHANNEL_NUM, ANC_ASSIST_ALGO_STATUS_CHANGED) ||
                any_of_u32(event_res.curve_changed, MAX_FB_CHANNEL_NUM, ANC_ASSIST_ALGO_STATUS_CHANGED) ||
                any_of_u32(event_res.noise_level_changed, MAX_FF_CHANNEL_NUM, ANC_ASSIST_ALGO_STATUS_CHANGED) ||
                any_of_u32(event_res.wind_level_changed, MAX_FF_CHANNEL_NUM, ANC_ASSIST_ALGO_STATUS_CHANGED) ||
                event_res.fir_flag_changed) {
                // TRACE(1, "fir res is change and send to bth");
                fir_lms_return_res_handler(&event_res);
            }
            if (app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_ADAPTIVE||
                app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_ADAPTIVE_DEEP_ANC){
                if(event_res.adapt_control_gain_changed){
                    app_anc_adapt_control_set_gain(event_res.adapt_control_gain);
                }
            }
        }
    }
#if defined(FIR_ADAPT_ANC_DSP) && defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
    app_voice_assist_fir_lms_thread_process(buf, event_control);
#endif
    return 0;
}

#ifdef MC_FIR_LMS_ENABLED
int32_t voice_assist_anc_mc_fir_lms_process(process_frame_data_t *buf, EventController* event_control)
{
    ANC_MC_FIR_LMS_STATUS mc_res = ANC_MC_FIR_LMS_STATE_NO_CHANGED;
    float update_mc_fir[50];
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        if (mc_fir_st[i] != NULL){
            float *fb_data = buf->fb_mic[i];
            float *ref_data_before = buf->ref[2*i];
            // uint32_t start_time1 = hal_fast_sys_timer_get();
            mc_res = anc_mc_fir_lms_process(mc_fir_st[i],ref_data_before, fb_data, FIR_BLOCK_SIZE, event_control, update_mc_fir, AUD_CHANNEL_MAP_CH0 << i);
            // TRACE(0,"------------mc_fir_st--------%d us",FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start_time1));
            if (ANC_MC_FIR_LMS_STATE_CHANGED_TO_CONVERGENT == mc_res) {
                anc_ff_fir_lms_update_mc_fir(fir_st[i], update_mc_fir);
            }
        }
    }

    return 0;
}
#endif

static int32_t _voice_assist_fir_lms_stage_changed_handler(ANC_FF_FIR_LMS_STAGE last_stage, ANC_FF_FIR_LMS_STAGE stage);

FIR_LMS_TEXT_LOCATION
int32_t voice_assist_anc_ff_fir_lms_process(process_frame_data_t *buf, EventController* event_control)
{
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();

    if (any_of_lms_state(fir_st, FIR_CHANNEL_NUM, NULL))
        return 0;

    POSSIBLY_UNUSED ANC_FF_FIR_LMS_RES res[FIR_CHANNEL_NUM] = {0,};

// uint32_t start_time2 = hal_fast_sys_timer_get();
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
#if (ADAPT_FF_MIC_NUM == 2) // dual FIR
#if (FIR_CHANNEL_NUM == 2)
        float* mic_data[5] = {buf->ff_mic[i], buf->fb_mic[i], buf->ref[i+2], buf->talk_mic[i], buf->ff_mic[i+2]};
#else
        float* mic_data[4] = {buf->ff_mic[i], buf->fb_mic[i], buf->ref[i+1], buf->talk_mic[i]};
#endif
#else                       // single FIR
#if (FIR_CHANNEL_NUM == 2)
        float* mic_data[3] = {buf->ff_mic[i], buf->fb_mic[i], buf->ref[i]};
#else
        float* mic_data[3] = {buf->ff_mic[i], buf->fb_mic[i], buf->ref[i+1]};
#endif
#endif
        res[i] = anc_ff_fir_lms_process(fir_st[i], mic_data, FIR_BLOCK_SIZE, ctx->stage, event_control, AUD_CHANNEL_MAP_CH0 << i);
    }

    bool convergent_flag = true;
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        if (res[i] != ANC_FF_FIR_LMS_RES_CONVERGENT) {
            convergent_flag = false;
            break;
        }
    }
    event_detection_set_convergent_flag(event_st, convergent_flag);

// TRACE(0,"------------ff_fir--------%d us",FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start_time2));
#if defined(FIR_ADAPT_ANC_DSP)
    // mcpp_srv_ff_fir_process_done();
#endif

    ctx->frame_count += 1;

#ifndef NO_OPTIMAL_TF
    if (ctx->stage == ANC_FF_FIR_LMS_STAGE_IDLE) {
        ctx->stage = ANC_FF_FIR_LMS_STAGE_SKIP;
        ctx->frame_count = 0;
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_SKIP){
        if (ctx->frame_count == SKIP_FRAME_COUNT){
            ctx->stage = ANC_FF_FIR_LMS_STAGE_PNC;
            ctx->frame_count = 0;
        }
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_PNC) {
        if (res[0] == ANC_FF_FIR_LMS_RES_PZ_ERR || ctx->frame_count == ctx->pnc_total_frame) {
            ctx->stage = ANC_FF_FIR_LMS_STAGE_WAITING_ANC_ON;
            ctx->frame_count = 0;
        }
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_WAITING_ANC_ON) {
        if (ctx->frame_count == ctx->switch_total_frame) {
#if defined(FIR_ADAPT_ANC_DSP)
            anc_fir_coeff_config_init();
#endif
            ctx->stage = ANC_FF_FIR_LMS_STAGE_ANC;
            ctx->frame_count = 0;
        }
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_ANC) {
        if (res[0] == ANC_FF_FIR_LMS_RES_SZ_ERR) {
            ctx->stage = ANC_FF_FIR_LMS_STAGE_WAITING_ADAPTIVE_ANC_ON;
            ctx->frame_count = 0;
        } else if (ctx->frame_count == ctx->anc_total_frame) {
            ctx->stage = ANC_FF_FIR_LMS_STAGE_WAITING_ADAPTIVE_ANC_ON;
            ctx->choose_mode_feat = anc_ff_fir_lms_get_TF_feature(ctx->anc_inst[0]);
            ctx->choose_mode_feat = 1;  // annotating this line to enable choose mode
            app_voice_assist_fir_lms_choose_mode(ctx->choose_mode_feat, 0);
            ctx->frame_count = 0;
        }
        if (ctx->frame_count == 0) {
            event_detection_set_anc_on_flag(event_st, true);
        }
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_WAITING_ADAPTIVE_ANC_ON) {
        if (app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_FIR_ANC||
            app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_FIR_TT ||
            app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_ADAPTIVE) {
            if (ctx->frame_count == 1) {
                app_voice_assist_fir_lms_choose_mode(ctx->choose_mode_feat, 1);
            }
            if (ctx->frame_count == ctx->switch_mode_frame) {
                ctx->stage = ANC_FF_FIR_LMS_STAGE_ADAPTIVE_IIR;
                ctx->frame_count = 0;
            }
        } else {
            ctx->frame_count = 0;
        }
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_ADAPTIVE_IIR) {
        if (ctx->frame_count == ctx->adapt_iir_frame) {
            ctx->stage = ANC_FF_FIR_LMS_STAGE_ADAPTIVE_ANC;
            ctx->frame_count = 0;
        }
    }
#else
    if (ctx->stage == ANC_FF_FIR_LMS_STAGE_IDLE) {
        ctx->stage = ANC_FF_FIR_LMS_STAGE_SKIP;
        ctx->frame_count = 0;
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_SKIP) {
        if (ctx->frame_count == SKIP_FRAME_COUNT) {
            ctx->stage = ANC_FF_FIR_LMS_STAGE_PNC;
            ctx->frame_count = 0;
        }
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_PNC) {
        if (ctx->frame_count == ctx->pnc_total_frame) {
            ctx->stage = ANC_FF_FIR_LMS_STAGE_WAITING_ANC_ON;
            ctx->frame_count = 0;
        }
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_WAITING_ANC_ON) {
        if (ctx->frame_count == ctx->switch_total_frame) {
#if defined(FIR_ADAPT_ANC_DSP)
            anc_fir_coeff_config_init();
#endif
            if (app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_FIR_ANC) {
                ctx->stage = ANC_FF_FIR_LMS_STAGE_WAITING_ADAPTIVE_ANC_ON;
            } else {
                ctx->stage = ANC_FF_FIR_LMS_STAGE_NORMAL_ANC;
            }
            ctx->frame_count = 0;
        }
        if (ctx->frame_count == 0) {
            event_detection_set_anc_on_flag(event_st, true);
        }
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_WAITING_ADAPTIVE_ANC_ON) {
        if (ctx->frame_count == ctx->switch_mode_frame) {
            ctx->stage = ANC_FF_FIR_LMS_STAGE_ADAPTIVE_IIR;
            ctx->frame_count = 0;
        }
    } else if (ctx->stage == ANC_FF_FIR_LMS_STAGE_ADAPTIVE_IIR) {
        if (ctx->frame_count == ctx->adapt_iir_frame) {
            ctx->stage = ANC_FF_FIR_LMS_STAGE_ADAPTIVE_ANC;
            ctx->frame_count = 0;
        }
    }
#endif

    if (ctx->last_stage != ctx->stage) {
        TRACE(2, "[%s] switch stage %s to stage %s", __FUNCTION__, stage_desc[ctx->last_stage], stage_desc[ctx->stage]);
        _voice_assist_fir_lms_stage_changed_handler(ctx->last_stage, ctx->stage);
        ctx->last_stage = ctx->stage;
    }

    if (ctx->stage == ANC_FF_FIR_LMS_STAGE_NORMAL_ANC &&
        ctx->tt_algo_status == 1 &&
        app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_FIR_TT) {
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
#if defined(TT_AFC) || defined(TT_NOISE_REDUCTION)
                POSSIBLY_UNUSED float *ff = buf->ff_mic[i];
                POSSIBLY_UNUSED float *ref_before =buf->ref[i];
                POSSIBLY_UNUSED uint32_t lock, start_time, end_time;
#endif

#ifdef TT_AFC
                // lock = int_lock();
                // start_time = hal_fast_sys_timer_get();
                afc_process(afc_st, ff, ref_before, ff, FIR_BLOCK_SIZE, _voice_assist_afc_handler);
                // end_time = hal_fast_sys_timer_get();
                // int_unlock(lock);
                // TRACE(0,"-----afc process---------------%d us, cpu freq: %d",FAST_TICKS_TO_US(end_time - start_time), hal_sysfreq_get());
#endif

#ifdef TT_NOISE_REDUCTION
                // lock = int_lock();
                // start_time = hal_fast_sys_timer_get();
                tt_ns_process(ns_st[i], ff, FIR_BLOCK_SIZE, _voice_assist_tt_noise_reduction_handler, AUD_CHANNEL_MAP_CH0 << i);
                // end_time = hal_fast_sys_timer_get();
                // int_unlock(lock);
                // TRACE(0,"-----ns process---------------%d us, cpu freq: %d",FAST_TICKS_TO_US(end_time - start_time), hal_sysfreq_get());
#endif
            }
    }
    return 0;
}

#if (FIR_SAMPLE_RATE == 32000)
static int16_t dump_data[240];
static POSSIBLY_UNUSED void dump_fir_coeff(int32_t *fir_coeff_cache, uint32_t len)
{
    int32_t *tmp_p = fir_coeff_cache;
    for (uint32_t i = 0; i < 240; i++) {
        dump_data[i] = 0x5555;
    }
    audio_dump_add_channel_data(0, dump_data, 240);

    for (uint32_t j = 0; j < 240; j++) {
        dump_data[j] = *tmp_p++ >> 8;
    }
    audio_dump_add_channel_data(1, dump_data, 240);

    for (uint32_t j = 0; j < 232; j++) {
        dump_data[j] = *tmp_p++ >> 8;
    }
    audio_dump_add_channel_data(2, dump_data, 232);

    audio_dump_run();
}
#elif (FIR_SAMPLE_RATE == 16000)
static int16_t dump_data[120];

POSSIBLY_UNUSED static void dump_fir_coeff(int32_t *fir_coeff_cache, uint32_t len)
{
    int32_t *tmp_p = fir_coeff_cache;
    for (uint32_t i = 0; i < 8; i++) {
        dump_data[i] = 0x5555;
    }

    for (uint32_t j = 8; j < FIR_BLOCK_SIZE; j++) {
        dump_data[j] = *tmp_p++ >> 8;
    }
    audio_dump_add_channel_data(0, dump_data, FIR_BLOCK_SIZE);
    for (uint32_t j = 0; j < FIR_BLOCK_SIZE; j++) {
        dump_data[j] = *tmp_p++ >> 8;
    }
    audio_dump_add_channel_data(1, dump_data, FIR_BLOCK_SIZE);

    audio_dump_run();
}
#endif

POSSIBLY_UNUSED static app_voice_assist_core_interact_data_t ctl_cmd;
static app_voice_assist_core_interact_data_t ctl_cmd_cache;
static bool g_ctl_cache_change_flag = false;

void app_voice_assist_fir_lms_receive_ctl_cache(void *buf, uint32_t len, uint32_t sub_cmd)
{
    memcpy(&ctl_cmd_cache, buf, len);
    g_ctl_cache_change_flag = 1;
}

int voice_assist_fir_lms_process(process_frame_data_t *process_frame_data);

#if !defined(MCX_DSP_NODE)

#ifndef ANC_VPU_MIC_CH
#define ANC_VPU_MIC_CH          (0x0)
#endif

#ifndef ANC_FF_MIC_CH_L
#define ANC_FF_MIC_CH_L        (0x0)
#endif

#ifndef ANC_FF_MIC_CH_R
#define ANC_FF_MIC_CH_R        (0x0)
#endif

#ifndef ANC_FF1_MIC_CH_L
#define ANC_FF1_MIC_CH_L        (0x0)
#endif

#ifndef ANC_FF1_MIC_CH_R
#define ANC_FF1_MIC_CH_R        (0x0)
#endif

static float temp_buf[FIR_BLOCK_SIZE] = {0};
static POSSIBLY_UNUSED int32_t _voice_assist_fir_lms_callback(anc_assist_frame_data_t *buf)
{
    //TRACE(0, "[%s] ...", __func__);
    POSSIBLY_UNUSED float *ff_mic[MAX_FF_CHANNEL_NUM] = {NULL,};
    POSSIBLY_UNUSED float *fb_mic[MAX_FB_CHANNEL_NUM] =  {NULL,};
    POSSIBLY_UNUSED float *talk_mic[MAX_TALK_CHANNEL_NUM] =  {NULL,};
    POSSIBLY_UNUSED float *ref[MAX_REF_CHANNEL_NUM] =  {NULL,};
    POSSIBLY_UNUSED float *vpu = NULL;
    int ret = 0;

    uint32_t loop_cnt = buf->frame_len / FIR_BLOCK_SIZE;
    uint32_t offset = 0;

    uint32_t  mic_buf_index;
    for (uint8_t j = 0; j < MAX_FF_CHANNEL_NUM; j++) {
        if (j == 0) {
            ret = app_anc_assist_get_mic_buf_index(ANC_FF_MIC_CH_L, &mic_buf_index);
        } else if (j == 1) {
            ret = app_anc_assist_get_mic_buf_index(ANC_FF_MIC_CH_R, &mic_buf_index);
        } else if (j == 2) {
            ret = app_anc_assist_get_mic_buf_index(ANC_FF1_MIC_CH_L, &mic_buf_index);
        } else if (j == 3) {
            ret = app_anc_assist_get_mic_buf_index(ANC_FF1_MIC_CH_R, &mic_buf_index);
        }
        if (ret == 0) {
            ff_mic[j] = buf->adc_ch_buf[mic_buf_index];
        } else {
            ff_mic[j] = temp_buf;
        }

    }

    for (uint8_t j = 0; j < MAX_FB_CHANNEL_NUM; j++) {
        if (j == 0) {
            ret = app_anc_assist_get_mic_buf_index(ANC_FB_MIC_CH_L, &mic_buf_index);
        } else if (j == 1) {
            ret = app_anc_assist_get_mic_buf_index(ANC_FB_MIC_CH_R, &mic_buf_index);
        }
        if (ret == 0) {
            fb_mic[j] = buf->adc_ch_buf[mic_buf_index];
        } else {
            fb_mic[j] = temp_buf;
        }
    }

    for (uint8_t j = 0; j < MAX_TALK_CHANNEL_NUM; j++) {
        if (j == 0) {
            ret = app_anc_assist_get_mic_buf_index(ANC_TALK_MIC_CH_L, &mic_buf_index);
        } else if (j == 1) {
            ret = app_anc_assist_get_mic_buf_index(ANC_TALK_MIC_CH_R, &mic_buf_index);
        }
        if (ret == 0) {
            talk_mic[j] = buf->adc_ch_buf[mic_buf_index];
        } else {
            talk_mic[j] = temp_buf;
        }
    }

    for (uint8_t j = 0; j < MAX_REF_CHANNEL_NUM; j++) {
        if (j == 0) {
            ret = app_anc_assist_get_mic_buf_index(ANC_REF_MIC_CH_L, &mic_buf_index);
        } else if (j == 1) {
            ret = app_anc_assist_get_mic_buf_index(ANC_REF_MIC_CH_R, &mic_buf_index);
        }
        if (ret == 0) {
            ref[j] = buf->adc_ch_buf[mic_buf_index];
        } else {
            ref[j] = temp_buf;
        }
    }

#if defined(ANC_ASSIST_VPU)
#if defined(ANC_ASSIST_VPU_TDM)
        vpu = buf->vpu_mic;
#else
        ret = app_anc_assist_get_mic_buf_index(ANC_VPU_MIC_CH, &mic_buf_index);
        if (ret == 0) {
            vpu = buf->adc_ch_buf[mic_buf_index];
        } else {
            vpu = temp_buf;
        }
#endif
#else
        vpu = temp_buf;
#endif

    static float _temp_buf[MIC_INDEX_QTY * FIR_BLOCK_SIZE];
    for (uint32_t cnt = 0; cnt < loop_cnt; cnt++) {
        static float * input_data[MIC_INDEX_QTY];
        uint32_t j = 0;

        for (uint32_t i = 0; i < MAX_FF_CHANNEL_NUM; i++) {
            memcpy(_temp_buf + j * FIR_BLOCK_SIZE, ff_mic[i] + offset, FIR_BLOCK_SIZE * sizeof(uint32_t));
            input_data[j] = _temp_buf + j * FIR_BLOCK_SIZE;
            j++;
        }

        for (uint32_t i = 0; i < MAX_FB_CHANNEL_NUM; i++) {
            memcpy(_temp_buf + j * FIR_BLOCK_SIZE, fb_mic[i] + offset, FIR_BLOCK_SIZE * sizeof(uint32_t));
            input_data[j] = _temp_buf + j * FIR_BLOCK_SIZE;
            j++;
        }

        for (uint32_t i = 0; i < MAX_TALK_CHANNEL_NUM; i++) {
            memcpy(_temp_buf + j * FIR_BLOCK_SIZE, talk_mic[i] + offset, FIR_BLOCK_SIZE * sizeof(uint32_t));
            input_data[j] = _temp_buf + j * FIR_BLOCK_SIZE;
            j++;
        }

        for (uint32_t i = 0; i < MAX_REF_CHANNEL_NUM; i++) {
            memcpy(_temp_buf + j * FIR_BLOCK_SIZE, ref[i] + offset, FIR_BLOCK_SIZE * sizeof(uint32_t));
            input_data[j] = _temp_buf + j * FIR_BLOCK_SIZE;
            j++;
        }

#ifdef ANC_ASSIST_VPU
        memcpy(_temp_buf + j * FIR_BLOCK_SIZE, vpu + offset, FIR_BLOCK_SIZE * sizeof(uint32_t));
        input_data[j] = _temp_buf + j * FIR_BLOCK_SIZE;
        j++;
#endif

        anc_fir_lms_eq_process_f32(input_data, FIR_BLOCK_SIZE);

#ifdef VOICE_FIR_LMS_DUMP_LOCAL

        uint32_t dump_ch = 0;
        audio_dump_clear_up();

        for(int32_t i = 0; i < FIR_BLOCK_SIZE; i++) {
            tmp_data[i] = (int32_t)input_data[0][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, tmp_data, FIR_BLOCK_SIZE);

        for(int32_t i = 0; i < FIR_BLOCK_SIZE; i++) {
            tmp_data[i] = (int32_t)input_data[1][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, tmp_data, FIR_BLOCK_SIZE);

        for(int32_t i = 0; i < FIR_BLOCK_SIZE; i++) {
            tmp_data[i] = (int32_t)input_data[4][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, tmp_data, FIR_BLOCK_SIZE);

        for(int32_t i = 0; i < FIR_BLOCK_SIZE; i++) {
            tmp_data[i] = (int32_t)input_data[8][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, tmp_data, FIR_BLOCK_SIZE);

        audio_dump_run();
#endif

#if defined(FIR_ADAPT_ANC_DSP)
        APP_MCPP_PCM_T pcm_cfg;
        memset(&pcm_cfg, 0, sizeof(pcm_cfg));
        pcm_cfg.in = _temp_buf;
        pcm_cfg.out = _temp_buf;

        fir_lms_mcpp_capture_process(&pcm_cfg);

        if (g_ctl_cache_change_flag) {
            memcpy(&ctl_cmd, &ctl_cmd_cache, sizeof(app_voice_assist_core_interact_data_t));
            _assist_anc_dsp_result_callback(ctl_cmd.buf, ctl_cmd.len, NULL, ctl_cmd.sub_cmd);
            g_ctl_cache_change_flag = 0;
        }
        offset += FIR_BLOCK_SIZE;
    }
#elif defined(FIR_ADAPT_ANC_M55)
#else
    if (stop_flag == 0) {
        int loop_cnt = 1;
        int offset = 0;

        ASSERT(((len % FIR_BLOCK_SIZE) == 0), "[%s] the 120 data_len is error ", __func__);
        loop_cnt = len / FIR_BLOCK_SIZE;
        for (int i = 0; i < loop_cnt; i++) {
            float *ff_data[MAX_FF_CHANNEL_NUM] = {};
            float *fb_data[MAX_FB_CHANNEL_NUM] = {};
            float *talk_data[MAX_TALK_CHANNEL_NUM] = {};
            float *ref_data[MAX_REF_CHANNEL_NUM] = {};
            float *vpu_data = NULL;
            uint32_t j = 0;
            for (uint32_t i = 0; i < MAX_FF_CHANNEL_NUM; i++){
                ff_data[i] = input_data[j] + offset;
                j++;
            }
            for (uint32_t i = 0; i < MAX_FB_CHANNEL_NUM; i++){
                fb_data[i] = input_data[j] + offset;
                j++;
            }
            for (uint32_t i = 0; i < MAX_TALK_CHANNEL_NUM; i++){
                talk_data[i] = input_data[j] + offset;
                j++;;
            }
            for (uint32_t i = 0; i < MAX_REF_CHANNEL_NUM; i++){
                ref_data[i] = input_data[j] + offset;
                j++;
            }
        #if defined(ANC_ASSIST_VPU)
            vpu_data = input_data[j];
        #endif


            // TRACE(0, "[%s] fir lms process...", __func__);
            process_frame_data_t process_frame_data;

            process_frame_data.ff_mic = ff_data;
            process_frame_data.ff_ch_num = MAX_FF_CHANNEL_NUM;
            process_frame_data.fb_mic = fb_data;
            process_frame_data.fb_ch_num = MAX_FB_CHANNEL_NUM;
            process_frame_data.talk_mic = talk_data;
            process_frame_data.talk_ch_num = MAX_TALK_CHANNEL_NUM;
            process_frame_data.ref = ref_data;
            process_frame_data.ref_ch_num = MAX_REF_CHANNEL_NUM;
            process_frame_data.vpu_mic = vpu_data;
            process_frame_data.frame_len = FIR_BLOCK_SIZE;
            voice_assist_fir_lms_process(&process_frame_data);

            offset += FIR_BLOCK_SIZE;
        }
    } else {
        return 0;
    }
#endif
    return 0;
}
#endif

#if !defined(FIR_ADAPT_ANC_DSP) && !defined(FIR_ADAPT_ANC_M55)
void set_fir_cache(void)
{
    for (uint32_t i = 0; i < LOCAL_FIR_LEN; i++)
        fir_cache_cfg.anc_fir_cfg_ff_l.fir_coef[i]=fir_coeff_cache[i];
    anc_set_fir_cfg(&fir_cache_cfg, ANC_FEEDFORWARD);
}
#ifdef MC_FIR_LMS_ENABLED
void set_mc_fir_cache(void)
{
    for (uint32_t i = 0; i < LOCAL_FIR_LEN; i++)
        fir_cache_cfg.anc_fir_cfg_mc_l.fir_coef[i]=fir_coeff_cache[i];
    anc_set_fir_cfg(&fir_cache_cfg, ANC_MUSICCANCLE);
}
#endif
#endif

#if defined(FIR_ADAPT_ANC_M55) || defined(FIR_ADAPT_ANC_DSP)
// static int32_t *fir_coeff_cache = NULL;
static app_voice_assist_core_interact_data_t interact_data;
extern int32_t fir_lms_mcpp_capture_send_result_to_app(void *buf, uint32_t len);
int32_t _voice_assist_fir_lms_return_res_handler(EventDetectionRes *res)
{
    uint8_t user = ANC_ASSIST_USER_FIR_LMS;
    uint8_t cmd = ANC_FF_FIR_LMS_CMD_RETURN_RES;
#if defined(FIR_ADAPT_ANC_DSP)
    interact_data.user = user;
    interact_data.sub_cmd = cmd;

    memcpy(interact_data.buf, res, sizeof(EventDetectionRes));
    interact_data.len = sizeof(EventDetectionRes);

#if defined(MCPP_VERSION_STRING)
    fir_lms_mcpp_capture_send_result_to_app(&interact_data, sizeof(interact_data));
#else
    mcpp_capture_ctl_cmd_send_handler_done(APP_MCPP_USER_VOICE_ASSIST_FIR_LMS, &interact_data, sizeof(interact_data));
#endif
#elif defined(FIR_ADAPT_ANC_M55)
    anc_assist_dsp_send_result_to_bth(user, (uint8_t *)res, sizeof(EventDetectionRes), (uint8_t)cmd);
#endif
    return 0;
}

int32_t _voice_assist_anc_set_cfg_handler(app_anc_mode_t mode, enum ANC_TYPE_T anc_type, ANC_GAIN_TIME anc_gain_delay)
{
    static voice_assist_anc_cfg iir_cfg;

    uint8_t user = ANC_ASSIST_USER_FIR_LMS;
    uint8_t cmd = ANC_FF_FIR_LMS_CMD_SET_CFG;

    iir_cfg.mode = mode;
    iir_cfg.type = anc_type;
    iir_cfg.gain_delay = anc_gain_delay;

    // TRACE(0, "[%s] sub_cmd = %d", __FUNCTION__, cmd);
#if defined(FIR_ADAPT_ANC_DSP)
    interact_data.user = user;
    interact_data.sub_cmd = cmd;

    memcpy(interact_data.buf, &iir_cfg, sizeof(voice_assist_anc_cfg));
    interact_data.len = sizeof(voice_assist_anc_cfg);

#if defined(MCPP_VERSION_STRING)
    fir_lms_mcpp_capture_send_result_to_app(&interact_data, sizeof(interact_data));
#else
    mcpp_capture_ctl_cmd_send_handler_done(APP_MCPP_USER_VOICE_ASSIST_FIR_LMS, &interact_data, sizeof(interact_data));
#endif
#elif defined(FIR_ADAPT_ANC_M55)
    anc_assist_dsp_send_result_to_bth(user, (uint8_t *)&iir_cfg, sizeof(voice_assist_anc_cfg), (uint8_t)cmd);
#endif
    return 0;
}

int32_t _voice_assist_set_iir_handler(enum ANC_TYPE_T anc_type, uint32_t index, uint8_t *coeffs, int32_t len, enum AUD_CHANNEL_MAP_T map)
{
    static voice_assist_anc_iir_cfg iir_cfg;

    uint8_t user = ANC_ASSIST_USER_FIR_LMS;
    uint8_t cmd = ANC_FF_FIR_LMS_CMD_SET_IIR;

    iir_cfg.type = anc_type;
    iir_cfg.index = index;
    memcpy(iir_cfg.coeffs, coeffs, len);
    iir_cfg.coeffs_len = len;
    iir_cfg.map = map;

#if defined(FIR_ADAPT_ANC_DSP)
    interact_data.user = user;
    interact_data.sub_cmd = cmd;

    memcpy(interact_data.buf, &iir_cfg, sizeof(voice_assist_anc_iir_cfg));
    interact_data.len = sizeof(voice_assist_anc_iir_cfg);

#if defined(MCPP_VERSION_STRING)
    fir_lms_mcpp_capture_send_result_to_app(&interact_data, sizeof(interact_data));
#else
    mcpp_capture_ctl_cmd_send_handler_done(APP_MCPP_USER_VOICE_ASSIST_FIR_LMS, &interact_data, sizeof(interact_data));
#endif
#elif defined(FIR_ADAPT_ANC_M55)
    anc_assist_dsp_send_result_to_bth(user, (uint8_t *)&iir_cfg, sizeof(voice_assist_anc_iir_cfg), (uint8_t)cmd);
#endif
    return 0;
}

FIR_LMS_TEXT_LOCATION
static int32_t _voice_assist_app_anc_adapt_control_set_gain_handler(float gain)
{
    anc_assist_user_t user = ANC_ASSIST_USER_FIR_LMS;
    uint32_t cmd = ANC_FF_FIR_LMS_CMD_RETURN_ADAPT_CTRL_GAIN;

#if defined(APP_MCPP_CLI)
    interact_data.user = user;
    interact_data.sub_cmd = cmd;

    memcpy(interact_data.buf, &gain, sizeof(float));
    interact_data.len = sizeof(float);

    // TRACE(0, "[%s] sub_cmd = %d, mode = %d", __FUNCTION__, interact_data.sub_cmd, mode);
#ifdef VOICE_ASSIST_FF_FIR_LMS_CP_ACCEL
    app_voice_assist_fir_lms_cp_send_stl_to_bth(&interact_data, sizeof(interact_data));
#else
    fir_lms_mcpp_capture_send_result_to_app(&interact_data, sizeof(interact_data));
#endif
#elif defined(FIR_ADAPT_ANC_M55)
    anc_assist_dsp_send_result_to_bth(user, (uint8_t *)&gain, sizeof(float), (uint8_t)cmd);
#endif

    return 0;
}

#if defined(SUPPORT_FIR_LMS_ADAPT_HT)
FIR_LMS_TEXT_LOCATION
static int32_t _voice_assist_app_anc_adapt_return_denoise_handler(denoise_res_t *denoise)
{
    anc_assist_user_t user = ANC_ASSIST_USER_FIR_LMS;
    uint32_t cmd = ANC_FF_FIR_LMS_CMD_RETURN_DENOISE;

#if defined(APP_MCPP_CLI)
    interact_data.user = user;
    interact_data.sub_cmd = cmd;

    memcpy(interact_data.buf, denoise, sizeof(denoise_res_t));
    interact_data.len = sizeof(denoise_res_t);

    // TRACE(0, "[%s] sub_cmd = %d, mode = %d", __FUNCTION__, interact_data.sub_cmd, mode);
#ifdef VOICE_ASSIST_FF_FIR_LMS_CP_ACCEL
    app_voice_assist_fir_lms_cp_send_stl_to_bth(&interact_data, sizeof(interact_data));
#else
    fir_lms_mcpp_capture_send_result_to_app(&interact_data, sizeof(interact_data));
#endif
#elif defined(FIR_ADAPT_ANC_M55)
    anc_assist_dsp_send_result_to_bth(user, (uint8_t *)denoise, sizeof(denoise_res_t), (uint8_t)cmd);
#endif

    return 0;
}
#endif
#endif

static int32_t _voice_assist_fir_lms_stage_changed_handler(ANC_FF_FIR_LMS_STAGE last_stage, ANC_FF_FIR_LMS_STAGE stage)
{
    voice_assist_fir_lms_stage_info stage_info;
    POSSIBLY_UNUSED uint8_t user = ANC_ASSIST_USER_FIR_LMS;
    uint8_t cmd = ANC_FF_FIR_LMS_CMD_STAGE_CHANGED;

    stage_info.last_stage = last_stage;
    stage_info.stage = stage;

    TRACE(2, "[%s] send stage changed to bth, last_stage=%d, stage=%d", __FUNCTION__, last_stage, stage);

#if defined(FIR_ADAPT_ANC_DSP)
    interact_data.user = user;
    interact_data.sub_cmd = cmd;

    memcpy(interact_data.buf, &stage_info, sizeof(voice_assist_fir_lms_stage_info));
    interact_data.len = sizeof(voice_assist_fir_lms_stage_info);

#if defined(MCPP_VERSION_STRING)
    fir_lms_mcpp_capture_send_result_to_app(&interact_data, sizeof(interact_data));
#else
    mcpp_capture_ctl_cmd_send_handler_done(APP_MCPP_USER_VOICE_ASSIST_FIR_LMS, &interact_data, sizeof(interact_data));
#endif
#elif defined(FIR_ADAPT_ANC_M55)
    anc_assist_dsp_send_result_to_bth(user, (uint8_t *)&stage_info, sizeof(voice_assist_fir_lms_stage_info), (uint8_t)cmd);
#else
    _assist_anc_dsp_result_callback(&stage_info, sizeof(voice_assist_fir_lms_stage_info), NULL, cmd);
#endif
    return 0;
}

#if defined(TT_NOISE_REDUCTION)
static int32_t _voice_assist_tt_noise_reduction_handler(float *coeffs, uint32_t num, enum AUD_CHANNEL_MAP_T map)
{
#ifdef VOICE_FIR_LMS_DUMP_REMOTE
    audio_dump_add_channel_data_f32(2, coeffs, num, -14);
#endif

    // fir default gain 0.5
    // arm_scale_f32(coeffs, 0.5f, coeffs, num);

    if (map == AUD_CHANNEL_MAP_CH0) {
        anc_fir_set_coeff(ANC_FIR_CHANNEL_TT_L, coeffs, num);
    } else if (map == AUD_CHANNEL_MAP_CH1) {
        anc_fir_set_coeff(ANC_FIR_CHANNEL_TT_R, coeffs, num);
    } else {
            ASSERT(0, "[%s] invalid channel map %d", __FUNCTION__, map);
    }

    return 0;
}
#endif

#if defined(TT_AFC)
static int32_t _voice_assist_afc_handler(float *coeffs, uint32_t num)
{
#ifdef VOICE_FIR_LMS_DUMP_REMOTE
    audio_dump_add_channel_data_f32(2, coeffs, num, -14);
#endif

    anc_fir_set_coeff(ANC_FIR_CHANNEL_FF_L, coeffs, num);

    return 0;
}
#endif

static void _voice_assist_set_freq(ANC_FF_FIR_LMS_FREQ freq, int line);

#if FIR_LMS_SET_FREQ_API_VER == 2
#define VOICE_ASSIST_SET_FREQ_HANDLER _voice_assist_set_freq
#else
static void _voice_assist_set_freq_legacy(int freq, int line);
#define VOICE_ASSIST_SET_FREQ_HANDLER _voice_assist_set_freq_legacy
#endif

static void voice_assist_fir_lms_create_fir_state(void)
{
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        if (fir_st[i] != NULL) {
            TRACE(0, "%s, fir_st = %p", __func__, fir_st[i]);
            return;
        }
    }

    ff_fir_heap_init();
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();

    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        if (fir_st[i] != NULL) {
            TRACE(0,"%s,fir_st = %p",__func__, fir_st[i]);
            return;
        }
#if defined(SUPPORT_FIR_LMS_ADAPT_HT)
        fir_adapt_mode_t fir_adapt_mode = app_voice_assist_get_fir_adapt_mode(ctx->mode);
        if ((fir_adapt_mode == FIR_ADAPT_HT) || (fir_adapt_mode == FIR_ADAPT_CTRL)){
            fir_st[i] = anc_ff_fir_lms_create(FIR_SAMPLE_RATE, FIR_BLOCK_SIZE, &algo_init_cfg ,ff_fir_allocator(), &ctx->calib_gain[i], FIR_ADAPT_CTRL);
        } else {
            fir_st[i] = anc_ff_fir_lms_create(FIR_SAMPLE_RATE, FIR_BLOCK_SIZE, &algo_init_cfg, ff_fir_allocator(), &ctx->calib_gain[i], FIR_ADAPT_ANC);//144604
        }
#else
        fir_st[i] = anc_ff_fir_lms_create(FIR_SAMPLE_RATE, FIR_BLOCK_SIZE, &algo_init_cfg, ff_fir_allocator(), &ctx->calib_gain[i]);
#endif
        anc_ff_fir_lms_register_set_fir_freq_handler(fir_st[i], VOICE_ASSIST_SET_FREQ_HANDLER);
        anc_ff_fir_lms_register_set_anc_fir_cfg_handler(fir_st[i], dsp_set_anc_fir_cfg);
        anc_ff_fir_lms_register_convergence_handler(fir_st[i], _voice_assist_ff_fir_convergence);
#if defined(SUPPORT_FIR_LMS_ADAPT_HT)
        anc_ff_fir_lms_register_return_denoise_handler(fir_st[i], _voice_assist_app_anc_adapt_return_denoise_handler);
#endif
        anc_ff_fir_lms_set_ff_fir_status(fir_st[i], event_st, true);
#ifdef ADAPTIVE_FF_IIR
        anc_ff_fir_lms_register_set_iir_handler(fir_st[i], fir_lms_anc_set_iir);
#endif
        ctx->anc_inst[i] = fir_st[i];

        anc_ff_fir_lms_set_cache_cfg(fir_st[i], &ctx->cache_cfg[i]);
        anc_ff_fir_lms_set_adc_gain(fir_st[i], &ctx->adc_gain[i]);
    }

}

static void voice_assist_fir_lms_destroy_fir_state(void)
{
    if (any_of_lms_state(fir_st, FIR_CHANNEL_NUM, NULL))
        return;

    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();

    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        if (fir_st[i] == NULL) {
            TRACE(0,"fir_st is NULL !");
            continue;
        }
        anc_ff_fir_lms_destroy(fir_st[i]);
        fir_st[i] = NULL;
        ctx->anc_inst[i] = NULL;
    }
    ff_fir_heap_deinit();
}

int voice_assist_fir_lms_open(void *share_list_buf)
{
    uint32_t **share_list = (uint32_t **)(share_list_buf);
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();

    static FIR_LMS_CALIB_GAIN calib_gain[FIR_CHANNEL_NUM];
    memcpy(&calib_gain, share_list[0], sizeof(FIR_LMS_CALIB_GAIN)*FIR_CHANNEL_NUM);
    memcpy(&algo_init_cfg, share_list[1], sizeof(ANC_FF_FIR_LMS_CFG_T));
    uint32_t anc_mode;
    memcpy(&anc_mode, share_list[2], sizeof(uint32_t));

    memcpy(&ctx->calib_gain, calib_gain, sizeof(FIR_LMS_CALIB_GAIN)*FIR_CHANNEL_NUM);
    ctx->mode = anc_mode;
    ctx->last_stage = ANC_FF_FIR_LMS_STAGE_IDLE;
    ctx->stage = ANC_FF_FIR_LMS_STAGE_IDLE;
    ctx->frame_count = 0;
    ctx->pnc_total_frame = 500 * 2 / 15;
    ctx->switch_total_frame = 1000 * 2 / 15;
    ctx->anc_total_frame = 500 * 2 / 15;
    ctx->switch_mode_frame = 50 * 2 / 15;
    ctx->adapt_iir_frame = 1; // 1000 * 2 / 15;
    ctx->mips_needed = 40;

#if defined(RTOS)
    _set_freq_state = SET_FREQ_NONE;
    _set_freq_destroy_lock();
    _set_freq_create_lock();
#endif

#ifdef FIR_LMS_AEC_ENABLED
    anc_aec_heap_init();
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        aec_st[i] = anc_fir_lms_aec_init(FIR_SAMPLE_RATE, FIR_BLOCK_SIZE, anc_aec_allocator());
    }
#endif

#ifdef TT_NOISE_REDUCTION
#define TT_NS_BLOCK_SIZE  (40)
    tt_ns_heap_init();
    TtNsConfig ns_cfg = {
        .alpha = 0.99,
        .denoise_dB = {-6, -6},
        .noise_psd_dB = {},
        .start_freq = 1000,
        .end_freq = 7000,
    };

    POSSIBLY_UNUSED uint32_t start_idx = AE_MAX(ns_cfg.start_freq * TT_NS_BLOCK_SIZE * 2 / FIR_SAMPLE_RATE, 0);
    uint32_t end_idx = AE_MIN(ns_cfg.end_freq * TT_NS_BLOCK_SIZE * 2 / FIR_SAMPLE_RATE, TT_NS_BLOCK_SIZE);

    for (uint32_t i = 0; i < end_idx; i++) {
        ns_cfg.noise_psd_dB[i] = -67;
    }
    for (uint32_t i = end_idx; i < ARRAY_SIZE(ns_cfg.noise_psd_dB); i++) {
        ns_cfg.noise_psd_dB[i] = -70;
    }
    ns_cfg.noise_psd_dB[0] -= 7;
    ns_cfg.noise_psd_dB[1] -= 2;
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        ns_st[i] = tt_ns_create(FIR_SAMPLE_RATE, TT_NS_BLOCK_SIZE, 0, &ns_cfg, tt_ns_allocator());
    }
#endif

#ifdef TT_AFC
    AfcConfig afc_cfg = {
        .delay = 0,
        .taps = 32,
    };
    afc_st = afc_create(FIR_SAMPLE_RATE, FIR_BLOCK_SIZE, &afc_cfg, &ext_allocator);
#endif

    event_heap_init();
    event_st = event_detection_create(EVENT_DETECTION_SAMPLE_RATE, EVENT_DETECTION_FRAME_SIZE, &algo_init_cfg.event_cfg, event_allocator(), &event_res);

#ifdef MC_FIR_LMS_ENABLED
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        mc_fir_st[i] = anc_mc_fir_lms_create(FIR_SAMPLE_RATE, FIR_BLOCK_SIZE, &mc_cfg, &ext_allocator, &calib_gain[i]);
    }
#endif

#if defined(FIR_ADAPT_ANC_DSP) && defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
    event_detection_thread_init();
    fir_lms_thread_init();
#endif

    _voice_assist_set_freq(ANC_FF_FIR_LMS_FREQ_MID, __LINE__);

#ifdef VOICE_FIR_LMS_DUMP_REMOTE
    audio_dump_init(FIR_BLOCK_SIZE, sizeof(short), 4);
#endif
    return 0;
}

void voice_assist_ff_fir_lms_close(void)
{
    TRACE(0,"[%s]...",__func__);
    app_voice_assist_fir_lms_reset_adapt_ctrl_gain();

    // reset cached flag of ctx->cache_cfg to 0
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        anc_ff_fir_lms_cache_clean(fir_st[i], &ctx->cache_cfg[i]);
    }
}

#ifdef MC_FIR_LMS_ENABLED
void voice_assist_mc_fir_lms_close(void)
{
    TRACE(0,"[%s]...",__func__);
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        anc_mc_fir_lms_destroy(mc_fir_st[i]);
        mc_fir_st[i] = NULL;
    }
}
#endif

void voice_assist_event_detection_close(void)
{
    TRACE(0,"[%s]...",__func__);
    event_detection_destroy(event_st);
    event_st = NULL;
}

int voice_assist_fir_lms_close(void)
{
    TRACE(0, "[%s] fir lms deinit...", __func__);

#ifdef FIR_LMS_AEC_ENABLED
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        anc_fir_lms_aec_destroy(aec_st[i]);
    }
     anc_aec_heap_deinit();
#endif

#ifdef TT_NOISE_REDUCTION
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        tt_ns_destroy(ns_st[i]);
    }
    tt_ns_heap_deinit();
#endif

#ifdef TT_AFC
    afc_destroy(afc_st);
#endif

#if defined(FIR_ADAPT_ANC_DSP) && defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
    app_voice_assist_event_detection_thread_close();
    app_voice_assist_fir_lms_thread_close();
#else
    voice_assist_event_detection_close();
    voice_assist_ff_fir_lms_close();
#ifdef MC_FIR_LMS_ENABLED
    voice_assist_mc_fir_lms_close();
#endif
#endif

#if defined(FIR_ADAPT_ANC_DSP)
    anc_fir_coeff_config_deinit();
#endif

    app_sysfreq_req(APP_SYSFREQ_USER_FIR_LMS, APP_SYSFREQ_32K);
    event_heap_deinit();
    return 0;
}

int voice_assist_fir_lms_reset(void)
{
    TRACE(0, "[%s] fir lms reset...", __func__);
    for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
        anc_ff_fir_lms_reset(fir_st[i], 0, AUD_CHANNEL_MAP_CH0 << i);
    }
    return 0;
}

int voice_assist_fir_lms_get_freq(void)
{
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();

    return ctx->mips_needed;
}

/* same as the define in anc_ff_fir_lms.c */
static void _voice_assist_set_freq(ANC_FF_FIR_LMS_FREQ freq, int line)
{
#if defined(FIR_ADAPT_ANC_DSP)
#if defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
    osThreadId aec_thread_id = mcpp_srv_get_thread_id();
    // fir lms or tt ns
    osThreadId fir_lms_thread_id = fir_lms_get_thread_id();
    osThreadId event_detection_thread_id = event_detection_get_thread_id();
#endif
    _set_freq_lock();
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();
    uint32_t mode = app_anc_table_get_custom_mode(ctx->mode);
    if (mode == ANC_CUSTOM_MODE_FIR_ANC || mode == ANC_CUSTOM_MODE_ANC ||
        mode == ANC_CUSTOM_MODE_FIR_TT || mode == ANC_CUSTOM_MODE_ADAPTIVE) {
        if (ANC_FF_FIR_LMS_FREQ_LOW == freq) {
            if (SET_FREQ_FIR_LOW == _set_freq_state) {
                _set_freq_unlock();
                return;
            }
#if defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
            /* aec first:priority:event must > aec */
            if (0 == _thread_switch_to_cpu(aec_thread_id, SENSOR_CPU1)) {
                osDelay(50);
            }
            /* fir_lms second:priority:fir_lms > aec */
            osThreadSetPriority(event_detection_thread_id, osPriorityNormal);
            _thread_switch_to_cpu(fir_lms_thread_id, SENSOR_CPU0);
#endif
            hal_sysfreq_req(HAL_SYSFREQ_USER_DSP, FREQ_FIR_LOW);
            _set_freq_state = SET_FREQ_FIR_LOW;
        } else if (ANC_FF_FIR_LMS_FREQ_MID == freq) {
            if (SET_FREQ_FIR_MID == _set_freq_state) {
                _set_freq_unlock();
                return;
            }
#if defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
            /* aec first:priority:event must > aec */
            if (0 == _thread_switch_to_cpu(aec_thread_id, SENSOR_CPU1)) {
                osDelay(50);
            }
            /* fir_lms second:priority:fir_lms > aec */
            osThreadSetPriority(event_detection_thread_id, osPriorityNormal);
            _thread_switch_to_cpu(fir_lms_thread_id, SENSOR_CPU0);
#endif

            hal_sysfreq_req(HAL_SYSFREQ_USER_DSP, FREQ_FIR_MID);
            _set_freq_state = SET_FREQ_FIR_MID;
        } else if (ANC_FF_FIR_LMS_FREQ_HIGH == freq) {
            if (SET_FREQ_FIR_HIGH == _set_freq_state) {
                _set_freq_unlock();
                return;
            }
            hal_sysfreq_req(HAL_SYSFREQ_USER_DSP, FREQ_FIR_HIGH);

#if defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
            /* fir_lms first:priority:fir_lms > aec */
            _thread_switch_to_cpu(fir_lms_thread_id, SENSOR_CPU1);
            /* event second:priority:event must > aec */
            osThreadSetPriority(event_detection_thread_id, osPriorityAboveNormal);
            osDelay(10);
            _thread_switch_to_cpu(aec_thread_id, SENSOR_CPU0);
#endif
            _set_freq_state = SET_FREQ_FIR_HIGH;
        }
    } else {
        if (ANC_FF_FIR_LMS_FREQ_LOW == freq) {
            if (SET_FREQ_TT_LOW == _set_freq_state) {
                _set_freq_unlock();
                return;
            }

#if defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
            _thread_switch_to_cpu(fir_lms_thread_id, SENSOR_CPU1);
            /* event second:priority:event must > aec */
            osThreadSetPriority(event_detection_thread_id, osPriorityAboveNormal);
            osDelay(1);
            _thread_switch_to_cpu(aec_thread_id, SENSOR_CPU0);
#endif

            hal_sysfreq_req(HAL_SYSFREQ_USER_DSP, FREQ_FIR_LOW);
            _set_freq_state = SET_FREQ_TT_LOW;
        } else if (ANC_FF_FIR_LMS_FREQ_HIGH == freq) {
            if (SET_FREQ_TT_HIGH == _set_freq_state) {
                _set_freq_unlock();
                return;
            }
            hal_sysfreq_req(HAL_SYSFREQ_USER_DSP, FREQ_FIR_HIGH);

#if defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
            _thread_switch_to_cpu(fir_lms_thread_id, SENSOR_CPU1);
            /* event second:priority:event must > aec */
            osThreadSetPriority(event_detection_thread_id, osPriorityAboveNormal);
            osDelay(1);
            _thread_switch_to_cpu(aec_thread_id, SENSOR_CPU0);
#endif
            _set_freq_state = SET_FREQ_TT_HIGH;
        }
    }
    _set_freq_unlock();
    TRACE(4, "[%s]:mode:%d,%d,%d", __func__, mode, freq, line);
#endif
}

#define ADAPTIVE_MC_MIPS (22)
#define ADAPTIVE_FF_MIPS (70)

#if FIR_LMS_SET_FREQ_API_VER != 2
static void _voice_assist_set_freq_legacy(int _freq, int line)
{
    // freq to enum
    ANC_FF_FIR_LMS_FREQ freq;

    switch (_freq) {
        case ADAPTIVE_MC_MIPS:
            freq = ANC_FF_FIR_LMS_FREQ_LOW;
            break;
        case ADAPTIVE_FF_MIPS:
            freq =  ANC_FF_FIR_LMS_FREQ_HIGH;
            break;
        default:
            TRACE(4, "[%s]: invalid freq %d", __func__, _freq);
            return;
    }

    _voice_assist_set_freq(freq, line);
}
#endif

int voice_assist_fir_lms_set_cfg(uint32_t ctrl, uint8_t *tgt_cfg, uint32_t ptr_len)
{
    TRACE(0, "[%s] ctrl %d", __func__, ctrl);

    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();

    switch (ctrl) {
        case ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_OFF:
        {
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                anc_ff_fir_lms_set_ff_fir_status(fir_st[i], event_st, false);
#ifdef MC_FIR_LMS_ENABLED
                anc_ff_fir_lms_set_mc_fir_status(mc_fir_st[i], false);
#endif
            }
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_FF_FIR_ON:
        {
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                anc_ff_fir_lms_set_ff_fir_status(fir_st[i], event_st, true);
#ifdef MC_FIR_LMS_ENABLED
                anc_ff_fir_lms_set_mc_fir_status(mc_fir_st[i], true);
#endif
            }
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_ANC_MODE:
        {
            app_anc_mode_t *mode = (app_anc_mode_t *)tgt_cfg;
            ctx->mode = *mode;
            TRACE(0, "[%s] mode = %d", __FUNCTION__, ctx->mode);
            if (ctx->stage != ANC_FF_FIR_LMS_STAGE_IDLE) {
                if (ANC_FF_FIR_LMS_STAGE_NORMAL_ANC > ctx->stage
                    && ANC_FF_FIR_LMS_STAGE_SKIP <= ctx->stage) {
                    _voice_assist_set_freq(ANC_FF_FIR_LMS_FREQ_MID, __LINE__);
                } else {
                    _voice_assist_set_freq(ANC_FF_FIR_LMS_FREQ_LOW, __LINE__);
                }
            }
#if defined(FIR_ADAPT_ANC_DSP)
            //if switch anc mode, init fir again.
            anc_fir_coeff_config_init();
#endif
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                anc_ff_fir_lms_cache_clean(fir_st[i], &ctx->cache_cfg[i]);
            }
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_START_FIR:
        {
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                anc_ff_fir_lms_reset_ff_FIR(fir_st[i], AUD_CHANNEL_MAP_CH0 << i);
#ifdef MC_FIR_LMS_ENABLED
                anc_ff_fir_lms_reset_mc_FIR(mc_fir_st[i], AUD_CHANNEL_MAP_CH0 << i);
#endif
            }
            ctx->stage = ANC_FF_FIR_LMS_STAGE_WAITING_ADAPTIVE_ANC_ON;
            ctx->frame_count = 0;
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_STOP_FIR:
        {
            // if reset ANC_FEEDFORWARD which will cause pop noise (fir coeff change abruptly)
#ifdef MC_FIR_LMS_ENABLED
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                anc_ff_fir_lms_reset_mc_FIR(mc_fir_st, AUD_CHANNEL_MAP_CH0 << i);
            }
#endif
            ctx->stage = ANC_FF_FIR_LMS_STAGE_NORMAL_ANC;
            ctx->frame_count = 0;
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_FIR_FLAG:
        {
            uint32_t *flag = (uint32_t *)tgt_cfg;
            event_detection_set_fir_flag(event_st, *flag);
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_CALIB_GAIN:
        {
            memcpy(&ctx->calib_gain, tgt_cfg, sizeof(FIR_LMS_CALIB_GAIN) * FIR_CHANNEL_NUM);
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                anc_ff_fir_lms_set_ff_fir_calib_gain(fir_st[i], &ctx->calib_gain[i]);
#ifdef MC_FIR_LMS_ENABLED
                anc_ff_fir_lms_set_mc_fir_calib_gain(mc_fir_st[i], &ctx->calib_gain[i]);
#endif
            }
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_ADC_GAIN:
        {
            memcpy(&ctx->adc_gain, tgt_cfg, sizeof(FIR_LMS_CALIB_GAIN) * FIR_CHANNEL_NUM);
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                anc_ff_fir_lms_set_adc_gain(fir_st[i], &ctx->adc_gain[i]);
            }
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_FB_GAIN:
        {
            float *gain = (float *)tgt_cfg;
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                anc_ff_fir_lms_update_FB_gain(fir_st[i], *gain);
            }
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_TT_NS_CFG:
        {
#if defined(TT_NOISE_REDUCTION)
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                tt_ns_set_cfg(ns_st[i], (TtNsConfig *)tgt_cfg);
            }
#endif
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_TT_ALGO_STATUS:
        {
#if defined(TT_NOISE_REDUCTION)
            ctx->tt_algo_status = *((int32_t *)tgt_cfg);
#endif
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_RESET_EVENT:
        {
            if (event_st != NULL){
                event_detection_reset(event_st, &event_res);
            }
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_NOISE_STATUS:
        {
            noise_status_t *noise_status = (noise_status_t *)tgt_cfg;
            event_detection_set_noise_status(event_st, *noise_status);
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_ADAPT_CONTROL_MODE:
        {
#ifdef FIR_LMS_ADAPT_HT_ENABLED
            event_detection_set_noise_adapt_control_mode(event_st, *((uint32_t *)tgt_cfg));
#endif
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_SET_D:
        {
#ifdef FIR_LMS_ADAPT_HT_ENABLED
            float *scale = (float *)tgt_cfg;
            if (((ctx->Dscale > EPS) && (*scale <= EPS)) ||
                ((ctx->Dscale <= EPS) && (*scale > EPS))){
                ctx->fir_adapt_mode_change = true;
            }
            ctx->Dscale = *scale;
            for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
                anc_ff_fir_lms_set_D_scale(fir_st[i], *scale);
            }
            if (ctx->fir_adapt_mode_change) {
                voice_assist_fir_lms_destroy_fir_state();
                voice_assist_fir_lms_create_fir_state();
                ctx->fir_adapt_mode_change = false;
            }
#endif
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_GET_ADAPT_CONTROL_GAIN:
        {
            float *gain = (float *)tgt_cfg;
            if (gain != NULL){
                if (event_st != NULL){
                    *gain = event_detection_get_current_gain(event_st);
                }else{
                    TRACE(0,"get_current_gain:event_st = NULL");
                }
            }
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_DESTROY_FIR_STATE:
        {
            voice_assist_fir_lms_destroy_fir_state();
            break;
        }
        case ANC_FF_FIR_LMS_CTRL_RECREATE_FIR_STATE:
        {
            voice_assist_fir_lms_create_fir_state();
            break;
        }
        default:
        {
            TRACE(0, "[%s] invalid ctrl %d", __FUNCTION__, ctrl);
            break;
        }
    }

    return 0;
}

int voice_assist_fir_lms_process(process_frame_data_t *process_frame_data)
{
#ifdef VOICE_FIR_LMS_DUMP_REMOTE
// TRACE(1,"[%s] dump" , __func__);
        uint32_t dump_ch = 0;
        audio_dump_clear_up();
        for(int32_t i = 0; i < FIR_BLOCK_SIZE; i++) {
            tmp_data[i] = (int32_t)process_frame_data->ff_mic[2][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, tmp_data, FIR_BLOCK_SIZE);

        for(int32_t i = 0; i < FIR_BLOCK_SIZE; i++) {
            tmp_data[i] = (int32_t)process_frame_data->fb_mic[1][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, tmp_data, FIR_BLOCK_SIZE);

        for(int32_t i = 0; i < FIR_BLOCK_SIZE; i++) {
            tmp_data[i] = (int32_t)process_frame_data->ff_mic[3][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, tmp_data, FIR_BLOCK_SIZE);

        for(int32_t i = 0; i < FIR_BLOCK_SIZE; i++) {
            tmp_data[i] = (int32_t)process_frame_data->ref[1][i] >> 8;
        }
        audio_dump_add_channel_data(dump_ch++, tmp_data, FIR_BLOCK_SIZE);
        audio_dump_run();
#endif

        // float *mic_data[6] = {ff_mic_buf[0], fb_mic_buf[0], talk_mic_buf[0],ref_mic_buf[0], ref_mic_buf[1], process_frame_data->vpu_mic + offset,};
        // TRACE(0, "[%s] fir lms process...", __func__);
#ifdef FIR_LMS_AEC_ENABLED
    voice_assist_fir_lms_inst *ctx = voice_assist_get_ctx();
    if (app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_FIR_ANC ||
        app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_FIR_TT ||
        app_anc_table_get_custom_mode(ctx->mode) == ANC_CUSTOM_MODE_ADAPTIVE) {
        // uint32_t start_time = hal_fast_sys_timer_get();
        for (uint32_t i = 0; i < FIR_CHANNEL_NUM; i++) {
            anc_fir_lms_aec_process_f32(aec_st[i], process_frame_data->fb_mic[i], process_frame_data->ref[i], process_frame_data->fb_mic[i]);
        }
        // TRACE(0,"-----aec process---------------%d us",FAST_TICKS_TO_US(hal_fast_sys_timer_get() - start_time));
    }
#endif

    EventController event_control;
#if defined(FIR_ADAPT_ANC_DSP) && defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
    app_voice_assist_event_detection_thread_process(process_frame_data, &event_control);
#else
    voice_assist_event_detection_process(process_frame_data, &event_control);
#endif

#ifdef ADAPT_ANC_TEST_MODE
    event_control.update_Pz = 1;
    event_control.update_Sz = 1;
    event_control.update_MC = 0;
    event_control.update_W = 1;
    event_control.fir_flag = 1;
    event_control.fir_open_again = 0;
#endif
        //mc fir ff fir
#if defined(FIR_ADAPT_ANC_DSP) && defined(VOICE_ASSIST_FF_FIR_LMS_MULTI_THREAD)
        // app_voice_assist_fir_lms_thread_process(process_frame_data, &event_control);
        // voice_assist_anc_ff_fir_lms_process(process_frame_data, &event_control);
#else
#ifdef MC_FIR_LMS_ENABLED
        voice_assist_anc_mc_fir_lms_process(process_frame_data, &event_control);
#endif
        voice_assist_anc_ff_fir_lms_process(process_frame_data, &event_control);
#endif


    return 0;
}

//for fir tool
void app_voice_assist_fir_tool_trace_cfg(void)
{
    TRACE(0,"[%s]debug_en=%d",__func__,fir_lms_cfg.debug_en);
    TRACE(0,"[%s]max_cnt=%d",__func__,fir_lms_cfg.max_cnt);
    TRACE(0,"[%s]delta_thresh=%de-6",__func__,(int)(fir_lms_cfg.delta_thresh * 1000000));
    TRACE(0,"[%s]period_cnt=%d",__func__,fir_lms_cfg.period_cnt);
    TRACE(0,"[%s]mc_max_cnt=%d",__func__,fir_lms_cfg.mc_max_cnt);
    TRACE(0,"[%s]mc_period_cnt=%d",__func__,fir_lms_cfg.mc_period_cnt);

    TRACE(0,"[%s]step=%de-4 %de-4 %de-4",__func__,(int)(fir_lms_cfg.band_step[0] * 10000),(int)(fir_lms_cfg.band_step[1] * 10000),(int)(fir_lms_cfg.band_step[2] * 10000));
    TRACE(0,"[%s]leaky=%de-4",__func__,(int)(fir_lms_cfg.leaky * 10000));
    TRACE(0,"[%s]Cp[0]=%de-4 Cp[1]=%de-4 Cp[2]=%de-4",__func__,(int)(fir_lms_cfg.Cp[0] * 10000),(int)(fir_lms_cfg.Cp[1] * 10000),(int)(fir_lms_cfg.Cp[2] * 10000));
    TRACE(0,"[%s]Cs[0]=%de-4 Cs[1]=%de-4 Cs[2]=%de-4",__func__,(int)(fir_lms_cfg.Cs[0] * 10000),(int)(fir_lms_cfg.Cs[1] * 10000),(int)(fir_lms_cfg.Cs[2] * 10000));
}

void fir_tool_fir_anc_open(int32_t current_mode)
{
    //TODO: current_mode locate in app_anc_coef_index_cfg fir anc index
    _fir_tool_debug = 1;
    app_voice_assist_fir_tool_trace_cfg();
    app_voice_assist_fir_lms_set_fir_HW_work_mode(ANC_CUSTOM_MODE_FIR_ANC);
    app_voice_assist_fir_lms_update_adc_gain();
    app_voice_assist_fir_lms_open(current_mode);
}

void fir_tool_fir_anc_close(void)
{
    if (_fir_tool_debug == 0)
        return;

    app_voice_assist_fir_lms_close();

    osDelay(1000);
    //open anc
    _fir_tool_debug = 0;
    //TODO: open anc
    // anc_switch_byspp(true);
}

#if !defined(MCPP_DSP_CORE)
anc_assist_user_mic_cfg_t app_voice_assist_fir_lms_get_mic_cfg(void)
{
    uint32_t fir_lms_mic_map = 0;
    anc_assist_user_mic_cfg_t fir_lms_mic_cfg;
#if defined(ANC_FF_MIC_CH_L)
    fir_lms_mic_map |= ANC_FF_MIC_CH_L | ANC_FB_MIC_CH_L | ANC_TALK_MIC_CH_L | ANC_REF_MIC_CH_L | ANC_REF_MIC_CH_R;
#if defined(FREEMAN_ENABLED_STERO)
	fir_lms_mic_map |= ANC_FF_MIC_CH_R | ANC_FB_MIC_CH_R | ANC_TALK_MIC_CH_R;
#if (ADAPT_FF_MIC_NUM == 2)
    fir_lms_mic_map |= ANC_FF1_MIC_CH_L | ANC_FF1_MIC_CH_R;
#endif
#endif
#if defined(ANC_ASSIST_VPU)
    fir_lms_mic_map |= ANC_VPU_MIC_CH;
#endif
#endif

    // TRACE(0, "[%s] ANC_ASSIST_USER_FIR_LMS", __func__);
    AncAssistConfig *anc_cfg = app_voice_assist_get_anc_cfg();
    anc_cfg->enable_list_cfg.fir_lms_en = true;

    fir_lms_mic_cfg.mic_ch_map = fir_lms_mic_map;
    fir_lms_mic_cfg.fs = 32000;

    return fir_lms_mic_cfg;
}

static const voice_assist_algo_callback_t voice_assist_fir_lms_algo = {
    .cap_process = _voice_assist_fir_lms_callback,
};

static const voice_assist_stream_callback_t voice_assist_fir_lms_stream = {
    .get_mic_cfg = app_voice_assist_fir_lms_get_mic_cfg,
};

voice_assist_user_register_cfg voice_assist_fir_lms_cfg = {
    .voice_assist_callback = &voice_assist_fir_lms_stream,
    .assist_algo_dsp = &voice_assist_fir_lms_algo,
    //TODO: should refer to anc user
    .user_cli_core = ANC_ASSIST_STREAM_CORE,
    .user_srv_core = ANC_ASSIST_STREAM_CORE,
};

int32_t app_voice_assist_fir_lms_init(void)
{
    _index = app_voice_assist_stream_register(user_name, &voice_assist_fir_lms_cfg, NULL, NULL);
    app_voice_assist_dsp_register(&_index, user_name, &voice_assist_fir_lms_cfg);

    return 0;
}
#endif
#endif
