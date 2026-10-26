#ifndef __ANC_FF_FIR_LMS_CFG_H__
#define __ANC_FF_FIR_LMS_CFG_H__

#include "anc_fir_lms_common.h"
#include "event_detection_cfg.h"
#include "speech_eq_cfg.h"

#ifdef ADAPTIVE_FF_IIR
#include "ada_ff_iir_cfg.h"
#endif

#define VIRTUAL_FILTER_LEN (FIR_BLOCK_SIZE)
#define MAX_DFILT_NUM_STAGES (10)
#define LMS_STEP_BAND_NUM   (4) /* must be same as MDF_STEP_BAND_NUM in mdf4.h */

#ifndef CHOOSE_MODE_NUM
#define CHOOSE_MODE_NUM   (1)
#endif

#if defined(NO_OPTIMAL_TF) && (CHOOSE_MODE_NUM != 1)
#undef CHOOSE_MODE_NUM
#define CHOOSE_MODE_NUM   (1)
#endif

#ifdef SERIES_FIR
#define FF_FILT_CNT   (CHOOSE_MODE_NUM)
#else
#define FF_FILT_CNT   (1)
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t debug_en;
    int32_t max_cnt;
    float delta_thresh;
    int32_t period_cnt;

    float band_step[LMS_STEP_BAND_NUM];
    float band_freq[LMS_STEP_BAND_NUM];
    float leaky;

    int32_t mc_max_cnt;
    int32_t mc_period_cnt;

#ifdef ADAPTIVE_FF_IIR
    ADA_FF_IIR_CFG_T iir_cfg;
#ifndef SERIES_FIR
    FIR_LMS_FILTER_CFG_T  iir_base_filt_cfg[CHOOSE_MODE_NUM];
#endif
#endif

    FIR_LMS_FILTER_CFG_T  mc_filt_cfg;
    FIR_LMS_FILTER_CFG_T  ff_filt_cfg[FF_FILT_CNT];
    FIR_LMS_FILTER_CFG_T  fb_filt_cfg;
    EqConfig custom_weighting_cfg;
    EqConfig mc_custom_weighting_cfg;

    float Cp[VIRTUAL_FILTER_LEN];
    float Cs[VIRTUAL_FILTER_LEN];
    float Csop[VIRTUAL_FILTER_LEN];
    int32_t  use_Csop;

    float Sz[FIR_BLOCK_SIZE];
    int32_t  use_Sz;

    /* adapt ht */
    int32_t ff_delay;
    int32_t Dfilt_num_stages;
    float D_filter[5*MAX_DFILT_NUM_STAGES];

    EventDetectionConfig event_cfg;
} ANC_FF_FIR_LMS_CFG_T;

#ifdef __cplusplus
}
#endif

#endif
