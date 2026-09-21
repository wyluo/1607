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
#include "psap_freq_psap.h"

static float CalibFlt[8] = {
    0.470147859384932,
    -0.757580224598026,
    3.36588222720131,
    -3.32514397609171,
    2.86549028263917,
    -2.58463730960878,
    1.83940395589684,
    -0.508093636897262,
};

static float CalibFlt_ch2[8] = {
    0.470147859384932,
    -0.757580224598026,
    3.36588222720131,
    -3.32514397609171,
    2.86549028263917,
    -2.58463730960878,
    1.83940395589684,
    -0.508093636897262,
};

PsapFreqPsapConfig psap_freq_psap_cfg = {
    .bypass = 0,
    .debug_en = 0,

    .ref_delay = {21, 1},
    .firfilter = 0,
    .phase_shift = 0,
    .fre_shift = 0,
    .bf_enable = 0,
    .dehowling_enable = 0,
    .howling_af_enable = 0,
    .adap_notch_enable = 0,
    .ns_enable = 0,
    .wdrc_enable = 1,
    .eq_enable = 0,
    .reverberator_enable = 0,
    .limiter_enable = 0,
    .compexp_enable = 0,

    .bf_cfg = {
        {
            .init_enable = 1,
            .dist = 0.051,
            .calib_filter = CalibFlt,
            .calib_filter_len = ARRAY_SIZE(CalibFlt),
        },
        {
            .init_enable = 1,
            .dist = 0.051,
            .calib_filter = CalibFlt_ch2,
            .calib_filter_len = ARRAY_SIZE(CalibFlt_ch2),
        },
    },

    .adap_notch_cfg = {
        .band_width   = 0.95,        // Notch Bandwidth
        .conver_speed = 0.00001,    // the convergence speed controler
        .num          = 4,         // The valid values of num can be: 0, 1, 2, 3, 4
    },

    .dehowling_cfg = {
        .onoff = 0,
        .debug_en = 0,
        .power_thd = 0.1,       // energy threshold
        .factor = 100,
        .attact_cnt = 30,       // attact time
        .release_cnt = 5000,    // release time
    },

    .howling_af_cfg = {
        .delay = 7,
    },

    .ns_cfg = {
        .init_status = 2,
        .ns_power_thd = 0.1,
    },

    .howling_cfg = {
        .ind0 = 2,
        .ind1 = 100,
        .detect_time = 3,
        .time_thd = 3000,
        .power_thd = 0.008,
        .none_gain = -2.0f,
        .stage1_gain = -12.0f,
        .stage2_gain = -30.0f,
        .stage3_gain = -50.0f,
    },

    .wdrc_cfg = {
        // left
        {
            .psap_total_gain = 0.0,
            .psap_band_num   = 14,
            .PSAP_CS         = { 0.5099, 0.8699, 0.7299, 0.5999, 0.5999, 0.4999, 0.4999, 0.5999, 0.5999, 0.7999, 0.7999, 0.7999, 0.7999},
            .PSAP_CT         = {    -45,    -55,    -55,    -55,    -55,    -55,    -55,    -55,    -55,    -50,    -50,    -50,    -50},
            .PSAP_WS         = {    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0},
            .PSAP_WT         = {    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35},
            .PSAP_ES         = {-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000},
            .PSAP_ET         = {    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85},
            .PSAP_AT         = {      5,      5,      5,      5,      5,      5,      5,      5,      5,      5,      5,      5,      5},
            .PSAP_RT         = {     25,     25,     25,     25,     25,     25,     25,     25,     25,     25,     25,     25,     25},
            .PSAP_TA         = {    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1},
            .PSAP_GAIN       = {     10,     12,     10,     15,     15,     15,     15,     15,     10,     11,     11,      8,      8},
            .PSAP_FREQ       = {    500,   1000,   1500,   2000,   2500,   3000,   3500,   4000,   4500,   5000,   7000,   8000,  13000},
        },
        // right
        {
            .psap_total_gain = 0.0,
            .psap_band_num   = 14,
            .PSAP_CS         = { 0.5099, 0.8699, 0.7299, 0.5999, 0.5999, 0.4999, 0.4999, 0.5999, 0.5999, 0.7999, 0.7999, 0.7999, 0.7999},
            .PSAP_CT         = {    -45,    -55,    -55,    -55,    -55,    -55,    -55,    -55,    -55,    -50,    -50,    -50,    -50},
            .PSAP_WS         = {    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0,    0.0},
            .PSAP_WT         = {    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35,    -35},
            .PSAP_ES         = {-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000,-0.0000},
            .PSAP_ET         = {    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85,    -85},
            .PSAP_AT         = {      5,      5,      5,      5,      5,      5,      5,      5,      5,      5,      5,      5,      5},
            .PSAP_RT         = {     25,     25,     25,     25,     25,     25,     25,     25,     25,     25,     25,     25,     25},
            .PSAP_TA         = {    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1,    0.1},
            .PSAP_GAIN       = {     10,     12,     10,     15,     15,     15,     15,     15,     10,     11,     11,      8,      8},
            .PSAP_FREQ       = {    500,   1000,   1500,   2000,   2500,   3000,   3500,   4000,   4500,   5000,   7000,   8000,  13000},
        },
    },

    .eq_cfg = {
        // left
        {
            .bypass = 0,
            .gain   = 0.f,
            .num    = 9,
            .params = {
                {IIR_BIQUARD_LOWSHELF, {{100, -15, 0.8f}}},
                {IIR_BIQUARD_HPF, {{20, -5, 1.0f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{150, -5, 0.7f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{2500, 10, 1.0f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{850, 2, 1.0f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{3000, 2, 0.7f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{400, 0, 0.8f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{300, -4, 1.0f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{8000, -10, 4.0f}}},
            },
        },
        // right
        {
            .bypass = 0,
            .gain   = 0.f,
            .num    = 4,
            .params = {
                {IIR_BIQUARD_LOWSHELF, {{500, 3, 0.9f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{2500, -2.0, 1.2f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{5000, -5, 0.9f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{9000, -8, 2.0f}}},
            },
        },
    },

    .reverberator_cfg = {
        //left
        {
            .bypass = 0,
            .reverberance = 50,     //  Degree of reverberation, %
            .hf_damping = 100,      //  High-frequency damping, %, Frequency signal attenuation degree
            .room_scale = 100,      //  Room size, %
            .pre_delay_ms = 10,     //  Predelay, ms, The interval between the direct sound and the first reflection
            .wet_gain_dB = 0,       // Wet gain, db, Control the gain of wet reverberation
            .comb_lengths = { 1116/2, 1188/2, 1277/2, 1356/2, 1422/2, 1491/2, 1557/2, 1617/2},
            .comb_used = 8,
            .allpass_lengths = { 225/2, 341/2, 441/2, 556/2 },
            .allpass_used = 4,
        },
        //right
        {
            .bypass = 0,
            .reverberance = 50,
            .hf_damping = 100,
            .room_scale = 100,
            .pre_delay_ms = 10,
            .wet_gain_dB = 0,
            .comb_lengths = { 1116/2, 1188/2, 1277/2, 1356/2, 1422/2, 1491/2, 1557/2, 1617/2},
            .comb_used = 8,
            .allpass_lengths = { 225/2, 341/2, 441/2, 556/2 },
            .allpass_used = 4,
        },
    },

    .limiter_cfg = {
        .knee = 2,
        .look_ahead_time = 1,
        .threshold = -10,
        .makeup_gain = 0,
        .ratio = 1000,
        .attack_time = 1,
        .release_time = 200,
    },

    .compexp_cfg = {
        .bypass             = 0,
        .type               = 0,
        .comp_threshold     = -2.f,
        .comp_ratio         = 100.f,
        .expand_threshold   = -80.f,
        .expand_ratio       = 0.555f,
        .attack_time        = 0.001f,
        .release_time       = 0.6f,
        .makeup_gain        = 0,
        .delay              = 1,
        .tav                = 0.01f,
    },
};
