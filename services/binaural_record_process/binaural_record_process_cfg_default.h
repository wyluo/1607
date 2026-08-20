/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
// #define VOICE_NS2FLOAT
#define VOICE_COMPEXP
#define VOICE_EQ

#ifdef VOICE_NS2FLOAT
SpeechNs2FloatConfig voice_ns2float_cfg = {
    .bypass     = 0,
    .denoise_dB = -5.0f,
    .banks      = 64,
    .ling_freq = 0, /* Must Set 0 */
    .sig_pwr_level_thd = 1000000000.0f,
};
#endif

#ifdef VOICE_COMPEXP
MultiCompexpConfig voice_compexp_cfg = {
    .bypass = 0,
    .num = 1,
    .xover_freq = {7000},
    .order = 2,
    .params = {
        {
            .bypass             = 0,
            .comp_threshold     = -10.f,
            .comp_ratio         = 2.f,
            .expand_threshold   = -62.f,
            .expand_ratio       = 0.35f,
            .attack_time        = 0.01f,
            .release_time       = 0.6f,
            .makeup_gain        = 0,
            .delay              = 60,
            .dynamic_wait_cnt   = 2000,
            .dynamic_pwr_level  =-60.f,
            .mute_exp_thd      = -40.f,
            .voice_pwr_level   = -30.f,
        },
                    {
            .bypass             = 0,
            .comp_threshold     = -10.f,
            .comp_ratio         = 2.f,
            .expand_threshold   = -60.f,
            .expand_ratio       = 0.25f,
            .attack_time        = 0.01f,
            .release_time       = 0.6f,
            .makeup_gain        = 0,
            .delay              = 60,
            .dynamic_wait_cnt   = 2000,
            .dynamic_pwr_level  =-60.f,
            .mute_exp_thd      = -40.f,
            .voice_pwr_level   = -30.f,
        }
    }
};
#endif

#ifdef VOICE_EQ
static EqConfig voice_eq_cfg = {
    .bypass = 0,
    .gain   = 0.0f,
    .num    = 3,
    .params = {
        {IIR_BIQUARD_HPF,       {{50,   0,  0.707}}},
        {IIR_BIQUARD_PEAKINGEQ, {{1000, 0,  0.707}}},
        {IIR_BIQUARD_PEAKINGEQ, {{2000, 0,  0.707}}},
    },
};
#endif
