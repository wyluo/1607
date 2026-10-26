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
/**
// TX: Transimt process
// RX: Receive process
// 16k: base 25M/208M(1300,1302) base 28M/104M(1400,1402)
| ----- | ------------------- | --------------------------------- | --------- | ------------- | ---------------------- |
| TX/RX | Algo                | description                       | MIPS(M)   | RAM(kB)       | Note                   |
|       |                     |                                   | 16k    8k | 16k        8k |                        |
| ----- | ------------------- | --------------------------------- | --------- | ------------- | ---------------------- |
|       | SPEECH_TX_DC_FILTER | Direct Current filter             | 1~2    \  | 0.05          |
|       | SPEECH_TX_AEC2FLOAT | Acoustic Echo Cancellation(new)   | 23/22  \  | 29.3          | nlp/af(blocks=1)       |
|       | SPEECH_TX_AEC2FLOAT | Acoustic Echo Cancellation(ns)    | 14/10  \  |               | banks=256/banks=128    |
|       | (ns_enabled)        |                                   | 8/6    \  |               | banks=64/banks=32      |
|       | SPEECH_TX_NS3       | 1 mic noise suppress(new)         | 26     \  | 33.3          |                        |
|       | SPEECH_TX_NS2FLOAT  | 1 mic noise suppress(new float)   | 12.5   \  |               | banks=64               |
| TX    | 
|       | SPEECH_TX_2MIC_NS4  | sensor mic noise suppress         | 31.5      |               |                        |
|       | SPEECH_TX_2MIC_NS7  | 2 mic noise suppr(Cohernt&RLS)    | 58.4      | 38.9          |                        |
|       | SPEECH_TX_2MIC_NS8  | 2 mic noise suppr(DSB)            | 3.5    \  |               |                        |
|       | SPEECH_TX_3MIC_NS   | 3 mic 2FF+FB NS(new)              | 80        | 33.1          | Wnr_enable = 0         |
|       |                     |                                   |           |               | include 3mic_preprocess|
|       | SPEECH_TX_3MIC_NS2  | 3 mic 2FF+FB NS (Cohernt&RLS)     | 62        | 58.7          |                        |
|       | SPEECH_TX_AGC       | Automatic Gain Control            | 3         | 0.4           |                        |
|       | SPEECH_TX_COMPEXP   | Compressor and expander           | 4         | 0.6           |                        |
|       | SPEECH_TX_EQ        | Default EQ                        | 0.5     \ | 1.1           | each section           |
| ----- | ------------------- | --------------------------------- | --------- | ------------- | ---------------------- |
| RX    |
|       | SPEECH_RX_NS2FLOAT  | 1 mic noise suppress(new float)   | 12.5   \  | 17.9          | banks=64               |
|       | SPEECH_RX_AGC       | Automatic Gain Control            | 3         | 0.4           |                        |
|       | SPEECH_RX_EQ        | Default EQ                        | 0.5     \ | 1.1           | each section           |
| ----- | ------------------- | --------------------------------- | --------- | ------------- | ---------------------- |
**/
#include "plat_types.h"
#include "bt_sco_chain_cfg.h"

#if defined(SPEECH_TX_2MIC_NS4) || defined(SPEECH_TX_3MIC_PREAF)
  const float normal_calib_filter[128] = {
 1.145965267e-02f,  1.206589128e-01f,  1.758397343e-01f, -6.246553318e-02f,  1.336895552e-01f,
 1.082028146e-01f, -5.459512938e-02f,  1.530997148e-01f,  6.958618273e-02f, -4.680734937e-02f,
 8.212355062e-02f,  1.942954718e-02f, -2.334746491e-02f,  9.267938146e-02f,  1.970704612e-04f,
 1.156303273e-02f,  3.437917938e-02f,  3.678213597e-03f,  1.031119956e-02f,  4.913992266e-02f,
-2.747005522e-02f,  2.618704237e-02f,  2.372637816e-02f, -5.482094980e-03f,  1.442099763e-02f,
 2.180467528e-02f,  2.753382289e-03f,  1.516452672e-02f,  1.955607962e-02f, -6.549615358e-03f,
 1.399030902e-02f,  1.825539703e-04f,  9.520292497e-03f,  9.909736339e-03f,  9.436065964e-03f,
 6.062503340e-03f,  1.264082782e-02f,  3.324618249e-03f, -1.093181724e-03f,  1.267979621e-02f,
 2.485674849e-03f,  6.029026656e-03f,  6.030512212e-03f,  1.459835433e-02f, -3.881189402e-03f,
 1.254612884e-02f,  2.627920788e-03f,  3.417514707e-03f, -2.840038056e-04f,  1.012994862e-02f,
-4.427714288e-03f,  9.603694635e-03f,  7.143005943e-03f, -1.499412190e-03f,  9.731242990e-03f,
 5.208779430e-03f, -5.901023086e-03f,  7.198260964e-03f,  6.346983259e-03f, -6.115784718e-03f,
 1.159047745e-02f,  1.923792422e-03f,  4.970981927e-03f,  1.761339054e-03f,  7.593780248e-03f,
 2.842567972e-03f,  2.222544091e-04f,  3.482302920e-03f,  2.219222618e-03f,  1.133205164e-04f,
 9.489042104e-03f,  4.403978036e-03f, -2.680440425e-03f,  1.799635192e-02f, -7.843130023e-03f,
 2.762654301e-03f,  1.507143096e-02f, -7.719551285e-03f,  1.910793371e-03f,  1.814965226e-02f,
-1.099608780e-02f,  8.119524790e-03f,  7.618184277e-03f, -3.464927407e-03f,  5.667733884e-03f,
 7.289220609e-03f, -5.586884489e-03f,  1.348337533e-02f, -3.802282591e-03f, -4.868802809e-03f,
 1.312825371e-02f,  4.052408971e-04f, -1.146365975e-03f,  9.408628493e-03f,  1.037166142e-03f,
-6.922702263e-03f,  7.984051281e-03f, -1.248125062e-03f,  5.149608642e-04f,  7.795772306e-03f,
 2.816351943e-04f,  2.845926857e-03f,  1.504910272e-03f,  1.327518415e-03f, -1.523880313e-04f,
 3.383468843e-03f, -1.005718518e-03f,  3.345546555e-04f,  3.860638364e-03f,  2.514202053e-03f,
-4.634151581e-03f,  5.427796009e-03f,  2.272234049e-04f, -1.976874325e-03f,  1.915148698e-03f,
 4.868705588e-03f, -4.696998162e-03f,  1.565883808e-03f,  2.890411826e-03f,  7.482699619e-04f,
 1.273118081e-03f,  5.649183182e-03f, -4.223805618e-03f,  1.640385698e-03f, -3.134747941e-03f,
 1.417944659e-03f,  2.644378971e-03f,  3.942004640e-04f,
};

  const float tt_calib_filter[128] = {
 5.264907041e-03f,  5.405581193e-02f,  2.960867215e-01f,  1.231566005e-01f, -5.886309438e-02f, 
-1.073677716e-01f, -7.326609173e-03f,  9.356123071e-02f,  9.039441555e-02f, -3.625940130e-02f, 
-8.747018066e-02f,  1.078155290e-02f, -9.818255775e-03f, -2.027068719e-02f,  2.909006394e-02f, 
 1.084935608e-02f, -3.379080225e-02f, -2.034241131e-02f,  3.617140487e-02f, -2.868178874e-03f, 
-9.697754924e-03f,  8.996119266e-03f,  4.369094139e-03f, -1.787822711e-02f,  3.961938162e-03f, 
 1.041807832e-02f, -6.806393468e-03f, -1.051036952e-02f,  4.650316857e-03f, -2.229146193e-03f, 
-7.324748716e-03f,  1.799763060e-03f,  2.004041394e-03f, -6.548666746e-03f, -1.172731555e-03f, 
 2.671778579e-03f, -8.353991507e-04f, -3.732380224e-03f,  1.676484350e-03f,  8.138684644e-04f, 
-2.415811225e-03f, -2.580231776e-04f,  3.831236622e-03f, -2.888465862e-03f,  5.606007414e-05f, 
 1.005042960e-03f,  2.651998269e-04f,  8.137239888e-05f,  3.989861155e-04f,  1.483649417e-03f, 
 2.665748591e-04f,  3.528147921e-04f,  1.506750595e-03f, -5.696667820e-06f,  2.347253889e-04f, 
 3.003349409e-04f,  1.494441311e-03f, -5.650967338e-04f,  5.161902121e-04f,  9.771846909e-04f, 
-4.611814409e-05f,  9.315715043e-04f,  7.063157593e-04f,  1.199085028e-03f, -6.075040750e-05f, 
 1.444777830e-03f,  9.837773479e-04f, -1.635278116e-04f,  4.020045110e-04f,  2.376727623e-03f, 
-5.187474952e-04f,  3.598402230e-04f,  1.144302830e-03f,  1.398545798e-03f, -1.323453503e-03f, 
 2.255561584e-03f,  1.065290526e-04f, -1.069769504e-04f,  5.078339239e-04f,  1.548547900e-03f, 
-5.896576204e-04f,  1.752413625e-03f, -6.465033174e-04f,  2.755726492e-03f, -1.085273691e-03f, 
 2.128265322e-03f,  8.457332228e-04f,  1.022531770e-03f,  1.166506172e-03f,  2.288244944e-03f, 
 2.991596048e-04f,  1.927451361e-03f, -4.204656766e-05f,  3.215331622e-03f, -1.611955408e-03f, 
 5.354421628e-03f, -2.187433302e-03f,  4.371884608e-03f, -1.092113320e-03f,  4.667069134e-03f, 
-2.888380838e-03f,  6.596303032e-03f, -3.717569688e-03f,  5.467706597e-03f, -2.970076174e-03f, 
 6.320069307e-03f, -3.447539073e-03f,  5.953479619e-03f, -3.556563619e-03f,  5.665726116e-03f, 
-5.138195045e-03f,  7.914915237e-03f, -7.135613279e-03f,  1.011567070e-02f, -8.525915602e-03f, 
 1.071933969e-02f, -7.300576148e-03f,  9.145539332e-03f, -5.232127703e-03f,  6.612405352e-03f, 
-3.550333778e-03f,  7.658410879e-03f, -7.359003755e-03f,  1.208892635e-02f, -1.432434108e-02f, 
 1.441610296e-02f, -8.876295654e-03f,  2.137929849e-02f, 
};
#endif

#if defined(SPEECH_TX_2MIC_NS)
const float talk_ff_h[64] =
{
4.390707053e-01f,  1.918044989e-01f,  9.596862902e-02f,  5.607505129e-02f,  3.211973701e-02f,
-1.727512239e-03f,  7.795497448e-03f, -3.056516257e-03f,  2.733432967e-02f, -3.979429094e-03f,
 4.879070800e-03f,  1.447031747e-02f,  1.542757332e-04f,  1.981075996e-02f, -1.286082519e-03f,
-6.773548469e-03f,  1.523944091e-02f,  4.052121447e-03f,  2.316614470e-02f, -2.529053993e-03f,
 3.667181554e-02f,  1.707904796e-02f,  1.959376636e-02f,  4.867230174e-03f,  2.220928044e-02f,
-1.011025510e-02f,  7.875874109e-03f, -5.119107445e-03f, -2.070804338e-03f, -1.628039609e-02f,
 2.672914075e-02f, -2.203105905e-03f, -1.588876756e-02f,  6.946865273e-03f, -1.609422994e-02f,
 2.671342639e-02f, -2.574307137e-02f,  1.656842803e-02f, -1.346406474e-03f, -1.236326966e-02f,
 2.660640749e-02f, -3.181029594e-02f,  2.570588840e-02f, -2.330096378e-03f,  4.714252143e-03f,
 1.956427078e-02f, -2.747214015e-02f,  2.532786295e-02f, -1.017245895e-02f,  1.652662207e-02f,
-2.244967531e-02f, -7.360178963e-03f, -1.089590417e-02f, -2.022145672e-02f,  7.697281783e-03f,
-2.047745625e-02f,  4.054124588e-03f, -1.597987140e-02f, -1.260045125e-02f, -1.684709554e-02f,
-3.330195463e-02f, -1.074150675e-02f, -5.185436202e-02f, -1.350019378e-01f,
};
#endif

const SpeechConfig speech_cfg_default = {

#if defined(SPEECH_TX_DC_FILTER)
    .tx_dc_filter = {
        .bypass                 = 0,
        .gain                   = 0,
    },
#endif

#if defined(SPEECH_TX_AEC2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     hpf_enabled(0/1): high pass filter enable or disable. Used to remove DC for Near and Ref signals.
 *     af_enabled(0/1): adaptive filter enable or disable. If the echo signal is very large, enable this
 *     adprop_enabled(0/1): update the filter coefficient according to the blocks enable or disable. If the number of blocks is bigger than 1, enable this.
 *     varistep_enabled(0/1): variable step size enable or disable. When dealing with the double-talk situation, enable this.
 *     nlp_enabled(0/1): non-linear process enable or disable. Enable this by default.
 *     clip_enabled(0/1): residual echo suppression enable or disable.
 *     stsupp_enabled(0/1): single-talk suppression enable or disable.
 *     hfsupp_enabled(0/1): high_frequency echo suppression enable or disable.
 *     constrain_enabled(0/1): constrain background noise enable or disable.
 *     ns_enabled(0/1): noise supression enable or disable. Enable this by default.
 *     cng_enabled(0/1):  comfort noise generator enable or disable.
 *     blocks(1~8): the length of adaptive filter = blocks * frame length
 *     delay(>0): delay samples from mic to speak, unit(sample).
 *     gamma(0~1): forgetting factor for psd estimation.
 *     echo_band_start(0~8000): start band for echo detection, unit(Hz)
 *     echo_band_end(echo_band_start~8000): end band for echo detection, unit(Hz)
 *     min_ovrd(1~6): supression factor, min_ovrd becomes larger and echo suppression becomes larger.
 *     target_supp(<0): target echo suppression, unit(dB)
 *     highfre_band_start(0~8000): start band for high_frequency echo suppression, unit(Hz)
 *     highfre_supp(>=0):high_frequency echo suppression, unit(dB) non-negative number!!!
 *     noise_supp(-30~0): noise suppression, unit(dB)
 *     cng_type(0/1): noise type(0: White noise; 1: Pink noise)
 *     cng_level(<0): noise gain, unit(dB)
 *     clip_threshold: compression threshold
 *     banks:Parameters for NS, bigger then better but cost more.
 * Resource consumption:
 *     RAM:     42K
 *     FLASH:   None
 *     MIPS:    30M(one block);62M(six blocks)    fs = 16kHz;
 * Note:
 *     This is the recommended AEC
****************************************************************************************************/
    .tx_aec2float = {
        .bypass         = 0,
        .hpf_enabled    = false,
        .af_enabled     = false,
        .adprop_enabled    = false,
        .varistep_enabled    = false,
        .nlp_enabled    = true,
        .clip_enabled   = false,
        .stsupp_enabled = false,
        .hfsupp_enabled = false,
        .constrain_enabled = false,
#if defined(SPEECH_TX_NS3) || defined(SPEECH_TX_NS4) || defined(SPEECH_TX_1MIC_NS)
        .ns_enabled     = false,
#else
        .ns_enabled     = true,
#endif
        .cng_enabled    = false,
        .blocks         = 1,
#if defined(SPEECH_TX_AEC_CODEC_REF)
        .delay          = 70,
#else
        .delay          = 139,
#endif
        .error_threshold = 1.5e-5f,
        .gamma          = 0.9,
        .echo_band_start = 300,
        .echo_band_end  = 1800,
        .min_ovrd       = 2,
        .target_supp    = -40,
        .highfre_band_start = 4000,
        .highfre_supp   = 8.f,
        .noise_supp     = -15,
        .cng_type       = 1,
        .cng_level      = -60,
        .clip_threshold = -20.f,
        .banks          = 64,
		.filter_len     = 32,
        .ref_thd        = 1000,
        .reset_ec_thd   = 1.03,
    },
#endif

#if defined(SPEECH_TX_1MIC_PREAF)
/****************************************************************************************************
 * Describtion:
 *     1 MIC Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     talk_error_threshold(float): error_threshold for talk mic. (level:1e-5 ~ 1e-9)                      (for echo_af_enable)
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 * Note:
 *     None
****************************************************************************************************/
    .tx_1mic_preaf = {
        .bypass             = 0,
        .ref_delay          = 0,
        .error_threshold    = 1.5e-7,
        .filter_len         = 32,
        .ref_pre_scale      =1.0,
    },
#endif

#if defined(SPEECH_TX_1MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_1mic_ns = {
        .bypass             = 0,
        .nn_gain_db         = 15,
        .pf_enabled         = true,
        .pf_denoise_db      = -8,
        .echo_supp_enabled  = true,
        .af_enabled         = true,
        .hfsupp_enabled     = false,
        .nlp_enabled        = true,
        .ref_delay          = 0,
        .gamma              = 0.8,
        .echo_band_start    = 1000,
        .echo_band_end      = 5000,
        .min_ovrd           = 2,
        .target_supp        = -20,
        .highfre_band_start = 4000,
        .highfre_supp       = 8.f,
        .ref_thd            = 1000.f,
        .reset_ec_thd       = 1.03,
        .wdrc_enabled        = 1,
        .wdrc_CT            = -5,
        .wdrc_CS            = 0.6667f,
        .wdrc_WT            = -52,
        .wdrc_WS            = 0,
        .wdrc_ET            = -75,
        .wdrc_ES            = -0.95f,
        .wdrc_G             = 0.f,
        .post_gain          = 0,
        .pcen_enable        = 0,
        .pcen_thd           = 0.25,
        .gru_enable         = 0,
        .gru_energy_db_outer= -40,
        .gru_energy_db_inner= -40,
        .gru_frame_cnt      = 300,
        .gru_snr            = 10,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS4_PREAF)
/****************************************************************************************************
 * Describtion:
 *     3 MICs pre_process
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     talk_error_threshold(float): error_threshold for talk mic. (level:1e-5 ~ 1e-9)                      (for echo_af_enable)
 *     ff_error_threshold(float): error_threshold for ff mic.  (level:1e-5 ~ 1e-9)                         (for echo_af_enable)
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns4_preaf = {
        {
        .bypass                   = 0,
        .mode_flag                = 0,//normal
        .ref_delay                = 0,
        .outer_echo_af_enable     = 1,
        .ff_error_threshold    = 1.5e-9,
        .fb_error_threshold       = 1.5e-8,//2e-9
        .ff_filter_len         = 32,
        .fb_filter_len         = 64,
        .ff_fb_calib_enable       = 1,
        // .fb_filter       = normal_calib_filter,
        .fb_filter       = {
            .bypass     = 0,
            .gain       = 0.f,
            .num        = 6,
            .params = {
                {IIR_BIQUARD_RAW, {{-0.9492f, 0.0000f, 0.0279f, -0.0248f, 0.0000f}}},
                {IIR_BIQUARD_RAW, {{-0.1937f, 0.0529f, 1.0000f,  2.8682f, 7.3040f}}},
                {IIR_BIQUARD_RAW, {{-0.8180f, 0.2330f, 1.0000f, -1.3483f, 0.8536f}}},
                {IIR_BIQUARD_RAW, {{ 1.6470f, 0.6836f, 1.0000f,  1.6465f, 0.7345f}}},
                {IIR_BIQUARD_RAW, {{ 0.7026f, 0.7390f, 1.0000f,  0.7495f, 0.4878f}}},
                {IIR_BIQUARD_RAW, {{-0.3963f, 0.7677f, 1.0000f, -0.4563f, 0.9532f}}},
            },
        },
        .anc_comp_eq = {
            .bypass     = 0,
            .gain       = 0.f,
            .num        = 8,
            .params = {
                {IIR_BIQUARD_HPF, {{100, -3, 0.707f}}},
                {IIR_BIQUARD_LOWSHELF,  {{1000, -15, 0.707f}}},
                {IIR_BIQUARD_HIGHSHELF, {{2000, 16, 0.707f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{1500, 6, 1.0f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{650, 6, 2.f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{4000, -15, 1.5f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{1000, 6, 2.f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{2300, 8, 1.f}}},
            },
        },
        .ref_pre_scale            = 2.0,
        .pre_gain                 = 12,  //0/6/12
        },//normal
            {
            .bypass                   = 0,
            .mode_flag                = 1,//anc on
            .ref_delay                = 0,
            .outer_echo_af_enable     = 1,
            .ff_error_threshold    = 1.5e-9,
            .fb_error_threshold       = 1.5e-8,
            .ff_filter_len         = 32,
            .fb_filter_len         = 64,
            .ff_fb_calib_enable       = 1,
            // .fb_filter                = anc_light_calib_filter,
            .fb_filter       = {
                .bypass     = 0,
                .gain       = 0.f,
                .num        = 6,
                .params = {
                        {IIR_BIQUARD_RAW, {{ 0.9404f, 0.0000f, 0.0016f, -0.0378f, 0.0000f}}},
                        {IIR_BIQUARD_RAW, {{-0.5131f, 0.4430f, 1.0000f, -0.7386f, -1.7126f}}},
                        {IIR_BIQUARD_RAW, {{-0.1175f, 0.6801f, 1.0000f, -0.6845f, -0.2632f}}},
                        {IIR_BIQUARD_RAW, {{ 1.3188f, 0.6989f, 1.0000f,  0.8979f, 1.6715f}}},
                        {IIR_BIQUARD_RAW, {{ 0.7156f, 0.7488f, 1.0000f,  1.3492f, 0.7716f}}},
                        {IIR_BIQUARD_RAW, {{-1.8262f, 0.8839f, 1.0000f, -1.3443f, 0.8135f}}},
                },
            }, 
            .anc_comp_eq = {
                .bypass     = 0,
                .gain       = 0.f,
                .num        = 7,
                .params = {
                    {IIR_BIQUARD_HPF, {{100, -3, 0.707f}}},
                    {IIR_BIQUARD_LOWSHELF, { {980, -8, 0.707f}}},
					{IIR_BIQUARD_PEAKINGEQ, {{650, -3, 2.f}}},
                    {IIR_BIQUARD_HIGHSHELF, {{2000, 15, 0.707f}}},
                    {IIR_BIQUARD_PEAKINGEQ, {{1000, 12, 2.f}}},
                    {IIR_BIQUARD_PEAKINGEQ, {{4000, -15, 1.5f}}},
                    {IIR_BIQUARD_PEAKINGEQ, {{2300, 8, 1.f}}},
                },
            }, 
            .ref_pre_scale            = 1.0,
            .pre_gain                 = 12,  //0/6/12
            },//anc lightly
                {
                .bypass                   = 0,
                .mode_flag                = 2,//anc on
                .ref_delay                = 0,
                .outer_echo_af_enable     = 1,
                .ff_error_threshold    = 1.5e-9,
                .fb_error_threshold       = 1.5e-8,
                .ff_filter_len         = 32,
                .fb_filter_len         = 64,
                .ff_fb_calib_enable       = 1,
                // .fb_filter                = anc_middle_calib_filter,
                .fb_filter       = {
                    .bypass     = 0,
                    .gain       = 0.f,
                    .num        = 6,
                    .params = {
                            {IIR_BIQUARD_RAW, {{ 0.9025f, 0.0000f, 0.0037f, -0.0337f, 0.0000f}}},
                            {IIR_BIQUARD_RAW, {{-0.5516f, 0.3171f, 1.0000f,  -2.8696f, 1.8546f}}},
                            {IIR_BIQUARD_RAW, {{ 0.9998f, 0.5670f, 1.0000f, 1.30895f, 0.0256f}}},
                            {IIR_BIQUARD_RAW, {{-0.1702f, 0.6825f, 1.0000f,  1.1393f, 1.6162f}}},
                            {IIR_BIQUARD_RAW, {{ 0.6709f, 0.7251f, 1.0000f,  1.0479f, 0.6578f}}},
                            {IIR_BIQUARD_RAW, {{-1.8409f, 0.9063f, 1.0000f, -1.3782f, 0.8376f}}},
                    },
                },
                .anc_comp_eq = {
                    .bypass     = 0,
                    .gain       = 0.f,
                    .num        = 7,
                    .params = {
                        {IIR_BIQUARD_HPF, {{100, -3, 0.707f}}},
                        {IIR_BIQUARD_LOWSHELF,  {{980, -6, 0.707f}}},
						{IIR_BIQUARD_PEAKINGEQ, {{650, -6, 2.f}}},
	                    {IIR_BIQUARD_HIGHSHELF, {{2000, 15, 0.707f}}},
                        {IIR_BIQUARD_PEAKINGEQ, {{1000, 12, 2.f}}},
                        {IIR_BIQUARD_PEAKINGEQ, {{2300, 8, 1.f}}},
                        {IIR_BIQUARD_PEAKINGEQ, {{4000, -15, 1.5f}}},
                    },
                },
                .ref_pre_scale            = 1.0,
                .pre_gain                 = 12,  //0/6/12
                },//anc middle
                    {
                    .bypass                   = 0,
                    .mode_flag                = 3,//anc on
                    .ref_delay                = 0,
                    .outer_echo_af_enable     = 1,
                    .ff_error_threshold    = 1.5e-9,
                    .fb_error_threshold       = 1.5e-8,
                    .ff_filter_len         = 32,
                    .fb_filter_len         = 64,
                    .ff_fb_calib_enable       = 1,
                    // .fb_filter                = anc_deep_calib_filter,
                    .fb_filter       = {
                        .bypass     = 0,
                        .gain       = 0.f,
                        .num        = 6,
                        .params = {
                                {IIR_BIQUARD_RAW, {{ 0.8771f, 0.0000f,-0.0016f, -0.0394f, 0.0000f}}},
                                {IIR_BIQUARD_RAW, {{-0.2298f, 0.2299f, 1.0000f, -2.6512f, 1.6656f}}},
                                {IIR_BIQUARD_RAW, {{ 1.1285f, 0.4948f, 1.0000f,  1.4149f, 0.3651f}}},
                                {IIR_BIQUARD_RAW, {{-0.1647f, 0.6401f, 1.0000f,  0.8090f, 1.7143f}}},
                                {IIR_BIQUARD_RAW, {{ 0.6823f, 0.7121f, 1.0000f,  1.1847f, 0.6545f}}},
                                {IIR_BIQUARD_RAW, {{-1.7588f, 0.8533f, 1.0000f, -1.3678f, 0.8435f}}},
                        },
                    },
                    .anc_comp_eq = {
                        .bypass     = 0,
                        .gain       = 0.f,
                        .num        = 7,
                        .params = {
                            {IIR_BIQUARD_HPF, {{100, -3, 0.707f}}},
                            {IIR_BIQUARD_PEAKINGEQ,  {{750, -12, 1.5f}}},
                            {IIR_BIQUARD_HIGHSHELF, {{2000, 15, 0.707f}}},
                            {IIR_BIQUARD_PEAKINGEQ, {{1000, 6, 2.f}}},
                            {IIR_BIQUARD_PEAKINGEQ, {{2300, 8, 1.f}}},
	                    	{IIR_BIQUARD_PEAKINGEQ, {{1200, 6, 2.f}}},
                            {IIR_BIQUARD_PEAKINGEQ, {{4000, -15, 1.5f}}},
                        },
                    },
                    .ref_pre_scale            = 1.0,
                    .pre_gain                 = 12,  //0/6/12
                    },//anc deep
                        {
                        .bypass                   = 0,
                        .mode_flag                = 4,//tt
                        .ref_delay                = 0,
                        .outer_echo_af_enable     = 1,
                        .ff_error_threshold    = 1.5e-9,
                        .fb_error_threshold       = 1.5e-8,
                        .ff_filter_len         = 32,
                        .fb_filter_len         = 64,
                        .ff_fb_calib_enable       = 1,
                        // .fb_filter        = tt_calib_filter,
                        .fb_filter       = {
                            .bypass     = 0,
                            .gain       = 0.f,
                            .num        = 10,
                            .params = {
                                    {IIR_BIQUARD_RAW, {{-0.9772f, 0.0000f, -0.1005f,  0.5513f, 0.0000f}}},
                                    {IIR_BIQUARD_RAW, {{ 0.1193f, 0.2688f, 1.0000f,  2.7962f, 1.8314f}}},
                                    {IIR_BIQUARD_RAW, {{ -0.5501f, 0.3917f, 1.0000f,  0.7431f, -0.0828f}}},
                                    {IIR_BIQUARD_RAW, {{ -1.3662f, 0.4855f, 1.0000f,  -1.8544f, 0.8537f}}},
                                    {IIR_BIQUARD_RAW, {{ 0.4688f, 0.5700, 1.0000f,  -1.3183f, 0.8553f}}},
                                    {IIR_BIQUARD_RAW, {{ 1.7435f, 0.7728f, 1.0000f,  0.4060f, 0.3971f}}},
                                    {IIR_BIQUARD_RAW, {{ 0.9619f, 0.8495f, 1.0000f,  0.9555f, 0.8596f}}},
                                    {IIR_BIQUARD_RAW, {{ -1.6771f, 0.8536f, 1.0000f,  -1.6316f, 0.8036f}}},
                                    {IIR_BIQUARD_RAW, {{ 1.5821f, 0.8537, 1.0000f,  1.5779f, 0.8588f}}},
                                    {IIR_BIQUARD_RAW, {{ -0.0848f, 0.8857f, 1.0000f,  -0.0784f, 0.8926f}}},
                            },
                        },
                        .anc_comp_eq = {
                            .bypass     = 0,
                            .gain       = 0.f,
                            .num        = 6,
                            .params = {
                                {IIR_BIQUARD_HPF, {{100, -3, 0.707f}}},
                                {IIR_BIQUARD_PEAKINGEQ, {{1300, 6, 2.f}}},
                                {IIR_BIQUARD_PEAKINGEQ, {{1000, 6, 2.f}}},
                                {IIR_BIQUARD_PEAKINGEQ, {{2300, 12, 1.f}}},
                                {IIR_BIQUARD_PEAKINGEQ, {{700, -8, 1.7f}}},
                                {IIR_BIQUARD_PEAKINGEQ, {{4000, -15, 1.5f}}},
                            },
                        },
                        .ref_pre_scale            = 2.0,
                        .pre_gain                 = 12,  //0/6/12
                        },//tt
                            {
                            .bypass                   = 0,
                            .mode_flag                = 5,//tt
                            .ref_delay                = 0,
                            .outer_echo_af_enable     = 1,
                            .ff_error_threshold    = 1.5e-9,
                            .fb_error_threshold       = 1.5e-8,
                            .ff_filter_len         = 32,
                            .fb_filter_len         = 64,
                            .ff_fb_calib_enable       = 1,
                            // .fb_filter        = enhance_calib_filter,
                            .fb_filter       = {
                                .bypass     = 0,
                                .gain       = 0.f,
                                .num        = 10,
                                .params = {
                                    //{IIR_BIQUARD_RAW, {{ 0.2255f, 0.0000f, -0.0088f, 0.2808f, 0.0000f}}},
                                    //{IIR_BIQUARD_RAW, {{ 0.0841f, -0.7892f, 1.0000f,  5.1755f, 3.5132f}}},
                                    //{IIR_BIQUARD_RAW, {{-0.7473f, 0.5780f, 1.0000f, 0.4211f, -0.2815f}}},
                                    //{IIR_BIQUARD_RAW, {{ 1.1048f, 0.6010f, 1.0000f,  -1.0050f, 0.7441f}}},
                                    //{IIR_BIQUARD_RAW, {{ 0.9655f, 0.6937f, 1.0000f,  0.9709f, 0.5511f}}},
                                    //{IIR_BIQUARD_RAW, {{ 1.5784f, 0.7018f, 1.0000f,  1.6320f, 0.7343f}}},
                                    //{IIR_BIQUARD_RAW, {{-0.4139f, 0.7685f, 1.0000f, -0.3897f, 0.7784f}}},
                                    //{IIR_BIQUARD_RAW, {{ -1.7429f, 0.8182f, 1.0000f,  -1.8775f, 0.8835f}}},
                                    //{IIR_BIQUARD_RAW, {{ -1.5867f, 0.9050f, 1.0000f, -1.5841f, 0.8989f}}},
                                    //{IIR_BIQUARD_RAW, {{ 1.0062f, 0.9262f, 1.0000f, 1.0058f, 0.9326f}}},
                                    {IIR_BIQUARD_RAW, {{-0.9772f, 0.0000f, -0.1005f,  0.5513f, 0.0000f}}},
                                    {IIR_BIQUARD_RAW, {{ 0.1193f, 0.2688f, 1.0000f,  2.7962f, 1.8314f}}},
                                    {IIR_BIQUARD_RAW, {{ -0.5501f, 0.3917f, 1.0000f,  0.7431f, -0.0828f}}},
                                    {IIR_BIQUARD_RAW, {{ -1.3662f, 0.4855f, 1.0000f,  -1.8544f, 0.8537f}}},
                                    {IIR_BIQUARD_RAW, {{ 0.4688f, 0.5700, 1.0000f,  -1.3183f, 0.8553f}}},
                                    {IIR_BIQUARD_RAW, {{ 1.7435f, 0.7728f, 1.0000f,  0.4060f, 0.3971f}}},
                                    {IIR_BIQUARD_RAW, {{ 0.9619f, 0.8495f, 1.0000f,  0.9555f, 0.8596f}}},
                                    {IIR_BIQUARD_RAW, {{ -1.6771f, 0.8536f, 1.0000f,  -1.6316f, 0.8036f}}},
                                    {IIR_BIQUARD_RAW, {{ 1.5821f, 0.8537, 1.0000f,  1.5779f, 0.8588f}}},
                                    {IIR_BIQUARD_RAW, {{ -0.0848f, 0.8857f, 1.0000f,  -0.0784f, 0.8926f}}},
                                },
                            },
                            .anc_comp_eq = {
                                .bypass     = 0,
                                .gain       = 0.f,
                                .num        = 7,
                                .params = {
                                    {IIR_BIQUARD_HPF, {{100, -3, 0.707f}}},
	                                {IIR_BIQUARD_PEAKINGEQ, {{1250, 6, 2.f}}},
                                    {IIR_BIQUARD_PEAKINGEQ, {{1000, 6, 2.f}}},
	                                {IIR_BIQUARD_PEAKINGEQ, {{2300, 8, 1.f}}},
	                                {IIR_BIQUARD_PEAKINGEQ, {{700, -8, 1.7f}}},
	                                {IIR_BIQUARD_PEAKINGEQ, {{4000, -15, 1.5f}}},
                					{IIR_BIQUARD_HIGHSHELF, {{1800, 6, 0.707f}}},
                                },
                            },
                            .ref_pre_scale            = 2.0,
                            .pre_gain                 = 12,  //0/6/12
                            },//enhance
    },
#endif

#if defined(SPEECH_TX_2MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns = {
        .bypass             = 0,
        .dist               = 0.15,
        .calib_enable       = 0,
        .filter             = talk_ff_h,
        .filter_len         = ARRAY_SIZE(talk_ff_h),
        .feat_min           = 0.8,
        .feat_max           = 0.85,
        .denoise_db         = -30,
        .echo_supp_enable   = 1,
        .ref_delay          = 11,
        .post_supp_enable   = 1,
        .noise_supp         = -18,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS4)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns4 = {
        {
        .bypass =          0,
        .wnr_enable =      1,
        .mode_flag =       0,           //normal
        .wind_AI_thd =     0.8f,//probability(0<a<1)
        .outer_echo_af_enable =     0,
        .echo_supp_enable = 1,
        .ref_delay =        0,
        .outer_echo_band_start =    1500,
        .outer_echo_band_end =      3800,
        .fb_echo_band_start =       100,
        .fb_echo_band_end =         3000,

        .min_frequency      = 100.f,
        .max_frequency      = 550.f,
        .fb_energy_diff_min = 0.0002,
        .fb_energy_diff_max = 0.03,
        .Pb_energy_db       = -60,//50
        .Pb_high_energy_db  = -45,
        .update_snr         = -20,

        .post_supp_enable=  1,
        .pf_denoise_db =    -10,         //ns9_pf for outer
        .inner_denoise_db = -5,       //ns3 for inner

        .blend_en =         1,
        .wind_blend_band =         {1800, 2600},  
        .blend_mix_start = 0,
        .blend_mix_end = 2800,
        .noise_blend_band = {1500, 2800},
        .blend_noise_power_thd = {0.3, 0.1},
        .blend_snr_thd = {5, 0.5},
                    
        .wind_comp_num =         3,
        .wind_comp_freq =        {750,1500,3000},
        .wind_comp_gaindB =      {6, 9, 6},   //for wind

        .wdrc_enable =      1,
        .wdrc_CT            = -8.f,
        .wdrc_CS            = 3.f,        //same as speech_tx_compexp comp_ratio
        .pre_gain =         16,//24//18//25
        .post_gain =        24,//12
        .eq_enable     = 1,
        .eq = {
            .bypass     = 0,
            .gain       = -5.f,
            .num        = 5,
            .params = {
                {IIR_BIQUARD_HPF, {{200, -3, 1.f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{1800, 3, 0.8f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{2800, -3, 1.5f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{4000, 4, 0.7f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{5500, 5, 1.5f}}},
            },
        },
        },//normal
            {
            .bypass =          0,
            .wnr_enable =      1,
            .mode_flag =       1,           //normal
            .wind_AI_thd =     0.8f,//probability(0<a<1)

            .outer_echo_af_enable =     0,
            .echo_supp_enable = 1,
            .ref_delay =        0,
            .outer_echo_band_start =    1500,
            .outer_echo_band_end =      3800,
            .fb_echo_band_start =       100,
            .fb_echo_band_end =         2000,

            .min_frequency      = 100.f,
            .max_frequency      = 550.f,
            .fb_energy_diff_min = 0.0006,
            .fb_energy_diff_max = 0.03,
            .Pb_energy_db       = -60,
            .Pb_high_energy_db  = -45,
            .update_snr         = -35,

            .post_supp_enable=  1,
            .pf_denoise_db =    -10,         //ns7_pf for outer
            .inner_denoise_db = -5,       //ns3 for inner

            .blend_en =         1,
            .wind_blend_band =         {1800, 2600}, 
            .blend_mix_start = 0,
            .blend_mix_end = 2800,
            .noise_blend_band = {1500, 2800},
            .blend_noise_power_thd = {0.3, 0.1},
            .blend_snr_thd = {5, 0.5},
                    
            .wind_comp_num = 3,
            .wind_comp_freq = {750, 2000, 3000},
            .wind_comp_gaindB = {3, 5, 8},   //for wind

            .wdrc_enable =      1,
            .wdrc_CT            = -8.f,
            .wdrc_CS            = 3.f,        //same as speech_tx_compexp comp_ratio
            .pre_gain =         16,//24//18//25
            .post_gain =        24,//12
            .eq_enable     = 1,
            .eq = {
                .bypass     = 0,
                .gain       = -5.f,
                .num        = 5,
                .params = {
                    {IIR_BIQUARD_HPF, {{200, -3, 1.f}}},
                    {IIR_BIQUARD_PEAKINGEQ, {{1800, 3, 0.8f}}},
                    {IIR_BIQUARD_PEAKINGEQ, {{2800, -3, 1.5f}}},
                    {IIR_BIQUARD_PEAKINGEQ, {{4000, 4, 0.7f}}},
                    {IIR_BIQUARD_PEAKINGEQ, {{5500, 5, 1.5f}}},
                },
            },
            },//anc lightly
                {
                .bypass =          0,
                .wnr_enable =      1,
                .mode_flag =       2,           //normal
                .wind_AI_thd =     0.8f,//probability(0<a<1)
                .outer_echo_af_enable =     0,
                .echo_supp_enable = 1,
                .ref_delay =        0,
                .outer_echo_band_start =    1500,
                .outer_echo_band_end =      3800,
                .fb_echo_band_start =       100,
                .fb_echo_band_end =         2000,

                .min_frequency      = 100.f,
                .max_frequency      = 550.f,
                .fb_energy_diff_min = 0.0004,
                .fb_energy_diff_max = 0.03,
                .Pb_energy_db       = -60,
                .Pb_high_energy_db  = -45,
                .update_snr         = -35,

                .post_supp_enable=  1,
                .pf_denoise_db =    -10,         //ns7_pf for outer
                .inner_denoise_db = -5,       //ns3 for inner

                .blend_en =         1,
                .wind_blend_band =         {1800, 2600}, 
                .blend_mix_start = 0,
                .blend_mix_end = 2800,
                .noise_blend_band = {1500, 2800},
                .blend_noise_power_thd = {0.3, 0.1},
                .blend_snr_thd = {5, 0.5},
                    
                .wind_comp_num = 3,
                .wind_comp_freq = {750, 2000, 3000},
                .wind_comp_gaindB = {6, 4, 8},   //for wind

                .wdrc_enable =      1,
                .wdrc_CT            = -8.f,
                .wdrc_CS            = 3.f,        //same as speech_tx_compexp comp_ratio
                .pre_gain =         16,//24//18//25
                .post_gain =        24,//12
                .eq_enable     = 1,
                .eq = {
                    .bypass     = 0,
                    .gain       = -5.f,
                    .num        = 5,
                    .params = {
                        {IIR_BIQUARD_HPF, {{200, -3, 1.f}}},
                        {IIR_BIQUARD_PEAKINGEQ, {{1800, 3, 0.8f}}},
                        {IIR_BIQUARD_PEAKINGEQ, {{2800, -3, 1.5f}}},
                        {IIR_BIQUARD_PEAKINGEQ, {{4000, 4, 0.7f}}},
                        {IIR_BIQUARD_PEAKINGEQ, {{5500, 5, 1.5f}}},
                    },
                },
                },//anc middle
                    {
                    .bypass =          0,
                    .wnr_enable =      1,
                    .mode_flag =       3,           //normal
                    .wind_AI_thd =     0.8f,//probability(0<a<1)

                    .outer_echo_af_enable =     0,
                    .echo_supp_enable = 1,
                    .ref_delay =        0,
                    .outer_echo_band_start =    1500,
                    .outer_echo_band_end =      3800,
                    .fb_echo_band_start =       100,
                    .fb_echo_band_end =         2000,

                    .min_frequency      = 100.f,
                    .max_frequency      = 550.f,
                    .fb_energy_diff_min = 0.0002,
                    .fb_energy_diff_max = 0.03,
                    .Pb_energy_db       = -60,
                    .Pb_high_energy_db  = -45,
                    .update_snr         = -35,

                    .post_supp_enable=  1,
                    .pf_denoise_db =    -10,         //ns7_pf for outer
                    .inner_denoise_db = -5,       //ns3 for inner

                    .blend_en =         1,
                    .wind_blend_band =         {1800, 2600}, 
                    .blend_mix_start = 0,
                    .blend_mix_end = 2800,
                    .noise_blend_band = {1500, 2800},
                    .blend_noise_power_thd = {0.3, 0.1},
                    .blend_snr_thd = {5, 0.5},

                    .wind_comp_num =         3,
                    .wind_comp_freq =        {750, 2000, 3000},
                    .wind_comp_gaindB =      {8, 6, 12},   //for wind

                    .wdrc_enable =      1,
                    .wdrc_CT            = -8.f,
                    .wdrc_CS            = 3.f,        //same as speech_tx_compexp comp_ratio
                    .pre_gain =         16,//24//18//25
                    .post_gain =        24,//12
                    .eq_enable     = 1,
                    .eq = {
                        .bypass     = 0,
                        .gain       = -5.f,
                        .num        = 5,
                        .params = {
                            {IIR_BIQUARD_HPF, {{200, -3, 1.f}}},
                            {IIR_BIQUARD_PEAKINGEQ, {{1800, 3, 0.8f}}},
                            {IIR_BIQUARD_PEAKINGEQ, {{2800, -3, 1.5f}}},
                            {IIR_BIQUARD_PEAKINGEQ, {{4000, 4, 0.7f}}},
                            {IIR_BIQUARD_PEAKINGEQ, {{5500, 5, 1.5f}}},
                        },
                    },
                    },//anc deep
                        {
                        .bypass =          0,
                        .wnr_enable =      1,
                        .mode_flag =       4,           //normal
                        .wind_AI_thd =     0.8f,//probability(0<a<1)

                        .outer_echo_af_enable =     0,
                        .echo_supp_enable = 1,
                        .ref_delay =        0,
                        .outer_echo_band_start =    1500,
                        .outer_echo_band_end =      3800,
                        .fb_echo_band_start =       100,
                        .fb_echo_band_end =         2000,

                        .min_frequency      = 100.f,
                        .max_frequency      = 550.f,
                        .fb_energy_diff_min = 0.005,
                        .fb_energy_diff_max = 0.04,
                        .Pb_energy_db       = -60,
                        .Pb_high_energy_db  = -45,
                        .update_snr         = -35,

                        .post_supp_enable=  1,
                        .pf_denoise_db =    -10,         //ns7_pf for outer
                        .inner_denoise_db = -5,       //ns3 for inner

                        .blend_en =         1,
                        .wind_blend_band =         {1800, 2600},    
                        .blend_mix_start = 0,
                        .blend_mix_end = 2800,
                        .noise_blend_band = {1500, 2800},
                        .blend_noise_power_thd = {0.3, 0.1},
                        .blend_snr_thd = {5, 0.5},

                        .wind_comp_num =         3,
                        .wind_comp_freq =        {750, 2000, 3000},
                        .wind_comp_gaindB =      {9, 3, 6},   //for wind

                        .wdrc_enable =      1,
                        .wdrc_CT            = -8.f,
                        .wdrc_CS            = 3.f,        //same as speech_tx_compexp comp_ratio
                        .pre_gain =         16,//24//18//25
                        .post_gain =        24,//12
                        .eq_enable     = 1,
                        .eq = {
                            .bypass     = 0,
                            .gain       = -5.f,
                            .num        = 5,
                            .params = {
                                {IIR_BIQUARD_HPF, {{200, -3, 1.f}}},
                                {IIR_BIQUARD_PEAKINGEQ, {{1800, 3, 0.8f}}},
                                {IIR_BIQUARD_PEAKINGEQ, {{2800, -3, 1.5f}}},
                                {IIR_BIQUARD_PEAKINGEQ, {{4000, 4, 0.7f}}},
                                {IIR_BIQUARD_PEAKINGEQ, {{5500, 5, 1.5f}}},
                            },
                        },
                        },//tt
                            {
                            .bypass =          0,
                            .wnr_enable =      1,
                            .mode_flag =       5,           //normal
                            .wind_AI_thd =     0.8f,//probability(0<a<1)

                            .outer_echo_af_enable =     0,
                            .echo_supp_enable = 1,
                            .ref_delay =        0,
                            .outer_echo_band_start =    1500,
                            .outer_echo_band_end =      3800,
                            .fb_echo_band_start =       100,
                            .fb_echo_band_end =         2000,

                            .min_frequency      = 100.f,
                            .max_frequency      = 550.f,
                            .fb_energy_diff_min = 0.015,
                            .fb_energy_diff_max = 0.07,
                            .Pb_energy_db       = -60,
                            .Pb_high_energy_db  = -45,
                            .update_snr         = -35,

                            .post_supp_enable=  1,
                            .pf_denoise_db =    -10,         //ns7_pf for outer
                            .inner_denoise_db = -5,       //ns3 for inner

                            .blend_en =         1,
                            .wind_blend_band =   {1800, 2600},  
                            .blend_mix_start = 0,
                            .blend_mix_end = 2800,
                            .noise_blend_band = {1500, 2800},
                            .blend_noise_power_thd = {0.3, 0.1},
                            .blend_snr_thd = {5, 0.5},

                            .wind_comp_num =         3,
                            .wind_comp_freq =        {750, 1500, 3000},
                            .wind_comp_gaindB =      {6, 2, 6},   //for wind

                            .wdrc_enable =      1,
                            .wdrc_CT            = -8.f,
                            .wdrc_CS            = 3.f,        //same as speech_tx_compexp comp_ratio
                            .pre_gain =         16,//24//18//25
                            .post_gain =        24,//12
                            .eq_enable     = 1,
                            .eq = {
                                .bypass     = 0,
                                .gain       = -5.f,
                                .num        = 5,
                                .params = {
                                    {IIR_BIQUARD_HPF, {{200, -3, 1.f}}},
                                    {IIR_BIQUARD_PEAKINGEQ, {{1800, 3, 0.8f}}},
                                    {IIR_BIQUARD_PEAKINGEQ, {{2800, -3, 1.5f}}},
                                    {IIR_BIQUARD_PEAKINGEQ, {{4000, 4, 0.7f}}},
                                    {IIR_BIQUARD_PEAKINGEQ, {{5500, 5, 1.5f}}},
                                },
                            },
                            },//enhance 
    },
#endif


#if defined(SPEECH_TX_2MIC_NS7)
/****************************************************************************************************
* Describtion:
*     High Performance 2 MICs BF Noise Suppression
*
* Parameters:
*     bypass(0/1): bypass enable or disable.
*     wnr_enable(0/1): bypass wind enhancment enable or disable.
*     wind_thd(0.1-0.95): wind threshold for wind enhancement function.
*     wnd_pwr_thd(1:32768): wind pwr threshold for wind enhancement function.
*     wind_gamma(0.1-0.95): wind convergence speed tunning key.
*     state_trans_frame_thd(1:32768): wind state threshold for wind enhancement function.
*     af_enable(0/1): bypass denoise enable or disable.
*     filter_gamma(0.1-0.99): denoise convergence speed tunning key.
*     vad_bin_start1(0-fs/2): denoise tunning para.
*     vad_bin_end1(0-fs/2): denoise tunning para.
*     vad_bin_start2(0-fs/2): denoise tunning para.
*     vad_bin_end2(0-fs/2): denoise tunning para.
*     vad_bin_start3(0-fs/2): denoise tunning para.
*     vad_bin_end3(0-fs/2): denoise tunning para.
*     coef1_thd(0.1-0.999): denoise tunning para.
*     coef2_thd(0.1-0.999): denoise tunning para.
*     coef3_thd(0.1-32768): denoise tunning para.
*     calib_enable(0/1): bypass calibration enable or disable.
*     calib_delay(0-512): delay para for calibration.
*     filter(float point): filter coef for calibration.
*     filter_len(16-256):filter length for calibration.
*     low_ram_enable(0/1): enable low ram mode to reduce RAM size & reduce MIPS
*     low_mips_enable(0/1): enable low mips mode to reduce MIPS
*     echo_supp_enable(0/1): enable echo suppression function
*     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
*     post_supp_enable(0/1): enable post denoise function
*     denoise_db(0--50): max denoise dB for post denoise

* Resource consumption:
*-----If low_ram_enable == 0 && low_mips_enable == 0
*     Basic RAM = 40.3K, MIPS = 42M
*     IF set calib_enable = 1. Need more RAM += 4.3K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 10.7K & MIPS += 19M
*     IF set post_supp_enable = 1. Need more RAM += 12K & MIPS += 22M
*     Total: RAM = 70K, MIPS = 91M

*-----If low_ram_enable == 1 && low_mips_enable == 0
*     Basic RAM = 21K, MIPS = 21M
*     IF set calib_enable = 1. Need more RAM += 2.2K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 5.2K & MIPS += 9M
*     IF set post_supp_enable = 1. Need more RAM += 7.5K & MIPS += 12M
*     Total: RAM = 36K, MIPS = 50M

*-----If low_ram_enable == 0 && low_mips_enable == 1
*     Basic RAM = 40K, MIPS = 21M
*     IF set calib_enable = 1. Need more RAM += 4K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 11K & MIPS += 9M
*     IF set post_supp_enable = 1. Need more RAM += 12K & MIPS += 12M
*     Total: RAM = 70K, MIPS = 50M

****************************************************************************************************/
    .tx_2mic_ns7 = {
        .bypass =       0,
        .vad_bin_start1 =   50,
        .vad_bin_end1 =   3230,
        .vad_bin_start2 =   150,
        .vad_bin_end2 =   1000,
        .vad_bin_start3 =   150,
        .vad_bin_end3 =   1500,
        .coef1_thd =    0.94F,
        .coef2_thd =    0.94F,
        .coef3_thd =    30.0F,
        .supp_times =   2,

        .calib_enable=  0,
        .calib_delay=   2,
        .filter=       mic_calib_filter,
        .filter_len=  ARRAY_SIZE(mic_calib_filter),

        .wind_supp_enable   = 1,
        .echo_supp_enable   = 1,
        .post_supp_enable   = 1,
        .wdrc_enable        = 1,

        .pre_gain           = 10,
        .post_gain          = 5,
        .denoise_dB         = 0,
        .dnn_denoise_dB     = -10,
    },
#endif

#if defined(SPEECH_TX_2MIC_PREAF)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     talk_error_threshold(float): error_threshold for talk mic. (level:1e-5 ~ 1e-9)                      (for echo_af_enable)
 *     ff_error_threshold(float): error_threshold for ff mic.  (level:1e-5 ~ 1e-9)                         (for echo_af_enable)
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_preaf = {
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
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     dist: The distance between two mics.
 *     min_frequency(0-fs/2): denoise tunning para.
 *     max_frequency(0-fs/2): denoise tunning para.
 *     energy_threshold(0.1-32768): denoise tunning para.
 *     corr_threshold(0.1-0.999): denoise tunning para.
 *     fb_ratio(0.1-0.999): denoise tunning para.
 *     wind_supp_enable(0/1): bypass wind enhancment enable or disable.
 *     echo_af_enable(0/1): adaptive filter enable or disable. If the echo signal is very large, enable this.
 *     echo_supp_enable(0/1): enable echo suppression function
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 **    gamma(0~1): forgetting factor for psd estimation.
 *     echo_band_start(0~8000): start band for echo detection, unit(Hz)
 *     echo_band_end(echo_band_start~8000): end band for echo detection, unit(Hz)
 *     min_ovrd(1~6): supression factor, min_ovrd becomes larger and echo suppression becomes larger.
 *     post_supp_enable(0/1): enable post denoise function
 *     wdrc_enable(0/1): enable WDRC function.
 *     pre_gain(float): normalized gain(before processing).
 *     post_gain(float): normalized gain(after processing).
 *     denoise_dB(0--20): max denoise dB for post denoise
 * Resource consumption:
 *     base ram: 40k, base mips: 31M, base flash:98k
 *     IF set echo_supp_enable = 1. Need more RAM += 8K & MIPS += 7M
 *     IF set echo_af_enable = 1. Need more RAM += 61K & MIPS += 63M
 *     IF set post_supp_enable = 1. Need more RAM += 60K & MIPS += 52M
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns8 = {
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

#if defined(SPEECH_TX_2MIC_NS10)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}. Default as 0
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns10 = {
        .bypass = 0,
        .dist = 0.07f,
        .ref_delay = 0,
        .wind_supp_enable = 0,
        .echo_supp_enable = 1,
        .clip_enable = 0,
        .post_supp_enable = 1,
        .wdrc_enable = 0,
        .pre_gain = 0,
        .post_gain = 0,
        .denoise_dB = -17,
        .coh_denoise_dB = -10,
        .gamma = 0.8f,
        .wind_gamma = 0.5f,
        .wind_mic_switch_thr = 1.5f,
        .wind_band_num = 2,
        .wind_band_freq = {250, 1000},
    },
#endif
#if defined(SPEECH_TX_2MIC_NS11)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     wind_supp_enable(0/1): bypass wind enhancment enable or disable.
 *     echo_af_enable(0/1): adaptive filter enable or disable. If the echo signal is very large, enable this.
 *     echo_supp_enable(0/1): enable echo suppression function
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 **    gamma(0~1): forgetting factor for psd estimation.
 *     echo_band_start(0~8000): start band for echo detection, unit(Hz)
 *     echo_band_end(echo_band_start~8000): end band for echo detection, unit(Hz)
 *     min_ovrd(1~6): supression factor, min_ovrd becomes larger and echo suppression becomes larger.
 *     post_supp_enable(0/1): enable post denoise function
 *     wdrc_enable(0/1): enable WDRC function.
 *     pre_gain(float): normalized gain(before processing).
 *     post_gain(float): normalized gain(after processing).
 *     denoise_dB(0--20): max denoise dB for post denoise
 * Resource consumption:
 *     base ram: 40k, base mips: 31M, base flash:98k
 *     IF set echo_supp_enable = 1. Need more RAM += 8K & MIPS += 7M
 *     IF set echo_af_enable = 1. Need more RAM += 61K & MIPS += 63M
 *     IF set post_supp_enable = 1. Need more RAM += 60K & MIPS += 52M
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns11 = {
        .bypass             = 0,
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

        .bf_ns_nowind_gain  = 15,
        .bf_ns_wind_gain    = 0,
        .post_gain          = 12,

        .post_supp_enable   = 1,// single_mic AI suppression
        .pcen_ratio         = 0.4,// 0~1, choose 0.25 ~ 0.5 is better
        .denoise_dB         = -7,// be -5~-15db is better

        .wdrc_enable        = 1,
        .wdrc_CT            = -15.f,
        .wdrc_CS            = 4.f,        //same as speech_tx_compexp comp_ratio
        .wdrc_ET            = -100.f,
        .wdrc_ES            = 0.5556f,    //same as speech_tx_compexp expand_ratio

        .eq_enable          = 1,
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

#if defined(SPEECH_TX_3MIC_PREAF)
/****************************************************************************************************
 * Describtion:
 *     3 MICs pre_process
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     talk_error_threshold(float): error_threshold for talk mic. (level:1e-5 ~ 1e-9)                      (for echo_af_enable)
 *     ff_error_threshold(float): error_threshold for ff mic.  (level:1e-5 ~ 1e-9)                         (for echo_af_enable)
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_preaf = {
        {
        .bypass                   = 0,
        .ref_delay                = 0,
        .outer_echo_af_enable     = 0,
        .talk_af_error_threshold = 1.5e-8,
        .ff_af_error_threshold    = 1.5e-8,
        .fb_af_error_threshold    = 1.5e-6,
        .outer_af_filter_len      = 32,
        .fb_af_filter_len         = 64,
        .ff_fb_calib_enable       = 1,
        .fb_filter       = normal_calib_filter,
        .ref_pre_scale            = 2.0,
        },//normal
            {
            .bypass                   = 0,
            .ref_delay                = 0,
            .outer_echo_af_enable     = 0,
            .talk_af_error_threshold = 1.5e-8,
            .ff_af_error_threshold    = 1.5e-8,
            .fb_af_error_threshold    = 1.5e-6,
            .outer_af_filter_len      = 32,
            .fb_af_filter_len         = 64,
            .ff_fb_calib_enable       = 1,
            .fb_filter                = NULL,
            .ref_pre_scale            = 2.0,
            },//ff
                {
                .bypass                   = 0,
                .ref_delay                = 0,
                .outer_echo_af_enable     = 0,
                .talk_af_error_threshold = 1.5e-8,
                .ff_af_error_threshold    = 1.5e-8,
                .fb_af_error_threshold    = 1.5e-6,
                .outer_af_filter_len      = 32,
                .fb_af_filter_len         = 64,
                .ff_fb_calib_enable       = 1,
                .fb_filter        = tt_calib_filter,
                .ref_pre_scale            = 2.0,
                },//tt
                    {
                    .bypass                   = 0,
                    .ref_delay                = 0,
                    .outer_echo_af_enable     = 1,
                    .talk_af_error_threshold = 1.5e-8,
                    .ff_af_error_threshold    = 1.5e-8,
                    .fb_af_error_threshold    = 1.5e-6,
                    .outer_af_filter_len      = 32,
                    .fb_af_filter_len         = 64,
                    .ff_fb_calib_enable       = 0,
                    .fb_filter                = NULL,
                    .ref_pre_scale            = 2.0,
                    },//for ows vpu
    },
#endif

#if defined(SPEECH_TX_3MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns = {
        {
        .bypass = 0,
        .wnr_enable = 1,
        .wind_band_num = 3,
        .wind_band_freq = {250, 2000, 4000},
        .wind_mic_switch_thr = 1.5,

        .dist = 0.021F,
        .mode_flag = 0,           //normal
        .talk_pre_gain = -1,
        .ref_pre_scale = 2.0,
        .bf_bin_start = 150,
        .bf_bin_end = 6000,
        .vad_bin_start = 200,
        .vad_bin_end = 1300,
        .energy_ratio = 1.0F,
        .coef1_thd = 0.8F,
        .energy1_thd = 1.4F,
        .coef2_thd = 0.85F,
        .energy2_thd = 1.6F,
        .vad_speech_prob_thd = 0.10F,
        .Pb_energy_db = -60,
        .update_snr = -15,
        .update_fb_snr = -25,

        .outer_echo_af_enable = 0,
        .echo_supp_enable = 1,
        .ref_delay = 0,
        .outer_echo_band_start = 200,
        .outer_echo_band_end = 3000,
        .high_echo_band_start =    6000,
        .high_echo_band_end =      8000,
        .fb_echo_band_start = 100,
        .fb_echo_band_end = 2800,

        .post_supp_enable = 1,
        .nn_gain_enable   = 1,
        .pf_denoise_db = -10,         //ns9_pf for outer
        .complete_3mic_enable = 1,          //use fb
        .inner_denoise_db = -5,       //ns9 for inner

        .interference_voice_enable = 0,
        .Pb_noise_energy_db = -40,//when noise, do not suppress interference_voice
        .fb_energy_diff_min = 0.06,
        .fb_energy_diff_max = 0.08,

        .blend_en = 1,
        .blend_mix_start = 0,
        .blend_mix_end = 2800,
        .noise_blend_band = {1500, 2800},
        .blend_noise_power_thd = {0.4, 0.2},
        .blend_snr_thd = {15.0, 0.0},

        .comp_num = 4,
        .comp_freq = {500, 1700, 2200, 2800},
        .comp_gaindB = {-12, -6, 0, 5},   //for wind

        .wdrc_enable = 1,
        .bf_ns_nowind_gain  = 6,
        .pre_gain = 20,//20
        .post_gain = 22,//22
        .comp_speech_prob_thd = 0.95,
        .ff_to_talk_spec_eq_enable     = 1,
        .eq = {
            .bypass     = 0,
            .gain       = 0.f,
            .num        = 3,
            .params = {
                {IIR_BIQUARD_HPF, {{100, 0, 0.707f}}},
                { IIR_BIQUARD_HIGHSHELF,{ { 2800, -5, 1.f } } },
                { IIR_BIQUARD_PEAKINGEQ,{ { 3200, -11, 1.f } } },
            },
        },
        },//normal
            {
            .bypass = 0,
            .wnr_enable = 1,
            .wind_band_num = 3,
            .wind_band_freq = {250, 2000, 4000},
            .wind_mic_switch_thr = 1.5,

            .dist = 0.031F,
            .mode_flag = 1,           //normal
            .talk_pre_gain = -2,
            .ref_pre_scale = 6.0,
            .bf_bin_start = 150,
            .bf_bin_end = 3000,
            .vad_bin_start = 200,
            .vad_bin_end = 1300,
            .energy_ratio = 0.4F,
            .coef1_thd = 0.8F,
            .energy1_thd = 1.4F,
            .coef2_thd = 0.85F,
            .energy2_thd = 1.6F,
            .vad_speech_prob_thd = 0.08F,
            .Pb_energy_db = -60,
            .update_snr = -15,
            .update_fb_snr = -25,

            .outer_echo_af_enable = 0,
            .echo_supp_enable = 1,
            .ref_delay = 0,
            .outer_echo_band_start = 200,
            .outer_echo_band_end = 2000,
            .high_echo_band_start =    6000,
            .high_echo_band_end =      8000,
            .fb_echo_band_start = 100,
            .fb_echo_band_end = 2800,

            .post_supp_enable = 1,
            .nn_gain_enable   = 1,
            .pf_denoise_db = -10,         //ns7_pf for outer
            .complete_3mic_enable = 1,          //use fb
            .inner_denoise_db = -5,       //ns3 for inner

            .interference_voice_enable = 0,
            .Pb_noise_energy_db = -40,//when noise, do not suppress interference_voice
            .fb_energy_diff_min = 0.04,
            .fb_energy_diff_max = 0.06,

            .blend_en = 1,
            .blend_mix_start = 0,
            .blend_mix_end = 2800,
            .noise_blend_band = {1500, 2800},
            .blend_noise_power_thd = {0.4, 0.2},
            .blend_snr_thd = {15.0, 0.0},

            .comp_num = 3,
            .comp_freq = {1800, 2200, 2800},
            .comp_gaindB = {0, 5, 8},   //for wind

            .wdrc_enable = 1,
            .bf_ns_nowind_gain  = 6,
            .pre_gain = 10,
            .post_gain = 12,
            .comp_speech_prob_thd = 0.95,
            .ff_to_talk_spec_eq_enable     = 1,
            .eq = {
                .bypass     = 0,
                .gain       = 0.f,
                .num = 3,
                .params = {
                    { IIR_BIQUARD_HPF,{ { 100, 0, 0.707f } } },
                    { IIR_BIQUARD_HIGHSHELF,{ { 2800, -5, 1.f } } },
                    { IIR_BIQUARD_PEAKINGEQ,{ { 3200, -11, 1.f } } },
                },
            },
            },//anc
                {
                .bypass = 0,
                .wnr_enable = 1,
                .wind_band_num = 3,
                .wind_band_freq = {250, 2000, 4000},
                .wind_mic_switch_thr = 1.5,

                .dist = 0.031F,
                .mode_flag = 2,           //normal
                .talk_pre_gain = -2,
                .ref_pre_scale = 6.0,
                .bf_bin_start = 150,
                .bf_bin_end = 3000,
                .vad_bin_start = 200,
                .vad_bin_end = 1300,
                .energy_ratio = 0.4F,
                .coef1_thd = 0.8F,
                .energy1_thd = 1.4F,
                .coef2_thd = 0.85F,
                .energy2_thd = 1.6F,
                .vad_speech_prob_thd = 0.12F,
                .Pb_energy_db = -60,
                .update_snr = -15,
                .update_fb_snr = -25,

                .outer_echo_af_enable = 0,
                .echo_supp_enable = 1,
                .ref_delay = 0,
                .outer_echo_band_start = 200,
                .outer_echo_band_end = 2000,
                .high_echo_band_start =    6000,
                .high_echo_band_end =      8000,
                .fb_echo_band_start = 100,
                .fb_echo_band_end = 2800,

                .post_supp_enable = 1,
                .nn_gain_enable   = 1,
                .pf_denoise_db = -10,         //ns7_pf for outer
                .complete_3mic_enable = 1,          //use fb
                .inner_denoise_db = -5,       //ns3 for inner

                .interference_voice_enable = 0,
                .Pb_noise_energy_db = -40,//when noise, do not suppress interference_voice
                .fb_energy_diff_min = 0.08,
                .fb_energy_diff_max = 0.1,

                .blend_en = 1,
                .blend_mix_start = 0,
                .blend_mix_end = 2800,
                .noise_blend_band = {1500, 2800},
                .blend_noise_power_thd = {0.4, 0.2},
                .blend_snr_thd = {15.0, 0.0},

                .comp_num = 5,
                .comp_freq = {250, 500, 1300, 1800, 2800},
                .comp_gaindB = {-5, 0, -5, 0, 6},   //for wind

                .wdrc_enable = 1,
                .bf_ns_nowind_gain  = 6,
                .pre_gain = 10,
                .post_gain = 12,
                .comp_speech_prob_thd = 0.95,
                .ff_to_talk_spec_eq_enable     = 1,
                .eq = {
                    .bypass     = 0,
                    .gain       = 0.f,
                    .num = 3,
                    .params = {
                        { IIR_BIQUARD_HPF,{ { 100, 0, 0.707f } } },
                        { IIR_BIQUARD_HIGHSHELF,{ { 2800, -5, 1.f } } },
                        { IIR_BIQUARD_PEAKINGEQ,{ { 3200, -11, 1.f } } },
                    },
                },//tt
                },
    },
#endif

#if defined(SPEECH_TX_3MIC_NS2)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression2
 * Parameters:

 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns2 = {
        .bypass      = 0,
        .wnr_enable  = 1,
        .wind_band_num      = 2,
        .wind_band_freq     = {250, 1000},
        .wind_mic_switch_thr = 1.5,

        .vpu_bin_start =   150,
        .vpu_bin_end =     1000,
        .vad_speech_prob_thd =      0.05F,
        .update_snr         = -45,

        .outer_echo_af_enable =     1,
        .echo_supp_enable = 1,
        .ref_delay =        0,
        .outer_echo_band_start =    1000,
        .outer_echo_band_end =      6000,
        .vpu_echo_band_start =       100,
        .vpu_echo_band_end =         1000,

        .post_supp_enable =  1,
        .pf_denoise_db =    -12,         //ns9_pf for outer

        .inner_denoise_db     = -30,       //ns3 for inner
        .vpu_energy_diff_min  = 0.02,
        .vpu_energy_diff_max  = 0.04,

        .blend_en =         1,
        .blend_mix_start =  0,
        .blend_mix_end =    1000,
        .noise_blend_band =     1000,
        .blend_noise_power_thd =    5,
        .blend_snr_thd =    15,

        .spec_eq_enable     = 1,
        .eq = {
            .bypass     = 0,
            .gain       = 0.f,
            .num        = 3,
            .params = {
                {IIR_BIQUARD_HPF, {{100, 0, 0.707f}}},
                {IIR_BIQUARD_HIGHSHELF, {{450, 18, 0.707f}}},
                {IIR_BIQUARD_PEAKINGEQ, {{100, -10, 1.5f}}},
            },
        },

        .wdrc_enable =      1,
        .wdrc_CT             = -22.f,
        .wdrc_CS             = 3.f,        //same as speech_tx_compexp comp_ratio
        .bf_ns_nowind_gain  = 25,
        .bf_ns_wind_gain    = 10,
        .pre_gain =         20,//6
        .ref_pre_scale =     1,
        .post_gain =        12,//10
        .comp_speech_prob_thd =     0.95,
        },
#endif

#if defined(SPEECH_TX_3MIC_NS5)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}.
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns5 = {
        .bypass = 0,
        .dist = 0.15f,
        .alpha_psd = 0.94,
        .min_frequency = 0.f,
        .max_frequency = 400.f,
        .min_frequency1 = 0.f,
        .max_frequency1 = 8000.f,
        .min_frequency2 = 300.f,
        .max_frequency2 = 3000.f,
        .energy_threshold = 0.25f,//0.25
        .corr_threshold = 0.6f,
        .energy_threshold1 = 0.31,//0.381f,0.5 0.39
        .corr_threshold1 = 0.85f,//0.8450.77 0.76
        .feat_min = 0.03f,
        .feat_max = 0.06f,
        .denoise_db = -25.f,
        .echo_supp_enable = 1,
        .ref_delay = 42,
        .post_supp_enable = 1,
        .noise_supp = -15.f,
        .wdrc_enable = 1,
        .wdrc_CT = -2.f,
        .wdrc_CS = 2.f,        //same as speech_tx_compexp comp_ratio
        .wdrc_ET = -75.f,
        .wdrc_ES = 0.01f,    //same as speech_tx_compexp expand_ratio
        .spec_eq_enable = 1,
        .pre_gain = 0.f,
        .post_gain = 10.f,
    },
#endif

#if defined(SPEECH_TX_4MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     4 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}. Default as 0
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_4mic_ns = {
        .bypass               = 0,
        .dist                 = 0.054f,
        .dist_lr              = 0.18f,
        .min_frequency        = 200.f,
        .max_frequency        = 1600.f,
        .fb_ratio             = 1.2f,
        .energy_threshold     = 1.7f,
        .corr_threshold       = 0.75f,
        .feat_max             = 0.5f,
        .wiener_denoise_db    = -5,
        .doa_pro_threshold    = 4.f,
        .wind_supp_enable     = 1,
        .echo_supp_enable     = 1,
        .post_supp_enable     = 1,
        .wdrc_enable          = 1,
        .talk_pre_gain        = -2,
        .pre_gain             = 6,
        .post_gain            = 8,
        .pf_denoise_dB        = -10,
    },
#endif

#if defined(SPEECH_TX_NS2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     denoise_dB(-30~0): noise suppression, unit(dB). 
 *         e.g. -15: Can reduce 15dB of stationary noise.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     This is a 'float' version for SPEECH_TX_NS2. 
 *     It needs more MIPS and RAM, but can redece quantization noise.
****************************************************************************************************/
    .tx_ns2float = {
        .bypass     = 0,
        .denoise_dB = -15,
        .banks      = 64,
    },
#endif

#if defined(SPEECH_TX_NS3)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     mode: None
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_ns3 = {
        .bypass = 0,
        .denoise_dB = -18,
    },
#endif

#if defined(SPEECH_TX_NS4)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     COST:    FFT=512:  RAM = 22.3k, MIPS = 24M;
                FFT=256:  RAM = 11.3K, MIPS = 24M;(Need to open MACRO BT_SCO_LOW_RAM in bt_sco_chain.c)
 * Note:
****************************************************************************************************/
    .tx_ns4 = {
        .bypass     = 0,
        .denoise_dB = -18,
    },
#endif

#if defined(SPEECH_TX_COMPEXP)
/****************************************************************************************************
 * Describtion:
 *     Compressor and expander
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     ...
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_compexp = {
        .bypass             = 0,
        .type               = 0,
        .comp_threshold     = -25.f,
        .comp_ratio         = 3.f,
        .expand_threshold   = -60.f,
        .expand_ratio       = 0.333f,
        .attack_time        = 0.008f,
        .release_time       = 0.06f,
        .makeup_gain        = 15,
        .delay              = 128,
        .tav                = 0.2f,
    },
#endif

#if defined(SPEECH_TX_AGC)
/****************************************************************************************************
 * Describtion:
 *     Automatic Gain Control
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     target_level(>0): signal can not exceed (-1 * target_level)dB.
 *     compression_gain(>0): excepted gain.
 *     limiter_enable(0/1): 0: target_level does not take effect; 1: target_level takes effect.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 3M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_agc = {
        .bypass             = 0,
        .target_level       = 3,
        .compression_gain   = 6,
        .limiter_enable     = 1,
    },
#endif

#if defined(SPEECH_TX_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     gain(float): normalized gain. It is usually less than or equal to 0
 *     num(0~6): the number of EQs
 *     params: {type, frequency, gain, q}. It supports a lot of types, please refer to iirfilt.h file
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 0.5M/section;
 * Note:
 *     None
****************************************************************************************************/
    .tx_eq = {
        .bypass     = 0,
        .gain       = 0.f,
        .num        = 1,
        .params = {
			{IIR_BIQUARD_HIGHSHELF, {{4000, 0, 0.707}}},
			//{IIR_BIQUARD_PEAKINGEQ, {{3100, 8, 5}}},
        },
    },
#endif

#if defined(SPEECH_RX_NS2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS2FLOAT
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns2float = {
        .bypass     = 0,
        .denoise_dB = -15,
        .banks      = 64,
        .wdrc_enable = 1,
        .expander_threshold = -70,
        .expander_ratio = 0.7,
    },
#endif

#if defined(SPEECH_RX_NS3)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS3
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns3 = {
        .bypass = 0,
        .mode   = NS3_SUPPRESSION_HIGH,
    },
#endif

#if defined(SPEECH_RX_COMPEXP)
/****************************************************************************************************
 * Describtion:
 *     Compressor and expander
 * Parameters:
 *     Refer to SPEECH_TX_COMPEXP
 * Note:
 *     None
****************************************************************************************************/
    .rx_compexp = {
        .bypass = 0,
        .num = 2,
        .xover_freq = {5000},
        .order = 4,
        .params = {
            {
                .bypass             = 0,
                .type               = 0,
                .comp_threshold     = -10.f,
                .comp_ratio         = 2.f,
                .expand_threshold   = -60.f,
                .expand_ratio       = 0.5556f,
                .attack_time        = 0.001f,
                .release_time       = 0.006f,
                .makeup_gain        = 0,
                .delay              = 128,
                .tav                = 0.2f,
            },
            {
                .bypass             = 0,
                .type               = 0,
                .comp_threshold     = -10.f,
                .comp_ratio         = 2.f,
                .expand_threshold   = -60.f,
                .expand_ratio       = 0.5556f,
                .attack_time        = 0.001f,
                .release_time       = 0.006f,
                .makeup_gain        = 0,
                .delay              = 128,
                .tav                = 0.2f,
            }
        }
    },
#endif

#if defined(SPEECH_RX_AGC)
/****************************************************************************************************
 * Describtion:
 *      Automatic Gain Control
 * Parameters:
 *     Refer to SPEECH_TX_AGC
 * Note:
 *     None
****************************************************************************************************/
    .rx_agc = {
        .bypass             = 0,
        .target_level       = 3,
        .compression_gain   = 6,
        .limiter_enable     = 1,
    },
#endif

#if defined(SPEECH_RX_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_HW_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_hw_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_DAC_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_dac_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

};

#if defined(MEMMAP_CMD_01)
const SpeechConfig WEAK speech_cvsd_cfg_default = {

#if defined(SPEECH_TX_DC_FILTER)
    .tx_dc_filter = {
        .bypass                 = 0,
        .gain                   = 0,
    },
#endif

#if defined(SPEECH_TX_AEC)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay(>0): delay samples from mic to speak, unit(sample).
 *     leak_estimate(0~32767): echo supression value. This is a fixed mode. It has relatively large
 *         echo supression and large damage to speech signal.
 *     leak_estimate_shift(0~8): echo supression value. if leak_estimate == 0, then leak_estimate_shift
 *         can take effect. This is a adaptive mode. It has relatively small echo supression and also 
 *         small damage to speech signal.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 40M;
 * Note:
 *     If possible, use SPEECH_TX_AEC2FLOAT
****************************************************************************************************/
    .tx_aec = {
        .bypass                 = 0,
        .delay                  = 60,
        .leak_estimate          = 16383,
        .leak_estimate_shift    = 4,
    },
#endif

#if defined(SPEECH_TX_AEC2)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     .
 *     .
 *     .
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, enNlpEnable = 1, 39M;
 * Note:
 *     If possible, use SPEECH_TX_AEC2FLOAT
****************************************************************************************************/
    .tx_aec2 = {
        .bypass                 = 0,
        .enEAecEnable           = 1,
        .enHpfEnable            = 1,
        .enAfEnable             = 0,
        .enNsEnable             = 0,
        .enNlpEnable            = 1,
        .enCngEnable            = 0,
        .shwDelayLength         = 0,
        .shwNlpBandSortIdx      = 0.75f,
        .shwNlpBandSortIdxLow   = 0.5f,
        .shwNlpTargetSupp       = 3.0f,
        .shwNlpMinOvrd          = 1.0f,
    },
#endif

#if defined(SPEECH_TX_AEC2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     hpf_enabled(0/1): high pass filter enable or disable. Used to remove DC for Near and Ref signals.
 *     af_enabled(0/1): adaptive filter enable or disable. If the echo signal is very large, enable this
 *     adprop_enabled(0/1): update the filter coefficient according to the blocks enable or disable. If the number of blocks is bigger than 1, enable this.
 *     varistep_enabled(0/1): variable step size enable or disable. When dealing with the double-talk situation, enable this.
 *     nlp_enabled(0/1): non-linear process enable or disable. Enable this by default.
 *     clip_enabled(0/1): residual echo suppression enable or disable.
 *     stsupp_enabled(0/1): single-talk suppression enable or disable.
 *     hfsupp_enabled(0/1): high_frequency echo suppression enable or disable.
 *     constrain_enabled(0/1): constrain background noise enable or disable.
 *     ns_enabled(0/1): noise supression enable or disable. Enable this by default.
 *     cng_enabled(0/1):  comfort noise generator enable or disable.
 *     blocks(1~8): the length of adaptive filter = blocks * frame length
 *     delay(>0): delay samples from mic to speak, unit(sample).
 *     gamma(0~1): forgetting factor for psd estimation.
 *     echo_band_start(0~8000): start band for echo detection, unit(Hz)
 *     echo_band_end(echo_band_start~8000): end band for echo detection, unit(Hz)
 *     min_ovrd(1~6): supression factor, min_ovrd becomes larger and echo suppression becomes larger.
 *     target_supp(<0): target echo suppression, unit(dB)
 *     highfre_band_start(0~8000): start band for high_frequency echo suppression, unit(Hz)
 *     highfre_supp(>=0):high_frequency echo suppression, unit(dB) non-negative number!!!
 *     noise_supp(-30~0): noise suppression, unit(dB)
 *     cng_type(0/1): noise type(0: White noise; 1: Pink noise)
 *     cng_level(<0): noise gain, unit(dB)
 *     clip_threshold: compression threshold
 *     banks:Parameters for NS, bigger then better but cost more.
 * Resource consumption:
 *     RAM:     42K
 *     FLASH:   None
 *     MIPS:    30M(one block);62M(six blocks)    fs = 16kHz;
 * Note:
 *     This is the recommended AEC
****************************************************************************************************/
    .tx_aec2float = {
        .bypass         = 0,
        .hpf_enabled    = false,
        .af_enabled     = false,
        .adprop_enabled    = false,
        .varistep_enabled    = false,
        .nlp_enabled    = true,
        .clip_enabled   = false,
        .stsupp_enabled = false,
        .hfsupp_enabled = false,
        .constrain_enabled = false,
#if defined(SPEECH_TX_NS3) || defined(SPEECH_TX_NS4) || defined(SPEECH_TX_NS5) || defined(SPEECH_TX_DTLN) || defined(SPEECH_TX_1MIC_NS)
        .ns_enabled     = false,
#else
        .ns_enabled     = true,
#endif
        .cng_enabled    = false,
        .blocks         = 1,
#if defined(SPEECH_TX_AEC_CODEC_REF)
        .delay          = 70,
#else
        .delay          = 139,
#endif
        .gamma          = 0.9,
        .echo_band_start = 300,
        .echo_band_end  = 1800,
        .min_ovrd       = 2,
        .target_supp    = -40,
        .highfre_band_start = 4000,
        .highfre_supp   = 8.f,
        .noise_supp     = -15,
        .cng_type       = 1,
        .cng_level      = -60,
        .clip_threshold = -20.f,
        .banks          = 64,
        .ref_thd        = 1000,
    },
#endif

#if defined(SPEECH_TX_AEC3)
    .tx_aec3 = {
        .bypass         = 0,
        .filter_size     = 16,
    },
#endif

#if defined(SPEECH_TX_1MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_1mic_ns = {
        .bypass             = 0,
        .wdrc_enable         = 1,
        .pf_denoise_db      = -5,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns = {
        .bypass             = 0,
        .dist               = 0.15,
        .feat_min           = 0.8,
        .feat_max           = 0.85,
        .denoise_db         = -30,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS2)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}.
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 *     skip_freq_range_start(0~8000): skip dualmic process between skip_freq_range_start and skip_freq_range_end
 *     skip_freq_range_end(0~8000): skip dualmic process between skip_freq_range_start and skip_freq_range_end
 *     betalow(-0.1~0.1): suppression factor for frequency below 500Hz, large means more suppression
 *     betamid(-0.2~0.2): suppression factor for frequency between 500Hz and 2700Hz, large means more suppression
 *     betahigh(-0.3~0.3): suppression factor for frequency between 2700Hz and 8000Hz, large means more suppression
 *     vad_threshold(-1~0): threshold for vad, large means detection is more likely to be triggered
 *     vad_threshold(0~0.1): flux for threshold to avoid miss detection
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns2 = {
        .bypass             = 0,
        .delay_taps         = 0.f,  
        .dualmic_enable     = 1,
        .freq_smooth_enable = 1,
        .wnr_enable         = 1, 
        .skip_freq_range_start = 0,
        .skip_freq_range_end = 0,       // TODO: Jay: Audio developer has a bug, int type can not be negative
        .noise_supp         = -40,
        .betalow            = 0.07f, // 500
        .betamid            = -0.1f, // 2700
        .betahigh           = -0.2f, // above 2700
        .vad_threshold      = 0.f,
        .vad_threshold_flux = 0.05f,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS5)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}. Default as 0
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 *     delay_enable(0/1): enable the delay_taps or not. Ideally, never need to enable the delay and
 *          delay_taps will be a useless parameter.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns5 = {
        .bypass             = 0,
        .delay_taps         = 0.0f,
        .freq_smooth_enable = 1,
        .wnr_enable         = 0, 
        .delay_enable       = 0,
    },
#endif


#if defined(SPEECH_TX_2MIC_NS6)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 *     denoise_dB : The minimum gain in the MMSE NS algorithm which is integrated in wind noise.
 * Resource consumption:
 *     RAM:     TBD
 *     FLASE:   TBD
 *     MIPS:    fs = 16kHz, TBD;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns6 = {
        .bypass             = 0,
        .wnr_enable         = 0, 
        .denoise_dB       = -12,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS4)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns4 = {
        .bypass             = 0,
        .blend_en           = 1,
        // .left_gain          = 1.0f,
        // .right_gain         = 1.0f,
        .delay_tapsM        = 0,
        .delay_tapsS        = 0,
        // .delay_tapsC        = 32,
        //////////////////////////{{a0,a1,a2,a3,a4},{b0,b1,b2,b3,b4}}///////////////////////////
        // .coefH[0]           = {1.0, -1.88561808316413, 1.55555555555556, -0.628539361054709, 0.111111111111111},
        // .coefH[1]           = {0.323801506930344, -1.29520602772138, 1.94280904158206, -1.29520602772138, 0.323801506930344},
        // .coefL[0]           = {1.0, -1.88561808316413, 1.55555555555556, -0.628539361054709, 0.111111111111111},
        // .coefL[1]           = {0.00953182640298944, 0.0381273056119578, 0.0571909584179366, 0.0381273056119578, 0.00953182640298944},
        .crossover_freq     = 1000,
        .ff_fb_coeff        = ff_fb_h,
        .ff_fb_coeff_len    = ARRAY_SIZE(ff_fb_h),
    },
#endif

#if defined(SPEECH_TX_2MIC_NS7)
/****************************************************************************************************
* Describtion:
*     High Performance 2 MICs BF Noise Suppression
*
* Parameters:
*     bypass(0/1): bypass enable or disable.
*     wnr_enable(0/1): bypass wind enhancment enable or disable.
*     wind_thd(0.1-0.95): wind threshold for wind enhancement function.
*     wnd_pwr_thd(1:32768): wind pwr threshold for wind enhancement function.
*     wind_gamma(0.1-0.95): wind convergence speed tunning key.
*     state_trans_frame_thd(1:32768): wind state threshold for wind enhancement function.
*     af_enable(0/1): bypass denoise enable or disable.
*     filter_gamma(0.1-0.99): denoise convergence speed tunning key.
*     vad_bin_start1(0-fs/2): denoise tunning para.
*     vad_bin_end1(0-fs/2): denoise tunning para.
*     vad_bin_start2(0-fs/2): denoise tunning para.
*     vad_bin_end2(0-fs/2): denoise tunning para.
*     vad_bin_start3(0-fs/2): denoise tunning para.
*     vad_bin_end3(0-fs/2): denoise tunning para.
*     coef1_thd(0.1-0.999): denoise tunning para.
*     coef2_thd(0.1-0.999): denoise tunning para.
*     coef3_thd(0.1-32768): denoise tunning para.
*     calib_enable(0/1): bypass calibration enable or disable.
*     calib_delay(0-512): delay para for calibration.
*     filter(float point): filter coef for calibration.
*     filter_len(16-256):filter length for calibration.
*     low_ram_enable(0/1): enable low ram mode to reduce RAM size & reduce MIPS
*     low_mips_enable(0/1): enable low mips mode to reduce MIPS
*     echo_supp_enable(0/1): enable echo suppression function
*     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
*     post_supp_enable(0/1): enable post denoise function
*     denoise_db(0--50): max denoise dB for post denoise

* Resource consumption:
*-----If low_ram_enable == 0 && low_mips_enable == 0
*     Basic RAM = 40.3K, MIPS = 42M
*     IF set calib_enable = 1. Need more RAM += 4.3K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 10.7K & MIPS += 19M
*     IF set post_supp_enable = 1. Need more RAM += 12K & MIPS += 22M
*     Total: RAM = 70K, MIPS = 91M

*-----If low_ram_enable == 1 && low_mips_enable == 0
*     Basic RAM = 21K, MIPS = 21M
*     IF set calib_enable = 1. Need more RAM += 2.2K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 5.2K & MIPS += 9M
*     IF set post_supp_enable = 1. Need more RAM += 7.5K & MIPS += 12M
*     Total: RAM = 36K, MIPS = 50M

*-----If low_ram_enable == 0 && low_mips_enable == 1
*     Basic RAM = 40K, MIPS = 21M
*     IF set calib_enable = 1. Need more RAM += 4K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 11K & MIPS += 9M
*     IF set post_supp_enable = 1. Need more RAM += 12K & MIPS += 12M
*     Total: RAM = 70K, MIPS = 50M

****************************************************************************************************/
    .tx_2mic_ns7 = {
        .bypass =       0,
        .wnr_enable =   1,
        .wind_thd =     0.7,
        .wnd_pwr_thd =  1600,
        .wind_gamma =   0.7,
        .state_trans_frame_thd = 60,
        .af_enable =    1,
        .filter_gamma = 0.9,
        .vad_bin_start1 =   50,
        .vad_bin_end1 =   3230,
        .vad_bin_start2 =   300,
        .vad_bin_end2 =   930,
        .vad_bin_start3 =   150,
        .vad_bin_end3 =   1500,
        .coef1_thd =    0.94F,
        .coef2_thd =    0.9F,
        .coef3_thd =    30.0F,
        .supp_times =   2,

        .calib_enable=  1,
        .calib_delay=   2,
        .filter=       mic_calib_filter,
        .filter_len=  ARRAY_SIZE(mic_calib_filter),

        .low_ram_enable=    0,
        .low_mips_enable=    0,

        .echo_supp_enable=  0,
        .ref_delay= 0,

        .post_supp_enable=  0,
        .denoise_db=    -20,
    },
#endif

#if defined(SPEECH_TX_2MIC_PREAF)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     talk_error_threshold(float): error_threshold for talk mic. (level:1e-5 ~ 1e-9)                      (for echo_af_enable)
 *     ff_error_threshold(float): error_threshold for ff mic.  (level:1e-5 ~ 1e-9)                         (for echo_af_enable)
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_preaf = {
        .bypass                  = 0,
        .ref_delay               = 0,
        .talk_error_threshold    = 1.5e-7,
        .ff_error_threshold      = 1.5e-8,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS8)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     dist: The distance between two mics.
 *     min_frequency(0-fs/2): denoise tunning para.
 *     max_frequency(0-fs/2): denoise tunning para.
 *     energy_threshold(0.1-32768): denoise tunning para.
 *     corr_threshold(0.1-0.999): denoise tunning para.
 *     fb_ratio(0.1-0.999): denoise tunning para.
 *     wind_supp_enable(0/1): bypass wind enhancment enable or disable.
 *     echo_af_enable(0/1): adaptive filter enable or disable. If the echo signal is very large, enable this.
 *     echo_supp_enable(0/1): enable echo suppression function
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 **    gamma(0~1): forgetting factor for psd estimation.
 *     echo_band_start(0~8000): start band for echo detection, unit(Hz)
 *     echo_band_end(echo_band_start~8000): end band for echo detection, unit(Hz)
 *     min_ovrd(1~6): supression factor, min_ovrd becomes larger and echo suppression becomes larger.
 *     post_supp_enable(0/1): enable post denoise function
 *     wdrc_enable(0/1): enable WDRC function.
 *     pre_gain(float): normalized gain(before processing).
 *     post_gain(float): normalized gain(after processing).
 *     denoise_dB(0--20): max denoise dB for post denoise
 *     dnn_denoise_dB(0--20): max denoise dB for post denoise
 * Resource consumption:
 *     base ram: 40k, base mips: 31M, base flash:98k
 *     IF set echo_supp_enable = 1. Need more RAM += 8K & MIPS += 7M
 *     IF set echo_af_enable = 1. Need more RAM += 61K & MIPS += 63M
 *     IF set post_supp_enable = 1. Need more RAM += 60K & MIPS += 52M
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns8 = {
        .bypass             = 0,
        .dist               = 0.028f,
        .min_frequency      = 150.f,
        .max_frequency      = 3000.f,
        .energy_threshold   = 1.5f,
        .corr_threshold     = 0.9f,
        .fb_ratio           = 1.0f,
        .wind_supp_enable   = 1,
        .echo_af_enable     = 0,
        .echo_supp_enable   = 1,
        .ref_delay          = 0,
        .gamma              = 0.8f,
        .echo_band_start    = 100,
        .echo_band_end      = 1800,
        .min_ovrd           = 3,

        .wdrc_enable        = 1,
        .wdrc_CT             = -10.f,
        .wdrc_CS             = 2.f,        //same as speech_tx_compexp comp_ratio
        .wdrc_ET             = -100.f,
        .wdrc_ES             = 0.5556f,    //same as speech_tx_compexp expand_ratio

        .talk_pre_gain      = -2,    //Calibrate 2-mic frequency response(reduce the talk mic), usually gain <=0
        .pre_gain           = 0,     //Amplify all microphones with pre gain
        .post_gain          = 14,

        .post_supp_enable   = 1,
        .denoise_dB         = -5,
        .dnn_denoise_dB     = -35,
    },
#endif

#if defined(SPEECH_TX_3MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_tapsM(0~4): MIC L/R delay samples. Refer to SPEECH_TX_2MIC_NS2 delay_taps
 *     delay_tapsS(0~4): MIC L/S delay samples. Refer to SPEECH_TX_2MIC_NS2 delay_taps
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns = {
        {
        .bypass =       0,
        .wnr_enable =   1,

        .dist =         0.025F,
        .mode_flag =    0,           //normal
        .talk_pre_gain = -2,
        .vad_bin_start1 =   150,
        .vad_bin_end1 =   2800,
        .vad_bin_start2 =   150,
        .vad_bin_end2 =   1500,
        .coef1_thd =    0.88F,
        .energy_thd =    1.5F,

        .outer_echo_af_enable=  1,
        .outer_echo_af_in_ap=  0,
        .echo_supp_enable=  1,
        .ref_delay= 0,
        .post_supp_enable=  1,
        .post_denoise_db =  0,          //ns3 for outer
        .pf_denoise_db = -15,         //ns7_pf for outer
        .fb_treat_enable =  1,          //use fb
        .inner_denoise_db = -10,       //ns3 for inner

        .fb_filter =  normal_calib_filter,
        .blend_en = 1,
        .blend_mix_start = 1000,
        .blend_mix_end = 4000,
        .comp_num = 4,
        .comp_freq = {500, 1000, 1500, 2000},
        .comp_gaindB = { -5, 0, 0, 6},   //for wind
        .wdrc_enable = 1,
        .pre_gain = 10,
        .post_gain = 8,//25
        .speech_prob_thd = 0.95,
        .app_mcpp_m55_cp_subsys = false,
        },//normal
            {
            .bypass =       0,
            .wnr_enable =   1,

            .dist =         0.025F,
            .mode_flag =    1,
            .talk_pre_gain = -2,
            .vad_bin_start1 =   150,
            .vad_bin_end1 =   2800,
            .vad_bin_start2 =   100,
            .vad_bin_end2 =   1500,
            .coef1_thd =    0.88F,
            .energy_thd =    1.5F,
            
            .outer_echo_af_enable=  1,
            .outer_echo_af_in_ap=  0,
            .echo_supp_enable=  1,
            .ref_delay= 0,
            .post_supp_enable=  1,
            .post_denoise_db = 0,
            .pf_denoise_db = -15,         //ns7_pf for outer
            .fb_treat_enable =  1,          //use fb
            .inner_denoise_db = -10,

            .fb_filter =  anc_calib_filter,
            .blend_en = 1,
            .blend_mix_start = 1000,
            .blend_mix_end = 4000,

            .comp_num = 4,//3
            .comp_freq = {500, 1000, 1500, 2000},
            .comp_gaindB = { -5, 0, 0, 6},   //for wind
            .wdrc_enable = 1,
            .pre_gain = 10,
            .post_gain = 8,//25
            .speech_prob_thd = 0.95,
            .app_mcpp_m55_cp_subsys = false,
            },//anc
                {
                .bypass =       0,
                .wnr_enable =   1,

                .dist =         0.025F,
                .mode_flag =    2,//mode
                .talk_pre_gain = -2,
                .vad_bin_start1 =   150,
                .vad_bin_end1 =   2800,
                .vad_bin_start2 =   150,
                .vad_bin_end2 =   1000,

                .coef1_thd =    0.88F,
                .energy_thd =   1.5F,
                
                .outer_echo_af_enable=  1,  
                .outer_echo_af_in_ap=  0,             
                .echo_supp_enable=  1,
                .ref_delay= 0,
                .post_supp_enable=  1,//1
                .post_denoise_db = 0,
                .pf_denoise_db = -15,         //ns7_pf for outer
                .fb_treat_enable =  1,          //use fb
                .inner_denoise_db = -10,

                .fb_filter =  tt_calib_filter,
                .blend_en = 1,
                .blend_mix_start = 1000,
                .blend_mix_end = 4000,
                .comp_num = 0,//3
                .comp_freq = {500, 1000, 1500, 2000},
                .comp_gaindB = { -5, 0, 6, 12},   //for wind
                .wdrc_enable = 1,//1
                .pre_gain = 10,
                .post_gain = 8,//25
                .speech_prob_thd = 0.95,
                .app_mcpp_m55_cp_subsys = false,
                },//ff
    },
#endif

#if defined(SPEECH_TX_3MIC_NS2)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression2
 * Parameters:

 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns2 = {
		.bypass      = 0,
		.wnr_enable  = 1,
		.denoise_dB  = -6,
		.delay_taps  = 0.6,
		.freq_smooth_enable = 1,
		.crossover_freq = 1000,
	},
#endif

#if defined(SPEECH_TX_3MIC_NS3)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}.
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns3 = {
        .bypass             = 0,
        .endfire_enable     = 1,
        .broadside_enable   = 1,
        .delay_taps         = 0.7f,  
        .freq_smooth_enable = 1,
        .wnr_enable         = 0, 
    },
#endif

#if defined(SPEECH_TX_3MIC_NS4)
/****************************************************************************************************


****************************************************************************************************/
    .tx_3mic_ns4 = {
        .bypass = 0,
        .wnr_enable = 1,
        .wind_thd = 0.6,
        .wnd_pwr_thd = 1600,
        .wind_gamma = 0.7,

        .state_trans_frame_thd = 60,
        .af_enable = 1,
        .filter_gamma = 0.9,
        .vad_bin_start1= 50,
        .vad_bin_start1= 6230,
        .vad_bin_start2= 300,
        .vad_bin_start2= 930,
        .vad_bin_start3= 290,
        .vad_bin_start3= 2100,
        .coef1_thd= 0.94F,
        .coef2_thd= 0.9F,
        .coef3_thd= 30.0F,

        .calib_enable=  1,
        .calib_delay=   2,
        .filter=        mic_calib_filter1,
        .filter_len=    ARRAY_SIZE(mic_calib_filter1),
        .filter2=       mic_calib_filter2,
        .filter2_len=   ARRAY_SIZE(mic_calib_filter2),

        .low_ram_enable=  0,
        .low_mips_enable= 0,

        .echo_supp_enable=  0,
        .ref_delay= 0,  //no use so far

        .post_supp_enable=  1,
        .denoise_db=    -20,

        .mix_band_index= 64,
        .mix_band_ratio= 0.5,
    },
#endif

#if defined(SPEECH_TX_4MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     4 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}. Default as 0
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_4mic_ns = {
        .bypass               = 0,
        .dist                 = 0.028f,
        .min_frequency        = 150.f,
        .max_frequency        = 3000.f,
        .energy_threshold     = 1.5f,
        .corr_threshold       = 0.9f,
        .phi_min              = 0.15f,
        .phi_max              = 0.85f,
        .delay_min            = 0.0002f,   //200us
        .dalay_max            = 0.0004f,   //0.0006//400us
        .binaural_denoise_db  = -30,
        .wind_supp_enable     = 0,
        .echo_supp_enable     = 0,
        .post_supp_enable     = 0,
        .wdrc_enable          = 0,
        .talk_pre_gain        = -2,
        .pre_gain             = 0,
        .post_gain            = 0,
        .denoise_dB           = -15,
    },
#endif

#if defined(SPEECH_TX_FB_AEC)
    .tx_fb_aec = {
        .bypass         = 0,
        .nfft_len       = 128;
        .af_enabled     = true,
        .nlp_enabled    = true,
        .blocks         = 1,
        .delay          = 70,
        .gamma          = 0.9,
        .echo_band_start = 300,
        .echo_band_end  = 1800,
        .min_ovrd       = 2,
        .target_supp    = -40,
    },
#endif
#if defined(SPEECH_TX_NS)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 30M;
 * Note:
 *     If possible, use SPEECH_TX_NS2 or SPEECH_TX_NS2FLOAT
****************************************************************************************************/
    .tx_ns = {
        .bypass     = 0,
        .denoise_dB = -12,
    },
#endif

#if defined(SPEECH_TX_NS2)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     denoise_dB(-30~0): noise suppression, unit(dB). 
 *         e.g. -15: Can reduce 15dB of stationary noise.
 * Resource consumption:
 *     RAM:     fs = 16k:   RAM = 8k; 
 *              fs = 8k:    RAM = 4k;
 *              RAM = frame_size * 30
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 16M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_ns2 = {
        .bypass     = 0,
        .denoise_dB = -15,
    },
#endif

#if defined(SPEECH_TX_NS2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     denoise_dB(-30~0): noise suppression, unit(dB). 
 *         e.g. -15: Can reduce 15dB of stationary noise.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     This is a 'float' version for SPEECH_TX_NS2. 
 *     It needs more MIPS and RAM, but can redece quantization noise.
****************************************************************************************************/
    .tx_ns2float = {
        .bypass     = 0,
        .denoise_dB = -15,
        .banks      = 64,
#if defined(DTLN_37K)
        .denoise_dB = -20,
        .banks      = 128,
#endif
    },
#endif

#if defined(SPEECH_TX_NS3)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     mode: None
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_ns3 = {
        .bypass = 0,
        .denoise_dB = -18,
    },
#endif

#if defined(SPEECH_TX_NS4)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     COST:    FFT=512:  RAM = 22.3k, MIPS = 24M;
                FFT=256:  RAM = 11.3K, MIPS = 24M;(Need to open MACRO BT_SCO_LOW_RAM in bt_sco_chain.c)
 * Note:
****************************************************************************************************/
    .tx_ns4 = {
        .bypass     = 0,
        .denoise_dB = -18,
    },
#endif

#if defined(SPEECH_TX_NS5)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:

 * Note:
****************************************************************************************************/
    .tx_ns5 = {
        .bypass     = 0,
        .denoise_dB = -30,
    },
#endif

#if defined(SPEECH_TX_NS7)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:

 * Note:
****************************************************************************************************/
    .tx_ns7 = {
        .bypass     = 0,
        .denoise_dB = -10,
		.echo_supp_enable = 0,
    	.ref_delay = 0,
   	 	.gamma =  0.9,
    	.echo_band_start = 150,
    	.echo_band_end = 1800,
    	.min_ovrd = 2,
    	.target_supp = -40,
    },
#endif

#if defined(SPEECH_TX_NS8)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:

 * Note:
****************************************************************************************************/
    .tx_ns8 = {
        .bypass     = 0,
        .denoise_dB = -10,
        .ref_delay = 148,
        .gamma = 0.9,
        .echo_band_start = 300,
        .echo_band_end = 7000,
        .min_ovrd = 2,
        .target_supp = -50,
        .ga_thr = 0.7,
        .en_thr = 100,
        .postfilter_enable = 1,
        .pf_enable = 1,
        .dnn_denoise_dB = -25,
    },
#endif

#if defined(SPEECH_TX_WNR)
/****************************************************************************************************
 * Describtion:
 *     Wind Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     lpf_cutoff: lowpass filter for wind noise detection
 *     hpf_cutoff: highpass filter for wind noise suppression
 *     power_ratio_thr: ratio of the power spectrum of the lower frequencies over the total power
                        spectrum for all frequencies
 *     power_thr: normalized power of the low frequencies
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_wnr = {
        .bypass = 0,
        .lpf_cutoff   = 1000,
        .hpf_cutoff = 400,
        .power_ratio_thr = 0.9f,
        .power_thr = 1.f,
    },
#endif

#if defined(SPEECH_TX_NOISE_GATE)
/****************************************************************************************************
 * Describtion:
 *     Noise Gate
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     data_threshold(0~32767): distinguish between noise and speech, unit(sample).
 *     data_shift(1~3): 1: -6dB; 2: -12dB; 3: -18dB
 *     factor_up(float): attack time, unit(s)
 *     factor_down(float): release time, unit(s)
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_noise_gate = {
        .bypass         = 0,
        .data_threshold = 640,
        .data_shift     = 1,
        .factor_up      = 0.001f,
        .factor_down    = 0.5f,
    },
#endif

#if defined(SPEECH_TX_COMPEXP)
/****************************************************************************************************
 * Describtion:
 *     Compressor and expander
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     ...
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_compexp = {
        .bypass             = 0,
        .type               = 0,
        .comp_threshold     = -15.f,
        .comp_ratio         = 2.f,
        .expand_threshold   = -45.f,
        .expand_ratio       = 0.555f,
        .attack_time        = 0.001f,
        .release_time       = 0.006f,
        .makeup_gain        = 6,
        .delay              = 32,
        .tav                = 0.2f,
    },
#endif

#if defined(SPEECH_TX_AGC)
/****************************************************************************************************
 * Describtion:
 *     Automatic Gain Control
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     target_level(>0): signal can not exceed (-1 * target_level)dB.
 *     compression_gain(>0): excepted gain.
 *     limiter_enable(0/1): 0: target_level does not take effect; 1: target_level takes effect.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 3M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_agc = {
        .bypass             = 0,
        .target_level       = 3,
        .compression_gain   = 6,
        .limiter_enable     = 1,
    },
#endif

#if defined(SPEECH_TX_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     gain(float): normalized gain. It is usually less than or equal to 0
 *     num(0~6): the number of EQs
 *     params: {type, frequency, gain, q}. It supports a lot of types, please refer to iirfilt.h file
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 0.5M/section;
 * Note:
 *     None
****************************************************************************************************/
    .tx_eq = {
        .bypass     = 0,
        .gain       = 0.f,
        .num        = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_TX_POST_GAIN)
/****************************************************************************************************
 * Describtion:
 *     Linear Gain
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_post_gain = {
        .bypass     = 0,
        .gain_dB    = 6.0f,
    },
#endif

// #if defined(SPEECH_CS_VAD)
// /****************************************************************************************************
//  * Describtion:
//  *     Voice Activity Detector
//  * Parameters:
//  *     bypass(0/1): bypass enable or disable.
//  * Resource consumption:
//  *     RAM:     None
//  *     FLASE:   None
//  *     MIPS:    fs = 16kHz;
//  * Note:
//  *     None
// ****************************************************************************************************/
//     .tx_vad = {
//         .snrthd     = 5.f,
//         .energythd  = 100.f,
//     },
// #endif

#if defined(SPEECH_RX_NS)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns = {
        .bypass     = 0,
        .denoise_dB = -12,
    },
#endif

#if defined(SPEECH_RX_NS2)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS2
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns2 = {
        .bypass     = 0,
        .denoise_dB = -15,
    },
#endif

#if defined(SPEECH_RX_NS2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS2FLOAT
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns2float = {
        .bypass     = 0,
        .denoise_dB = -15,
        .banks      = 64,
        .wdrc_enable = 1,
        .expander_threshold = -70,
        .expander_ratio = 0.7,
    },
#endif

#if defined(SPEECH_RX_NS3)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS3
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns3 = {
        .bypass = 0,
        .mode   = NS3_SUPPRESSION_HIGH,
    },
#endif

#if defined(SPEECH_RX_NOISE_GATE)
/****************************************************************************************************
 * Describtion:
 *     Noise Gate
 * Parameters:
 *     Refer to SPEECH_TX_NOISE_GATE
 * Note:
 *     None
****************************************************************************************************/
    .rx_noise_gate = {
        .bypass         = 0,
        .data_threshold = 640,
        .data_shift     = 1,
        .factor_up      = 0.001f,
        .factor_down    = 0.5f,
    },
#endif

#if defined(SPEECH_RX_COMPEXP)
/****************************************************************************************************
 * Describtion:
 *     Compressor and expander
 * Parameters:
 *     Refer to SPEECH_TX_COMPEXP
 * Note:
 *     None
****************************************************************************************************/
    .rx_compexp = {
        .bypass = 0,
        .num = 2,
        .xover_freq = {5000},
        .order = 4,
        .params = {
            {
                .bypass             = 0,
                .type               = 0,
                .comp_threshold     = -10.f,
                .comp_ratio         = 2.f,
                .expand_threshold   = -60.f,
                .expand_ratio       = 0.5556f,
                .attack_time        = 0.001f,
                .release_time       = 0.006f,
                .makeup_gain        = 0,
                .delay              = 128,
                .tav                = 0.2f,
            },
            {
                .bypass             = 0,
                .type               = 0,
                .comp_threshold     = -10.f,
                .comp_ratio         = 2.f,
                .expand_threshold   = -60.f,
                .expand_ratio       = 0.5556f,
                .attack_time        = 0.001f,
                .release_time       = 0.006f,
                .makeup_gain        = 0,
                .delay              = 128,
                .tav                = 0.2f,
            }
        }
    },
#endif

#if defined(SPEECH_RX_AGC)
/****************************************************************************************************
 * Describtion:
 *      Automatic Gain Control
 * Parameters:
 *     Refer to SPEECH_TX_AGC
 * Note:
 *     None
****************************************************************************************************/
    .rx_agc = {
        .bypass             = 0,
        .target_level       = 3,
        .compression_gain   = 6,
        .limiter_enable     = 1,
    },
#endif

#if defined(SPEECH_RX_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_HW_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_hw_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_DAC_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_dac_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_POST_GAIN)
/****************************************************************************************************
 * Describtion:
 *     Linear Gain
 * Parameters:
 *     Refer to SPEECH_TX_POST_GAIN
 * Note:
 *     None
****************************************************************************************************/
    .rx_post_gain = {
        .bypass     = 0,
        .gain_dB    = 6.0f,
    },
#endif

};

const SpeechConfig WEAK speech_le_cfg_default = {

#if defined(SPEECH_TX_DC_FILTER)
    .tx_dc_filter = {
        .bypass                 = 0,
        .gain                   = 0,
    },
#endif

#if defined(SPEECH_TX_AEC)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay(>0): delay samples from mic to speak, unit(sample).
 *     leak_estimate(0~32767): echo supression value. This is a fixed mode. It has relatively large
 *         echo supression and large damage to speech signal.
 *     leak_estimate_shift(0~8): echo supression value. if leak_estimate == 0, then leak_estimate_shift
 *         can take effect. This is a adaptive mode. It has relatively small echo supression and also 
 *         small damage to speech signal.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 40M;
 * Note:
 *     If possible, use SPEECH_TX_AEC2FLOAT
****************************************************************************************************/
    .tx_aec = {
        .bypass                 = 0,
        .delay                  = 60,
        .leak_estimate          = 16383,
        .leak_estimate_shift    = 4,
    },
#endif

#if defined(SPEECH_TX_AEC2)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     .
 *     .
 *     .
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, enNlpEnable = 1, 39M;
 * Note:
 *     If possible, use SPEECH_TX_AEC2FLOAT
****************************************************************************************************/
    .tx_aec2 = {
        .bypass                 = 0,
        .enEAecEnable           = 1,
        .enHpfEnable            = 1,
        .enAfEnable             = 0,
        .enNsEnable             = 0,
        .enNlpEnable            = 1,
        .enCngEnable            = 0,
        .shwDelayLength         = 0,
        .shwNlpBandSortIdx      = 0.75f,
        .shwNlpBandSortIdxLow   = 0.5f,
        .shwNlpTargetSupp       = 3.0f,
        .shwNlpMinOvrd          = 1.0f,
    },
#endif

#if defined(SPEECH_TX_AEC2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     hpf_enabled(0/1): high pass filter enable or disable. Used to remove DC for Near and Ref signals.
 *     af_enabled(0/1): adaptive filter enable or disable. If the echo signal is very large, enable this
 *     adprop_enabled(0/1): update the filter coefficient according to the blocks enable or disable. If the number of blocks is bigger than 1, enable this.
 *     varistep_enabled(0/1): variable step size enable or disable. When dealing with the double-talk situation, enable this.
 *     nlp_enabled(0/1): non-linear process enable or disable. Enable this by default.
 *     clip_enabled(0/1): residual echo suppression enable or disable.
 *     stsupp_enabled(0/1): single-talk suppression enable or disable.
 *     hfsupp_enabled(0/1): high_frequency echo suppression enable or disable.
 *     constrain_enabled(0/1): constrain background noise enable or disable.
 *     ns_enabled(0/1): noise supression enable or disable. Enable this by default.
 *     cng_enabled(0/1):  comfort noise generator enable or disable.
 *     blocks(1~8): the length of adaptive filter = blocks * frame length
 *     delay(>0): delay samples from mic to speak, unit(sample).
 *     gamma(0~1): forgetting factor for psd estimation.
 *     echo_band_start(0~8000): start band for echo detection, unit(Hz)
 *     echo_band_end(echo_band_start~8000): end band for echo detection, unit(Hz)
 *     min_ovrd(1~6): supression factor, min_ovrd becomes larger and echo suppression becomes larger.
 *     target_supp(<0): target echo suppression, unit(dB)
 *     highfre_band_start(0~8000): start band for high_frequency echo suppression, unit(Hz)
 *     highfre_supp(>=0):high_frequency echo suppression, unit(dB) non-negative number!!!
 *     noise_supp(-30~0): noise suppression, unit(dB)
 *     cng_type(0/1): noise type(0: White noise; 1: Pink noise)
 *     cng_level(<0): noise gain, unit(dB)
 *     clip_threshold: compression threshold
 *     banks:Parameters for NS, bigger then better but cost more.
 * Resource consumption:
 *     RAM:     42K
 *     FLASH:   None
 *     MIPS:    30M(one block);62M(six blocks)    fs = 16kHz;
 * Note:
 *     This is the recommended AEC
****************************************************************************************************/
    .tx_aec2float = {
        .bypass         = 0,
        .hpf_enabled    = false,
        .af_enabled     = false,
        .adprop_enabled    = false,
        .varistep_enabled    = false,
        .nlp_enabled    = true,
        .clip_enabled   = false,
        .stsupp_enabled = false,
        .hfsupp_enabled = false,
        .constrain_enabled = false,
#if defined(SPEECH_TX_NS3) || defined(SPEECH_TX_NS4) || defined(SPEECH_TX_NS5) || defined(SPEECH_TX_DTLN) || defined(SPEECH_TX_1MIC_NS)
        .ns_enabled     = false,
#else
        .ns_enabled     = true,
#endif
        .cng_enabled    = false,
        .blocks         = 1,
#if defined(SPEECH_TX_AEC_CODEC_REF)
        .delay          = 70,
#else
        .delay          = 139,
#endif
        .gamma          = 0.9,
        .echo_band_start = 300,
        .echo_band_end  = 1800,
        .min_ovrd       = 2,
        .target_supp    = -40,
        .highfre_band_start = 4000,
        .highfre_supp   = 8.f,
        .noise_supp     = -15,
        .cng_type       = 1,
        .cng_level      = -60,
        .clip_threshold = -20.f,
        .banks          = 64,
        .ref_thd        = 1000,
    },
#endif

#if defined(SPEECH_TX_AEC3)
    .tx_aec3 = {
        .bypass         = 0,
        .filter_size     = 16,
    },
#endif

#if defined(SPEECH_TX_1MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_1mic_ns = {
        .bypass             = 0,
        .wdrc_enable         = 1,
        .pf_denoise_db      = -5,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns = {
        .bypass             = 0,
        .dist               = 0.15,
        .feat_min           = 0.8,
        .feat_max           = 0.85,
        .denoise_db         = -30,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS2)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}.
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 *     skip_freq_range_start(0~8000): skip dualmic process between skip_freq_range_start and skip_freq_range_end
 *     skip_freq_range_end(0~8000): skip dualmic process between skip_freq_range_start and skip_freq_range_end
 *     betalow(-0.1~0.1): suppression factor for frequency below 500Hz, large means more suppression
 *     betamid(-0.2~0.2): suppression factor for frequency between 500Hz and 2700Hz, large means more suppression
 *     betahigh(-0.3~0.3): suppression factor for frequency between 2700Hz and 8000Hz, large means more suppression
 *     vad_threshold(-1~0): threshold for vad, large means detection is more likely to be triggered
 *     vad_threshold(0~0.1): flux for threshold to avoid miss detection
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns2 = {
        .bypass             = 0,
        .delay_taps         = 0.f,  
        .dualmic_enable     = 1,
        .freq_smooth_enable = 1,
        .wnr_enable         = 1, 
        .skip_freq_range_start = 0,
        .skip_freq_range_end = 0,       // TODO: Jay: Audio developer has a bug, int type can not be negative
        .noise_supp         = -40,
        .betalow            = 0.07f, // 500
        .betamid            = -0.1f, // 2700
        .betahigh           = -0.2f, // above 2700
        .vad_threshold      = 0.f,
        .vad_threshold_flux = 0.05f,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS5)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}. Default as 0
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 *     delay_enable(0/1): enable the delay_taps or not. Ideally, never need to enable the delay and
 *          delay_taps will be a useless parameter.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns5 = {
        .bypass             = 0,
        .delay_taps         = 0.0f,
        .freq_smooth_enable = 1,
        .wnr_enable         = 0, 
        .delay_enable       = 0,
    },
#endif


#if defined(SPEECH_TX_2MIC_NS6)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 *     denoise_dB : The minimum gain in the MMSE NS algorithm which is integrated in wind noise.
 * Resource consumption:
 *     RAM:     TBD
 *     FLASE:   TBD
 *     MIPS:    fs = 16kHz, TBD;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns6 = {
        .bypass             = 0,
        .wnr_enable         = 0, 
        .denoise_dB       = -12,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS4)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns4 = {
        .bypass             = 0,
        .blend_en           = 1,
        // .left_gain          = 1.0f,
        // .right_gain         = 1.0f,
        .delay_tapsM        = 0,
        .delay_tapsS        = 0,
        // .delay_tapsC        = 32,
        //////////////////////////{{a0,a1,a2,a3,a4},{b0,b1,b2,b3,b4}}///////////////////////////
        // .coefH[0]           = {1.0, -1.88561808316413, 1.55555555555556, -0.628539361054709, 0.111111111111111},
        // .coefH[1]           = {0.323801506930344, -1.29520602772138, 1.94280904158206, -1.29520602772138, 0.323801506930344},
        // .coefL[0]           = {1.0, -1.88561808316413, 1.55555555555556, -0.628539361054709, 0.111111111111111},
        // .coefL[1]           = {0.00953182640298944, 0.0381273056119578, 0.0571909584179366, 0.0381273056119578, 0.00953182640298944},
        .crossover_freq     = 1000,
        .ff_fb_coeff        = ff_fb_h,
        .ff_fb_coeff_len    = ARRAY_SIZE(ff_fb_h),
    },
#endif

#if defined(SPEECH_TX_2MIC_NS7)
/****************************************************************************************************
* Describtion:
*     High Performance 2 MICs BF Noise Suppression
*
* Parameters:
*     bypass(0/1): bypass enable or disable.
*     wnr_enable(0/1): bypass wind enhancment enable or disable.
*     wind_thd(0.1-0.95): wind threshold for wind enhancement function.
*     wnd_pwr_thd(1:32768): wind pwr threshold for wind enhancement function.
*     wind_gamma(0.1-0.95): wind convergence speed tunning key.
*     state_trans_frame_thd(1:32768): wind state threshold for wind enhancement function.
*     af_enable(0/1): bypass denoise enable or disable.
*     filter_gamma(0.1-0.99): denoise convergence speed tunning key.
*     vad_bin_start1(0-fs/2): denoise tunning para.
*     vad_bin_end1(0-fs/2): denoise tunning para.
*     vad_bin_start2(0-fs/2): denoise tunning para.
*     vad_bin_end2(0-fs/2): denoise tunning para.
*     vad_bin_start3(0-fs/2): denoise tunning para.
*     vad_bin_end3(0-fs/2): denoise tunning para.
*     coef1_thd(0.1-0.999): denoise tunning para.
*     coef2_thd(0.1-0.999): denoise tunning para.
*     coef3_thd(0.1-32768): denoise tunning para.
*     calib_enable(0/1): bypass calibration enable or disable.
*     calib_delay(0-512): delay para for calibration.
*     filter(float point): filter coef for calibration.
*     filter_len(16-256):filter length for calibration.
*     low_ram_enable(0/1): enable low ram mode to reduce RAM size & reduce MIPS
*     low_mips_enable(0/1): enable low mips mode to reduce MIPS
*     echo_supp_enable(0/1): enable echo suppression function
*     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
*     post_supp_enable(0/1): enable post denoise function
*     denoise_db(0--50): max denoise dB for post denoise

* Resource consumption:
*-----If low_ram_enable == 0 && low_mips_enable == 0
*     Basic RAM = 40.3K, MIPS = 42M
*     IF set calib_enable = 1. Need more RAM += 4.3K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 10.7K & MIPS += 19M
*     IF set post_supp_enable = 1. Need more RAM += 12K & MIPS += 22M
*     Total: RAM = 70K, MIPS = 91M

*-----If low_ram_enable == 1 && low_mips_enable == 0
*     Basic RAM = 21K, MIPS = 21M
*     IF set calib_enable = 1. Need more RAM += 2.2K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 5.2K & MIPS += 9M
*     IF set post_supp_enable = 1. Need more RAM += 7.5K & MIPS += 12M
*     Total: RAM = 36K, MIPS = 50M

*-----If low_ram_enable == 0 && low_mips_enable == 1
*     Basic RAM = 40K, MIPS = 21M
*     IF set calib_enable = 1. Need more RAM += 4K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 11K & MIPS += 9M
*     IF set post_supp_enable = 1. Need more RAM += 12K & MIPS += 12M
*     Total: RAM = 70K, MIPS = 50M

****************************************************************************************************/
    .tx_2mic_ns7 = {
        .bypass =       0,
        .wnr_enable =   1,
        .wind_thd =     0.7,
        .wnd_pwr_thd =  1600,
        .wind_gamma =   0.7,
        .state_trans_frame_thd = 60,
        .af_enable =    1,
        .filter_gamma = 0.9,
        .vad_bin_start1 =   50,
        .vad_bin_end1 =   3230,
        .vad_bin_start2 =   300,
        .vad_bin_end2 =   930,
        .vad_bin_start3 =   150,
        .vad_bin_end3 =   1500,
        .coef1_thd =    0.94F,
        .coef2_thd =    0.9F,
        .coef3_thd =    30.0F,
        .supp_times =   2,

        .calib_enable=  1,
        .calib_delay=   2,
        .filter=       mic_calib_filter,
        .filter_len=  ARRAY_SIZE(mic_calib_filter),

        .low_ram_enable=    0,
        .low_mips_enable=    0,

        .echo_supp_enable=  0,
        .ref_delay= 0,

        .post_supp_enable=  0,
        .denoise_db=    -20,
    },
#endif

#if defined(SPEECH_TX_2MIC_PREAF)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     talk_error_threshold(float): error_threshold for talk mic. (level:1e-5 ~ 1e-9)                      (for echo_af_enable)
 *     ff_error_threshold(float): error_threshold for ff mic.  (level:1e-5 ~ 1e-9)                         (for echo_af_enable)
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_preaf = {
        .bypass                  = 0,
        .ref_delay               = 0,
        .talk_error_threshold    = 1.5e-7,
        .ff_error_threshold      = 1.5e-8,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS8)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     dist: The distance between two mics.
 *     min_frequency(0-fs/2): denoise tunning para.
 *     max_frequency(0-fs/2): denoise tunning para.
 *     energy_threshold(0.1-32768): denoise tunning para.
 *     corr_threshold(0.1-0.999): denoise tunning para.
 *     fb_ratio(0.1-0.999): denoise tunning para.
 *     wind_supp_enable(0/1): bypass wind enhancment enable or disable.
 *     echo_af_enable(0/1): adaptive filter enable or disable. If the echo signal is very large, enable this.
 *     echo_supp_enable(0/1): enable echo suppression function
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 **    gamma(0~1): forgetting factor for psd estimation.
 *     echo_band_start(0~8000): start band for echo detection, unit(Hz)
 *     echo_band_end(echo_band_start~8000): end band for echo detection, unit(Hz)
 *     min_ovrd(1~6): supression factor, min_ovrd becomes larger and echo suppression becomes larger.
 *     post_supp_enable(0/1): enable post denoise function
 *     wdrc_enable(0/1): enable WDRC function.
 *     pre_gain(float): normalized gain(before processing).
 *     post_gain(float): normalized gain(after processing).
 *     denoise_dB(0--20): max denoise dB for post denoise
 *     dnn_denoise_dB(0--20): max denoise dB for post denoise
 * Resource consumption:
 *     base ram: 40k, base mips: 31M, base flash:98k
 *     IF set echo_supp_enable = 1. Need more RAM += 8K & MIPS += 7M
 *     IF set echo_af_enable = 1. Need more RAM += 61K & MIPS += 63M
 *     IF set post_supp_enable = 1. Need more RAM += 60K & MIPS += 52M
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns8 = {
        .bypass             = 0,
        .dist               = 0.028f,
        .min_frequency      = 150.f,
        .max_frequency      = 3000.f,
        .energy_threshold   = 1.5f,
        .corr_threshold     = 0.9f,
        .fb_ratio           = 1.0f,
        .wind_supp_enable   = 1,
        .echo_af_enable     = 0,
        .echo_supp_enable   = 1,
        .ref_delay          = 0,
        .gamma              = 0.8f,
        .echo_band_start    = 100,
        .echo_band_end      = 1800,
        .min_ovrd           = 3,

        .wdrc_enable        = 1,
        .wdrc_CT             = -10.f,
        .wdrc_CS             = 2.f,        //same as speech_tx_compexp comp_ratio
        .wdrc_ET             = -100.f,
        .wdrc_ES             = 0.5556f,    //same as speech_tx_compexp expand_ratio

        .talk_pre_gain      = -2,    //Calibrate 2-mic frequency response(reduce the talk mic), usually gain <=0
        .pre_gain           = 0,     //Amplify all microphones with pre gain
        .post_gain          = 14,

        .post_supp_enable   = 1,
        .denoise_dB         = -5,
        .dnn_denoise_dB     = -35,
    },
#endif

#if defined(SPEECH_TX_3MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_tapsM(0~4): MIC L/R delay samples. Refer to SPEECH_TX_2MIC_NS2 delay_taps
 *     delay_tapsS(0~4): MIC L/S delay samples. Refer to SPEECH_TX_2MIC_NS2 delay_taps
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns = {
        {
        .bypass =       0,
        .wnr_enable =   1,

        .dist =         0.025F,
        .mode_flag =    0,           //normal
        .talk_pre_gain = -2,
        .vad_bin_start1 =   150,
        .vad_bin_end1 =   2800,
        .vad_bin_start2 =   150,
        .vad_bin_end2 =   1500,
        .coef1_thd =    0.88F,
        .energy_thd =    1.5F,

        .outer_echo_af_enable=  1,
        .outer_echo_af_in_ap=  0,
        .echo_supp_enable=  1,
        .ref_delay= 0,
        .post_supp_enable=  1,
        .post_denoise_db =  0,          //ns3 for outer
        .pf_denoise_db = -15,         //ns7_pf for outer
        .fb_treat_enable =  1,          //use fb
        .inner_denoise_db = -10,       //ns3 for inner

        .fb_filter =  normal_calib_filter,
        .blend_en = 1,
        .blend_mix_start = 1000,
        .blend_mix_end = 4000,
        .comp_num = 4,
        .comp_freq = {500, 1000, 1500, 2000},
        .comp_gaindB = { -5, 0, 0, 6},   //for wind
        .wdrc_enable = 1,
        .pre_gain = 10,
        .post_gain = 8,//25
        .speech_prob_thd = 0.95,
        .app_mcpp_m55_cp_subsys = false,
        },//normal
            {
            .bypass =       0,
            .wnr_enable =   1,

            .dist =         0.025F,
            .mode_flag =    1,
            .talk_pre_gain = -2,
            .vad_bin_start1 =   150,
            .vad_bin_end1 =   2800,
            .vad_bin_start2 =   100,
            .vad_bin_end2 =   1500,
            .coef1_thd =    0.88F,
            .energy_thd =    1.5F,
            
            .outer_echo_af_enable=  1,
            .outer_echo_af_in_ap=  0,
            .echo_supp_enable=  1,
            .ref_delay= 0,
            .post_supp_enable=  1,
            .post_denoise_db = 0,
            .pf_denoise_db = -15,         //ns7_pf for outer
            .fb_treat_enable =  1,          //use fb
            .inner_denoise_db = -10,

            .fb_filter =  anc_calib_filter,
            .blend_en = 1,
            .blend_mix_start = 1000,
            .blend_mix_end = 4000,

            .comp_num = 4,//3
            .comp_freq = {500, 1000, 1500, 2000},
            .comp_gaindB = { -5, 0, 0, 6},   //for wind
            .wdrc_enable = 1,
            .pre_gain = 10,
            .post_gain = 8,//25
            .speech_prob_thd = 0.95,
            .app_mcpp_m55_cp_subsys = false,
            },//anc
                {
                .bypass =       0,
                .wnr_enable =   1,

                .dist =         0.025F,
                .mode_flag =    2,//mode
                .talk_pre_gain = -2,
                .vad_bin_start1 =   150,
                .vad_bin_end1 =   2800,
                .vad_bin_start2 =   150,
                .vad_bin_end2 =   1000,

                .coef1_thd =    0.88F,
                .energy_thd =   1.5F,
                
                .outer_echo_af_enable=  1,  
                .outer_echo_af_in_ap=  0,             
                .echo_supp_enable=  1,
                .ref_delay= 0,
                .post_supp_enable=  1,//1
                .post_denoise_db = 0,
                .pf_denoise_db = -15,         //ns7_pf for outer
                .fb_treat_enable =  1,          //use fb
                .inner_denoise_db = -10,

                .fb_filter =  tt_calib_filter,
                .blend_en = 1,
                .blend_mix_start = 1000,
                .blend_mix_end = 4000,
                .comp_num = 0,//3
                .comp_freq = {500, 1000, 1500, 2000},
                .comp_gaindB = { -5, 0, 6, 12},   //for wind
                .wdrc_enable = 1,//1
                .pre_gain = 10,
                .post_gain = 8,//25
                .speech_prob_thd = 0.95,
                .app_mcpp_m55_cp_subsys = false,
                },//ff
    },
#endif

#if defined(SPEECH_TX_3MIC_NS2)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression2
 * Parameters:

 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns2 = {
		.bypass      = 0,
		.wnr_enable  = 1,
		.denoise_dB  = -6,
		.delay_taps  = 0.6,
		.freq_smooth_enable = 1,
		.crossover_freq = 1000,
	},
#endif

#if defined(SPEECH_TX_3MIC_NS3)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}.
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns3 = {
        .bypass             = 0,
        .endfire_enable     = 1,
        .broadside_enable   = 1,
        .delay_taps         = 0.7f,  
        .freq_smooth_enable = 1,
        .wnr_enable         = 0, 
    },
#endif

#if defined(SPEECH_TX_3MIC_NS4)
/****************************************************************************************************


****************************************************************************************************/
    .tx_3mic_ns4 = {
        .bypass = 0,
        .wnr_enable = 1,
        .wind_thd = 0.6,
        .wnd_pwr_thd = 1600,
        .wind_gamma = 0.7,

        .state_trans_frame_thd = 60,
        .af_enable = 1,
        .filter_gamma = 0.9,
        .vad_bin_start1= 50,
        .vad_bin_start1= 6230,
        .vad_bin_start2= 300,
        .vad_bin_start2= 930,
        .vad_bin_start3= 290,
        .vad_bin_start3= 2100,
        .coef1_thd= 0.94F,
        .coef2_thd= 0.9F,
        .coef3_thd= 30.0F,

        .calib_enable=  1,
        .calib_delay=   2,
        .filter=        mic_calib_filter1,
        .filter_len=    ARRAY_SIZE(mic_calib_filter1),
        .filter2=       mic_calib_filter2,
        .filter2_len=   ARRAY_SIZE(mic_calib_filter2),

        .low_ram_enable=  0,
        .low_mips_enable= 0,

        .echo_supp_enable=  0,
        .ref_delay= 0,  //no use so far

        .post_supp_enable=  1,
        .denoise_db=    -20,

        .mix_band_index= 64,
        .mix_band_ratio= 0.5,
    },
#endif

#if defined(SPEECH_TX_4MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     4 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}. Default as 0
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_4mic_ns = {
        .bypass               = 0,
        .dist                 = 0.028f,
        .min_frequency        = 150.f,
        .max_frequency        = 3000.f,
        .energy_threshold     = 1.5f,
        .corr_threshold       = 0.9f,
        .phi_min              = 0.15f,
        .phi_max              = 0.85f,
        .delay_min            = 0.0002f,   //200us
        .dalay_max            = 0.0004f,   //0.0006//400us
        .binaural_denoise_db  = -30,
        .wind_supp_enable     = 0,
        .echo_supp_enable     = 0,
        .post_supp_enable     = 0,
        .wdrc_enable          = 0,
        .talk_pre_gain        = -2,
        .pre_gain             = 0,
        .post_gain            = 0,
        .denoise_dB           = -15,
    },
#endif

#if defined(SPEECH_TX_FB_AEC)
    .tx_fb_aec = {
        .bypass         = 0,
        .nfft_len       = 128;
        .af_enabled     = true,
        .nlp_enabled    = true,
        .blocks         = 1,
        .delay          = 70,
        .gamma          = 0.9,
        .echo_band_start = 300,
        .echo_band_end  = 1800,
        .min_ovrd       = 2,
        .target_supp    = -40,
    },
#endif
#if defined(SPEECH_TX_NS)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 30M;
 * Note:
 *     If possible, use SPEECH_TX_NS2 or SPEECH_TX_NS2FLOAT
****************************************************************************************************/
    .tx_ns = {
        .bypass     = 0,
        .denoise_dB = -12,
    },
#endif

#if defined(SPEECH_TX_NS2)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     denoise_dB(-30~0): noise suppression, unit(dB). 
 *         e.g. -15: Can reduce 15dB of stationary noise.
 * Resource consumption:
 *     RAM:     fs = 16k:   RAM = 8k; 
 *              fs = 8k:    RAM = 4k;
 *              RAM = frame_size * 30
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 16M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_ns2 = {
        .bypass     = 0,
        .denoise_dB = -15,
    },
#endif

#if defined(SPEECH_TX_NS2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     denoise_dB(-30~0): noise suppression, unit(dB). 
 *         e.g. -15: Can reduce 15dB of stationary noise.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     This is a 'float' version for SPEECH_TX_NS2. 
 *     It needs more MIPS and RAM, but can redece quantization noise.
****************************************************************************************************/
    .tx_ns2float = {
        .bypass     = 0,
        .denoise_dB = -15,
        .banks      = 64,
#if defined(DTLN_37K)
        .denoise_dB = -20,
        .banks      = 128,
#endif
    },
#endif

#if defined(SPEECH_TX_NS3)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     mode: None
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_ns3 = {
        .bypass = 0,
        .denoise_dB = -18,
    },
#endif

#if defined(SPEECH_TX_NS4)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     COST:    FFT=512:  RAM = 22.3k, MIPS = 24M;
                FFT=256:  RAM = 11.3K, MIPS = 24M;(Need to open MACRO BT_SCO_LOW_RAM in bt_sco_chain.c)
 * Note:
****************************************************************************************************/
    .tx_ns4 = {
        .bypass     = 0,
        .denoise_dB = -18,
    },
#endif

#if defined(SPEECH_TX_NS5)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:

 * Note:
****************************************************************************************************/
    .tx_ns5 = {
        .bypass     = 0,
        .denoise_dB = -30,
    },
#endif

#if defined(SPEECH_TX_NS7)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:

 * Note:
****************************************************************************************************/
    .tx_ns7 = {
        .bypass     = 0,
        .denoise_dB = -10,
		.echo_supp_enable = 0,
    	.ref_delay = 0,
   	 	.gamma =  0.9,
    	.echo_band_start = 150,
    	.echo_band_end = 1800,
    	.min_ovrd = 2,
    	.target_supp = -40,
    },
#endif

#if defined(SPEECH_TX_NS8)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:

 * Note:
****************************************************************************************************/
    .tx_ns8 = {
        .bypass     = 0,
        .denoise_dB = -10,
        .ref_delay = 148,
        .gamma = 0.9,
        .echo_band_start = 300,
        .echo_band_end = 7000,
        .min_ovrd = 2,
        .target_supp = -50,
        .ga_thr = 0.7,
        .en_thr = 100,
        .postfilter_enable = 1,
        .pf_enable = 1,
        .dnn_denoise_dB = -25,
    },
#endif

#if defined(SPEECH_TX_WNR)
/****************************************************************************************************
 * Describtion:
 *     Wind Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     lpf_cutoff: lowpass filter for wind noise detection
 *     hpf_cutoff: highpass filter for wind noise suppression
 *     power_ratio_thr: ratio of the power spectrum of the lower frequencies over the total power
                        spectrum for all frequencies
 *     power_thr: normalized power of the low frequencies
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_wnr = {
        .bypass = 0,
        .lpf_cutoff   = 1000,
        .hpf_cutoff = 400,
        .power_ratio_thr = 0.9f,
        .power_thr = 1.f,
    },
#endif

#if defined(SPEECH_TX_NOISE_GATE)
/****************************************************************************************************
 * Describtion:
 *     Noise Gate
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     data_threshold(0~32767): distinguish between noise and speech, unit(sample).
 *     data_shift(1~3): 1: -6dB; 2: -12dB; 3: -18dB
 *     factor_up(float): attack time, unit(s)
 *     factor_down(float): release time, unit(s)
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_noise_gate = {
        .bypass         = 0,
        .data_threshold = 640,
        .data_shift     = 1,
        .factor_up      = 0.001f,
        .factor_down    = 0.5f,
    },
#endif

#if defined(SPEECH_TX_COMPEXP)
/****************************************************************************************************
 * Describtion:
 *     Compressor and expander
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     ...
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_compexp = {
        .bypass             = 0,
        .type               = 0,
        .comp_threshold     = -15.f,
        .comp_ratio         = 2.f,
        .expand_threshold   = -45.f,
        .expand_ratio       = 0.555f,
        .attack_time        = 0.001f,
        .release_time       = 0.006f,
        .makeup_gain        = 6,
        .delay              = 32,
        .tav                = 0.2f,
    },
#endif

#if defined(SPEECH_TX_AGC)
/****************************************************************************************************
 * Describtion:
 *     Automatic Gain Control
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     target_level(>0): signal can not exceed (-1 * target_level)dB.
 *     compression_gain(>0): excepted gain.
 *     limiter_enable(0/1): 0: target_level does not take effect; 1: target_level takes effect.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 3M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_agc = {
        .bypass             = 0,
        .target_level       = 3,
        .compression_gain   = 6,
        .limiter_enable     = 1,
    },
#endif

#if defined(SPEECH_TX_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     gain(float): normalized gain. It is usually less than or equal to 0
 *     num(0~6): the number of EQs
 *     params: {type, frequency, gain, q}. It supports a lot of types, please refer to iirfilt.h file
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 0.5M/section;
 * Note:
 *     None
****************************************************************************************************/
    .tx_eq = {
        .bypass     = 0,
        .gain       = 0.f,
        .num        = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_TX_POST_GAIN)
/****************************************************************************************************
 * Describtion:
 *     Linear Gain
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_post_gain = {
        .bypass     = 0,
        .gain_dB    = 6.0f,
    },
#endif

// #if defined(SPEECH_CS_VAD)
// /****************************************************************************************************
//  * Describtion:
//  *     Voice Activity Detector
//  * Parameters:
//  *     bypass(0/1): bypass enable or disable.
//  * Resource consumption:
//  *     RAM:     None
//  *     FLASE:   None
//  *     MIPS:    fs = 16kHz;
//  * Note:
//  *     None
// ****************************************************************************************************/
//     .tx_vad = {
//         .snrthd     = 5.f,
//         .energythd  = 100.f,
//     },
// #endif

#if defined(SPEECH_RX_NS)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns = {
        .bypass     = 0,
        .denoise_dB = -12,
    },
#endif

#if defined(SPEECH_RX_NS2)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS2
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns2 = {
        .bypass     = 0,
        .denoise_dB = -15,
    },
#endif

#if defined(SPEECH_RX_NS2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS2FLOAT
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns2float = {
        .bypass     = 0,
        .denoise_dB = -15,
        .banks      = 64,
        .wdrc_enable = 1,
        .expander_threshold = -70,
        .expander_ratio = 0.7,
    },
#endif

#if defined(SPEECH_RX_NS3)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS3
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns3 = {
        .bypass = 0,
        .mode   = NS3_SUPPRESSION_HIGH,
    },
#endif

#if defined(SPEECH_RX_NOISE_GATE)
/****************************************************************************************************
 * Describtion:
 *     Noise Gate
 * Parameters:
 *     Refer to SPEECH_TX_NOISE_GATE
 * Note:
 *     None
****************************************************************************************************/
    .rx_noise_gate = {
        .bypass         = 0,
        .data_threshold = 640,
        .data_shift     = 1,
        .factor_up      = 0.001f,
        .factor_down    = 0.5f,
    },
#endif

#if defined(SPEECH_RX_COMPEXP)
/****************************************************************************************************
 * Describtion:
 *     Compressor and expander
 * Parameters:
 *     Refer to SPEECH_TX_COMPEXP
 * Note:
 *     None
****************************************************************************************************/
    .rx_compexp = {
        .bypass = 0,
        .num = 2,
        .xover_freq = {5000},
        .order = 4,
        .params = {
            {
                .bypass             = 0,
                .type               = 0,
                .comp_threshold     = -10.f,
                .comp_ratio         = 2.f,
                .expand_threshold   = -60.f,
                .expand_ratio       = 0.5556f,
                .attack_time        = 0.001f,
                .release_time       = 0.006f,
                .makeup_gain        = 0,
                .delay              = 128,
                .tav                = 0.2f,
            },
            {
                .bypass             = 0,
                .type               = 0,
                .comp_threshold     = -10.f,
                .comp_ratio         = 2.f,
                .expand_threshold   = -60.f,
                .expand_ratio       = 0.5556f,
                .attack_time        = 0.001f,
                .release_time       = 0.006f,
                .makeup_gain        = 0,
                .delay              = 128,
                .tav                = 0.2f,
            }
        }
    },
#endif

#if defined(SPEECH_RX_AGC)
/****************************************************************************************************
 * Describtion:
 *      Automatic Gain Control
 * Parameters:
 *     Refer to SPEECH_TX_AGC
 * Note:
 *     None
****************************************************************************************************/
    .rx_agc = {
        .bypass             = 0,
        .target_level       = 3,
        .compression_gain   = 6,
        .limiter_enable     = 1,
    },
#endif

#if defined(SPEECH_RX_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_eq = {
        .bypass = 1,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_HW_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_hw_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_DAC_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_dac_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_POST_GAIN)
/****************************************************************************************************
 * Describtion:
 *     Linear Gain
 * Parameters:
 *     Refer to SPEECH_TX_POST_GAIN
 * Note:
 *     None
****************************************************************************************************/
    .rx_post_gain = {
        .bypass     = 0,
        .gain_dB    = 6.0f,
    },
#endif

};

const SpeechConfig WEAK speech_msbc_cfg_default = {

#if defined(SPEECH_TX_DC_FILTER)
    .tx_dc_filter = {
        .bypass                 = 0,
        .gain                   = 0,
    },
#endif

#if defined(SPEECH_TX_AEC)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay(>0): delay samples from mic to speak, unit(sample).
 *     leak_estimate(0~32767): echo supression value. This is a fixed mode. It has relatively large
 *         echo supression and large damage to speech signal.
 *     leak_estimate_shift(0~8): echo supression value. if leak_estimate == 0, then leak_estimate_shift
 *         can take effect. This is a adaptive mode. It has relatively small echo supression and also 
 *         small damage to speech signal.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 40M;
 * Note:
 *     If possible, use SPEECH_TX_AEC2FLOAT
****************************************************************************************************/
    .tx_aec = {
        .bypass                 = 0,
        .delay                  = 60,
        .leak_estimate          = 16383,
        .leak_estimate_shift    = 4,
    },
#endif

#if defined(SPEECH_TX_AEC2)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     .
 *     .
 *     .
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, enNlpEnable = 1, 39M;
 * Note:
 *     If possible, use SPEECH_TX_AEC2FLOAT
****************************************************************************************************/
    .tx_aec2 = {
        .bypass                 = 0,
        .enEAecEnable           = 1,
        .enHpfEnable            = 1,
        .enAfEnable             = 0,
        .enNsEnable             = 0,
        .enNlpEnable            = 1,
        .enCngEnable            = 0,
        .shwDelayLength         = 0,
        .shwNlpBandSortIdx      = 0.75f,
        .shwNlpBandSortIdxLow   = 0.5f,
        .shwNlpTargetSupp       = 3.0f,
        .shwNlpMinOvrd          = 1.0f,
    },
#endif

#if defined(SPEECH_TX_AEC2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     hpf_enabled(0/1): high pass filter enable or disable. Used to remove DC for Near and Ref signals.
 *     af_enabled(0/1): adaptive filter enable or disable. If the echo signal is very large, enable this
 *     adprop_enabled(0/1): update the filter coefficient according to the blocks enable or disable. If the number of blocks is bigger than 1, enable this.
 *     varistep_enabled(0/1): variable step size enable or disable. When dealing with the double-talk situation, enable this.
 *     nlp_enabled(0/1): non-linear process enable or disable. Enable this by default.
 *     clip_enabled(0/1): residual echo suppression enable or disable.
 *     stsupp_enabled(0/1): single-talk suppression enable or disable.
 *     hfsupp_enabled(0/1): high_frequency echo suppression enable or disable.
 *     constrain_enabled(0/1): constrain background noise enable or disable.
 *     ns_enabled(0/1): noise supression enable or disable. Enable this by default.
 *     cng_enabled(0/1):  comfort noise generator enable or disable.
 *     blocks(1~8): the length of adaptive filter = blocks * frame length
 *     delay(>0): delay samples from mic to speak, unit(sample).
 *     gamma(0~1): forgetting factor for psd estimation.
 *     echo_band_start(0~8000): start band for echo detection, unit(Hz)
 *     echo_band_end(echo_band_start~8000): end band for echo detection, unit(Hz)
 *     min_ovrd(1~6): supression factor, min_ovrd becomes larger and echo suppression becomes larger.
 *     target_supp(<0): target echo suppression, unit(dB)
 *     highfre_band_start(0~8000): start band for high_frequency echo suppression, unit(Hz)
 *     highfre_supp(>=0):high_frequency echo suppression, unit(dB) non-negative number!!!
 *     noise_supp(-30~0): noise suppression, unit(dB)
 *     cng_type(0/1): noise type(0: White noise; 1: Pink noise)
 *     cng_level(<0): noise gain, unit(dB)
 *     clip_threshold: compression threshold
 *     banks:Parameters for NS, bigger then better but cost more.
 * Resource consumption:
 *     RAM:     42K
 *     FLASH:   None
 *     MIPS:    30M(one block);62M(six blocks)    fs = 16kHz;
 * Note:
 *     This is the recommended AEC
****************************************************************************************************/
    .tx_aec2float = {
        .bypass         = 0,
        .hpf_enabled    = false,
        .af_enabled     = false,
        .adprop_enabled    = false,
        .varistep_enabled    = false,
        .nlp_enabled    = true,
        .clip_enabled   = false,
        .stsupp_enabled = false,
        .hfsupp_enabled = false,
        .constrain_enabled = false,
#if defined(SPEECH_TX_NS3) || defined(SPEECH_TX_NS4) || defined(SPEECH_TX_NS5) || defined(SPEECH_TX_DTLN) || defined(SPEECH_TX_1MIC_NS)
        .ns_enabled     = false,
#else
        .ns_enabled     = true,
#endif
        .cng_enabled    = false,
        .blocks         = 1,
#if defined(SPEECH_TX_AEC_CODEC_REF)
        .delay          = 70,
#else
        .delay          = 139,
#endif
        .gamma          = 0.9,
        .echo_band_start = 300,
        .echo_band_end  = 1800,
        .min_ovrd       = 2,
        .target_supp    = -40,
        .highfre_band_start = 4000,
        .highfre_supp   = 8.f,
        .noise_supp     = -15,
        .cng_type       = 1,
        .cng_level      = -60,
        .clip_threshold = -20.f,
        .banks          = 64,
        .ref_thd        = 1000,
    },
#endif

#if defined(SPEECH_TX_AEC3)
    .tx_aec3 = {
        .bypass         = 0,
        .filter_size     = 16,
    },
#endif

#if defined(SPEECH_TX_1MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_1mic_ns = {
        .bypass             = 0,
        .wdrc_enable         = 1,
        .pf_denoise_db      = -5,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns = {
        .bypass             = 0,
        .dist               = 0.15,
        .feat_min           = 0.8,
        .feat_max           = 0.85,
        .denoise_db         = -30,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS2)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}.
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 *     skip_freq_range_start(0~8000): skip dualmic process between skip_freq_range_start and skip_freq_range_end
 *     skip_freq_range_end(0~8000): skip dualmic process between skip_freq_range_start and skip_freq_range_end
 *     betalow(-0.1~0.1): suppression factor for frequency below 500Hz, large means more suppression
 *     betamid(-0.2~0.2): suppression factor for frequency between 500Hz and 2700Hz, large means more suppression
 *     betahigh(-0.3~0.3): suppression factor for frequency between 2700Hz and 8000Hz, large means more suppression
 *     vad_threshold(-1~0): threshold for vad, large means detection is more likely to be triggered
 *     vad_threshold(0~0.1): flux for threshold to avoid miss detection
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns2 = {
        .bypass             = 0,
        .delay_taps         = 0.f,  
        .dualmic_enable     = 1,
        .freq_smooth_enable = 1,
        .wnr_enable         = 1, 
        .skip_freq_range_start = 0,
        .skip_freq_range_end = 0,       // TODO: Jay: Audio developer has a bug, int type can not be negative
        .noise_supp         = -40,
        .betalow            = 0.07f, // 500
        .betamid            = -0.1f, // 2700
        .betahigh           = -0.2f, // above 2700
        .vad_threshold      = 0.f,
        .vad_threshold_flux = 0.05f,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS5)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}. Default as 0
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 *     delay_enable(0/1): enable the delay_taps or not. Ideally, never need to enable the delay and
 *          delay_taps will be a useless parameter.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns5 = {
        .bypass             = 0,
        .delay_taps         = 0.0f,
        .freq_smooth_enable = 1,
        .wnr_enable         = 0, 
        .delay_enable       = 0,
    },
#endif


#if defined(SPEECH_TX_2MIC_NS6)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 *     denoise_dB : The minimum gain in the MMSE NS algorithm which is integrated in wind noise.
 * Resource consumption:
 *     RAM:     TBD
 *     FLASE:   TBD
 *     MIPS:    fs = 16kHz, TBD;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns6 = {
        .bypass             = 0,
        .wnr_enable         = 0, 
        .denoise_dB       = -12,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS4)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns4 = {
        .bypass             = 0,
        .blend_en           = 1,
        // .left_gain          = 1.0f,
        // .right_gain         = 1.0f,
        .delay_tapsM        = 0,
        .delay_tapsS        = 0,
        // .delay_tapsC        = 32,
        //////////////////////////{{a0,a1,a2,a3,a4},{b0,b1,b2,b3,b4}}///////////////////////////
        // .coefH[0]           = {1.0, -1.88561808316413, 1.55555555555556, -0.628539361054709, 0.111111111111111},
        // .coefH[1]           = {0.323801506930344, -1.29520602772138, 1.94280904158206, -1.29520602772138, 0.323801506930344},
        // .coefL[0]           = {1.0, -1.88561808316413, 1.55555555555556, -0.628539361054709, 0.111111111111111},
        // .coefL[1]           = {0.00953182640298944, 0.0381273056119578, 0.0571909584179366, 0.0381273056119578, 0.00953182640298944},
        .crossover_freq     = 1000,
        .ff_fb_coeff        = ff_fb_h,
        .ff_fb_coeff_len    = ARRAY_SIZE(ff_fb_h),
    },
#endif

#if defined(SPEECH_TX_2MIC_NS7)
/****************************************************************************************************
* Describtion:
*     High Performance 2 MICs BF Noise Suppression
*
* Parameters:
*     bypass(0/1): bypass enable or disable.
*     wnr_enable(0/1): bypass wind enhancment enable or disable.
*     wind_thd(0.1-0.95): wind threshold for wind enhancement function.
*     wnd_pwr_thd(1:32768): wind pwr threshold for wind enhancement function.
*     wind_gamma(0.1-0.95): wind convergence speed tunning key.
*     state_trans_frame_thd(1:32768): wind state threshold for wind enhancement function.
*     af_enable(0/1): bypass denoise enable or disable.
*     filter_gamma(0.1-0.99): denoise convergence speed tunning key.
*     vad_bin_start1(0-fs/2): denoise tunning para.
*     vad_bin_end1(0-fs/2): denoise tunning para.
*     vad_bin_start2(0-fs/2): denoise tunning para.
*     vad_bin_end2(0-fs/2): denoise tunning para.
*     vad_bin_start3(0-fs/2): denoise tunning para.
*     vad_bin_end3(0-fs/2): denoise tunning para.
*     coef1_thd(0.1-0.999): denoise tunning para.
*     coef2_thd(0.1-0.999): denoise tunning para.
*     coef3_thd(0.1-32768): denoise tunning para.
*     calib_enable(0/1): bypass calibration enable or disable.
*     calib_delay(0-512): delay para for calibration.
*     filter(float point): filter coef for calibration.
*     filter_len(16-256):filter length for calibration.
*     low_ram_enable(0/1): enable low ram mode to reduce RAM size & reduce MIPS
*     low_mips_enable(0/1): enable low mips mode to reduce MIPS
*     echo_supp_enable(0/1): enable echo suppression function
*     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
*     post_supp_enable(0/1): enable post denoise function
*     denoise_db(0--50): max denoise dB for post denoise

* Resource consumption:
*-----If low_ram_enable == 0 && low_mips_enable == 0
*     Basic RAM = 40.3K, MIPS = 42M
*     IF set calib_enable = 1. Need more RAM += 4.3K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 10.7K & MIPS += 19M
*     IF set post_supp_enable = 1. Need more RAM += 12K & MIPS += 22M
*     Total: RAM = 70K, MIPS = 91M

*-----If low_ram_enable == 1 && low_mips_enable == 0
*     Basic RAM = 21K, MIPS = 21M
*     IF set calib_enable = 1. Need more RAM += 2.2K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 5.2K & MIPS += 9M
*     IF set post_supp_enable = 1. Need more RAM += 7.5K & MIPS += 12M
*     Total: RAM = 36K, MIPS = 50M

*-----If low_ram_enable == 0 && low_mips_enable == 1
*     Basic RAM = 40K, MIPS = 21M
*     IF set calib_enable = 1. Need more RAM += 4K & MIPS += 8M
*     IF set echo_supp_enable = 1. Need more RAM += 11K & MIPS += 9M
*     IF set post_supp_enable = 1. Need more RAM += 12K & MIPS += 12M
*     Total: RAM = 70K, MIPS = 50M

****************************************************************************************************/
    .tx_2mic_ns7 = {
        .bypass =       0,
        .wnr_enable =   1,
        .wind_thd =     0.7,
        .wnd_pwr_thd =  1600,
        .wind_gamma =   0.7,
        .state_trans_frame_thd = 60,
        .af_enable =    1,
        .filter_gamma = 0.9,
        .vad_bin_start1 =   50,
        .vad_bin_end1 =   3230,
        .vad_bin_start2 =   300,
        .vad_bin_end2 =   930,
        .vad_bin_start3 =   150,
        .vad_bin_end3 =   1500,
        .coef1_thd =    0.94F,
        .coef2_thd =    0.9F,
        .coef3_thd =    30.0F,
        .supp_times =   2,

        .calib_enable=  1,
        .calib_delay=   2,
        .filter=       mic_calib_filter,
        .filter_len=  ARRAY_SIZE(mic_calib_filter),

        .low_ram_enable=    0,
        .low_mips_enable=    0,

        .echo_supp_enable=  0,
        .ref_delay= 0,

        .post_supp_enable=  0,
        .denoise_db=    -20,
    },
#endif

#if defined(SPEECH_TX_2MIC_PREAF)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     talk_error_threshold(float): error_threshold for talk mic. (level:1e-5 ~ 1e-9)                      (for echo_af_enable)
 *     ff_error_threshold(float): error_threshold for ff mic.  (level:1e-5 ~ 1e-9)                         (for echo_af_enable)
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_preaf = {
        .bypass                  = 0,
        .ref_delay               = 0,
        .talk_error_threshold    = 1.5e-7,
        .ff_error_threshold      = 1.5e-8,
    },
#endif

#if defined(SPEECH_TX_2MIC_NS8)
/****************************************************************************************************
 * Describtion:
 *     2 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     dist: The distance between two mics.
 *     min_frequency(0-fs/2): denoise tunning para.
 *     max_frequency(0-fs/2): denoise tunning para.
 *     energy_threshold(0.1-32768): denoise tunning para.
 *     corr_threshold(0.1-0.999): denoise tunning para.
 *     fb_ratio(0.1-0.999): denoise tunning para.
 *     wind_supp_enable(0/1): bypass wind enhancment enable or disable.
 *     echo_af_enable(0/1): adaptive filter enable or disable. If the echo signal is very large, enable this.
 *     echo_supp_enable(0/1): enable echo suppression function
 *     ref_delay(-240-240): delay for ref signal (no use so far, TBD)
 **    gamma(0~1): forgetting factor for psd estimation.
 *     echo_band_start(0~8000): start band for echo detection, unit(Hz)
 *     echo_band_end(echo_band_start~8000): end band for echo detection, unit(Hz)
 *     min_ovrd(1~6): supression factor, min_ovrd becomes larger and echo suppression becomes larger.
 *     post_supp_enable(0/1): enable post denoise function
 *     wdrc_enable(0/1): enable WDRC function.
 *     pre_gain(float): normalized gain(before processing).
 *     post_gain(float): normalized gain(after processing).
 *     denoise_dB(0--20): max denoise dB for post denoise
 *     dnn_denoise_dB(0--20): max denoise dB for post denoise
 * Resource consumption:
 *     base ram: 40k, base mips: 31M, base flash:98k
 *     IF set echo_supp_enable = 1. Need more RAM += 8K & MIPS += 7M
 *     IF set echo_af_enable = 1. Need more RAM += 61K & MIPS += 63M
 *     IF set post_supp_enable = 1. Need more RAM += 60K & MIPS += 52M
 * Note:
 *     None
****************************************************************************************************/
    .tx_2mic_ns8 = {
        .bypass             = 0,
        .dist               = 0.028f,
        .min_frequency      = 150.f,
        .max_frequency      = 3000.f,
        .energy_threshold   = 1.5f,
        .corr_threshold     = 0.9f,
        .fb_ratio           = 1.0f,
        .wind_supp_enable   = 1,
        .echo_af_enable     = 0,
        .echo_supp_enable   = 1,
        .ref_delay          = 0,
        .gamma              = 0.8f,
        .echo_band_start    = 100,
        .echo_band_end      = 1800,
        .min_ovrd           = 3,

        .wdrc_enable        = 1,
        .wdrc_CT             = -10.f,
        .wdrc_CS             = 2.f,        //same as speech_tx_compexp comp_ratio
        .wdrc_ET             = -100.f,
        .wdrc_ES             = 0.5556f,    //same as speech_tx_compexp expand_ratio

        .talk_pre_gain      = -2,    //Calibrate 2-mic frequency response(reduce the talk mic), usually gain <=0
        .pre_gain           = 0,     //Amplify all microphones with pre gain
        .post_gain          = 14,

        .post_supp_enable   = 1,
        .denoise_dB         = -5,
        .dnn_denoise_dB     = -35,
    },
#endif

#if defined(SPEECH_TX_3MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_tapsM(0~4): MIC L/R delay samples. Refer to SPEECH_TX_2MIC_NS2 delay_taps
 *     delay_tapsS(0~4): MIC L/S delay samples. Refer to SPEECH_TX_2MIC_NS2 delay_taps
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns = {
        {
        .bypass =       0,
        .wnr_enable =   1,

        .dist =         0.025F,
        .mode_flag =    0,           //normal
        .talk_pre_gain = -2,
        .vad_bin_start1 =   150,
        .vad_bin_end1 =   2800,
        .vad_bin_start2 =   150,
        .vad_bin_end2 =   1500,
        .coef1_thd =    0.88F,
        .energy_thd =    1.5F,

        .outer_echo_af_enable=  1,
        .outer_echo_af_in_ap=  0,
        .echo_supp_enable=  1,
        .ref_delay= 0,
        .post_supp_enable=  1,
        .post_denoise_db =  0,          //ns3 for outer
        .pf_denoise_db = -15,         //ns7_pf for outer
        .fb_treat_enable =  1,          //use fb
        .inner_denoise_db = -10,       //ns3 for inner

        .fb_filter =  normal_calib_filter,
        .blend_en = 1,
        .blend_mix_start = 1000,
        .blend_mix_end = 4000,
        .comp_num = 4,
        .comp_freq = {500, 1000, 1500, 2000},
        .comp_gaindB = { -5, 0, 0, 6},   //for wind
        .wdrc_enable = 1,
        .pre_gain = 10,
        .post_gain = 8,//25
        .speech_prob_thd = 0.95,
        .app_mcpp_m55_cp_subsys = false,
        },//normal
            {
            .bypass =       0,
            .wnr_enable =   1,

            .dist =         0.025F,
            .mode_flag =    1,
            .talk_pre_gain = -2,
            .vad_bin_start1 =   150,
            .vad_bin_end1 =   2800,
            .vad_bin_start2 =   100,
            .vad_bin_end2 =   1500,
            .coef1_thd =    0.88F,
            .energy_thd =    1.5F,
            
            .outer_echo_af_enable=  1,
            .outer_echo_af_in_ap=  0,
            .echo_supp_enable=  1,
            .ref_delay= 0,
            .post_supp_enable=  1,
            .post_denoise_db = 0,
            .pf_denoise_db = -15,         //ns7_pf for outer
            .fb_treat_enable =  1,          //use fb
            .inner_denoise_db = -10,

            .fb_filter =  anc_calib_filter,
            .blend_en = 1,
            .blend_mix_start = 1000,
            .blend_mix_end = 4000,

            .comp_num = 4,//3
            .comp_freq = {500, 1000, 1500, 2000},
            .comp_gaindB = { -5, 0, 0, 6},   //for wind
            .wdrc_enable = 1,
            .pre_gain = 10,
            .post_gain = 8,//25
            .speech_prob_thd = 0.95,
            .app_mcpp_m55_cp_subsys = false,
            },//anc
                {
                .bypass =       0,
                .wnr_enable =   1,

                .dist =         0.025F,
                .mode_flag =    2,//mode
                .talk_pre_gain = -2,
                .vad_bin_start1 =   150,
                .vad_bin_end1 =   2800,
                .vad_bin_start2 =   150,
                .vad_bin_end2 =   1000,

                .coef1_thd =    0.88F,
                .energy_thd =   1.5F,
                
                .outer_echo_af_enable=  1,  
                .outer_echo_af_in_ap=  0,             
                .echo_supp_enable=  1,
                .ref_delay= 0,
                .post_supp_enable=  1,//1
                .post_denoise_db = 0,
                .pf_denoise_db = -15,         //ns7_pf for outer
                .fb_treat_enable =  1,          //use fb
                .inner_denoise_db = -10,

                .fb_filter =  tt_calib_filter,
                .blend_en = 1,
                .blend_mix_start = 1000,
                .blend_mix_end = 4000,
                .comp_num = 0,//3
                .comp_freq = {500, 1000, 1500, 2000},
                .comp_gaindB = { -5, 0, 6, 12},   //for wind
                .wdrc_enable = 1,//1
                .pre_gain = 10,
                .post_gain = 8,//25
                .speech_prob_thd = 0.95,
                .app_mcpp_m55_cp_subsys = false,
                },//ff
    },
#endif

#if defined(SPEECH_TX_3MIC_NS2)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression2
 * Parameters:

 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns2 = {
		.bypass      = 0,
		.wnr_enable  = 1,
		.denoise_dB  = -6,
		.delay_taps  = 0.6,
		.freq_smooth_enable = 1,
		.crossover_freq = 1000,
	},
#endif

#if defined(SPEECH_TX_3MIC_NS3)
/****************************************************************************************************
 * Describtion:
 *     3 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}.
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 *     freq_smooth_enable(1): Must enable
 *     wnr_enable(0/1): wind noise reduction enable or disable. This is also useful for improving
 *         noise suppression, but it also has some damage to speech signal. 
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_3mic_ns3 = {
        .bypass             = 0,
        .endfire_enable     = 1,
        .broadside_enable   = 1,
        .delay_taps         = 0.7f,  
        .freq_smooth_enable = 1,
        .wnr_enable         = 0, 
    },
#endif

#if defined(SPEECH_TX_3MIC_NS4)
/****************************************************************************************************


****************************************************************************************************/
    .tx_3mic_ns4 = {
        .bypass = 0,
        .wnr_enable = 1,
        .wind_thd = 0.6,
        .wnd_pwr_thd = 1600,
        .wind_gamma = 0.7,

        .state_trans_frame_thd = 60,
        .af_enable = 1,
        .filter_gamma = 0.9,
        .vad_bin_start1= 50,
        .vad_bin_start1= 6230,
        .vad_bin_start2= 300,
        .vad_bin_start2= 930,
        .vad_bin_start3= 290,
        .vad_bin_start3= 2100,
        .coef1_thd= 0.94F,
        .coef2_thd= 0.9F,
        .coef3_thd= 30.0F,

        .calib_enable=  1,
        .calib_delay=   2,
        .filter=        mic_calib_filter1,
        .filter_len=    ARRAY_SIZE(mic_calib_filter1),
        .filter2=       mic_calib_filter2,
        .filter2_len=   ARRAY_SIZE(mic_calib_filter2),

        .low_ram_enable=  0,
        .low_mips_enable= 0,

        .echo_supp_enable=  0,
        .ref_delay= 0,  //no use so far

        .post_supp_enable=  1,
        .denoise_db=    -20,

        .mix_band_index= 64,
        .mix_band_ratio= 0.5,
    },
#endif

#if defined(SPEECH_TX_4MIC_NS)
/****************************************************************************************************
 * Describtion:
 *     4 MICs Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     delay_taps(0~4): ceil{[d(MIC1~mouth) - d(MIC2~mouth)] / 2}. Default as 0
 *         ceil: Returns the largest integer less than or equal to the specified data
 *         d(MIC~mouth): The dinstance from MIC to mouth
 *         e.g. 0: 0~2cm; 1: 2~4; 2: 5~6...
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 32M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_4mic_ns = {
        .bypass               = 0,
        .dist                 = 0.028f,
        .min_frequency        = 150.f,
        .max_frequency        = 3000.f,
        .energy_threshold     = 1.5f,
        .corr_threshold       = 0.9f,
        .phi_min              = 0.15f,
        .phi_max              = 0.85f,
        .delay_min            = 0.0002f,   //200us
        .dalay_max            = 0.0004f,   //0.0006//400us
        .binaural_denoise_db  = -30,
        .wind_supp_enable     = 0,
        .echo_supp_enable     = 0,
        .post_supp_enable     = 0,
        .wdrc_enable          = 0,
        .talk_pre_gain        = -2,
        .pre_gain             = 0,
        .post_gain            = 0,
        .denoise_dB           = -15,
    },
#endif

#if defined(SPEECH_TX_FB_AEC)
    .tx_fb_aec = {
        .bypass         = 0,
        .nfft_len       = 128;
        .af_enabled     = true,
        .nlp_enabled    = true,
        .blocks         = 1,
        .delay          = 70,
        .gamma          = 0.9,
        .echo_band_start = 300,
        .echo_band_end  = 1800,
        .min_ovrd       = 2,
        .target_supp    = -40,
    },
#endif
#if defined(SPEECH_TX_NS)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 30M;
 * Note:
 *     If possible, use SPEECH_TX_NS2 or SPEECH_TX_NS2FLOAT
****************************************************************************************************/
    .tx_ns = {
        .bypass     = 0,
        .denoise_dB = -12,
    },
#endif

#if defined(SPEECH_TX_NS2)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     denoise_dB(-30~0): noise suppression, unit(dB). 
 *         e.g. -15: Can reduce 15dB of stationary noise.
 * Resource consumption:
 *     RAM:     fs = 16k:   RAM = 8k; 
 *              fs = 8k:    RAM = 4k;
 *              RAM = frame_size * 30
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 16M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_ns2 = {
        .bypass     = 0,
        .denoise_dB = -15,
    },
#endif

#if defined(SPEECH_TX_NS2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     denoise_dB(-30~0): noise suppression, unit(dB). 
 *         e.g. -15: Can reduce 15dB of stationary noise.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     This is a 'float' version for SPEECH_TX_NS2. 
 *     It needs more MIPS and RAM, but can redece quantization noise.
****************************************************************************************************/
    .tx_ns2float = {
        .bypass     = 0,
        .denoise_dB = -15,
        .banks      = 64,
#if defined(DTLN_37K)
        .denoise_dB = -20,
        .banks      = 128,
#endif
    },
#endif

#if defined(SPEECH_TX_NS3)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     mode: None
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_ns3 = {
        .bypass = 0,
        .denoise_dB = -18,
    },
#endif

#if defined(SPEECH_TX_NS4)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     COST:    FFT=512:  RAM = 22.3k, MIPS = 24M;
                FFT=256:  RAM = 11.3K, MIPS = 24M;(Need to open MACRO BT_SCO_LOW_RAM in bt_sco_chain.c)
 * Note:
****************************************************************************************************/
    .tx_ns4 = {
        .bypass     = 0,
        .denoise_dB = -18,
    },
#endif

#if defined(SPEECH_TX_NS5)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:

 * Note:
****************************************************************************************************/
    .tx_ns5 = {
        .bypass     = 0,
        .denoise_dB = -30,
    },
#endif

#if defined(SPEECH_TX_NS7)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:

 * Note:
****************************************************************************************************/
    .tx_ns7 = {
        .bypass     = 0,
        .denoise_dB = -10,
		.echo_supp_enable = 0,
    	.ref_delay = 0,
   	 	.gamma =  0.9,
    	.echo_band_start = 150,
    	.echo_band_end = 1800,
    	.min_ovrd = 2,
    	.target_supp = -40,
    },
#endif

#if defined(SPEECH_TX_NS8)
/****************************************************************************************************
 * Describtion:
 *     Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:

 * Note:
****************************************************************************************************/
    .tx_ns8 = {
        .bypass     = 0,
        .denoise_dB = -10,
        .ref_delay = 148,
        .gamma = 0.9,
        .echo_band_start = 300,
        .echo_band_end = 7000,
        .min_ovrd = 2,
        .target_supp = -50,
        .ga_thr = 0.7,
        .en_thr = 100,
        .postfilter_enable = 1,
        .pf_enable = 1,
        .dnn_denoise_dB = -25,
    },
#endif

#if defined(SPEECH_TX_WNR)
/****************************************************************************************************
 * Describtion:
 *     Wind Noise Suppression
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     lpf_cutoff: lowpass filter for wind noise detection
 *     hpf_cutoff: highpass filter for wind noise suppression
 *     power_ratio_thr: ratio of the power spectrum of the lower frequencies over the total power
                        spectrum for all frequencies
 *     power_thr: normalized power of the low frequencies
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_wnr = {
        .bypass = 0,
        .lpf_cutoff   = 1000,
        .hpf_cutoff = 400,
        .power_ratio_thr = 0.9f,
        .power_thr = 1.f,
    },
#endif

#if defined(SPEECH_TX_NOISE_GATE)
/****************************************************************************************************
 * Describtion:
 *     Noise Gate
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     data_threshold(0~32767): distinguish between noise and speech, unit(sample).
 *     data_shift(1~3): 1: -6dB; 2: -12dB; 3: -18dB
 *     factor_up(float): attack time, unit(s)
 *     factor_down(float): release time, unit(s)
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_noise_gate = {
        .bypass         = 0,
        .data_threshold = 640,
        .data_shift     = 1,
        .factor_up      = 0.001f,
        .factor_down    = 0.5f,
    },
#endif

#if defined(SPEECH_TX_COMPEXP)
/****************************************************************************************************
 * Describtion:
 *     Compressor and expander
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     ...
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_compexp = {
        .bypass             = 0,
        .type               = 0,
        .comp_threshold     = -15.f,
        .comp_ratio         = 2.f,
        .expand_threshold   = -45.f,
        .expand_ratio       = 0.555f,
        .attack_time        = 0.001f,
        .release_time       = 0.006f,
        .makeup_gain        = 6,
        .delay              = 32,
        .tav                = 0.2f,
    },
#endif

#if defined(SPEECH_TX_AGC)
/****************************************************************************************************
 * Describtion:
 *     Automatic Gain Control
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     target_level(>0): signal can not exceed (-1 * target_level)dB.
 *     compression_gain(>0): excepted gain.
 *     limiter_enable(0/1): 0: target_level does not take effect; 1: target_level takes effect.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 3M;
 * Note:
 *     None
****************************************************************************************************/
    .tx_agc = {
        .bypass             = 0,
        .target_level       = 3,
        .compression_gain   = 6,
        .limiter_enable     = 1,
    },
#endif

#if defined(SPEECH_TX_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 *     gain(float): normalized gain. It is usually less than or equal to 0
 *     num(0~6): the number of EQs
 *     params: {type, frequency, gain, q}. It supports a lot of types, please refer to iirfilt.h file
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz, 0.5M/section;
 * Note:
 *     None
****************************************************************************************************/
    .tx_eq = {
        .bypass     = 0,
        .gain       = 0.f,
        .num        = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_TX_POST_GAIN)
/****************************************************************************************************
 * Describtion:
 *     Linear Gain
 * Parameters:
 *     bypass(0/1): bypass enable or disable.
 * Resource consumption:
 *     RAM:     None
 *     FLASE:   None
 *     MIPS:    fs = 16kHz;
 * Note:
 *     None
****************************************************************************************************/
    .tx_post_gain = {
        .bypass     = 0,
        .gain_dB    = 6.0f,
    },
#endif

// #if defined(SPEECH_CS_VAD)
// /****************************************************************************************************
//  * Describtion:
//  *     Voice Activity Detector
//  * Parameters:
//  *     bypass(0/1): bypass enable or disable.
//  * Resource consumption:
//  *     RAM:     None
//  *     FLASE:   None
//  *     MIPS:    fs = 16kHz;
//  * Note:
//  *     None
// ****************************************************************************************************/
//     .tx_vad = {
//         .snrthd     = 5.f,
//         .energythd  = 100.f,
//     },
// #endif

#if defined(SPEECH_RX_NS)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns = {
        .bypass     = 0,
        .denoise_dB = -12,
    },
#endif

#if defined(SPEECH_RX_NS2)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS2
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns2 = {
        .bypass     = 0,
        .denoise_dB = -15,
    },
#endif

#if defined(SPEECH_RX_NS2FLOAT)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS2FLOAT
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns2float = {
        .bypass     = 0,
        .denoise_dB = -15,
        .banks      = 64,
        .wdrc_enable = 1,
        .expander_threshold = -70,
        .expander_ratio = 0.7,
    },
#endif

#if defined(SPEECH_RX_NS3)
/****************************************************************************************************
 * Describtion:
 *     Acoustic Echo Cancellation
 * Parameters:
 *     Refer to SPEECH_TX_NS3
 * Note:
 *     None
****************************************************************************************************/
    .rx_ns3 = {
        .bypass = 0,
        .mode   = NS3_SUPPRESSION_HIGH,
    },
#endif

#if defined(SPEECH_RX_NOISE_GATE)
/****************************************************************************************************
 * Describtion:
 *     Noise Gate
 * Parameters:
 *     Refer to SPEECH_TX_NOISE_GATE
 * Note:
 *     None
****************************************************************************************************/
    .rx_noise_gate = {
        .bypass         = 0,
        .data_threshold = 640,
        .data_shift     = 1,
        .factor_up      = 0.001f,
        .factor_down    = 0.5f,
    },
#endif

#if defined(SPEECH_RX_COMPEXP)
/****************************************************************************************************
 * Describtion:
 *     Compressor and expander
 * Parameters:
 *     Refer to SPEECH_TX_COMPEXP
 * Note:
 *     None
****************************************************************************************************/
    .rx_compexp = {
        .bypass = 0,
        .num = 2,
        .xover_freq = {5000},
        .order = 4,
        .params = {
            {
                .bypass             = 0,
                .type               = 0,
                .comp_threshold     = -10.f,
                .comp_ratio         = 2.f,
                .expand_threshold   = -60.f,
                .expand_ratio       = 0.5556f,
                .attack_time        = 0.001f,
                .release_time       = 0.006f,
                .makeup_gain        = 0,
                .delay              = 128,
                .tav                = 0.2f,
            },
            {
                .bypass             = 0,
                .type               = 0,
                .comp_threshold     = -10.f,
                .comp_ratio         = 2.f,
                .expand_threshold   = -60.f,
                .expand_ratio       = 0.5556f,
                .attack_time        = 0.001f,
                .release_time       = 0.006f,
                .makeup_gain        = 0,
                .delay              = 128,
                .tav                = 0.2f,
            }
        }
    },
#endif

#if defined(SPEECH_RX_AGC)
/****************************************************************************************************
 * Describtion:
 *      Automatic Gain Control
 * Parameters:
 *     Refer to SPEECH_TX_AGC
 * Note:
 *     None
****************************************************************************************************/
    .rx_agc = {
        .bypass             = 0,
        .target_level       = 3,
        .compression_gain   = 6,
        .limiter_enable     = 1,
    },
#endif

#if defined(SPEECH_RX_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_eq = {
        .bypass = 1,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_HW_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_hw_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_DAC_EQ)
/****************************************************************************************************
 * Describtion:
 *     Equalizer, implementation with 2 order iir filters
 * Parameters:
 *     Refer to SPEECH_TX_EQ
 * Note:
 *     None
****************************************************************************************************/
    .rx_dac_eq = {
        .bypass = 0,
        .gain   = 0.f,
        .num    = 1,
        .params = {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    },
#endif

#if defined(SPEECH_RX_POST_GAIN)
/****************************************************************************************************
 * Describtion:
 *     Linear Gain
 * Parameters:
 *     Refer to SPEECH_TX_POST_GAIN
 * Note:
 *     None
****************************************************************************************************/
    .rx_post_gain = {
        .bypass     = 0,
        .gain_dB    = 6.0f,
    },
#endif

};
#endif