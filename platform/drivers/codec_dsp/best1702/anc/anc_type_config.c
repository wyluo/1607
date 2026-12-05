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

#include "cmsis.h"
#include "hal_trace.h"
#include "anc_process.h"
#include "anc_internal.h"
#include "anc_type_config.h"

static bool g_ff_coef_gain_ramping = false;
static bool g_ff1_coef_gain_ramping = false;
static bool g_ff2_coef_gain_ramping = false;
static bool g_ff3_coef_gain_ramping = false;
static bool g_fb_coef_gain_ramping = false;
static bool g_fb1_coef_gain_ramping = false;
static bool g_tt_coef_gain_ramping = false;
static bool g_mc_coef_gain_ramping = false;
static bool g_mc1_coef_gain_ramping = false;
static bool g_spkcalib_coef_gain_ramping = false;
static bool g_psap_dehowling_coef_gain_ramping = false;
static bool g_psap_eq_coef_gain_ramping = false;

/*
Type='Low Passing';
Freq=240;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
static const anc_iir_coefs   iir_coef_gain_ramp_delay1 = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

#define ANC_SET_GAIN_TIME_DELAY1  ((MS_TO_TICKS(70)))


/*
Type='Low Passing';
Freq=120;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
static const anc_iir_coefs   iir_coef_gain_ramp_delay2 = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};

#define ANC_SET_GAIN_TIME_DELAY2  ((MS_TO_TICKS(150)))


/*
Type='Low Passing';
Freq=60;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
static const anc_iir_coefs   iir_coef_gain_ramp_delay3 = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};

#define ANC_SET_GAIN_TIME_DELAY3  ((MS_TO_TICKS(300)))


/*
Type='Low Passing';
Freq=30;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/

static const anc_iir_coefs   iir_coef_gain_ramp_delay4 = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};

#define ANC_SET_GAIN_TIME_DELAY4  ((MS_TO_TICKS(550)))
/*
Type='Low Passing';
Freq=1000;
Gain=0;
Q=0.004;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/

static const anc_iir_coefs   iir_coef_gain_ramp_delay5 = {
    .coef_b={            2950,         5900,         2950},
    .coef_a={134217728,    -88138077,    -46067851},
};

#define ANC_SET_GAIN_TIME_DELAY5  ((MS_TO_TICKS(900)))


/*
Type='Low Passing';
Freq=1000;
Gain=0;
Q=0.003;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/

static const anc_iir_coefs   iir_coef_gain_ramp_delay6 = {
    .coef_b={            2410,         4821,         2410},
    .coef_a={134217728,    -72015762,    -62192325},
};

#define ANC_SET_GAIN_TIME_DELAY6  ((MS_TO_TICKS(1200)))

/*
Type='Low Passing';
Freq=1000;
Gain=0;
Q=0.002;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/

static const anc_iir_coefs   iir_coef_gain_ramp_delay7 = {
    .coef_b={            1765,         3529,         1765},
    .coef_a={134217728,    -52726267,    -81484402},
};

#define ANC_SET_GAIN_TIME_DELAY7  ((MS_TO_TICKS(1800)))


/*
Type='Low Passing';
Freq=1000;
Gain=0;
Q=0.00175;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/

static const anc_iir_coefs   iir_coef_gain_ramp_delay8 = {
    .coef_b={            1583,         3166,         1583},
    .coef_a={134217728,    -47296900,    -86914496},
};

#define ANC_SET_GAIN_TIME_DELAY8  ((MS_TO_TICKS(2150)))

/*
Type='Low Passing';
Freq=1000;
Gain=0;
Q=0.00150;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/

static const anc_iir_coefs   iir_coef_gain_ramp_delay9 = {
    .coef_b={            1392,         2784,             1392},
    .coef_a={134217728,    -41587115,    -92625045},
};

#define ANC_SET_GAIN_TIME_DELAY9  ((MS_TO_TICKS(2500)))


/*
Type='Low Passing';
Freq=1000;
Gain=0;
Q=0.00125;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/

static const anc_iir_coefs   iir_coef_gain_ramp_delay10 = {
    .coef_b={            1191,         2381,         1191},
    .coef_a={134217728,    -35574613,    -98638352},
};

#define ANC_SET_GAIN_TIME_DELAY10  ((MS_TO_TICKS(2850)))

/*
Type='Low Passing';
Freq=1000;
Gain=0;
Q=0.001;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/

static const anc_iir_coefs   iir_coef_gain_ramp_delay11 = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};

#define ANC_SET_GAIN_TIME_DELAY11  ((MS_TO_TICKS(3200)))

#define ANC_GAIN_RAMP_DELAY   (4)  // 1.5s(4)
#if ANC_GAIN_RAMP_DELAY==1
/*
Type='Low Passing';
Freq=240;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_gain_ramp_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(70)))

#elif ANC_GAIN_RAMP_DELAY==2
/*
Type='Low Passing';
Freq=120;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_gain_ramp_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(150)))

#elif ANC_GAIN_RAMP_DELAY==3
/*
Type='Low Passing';
Freq=60;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_gain_ramp_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(300)))

#elif ANC_GAIN_RAMP_DELAY==4
/*
Type='Low Passing';
Freq=30;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_gain_ramp_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(550)))

#elif ANC_GAIN_RAMP_DELAY==5
/*
Type='Low Passing';
Freq=1000;
Gain=0;
Q=0.001;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_gain_ramp_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(3200)))
#endif

/*
Type='Low Passing';
Freq=240;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_gain_ramp_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#define ANC_SET_GAIN_CALIB_TIME  ((MS_TO_TICKS(70)))

#define ANC_LIMITER_FF_ATTACK_DELAY  (1)
#define ANC_LIMITER_FF1_ATTACK_DELAY (1)
#define ANC_LIMITER_FF2_ATTACK_DELAY (1)
#define ANC_LIMITER_FF3_ATTACK_DELAY (1)
#define ANC_LIMITER_TT_ATTACK_DELAY  (1)
#define ANC_LIMITER_FB_ATTACK_DELAY  (1)
#define ANC_LIMITER_FB1_ATTACK_DELAY (1)
#define ANC_LIMITER_MC_ATTACK_DELAY  (1)
#define ANC_LIMITER_MC1_ATTACK_DELAY (1)

#define ANC_LIMITER_DEHOWLING_ATTACK_DELAY (1)
#define ANC_LIMITER_SPKCALIB_ATTACK_DELAY  (1)

//limiter threshold, 0dB: 0x7fffff
#define ANC_LIMITER_FF_THREHOLD  (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_FF1_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_FF2_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_FF3_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_TT_THREHOLD  (0x3fffff) //(0x7fffff)
#define ANC_LIMITER_FB_THREHOLD  (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_FB1_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_MC_THREHOLD  (0x3fffff) //(0x7fffff)
#define ANC_LIMITER_MC1_THREHOLD (0x3fffff) //(0x7fffff)
#define ANC_LIMITER_DEHOWLING_THREHOLD (0x3fffff) //(0x7fffff)
#define ANC_LIMITER_SPKCALIB_THREHOLD  (0x3fffff) //(0x7fffff)

#define ANC_LIMITER_RELEASE_FF_TIME  (10) // ms
#define ANC_LIMITER_RELEASE_FF1_TIME (10) // ms
#define ANC_LIMITER_RELEASE_FF2_TIME (10) // ms
#define ANC_LIMITER_RELEASE_FF3_TIME (10) // ms
#define ANC_LIMITER_RELEASE_TT_TIME  (10) // ms
#define ANC_LIMITER_RELEASE_FB_TIME  (10) // ms
#define ANC_LIMITER_RELEASE_FB1_TIME (10) // ms
#define ANC_LIMITER_RELEASE_MC_TIME  (10) // ms
#define ANC_LIMITER_RELEASE_MC1_TIME (10) // ms

#define ANC_LIMITER_ATT_FF_TIME  (13.42f) // ms
#define ANC_LIMITER_ATT_FF1_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_FF2_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_FF3_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_TT_TIME  (13.42f) // ms
#define ANC_LIMITER_ATT_FB_TIME  (1.34f) // ms
#define ANC_LIMITER_ATT_FB1_TIME (1.34f) // ms
#define ANC_LIMITER_ATT_MC_TIME  (13.42f) // ms
#define ANC_LIMITER_ATT_MC1_TIME (13.42f) // ms

#define ANC_LIMITER_ATT_FF_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FF_TIME*100))
#define ANC_LIMITER_ATT_FF_A1 (134217728 -ANC_LIMITER_ATT_FF_B1)

#define ANC_LIMITER_RELEASE_FF_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FF_TIME*100))
#define ANC_LIMITER_RELEASE_FF_A1 (134217728-ANC_LIMITER_RELEASE_FF_B1)

POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_attack_ff = {
    .coef_b={0,    ANC_LIMITER_ATT_FF_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FF_A1,     0},
};
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_release_ff = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FF_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FF_A1,     0},
};

#define ANC_LIMITER_ATT_FF1_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FF1_TIME*100))
#define ANC_LIMITER_ATT_FF1_A1 (134217728 -ANC_LIMITER_ATT_FF1_B1)

#define ANC_LIMITER_RELEASE_FF1_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FF1_TIME*100))
#define ANC_LIMITER_RELEASE_FF1_A1 (134217728-ANC_LIMITER_RELEASE_FF1_B1)

POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_attack_ff1 = {
    .coef_b={0,    ANC_LIMITER_ATT_FF1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FF1_A1,     0},
};
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_release_ff1 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FF1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FF1_A1,     0},
};

#define ANC_LIMITER_ATT_FF2_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FF2_TIME*100))
#define ANC_LIMITER_ATT_FF2_A1 (134217728 -ANC_LIMITER_ATT_FF2_B1)

#define ANC_LIMITER_RELEASE_FF2_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FF2_TIME*100))
#define ANC_LIMITER_RELEASE_FF2_A1 (134217728-ANC_LIMITER_RELEASE_FF2_B1)

POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_attack_ff2 = {
    .coef_b={0,    ANC_LIMITER_ATT_FF2_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FF2_A1,     0},
};
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_release_ff2 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FF2_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FF2_A1,     0},
};

#define ANC_LIMITER_ATT_FF3_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FF3_TIME*100))
#define ANC_LIMITER_ATT_FF3_A1 (134217728 -ANC_LIMITER_ATT_FF3_B1)

#define ANC_LIMITER_RELEASE_FF3_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FF3_TIME*100))
#define ANC_LIMITER_RELEASE_FF3_A1 (134217728-ANC_LIMITER_RELEASE_FF3_B1)

POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_attack_ff3 = {
    .coef_b={0,    ANC_LIMITER_ATT_FF3_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FF3_A1,     0},
};
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_release_ff3 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FF3_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FF3_A1,     0},
};

#define ANC_LIMITER_ATT_TT_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_TT_TIME*100))
#define ANC_LIMITER_ATT_TT_A1 (134217728 -ANC_LIMITER_ATT_TT_B1)

#define ANC_LIMITER_RELEASE_TT_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_TT_TIME*100))
#define ANC_LIMITER_RELEASE_TT_A1 (134217728-ANC_LIMITER_RELEASE_TT_B1)

POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_attack_tt = {
    .coef_b={0,    ANC_LIMITER_ATT_TT_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_TT_A1,     0},
};
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_release_tt = {
    .coef_b={0,    ANC_LIMITER_RELEASE_TT_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_TT_A1,     0},
};

#define ANC_LIMITER_ATT_FB_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FB_TIME*100))
#define ANC_LIMITER_ATT_FB_A1 (134217728 -ANC_LIMITER_ATT_FB_B1)

#define ANC_LIMITER_RELEASE_FB_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FB_TIME*100))
#define ANC_LIMITER_RELEASE_FB_A1 (134217728-ANC_LIMITER_RELEASE_FB_B1)

POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_attack_fb = {
    .coef_b={0,    ANC_LIMITER_ATT_FB_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FB_A1,     0},
};
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_release_fb = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FB_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FB_A1,     0},
};

#define ANC_LIMITER_ATT_FB1_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FB1_TIME*100))
#define ANC_LIMITER_ATT_FB1_A1 (134217728 -ANC_LIMITER_ATT_FB1_B1)

#define ANC_LIMITER_RELEASE_FB1_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FB1_TIME*100))
#define ANC_LIMITER_RELEASE_FB1_A1 (134217728-ANC_LIMITER_RELEASE_FB1_B1)

POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_attack_fb1 = {
    .coef_b={0,    ANC_LIMITER_ATT_FB1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FB1_A1,     0},
};
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_release_fb1 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FB1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FB1_A1,     0},
};

#define ANC_LIMITER_ATT_MC_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_MC_TIME*100))
#define ANC_LIMITER_ATT_MC_A1 (134217728 -ANC_LIMITER_ATT_MC_B1)

#define ANC_LIMITER_RELEASE_MC_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_MC_TIME*100))
#define ANC_LIMITER_RELEASE_MC_A1 (134217728-ANC_LIMITER_RELEASE_MC_B1)

POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_attack_mc = {
    .coef_b={0,    ANC_LIMITER_ATT_MC_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_MC_A1,     0},
};
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_release_mc = {
    .coef_b={0,    ANC_LIMITER_RELEASE_MC_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_MC_A1,     0},
};

#define ANC_LIMITER_ATT_MC1_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_MC1_TIME*100))
#define ANC_LIMITER_ATT_MC1_A1 (134217728 -ANC_LIMITER_ATT_MC1_B1)

#define ANC_LIMITER_RELEASE_MC1_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_MC1_TIME*100))
#define ANC_LIMITER_RELEASE_MC1_A1 (134217728-ANC_LIMITER_RELEASE_MC1_B1)

POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_attack_mc1 = {
    .coef_b={0,    ANC_LIMITER_ATT_MC1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_MC1_A1,     0},
};
POSSIBLY_UNUSED static const anc_iir_coefs   iir_coef_limiter_release_mc1 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_MC1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_MC1_A1,     0},
};

/*******************************data struction***********************************/
static volatile int ff_open_flag = 0;
static volatile int ff1_open_flag = 0;
static volatile int ff2_open_flag = 0;
static volatile int ff3_open_flag = 0;
static volatile int fb_open_flag = 0;
static volatile int fb1_open_flag = 0;
static volatile int tt_open_flag = 0;
static volatile int mc_open_flag = 0;
static volatile int mc1_open_flag = 0;

static volatile int max_ff_gain_l = 0;
static volatile int max_ff1_gain_l = 0;
static volatile int max_ff2_gain_l = 0;
static volatile int max_ff3_gain_l = 0;
static volatile int max_fb_gain_l = 0;
static volatile int max_fb1_gain_l = 0;
static volatile int max_tt_gain_l = 0;
static volatile int max_mc_gain_l = 0;
static volatile int max_mc1_gain_l = 0;

static volatile int ff_ramp_gain_l = 0;
static volatile int ff1_ramp_gain_l = 0;
static volatile int ff2_ramp_gain_l = 0;
static volatile int ff3_ramp_gain_l = 0;
static volatile int fb_ramp_gain_l = 0;
static volatile int fb1_ramp_gain_l = 0;
static volatile int tt_ramp_gain_l = 0;
static volatile int mc_ramp_gain_l = 0;
static volatile int mc1_ramp_gain_l = 0;

static volatile int ff_ramp_coef_l = 0;
static volatile int ff1_ramp_coef_l = 0;
static volatile int ff2_ramp_coef_l = 0;
static volatile int ff3_ramp_coef_l = 0;
static volatile int fb_ramp_coef_l = 0;
static volatile int fb1_ramp_coef_l = 0;
static volatile int tt_ramp_coef_l = 0;
static volatile int mc_ramp_coef_l = 0;
static volatile int mc1_ramp_coef_l = 0;

static volatile int max_ff_gain_r = 0;
static volatile int max_ff1_gain_r = 0;
static volatile int max_ff2_gain_r = 0;
static volatile int max_ff3_gain_r = 0;
static volatile int max_fb_gain_r = 0;
static volatile int max_fb1_gain_r = 0;
static volatile int max_mc_gain_r = 0;
static volatile int max_mc1_gain_r = 0;

static volatile int ff_ramp_gain_r = 0;
static volatile int ff1_ramp_gain_r = 0;
static volatile int ff2_ramp_gain_r = 0;
static volatile int ff3_ramp_gain_r = 0;
static volatile int fb_ramp_gain_r = 0;
static volatile int fb1_ramp_gain_r = 0;
static volatile int mc_ramp_gain_r = 0;
static volatile int mc1_ramp_gain_r = 0;

static volatile int ff_ramp_coef_r = 0;
static volatile int ff1_ramp_coef_r = 0;
static volatile int ff2_ramp_coef_r = 0;
static volatile int ff3_ramp_coef_r = 0;
static volatile int fb_ramp_coef_r = 0;
static volatile int fb1_ramp_coef_r = 0;
static volatile int mc_ramp_coef_r = 0;
static volatile int mc1_ramp_coef_r = 0;

static volatile int max_tt_gain_r = 0;
static volatile int tt_ramp_gain_r = 0;
static volatile int tt_ramp_coef_r = 0;

static volatile bool anc_ff_tws_route_r_to_l = false;
static volatile bool anc_ff1_tws_route_r_to_l = false;
static volatile bool anc_ff2_tws_route_r_to_l = false;
static volatile bool anc_ff3_tws_route_r_to_l = false;
static volatile bool anc_tt_tws_route_r_to_l = false;
static volatile bool anc_fb_tws_route_r_to_l = false;
static volatile bool anc_mc_tws_route_r_to_l = false;
static volatile bool anc_fb1_tws_route_r_to_l = false;
static volatile bool anc_mc1_tws_route_r_to_l = false;

static volatile int ff_howling_gain_l =  512;
static volatile int ff1_howling_gain_l = 512;
static volatile int ff2_howling_gain_l = 512;
static volatile int ff3_howling_gain_l = 512;
static volatile int fb_howling_gain_l =  512;
static volatile int fb1_howling_gain_l = 512;
static volatile int tt_howling_gain_l =  512;
static volatile int ff_howling_gain_r =  512;
static volatile int ff1_howling_gain_r = 512;
static volatile int ff2_howling_gain_r = 512;
static volatile int ff3_howling_gain_r = 512;
static volatile int fb_howling_gain_r =  512;
static volatile int fb1_howling_gain_r = 512;
static volatile int tt_howling_gain_r =  512;

static HWTIMER_ID anc_ff_common_timer = NULL;
static HWTIMER_ID anc_ff1_common_timer = NULL;
static HWTIMER_ID anc_ff2_common_timer = NULL;
static HWTIMER_ID anc_ff3_common_timer = NULL;
static HWTIMER_ID anc_tt_common_timer = NULL;
static HWTIMER_ID anc_fb_common_timer = NULL;
static HWTIMER_ID anc_fb1_common_timer = NULL;
static HWTIMER_ID anc_mc_common_timer = NULL;
static HWTIMER_ID anc_mc1_common_timer = NULL;
static HWTIMER_ID spkcalib_common_timer = NULL;
static HWTIMER_ID psap_dehowling_common_timer = NULL;
static HWTIMER_ID psap_eq_common_timer = NULL;

static iir_parameter ff_filtes_l_old;
static anc_iir_coefs ff_limiter_att_l_old;
static anc_iir_coefs ff_limiter_rls_l_old;
static iir_parameter ff1_filtes_l_old;
static anc_iir_coefs ff1_limiter_att_l_old;
static anc_iir_coefs ff1_limiter_rls_l_old;

static iir_parameter ff2_filtes_l_old;
static anc_iir_coefs ff2_limiter_att_l_old;
static anc_iir_coefs ff2_limiter_rls_l_old;

static iir_parameter ff3_filtes_l_old;
static anc_iir_coefs ff3_limiter_att_l_old;
static anc_iir_coefs ff3_limiter_rls_l_old;

static iir_parameter fb_filtes_l_old;
static anc_iir_coefs fb_limiter_att_l_old;
static anc_iir_coefs fb_limiter_rls_l_old;

static iir_parameter fb1_filtes_l_old;
static anc_iir_coefs fb1_limiter_att_l_old;
static anc_iir_coefs fb1_limiter_rls_l_old;

static iir_parameter tt_filtes_l_old;
static anc_iir_coefs tt_limiter_att_l_old;
static anc_iir_coefs tt_limiter_rls_l_old;

static iir_parameter mc_filtes_l_old;
static anc_iir_coefs mc_limiter_att_l_old;
static anc_iir_coefs mc_limiter_rls_l_old;

static iir_parameter mc1_filtes_l_old;
static anc_iir_coefs mc1_limiter_att_l_old;
static anc_iir_coefs mc1_limiter_rls_l_old;

static int32_t g_calib_ff_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_ff1_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_ff2_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_ff3_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_fb_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_fb1_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_tt_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_mc_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_mc1_gain_l = CALIB_GAIN_INVALID;

static iir_parameter ff_filtes_r_old;
static anc_iir_coefs ff_limiter_att_r_old;
static anc_iir_coefs ff_limiter_rls_r_old;

static iir_parameter ff1_filtes_r_old;
static anc_iir_coefs ff1_limiter_att_r_old;
static anc_iir_coefs ff1_limiter_rls_r_old;

static iir_parameter ff2_filtes_r_old;
static anc_iir_coefs ff2_limiter_att_r_old;
static anc_iir_coefs ff2_limiter_rls_r_old;

static iir_parameter ff3_filtes_r_old;
static anc_iir_coefs ff3_limiter_att_r_old;
static anc_iir_coefs ff3_limiter_rls_r_old;

static iir_parameter fb_filtes_r_old;
static anc_iir_coefs fb_limiter_att_r_old;
static anc_iir_coefs fb_limiter_rls_r_old;

static iir_parameter fb1_filtes_r_old;
static anc_iir_coefs fb1_limiter_att_r_old;
static anc_iir_coefs fb1_limiter_rls_r_old;

static iir_parameter mc_filtes_r_old;
static anc_iir_coefs mc_limiter_att_r_old;
static anc_iir_coefs mc_limiter_rls_r_old;


static iir_parameter mc1_filtes_r_old;
static anc_iir_coefs mc1_limiter_att_r_old;
static anc_iir_coefs mc1_limiter_rls_r_old;

static int32_t g_calib_ff_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_ff1_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_ff2_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_ff3_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_tt_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_fb_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_fb1_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_mc_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_mc1_gain_r = CALIB_GAIN_INVALID;

static iir_parameter tt_filtes_r_old;
static anc_iir_coefs tt_limiter_att_r_old;
static anc_iir_coefs tt_limiter_rls_r_old;

static struct_anc_cfg  anc_cfg_coef_new;
static struct_anc_cfg  anc_cfg_coef;

static int anc_switching_coef_delay_ff = 0;
static int anc_switching_gain_delay_ff = 0;
static int anc_switching_coef_delay_ff1 = 0;
static int anc_switching_gain_delay_ff1 = 0;
static int anc_switching_coef_delay_ff2 = 0;
static int anc_switching_gain_delay_ff2 = 0;
static int anc_switching_coef_delay_ff3 = 0;
static int anc_switching_gain_delay_ff3 = 0;
static int anc_switching_coef_delay_fb = 0;
static int anc_switching_gain_delay_fb = 0;
static int anc_switching_coef_delay_fb1 = 0;
static int anc_switching_gain_delay_fb1 = 0;
static int anc_switching_coef_delay_tt = 0;
static int anc_switching_gain_delay_tt = 0;
static int anc_switching_coef_delay_mc = 0;
static int anc_switching_gain_delay_mc = 0;
static int anc_switching_coef_delay_mc1 = 0;
static int anc_switching_gain_delay_mc1 = 0;

static volatile bool anc_ff_using_flag = 0;
static volatile bool anc_ff1_using_flag = 0;
static volatile bool anc_ff2_using_flag = 0;
static volatile bool anc_ff3_using_flag = 0;
static volatile bool anc_tt_using_flag = 0;
static volatile bool anc_fb_using_flag = 0;
static volatile bool anc_fb1_using_flag = 0;
static volatile bool anc_mc_using_flag = 0;
static volatile bool anc_mc1_using_flag = 0;

static volatile bool anc_ff_reserve_flag = 0;
static volatile bool anc_ff1_reserve_flag = 0;
static volatile bool anc_ff2_reserve_flag = 0;
static volatile bool anc_ff3_reserve_flag = 0;
static volatile bool anc_tt_reserve_flag = 0;
static volatile bool anc_fb_reserve_flag = 0;
static volatile bool anc_fb1_reserve_flag = 0;
static volatile bool anc_mc_reserve_flag = 0;
static volatile bool anc_mc1_reserve_flag = 0;

static volatile bool psap_dehowling_using_flag = 0;
static volatile bool psap_dehowling_reserve_flag = 0;
static int psap_dehowling_switching_coef_delay = 0;
static int psap_dehowling_switching_gain_delay = 0;
static iir_parameter psap_dehowling_filtes_l_old;
static dehowling_config psap_dehowling_cfg_new;
static dehowling_config psap_dehowling_cfg;
static volatile int max_psap_dehowling_gain_l = 0;
static volatile int psap_dehowling_open_flag = 0;
static volatile int psap_dehowling_ramp_gain_l = 0;
static volatile int psap_dehowling_ramp_coef_l = 0;

static volatile bool spkcalib_using_flag = 0;
static volatile bool spkcalib_reserve_flag = 0;
static int spkcalib_switching_coef_delay = 0;
static int spkcalib_switching_gain_delay = 0;
static iir_parameter spkcalib_filtes_l_old;
static struct_spkcalib_cfg spkcalib_cfg_new;
static struct_spkcalib_cfg spkcalib_cfg;
static volatile int max_spkcalib_gain_l = 0;
static volatile int spkcalib_open_flag = 0;
static volatile int spkcalib_ramp_coef_l = 0;
static volatile int spkcalib_ramp_gain_l = 0;

static volatile bool psap_eq_using_flag = 0;
static volatile bool psap_eq_reserve_flag = 0;
static int psap_eq_switching_coef_delay = 0;
static int psap_eq_switching_gain_delay = 0;
static iir_parameter psap_eq_filtes_l_old;
static struct_psap_eq_cfg psap_eq_cfg_new;
static struct_psap_eq_cfg psap_eq_cfg;
static volatile int max_psap_eq_gain_l = 0;
static volatile int psap_eq_open_flag = 0;
static volatile int psap_eq_ramp_gain_l = 0;
static volatile int psap_eq_ramp_coef_l = 0;

 /* 
    anc_xx_ch_map can be configured separately

   -AUD_CHANNEL_MAP_CH0: config L ch;
   -AUD_CHANNEL_MAP_CH1: config R ch;
   -AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1: config L&R ch;
*/
static volatile int anc_ff_ch_map =  AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
static volatile int anc_ff1_ch_map = AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
static volatile int anc_ff2_ch_map = AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
static volatile int anc_ff3_ch_map = AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
static volatile int anc_tt_ch_map =  AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
static volatile int anc_fb_ch_map =  AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
static volatile int anc_fb1_ch_map = AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
static volatile int anc_mc_ch_map =  AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
static volatile int anc_mc1_ch_map = AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;

static volatile int spkcalib_ch_map =       AUD_CHANNEL_MAP_CH0;
static volatile int psap_dehowling_ch_map = AUD_CHANNEL_MAP_CH0;
static volatile int psap_eq_ch_map =        AUD_CHANNEL_MAP_CH0;

static const anc_type_iir_desc_group_t ff_desc_group = {
    .type = ANC_FEEDFORWARD,
    .init_common_l = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR0,
        .gaincal_ext_bypass = CODEC_CODEC_IIR0_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR0_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_sel_bit = CODEC_CODEC_IIR0_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR0_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR0_ENABLE,
        .count_val = IIR_FF_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR0,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_0),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_ff,
        .limiter_release = &iir_coef_limiter_release_ff,
        .limiter_attack_old = &ff_limiter_att_l_old,
        .limiter_release_old = &ff_limiter_rls_l_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_248),
        .lmt_bypass_bit = CODEC_CODEC_IIR0_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_25C),
        .lmt_th_update_bit = CODEC_CODEC_IIR0_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_31C),
        .lmt_th_mask = CODEC_CODEC_IIR0_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR0_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FF_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_300),
        .lmt_la_delay_mask = CODEC_CODEC_IIR0_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR0_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FF_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .init_common_r = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR2,
        .gaincal_ext_bypass = CODEC_CODEC_IIR2_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR2_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_sel_bit = CODEC_CODEC_IIR2_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR2_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR2_ENABLE,
        .count_val = IIR_FF_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR2,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_2),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_ff,
        .limiter_release = &iir_coef_limiter_release_ff,
        .limiter_attack_old = &ff_limiter_att_r_old,
        .limiter_release_old = &ff_limiter_rls_r_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_250),
        .lmt_bypass_bit = CODEC_CODEC_IIR2_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_25C),
        .lmt_th_update_bit = CODEC_CODEC_IIR2_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_324),
        .lmt_th_mask = CODEC_CODEC_IIR2_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR2_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FF_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_300),
        .lmt_la_delay_mask = CODEC_CODEC_IIR2_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR2_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FF_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .desc_l = {
        .iir_id = ANC_IIR_ID_0,
        .tag = "ff_l",
    },
    .desc_r = {
        .iir_id = ANC_IIR_ID_2,
        .tag = "ff_r",
    },
};

static const anc_type_iir_desc_group_t tt_desc_group = {
    .type = ANC_TALKTHRU,
    .init_common_l = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR1,
        .gaincal_ext_bypass = CODEC_CODEC_IIR1_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR1_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_sel_bit = CODEC_CODEC_IIR1_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR1_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR1_ENABLE,
        .count_val = IIR_TT_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR1,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_1),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_tt,
        .limiter_release = &iir_coef_limiter_release_tt,
        .limiter_attack_old = &tt_limiter_att_l_old,
        .limiter_release_old = &tt_limiter_rls_l_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_24C),
        .lmt_bypass_bit = CODEC_CODEC_IIR1_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_25C),
        .lmt_th_update_bit = CODEC_CODEC_IIR1_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_320),
        .lmt_th_mask = CODEC_CODEC_IIR1_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR1_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_TT_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_300),
        .lmt_la_delay_mask = CODEC_CODEC_IIR1_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR1_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_TT_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .init_common_r = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR3,
        .gaincal_ext_bypass = CODEC_CODEC_IIR3_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR3_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_sel_bit = CODEC_CODEC_IIR3_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR3_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR3_ENABLE,
        .count_val = IIR_TT_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR3,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_3),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_tt,
        .limiter_release = &iir_coef_limiter_release_tt,
        .limiter_attack_old = &tt_limiter_att_r_old,
        .limiter_release_old = &tt_limiter_rls_r_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_254),
        .lmt_bypass_bit = CODEC_CODEC_IIR3_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_25C),
        .lmt_th_update_bit = CODEC_CODEC_IIR3_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_328),
        .lmt_th_mask = CODEC_CODEC_IIR3_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR3_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_TT_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_300),
        .lmt_la_delay_mask = CODEC_CODEC_IIR3_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR3_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_TT_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .desc_l = {
        .iir_id = ANC_IIR_ID_1,
        .tag = "tt_l",
    },
    .desc_r = {
        .iir_id = ANC_IIR_ID_3,
        .tag = "tt_r",
    },
};

static const anc_type_iir_desc_group_t mc_desc_group = {
    .type = ANC_MUSICCANCLE,
    .init_common_l = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR5,
        .gaincal_ext_bypass = CODEC_CODEC_IIR5_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR5_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_sel_bit = CODEC_CODEC_IIR5_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR5_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR5_ENABLE,
        .count_val = IIR_MC_COUNTER,
        .notch_id = INVALID_ID,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_5),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_mc,
        .limiter_release = &iir_coef_limiter_release_mc,
        .limiter_attack_old = &mc_limiter_att_l_old,
        .limiter_release_old = &mc_limiter_rls_l_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_684),
        .lmt_bypass_bit = CODEC_CODEC_IIR5_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_25C),
        .lmt_th_update_bit = CODEC_CODEC_IIR5_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_330),
        .lmt_th_mask = CODEC_CODEC_IIR5_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR5_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_MC_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_304),
        .lmt_la_delay_mask = CODEC_CODEC_IIR5_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR5_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_MC_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .init_common_r = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR7,
        .gaincal_ext_bypass = CODEC_CODEC_IIR7_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR7_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_sel_bit = CODEC_CODEC_IIR7_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR7_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR7_ENABLE,
        .count_val = IIR_MC_COUNTER,
        .notch_id = INVALID_ID,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_7),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_mc,
        .limiter_release = &iir_coef_limiter_release_mc,
        .limiter_attack_old = &mc_limiter_att_r_old,
        .limiter_release_old = &mc_limiter_rls_r_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_68C),
        .lmt_bypass_bit = CODEC_CODEC_IIR7_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_25C),
        .lmt_th_update_bit = CODEC_CODEC_IIR7_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_338),
        .lmt_th_mask = CODEC_CODEC_IIR7_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR7_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_MC_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_304),
        .lmt_la_delay_mask = CODEC_CODEC_IIR7_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR7_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_MC_ATTACK_DELAY,
        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .desc_l = {
        .iir_id = ANC_IIR_ID_5,
        .tag = "mc_l",
    },
    .desc_r = {
        .iir_id = ANC_IIR_ID_7,
        .tag = "mc_r",
    },
};

static const anc_type_iir_desc_group_t mc1_desc_group = {
    .type = ANC_MUSICCANCLE1,
    .init_common_l = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR16,
        .gaincal_ext_bypass = CODEC_CODEC_IIR16_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR16_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR16_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR16_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR16_ENABLE,
        .count_val = IIR_MC1_COUNTER,
        .notch_id = INVALID_ID,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_16),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_mc1,
        .limiter_release = &iir_coef_limiter_release_mc1,
        .limiter_attack_old = &mc1_limiter_att_l_old,
        .limiter_release_old = &mc1_limiter_rls_l_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_940),
        .lmt_bypass_bit = CODEC_CODEC_IIR16_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR16_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A40),
        .lmt_th_mask = CODEC_CODEC_IIR16_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR16_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_MC1_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9F4),
        .lmt_la_delay_mask = CODEC_CODEC_IIR16_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR16_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_MC1_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .init_common_r = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR17,
        .gaincal_ext_bypass = CODEC_CODEC_IIR17_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR17_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR17_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR17_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR17_ENABLE,
        .count_val = IIR_MC1_COUNTER,
        .notch_id = INVALID_ID,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_17),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_mc1,
        .limiter_release = &iir_coef_limiter_release_mc1,
        .limiter_attack_old = &mc1_limiter_att_r_old,
        .limiter_release_old = &mc1_limiter_rls_r_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_944),
        .lmt_bypass_bit = CODEC_CODEC_IIR17_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR17_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A44),
        .lmt_th_mask = CODEC_CODEC_IIR17_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR17_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_MC1_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9F4),
        .lmt_la_delay_mask = CODEC_CODEC_IIR17_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR17_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_MC1_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .desc_l = {
        .iir_id = ANC_IIR_ID_16,
        .tag = "mc1_l",
    },
    .desc_r = {

        .iir_id = ANC_IIR_ID_17,
        .tag = "mc1_r",
    },
};

static const anc_type_iir_desc_group_t ff1_desc_group = {
    .type = ANC_FEEDFORWARD1,
    .init_common_l = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR8,
        .gaincal_ext_bypass = CODEC_CODEC_IIR8_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR8_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR8_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR8_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR8_ENABLE,
        .count_val = IIR_FF1_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR8,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_8),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_ff1,
        .limiter_release = &iir_coef_limiter_release_ff1,
        .limiter_attack_old = &ff1_limiter_att_l_old,
        .limiter_release_old = &ff1_limiter_rls_l_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_920),
        .lmt_bypass_bit = CODEC_CODEC_IIR8_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR8_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A20),
        .lmt_th_mask = CODEC_CODEC_IIR8_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR8_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FF1_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9EC),
        .lmt_la_delay_mask = CODEC_CODEC_IIR8_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR8_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FF1_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .init_common_r = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR12,
        .gaincal_ext_bypass = CODEC_CODEC_IIR12_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR12_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR12_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR12_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR12_ENABLE,
        .count_val = IIR_FF1_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR12,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_12),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_ff1,
        .limiter_release = &iir_coef_limiter_release_ff1,
        .limiter_attack_old = &ff1_limiter_att_r_old,
        .limiter_release_old = &ff1_limiter_rls_r_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_930),
        .lmt_bypass_bit = CODEC_CODEC_IIR12_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR12_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A30),
        .lmt_th_mask = CODEC_CODEC_IIR12_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR12_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FF1_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9F0),
        .lmt_la_delay_mask = CODEC_CODEC_IIR12_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR12_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FF1_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .desc_l = {
        .iir_id = ANC_IIR_ID_8,
        .tag = "ff1_l",
    },
    .desc_r = {

        .iir_id = ANC_IIR_ID_12,
        .tag = "ff1_r",
    },
};

static const anc_type_iir_desc_group_t ff2_desc_group = {
    .type = ANC_FEEDFORWARD2,
    .init_common_l = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR9,
        .gaincal_ext_bypass = CODEC_CODEC_IIR9_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR9_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR9_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR9_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR9_ENABLE,
        .count_val = IIR_FF2_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR9,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_9),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_ff2,
        .limiter_release = &iir_coef_limiter_release_ff2,
        .limiter_attack_old = &ff2_limiter_att_l_old,
        .limiter_release_old = &ff2_limiter_rls_l_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_924),
        .lmt_bypass_bit = CODEC_CODEC_IIR9_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR9_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A24),
        .lmt_th_mask = CODEC_CODEC_IIR9_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR9_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FF2_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9EC),
        .lmt_la_delay_mask = CODEC_CODEC_IIR9_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR9_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FF2_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .init_common_r = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR13,
        .gaincal_ext_bypass = CODEC_CODEC_IIR13_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR13_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR13_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR13_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR13_ENABLE,
        .count_val = IIR_FF2_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR13,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_13),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_ff2,
        .limiter_release = &iir_coef_limiter_release_ff2,
        .limiter_attack_old = &ff2_limiter_att_r_old,
        .limiter_release_old = &ff2_limiter_rls_r_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_934),
        .lmt_bypass_bit = CODEC_CODEC_IIR13_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR13_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A34),
        .lmt_th_mask = CODEC_CODEC_IIR13_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR13_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FF2_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9F0),
        .lmt_la_delay_mask = CODEC_CODEC_IIR13_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR13_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FF2_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .desc_l = {
        .iir_id = ANC_IIR_ID_9,
        .tag = "ff2_l",
    },
    .desc_r = {
        .iir_id = ANC_IIR_ID_13,
        .tag = "ff2_r",
    },
};

static const anc_type_iir_desc_group_t ff3_desc_group = {
    .type = ANC_FEEDFORWARD3,
    .init_common_l = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR10,
        .gaincal_ext_bypass = CODEC_CODEC_IIR10_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR10_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR10_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR10_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR10_ENABLE,
        .count_val = IIR_FF3_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR10,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_10),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_ff3,
        .limiter_release = &iir_coef_limiter_release_ff3,
        .limiter_attack_old = &ff3_limiter_att_l_old,
        .limiter_release_old = &ff3_limiter_rls_l_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_928),
        .lmt_bypass_bit = CODEC_CODEC_IIR10_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR10_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A28),
        .lmt_th_mask = CODEC_CODEC_IIR10_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR10_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FF3_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9EC),
        .lmt_la_delay_mask = CODEC_CODEC_IIR10_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR10_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FF3_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .init_common_r = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR14,
        .gaincal_ext_bypass = CODEC_CODEC_IIR14_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR14_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR14_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR14_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR14_ENABLE,
        .count_val = IIR_FF3_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR14,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_14),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_ff3,
        .limiter_release = &iir_coef_limiter_release_ff3,
        .limiter_attack_old = &ff3_limiter_att_r_old,
        .limiter_release_old = &ff3_limiter_rls_r_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_938),
        .lmt_bypass_bit = CODEC_CODEC_IIR14_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR14_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A38),
        .lmt_th_mask = CODEC_CODEC_IIR14_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR14_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FF3_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9F0),
        .lmt_la_delay_mask = CODEC_CODEC_IIR14_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR14_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FF3_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .desc_l = {
        .iir_id = ANC_IIR_ID_10,
        .tag = "ff3_l",
    },
    .desc_r = {
        .iir_id = ANC_IIR_ID_14,
        .tag = "ff3_r",
    },
};

static const anc_type_iir_desc_group_t fb_desc_group = {
    .type = ANC_FEEDBACK,
    .init_common_l = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR4,
        .gaincal_ext_bypass = CODEC_CODEC_IIR4_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR4_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_sel_bit = CODEC_CODEC_IIR4_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR4_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR4_ENABLE,
        .count_val = IIR_FB_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR4,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_4),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_fb,
        .limiter_release = &iir_coef_limiter_release_fb,
        .limiter_attack_old = &fb_limiter_att_l_old,
        .limiter_release_old = &fb_limiter_rls_l_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_680),
        .lmt_bypass_bit = CODEC_CODEC_IIR4_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_25C),
        .lmt_th_update_bit = CODEC_CODEC_IIR4_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_32C),
        .lmt_th_mask = CODEC_CODEC_IIR4_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR4_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FB_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_304),
        .lmt_la_delay_mask = CODEC_CODEC_IIR4_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR4_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FB_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .init_common_r = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR6,
        .gaincal_ext_bypass = CODEC_CODEC_IIR6_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR6_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_25C),
        .gain_ext_sel_bit = CODEC_CODEC_IIR6_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR6_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR6_ENABLE,
        .count_val = IIR_FB_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR6,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_6),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_fb,
        .limiter_release = &iir_coef_limiter_release_fb,
        .limiter_attack_old = &fb_limiter_att_r_old,
        .limiter_release_old = &fb_limiter_rls_r_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_688),
        .lmt_bypass_bit = CODEC_CODEC_IIR6_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_25C),
        .lmt_th_update_bit = CODEC_CODEC_IIR6_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_334),
        .lmt_th_mask = CODEC_CODEC_IIR6_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR6_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FB_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_304),
        .lmt_la_delay_mask = CODEC_CODEC_IIR6_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR6_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FB_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .desc_l = {
        .iir_id = ANC_IIR_ID_4,
        .tag = "fb_l",
    },
    .desc_r = {
        .iir_id = ANC_IIR_ID_6,
        .tag = "fb_r",
    },
};

static const anc_type_iir_desc_group_t fb1_desc_group = {
    .type = ANC_FEEDBACK1,
    .init_common_l = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR11,
        .gaincal_ext_bypass = CODEC_CODEC_IIR11_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR11_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR11_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR11_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR11_ENABLE,
        .count_val = IIR_FB1_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR11,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_11),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_fb1,
        .limiter_release = &iir_coef_limiter_release_fb1,
        .limiter_attack_old = &fb1_limiter_att_l_old,
        .limiter_release_old = &fb1_limiter_rls_l_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_92C),
        .lmt_bypass_bit = CODEC_CODEC_IIR11_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR11_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A2C),
        .lmt_th_mask = CODEC_CODEC_IIR11_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR11_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FB1_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9EC),
        .lmt_la_delay_mask = CODEC_CODEC_IIR11_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR11_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FB1_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .init_common_r = {
        .clk_bit = CODEC_EN_CLK_IIR_IIR15,
        .gaincal_ext_bypass = CODEC_CODEC_IIR15_GAINCAL_EXT_BYPASS,
        .gainuse_ext_bypass = CODEC_CODEC_IIR15_GAINUSE_EXT_BYPASS,
        .gain_ext_sel_reg_off = offsetof(struct CODEC_T, REG_948),
        .gain_ext_sel_bit = CODEC_CODEC_IIR15_GAIN_EXT_SEL,
        .auto_stop_bit = CODEC_CODEC_IIR15_AUTO_STOP,
        .enable_bit = CODEC_CODEC_IIR15_ENABLE,
        .count_val = IIR_FB1_COUNTER,
        .notch_id = ANC_HW_NOTCH_IIR15,
        .gain_ramp_coefs = ANC_IIR_DESC_GAIN_COEFS(ANC_IIR_ID_15),
        .gain_ramp_normal = &iir_coef_gain_ramp_normal,
        .gain_ramp_calib = &iir_coef_gain_ramp_calib,

        .limiter_attack = &iir_coef_limiter_attack_fb1,
        .limiter_release = &iir_coef_limiter_release_fb1,
        .limiter_attack_old = &fb1_limiter_att_r_old,
        .limiter_release_old = &fb1_limiter_rls_r_old,
        .lmt_bypass_reg_off = offsetof(struct CODEC_T, REG_93C),
        .lmt_bypass_bit = CODEC_CODEC_IIR15_LMT_BYPASS,
        .lmt_th_update_reg_off = offsetof(struct CODEC_T, REG_948),
        .lmt_th_update_bit = CODEC_CODEC_IIR15_LMT_TH_UPDATE,
        .lmt_th_reg_off = offsetof(struct CODEC_T, REG_A3C),
        .lmt_th_mask = CODEC_CODEC_IIR15_LMT_TH_MASK,
        .lmt_th_shift = CODEC_CODEC_IIR15_LMT_TH_SHIFT,
        .lmt_th_value = ANC_LIMITER_FB1_THREHOLD,
        .lmt_la_delay_reg_off = offsetof(struct CODEC_T, REG_9F0),
        .lmt_la_delay_mask = CODEC_CODEC_IIR15_LMT_LA_DELAY_MASK,
        .lmt_la_delay_shift = CODEC_CODEC_IIR15_LMT_LA_DELAY_SHIFT,
        .lmt_la_delay_value = ANC_LIMITER_FB1_ATTACK_DELAY,

        .exp_smooth_prepare = NULL,
        .limiter_prepare = NULL,
    },
    .desc_l = {
        .iir_id = ANC_IIR_ID_11,
        .tag = "fb1_l",
    },
    .desc_r = {
        .iir_id = ANC_IIR_ID_15,
        .tag = "fb1_r",
    },
};

static const aud_item *anc_extract_ff_l(const void *cfg)  { return &((const struct_anc_cfg *)cfg)->anc_cfg_ff_l; }
static const aud_item *anc_extract_ff_r(const void *cfg)  { return &((const struct_anc_cfg *)cfg)->anc_cfg_ff_r; }
static const aud_item *anc_extract_ff1_l(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_ff1_l; }
static const aud_item *anc_extract_ff1_r(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_ff1_r; }
static const aud_item *anc_extract_ff2_l(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_ff2_l; }
static const aud_item *anc_extract_ff2_r(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_ff2_r; }
static const aud_item *anc_extract_ff3_l(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_ff3_l; }
static const aud_item *anc_extract_ff3_r(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_ff3_r; }
static const aud_item *anc_extract_fb_l(const void *cfg)  { return &((const struct_anc_cfg *)cfg)->anc_cfg_fb_l; }
static const aud_item *anc_extract_fb_r(const void *cfg)  { return &((const struct_anc_cfg *)cfg)->anc_cfg_fb_r; }
static const aud_item *anc_extract_fb1_l(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_fb1_l; }
static const aud_item *anc_extract_fb1_r(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_fb1_r; }
static const aud_item *anc_extract_tt_l(const void *cfg)  { return &((const struct_anc_cfg *)cfg)->anc_cfg_tt_l; }
static const aud_item *anc_extract_tt_r(const void *cfg)  { return &((const struct_anc_cfg *)cfg)->anc_cfg_tt_r; }
static const aud_item *anc_extract_mc_l(const void *cfg)  { return &((const struct_anc_cfg *)cfg)->anc_cfg_mc_l; }
static const aud_item *anc_extract_mc_r(const void *cfg)  { return &((const struct_anc_cfg *)cfg)->anc_cfg_mc_r; }
static const aud_item *anc_extract_mc1_l(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_mc1_l; }
static const aud_item *anc_extract_mc1_r(const void *cfg) { return &((const struct_anc_cfg *)cfg)->anc_cfg_mc1_r; }

static const aud_item *anc_extract_spkcalib_l(const void *cfg) { return &((const struct_spkcalib_cfg *)cfg)->spkcalib_cfg_l; }
static const aud_item *anc_extract_dehowling_l(const void *cfg) { return &((const dehowling_config *)cfg)->dehowling_l; }
static const aud_item *anc_extract_psap_eq_l(const void *cfg) { return &((const struct_psap_eq_cfg *)cfg)->psap_eq_cfg_l; }

static anc_type_config_t anc_type_configs[] = {
    // Index 0: ANC_FEEDFORWARD
    {
        .type = ANC_FEEDFORWARD,
        .ch_map = &anc_ff_ch_map,
        .hw_grp = ANC_HW_GRP_FF,
        .using_flag = &anc_ff_using_flag,
        .reserve_flag = &anc_ff_reserve_flag,
        .calib_gain_l = &g_calib_ff_gain_l,
        .calib_gain_r = &g_calib_ff_gain_r,
        .cfg_new_l = &anc_cfg_coef_new.anc_cfg_ff_l,
        .cfg_new_r = &anc_cfg_coef_new.anc_cfg_ff_r,
        .cfg_l = &anc_cfg_coef.anc_cfg_ff_l,
        .cfg_r = &anc_cfg_coef.anc_cfg_ff_r,
        .common_timer = &anc_ff_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &anc_cfg_coef,
        .stable_delay = &anc_switching_gain_delay_ff,
        .switching_delay = &anc_switching_coef_delay_ff,

        .open_flag = &ff_open_flag,
        .open_bit = 1,
        .ramping_flag =  &g_ff_coef_gain_ramping,

        .max_gain_l = &max_ff_gain_l,
        .max_gain_r = &max_ff_gain_r,
        .ramp_gain_l = &ff_ramp_gain_l,
        .ramp_gain_r = &ff_ramp_gain_r,
        .ramp_coef_l = &ff_ramp_coef_l,
        .ramp_coef_r = &ff_ramp_coef_r,
        .iir_counter = IIR_FF_COUNTER,
        .howling_gain_l = &ff_howling_gain_l,
        .howling_gain_r = &ff_howling_gain_r,

        .iir_init_common_l = &ff_desc_group.init_common_l,
        .iir_init_common_r = &ff_desc_group.init_common_r,
        .iir_desc_l        = &ff_desc_group.desc_l,
        .iir_desc_r        = &ff_desc_group.desc_r,

        .mute_gain_l = {
            .reg_off = offsetof(struct CODEC_T, REG_0D4),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH0,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FF_CH0_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FF_CH0_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF_CH0,
        },
        .mute_gain_r = {
            .reg_off = offsetof(struct CODEC_T, REG_0D4),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH1,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FF_CH1_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FF_CH1_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF_CH1,
        },
        .old_item_l = &ff_filtes_l_old,
        .old_item_r = &ff_filtes_r_old,
        .extract_cfg_l = anc_extract_ff_l,
        .extract_cfg_r = anc_extract_ff_r,

        .open_post_fn = NULL,
        .close_post_fn = NULL,

        .fir_ch_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1,
        .tws_reg_mask = CODEC_CODEC_ANC_FF_TWSCH_EN,
        .tws_route_r_to_l = &anc_ff_tws_route_r_to_l,
        .is_psap_module = false,
        .runtime_cfg = {.limiter_enabled = true},

    },
    // Index 1: ANC_FEEDBACK
    {
        .type = ANC_FEEDBACK,
        .hw_grp = ANC_HW_GRP_FB,
        .ch_map = &anc_fb_ch_map,
        .using_flag = &anc_fb_using_flag,
        .reserve_flag = &anc_fb_reserve_flag,
        .calib_gain_l = &g_calib_fb_gain_l,
        .calib_gain_r = &g_calib_fb_gain_r,
        .cfg_new_l = &anc_cfg_coef_new.anc_cfg_fb_l,
        .cfg_new_r = &anc_cfg_coef_new.anc_cfg_fb_r,
        .cfg_l = &anc_cfg_coef.anc_cfg_fb_l,
        .cfg_r = &anc_cfg_coef.anc_cfg_fb_r,
        .common_timer = &anc_fb_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &anc_cfg_coef,
        .stable_delay = &anc_switching_gain_delay_fb,
        .switching_delay = &anc_switching_coef_delay_fb,

        .open_flag = &fb_open_flag,
        .open_bit = 2,
        .ramping_flag =  &g_fb_coef_gain_ramping,

        .max_gain_l = &max_fb_gain_l,
        .max_gain_r = &max_fb_gain_r,
        .ramp_gain_l = &fb_ramp_gain_l,
        .ramp_gain_r = &fb_ramp_gain_r,
        .ramp_coef_l = &fb_ramp_coef_l,
        .ramp_coef_r = &fb_ramp_coef_r,
        .iir_counter = IIR_FB_COUNTER,
        .howling_gain_l = &fb_howling_gain_l,
        .howling_gain_r = &fb_howling_gain_r,

        .iir_init_common_l = &fb_desc_group.init_common_l,
        .iir_init_common_r = &fb_desc_group.init_common_r,
        .iir_desc_l        = &fb_desc_group.desc_l,
        .iir_desc_r        = &fb_desc_group.desc_r,

        .mute_gain_l = {
            .reg_off = offsetof(struct CODEC_T, REG_0D8),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH0,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FB_CH0_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FB_CH0_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FB_CH0,
        },
        .mute_gain_r = {
            .reg_off = offsetof(struct CODEC_T, REG_0D8),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH1,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FB_CH1_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FB_CH1_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FB_CH1,
        },
        .old_item_l = &fb_filtes_l_old,
        .old_item_r = &fb_filtes_r_old,
        .extract_cfg_l = anc_extract_fb_l,
        .extract_cfg_r = anc_extract_fb_r,

        .open_post_fn = anc_ctrl_reg_open_post_fb,
        .close_post_fn = anc_ctrl_reg_close_post_fb,

        .fir_ch_map = 0, //AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1,
        .tws_reg_mask = CODEC_CODEC_ANC_FB_TWSCH_EN,
        .tws_route_r_to_l = &anc_fb_tws_route_r_to_l,
        .is_psap_module = false,
        .runtime_cfg = {.limiter_enabled = true},
    },
    // Index 2: ANC_TALKTHRU
    {
        .type = ANC_TALKTHRU,
        .hw_grp = ANC_HW_GRP_FF,
        .ch_map = &anc_tt_ch_map,
        .using_flag = &anc_tt_using_flag,
        .reserve_flag = &anc_tt_reserve_flag,
        .calib_gain_l = &g_calib_tt_gain_l,
        .calib_gain_r = &g_calib_tt_gain_r,
        .cfg_new_l = &anc_cfg_coef_new.anc_cfg_tt_l,
        .cfg_new_r = &anc_cfg_coef_new.anc_cfg_tt_r,
        .cfg_l = &anc_cfg_coef.anc_cfg_tt_l,
        .cfg_r = &anc_cfg_coef.anc_cfg_tt_r,
        .common_timer = &anc_tt_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &anc_cfg_coef,
        .stable_delay = &anc_switching_gain_delay_tt,
        .switching_delay = &anc_switching_coef_delay_tt,

        .open_flag = &tt_open_flag,
        .open_bit = 3,
        .ramping_flag =  &g_tt_coef_gain_ramping,

        .max_gain_l = &max_tt_gain_l,
        .max_gain_r = &max_tt_gain_r,
        .ramp_gain_l = &tt_ramp_gain_l,
        .ramp_gain_r = &tt_ramp_gain_r,
        .ramp_coef_l = &tt_ramp_coef_l,
        .ramp_coef_r = &tt_ramp_coef_r,
        .iir_counter = IIR_TT_COUNTER,
        .howling_gain_l = &tt_howling_gain_l,
        .howling_gain_r = &tt_howling_gain_r,

        .iir_init_common_l = &tt_desc_group.init_common_l,
        .iir_init_common_r = &tt_desc_group.init_common_r,
        .iir_desc_l        = &tt_desc_group.desc_l,
        .iir_desc_r        = &tt_desc_group.desc_r,

        .mute_gain_l = {
            .reg_off = offsetof(struct CODEC_T, REG_230),
            .update_bit = CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH0,
            .mask = CODEC_CODEC_MUTE_GAIN_COEF_TT_CH0_MASK,
            .shift = CODEC_CODEC_MUTE_GAIN_COEF_TT_CH0_SHIFT,
            .pass0_bit = CODEC_CODEC_MUTE_GAIN_PASS0_TT_CH0,
        },
        .mute_gain_r = {
            .reg_off = offsetof(struct CODEC_T, REG_230),
            .update_bit = CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH1,
            .mask = CODEC_CODEC_MUTE_GAIN_COEF_TT_CH1_MASK,
            .shift = CODEC_CODEC_MUTE_GAIN_COEF_TT_CH1_SHIFT,
            .pass0_bit = CODEC_CODEC_MUTE_GAIN_PASS0_TT_CH1,
        },
        .old_item_l = &tt_filtes_l_old,
        .old_item_r = &tt_filtes_r_old,
        .extract_cfg_l = anc_extract_tt_l,
        .extract_cfg_r = anc_extract_tt_r,

        .open_post_fn = anc_ctrl_reg_open_post_tt,
        .close_post_fn = NULL,

        .fir_ch_map = 0, //AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1,
        .tws_reg_mask = CODEC_CODEC_ANC_FF_TWSCH_EN,
        .tws_route_r_to_l = &anc_tt_tws_route_r_to_l,
        .is_psap_module = false,
        .runtime_cfg = {.limiter_enabled = true},
    },
    // Index 3: ANC_MUSICCANCLE
    {
        .type = ANC_MUSICCANCLE,
        .hw_grp = ANC_HW_GRP_MC,
        .ch_map = &anc_mc_ch_map,
        .using_flag = &anc_mc_using_flag,
        .reserve_flag = &anc_mc_reserve_flag,
        .calib_gain_l = &g_calib_mc_gain_l,
        .calib_gain_r = &g_calib_mc_gain_r,
        .cfg_new_l = &anc_cfg_coef_new.anc_cfg_mc_l,
        .cfg_new_r = &anc_cfg_coef_new.anc_cfg_mc_r,
        .cfg_l = &anc_cfg_coef.anc_cfg_mc_l,
        .cfg_r = &anc_cfg_coef.anc_cfg_mc_r,
        .common_timer = &anc_mc_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &anc_cfg_coef,
        .stable_delay = &anc_switching_gain_delay_mc,
        .switching_delay = &anc_switching_coef_delay_mc,

        .open_flag = &mc_open_flag,
        .open_bit = 4,
        .ramping_flag =  &g_mc_coef_gain_ramping,

        .max_gain_l = &max_mc_gain_l,
        .max_gain_r = &max_mc_gain_r,
        .ramp_gain_l = &mc_ramp_gain_l,
        .ramp_gain_r = &mc_ramp_gain_r,
        .ramp_coef_l = &mc_ramp_coef_l,
        .ramp_coef_r = &mc_ramp_coef_r,
        .iir_counter = IIR_MC_COUNTER,
        .howling_gain_l = NULL,
        .howling_gain_r = NULL,

        .iir_init_common_l = &mc_desc_group.init_common_l,
        .iir_init_common_r = &mc_desc_group.init_common_r,
        .iir_desc_l        = &mc_desc_group.desc_l,
        .iir_desc_r        = &mc_desc_group.desc_r,

        .mute_gain_l = {
            .reg_off = offsetof(struct CODEC_T, REG_234),
            .update_bit = CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH0,
            .mask = CODEC_CODEC_MUTE_GAIN_COEF_MM_CH0_MASK,
            .shift = CODEC_CODEC_MUTE_GAIN_COEF_MM_CH0_SHIFT,
            .pass0_bit = CODEC_CODEC_MUTE_GAIN_PASS0_MM_CH0,
        },
        .mute_gain_r = {
            .reg_off = offsetof(struct CODEC_T, REG_234),
            .update_bit = CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH1,
            .mask = CODEC_CODEC_MUTE_GAIN_COEF_MM_CH1_MASK,
            .shift = CODEC_CODEC_MUTE_GAIN_COEF_MM_CH1_SHIFT,
            .pass0_bit = CODEC_CODEC_MUTE_GAIN_PASS0_MM_CH1,
        },
        .old_item_l = &mc_filtes_l_old,
        .old_item_r = &mc_filtes_r_old,
        .extract_cfg_l = anc_extract_mc_l,
        .extract_cfg_r = anc_extract_mc_r,

        .open_post_fn = anc_ctrl_reg_open_post_mc,
        .close_post_fn = anc_ctrl_reg_close_post_mc,

        .fir_ch_map = AUD_CHANNEL_MAP_CH0,
        .tws_reg_mask = CODEC_CODEC_ANC_FB_TWSCH_EN,
        .tws_route_r_to_l = &anc_mc_tws_route_r_to_l,
        .is_psap_module = false,
        .runtime_cfg = {.limiter_enabled = true},
    },
    // Index 9: ANC_FEEDFORWARD1
    {
        .type = ANC_FEEDFORWARD1,
        .hw_grp = ANC_HW_GRP_FF,
        .ch_map = &anc_ff1_ch_map,
        .using_flag = &anc_ff1_using_flag,
        .reserve_flag = &anc_ff1_reserve_flag,
        .calib_gain_l = &g_calib_ff1_gain_l,
        .calib_gain_r = &g_calib_ff1_gain_r,
        .cfg_new_l = &anc_cfg_coef_new.anc_cfg_ff1_l,
        .cfg_new_r = &anc_cfg_coef_new.anc_cfg_ff1_r,
        .cfg_l = &anc_cfg_coef.anc_cfg_ff1_l,
        .cfg_r = &anc_cfg_coef.anc_cfg_ff1_r,
        .common_timer = &anc_ff1_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &anc_cfg_coef,
        .stable_delay = &anc_switching_gain_delay_ff1,
        .switching_delay = &anc_switching_coef_delay_ff1,

        .open_flag = &ff1_open_flag,
        .open_bit = 7,
        .ramping_flag =  &g_ff1_coef_gain_ramping,

        .max_gain_l = &max_ff1_gain_l,
        .max_gain_r = &max_ff1_gain_r,
        .ramp_gain_l = &ff1_ramp_gain_l,
        .ramp_gain_r = &ff1_ramp_gain_r,
        .ramp_coef_l = &ff1_ramp_coef_l,
        .ramp_coef_r = &ff1_ramp_coef_r,
        .iir_counter = IIR_FF1_COUNTER,
        .howling_gain_l = &ff1_howling_gain_l,
        .howling_gain_r = &ff1_howling_gain_r,

        .iir_init_common_l = &ff1_desc_group.init_common_l,
        .iir_init_common_r = &ff1_desc_group.init_common_r,
        .iir_desc_l        = &ff1_desc_group.desc_l,
        .iir_desc_r        = &ff1_desc_group.desc_r,

        .mute_gain_l = {
            .reg_off = offsetof(struct CODEC_T, REG_8E0),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH0,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FF1_CH0_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FF1_CH0_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF1_CH0,
        },
        .mute_gain_r = {
            .reg_off = offsetof(struct CODEC_T, REG_8E0),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH1,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FF1_CH1_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FF1_CH1_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF1_CH1,
        },
        .old_item_l = &ff1_filtes_l_old,
        .old_item_r = &ff1_filtes_r_old,
        .extract_cfg_l = anc_extract_ff1_l,
        .extract_cfg_r = anc_extract_ff1_r,

        .fir_ch_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1,
        .tws_reg_mask = CODEC_CODEC_ANC_FF_TWSCH_EN,
        .tws_route_r_to_l = &anc_ff1_tws_route_r_to_l,
        .is_psap_module = false,
        .runtime_cfg = {.limiter_enabled = true},
    },
    // Index 10: ANC_FEEDFORWARD2
    {
        .type = ANC_FEEDFORWARD2,
        .hw_grp = ANC_HW_GRP_FF,
        .ch_map = &anc_ff2_ch_map,
        .using_flag = &anc_ff2_using_flag,
        .reserve_flag = &anc_ff2_reserve_flag,
        .calib_gain_l = &g_calib_ff2_gain_l,
        .calib_gain_r = &g_calib_ff2_gain_r,
        .cfg_new_l = &anc_cfg_coef_new.anc_cfg_ff2_l,
        .cfg_new_r = &anc_cfg_coef_new.anc_cfg_ff2_r,
        .cfg_l = &anc_cfg_coef.anc_cfg_ff2_l,
        .cfg_r = &anc_cfg_coef.anc_cfg_ff2_r,
        .common_timer = &anc_ff2_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &anc_cfg_coef,
        .stable_delay = &anc_switching_gain_delay_ff2,
        .switching_delay = &anc_switching_coef_delay_ff2,

        .open_flag = &ff2_open_flag,
        .open_bit = 8,
        .ramping_flag =  &g_ff2_coef_gain_ramping,

        .max_gain_l = &max_ff2_gain_l,
        .max_gain_r = &max_ff2_gain_r,
        .ramp_gain_l = &ff2_ramp_gain_l,
        .ramp_gain_r = &ff2_ramp_gain_r,
        .ramp_coef_l = &ff2_ramp_coef_l,
        .ramp_coef_r = &ff2_ramp_coef_r,
        .iir_counter = IIR_FF2_COUNTER,
        .howling_gain_l = &ff2_howling_gain_l,
        .howling_gain_r = &ff2_howling_gain_r,

        .iir_init_common_l = &ff2_desc_group.init_common_l,
        .iir_init_common_r = &ff2_desc_group.init_common_r,
        .iir_desc_l        = &ff2_desc_group.desc_l,
        .iir_desc_r        = &ff2_desc_group.desc_r,

        .mute_gain_l = {
            .reg_off = offsetof(struct CODEC_T, REG_8E4),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH0,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FF2_CH0_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FF2_CH0_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF2_CH0,
        },
        .mute_gain_r = {
            .reg_off = offsetof(struct CODEC_T, REG_8E4),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH1,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FF2_CH1_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FF2_CH1_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF2_CH1,
        },
        .old_item_l = &ff2_filtes_l_old,
        .old_item_r = &ff2_filtes_r_old,
        .extract_cfg_l = anc_extract_ff2_l,
        .extract_cfg_r = anc_extract_ff2_r,

        .fir_ch_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1,
        .tws_reg_mask = CODEC_CODEC_ANC_FF_TWSCH_EN,
        .tws_route_r_to_l = &anc_ff2_tws_route_r_to_l,
        .is_psap_module = false,
        .runtime_cfg = {.limiter_enabled = true},
    },
    // Index 11: ANC_FEEDFORWARD3
    {
        .type = ANC_FEEDFORWARD3,
        .hw_grp = ANC_HW_GRP_FF,
        .ch_map = &anc_ff3_ch_map,
        .using_flag = &anc_ff3_using_flag,
        .reserve_flag = &anc_ff3_reserve_flag,
        .calib_gain_l = &g_calib_ff3_gain_l,
        .calib_gain_r = &g_calib_ff3_gain_r,
        .cfg_new_l = &anc_cfg_coef_new.anc_cfg_ff3_l,
        .cfg_new_r = &anc_cfg_coef_new.anc_cfg_ff3_r,
        .cfg_l = &anc_cfg_coef.anc_cfg_ff3_l,
        .cfg_r = &anc_cfg_coef.anc_cfg_ff3_r,
        .common_timer = &anc_ff3_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &anc_cfg_coef,
        .stable_delay = &anc_switching_gain_delay_ff3,
        .switching_delay = &anc_switching_coef_delay_ff3,

        .open_flag = &ff3_open_flag,
        .open_bit = 9,
        .ramping_flag =  &g_ff3_coef_gain_ramping,

        .max_gain_l = &max_ff3_gain_l,
        .max_gain_r = &max_ff3_gain_r,
        .ramp_gain_l = &ff3_ramp_gain_l,
        .ramp_gain_r = &ff3_ramp_gain_r,
        .ramp_coef_l = &ff3_ramp_coef_l,
        .ramp_coef_r = &ff3_ramp_coef_r,
        .iir_counter = IIR_FF3_COUNTER,
        .howling_gain_l = &ff3_howling_gain_l,
        .howling_gain_r = &ff3_howling_gain_r,

        .iir_init_common_l = &ff3_desc_group.init_common_l,
        .iir_init_common_r = &ff3_desc_group.init_common_r,
        .iir_desc_l        = &ff3_desc_group.desc_l,
        .iir_desc_r        = &ff3_desc_group.desc_r,

        .mute_gain_l = {
            .reg_off = offsetof(struct CODEC_T, REG_8E8),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH0,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FF3_CH0_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FF3_CH0_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF3_CH0,
        },
        .mute_gain_r = {
            .reg_off = offsetof(struct CODEC_T, REG_8E8),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH1,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FF3_CH1_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FF3_CH1_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF3_CH1,
        },
        .old_item_l = &ff3_filtes_l_old,
        .old_item_r = &ff3_filtes_r_old,
        .extract_cfg_l = anc_extract_ff3_l,
        .extract_cfg_r = anc_extract_ff3_r,

        .fir_ch_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1,
        .tws_reg_mask = CODEC_CODEC_ANC_FF_TWSCH_EN,
        .tws_route_r_to_l = &anc_ff3_tws_route_r_to_l,
        .is_psap_module = false,
        .runtime_cfg = {.limiter_enabled = true},
    },
    // Index 12: ANC_FEEDBACK1
    {
        .type = ANC_FEEDBACK1,
        .hw_grp = ANC_HW_GRP_FB,
        .ch_map = &anc_fb1_ch_map,
        .using_flag = &anc_fb1_using_flag,
        .reserve_flag = &anc_fb1_reserve_flag,
        .calib_gain_l = &g_calib_fb1_gain_l,
        .calib_gain_r = &g_calib_fb1_gain_r,
        .cfg_new_l = &anc_cfg_coef_new.anc_cfg_fb1_l,
        .cfg_new_r = &anc_cfg_coef_new.anc_cfg_fb1_r,
        .cfg_l = &anc_cfg_coef.anc_cfg_fb1_l,
        .cfg_r = &anc_cfg_coef.anc_cfg_fb1_r,
        .common_timer = &anc_fb1_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &anc_cfg_coef,
        .stable_delay = &anc_switching_gain_delay_fb1,
        .switching_delay = &anc_switching_coef_delay_fb1,

        .open_flag = &fb1_open_flag,
        .open_bit = 10,
        .ramping_flag =  &g_fb1_coef_gain_ramping,

        .max_gain_l = &max_fb1_gain_l,
        .max_gain_r = &max_fb1_gain_r,
        .ramp_gain_l = &fb1_ramp_gain_l,
        .ramp_gain_r = &fb1_ramp_gain_r,
        .ramp_coef_l = &fb1_ramp_coef_l,
        .ramp_coef_r = &fb1_ramp_coef_r,
        .iir_counter = IIR_FB1_COUNTER,
        .howling_gain_l = &fb1_howling_gain_l,
        .howling_gain_r = &fb1_howling_gain_r,

        .iir_init_common_l = &fb1_desc_group.init_common_l,
        .iir_init_common_r = &fb1_desc_group.init_common_r,
        .iir_desc_l        = &fb1_desc_group.desc_l,
        .iir_desc_r        = &fb1_desc_group.desc_r,

        .mute_gain_l = {
            .reg_off = offsetof(struct CODEC_T, REG_8EC),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH0,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FB1_CH0_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FB1_CH0_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FB1_CH0,
        },
        .mute_gain_r = {
            .reg_off = offsetof(struct CODEC_T, REG_8EC),
            .update_bit = CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH1,
            .mask = CODEC_CODEC_ANC_MUTE_GAIN_FB1_CH1_MASK,
            .shift = CODEC_CODEC_ANC_MUTE_GAIN_FB1_CH1_SHIFT,
            .pass0_bit = CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FB1_CH1,
        },
        .old_item_l = &fb1_filtes_l_old,
        .old_item_r = &fb1_filtes_r_old,
        .extract_cfg_l = anc_extract_fb1_l,
        .extract_cfg_r = anc_extract_fb1_r,

        .open_post_fn = anc_ctrl_reg_open_post_fb1,
        .close_post_fn = anc_ctrl_reg_close_post_fb1,

        .fir_ch_map = 0, //AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1,
        .tws_reg_mask = CODEC_CODEC_ANC_FB_TWSCH_EN,
        .tws_route_r_to_l = &anc_fb1_tws_route_r_to_l,
        .is_psap_module = false,
        .runtime_cfg = {.limiter_enabled = true},
    },

    // Index 13: ANC_MUSICCANCLE1
    {
        .type = ANC_MUSICCANCLE1,
        .hw_grp = ANC_HW_GRP_MC,
        .ch_map = &anc_mc1_ch_map,
        .using_flag = &anc_mc1_using_flag,
        .reserve_flag = &anc_mc1_reserve_flag,
        .calib_gain_l = &g_calib_mc1_gain_l,
        .calib_gain_r = &g_calib_mc1_gain_r,
        .cfg_new_l = &anc_cfg_coef_new.anc_cfg_mc1_l,
        .cfg_new_r = &anc_cfg_coef_new.anc_cfg_mc1_r,
        .cfg_l = &anc_cfg_coef.anc_cfg_mc1_l,
        .cfg_r = &anc_cfg_coef.anc_cfg_mc1_r,
        .common_timer = &anc_mc1_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &anc_cfg_coef,
        .stable_delay = &anc_switching_gain_delay_mc1,
        .switching_delay = &anc_switching_coef_delay_mc1,

        .open_flag = &mc1_open_flag,
        .open_bit = 11,
        .ramping_flag =  &g_mc1_coef_gain_ramping,

        .max_gain_l = &max_mc1_gain_l,
        .max_gain_r = &max_mc1_gain_r,
        .ramp_gain_l = &mc1_ramp_gain_l,
        .ramp_gain_r = &mc1_ramp_gain_r,
        .ramp_coef_l = &mc1_ramp_coef_l,
        .ramp_coef_r = &mc1_ramp_coef_r,
        .iir_counter = IIR_MC1_COUNTER,
        .howling_gain_l = NULL,
        .howling_gain_r = NULL,

        .iir_init_common_l = &mc1_desc_group.init_common_l,
        .iir_init_common_r = &mc1_desc_group.init_common_r,
        .iir_desc_l        = &mc1_desc_group.desc_l,
        .iir_desc_r        = &mc1_desc_group.desc_r,

        .mute_gain_l = {
            .reg_off = offsetof(struct CODEC_T, REG_90C),
            .update_bit = CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH0,
            .mask = CODEC_CODEC_MUTE_GAIN_COEF_MM1_CH0_MASK,
            .shift = CODEC_CODEC_MUTE_GAIN_COEF_MM1_CH0_SHIFT,
            .pass0_bit = CODEC_CODEC_MUTE_GAIN_PASS0_MM1_CH0,
        },
        .mute_gain_r = {
            .reg_off = offsetof(struct CODEC_T, REG_90C),
            .update_bit = CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH1,
            .mask = CODEC_CODEC_MUTE_GAIN_COEF_MM1_CH1_MASK,
            .shift = CODEC_CODEC_MUTE_GAIN_COEF_MM1_CH1_SHIFT,
            .pass0_bit = CODEC_CODEC_MUTE_GAIN_PASS0_MM1_CH1,
        },
        .old_item_l = &mc1_filtes_l_old,
        .old_item_r = &mc1_filtes_r_old,
        .extract_cfg_l = anc_extract_mc1_l,
        .extract_cfg_r = anc_extract_mc1_r,

        .open_post_fn = anc_ctrl_reg_open_post_mc1,
        .close_post_fn = anc_ctrl_reg_close_post_mc1,

        .fir_ch_map = AUD_CHANNEL_MAP_CH0,
        .tws_reg_mask = CODEC_CODEC_ANC_FB_TWSCH_EN,
        .tws_route_r_to_l = &anc_mc1_tws_route_r_to_l,
        .is_psap_module = false,
        .runtime_cfg = {.limiter_enabled = true},
    },

    // ANC_SPKCALIB (borrow FF_R IIR)
    {
        .type = ANC_SPKCALIB,
        .hw_grp = ANC_HW_GRP_NONE,
        .ch_map = &spkcalib_ch_map,
        .using_flag = &spkcalib_using_flag,
        .reserve_flag = &spkcalib_reserve_flag,
        .calib_gain_l = &g_calib_ff_gain_l,
        .calib_gain_r = &g_calib_ff_gain_r,
        .cfg_new_l = &spkcalib_cfg_new.spkcalib_cfg_l,
        .cfg_new_r = NULL,
        .cfg_l = &spkcalib_cfg.spkcalib_cfg_l,
        .cfg_r = NULL,
        .common_timer = &spkcalib_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &spkcalib_cfg,
        .stable_delay = &spkcalib_switching_gain_delay,
        .switching_delay = &spkcalib_switching_coef_delay,

        .open_flag = &spkcalib_open_flag,
        .open_bit = 5,
        .ramping_flag = &g_spkcalib_coef_gain_ramping,

        .max_gain_l = &max_spkcalib_gain_l,
        .max_gain_r = NULL,
        .ramp_gain_l = &spkcalib_ramp_gain_l,
        .ramp_gain_r = NULL,
        .ramp_coef_l = &spkcalib_ramp_coef_l,
        .ramp_coef_r = NULL,
        .iir_counter = IIR_SPKCALIB_COUNTER,
        .howling_gain_l = NULL,
        .howling_gain_r = NULL,

        .iir_init_common_l = &ff_desc_group.init_common_r,
        .iir_init_common_r = NULL,
        .iir_desc_l        = &ff_desc_group.desc_r,
        .iir_desc_r        = NULL,

        .mute_gain_l = { 0 },
        .mute_gain_r = { 0 },

        .old_item_l = &spkcalib_filtes_l_old,
        .old_item_r = NULL,

        .extract_cfg_l = anc_extract_spkcalib_l,
        .extract_cfg_r = NULL,

        .pre_set_cfg_hook = NULL,

        .open_post_fn = anc_spkcalib_open_post,
        .close_post_fn = anc_spkcalib_close_post,

        .fir_ch_map = 0,
        .tws_reg_mask = 0,
        .tws_route_r_to_l = NULL,
        .is_psap_module = true,
        .runtime_cfg = {.limiter_enabled = true},
    },

    // ANC_DEHOWLING (borrow TT_R IIR)
    {
        .type = ANC_DEHOWLING,
        .hw_grp = ANC_HW_GRP_NONE,
        .ch_map = &psap_dehowling_ch_map,
        .using_flag = &psap_dehowling_using_flag,
        .reserve_flag = &psap_dehowling_reserve_flag,
        .calib_gain_l = &g_calib_tt_gain_l,
        .calib_gain_r = &g_calib_tt_gain_r,
        .cfg_new_l = &psap_dehowling_cfg_new.dehowling_l,
        .cfg_new_r = NULL,
        .cfg_l = &psap_dehowling_cfg.dehowling_l,
        .cfg_r = NULL,
        .common_timer = &psap_dehowling_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &psap_dehowling_cfg,
        .stable_delay = &psap_dehowling_switching_gain_delay,
        .switching_delay = &psap_dehowling_switching_coef_delay,

        .open_flag = &psap_dehowling_open_flag,
        .open_bit = 6,
        .ramping_flag = &g_psap_dehowling_coef_gain_ramping,

        .max_gain_l = &max_psap_dehowling_gain_l,
        .max_gain_r = NULL,
        .ramp_gain_l = &psap_dehowling_ramp_gain_l,
        .ramp_gain_r = NULL,
        .ramp_coef_l = &psap_dehowling_ramp_coef_l,
        .ramp_coef_r = NULL,
        .iir_counter = IIR_PSAP_DEHOWLING_COUNTER,
        .howling_gain_l = NULL,
        .howling_gain_r = NULL,

        .iir_init_common_l = &tt_desc_group.init_common_r,
        .iir_init_common_r = NULL,
        .iir_desc_l        = &tt_desc_group.desc_r,
        .iir_desc_r        = NULL,

        .mute_gain_l = { 0 },
        .mute_gain_r = { 0 },

        .old_item_l = &psap_dehowling_filtes_l_old,
        .old_item_r = NULL,

        .extract_cfg_l = anc_extract_dehowling_l,
        .extract_cfg_r = NULL,

        .pre_set_cfg_hook = anc_dehowling_pre_set_cfg,

        .open_post_fn = anc_dehowling_open_post,
        .close_post_fn = anc_dehowling_close_post,

        .fir_ch_map = 0,
        .tws_reg_mask = 0,
        .tws_route_r_to_l = NULL,
        .is_psap_module = true,
        .runtime_cfg = {.limiter_enabled = true},
    },

    // PSAP_EQ (borrow FB_R IIR6)
    {
        .type = PSAP_EQ,
        .hw_grp = ANC_HW_GRP_NONE,
        .ch_map = &psap_eq_ch_map,
        .using_flag = &psap_eq_using_flag,
        .reserve_flag = &psap_eq_reserve_flag,
        .calib_gain_l = &g_calib_fb_gain_l,
        .calib_gain_r = &g_calib_fb_gain_r,
        .cfg_new_l = &psap_eq_cfg_new.psap_eq_cfg_l,
        .cfg_new_r = NULL,
        .cfg_l = &psap_eq_cfg.psap_eq_cfg_l,
        .cfg_r = NULL,
        .common_timer = &psap_eq_common_timer,
        .timer_stage = ANC_TIMER_STAGE_IDLE,
        .cfg_base = &psap_eq_cfg,
        .stable_delay = &psap_eq_switching_gain_delay,
        .switching_delay = &psap_eq_switching_coef_delay,

        .open_flag = &psap_eq_open_flag,
        .open_bit = 12,
        .ramping_flag = &g_psap_eq_coef_gain_ramping,

        .max_gain_l = &max_psap_eq_gain_l,
        .max_gain_r = NULL,
        .ramp_gain_l = &psap_eq_ramp_gain_l,
        .ramp_gain_r = NULL,
        .ramp_coef_l = &psap_eq_ramp_coef_l,
        .ramp_coef_r = NULL,
        .iir_counter = IIR_PSAP_EQ_COUNTER,
        .howling_gain_l = NULL,
        .howling_gain_r = NULL,

        .iir_init_common_l = &fb_desc_group.init_common_r,
        .iir_init_common_r = NULL,
        .iir_desc_l        = &fb_desc_group.desc_r,
        .iir_desc_r        = NULL,

        .mute_gain_l = { 0 },
        .mute_gain_r = { 0 },

        .old_item_l = &psap_eq_filtes_l_old,
        .old_item_r = NULL,

        .extract_cfg_l = anc_extract_psap_eq_l,
        .extract_cfg_r = NULL,

        .pre_set_cfg_hook = NULL,

        .open_post_fn = anc_psap_eq_open_post,
        .close_post_fn = NULL,

        .fir_ch_map = 0,
        .tws_reg_mask = 0,
        .tws_route_r_to_l = NULL,
        .is_psap_module = true,
        .runtime_cfg = {.limiter_enabled = true},
    },
};

static const uint32_t anc_type_config_count =
    sizeof(anc_type_configs) / sizeof(anc_type_configs[0]);

uint32_t anc_type_config_get_count(void)
{
    return anc_type_config_count;
}

anc_type_config_t *anc_type_config_get_by_index(uint32_t idx)
{
    return &anc_type_configs[idx];
}

anc_type_config_t *anc_get_type_config(enum ANC_TYPE_T type)
{
    for (uint32_t i = 0; i < anc_type_config_count; i++) {
        if (anc_type_configs[i].type == type) {
            return &anc_type_configs[i];
        }
    }

    ASSERT(false, "[%s] type(0x%x) not found in anc_type_configs", __func__, type);
    return NULL;
}

static const struct {
    ANC_SWITCHING_DELAY delay;
    const anc_iir_coefs *ramp_coefs;
    int gain_delay;
    int coef_delay;
} 

anc_switching_delay_tab[] = {
    {ANC_SWITCHING_DELAY_50ms,   &iir_coef_gain_ramp_delay1,  ANC_SET_GAIN_DELAY_LONG/8, ANC_SET_GAIN_TIME_DELAY1 + ANC_SET_GAIN_DELAY_LONG/8},
    {ANC_SWITCHING_DELAY_100ms,  &iir_coef_gain_ramp_delay2,  ANC_SET_GAIN_DELAY_LONG/4, ANC_SET_GAIN_TIME_DELAY2 + ANC_SET_GAIN_DELAY_LONG/4},
    {ANC_SWITCHING_DELAY_200ms,  &iir_coef_gain_ramp_delay3,  ANC_SET_GAIN_DELAY_LONG/4, ANC_SET_GAIN_TIME_DELAY3 + ANC_SET_GAIN_DELAY_LONG/4},
    {ANC_SWITCHING_DELAY_450ms,  &iir_coef_gain_ramp_delay4,  ANC_SET_GAIN_DELAY_LONG,   ANC_SET_GAIN_TIME_DELAY4 + ANC_SET_GAIN_DELAY_LONG},
    {ANC_SWITCHING_DELAY_650ms,  &iir_coef_gain_ramp_delay5,  ANC_SET_GAIN_DELAY_LONG,   ANC_SET_GAIN_TIME_DELAY5 + ANC_SET_GAIN_DELAY_LONG},
    {ANC_SWITCHING_DELAY_850ms,  &iir_coef_gain_ramp_delay6,  ANC_SET_GAIN_DELAY_LONG,   ANC_SET_GAIN_TIME_DELAY6 + ANC_SET_GAIN_DELAY_LONG},
    {ANC_SWITCHING_DELAY_1300ms, &iir_coef_gain_ramp_delay7,  ANC_SET_GAIN_DELAY_LONG,   ANC_SET_GAIN_TIME_DELAY7 + ANC_SET_GAIN_DELAY_LONG},
    {ANC_SWITCHING_DELAY_1600ms, &iir_coef_gain_ramp_delay8,  ANC_SET_GAIN_DELAY_LONG,   ANC_SET_GAIN_TIME_DELAY8 + ANC_SET_GAIN_DELAY_LONG},
    {ANC_SWITCHING_DELAY_1900ms, &iir_coef_gain_ramp_delay9,  ANC_SET_GAIN_DELAY_LONG,   ANC_SET_GAIN_TIME_DELAY9 + ANC_SET_GAIN_DELAY_LONG},
    {ANC_SWITCHING_DELAY_2200ms, &iir_coef_gain_ramp_delay10, ANC_SET_GAIN_DELAY_LONG,   ANC_SET_GAIN_TIME_DELAY10 + ANC_SET_GAIN_DELAY_LONG},
    {ANC_SWITCHING_DELAY_2600ms, &iir_coef_gain_ramp_delay11, ANC_SET_GAIN_DELAY_LONG,   ANC_SET_GAIN_TIME_DELAY11 + ANC_SET_GAIN_DELAY_LONG},
};

void anc_type_config_get_switching_delay(ANC_SWITCHING_DELAY delay,
                                         const anc_iir_coefs **ramp_coefs,
                                         int *gain_delay, int *coef_delay)
{
    /* default: delay4 gear, same semantics as the old framework code */
    *ramp_coefs = &iir_coef_gain_ramp_delay4;
    *gain_delay = ANC_SET_GAIN_DELAY_LONG;
    *coef_delay = ANC_SET_GAIN_TIME_DELAY4 + ANC_SET_GAIN_DELAY_LONG;

    for (uint32_t i = 0;
         i < sizeof(anc_switching_delay_tab) / sizeof(anc_switching_delay_tab[0]);
         i++) {
        if (anc_switching_delay_tab[i].delay == delay) {
            *ramp_coefs = anc_switching_delay_tab[i].ramp_coefs;
            *gain_delay = anc_switching_delay_tab[i].gain_delay;
            *coef_delay = anc_switching_delay_tab[i].coef_delay;
            break;
        }
    }
}

int32_t anc_set_calib_gain(enum ANC_TYPE_T type, int32_t gain_l, int32_t gain_r)
{
    TRACE(0, "[%s] type: %d, gain_l: %d, gain_r: %d", __func__, type, gain_l, gain_r);
    // +/-6 dB
    if ((gain_l < 512 / 2) || (gain_l > 512 * 2)) {
        TRACE(0, "[%s] WARNING: Invalid gain_l: %d. Use default value", __func__, gain_l);
        gain_l = 512;
    }

    if ((gain_r < 512 / 2) || (gain_r > 512 * 2)) {
        TRACE(0, "[%s] WARNING: Invalid gain_r: %d. Use default value", __func__, gain_r);
        gain_r = 512;
    }

    if (anc_get_type_ch_map(type) & AUD_CHANNEL_MAP_CH0) {
        if (type == ANC_FEEDFORWARD) {
            g_calib_ff_gain_l = gain_l;
        } else if (type == ANC_FEEDFORWARD1) {
            g_calib_ff1_gain_l = gain_l;
        } else if (type == ANC_FEEDFORWARD2) {
            g_calib_ff2_gain_l = gain_l;
        } else if (type == ANC_FEEDFORWARD3) {
            g_calib_ff3_gain_l = gain_l;
        } else if (type == ANC_FEEDBACK) {
            g_calib_fb_gain_l = gain_l;
            g_calib_mc_gain_l = (512 * 512) / gain_l;
        } else if (type == ANC_FEEDBACK1) {
            g_calib_fb1_gain_l = gain_l;
            g_calib_mc1_gain_l = (512 * 512) / gain_l;
        } else if (type == ANC_TALKTHRU) {
            g_calib_tt_gain_l = gain_l;
        } else {
            ASSERT(0, "[%s] Invalid anc type: %d", __func__, type);
        }
    }

    if (anc_get_type_ch_map(type) & AUD_CHANNEL_MAP_CH1) {
        if (type == ANC_FEEDFORWARD) {
            g_calib_ff_gain_r = gain_r;
        } else if (type == ANC_FEEDFORWARD1) {
            g_calib_ff1_gain_r = gain_r;
        } else if (type == ANC_FEEDFORWARD2) {
            g_calib_ff2_gain_r = gain_r;
        } else if (type == ANC_FEEDFORWARD3) {
            g_calib_ff3_gain_r = gain_r;
        } else if (type == ANC_FEEDBACK) {
            g_calib_fb_gain_r = gain_r;
            g_calib_mc_gain_r = (512 * 512) / gain_r;
        } else if (type == ANC_FEEDBACK1) {
            g_calib_fb1_gain_r = gain_r;
            g_calib_mc1_gain_r = (512 * 512) / gain_r;
        } else if (type == ANC_TALKTHRU) {
            g_calib_tt_gain_r = gain_r;
        } else {
            ASSERT(0, "[%s] Invalid anc type: %d", __func__, type);
        }
    }

    return 0;
}
