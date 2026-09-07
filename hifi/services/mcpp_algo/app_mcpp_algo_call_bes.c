/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "app_mcpp_algo.h"
#include "plat_types.h"
#include "hal_trace.h"
#include "string.h"
#include "hal_timer.h"
#include "speech_cfg.h"
#include "stream_mcps.h"
#include "arm_math_ex.h"
#include "bt_sco_chain_cfg.h"
#include "app_utils.h"

static APP_MCPP_STREAM_PCM_INFO_T g_capture_cfg = {0};
static APP_MCPP_STREAM_PCM_INFO_T g_playback_cfg = {0};
static uint8_t *speech_heap_buf = NULL;

#define SPEECH_HEAP_BUF_SIZE (1024 * 220)

static void speech_algo_dsp_rpc_syspool_cb(void)
{
    speech_heap_buf = NULL;
}

#if 0
#define SPEECH_TX_DC_FILTER
// #define SPEECH_TX_NS4
// #define SPEECH_TX_AEC2FLOAT
// #define SPEECH_TX_3MIC_NS
// #define SPEECH_TX_4MIC_NS
#define SPEECH_TX_EQ
#define SPEECH_RX_NS2FLOAT
#define SPEECH_RX_EQ
#define SPEECH_RX_POST_GAIN
#endif

#if defined(SPEECH_TX_4MIC_NS)
#define MIC_CH_NUM (4)
int32_t *four_mic_buf = NULL;
#endif

#if defined(SPEECH_TX_DC_FILTER)
SpeechDcFilterState *speech_tx_dc_filter_st = NULL;
#endif

#if defined(SPEECH_TX_NS4)
SpeechNs4State *ns4_st = NULL;
#endif

#if defined(SPEECH_TX_AEC2FLOAT)
Ec2FloatState *ec2float_st = NULL;
#endif

#if defined(SPEECH_TX_2MIC_NS8)
short *ns8_in_ceche_buf = NULL;
static Speech2MicNs8State *speech_tx_2mic_ns8_st = NULL;
#endif

#if defined(SPEECH_TX_3MIC_NS) || defined(SPEECH_TX_2MIC_NS8)
short *fb_buf = NULL;
#endif

#if defined(SPEECH_TX_3MIC_NS)
#include "app_anc.h"
static Speech3MicNsState *speech_tx_3mic_ns_st = NULL;
static uint8_t last_anc_idx = 0;
short *af_out_buf = NULL;
Speech3MicNsConfig      tx_3mic_ns[3];
#if defined(ANC_APP)
static uint8_t get_config_index_for_anc_mode(app_anc_mode_t anc_mode)
{
    if (anc_mode == APP_ANC_MODE_OFF) {
        return 0;
    } else if (anc_mode <= APP_ANC_MODE1) {
        return 1;
    } else {
        return 2;
    }
}
#endif
#endif

#if defined(DEMO_MODEL_TEST)
#include "demo_model.h"
DemoModelState* model_st = NULL;
#endif

#if defined(SPEECH_TX_4MIC_NS)
Speech4MicNsState *speech_tx_4mic_ns_st = NULL;
#endif

#if defined(SPEECH_TX_EQ)
static EqState *speech_tx_eq_st = NULL;
#endif

#if defined(SPEECH_RX_NS2FLOAT)
SpeechNs2FloatState *speech_rx_ns2float_st = NULL;
#endif

#if defined(SPEECH_RX_EQ)
static EqState *speech_rx_eq_st = NULL;
#endif

#if defined(SPEECH_RX_POST_GAIN)
static SpeechGainState *speech_rx_post_gain_st = NULL;
#endif

static int speech_set_config(const SpeechConfig *cfg)
{
#if defined(SPEECH_TX_DC_FILTER)
    speech_dc_filter_set_config(speech_tx_dc_filter_st, &cfg->tx_dc_filter);
#endif
#if defined(SPEECH_TX_NS4)
    speech_ns4_set_config(ns4_st, &cfg->tx_ns4);
#endif
#if defined(SPEECH_TX_AEC2FLOAT)
    ec2float_set_config(ec2float_st, &cfg->tx_aec2float, 0);
#endif
#if defined(SPEECH_TX_2MIC_NS8)
    speech_2mic_ns8_set_config(speech_tx_2mic_ns8_st, &cfg->tx_2mic_ns8);
#endif
#if defined(SPEECH_TX_3MIC_NS)
#if defined(ANC_APP)
    app_anc_mode_t curr_mode = app_anc_get_curr_mode();
    uint8_t curr_anc_idx = get_config_index_for_anc_mode(curr_mode);
#else
    uint8_t curr_anc_idx = 0;
#endif
    speech_3mic_ns_set_config(speech_tx_3mic_ns_st, &cfg->tx_3mic_ns[curr_anc_idx]);
#endif
#if defined(SPEECH_TX_EQ)
    eq_set_config(speech_tx_eq_st, &cfg->tx_eq);
#endif
#if defined(SPEECH_RX_NS2FLOAT)
    speech_ns2float_set_config(speech_rx_ns2float_st, &cfg->rx_ns2float, 0);
#endif
#if defined(SPEECH_RX_EQ)
    eq_set_config(speech_rx_eq_st, &cfg->rx_eq);
#endif
#if defined(SPEECH_RX_POST_GAIN)
    speech_gain_set_config(speech_rx_post_gain_st, &cfg->rx_post_gain);
#endif
    return 0;
}

static bool speech_tuning_check(unsigned char *buf, uint32_t len)
{
    uint32_t config_size = sizeof(SpeechConfig);

    if (config_size != len) {
        TRACE(2,"[speech tuning] len(%d) != config_size(%d)", len, config_size);
        return false;
    } else {
        TRACE(1,"[speech tuning] len(%d) is OK", len);
        return true;
    }
}

/***************************capture***************************/

int32_t algo_process_call_capture_open(APP_MCPP_STREAM_PCM_INFO_T *cfg)
{
    g_capture_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mic_num=%d, mode=%d", __func__, \
                                        g_capture_cfg.in.sample_rate, \
                                        g_capture_cfg.in.algo_frame_len, \
                                        g_capture_cfg.in.channel_num, \
                                        g_capture_cfg.params[SCO_MODE]);

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_SPEECH_ALGO, APP_SYSFREQ_104M);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_5, HAL_CMU_FREQ_104M);
#endif

#if defined(SPEECH_TX_3MIC_NS)
    static float normal_calib_filter[128] = {
    2.903313999e-02f,  1.234944203e-02f,  1.135405935e-01f,  2.233567069e-02f, -5.926028720e-03f,
    5.501445479e-02f,  1.055334296e-02f, -1.826491233e-02f,  8.379170549e-02f,  2.233128762e-02f,
    -4.193084090e-02f, -6.941120701e-04f,  6.499388016e-02f, -2.420757255e-02f, -2.227276410e-02f,
    2.151652574e-02f,  2.234119532e-02f, -4.009064528e-02f,  3.568788039e-03f,  2.454178026e-02f,
    -3.123466384e-03f, -2.702777124e-02f,  1.836450464e-02f,  7.909207939e-03f, -7.128864528e-03f,
    -8.242539111e-03f,  1.700044289e-02f, -2.819606398e-03f, -6.699048536e-03f,  6.882263214e-04f,
    1.255761600e-02f, -8.117299630e-03f, -3.370034855e-03f,  6.335945073e-03f,  3.594259035e-03f,
    -1.106256285e-02f,  5.222976895e-03f,  6.296391727e-03f, -5.105046369e-03f, -5.770325368e-03f,
    9.233165873e-03f, -1.203419154e-03f, -5.769932205e-03f,  2.311771107e-03f,  6.171691849e-03f,
    -4.885128100e-03f, -2.371395118e-03f,  4.514144596e-03f,  4.839152581e-04f, -3.790125005e-03f,
    2.574726515e-03f,  1.734601500e-03f, -2.897891237e-03f,  8.961139055e-05f,  2.511876270e-03f,
    -9.912638272e-04f, -2.060183695e-03f,  1.378896368e-03f,  2.063182645e-03f, -2.867432598e-03f,
    6.901036081e-04f,  1.735859967e-03f, -5.059698644e-04f, -2.261230032e-03f,  1.817785723e-03f,
    2.762739166e-03f, -3.933727888e-03f, -3.981742024e-04f,  4.153348995e-03f, -3.269554868e-04f,
    -2.729779769e-03f,  1.373064803e-03f,  1.917878612e-03f, -1.294458277e-03f, -1.680680894e-03f,
    2.956788634e-03f, -3.578283582e-04f, -2.794391614e-03f,  2.939259095e-03f,  2.487130206e-03f,
    -3.238371817e-03f, -8.886090953e-04f,  3.619304057e-03f,  8.392056356e-04f, -4.068279718e-03f,
    9.308132889e-04f,  4.575067485e-03f, -2.564935648e-03f, -1.808653263e-03f,  1.599891634e-03f,
    1.548674627e-03f, -1.513651920e-03f,  4.987807203e-04f, -1.452309526e-04f,  7.045284833e-04f,
    -1.101350416e-03f,  2.694699314e-03f, -3.169641753e-03f,  1.307472660e-03f,  1.385822820e-03f,
    -2.356150086e-04f, -3.443875559e-03f,  3.761352954e-03f, -1.358873016e-03f, -3.706547802e-04f,
    -1.461271569e-03f,  2.932774364e-03f, -4.127845546e-03f,  2.554403255e-03f, -5.637081509e-04f,
    -2.662903129e-04f, -2.387506499e-03f,  2.831932680e-03f, -2.387203785e-03f, -5.654509014e-04f,
    -5.711966310e-05f,  3.049947659e-03f, -4.699998026e-03f,  9.951429509e-04f,  6.693839345e-04f,
    1.961912188e-04f, -3.684116972e-03f,  6.752975258e-04f,  5.486629140e-04f, -1.687440999e-04f,
    -2.958174659e-03f,  1.183516611e-03f, -3.251841933e-03f,
    };
    static float anc_calib_filter[128] = {0,};
    static float tt_calib_filter[128] = {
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

#if defined(SPEECH_TX_DC_FILTER)
    const SpeechDcFilterConfig tx_dc_filter = {
        /*.bypass =*/ 0,
        /*.gain =*/ 0,
    };
#endif

#ifdef SPEECH_TX_NS4
    const SpeechNs4Config ns4_cfg = {
        /*.bypass =*/ 0,
        /*.mode =*/ -18,
    };
#endif

#ifdef SPEECH_TX_AEC2FLOAT
    const Ec2FloatConfig config = {
        /*.bypass =*/ 0,
        /*.hpf_enabled =*/ 0,
        /*.af_enabled =*/ 1,
        /*.adprop_enabled =*/ 0,
        /*.varistep_enabled =*/ 0,
        /*.nlp_enabled =*/ 1,
        /*.clip_enabled =*/ 0,
        /*.stsupp_enabled =*/ 0,
        /*.hfsupp_enabled =*/ 0,
        /*.constrain_enabled =*/ 0,
        /*.ns_enabled =*/ 0,
        /*.cng_enabled =*/ 0,
        /*.blocks =*/ 6,
        /*.delay =*/ 0,
        /*.gamma =*/ 0.9,
        /*.echo_band_start =*/ 300,
        /*.echo_band_end =*/ 1800,
        /*.min_ovrd =*/ 2,
        /*.target_supp =*/ -40,
        /*.highfre_band_start =*/ 4000,
        /*.highfre_supp   =   */ 8.f,
        /*.noise_supp =*/ -15,
        /*.cng_type =*/ 1,
        /*.cng_level =*/ -60,
        /*.clip_threshold =*/ -20.f,
        /*.banks =*/ 64,
    };
#endif


#if defined(SPEECH_TX_2MIC_NS8)
    Speech2MicNs8Config tx_2mic_ns8 = {
        /*.bypass             =*/ 1,
        /*.dist               =*/ 0.028f,
        /*.min_frequency      =*/ 150.f,
        /*.max_frequency      =*/ 3000.f,
        /*.energy_threshold   =*/ 1.5f,
        /*.corr_threshold     =*/ 0.9f,
        /*.fb_ratio           =*/ 1.0f,
        /*.wind_supp_enable   =*/ 1,
        /*.echo_af_enable     =*/ 0,
        /*.echo_supp_enable   =*/ 1,
        /*.ref_delay          =*/ 0,
        /*.gamma              =*/ 0.8f,
        /*.echo_band_start    =*/ 100,
        /*.echo_band_end      =*/ 1800,
        /*.min_ovrd           =*/ 3,

        /*.wdrc_enable        =*/ 1,
        /*.wdrc_CT            =*/ -10.f,
        /*.wdrc_CS            =*/ 2.f,      //same as speech_tx_compexp comp_ratio
        /*.wdrc_ET            =*/ -100.f,
        /*.wdrc_ES            =*/ 0.5556f,  //same as speech_tx_compexp expand_ratio

        /*.talk_pre_gain      =*/ -2,       //Calibrate 2-mic frequency response(reduce the talk mic), usually gain <=0
        /*.pre_gain           =*/ 0,        //Amplify all microphones with pre gain
        /*.post_gain          =*/ 14,

        /*.post_supp_enable   =*/ 1,
        /*.denoise_dB         =*/ -5,
        /*.dnn_denoise_dB     =*/ -35,
    };
#endif

#if defined(SPEECH_TX_3MIC_NS)
    Speech3MicNsConfig tx_3mic_ns[3] = {
        {
        /*.bypass =*/       0,
        /*.wnr_enable =*/   1,

        /*.dist =*/         0.025F,
        /*.mode_flag =*/    0,           //normal
        /*.talk_pre_gain =*/ -2,
        /*.vad_bin_start1 =*/   150,
        /*.vad_bin_end1 =*/   2800,
        /*.vad_bin_start2 =*/   150,
        /*.vad_bin_end2 =*/   1500,
        /*.coef1_thd =*/    0.88F,
        /*.energy_thd =*/    1.5F,

        /*.outer_echo_af_enable=*/  1,
        /*.outer_echo_af_in_ap=*/  0,
        /*.echo_supp_enable=*/  1,
        /*.ref_delay=*/ 0,
        /*.post_supp_enable=*/  1,
        /*.post_denoise_db =*/  0,          //ns3 for outer
        /*.pf_denoise_db =*/ -15,         //ns7_pf for outer
        /*.fb_treat_enable =*/  1,          //use fb
        /*.inner_denoise_db =*/ -10,       //ns3 for inner

        /*.fb_filter =*/  normal_calib_filter,
        /*.blend_en =*/ 1,
        /*.blend_mix_start =*/ 1000,
        /*.blend_mix_end =*/ 4000,
        /*.comp_num =*/ 4,
        /*.comp_freq =*/ {500, 1000, 1500, 2000},
        /*.comp_gaindB =*/ { -5, 0, 0, 6},   //for wind
        /*.wdrc_enable =*/ 1,
        /*.pre_gain =*/ 10,
        /*.post_gain =*/ 8,//25
        /*.speech_prob_thd =*/ 0.95,
        /*.app_mcpp_m55_cp_subsys =*/ true,
        },//normal
        {
        /*.bypass =*/       0,
        /*.wnr_enable =*/   1,

        /*.dist =*/         0.025F,
        /*.mode_flag =*/    1,
        /*.talk_pre_gain =*/ -2,
        /*.vad_bin_start1 =*/   150,
        /*.vad_bin_end1 =*/   2800,
        /*.vad_bin_start2 =*/   100,
        /*.vad_bin_end2 =*/   1500,
        /*.coef1_thd =*/    0.88F,
        /*.energy_thd =*/    1.5F,

        /*.outer_echo_af_enable=*/  1,
        /*.outer_echo_af_in_ap=*/  0,
        /*.echo_supp_enable=*/  1,
        /*.ref_delay=*/ 0,
        /*.post_supp_enable=*/  1,
        /*.post_denoise_db =*/ 0,
        /*.pf_denoise_db =*/ -15,         //ns7_pf for outer
        /*.fb_treat_enable =*/  1,          //use fb
        /*.inner_denoise_db =*/ -10,

        /*.fb_filter =*/  anc_calib_filter,
        /*.blend_en =*/ 1,
        /*.blend_mix_start =*/ 1000,
        /*.blend_mix_end =*/ 4000,

        /*.comp_num =*/ 4,//3
        /*.comp_freq =*/ {500, 1000, 1500, 2000},
        /*.comp_gaindB =*/ { -5, 0, 0, 6},   //for wind
        /*.wdrc_enable =*/ 1,
        /*.pre_gain =*/ 10,
        /*.post_gain =*/ 8,//25
        /*.speech_prob_thd =*/ 0.95,
        /*.app_mcpp_m55_cp_subsys =*/ true,
        },//anc
        {
        /*.bypass =*/       0,
        /*.wnr_enable =*/   1,

        /*.dist =*/         0.025F,
        /*.mode_flag =*/    2,//mode
        /*.talk_pre_gain =*/ -2,
        /*.vad_bin_start1 =*/   150,
        /*.vad_bin_end1 =*/   2800,
        /*.vad_bin_start2 =*/   150,
        /*.vad_bin_end2 =*/   1000,

        /*.coef1_thd =*/    0.88F,
        /*.energy_thd =*/   1.5F,

        /*.outer_echo_af_enable=*/  1,
        /*.outer_echo_af_in_ap=*/  0,
        /*.echo_supp_enable=*/  1,
        /*.ref_delay=*/ 0,
        /*.post_supp_enable=*/  1,//1
        /*.post_denoise_db =*/ 0,
        /*.pf_denoise_db =*/ -15,         //ns7_pf for outer
        /*.fb_treat_enable =*/  1,          //use fb
        /*.inner_denoise_db =*/ -10,

        /*.fb_filter =*/  tt_calib_filter,
        /*.blend_en =*/ 1,
        /*.blend_mix_start =*/ 1000,
        /*.blend_mix_end =*/ 4000,
        /*.comp_num =*/ 0,//3
        /*.comp_freq =*/ {500, 1000, 1500, 2000},
        /*.comp_gaindB =*/ { -5, 0, 6, 12},   //for wind
        /*.wdrc_enable =*/ 1,//1
        /*.pre_gain =*/ 10,
        /*.post_gain =*/ 8,//25
        /*.speech_prob_thd =*/ 0.95,
        /*.app_mcpp_m55_cp_subsys =*/ true,
        },//ff
    };
#endif

#if defined(SPEECH_TX_4MIC_NS)
    Speech4MicNsConfig tx_4mic_ns = {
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
    };
#endif

#if defined(SPEECH_TX_EQ)
    const EqConfig tx_eq = {
        /*.bypass     =*/ 0,
        /*.gain       =*/ 0.f,
        /*.num        =*/ 1,
        /*.params =*/ {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    };
#endif

    off_bth_syspool_init(SYSPOOL_USER_SPEECH, speech_algo_dsp_rpc_syspool_cb);
    if (speech_heap_buf == NULL) {
        off_bth_syspool_get_buff(&speech_heap_buf, SPEECH_HEAP_BUF_SIZE);
    }
    speech_heap_init(speech_heap_buf, SPEECH_HEAP_BUF_SIZE);

    POSSIBLY_UNUSED int fs = g_capture_cfg.in.sample_rate;
    POSSIBLY_UNUSED int frame_size = g_capture_cfg.in.algo_frame_len;

#if defined(SPEECH_TX_DC_FILTER)
    int channel_num = g_capture_cfg.in.channel_num - 1;
    int data_separation = 1;

    speech_tx_dc_filter_st = speech_dc_filter_create_with_custom_allocator(fs, frame_size, &tx_dc_filter, default_allocator());
    speech_dc_filter_ctl(speech_tx_dc_filter_st, SPEECH_DC_FILTER_SET_CHANNEL_NUM, &channel_num);
    speech_dc_filter_ctl(speech_tx_dc_filter_st, SPEECH_DC_FILTER_SET_DATA_SEPARATION, &data_separation);
#endif
#ifdef SPEECH_TX_NS4
    ns4_st = speech_ns4_create(fs, frame_size, &ns4_cfg);
#endif
#ifdef SPEECH_TX_AEC2FLOAT
    ec2float_st = ec2float_create(fs, frame_size, 0, &config);
#endif
#if defined(SPEECH_TX_2MIC_NS8)
    ns8_in_ceche_buf = (short *)speech_calloc(frame_size * 2, sizeof(short));
    speech_tx_2mic_ns8_st = speech_2mic_ns8_create(fs, frame_size, &tx_2mic_ns8, default_allocator());
    // echo_delay += speech_2mic_ns8_get_delay(speech_tx_2mic_ns8_st);
#endif
#if defined(SPEECH_TX_3MIC_NS)
#if defined(ANC_APP)
    app_anc_mode_t curr_mode = app_anc_get_curr_mode();
    uint8_t curr_anc_idx = get_config_index_for_anc_mode(curr_mode);
#else
    uint8_t curr_anc_idx = 0;
#endif
    speech_tx_3mic_ns_st = speech_3mic_ns_create(fs, frame_size, &tx_3mic_ns[curr_anc_idx], default_allocator());
    last_anc_idx = curr_anc_idx;
    af_out_buf = (short *)speech_calloc(frame_size * AEC_OUT_BUF_CHAN_NUM, sizeof(short));
#endif

#if defined(SPEECH_TX_3MIC_NS) || defined(SPEECH_TX_2MIC_NS8)
    fb_buf = (short *)speech_calloc(frame_size * AEC_OUT_BUF_CHAN_NUM, sizeof(short));
#endif

#if defined(DEMO_MODEL_TEST)
    model_st = demo_model_create(NULL);
#endif

#if defined(SPEECH_TX_4MIC_NS)
    four_mic_buf = default_allocator()->malloc(frame_size * MIC_CH_NUM * sizeof(int32_t));
    size_t total = 0, used = 0, max_used = 0;
    speech_memory_info(&total, &used, &max_used);
    TRACE(3,"SPEECH MALLOC MEM: total - %d, used - %d, max_used - %d.", total, used, max_used);
    speech_tx_4mic_ns_st = speech_4mic_ns_create(fs, frame_size, &tx_4mic_ns, default_allocator());
    size_t total1 = 0, used1 = 0, max_used1 = 0;
    speech_memory_info(&total1, &used1, &max_used1);
    TRACE(3,"speech_4mic_ns_create MALLOC MEM: total1 - %d, used1 - %d, max_used1 - %d.", total1, used1, max_used1);
#endif

#if defined(SPEECH_TX_EQ)
    speech_tx_eq_st = eq_init_with_custom_allocator(fs, frame_size, &tx_eq, default_allocator());
#endif
#if defined(CALC_MIPS_CNT_THD_MS)
    float frame_ms = (float)(g_capture_cfg.in.algo_frame_len * 1000) / g_capture_cfg.in.sample_rate;
    stream_mcps_start("CALL_TX", frame_ms, CALC_MIPS_CNT_THD_MS);
    TRACE(4, "[%s] sample rate=%d, frams us=%d, cnt_ms=%d", __func__,
                        g_capture_cfg.in.sample_rate, (int)(frame_ms * 1000), CALC_MIPS_CNT_THD_MS);
#endif
    return 0;
}

int32_t algo_process_call_capture_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    // Add capture algo close func
#if defined(SPEECH_TX_EQ)
    eq_destroy(speech_tx_eq_st);
#endif
#if defined(SPEECH_TX_2MIC_NS8)
    speech_2mic_ns8_destroy(speech_tx_2mic_ns8_st);
    speech_free(ns8_in_ceche_buf);
#endif
#if defined(SPEECH_TX_3MIC_NS)
    speech_3mic_ns_destroy(speech_tx_3mic_ns_st);
    speech_free(af_out_buf);
#endif
#if defined(SPEECH_TX_3MIC_NS) || defined(SPEECH_TX_2MIC_NS8)
    speech_free(fb_buf);
#endif
#if defined(DEMO_MODEL_TEST)
    demo_model_destory(model_st);
#endif
#if defined(SPEECH_TX_4MIC_NS)
    default_allocator()->free(four_mic_buf);
    speech_4mic_ns_destroy(speech_tx_4mic_ns_st);
#endif
#if defined(SPEECH_TX_DC_FILTER)
    speech_dc_filter_destroy(speech_tx_dc_filter_st);
#endif
#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_stop("CALL_TX");
#endif

    off_bth_syspool_deinit(SYSPOOL_USER_SPEECH);

#ifdef RTOS
    app_sysfreq_req(APP_SYSFREQ_USER_SPEECH_ALGO, APP_SYSFREQ_32K);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_5, HAL_CMU_FREQ_32K);
#endif

    return 0;
}

int32_t algo_process_call_capture_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    // Set your algo config or tuning algo config
    if (speech_tuning_check(cfg, len)) {
        speech_set_config((SpeechConfig *)cfg);
    }

    return 0;
}

int32_t algo_process_call_capture_ctl(uint32_t ctl, uint8_t *ptr, uint32_t ptr_len)
{
    ASSERT(ptr != NULL, "[%s] ptr is NULL", __func__);

    // Ctrl your algo params or return algo params

    return 0;
}

MCPP_TEXT_LOC
int32_t algo_process_call_capture_process(uint8_t *in, uint8_t *out, uint32_t frame_len)
{
#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_pre("CALL_TX");
#endif

    if (g_capture_cfg.in.sample_bytes == sizeof(int16_t)){
        int16_t *pcm_in = (int16_t *)in;
        int16_t *pcm_out = (int16_t *)out;
#if 1
        int16_t *pcm_buf = pcm_in;
#if defined(SPEECH_TX_3MIC_NS) || defined(SPEECH_TX_AEC2FLOAT) || defined(SPEECH_TX_2MIC_NS8)
        int16_t *ref_buf = (int16_t *)&pcm_in[(g_capture_cfg.in.channel_num - 1) * frame_len];
#endif

#if defined(SPEECH_TX_DC_FILTER)
        speech_dc_filter_process(speech_tx_dc_filter_st, pcm_buf, (g_capture_cfg.in.channel_num - 1) * frame_len);
#endif
#ifdef SPEECH_TX_AEC2FLOAT
        ec2float_process(ec2float_st, pcm_buf, ref_buf, frame_len, pcm_buf);
#endif
#ifdef SPEECH_TX_NS4
        speech_ns4_process(ns4_st, pcm_buf, frame_len);
#endif
#if defined(SPEECH_TX_2MIC_NS8)
        for (uint32_t i = 0; i < frame_len;i++) {
            ns8_in_ceche_buf[2*i + 0] = pcm_buf[frame_len*0 + i];
            ns8_in_ceche_buf[2*i + 1] = pcm_buf[frame_len*1 + i];
        }

        if(AEC_OUT_BUF_CHAN_NUM == 2) {
            speech_2mic_ns8_process(speech_tx_2mic_ns8_st, ns8_in_ceche_buf, ref_buf, frame_len * (g_capture_cfg.in.channel_num - 1), fb_buf);
            speech_copy_int16(pcm_buf, fb_buf, frame_len);
        } else {
            speech_2mic_ns8_process(speech_tx_2mic_ns8_st, ns8_in_ceche_buf, ref_buf, frame_len * (g_capture_cfg.in.channel_num - 1), pcm_buf);
        }
#endif
#if defined(SPEECH_TX_3MIC_NS)
        for (uint32_t i = 0; i < frame_len;i++) {
            pcm_buf[i] *= 4;
            pcm_buf[i + frame_len] *= 8;
            pcm_buf[i + frame_len*2] *= 8;
        }
        speech_3mic_ns_preprocess(speech_tx_3mic_ns_st, pcm_buf, ref_buf, frame_len * (g_capture_cfg.in.channel_num - 1), af_out_buf);
#if defined(ANC_APP)
        app_anc_mode_t curr_mode = app_anc_get_curr_mode();
        uint8_t curr_anc_idx = get_config_index_for_anc_mode(curr_mode);
#else
        uint8_t curr_anc_idx = 0;
#endif
        if (curr_anc_idx != last_anc_idx) {
            TRACE(0, "[%s] mode: %d -> %d", __func__, last_anc_idx, curr_anc_idx);
            speech_3mic_ns_set_config(speech_tx_3mic_ns_st,&tx_3mic_ns[curr_anc_idx]);
            last_anc_idx = curr_anc_idx;
        }
        speech_3mic_ns_process(speech_tx_3mic_ns_st, pcm_buf, ref_buf, frame_len * (g_capture_cfg.in.channel_num - 1), fb_buf);
        arm_copy_q15(fb_buf, pcm_buf, frame_len);
#endif
#if defined(SPEECH_TX_EQ)
        eq_process(speech_tx_eq_st, pcm_buf, frame_len);
#endif

        for(uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_buf[i];
        }

#else
        uint16_t channel_num = 0;
        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[channel_num * frame_len + i];
        }
#endif
    } else if (g_capture_cfg.in.sample_bytes == sizeof(int32_t)){
        int32_t *pcm_in = (int32_t *)in;
        int32_t *pcm_out = (int32_t *)out;
#if 1
        // Add your 24bit algo process
        int32_t *pcm_buf = pcm_in;
#if defined(SPEECH_TX_3MIC_NS) || defined(SPEECH_TX_AEC2FLOAT) || defined(SPEECH_TX_4MIC_NS) || defined(SPEECH_TX_2MIC_NS8)
        int32_t *ref_buf = (int32_t *)&pcm_in[(g_capture_cfg.in.channel_num - 1) * frame_len];
#endif

#if defined(DEMO_MODEL_TEST)
    int feature_dim = 64;
    float data[feature_dim];
    for (int j = 0; j < feature_dim; j++) {
        data[j] = 1.0f;
    }

    uint32_t s_time = hal_fast_sys_timer_get();
    BECO_INIT();
    demo_model_process(model_st, data, data);
    BECO_EXIT(0);
    uint32_t e_time = hal_fast_sys_timer_get();

    TRACE(3, "[%s] cost %dus at sysfreq %d",
            "oro_model_process",
            FAST_TICKS_TO_US(e_time - s_time),
            hal_sys_timer_calc_cpu_freq(5, 0));
#endif

#if defined(SPEECH_TX_4MIC_NS)
        for (int i = 0, j = 0; j < frame_len; i += 4, j++) {
            four_mic_buf[i + 0] = pcm_in[j];
            four_mic_buf[i + 1] = pcm_in[frame_len + j];
            four_mic_buf[i + 2] = pcm_in[frame_len * 2 + j];
            four_mic_buf[i + 3] = pcm_in[frame_len * 3 + j];
        }
        memcpy(pcm_buf, four_mic_buf, frame_len * 4 * sizeof(int32_t));
#endif 
#if defined(SPEECH_TX_DC_FILTER)
        speech_dc_filter_process_int24(speech_tx_dc_filter_st, (int32_t *)pcm_buf,  (g_capture_cfg.in.channel_num - 1) * frame_len);
#endif

#if defined(SPEECH_TX_3MIC_NS) || defined(SPEECH_TX_AEC2FLOAT) || defined(SPEECH_TX_4MIC_NS) || defined(SPEECH_TX_2MIC_NS8)
        arm_q23_to_q15((int32_t *)ref_buf, (int16_t *)ref_buf, frame_len);
#endif
        arm_q23_to_q15((int32_t *)pcm_buf, (int16_t *)pcm_buf, (g_capture_cfg.in.channel_num - 1) * frame_len);

#if defined(SPEECH_TX_2MIC_NS8)
        int16_t *in_buf = (int16_t *)pcm_buf;
        for (uint32_t i = 0; i < frame_len;i++) {
            ns8_in_ceche_buf[2*i + 0] = in_buf[frame_len*0 + i];
            ns8_in_ceche_buf[2*i + 1] = in_buf[frame_len*1 + i];
        }

        if(AEC_OUT_BUF_CHAN_NUM == 2) {
            speech_2mic_ns8_process(speech_tx_2mic_ns8_st, ns8_in_ceche_buf, (int16_t *)ref_buf, frame_len * (g_capture_cfg.in.channel_num - 1), fb_buf);
            speech_copy_int16((int16_t *)pcm_buf, fb_buf, frame_len);
        } else {
            speech_2mic_ns8_process(speech_tx_2mic_ns8_st, ns8_in_ceche_buf, (int16_t *)ref_buf, frame_len * (g_capture_cfg.in.channel_num - 1), (int16_t *)pcm_buf);
        }
#endif

#if defined(SPEECH_TX_3MIC_NS)
        for (uint32_t i = 0; i < frame_len;i++) {
            pcm_buf[i] *= 4;
            pcm_buf[i + frame_len] *= 8;
            pcm_buf[i + frame_len*2] *= 8;
        }
        speech_3mic_ns_preprocess(speech_tx_3mic_ns_st, (int16_t *)pcm_buf, (int16_t *)ref_buf, frame_len * (g_capture_cfg.in.channel_num - 1), af_out_buf);
#if defined(ANC_APP)
        app_anc_mode_t curr_mode = app_anc_get_curr_mode();
        uint8_t curr_anc_idx = get_config_index_for_anc_mode(curr_mode);
#else
        uint8_t curr_anc_idx = 0;
#endif
        if (curr_anc_idx != last_anc_idx) {
            TRACE(0, "[%s] mode: %d -> %d", __func__, last_anc_idx, curr_anc_idx);
            speech_3mic_ns_set_config(speech_tx_3mic_ns_st,&tx_3mic_ns[curr_anc_idx]);
            last_anc_idx = curr_anc_idx;
        }
        speech_3mic_ns_process(speech_tx_3mic_ns_st, (int16_t *)pcm_buf, (int16_t *)ref_buf, frame_len * (g_capture_cfg.in.channel_num - 1), fb_buf);
        arm_copy_q15(fb_buf, (int16_t *)pcm_buf, frame_len);
#endif

#if defined(SPEECH_TX_4MIC_NS)
        for(int32_t i = 0; i < frame_len; i++)
        {
            pcm_buf[MIC_CH_NUM * i + 0] *= 4;
            pcm_buf[MIC_CH_NUM * i + 1] *= 8;
            pcm_buf[MIC_CH_NUM * i + 2] *= 4;
            pcm_buf[MIC_CH_NUM * i + 3] *= 8;
        }
        speech_4mic_ns_process(speech_tx_4mic_ns_st, (int16_t *)pcm_buf, (int16_t *)ref_buf, frame_len * MIC_CH_NUM, (int16_t *)pcm_buf);
#endif

#if defined(SPEECH_TX_EQ)
        eq_process(speech_tx_eq_st, (int16_t *)pcm_buf, frame_len);
#endif

        arm_q15_to_q23((int16_t *)pcm_buf, (int32_t *)pcm_buf, (g_capture_cfg.in.channel_num - 1) * frame_len);

        for(uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_buf[i];
        }

#else
        uint16_t channel_num = 0;
        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[channel_num * frame_len + i];
        }
#endif
    }
#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_post("CALL_TX");
#endif
    return 0;
}

/***************************playback***************************/

int32_t algo_process_call_playback_open(APP_MCPP_STREAM_PCM_INFO_T *cfg)
{
    g_playback_cfg = *cfg;
    TRACE(4, "[%s] sample_rate=%d, frame_len=%d, mic_num=%d", __func__, \
                                        g_playback_cfg.in.sample_rate, \
                                        g_playback_cfg.in.algo_frame_len, \
                                        g_playback_cfg.in.channel_num);

    POSSIBLY_UNUSED int fs = g_playback_cfg.in.sample_rate;
    POSSIBLY_UNUSED int frame_size = g_playback_cfg.in.algo_frame_len;

    // Add playback algo open func
#if defined(SPEECH_RX_NS2FLOAT)
    const SpeechNs2FloatConfig rx_ns2float = {
        /*.bypass     =*/ 0,
        /*.denoise_dB =*/ -15,
        /*.banks      =*/ 64,
        /*.wdrc_enable =*/ 1,
        /*.expander_threshold =*/ -70,
        /*.expander_ratio =*/ 0.7,
    };
#endif

#if defined(SPEECH_RX_EQ)
    const EqConfig rx_eq = {
        /*.bypass =*/ 0,
        /*.gain   =*/ 0.f,
        /*.num    =*/ 1,
        /*.params =*/ {
            {IIR_BIQUARD_HPF, {{60, 0, 0.707f}}},
        },
    };
#endif

#if defined(SPEECH_RX_POST_GAIN)
    const SpeechGainConfig rx_post_gain = {
        /*.bypass     =*/ 0,
        /*.gain_dB    =*/ 6.0f,
    };
#endif

#if defined(SPEECH_RX_NS2FLOAT)
    speech_rx_ns2float_st = speech_ns2float_create_with_custom_allocator(fs, frame_size, 0, &rx_ns2float, default_allocator());
#endif

#if defined(SPEECH_RX_EQ)
    speech_rx_eq_st = eq_init_with_custom_allocator(fs, frame_size, &rx_eq, default_allocator());
#endif

#if defined(SPEECH_RX_POST_GAIN)
    speech_rx_post_gain_st = speech_gain_create(fs, frame_size, &rx_post_gain);
#endif

#if defined(CALC_MIPS_CNT_THD_MS)
    float frame_ms = (float)(g_playback_cfg.in.algo_frame_len * 1000) / g_playback_cfg.in.sample_rate;
    stream_mcps_start("CALL_RX", frame_ms, CALC_MIPS_CNT_THD_MS);
    TRACE(4, "[%s] sample rate=%d, frams us=%d, cnt_ms=%d", __func__,
                        g_playback_cfg.in.sample_rate, (int)(frame_ms * 1000), CALC_MIPS_CNT_THD_MS);
#endif
    return 0;
}

int32_t algo_process_call_playback_close(void)
{
    TRACE(1, "[%s] ...", __func__);

    // Add playback algo close func
#if defined(SPEECH_RX_POST_GAIN)
    speech_gain_destroy(speech_rx_post_gain_st);
#endif

#if defined(SPEECH_RX_EQ)
    eq_destroy(speech_rx_eq_st);
#endif

#if defined(SPEECH_RX_NS2FLOAT)
    speech_ns2float_destroy(speech_rx_ns2float_st);
#endif

#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_stop("CALL_RX");
#endif
    return 0;
}

int32_t algo_process_call_playback_set_cfg(uint8_t *cfg, uint32_t len)
{
    ASSERT(cfg != NULL, "[%s] cfg is NULL", __func__);

    // Set your algo config or tuning algo config

    return 0;
}

int32_t algo_process_call_playback_ctl(uint32_t ctl, uint8_t *ptr, uint32_t ptr_len)
{
    ASSERT(ptr != NULL, "[%s] cfg is NULL", __func__);

    // Ctrl your algo params or return algo params

    return 0;
}

MCPP_TEXT_LOC
int32_t algo_process_call_playback_process(uint8_t *in, uint8_t *out, uint32_t frame_len)
{
#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_pre("CALL_RX");
#endif

    if (g_playback_cfg.in.sample_bytes == sizeof(int16_t)){
        int16_t *pcm_in = (int16_t *)in;
        int16_t *pcm_out = (int16_t *)out;
#if 1
        // Add your 16bit algo process
#if defined(SPEECH_RX_NS2FLOAT)
        speech_ns2float_process(speech_rx_ns2float_st, pcm_in, frame_len);
#endif

#if defined(SPEECH_RX_EQ)
        eq_process(speech_rx_eq_st, pcm_in, frame_len);
#endif

#if defined(SPEECH_RX_POST_GAIN)
        speech_gain_process(speech_rx_post_gain_st, pcm_in, frame_len);
#endif

        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[i];
        }
#else
        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[i];
        }
#endif
    } else if (g_playback_cfg.in.sample_bytes == sizeof(int32_t)){
        int32_t *pcm_in = (int32_t *)in;
        int32_t *pcm_out = (int32_t *)out;
#if 1
        // Add your 24bit algo process
#if defined(SPEECH_RX_NS2FLOAT)
        speech_ns2float_process_int24(speech_rx_ns2float_st, pcm_in, frame_len);
#endif

#if defined(SPEECH_RX_EQ)
        eq_process_int24(speech_rx_eq_st, pcm_in, frame_len);
#endif

#if defined(SPEECH_RX_POST_GAIN)
        speech_gain_process_int24(speech_rx_post_gain_st, pcm_in, frame_len);
#endif

        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[i];
        }
#else
        for (uint32_t i = 0; i < frame_len; i++) {
            pcm_out[i] = pcm_in[i];
        }
#endif
    }

#if defined(CALC_MIPS_CNT_THD_MS)
    stream_mcps_run_post("CALL_RX");
#endif
    return 0;
}

const algo_process_stream_t algo_process_call_capture = {
    .open    = algo_process_call_capture_open,
    .close   = algo_process_call_capture_close,
    .set_cfg = algo_process_call_capture_set_cfg,
    .ctl     = algo_process_call_capture_ctl,
    .process = algo_process_call_capture_process,
};

const algo_process_stream_t algo_process_call_playback = {
    .open    = algo_process_call_playback_open,
    .close   = algo_process_call_playback_close,
    .set_cfg = algo_process_call_playback_set_cfg,
    .ctl     = algo_process_call_playback_ctl,
    .process = algo_process_call_playback_process,
};

APP_MCPP_ALGO_REGISTER("Call_Capture", algo_process_call_capture)
APP_MCPP_ALGO_REGISTER("Call_Playback", algo_process_call_playback)
