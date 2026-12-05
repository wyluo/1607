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
#include "anc_ff_fir_lms_cfg.h"

WEAK ANC_FF_FIR_LMS_CFG_T fir_lms_cfg = {
    .debug_en = 1,
    .max_cnt = 1000,
    .delta_thresh = 5e-6,
    .period_cnt = 2,
    .mc_max_cnt = 0,
    .mc_period_cnt = 0,

    .band_step = {0.001, 0.0005, 0.0001, 0.00001},// (0-1000hz] -> 0.001;(1000-2000]->0.0005...
    .band_freq = {1000, 2000, 3000, 16000},// should be <= 16k (FIR_SAMPLE_RATE/2)
    .leaky = 0.9999,

#ifdef ADAPTIVE_FF_IIR
    .iir_cfg = {
        .debug_en = 0,
        .max_cnt = 500,
        .g_gain_delta = 1.0,
        .g_gain_min_thresh = -5.0,
        .g_gain_max_thresh = 5.0,

        .gain_delta = {0.1, 0.1, 0.1, 0.1, 0.1},
        .gain_min_thresh = {-5, -5, -5, -5, -5},
        .gain_max_thresh = {5, 5, 5, 5, 5},

        .freq_delta = {5, 20, 30, 30, 30},
        .freq_min_thresh = {20, 200, 500, 500, 500},
        .freq_max_thresh = {150, 400, 700, 700, 700},

        .q_delta = {0.1, 0.1, 0.1, 0.1, 0.1},
        .q_min_thresh = {0.2, 0.2, 0.2, 0.2, 0.2},
        .q_max_thresh = {1.0, 1.5, 1.5, 1.5, 1.5},

        .mu = 0.1,
        .loss_delta_thresh = 1e-4, // judge update
        .delta_thresh = 5e-6,  // judge convergence
        .loss_thresh = 5e-6,  // judge convergence
        .start_freq = 50,
        .end_freq = 1500,
        .start_filter_idx = 1, // the idx of the first filter for adaptive iir
        .wait_fading_frame_cnt = 120,

        .custom_weighting_cfg = {
            .bypass = 0,
            .gain = 0.f,
            .num = 6,
            .params = {
                {IIR_BIQUARD_HPF, {{50, 0, 0.707}}},
                {IIR_BIQUARD_HPF, {{50, 0, 0.707}}},
                {IIR_BIQUARD_HPF, {{50, 0, 0.707}}},
                {IIR_BIQUARD_LPF, {{2000, 0, 0.707}}},
                {IIR_BIQUARD_LPF, {{2000, 0, 0.707}}},
                {IIR_BIQUARD_LPF, {{2000, 0, 0.707}}},
            },
        },
    },
#ifndef SERIES_FIR
    .iir_base_filt_cfg = { // anc mic coeff
        {
            .reverse = true,
            .ref_gain = 0.0,
            .filt_cnt = 2,
            .filt = {
                {IIR_BIQUARD_LOWSHELF,   0.0,  1000,  0.7},
                {IIR_BIQUARD_PEAKINGEQ,  0.0,  1000,  0.7},
            },
        },
    },
#endif
#endif

    .mc_filt_cfg = { // anc mic coeff
        .reverse = false,
        .ref_gain = 7.1,
        .filt_cnt = 5,
        .filt = {
            {IIR_BIQUARD_HPF,          17.0,    28,    0.5},
            {IIR_BIQUARD_PEAKINGEQ,     -19,  1450,    0.6},
            {IIR_BIQUARD_PEAKINGEQ,     1.5,   150,    0.5},
            {IIR_BIQUARD_LPF,            -3,  3500,    0.7},
            {IIR_BIQUARD_PEAKINGEQ,      -3,   800,    1.0},
        },
    },
    .ff_filt_cfg = {
        {
            .reverse = false,
            .ref_gain = 0.0,
            .filt_cnt = 2,
            .filt = {
                {IIR_BIQUARD_LOWSHELF,   0.0,  1000,  0.7},
                {IIR_BIQUARD_PEAKINGEQ,  0.0,  1000,  0.7},
            },
        },
    },
    .fb_filt_cfg = { // anc mic coeff
        .reverse = false,
        .ref_gain = -4.0,
        .filt_cnt = 6,
        .filt = {
        {IIR_BIQUARD_PEAKINGEQ,     8.0,     100,    0.8},
        {IIR_BIQUARD_PEAKINGEQ,    21.0,     350,    0.3},
        {IIR_BIQUARD_PEAKINGEQ,   -26.0,    6000,    1.0},
        {IIR_BIQUARD_PEAKINGEQ,     9.0,       5,    0.3},
        {IIR_BIQUARD_PEAKINGEQ,   -12.0,    2900,    1.0},
        {IIR_BIQUARD_HIGHSHELF,    12.0,    1000,    0.7},
    },
    },
    .custom_weighting_cfg = {
        .bypass = 0,
        .gain = 0.f,
        .num = 6,
        .params = {
            {IIR_BIQUARD_HPF, {{100, 0, 0.707}}},
            {IIR_BIQUARD_HPF, {{100, 0, 0.707}}},
            {IIR_BIQUARD_HPF, {{100, 0, 0.707}}},
            {IIR_BIQUARD_LPF, {{1500, 0, 0.707}}},
            {IIR_BIQUARD_LPF, {{1500, 0, 0.707}}},
            {IIR_BIQUARD_LPF, {{1500, 0, 0.707}}},
        },
    },
    .mc_custom_weighting_cfg = {
        .bypass = 0,
        .gain = 0.f,
        .num = 4,
        .params = {
            {IIR_BIQUARD_HPF, {{200, 0, 0.707}}},
            {IIR_BIQUARD_HPF, {{200, 0, 0.707}}},
            {IIR_BIQUARD_LPF, {{2000, 0, 0.707}}},
            {IIR_BIQUARD_LPF, {{2000, 0, 0.707}}},
        },
    },

    .Cp = {1.f, 0.f},
    .Cs = {1.f, 0.f},
    .Csop = {1.f, 0.f},
    .use_Csop = false,

    // fix Sz
    .Sz = {1.f, 0.f},
    .use_Sz = false, // if false,will use the Sz that converted from mc_filt_cfg

    // adaptive ht
    .ff_delay = 2,
    .Dfilt_num_stages = 5,
    .D_filter = {0.251157616, 0.391657901, -0.261093695, 1.478056023, -0.811834746,
        1.000000000, -1.149808126, 0.890470951, 1.068533009, -0.917410063,
        1.000000000, -1.659073679, 0.952049107, 1.670821261, -0.940307835,
        0.996598866, -1.976736150, 0.980269476, 1.976670368, -0.976934124,// iir_lowshelf(-6,70,0.7,32000);
        0.690854009, -0.778285778, 0.291379719, 1.293143715, -0.497091665,//iir_highshelf(-4,3000,0.8,32000);
    },

    .event_cfg = {
        .bypass = false,

    .wind_cfg = {
        .debug_en = 0,
        .scale_size = 8,           // freq range,8/scale=1k
        .to_none_targettime = 500, // time=500*7.5ms=3.75s
        .power_thd = 0.0001,
        .no_thd = 0.8,
        .small_thd = 0.7,
        .normal_thd = 0.55,
        .strong_thd = 0.4,
        .gain_none = 1.0,
        .gain_small_to_none = 0.7500,
        .gain_small = 0.5,
        .gain_normal_to_small = 0.3750,
        .gain_normal = 0.25,
        .gain_strong_to_normal = 0.1563,
        .gain_strong = 0.0625,
        .lower_stage1_wait_cnt = 1,
        .lower_stage2_keep_cnt = 1,
        .higher_stage1_wait_cnt = 2,
        .higher_stage2_keep_cnt = 120,
    },
    .seamless_wind_cfg = {
        .debug_en = 0,
        .no_wind_thd = 0.72,
        .band_num = 5,
        .seamless_wind_start = 100,
        .band_step = 150,//250
        .wind_levle_update_cnt = 133,
        .wind_energy_base = -50,
    },
    .noise_cfg = {
        .debug_en = 0,
        .first_status_cycle = 3,
        .energy_offset = 62,
        .noise_level_update_cnt = 48,
        .strong_low_thd = 75,
        .strong_limit_thd = 70,
        .lower_mid_thd = 68,
        .lower_low_thd = 66,
        .quiet_out_thd3 = 65,
        .quiet_thd3 = 64,
        .quiet_out_thd2 = 62,
        .quiet_thd2 = 59,
        .quiet_out_thd = 56,
        .quiet_thd = 52,
        .extremely_quiet_out_thd = 48,
        .extremely_quiet_in_thd = 44,
        .snr_thd = 100,
        .trans_table = {
            {0, 3, 3, 3, 3, 3, 3},
            {8, 0, 3, 3, 3, 3, 3},
            {8, 8, 0, 3, 3, 3, 3},
            {8, 8, 8, 0, 3, 3, 3},
            {8, 8, 8, 8, 0, 3, 3},
            {8, 8, 8, 8, 8, 0, 3},
            {8, 8, 8, 8, 8, 8, 0},
        },
    },
    .adapt_control_cfg = {
        .debug_en = 1,
        .init_count = 5,
        .gain_def = 0.5,
        .enter_deep_anc_cnt_thd = 1500,
        .exit_deep_anc_cnt_thd = 100,
        .exit_deep_anc_gain_thd = 0.05,
        .min_gain_thd = 0.01,
        .noise_smooth = 0.8, // fade in dB
        .tgt_gain_smooth = 0.996, // fade in linear
        .return_gain_smooth = 0.5, // fade in dB
        .return_gain_gap = 30, // period return gain
        .level_table = {42, 48, 54, 60, 65, 70, 75, 80, 85},
        //gain_table:(0,42],(42,48],(48,54],(54,60]....(80,85],(85,~)
        .gain_table = {{0.08, 0.08, 0.08, 0.08, 0.04, 0.02, 0.01,  0.01,  0.01,  0.01},/*adaptive anc*/
                       {1,    1,    1,    0.85, 0.71, 0.6,  0.5,   0.5,   0.5,   0.5},/*adaptive partial anc*/
                       {1,    1,    1,    0.85, 0.71, 0.6,  0.5,   0.5,   0.5,   0.5},/*adaptive partial ht*/
                       {1,    1,    1,    0.85, 0.71, 0.6,  0.5,   0.5,   0.5,   0.5},/*adaptive ht*/
                       {1,    1,    1,    0.85, 0.71, 0.6,  0.5,   0.5,   0.5,   0.5},/*adaptive default*/
                       {1,    1,    1,    1.0,  1.0,  1.0,  1.0,  1.0,  1.0,  1.0},/*ht*/
                       },
    },
    .fb_howling_cfg = {
        .start_freq = 3000,
        .end_freq = 7000,
        .gain_fb = 0.7,
        .trans_table = {
            {0, 0, 0},
            {0, 0, 0},
            {0, 7500, 0},
        },
    },
    .ff_tone_cfg = {
        .debug_en = 0,
        .ind0 = 16,
        .ind1 = 96,
        .time_thd = 1000,
        .power_thd = 1e8f, //4.6e10 0db
    },
    .fb_tone_cfg = {
        .debug_en = 0,
        .ind0 = 16,
        .ind1 = 96,
        .time_thd = 1000,
        .power_thd = 1e9f,
    },
    .env_noise_cfg = {
        .debug_en = 0,
        .energy_offset = 62,
        .up_thresh = 120,
        .quiet_thresh = 65,
        .low_thresh = 55,
        .thresh_delta = 3,
        .trans_table = {
            {0, 67, 67, 67},
            {5,  0, 67,  5},
            {5, 67,  0,  5},
            {67, 5,  5,  0},
        },
    },
    .energy_detection_cfg = {
        .debug_en = 0,
        .timer = 5,
        .up_thresh = 1.2,
        .low_thresh = 0.00005,
        .normal_period = 12,
    },
    .weak_fir_cfg = {
        .debug_en = 0,
        .wear_noise_frame_num = 50,     //100 * 7.5ms
        .wear_change_num = 5,           //10 * (100 * 7.5ms)
        .noise_change_num = 5,          //10 * (100 * 7.5ms)
    },
    .mic_speech_detection_cfg = {
        .debug_en = 0,
        .pnc_energy_ratio_thd = 1.0,
        .anc_energy_ratio_thd_quiet = -10.0, //ff energy < 65 dB
        .msc_thd_quiet = 0.6,
        .anc_energy_ratio_thd_middle = -20.0, //if speak,energy_ratio > energy_ratio_thd,msc < msc_thd;
        .msc_thd_middle = 0.78,
        .detection_cnt_thd = 3,//speech_keep_cnt >= detection_cnt_thd,output status change
        .energy_clac_start = (uint32_t)(200/62.5),
        .energy_clac_end = (uint32_t)(1000/62.5),
        .denoise_thd = -10,

        .noise_thd = -70,
        .dist = 0.022,
        .bf_mic_calib_gain = 0.7, //-3dB
        .bf_min_frequency = 150,
        .bf_max_frequency = 1700,
        .bf_front_back_th = 3,
        .endfire_feature_thd = 5,
        .speech_out_cnt_thd = 10,
    },
    .vpu_speech_detection_cfg  = {
        .debug_level = 0, //0:no trace 1:trace when speech 2:keep trace
        .low_freq_start = 0,
        .low_freq_end = 3,
        .high_freq_start = 4,
        .high_freq_end = 15, // max 15
        .low_freq_threshold = 200e-6,
        .high_freq_threshold = 600e-6,
        .high_energy_ratio_th = 50, // ff/vpu
        .low_energy_ratio_th = 0.2, // ff/fb
        .msc_threshold = 0.7, // ff&vpu
    },
    .nmr_detection_cfg  = { // energy ratio detection of noise and music
        .debug_level = 0,   // 0:no trace 1:trace when trigger 2:keep trace
        .freq_start = 1,
        .freq_end = 30,
        .ref_min_threshold = -130,
        .ref_max_threshold = -50,
        .ff_ref_diff_threshold = 0,
    },
    }
};
