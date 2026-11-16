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

#include "plat_types.h"
#include "speech_algo_cfg.h"

const KwsFontEndAlgoConfig kws_font_end_cfg_default = {
#if defined(SPEECH_TX_2MIC_PREAF)
    .tx_2mic_preaf_cfg = {
        .bypass                  = 0,
        .ref_delay               = 0,
        .talk_error_threshold    = 1.5e-7,
        .ff_error_threshold      = 1.5e-8,
        .talk_filter_len         = 32,
        .ff_filter_len           = 32,
        .ref_pre_scale           = 1.0,
    },
#endif
#if defined(SPEECH_TX_2MIC_NS8)
    .tx_2mic_ns8_cfg = {
        .bypass             = 0,// open = 0, close = 1
        .dist               = 0.022f,// 2-mic distance
        .min_frequency      = 150.f,// beamforming frequency band
        .max_frequency      = 7000.f,
        .ows_no_bf_enable   = 0,// when tws,enable = 0; when ows earclip，enable = 1, echo_af_enable = 1,open SPEECH_TX_2MIX_PREAF;
        .vad_min_frequency  = 200,// use BF vad frequency band
        .vad_max_frequency  = 1200,
        .energy_threshold   = 0.9f,// energy_threshold with corr_threshold
        .corr_threshold     = 0.8f,// need be <= 1.0f
        .crossover_ratio    = 0.9f,// Crossover Frequency energy_diff,  < 0.8f is better
        .Pb_energy_db       = -60,// quiet energy threshold
        .update_snr         = -25,// AI vad

        .wind_supp_enable   = 1,// wind detection
        .wind_band_num      = 2,
        .wind_band_freq     = {250, 1000},
        .wind_mic_switch_thr = 1.5,// switch mic threshold, switch to the smaller wind mic
        .block_energy_thd   = 50,// mic block energy threshold
        .mic_diff_min_thd   = -32,// mic block energy_diff threshold, 32 times about 30db
        .mic_diff_max_thd   = 32,

        .echo_af_enable     = 1,// linear echo suppression
        .echo_supp_enable   = 1,// nonlinear echo suppression
        .ref_delay          = 0,
        .gamma              = 0.8f,
        .wind_gamma         = 0.5f,
        .echo_band_start    = 100,
        .echo_band_end      = 2800,
        .high_echo_band_start = 4500,
        .high_echo_band_end = 7000,
        .min_ovrd           = 3,// be 1~3 is better
        .reset_ec_thd       = 1.0,// be >=1.0f, <= 1.03f is better
        .target_supp        = -20,

        .talk_pre_gain      = -2,// Calibrate 2-mic frequency response(reduce the talk mic), usually gain <=0
        .bf_ns_nowind_gain  = 25,// gain for AI input when no wind
        .bf_ns_wind_gain    = 10,// gain for AI input when wind,should be smaller than bf_ns_nowind_gain
        .post_gain          = 12,// Amplify AI output with post gain

        .post_supp_enable   = 1,// single_mic AI suppression
        .pcen_ratio         = 0.4,// 0~1, choose 0.25 ~ 0.5 is better
        .denoise_dB         = -7,// be -5~-15db is better

        .wdrc_enable        = 1,// same as tx_compexp, close TX_COMPEXP macro.
        .wdrc_CT            = -15.f,// big signal attenuation
        .wdrc_CS            = 3.f,// same as speech_tx_compexp comp_ratio
        .wdrc_ET            = -100.f,// small signal attenuation
        .wdrc_ES            = 0.5556f,// same as speech_tx_compexp expand_ratio

        .eq_enable          = 1,// same as tx_eq, with limiter protection is better. when open this, close TX_EQ macro.
        .eq = {
            .bypass         = 0,
            .gain           = 0.f,
            .num            = 2,
            .params = {
                {IIR_BIQUARD_HPF, {{100, 0, 0.707f}}},
                {IIR_BIQUARD_HIGHSHELF, {{1000, 6, 0.707f}}},
            },
        },
    },
#endif
};