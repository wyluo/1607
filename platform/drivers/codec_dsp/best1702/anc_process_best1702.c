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
/*******************************************************************************
** namer ANC filter
** description IIR and FIR filter
** version 1.0
** author xuml
** modify 2021.9.24.
*******************************************************************************/

#include <stdio.h>
#include <string.h>

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_codec)
#include "cmsis.h"
#include "hal_dma.h"
#include "hal_codec.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_cmu.h"
#include "hal_codec.h"
#include "analog.h"
#include "anc_process.h"
#include "hwtimer_list.h"
#include "hal_sysfreq.h"
#include "hal_chipid.h"
#include "system_utils.h"

/**********************************mocro**************************************/
/*
iir coefficients(b/a Q27)
b2
b1
b0
a2
a1
*/
struct _anc_iir_coefs
{
    int32_t a1 ;
    int32_t a2 ;

    int32_t b1 ;
    int32_t b2 ;
    int32_t b0 ;
};

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;

#define CODEC_EN_CLK_IIR_IIR0 (1<<0)
#define CODEC_EN_CLK_IIR_IIR1 (1<<1)
#define CODEC_EN_CLK_IIR_IIR2 (1<<2)
#define CODEC_EN_CLK_IIR_IIR3 (1<<3)
#define CODEC_EN_CLK_IIR_IIR4 (1<<4)
#define CODEC_EN_CLK_IIR_IIR5 (1<<5)
#define CODEC_EN_CLK_IIR_IIR6 (1<<6)
#define CODEC_EN_CLK_IIR_IIR7 (1<<7)
#define CODEC_EN_CLK_IIR_IIR8 (1<<8)
#define CODEC_EN_CLK_IIR_IIR9 (1<<9)
#define CODEC_EN_CLK_IIR_IIR10 (1<<10)
#define CODEC_EN_CLK_IIR_IIR11 (1<<11)
#define CODEC_EN_CLK_IIR_IIR12 (1<<12)
#define CODEC_EN_CLK_IIR_IIR13 (1<<13)
#define CODEC_EN_CLK_IIR_IIR14 (1<<14)
#define CODEC_EN_CLK_IIR_IIR15 (1<<15)
#define CODEC_EN_CLK_IIR_IIR16 (1<<16)
#define CODEC_EN_CLK_IIR_IIR17 (1<<17)

#if defined(ANC_FB_CHECK) && defined(ANC_FF_CHECK)
#error "ANC_FB_CHECK and ANC_FF_CHECK can not defined simultaneously "
#endif
#if defined(ANC_FB_CHECK) && defined(ANC_TT_CHECK)
#error "ANC_FB_CHECK and ANC_TT_CHECK can not defined simultaneously "
#endif

#if defined(ANC_TT_CHECK) && defined(ANC_FF_CHECK)
#error "ANC_TT_CHECK and ANC_FF_CHECK can not defined simultaneously "
#endif


#define IIR_COUNTER (13)

#define IIR_FF_COUNTER (13)
#define IIR_FF1_COUNTER (13)
#define IIR_FF2_COUNTER (13)
#define IIR_FF3_COUNTER (13)

#if defined(AUDIO_ANC_TT_HW)
#define IIR_TT_COUNTER (13)
#else
#define IIR_TT_COUNTER (0)
#endif

#define IIR_FB_COUNTER (13)
#define IIR_FB1_COUNTER (13)

#if defined(AUDIO_ANC_FB_MC_HW)
#define IIR_MC_COUNTER (13)
#else
#define IIR_MC_COUNTER (0)
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
#define IIR_MC1_COUNTER (13)
#else
#define IIR_MC1_COUNTER (0)
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
#define IIR_SPKCALIB_COUNTER (13)
#else
#define IIR_SPKCALIB_COUNTER (0)
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
#define IIR_PSAP_DEHOWLING_COUNTER (13)
#else
#define IIR_PSAP_DEHOWLING_COUNTER (0)
#endif

#if defined(AUDIO_PSAP_EQ_HW)
#define IIR_PSAP_EQ_COUNTER (13)
#else
#define IIR_PSAP_EQ_COUNTER (0)
#endif

#if defined(FREEMAN_ENABLED_STERO)
#define ANC_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#else
#define ANC_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0)
#endif
// #define AUDIO_ANC_768K_MODE

#if defined(AUDIO_PSAP_DEHOWLING_HW) || defined(AUDIO_PSAP_EQ_HW)
#undef ANC_AUD_OUTPUT_PATH_SPEAKER_DEV
#define ANC_AUD_OUTPUT_PATH_SPEAKER_DEV  (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1)
#endif

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) != 0) && (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV == (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1))
#error "This AUD_SECTION_STRUCT_VERSION has not right ch!"
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
#define FIR_LEN (128)
#else
#define FIR_LEN (472)
#endif

typedef struct _iir_parameter
{
    int32_t total_gain;

    uint16_t iir_bypass_flag;
    uint16_t iir_counter;

    anc_iir_coefs iir_coef[IIR_COUNTER];

} iir_parameter;


#define GAIN_Q (9)

//#define AUDIO_ANC_FIR_HW
// #define AUDIO_ANC_TT_CH1_AS_TWS

#define CALIB_GAIN_Q (1<<12)
#define FIXED_COEF_Q (1<<27)
#define ANC_GAIN_RAMP_THRESHLD (40)
#define ANC_GAIN_RAMP_GAIN_PRE (ANC_GAIN_RAMP_THRESHLD + 10)
#define ANC_GAIN_RAMP_ZERO (10)
#define ANC_GAIN_RAMP_BURST_THRESHLD (ANC_GAIN_RAMP_THRESHLD*10000)
#define ANC_FAST_CALIB_MODE

#define ANC_IIR_LINEAR_SMOOTH_MODE
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
#define ANC_LINEAR_SMOOTH_CHECK
#endif

#ifdef AUDIO_ANC_FIR_HW
#define ANC_FIR_WITH_FADE
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW) && defined(AUDIO_ANC_FIR_HW)
#error "AUDIO_PSAP_DEHOWLING_HW and AUDIO_ANC_FIR_HW can not defined simultaneously "
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW) && defined(AUDIO_ANC_SPKCALIB_HW)
#error "AUDIO_PSAP_DEHOWLING_HW and AUDIO_ANC_SPKCALIB_HW can not defined simultaneously "
#endif

#define FIXED_GAIN_RAMP_Q (1<<27)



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
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
static const anc_iir_coefs   iir_coef_gain_ramp_ff_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff1_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff2_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff3_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb1_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#if defined(AUDIO_ANC_TT_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_tt_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc1_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_dehowling_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_spkcalib_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_PSAP_EQ_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_eq_normal = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif

#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(70)))
#endif

#elif ANC_GAIN_RAMP_DELAY==2
/*
Type='Low Passing';
Freq=120;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
static const anc_iir_coefs   iir_coef_gain_ramp_ff_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff1_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff2_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff3_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb1_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};
#if defined(AUDIO_ANC_TT_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_tt_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc1_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_dehowling_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_spkcalib_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};
#endif
#if defined(AUDIO_PSAP_EQ_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_eq_normal = {
    .coef_b={129,          257,          129},
    .coef_a={134217728,   -267123699,    132906486},
};
#endif

#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(150)))
#endif

#elif ANC_GAIN_RAMP_DELAY==3
/*
Type='Low Passing';
Freq=60;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
static const anc_iir_coefs   iir_coef_gain_ramp_ff_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff1_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff2_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff3_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb1_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};
#if defined(AUDIO_ANC_TT_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_tt_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc1_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_dehowling_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_spkcalib_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};
#endif
#if defined(AUDIO_PSAP_EQ_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_eq_normal = {
    .coef_b={32,           65,           32},
    .coef_a={134217728,   -267778100,    133560501},
};
#endif
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(300)))
#endif

#elif ANC_GAIN_RAMP_DELAY==4
/*
Type='Low Passing';
Freq=30;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(550)))
#else
static const anc_iir_coefs   iir_coef_gain_ramp_ff_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff1_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff2_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff3_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb1_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};
#if defined(AUDIO_ANC_TT_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_tt_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc1_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_dehowling_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_spkcalib_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};
#endif
#if defined(AUDIO_PSAP_EQ_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_eq_normal = {
    .coef_b={            8,           16,            8},
    .coef_a={134217728,   -268106408,    133888712},
};
#endif

#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(550)))
#endif

#elif ANC_GAIN_RAMP_DELAY==5
/*
Type='Low Passing';
Freq=1000;
Gain=0;
Q=0.001;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
static const anc_iir_coefs   iir_coef_gain_ramp_ff_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff1_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff2_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff3_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb1_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};
#if defined(AUDIO_ANC_TT_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_tt_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc1_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_dehowling_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_spkcalib_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};
#endif
#if defined(AUDIO_PSAP_EQ_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_eq_normal = {
    .coef_b={            978,         1957,          978},
    .coef_a={134217728,    -29234663,   -104979151},
};
#endif
#define ANC_SET_GAIN_TIME  ((MS_TO_TICKS(3200)))
#endif
#endif

/*
Type='Low Passing';
Freq=240;
Gain=0;
Q=0.2;
[b,a]=biquad1(Freq,Gain,Q,Type,SampleRate);
*/
#ifdef ANC_FAST_CALIB_MODE
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
static const anc_iir_coefs   iir_coef_gain_ramp_ff_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff1_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff2_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_ff3_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};

static const anc_iir_coefs   iir_coef_gain_ramp_fb1_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#if defined(AUDIO_ANC_TT_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_tt_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_mc1_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_dehowling_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_spkcalib_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#if defined(AUDIO_PSAP_EQ_HW)
static const anc_iir_coefs   iir_coef_gain_ramp_psap_eq_calib = {
    .coef_b={512,         1025,          512},
    .coef_a={134217728,   -265823675,    131607997},
};
#endif
#endif
#define ANC_SET_GAIN_CALIB_TIME  ((MS_TO_TICKS(70)))
#endif


#define ANC_LIMITER_FF
#define ANC_LIMITER_FF1
#define ANC_LIMITER_FF2
#define ANC_LIMITER_FF3
#if defined(AUDIO_ANC_TT_HW)
#define ANC_LIMITER_TT
#endif
#define ANC_LIMITER_FB
#define ANC_LIMITER_FB1
#if defined(AUDIO_ANC_FB_MC_HW)
#define ANC_LIMITER_MC
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
#define ANC_LIMITER_MC1
#endif
//#define PSAP_DEHOWLING_LIMITER
//#define SPKCALIB_LIMITER
//#define PSAP_EQ_LIMITER

#define ANC_LIMITER_FF_ATTACK_DELAY (1)
#define ANC_LIMITER_FF1_ATTACK_DELAY (1)
#define ANC_LIMITER_FF2_ATTACK_DELAY (1)
#define ANC_LIMITER_FF3_ATTACK_DELAY (1)
#define ANC_LIMITER_TT_ATTACK_DELAY (1)
#define ANC_LIMITER_FB_ATTACK_DELAY (1)
#define ANC_LIMITER_FB1_ATTACK_DELAY (1)
#define ANC_LIMITER_MC_ATTACK_DELAY (1)
#define ANC_LIMITER_MC1_ATTACK_DELAY (1)

#define ANC_LIMITER_DEHOWLING_ATTACK_DELAY (1)
#define ANC_LIMITER_SPKCALIB_ATTACK_DELAY (1)

//limiter threshold, 0dB: 0x7fffff
#define ANC_LIMITER_THREHOLD (0x7fffff)
#define ANC_LIMITER_FF_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_FF1_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_FF2_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_FF3_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_TT_THREHOLD (0x3fffff) //(0x7fffff)
#define ANC_LIMITER_FB_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_FB1_THREHOLD (0x3fffff) //(0x32F52C)
#define ANC_LIMITER_MC_THREHOLD (0x3fffff) //(0x7fffff)
#define ANC_LIMITER_MC1_THREHOLD (0x3fffff) //(0x7fffff)
#define ANC_LIMITER_DEHOWLING_THREHOLD (0x3fffff) //(0x7fffff)
#define ANC_LIMITER_SPKCALIB_THREHOLD (0x3fffff) //(0x7fffff)

#define ANC_LIMITER_RELEASE_TIME (10) // ms
#define ANC_LIMITER_RELEASE_FF_TIME (10) // ms
#define ANC_LIMITER_RELEASE_FF1_TIME (10) // ms
#define ANC_LIMITER_RELEASE_FF2_TIME (10) // ms
#define ANC_LIMITER_RELEASE_FF3_TIME (10) // ms
#define ANC_LIMITER_RELEASE_TT_TIME (10) // ms
#define ANC_LIMITER_RELEASE_FB_TIME (10) // ms
#define ANC_LIMITER_RELEASE_FB1_TIME (10) // ms
#define ANC_LIMITER_RELEASE_MC_TIME (10) // ms
#define ANC_LIMITER_RELEASE_MC1_TIME (10) // ms
#define PSAP_DEHOWLING_LIMITER_RELEASE_TIME (10) // ms
#define SPKCALIB_LIMITER_RELEASE (10) // ms

#define ANC_LIMITER_ATT_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_FF_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_FF1_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_FF2_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_FF3_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_TT_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_FB_TIME (1.34f) // ms
#define ANC_LIMITER_ATT_FB1_TIME (1.34f) // ms
#define ANC_LIMITER_ATT_MC_TIME (13.42f) // ms
#define ANC_LIMITER_ATT_MC1_TIME (13.42f) // ms
#define PSAP_DEHOWLING_LIMITER_ATT_TIME (13.42f) // ms
#define SPKCALIB_LIMITER_ATT_TIME (13.42f) // ms

#define ANC_LIMITER_ATT_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_TIME*100))
#define ANC_LIMITER_ATT_A1 -(134217728 -ANC_LIMITER_ATT_B1)

#define ANC_LIMITER_RELEASE_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_TIME*100))
#define ANC_LIMITER_RELEASE_A1 -(134217728-ANC_LIMITER_RELEASE_B1)

#if defined(ANC_LIMITER_FF)
#define ANC_LIMITER_ATT_FF_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FF_TIME*100))
#define ANC_LIMITER_ATT_FF_A1 (134217728 -ANC_LIMITER_ATT_FF_B1)

#define ANC_LIMITER_RELEASE_FF_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FF_TIME*100))
#define ANC_LIMITER_RELEASE_FF_A1 (134217728-ANC_LIMITER_RELEASE_FF_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_ff = {
    .coef_b={0,    ANC_LIMITER_ATT_FF_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FF_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_ff = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FF_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FF_A1,     0},
};
#endif

#if defined(ANC_LIMITER_FF1)
#define ANC_LIMITER_ATT_FF1_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FF1_TIME*100))
#define ANC_LIMITER_ATT_FF1_A1 (134217728 -ANC_LIMITER_ATT_FF1_B1)

#define ANC_LIMITER_RELEASE_FF1_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FF1_TIME*100))
#define ANC_LIMITER_RELEASE_FF1_A1 (134217728-ANC_LIMITER_RELEASE_FF1_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_ff1 = {
    .coef_b={0,    ANC_LIMITER_ATT_FF1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FF1_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_ff1 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FF1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FF1_A1,     0},
};
#endif

#if defined(ANC_LIMITER_FF2)
#define ANC_LIMITER_ATT_FF2_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FF2_TIME*100))
#define ANC_LIMITER_ATT_FF2_A1 (134217728 -ANC_LIMITER_ATT_FF2_B1)

#define ANC_LIMITER_RELEASE_FF2_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FF2_TIME*100))
#define ANC_LIMITER_RELEASE_FF2_A1 (134217728-ANC_LIMITER_RELEASE_FF2_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_ff2 = {
    .coef_b={0,    ANC_LIMITER_ATT_FF2_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FF2_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_ff2 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FF2_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FF2_A1,     0},
};
#endif

#if defined(ANC_LIMITER_FF3)
#define ANC_LIMITER_ATT_FF3_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FF3_TIME*100))
#define ANC_LIMITER_ATT_FF3_A1 (134217728 -ANC_LIMITER_ATT_FF3_B1)

#define ANC_LIMITER_RELEASE_FF3_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FF3_TIME*100))
#define ANC_LIMITER_RELEASE_FF3_A1 (134217728-ANC_LIMITER_RELEASE_FF3_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_ff3 = {
    .coef_b={0,    ANC_LIMITER_ATT_FF3_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FF3_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_ff3 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FF3_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FF3_A1,     0},
};
#endif

#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
#define ANC_LIMITER_ATT_TT_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_TT_TIME*100))
#define ANC_LIMITER_ATT_TT_A1 (134217728 -ANC_LIMITER_ATT_TT_B1)

#define ANC_LIMITER_RELEASE_TT_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_TT_TIME*100))
#define ANC_LIMITER_RELEASE_TT_A1 (134217728-ANC_LIMITER_RELEASE_TT_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_tt = {
    .coef_b={0,    ANC_LIMITER_ATT_TT_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_TT_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_tt = {
    .coef_b={0,    ANC_LIMITER_RELEASE_TT_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_TT_A1,     0},
};
#endif

#if defined(ANC_LIMITER_FB)
#define ANC_LIMITER_ATT_FB_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FB_TIME*100))
#define ANC_LIMITER_ATT_FB_A1 (134217728 -ANC_LIMITER_ATT_FB_B1)

#define ANC_LIMITER_RELEASE_FB_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FB_TIME*100))
#define ANC_LIMITER_RELEASE_FB_A1 (134217728-ANC_LIMITER_RELEASE_FB_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_fb = {
    .coef_b={0,    ANC_LIMITER_ATT_FB_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FB_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_fb = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FB_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FB_A1,     0},
};
#endif

#if defined(ANC_LIMITER_FB1)
#define ANC_LIMITER_ATT_FB1_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_FB1_TIME*100))
#define ANC_LIMITER_ATT_FB1_A1 (134217728 -ANC_LIMITER_ATT_FB1_B1)

#define ANC_LIMITER_RELEASE_FB1_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_FB1_TIME*100))
#define ANC_LIMITER_RELEASE_FB1_A1 (134217728-ANC_LIMITER_RELEASE_FB1_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_fb1 = {
    .coef_b={0,    ANC_LIMITER_ATT_FB1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_FB1_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_fb1 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_FB1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_FB1_A1,     0},
};
#endif

#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
#define ANC_LIMITER_ATT_MC_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_MC_TIME*100))
#define ANC_LIMITER_ATT_MC_A1 (134217728 -ANC_LIMITER_ATT_MC_B1)

#define ANC_LIMITER_RELEASE_MC_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_MC_TIME*100))
#define ANC_LIMITER_RELEASE_MC_A1 (134217728-ANC_LIMITER_RELEASE_MC_B1)

static POSSIBLY_UNUSED const anc_iir_coefs   iir_coef_limiter_attack_mc = {
    .coef_b={0,    ANC_LIMITER_ATT_MC_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_MC_A1,     0},
};
static POSSIBLY_UNUSED const anc_iir_coefs   iir_coef_limiter_release_mc = {
    .coef_b={0,    ANC_LIMITER_RELEASE_MC_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_MC_A1,     0},
};
#endif

#if defined(ANC_LIMITER_MC1) && defined(AUDIO_ANC_FB_MC1_HW)
#define ANC_LIMITER_ATT_MC1_B1 (134217728/(uint32_t)(ANC_LIMITER_ATT_MC1_TIME*100))
#define ANC_LIMITER_ATT_MC1_A1 (134217728 -ANC_LIMITER_ATT_MC1_B1)

#define ANC_LIMITER_RELEASE_MC1_B1 (134217728/(uint32_t)(ANC_LIMITER_RELEASE_MC1_TIME*100))
#define ANC_LIMITER_RELEASE_MC1_A1 (134217728-ANC_LIMITER_RELEASE_MC1_B1)

static POSSIBLY_UNUSED const anc_iir_coefs   iir_coef_limiter_attack_mc1 = {
    .coef_b={0,    ANC_LIMITER_ATT_MC1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_ATT_MC1_A1,     0},
};
static POSSIBLY_UNUSED const anc_iir_coefs   iir_coef_limiter_release_mc1 = {
    .coef_b={0,    ANC_LIMITER_RELEASE_MC1_B1,     0},
    .coef_a={134217728,    -ANC_LIMITER_RELEASE_MC1_A1,     0},
};
#endif

#if defined(PSAP_DEHOWLING_LIMITER)
#define PSAP_DEHOWLING_LIMITER_ATT_B1 (134217728/(uint32_t)(PSAP_DEHOWLING_LIMITER_ATT_TIME*100))
#define PSAP_DEHOWLING_LIMITER_ATT_A1 (134217728 -PSAP_DEHOWLING_LIMITER_ATT_B1)

#define PSAP_DEHOWLING_LIMITER_RELEASE_B1 (134217728/(uint32_t)(PSAP_DEHOWLING_LIMITER_RELEASE_TIME*100))
#define PSAP_DEHOWLING_LIMITER_RELEASE_A1 (134217728-PSAP_DEHOWLING_LIMITER_RELEASE_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_psap_dehowling = {
    .coef_b={0,    PSAP_DEHOWLING_LIMITER_ATT_B1,     0},
    .coef_a={134217728,    -PSAP_DEHOWLING_LIMITER_ATT_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_psap_dehowling = {
    .coef_b={0,    PSAP_DEHOWLING_LIMITER_RELEASE_B1,     0},
    .coef_a={134217728,    -PSAP_DEHOWLING_LIMITER_RELEASE_A1,     0},
};
#endif

#if defined(SPKCALIB_LIMITER)
#define SPKCALIB_LIMITER_ATT_B1 (134217728/(uint32_t)(SPKCALIB_LIMITER_ATT_TIME*100))
#define SPKCALIB_LIMITER_ATT_A1 (134217728 -SPKCALIB_LIMITER_ATT_B1)

#define SPKCALIB_LIMITER_RELEASE_B1 (134217728/(uint32_t)(SPKCALIB_LIMITER_RELEASE*100))
#define SPKCALIB_LIMITER_RELEASE_A1 (134217728-SPKCALIB_LIMITER_RELEASE_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_spkcalib = {
    .coef_b={0,    SPKCALIB_LIMITER_ATT_B1,     0},
    .coef_a={134217728,    -SPKCALIB_LIMITER_ATT_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_spkcalib = {
    .coef_b={0,    SPKCALIB_LIMITER_RELEASE_B1,     0},
    .coef_a={134217728,    -SPKCALIB_LIMITER_RELEASE_A1,     0},
};
#endif
#if defined(PSAP_EQ_LIMITER)
#define PSAP_EQ_LIMITER_ATT_B1 (134217728/(uint32_t)(PSAP_DEHOWLING_LIMITER_ATT_TIME*100))
#define PSAP_DEHOWLING_LIMITER_ATT_A1 (134217728 -PSAP_DEHOWLING_LIMITER_ATT_B1)

#define PSAP_DEHOWLING_LIMITER_RELEASE_B1 (134217728/(uint32_t)(PSAP_DEHOWLING_LIMITER_RELEASE_TIME*100))
#define PSAP_DEHOWLING_LIMITER_RELEASE_A1 (134217728-PSAP_DEHOWLING_LIMITER_RELEASE_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_psap_eq = {
    .coef_b={0,    PSAP_DEHOWLING_LIMITER_ATT_B1,     0},
    .coef_a={134217728,    -PSAP_DEHOWLING_LIMITER_ATT_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_psap_eq = {
    .coef_b={0,    PSAP_DEHOWLING_LIMITER_RELEASE_B1,     0},
    .coef_a={134217728,    -PSAP_DEHOWLING_LIMITER_RELEASE_A1,     0},
};
#endif



#if defined(AUDIO_PSAP_DEHOWLING_HW)
#define FIR_DEHOWLING_ORDERS (220)
const static int32_t POSSIBLY_UNUSED fir_dehowling_coef_linear[FIR_DEHOWLING_ORDERS] = {
    32767*256,
};
const static int32_t POSSIBLY_UNUSED fir_dehowling_coef_minimun[FIR_DEHOWLING_ORDERS] = {
    114,690,2602,7618,18809,40842,79937,143256,237551,367082,531078,721303,920571,
    1103037,1236922,1289778,1235645,1062665,779177,416178,24624,-332817,-594397,
    -713622,-671643,-484018,-199252,111422,371027,516436,515175,374451,139316,
    -119999,-328283,-427271,-392682,-241049,-24020,188226,329305,357578,268937,
    97268,-97549,-250054,-311152,-264158,-129573,42941,192435,268072,246524,139326,
    -12221,-152580,-232172,-224935,-136955,-3263,125789,203351,203090,128188,9204,
    -108119,-180324,-182329,-116161,-9286,96574,161630,162963,102607,5897,-88983,
    -145996,-144924,-88523,-626,83780,132415,128034,74512,-5457,-79866,-120151,-112137,
    -60982,11603,76470,108695,97138,48224,-17299,-73082,-97738,-83014,-36468,22190,69384,
    87114,69793,25890,-26058,-65216,-76783,-57551,-16622,28784,60530,66779,46371,8741,
    -30348,-55376,-57199,-36343,-2282,30794,49860,48157,27531,-2783,-30237,-44137,-39781,
    -19975,6522,28825,38371,32175,13670,-9052,-26743,-32737,-25428,-8580,10520,24182,27385,
    19585,4623,-11101,-21336,-22447,-14659,-1691,10974,18378,18014,10621,-353,-10325,-15465,
    -14149,-7417,1653,9322,12713,10868,4957,-2363,-8120,-10215,-8165,-3145,2625,6841,8021,6000,
    1868,-2575,-5590,-6161,-4319,-1019,2324,4430,4628,3051,492,-1969,-3412,-3407,-2126,-198,1577,
    2552,2460,1468,55,-1202,-1860,-1753,-1018,-6,878,1332,1245,720,-1,-639,-978,-933,-553,12,582,
    1006,1202,1170,970,688,409,188,48,-20,-36,-28,-14,
};
static int32_t dehowling_fir_delay=0;
#endif

/*******************************data struction***********************************/

#define ANC_BASE                            ((uint32_t)CODEC_BASE)

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
//IIR 0 .(ff_l, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_ff_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1000);
volatile static struct _anc_iir_coefs *anc_ff_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1200);
volatile static struct _anc_iir_coefs *anc_gain_ff_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1000+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_ff_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1200+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FF
volatile static struct _anc_iir_coefs *anc_limiter_ff_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1000+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_ff_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1200+IIR_COUNTER*20+1*20);
#endif

#if defined(AUDIO_ANC_TT_HW)
//IIR 1 .(tt_l, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_tt_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1400);
volatile static struct _anc_iir_coefs *anc_tt_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1600);
volatile static struct _anc_iir_coefs *anc_gain_tt_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1400+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_tt_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1600+IIR_COUNTER*20);
#if defined(ANC_LIMITER_TT)
volatile static struct _anc_iir_coefs *anc_limiter_tt_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1400+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_tt_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1600+IIR_COUNTER*20+1*20);
#endif
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
//IIR 2 .(ff_r, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_ff_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1800);
volatile static struct _anc_iir_coefs *anc_ff_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1a00);
volatile static struct _anc_iir_coefs *anc_gain_ff_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1800+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_ff_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1a00+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FF
volatile static struct _anc_iir_coefs *anc_limiter_ff_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1800+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_ff_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1a00+IIR_COUNTER*20+1*20);
#endif
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
#if defined(AUDIO_ANC_TT_HW)
//IIR 3 .(tt_r, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_tt_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1c00);
volatile static struct _anc_iir_coefs *anc_tt_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1e00);
volatile static struct _anc_iir_coefs *anc_gain_tt_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1c00+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_tt_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1e00+IIR_COUNTER*20);
#if defined(ANC_LIMITER_TT)
volatile static struct _anc_iir_coefs *anc_limiter_tt_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1c00+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_tt_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x1e00+IIR_COUNTER*20+1*20);
#endif
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
//IIR 4 .(fb_l, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_fb_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2000);
volatile static struct _anc_iir_coefs *anc_fb_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2200);
volatile static struct _anc_iir_coefs *anc_gain_fb_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2000+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_fb_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2200+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FB
volatile static struct _anc_iir_coefs *anc_limiter_fb_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2000+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_fb_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2200+IIR_COUNTER*20+1*20);
#endif

#if defined(AUDIO_ANC_FB_MC_HW)
//IIR 5 .(mc_l, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_mc_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2400);
volatile static struct _anc_iir_coefs *anc_mc_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2600);
volatile static struct _anc_iir_coefs *anc_gain_mc_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2400+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_mc_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2600+IIR_COUNTER*20);
#if defined(ANC_LIMITER_MC)
volatile static struct _anc_iir_coefs *anc_limiter_mc_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2400+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_mc_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2600+IIR_COUNTER*20+1*20);
#endif
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
//IIR 6 .(fb_r, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_fb_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2800);
volatile static struct _anc_iir_coefs *anc_fb_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2a00);
volatile static struct _anc_iir_coefs *anc_gain_fb_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2800+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_fb_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2a00+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FB
volatile static struct _anc_iir_coefs *anc_limiter_fb_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2800+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_fb_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2a00+IIR_COUNTER*20+1*20);
#endif

#if defined(AUDIO_ANC_FB_MC_HW)
//IIR 7 .(mc_r, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_mc_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2c00);
volatile static struct _anc_iir_coefs *anc_mc_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2e00);
volatile static struct _anc_iir_coefs *anc_gain_mc_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2c00+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_mc_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2e00+IIR_COUNTER*20);
#if defined(ANC_LIMITER_MC)
volatile static struct _anc_iir_coefs *anc_limiter_mc_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2c00+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_mc_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x2e00+IIR_COUNTER*20+1*20);
#endif
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
//IIR 8 .(ff1_l, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_ff1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3000);
volatile static struct _anc_iir_coefs *anc_ff1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3200);
volatile static struct _anc_iir_coefs *anc_gain_ff1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3000+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_ff1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3200+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FF1
volatile static struct _anc_iir_coefs *anc_limiter_ff1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3000+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_ff1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3200+IIR_COUNTER*20+1*20);
#endif

//IIR 9 .(ff2_l, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_ff2_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3400);
volatile static struct _anc_iir_coefs *anc_ff2_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3600);
volatile static struct _anc_iir_coefs *anc_gain_ff2_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3400+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_ff2_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3600+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FF2
volatile static struct _anc_iir_coefs *anc_limiter_ff2_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3400+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_ff2_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3600+IIR_COUNTER*20+1*20);
#endif

//IIR 10 .(ff3_l, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_ff3_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3800);
volatile static struct _anc_iir_coefs *anc_ff3_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3a00);
volatile static struct _anc_iir_coefs *anc_gain_ff3_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3800+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_ff3_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3a00+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FF3
volatile static struct _anc_iir_coefs *anc_limiter_ff3_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3800+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_ff3_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3a00+IIR_COUNTER*20+1*20);
#endif

//IIR 11 .(fb1_l, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_fb1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3c00);
volatile static struct _anc_iir_coefs *anc_fb1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3e00);
volatile static struct _anc_iir_coefs *anc_gain_fb1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3c00+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_fb1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3e00+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FB1
volatile static struct _anc_iir_coefs *anc_limiter_fb1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3c00+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_fb1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x3e00+IIR_COUNTER*20+1*20);
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
//IIR 12 .(ff1_r, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_ff1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4000);
volatile static struct _anc_iir_coefs *anc_ff1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4200);
volatile static struct _anc_iir_coefs *anc_gain_ff1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4000+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_ff1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4200+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FF1
volatile static struct _anc_iir_coefs *anc_limiter_ff1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4000+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_ff1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4200+IIR_COUNTER*20+1*20);
#endif

//IIR 13 .(ff2_r, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_ff2_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4400);
volatile static struct _anc_iir_coefs *anc_ff2_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4600);
volatile static struct _anc_iir_coefs *anc_gain_ff2_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4400+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_ff2_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4600+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FF2
volatile static struct _anc_iir_coefs *anc_limiter_ff2_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4400+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_ff2_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4600+IIR_COUNTER*20+1*20);
#endif

//IIR 14 .(ff3_r, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_ff3_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4800);
volatile static struct _anc_iir_coefs *anc_ff3_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4a00);
volatile static struct _anc_iir_coefs *anc_gain_ff3_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4800+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_ff3_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4a00+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FF3
volatile static struct _anc_iir_coefs *anc_limiter_ff3_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4800+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_ff3_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4a00+IIR_COUNTER*20+1*20);
#endif

//IIR 15 .(fb1_r, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_fb1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4c00);
volatile static struct _anc_iir_coefs *anc_fb1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4e00);
volatile static struct _anc_iir_coefs *anc_gain_fb1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4c00+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_fb1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4e00+IIR_COUNTER*20);
#ifdef ANC_LIMITER_FB1
volatile static struct _anc_iir_coefs *anc_limiter_fb1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4c00+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_fb1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x4e00+IIR_COUNTER*20+1*20);
#endif
#endif

#if defined(AUDIO_ANC_FB_MC1_HW) && (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
//IIR 16 .(mc1_l, gain and limiter iir coef)
volatile static struct _anc_iir_coefs *anc_mc1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5000);
volatile static struct _anc_iir_coefs *anc_mc1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5200);
volatile static struct _anc_iir_coefs *anc_gain_mc1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5000+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_mc1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5200+IIR_COUNTER*20);
#if defined(ANC_LIMITER_MC1)
volatile static struct _anc_iir_coefs *anc_limiter_mc1_iir_coefs0_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5000+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_mc1_iir_coefs1_l = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5200+IIR_COUNTER*20+1*20);
#endif
#endif

//IIR 17 .(mc1_r, gain and limiter iir coef)
#if defined(AUDIO_ANC_FB_MC1_HW) && (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
volatile static struct _anc_iir_coefs *anc_mc1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5400);
volatile static struct _anc_iir_coefs *anc_mc1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5600);
volatile static struct _anc_iir_coefs *anc_gain_mc1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5400+IIR_COUNTER*20);
volatile static struct _anc_iir_coefs *anc_gain_mc1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5600+IIR_COUNTER*20);
#if defined(ANC_LIMITER_MC1)
volatile static struct _anc_iir_coefs *anc_limiter_mc1_iir_coefs0_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5400+IIR_COUNTER*20+1*20);
volatile static struct _anc_iir_coefs *anc_limiter_mc1_iir_coefs1_r = (volatile struct _anc_iir_coefs *)(ANC_BASE+0x5600+IIR_COUNTER*20+1*20);
#endif
#endif

#if defined(AUDIO_ANC_FIR_HW)
#define FIR_BASE_ADDR    (0x50310000)
volatile static POSSIBLY_UNUSED int32_t *anc_fir0_sample = (volatile int32_t *)(FIR_BASE_ADDR + 0x0000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir0_sample_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0x8000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir2_sample = (volatile int32_t *)(FIR_BASE_ADDR + 0x4000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir2_sample_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0xC000);

volatile static POSSIBLY_UNUSED int32_t *anc_fir0_coefs = (volatile int32_t *)(FIR_BASE_ADDR + 0x1000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir0_coefs_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0x9000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir2_coefs = (volatile int32_t *)(FIR_BASE_ADDR + 0x5000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir2_coefs_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0xD000);

volatile static POSSIBLY_UNUSED int32_t *anc_fir1_sample = (volatile int32_t *)(FIR_BASE_ADDR + 0x2000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir1_sample_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0xA000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir3_sample = (volatile int32_t *)(FIR_BASE_ADDR + 0x6000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir3_sample_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0xE000);

volatile static POSSIBLY_UNUSED int32_t *anc_fir1_coefs = (volatile int32_t *)(FIR_BASE_ADDR + 0x3000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir1_coefs_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0xB000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir3_coefs = (volatile int32_t *)(FIR_BASE_ADDR + 0x7000);
volatile static POSSIBLY_UNUSED int32_t *anc_fir3_coefs_swap = (volatile int32_t *)(FIR_BASE_ADDR + 0xF000);

volatile static uint32_t fir_sample_step = 12;
volatile static uint32_t fir_max_order = 160;
#endif

volatile static int ff_open_flag = 0;
volatile static int ff1_open_flag = 0;
volatile static int ff2_open_flag = 0;
volatile static int ff3_open_flag = 0;
volatile static int fb_open_flag = 0;
volatile static int fb1_open_flag = 0;

volatile static int tt_open_flag = 0;
volatile static int mc_open_flag = 0;
volatile static int mc1_open_flag = 0;

volatile static int fb_check_open_flag = 0;
#if defined(AUDIO_PSAP_EQ_HW)
volatile static int anc_output_ch_map = AUD_CHANNEL_MAP_CH0;
#else
volatile static int anc_output_ch_map = AUD_CHANNEL_MAP_CH0|AUD_CHANNEL_MAP_CH1;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
volatile static int max_ff_gain_l = 0;
volatile static int max_ff1_gain_l = 0;
volatile static int max_ff2_gain_l = 0;
volatile static int max_ff3_gain_l = 0;
volatile static int max_fb_gain_l = 0;
volatile static int max_fb1_gain_l = 0;
volatile static int max_tt_gain_l = 0;
volatile static int max_mc_gain_l = 0;
volatile static int max_mc1_gain_l = 0;

volatile static int ff_ramp_gain_l = 0;
volatile static int ff1_ramp_gain_l = 0;
volatile static int ff2_ramp_gain_l = 0;
volatile static int ff3_ramp_gain_l = 0;
volatile static int fb_ramp_gain_l = 0;
volatile static int fb1_ramp_gain_l = 0;
volatile static int tt_ramp_gain_l = 0;
volatile static int mc_ramp_gain_l = 0;
volatile static int mc1_ramp_gain_l = 0;

volatile static int ff_ramp_coef_l = 0;
volatile static int ff1_ramp_coef_l = 0;
volatile static int ff2_ramp_coef_l = 0;
volatile static int ff3_ramp_coef_l = 0;
volatile static int fb_ramp_coef_l = 0;
volatile static int fb1_ramp_coef_l = 0;
volatile static int tt_ramp_coef_l = 0;
volatile static int mc_ramp_coef_l = 0;
volatile static int mc1_ramp_coef_l = 0;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
volatile static int max_ff_gain_r = 0;
volatile static int max_ff1_gain_r = 0;
volatile static int max_ff2_gain_r = 0;
volatile static int max_ff3_gain_r = 0;
volatile static int max_fb_gain_r = 0;
volatile static int max_fb1_gain_r = 0;
volatile static int max_mc_gain_r = 0;
volatile static int max_mc1_gain_r = 0;

volatile static int ff_ramp_gain_r = 0;
volatile static int ff1_ramp_gain_r = 0;
volatile static int ff2_ramp_gain_r = 0;
volatile static int ff3_ramp_gain_r = 0;
volatile static int fb_ramp_gain_r = 0;
volatile static int fb1_ramp_gain_r = 0;
volatile static int mc_ramp_gain_r = 0;
volatile static int mc1_ramp_gain_r = 0;

volatile static int ff_ramp_coef_r = 0;
volatile static int ff1_ramp_coef_r = 0;
volatile static int ff2_ramp_coef_r = 0;
volatile static int ff3_ramp_coef_r = 0;
volatile static int fb_ramp_coef_r = 0;
volatile static int fb1_ramp_coef_r = 0;
volatile static int mc_ramp_coef_r = 0;
volatile static int mc1_ramp_coef_r = 0;
#endif

static int32_t anc_tt_ch1_as_tws = 0;
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
volatile static int max_tt_gain_r = 0;
volatile static int tt_ramp_gain_r = 0;
volatile static int tt_ramp_coef_r = 0;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) ||defined(ANC_TT_CHECK)
static HWTIMER_ID anc_howling_check_dev_timer_l = NULL;
volatile static int ff_howling_gain_l = 0;
volatile static int fb_howling_gain_l = 0;
volatile static int tt_howling_gain_l = 0;

static uint32_t howling_cnt_l = 0;
static uint32_t howling_time_l = 0;
#if defined(ANC_2CH_CHECK)
static HWTIMER_ID anc_tws_2ch_howling_check_dev_timer_l = NULL;
static uint32_t tws_2ch_howling_cnt_l = 0;
static uint32_t tws_2ch_howling_time_l = 0;
#endif
#endif
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK)||defined(ANC_TT_CHECK)
static HWTIMER_ID anc_howling_check_dev_timer_r = NULL;
volatile static int ff_howling_gain_r = 0;
volatile static int fb_howling_gain_r = 0;
volatile static int tt_howling_gain_r = 0;

static uint32_t howling_cnt_r = 0;
static uint32_t howling_time_r = 0;
#endif
#endif

static int32_t g_howling_check_data = 0;

static HWTIMER_ID anc_ff_set_gain_timer = NULL;
static HWTIMER_ID anc_ff1_set_gain_timer = NULL;
static HWTIMER_ID anc_ff2_set_gain_timer = NULL;
static HWTIMER_ID anc_ff3_set_gain_timer = NULL;
#if defined(AUDIO_ANC_TT_HW)
static HWTIMER_ID anc_tt_set_gain_timer = NULL;
#endif
static HWTIMER_ID anc_fb_set_gain_timer = NULL;
static HWTIMER_ID anc_fb1_set_gain_timer = NULL;
#if defined(AUDIO_ANC_FB_MC_HW)
static HWTIMER_ID anc_mc_set_gain_timer = NULL;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
static HWTIMER_ID anc_mc1_set_gain_timer = NULL;
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
static HWTIMER_ID spkcalib_set_gain_timer = NULL;
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
static HWTIMER_ID psap_dehowling_set_gain_timer = NULL;
#endif
#if defined(AUDIO_PSAP_EQ_HW)
static HWTIMER_ID psap_eq_set_gain_timer = NULL;
#endif

static HWTIMER_ID anc_ff_switching_timer = NULL;
static HWTIMER_ID anc_ff1_switching_timer = NULL;
static HWTIMER_ID anc_ff2_switching_timer = NULL;
static HWTIMER_ID anc_ff3_switching_timer = NULL;
#if defined(AUDIO_ANC_TT_HW)
static HWTIMER_ID anc_tt_switching_timer = NULL;
#endif
static HWTIMER_ID anc_fb_switching_timer = NULL;
static HWTIMER_ID anc_fb1_switching_timer = NULL;
#if defined(AUDIO_ANC_FB_MC_HW)
static HWTIMER_ID anc_mc_switching_timer = NULL;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
static HWTIMER_ID anc_mc1_switching_timer = NULL;
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
static HWTIMER_ID spkcalib_switching_timer = NULL;
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
static HWTIMER_ID psap_dehowling_switching_timer = NULL;
#endif
#if defined(AUDIO_PSAP_EQ_HW)
static HWTIMER_ID psap_eq_switching_timer = NULL;
#endif

#define ANC_SET_GAIN_DELAY_LONG  ((MS_TO_TICKS(200)))

#define ANC_SET_GAIN_DELAY_SHORT  ((MS_TO_TICKS(2)))

#define CALIB_GAIN_INVALID     (0xFFFF)

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
static iir_parameter ff_filtes_l_old;
#if defined(ANC_LIMITER_FF)
static anc_iir_coefs ff_limiter_att_l_old;
static anc_iir_coefs ff_limiter_rls_l_old;
#endif
static iir_parameter ff1_filtes_l_old;
#if defined(ANC_LIMITER_FF1)
static anc_iir_coefs ff1_limiter_att_l_old;
static anc_iir_coefs ff1_limiter_rls_l_old;
#endif
static iir_parameter ff2_filtes_l_old;
#if defined(ANC_LIMITER_FF2)
static anc_iir_coefs ff2_limiter_att_l_old;
static anc_iir_coefs ff2_limiter_rls_l_old;
#endif
static iir_parameter ff3_filtes_l_old;
#if defined(ANC_LIMITER_FF3)
static anc_iir_coefs ff3_limiter_att_l_old;
static anc_iir_coefs ff3_limiter_rls_l_old;
#endif
static iir_parameter fb_filtes_l_old;
#if defined(ANC_LIMITER_FB)
static anc_iir_coefs fb_limiter_att_l_old;
static anc_iir_coefs fb_limiter_rls_l_old;
#endif
static iir_parameter fb1_filtes_l_old;
#if defined(ANC_LIMITER_FB1)
static anc_iir_coefs fb1_limiter_att_l_old;
static anc_iir_coefs fb1_limiter_rls_l_old;
#endif
#if defined(AUDIO_ANC_TT_HW)
static iir_parameter tt_filtes_l_old;
#if defined(ANC_LIMITER_TT)
static anc_iir_coefs tt_limiter_att_l_old;
static anc_iir_coefs tt_limiter_rls_l_old;
#endif
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
static iir_parameter mc_filtes_l_old;
#if defined(ANC_LIMITER_MC)
static anc_iir_coefs mc_limiter_att_l_old;
static anc_iir_coefs mc_limiter_rls_l_old;
#endif
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
static iir_parameter mc1_filtes_l_old;
#if defined(ANC_LIMITER_MC1)
static anc_iir_coefs mc1_limiter_att_l_old;
static anc_iir_coefs mc1_limiter_rls_l_old;
#endif
#endif

volatile static int32_t iir0_coef_using;
#if defined(AUDIO_ANC_TT_HW)
volatile static int32_t iir1_coef_using;
#endif
volatile static int32_t iir2_coef_using;
volatile static int32_t iir3_coef_using;
volatile static int32_t iir4_coef_using;
volatile static int32_t iir5_coef_using;
volatile static int32_t iir8_coef_using;
volatile static int32_t iir9_coef_using;
volatile static int32_t iir10_coef_using;
volatile static int32_t iir11_coef_using;
volatile static int32_t iir16_coef_using;

static int32_t g_calib_ff_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_ff1_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_ff2_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_ff3_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_fb_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_fb1_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_tt_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_mc_gain_l = CALIB_GAIN_INVALID;
static int32_t g_calib_mc1_gain_l = CALIB_GAIN_INVALID;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
static iir_parameter ff_filtes_r_old;
#if defined(ANC_LIMITER_FF)
static anc_iir_coefs ff_limiter_att_r_old;
static anc_iir_coefs ff_limiter_rls_r_old;
static iir_parameter ff1_filtes_r_old;
#endif
#if defined(ANC_LIMITER_FF1)
static anc_iir_coefs ff1_limiter_att_r_old;
static anc_iir_coefs ff1_limiter_rls_r_old;
#endif
static iir_parameter ff2_filtes_r_old;
#if defined(ANC_LIMITER_FF2)
static anc_iir_coefs ff2_limiter_att_r_old;
static anc_iir_coefs ff2_limiter_rls_r_old;
#endif
static iir_parameter ff3_filtes_r_old;
#if defined(ANC_LIMITER_FF3)
static anc_iir_coefs ff3_limiter_att_r_old;
static anc_iir_coefs ff3_limiter_rls_r_old;
#endif
static iir_parameter fb_filtes_r_old;
#if defined(ANC_LIMITER_FB)
static anc_iir_coefs fb_limiter_att_r_old;
static anc_iir_coefs fb_limiter_rls_r_old;
#endif
static iir_parameter fb1_filtes_r_old;
#if defined(ANC_LIMITER_FB1)
static anc_iir_coefs fb1_limiter_att_r_old;
static anc_iir_coefs fb1_limiter_rls_r_old;
#endif

#if defined(AUDIO_ANC_FB_MC_HW)
static iir_parameter mc_filtes_r_old;
#if defined(ANC_LIMITER_MC)
static anc_iir_coefs mc_limiter_att_r_old;
static anc_iir_coefs mc_limiter_rls_r_old;
#endif
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
static iir_parameter mc1_filtes_r_old;
#if defined(ANC_LIMITER_MC1)
static anc_iir_coefs mc1_limiter_att_r_old;
static anc_iir_coefs mc1_limiter_rls_r_old;
#endif
#endif

volatile static int32_t iir2_coef_using;
volatile static int32_t iir6_coef_using;
volatile static int32_t iir7_coef_using;
volatile static int32_t iir12_coef_using;
volatile static int32_t iir13_coef_using;
volatile static int32_t iir14_coef_using;
volatile static int32_t iir15_coef_using;
volatile static int32_t iir17_coef_using;

static int32_t g_calib_ff_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_ff1_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_ff2_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_ff3_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_fb_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_fb1_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_mc_gain_r = CALIB_GAIN_INVALID;
static int32_t g_calib_mc1_gain_r = CALIB_GAIN_INVALID;
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
#if defined(AUDIO_ANC_TT_HW)
static iir_parameter tt_filtes_r_old;
#if defined(ANC_LIMITER_TT)
static anc_iir_coefs tt_limiter_att_r_old;
static anc_iir_coefs tt_limiter_rls_r_old;
#endif
volatile static int32_t iir3_coef_using;
#endif
static int32_t g_calib_tt_gain_r = CALIB_GAIN_INVALID;
#endif

static int32_t trace_counter=0;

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

#if defined(AUDIO_ANC_TT_HW)
static int anc_switching_coef_delay_tt = 0;
static int anc_switching_gain_delay_tt = 0;
#endif

#if defined(AUDIO_ANC_FB_MC_HW)
static int anc_switching_coef_delay_mc = 0;
static int anc_switching_gain_delay_mc = 0;
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
static int anc_switching_coef_delay_mc1 = 0;
static int anc_switching_gain_delay_mc1 = 0;
#endif

volatile static bool anc_ff_using_flag = 0;
volatile static bool anc_ff1_using_flag = 0;
volatile static bool anc_ff2_using_flag = 0;
volatile static bool anc_ff3_using_flag = 0;
volatile static bool anc_tt_using_flag = 0;
volatile static bool anc_fb_using_flag = 0;
volatile static bool anc_fb1_using_flag = 0;
volatile static bool anc_mc_using_flag = 0;
volatile static bool anc_mc1_using_flag = 0;

volatile static bool anc_ff_reserve_flag = 0;
volatile static bool anc_ff1_reserve_flag = 0;
volatile static bool anc_ff2_reserve_flag = 0;
volatile static bool anc_ff3_reserve_flag = 0;
volatile static bool anc_tt_reserve_flag = 0;
volatile static bool anc_fb_reserve_flag = 0;
volatile static bool anc_fb1_reserve_flag = 0;
volatile static bool anc_mc_reserve_flag = 0;
volatile static bool anc_mc1_reserve_flag = 0;

#if defined(AUDIO_PSAP_DEHOWLING_HW)
volatile static bool psap_dehowling_using_flag=0;
static int32_t psap_dehowling_cfg_type;
volatile static bool psap_dehowling_reserve_flag=0;
static int psap_dehowling_switching_coef_delay=0;
static int psap_dehowling_switching_gain_delay=0;
static iir_parameter psap_dehowling_filtes_l_old;
dehowling_config psap_dehowling_cfg_new;
dehowling_config psap_dehowling_cfg;
volatile static int max_psap_dehowling_gain_l = 0;
volatile static int psap_dehowling_open_flag = 0;
volatile static int psap_dehowling_ramp_gain_l = 0;
volatile static int psap_dehowling_ramp_coef_l = 0;
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
volatile static bool spkcalib_using_flag=0;
static int32_t spkcalib_cfg_type;
volatile static bool spkcalib_reserve_flag=0;
static int spkcalib_switching_coef_delay=0;
static int spkcalib_switching_gain_delay=0;
static iir_parameter spkcalib_filtes_l_old;
struct_spkcalib_cfg spkcalib_cfg_new;
struct_spkcalib_cfg spkcalib_cfg;
volatile static int max_spkcalib_gain_l = 0;
volatile static int spkcalib_open_flag = 0;
volatile static int spkcalib_ramp_coef_l = 0;
volatile static int spkcalib_ramp_gain_l = 0;
#endif

#if defined(AUDIO_PSAP_EQ_HW)
volatile static bool psap_eq_using_flag=0;
static int32_t psap_eq_cfg_type;
volatile static bool psap_eq_reserve_flag=0;
static int psap_eq_switching_coef_delay=0;
static int psap_eq_switching_gain_delay=0;
static iir_parameter psap_eq_filtes_l_old;
struct_psap_eq_cfg psap_eq_cfg_new;
struct_psap_eq_cfg psap_eq_cfg;
volatile static int max_psap_eq_gain_l = 0;
volatile static int psap_eq_open_flag = 0;
volatile static int psap_eq_ramp_gain_l = 0;
volatile static int psap_eq_ramp_coef_l = 0;
#endif

volatile static bool using_tt_as_ff_en = false;

#define TRACE_COUNTER (10000)

static anc_bf_cfg_t g_anc_bf_cfg = {
    .enable = 0,

    .tt_delay_flag = 0,
    .tt_delay_num = 0,
    .tt_pdu_mix_flag = 0,
    .tt_pdu_off_flag = 0,

    .anc_ff_calib_gain = CALIB_GAIN_Q,
    .anc_tt_calib_gain = CALIB_GAIN_Q,
};
/*******************************iir ramp linear smooth mode*********************************/
// #define _ANC_RAMP_DEBUG

#if defined(_ANC_RAMP_DEBUG)
#define ANC_RAMP_LOG_D(str, ...)          TR_DEBUG(TR_MOD(AUD), "[ANC_RAMP]" str, ##__VA_ARGS__)
#else
#define ANC_RAMP_LOG_D(str, ...)
#endif

#define ANC_SAMP_RATE_DISABLE_PLL                 (375000)
#define ANC_SAMP_RATE_ENABLE_PLL                  (384000)

#ifdef ANC_FIR_WITH_FADE
#define CODEC_FIR_RAMP_STEP_MAX                   (1 << 20)
#define CODEC_FIR_GAIN_0dB                        (1 << 20)

#define FIR_COEF_USING                            (1 << 0)
#define FIR_SWAP_COEF_USING                       (1 << 1)
#define FIR_FADE_CHECK_TIMES                      (3)

struct _anc_fir_ctrl
{
    uint32_t fir0_coef_using : 2;
    uint32_t fir1_coef_using : 2;
    uint32_t fir2_coef_using : 2;
    uint32_t fir3_coef_using : 2;

    uint32_t reserved : 12;
};

POSSIBLY_UNUSED static bool g_fir0_ramp_enabled = false;
POSSIBLY_UNUSED static bool g_fir1_ramp_enabled = false;
POSSIBLY_UNUSED static bool g_fir2_ramp_enabled = false;
POSSIBLY_UNUSED static bool g_fir3_ramp_enabled = false;
static uint32_t g_anc_fir_ramp_ms_new = 10;
static uint32_t g_anc_fir_ramp_step_curr = 279;

volatile static struct _anc_fir_ctrl *anc_fir_ctrl=(volatile struct _anc_fir_ctrl *)(ANC_BASE+0x48C);

typedef enum {
    ANC_FIR_CH0 = 0,
    ANC_FIR_CH1,
    ANC_FIR_CH2,
    ANC_FIR_CH3,

    ANC_FIR_CH_QTY
} ANC_FIR_CH_T;

enum CODEC_FIR_RAMP_INTVL_T {
    CODEC_FIR_RAMP_INTVL_1_SAMP = 0, //default:each sample update gain
    CODEC_FIR_RAMP_INTVL_2_SAMP,
    CODEC_FIR_RAMP_INTVL_4_SAMP,
    CODEC_FIR_RAMP_INTVL_8_SAMP,
    CODEC_FIR_RAMP_INTVL_16_SAMP,

    CODEC_FIR_RAMP_INTVL_QTY,
};

static uint32_t anc_fir_ramp_get_step(uint32_t sample_rate, uint32_t ramp_ms)
{
    return CODEC_FIR_RAMP_STEP_MAX * (1 << CODEC_FIR_RAMP_INTVL_1_SAMP) / (sample_rate * ramp_ms / 1000);
}

int32_t anc_fir_ramp_set_time(uint32_t ms)
{
    uint32_t lock;
    lock = int_lock();
    g_anc_fir_ramp_ms_new = ms;
    g_anc_fir_ramp_step_curr = anc_fir_ramp_get_step(ANC_SAMP_RATE_DISABLE_PLL, ms);
    int_unlock(lock);

    TRACE(5,"%s:g_anc_fir_ramp_ms_new=%d, g_anc_fir_ramp_step_curr=%d ...", __func__,
                                                                            g_anc_fir_ramp_ms_new,
                                                                            g_anc_fir_ramp_step_curr);


    return 0;
}

int32_t anc_fir_ramp_cfg(ANC_FIR_CH_T ch)
{
    ASSERT(ch < ANC_FIR_CH_QTY, "ERROR ch(%d) !!!", ch);
    TRACE(0, "%s: FIR ch(%d)", __func__, ch);

    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_RAMP_EN_CH0 << ch);
    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_RAMP_EN_CH0_SWAP << ch);

    codec->REG_BE8 = SET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_STEP, g_anc_fir_ramp_step_curr);
    codec->REG_BE8 = SET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_INTERVAL, CODEC_FIR_RAMP_INTVL_1_SAMP);

    codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0 << ch);
    codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0_SWAP << ch);
    hal_sys_timer_delay_us(1);
    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0 << ch);
    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_RAMP_CFG_UPDATE_CH0_SWAP << ch);

    return 0;
}

static int32_t anc_fir_gain_cfg(ANC_FIR_CH_T ch)
{
    ASSERT(ch < ANC_FIR_CH_QTY, "ERROR ch(%d) !!!", ch);
    TRACE(0, "%s: FIR ch(%d)", __func__, ch);

    codec->REG_BE0 |= (CODEC_FIR_FINE_GAIN_EN_CH0 << ch);
    codec->REG_BE0 |= (CODEC_FIR_MERGE_EN_CH0 << ch);

    codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_UPDATE_CH0 << ch);
    codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP << ch);

    //Fixme pass0 update
    codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_SEL_CH0 << ch);
    codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_SEL_CH0_SWAP << ch);

    *(&codec->REG_BEC + ch) = SET_BITFIELD(*(&codec->REG_BEC + ch), CODEC_FIR_FINE_GAIN_CH0, CODEC_FIR_GAIN_0dB);
    *(&codec->REG_BFC + ch) = SET_BITFIELD(*(&codec->REG_BFC + ch), CODEC_FIR_FINE_GAIN_CH0_SWAP, 0);
    hal_sys_timer_delay_us(1);
    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_UPDATE_CH0 << ch);
    codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP << ch);

    return 0;
}

static int32_t anc_fir_gain_update(ANC_FIR_CH_T ch)
{
    ASSERT(ch < ANC_FIR_CH_QTY, "ERROR ch(%d) !!!", ch);
    // TRACE(0, "%s: FIR ch(%d)", __func__, ch);
    for (int i = 0; i < FIR_FADE_CHECK_TIMES; ++i) {
        codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_UPDATE_CH0 << ch);
        codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP << ch);

        *(&codec->REG_BEC + ch) = SET_BITFIELD(*(&codec->REG_BEC + ch), CODEC_FIR_FINE_GAIN_CH0, CODEC_FIR_GAIN_0dB);
        *(&codec->REG_BFC + ch) = SET_BITFIELD(*(&codec->REG_BFC + ch), CODEC_FIR_FINE_GAIN_CH0_SWAP, 0);
        hal_sys_timer_delay_us(1);
        codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_UPDATE_CH0 << ch);
        codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP << ch);
    }

    return 0;
}

static int32_t anc_fir_swap_gain_update(ANC_FIR_CH_T ch)
{
    ASSERT(ch < ANC_FIR_CH_QTY, "ERROR ch(%d) !!!", ch);
    // TRACE(0, "%s: FIR ch(%d)", __func__, ch);

    for (int i = 0; i < FIR_FADE_CHECK_TIMES; ++i) {
        codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_UPDATE_CH0 << ch);
        codec->REG_BE4 &= ~(CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP << ch);

        *(&codec->REG_BEC + ch) = SET_BITFIELD(*(&codec->REG_BEC + ch), CODEC_FIR_FINE_GAIN_CH0, 0);
        *(&codec->REG_BFC + ch) = SET_BITFIELD(*(&codec->REG_BFC + ch), CODEC_FIR_FINE_GAIN_CH0_SWAP, CODEC_FIR_GAIN_0dB);
        hal_sys_timer_delay_us(1);
        codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_UPDATE_CH0 << ch);
        codec->REG_BE4 |= (CODEC_FIR_FINE_GAIN_UPDATE_CH0_SWAP << ch);
    }

    return 0;
}
#endif

#define ANC_SMOOTH_RAMP_DELAY_MS                  (500)

#if defined(ANC_LINEAR_SMOOTH_CHECK)
#define ANC_LINEAR_SMOOTH_CHECK_TIMES             (3)

#endif
static uint32_t g_anc_linear_ramp_ms_curr = 300;

enum ANC_IIR_ID_T {
    ANC_IIR_ID_0 = 0,
    ANC_IIR_ID_1,
    ANC_IIR_ID_2,
    ANC_IIR_ID_3,
    ANC_IIR_ID_4,
    ANC_IIR_ID_5,
    ANC_IIR_ID_6,
    ANC_IIR_ID_7,
    ANC_IIR_ID_8,
    ANC_IIR_ID_9,
    ANC_IIR_ID_10,
    ANC_IIR_ID_11,
    ANC_IIR_ID_12,
    ANC_IIR_ID_13,
    ANC_IIR_ID_14,
    ANC_IIR_ID_15,
    ANC_IIR_ID_16,
    ANC_IIR_ID_17,

    ANC_IIR_ID_NUM,
};

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)

#define CODEC_IIR_RAMP_STEP_MAX                   (1<<27)

#define IIR_REG_CONTINUE_ADDR_NUM                 (4)
#define IIR_REG_CONTINUE_ADDR_NUM1                (8)

static uint32_t g_anc_linear_ramp_ms_new = 300;
static uint32_t g_anc_linear_ramp_step_new = 1193; //CODEC_IIR_RAMP_STEP_MAX * (1 << CODEC_IIR_RAMP_INTVL_1_SAMP) / (sample_rate * ramp_ms / 1000);
static uint32_t g_anc_linear_ramp_step_curr = 1193;

enum CODEC_IIR_RAMP_INTVL_T {
    CODEC_IIR_RAMP_INTVL_1_SAMP = 0, //default:each sample update gain
    CODEC_IIR_RAMP_INTVL_2_SAMP,     // 2 sample
    CODEC_IIR_RAMP_INTVL_4_SAMP,
    CODEC_IIR_RAMP_INTVL_8_SAMP,
    CODEC_IIR_RAMP_INTVL_16_SAMP,

    CODEC_IIR_RAMP_INTVL_QTY,
};

bool anc_ramp_get_status(uint32_t anc_fade_types)
{
    bool fade_ok = true;
    if(anc_fade_types & ANC_FEEDFORWARD) {
        fade_ok = fade_ok && ((GET_BITFIELD(codec->REG_2A0, CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_260, CODEC_CODEC_IIR0_GAINA_EXT)) &&
                              (GET_BITFIELD(codec->REG_2A4, CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_264, CODEC_CODEC_IIR0_GAINB_EXT)));

        ANC_RAMP_LOG_D("[%s][IIR0]:REG_2A0=%d,REG_260=%d, REG_2A4=%d, REG_264=%d", __func__,GET_BITFIELD(codec->REG_2A0, CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_260, CODEC_CODEC_IIR0_GAINA_EXT),
                                                                             GET_BITFIELD(codec->REG_2A4, CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_264, CODEC_CODEC_IIR0_GAINB_EXT));
    }

#if defined(AUDIO_ANC_TT_HW)
    if(anc_fade_types & ANC_TALKTHRU) {
        fade_ok = fade_ok && ((GET_BITFIELD(codec->REG_2A8,CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_268, CODEC_CODEC_IIR1_GAINA_EXT)) &&
                              (GET_BITFIELD(codec->REG_2AC,CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_26C, CODEC_CODEC_IIR1_GAINB_EXT)));
    ANC_RAMP_LOG_D("[%s][IIR1]:REG_2A8=%d,REG_268=%d, REG_2AC=%d, REG_26C=%d", __func__,GET_BITFIELD(codec->REG_2A8, CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_268, CODEC_CODEC_IIR1_GAINA_EXT),
                                                                             GET_BITFIELD(codec->REG_2AC, CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_26C, CODEC_CODEC_IIR1_GAINB_EXT));
    }
#endif

    if(anc_fade_types & ANC_FEEDBACK) {
        fade_ok = fade_ok && ((GET_BITFIELD(codec->REG_2C0,CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_280, CODEC_CODEC_IIR4_GAINA_EXT)) &&
                              (GET_BITFIELD(codec->REG_2C4,CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_284, CODEC_CODEC_IIR4_GAINB_EXT)));
        ANC_RAMP_LOG_D("[%s][IIR4]:REG_2C0=%d,REG_280=%d, REG_2C4=%d, REG_284=%d", __func__,GET_BITFIELD(codec->REG_2C0, CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_280, CODEC_CODEC_IIR4_GAINA_EXT),
                                                                             GET_BITFIELD(codec->REG_2C4, CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_284, CODEC_CODEC_IIR4_GAINB_EXT));
    }

#if defined(AUDIO_ANC_FB_MC_HW)
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if(anc_fade_types & ANC_MUSICCANCLE) {
        fade_ok = fade_ok && ((GET_BITFIELD(codec->REG_2C8,CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_288, CODEC_CODEC_IIR5_GAINA_EXT)) &&
                              (GET_BITFIELD(codec->REG_2CC,CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_28C, CODEC_CODEC_IIR5_GAINB_EXT)));
        ANC_RAMP_LOG_D("[%s][IIR5]:REG_2C8=%d,REG_288=%d, REG_2CC=%d, REG_28C=%d", __func__,GET_BITFIELD(codec->REG_2C8, CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_288, CODEC_CODEC_IIR5_GAINA_EXT),
                                                                             GET_BITFIELD(codec->REG_2CC, CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_28C, CODEC_CODEC_IIR5_GAINB_EXT));
    }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if(anc_fade_types & ANC_MUSICCANCLE) {
        fade_ok = fade_ok && ((GET_BITFIELD(codec->REG_2D8,CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_298, CODEC_CODEC_IIR7_GAINA_EXT)) &&
                              (GET_BITFIELD(codec->REG_2DC,CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_29C, CODEC_CODEC_IIR7_GAINB_EXT)));
        ANC_RAMP_LOG_D("[%s][IIR7]:REG_2D8=%d,REG_298=%d, REG_2DC=%d, REG_29C=%d", __func__,GET_BITFIELD(codec->REG_2D8, CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_298, CODEC_CODEC_IIR7_GAINA_EXT),
                                                                             GET_BITFIELD(codec->REG_2DC, CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC),
                                                                             GET_BITFIELD(codec->REG_29C, CODEC_CODEC_IIR7_GAINB_EXT));
    }
#endif
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
    if(anc_fade_types & ANC_DEHOWLING) {
        fade_ok = fade_ok && ((GET_BITFIELD(codec->REG_2B8,CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_278, CODEC_CODEC_IIR3_GAINA_EXT)) &&
                              (GET_BITFIELD(codec->REG_2BC,CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_27C, CODEC_CODEC_IIR3_GAINB_EXT)));
    }
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
    if(anc_fade_types & ANC_SPKCALIB) {
        fade_ok = fade_ok && ((GET_BITFIELD(codec->REG_2B0,CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_270, CODEC_CODEC_IIR2_GAINA_EXT)) &&
                              (GET_BITFIELD(codec->REG_2B4,CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_274, CODEC_CODEC_IIR2_GAINB_EXT)));
    }
#endif

#if defined(AUDIO_PSAP_EQ_HW)
    if(anc_fade_types & PSAP_EQ) {
        fade_ok = fade_ok && ((GET_BITFIELD(codec->REG_2D0,CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_290, CODEC_CODEC_IIR6_GAINA_EXT)) &&
                              (GET_BITFIELD(codec->REG_2D4,CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC)==GET_BITFIELD(codec->REG_294, CODEC_CODEC_IIR6_GAINB_EXT)));
    }
#endif

    return fade_ok;
}

static uint32_t anc_ramp_get_step(uint32_t sample_rate, uint32_t ramp_ms)
{
    return CODEC_IIR_RAMP_STEP_MAX * (1 << CODEC_IIR_RAMP_INTVL_1_SAMP) / (sample_rate * ramp_ms / 1000);
}

/*******************************iir0~iir7 config*********************************/
static void anc_ramp_set_timer(enum ANC_IIR_ID_T iir_id)
{
    TRACE(1,"%s...",__func__);

    if ((iir_id < ANC_IIR_ID_NUM) && (iir_id >= 0)) {
        anc_switching_coef_delay_ff = ((MS_TO_TICKS(g_anc_linear_ramp_ms_curr)));
        anc_switching_coef_delay_ff1 = ((MS_TO_TICKS(g_anc_linear_ramp_ms_curr)));
        anc_switching_coef_delay_ff2 = ((MS_TO_TICKS(g_anc_linear_ramp_ms_curr)));
        anc_switching_coef_delay_ff3 = ((MS_TO_TICKS(g_anc_linear_ramp_ms_curr)));
#if defined(AUDIO_ANC_TT_HW)
        anc_switching_coef_delay_tt = ((MS_TO_TICKS(g_anc_linear_ramp_ms_curr)));
#endif
        anc_switching_coef_delay_fb = ((MS_TO_TICKS(g_anc_linear_ramp_ms_curr)));
        anc_switching_coef_delay_fb1 = ((MS_TO_TICKS(g_anc_linear_ramp_ms_curr)));

#if defined(AUDIO_ANC_FB_MC_HW)
        anc_switching_coef_delay_mc = ((MS_TO_TICKS(g_anc_linear_ramp_ms_curr)));
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
        anc_switching_coef_delay_mc1 = ((MS_TO_TICKS(g_anc_linear_ramp_ms_curr)));
#endif
    }

    return;
}

static bool g_ff_coef_gain_ramping = false;
static bool g_ff1_coef_gain_ramping = false;
static bool g_ff2_coef_gain_ramping = false;
static bool g_ff3_coef_gain_ramping = false;
static bool g_fb_coef_gain_ramping = false;
static bool g_fb1_coef_gain_ramping = false;
static bool g_tt_coef_gain_ramping = false;
static bool g_mc_coef_gain_ramping = false;
static bool g_mc1_coef_gain_ramping = false;

bool anc_iir_switch_coeff_is_ramping()
{
    bool is_ramping = true;

    is_ramping = is_ramping  && (g_ff_coef_gain_ramping
                             ||  g_ff1_coef_gain_ramping
                             ||  g_ff2_coef_gain_ramping
                             ||  g_ff3_coef_gain_ramping
                             ||  g_fb_coef_gain_ramping
                             ||  g_fb1_coef_gain_ramping
                             ||  g_mc_coef_gain_ramping
                             ||  g_tt_coef_gain_ramping
                             ||  g_mc1_coef_gain_ramping);

    // TRACE(0, "%s: is_ramping(%d)", __func__, is_ramping);

    return is_ramping;
}

static void anc_ramp_update_step(enum ANC_IIR_ID_T iir_id)
{
    if ((g_anc_linear_ramp_step_curr != g_anc_linear_ramp_step_new) && (!anc_iir_switch_coeff_is_ramping())) {
        uint32_t lock;
        lock = int_lock();
        g_anc_linear_ramp_ms_curr = g_anc_linear_ramp_ms_new;
        g_anc_linear_ramp_step_curr = g_anc_linear_ramp_step_new;
        anc_ramp_set_timer(iir_id);
        int_unlock(lock);
        for (int i = 0; i < ANC_IIR_ID_NUM; ++i) {
            codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << i);
        }
        codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
        for (int i = 0; i < ANC_IIR_ID_NUM; ++i) {
            codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << i);
        }
        TRACE(2,"%s:ramp ms=%d, ramp step=%d, iir_id=%d ...",__func__,g_anc_linear_ramp_ms_curr, g_anc_linear_ramp_step_curr, iir_id);
    }
}

static void anc_iir_reg_reset(enum ANC_IIR_ID_T iir_id)
{
    TRACE(1,"%s...",__func__);
    if(iir_id < IIR_REG_CONTINUE_ADDR_NUM) { //iir0 ~ iir3
        *(&codec->REG_248 + iir_id) &= ~CODEC_CODEC_IIR0_ENABLE;
        *(&codec->REG_248 + iir_id) &= ~CODEC_CODEC_IIR0_IIRA_ENABLE;
        *(&codec->REG_248 + iir_id) &= ~CODEC_CODEC_IIR0_IIRB_ENABLE;
        *(&codec->REG_248 + iir_id) &= ~CODEC_CODEC_IIR0_COEF_SWAP;
        *(&codec->REG_248 + iir_id) &= ~CODEC_CODEC_IIR0_AUTO_STOP;
    } else if (iir_id < IIR_REG_CONTINUE_ADDR_NUM1) {  //iir4 ~ iir7
        *(&codec->REG_680 + iir_id - IIR_REG_CONTINUE_ADDR_NUM) &= ~CODEC_CODEC_IIR0_ENABLE;
        *(&codec->REG_680 + iir_id - IIR_REG_CONTINUE_ADDR_NUM) &= ~CODEC_CODEC_IIR0_IIRA_ENABLE;
        *(&codec->REG_680 + iir_id - IIR_REG_CONTINUE_ADDR_NUM) &= ~CODEC_CODEC_IIR0_IIRB_ENABLE;
        *(&codec->REG_680 + iir_id - IIR_REG_CONTINUE_ADDR_NUM) &= ~CODEC_CODEC_IIR0_COEF_SWAP;
        *(&codec->REG_680 + iir_id - IIR_REG_CONTINUE_ADDR_NUM) &= ~CODEC_CODEC_IIR0_AUTO_STOP;
    } else { //iir8 ~ iir17
        *(&codec->REG_920 + iir_id - IIR_REG_CONTINUE_ADDR_NUM1) &= ~CODEC_CODEC_IIR0_ENABLE;
        *(&codec->REG_920 + iir_id - IIR_REG_CONTINUE_ADDR_NUM1) &= ~CODEC_CODEC_IIR0_IIRA_ENABLE;
        *(&codec->REG_920 + iir_id - IIR_REG_CONTINUE_ADDR_NUM1) &= ~CODEC_CODEC_IIR0_IIRB_ENABLE;
        *(&codec->REG_920 + iir_id - IIR_REG_CONTINUE_ADDR_NUM1) &= ~CODEC_CODEC_IIR0_COEF_SWAP;
        *(&codec->REG_920 + iir_id - IIR_REG_CONTINUE_ADDR_NUM1) &= ~CODEC_CODEC_IIR0_AUTO_STOP;
    }

    if (iir_id < IIR_REG_CONTINUE_ADDR_NUM1) {
        codec->REG_224 &= ~(CODEC_CODEC_IIR0_RAMP_EN << iir_id);
    } else {
        codec->REG_910 &= ~(CODEC_CODEC_IIR8_RAMP_EN << (iir_id - IIR_REG_CONTINUE_ADDR_NUM1));
    }
}

static void anc_iir_reg_enable(enum ANC_IIR_ID_T iir_id)
{
    TRACE(1,"%s...",__func__);

    if (iir_id < IIR_REG_CONTINUE_ADDR_NUM1) {
        codec->REG_224 |= (CODEC_CODEC_IIR0_RAMP_EN << iir_id);
    } else {
        codec->REG_910 |= (CODEC_CODEC_IIR8_RAMP_EN << (iir_id - IIR_REG_CONTINUE_ADDR_NUM1));
    }

    if(iir_id < IIR_REG_CONTINUE_ADDR_NUM) { //iir0 ~ iir3
        *(&codec->REG_248 + iir_id) |= CODEC_CODEC_IIR0_AUTO_STOP;
        *(&codec->REG_248 + iir_id) |= CODEC_CODEC_IIR0_IIRA_ENABLE;
        *(&codec->REG_248 + iir_id) |= CODEC_CODEC_IIR0_IIRB_ENABLE;
        *(&codec->REG_248 + iir_id) |= CODEC_CODEC_IIR0_ENABLE;
    } else if (iir_id < IIR_REG_CONTINUE_ADDR_NUM1) {  //iir4 ~ iir7
        *(&codec->REG_680 + iir_id - IIR_REG_CONTINUE_ADDR_NUM) |= CODEC_CODEC_IIR0_AUTO_STOP;
        *(&codec->REG_680 + iir_id - IIR_REG_CONTINUE_ADDR_NUM) |= CODEC_CODEC_IIR0_IIRA_ENABLE;
        *(&codec->REG_680 + iir_id - IIR_REG_CONTINUE_ADDR_NUM) |= CODEC_CODEC_IIR0_IIRB_ENABLE;
        *(&codec->REG_680 + iir_id - IIR_REG_CONTINUE_ADDR_NUM) |= CODEC_CODEC_IIR0_ENABLE;
    } else { //iir8 ~ iir17
        *(&codec->REG_920 + iir_id - IIR_REG_CONTINUE_ADDR_NUM1) |= CODEC_CODEC_IIR0_AUTO_STOP;
        *(&codec->REG_920 + iir_id - IIR_REG_CONTINUE_ADDR_NUM1) |= CODEC_CODEC_IIR0_IIRA_ENABLE;
        *(&codec->REG_920 + iir_id - IIR_REG_CONTINUE_ADDR_NUM1) |= CODEC_CODEC_IIR0_IIRB_ENABLE;
        *(&codec->REG_920 + iir_id - IIR_REG_CONTINUE_ADDR_NUM1) |= CODEC_CODEC_IIR0_ENABLE;
    }
}
#endif

int32_t anc_ramp_set_time(uint32_t ms)
{
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)

    uint32_t lock;
    lock = int_lock();
    g_anc_linear_ramp_ms_new = ms;
    g_anc_linear_ramp_step_new = anc_ramp_get_step(ANC_SAMP_RATE_DISABLE_PLL, ms);
    int_unlock(lock);
#if defined(ANC_RAMP_DEBUG)
    TRACE(5,"%s:ramp ms cur=%d, ramp step cur=%d, ramp ms new=%d, ramp step new=%d...",__func__,g_anc_linear_ramp_ms_curr,
                                                                                                g_anc_linear_ramp_step_curr,
                                                                                                g_anc_linear_ramp_ms_new,
                                                                                                g_anc_linear_ramp_step_new);
#endif
#else
    g_anc_linear_ramp_ms_curr = ANC_SMOOTH_RAMP_DELAY_MS;
#endif

    return 0;
}

int32_t anc_ramp_get_time(void)
{
    // ms
    return g_anc_linear_ramp_ms_curr;
}

/*******************************iir0~iir6 HW adj notch config*********************************/
#define IIR_ANF_RA_VALUE              0x00E66666
#define IIR_ANF_RAS_VALUE             0x00CF5C29
#define IIR_ANF_ALPHA_VALUE           0x00E66666
#define IIR_ANF_DELTA_VALUE           0x00004189
#define IIR_ANF_FLT_TH1_VALUE         0x00000000
#define IIR_ANF_FLT_TH2_VALUE         0x01FFFFFF
#define IIR_ANF_VAR_TH_VALUE          0x01FFFFFF

static bool anc_hw_notch_open_flag = 0;

int32_t anc_hw_notch_set_status(bool flag)
{
    TRACE(1,"%s...",__func__);
    anc_hw_notch_open_flag = flag;

    return 0;
}

static int32_t anc_hw_notch_set_filter(enum ANC_HW_NOTCH_IIR_ID iir_index)
{
    TRACE(1,"%s: iir_index=%d...",__func__, iir_index);
    if (iir_index == ANC_HW_NOTCH_IIR0) {
        codec->REG_610 = SET_BITFIELD(codec->REG_610, CODEC_CODEC_IIR0_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_614 = SET_BITFIELD(codec->REG_614, CODEC_CODEC_IIR0_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_618 = SET_BITFIELD(codec->REG_618, CODEC_CODEC_IIR0_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_61C = SET_BITFIELD(codec->REG_61C, CODEC_CODEC_IIR0_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_620 = SET_BITFIELD(codec->REG_620, CODEC_CODEC_IIR0_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_624 = SET_BITFIELD(codec->REG_624, CODEC_CODEC_IIR0_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_628 = SET_BITFIELD(codec->REG_628, CODEC_CODEC_IIR0_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR1) {
        codec->REG_62C = SET_BITFIELD(codec->REG_62C, CODEC_CODEC_IIR1_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_630 = SET_BITFIELD(codec->REG_630, CODEC_CODEC_IIR1_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_634 = SET_BITFIELD(codec->REG_634, CODEC_CODEC_IIR1_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_638 = SET_BITFIELD(codec->REG_638, CODEC_CODEC_IIR1_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_63C = SET_BITFIELD(codec->REG_63C, CODEC_CODEC_IIR1_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_640 = SET_BITFIELD(codec->REG_640, CODEC_CODEC_IIR1_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_644 = SET_BITFIELD(codec->REG_644, CODEC_CODEC_IIR1_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR2) {
        codec->REG_648 = SET_BITFIELD(codec->REG_648, CODEC_CODEC_IIR2_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_64C = SET_BITFIELD(codec->REG_64C, CODEC_CODEC_IIR2_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_650 = SET_BITFIELD(codec->REG_650, CODEC_CODEC_IIR2_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_654 = SET_BITFIELD(codec->REG_654, CODEC_CODEC_IIR2_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_658 = SET_BITFIELD(codec->REG_658, CODEC_CODEC_IIR2_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_65C = SET_BITFIELD(codec->REG_65C, CODEC_CODEC_IIR2_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_660 = SET_BITFIELD(codec->REG_660, CODEC_CODEC_IIR2_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR3) {
        codec->REG_664 = SET_BITFIELD(codec->REG_664, CODEC_CODEC_IIR3_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_668 = SET_BITFIELD(codec->REG_668, CODEC_CODEC_IIR3_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_66C = SET_BITFIELD(codec->REG_66C, CODEC_CODEC_IIR3_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_670 = SET_BITFIELD(codec->REG_670, CODEC_CODEC_IIR3_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_674 = SET_BITFIELD(codec->REG_674, CODEC_CODEC_IIR3_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_678 = SET_BITFIELD(codec->REG_678, CODEC_CODEC_IIR3_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_67C = SET_BITFIELD(codec->REG_67C, CODEC_CODEC_IIR3_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR4) {
        codec->REG_6A0 = SET_BITFIELD(codec->REG_6A0, CODEC_CODEC_IIR4_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_6A4 = SET_BITFIELD(codec->REG_6A4, CODEC_CODEC_IIR4_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_6A8 = SET_BITFIELD(codec->REG_6A8, CODEC_CODEC_IIR4_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_6AC = SET_BITFIELD(codec->REG_6AC, CODEC_CODEC_IIR4_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_6B0 = SET_BITFIELD(codec->REG_6B0, CODEC_CODEC_IIR4_ANF_FLT_TH1, 0x00ffb10f);
        codec->REG_6B4 = SET_BITFIELD(codec->REG_6B4, CODEC_CODEC_IIR4_ANF_FLT_TH2, 0x00ffe055);
        codec->REG_6B8 = SET_BITFIELD(codec->REG_6B8, CODEC_CODEC_IIR4_ANF_VAR_TH, 0x0000c49c);
    } else if (iir_index == ANC_HW_NOTCH_IIR6) {
        codec->REG_6BC = SET_BITFIELD(codec->REG_6BC, CODEC_CODEC_IIR6_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_6C0 = SET_BITFIELD(codec->REG_6C0, CODEC_CODEC_IIR6_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_6C4 = SET_BITFIELD(codec->REG_6C4, CODEC_CODEC_IIR6_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_6C8 = SET_BITFIELD(codec->REG_6C8, CODEC_CODEC_IIR6_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_6CC = SET_BITFIELD(codec->REG_6CC, CODEC_CODEC_IIR6_ANF_FLT_TH1, 0x00ffb10f);
        codec->REG_6D0 = SET_BITFIELD(codec->REG_6D0, CODEC_CODEC_IIR6_ANF_FLT_TH2, 0x00ffe055);
        codec->REG_6D4 = SET_BITFIELD(codec->REG_6D4, CODEC_CODEC_IIR6_ANF_VAR_TH, 0x0000c49c);
    } else if (iir_index == ANC_HW_NOTCH_IIR8) {
        codec->REG_A48 = SET_BITFIELD(codec->REG_A48, CODEC_CODEC_IIR8_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_A4C = SET_BITFIELD(codec->REG_A4C, CODEC_CODEC_IIR8_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_A50 = SET_BITFIELD(codec->REG_A50, CODEC_CODEC_IIR8_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_A54 = SET_BITFIELD(codec->REG_A54, CODEC_CODEC_IIR8_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_A58 = SET_BITFIELD(codec->REG_A58, CODEC_CODEC_IIR8_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_A5C = SET_BITFIELD(codec->REG_A5C, CODEC_CODEC_IIR8_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_A60 = SET_BITFIELD(codec->REG_A60, CODEC_CODEC_IIR8_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR9) {
        codec->REG_A64 = SET_BITFIELD(codec->REG_A64, CODEC_CODEC_IIR9_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_A68 = SET_BITFIELD(codec->REG_A68, CODEC_CODEC_IIR9_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_A6C = SET_BITFIELD(codec->REG_A6C, CODEC_CODEC_IIR9_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_A70 = SET_BITFIELD(codec->REG_A70, CODEC_CODEC_IIR9_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_A74 = SET_BITFIELD(codec->REG_A74, CODEC_CODEC_IIR9_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_A78 = SET_BITFIELD(codec->REG_A78, CODEC_CODEC_IIR9_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_A7C = SET_BITFIELD(codec->REG_A7C, CODEC_CODEC_IIR9_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR10) {
        codec->REG_A80 = SET_BITFIELD(codec->REG_A80, CODEC_CODEC_IIR10_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_A84 = SET_BITFIELD(codec->REG_A84, CODEC_CODEC_IIR10_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_A88 = SET_BITFIELD(codec->REG_A88, CODEC_CODEC_IIR10_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_A8C = SET_BITFIELD(codec->REG_A8C, CODEC_CODEC_IIR10_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_A90 = SET_BITFIELD(codec->REG_A90, CODEC_CODEC_IIR10_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_A94 = SET_BITFIELD(codec->REG_A94, CODEC_CODEC_IIR10_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_A98 = SET_BITFIELD(codec->REG_A98, CODEC_CODEC_IIR10_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR11) {
        codec->REG_A9C = SET_BITFIELD(codec->REG_A9C, CODEC_CODEC_IIR11_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_AA0 = SET_BITFIELD(codec->REG_AA0, CODEC_CODEC_IIR11_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_AA4 = SET_BITFIELD(codec->REG_AA4, CODEC_CODEC_IIR11_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_AA8 = SET_BITFIELD(codec->REG_AA8, CODEC_CODEC_IIR11_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_AAC = SET_BITFIELD(codec->REG_AAC, CODEC_CODEC_IIR11_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_AB0 = SET_BITFIELD(codec->REG_AB0, CODEC_CODEC_IIR11_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_AB4 = SET_BITFIELD(codec->REG_AB4, CODEC_CODEC_IIR11_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR12) {
        codec->REG_AB8 = SET_BITFIELD(codec->REG_AB8, CODEC_CODEC_IIR12_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_ABC = SET_BITFIELD(codec->REG_ABC, CODEC_CODEC_IIR12_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_AC0 = SET_BITFIELD(codec->REG_AC0, CODEC_CODEC_IIR12_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_AC4 = SET_BITFIELD(codec->REG_AC4, CODEC_CODEC_IIR12_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_AC8 = SET_BITFIELD(codec->REG_AC8, CODEC_CODEC_IIR12_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_ACC = SET_BITFIELD(codec->REG_ACC, CODEC_CODEC_IIR12_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_AD0 = SET_BITFIELD(codec->REG_AD0, CODEC_CODEC_IIR4_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR13) {
        codec->REG_AD4 = SET_BITFIELD(codec->REG_AD4, CODEC_CODEC_IIR13_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_AD8 = SET_BITFIELD(codec->REG_AD8, CODEC_CODEC_IIR13_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_ADC = SET_BITFIELD(codec->REG_ADC, CODEC_CODEC_IIR13_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_AE0 = SET_BITFIELD(codec->REG_AE0, CODEC_CODEC_IIR13_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_AE4 = SET_BITFIELD(codec->REG_AE4, CODEC_CODEC_IIR13_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_AE8 = SET_BITFIELD(codec->REG_AE8, CODEC_CODEC_IIR13_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_AEC = SET_BITFIELD(codec->REG_AEC, CODEC_CODEC_IIR13_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR14) {
        codec->REG_AF0 = SET_BITFIELD(codec->REG_AF0, CODEC_CODEC_IIR14_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_AF4 = SET_BITFIELD(codec->REG_AF4, CODEC_CODEC_IIR14_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_AF8 = SET_BITFIELD(codec->REG_AF8, CODEC_CODEC_IIR14_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_AFC = SET_BITFIELD(codec->REG_AFC, CODEC_CODEC_IIR14_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_B00 = SET_BITFIELD(codec->REG_B00, CODEC_CODEC_IIR14_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_B04 = SET_BITFIELD(codec->REG_B04, CODEC_CODEC_IIR14_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_B08 = SET_BITFIELD(codec->REG_B08, CODEC_CODEC_IIR14_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    } else if (iir_index == ANC_HW_NOTCH_IIR15) {
        codec->REG_B0C = SET_BITFIELD(codec->REG_B0C, CODEC_CODEC_IIR15_ANF_RA, IIR_ANF_RA_VALUE);
        codec->REG_B10 = SET_BITFIELD(codec->REG_B10, CODEC_CODEC_IIR15_ANF_RAS, IIR_ANF_RAS_VALUE);
        codec->REG_B14 = SET_BITFIELD(codec->REG_B14, CODEC_CODEC_IIR15_ANF_ALPHA, IIR_ANF_ALPHA_VALUE);
        codec->REG_B18 = SET_BITFIELD(codec->REG_B18, CODEC_CODEC_IIR15_ANF_DELTA, IIR_ANF_DELTA_VALUE);
        codec->REG_B1C = SET_BITFIELD(codec->REG_B1C, CODEC_CODEC_IIR15_ANF_FLT_TH1, IIR_ANF_FLT_TH1_VALUE);
        codec->REG_B20 = SET_BITFIELD(codec->REG_B20, CODEC_CODEC_IIR15_ANF_FLT_TH2, IIR_ANF_FLT_TH2_VALUE);
        codec->REG_B24 = SET_BITFIELD(codec->REG_B24, CODEC_CODEC_IIR15_ANF_VAR_TH, IIR_ANF_VAR_TH_VALUE);
    }

    return 0;
}

int32_t anc_hw_notch_enable(enum ANC_HW_NOTCH_IIR_ID iir_index)
{
    TRACE(1,"%s: iir_index=%d...",__func__, iir_index);

    anc_hw_notch_set_filter(iir_index);

    if (iir_index == ANC_HW_NOTCH_IIR0) {
        codec->REG_610 &= ~CODEC_CODEC_IIR0_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR1) {
        codec->REG_62C &= ~CODEC_CODEC_IIR1_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR2) {
        codec->REG_648 &= ~CODEC_CODEC_IIR2_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR3) {
        codec->REG_664 &= ~CODEC_CODEC_IIR3_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR4) {
        codec->REG_6A0 &= ~CODEC_CODEC_IIR4_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR6) {
        codec->REG_6BC &= ~CODEC_CODEC_IIR6_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR8) {
        codec->REG_A48 &= ~CODEC_CODEC_IIR8_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR9) {
        codec->REG_A64 &= ~CODEC_CODEC_IIR9_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR10) {
        codec->REG_A80 &= ~CODEC_CODEC_IIR10_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR11) {
        codec->REG_A9C &= ~CODEC_CODEC_IIR11_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR12) {
        codec->REG_AB8 &= ~CODEC_CODEC_IIR12_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR13) {
        codec->REG_AD4 &= ~CODEC_CODEC_IIR13_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR14) {
        codec->REG_AF0 &= ~CODEC_CODEC_IIR14_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR15) {
        codec->REG_B0C &= ~CODEC_CODEC_IIR15_ANF_BYPASS;
    }

    return 0;
}

int32_t anc_hw_notch_disable(enum ANC_HW_NOTCH_IIR_ID iir_index)
{
    TRACE(1,"%s: iir_index=%d...",__func__, iir_index);

    if (iir_index == ANC_HW_NOTCH_IIR0) {
        codec->REG_610 |= CODEC_CODEC_IIR0_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR1) {
        codec->REG_62C |= CODEC_CODEC_IIR1_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR2) {
        codec->REG_648 |= CODEC_CODEC_IIR2_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR3) {
        codec->REG_664 |= CODEC_CODEC_IIR3_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR4) {
        codec->REG_6A0 |= CODEC_CODEC_IIR4_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR6) {
        codec->REG_6BC |= CODEC_CODEC_IIR6_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR8) {
        codec->REG_A48 |= CODEC_CODEC_IIR8_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR9) {
        codec->REG_A64 |= CODEC_CODEC_IIR9_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR10) {
        codec->REG_A80 |= CODEC_CODEC_IIR10_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR11) {
        codec->REG_A9C |= CODEC_CODEC_IIR11_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR12) {
        codec->REG_AB8 |= CODEC_CODEC_IIR12_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR13) {
        codec->REG_AD4 |= CODEC_CODEC_IIR13_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR14) {
        codec->REG_AF0 |= CODEC_CODEC_IIR14_ANF_BYPASS;
    } else if (iir_index == ANC_HW_NOTCH_IIR15) {
        codec->REG_B0C |= CODEC_CODEC_IIR15_ANF_BYPASS;
    }

    return 0;
}

/*******************************FIR hardware filter*********************************/
static bool anc_fir_open_flag = 0;

#if defined(AUDIO_ANC_FIR_HW)
static bool ff_l_fir_open_flag = 0;
aud_fir_item POSSIBLY_UNUSED fir_ff_filtes_l_old;

static bool ff_r_fir_open_flag = 0;
aud_fir_item POSSIBLY_UNUSED fir_ff_filtes_r_old;

static bool tt_l_fir_open_flag = 0;
aud_fir_item POSSIBLY_UNUSED fir_tt_filtes_l_old;

static bool tt_r_fir_open_flag = 0;
aud_fir_item POSSIBLY_UNUSED fir_tt_filtes_r_old;

static bool ff1_l_fir_open_flag = 0;
aud_fir_item POSSIBLY_UNUSED fir_ff1_filtes_l_old;
#endif

int32_t anc_fir_set_status(bool flag)
{
    TRACE(1,"%s: open=%d ...", __func__, flag);

    anc_fir_open_flag = flag;

    return 0;
}

#if defined(AUDIO_ANC_FIR_HW)
#define MAX_FIR_LEN (512)
int anc_set_fir_cfg(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;
    POSSIBLY_UNUSED int i;
    aud_fir_item POSSIBLY_UNUSED *ff_filtes_l = &(cfg->anc_fir_cfg_ff_l);
    aud_fir_item POSSIBLY_UNUSED *ff1_filtes_l = &(cfg->anc_fir_cfg_ff1_l);
    aud_fir_item POSSIBLY_UNUSED *ff_filtes_r = &(cfg->anc_fir_cfg_ff_r);
    aud_fir_item POSSIBLY_UNUSED *tt_filtes_l = &(cfg->anc_fir_cfg_tt_l);
    aud_fir_item POSSIBLY_UNUSED *tt_filtes_r = &(cfg->anc_fir_cfg_tt_r);

    /******************************************************************************/
    if ((anc_type & ANC_FEEDFORWARD && (ff_l_fir_open_flag | ff_r_fir_open_flag) == 0)
       || (anc_type & ANC_FEEDFORWARD1 && (ff1_l_fir_open_flag == 0))
       || (anc_type & ANC_TALKTHRU && (tt_l_fir_open_flag | tt_r_fir_open_flag) == 0)) {
        TRACE(1, "%s: anc_type = %d not opened !!!", __func__, anc_type);
        err = ANC_TYPE_ERR;
        return err;
    }

    if (anc_type == ANC_FEEDFORWARD) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            // setting the feedforward FIR filters;
            if (ff_filtes_l->fir_bypass_flag == 0) {
                if (ff_filtes_l->fir_len > 0) {
                    //NOTE: IF set coef for fir0/1, need to pull down; IF set coef for fir2/3, need to pull up;
                    codec->REG_104 &= ~CODEC_PDU_FS_SWAP;
#ifdef ANC_FIR_WITH_FADE
                    if (!g_fir0_ramp_enabled) {
                        anc_fir_ramp_cfg(ANC_FIR_CH0);
                        g_fir0_ramp_enabled = true;
                    }

                    if (anc_fir_ctrl->fir0_coef_using & FIR_COEF_USING) {
                        for (i = 0; i < ff_filtes_l->fir_len; i++) {
                            anc_fir0_coefs_swap[i] = (int32_t)ff_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir0_coefs_swap[i] = 0;
                        }
                        anc_fir_swap_gain_update(ANC_FIR_CH0);
                        anc_fir_ctrl->fir0_coef_using = FIR_SWAP_COEF_USING;
                        // TRACE(1, "FIR switching 0!");
                    } else if (anc_fir_ctrl->fir0_coef_using & FIR_SWAP_COEF_USING) {
                        for (i = 0; i < ff_filtes_l->fir_len; i++) {
                            anc_fir0_coefs[i] = (int32_t)ff_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir0_coefs[i] = 0;
                        }
                        anc_fir_gain_update(ANC_FIR_CH0);
                        anc_fir_ctrl->fir0_coef_using = FIR_COEF_USING;
                        // TRACE(1, "FIR switching 1!");
                    } else {
                        TRACE(0, "FIR0 switching ERROR !!");
                    }
#else
                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1) == 0) {
                        // feedforward left ch FIR coefs settings
                        for (i = 0; i < ff_filtes_l->fir_len; i++) {
                            anc_fir0_coefs_swap[i] = (int32_t)ff_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir0_coefs_swap[i] = 0;
                        }
                        // TRACE(1, "FIR switching 0!");
                    } else {
                        // feedforward left ch FIR coefs settings
                        for (i = 0; i < ff_filtes_l->fir_len; i++) {
                            anc_fir0_coefs[i] = (int32_t)ff_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir0_coefs[i] = 0;
                        }
                        // TRACE(1, "FIR switching 1!");
                    }

                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1) == 0) {
                        codec->REG_104 |= CODEC_ANC_COEF_SEL_FIR_CH0;
                    } else {
                        codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH0;
                    }
#endif
                    codec->REG_0D0 |= CODEC_CODEC_FF_CH0_FIR_EN;
                    TRACE(1, "FIR switching left!");
                }
            } else {
                TRACE(1, "warning FIR BYPASS!");
                codec->REG_108 = SET_BITFIELD(codec->REG_108, CODEC_FIR_ORDER_CH0, 0);
                codec->REG_0D0 &= ~CODEC_CODEC_FF_CH0_FIR_EN;
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            if (ff_filtes_r->fir_bypass_flag == 0) {
                if (ff_filtes_r->fir_len > 0) {
                    //NOTE: IF set coef for fir0/1, need to pull down; IF set coef for fir2/3, need to pull up;
                    codec->REG_104 |= CODEC_PDU_FS_SWAP;
#ifdef ANC_FIR_WITH_FADE
                    if (!g_fir3_ramp_enabled) {
                        anc_fir_ramp_cfg(ANC_FIR_CH3);
                        g_fir3_ramp_enabled = true;
                    }

                    if (anc_fir_ctrl->fir3_coef_using & FIR_COEF_USING) {
                        for (i = 0; i < ff_filtes_r->fir_len; i++) {
                            anc_fir3_coefs_swap[i] = (int32_t)ff_filtes_r->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir3_coefs_swap[i] = 0;
                        }
                        anc_fir_swap_gain_update(ANC_FIR_CH3);
                        anc_fir_ctrl->fir3_coef_using = FIR_SWAP_COEF_USING;
                        // TRACE(1, "FIR3 switching 0!");
                    } else if (anc_fir_ctrl->fir3_coef_using & FIR_SWAP_COEF_USING) {
                        for (i = 0; i < ff_filtes_r->fir_len; i++) {
                            anc_fir3_coefs[i] = (int32_t)ff_filtes_r->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir3_coefs[i] = 0;
                        }
                        anc_fir_gain_update(ANC_FIR_CH3);
                        anc_fir_ctrl->fir3_coef_using = FIR_COEF_USING;
                        // TRACE(1, "FIR3 switching 1!");
                    } else {
                        TRACE(0, "FIR3 switching ERROR !!");
                    }
#else
                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH3_NEW_SYNC_1) == 0) {
                        for (i = 0; i < ff_filtes_r->fir_len; i++) {
                            anc_fir3_coefs_swap[i] = (int32_t)ff_filtes_r->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir3_coefs_swap[i] = 0;
                        }
                        // TRACE(1, "FIR switching 0!");
                    } else {
                        for (i = 0; i < ff_filtes_r->fir_len; i++) {
                            anc_fir3_coefs[i] = (int32_t)ff_filtes_r->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir3_coefs[i] = 0;
                        }
                        // TRACE(1, "FIR switching 1!");
                    }

                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH3_NEW_SYNC_1) == 0) {
                        codec->REG_104 |= CODEC_ANC_COEF_SEL_FIR_CH3;
                    } else {
                        codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH3;
                    }
#endif
                    codec->REG_0D0 |= CODEC_CODEC_FF_CH1_FIR_EN;
                    TRACE(1, "FIR switching right!");
                }
            } else {
                TRACE(1, "warning FIR BYPASS!");
                codec->REG_120 = SET_BITFIELD(codec->REG_120, CODEC_FIR_ORDER_CH3, 0);
                codec->REG_0D0 &= ~CODEC_CODEC_FF_CH1_FIR_EN;
            }
        }
#endif
    }

    if (anc_type == ANC_TALKTHRU) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            // setting the feedforward FIR filters;
            if (tt_filtes_l->fir_bypass_flag == 0) {
                if (tt_filtes_l->fir_len > 0) {
                    //NOTE: IF set coef for fir0/1, need to pull down; IF set coef for fir2/3, need to pull up;
                    codec->REG_104 &= ~CODEC_PDU_FS_SWAP;
#ifdef ANC_FIR_WITH_FADE
                    if (!g_fir0_ramp_enabled) {
                        anc_fir_ramp_cfg(ANC_FIR_CH0);
                        g_fir0_ramp_enabled = true;
                    }

                    if (anc_fir_ctrl->fir0_coef_using & FIR_COEF_USING) {
                        for (i = 0; i < tt_filtes_l->fir_len; i++) {
                            anc_fir0_coefs_swap[i] = (int32_t)tt_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir0_coefs_swap[i] = 0;
                        }
                        anc_fir_swap_gain_update(ANC_FIR_CH0);
                        anc_fir_ctrl->fir0_coef_using = FIR_SWAP_COEF_USING;
                        // TRACE(1, "FIR TT_L switching 0!");
                    } else if (anc_fir_ctrl->fir0_coef_using & FIR_SWAP_COEF_USING) {
                        for (i = 0; i < tt_filtes_l->fir_len; i++) {
                            anc_fir0_coefs[i] = (int32_t)tt_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir0_coefs[i] = 0;
                        }
                        anc_fir_gain_update(ANC_FIR_CH0);
                        anc_fir_ctrl->fir0_coef_using = FIR_COEF_USING;
                        // TRACE(1, "FIR TT_L switching 1!");
                    } else {
                        TRACE(0, "FIR0 TT_L switching ERROR !!");
                    }
#else
                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1) == 0) {
                        // feedforward left ch FIR coefs settings
                        for (i = 0; i < tt_filtes_l->fir_len; i++) {
                            anc_fir0_coefs_swap[i] = (int32_t)tt_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir0_coefs_swap[i] = 0;
                        }
                        // TRACE(1, "FIR switching 0!");
                    } else {
                        // feedforward left ch FIR coefs settings
                        for (i = 0; i < tt_filtes_l->fir_len; i++) {
                            anc_fir0_coefs[i] = (int32_t)tt_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir0_coefs[i] = 0;
                        }
                        // TRACE(1, "FIR switching 1!");
                    }

                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH0_NEW_SYNC_1) == 0) {
                        codec->REG_104 |= CODEC_ANC_COEF_SEL_FIR_CH0;
                    } else {
                        codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH0;
                    }
#endif
                    codec->REG_0D0 |= CODEC_CODEC_TT_CH0_FIR_EN;
                    TRACE(1, "FIR switching left!");
                }
            } else {
                TRACE(1, "warning FIR BYPASS!");
                codec->REG_108 = SET_BITFIELD(codec->REG_108, CODEC_FIR_ORDER_CH0, 0);
                codec->REG_0D0 &= ~CODEC_CODEC_TT_CH0_FIR_EN;
            }
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            if (tt_filtes_r->fir_bypass_flag == 0) {
                if (tt_filtes_r->fir_len > 0) {
                    //NOTE: IF set coef for fir0/1, need to pull down; IF set coef for fir2/3, need to pull up;
                    codec->REG_104 |= CODEC_PDU_FS_SWAP;
#ifdef ANC_FIR_WITH_FADE
                    if (!g_fir2_ramp_enabled) {
                        anc_fir_ramp_cfg(ANC_FIR_CH2);
                        g_fir2_ramp_enabled = true;
                    }

                    if (anc_fir_ctrl->fir2_coef_using & FIR_COEF_USING) {
                        for (i = 0; i < tt_filtes_r->fir_len; i++) {
                            anc_fir2_coefs_swap[i] = (int32_t)tt_filtes_r->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir2_coefs_swap[i] = 0;
                        }
                        anc_fir_swap_gain_update(ANC_FIR_CH2);
                        anc_fir_ctrl->fir2_coef_using = FIR_SWAP_COEF_USING;
                        // TRACE(1, "FIR TT_R switching 0!");
                    } else if (anc_fir_ctrl->fir2_coef_using & FIR_SWAP_COEF_USING) {
                        for (i = 0; i < tt_filtes_r->fir_len; i++) {
                            anc_fir2_coefs[i] = (int32_t)tt_filtes_r->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir2_coefs[i] = 0;
                        }
                        anc_fir_gain_update(ANC_FIR_CH2);
                        anc_fir_ctrl->fir2_coef_using = FIR_COEF_USING;
                        // TRACE(1, "FIR TT_R switching 1!");
                    } else {
                        TRACE(0, "FIR2 TT_R switching ERROR !!");
                    }
#else
                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH2_NEW_SYNC_1) == 0) {
                        for (i = 0; i < tt_filtes_r->fir_len; i++) {
                            anc_fir2_coefs_swap[i] = (int32_t)tt_filtes_r->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir2_coefs_swap[i] = 0;
                        }
                        // TRACE(1, "FIR switching 0!");
                    } else {
                        for (i = 0; i < tt_filtes_r->fir_len; i++) {
                            anc_fir2_coefs[i] = (int32_t)tt_filtes_r->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir2_coefs[i] = 0;
                        }
                        // TRACE(1, "FIR switching 1!");
                    }

                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH2_NEW_SYNC_1) == 0) {
                        codec->REG_104 |= CODEC_ANC_COEF_SEL_FIR_CH2;
                    } else {
                        codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH2;
                    }
#endif
                    codec->REG_0D0 |= CODEC_CODEC_TT_CH1_FIR_EN;
                    TRACE(1, "FIR switching right!");
                }
            } else {
                TRACE(1, "warning FIR BYPASS!");
                codec->REG_118 = SET_BITFIELD(codec->REG_118, CODEC_FIR_ORDER_CH2, 0);
                codec->REG_0D0 &= ~CODEC_CODEC_TT_CH1_FIR_EN;
            }
        }
#endif
    }

    if (anc_type == ANC_FEEDFORWARD1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            if (ff1_filtes_l->fir_bypass_flag == 0) {
                if (ff1_filtes_l->fir_len > 0) {
                    //NOTE: IF set coef for fir0/1, need to pull down; IF set coef for fir2/3, need to pull up;
                    codec->REG_104 &= ~CODEC_PDU_FS_SWAP;
#ifdef ANC_FIR_WITH_FADE
                    if (!g_fir1_ramp_enabled) {
                        anc_fir_ramp_cfg(ANC_FIR_CH1);
                        g_fir1_ramp_enabled = true;
                    }

                    if (anc_fir_ctrl->fir1_coef_using & FIR_COEF_USING) {
                        for (i = 0; i < ff1_filtes_l->fir_len; i++) {
                            anc_fir1_coefs_swap[i] = (int32_t)ff1_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir1_coefs_swap[i] = 0;
                        }
                        anc_fir_swap_gain_update(ANC_FIR_CH1);
                        anc_fir_ctrl->fir1_coef_using = FIR_SWAP_COEF_USING;
                        // TRACE(1, "FIR1 switching 0!");
                    } else if (anc_fir_ctrl->fir1_coef_using & FIR_SWAP_COEF_USING) {
                        for (i = 0; i < ff1_filtes_l->fir_len; i++) {
                            anc_fir1_coefs[i] = (int32_t)ff1_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir1_coefs[i] = 0;
                        }
                        anc_fir_gain_update(ANC_FIR_CH1);
                        anc_fir_ctrl->fir1_coef_using = FIR_COEF_USING;
                        // TRACE(1, "FIR1 switching 1!");
                    } else {
                        TRACE(0, "FIR0 switching ERROR !!");
                    }
#else
                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH1_NEW_SYNC_1) == 0) {
                        for (i = 0; i < ff1_filtes_l->fir_len; i++) {
                            anc_fir1_coefs_swap[i] = (int32_t)ff1_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir1_coefs_swap[i] = 0;
                        }
                        // TRACE(1, "FIR switching 0!");
                    } else {
                        for (i = 0; i < ff1_filtes_l->fir_len; i++) {
                            anc_fir1_coefs[i] = (int32_t)ff1_filtes_l->fir_coef[i];
                        }
                        for (; i < MAX_FIR_LEN; i++) {
                            anc_fir1_coefs[i] = 0;
                        }
                        // TRACE(1, "FIR switching 1!");
                    }

                    if ((codec->REG_104 & CODEC_ANC_COEF_SEL_FIR_CH1_NEW_SYNC_1) == 0) {
                        codec->REG_104 |= CODEC_ANC_COEF_SEL_FIR_CH1;
                    } else {
                        codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH1;
                    }
#endif
                    codec->REG_904 |= CODEC_CODEC_FF1_CH0_FIR_EN;
                    TRACE(1, "FIR switching left!");
                }
            } else {
                TRACE(1, "warning FIR BYPASS!");
                codec->REG_110 = SET_BITFIELD(codec->REG_110, CODEC_FIR_ORDER_CH1, 0);
                codec->REG_904 &= ~CODEC_CODEC_FF1_CH0_FIR_EN;
            }
        }
#endif
    }
    return err;
}
#endif

static int iir_filter_para_copy(iir_parameter *filtes_old,const aud_item *filtes_new,uint16_t iir_counter)
{
    filtes_old->iir_bypass_flag = filtes_new->iir_bypass_flag;
    filtes_old->iir_counter = filtes_new->iir_counter;

    int i;

    if (filtes_new->iir_counter > iir_counter) {
        TRACE(1,"%s: warning filtes_new->iir_counter:%d",__func__,filtes_new->iir_counter);
        filtes_old->iir_counter = iir_counter;
    }
    else if (filtes_new->iir_counter <= 0) {
        TRACE(1,"%s: warning filtes_new->iir_counter:%d",__func__,filtes_new->iir_counter);
        filtes_old->iir_counter = 0;
        filtes_old->iir_bypass_flag = 1;
    }

    for (i = 0; i < filtes_old->iir_counter; i++) {
        filtes_old->iir_coef[i] = filtes_new->iir_coef[i];
    }

    for ( ; i < iir_counter; i++) {
        filtes_old->iir_coef[i].coef_a[0] = FIXED_COEF_Q;
        filtes_old->iir_coef[i].coef_a[1] = 0;
        filtes_old->iir_coef[i].coef_a[2] = 0;
        filtes_old->iir_coef[i].coef_b[0] = FIXED_COEF_Q;
        filtes_old->iir_coef[i].coef_b[1] = 0;
        filtes_old->iir_coef[i].coef_b[2] = 0;
    }

    filtes_old->total_gain = filtes_new->total_gain;
    filtes_old->iir_counter = iir_counter;

    return 0;
}


static int iir_filter_coef_copy(volatile struct _anc_iir_coefs *iir_coefs, iir_parameter * __restrict filtes_old)
{
    int i;

    for (i = 0; i< filtes_old->iir_counter; i++) {
        iir_coefs[i].a1 = -filtes_old->iir_coef[i].coef_a[1];
        iir_coefs[i].a2 = -filtes_old->iir_coef[i].coef_a[2];
        iir_coefs[i].b0 = filtes_old->iir_coef[i].coef_b[0];
        iir_coefs[i].b1 = filtes_old->iir_coef[i].coef_b[1];
        iir_coefs[i].b2 = filtes_old->iir_coef[i].coef_b[2];
    }

    if(filtes_old->iir_counter > 0) {
        iir_coefs[0].b0 = (int32_t)((filtes_old->iir_coef[0].coef_b[0]*(int64_t)filtes_old->total_gain)>>GAIN_Q);
        iir_coefs[0].b1 = (int32_t)((filtes_old->iir_coef[0].coef_b[1]*(int64_t)filtes_old->total_gain)>>GAIN_Q);
        iir_coefs[0].b2 = (int32_t)((filtes_old->iir_coef[0].coef_b[2]*(int64_t)filtes_old->total_gain)>>GAIN_Q);
    }

    return 0;
}

static int iir_coef_copy(volatile struct _anc_iir_coefs *iir_coefs, anc_iir_coefs * __restrict filtes_old)
{
#if 0
    TRACE(1,"%s: iir_coefs:0x%x",__func__,(uint32_t)iir_coefs);
    TRACE(1,"%s: -filtes_old->coef_a[1]:0x%x",__func__,-filtes_old->coef_a[1]);
    TRACE(1,"%s: -filtes_old->coef_a[2]:0x%x",__func__, -filtes_old->coef_a[2]);
    TRACE(1,"%s: -filtes_old->coef_a[0]:0x%x",__func__, filtes_old->coef_b[0]);
    TRACE(1,"%s: -filtes_old->coef_b[1]:0x%x",__func__, filtes_old->coef_b[1]);
    TRACE(1,"%s: -filtes_old->coef_b[2]:0x%x",__func__, filtes_old->coef_b[2]);
#endif
    iir_coefs->a1 = -filtes_old->coef_a[1];
    iir_coefs->a2 = -filtes_old->coef_a[2];
    iir_coefs->b0 = filtes_old->coef_b[0];
    iir_coefs->b1 = filtes_old->coef_b[1];
    iir_coefs->b2 = filtes_old->coef_b[2];

    return 0;
}

static bool anc_debug_en = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
static int iir0_gaina_cfg_gain(void)
{
    int32_t iir0_gaina;
    uint32_t lock;

#if defined(ANC_FF_CHECK)
    iir0_gaina=(int32_t)((((float)ff_ramp_coef_l/512.0f)*((float)ff_ramp_gain_l/512.0f)*((float)ff_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir0_gaina=(int32_t)((((float)ff_ramp_coef_l/512.0f)*((float)ff_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir0_gaina:%d",__func__,iir0_gaina);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR0_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_0);
#endif
        codec->REG_260 = SET_BITFIELD(codec->REG_260, CODEC_CODEC_IIR0_GAINA_EXT, iir0_gaina);
        codec->REG_264 = SET_BITFIELD(codec->REG_264, CODEC_CODEC_IIR0_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir0_gaina:%d, REG_260=%d",__func__,iir0_gaina, GET_BITFIELD(codec->REG_260, CODEC_CODEC_IIR0_GAINA_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir0_gaina_sync = GET_BITFIELD(codec->REG_2A0, CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC);
        int32_t iir0_gainb_sync = GET_BITFIELD(codec->REG_2A4, CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR0_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2A0, CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC) != iir0_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2A4, CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC) != iir0_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir0_gaina:%d, REG_260=%d, REG_2A0=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir0_gaina,
                                                            GET_BITFIELD(codec->REG_260, CODEC_CODEC_IIR0_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2A0, CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir0_gainb_cfg_gain(void)
{
    int32_t iir0_gainb;
    uint32_t lock;

#if defined(ANC_FF_CHECK)
    iir0_gainb=(int32_t)((((float)ff_ramp_coef_l/512.0f)*((float)ff_ramp_gain_l/512.0f)*((float)ff_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir0_gainb=(int32_t)((((float)ff_ramp_coef_l/512.0f)*((float)ff_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir0_gainb:%d",__func__,iir0_gainb);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR0_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_0);
#endif
        codec->REG_260 = SET_BITFIELD(codec->REG_260, CODEC_CODEC_IIR0_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_264 = SET_BITFIELD(codec->REG_264, CODEC_CODEC_IIR0_GAINB_EXT, iir0_gainb);
        hal_sys_timer_delay_us(1);
        if (anc_debug_en) {
            TRACE(1,"%s:iir0_gainb:%d, REG_264=%d",__func__,iir0_gainb, GET_BITFIELD(codec->REG_264, CODEC_CODEC_IIR0_GAINB_EXT));
        }
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir0_gaina_sync = GET_BITFIELD(codec->REG_2A0, CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC);
        int32_t iir0_gainb_sync = GET_BITFIELD(codec->REG_2A4, CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR0_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2A0, CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC) != iir0_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2A4, CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC) != iir0_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir0_gainb:%d, REG_264=%d, REG_2A4=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir0_gainb,
                                                            GET_BITFIELD(codec->REG_264, CODEC_CODEC_IIR0_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2A4, CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir8_gaina_cfg_gain(void)
{
    int32_t iir8_gaina;
    uint32_t lock;

#if defined(ANC_FF1_CHECK)
    iir8_gaina=(int32_t)((((float)ff1_ramp_coef_l/512.0f)*((float)ff1_ramp_gain_l/512.0f)*((float)ff1_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir8_gaina=(int32_t)((((float)ff1_ramp_coef_l/512.0f)*((float)ff1_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    // TRACE(1,"%s:iir8_gaina:%d",__func__,iir8_gaina);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR8_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_8);
#endif
        codec->REG_94C = SET_BITFIELD(codec->REG_94C, CODEC_CODEC_IIR8_GAINA_EXT, iir8_gaina);
        codec->REG_950 = SET_BITFIELD(codec->REG_950, CODEC_CODEC_IIR8_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir8_gaina:%d, REG_94C=%d",__func__,iir8_gaina, GET_BITFIELD(codec->REG_94C, CODEC_CODEC_IIR8_GAINA_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir8_gaina_sync = GET_BITFIELD(codec->REG_99C, CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC);
        int32_t iir8_gainb_sync = GET_BITFIELD(codec->REG_9A0, CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR8_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_99C, CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC) != iir8_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9A0, CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC) != iir8_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir8_gaina:%d, REG_94C=%d, REG_99C=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir8_gaina,
                                                            GET_BITFIELD(codec->REG_94C, CODEC_CODEC_IIR8_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_99C, CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir8_gainb_cfg_gain(void)
{
    int32_t iir8_gainb;
    uint32_t lock;

#if defined(ANC_FF1_CHECK)
    iir8_gainb=(int32_t)((((float)ff1_ramp_coef_l/512.0f)*((float)ff1_ramp_gain_l/512.0f)*((float)ff1_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir8_gainb=(int32_t)((((float)ff1_ramp_coef_l/512.0f)*((float)ff1_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    // TRACE(1,"%s:iir8_gainb:%d",__func__,iir8_gainb);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR8_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_8);
#endif
        codec->REG_94C = SET_BITFIELD(codec->REG_94C, CODEC_CODEC_IIR8_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_950 = SET_BITFIELD(codec->REG_950, CODEC_CODEC_IIR8_GAINB_EXT, iir8_gainb);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir8_gainb:%d, REG_950=%d",__func__,iir8_gainb, GET_BITFIELD(codec->REG_950, CODEC_CODEC_IIR8_GAINB_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir8_gaina_sync = GET_BITFIELD(codec->REG_99C, CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC);
        int32_t iir8_gainb_sync = GET_BITFIELD(codec->REG_9A0, CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR8_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_99C, CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC) != iir8_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9A0, CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC) != iir8_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir8_gainb:%d, REG_950=%d, REG_9A0=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir8_gainb,
                                                            GET_BITFIELD(codec->REG_950, CODEC_CODEC_IIR8_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9A0, CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir9_gaina_cfg_gain(void)
{
    int32_t iir9_gaina;
    uint32_t lock;

#if defined(ANC_FF2_CHECK)
    iir9_gaina=(int32_t)((((float)ff2_ramp_coef_l/512.0f)*((float)ff2_ramp_gain_l/512.0f)*((float)ff2_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir9_gaina=(int32_t)((((float)ff2_ramp_coef_l/512.0f)*((float)ff2_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir9_gaina:%d",__func__,iir9_gaina);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR9_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_9);
#endif
        codec->REG_954 = SET_BITFIELD(codec->REG_954, CODEC_CODEC_IIR9_GAINA_EXT, iir9_gaina);
        codec->REG_958 = SET_BITFIELD(codec->REG_958, CODEC_CODEC_IIR9_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir9_gaina:%d, REG_954=%d",__func__,iir9_gaina, GET_BITFIELD(codec->REG_954, CODEC_CODEC_IIR9_GAINA_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir9_gaina_sync = GET_BITFIELD(codec->REG_9A4, CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC);
        int32_t iir9_gainb_sync = GET_BITFIELD(codec->REG_9A8, CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR9_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9A4, CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC) != iir9_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9A8, CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC) != iir9_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir9_gaina:%d, REG_954=%d, REG_9A4=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir9_gaina,
                                                            GET_BITFIELD(codec->REG_954, CODEC_CODEC_IIR9_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_9A4, CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir9_gainb_cfg_gain(void)
{
    int32_t iir9_gainb;
    uint32_t lock;

#if defined(ANC_FF2_CHECK)
    iir9_gainb=(int32_t)((((float)ff2_ramp_coef_l/512.0f)*((float)ff2_ramp_gain_l/512.0f)*((float)ff2_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir9_gainb=(int32_t)((((float)ff2_ramp_coef_l/512.0f)*((float)ff2_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir9_gainb:%d",__func__,iir9_gainb);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR9_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_9);
#endif
        codec->REG_954 = SET_BITFIELD(codec->REG_954, CODEC_CODEC_IIR9_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_958 = SET_BITFIELD(codec->REG_958, CODEC_CODEC_IIR9_GAINB_EXT, iir9_gainb);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir9_gainb:%d, REG_958=%d",__func__,iir9_gainb, GET_BITFIELD(codec->REG_958, CODEC_CODEC_IIR9_GAINB_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir9_gaina_sync = GET_BITFIELD(codec->REG_9A4, CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC);
        int32_t iir9_gainb_sync = GET_BITFIELD(codec->REG_9A8, CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR9_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9A4, CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC) != iir9_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9A8, CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC) != iir9_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir9_gainb:%d, REG_958=%d, REG_9A8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir9_gainb,
                                                            GET_BITFIELD(codec->REG_958, CODEC_CODEC_IIR9_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9A8, CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir10_gaina_cfg_gain(void)
{
    int32_t iir10_gaina;
    uint32_t lock;

#if defined(ANC_FF3_CHECK)
    iir10_gaina=(int32_t)((((float)ff3_ramp_coef_l/512.0f)*((float)ff3_ramp_gain_l/512.0f)*((float)ff3_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir10_gaina=(int32_t)((((float)ff3_ramp_coef_l/512.0f)*((float)ff3_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir10_gaina:%d",__func__,iir10_gaina);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR10_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_10);
#endif
        codec->REG_95C = SET_BITFIELD(codec->REG_95C, CODEC_CODEC_IIR10_GAINA_EXT, iir10_gaina);
        codec->REG_960 = SET_BITFIELD(codec->REG_960, CODEC_CODEC_IIR10_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir10_gaina:%d, REG_95C=%d",__func__,iir10_gaina, GET_BITFIELD(codec->REG_95C, CODEC_CODEC_IIR10_GAINA_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir10_gaina_sync = GET_BITFIELD(codec->REG_9AC, CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC);
        int32_t iir10_gainb_sync = GET_BITFIELD(codec->REG_9B0, CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR10_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9AC, CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC) != iir10_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9B0, CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC) != iir10_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir10_gaina:%d, REG_95C=%d, REG_9AC=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir10_gaina,
                                                            GET_BITFIELD(codec->REG_95C, CODEC_CODEC_IIR10_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_9AC, CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir10_gainb_cfg_gain(void)
{
    int32_t iir10_gainb;
    uint32_t lock;

#if defined(ANC_FF3_CHECK)
    iir10_gainb=(int32_t)((((float)ff3_ramp_coef_l/512.0f)*((float)ff3_ramp_gain_l/512.0f)*((float)ff3_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir10_gainb=(int32_t)((((float)ff3_ramp_coef_l/512.0f)*((float)ff3_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir10_gainb:%d",__func__,iir10_gainb);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR10_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_10);
#endif
        codec->REG_95C = SET_BITFIELD(codec->REG_95C, CODEC_CODEC_IIR10_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_960 = SET_BITFIELD(codec->REG_960, CODEC_CODEC_IIR10_GAINB_EXT, iir10_gainb);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir10_gainb:%d, REG_960=%d",__func__,iir10_gainb, GET_BITFIELD(codec->REG_960, CODEC_CODEC_IIR10_GAINB_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir10_gaina_sync = GET_BITFIELD(codec->REG_9AC, CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC);
        int32_t iir10_gainb_sync = GET_BITFIELD(codec->REG_9B0, CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR10_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9AC, CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC) != iir10_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9B0, CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC) != iir10_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir10_gainb:%d, REG_960=%d, REG_9B0=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir10_gainb,
                                                            GET_BITFIELD(codec->REG_960, CODEC_CODEC_IIR10_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9B0, CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

#if defined(AUDIO_ANC_TT_HW)
static int iir1_gaina_cfg_gain(void)
{
    int32_t iir1_gaina;
    uint32_t lock;

#if defined(ANC_TT_CHECK)
    iir1_gaina=(int32_t)((((float)tt_ramp_coef_l/512.0f)*((float)tt_ramp_gain_l/512.0f)*((float)tt_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir1_gaina=(int32_t)((((float)tt_ramp_coef_l/512.0f)*((float)tt_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    // TRACE(1,"%s:iir1_gaina:%d",__func__,iir1_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR1_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_1);
#endif
        codec->REG_268 = SET_BITFIELD(codec->REG_268, CODEC_CODEC_IIR1_GAINA_EXT, iir1_gaina);
        codec->REG_26C = SET_BITFIELD(codec->REG_26C, CODEC_CODEC_IIR1_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir1_gaina_sync = GET_BITFIELD(codec->REG_2A8, CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC);
        int32_t iir1_gainb_sync = GET_BITFIELD(codec->REG_2AC, CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR1_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2A8, CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC) != iir1_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2AC, CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC) != iir1_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir1_gaina:%d, REG_268=%d, REG_2A8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir1_gaina,
                                                            GET_BITFIELD(codec->REG_268, CODEC_CODEC_IIR1_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2A8, CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC));
            TRACE(1,"%s:REG_26C=%d, REG_2AC=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,
                                                            GET_BITFIELD(codec->REG_26C, CODEC_CODEC_IIR1_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2AC, CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir1_gainb_cfg_gain(void)
{
    int32_t iir1_gainb;
    uint32_t lock;

#if defined(ANC_TT_CHECK)
    iir1_gainb=(int32_t)((((float)tt_ramp_coef_l/512.0f)*((float)tt_ramp_gain_l/512.0f)*((float)tt_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir1_gainb=(int32_t)((((float)tt_ramp_coef_l/512.0f)*((float)tt_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    // TRACE(1,"%s:iir1_gainb:%d",__func__,iir1_gainb);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR1_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_1);
#endif
        codec->REG_268 = SET_BITFIELD(codec->REG_268, CODEC_CODEC_IIR1_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_26C = SET_BITFIELD(codec->REG_26C, CODEC_CODEC_IIR1_GAINB_EXT, iir1_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir1_gaina_sync = GET_BITFIELD(codec->REG_2A8, CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC);
        int32_t iir1_gainb_sync = GET_BITFIELD(codec->REG_2AC, CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR1_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);

        if ((GET_BITFIELD(codec->REG_2A8, CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC) != iir1_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2AC, CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC) != iir1_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s: REG_268=%d, REG_2A8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,
                                                            GET_BITFIELD(codec->REG_268, CODEC_CODEC_IIR1_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2A8, CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC));
            TRACE(1,"%s:iir1_gainb:%d, REG_26C=%d, REG_2AC=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir1_gainb,
                                                            GET_BITFIELD(codec->REG_26C, CODEC_CODEC_IIR1_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2AC, CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}
#endif

static int iir4_gaina_cfg_gain(void)
{
    int32_t iir4_gaina;
    uint32_t lock;

#if defined(ANC_FB_CHECK)
    iir4_gaina=(int32_t)((((float)fb_ramp_coef_l/512.0f)*((float)fb_ramp_gain_l/512.0f)*((float)fb_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir4_gaina=(int32_t)((((float)fb_ramp_coef_l/512.0f)*((float)fb_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    ANC_RAMP_LOG_D("%s:ramp ms cur=%d, ramp step cur=%d, ramp ms new=%d, ramp step new=%d...",__func__,
                                                                                       g_anc_linear_ramp_ms_curr,
                                                                                       g_anc_linear_ramp_step_curr,
                                                                                       g_anc_linear_ramp_ms_new,
                                                                                       g_anc_linear_ramp_step_new);
    ANC_RAMP_LOG_D("%s:iir4_gaina:%d",__func__,iir4_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR4_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_4);
#endif
        codec->REG_280 = SET_BITFIELD(codec->REG_280, CODEC_CODEC_IIR4_GAINA_EXT, iir4_gaina);
        codec->REG_284 = SET_BITFIELD(codec->REG_284, CODEC_CODEC_IIR4_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir4_gaina:%d, REG_280=%d",__func__,iir4_gaina, GET_BITFIELD(codec->REG_280, CODEC_CODEC_IIR4_GAINA_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir4_gaina_sync = GET_BITFIELD(codec->REG_2C0, CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC);
        int32_t iir4_gainb_sync = GET_BITFIELD(codec->REG_2C4, CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR4_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2C0, CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC) != iir4_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2C4, CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC) != iir4_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir4_gaina:%d, REG_280=%d, REG_2C0=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir4_gaina,
                                                            GET_BITFIELD(codec->REG_280, CODEC_CODEC_IIR4_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2C0, CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}

static int iir4_gainb_cfg_gain(void)
{
    int32_t iir4_gainb;
    uint32_t lock;

#if defined(ANC_FB_CHECK)
    iir4_gainb=(int32_t)((((float)fb_ramp_coef_l/512.0f)*((float)fb_ramp_gain_l/512.0f)*((float)fb_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir4_gainb=(int32_t)((((float)fb_ramp_coef_l/512.0f)*((float)fb_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    ANC_RAMP_LOG_D("%s:ramp ms cur=%d, ramp step cur=%d, ramp ms new=%d, ramp step new=%d...",__func__,
                                                                                       g_anc_linear_ramp_ms_curr,
                                                                                       g_anc_linear_ramp_step_curr,
                                                                                       g_anc_linear_ramp_ms_new,
                                                                                       g_anc_linear_ramp_step_new);
    ANC_RAMP_LOG_D("%s:iir4_gainb:%d",__func__,iir4_gainb);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR4_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_4);
#endif
        codec->REG_280 = SET_BITFIELD(codec->REG_280, CODEC_CODEC_IIR4_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_284 = SET_BITFIELD(codec->REG_284, CODEC_CODEC_IIR4_GAINB_EXT, iir4_gainb);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir4_gainb:%d, REG_284=%d",__func__,iir4_gainb, GET_BITFIELD(codec->REG_284, CODEC_CODEC_IIR4_GAINB_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir4_gaina_sync = GET_BITFIELD(codec->REG_2C0, CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC);
        int32_t iir4_gainb_sync = GET_BITFIELD(codec->REG_2C4, CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR4_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2C0, CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC) != iir4_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2C4, CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC) != iir4_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir4_gainb:%d, REG_284=%d, REG_2C4=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir4_gainb,
                                                            GET_BITFIELD(codec->REG_284, CODEC_CODEC_IIR4_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2C4, CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir11_gaina_cfg_gain(void)
{
    int32_t iir11_gaina;
    uint32_t lock;

#if defined(ANC_FB1_CHECK)
    iir11_gaina=(int32_t)((((float)fb1_ramp_coef_l/512.0f)*((float)fb1_ramp_gain_l/512.0f)*((float)fb1_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir11_gaina=(int32_t)((((float)fb1_ramp_coef_l/512.0f)*((float)fb1_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    ANC_RAMP_LOG_D("%s:ramp ms cur=%d, ramp step cur=%d, ramp ms new=%d, ramp step new=%d...",__func__,
                                                                                       g_anc_linear_ramp_ms_curr,
                                                                                       g_anc_linear_ramp_step_curr,
                                                                                       g_anc_linear_ramp_ms_new,
                                                                                       g_anc_linear_ramp_step_new);
    ANC_RAMP_LOG_D("%s:iir11_gaina:%d",__func__,iir11_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR11_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_11);
#endif
        codec->REG_964 = SET_BITFIELD(codec->REG_964, CODEC_CODEC_IIR11_GAINA_EXT, iir11_gaina);
        codec->REG_968 = SET_BITFIELD(codec->REG_968, CODEC_CODEC_IIR11_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir11_gaina:%d, REG_964=%d",__func__,iir11_gaina, GET_BITFIELD(codec->REG_964, CODEC_CODEC_IIR11_GAINA_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir11_gaina_sync = GET_BITFIELD(codec->REG_9B4, CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC);
        int32_t iir11_gainb_sync = GET_BITFIELD(codec->REG_9B8, CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR11_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9B4, CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC) != iir11_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9B8, CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC) != iir11_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir11_gaina:%d, REG_964=%d, REG_9B4=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir11_gaina,
                                                            GET_BITFIELD(codec->REG_964, CODEC_CODEC_IIR11_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_9B4, CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}

static int iir11_gainb_cfg_gain(void)
{
    int32_t iir11_gainb;
    uint32_t lock;

#if defined(ANC_FB1_CHECK)
    iir11_gainb=(int32_t)((((float)fb1_ramp_coef_l/512.0f)*((float)fb1_ramp_gain_l/512.0f)*((float)fb1_howling_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir11_gainb=(int32_t)((((float)fb1_ramp_coef_l/512.0f)*((float)fb1_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    ANC_RAMP_LOG_D("%s:ramp ms cur=%d, ramp step cur=%d, ramp ms new=%d, ramp step new=%d...",__func__,
                                                                                       g_anc_linear_ramp_ms_curr,
                                                                                       g_anc_linear_ramp_step_curr,
                                                                                       g_anc_linear_ramp_ms_new,
                                                                                       g_anc_linear_ramp_step_new);
    ANC_RAMP_LOG_D("%s:iir11_gainb:%d",__func__,iir11_gainb);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR11_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_11);
#endif
        codec->REG_964 = SET_BITFIELD(codec->REG_964, CODEC_CODEC_IIR11_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_968 = SET_BITFIELD(codec->REG_968, CODEC_CODEC_IIR11_GAINB_EXT, iir11_gainb);
        hal_sys_timer_delay_us(1);
        // TRACE(1,"%s:iir11_gainb:%d, REG_968=%d",__func__,iir11_gainb, GET_BITFIELD(codec->REG_968, CODEC_CODEC_IIR11_GAINB_EXT));
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir11_gaina_sync = GET_BITFIELD(codec->REG_9B4, CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC);
        int32_t iir11_gainb_sync = GET_BITFIELD(codec->REG_9B8, CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR11_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9B4, CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC) != iir11_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9B8, CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC) != iir11_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir11_gainb:%d, REG_968=%d, REG_9B8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir11_gainb,
                                                            GET_BITFIELD(codec->REG_968, CODEC_CODEC_IIR11_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9B8, CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

#if defined(AUDIO_ANC_FB_MC_HW)
static int iir5_gaina_cfg_gain(void)
{
    int32_t iir5_gaina;
    uint32_t lock;

    iir5_gaina=(int32_t)((((float)mc_ramp_coef_l/512.0f)*((float)mc_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);

    //TRACE(1,"%s:iir5_gaina:%d",__func__,iir5_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR5_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_5);
#endif
        codec->REG_288 = SET_BITFIELD(codec->REG_288, CODEC_CODEC_IIR5_GAINA_EXT, iir5_gaina);
        codec->REG_28C = SET_BITFIELD(codec->REG_28C, CODEC_CODEC_IIR5_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir5_gaina_sync = GET_BITFIELD(codec->REG_2C8, CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC);
        int32_t iir5_gainb_sync = GET_BITFIELD(codec->REG_2CC, CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR5_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2C8, CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC) != iir5_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2CC, CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC) != iir5_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir5_gaina:%d, REG_288=%d, REG_2C8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir5_gaina,
                                                            GET_BITFIELD(codec->REG_288, CODEC_CODEC_IIR5_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2C8, CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}

static int iir5_gainb_cfg_gain(void)
{
    int32_t iir5_gainb;
    uint32_t lock;

    iir5_gainb=(int32_t)((((float)mc_ramp_coef_l/512.0f)*((float)mc_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);

    //TRACE(1,"%s:iir5_gaina:%d",__func__,iir5_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR5_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_5);
#endif
        codec->REG_288 = SET_BITFIELD(codec->REG_288, CODEC_CODEC_IIR5_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_28C = SET_BITFIELD(codec->REG_28C, CODEC_CODEC_IIR5_GAINB_EXT, iir5_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir5_gaina_sync = GET_BITFIELD(codec->REG_2C8, CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC);
        int32_t iir5_gainb_sync = GET_BITFIELD(codec->REG_2CC, CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR5_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2C8, CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC) != iir5_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2CC, CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC) != iir5_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir5_gainb:%d, REG_28C=%d, REG_2CC=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir5_gainb,
                                                            GET_BITFIELD(codec->REG_28C, CODEC_CODEC_IIR5_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2CC, CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}

#if defined(AUDIO_ANC_FB_MC1_HW)
static int iir16_gaina_cfg_gain(void)
{
    int32_t iir16_gaina;
    uint32_t lock;

    iir16_gaina=(int32_t)((((float)mc1_ramp_coef_l/512.0f)*((float)mc1_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);

    //TRACE(1,"%s:iir16_gaina:%d",__func__,iir16_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR16_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_16);
#endif
        codec->REG_98C = SET_BITFIELD(codec->REG_98C, CODEC_CODEC_IIR16_GAINA_EXT, iir16_gaina);
        codec->REG_990 = SET_BITFIELD(codec->REG_990, CODEC_CODEC_IIR16_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir16_gaina_sync = GET_BITFIELD(codec->REG_9DC, CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC);
        int32_t iir16_gainb_sync = GET_BITFIELD(codec->REG_9E0, CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR16_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9DC, CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC) != iir16_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9E0, CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC) != iir16_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {

            TRACE(1,"%s:iir16_gaina:%d, REG_98C=%d, REG_9DC=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir16_gaina,
                                                            GET_BITFIELD(codec->REG_98C, CODEC_CODEC_IIR16_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_9DC, CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}

static int iir16_gainb_cfg_gain(void)
{
    int32_t iir16_gainb;
    uint32_t lock;

    iir16_gainb=(int32_t)((((float)mc1_ramp_coef_l/512.0f)*((float)mc1_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);

    //TRACE(1,"%s:iir16_gaina:%d",__func__,iir16_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR16_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_16);
#endif
        codec->REG_98C = SET_BITFIELD(codec->REG_98C, CODEC_CODEC_IIR16_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_990 = SET_BITFIELD(codec->REG_990, CODEC_CODEC_IIR16_GAINB_EXT, iir16_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir16_gaina_sync = GET_BITFIELD(codec->REG_9DC, CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC);
        int32_t iir16_gainb_sync = GET_BITFIELD(codec->REG_9E0, CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR16_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9DC, CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC) != iir16_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9E0, CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC) != iir16_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {

            TRACE(1,"%s:iir16_gainb:%d, REG_990=%d, REG_9E0=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir16_gainb,
                                                            GET_BITFIELD(codec->REG_990, CODEC_CODEC_IIR16_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9E0, CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}
#endif
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
static int iir2_gaina_cfg_gain(void)
{
    int32_t iir2_gaina;
    uint32_t lock;

#if defined(ANC_FF_CHECK)
    iir2_gaina=(int32_t)((((float)ff_ramp_coef_r/512.0f)*((float)ff_ramp_gain_r/512.0f)*((float)ff_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir2_gaina=(int32_t)((((float)ff_ramp_coef_r/512.0f)*((float)ff_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir2_gaina:%d",__func__,iir2_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR2_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_2);
#endif
        codec->REG_270 = SET_BITFIELD(codec->REG_270, CODEC_CODEC_IIR2_GAINA_EXT, iir2_gaina);
        codec->REG_274 = SET_BITFIELD(codec->REG_274, CODEC_CODEC_IIR2_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir2_gaina_sync = GET_BITFIELD(codec->REG_2B0, CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC);
        int32_t iir2_gainb_sync = GET_BITFIELD(codec->REG_2B4, CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR2_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2B0, CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC) != iir2_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2B4, CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC) != iir2_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir2_gaina:%d, REG_270=%d, REG_2B0=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir2_gaina,
                                                            GET_BITFIELD(codec->REG_270, CODEC_CODEC_IIR2_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2B0, CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir2_gainb_cfg_gain(void)
{
    int32_t iir2_gainb;
    uint32_t lock;

#if defined(ANC_FF_CHECK)
    iir2_gainb=(int32_t)((((float)ff_ramp_coef_r/512.0f)*((float)ff_ramp_gain_r/512.0f)*((float)ff_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir2_gainb=(int32_t)((((float)ff_ramp_coef_r/512.0f)*((float)ff_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir2_gainb:%d",__func__,iir2_gainb);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR2_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_2);
#endif
        codec->REG_270 = SET_BITFIELD(codec->REG_270, CODEC_CODEC_IIR2_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_274 = SET_BITFIELD(codec->REG_274, CODEC_CODEC_IIR2_GAINB_EXT, iir2_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir2_gaina_sync = GET_BITFIELD(codec->REG_2B0, CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC);
        int32_t iir2_gainb_sync = GET_BITFIELD(codec->REG_2B4, CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR2_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2B0, CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC) != iir2_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2B4, CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC) != iir2_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir2_gainb:%d, REG_274=%d, REG_2B4=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir2_gainb,
                                                            GET_BITFIELD(codec->REG_274, CODEC_CODEC_IIR2_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2B4, CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir12_gaina_cfg_gain(void)
{
    int32_t iir12_gaina;
    uint32_t lock;

#if defined(ANC_FF1_CHECK)
    iir12_gaina=(int32_t)((((float)ff1_ramp_coef_r/512.0f)*((float)ff1_ramp_gain_r/512.0f)*((float)ff1_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir12_gaina=(int32_t)((((float)ff1_ramp_coef_r/512.0f)*((float)ff1_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir12_gaina:%d",__func__,iir12_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR12_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_12);
#endif
        codec->REG_96C = SET_BITFIELD(codec->REG_96C, CODEC_CODEC_IIR12_GAINA_EXT, iir12_gaina);
        codec->REG_970 = SET_BITFIELD(codec->REG_970, CODEC_CODEC_IIR12_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir12_gaina_sync = GET_BITFIELD(codec->REG_9BC, CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC);
        int32_t iir12_gainb_sync = GET_BITFIELD(codec->REG_9C0, CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR12_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9BC, CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC) != iir12_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9C0, CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC) != iir12_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir12_gaina:%d, REG_96C=%d, REG_9BC=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir12_gaina,
                                                            GET_BITFIELD(codec->REG_96C, CODEC_CODEC_IIR12_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_9BC, CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir12_gainb_cfg_gain(void)
{
    int32_t iir12_gainb;
    uint32_t lock;

#if defined(ANC_FF1_CHECK)
    iir12_gainb=(int32_t)((((float)ff1_ramp_coef_r/512.0f)*((float)ff1_ramp_gain_r/512.0f)*((float)ff1_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir12_gainb=(int32_t)((((float)ff1_ramp_coef_r/512.0f)*((float)ff1_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir12_gainb:%d",__func__,iir12_gainb);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR12_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_12);
#endif
        codec->REG_96C = SET_BITFIELD(codec->REG_96C, CODEC_CODEC_IIR12_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_970 = SET_BITFIELD(codec->REG_970, CODEC_CODEC_IIR12_GAINB_EXT, iir12_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir12_gaina_sync = GET_BITFIELD(codec->REG_9BC, CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC);
        int32_t iir12_gainb_sync = GET_BITFIELD(codec->REG_9C0, CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR12_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9BC, CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC) != iir12_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9C0, CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC) != iir12_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir12_gainb:%d, REG_970=%d, REG_9C0=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir12_gainb,
                                                            GET_BITFIELD(codec->REG_970, CODEC_CODEC_IIR12_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9C0, CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir13_gaina_cfg_gain(void)
{
    int32_t iir13_gaina;
    uint32_t lock;

#if defined(ANC_FF2_CHECK)
    iir13_gaina=(int32_t)((((float)ff2_ramp_coef_r/512.0f)*((float)ff2_ramp_gain_r/512.0f)*((float)ff2_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir13_gaina=(int32_t)((((float)ff2_ramp_coef_r/512.0f)*((float)ff2_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir13_gaina:%d",__func__,iir13_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR13_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_13);
#endif
        codec->REG_974 = SET_BITFIELD(codec->REG_974, CODEC_CODEC_IIR13_GAINA_EXT, iir13_gaina);
        codec->REG_978 = SET_BITFIELD(codec->REG_978, CODEC_CODEC_IIR13_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir13_gaina_sync = GET_BITFIELD(codec->REG_9C4, CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC);
        int32_t iir13_gainb_sync = GET_BITFIELD(codec->REG_9C8, CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR13_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9C4, CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC) != iir13_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9C8, CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC) != iir13_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir13_gaina:%d, REG_974=%d, REG_9C4=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir13_gaina,
                                                            GET_BITFIELD(codec->REG_974, CODEC_CODEC_IIR13_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_9C4, CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir13_gainb_cfg_gain(void)
{
    int32_t iir13_gainb;
    uint32_t lock;

#if defined(ANC_FF2_CHECK)
    iir13_gainb=(int32_t)((((float)ff2_ramp_coef_r/512.0f)*((float)ff2_ramp_gain_r/512.0f)*((float)ff2_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir13_gainb=(int32_t)((((float)ff2_ramp_coef_r/512.0f)*((float)ff2_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir13_gainb:%d",__func__,iir13_gainb);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR13_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_13);
#endif
        codec->REG_974 = SET_BITFIELD(codec->REG_974, CODEC_CODEC_IIR13_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_978 = SET_BITFIELD(codec->REG_978, CODEC_CODEC_IIR13_GAINB_EXT, iir13_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir13_gaina_sync = GET_BITFIELD(codec->REG_9C4, CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC);
        int32_t iir13_gainb_sync = GET_BITFIELD(codec->REG_9C8, CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR13_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9C4, CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC) != iir13_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9C8, CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC) != iir13_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir13_gainb:%d, REG_978=%d, REG_9C8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir13_gainb,
                                                            GET_BITFIELD(codec->REG_978, CODEC_CODEC_IIR13_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9C8, CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir14_gaina_cfg_gain(void)
{
    int32_t iir14_gaina;
    uint32_t lock;

#if defined(ANC_FF3_CHECK)
    iir14_gaina=(int32_t)((((float)ff3_ramp_coef_r/512.0f)*((float)ff3_ramp_gain_r/512.0f)*((float)ff3_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir14_gaina=(int32_t)((((float)ff3_ramp_coef_r/512.0f)*((float)ff3_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir14_gaina:%d",__func__,iir14_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR14_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_14);
#endif
        codec->REG_97C = SET_BITFIELD(codec->REG_97C, CODEC_CODEC_IIR14_GAINA_EXT, iir14_gaina);
        codec->REG_980 = SET_BITFIELD(codec->REG_980, CODEC_CODEC_IIR14_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir14_gaina_sync = GET_BITFIELD(codec->REG_9CC, CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC);
        int32_t iir14_gainb_sync = GET_BITFIELD(codec->REG_9D0, CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR14_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9CC, CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC) != iir14_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9D0, CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC) != iir14_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir14_gaina:%d, REG_97C=%d, REG_9CC=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir14_gaina,
                                                            GET_BITFIELD(codec->REG_97C, CODEC_CODEC_IIR14_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_9CC, CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir14_gainb_cfg_gain(void)
{
    int32_t iir14_gainb;
    uint32_t lock;

#if defined(ANC_FF3_CHECK)
    iir14_gainb=(int32_t)((((float)ff3_ramp_coef_r/512.0f)*((float)ff3_ramp_gain_r/512.0f)*((float)ff3_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir14_gainb=(int32_t)((((float)ff3_ramp_coef_r/512.0f)*((float)ff3_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir14_gainb:%d",__func__,iir14_gainb);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR14_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_14);
#endif
        codec->REG_97C = SET_BITFIELD(codec->REG_97C, CODEC_CODEC_IIR14_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_980 = SET_BITFIELD(codec->REG_980, CODEC_CODEC_IIR14_GAINB_EXT, iir14_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir14_gaina_sync = GET_BITFIELD(codec->REG_9CC, CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC);
        int32_t iir14_gainb_sync = GET_BITFIELD(codec->REG_9D0, CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR14_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9CC, CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC) != iir14_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9D0, CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC) != iir14_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir14_gainb:%d, REG_980=%d, REG_9D0=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir14_gainb,
                                                            GET_BITFIELD(codec->REG_980, CODEC_CODEC_IIR14_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9D0, CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir6_gaina_cfg_gain(void)
{
    int32_t iir6_gaina;
    uint32_t lock;

#if defined(ANC_FB_CHECK)
    iir6_gaina=(int32_t)((((float)fb_ramp_coef_r/512.0f)*((float)fb_ramp_gain_r/512.0f)*((float)fb_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#elif defined(AUDIO_PSAP_EQ_HW)
    iir6_gaina=(int32_t)((((float)psap_eq_ramp_coef_l/512.0f)*((float)psap_eq_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir6_gaina=(int32_t)((((float)fb_ramp_coef_r/512.0f)*((float)fb_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir6_gaina:%d",__func__,iir6_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR6_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_6);
#endif
        codec->REG_290 = SET_BITFIELD(codec->REG_290, CODEC_CODEC_IIR6_GAINA_EXT, iir6_gaina);
        codec->REG_294 = SET_BITFIELD(codec->REG_294, CODEC_CODEC_IIR6_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir6_gaina_sync = GET_BITFIELD(codec->REG_2D0, CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC);
        int32_t iir6_gainb_sync = GET_BITFIELD(codec->REG_2D4, CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR6_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2D0, CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC) != iir6_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2D4, CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC) != iir6_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir6_gaina:%d, REG_290=%d, REG_2D0=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir6_gaina,
                                                            GET_BITFIELD(codec->REG_290, CODEC_CODEC_IIR6_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2D0, CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir6_gainb_cfg_gain(void)
{
    int32_t iir6_gainb;
    uint32_t lock;

#if defined(ANC_FB_CHECK)
    iir6_gainb=(int32_t)((((float)fb_ramp_coef_r/512.0f)*((float)fb_ramp_gain_r/512.0f)*((float)fb_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#elif defined(AUDIO_PSAP_EQ_HW)
    iir6_gainb=(int32_t)((((float)psap_eq_ramp_coef_l/512.0f)*((float)psap_eq_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir6_gainb=(int32_t)((((float)fb_ramp_coef_r/512.0f)*((float)fb_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir6_gainb:%d",__func__,iir6_gainb);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR6_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_6);
#endif
        codec->REG_290 = SET_BITFIELD(codec->REG_290,CODEC_CODEC_IIR6_GAINA_EXT,ANC_GAIN_RAMP_ZERO);
        codec->REG_294 = SET_BITFIELD(codec->REG_294,CODEC_CODEC_IIR6_GAINB_EXT,iir6_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir6_gaina_sync = GET_BITFIELD(codec->REG_2D0, CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC);
        int32_t iir6_gainb_sync = GET_BITFIELD(codec->REG_2D4, CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR6_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2D0, CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC) != iir6_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2D4, CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC) != iir6_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir6_gainb:%d, REG_294=%d, REG_2D4=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir6_gainb,
                                                            GET_BITFIELD(codec->REG_294, CODEC_CODEC_IIR6_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2D4, CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}

static int iir15_gaina_cfg_gain(void)
{
    int32_t iir15_gaina;
    uint32_t lock;

#if defined(ANC_FB_CHECK)
    iir15_gaina=(int32_t)((((float)fb1_ramp_coef_r/512.0f)*((float)fb1_ramp_gain_r/512.0f)*((float)fb_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#elif defined(AUDIO_PSAP_EQ_HW)
    iir15_gaina=(int32_t)((((float)psap_eq_ramp_coef_l/512.0f)*((float)psap_eq_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir15_gaina=(int32_t)((((float)fb1_ramp_coef_r/512.0f)*((float)fb1_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir15_gaina:%d",__func__,iir15_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR15_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_15);
#endif
        codec->REG_984 = SET_BITFIELD(codec->REG_984, CODEC_CODEC_IIR15_GAINA_EXT, iir15_gaina);
        codec->REG_988 = SET_BITFIELD(codec->REG_988, CODEC_CODEC_IIR15_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir15_gaina_sync = GET_BITFIELD(codec->REG_9D4, CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC);
        int32_t iir15_gainb_sync = GET_BITFIELD(codec->REG_9D8, CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR15_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9D4, CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC) != iir15_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9D8, CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC) != iir15_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir15_gaina:%d, REG_984=%d, REG_9D4=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir15_gaina,
                                                            GET_BITFIELD(codec->REG_984, CODEC_CODEC_IIR15_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_9D4, CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir15_gainb_cfg_gain(void)
{
    int32_t iir15_gainb;
    uint32_t lock;

#if defined(ANC_FB_CHECK)
    iir15_gainb=(int32_t)((((float)fb1_ramp_coef_r/512.0f)*((float)fb1_ramp_gain_r/512.0f)*((float)fb_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#elif defined(AUDIO_PSAP_EQ_HW)
    iir15_gainb=(int32_t)((((float)psap_eq_ramp_coef_l/512.0f)*((float)psap_eq_ramp_gain_l/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir15_gainb=(int32_t)((((float)fb1_ramp_coef_r/512.0f)*((float)fb1_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    //TRACE(1,"%s:iir15_gainb:%d",__func__,iir15_gainb);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR15_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_15);
#endif
        codec->REG_984 = SET_BITFIELD(codec->REG_984,CODEC_CODEC_IIR15_GAINA_EXT,ANC_GAIN_RAMP_ZERO);
        codec->REG_988 = SET_BITFIELD(codec->REG_988,CODEC_CODEC_IIR15_GAINB_EXT,iir15_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir15_gaina_sync = GET_BITFIELD(codec->REG_9D4, CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC);
        int32_t iir15_gainb_sync = GET_BITFIELD(codec->REG_9D8, CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR15_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9D4, CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC) != iir15_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9D8, CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC) != iir15_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir15_gainb:%d, REG_988=%d, REG_9D8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir15_gainb,
                                                            GET_BITFIELD(codec->REG_988, CODEC_CODEC_IIR15_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9D8, CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}

#if defined(AUDIO_ANC_FB_MC_HW)
static int iir7_gaina_cfg_gain(void)
{
    int32_t iir7_gaina;
    uint32_t lock;

    iir7_gaina=(int32_t)((((float)mc_ramp_coef_r/512.0f)*((float)mc_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);

    //TRACE(1,"%s:iir7_gaina:%d",__func__,iir7_gaina);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR7_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_7);
#endif
        codec->REG_298 = SET_BITFIELD(codec->REG_298, CODEC_CODEC_IIR7_GAINA_EXT, iir7_gaina);
        codec->REG_29C = SET_BITFIELD(codec->REG_29C, CODEC_CODEC_IIR7_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir7_gaina_sync = GET_BITFIELD(codec->REG_2D8, CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC);
        int32_t iir7_gainb_sync = GET_BITFIELD(codec->REG_2DC, CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR7_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2D8, CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC) != iir7_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2DC, CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC) != iir7_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir7_gaina:%d, REG_298=%d, REG_2D8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir7_gaina,
                                                            GET_BITFIELD(codec->REG_298, CODEC_CODEC_IIR7_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2D8, CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir7_gainb_cfg_gain(void)
{
    int32_t iir7_gainb;
    uint32_t lock;

    iir7_gainb=(int32_t)((((float)mc_ramp_coef_r/512.0f)*((float)mc_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);

    //TRACE(1,"%s:iir5_gaina:%d",__func__,iir5_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR7_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_7);
#endif
        codec->REG_298=SET_BITFIELD(codec->REG_298,CODEC_CODEC_IIR7_GAINA_EXT,ANC_GAIN_RAMP_ZERO);
        codec->REG_29C=SET_BITFIELD(codec->REG_29C,CODEC_CODEC_IIR7_GAINB_EXT,iir7_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir7_gaina_sync = GET_BITFIELD(codec->REG_2D8, CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC);
        int32_t iir7_gainb_sync = GET_BITFIELD(codec->REG_2DC, CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR7_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2D8, CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC) != iir7_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2DC, CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC) != iir7_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {

            TRACE(1,"%s:iir7_gainb:%d, REG_29C=%d, REG_2DC=%d, ANC FADE CHECK, NEED SET AGAIN !!!",__func__,iir7_gainb,
                                                            GET_BITFIELD(codec->REG_29C, CODEC_CODEC_IIR7_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2DC, CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}

#if defined(AUDIO_ANC_FB_MC1_HW)
static int iir17_gaina_cfg_gain(void)
{
    int32_t iir17_gaina;
    uint32_t lock;

    iir17_gaina=(int32_t)((((float)mc1_ramp_coef_r/512.0f)*((float)mc1_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);

    //TRACE(1,"%s:iir17_gaina:%d",__func__,iir17_gaina);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR17_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_17);
#endif
        codec->REG_994 = SET_BITFIELD(codec->REG_994, CODEC_CODEC_IIR17_GAINA_EXT, iir17_gaina);
        codec->REG_998 = SET_BITFIELD(codec->REG_998, CODEC_CODEC_IIR17_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir17_gaina_sync = GET_BITFIELD(codec->REG_9E4, CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC);
        int32_t iir17_gainb_sync = GET_BITFIELD(codec->REG_9E8, CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR17_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9E4, CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC) != iir17_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9E8, CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC) != iir17_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {

            TRACE(1,"%s:iir17_gaina:%d, REG_994=%d, REG_9E4=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir17_gaina,
                                                            GET_BITFIELD(codec->REG_994, CODEC_CODEC_IIR17_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_9E4, CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir17_gainb_cfg_gain(void)
{
    int32_t iir17_gainb;
    uint32_t lock;

    iir17_gainb=(int32_t)((((float)mc1_ramp_coef_r/512.0f)*((float)mc1_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);

    //TRACE(1,"%s:iir5_gaina:%d",__func__,iir5_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_948 &= ~CODEC_CODEC_IIR17_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_17);
#endif
        codec->REG_994=SET_BITFIELD(codec->REG_994,CODEC_CODEC_IIR17_GAINA_EXT,ANC_GAIN_RAMP_ZERO);
        codec->REG_998=SET_BITFIELD(codec->REG_998,CODEC_CODEC_IIR17_GAINB_EXT,iir17_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir17_gaina_sync = GET_BITFIELD(codec->REG_9E4, CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC);
        int32_t iir17_gainb_sync = GET_BITFIELD(codec->REG_9E8, CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_948 |= CODEC_CODEC_IIR17_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_9E4, CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC) != iir17_gaina_sync)
          &&(GET_BITFIELD(codec->REG_9E8, CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC) != iir17_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {

            TRACE(1,"%s:iir17_gainb:%d, REG_998=%d, REG_9E8=%d, ANC FADE CHECK, NEED SET AGAIN !!!",__func__,iir17_gainb,
                                                            GET_BITFIELD(codec->REG_998, CODEC_CODEC_IIR17_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_9E8, CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC));
        }
    }
#endif
    return 0;
}
#endif
#endif
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
#if defined(AUDIO_ANC_TT_HW)
static int iir3_gaina_cfg_gain(void)
{
    int32_t iir3_gaina;
    uint32_t lock;

#if defined(ANC_TT_CHECK)
    iir3_gaina=(int32_t)((((float)tt_ramp_coef_r/512.0f)*((float)tt_ramp_gain_r/512.0f)*((float)tt_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir3_gaina=(int32_t)((((float)tt_ramp_coef_r/512.0f)*((float)tt_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    // TRACE(1,"%s:iir3_gaina:%d",__func__,iir3_gaina);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR3_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_3);
#endif
        codec->REG_278 = SET_BITFIELD(codec->REG_278, CODEC_CODEC_IIR3_GAINA_EXT, iir3_gaina);
        codec->REG_27C = SET_BITFIELD(codec->REG_27C, CODEC_CODEC_IIR3_GAINB_EXT, ANC_GAIN_RAMP_ZERO);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir3_gaina_sync = GET_BITFIELD(codec->REG_2B8, CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC);
        int32_t iir3_gainb_sync = GET_BITFIELD(codec->REG_2BC, CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR3_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2B8, CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC) != iir3_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2BC, CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC) != iir3_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:iir3_gaina:%d, REG_278=%d, REG_2B8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir3_gaina,
                                                            GET_BITFIELD(codec->REG_278, CODEC_CODEC_IIR3_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2B8, CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC));
            TRACE(1,"%s:REG_27C=%d, REG_2BC=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,
                                                            GET_BITFIELD(codec->REG_27C, CODEC_CODEC_IIR3_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2BC, CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}

static int iir3_gainb_cfg_gain(void)
{
    int32_t iir3_gainb;
    uint32_t lock;

#if defined(ANC_TT_CHECK)
    iir3_gainb=(int32_t)((((float)tt_ramp_coef_r/512.0f)*((float)tt_ramp_gain_r/512.0f)*((float)tt_howling_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#else
    iir3_gainb=(int32_t)((((float)tt_ramp_coef_r/512.0f)*((float)tt_ramp_gain_r/512.0f))*FIXED_GAIN_RAMP_Q);
#endif

    // TRACE(1,"%s:iir3_gainb:%d",__func__,iir3_gainb);

#if defined(ANC_LINEAR_SMOOTH_CHECK)
    for (int i=0; i<ANC_LINEAR_SMOOTH_CHECK_TIMES; ++i) {
#endif
        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR3_GAIN_EXT_UPDATE;
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_ramp_update_step(ANC_IIR_ID_3);
#endif
        codec->REG_278 = SET_BITFIELD(codec->REG_278, CODEC_CODEC_IIR3_GAINA_EXT, ANC_GAIN_RAMP_ZERO);
        codec->REG_27C = SET_BITFIELD(codec->REG_27C, CODEC_CODEC_IIR3_GAINB_EXT, iir3_gainb);
        hal_sys_timer_delay_us(1);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        int32_t iir3_gaina_sync = GET_BITFIELD(codec->REG_2B8, CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC);
        int32_t iir3_gainb_sync = GET_BITFIELD(codec->REG_2BC, CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC);
#endif
        codec->REG_25C |= CODEC_CODEC_IIR3_GAIN_EXT_UPDATE;
        int_unlock(lock);
#if defined(ANC_LINEAR_SMOOTH_CHECK)
        hal_sys_timer_delay_us(10);
        if ((GET_BITFIELD(codec->REG_2B8, CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC) != iir3_gaina_sync)
          &&(GET_BITFIELD(codec->REG_2BC, CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC) != iir3_gainb_sync)) {
            break;
        }
        if (anc_debug_en) {
            TRACE(1,"%s:REG_278=%d, REG_2B8=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,
                                                            GET_BITFIELD(codec->REG_278, CODEC_CODEC_IIR3_GAINA_EXT),
                                                            GET_BITFIELD(codec->REG_2B8, CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC));
            TRACE(1,"%s:iir3_gainb:%d, REG_27C=%d, REG_2BC=%d, ANC FADE CHECK,  NEED SET AGAIN !!!",__func__,iir3_gainb,
                                                            GET_BITFIELD(codec->REG_27C, CODEC_CODEC_IIR3_GAINB_EXT),
                                                            GET_BITFIELD(codec->REG_2BC, CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC));
        }
    }
#endif

    return 0;
}
#endif
#endif

int anc_limiter_att_rls_coef_generate(anc_iir_coefs *limiter_coef, float limiter_time)
{
    if((limiter_time >= 0.1f) && (limiter_time <= 671088.64f)) {
        limiter_coef->coef_b[0] = 0;
        limiter_coef->coef_b[1] = 134217728 / (uint32_t)(limiter_time * 100);
        limiter_coef->coef_b[2] = 0;

        limiter_coef->coef_a[0] = 134217728;
        limiter_coef->coef_a[1] = -(134217728 - limiter_coef->coef_b[1]);
        limiter_coef->coef_a[2] = 0;
    } else {
        TRACE(2, "%s: [warning]Error limiter_time:%d", __func__, (uint32_t)(limiter_time * 100));
    }

    return 0;
}

#if defined(AUDIO_ANC_SPKCALIB_HW)
static int spkcalib_set_cfg_internal(struct_spkcalib_cfg *spk_calib_cfg)
{
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    ANC_ERROR err=ANC_NO_ERR;
    uint32_t lock;

    const aud_item *spkcalib_filtes_l=NULL;
    if (spkcalib_open_flag==0) {
        TRACE(1,"%s: spkcalib not opened", __func__);
        return ANC_OTHER_ERR;
    }
    if (spk_calib_cfg==NULL) {
        TRACE(1,"%s: spk_calib_cfg is NULL", __func__);
        return ANC_OTHER_ERR;
    }
    spkcalib_filtes_l = &(spk_calib_cfg->spkcalib_cfg_l);
    TRACE(1,"%s: ANC_SPKCALIB",__func__);
    TRACE(1,"spkcalib gain: %d, counter: %d iir_bypass_flag: %d ",spkcalib_filtes_l->total_gain, spkcalib_filtes_l->iir_counter,spkcalib_filtes_l->iir_bypass_flag);
    for (int j = 0; j <IIR_SPKCALIB_COUNTER; j++) {
//            TRACE(1,"iir coef mc l %10d, %10d, %10d, %10d, %10d, %10d",
        TRACE(1,"iir coef spkclaib l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                spkcalib_filtes_l->iir_coef[j].coef_b[0], \
                spkcalib_filtes_l->iir_coef[j].coef_b[1], \
                spkcalib_filtes_l->iir_coef[j].coef_b[2], \
                spkcalib_filtes_l->iir_coef[j].coef_a[0], \
                spkcalib_filtes_l->iir_coef[j].coef_a[1], \
                spkcalib_filtes_l->iir_coef[j].coef_a[2]);
    }

     if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        iir_filter_para_copy(&spkcalib_filtes_l_old, spkcalib_filtes_l, IIR_SPKCALIB_COUNTER);

        if (spkcalib_filtes_l_old.iir_bypass_flag == 1) {
            max_spkcalib_gain_l=spkcalib_filtes_l_old.total_gain;
        } else {
            max_spkcalib_gain_l=(1<<GAIN_Q);
        }

        if (iir2_coef_using == 0) {
            trace_counter=0;
            while (GET_BITFIELD(codec->REG_2B4,CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                if ((trace_counter % TRACE_COUNTER) == 0) {
                    TRACE(1,"%s: CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC:%d",__func__,
                            GET_BITFIELD(codec->REG_2B4,CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC));
                }
                trace_counter++;
            };

            codec->REG_250 &= ~CODEC_CODEC_IIR2_IIRB_ENABLE;

            if (spkcalib_filtes_l_old.iir_bypass_flag == 0) {
                codec->REG_250 &= ~CODEC_CODEC_IIR2_BYPASS;
            } else {
                codec->REG_250 |= CODEC_CODEC_IIR2_BYPASS;
            }

            codec->REG_250 = SET_BITFIELD(codec->REG_250, CODEC_CODEC_IIR2_COUNT, spkcalib_filtes_l_old.iir_counter);

            iir_filter_coef_copy(anc_ff_iir_coefs1_r, &spkcalib_filtes_l_old);

            codec->REG_250 |= CODEC_CODEC_IIR2_IIRB_ENABLE;

            iir2_coef_using = 1;
        } else {
            trace_counter = 0;
            while (GET_BITFIELD(codec->REG_2B0,CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD){
                if ((trace_counter % TRACE_COUNTER)==0){
                    TRACE(1,"%s: CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC:%d",__func__,
                            GET_BITFIELD(codec->REG_2B0,CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC));
                }
                trace_counter++;
            };

            codec->REG_250 &= ~CODEC_CODEC_IIR2_IIRA_ENABLE;

            if (spkcalib_filtes_l_old.iir_bypass_flag == 0) {
                codec->REG_250 &= ~CODEC_CODEC_IIR2_BYPASS;
            } else {
                codec->REG_250 |= CODEC_CODEC_IIR2_BYPASS;
            }

            codec->REG_250 = SET_BITFIELD(codec->REG_250, CODEC_CODEC_IIR2_COUNT, spkcalib_filtes_l_old.iir_counter);

            iir_filter_coef_copy(anc_ff_iir_coefs0_r, &spkcalib_filtes_l_old);

            codec->REG_250 |= CODEC_CODEC_IIR2_IIRA_ENABLE;

            iir2_coef_using = 0;
        }
        spkcalib_ramp_coef_l = max_spkcalib_gain_l;

        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR2_GAIN_EXT_UPDATE;
        hal_sys_timer_delay_us(1);
        codec->REG_25C |= CODEC_CODEC_IIR2_GAIN_EXT_UPDATE;
        int_unlock(lock);

        hwtimer_stop(spkcalib_set_gain_timer);
        hwtimer_start(spkcalib_set_gain_timer, spkcalib_switching_gain_delay);
        max_spkcalib_gain_l=(1<<GAIN_Q);
    }
    return err;
#endif
}
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
static int psap_dehowling_set_cfg_internal(dehowling_config *psap_dehowling_cfg)
{
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    ANC_ERROR err=ANC_NO_ERR;
    uint32_t lock;

    const aud_item *dehowling_filtes_l=NULL;
    if (psap_dehowling_open_flag==0) {
        TRACE(1,"%s: deholing not opened", __func__);
        return ANC_OTHER_ERR;
    }
    if (psap_dehowling_cfg==NULL) {
        TRACE(1,"%s: psap_dehowling_cfg is NULL", __func__);
        return ANC_OTHER_ERR;
    }
    dehowling_filtes_l = &(psap_dehowling_cfg->dehowling_l);

    TRACE(1,"%s: ANC_DEHOWLING",__func__);

    TRACE(1,"dehowling gain: %d, counter: %d iir_bypass_flag: %d ",dehowling_filtes_l->total_gain, dehowling_filtes_l->iir_counter,dehowling_filtes_l->iir_bypass_flag);

    for (int j = 0; j <IIR_PSAP_DEHOWLING_COUNTER; j++) {
//            TRACE(1,"iir coef tt l %10d, %10d, %10d, %10d, %10d, %10d",
        TRACE(1,"iir coef dehowling l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
                dehowling_filtes_l->iir_coef[j].coef_b[0], \
                dehowling_filtes_l->iir_coef[j].coef_b[1], \
                dehowling_filtes_l->iir_coef[j].coef_b[2], \
                dehowling_filtes_l->iir_coef[j].coef_a[0], \
                dehowling_filtes_l->iir_coef[j].coef_a[1], \
                dehowling_filtes_l->iir_coef[j].coef_a[2]);
    }

    if ((psap_dehowling_cfg->dehowling_delay >= 0) && (psap_dehowling_cfg->dehowling_delay < FIR_LEN)) {
        if(dehowling_fir_delay != psap_dehowling_cfg->dehowling_delay) {
            TRACE(1,"%s: new delay:%d", __func__,psap_dehowling_cfg->dehowling_delay);
            //enable fir delay.
            codec->REG_400 &= ~CODEC_PSAP_DEHOWL_FIR_EN_CH0;

            dehowling_fir_delay=psap_dehowling_cfg->dehowling_delay;
            for (int i=0; i < GET_BITFIELD(codec->REG_120, CODEC_FIR_ORDER_CH3); i++) {
                anc_fb_fir_coefs_r[i] = 0;
            }
            anc_fb_fir_coefs_r[dehowling_fir_delay] = 32767*256;
            //enable fir delay.
            codec->REG_400 |= CODEC_PSAP_DEHOWL_FIR_EN_CH0;
         }
    }

    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        iir_filter_para_copy(&psap_dehowling_filtes_l_old, dehowling_filtes_l, IIR_PSAP_DEHOWLING_COUNTER);

        if (psap_dehowling_filtes_l_old.iir_bypass_flag == 1) {
            max_psap_dehowling_gain_l = psap_dehowling_filtes_l_old.total_gain;
        } else {
            max_psap_dehowling_gain_l = (1<<GAIN_Q);
        }

        if (iir3_coef_using==0) {
            trace_counter=0;

            while (GET_BITFIELD(codec->REG_2BC,CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                if((trace_counter % TRACE_COUNTER) == 0) {
                    TRACE(1,"%s: CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC:%d",__func__,
                            GET_BITFIELD(codec->REG_2BC, CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC));
                }
                trace_counter++;
            };

            codec->REG_254 &= ~CODEC_CODEC_IIR3_IIRB_ENABLE;

            codec->REG_254 = (codec->REG_254 & ~CODEC_CODEC_IIR3_BYPASS) | psap_dehowling_filtes_l_old.iir_bypass_flag;
            codec->REG_254 = SET_BITFIELD(codec->REG_254, CODEC_CODEC_IIR3_COUNT, psap_dehowling_filtes_l_old.iir_counter);

            iir_filter_coef_copy(anc_tt_iir_coefs1_r, &psap_dehowling_filtes_l_old);

            codec->REG_254 |= CODEC_CODEC_IIR3_IIRB_ENABLE;
            iir3_coef_using = 1;
        } else {
            trace_counter = 0;
            while (GET_BITFIELD(codec->REG_2B8,CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                if ((trace_counter % TRACE_COUNTER) == 0) {

                    TRACE(1,"%s: CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC:%d",__func__,
                            GET_BITFIELD(codec->REG_2B8, CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC));
                }
                trace_counter++;
            };

            codec->REG_254 &= ~CODEC_CODEC_IIR3_IIRA_ENABLE;

            codec->REG_254 = (codec->REG_254 & ~CODEC_CODEC_IIR3_BYPASS) | psap_dehowling_filtes_l_old.iir_bypass_flag;
            codec->REG_254 = SET_BITFIELD(codec->REG_254, CODEC_CODEC_IIR3_COUNT, psap_dehowling_filtes_l_old.iir_counter);


            iir_filter_coef_copy(anc_tt_iir_coefs0_r,&psap_dehowling_filtes_l_old);

            codec->REG_254 |= CODEC_CODEC_IIR3_IIRA_ENABLE;
            iir3_coef_using = 0;
        }

        psap_dehowling_ramp_coef_l = max_psap_dehowling_gain_l;

        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR3_GAIN_EXT_UPDATE;
        hal_sys_timer_delay_us(1);
        codec->REG_25C |= CODEC_CODEC_IIR3_GAIN_EXT_UPDATE;
        int_unlock(lock);

        hwtimer_stop(psap_dehowling_set_gain_timer);
        hwtimer_start(psap_dehowling_set_gain_timer, psap_dehowling_switching_gain_delay);

        max_psap_dehowling_gain_l = (1<<GAIN_Q);
    }
    return err;
#endif
}
#endif

#if defined(AUDIO_PSAP_EQ_HW)
static int psap_eq_set_cfg_internal(struct_psap_eq_cfg *psap_eq_cfg)
{
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    ANC_ERROR err=ANC_NO_ERR;
    uint32_t lock;

    const aud_item *psap_eq_filtes_l=NULL;

    TRACE(1,"%s: ",__func__);

    if (psap_eq_open_flag==0) {
        TRACE(1,"%s: deholing not opened", __func__);
        return ANC_OTHER_ERR;
    }
    if (psap_eq_cfg==NULL) {
        TRACE(1,"%s: psap_dehowling_cfg is NULL", __func__);
        return ANC_OTHER_ERR;
    }

    psap_eq_filtes_l = &(psap_eq_cfg->psap_eq_cfg_l);

#if ANC_PROD_TEST
    {
        int time_int = 0;
        int time_Fra = 0;

        TRACE(1,"psap_eq gain: %d, counter: %d iir_bypass_flag: %d ",psap_eq_filtes_l->total_gain, psap_eq_filtes_l->iir_counter,psap_eq_filtes_l->iir_bypass_flag);
        TRACE(1,"psap_eq dac_gain_offset %d, adc_gain_offset %d",psap_eq_filtes_l->dac_gain_offset, psap_eq_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",psap_eq_filtes_l->limiter_flag);

        time_int = (int)(psap_eq_filtes_l->limiter_th);
        time_Fra = (int)(psap_eq_filtes_l->limiter_th*1000)-((int)psap_eq_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(psap_eq_filtes_l->limiter_att_time);
        time_Fra = (int)(psap_eq_filtes_l->limiter_att_time*1000)-((int)psap_eq_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(psap_eq_filtes_l->limiter_rls_time);
        time_Fra=(int)(psap_eq_filtes_l->limiter_rls_time*1000)-((int)psap_eq_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FB_COUNTER; j++) {
            //TRACE(1,"iir coef psap eq l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef psap eq r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
                    psap_eq_filtes_l->iir_coef[j].coef_b[0], \
                    psap_eq_filtes_l->iir_coef[j].coef_b[1], \
                    psap_eq_filtes_l->iir_coef[j].coef_b[2], \
                    psap_eq_filtes_l->iir_coef[j].coef_a[0], \
                    psap_eq_filtes_l->iir_coef[j].coef_a[1], \
                    psap_eq_filtes_l->iir_coef[j].coef_a[2]);
        }
    }
#endif

    for (int j = 0; j <IIR_PSAP_EQ_COUNTER; j++) {
//            TRACE(1,"iir coef tt l %10d, %10d, %10d, %10d, %10d, %10d",
        TRACE(1,"iir coef psap eq l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
                psap_eq_filtes_l->iir_coef[j].coef_b[0], \
                psap_eq_filtes_l->iir_coef[j].coef_b[1], \
                psap_eq_filtes_l->iir_coef[j].coef_b[2], \
                psap_eq_filtes_l->iir_coef[j].coef_a[0], \
                psap_eq_filtes_l->iir_coef[j].coef_a[1], \
                psap_eq_filtes_l->iir_coef[j].coef_a[2]);
    }

#if defined(ANC_LIMITER_FB)
        if (psap_eq_filtes_l->limiter_flag != 0) {
            int32_t threhold = 0;

            if(psap_eq_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(psap_eq_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR6_LMT_TH_UPDATE;
            codec->REG_334 = SET_BITFIELD(codec->REG_334, CODEC_CODEC_IIR6_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR6_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&fb_limiter_att_r_old, psap_eq_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&fb_limiter_rls_r_old, psap_eq_filtes_l->limiter_rls_time);

            //Enable the FB limiter;
            codec->REG_688 &= ~CODEC_CODEC_IIR6_LMT_BYPASS;
        } else {
            //Disable the FB limiter;
            codec->REG_688 |= CODEC_CODEC_IIR6_LMT_BYPASS;
        }

#endif

    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        iir_filter_para_copy(&psap_eq_filtes_l_old, psap_eq_filtes_l, IIR_PSAP_EQ_COUNTER);

        if (psap_eq_filtes_l_old.iir_bypass_flag == 1) {
            max_psap_eq_gain_l = psap_eq_filtes_l_old.total_gain;
        } else {
            max_psap_eq_gain_l = (1<<GAIN_Q);
        }

        if (iir6_coef_using==0) {
            trace_counter=0;
            while (GET_BITFIELD(codec->REG_2D4,CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                if ((trace_counter % TRACE_COUNTER)==0) {
                    TRACE(1,"%s: CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC:%d",__func__,
                            GET_BITFIELD(codec->REG_2D4, CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC));
                }
                trace_counter++;
            };

            codec->REG_688 &= ~CODEC_CODEC_IIR6_IIRB_ENABLE;

            if (psap_eq_filtes_l_old.iir_bypass_flag == 0) {
                codec->REG_688 &= ~CODEC_CODEC_IIR6_BYPASS;
            } else {
                codec->REG_688 |= CODEC_CODEC_IIR6_BYPASS;
            }

            codec->REG_688 = SET_BITFIELD(codec->REG_688, CODEC_CODEC_IIR6_COUNT, psap_eq_filtes_l_old.iir_counter);

            iir_filter_coef_copy(anc_fb_iir_coefs1_r, &psap_eq_filtes_l_old);

            codec->REG_688 |= CODEC_CODEC_IIR6_IIRB_ENABLE;
            iir6_coef_using = 1;
        } else {
            trace_counter = 0;
            while (GET_BITFIELD(codec->REG_2D0,CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                if((trace_counter % TRACE_COUNTER) == 0) {
                    TRACE(1,"%s: CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC:%d",__func__,
                            GET_BITFIELD(codec->REG_2D0, CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC));
                }
                trace_counter++;
            };

            codec->REG_688 &= ~CODEC_CODEC_IIR6_IIRA_ENABLE;

            if (psap_eq_filtes_l_old.iir_bypass_flag == 0) {
                codec->REG_688 &= ~CODEC_CODEC_IIR6_BYPASS;
            } else {
                codec->REG_688 |= CODEC_CODEC_IIR6_BYPASS;
            }

            codec->REG_688 = SET_BITFIELD(codec->REG_688, CODEC_CODEC_IIR6_COUNT, psap_eq_filtes_l_old.iir_counter);

            iir_filter_coef_copy(anc_fb_iir_coefs0_r, &psap_eq_filtes_l_old);

            codec->REG_688 |= CODEC_CODEC_IIR6_IIRA_ENABLE;
            iir6_coef_using = 0;
        }

        psap_eq_ramp_coef_l = max_psap_eq_gain_l;

        lock = int_lock();
        codec->REG_25C &= ~CODEC_CODEC_IIR6_GAIN_EXT_UPDATE;
        hal_sys_timer_delay_us(1);
        codec->REG_25C |= CODEC_CODEC_IIR6_GAIN_EXT_UPDATE;
        int_unlock(lock);

        hwtimer_stop(psap_eq_set_gain_timer);
        hwtimer_start(psap_eq_set_gain_timer, psap_eq_switching_gain_delay);

        max_psap_eq_gain_l = (1<<GAIN_Q);
    }
    return err;
#endif
}
#endif

/**
 * @brief      Update coef and store gain,
 * fadein: enable: use anc_set_gain(), disable: anc_set_gain() to set gain to 0.
 *
 * @param[in]  cfg   coef and gain
 */
static int anc_set_cfg_internal(const struct_anc_cfg * cfg, enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err=ANC_NO_ERR;
    uint32_t lock;

    int32_t threhold = 0;
    int16_t ff_offset_l = 0;
    int16_t ff1_offset_l = 0;
    int16_t ff2_offset_l = 0;
    int16_t ff3_offset_l = 0;
    int16_t ff_offset_r = 0;
    int16_t ff1_offset_r = 0;
    int16_t ff2_offset_r = 0;
    int16_t ff3_offset_r = 0;

    int16_t fb_offset_l = 0;
    int16_t fb1_offset_l = 0;
    int16_t fb_offset_r = 0;
    int16_t fb1_offset_r = 0;

#if defined(AUDIO_ANC_TT_HW)
    int16_t tt_offset_l = 0;
    int16_t tt_offset_r = 0;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    const aud_item *ff_filtes_l;
    const aud_item *ff1_filtes_l;
    const aud_item *ff2_filtes_l;
    const aud_item *ff3_filtes_l;

    const aud_item *fb_filtes_l;
    const aud_item *fb1_filtes_l;
#if defined(AUDIO_ANC_TT_HW)
    const aud_item *tt_filtes_l;
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
    const aud_item *mc_filtes_l;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
    const aud_item *mc1_filtes_l;
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    const aud_item *ff_filtes_r;
    const aud_item *ff1_filtes_r;
    const aud_item *ff2_filtes_r;
    const aud_item *ff3_filtes_r;

    const aud_item *fb_filtes_r;
    const aud_item *fb1_filtes_r;
#if defined(AUDIO_ANC_FB_MC_HW)
    const aud_item *mc_filtes_r;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
    const aud_item *mc1_filtes_r;
#endif
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
#if defined(AUDIO_ANC_TT_HW)
    const aud_item *tt_filtes_r;
#endif
#endif

    if (((anc_type&ANC_FEEDFORWARD) && (ff_open_flag == 0))
     || ((anc_type&ANC_FEEDFORWARD1) && (ff1_open_flag == 0))
     || ((anc_type&ANC_FEEDFORWARD2) && (ff2_open_flag == 0))
     || ((anc_type&ANC_FEEDFORWARD3) && (ff3_open_flag == 0))
     || ((anc_type&ANC_FEEDBACK) && (fb_open_flag == 0))
     || ((anc_type&ANC_FEEDBACK1) && (fb1_open_flag == 0))
#if defined(AUDIO_ANC_TT_HW)
     || ((anc_type&ANC_TALKTHRU) && (tt_open_flag == 0))
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
     || ((anc_type&ANC_MUSICCANCLE) && (mc_open_flag == 0))
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
     || ((anc_type&ANC_MUSICCANCLE1) && (mc1_open_flag == 0))
#endif
     ) {
        TRACE(1,"%s: anc_type = %d not opened", __func__, anc_type);
        return ANC_OTHER_ERR;
    }

    //TRACE(1,"%s*******anc_type:%d, seting:a1:%d,a2:%d", __func__,anc_type,anc_gain_ff_iir_coefs0_l[0].a1,anc_gain_ff_iir_coefs0_l[0].a2);
    //TRACE(1,"%s: iir0_coef_using:%d,iir1_coef_using:%d,iir2_coef_using:%d,iir3_coef_using:%d,anc_gain_delay:%d", __func__,iir0_coef_using,iir1_coef_using,iir2_coef_using,iir3_coef_using,anc_gain_delay);

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    ff_filtes_l = &(cfg->anc_cfg_ff_l);
    ff1_filtes_l = &(cfg->anc_cfg_ff1_l);
    ff2_filtes_l = &(cfg->anc_cfg_ff2_l);
    ff3_filtes_l = &(cfg->anc_cfg_ff3_l);

    fb_filtes_l = &(cfg->anc_cfg_fb_l);
    fb1_filtes_l = &(cfg->anc_cfg_fb1_l);

    ff_offset_l = ff_filtes_l->adc_gain_offset;
    fb_offset_l = fb_filtes_l->adc_gain_offset;

#if defined(AUDIO_ANC_TT_HW)
    tt_filtes_l = &(cfg->anc_cfg_tt_l);
    tt_offset_l = tt_filtes_l->adc_gain_offset;
#endif

#if defined(AUDIO_ANC_FB_MC_HW)
    mc_filtes_l = &(cfg->anc_cfg_mc_l);
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    mc1_filtes_l = &(cfg->anc_cfg_mc1_l);
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    ff_filtes_r = &(cfg->anc_cfg_ff_r);
    ff1_filtes_r = &(cfg->anc_cfg_ff1_r);
    ff2_filtes_r = &(cfg->anc_cfg_ff2_r);
    ff3_filtes_r = &(cfg->anc_cfg_ff3_r);

    fb_filtes_r = &(cfg->anc_cfg_fb_r);
    fb1_filtes_r = &(cfg->anc_cfg_fb1_r);

    ff_offset_r = ff_filtes_r->adc_gain_offset;
    fb_offset_r = fb_filtes_r->adc_gain_offset;

#if defined(AUDIO_ANC_FB_MC_HW)
    mc_filtes_r = &(cfg->anc_cfg_mc_r);
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    mc1_filtes_r = &(cfg->anc_cfg_mc1_r);
#endif
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
#if defined(AUDIO_ANC_TT_HW)
    tt_filtes_r = &(cfg->anc_cfg_tt_r);
    tt_offset_r = tt_filtes_r->adc_gain_offset;
#endif
#endif
    //TRACE(1,"ff_l:%d,ff_r:%d,fb_l:%d,fb_r:%d",ff_filtes_l->total_gain,ff_filtes_r->total_gain,fb_filtes_l->total_gain,fb_filtes_r->total_gain);
    // todo iir 8~17
#if ANC_PROD_TEST
    if (anc_type & ANC_FEEDFORWARD){
        int time_int = 0;
        int time_Fra = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        TRACE(1,"ff gain: %d, counter: %d iir_bypass_flag: %d ",ff_filtes_l->total_gain, ff_filtes_l->iir_counter,ff_filtes_l->iir_bypass_flag);
        TRACE(1,"ff dac_gain_offset %d, adc_gain_offset %d",ff_filtes_l->dac_gain_offset, ff_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",ff_filtes_l->limiter_flag);

        time_int = (int)(ff_filtes_l->limiter_th);
        time_Fra = (int)(ff_filtes_l->limiter_th*1000)-((int)ff_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(ff_filtes_l->limiter_att_time);
        time_Fra = (int)(ff_filtes_l->limiter_att_time*1000)-((int)ff_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(ff_filtes_l->limiter_rls_time);
        time_Fra=(int)(ff_filtes_l->limiter_rls_time*1000)-((int)ff_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FF_COUNTER; j++) {
            //TRACE(1,"iir coef ff l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef ff l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    ff_filtes_l->iir_coef[j].coef_b[0], \
                    ff_filtes_l->iir_coef[j].coef_b[1], \
                    ff_filtes_l->iir_coef[j].coef_b[2], \
                    ff_filtes_l->iir_coef[j].coef_a[0], \
                    ff_filtes_l->iir_coef[j].coef_a[1], \
                    ff_filtes_l->iir_coef[j].coef_a[2]);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        TRACE(1,"ff gain: %d, counter: %d iir_bypass_flag: %d ",ff_filtes_r->total_gain, ff_filtes_r->iir_counter,ff_filtes_r->iir_bypass_flag);
        TRACE(1,"ff dac_gain_offset %d, adc_gain_offset %d",ff_filtes_r->dac_gain_offset, ff_filtes_r->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",ff_filtes_r->limiter_flag);

        time_int = (int)(ff_filtes_r->limiter_th);
        time_Fra = (int)(ff_filtes_r->limiter_th*1000)-((int)ff_filtes_r->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int=(int)(ff_filtes_r->limiter_att_time);
        time_Fra=(int)(ff_filtes_r->limiter_att_time*1000) - ((int)ff_filtes_r->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int = (int)(ff_filtes_r->limiter_rls_time);
        time_Fra = (int)(ff_filtes_r->limiter_rls_time*1000)-((int)ff_filtes_r->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FF_COUNTER; j++) {
            //TRACE(1,"iir coef ff r %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef ff r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    ff_filtes_r->iir_coef[j].coef_b[0], \
                    ff_filtes_r->iir_coef[j].coef_b[1], \
                    ff_filtes_r->iir_coef[j].coef_b[2], \
                    ff_filtes_r->iir_coef[j].coef_a[0], \
                    ff_filtes_r->iir_coef[j].coef_a[1], \
                    ff_filtes_r->iir_coef[j].coef_a[2]);
        }
#endif
    }
    if (anc_type & ANC_FEEDFORWARD1){
        int time_int = 0;
        int time_Fra = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        TRACE(1,"ff1 gain: %d, counter: %d iir_bypass_flag: %d ",ff1_filtes_l->total_gain, ff1_filtes_l->iir_counter,ff1_filtes_l->iir_bypass_flag);
        TRACE(1,"ff1 dac_gain_offset %d, adc_gain_offset %d",ff1_filtes_l->dac_gain_offset, ff1_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",ff1_filtes_l->limiter_flag);

        time_int = (int)(ff1_filtes_l->limiter_th);
        time_Fra = (int)(ff1_filtes_l->limiter_th*1000)-((int)ff1_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(ff1_filtes_l->limiter_att_time);
        time_Fra = (int)(ff1_filtes_l->limiter_att_time*1000)-((int)ff1_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(ff1_filtes_l->limiter_rls_time);
        time_Fra=(int)(ff1_filtes_l->limiter_rls_time*1000)-((int)ff1_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FF1_COUNTER; j++) {
            //TRACE(1,"iir coef ff1 l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef ff1 l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    ff1_filtes_l->iir_coef[j].coef_b[0], \
                    ff1_filtes_l->iir_coef[j].coef_b[1], \
                    ff1_filtes_l->iir_coef[j].coef_b[2], \
                    ff1_filtes_l->iir_coef[j].coef_a[0], \
                    ff1_filtes_l->iir_coef[j].coef_a[1], \
                    ff1_filtes_l->iir_coef[j].coef_a[2]);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        TRACE(1,"ff1 gain: %d, counter: %d iir_bypass_flag: %d ",ff1_filtes_r->total_gain, ff1_filtes_r->iir_counter,ff1_filtes_r->iir_bypass_flag);
        TRACE(1,"ff1 dac_gain_offset %d, adc_gain_offset %d",ff1_filtes_r->dac_gain_offset, ff1_filtes_r->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",ff1_filtes_r->limiter_flag);

        time_int = (int)(ff1_filtes_r->limiter_th);
        time_Fra = (int)(ff1_filtes_r->limiter_th*1000)-((int)ff1_filtes_r->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int=(int)(ff1_filtes_r->limiter_att_time);
        time_Fra=(int)(ff1_filtes_r->limiter_att_time*1000) - ((int)ff1_filtes_r->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int = (int)(ff1_filtes_r->limiter_rls_time);
        time_Fra = (int)(ff1_filtes_r->limiter_rls_time*1000)-((int)ff1_filtes_r->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FF1_COUNTER; j++) {
            //TRACE(1,"iir coef ff1 r %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef ff1 r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    ff1_filtes_r->iir_coef[j].coef_b[0], \
                    ff1_filtes_r->iir_coef[j].coef_b[1], \
                    ff1_filtes_r->iir_coef[j].coef_b[2], \
                    ff1_filtes_r->iir_coef[j].coef_a[0], \
                    ff1_filtes_r->iir_coef[j].coef_a[1], \
                    ff1_filtes_r->iir_coef[j].coef_a[2]);
        }
#endif
    }
    if (anc_type & ANC_FEEDFORWARD2){
        int time_int = 0;
        int time_Fra = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        TRACE(1,"ff2 gain: %d, counter: %d iir_bypass_flag: %d ",ff2_filtes_l->total_gain, ff2_filtes_l->iir_counter,ff2_filtes_l->iir_bypass_flag);
        TRACE(1,"ff2 dac_gain_offset %d, adc_gain_offset %d",ff2_filtes_l->dac_gain_offset, ff2_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",ff2_filtes_l->limiter_flag);

        time_int = (int)(ff2_filtes_l->limiter_th);
        time_Fra = (int)(ff2_filtes_l->limiter_th*1000)-((int)ff2_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(ff2_filtes_l->limiter_att_time);
        time_Fra = (int)(ff2_filtes_l->limiter_att_time*1000)-((int)ff2_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(ff2_filtes_l->limiter_rls_time);
        time_Fra=(int)(ff2_filtes_l->limiter_rls_time*1000)-((int)ff2_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FF2_COUNTER; j++) {
            //TRACE(1,"iir coef ff2 l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef ff2 l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    ff2_filtes_l->iir_coef[j].coef_b[0], \
                    ff2_filtes_l->iir_coef[j].coef_b[1], \
                    ff2_filtes_l->iir_coef[j].coef_b[2], \
                    ff2_filtes_l->iir_coef[j].coef_a[0], \
                    ff2_filtes_l->iir_coef[j].coef_a[1], \
                    ff2_filtes_l->iir_coef[j].coef_a[2]);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        TRACE(1,"ff2 gain: %d, counter: %d iir_bypass_flag: %d ",ff2_filtes_r->total_gain, ff2_filtes_r->iir_counter,ff2_filtes_r->iir_bypass_flag);
        TRACE(1,"ff2 dac_gain_offset %d, adc_gain_offset %d",ff2_filtes_r->dac_gain_offset, ff2_filtes_r->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",ff2_filtes_r->limiter_flag);

        time_int = (int)(ff2_filtes_r->limiter_th);
        time_Fra = (int)(ff2_filtes_r->limiter_th*1000)-((int)ff2_filtes_r->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int=(int)(ff2_filtes_r->limiter_att_time);
        time_Fra=(int)(ff2_filtes_r->limiter_att_time*1000) - ((int)ff2_filtes_r->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int = (int)(ff2_filtes_r->limiter_rls_time);
        time_Fra = (int)(ff2_filtes_r->limiter_rls_time*1000)-((int)ff2_filtes_r->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FF2_COUNTER; j++) {
            //TRACE(1,"iir coef ff2 r %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef ff2 r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    ff2_filtes_r->iir_coef[j].coef_b[0], \
                    ff2_filtes_r->iir_coef[j].coef_b[1], \
                    ff2_filtes_r->iir_coef[j].coef_b[2], \
                    ff2_filtes_r->iir_coef[j].coef_a[0], \
                    ff2_filtes_r->iir_coef[j].coef_a[1], \
                    ff2_filtes_r->iir_coef[j].coef_a[2]);
        }
#endif
    }
    if (anc_type & ANC_FEEDFORWARD3){
        int time_int = 0;
        int time_Fra = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        TRACE(1,"ff3 gain: %d, counter: %d iir_bypass_flag: %d ",ff3_filtes_l->total_gain, ff3_filtes_l->iir_counter,ff3_filtes_l->iir_bypass_flag);
        TRACE(1,"ff3 dac_gain_offset %d, adc_gain_offset %d",ff3_filtes_l->dac_gain_offset, ff3_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",ff3_filtes_l->limiter_flag);

        time_int = (int)(ff3_filtes_l->limiter_th);
        time_Fra = (int)(ff3_filtes_l->limiter_th*1000)-((int)ff3_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(ff3_filtes_l->limiter_att_time);
        time_Fra = (int)(ff3_filtes_l->limiter_att_time*1000)-((int)ff3_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(ff3_filtes_l->limiter_rls_time);
        time_Fra=(int)(ff3_filtes_l->limiter_rls_time*1000)-((int)ff3_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FF3_COUNTER; j++) {
            //TRACE(1,"iir coef ff3 l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef ff3 l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    ff3_filtes_l->iir_coef[j].coef_b[0], \
                    ff3_filtes_l->iir_coef[j].coef_b[1], \
                    ff3_filtes_l->iir_coef[j].coef_b[2], \
                    ff3_filtes_l->iir_coef[j].coef_a[0], \
                    ff3_filtes_l->iir_coef[j].coef_a[1], \
                    ff3_filtes_l->iir_coef[j].coef_a[2]);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        TRACE(1,"ff3 gain: %d, counter: %d iir_bypass_flag: %d ",ff3_filtes_r->total_gain, ff3_filtes_r->iir_counter,ff3_filtes_r->iir_bypass_flag);
        TRACE(1,"ff3 dac_gain_offset %d, adc_gain_offset %d",ff3_filtes_r->dac_gain_offset, ff3_filtes_r->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",ff3_filtes_r->limiter_flag);

        time_int = (int)(ff3_filtes_r->limiter_th);
        time_Fra = (int)(ff3_filtes_r->limiter_th*1000)-((int)ff3_filtes_r->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int=(int)(ff3_filtes_r->limiter_att_time);
        time_Fra=(int)(ff3_filtes_r->limiter_att_time*1000) - ((int)ff3_filtes_r->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int = (int)(ff3_filtes_r->limiter_rls_time);
        time_Fra = (int)(ff3_filtes_r->limiter_rls_time*1000)-((int)ff3_filtes_r->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FF3_COUNTER; j++) {
            //TRACE(1,"iir coef ff3 r %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef ff3 r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    ff3_filtes_r->iir_coef[j].coef_b[0], \
                    ff3_filtes_r->iir_coef[j].coef_b[1], \
                    ff3_filtes_r->iir_coef[j].coef_b[2], \
                    ff3_filtes_r->iir_coef[j].coef_a[0], \
                    ff3_filtes_r->iir_coef[j].coef_a[1], \
                    ff3_filtes_r->iir_coef[j].coef_a[2]);
        }
#endif
    }
    if (anc_type & ANC_FEEDBACK) {
        int time_int = 0;
        int time_Fra = 0;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        TRACE(1,"fb gain: %d, counter: %d iir_bypass_flag: %d ",fb_filtes_l->total_gain, fb_filtes_l->iir_counter,fb_filtes_l->iir_bypass_flag);
        TRACE(1,"fb dac_gain_offset %d, adc_gain_offset %d",fb_filtes_l->dac_gain_offset, fb_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",fb_filtes_l->limiter_flag);

        time_int = (int)(fb_filtes_l->limiter_th);
        time_Fra = (int)(fb_filtes_l->limiter_th*1000)-((int)fb_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(fb_filtes_l->limiter_att_time);
        time_Fra = (int)(fb_filtes_l->limiter_att_time*1000)-((int)fb_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(fb_filtes_l->limiter_rls_time);
        time_Fra=(int)(fb_filtes_l->limiter_rls_time*1000)-((int)fb_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FB_COUNTER; j++) {
            //TRACE(1,"iir coef fb l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef fb l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
                    fb_filtes_l->iir_coef[j].coef_b[0], \
                    fb_filtes_l->iir_coef[j].coef_b[1], \
                    fb_filtes_l->iir_coef[j].coef_b[2], \
                    fb_filtes_l->iir_coef[j].coef_a[0], \
                    fb_filtes_l->iir_coef[j].coef_a[1], \
                    fb_filtes_l->iir_coef[j].coef_a[2]);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        TRACE(1,"fb gain: %d, counter: %d iir_bypass_flag: %d ",fb_filtes_r->total_gain, fb_filtes_r->iir_counter,fb_filtes_r->iir_bypass_flag);
        TRACE(1,"fb dac_gain_offset %d, adc_gain_offset %d",fb_filtes_r->dac_gain_offset, fb_filtes_r->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",fb_filtes_r->limiter_flag);

        time_int = (int)(fb_filtes_r->limiter_th);
        time_Fra = (int)(fb_filtes_r->limiter_th*1000)-((int)fb_filtes_r->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(fb_filtes_r->limiter_att_time);
        time_Fra = (int)(fb_filtes_r->limiter_att_time*1000)-((int)fb_filtes_r->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(fb_filtes_r->limiter_rls_time);
        time_Fra=(int)(fb_filtes_r->limiter_rls_time*1000)-((int)fb_filtes_r->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FB_COUNTER; j++) {
            //TRACE(1,"iir coef fb r %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef fb r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
                    fb_filtes_r->iir_coef[j].coef_b[0], \
                    fb_filtes_r->iir_coef[j].coef_b[1], \
                    fb_filtes_r->iir_coef[j].coef_b[2], \
                    fb_filtes_r->iir_coef[j].coef_a[0], \
                    fb_filtes_r->iir_coef[j].coef_a[1], \
                    fb_filtes_r->iir_coef[j].coef_a[2]);
        }
#endif
    }
    if (anc_type & ANC_FEEDBACK1) {
        int time_int = 0;
        int time_Fra = 0;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        TRACE(1,"fb1 gain: %d, counter: %d iir_bypass_flag: %d ",fb1_filtes_l->total_gain, fb1_filtes_l->iir_counter,fb1_filtes_l->iir_bypass_flag);
        TRACE(1,"fb1 dac_gain_offset %d, adc_gain_offset %d",fb1_filtes_l->dac_gain_offset, fb1_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",fb1_filtes_l->limiter_flag);

        time_int = (int)(fb1_filtes_l->limiter_th);
        time_Fra = (int)(fb1_filtes_l->limiter_th*1000)-((int)fb1_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(fb1_filtes_l->limiter_att_time);
        time_Fra = (int)(fb1_filtes_l->limiter_att_time*1000)-((int)fb1_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(fb1_filtes_l->limiter_rls_time);
        time_Fra=(int)(fb1_filtes_l->limiter_rls_time*1000)-((int)fb1_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FB1_COUNTER; j++) {
            //TRACE(1,"iir coef fb1 l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef fb1 l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
                    fb1_filtes_l->iir_coef[j].coef_b[0], \
                    fb1_filtes_l->iir_coef[j].coef_b[1], \
                    fb1_filtes_l->iir_coef[j].coef_b[2], \
                    fb1_filtes_l->iir_coef[j].coef_a[0], \
                    fb1_filtes_l->iir_coef[j].coef_a[1], \
                    fb1_filtes_l->iir_coef[j].coef_a[2]);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        TRACE(1,"fb1 gain: %d, counter: %d iir_bypass_flag: %d ",fb1_filtes_r->total_gain, fb1_filtes_r->iir_counter,fb1_filtes_r->iir_bypass_flag);
        TRACE(1,"fb1 dac_gain_offset %d, adc_gain_offset %d",fb1_filtes_r->dac_gain_offset, fb1_filtes_r->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",fb1_filtes_r->limiter_flag);

        time_int = (int)(fb1_filtes_r->limiter_th);
        time_Fra = (int)(fb1_filtes_r->limiter_th*1000)-((int)fb1_filtes_r->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(fb1_filtes_r->limiter_att_time);
        time_Fra = (int)(fb1_filtes_r->limiter_att_time*1000)-((int)fb1_filtes_r->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(fb1_filtes_r->limiter_rls_time);
        time_Fra=(int)(fb1_filtes_r->limiter_rls_time*1000)-((int)fb1_filtes_r->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for (int j = 0; j <IIR_FB1_COUNTER; j++) {
            //TRACE(1,"iir coef fb1 r %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef fb1 r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
                    fb1_filtes_r->iir_coef[j].coef_b[0], \
                    fb1_filtes_r->iir_coef[j].coef_b[1], \
                    fb1_filtes_r->iir_coef[j].coef_b[2], \
                    fb1_filtes_r->iir_coef[j].coef_a[0], \
                    fb1_filtes_r->iir_coef[j].coef_a[1], \
                    fb1_filtes_r->iir_coef[j].coef_a[2]);
        }
#endif
    }
#if defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU) {
        int time_int = 0;
        int time_Fra = 0;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        TRACE(1,"tt gain: %d, counter: %d iir_bypass_flag: %d ",tt_filtes_l->total_gain, tt_filtes_l->iir_counter,tt_filtes_l->iir_bypass_flag);
        TRACE(1,"tt dac_gain_offset %d, adc_gain_offset %d",tt_filtes_l->dac_gain_offset, tt_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",tt_filtes_l->limiter_flag);

        time_int = (int)(tt_filtes_l->limiter_th);
        time_Fra = (int)(tt_filtes_l->limiter_th*1000)-((int)tt_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(tt_filtes_l->limiter_att_time);
        time_Fra = (int)(tt_filtes_l->limiter_att_time*1000)-((int)tt_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(tt_filtes_l->limiter_rls_time);
        time_Fra=(int)(tt_filtes_l->limiter_rls_time*1000)-((int)tt_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif
        for (int j = 0; j <IIR_TT_COUNTER; j++) {
//            TRACE(1,"iir coef tt l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef tt l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
                    tt_filtes_l->iir_coef[j].coef_b[0], \
                    tt_filtes_l->iir_coef[j].coef_b[1], \
                    tt_filtes_l->iir_coef[j].coef_b[2], \
                    tt_filtes_l->iir_coef[j].coef_a[0], \
                    tt_filtes_l->iir_coef[j].coef_a[1], \
                    tt_filtes_l->iir_coef[j].coef_a[2]);
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        TRACE(1,"tt gain: %d, counter: %d iir_bypass_flag: %d ",tt_filtes_r->total_gain, tt_filtes_r->iir_counter,tt_filtes_r->iir_bypass_flag);
        TRACE(1,"tt dac_gain_offset %d, adc_gain_offset %d",tt_filtes_r->dac_gain_offset, tt_filtes_r->adc_gain_offset);
#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",tt_filtes_r->limiter_flag);

        time_int = (int)(tt_filtes_r->limiter_th);
        time_Fra = (int)(tt_filtes_r->limiter_th*1000)-((int)tt_filtes_r->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(tt_filtes_r->limiter_att_time);
        time_Fra = (int)(tt_filtes_r->limiter_att_time*1000)-((int)tt_filtes_r->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(tt_filtes_r->limiter_rls_time);
        time_Fra=(int)(tt_filtes_r->limiter_rls_time*1000)-((int)tt_filtes_r->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif
        for (int j = 0; j <IIR_TT_COUNTER; j++) {
//            TRACE(1,"iir coef tt r %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef tt r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x", \
                    tt_filtes_r->iir_coef[j].coef_b[0], \
                    tt_filtes_r->iir_coef[j].coef_b[1], \
                    tt_filtes_r->iir_coef[j].coef_b[2], \
                    tt_filtes_r->iir_coef[j].coef_a[0], \
                    tt_filtes_r->iir_coef[j].coef_a[1], \
                    tt_filtes_r->iir_coef[j].coef_a[2]);
        }
#endif
    }
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type & ANC_MUSICCANCLE) {
        int time_int = 0;
        int time_Fra = 0;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        TRACE(1,"mc gain: %d, counter: %d iir_bypass_flag: %d ",mc_filtes_l->total_gain, mc_filtes_l->iir_counter,mc_filtes_l->iir_bypass_flag);
        TRACE(1,"mc dac_gain_offset %d, adc_gain_offset %d",mc_filtes_l->dac_gain_offset, mc_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",mc_filtes_l->limiter_flag);

        time_int = (int)(mc_filtes_l->limiter_th);
        time_Fra = (int)(mc_filtes_l->limiter_th*1000)-((int)mc_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(mc_filtes_l->limiter_att_time);
        time_Fra = (int)(mc_filtes_l->limiter_att_time*1000)-((int)mc_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(mc_filtes_l->limiter_rls_time);
        time_Fra=(int)(mc_filtes_l->limiter_rls_time*1000)-((int)mc_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif
        for(int j = 0; j <IIR_MC_COUNTER; j++) {
//            TRACE(1,"iir coef mc l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef mc l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    mc_filtes_l->iir_coef[j].coef_b[0], \
                    mc_filtes_l->iir_coef[j].coef_b[1], \
                    mc_filtes_l->iir_coef[j].coef_b[2], \
                    mc_filtes_l->iir_coef[j].coef_a[0], \
                    mc_filtes_l->iir_coef[j].coef_a[1], \
                    mc_filtes_l->iir_coef[j].coef_a[2]);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        TRACE(1,"mc gain: %d, counter: %d iir_bypass_flag: %d ",mc_filtes_r->total_gain, mc_filtes_r->iir_counter,mc_filtes_r->iir_bypass_flag);
        TRACE(1,"mc dac_gain_offset %d, adc_gain_offset %d",mc_filtes_r->dac_gain_offset, mc_filtes_r->adc_gain_offset);
#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",mc_filtes_r->limiter_flag);

        time_int = (int)(mc_filtes_r->limiter_th);
        time_Fra = (int)(mc_filtes_r->limiter_th*1000)-((int)mc_filtes_r->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(mc_filtes_r->limiter_att_time);
        time_Fra = (int)(mc_filtes_r->limiter_att_time*1000)-((int)mc_filtes_r->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(mc_filtes_r->limiter_rls_time);
        time_Fra=(int)(mc_filtes_r->limiter_rls_time*1000)-((int)mc_filtes_r->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for(int j = 0; j <IIR_MC_COUNTER; j++) {
//            TRACE(1,"iir coef mc r %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef mc r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    mc_filtes_r->iir_coef[j].coef_b[0], \
                    mc_filtes_r->iir_coef[j].coef_b[1], \
                    mc_filtes_r->iir_coef[j].coef_b[2], \
                    mc_filtes_r->iir_coef[j].coef_a[0], \
                    mc_filtes_r->iir_coef[j].coef_a[1], \
                    mc_filtes_r->iir_coef[j].coef_a[2]);
        }
#endif
    }
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_type & ANC_MUSICCANCLE1) {
        int time_int = 0;
        int time_Fra = 0;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        TRACE(1,"mc1 gain: %d, counter: %d iir_bypass_flag: %d ",mc1_filtes_l->total_gain, mc1_filtes_l->iir_counter,mc1_filtes_l->iir_bypass_flag);
        TRACE(1,"mc1 dac_gain_offset %d, adc_gain_offset %d",mc1_filtes_l->dac_gain_offset, mc1_filtes_l->adc_gain_offset);

#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",mc1_filtes_l->limiter_flag);

        time_int = (int)(mc1_filtes_l->limiter_th);
        time_Fra = (int)(mc1_filtes_l->limiter_th*1000)-((int)mc1_filtes_l->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(mc1_filtes_l->limiter_att_time);
        time_Fra = (int)(mc1_filtes_l->limiter_att_time*1000)-((int)mc1_filtes_l->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(mc1_filtes_l->limiter_rls_time);
        time_Fra=(int)(mc1_filtes_l->limiter_rls_time*1000)-((int)mc1_filtes_l->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif
        for(int j = 0; j <IIR_MC1_COUNTER; j++) {
//            TRACE(1,"iir coef mc1 l %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef mc1 l 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    mc1_filtes_l->iir_coef[j].coef_b[0], \
                    mc1_filtes_l->iir_coef[j].coef_b[1], \
                    mc1_filtes_l->iir_coef[j].coef_b[2], \
                    mc1_filtes_l->iir_coef[j].coef_a[0], \
                    mc1_filtes_l->iir_coef[j].coef_a[1], \
                    mc1_filtes_l->iir_coef[j].coef_a[2]);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        TRACE(1,"mc1 gain: %d, counter: %d iir_bypass_flag: %d ",mc1_filtes_r->total_gain, mc1_filtes_r->iir_counter,mc1_filtes_r->iir_bypass_flag);
        TRACE(1,"mc1 dac_gain_offset %d, adc_gain_offset %d",mc1_filtes_r->dac_gain_offset, mc1_filtes_r->adc_gain_offset);
#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)
        TRACE(1,"limiter_flag:%d",mc1_filtes_r->limiter_flag);

        time_int = (int)(mc1_filtes_r->limiter_th);
        time_Fra = (int)(mc1_filtes_r->limiter_th*1000)-((int)mc1_filtes_r->limiter_th)*1000;

        TRACE(1,"limiter_th(dB):%d.%d",time_int,time_Fra);

        time_int = (int)(mc1_filtes_r->limiter_att_time);
        time_Fra = (int)(mc1_filtes_r->limiter_att_time*1000)-((int)mc1_filtes_r->limiter_att_time)*1000;

        TRACE(1,"limiter_att_time(ms):%d.%d",time_int,time_Fra);

        time_int=(int)(mc1_filtes_r->limiter_rls_time);
        time_Fra=(int)(mc1_filtes_r->limiter_rls_time*1000)-((int)mc1_filtes_r->limiter_rls_time)*1000;

        TRACE(1,"limiter_rls_time(ms):%d.%d",time_int,time_Fra);
#endif

        for(int j = 0; j <IIR_MC1_COUNTER; j++) {
//            TRACE(1,"iir coef mc1 r %10d, %10d, %10d, %10d, %10d, %10d",
            TRACE(1,"iir coef mc1 r 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x, 0x%08x",\
                    mc1_filtes_r->iir_coef[j].coef_b[0], \
                    mc1_filtes_r->iir_coef[j].coef_b[1], \
                    mc1_filtes_r->iir_coef[j].coef_b[2], \
                    mc1_filtes_r->iir_coef[j].coef_a[0], \
                    mc1_filtes_r->iir_coef[j].coef_a[1], \
                    mc1_filtes_r->iir_coef[j].coef_a[2]);
        }
#endif
    }
#endif
#endif


// updata AD analog gain.
    if (anc_type & ANC_FEEDFORWARD){
        analog_aud_apply_anc_adc_gain_offset(ANC_FEEDFORWARD, ff_offset_l, ff_offset_r);
    }

    if (anc_type & ANC_FEEDFORWARD1){
        analog_aud_apply_anc_adc_gain_offset(ANC_FEEDFORWARD1, ff1_offset_l, ff1_offset_r);
    }

    if (anc_type & ANC_FEEDFORWARD2){
        analog_aud_apply_anc_adc_gain_offset(ANC_FEEDFORWARD2, ff2_offset_l, ff2_offset_r);
    }

    if (anc_type & ANC_FEEDFORWARD3){
        analog_aud_apply_anc_adc_gain_offset(ANC_FEEDFORWARD3, ff3_offset_l, ff3_offset_r);
    }

    if (anc_type & ANC_FEEDBACK){
        analog_aud_apply_anc_adc_gain_offset(ANC_FEEDBACK, fb_offset_l, fb_offset_r);
    }

    if (anc_type & ANC_FEEDBACK1){
        analog_aud_apply_anc_adc_gain_offset(ANC_FEEDBACK1, fb1_offset_l, fb1_offset_r);
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU){
        analog_aud_apply_anc_adc_gain_offset(ANC_TALKTHRU, tt_offset_l, tt_offset_r);
    }
#endif

// updata limiter parameters.
#if ((AUD_SECTION_STRUCT_VERSION & 0x1) == 0)

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
#if defined(ANC_LIMITER_FF)
        if (ff_filtes_l->limiter_flag != 0) {

            if(ff_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(ff_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR0_LMT_TH_UPDATE;
            codec->REG_31C = SET_BITFIELD(codec->REG_31C, CODEC_CODEC_IIR0_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR0_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&ff_limiter_att_l_old,ff_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&ff_limiter_rls_l_old,ff_filtes_l->limiter_rls_time);

            //Enable the FF limiter;
            codec->REG_248 &= ~CODEC_CODEC_IIR0_LMT_BYPASS;
        } else {
            //Disable the FF limiter;
            codec->REG_248 |= CODEC_CODEC_IIR0_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF1)
        if (ff1_filtes_l->limiter_flag != 0) {

            if(ff1_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(ff1_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR8_LMT_TH_UPDATE;
            codec->REG_A20 = SET_BITFIELD(codec->REG_A20, CODEC_CODEC_IIR8_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR8_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&ff1_limiter_att_l_old,ff1_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&ff1_limiter_rls_l_old,ff1_filtes_l->limiter_rls_time);

            //Enable the FF1 limiter;
            codec->REG_920 &= ~CODEC_CODEC_IIR8_LMT_BYPASS;
        } else {
            //Disable the FF1 limiter;
            codec->REG_920 |= CODEC_CODEC_IIR8_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF2)
        if (ff2_filtes_l->limiter_flag != 0) {

            if(ff2_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(ff2_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR9_LMT_TH_UPDATE;
            codec->REG_A24 = SET_BITFIELD(codec->REG_A24, CODEC_CODEC_IIR9_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR9_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&ff2_limiter_att_l_old,ff2_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&ff2_limiter_rls_l_old,ff2_filtes_l->limiter_rls_time);

            //Enable the FF2 limiter;
            codec->REG_924 &= ~CODEC_CODEC_IIR9_LMT_BYPASS;
        } else {
            //Disable the FF2 limiter;
            codec->REG_924 |= CODEC_CODEC_IIR9_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF3)
        if (ff3_filtes_l->limiter_flag != 0) {

            if(ff3_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(ff3_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR10_LMT_TH_UPDATE;
            codec->REG_A28 = SET_BITFIELD(codec->REG_A28, CODEC_CODEC_IIR10_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR10_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&ff3_limiter_att_l_old,ff3_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&ff3_limiter_rls_l_old,ff3_filtes_l->limiter_rls_time);

            //Enable the FF3 limiter;
            codec->REG_928 &= ~CODEC_CODEC_IIR10_LMT_BYPASS;
        } else {
            //Disable the FF3 limiter;
            codec->REG_928 |= CODEC_CODEC_IIR10_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
        if (tt_filtes_l->limiter_flag != 0) {
            if(tt_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(tt_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR1_LMT_TH_UPDATE;
            codec->REG_320 = SET_BITFIELD(codec->REG_320, CODEC_CODEC_IIR1_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR1_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&tt_limiter_att_l_old,tt_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&tt_limiter_rls_l_old,tt_filtes_l->limiter_rls_time);

            //Enable the TT limiter;
            codec->REG_24C &= ~CODEC_CODEC_IIR1_LMT_BYPASS;
        } else {
            //Disable the TT limiter;
            codec->REG_24C |= CODEC_CODEC_IIR1_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB)
        if (fb_filtes_l->limiter_flag != 0) {
            if(fb_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(fb_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR4_LMT_TH_UPDATE;
            codec->REG_32C = SET_BITFIELD(codec->REG_32C, CODEC_CODEC_IIR4_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR4_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&fb_limiter_att_l_old,fb_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&fb_limiter_rls_l_old,fb_filtes_l->limiter_rls_time);

            //Enable the FB limiter;
            codec->REG_680 &= ~CODEC_CODEC_IIR4_LMT_BYPASS;
        } else {
            //Disable the FB limiter;
            codec->REG_680 |= CODEC_CODEC_IIR4_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB1)
        if (fb1_filtes_l->limiter_flag != 0) {
            if(fb1_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(fb1_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR11_LMT_TH_UPDATE;
            codec->REG_A2C = SET_BITFIELD(codec->REG_A2C, CODEC_CODEC_IIR11_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR11_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&fb1_limiter_att_l_old,fb1_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&fb1_limiter_rls_l_old,fb1_filtes_l->limiter_rls_time);

            //Enable the FB1 limiter;
            codec->REG_92C &= ~CODEC_CODEC_IIR11_LMT_BYPASS;
        } else {
            //Disable the FB1 limiter;
            codec->REG_92C |= CODEC_CODEC_IIR11_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (mc_filtes_l->limiter_flag != 0) {
            if(mc_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(mc_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR5_LMT_TH_UPDATE;
            codec->REG_330 = SET_BITFIELD(codec->REG_330, CODEC_CODEC_IIR5_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR5_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&mc_limiter_att_l_old,mc_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&mc_limiter_rls_l_old,mc_filtes_l->limiter_rls_time);

            //Enable the MC limiter;
            codec->REG_684 &= ~CODEC_CODEC_IIR5_LMT_BYPASS;
        } else {
            //Disable the MC limiter;
            codec->REG_684 |= CODEC_CODEC_IIR5_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC1) && defined(AUDIO_ANC_FB_MC1_HW)
        if (mc1_filtes_l->limiter_flag != 0) {
            if(mc1_filtes_l->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(mc1_filtes_l->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR16_LMT_TH_UPDATE;
            codec->REG_A40 = SET_BITFIELD(codec->REG_A40, CODEC_CODEC_IIR16_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR16_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&mc1_limiter_att_l_old,mc1_filtes_l->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&mc1_limiter_rls_l_old,mc1_filtes_l->limiter_rls_time);

            //Enable the MC1 limiter;
            codec->REG_940 &= ~CODEC_CODEC_IIR16_LMT_BYPASS;
        } else {
            //Disable the MC1 limiter;
            codec->REG_940 |= CODEC_CODEC_IIR16_LMT_BYPASS;
        }
#endif
    }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
#if defined(ANC_LIMITER_FF)
        if (ff_filtes_r->limiter_flag != 0) {
            if(ff_filtes_r->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(ff_filtes_r->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR2_LMT_TH_UPDATE;
            codec->REG_324 = SET_BITFIELD(codec->REG_324, CODEC_CODEC_IIR2_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR2_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&ff_limiter_att_r_old,ff_filtes_r->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&ff_limiter_rls_r_old,ff_filtes_r->limiter_rls_time);

            //Enable the FF limiter;
            codec->REG_250 &= ~CODEC_CODEC_IIR2_LMT_BYPASS;
        } else {
            //Disable the FF limiter;
            codec->REG_250 |= CODEC_CODEC_IIR2_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF1)
        if (ff1_filtes_r->limiter_flag != 0) {
            if(ff1_filtes_r->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(ff1_filtes_r->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR12_LMT_TH_UPDATE;
            codec->REG_A30 = SET_BITFIELD(codec->REG_A30, CODEC_CODEC_IIR12_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR12_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&ff1_limiter_att_r_old,ff1_filtes_r->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&ff1_limiter_rls_r_old,ff1_filtes_r->limiter_rls_time);

            //Enable the FF1 limiter;
            codec->REG_930 &= ~CODEC_CODEC_IIR12_LMT_BYPASS;
        } else {
            //Disable the FF1 limiter;
            codec->REG_930 |= CODEC_CODEC_IIR12_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF2)
        if (ff2_filtes_r->limiter_flag != 0) {
            if(ff2_filtes_r->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(ff2_filtes_r->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR13_LMT_TH_UPDATE;
            codec->REG_A34 = SET_BITFIELD(codec->REG_A34, CODEC_CODEC_IIR13_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR13_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&ff2_limiter_att_r_old,ff2_filtes_r->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&ff2_limiter_rls_r_old,ff2_filtes_r->limiter_rls_time);

            //Enable the FF2 limiter;
            codec->REG_934 &= ~CODEC_CODEC_IIR13_LMT_BYPASS;
        } else {
            //Disable the FF2 limiter;
            codec->REG_934 |= CODEC_CODEC_IIR13_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF3)
        if (ff3_filtes_r->limiter_flag != 0) {
            if(ff3_filtes_r->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(ff_filtes_r->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR14_LMT_TH_UPDATE;
            codec->REG_A38 = SET_BITFIELD(codec->REG_A38, CODEC_CODEC_IIR14_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR14_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&ff3_limiter_att_r_old,ff3_filtes_r->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&ff3_limiter_rls_r_old,ff3_filtes_r->limiter_rls_time);

            //Enable the FF3 limiter;
            codec->REG_938 &= ~CODEC_CODEC_IIR14_LMT_BYPASS;
        } else {
            //Disable the FF3 limiter;
            codec->REG_938 |= CODEC_CODEC_IIR14_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB)
        if (fb_filtes_r->limiter_flag != 0) {
            if(fb_filtes_r->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(fb_filtes_r->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR6_LMT_TH_UPDATE;
            codec->REG_334 = SET_BITFIELD(codec->REG_334, CODEC_CODEC_IIR6_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR6_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&fb_limiter_att_r_old, fb_filtes_r->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&fb_limiter_rls_r_old, fb_filtes_r->limiter_rls_time);

            //Enable the FB limiter;
            codec->REG_688 &= ~CODEC_CODEC_IIR6_LMT_BYPASS;
        } else {
            //Disable the FB limiter;
            codec->REG_688 |= CODEC_CODEC_IIR6_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB1)
        if (fb1_filtes_r->limiter_flag != 0) {
            if(fb1_filtes_r->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(fb1_filtes_r->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR15_LMT_TH_UPDATE;
            codec->REG_A3C = SET_BITFIELD(codec->REG_A3C, CODEC_CODEC_IIR15_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR15_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&fb1_limiter_att_r_old, fb1_filtes_r->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&fb1_limiter_rls_r_old, fb1_filtes_r->limiter_rls_time);

            //Enable the FB1 limiter;
            codec->REG_93C &= ~CODEC_CODEC_IIR15_LMT_BYPASS;
        } else {
            //Disable the FB1 limiter;
            codec->REG_93C |= CODEC_CODEC_IIR15_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (mc_filtes_r->limiter_flag != 0) {
            if(mc_filtes_r->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(mc_filtes_r->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR7_LMT_TH_UPDATE;
            codec->REG_338 = SET_BITFIELD(codec->REG_338, CODEC_CODEC_IIR7_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR7_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&mc_limiter_att_r_old, mc_filtes_r->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&mc_limiter_rls_r_old, mc_filtes_r->limiter_rls_time);

            //Enable the MC limiter;
            codec->REG_68C &= ~CODEC_CODEC_IIR7_LMT_BYPASS;
        } else {
            //Disable the MC limiter;
            codec->REG_68C |= CODEC_CODEC_IIR7_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC1) && defined(AUDIO_ANC_FB_MC1_HW)
        if (mc1_filtes_r->limiter_flag != 0) {
            if(mc1_filtes_r->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(mc1_filtes_r->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR17_LMT_TH_UPDATE;
            codec->REG_A44 = SET_BITFIELD(codec->REG_A44, CODEC_CODEC_IIR17_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR17_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&mc1_limiter_att_r_old, mc1_filtes_r->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&mc1_limiter_rls_r_old, mc1_filtes_r->limiter_rls_time);

            //Enable the MC1 limiter;
            codec->REG_944 &= ~CODEC_CODEC_IIR17_LMT_BYPASS;
        } else {
            //Disable the MC1 limiter;
            codec->REG_944 |= CODEC_CODEC_IIR17_LMT_BYPASS;
        }
#endif
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
        if (tt_filtes_r->limiter_flag != 0) {
            if(tt_filtes_r->limiter_th>0) {
                threhold = 0x7fffff;
            } else {
                threhold = (int32_t)(db_to_float(tt_filtes_r->limiter_th) * 0x7fffff);
            }

            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR3_LMT_TH_UPDATE;
            codec->REG_328 = SET_BITFIELD(codec->REG_328, CODEC_CODEC_IIR3_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR3_LMT_TH_UPDATE;

            anc_limiter_att_rls_coef_generate(&tt_limiter_att_r_old, tt_filtes_r->limiter_att_time);
            anc_limiter_att_rls_coef_generate(&tt_limiter_rls_r_old, tt_filtes_r->limiter_rls_time);

            //Enable the TT limiter;
            codec->REG_254 &= ~CODEC_CODEC_IIR3_LMT_BYPASS;
        } else {
            //Disable the TT limiter;
            codec->REG_254 |= CODEC_CODEC_IIR3_LMT_BYPASS;
        }
#endif
    }
#endif
#endif

    /***************************ANC_FEEDFORWARD**********************/
    if (anc_type & ANC_FEEDFORWARD) {
        // TRACE(1,"iir0_iira_stop_status_sync:%d,iir0_iirb_stop_status_sync:%d",anc_iir0_control->codec_iir0_iira_stop_status_sync,anc_iir0_control->codec_iir0_iirb_stop_status_sync);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0)
        {
            TRACE(1,"%s: ANC_FEEDFORWARD CH_L",__func__);
            iir_filter_para_copy(&ff_filtes_l_old, ff_filtes_l, IIR_FF_COUNTER);

            if (ff_filtes_l_old.iir_bypass_flag == 1){
                max_ff_gain_l = ff_filtes_l_old.total_gain;
            } else {
                max_ff_gain_l = (1<<GAIN_Q);
            }

            if (iir0_coef_using == 0) {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2A4,CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2A4,CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_248 &= ~CODEC_CODEC_IIR0_IIRB_ENABLE;

                if (ff_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_248 &= ~CODEC_CODEC_IIR0_BYPASS;
                } else {
                    codec->REG_248 |= CODEC_CODEC_IIR0_BYPASS;
                }

                codec->REG_248 = SET_BITFIELD(codec->REG_248, CODEC_CODEC_IIR0_COUNT, ff_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_ff_iir_coefs1_l, &ff_filtes_l_old);
#if defined(ANC_LIMITER_FF)
                iir_coef_copy(&(anc_limiter_ff_iir_coefs1_l[0]),&ff_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff_iir_coefs1_l[1]),&ff_limiter_rls_l_old);
#endif
                codec->REG_264 = SET_BITFIELD(codec->REG_264, CODEC_CODEC_IIR0_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_248 |= CODEC_CODEC_IIR0_IIRB_ENABLE;

                iir0_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2A0,CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2A0,CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_248 &= ~CODEC_CODEC_IIR0_IIRA_ENABLE;

                if (ff_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_248 &= ~CODEC_CODEC_IIR0_BYPASS;
                } else {
                    codec->REG_248 |= CODEC_CODEC_IIR0_BYPASS;
                }

                codec->REG_248 = SET_BITFIELD(codec->REG_248, CODEC_CODEC_IIR0_COUNT, ff_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_ff_iir_coefs0_l, &ff_filtes_l_old);
#if defined(ANC_LIMITER_FF)
                iir_coef_copy(&(anc_limiter_ff_iir_coefs0_l[0]),&ff_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff_iir_coefs0_l[1]),&ff_limiter_rls_l_old);
#endif
                codec->REG_260 = SET_BITFIELD(codec->REG_260, CODEC_CODEC_IIR0_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_248 |= CODEC_CODEC_IIR0_IIRA_ENABLE;

                iir0_coef_using = 0;
            }

            ff_ramp_coef_l = max_ff_gain_l;

            lock = int_lock();
            codec->REG_25C &= ~CODEC_CODEC_IIR0_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR0_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_ff_gain_l = (1<<GAIN_Q);
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            TRACE(1,"%s: ANC_FEEDFORWARD CH_R",__func__);
            iir_filter_para_copy(&ff_filtes_r_old, ff_filtes_r, IIR_FF_COUNTER);
            if (ff_filtes_r_old.iir_bypass_flag == 1) {
                max_ff_gain_r = ff_filtes_r_old.total_gain;
            } else {
                max_ff_gain_r = (1<<GAIN_Q);
            }

            if (iir2_coef_using == 0) {
                trace_counter = 0;

                while (GET_BITFIELD(codec->REG_2B4,CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2B4,CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_250 &= ~CODEC_CODEC_IIR2_IIRB_ENABLE;

                if (ff_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_250 &= ~CODEC_CODEC_IIR2_BYPASS;
                } else {
                    codec->REG_250 |= CODEC_CODEC_IIR2_BYPASS;
                }

                codec->REG_250 = SET_BITFIELD(codec->REG_250, CODEC_CODEC_IIR2_COUNT, ff_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_ff_iir_coefs1_r, &ff_filtes_r_old);
#if defined(ANC_LIMITER_FF)
                iir_coef_copy(&(anc_limiter_ff_iir_coefs1_r[0]),&ff_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_ff_iir_coefs1_r[1]),&ff_limiter_rls_r_old);
#endif
                codec->REG_274 = SET_BITFIELD(codec->REG_274, CODEC_CODEC_IIR2_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_250 |= CODEC_CODEC_IIR2_IIRB_ENABLE;
                iir2_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2B0,CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD){
                    if ((trace_counter % TRACE_COUNTER)==0){
                        TRACE(1,"%s: CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2B0,CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_250 &= ~CODEC_CODEC_IIR2_IIRA_ENABLE;

                if (ff_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_250 &= ~CODEC_CODEC_IIR2_BYPASS;
                } else {
                    codec->REG_250 |= CODEC_CODEC_IIR2_BYPASS;
                }

                codec->REG_250 = SET_BITFIELD(codec->REG_250, CODEC_CODEC_IIR2_COUNT, ff_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_ff_iir_coefs0_r, &ff_filtes_r_old);
#if defined(ANC_LIMITER_FF)
                iir_coef_copy(&(anc_limiter_ff_iir_coefs0_r[0]),&ff_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_ff_iir_coefs0_r[1]),&ff_limiter_rls_r_old);
#endif
                codec->REG_270 = SET_BITFIELD(codec->REG_270, CODEC_CODEC_IIR2_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_250 |= CODEC_CODEC_IIR2_IIRA_ENABLE;
                iir2_coef_using = 0;
            }

            ff_ramp_coef_r = max_ff_gain_r;
            lock = int_lock();
            codec->REG_25C &= ~CODEC_CODEC_IIR2_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR2_GAIN_EXT_UPDATE;
            int_unlock(lock);
            max_ff_gain_r = (1<<GAIN_Q);
        }
#endif
        hwtimer_stop(anc_ff_set_gain_timer);
        hwtimer_start(anc_ff_set_gain_timer, anc_switching_gain_delay_ff);

        return err;
    }

    if (anc_type & ANC_FEEDFORWARD1) {
        // TRACE(1,"iir8_iira_stop_status_sync:%d,iir8_iirb_stop_status_sync:%d",anc_iir8_control->codec_iir8_iira_stop_status_sync,anc_iir8_control->codec_iir8_iirb_stop_status_sync);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0)
        {
            TRACE(1,"%s: ANC_FEEDFORWARD1 CH_L",__func__);
            iir_filter_para_copy(&ff1_filtes_l_old, ff1_filtes_l, IIR_FF1_COUNTER);

            if (ff1_filtes_l_old.iir_bypass_flag == 1){
                max_ff1_gain_l = ff1_filtes_l_old.total_gain;
            } else {
                max_ff1_gain_l = (1<<GAIN_Q);
            }

            if (iir8_coef_using == 0) {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9A0,CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9A0,CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_920 &= ~CODEC_CODEC_IIR8_IIRB_ENABLE;

                if (ff1_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_920 &= ~CODEC_CODEC_IIR8_BYPASS;
                } else {
                    codec->REG_920 |= CODEC_CODEC_IIR8_BYPASS;
                }

                codec->REG_920 = SET_BITFIELD(codec->REG_920, CODEC_CODEC_IIR8_COUNT, ff1_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_ff1_iir_coefs1_l, &ff1_filtes_l_old);
#if defined(ANC_LIMITER_FF1)
                iir_coef_copy(&(anc_limiter_ff1_iir_coefs1_l[0]),&ff1_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff1_iir_coefs1_l[1]),&ff1_limiter_rls_l_old);
#endif
                codec->REG_950 = SET_BITFIELD(codec->REG_950, CODEC_CODEC_IIR8_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_920 |= CODEC_CODEC_IIR8_IIRB_ENABLE;

                iir8_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_99C,CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_99C,CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_920 &= ~CODEC_CODEC_IIR8_IIRA_ENABLE;

                if (ff1_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_920 &= ~CODEC_CODEC_IIR8_BYPASS;
                } else {
                    codec->REG_920 |= CODEC_CODEC_IIR8_BYPASS;
                }

                codec->REG_920 = SET_BITFIELD(codec->REG_920, CODEC_CODEC_IIR8_COUNT, ff1_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_ff1_iir_coefs0_l, &ff1_filtes_l_old);
#if defined(ANC_LIMITER_FF1)
                iir_coef_copy(&(anc_limiter_ff1_iir_coefs0_l[0]),&ff1_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff1_iir_coefs0_l[1]),&ff1_limiter_rls_l_old);
#endif
                codec->REG_94C = SET_BITFIELD(codec->REG_94C, CODEC_CODEC_IIR8_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_920 |= CODEC_CODEC_IIR8_IIRA_ENABLE;

                iir8_coef_using = 0;
            }

            ff1_ramp_coef_l = max_ff1_gain_l;

            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR8_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR8_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_ff1_gain_l = (1<<GAIN_Q);
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            TRACE(1,"%s: ANC_FEEDFORWARD1 CH_R",__func__);
            iir_filter_para_copy(&ff1_filtes_r_old, ff1_filtes_r, IIR_FF1_COUNTER);
            if (ff1_filtes_r_old.iir_bypass_flag == 1) {
                max_ff1_gain_r = ff1_filtes_r_old.total_gain;
            } else {
                max_ff1_gain_r = (1<<GAIN_Q);
            }

            if (iir12_coef_using == 0) {
                trace_counter = 0;

                while (GET_BITFIELD(codec->REG_9C0,CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9C0,CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_930 &= ~CODEC_CODEC_IIR12_IIRB_ENABLE;

                if (ff1_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_930 &= ~CODEC_CODEC_IIR12_BYPASS;
                } else {
                    codec->REG_930 |= CODEC_CODEC_IIR12_BYPASS;
                }

                codec->REG_930 = SET_BITFIELD(codec->REG_930, CODEC_CODEC_IIR12_COUNT, ff1_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_ff1_iir_coefs1_r, &ff1_filtes_r_old);
#if defined(ANC_LIMITER_FF1)
                iir_coef_copy(&(anc_limiter_ff1_iir_coefs1_r[0]),&ff1_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_ff1_iir_coefs1_r[1]),&ff1_limiter_rls_r_old);
#endif
                codec->REG_970 = SET_BITFIELD(codec->REG_970, CODEC_CODEC_IIR12_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_930 |= CODEC_CODEC_IIR12_IIRB_ENABLE;
                iir12_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9BC,CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD){
                    if ((trace_counter % TRACE_COUNTER)==0){
                        TRACE(1,"%s: CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9BC,CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_930 &= ~CODEC_CODEC_IIR12_IIRA_ENABLE;

                if (ff1_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_930 &= ~CODEC_CODEC_IIR12_BYPASS;
                } else {
                    codec->REG_930 |= CODEC_CODEC_IIR12_BYPASS;
                }

                codec->REG_930 = SET_BITFIELD(codec->REG_930, CODEC_CODEC_IIR12_COUNT, ff1_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_ff1_iir_coefs0_r, &ff1_filtes_r_old);
#if defined(ANC_LIMITER_FF1)
                iir_coef_copy(&(anc_limiter_ff1_iir_coefs0_r[0]),&ff1_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_ff1_iir_coefs0_r[1]),&ff1_limiter_rls_r_old);
#endif
                codec->REG_96C = SET_BITFIELD(codec->REG_96C, CODEC_CODEC_IIR12_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_930 |= CODEC_CODEC_IIR12_IIRA_ENABLE;
                iir12_coef_using = 0;
            }

            ff1_ramp_coef_r = max_ff1_gain_r;
            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR12_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR12_GAIN_EXT_UPDATE;
            int_unlock(lock);
            max_ff1_gain_r = (1<<GAIN_Q);
        }
#endif
        hwtimer_stop(anc_ff1_set_gain_timer);
        hwtimer_start(anc_ff1_set_gain_timer, anc_switching_gain_delay_ff1);

        return err;
    }

    if (anc_type & ANC_FEEDFORWARD2) {
        // TRACE(1,"iir9_iira_stop_status_sync:%d,iir9_iirb_stop_status_sync:%d",anc_iir9_control->codec_iir9_iira_stop_status_sync,anc_iir9_control->codec_iir9_iirb_stop_status_sync);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0)
        {
            TRACE(1,"%s: ANC_FEEDFORWARD2 CH_L",__func__);
            iir_filter_para_copy(&ff2_filtes_l_old, ff2_filtes_l, IIR_FF2_COUNTER);

            if (ff2_filtes_l_old.iir_bypass_flag == 1){
                max_ff2_gain_l = ff2_filtes_l_old.total_gain;
            } else {
                max_ff2_gain_l = (1<<GAIN_Q);
            }

            if (iir9_coef_using == 0) {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9A8,CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9A8,CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_924 &= ~CODEC_CODEC_IIR9_IIRB_ENABLE;

                if (ff2_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_924 &= ~CODEC_CODEC_IIR9_BYPASS;
                } else {
                    codec->REG_924 |= CODEC_CODEC_IIR9_BYPASS;
                }

                codec->REG_924 = SET_BITFIELD(codec->REG_924, CODEC_CODEC_IIR9_COUNT, ff2_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_ff2_iir_coefs1_l, &ff2_filtes_l_old);
#if defined(ANC_LIMITER_FF2)
                iir_coef_copy(&(anc_limiter_ff2_iir_coefs1_l[0]),&ff2_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff2_iir_coefs1_l[1]),&ff2_limiter_rls_l_old);
#endif
                codec->REG_958 = SET_BITFIELD(codec->REG_958, CODEC_CODEC_IIR9_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_924 |= CODEC_CODEC_IIR9_IIRB_ENABLE;

                iir9_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9A4,CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9A4,CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_924 &= ~CODEC_CODEC_IIR9_IIRA_ENABLE;

                if (ff2_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_924 &= ~CODEC_CODEC_IIR9_BYPASS;
                } else {
                    codec->REG_924 |= CODEC_CODEC_IIR9_BYPASS;
                }

                codec->REG_924 = SET_BITFIELD(codec->REG_924, CODEC_CODEC_IIR9_COUNT, ff2_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_ff2_iir_coefs0_l, &ff2_filtes_l_old);
#if defined(ANC_LIMITER_FF2)
                iir_coef_copy(&(anc_limiter_ff2_iir_coefs0_l[0]),&ff2_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff2_iir_coefs0_l[1]),&ff2_limiter_rls_l_old);
#endif
                codec->REG_954 = SET_BITFIELD(codec->REG_954, CODEC_CODEC_IIR9_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_924 |= CODEC_CODEC_IIR9_IIRA_ENABLE;

                iir9_coef_using = 0;
            }

            ff2_ramp_coef_l = max_ff2_gain_l;

            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR9_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR9_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_ff2_gain_l = (1<<GAIN_Q);
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            TRACE(1,"%s: ANC_FEEDFORWARD2 CH_R",__func__);
            iir_filter_para_copy(&ff2_filtes_r_old, ff2_filtes_r, IIR_FF2_COUNTER);
            if (ff2_filtes_r_old.iir_bypass_flag == 1) {
                max_ff2_gain_r = ff2_filtes_r_old.total_gain;
            } else {
                max_ff2_gain_r = (1<<GAIN_Q);
            }

            if (iir13_coef_using == 0) {
                trace_counter = 0;

                while (GET_BITFIELD(codec->REG_9C8,CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9C8,CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_934 &= ~CODEC_CODEC_IIR13_IIRB_ENABLE;

                if (ff2_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_934 &= ~CODEC_CODEC_IIR13_BYPASS;
                } else {
                    codec->REG_934 |= CODEC_CODEC_IIR13_BYPASS;
                }

                codec->REG_934 = SET_BITFIELD(codec->REG_934, CODEC_CODEC_IIR13_COUNT, ff2_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_ff2_iir_coefs1_r, &ff2_filtes_r_old);
#if defined(ANC_LIMITER_FF2)
                iir_coef_copy(&(anc_limiter_ff2_iir_coefs1_r[0]),&ff2_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_ff2_iir_coefs1_r[1]),&ff2_limiter_rls_r_old);
#endif
                codec->REG_978 = SET_BITFIELD(codec->REG_978, CODEC_CODEC_IIR13_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_934 |= CODEC_CODEC_IIR13_IIRB_ENABLE;
                iir13_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9C4,CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD){
                    if ((trace_counter % TRACE_COUNTER)==0){
                        TRACE(1,"%s: CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9C4,CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_934 &= ~CODEC_CODEC_IIR13_IIRA_ENABLE;

                if (ff2_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_934 &= ~CODEC_CODEC_IIR13_BYPASS;
                } else {
                    codec->REG_934 |= CODEC_CODEC_IIR13_BYPASS;
                }

                codec->REG_934 = SET_BITFIELD(codec->REG_934, CODEC_CODEC_IIR13_COUNT, ff2_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_ff2_iir_coefs0_r, &ff2_filtes_r_old);
#if defined(ANC_LIMITER_FF2)
                iir_coef_copy(&(anc_limiter_ff2_iir_coefs0_r[0]),&ff2_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_ff2_iir_coefs0_r[1]),&ff2_limiter_rls_r_old);
#endif
                codec->REG_974 = SET_BITFIELD(codec->REG_974, CODEC_CODEC_IIR13_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_934 |= CODEC_CODEC_IIR13_IIRA_ENABLE;
                iir13_coef_using = 0;
            }

            ff2_ramp_coef_r = max_ff2_gain_r;
            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR13_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR13_GAIN_EXT_UPDATE;
            int_unlock(lock);
            max_ff2_gain_r = (1<<GAIN_Q);
        }
#endif
        hwtimer_stop(anc_ff2_set_gain_timer);
        hwtimer_start(anc_ff2_set_gain_timer, anc_switching_gain_delay_ff2);

        return err;
    }

    if (anc_type & ANC_FEEDFORWARD3) {
        // TRACE(1,"iir10_iira_stop_status_sync:%d,iir10_iirb_stop_status_sync:%d",anc_iir10_control->codec_iir10_iira_stop_status_sync,anc_iir10_control->codec_iir10_iirb_stop_status_sync);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0)
        {
            TRACE(1,"%s: ANC_FEEDFORWARD3 CH_L",__func__);
            iir_filter_para_copy(&ff3_filtes_l_old, ff3_filtes_l, IIR_FF3_COUNTER);

            if (ff3_filtes_l_old.iir_bypass_flag == 1){
                max_ff3_gain_l = ff3_filtes_l_old.total_gain;
            } else {
                max_ff3_gain_l = (1<<GAIN_Q);
            }

            if (iir10_coef_using == 0) {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9B0,CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9B0,CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_928 &= ~CODEC_CODEC_IIR10_IIRB_ENABLE;

                if (ff3_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_928 &= ~CODEC_CODEC_IIR10_BYPASS;
                } else {
                    codec->REG_928 |= CODEC_CODEC_IIR10_BYPASS;
                }

                codec->REG_928 = SET_BITFIELD(codec->REG_928, CODEC_CODEC_IIR10_COUNT, ff3_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_ff3_iir_coefs1_l, &ff3_filtes_l_old);
#if defined(ANC_LIMITER_FF3)
                iir_coef_copy(&(anc_limiter_ff3_iir_coefs1_l[0]),&ff3_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff3_iir_coefs1_l[1]),&ff3_limiter_rls_l_old);
#endif
                codec->REG_960 = SET_BITFIELD(codec->REG_960, CODEC_CODEC_IIR10_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_928 |= CODEC_CODEC_IIR10_IIRB_ENABLE;

                iir10_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9AC,CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9AC,CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_928 &= ~CODEC_CODEC_IIR10_IIRA_ENABLE;

                if (ff3_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_928 &= ~CODEC_CODEC_IIR10_BYPASS;
                } else {
                    codec->REG_928 |= CODEC_CODEC_IIR10_BYPASS;
                }

                codec->REG_928 = SET_BITFIELD(codec->REG_928, CODEC_CODEC_IIR10_COUNT, ff3_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_ff3_iir_coefs0_l, &ff3_filtes_l_old);
#if defined(ANC_LIMITER_FF3)
                iir_coef_copy(&(anc_limiter_ff3_iir_coefs0_l[0]),&ff3_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff3_iir_coefs0_l[1]),&ff3_limiter_rls_l_old);
#endif
                codec->REG_95C = SET_BITFIELD(codec->REG_95C, CODEC_CODEC_IIR10_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_928 |= CODEC_CODEC_IIR10_IIRA_ENABLE;

                iir10_coef_using = 0;
            }

            ff3_ramp_coef_l = max_ff3_gain_l;

            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR10_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR10_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_ff3_gain_l = (1<<GAIN_Q);
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            TRACE(1,"%s: ANC_FEEDFORWARD3 CH_R",__func__);
            iir_filter_para_copy(&ff3_filtes_r_old, ff3_filtes_r, IIR_FF3_COUNTER);
            if (ff3_filtes_r_old.iir_bypass_flag == 1) {
                max_ff3_gain_r = ff3_filtes_r_old.total_gain;
            } else {
                max_ff3_gain_r = (1<<GAIN_Q);
            }

            if (iir14_coef_using == 0) {
                trace_counter = 0;

                while (GET_BITFIELD(codec->REG_9D0,CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9D0,CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_938 &= ~CODEC_CODEC_IIR14_IIRB_ENABLE;

                if (ff3_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_938 &= ~CODEC_CODEC_IIR14_BYPASS;
                } else {
                    codec->REG_938 |= CODEC_CODEC_IIR14_BYPASS;
                }

                codec->REG_938 = SET_BITFIELD(codec->REG_938, CODEC_CODEC_IIR14_COUNT, ff3_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_ff3_iir_coefs1_r, &ff3_filtes_r_old);
#if defined(ANC_LIMITER_FF3)
                iir_coef_copy(&(anc_limiter_ff3_iir_coefs1_r[0]),&ff3_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_ff3_iir_coefs1_r[1]),&ff3_limiter_rls_r_old);
#endif
                codec->REG_980 = SET_BITFIELD(codec->REG_980, CODEC_CODEC_IIR14_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_938 |= CODEC_CODEC_IIR14_IIRB_ENABLE;
                iir14_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9CC,CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD){
                    if ((trace_counter % TRACE_COUNTER)==0){
                        TRACE(1,"%s: CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9CC,CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_938 &= ~CODEC_CODEC_IIR14_IIRA_ENABLE;

                if (ff3_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_938 &= ~CODEC_CODEC_IIR14_BYPASS;
                } else {
                    codec->REG_938 |= CODEC_CODEC_IIR14_BYPASS;
                }

                codec->REG_938 = SET_BITFIELD(codec->REG_938, CODEC_CODEC_IIR14_COUNT, ff3_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_ff3_iir_coefs0_r, &ff3_filtes_r_old);
#if defined(ANC_LIMITER_FF3)
                iir_coef_copy(&(anc_limiter_ff3_iir_coefs0_r[0]),&ff3_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_ff3_iir_coefs0_r[1]),&ff3_limiter_rls_r_old);
#endif
                codec->REG_97C = SET_BITFIELD(codec->REG_97C, CODEC_CODEC_IIR14_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_938 |= CODEC_CODEC_IIR14_IIRA_ENABLE;
                iir14_coef_using = 0;
            }

            ff3_ramp_coef_r = max_ff3_gain_r;
            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR14_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR14_GAIN_EXT_UPDATE;
            int_unlock(lock);
            max_ff3_gain_r = (1<<GAIN_Q);
        }
#endif
        hwtimer_stop(anc_ff3_set_gain_timer);
        hwtimer_start(anc_ff3_set_gain_timer, anc_switching_gain_delay_ff3);

        return err;
    }

    /***************************ANC_TALKTHRU**********************/
#if defined(AUDIO_ANC_TT_HW)
    //talk thr settings
    if (anc_type & ANC_TALKTHRU)
    {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            TRACE(1,"%s: ANC_TALKTHRU CH_L",__func__);
            iir_filter_para_copy(&tt_filtes_l_old, tt_filtes_l, IIR_TT_COUNTER);

            if (tt_filtes_l_old.iir_bypass_flag == 1){
                max_tt_gain_l=tt_filtes_l_old.total_gain;
            } else {
                max_tt_gain_l=(1<<GAIN_Q);
            }

            if (iir1_coef_using == 0) {
                trace_counter=0;

                while (GET_BITFIELD(codec->REG_2AC,CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2AC, CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_24C &= ~CODEC_CODEC_IIR1_IIRB_ENABLE;

                if (tt_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_24C &= ~CODEC_CODEC_IIR1_BYPASS;
                } else {
                    codec->REG_24C |= CODEC_CODEC_IIR1_BYPASS;
                }

                codec->REG_24C = SET_BITFIELD(codec->REG_24C, CODEC_CODEC_IIR1_COUNT, tt_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_tt_iir_coefs1_l, &tt_filtes_l_old);
#if defined(ANC_LIMITER_TT)
                iir_coef_copy(&(anc_limiter_tt_iir_coefs1_l[0]),&tt_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_tt_iir_coefs1_l[1]),&tt_limiter_rls_l_old);
#endif
                codec->REG_26C = SET_BITFIELD(codec->REG_26C, CODEC_CODEC_IIR1_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_24C |= CODEC_CODEC_IIR1_IIRB_ENABLE;
                iir1_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2A8,CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2A8, CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_24C &= ~CODEC_CODEC_IIR1_IIRA_ENABLE;

                if (tt_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_24C &= ~CODEC_CODEC_IIR1_BYPASS;
                } else {
                    codec->REG_24C |= CODEC_CODEC_IIR1_BYPASS;
                }

                codec->REG_24C = SET_BITFIELD(codec->REG_24C, CODEC_CODEC_IIR1_COUNT, tt_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_tt_iir_coefs0_l, &tt_filtes_l_old);
#if defined(ANC_LIMITER_TT)
                iir_coef_copy(&(anc_limiter_tt_iir_coefs0_l[0]),&tt_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_tt_iir_coefs0_l[1]),&tt_limiter_rls_l_old);
#endif
                codec->REG_268 = SET_BITFIELD(codec->REG_268, CODEC_CODEC_IIR1_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_24C |= CODEC_CODEC_IIR1_IIRA_ENABLE;
                iir1_coef_using = 0;
            }
            tt_ramp_coef_l = max_tt_gain_l;

            lock = int_lock();
            codec->REG_25C &= ~CODEC_CODEC_IIR1_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR1_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_tt_gain_l = (1<<GAIN_Q);
        }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            TRACE(1,"%s: ANC_TALKTHRU CH_R",__func__);
            iir_filter_para_copy(&tt_filtes_r_old, tt_filtes_r, IIR_TT_COUNTER);

            if (tt_filtes_r_old.iir_bypass_flag == 1) {
                max_tt_gain_r = tt_filtes_r_old.total_gain;
            } else {
                max_tt_gain_r = (1<<GAIN_Q);
            }

            if (iir3_coef_using == 0){
                trace_counter = 0;

                while (GET_BITFIELD(codec->REG_2BC,CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2BC, CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_254 &= ~CODEC_CODEC_IIR3_IIRB_ENABLE;

                if (tt_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_254 &= ~CODEC_CODEC_IIR3_BYPASS;
                } else {
                    codec->REG_254 |= CODEC_CODEC_IIR3_BYPASS;
                }

                codec->REG_254 = SET_BITFIELD(codec->REG_254, CODEC_CODEC_IIR3_COUNT, tt_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_tt_iir_coefs1_r, &tt_filtes_r_old);
#if defined(ANC_LIMITER_TT)
                iir_coef_copy(&(anc_limiter_tt_iir_coefs1_r[0]),&tt_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_tt_iir_coefs1_r[1]),&tt_limiter_rls_r_old);
#endif
                codec->REG_27C = SET_BITFIELD(codec->REG_27C, CODEC_CODEC_IIR3_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_254 |= CODEC_CODEC_IIR3_IIRB_ENABLE;
                iir3_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2B8,CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {

                        TRACE(1,"%s: CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2B8, CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_254 &= ~CODEC_CODEC_IIR3_IIRA_ENABLE;

                if (tt_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_254 &= ~CODEC_CODEC_IIR3_BYPASS;
                } else {
                    codec->REG_254 |= CODEC_CODEC_IIR3_BYPASS;
                }

                codec->REG_254 = SET_BITFIELD(codec->REG_254, CODEC_CODEC_IIR3_COUNT, tt_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_tt_iir_coefs0_r,&tt_filtes_r_old);
#if defined(ANC_LIMITER_TT)
                iir_coef_copy(&(anc_limiter_tt_iir_coefs0_r[0]),&tt_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_tt_iir_coefs0_r[1]),&tt_limiter_rls_r_old);
#endif
                codec->REG_278 = SET_BITFIELD(codec->REG_278, CODEC_CODEC_IIR3_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_254 |= CODEC_CODEC_IIR3_IIRA_ENABLE;
                iir3_coef_using = 0;
            }
            tt_ramp_coef_r = max_tt_gain_r;

            lock = int_lock();
            codec->REG_25C &= ~CODEC_CODEC_IIR3_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR3_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_tt_gain_r = (1<<GAIN_Q);
        }
#endif
        hwtimer_stop(anc_tt_set_gain_timer);
        hwtimer_start(anc_tt_set_gain_timer, anc_switching_gain_delay_tt);

        return err;
    }
#endif

    /***************************ANC_FEEDBACK**********************/
    if (anc_type & ANC_FEEDBACK)
    {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            TRACE(1,"%s: ANC_FEEDBACK CH_L",__func__);
            iir_filter_para_copy(&fb_filtes_l_old, fb_filtes_l, IIR_FB_COUNTER);

            if (fb_filtes_l_old.iir_bypass_flag == 1) {
                max_fb_gain_l = fb_filtes_l_old.total_gain;
            } else {
                max_fb_gain_l = (1<<GAIN_Q);
            }

            if (iir4_coef_using == 0) {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2C4,CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2C4, CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_680 &= ~CODEC_CODEC_IIR4_IIRB_ENABLE;

                if (fb_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_680 &= ~CODEC_CODEC_IIR4_BYPASS;
                } else {
                    codec->REG_680 |= CODEC_CODEC_IIR4_BYPASS;
                }

                codec->REG_680 = SET_BITFIELD(codec->REG_680, CODEC_CODEC_IIR4_COUNT, fb_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_fb_iir_coefs1_l, &fb_filtes_l_old);
#if defined(ANC_LIMITER_FB)
                iir_coef_copy(&(anc_limiter_fb_iir_coefs1_l[0]),&fb_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_fb_iir_coefs1_l[1]),&fb_limiter_rls_l_old);
#endif
                codec->REG_284 = SET_BITFIELD(codec->REG_284, CODEC_CODEC_IIR4_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_680 |= CODEC_CODEC_IIR4_IIRB_ENABLE;
                iir4_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2C0,CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD){
                    if ((trace_counter % TRACE_COUNTER)==0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2C0, CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_680 &= ~CODEC_CODEC_IIR4_IIRA_ENABLE;

                if (fb_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_680 &= ~CODEC_CODEC_IIR4_BYPASS;
                } else {
                    codec->REG_680 |= CODEC_CODEC_IIR4_BYPASS;
                }

                codec->REG_680 = SET_BITFIELD(codec->REG_680, CODEC_CODEC_IIR4_COUNT, fb_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_fb_iir_coefs0_l, &fb_filtes_l_old);
#if defined(ANC_LIMITER_FB)
                iir_coef_copy(&(anc_limiter_fb_iir_coefs0_l[0]),&fb_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_fb_iir_coefs0_l[1]),&fb_limiter_rls_l_old);
#endif
                codec->REG_280 = SET_BITFIELD(codec->REG_280, CODEC_CODEC_IIR4_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_680 |= CODEC_CODEC_IIR4_IIRA_ENABLE;
                iir4_coef_using = 0;
            }

            fb_ramp_coef_l = max_fb_gain_l;

            lock = int_lock();
            codec->REG_25C &= ~CODEC_CODEC_IIR4_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR4_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_fb_gain_l = (1<<GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            TRACE(1,"%s: ANC_FEEDBACK CH_R",__func__);
            iir_filter_para_copy(&fb_filtes_r_old, fb_filtes_r, IIR_FB_COUNTER);

            if (fb_filtes_r_old.iir_bypass_flag==1) {
                max_fb_gain_r = fb_filtes_r_old.total_gain;
            } else {
                max_fb_gain_r = (1<<GAIN_Q);
            }

            if (iir6_coef_using == 0) {
                trace_counter=0;
                while (GET_BITFIELD(codec->REG_2D4,CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER)==0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2D4, CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_688 &= ~CODEC_CODEC_IIR6_IIRB_ENABLE;

                if (fb_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_688 &= ~CODEC_CODEC_IIR6_BYPASS;
                } else {
                    codec->REG_688 |= CODEC_CODEC_IIR6_BYPASS;
                }

                codec->REG_688 = SET_BITFIELD(codec->REG_688, CODEC_CODEC_IIR6_COUNT, fb_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_fb_iir_coefs1_r, &fb_filtes_r_old);
#if defined(ANC_LIMITER_FB)
                iir_coef_copy(&(anc_limiter_fb_iir_coefs1_r[0]),&fb_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_fb_iir_coefs1_r[1]),&fb_limiter_rls_r_old);
#endif
                codec->REG_294 = SET_BITFIELD(codec->REG_294, CODEC_CODEC_IIR6_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_688 |= CODEC_CODEC_IIR6_IIRB_ENABLE;
                iir6_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2D0,CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2D0, CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_688 &= ~CODEC_CODEC_IIR6_IIRA_ENABLE;

                if (fb_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_688 &= ~CODEC_CODEC_IIR6_BYPASS;
                } else {
                    codec->REG_688 |= CODEC_CODEC_IIR6_BYPASS;
                }

                codec->REG_688 = SET_BITFIELD(codec->REG_688, CODEC_CODEC_IIR6_COUNT, fb_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_fb_iir_coefs0_r, &fb_filtes_r_old);
#if defined(ANC_LIMITER_FB)
                iir_coef_copy(&(anc_limiter_fb_iir_coefs0_r[0]),&fb_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_fb_iir_coefs0_r[1]),&fb_limiter_rls_r_old);
#endif
                codec->REG_290 = SET_BITFIELD(codec->REG_290, CODEC_CODEC_IIR6_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_688 |= CODEC_CODEC_IIR6_IIRA_ENABLE;
                iir6_coef_using = 0;
            }

            fb_ramp_coef_r = max_fb_gain_r;

            lock = int_lock();
            codec->REG_25C &= ~CODEC_CODEC_IIR6_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR6_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_fb_gain_r = (1<<GAIN_Q);
        }
#endif
        hwtimer_stop(anc_fb_set_gain_timer);
        hwtimer_start(anc_fb_set_gain_timer, anc_switching_gain_delay_fb);

        return err;
    }

    if (anc_type & ANC_FEEDBACK1)
    {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            TRACE(1,"%s: ANC_FEEDBACK1 CH_L",__func__);
            iir_filter_para_copy(&fb1_filtes_l_old, fb1_filtes_l, IIR_FB1_COUNTER);

            if (fb1_filtes_l_old.iir_bypass_flag == 1) {
                max_fb1_gain_l = fb1_filtes_l_old.total_gain;
            } else {
                max_fb1_gain_l = (1<<GAIN_Q);
            }

            if (iir11_coef_using == 0) {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9B8,CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9B8, CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_92C &= ~CODEC_CODEC_IIR11_IIRB_ENABLE;

                if (fb1_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_92C &= ~CODEC_CODEC_IIR11_BYPASS;
                } else {
                    codec->REG_92C |= CODEC_CODEC_IIR11_BYPASS;
                }

                codec->REG_92C = SET_BITFIELD(codec->REG_92C, CODEC_CODEC_IIR11_COUNT, fb1_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_fb1_iir_coefs1_l, &fb1_filtes_l_old);
#if defined(ANC_LIMITER_FB1)
                iir_coef_copy(&(anc_limiter_fb1_iir_coefs1_l[0]),&fb1_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_fb1_iir_coefs1_l[1]),&fb1_limiter_rls_l_old);
#endif
                codec->REG_968 = SET_BITFIELD(codec->REG_968, CODEC_CODEC_IIR11_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_92C |= CODEC_CODEC_IIR11_IIRB_ENABLE;
                iir11_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9B4,CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD){
                    if ((trace_counter % TRACE_COUNTER)==0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9B4, CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_92C &= ~CODEC_CODEC_IIR11_IIRA_ENABLE;

                if (fb1_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_92C &= ~CODEC_CODEC_IIR11_BYPASS;
                } else {
                    codec->REG_92C |= CODEC_CODEC_IIR11_BYPASS;
                }

                codec->REG_92C = SET_BITFIELD(codec->REG_92C, CODEC_CODEC_IIR11_COUNT, fb1_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_fb1_iir_coefs0_l, &fb1_filtes_l_old);
#if defined(ANC_LIMITER_FB1)
                iir_coef_copy(&(anc_limiter_fb1_iir_coefs0_l[0]),&fb1_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_fb1_iir_coefs0_l[1]),&fb1_limiter_rls_l_old);
#endif
                codec->REG_964 = SET_BITFIELD(codec->REG_964, CODEC_CODEC_IIR11_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_92C |= CODEC_CODEC_IIR11_IIRA_ENABLE;
                iir11_coef_using = 0;
            }

            fb1_ramp_coef_l = max_fb1_gain_l;

            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR11_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR11_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_fb1_gain_l = (1<<GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            TRACE(1,"%s: ANC_FEEDBACK1 CH_R",__func__);
            iir_filter_para_copy(&fb1_filtes_r_old, fb1_filtes_r, IIR_FB1_COUNTER);

            if (fb1_filtes_r_old.iir_bypass_flag==1) {
                max_fb1_gain_r = fb1_filtes_r_old.total_gain;
            } else {
                max_fb1_gain_r = (1<<GAIN_Q);
            }

            if (iir15_coef_using == 0) {
                trace_counter=0;
                while (GET_BITFIELD(codec->REG_9D8,CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER)==0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9D8, CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_93C &= ~CODEC_CODEC_IIR15_IIRB_ENABLE;

                if (fb1_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_93C &= ~CODEC_CODEC_IIR15_BYPASS;
                } else {
                    codec->REG_93C |= CODEC_CODEC_IIR15_BYPASS;
                }

                codec->REG_93C = SET_BITFIELD(codec->REG_93C, CODEC_CODEC_IIR15_COUNT, fb1_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_fb1_iir_coefs1_r, &fb1_filtes_r_old);
#if defined(ANC_LIMITER_FB1)
                iir_coef_copy(&(anc_limiter_fb1_iir_coefs1_r[0]),&fb1_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_fb1_iir_coefs1_r[1]),&fb1_limiter_rls_r_old);
#endif
                codec->REG_988 = SET_BITFIELD(codec->REG_988, CODEC_CODEC_IIR15_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_93C |= CODEC_CODEC_IIR15_IIRB_ENABLE;
                iir15_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9D4,CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9D4, CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_93C &= ~CODEC_CODEC_IIR15_IIRA_ENABLE;

                if (fb1_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_93C &= ~CODEC_CODEC_IIR15_BYPASS;
                } else {
                    codec->REG_93C |= CODEC_CODEC_IIR15_BYPASS;
                }

                codec->REG_93C = SET_BITFIELD(codec->REG_93C, CODEC_CODEC_IIR15_COUNT, fb1_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_fb1_iir_coefs0_r, &fb1_filtes_r_old);
#if defined(ANC_LIMITER_FB1)
                iir_coef_copy(&(anc_limiter_fb1_iir_coefs0_r[0]),&fb1_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_fb1_iir_coefs0_r[1]),&fb1_limiter_rls_r_old);
#endif
                codec->REG_984 = SET_BITFIELD(codec->REG_984, CODEC_CODEC_IIR15_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_93C |= CODEC_CODEC_IIR15_IIRA_ENABLE;
                iir15_coef_using = 0;
            }

            fb1_ramp_coef_r = max_fb1_gain_r;

            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR15_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR15_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_fb1_gain_r = (1<<GAIN_Q);
        }
#endif
        hwtimer_stop(anc_fb1_set_gain_timer);
        hwtimer_start(anc_fb1_set_gain_timer, anc_switching_gain_delay_fb1);

        return err;
    }


    /***************************ANC_MUSICCANCLE**********************/
#if defined(AUDIO_ANC_FB_MC_HW)
    //music cancel ANC settings
    if (anc_type & ANC_MUSICCANCLE)
    {

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0)
        {
            TRACE(1,"%s: ANC_MUSICCANCLE CH_L",__func__);
            iir_filter_para_copy(&mc_filtes_l_old, mc_filtes_l, IIR_MC_COUNTER);

            if (mc_filtes_l_old.iir_bypass_flag == 1) {
                max_mc_gain_l = mc_filtes_l_old.total_gain;
            } else {
                max_mc_gain_l = (1<<GAIN_Q);
            }

            if (iir5_coef_using == 0) {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2CC,CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2CC, CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_684 &= ~CODEC_CODEC_IIR5_IIRB_ENABLE;

                if (mc_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_684 &= ~CODEC_CODEC_IIR5_BYPASS;
                } else {
                    codec->REG_684 |= CODEC_CODEC_IIR5_BYPASS;
                }

                codec->REG_684 = SET_BITFIELD(codec->REG_684, CODEC_CODEC_IIR5_COUNT, mc_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_mc_iir_coefs1_l, &mc_filtes_l_old);
#if defined(ANC_LIMITER_MC)
                iir_coef_copy(&(anc_limiter_mc_iir_coefs1_l[0]),&mc_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_mc_iir_coefs1_l[1]),&mc_limiter_rls_l_old);
#endif
                codec->REG_28C = SET_BITFIELD(codec->REG_28C, CODEC_CODEC_IIR5_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_684 |= CODEC_CODEC_IIR5_IIRB_ENABLE;
                iir5_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2C8,CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if (trace_counter % TRACE_COUNTER==0) {

                        TRACE(1,"%s: CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC:/%d",__func__,
                                GET_BITFIELD(codec->REG_2C8, CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_684 &= ~CODEC_CODEC_IIR5_IIRA_ENABLE;

                if (mc_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_684 &= ~CODEC_CODEC_IIR5_BYPASS;
                } else {
                    codec->REG_684 |= CODEC_CODEC_IIR5_BYPASS;
                }

                codec->REG_684 = SET_BITFIELD(codec->REG_684, CODEC_CODEC_IIR5_COUNT, mc_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_mc_iir_coefs0_l, &mc_filtes_l_old);
#if defined(ANC_LIMITER_MC)
                iir_coef_copy(&(anc_limiter_mc_iir_coefs0_l[0]),&mc_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_mc_iir_coefs0_l[1]),&mc_limiter_rls_l_old);
#endif
                codec->REG_288 = SET_BITFIELD(codec->REG_288, CODEC_CODEC_IIR5_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_684 |= CODEC_CODEC_IIR5_IIRA_ENABLE;
                iir5_coef_using = 0;
            }
            mc_ramp_coef_l = max_mc_gain_l;

            lock = int_lock();
            codec->REG_25C &= ~CODEC_CODEC_IIR5_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR5_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_mc_gain_l = (1<<GAIN_Q);
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)
        {
            TRACE(1,"%s: ANC_MUSICCANCLE CH_R",__func__);
            iir_filter_para_copy(&mc_filtes_r_old, mc_filtes_r, IIR_MC_COUNTER);

            if (mc_filtes_r_old.iir_bypass_flag == 1) {
                max_mc_gain_r = mc_filtes_r_old.total_gain;
            }
            else
            {
                max_mc_gain_r=(1<<GAIN_Q);
            }

            if(iir7_coef_using==0)
            {
                trace_counter=0;
                while(GET_BITFIELD(codec->REG_2DC,CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC)>ANC_GAIN_RAMP_THRESHLD)
                {
                    if((trace_counter % TRACE_COUNTER) == 0)
                    {
                        TRACE(1,"%s: CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_2DC,CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_68C &= ~CODEC_CODEC_IIR7_IIRB_ENABLE;

                if (mc_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_68C &= ~CODEC_CODEC_IIR7_BYPASS;
                } else {
                    codec->REG_68C |= CODEC_CODEC_IIR7_BYPASS;
                }

                codec->REG_68C = SET_BITFIELD(codec->REG_68C, CODEC_CODEC_IIR7_COUNT, mc_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_mc_iir_coefs1_r,&mc_filtes_r_old);
#if defined(ANC_LIMITER_MC)
                iir_coef_copy(&(anc_limiter_mc_iir_coefs1_r[0]),&mc_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_mc_iir_coefs1_r[1]),&mc_limiter_rls_r_old);
#endif
                codec->REG_29C = SET_BITFIELD(codec->REG_29C, CODEC_CODEC_IIR7_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_68C |= CODEC_CODEC_IIR7_IIRB_ENABLE;
                iir7_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_2D8,CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD){
                    if ((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC:/%d",__func__,
                                GET_BITFIELD(codec->REG_2D8,CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_68C &= ~CODEC_CODEC_IIR7_IIRA_ENABLE;

                if (mc_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_68C &= ~CODEC_CODEC_IIR7_BYPASS;
                } else {
                    codec->REG_68C |= CODEC_CODEC_IIR7_BYPASS;
                }

                codec->REG_68C = SET_BITFIELD(codec->REG_68C, CODEC_CODEC_IIR7_COUNT, mc_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_mc_iir_coefs0_r, &mc_filtes_r_old);
#if defined(ANC_LIMITER_MC)
                iir_coef_copy(&(anc_limiter_mc_iir_coefs0_r[0]),&mc_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_mc_iir_coefs0_r[1]),&mc_limiter_rls_r_old);
#endif
                codec->REG_298 = SET_BITFIELD(codec->REG_298, CODEC_CODEC_IIR7_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_68C |= CODEC_CODEC_IIR7_IIRA_ENABLE;
                iir7_coef_using = 0;
            }
            mc_ramp_coef_r = max_mc_gain_r;

            lock = int_lock();
            codec->REG_25C &= ~CODEC_CODEC_IIR7_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR7_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_mc_gain_r = (1<<GAIN_Q);
        }
#endif

        hwtimer_stop(anc_mc_set_gain_timer);
        hwtimer_start(anc_mc_set_gain_timer, anc_switching_gain_delay_mc);

        return err;
    }
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    //music cancel ANC settings
    if (anc_type & ANC_MUSICCANCLE1)
    {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0)
        {
            TRACE(1,"%s: ANC_MUSICCANCLE1 CH_L",__func__);
            iir_filter_para_copy(&mc1_filtes_l_old, mc1_filtes_l, IIR_MC1_COUNTER);

            if (mc1_filtes_l_old.iir_bypass_flag == 1) {
                max_mc1_gain_l = mc1_filtes_l_old.total_gain;
            } else {
                max_mc1_gain_l = (1<<GAIN_Q);
            }

            if (iir16_coef_using == 0) {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9E0,CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if ((trace_counter % TRACE_COUNTER) == 0) {
                        TRACE(1,"%s: CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9E0, CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_940 &= ~CODEC_CODEC_IIR16_IIRB_ENABLE;

                if (mc1_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_940 &= ~CODEC_CODEC_IIR16_BYPASS;
                } else {
                    codec->REG_940 |= CODEC_CODEC_IIR16_BYPASS;
                }

                codec->REG_940 = SET_BITFIELD(codec->REG_940, CODEC_CODEC_IIR16_COUNT, mc1_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_mc1_iir_coefs1_l, &mc1_filtes_l_old);
#if defined(ANC_LIMITER_MC1)
                iir_coef_copy(&(anc_limiter_mc1_iir_coefs1_l[0]),&mc1_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_mc1_iir_coefs1_l[1]),&mc1_limiter_rls_l_old);
#endif
                codec->REG_990 = SET_BITFIELD(codec->REG_990, CODEC_CODEC_IIR16_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_940 |= CODEC_CODEC_IIR16_IIRB_ENABLE;
                iir16_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9DC,CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD) {
                    if (trace_counter % TRACE_COUNTER==0) {

                        TRACE(1,"%s: CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC:/%d",__func__,
                                GET_BITFIELD(codec->REG_9DC, CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_940 &= ~CODEC_CODEC_IIR16_IIRA_ENABLE;

                if (mc1_filtes_l_old.iir_bypass_flag == 0) {
                    codec->REG_940 &= ~CODEC_CODEC_IIR16_BYPASS;
                } else {
                    codec->REG_940 |= CODEC_CODEC_IIR16_BYPASS;
                }

                codec->REG_940 = SET_BITFIELD(codec->REG_940, CODEC_CODEC_IIR16_COUNT, mc1_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_mc1_iir_coefs0_l, &mc1_filtes_l_old);
#if defined(ANC_LIMITER_MC1)
                iir_coef_copy(&(anc_limiter_mc1_iir_coefs0_l[0]),&mc1_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_mc1_iir_coefs0_l[1]),&mc1_limiter_rls_l_old);
#endif
                codec->REG_98C = SET_BITFIELD(codec->REG_98C, CODEC_CODEC_IIR16_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_940 |= CODEC_CODEC_IIR16_IIRA_ENABLE;
                iir16_coef_using = 0;
            }
            mc1_ramp_coef_l = max_mc1_gain_l;

            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR16_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR16_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_mc1_gain_l = (1<<GAIN_Q);
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)
        {
            TRACE(1,"%s: ANC_MUSICCANCLE1 CH_R",__func__);
            iir_filter_para_copy(&mc1_filtes_r_old, mc1_filtes_r, IIR_MC1_COUNTER);

            if (mc1_filtes_r_old.iir_bypass_flag == 1) {
                max_mc1_gain_r = mc1_filtes_r_old.total_gain;
            }
            else
            {
                max_mc1_gain_r=(1<<GAIN_Q);
            }

            if(iir17_coef_using==0)
            {
                trace_counter=0;
                while(GET_BITFIELD(codec->REG_9E8,CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC)>ANC_GAIN_RAMP_THRESHLD)
                {
                    if((trace_counter % TRACE_COUNTER) == 0)
                    {
                        TRACE(1,"%s: CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC:%d",__func__,
                                GET_BITFIELD(codec->REG_9E8,CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_944 &= ~CODEC_CODEC_IIR17_IIRB_ENABLE;

                if (mc1_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_944 &= ~CODEC_CODEC_IIR17_BYPASS;
                } else {
                    codec->REG_944 |= CODEC_CODEC_IIR17_BYPASS;
                }

                codec->REG_944 = SET_BITFIELD(codec->REG_944, CODEC_CODEC_IIR17_COUNT, mc1_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_mc1_iir_coefs1_r,&mc1_filtes_r_old);
#if defined(ANC_LIMITER_MC1)
                iir_coef_copy(&(anc_limiter_mc1_iir_coefs1_r[0]),&mc1_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_mc1_iir_coefs1_r[1]),&mc1_limiter_rls_r_old);
#endif
                codec->REG_998 = SET_BITFIELD(codec->REG_998, CODEC_CODEC_IIR17_GAINB_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_944 |= CODEC_CODEC_IIR17_IIRB_ENABLE;
                iir17_coef_using = 1;
            } else {
                trace_counter = 0;
                while (GET_BITFIELD(codec->REG_9E4,CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC) > ANC_GAIN_RAMP_THRESHLD){
                    if ((trace_counter % TRACE_COUNTER) == 0){
                        TRACE(1,"%s: CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC:/%d",__func__,
                                GET_BITFIELD(codec->REG_9E4,CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC));
                    }
                    trace_counter++;
                };

                codec->REG_944 &= ~CODEC_CODEC_IIR17_IIRA_ENABLE;

                if (mc1_filtes_r_old.iir_bypass_flag == 0) {
                    codec->REG_944 &= ~CODEC_CODEC_IIR17_BYPASS;
                } else {
                    codec->REG_944 |= CODEC_CODEC_IIR17_BYPASS;
                }

                codec->REG_944 = SET_BITFIELD(codec->REG_944, CODEC_CODEC_IIR17_COUNT, mc1_filtes_r_old.iir_counter);

                iir_filter_coef_copy(anc_mc1_iir_coefs0_r, &mc1_filtes_r_old);
#if defined(ANC_LIMITER_MC1)
                iir_coef_copy(&(anc_limiter_mc1_iir_coefs0_r[0]),&mc1_limiter_att_r_old);
                iir_coef_copy(&(anc_limiter_mc1_iir_coefs0_r[1]),&mc1_limiter_rls_r_old);
#endif
                codec->REG_994 = SET_BITFIELD(codec->REG_994, CODEC_CODEC_IIR17_GAINA_EXT, ANC_GAIN_RAMP_GAIN_PRE);
                codec->REG_944 |= CODEC_CODEC_IIR17_IIRA_ENABLE;
                iir17_coef_using = 0;
            }
            mc1_ramp_coef_r = max_mc1_gain_r;

            lock = int_lock();
            codec->REG_948 &= ~CODEC_CODEC_IIR17_GAIN_EXT_UPDATE;
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR17_GAIN_EXT_UPDATE;
            int_unlock(lock);

            max_mc1_gain_r = (1<<GAIN_Q);
        }
#endif

        hwtimer_stop(anc_mc1_set_gain_timer);
        hwtimer_start(anc_mc1_set_gain_timer, anc_switching_gain_delay_mc1);

        return err;
    }
#endif

    return err;
}

int32_t anc_set_calib_gain(enum ANC_TYPE_T type, int32_t gain_l, int32_t gain_r)
{
    TRACE(0, "[%s] type: %d, gain_l: %d, gain_r: %d", __func__, type, gain_l, gain_r);
    // +/-6 dB
    if ((gain_l < 512 / 2) || (gain_l > 512 * 2)) {
        gain_l = 512;
        TRACE(0, "[%s] WARNING: Invalid gain_l: %d. Use default value", __func__, gain_l);
    }

    if ((gain_r < 512 / 2) || (gain_r > 512 * 2)) {
        gain_r = 512;
        TRACE(0, "[%s] WARNING: Invalid gain_r: %d. Use default value", __func__, gain_r);
    }

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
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
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
        if (type == ANC_TALKTHRU) {
            g_calib_tt_gain_r = gain_r;
            return 0;
        }
    }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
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
#endif

    return 0;
}

static bool ff_ch0_switch_coef_with_fade = true;
static bool ff_ch1_switch_coef_with_fade = true;
static bool ff1_ch0_switch_coef_with_fade = true;
static bool ff1_ch1_switch_coef_with_fade = true;
static bool ff2_ch0_switch_coef_with_fade = true;
static bool ff2_ch1_switch_coef_with_fade = true;
static bool ff3_ch0_switch_coef_with_fade = true;
static bool ff3_ch1_switch_coef_with_fade = true;
static bool tt_ch0_switch_coef_with_fade = true;
static bool tt_ch1_switch_coef_with_fade = true;
static bool fb_ch0_switch_coef_with_fade = true;
static bool fb_ch1_switch_coef_with_fade = true;

int32_t anc_enable_iir_fade(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map, bool en)
{
    TRACE(0, "%s: type(0x%x), map(0x%x), en(%d)...", __func__, type, map, en);

    uint32_t *ctrl_reg = 0;
    uint32_t id = ANC_IIR_ID_NUM;

    switch (type)
    {
        case ANC_FEEDFORWARD:
            if (map == AUD_CHANNEL_MAP_CH0) {
                id = ANC_IIR_ID_0;
                ff_ch0_switch_coef_with_fade = en;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                id = ANC_IIR_ID_2;
                ff_ch1_switch_coef_with_fade = en;
            }
            break;
        case ANC_FEEDFORWARD1:
            if (map == AUD_CHANNEL_MAP_CH0) {
                id = ANC_IIR_ID_8;
                ff1_ch0_switch_coef_with_fade = en;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                id = ANC_IIR_ID_12;
                ff1_ch1_switch_coef_with_fade = en;
            }
            break;
        case ANC_FEEDFORWARD2:
            if (map == AUD_CHANNEL_MAP_CH0) {
                id = ANC_IIR_ID_9;
                ff2_ch0_switch_coef_with_fade = en;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                id = ANC_IIR_ID_13;
                ff2_ch1_switch_coef_with_fade = en;
            }
            break;
        case ANC_FEEDFORWARD3:
            if (map == AUD_CHANNEL_MAP_CH0) {
                id = ANC_IIR_ID_10;
                ff3_ch0_switch_coef_with_fade = en;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                id = ANC_IIR_ID_14;
                ff3_ch1_switch_coef_with_fade = en;
            }
            break;
        case ANC_TALKTHRU:
            if (map == AUD_CHANNEL_MAP_CH0) {
                id = ANC_IIR_ID_1;
                tt_ch0_switch_coef_with_fade = en;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                id = ANC_IIR_ID_3;
                tt_ch1_switch_coef_with_fade = en;
            }
            break;
        case ANC_FEEDBACK:
            if (map == AUD_CHANNEL_MAP_CH0) {
                id = ANC_IIR_ID_4;
                fb_ch0_switch_coef_with_fade = en;
            } else if (map == AUD_CHANNEL_MAP_CH1) {
                id = ANC_IIR_ID_6;
                fb_ch1_switch_coef_with_fade = en;
            }
            break;

        default:
            TRACE(0, "[%s] The path is not supported!!!", __func__);
            break;
    }

    if (id < ANC_IIR_ID_4) {
        ctrl_reg = (uint32_t *)(&codec->REG_248 + id);
    } else if (id < ANC_IIR_ID_8){
        ctrl_reg = (uint32_t *)(&codec->REG_680 + id - ANC_IIR_ID_4);
    } else {
        ctrl_reg = (uint32_t *)(&codec->REG_920 + id - ANC_IIR_ID_8);
    }

    if (en) {
        *ctrl_reg |= CODEC_CODEC_IIR0_AUTO_STOP;
        *ctrl_reg |= CODEC_CODEC_IIR0_IIRB_ENABLE;
    } else {
        //Disable IIRB and auto stop function.
        *ctrl_reg &= ~CODEC_CODEC_IIR0_AUTO_STOP;
        *ctrl_reg &= ~CODEC_CODEC_IIR0_IIRB_ENABLE;
    }

    return 0;
}

bool anc_iir_fade_mode_is_ready_to_switch(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map)
{
    TRACE(0, "%s: anc_type(0x%x), map(0x%x)...", __func__, type, map);
    bool flag = false;

    switch (type)
    {
        case ANC_FEEDFORWARD:
            if (map == AUD_CHANNEL_MAP_CH0) {
                if (iir0_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
            } else if (map == AUD_CHANNEL_MAP_CH1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
                if (iir2_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
#endif
            }
            break;
        case ANC_FEEDFORWARD1:
            if (map == AUD_CHANNEL_MAP_CH0) {
                if (iir8_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
            } else if (map == AUD_CHANNEL_MAP_CH1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
                if (iir12_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
#endif
            }
            break;
        case ANC_FEEDFORWARD2:
            if (map == AUD_CHANNEL_MAP_CH0) {
                if (iir9_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
            } else if (map == AUD_CHANNEL_MAP_CH1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
                if (iir13_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
#endif
            }
            break;
        case ANC_FEEDFORWARD3:
            if (map == AUD_CHANNEL_MAP_CH0) {
                if (iir10_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
            } else if (map == AUD_CHANNEL_MAP_CH1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
                if (iir14_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
#endif
            }
            break;
#if defined(AUDIO_ANC_TT_HW)
        case ANC_TALKTHRU:
            if (map == AUD_CHANNEL_MAP_CH0) {
                if (iir1_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
            } else if (map == AUD_CHANNEL_MAP_CH1) {
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
                if (iir3_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
#endif
            }
            break;
#endif
        case ANC_FEEDBACK:
            if (map == AUD_CHANNEL_MAP_CH0) {
                if (iir4_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
            } else if (map == AUD_CHANNEL_MAP_CH1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
                if (iir6_coef_using) {
                    flag = false;
                } else {
                    flag = true;
                }
#endif
            }
            break;

        default:
            TRACE(0, "[%s] The path is not supported!!!", __func__);
            break;
    }

    return flag;
}

int32_t anc_set_iir_cfg_without_fade(enum ANC_TYPE_T anc_type, const struct_anc_cfg *cfg)
{
    int32_t POSSIBLY_UNUSED threhold = 0;
    int32_t timer_cnt = 0;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    const aud_item *ff_filtes_l;
#if defined(AUDIO_ANC_TT_HW)
    const aud_item *tt_filtes_l;
#endif
#endif

    if ((anc_type & ANC_FEEDFORWARD && ff_open_flag == 0)
#if defined(AUDIO_ANC_TT_HW)
      ||(anc_type & ANC_TALKTHRU && tt_open_flag == 0)
#endif
    ) {
        TRACE(1, "%s: anc_type=%d not opened", __func__, anc_type);
        return ANC_OTHER_ERR;
    }

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    ff_filtes_l = &(cfg->anc_cfg_ff_l);
#if defined(AUDIO_ANC_TT_HW)
    tt_filtes_l = &(cfg->anc_cfg_tt_l);
#endif
#endif

    if (anc_type & ANC_FEEDFORWARD) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            // TRACE(1, "%s: ANC_FEEDFORWARD CH_L...", __func__);
            iir_filter_para_copy(&ff_filtes_l_old, ff_filtes_l, IIR_FF_COUNTER);

            if (iir0_coef_using == 0) {
                codec->REG_248 &= ~CODEC_CODEC_IIR0_IIRB_ENABLE;
                codec->REG_248 = SET_BITFIELD(codec->REG_248, CODEC_CODEC_IIR0_COUNT, ff_filtes_l_old.iir_counter);
                iir_filter_coef_copy(anc_ff_iir_coefs1_l, &ff_filtes_l_old);

#if defined(ANC_LIMITER_FF)
                iir_coef_copy(&(anc_limiter_ff_iir_coefs1_l[0]),&ff_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff_iir_coefs1_l[1]),&ff_limiter_rls_l_old);
#endif
                codec->REG_248 |= CODEC_CODEC_IIR0_COEF_SWAP;
                timer_cnt = 0;

                while ((codec->REG_248 & CODEC_CODEC_IIR0_COEF_SWAP_STATUS_SYNC_1) == 0) {
                    hal_sys_timer_delay_us(10);
                    ++timer_cnt;
                    if (timer_cnt > 50000) {
                        ASSERT(0, "[%s] timeout!!!", __func__);
                    }
                }
                iir0_coef_using = 1;
            } else {
                codec->REG_248 &= ~CODEC_CODEC_IIR0_IIRA_ENABLE;
                codec->REG_248 = SET_BITFIELD(codec->REG_248, CODEC_CODEC_IIR0_COUNT, ff_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_ff_iir_coefs0_l, &ff_filtes_l_old);
#if defined(ANC_LIMITER_FF)
                iir_coef_copy(&(anc_limiter_ff_iir_coefs0_l[0]),&ff_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_ff_iir_coefs0_l[1]),&ff_limiter_rls_l_old);
#endif
                codec->REG_248 &= ~CODEC_CODEC_IIR0_COEF_SWAP;

                timer_cnt = 0;
                while ((codec->REG_248 & CODEC_CODEC_IIR0_COEF_SWAP_STATUS_SYNC_1) != 0) {
                    hal_sys_timer_delay_us(10);
                    ++timer_cnt;
                    if (timer_cnt > 50000) {
                        ASSERT(0, "[%s] timeout!!!", __func__);
                    }
                }
                codec->REG_248 |= CODEC_CODEC_IIR0_IIRA_ENABLE;
                iir0_coef_using = 0;
            }
        }
#endif
    }

    /***************************ANC_TALKTHRU**********************/
#if defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            // TRACE(1, "%s: ANC_TALKTHRU CH_L...", __func__);
            iir_filter_para_copy(&tt_filtes_l_old, tt_filtes_l, IIR_TT_COUNTER);

            if (iir1_coef_using == 0) {
                codec->REG_24C &= ~CODEC_CODEC_IIR1_IIRB_ENABLE;

                codec->REG_24C = SET_BITFIELD(codec->REG_24C, CODEC_CODEC_IIR1_COUNT, tt_filtes_l_old.iir_counter);
                iir_filter_coef_copy(anc_tt_iir_coefs1_l, &tt_filtes_l_old);

#if defined(ANC_LIMITER_TT)
                iir_coef_copy(&(anc_limiter_tt_iir_coefs1_l[0]),&tt_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_tt_iir_coefs1_l[1]),&tt_limiter_rls_l_old);
#endif
                codec->REG_24C |= CODEC_CODEC_IIR1_COEF_SWAP;
                timer_cnt = 0;

                while ((codec->REG_24C & CODEC_CODEC_IIR1_COEF_SWAP_STATUS_SYNC_1) == 0) {
                    hal_sys_timer_delay_us(10);
                    ++timer_cnt;
                    if (timer_cnt > 50000) {
                        ASSERT(0, "[%s] timeout!!!", __func__);
                    }
                }
                iir1_coef_using = 1;
            } else {
                codec->REG_24C &= ~CODEC_CODEC_IIR1_IIRA_ENABLE;
                codec->REG_24C = SET_BITFIELD(codec->REG_24C, CODEC_CODEC_IIR1_COUNT, tt_filtes_l_old.iir_counter);

                iir_filter_coef_copy(anc_tt_iir_coefs0_l, &tt_filtes_l_old);
#if defined(ANC_LIMITER_TT)
                iir_coef_copy(&(anc_limiter_tt_iir_coefs0_l[0]),&tt_limiter_att_l_old);
                iir_coef_copy(&(anc_limiter_tt_iir_coefs0_l[1]),&tt_limiter_rls_l_old);
#endif

                codec->REG_24C &= ~CODEC_CODEC_IIR1_COEF_SWAP;

                timer_cnt = 0;
                while ((codec->REG_24C & CODEC_CODEC_IIR1_COEF_SWAP_STATUS_SYNC_1) != 0) {
                    hal_sys_timer_delay_us(10);
                    ++timer_cnt;
                    if (timer_cnt > 50000) {
                        ASSERT(0, "[%s] timeout!!!", __func__);
                    }
                }
                codec->REG_24C |= CODEC_CODEC_IIR1_IIRA_ENABLE;
                iir1_coef_using = 0;
            }
        }
#endif
    }
#endif

    return 0;
}

int anc_set_cfg(const struct_anc_cfg * cfg, enum ANC_TYPE_T anc_type,ANC_GAIN_TIME anc_gain_delay)
{
    uint32_t lock;

    TRACE(1,"%s:0x%x", __func__,anc_type);

    if (cfg == NULL){
        TRACE(1,"%s: cfg is null", __func__);
        return ANC_OTHER_ERR;
    }

    if ((anc_type&ANC_FEEDFORWARD && ff_open_flag==0)
    || ((anc_type&ANC_FEEDFORWARD1) && (ff1_open_flag == 0))
    || ((anc_type&ANC_FEEDFORWARD2) && (ff2_open_flag == 0))
    || ((anc_type&ANC_FEEDFORWARD3) && (ff3_open_flag == 0))
    || ((anc_type&ANC_FEEDBACK) && (fb_open_flag == 0))
    || ((anc_type&ANC_FEEDBACK1) && (fb1_open_flag == 0))
    || (anc_type&ANC_FEEDBACK && fb_open_flag==0)
#if defined(AUDIO_ANC_TT_HW)
    ||  (anc_type&ANC_TALKTHRU && tt_open_flag==0)
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
    || (anc_type&ANC_MUSICCANCLE && mc_open_flag==0)
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
    || (anc_type&ANC_MUSICCANCLE1 && mc1_open_flag==0)
#endif
    ) {
        TRACE(1,"%s: anc_type=%d not opened", __func__, anc_type);
        return ANC_OTHER_ERR;
    }

    lock = int_lock();

    bool ff_using_flag = anc_ff_using_flag;
    bool ff1_using_flag = anc_ff1_using_flag;
    bool ff2_using_flag = anc_ff2_using_flag;
    bool ff3_using_flag = anc_ff3_using_flag;
#if defined(AUDIO_ANC_TT_HW)
    bool tt_using_flag = anc_tt_using_flag;
#endif
    bool fb_using_flag = anc_fb_using_flag;
    bool fb1_using_flag = anc_fb1_using_flag;
#if defined(AUDIO_ANC_FB_MC_HW)
    bool mc_using_flag = anc_mc_using_flag;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
    bool mc1_using_flag = anc_mc1_using_flag;
#endif

    if (anc_type & ANC_FEEDFORWARD){
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0){
            anc_cfg_coef_new.anc_cfg_ff_l = cfg->anc_cfg_ff_l;
        }
        if (g_calib_ff_gain_l != CALIB_GAIN_INVALID){
            anc_cfg_coef_new.anc_cfg_ff_l.total_gain = g_calib_ff_gain_l;
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef_new.anc_cfg_ff_r=cfg->anc_cfg_ff_r;
        }
        if (g_calib_ff_gain_r != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_ff_r.total_gain = g_calib_ff_gain_r;
        }
#endif
        if (anc_ff_using_flag == 0) {
            anc_ff_using_flag = 1;
            anc_ff_reserve_flag = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                anc_cfg_coef.anc_cfg_ff_l = anc_cfg_coef_new.anc_cfg_ff_l;
            }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
                anc_cfg_coef.anc_cfg_ff_r=anc_cfg_coef_new.anc_cfg_ff_r;
            }
#endif
        } else {
            anc_ff_reserve_flag = 1;
        }
    }

    if (anc_type & ANC_FEEDFORWARD1){
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0){
            anc_cfg_coef_new.anc_cfg_ff1_l = cfg->anc_cfg_ff1_l;
        }
        if (g_calib_ff1_gain_l != CALIB_GAIN_INVALID){
            anc_cfg_coef_new.anc_cfg_ff1_l.total_gain = g_calib_ff1_gain_l;
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef_new.anc_cfg_ff1_r=cfg->anc_cfg_ff1_r;
        }
        if (g_calib_ff1_gain_r != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_ff1_r.total_gain = g_calib_ff1_gain_r;
        }
#endif
        if (anc_ff1_using_flag == 0) {
            anc_ff1_using_flag = 1;
            anc_ff1_reserve_flag = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                anc_cfg_coef.anc_cfg_ff1_l = anc_cfg_coef_new.anc_cfg_ff1_l;
            }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
                anc_cfg_coef.anc_cfg_ff1_r=anc_cfg_coef_new.anc_cfg_ff1_r;
            }
#endif
        } else {
            anc_ff1_reserve_flag = 1;
        }
    }

    if (anc_type & ANC_FEEDFORWARD2){
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0){
            anc_cfg_coef_new.anc_cfg_ff2_l = cfg->anc_cfg_ff2_l;
        }
        if (g_calib_ff2_gain_l != CALIB_GAIN_INVALID){
            anc_cfg_coef_new.anc_cfg_ff2_l.total_gain = g_calib_ff2_gain_l;
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef_new.anc_cfg_ff2_r=cfg->anc_cfg_ff2_r;
        }
        if (g_calib_ff2_gain_r != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_ff2_r.total_gain = g_calib_ff2_gain_r;
        }
#endif
        if (anc_ff2_using_flag == 0) {
            anc_ff2_using_flag = 1;
            anc_ff2_reserve_flag = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                anc_cfg_coef.anc_cfg_ff2_l = anc_cfg_coef_new.anc_cfg_ff2_l;
            }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
                anc_cfg_coef.anc_cfg_ff2_r=anc_cfg_coef_new.anc_cfg_ff2_r;
            }
#endif
        } else {
            anc_ff2_reserve_flag = 1;
        }
    }

    if (anc_type & ANC_FEEDFORWARD3){
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0){
            anc_cfg_coef_new.anc_cfg_ff3_l = cfg->anc_cfg_ff3_l;
        }
        if (g_calib_ff3_gain_l != CALIB_GAIN_INVALID){
            anc_cfg_coef_new.anc_cfg_ff3_l.total_gain = g_calib_ff3_gain_l;
        }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef_new.anc_cfg_ff3_r=cfg->anc_cfg_ff3_r;
        }
        if (g_calib_ff3_gain_r != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_ff3_r.total_gain = g_calib_ff3_gain_r;
        }
#endif
        if (anc_ff3_using_flag == 0) {
            anc_ff3_using_flag = 1;
            anc_ff3_reserve_flag = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                anc_cfg_coef.anc_cfg_ff3_l = anc_cfg_coef_new.anc_cfg_ff3_l;
            }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
                anc_cfg_coef.anc_cfg_ff3_r=anc_cfg_coef_new.anc_cfg_ff3_r;
            }
#endif
        } else {
            anc_ff3_reserve_flag = 1;
        }
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef_new.anc_cfg_tt_l = cfg->anc_cfg_tt_l;
        }
        if (g_calib_tt_gain_l != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_tt_l.total_gain = g_calib_tt_gain_l;
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            anc_cfg_coef_new.anc_cfg_tt_r = cfg->anc_cfg_tt_r;
        }
        if (g_calib_tt_gain_r != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_tt_r.total_gain = g_calib_tt_gain_r;
        }
#endif
        if (anc_tt_using_flag == 0) {
            anc_tt_using_flag = 1;
            anc_tt_reserve_flag = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                anc_cfg_coef.anc_cfg_tt_l = anc_cfg_coef_new.anc_cfg_tt_l;
            }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
            if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
                anc_cfg_coef.anc_cfg_tt_r = anc_cfg_coef_new.anc_cfg_tt_r;
            }
#endif
        } else {
            anc_tt_reserve_flag = 1;
        }
    }
#endif

    if (anc_type & ANC_FEEDBACK) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef_new.anc_cfg_fb_l = cfg->anc_cfg_fb_l;
        }
        if (g_calib_fb_gain_l != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_fb_l.total_gain = g_calib_fb_gain_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef_new.anc_cfg_fb_r = cfg->anc_cfg_fb_r;
        }
        if (g_calib_fb_gain_r != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_fb_r.total_gain = g_calib_fb_gain_r;
        }
#endif
        if (anc_fb_using_flag ==0) {
            anc_fb_using_flag = 1;
            anc_fb_reserve_flag = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                anc_cfg_coef.anc_cfg_fb_l = anc_cfg_coef_new.anc_cfg_fb_l;
            }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
                anc_cfg_coef.anc_cfg_fb_r = anc_cfg_coef_new.anc_cfg_fb_r;
            }
#endif
        } else {
            anc_fb_reserve_flag = 1;
        }
    }

    if (anc_type & ANC_FEEDBACK1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef_new.anc_cfg_fb1_l = cfg->anc_cfg_fb1_l;
        }
        if (g_calib_fb1_gain_l != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_fb1_l.total_gain = g_calib_fb1_gain_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef_new.anc_cfg_fb1_r = cfg->anc_cfg_fb1_r;
        }
        if (g_calib_fb1_gain_r != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_fb1_r.total_gain = g_calib_fb1_gain_r;
        }
#endif
        if (anc_fb1_using_flag ==0) {
            anc_fb1_using_flag = 1;
            anc_fb1_reserve_flag = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                anc_cfg_coef.anc_cfg_fb1_l = anc_cfg_coef_new.anc_cfg_fb1_l;
            }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
                anc_cfg_coef.anc_cfg_fb1_r = anc_cfg_coef_new.anc_cfg_fb1_r;
            }
#endif
        } else {
            anc_fb1_reserve_flag = 1;
        }
    }

#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type & ANC_MUSICCANCLE){
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0){
            anc_cfg_coef_new.anc_cfg_mc_l = cfg->anc_cfg_mc_l;
        }
        if (g_calib_mc_gain_l != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_mc_l.total_gain = g_calib_mc_gain_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(anc_output_ch_map&AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef_new.anc_cfg_mc_r = cfg->anc_cfg_mc_r;
        }
        if (g_calib_mc_gain_r != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_mc_r.total_gain = g_calib_mc_gain_r;
        }
#endif
        if(anc_mc_using_flag == 0) {
            anc_mc_using_flag = 1;
            anc_mc_reserve_flag = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                anc_cfg_coef.anc_cfg_mc_l = anc_cfg_coef_new.anc_cfg_mc_l;
            }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
                anc_cfg_coef.anc_cfg_mc_r = anc_cfg_coef_new.anc_cfg_mc_r;
            }
#endif
        } else {
            anc_mc_reserve_flag = 1;
        }
    }
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_type & ANC_MUSICCANCLE1){
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0){
            anc_cfg_coef_new.anc_cfg_mc1_l = cfg->anc_cfg_mc1_l;
        }
        if (g_calib_mc1_gain_l != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_mc1_l.total_gain = g_calib_mc1_gain_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(anc_output_ch_map&AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef_new.anc_cfg_mc1_r = cfg->anc_cfg_mc1_r;
        }
        if (g_calib_mc1_gain_r != CALIB_GAIN_INVALID) {
            anc_cfg_coef_new.anc_cfg_mc1_r.total_gain = g_calib_mc1_gain_r;
        }
#endif
        if(anc_mc1_using_flag == 0) {
            anc_mc1_using_flag = 1;
            anc_mc1_reserve_flag = 0;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                anc_cfg_coef.anc_cfg_mc1_l = anc_cfg_coef_new.anc_cfg_mc1_l;
            }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
                anc_cfg_coef.anc_cfg_mc1_r = anc_cfg_coef_new.anc_cfg_mc1_r;
            }
#endif
        } else {
            anc_mc1_reserve_flag = 1;
        }
    }
#endif

    int_unlock(lock);

    if (anc_type & ANC_FEEDFORWARD) {
        if (ff_using_flag == 0) {
            TRACE(1,"%s:ANC_FEEDFORWARD", __func__);

            anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDFORWARD);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
            hwtimer_stop(anc_ff_switching_timer);
            hwtimer_start(anc_ff_switching_timer, anc_switching_coef_delay_ff);
#endif
        }
    }
    if (anc_type & ANC_FEEDFORWARD1) {
        if (ff1_using_flag == 0) {
            TRACE(1,"%s:ANC_FEEDFORWARD1", __func__);

            anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDFORWARD1);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
            hwtimer_stop(anc_ff1_switching_timer);
            hwtimer_start(anc_ff1_switching_timer, anc_switching_coef_delay_ff1);
#endif
        }
    }
    if (anc_type & ANC_FEEDFORWARD2) {
        if (ff2_using_flag == 0) {
            TRACE(1,"%s:ANC_FEEDFORWARD2", __func__);

            anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDFORWARD2);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
            hwtimer_stop(anc_ff2_switching_timer);
            hwtimer_start(anc_ff2_switching_timer, anc_switching_coef_delay_ff2);
#endif
        }
    }
    if (anc_type & ANC_FEEDFORWARD3) {
        if (ff3_using_flag == 0) {
            TRACE(1,"%s:ANC_FEEDFORWARD3", __func__);

            anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDFORWARD3);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
            hwtimer_stop(anc_ff3_switching_timer);
            hwtimer_start(anc_ff3_switching_timer, anc_switching_coef_delay_ff3);
#endif
        }
    }
#if defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU) {
        if (tt_using_flag == 0) {
            TRACE(1,"%s:ANC_TALKTHRU", __func__);

            anc_set_cfg_internal(&anc_cfg_coef, ANC_TALKTHRU);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
            hwtimer_stop(anc_tt_switching_timer);
            hwtimer_start(anc_tt_switching_timer, anc_switching_coef_delay_tt);
#endif
        }
    }
#endif
    if (anc_type & ANC_FEEDBACK) {
        if(fb_using_flag == 0) {
            TRACE(1,"%s:ANC_FEEDBACK", __func__);

            anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDBACK);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
            hwtimer_stop(anc_fb_switching_timer);
            hwtimer_start(anc_fb_switching_timer, anc_switching_coef_delay_fb);
#endif
        }
    }
    if (anc_type & ANC_FEEDBACK1) {
        if(fb1_using_flag == 0) {
            TRACE(1,"%s:ANC_FEEDBACK1", __func__);

            anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDBACK1);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
            hwtimer_stop(anc_fb1_switching_timer);
            hwtimer_start(anc_fb1_switching_timer, anc_switching_coef_delay_fb1);
#endif
        }
    }
#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type & ANC_MUSICCANCLE){
        if (mc_using_flag == 0){
            TRACE(1,"%s:ANC_MUSICCANCLE", __func__);

            anc_set_cfg_internal(&anc_cfg_coef, ANC_MUSICCANCLE);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
            hwtimer_stop(anc_mc_switching_timer);
            hwtimer_start(anc_mc_switching_timer, anc_switching_coef_delay_mc);
#endif
        }
    }
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_type & ANC_MUSICCANCLE1){
        if (mc1_using_flag == 0){
            TRACE(1,"%s:ANC_MUSICCANCLE1", __func__);

            anc_set_cfg_internal(&anc_cfg_coef, ANC_MUSICCANCLE1);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
            hwtimer_stop(anc_mc1_switching_timer);
            hwtimer_start(anc_mc1_switching_timer, anc_switching_coef_delay_mc1);
#endif
        }
    }
#endif
    return 0;
}

int anc_set_spkcalib_cfg(const struct_spkcalib_cfg *cfg)
{
#if defined(AUDIO_ANC_SPKCALIB_HW)
    uint32_t lock;

    TRACE(1,"%s:spkcalib", __func__);

    if (cfg == NULL) {
        TRACE(1,"%s: cfg is null", __func__);
        return ANC_OTHER_ERR;
    }

    if (spkcalib_open_flag == 0) {
        TRACE(1,"%s: spkcalib not opened", __func__);
        return ANC_OTHER_ERR;
    }

    lock = int_lock();

    spkcalib_cfg_type = ANC_SPKCALIB;

    bool spkcal_using_flag = spkcalib_using_flag;

    spkcalib_cfg_new = *cfg;

    if (spkcalib_using_flag == 0) {
        spkcalib_using_flag = 1;
        spkcalib_reserve_flag = 0;
        spkcalib_cfg = spkcalib_cfg_new;
    } else {
        spkcalib_reserve_flag = 1;
    }

    int_unlock(lock);

    if (spkcal_using_flag == 0) {
        spkcalib_set_cfg_internal(&spkcalib_cfg);
        hwtimer_stop(anc_tt_switching_timer);
        hwtimer_start(anc_tt_switching_timer, spkcalib_switching_coef_delay);
    }
#endif

    return 0;
}

int anc_set_dehowling_cfg(const dehowling_config *cfg)
{
#if defined(AUDIO_PSAP_DEHOWLING_HW)
    uint32_t lock;

    TRACE(1,"%s:dehowling", __func__);

    if (cfg == NULL){
        TRACE(1,"%s: cfg is null", __func__);
        return ANC_OTHER_ERR;
    }

    if (psap_dehowling_open_flag == 0){
        TRACE(1,"%s: dehowling not opened", __func__);
        return ANC_OTHER_ERR;
    }

    lock = int_lock();

    psap_dehowling_cfg_type = ANC_DEHOWLING;

    bool psap_using_flag = psap_dehowling_using_flag;

    psap_dehowling_cfg_new = *cfg;

    if (psap_dehowling_using_flag == 0){
        psap_dehowling_using_flag = 1;
        psap_dehowling_reserve_flag = 0;
        psap_dehowling_cfg = psap_dehowling_cfg_new;
    }else{
        psap_dehowling_reserve_flag = 1;
    }

    int_unlock(lock);

    if (psap_using_flag == 0){
        psap_dehowling_set_cfg_internal(&psap_dehowling_cfg);
        hwtimer_stop(anc_tt_switching_timer);
        hwtimer_start(anc_tt_switching_timer, psap_dehowling_switching_coef_delay);
    }
#endif

    return 0;
}

int anc_set_psap_eq_cfg(const struct_psap_eq_cfg *cfg)
{
#if defined(AUDIO_PSAP_EQ_HW)
    uint32_t lock;

    TRACE(1,"%s:", __func__);

    if (cfg == NULL){
        TRACE(1,"%s: cfg is null", __func__);
        return ANC_OTHER_ERR;
    }

    if (psap_eq_open_flag == 0){
        TRACE(1,"%s: psap eq not opened", __func__);
        return ANC_OTHER_ERR;
    }

    lock = int_lock();

    psap_eq_cfg_type = PSAP_EQ;

    bool psap_using_flag = psap_eq_using_flag;

    psap_eq_cfg_new = *cfg;

    if (psap_eq_using_flag == 0){
        psap_eq_using_flag = 1;
        psap_eq_reserve_flag = 0;
        psap_eq_cfg = psap_eq_cfg_new;
    }else{
        psap_eq_reserve_flag = 1;
    }

    int_unlock(lock);

    if (psap_using_flag == 0){
        psap_eq_set_cfg_internal(&psap_eq_cfg);
        hwtimer_stop(psap_eq_switching_timer);
        hwtimer_start(psap_eq_switching_timer, psap_eq_switching_coef_delay);
    }
#endif

    return 0;
}

#if defined(AUDIO_ANC_FIR_HW)
void anc_fir_set_order_step(uint16_t max_order, uint16_t step)
{
    TRACE(1,"%s: order(%d), step(%d)...", __func__, max_order, step);

    fir_max_order = max_order;
    fir_sample_step = step;
}
static void anc_fir_ctrl_reg_init(void)
{
    TRACE(1,"%s:...",__func__);

    uint32_t real_fir_clk;

    real_fir_clk = (fir_max_order * ANC_SAMP_RATE_ENABLE_PLL) / 4;
    TRACE(1, "%s: fir_max_order = %d, real_fir_clk = %d ", __func__, fir_max_order, real_fir_clk);

    hal_codec_fir_enable(real_fir_clk);
    hal_codec_fir_select_own_clock();

    codec->REG_868 = SET_BITFIELD(codec->REG_868, CODEC_EN_CLK_FIR, 0x1ff);
    codec->REG_868 = SET_BITFIELD(codec->REG_868, CODEC_SOFT_RSTN_FIR, 0x1ff);

    // set sample step
    codec->REG_BDC = SET_BITFIELD(codec->REG_BDC, CODEC_FIR_SAMPLE_STEP_CH0, fir_sample_step);
    codec->REG_BDC = SET_BITFIELD(codec->REG_BDC, CODEC_FIR_SAMPLE_STEP_CH1, fir_sample_step);
    codec->REG_BDC = SET_BITFIELD(codec->REG_BDC, CODEC_FIR_SAMPLE_STEP_CH2, fir_sample_step);
    codec->REG_BDC = SET_BITFIELD(codec->REG_BDC, CODEC_FIR_SAMPLE_STEP_CH3, fir_sample_step);

#ifdef ANC_FIR_WITH_FADE
    codec->REG_BE8 = SET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_STEP, g_anc_fir_ramp_step_curr);
    codec->REG_BE8 = SET_BITFIELD(codec->REG_BE8, CODEC_FIR_FINE_GAIN_RAMP_INTERVAL, CODEC_FIR_RAMP_INTVL_1_SAMP);
#endif

    // disable FIR stream;
    codec->REG_100 &= ~CODEC_FIR_STREAM_ENABLE_CH0;
    codec->REG_100 &= ~CODEC_FIR_STREAM_ENABLE_CH1;
    codec->REG_100 &= ~CODEC_FIR_STREAM_ENABLE_CH2;
    codec->REG_100 &= ~CODEC_FIR_STREAM_ENABLE_CH3;

    codec->REG_BE8 |= CODEC_FIR_MEM_LP_MODE;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV == (AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1))
    codec->REG_104 &= ~CODEC_PDU_FS_SWAP;
#elif (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV == AUD_CHANNEL_MAP_CH0)
    codec->REG_104 |= CODEC_PDU_FS_SWAP;
#endif
}
#endif

static void anc_ctrl_reg_init(void)
{
    //disable  iir clock
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, 0x0);

#if defined(AUDIO_ANC_TT_CH1_AS_TWS)
    codec->REG_33C |= CODEC_CODEC_ANC_FF_TWSCH_EN;
    codec->REG_33C &= ~CODEC_CODEC_ANC_FB_TWSCH_EN;
#else
    codec->REG_33C &= ~CODEC_CODEC_ANC_FF_TWSCH_EN;
    codec->REG_33C &= ~CODEC_CODEC_ANC_FB_TWSCH_EN;
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
    if (analog_debug_get_anc_calib_mode()) {
      //  psap_dehowling_debug->psap_dehowling_plus_ad_enable = 1;
    }
#endif
    //disable iir 1.
    codec->REG_33C &= ~CODEC_CODEC_TWS_ANC_EQ;

    if (g_anc_bf_cfg.enable && g_anc_bf_cfg.tt_pdu_mix_flag) {
        TRACE(0, "anc bf enable, tt mix to ff channel ..");
        codec->REG_33C |= CODEC_CODEC_PDU_MIX_EN_CH0;
        codec->REG_33C |= CODEC_CODEC_PDU_MIX_EN_CH1;
    } else {
        codec->REG_33C &= ~CODEC_CODEC_PDU_MIX_EN_CH0;
        codec->REG_33C &= ~CODEC_CODEC_PDU_MIX_EN_CH1;
    }

#if defined(AUDIO_PSAP_DEHOWLING_HW)
    //enable fir delay.
    codec->REG_400 &= ~CODEC_PSAP_DEHOWL_FIR_EN_CH0;

    //enable dehowling.
    codec->REG_400 &= ~CODEC_PSAP_DEHOWL_ENABLE;
#endif

#if defined(AUDIO_ANC_FIR_HW)||defined(AUDIO_PSAP_DEHOWLING_HW)
    if (anc_fir_open_flag) {
        anc_fir_ctrl_reg_init();
    }
#endif

    //disable ANC;
    codec->REG_0D0 &= ~(CODEC_CODEC_ANC_ENABLE_CH0|CODEC_CODEC_ANC_ENABLE_CH1);

    //using TT as FF ANC
    if (using_tt_as_ff_en) {
        codec->REG_33C &= ~(CODEC_CODEC_TT_OUT_OFF_CH0|CODEC_CODEC_TT_OUT_OFF_CH1);
        codec->REG_33C |= (CODEC_CODEC_TT_PDU_OFF_CH0|CODEC_CODEC_TT_PDU_OFF_CH1);
        if (anc_tt_ch1_as_tws == 1) {
            codec->REG_33C |= CODEC_CODEC_TT_OUT_OFF_CH1;
            codec->REG_33C &= ~CODEC_CODEC_TT_PDU_OFF_CH1;
        }
    } else {
        codec->REG_33C |= (CODEC_CODEC_TT_OUT_OFF_CH0|CODEC_CODEC_TT_OUT_OFF_CH1);
        codec->REG_33C &= ~(CODEC_CODEC_TT_PDU_OFF_CH0|CODEC_CODEC_TT_PDU_OFF_CH1);
    }

    if (g_anc_bf_cfg.enable && g_anc_bf_cfg.tt_pdu_off_flag) {
        TRACE(0, "anc bf enable, tt pdu off ..");
        codec->REG_33C |= (CODEC_CODEC_TT_PDU_OFF_CH0|CODEC_CODEC_TT_PDU_OFF_CH1);
    } else {
        if (!using_tt_as_ff_en) {
            codec->REG_33C &= ~(CODEC_CODEC_TT_PDU_OFF_CH0|CODEC_CODEC_TT_PDU_OFF_CH1);
        }
    }

    //set the FF calib gain;
    codec->REG_244 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF_CH0;
    codec->REG_238 = SET_BITFIELD(codec->REG_238, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF_CH0, g_anc_bf_cfg.anc_ff_calib_gain);
    codec->REG_244 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF_CH0;

    codec->REG_244 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF_CH1;
    codec->REG_238 = SET_BITFIELD(codec->REG_238, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF_CH1, g_anc_bf_cfg.anc_ff_calib_gain);
    codec->REG_244 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF_CH1;

    //diable FF pass zero;
    codec->REG_244 |= (CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF_CH0|CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF_CH1);

    //set the FF1 calib gain;
    codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF1_CH0;
    codec->REG_8F0 = SET_BITFIELD(codec->REG_8F0, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF1_CH0, CALIB_GAIN_Q);
    codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF1_CH0;

    codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF1_CH1;
    codec->REG_8F0 = SET_BITFIELD(codec->REG_8F0, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF1_CH1, CALIB_GAIN_Q);
    codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF1_CH1;

    //diable FF1 pass zero;
    codec->REG_900 |= (CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF1_CH0|CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF1_CH1);

    //set the FF2 calib gain;
    codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF2_CH0;
    codec->REG_8F4 = SET_BITFIELD(codec->REG_8F4, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF2_CH0, CALIB_GAIN_Q);
    codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF2_CH0;

    codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF2_CH1;
    codec->REG_8F4 = SET_BITFIELD(codec->REG_8F4, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF2_CH1, CALIB_GAIN_Q);
    codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF2_CH1;

    //diable FF2 pass zero;
    codec->REG_900 |= (CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF2_CH0|CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF2_CH1);

    //set the FF3 calib gain;
    codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF3_CH0;
    codec->REG_8F8 = SET_BITFIELD(codec->REG_8F8, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF3_CH0, CALIB_GAIN_Q);
    codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF3_CH0;

    codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF3_CH1;
    codec->REG_8F8 = SET_BITFIELD(codec->REG_8F8, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FF3_CH1, CALIB_GAIN_Q);
    codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FF3_CH1;

    //diable FF3 pass zero;
    codec->REG_900 |= (CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF3_CH0|CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FF3_CH1);

    //set the FB calib gain;
    codec->REG_244 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB_CH0;
    codec->REG_23C = SET_BITFIELD(codec->REG_23C, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB_CH0, CALIB_GAIN_Q);
    codec->REG_244 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB_CH0;

    codec->REG_244 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB_CH1;
    codec->REG_23C = SET_BITFIELD(codec->REG_23C, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB_CH1, CALIB_GAIN_Q);
    codec->REG_244 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB_CH1;

    //diable FB pass zero;
    codec->REG_244 |= (CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FB_CH0|CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FB_CH1);

    //set the FB1 calib gain;
    codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
    codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0, CALIB_GAIN_Q);
    codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;

    codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
    codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1, CALIB_GAIN_Q);
    codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;

    //diable FB1 pass zero;
    codec->REG_900 |= (CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FB1_CH0|CODEC_CODEC_ANC_CALIB_GAIN_PASS0_FB1_CH1);

#if defined(AUDIO_ANC_TT_HW)
    //set the TT calib gain;
    codec->REG_244 &= ~CODEC_CODEC_CALIB_GAIN_UPDATE_TT_CH0;
    codec->REG_240 = SET_BITFIELD(codec->REG_240, CODEC_CODEC_CALIB_GAIN_COEF_TT_CH0, g_anc_bf_cfg.anc_tt_calib_gain);
    codec->REG_244 |= CODEC_CODEC_CALIB_GAIN_UPDATE_TT_CH0;

    codec->REG_244 &= ~CODEC_CODEC_CALIB_GAIN_UPDATE_TT_CH1;
    codec->REG_240 = SET_BITFIELD(codec->REG_240, CODEC_CODEC_CALIB_GAIN_COEF_TT_CH1, g_anc_bf_cfg.anc_tt_calib_gain);
    codec->REG_244 |= CODEC_CODEC_CALIB_GAIN_UPDATE_TT_CH1;

    //diable TT pass zero;
    codec->REG_244 |= (CODEC_CODEC_CALIB_GAIN_PASS0_TT_CH0|CODEC_CODEC_CALIB_GAIN_PASS0_TT_CH1);
#endif

    codec->REG_22C &= ~(CODEC_CODEC_TT_ENABLE_CH0|CODEC_CODEC_TT_ENABLE_CH1);

    codec->REG_22C &= ~(CODEC_CODEC_MM_ENABLE_CH0|CODEC_CODEC_MM_ENABLE_CH1);

    codec->REG_908 &= ~(CODEC_CODEC_MM1_ENABLE_CH0|CODEC_CODEC_MM1_ENABLE_CH1);

#ifdef AUDIO_ANC_768K_MODE
    codec->REG_0D0 |= CODEC_CODEC_ANC_RATE_SEL; //fb mc fb1 mc1
    codec->REG_0D0 = SET_BITFIELD(codec->REG_0D0, CODEC_CODEC_ANC_FF_RATE_SEL, 1); // ff ff1 ff2 ff3 tt
#else
    codec->REG_0D0 &= ~CODEC_CODEC_ANC_RATE_SEL;
    codec->REG_0D0 = SET_BITFIELD(codec->REG_0D0, CODEC_CODEC_ANC_FF_RATE_SEL, 0);
#endif


    codec->REG_0D0 &= ~(CODEC_CODEC_FEEDBACK_CH0|CODEC_CODEC_FEEDBACK_CH1);

    codec->REG_0D0 &= ~(CODEC_CODEC_DUAL_ANC_CH0|CODEC_CODEC_DUAL_ANC_CH1);

    //8:-120dB 83:-100dB
    codec->REG_308 = SET_BITFIELD(codec->REG_308, CODEC_CODEC_IIR0_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_30C = SET_BITFIELD(codec->REG_30C, CODEC_CODEC_IIR1_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_310 = SET_BITFIELD(codec->REG_310, CODEC_CODEC_IIR2_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_314 = SET_BITFIELD(codec->REG_314, CODEC_CODEC_IIR3_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_690 = SET_BITFIELD(codec->REG_690, CODEC_CODEC_IIR4_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_694 = SET_BITFIELD(codec->REG_694, CODEC_CODEC_IIR5_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_698 = SET_BITFIELD(codec->REG_698, CODEC_CODEC_IIR6_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_69C = SET_BITFIELD(codec->REG_69C, CODEC_CODEC_IIR7_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_9F8 = SET_BITFIELD(codec->REG_9F8, CODEC_CODEC_IIR8_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_9FC = SET_BITFIELD(codec->REG_9FC, CODEC_CODEC_IIR9_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_A00 = SET_BITFIELD(codec->REG_A00, CODEC_CODEC_IIR10_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_A04 = SET_BITFIELD(codec->REG_A04, CODEC_CODEC_IIR11_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_A08 = SET_BITFIELD(codec->REG_A08, CODEC_CODEC_IIR12_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_A0C = SET_BITFIELD(codec->REG_A0C, CODEC_CODEC_IIR13_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_A10 = SET_BITFIELD(codec->REG_A10, CODEC_CODEC_IIR14_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_A14 = SET_BITFIELD(codec->REG_A14, CODEC_CODEC_IIR15_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_A18 = SET_BITFIELD(codec->REG_A18, CODEC_CODEC_IIR16_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);
    codec->REG_A1C = SET_BITFIELD(codec->REG_A1C, CODEC_CODEC_IIR17_GAIN_EXT_TH, ANC_GAIN_RAMP_THRESHLD);

    if (anc_hw_notch_open_flag == true) {
        for(int i=0; i<ANC_HW_NOTCH_IIR_NUM; ++i) {
            anc_hw_notch_disable(i);
        }
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    for (uint32_t ch=0; ch<4; ch++) {
        *(&codec->REG_248 + ch) &= ~CODEC_CODEC_IIR0_ENABLE;
        *(&codec->REG_248 + ch) &= ~CODEC_CODEC_IIR0_IIRA_ENABLE;
        *(&codec->REG_248 + ch) &= ~CODEC_CODEC_IIR0_IIRB_ENABLE;
        *(&codec->REG_248 + ch) |= CODEC_CODEC_IIR0_BYPASS;
        *(&codec->REG_248 + ch) |= CODEC_CODEC_IIR0_LMT_BYPASS;
        *(&codec->REG_248 + ch) = SET_BITFIELD(*(&codec->REG_248 + ch), CODEC_CODEC_IIR0_COUNT, 0);
        *(&codec->REG_248 + ch) &= ~CODEC_CODEC_IIR0_COEF_SWAP;
        *(&codec->REG_248 + ch) &= ~CODEC_CODEC_IIR0_AUTO_STOP;
    }

    for (uint32_t ch=0; ch<4; ch++) {
        *(&codec->REG_680 + ch) &= ~CODEC_CODEC_IIR4_ENABLE;
        *(&codec->REG_680 + ch) &= ~CODEC_CODEC_IIR4_IIRA_ENABLE;
        *(&codec->REG_680 + ch) &= ~CODEC_CODEC_IIR4_IIRB_ENABLE;
        *(&codec->REG_680 + ch) |= CODEC_CODEC_IIR4_BYPASS;
        *(&codec->REG_680 + ch) |= CODEC_CODEC_IIR4_LMT_BYPASS;
        *(&codec->REG_680 + ch) = SET_BITFIELD(*(&codec->REG_680 + ch), CODEC_CODEC_IIR4_COUNT, 0);
        *(&codec->REG_680 + ch) &= ~CODEC_CODEC_IIR4_COEF_SWAP;
        *(&codec->REG_680 + ch) &= ~CODEC_CODEC_IIR4_AUTO_STOP;
    }

    for (uint32_t ch=0; ch<10; ch++) {
        *(&codec->REG_920 + ch) &= ~CODEC_CODEC_IIR8_ENABLE;
        *(&codec->REG_920 + ch) &= ~CODEC_CODEC_IIR8_IIRA_ENABLE;
        *(&codec->REG_920 + ch) &= ~CODEC_CODEC_IIR8_IIRB_ENABLE;
        *(&codec->REG_920 + ch) |= CODEC_CODEC_IIR8_BYPASS;
        *(&codec->REG_920 + ch) |= CODEC_CODEC_IIR8_LMT_BYPASS;
        *(&codec->REG_920 + ch) = SET_BITFIELD(*(&codec->REG_920 + ch), CODEC_CODEC_IIR8_COUNT, 0);
        *(&codec->REG_920 + ch) &= ~CODEC_CODEC_IIR8_COEF_SWAP;
        *(&codec->REG_920 + ch) &= ~CODEC_CODEC_IIR8_AUTO_STOP;
    }

    for (uint32_t ch=0; ch<8; ch++) {
        // Disable linear smooth
        codec->REG_224 &= ~(CODEC_CODEC_IIR0_RAMP_EN<<ch);
    }
    for (uint32_t ch=0; ch<10; ch++) {
        // Disable linear smooth
        codec->REG_910 &= ~(CODEC_CODEC_IIR8_RAMP_EN<<ch);
    }
#else
    // TODO: Will be removed
    //iir0
    codec->REG_248 &= ~CODEC_CODEC_IIR0_ENABLE;
    codec->REG_248 &= ~CODEC_CODEC_IIR0_IIRA_ENABLE;
    codec->REG_248 &= ~CODEC_CODEC_IIR0_IIRB_ENABLE;
    codec->REG_248 |= CODEC_CODEC_IIR0_BYPASS;
    codec->REG_248 |= CODEC_CODEC_IIR0_LMT_BYPASS;
    codec->REG_248 = SET_BITFIELD(codec->REG_248, CODEC_CODEC_IIR0_COUNT, 0);
    codec->REG_248 &= ~CODEC_CODEC_IIR0_COEF_SWAP;
    codec->REG_248 &= ~CODEC_CODEC_IIR0_AUTO_STOP;

    //iir1
    codec->REG_24C &= ~CODEC_CODEC_IIR1_ENABLE;
    codec->REG_24C &= ~CODEC_CODEC_IIR1_IIRA_ENABLE;
    codec->REG_24C &= ~CODEC_CODEC_IIR1_IIRB_ENABLE;
    codec->REG_24C |= CODEC_CODEC_IIR1_BYPASS;
    codec->REG_24C |= CODEC_CODEC_IIR1_LMT_BYPASS;
    codec->REG_24C = SET_BITFIELD(codec->REG_24C, CODEC_CODEC_IIR1_COUNT, 0);
    codec->REG_24C &= ~CODEC_CODEC_IIR1_COEF_SWAP;
    codec->REG_24C &= ~CODEC_CODEC_IIR1_AUTO_STOP;

    //iir2
    codec->REG_250 &= ~CODEC_CODEC_IIR2_ENABLE;
    codec->REG_250 &= ~CODEC_CODEC_IIR2_IIRA_ENABLE;
    codec->REG_250 &= ~CODEC_CODEC_IIR2_IIRB_ENABLE;
    codec->REG_250 |= CODEC_CODEC_IIR2_BYPASS;
    codec->REG_250 |= CODEC_CODEC_IIR2_LMT_BYPASS;
    codec->REG_250 = SET_BITFIELD(codec->REG_250, CODEC_CODEC_IIR2_COUNT, 0);
    codec->REG_250 &= ~CODEC_CODEC_IIR2_COEF_SWAP;
    codec->REG_250 &= ~CODEC_CODEC_IIR2_AUTO_STOP;

    //iir3
    codec->REG_254 &= ~CODEC_CODEC_IIR3_ENABLE;
    codec->REG_254 &= ~CODEC_CODEC_IIR3_IIRA_ENABLE;
    codec->REG_254 &= ~CODEC_CODEC_IIR3_IIRB_ENABLE;
    codec->REG_254 |= CODEC_CODEC_IIR3_BYPASS;
    codec->REG_254 |= CODEC_CODEC_IIR3_LMT_BYPASS;
    codec->REG_254 = SET_BITFIELD(codec->REG_254, CODEC_CODEC_IIR3_COUNT, 0);
    codec->REG_254 &= ~CODEC_CODEC_IIR3_COEF_SWAP;
    codec->REG_254 &= ~CODEC_CODEC_IIR3_AUTO_STOP;

    //iir4
    codec->REG_680 &= ~CODEC_CODEC_IIR4_ENABLE;
    codec->REG_680 &= ~CODEC_CODEC_IIR4_IIRA_ENABLE;
    codec->REG_680 &= ~CODEC_CODEC_IIR4_IIRB_ENABLE;
    codec->REG_680 |= CODEC_CODEC_IIR4_BYPASS;
    codec->REG_680 |= CODEC_CODEC_IIR4_LMT_BYPASS;
    codec->REG_680 = SET_BITFIELD(codec->REG_680, CODEC_CODEC_IIR4_COUNT, 0);
    codec->REG_680 &= ~CODEC_CODEC_IIR4_COEF_SWAP;
    codec->REG_680 &= ~CODEC_CODEC_IIR4_AUTO_STOP;

    //iir5
    codec->REG_684 &= ~CODEC_CODEC_IIR5_ENABLE;
    codec->REG_684 &= ~CODEC_CODEC_IIR5_IIRA_ENABLE;
    codec->REG_684 &= ~CODEC_CODEC_IIR5_IIRB_ENABLE;
    codec->REG_684 |= CODEC_CODEC_IIR5_BYPASS;
    codec->REG_684 |= CODEC_CODEC_IIR5_LMT_BYPASS;
    codec->REG_684 = SET_BITFIELD(codec->REG_684, CODEC_CODEC_IIR5_COUNT, 0);
    codec->REG_684 &= ~CODEC_CODEC_IIR5_COEF_SWAP;
    codec->REG_684 &= ~CODEC_CODEC_IIR5_AUTO_STOP;

    //iir6
    codec->REG_688 &= ~CODEC_CODEC_IIR6_ENABLE;
    codec->REG_688 &= ~CODEC_CODEC_IIR6_IIRA_ENABLE;
    codec->REG_688 &= ~CODEC_CODEC_IIR6_IIRB_ENABLE;
    codec->REG_688 |= CODEC_CODEC_IIR6_BYPASS;
    codec->REG_688 |= CODEC_CODEC_IIR6_LMT_BYPASS;
    codec->REG_688 = SET_BITFIELD(codec->REG_688, CODEC_CODEC_IIR6_COUNT, 0);
    codec->REG_688 &= ~CODEC_CODEC_IIR6_COEF_SWAP;
    codec->REG_688 &= ~CODEC_CODEC_IIR6_AUTO_STOP;

    //iir7
    codec->REG_68C &= ~CODEC_CODEC_IIR7_ENABLE;
    codec->REG_68C &= ~CODEC_CODEC_IIR7_IIRA_ENABLE;
    codec->REG_68C &= ~CODEC_CODEC_IIR7_IIRB_ENABLE;
    codec->REG_68C |= CODEC_CODEC_IIR7_BYPASS;
    codec->REG_68C |= CODEC_CODEC_IIR7_LMT_BYPASS;
    codec->REG_68C = SET_BITFIELD(codec->REG_68C, CODEC_CODEC_IIR7_COUNT, 0);
    codec->REG_68C &= ~CODEC_CODEC_IIR7_COEF_SWAP;
    codec->REG_68C &= ~CODEC_CODEC_IIR7_AUTO_STOP;

    //iir8
    codec->REG_920 &= ~CODEC_CODEC_IIR8_ENABLE;
    codec->REG_920 &= ~CODEC_CODEC_IIR8_IIRA_ENABLE;
    codec->REG_920 &= ~CODEC_CODEC_IIR8_IIRB_ENABLE;
    codec->REG_920 |= CODEC_CODEC_IIR8_BYPASS;
    codec->REG_920 |= CODEC_CODEC_IIR8_LMT_BYPASS;
    codec->REG_920 = SET_BITFIELD(codec->REG_920, CODEC_CODEC_IIR8_COUNT, 0);
    codec->REG_920 &= ~CODEC_CODEC_IIR8_COEF_SWAP;
    codec->REG_920 &= ~CODEC_CODEC_IIR8_AUTO_STOP;

    //iir9
    codec->REG_924 &= ~CODEC_CODEC_IIR9_ENABLE;
    codec->REG_924 &= ~CODEC_CODEC_IIR9_IIRA_ENABLE;
    codec->REG_924 &= ~CODEC_CODEC_IIR9_IIRB_ENABLE;
    codec->REG_924 |= CODEC_CODEC_IIR9_BYPASS;
    codec->REG_924 |= CODEC_CODEC_IIR9_LMT_BYPASS;
    codec->REG_924 = SET_BITFIELD(codec->REG_924, CODEC_CODEC_IIR9_COUNT, 0);
    codec->REG_924 &= ~CODEC_CODEC_IIR9_COEF_SWAP;
    codec->REG_924 &= ~CODEC_CODEC_IIR9_AUTO_STOP;

    //iir10
    codec->REG_928 &= ~CODEC_CODEC_IIR10_ENABLE;
    codec->REG_928 &= ~CODEC_CODEC_IIR10_IIRA_ENABLE;
    codec->REG_928 &= ~CODEC_CODEC_IIR10_IIRB_ENABLE;
    codec->REG_928 |= CODEC_CODEC_IIR10_BYPASS;
    codec->REG_928 |= CODEC_CODEC_IIR10_LMT_BYPASS;
    codec->REG_928 = SET_BITFIELD(codec->REG_928, CODEC_CODEC_IIR10_COUNT, 0);
    codec->REG_928 &= ~CODEC_CODEC_IIR10_COEF_SWAP;
    codec->REG_928 &= ~CODEC_CODEC_IIR10_AUTO_STOP;

    //iir11
    codec->REG_92C &= ~CODEC_CODEC_IIR11_ENABLE;
    codec->REG_92C &= ~CODEC_CODEC_IIR11_IIRA_ENABLE;
    codec->REG_92C &= ~CODEC_CODEC_IIR11_IIRB_ENABLE;
    codec->REG_92C |= CODEC_CODEC_IIR11_BYPASS;
    codec->REG_92C |= CODEC_CODEC_IIR11_LMT_BYPASS;
    codec->REG_92C = SET_BITFIELD(codec->REG_92C, CODEC_CODEC_IIR11_COUNT, 0);
    codec->REG_92C &= ~CODEC_CODEC_IIR11_COEF_SWAP;
    codec->REG_92C &= ~CODEC_CODEC_IIR11_AUTO_STOP;

    //iir12
    codec->REG_930 &= ~CODEC_CODEC_IIR12_ENABLE;
    codec->REG_930 &= ~CODEC_CODEC_IIR12_IIRA_ENABLE;
    codec->REG_930 &= ~CODEC_CODEC_IIR12_IIRB_ENABLE;
    codec->REG_930 |= CODEC_CODEC_IIR12_BYPASS;
    codec->REG_930 |= CODEC_CODEC_IIR12_LMT_BYPASS;
    codec->REG_930 = SET_BITFIELD(codec->REG_930, CODEC_CODEC_IIR12_COUNT, 0);
    codec->REG_930 &= ~CODEC_CODEC_IIR12_COEF_SWAP;
    codec->REG_930 &= ~CODEC_CODEC_IIR12_AUTO_STOP;

    //iir13
    codec->REG_934 &= ~CODEC_CODEC_IIR13_ENABLE;
    codec->REG_934 &= ~CODEC_CODEC_IIR13_IIRA_ENABLE;
    codec->REG_934 &= ~CODEC_CODEC_IIR13_IIRB_ENABLE;
    codec->REG_934 |= CODEC_CODEC_IIR13_BYPASS;
    codec->REG_934 |= CODEC_CODEC_IIR13_LMT_BYPASS;
    codec->REG_934 = SET_BITFIELD(codec->REG_934, CODEC_CODEC_IIR13_COUNT, 0);
    codec->REG_934 &= ~CODEC_CODEC_IIR13_COEF_SWAP;
    codec->REG_934 &= ~CODEC_CODEC_IIR13_AUTO_STOP;

    //iir14
    codec->REG_938 &= ~CODEC_CODEC_IIR14_ENABLE;
    codec->REG_938 &= ~CODEC_CODEC_IIR14_IIRA_ENABLE;
    codec->REG_938 &= ~CODEC_CODEC_IIR14_IIRB_ENABLE;
    codec->REG_938 |= CODEC_CODEC_IIR14_BYPASS;
    codec->REG_938 |= CODEC_CODEC_IIR14_LMT_BYPASS;
    codec->REG_938 = SET_BITFIELD(codec->REG_938, CODEC_CODEC_IIR14_COUNT, 0);
    codec->REG_938 &= ~CODEC_CODEC_IIR14_COEF_SWAP;
    codec->REG_938 &= ~CODEC_CODEC_IIR14_AUTO_STOP;

    //iir15
    codec->REG_93C &= ~CODEC_CODEC_IIR15_ENABLE;
    codec->REG_93C &= ~CODEC_CODEC_IIR15_IIRA_ENABLE;
    codec->REG_93C &= ~CODEC_CODEC_IIR15_IIRB_ENABLE;
    codec->REG_93C |= CODEC_CODEC_IIR15_BYPASS;
    codec->REG_93C |= CODEC_CODEC_IIR15_LMT_BYPASS;
    codec->REG_93C = SET_BITFIELD(codec->REG_93C, CODEC_CODEC_IIR15_COUNT, 0);
    codec->REG_93C &= ~CODEC_CODEC_IIR15_COEF_SWAP;
    codec->REG_93C &= ~CODEC_CODEC_IIR15_AUTO_STOP;

    //iir16
    codec->REG_940 &= ~CODEC_CODEC_IIR16_ENABLE;
    codec->REG_940 &= ~CODEC_CODEC_IIR16_IIRA_ENABLE;
    codec->REG_940 &= ~CODEC_CODEC_IIR16_IIRB_ENABLE;
    codec->REG_940 |= CODEC_CODEC_IIR16_BYPASS;
    codec->REG_940 |= CODEC_CODEC_IIR16_LMT_BYPASS;
    codec->REG_940 = SET_BITFIELD(codec->REG_940, CODEC_CODEC_IIR16_COUNT, 0);
    codec->REG_940 &= ~CODEC_CODEC_IIR16_COEF_SWAP;
    codec->REG_940 &= ~CODEC_CODEC_IIR16_AUTO_STOP;

    //iir17
    codec->REG_944 &= ~CODEC_CODEC_IIR17_ENABLE;
    codec->REG_944 &= ~CODEC_CODEC_IIR17_IIRA_ENABLE;
    codec->REG_944 &= ~CODEC_CODEC_IIR17_IIRB_ENABLE;
    codec->REG_944 |= CODEC_CODEC_IIR17_BYPASS;
    codec->REG_944 |= CODEC_CODEC_IIR17_LMT_BYPASS;
    codec->REG_944 = SET_BITFIELD(codec->REG_944, CODEC_CODEC_IIR17_COUNT, 0);
    codec->REG_944 &= ~CODEC_CODEC_IIR17_COEF_SWAP;
    codec->REG_944 &= ~CODEC_CODEC_IIR17_AUTO_STOP;
#endif

    //unmute ANC.
    codec->REG_0D0 &= ~(CODEC_CODEC_ANC_MUTE_CH0|CODEC_CODEC_ANC_MUTE_CH1);

    //seting FIR filters,Bypass FIr Filter.
    codec->REG_0D0 &= ~(CODEC_CODEC_FF_CH0_FIR_EN|CODEC_CODEC_FF_CH1_FIR_EN);
    codec->REG_904 &= ~(CODEC_CODEC_FF1_CH0_FIR_EN|CODEC_CODEC_FF1_CH1_FIR_EN);
    codec->REG_0D0 &= ~(CODEC_CODEC_FB_CH0_FIR_EN|CODEC_CODEC_FB_CH1_FIR_EN);
    codec->REG_0D0 &= ~(CODEC_CODEC_MM_CH0_FIR_EN|CODEC_CODEC_MM_CH1_FIR_EN);
    codec->REG_904 &= ~(CODEC_CODEC_MM1_CH0_FIR_EN|CODEC_CODEC_MM1_CH1_FIR_EN);

    //disable gain updated when pass0
    codec->REG_0D4 |=(CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF_CH0|CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF_CH1);
    codec->REG_8E0 |=(CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF1_CH0|CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF1_CH1);
    codec->REG_8E4 |=(CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF2_CH0|CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF2_CH1);
    codec->REG_8E8 |=(CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF3_CH0|CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FF3_CH1);

    codec->REG_0D8 |=(CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FB_CH0|CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FB_CH1);
    codec->REG_8EC |=(CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FB1_CH0|CODEC_CODEC_ANC_MUTE_GAIN_PASS0_FB1_CH1);

    codec->REG_230 |=(CODEC_CODEC_MUTE_GAIN_PASS0_TT_CH0|CODEC_CODEC_MUTE_GAIN_PASS0_TT_CH1);
    codec->REG_234 |=(CODEC_CODEC_MUTE_GAIN_PASS0_MM_CH0|CODEC_CODEC_MUTE_GAIN_PASS0_MM_CH1);
    codec->REG_90C |=(CODEC_CODEC_MUTE_GAIN_PASS0_MM1_CH0|CODEC_CODEC_MUTE_GAIN_PASS0_MM1_CH1);

#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) || defined(ANC_TT_CHECK)
    codec->REG_15C &= ~CODEC_CODEC_FB_CHECK_DCF1_BYPASS_CH0;
    codec->REG_15C &= ~CODEC_CODEC_FB_CHECK_LPF1_BYPASS_CH0;
    codec->REG_15C = SET_BITFIELD(codec->REG_15C, CODEC_CODEC_FB_CHECK_DCF1_UDC_CH0, 4);
    codec->REG_15C = SET_BITFIELD(codec->REG_15C, CODEC_CODEC_FB_CHECK_LPF1_COEF_A1_CH0, 0x0c);
    codec->REG_15C = SET_BITFIELD(codec->REG_15C, CODEC_CODEC_FB_CHECK_LPF1_COEF_B0_CH0, 0x1a);
    codec->REG_15C = SET_BITFIELD(codec->REG_15C, CODEC_CODEC_FB_CHECK_LPF1_COEF_B1_CH0, 0x1a);

    codec->REG_160 &= ~CODEC_CODEC_FB_CHECK_DCF2_BYPASS_CH0;
    codec->REG_160 &= ~CODEC_CODEC_FB_CHECK_LPF2_BYPASS_CH0;
    codec->REG_160 = SET_BITFIELD(codec->REG_160, CODEC_CODEC_FB_CHECK_DCF2_UDC_CH0, 4);
    codec->REG_160 = SET_BITFIELD(codec->REG_160, CODEC_CODEC_FB_CHECK_LPF2_COEF_A1_CH0, 0x0c);
    codec->REG_160 = SET_BITFIELD(codec->REG_160, CODEC_CODEC_FB_CHECK_LPF2_COEF_B0_CH0, 0x1a);
    codec->REG_160 = SET_BITFIELD(codec->REG_160, CODEC_CODEC_FB_CHECK_LPF2_COEF_B1_CH0, 0x1a);

    codec->REG_164 &= ~CODEC_CODEC_FB_CHECK_DCF1_BYPASS_CH1;
    codec->REG_164 &= ~CODEC_CODEC_FB_CHECK_LPF1_BYPASS_CH1;
    codec->REG_164 = SET_BITFIELD(codec->REG_164, CODEC_CODEC_FB_CHECK_DCF1_UDC_CH1, 4);
    codec->REG_164 = SET_BITFIELD(codec->REG_164, CODEC_CODEC_FB_CHECK_LPF1_COEF_A1_CH1, 0x0c);
    codec->REG_164 = SET_BITFIELD(codec->REG_164, CODEC_CODEC_FB_CHECK_LPF1_COEF_B0_CH1, 0x1a);
    codec->REG_164 = SET_BITFIELD(codec->REG_164, CODEC_CODEC_FB_CHECK_LPF1_COEF_B1_CH1, 0x1a);

    codec->REG_168 &= ~CODEC_CODEC_FB_CHECK_DCF2_BYPASS_CH1;
    codec->REG_168 &= ~CODEC_CODEC_FB_CHECK_LPF2_BYPASS_CH1;
    codec->REG_168 = SET_BITFIELD(codec->REG_168, CODEC_CODEC_FB_CHECK_DCF2_UDC_CH1, 4);
    codec->REG_168 = SET_BITFIELD(codec->REG_168, CODEC_CODEC_FB_CHECK_LPF2_COEF_A1_CH1, 0x0c);
    codec->REG_168 = SET_BITFIELD(codec->REG_168, CODEC_CODEC_FB_CHECK_LPF2_COEF_B0_CH1, 0x1a);
    codec->REG_168 = SET_BITFIELD(codec->REG_168, CODEC_CODEC_FB_CHECK_LPF2_COEF_B1_CH1, 0x1a);

    //codec->REG_15C |= CODEC_CODEC_FB_CHECK_DCF1_BYPASS_CH0;
    //codec->REG_15C |= CODEC_CODEC_FB_CHECK_LPF1_BYPASS_CH0;
    //codec->REG_160 |= CODEC_CODEC_FB_CHECK_DCF2_BYPASS_CH0;
    //codec->REG_160 |= CODEC_CODEC_FB_CHECK_LPF2_BYPASS_CH0;
    //codec->REG_164 |= CODEC_CODEC_FB_CHECK_DCF1_BYPASS_CH1;
    //codec->REG_164 |= CODEC_CODEC_FB_CHECK_LPF1_BYPASS_CH1;
    //codec->REG_168 |= CODEC_CODEC_FB_CHECK_DCF2_BYPASS_CH1;
    //codec->REG_168 |= CODEC_CODEC_FB_CHECK_LPF2_BYPASS_CH1;
#endif

#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        anc_switching_gain_delay_ff = ANC_SET_GAIN_DELAY_SHORT;
        anc_switching_gain_delay_ff1 = ANC_SET_GAIN_DELAY_SHORT;
        anc_switching_gain_delay_ff2 = ANC_SET_GAIN_DELAY_SHORT;
        anc_switching_gain_delay_ff3 = ANC_SET_GAIN_DELAY_SHORT;
#if defined(AUDIO_ANC_TT_HW)
        anc_switching_gain_delay_tt = ANC_SET_GAIN_DELAY_SHORT;
#endif
        anc_switching_gain_delay_fb = ANC_SET_GAIN_DELAY_SHORT;
        anc_switching_gain_delay_fb1 = ANC_SET_GAIN_DELAY_SHORT;
#if defined(AUDIO_ANC_FB_MC_HW)
        anc_switching_gain_delay_mc = ANC_SET_GAIN_DELAY_SHORT;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        anc_switching_gain_delay_mc1 = ANC_SET_GAIN_DELAY_SHORT;
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
        psap_dehowling_switching_gain_delay = ANC_SET_GAIN_DELAY_SHORT;
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
        spkcalib_switching_gain_delay = ANC_SET_GAIN_DELAY_SHORT;
#endif
#if defined(AUDIO_PSAP_EQ_HW)
        psap_eq_switching_gain_delay = ANC_SET_GAIN_DELAY_SHORT;
#endif

#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_switching_coef_delay_ff = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
        anc_switching_coef_delay_ff1 = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
        anc_switching_coef_delay_ff2 = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
        anc_switching_coef_delay_ff3 = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
#if defined(AUDIO_ANC_TT_HW)
        anc_switching_coef_delay_tt = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
#endif
        anc_switching_coef_delay_fb = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
        anc_switching_coef_delay_fb1 = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
#if defined(AUDIO_ANC_FB_MC_HW)
        anc_switching_coef_delay_mc = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        anc_switching_coef_delay_mc1 = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
        psap_dehowling_switching_coef_delay = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
        spkcalib_switching_coef_delay = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
#endif
#if defined(AUDIO_PSAP_EQ_HW)
        psap_eq_switching_coef_delay = ANC_SET_GAIN_DELAY_SHORT+ANC_SET_GAIN_CALIB_TIME;
#endif
#endif
    } else
#endif
    {
        anc_switching_gain_delay_ff = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_gain_delay_ff1 = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_gain_delay_ff2 = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_gain_delay_ff3 = ANC_SET_GAIN_DELAY_LONG;
#if defined(AUDIO_ANC_TT_HW)
        anc_switching_gain_delay_tt = ANC_SET_GAIN_DELAY_LONG;
#endif
        anc_switching_gain_delay_fb = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_gain_delay_fb1 = ANC_SET_GAIN_DELAY_LONG;
#if defined(AUDIO_ANC_FB_MC_HW)
        anc_switching_gain_delay_mc = ANC_SET_GAIN_DELAY_LONG;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        anc_switching_gain_delay_mc1 = ANC_SET_GAIN_DELAY_LONG;
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
        psap_dehowling_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
        spkcalib_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
#endif
#if defined(AUDIO_PSAP_EQ_HW)
        psap_eq_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
#endif

#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        anc_switching_coef_delay_ff = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
        anc_switching_coef_delay_ff1 = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
        anc_switching_coef_delay_ff2 = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
        anc_switching_coef_delay_ff3 = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
#if defined(AUDIO_ANC_TT_HW)
        anc_switching_coef_delay_tt = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
#endif
        anc_switching_coef_delay_fb = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
        anc_switching_coef_delay_fb1 = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
#if defined(AUDIO_ANC_FB_MC_HW)
        anc_switching_coef_delay_mc = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        anc_switching_coef_delay_mc1 = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
        psap_dehowling_switching_coef_delay = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
        spkcalib_switching_coef_delay = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
#endif
#if defined(AUDIO_PSAP_EQ_HW)
        psap_eq_switching_coef_delay = ANC_SET_GAIN_DELAY_LONG+ANC_SET_GAIN_TIME;
#endif
#endif
    }

    anc_ff_using_flag = 0;
    anc_ff1_using_flag = 0;
    anc_ff2_using_flag = 0;
    anc_ff3_using_flag = 0;
    anc_tt_using_flag = 0;
    anc_fb_using_flag = 0;
    anc_fb1_using_flag = 0;
    anc_mc_using_flag = 0;
    anc_mc1_using_flag = 0;

    anc_ff_reserve_flag = 0;
    anc_ff1_reserve_flag = 0;
    anc_ff2_reserve_flag = 0;
    anc_ff3_reserve_flag = 0;
    anc_tt_reserve_flag = 0;
    anc_fb_reserve_flag = 0;
    anc_fb1_reserve_flag = 0;
    anc_mc_reserve_flag = 0;
    anc_mc1_reserve_flag = 0;

    return;
}

void anc_disable_gain_updated_when_pass0(uint8_t on)
{

}

#define CODEC_SEL_OSC_LMT         (1 << 17)
#define LMT_DETECT_WINDOW_MAX     127

static bool anc_mixed_limiter_open_flag = false;
int32_t anc_mixed_limiter_set_status(bool flag)
{
    TRACE(1,"%s: flag(%d)...", __func__, flag);
    anc_mixed_limiter_open_flag = flag;

    return 0;
}

int32_t anc_mixed_limiter_enable(uint32_t ch_map, ANC_LIMITER_MODE mode)
{
    TRACE(0, "%s: ch_map(0x%x)...", __func__, ch_map);

    // 24M CLK
    codec->REG_864 &= ~CODEC_SEL_OSCX2_LMT;
    codec->REG_864 |= CODEC_SEL_OSC_LMT;
    codec->REG_860 = SET_BITFIELD(codec->REG_860, CODEC_EN_CLK_LMT, 1);

    codec->REG_C10 |= CODEC_ANC_LMT_MODE;

    if (mode) {
        codec->REG_C10 |= CODEC_ANC_LMT_SEL; // TODO: gain set to 1/4.
    } else {
        codec->REG_C10 &= ~CODEC_ANC_LMT_SEL;
    }

    if (ch_map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_B8C = SET_BITFIELD(codec->REG_B8C, CODEC_LMT_COEFA_AT_CH0, -ANC_LIMITER_ATT_A1);
        codec->REG_B90 = SET_BITFIELD(codec->REG_B90, CODEC_LMT_COEFB_AT_CH0, ANC_LIMITER_ATT_B1);
        codec->REG_B94 = SET_BITFIELD(codec->REG_B94, CODEC_LMT_COEFA_RT_CH0, -ANC_LIMITER_RELEASE_A1);
        codec->REG_B98 = SET_BITFIELD(codec->REG_B98, CODEC_LMT_COEFB_RT_CH0, ANC_LIMITER_RELEASE_B1);

        codec->REG_B88 |= CODEC_LMT_ENABLE_CH0;

        //update the threshold
        codec->REG_B88 &= ~CODEC_LMT_TH_UPDATE_CH0;
        codec->REG_B88 = SET_BITFIELD(codec->REG_B88, CODEC_LMT_TH_CH0, ANC_LIMITER_THREHOLD);
        hal_sys_timer_delay_us(1);
        codec->REG_B88 |= CODEC_LMT_TH_UPDATE_CH0;

        codec->REG_B88 = SET_BITFIELD(codec->REG_B88, CODEC_LMT_DELAY_CH0, 0);
        codec->REG_C30 = SET_BITFIELD(codec->REG_C30, CODEC_LMT_LA_DELAY_CH0, LMT_DETECT_WINDOW_MAX);
    }

    if (ch_map & AUD_CHANNEL_MAP_CH1) {
        codec->REG_BA4 = SET_BITFIELD(codec->REG_BA4, CODEC_LMT_COEFA_AT_CH1, -ANC_LIMITER_ATT_A1);
        codec->REG_BA8 = SET_BITFIELD(codec->REG_BA8, CODEC_LMT_COEFB_AT_CH1, ANC_LIMITER_ATT_B1);
        codec->REG_BAC = SET_BITFIELD(codec->REG_BAC, CODEC_LMT_COEFA_RT_CH1, -ANC_LIMITER_RELEASE_A1);
        codec->REG_BB0 = SET_BITFIELD(codec->REG_BB0, CODEC_LMT_COEFB_RT_CH1, ANC_LIMITER_RELEASE_B1);

        codec->REG_BA0 |= CODEC_LMT_ENABLE_CH1;

        //update the threshold
        codec->REG_BA0 &= ~CODEC_LMT_TH_UPDATE_CH1;
        codec->REG_BA0 = SET_BITFIELD(codec->REG_BA0, CODEC_LMT_TH_CH1, ANC_LIMITER_THREHOLD);
        hal_sys_timer_delay_us(1);
        codec->REG_BA0 |= CODEC_LMT_TH_UPDATE_CH1;

        codec->REG_BA0 = SET_BITFIELD(codec->REG_BA0, CODEC_LMT_DELAY_CH1, 0);
        codec->REG_C30 = SET_BITFIELD(codec->REG_C30, CODEC_LMT_LA_DELAY_CH1, LMT_DETECT_WINDOW_MAX);
    }

    return 0;
}

void anc_mixed_limiter_disable(uint32_t ch_map)
{
    TRACE(0, "%s ...", __func__);

    if (ch_map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_B88 &= ~CODEC_LMT_ENABLE_CH0;
    }
    if (ch_map & AUD_CHANNEL_MAP_CH1) {
        codec->REG_BA0 &= ~CODEC_LMT_ENABLE_CH1;
    }

    codec->REG_C10 &= ~CODEC_ANC_LMT_MODE;
    codec->REG_860 = SET_BITFIELD(codec->REG_860, CODEC_EN_CLK_LMT, 0);
    codec->REG_864 &= ~CODEC_SEL_OSC_LMT;

    return ;
}

int32_t anc_mixed_limiter_set(uint32_t ch_map, int32_t threhold_db)
{
    int32_t threhold;
    if(threhold_db > 0) {
        threhold=0x7fffff;
    } else {
        threhold=(int32_t)(db_to_float(threhold_db)*0x7fffff);
    }

    TRACE(1,"%s ch_map:%x, threhold_db:%d, threhold:0x%x", __func__, ch_map, threhold_db, threhold);

    if (ch_map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_B88 &= ~CODEC_LMT_TH_UPDATE_CH0;
        codec->REG_B88 = SET_BITFIELD(codec->REG_B88, CODEC_LMT_TH_CH0, threhold);
        hal_sys_timer_delay_us(1);
        codec->REG_B88 |= CODEC_LMT_TH_UPDATE_CH0;
    }

    if (ch_map & AUD_CHANNEL_MAP_CH1) {
        codec->REG_BA0 &= ~CODEC_LMT_TH_UPDATE_CH1;
        codec->REG_BA0 = SET_BITFIELD(codec->REG_BA0, CODEC_LMT_TH_CH1, threhold);
        hal_sys_timer_delay_us(1);
        codec->REG_BA0 |= CODEC_LMT_TH_UPDATE_CH1;
    }

    return 0;
}

int anc_mixed_limiter_rls_time_set(uint32_t ch_map, float release_ms)
{
    TRACE(2, "%s ch_map:%d, release_time(*100):%d ...", __func__, ch_map, (int32_t)(release_ms*100));

    anc_iir_coefs limiter_rls_coef;
    anc_limiter_att_rls_coef_generate(&limiter_rls_coef, release_ms);

    if (ch_map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_B94 = SET_BITFIELD(codec->REG_B94, CODEC_LMT_COEFA_RT_CH0, -limiter_rls_coef.coef_a[1]);
        codec->REG_B98 = SET_BITFIELD(codec->REG_B98, CODEC_LMT_COEFB_RT_CH0, limiter_rls_coef.coef_b[1]);
    }

    if (ch_map & AUD_CHANNEL_MAP_CH1) {
        codec->REG_BAC = SET_BITFIELD(codec->REG_BAC, CODEC_LMT_COEFA_RT_CH1, -limiter_rls_coef.coef_a[1]);
        codec->REG_BB0 = SET_BITFIELD(codec->REG_BB0, CODEC_LMT_COEFB_RT_CH1, limiter_rls_coef.coef_b[1]);
    }

    return 0;
}

int anc_mixed_limiter_att_time_set(uint32_t ch_map, float attack_ms)
{
    TRACE(2, "%s ch_map:%d, attack_time(*100):%d(ms) ...", __func__, ch_map, (int32_t)(attack_ms*100));

    anc_iir_coefs limiter_att_coef;
    anc_limiter_att_rls_coef_generate(&limiter_att_coef, attack_ms);

    if (ch_map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_B8C = SET_BITFIELD(codec->REG_B8C, CODEC_LMT_COEFA_AT_CH0, -limiter_att_coef.coef_a[1]);
        codec->REG_B90 = SET_BITFIELD(codec->REG_B90, CODEC_LMT_COEFB_AT_CH0, limiter_att_coef.coef_b[1]);
    }

    if (ch_map & AUD_CHANNEL_MAP_CH1) {
        codec->REG_BA4 = SET_BITFIELD(codec->REG_BA4, CODEC_LMT_COEFA_AT_CH1, -limiter_att_coef.coef_a[1]);
        codec->REG_BA8 = SET_BITFIELD(codec->REG_BA8, CODEC_LMT_COEFB_AT_CH1, limiter_att_coef.coef_b[1]);
    }

    return 0;
}

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
static void anc_iir0_init(void)
{
    uint32_t iir_clk_value;

    //enable iir0 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR0;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_0);
    codec->REG_248 |= CODEC_CODEC_IIR0_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_0);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_0);
#else

    anc_iir_coefs  iir_coef_gain_ramp_ff;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()){
        iir_coef_gain_ramp_ff = iir_coef_gain_ramp_ff_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_ff = iir_coef_gain_ramp_ff_normal;
    }

    codec->REG_248 &= ~CODEC_CODEC_IIR0_ENABLE;
    codec->REG_248 &= ~CODEC_CODEC_IIR0_IIRA_ENABLE;
    codec->REG_248 &= ~CODEC_CODEC_IIR0_IIRB_ENABLE;
    codec->REG_248 &= ~CODEC_CODEC_IIR0_COEF_SWAP;
    codec->REG_248 &= ~CODEC_CODEC_IIR0_AUTO_STOP;

    //exp smooth
    anc_gain_ff_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp_ff.coef_a[1];
    anc_gain_ff_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp_ff.coef_a[2];
    anc_gain_ff_iir_coefs0_l[0].b0 = iir_coef_gain_ramp_ff.coef_b[0];
    anc_gain_ff_iir_coefs0_l[0].b1 = iir_coef_gain_ramp_ff.coef_b[1];
    anc_gain_ff_iir_coefs0_l[0].b2 = iir_coef_gain_ramp_ff.coef_b[2];

    anc_gain_ff_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp_ff.coef_a[1];
    anc_gain_ff_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp_ff.coef_a[2];
    anc_gain_ff_iir_coefs1_l[0].b0 = iir_coef_gain_ramp_ff.coef_b[0];
    anc_gain_ff_iir_coefs1_l[0].b1 = iir_coef_gain_ramp_ff.coef_b[1];
    anc_gain_ff_iir_coefs1_l[0].b2 = iir_coef_gain_ramp_ff.coef_b[2];

    codec->REG_248 &= ~CODEC_CODEC_IIR0_GAINCAL_EXT_BYPASS;
#endif

    codec->REG_248 &= ~CODEC_CODEC_IIR0_GAINUSE_EXT_BYPASS;
    codec->REG_25C &= ~CODEC_CODEC_IIR0_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FF)
    anc_limiter_ff_iir_coefs0_l[0].a1 = -iir_coef_limiter_attack_ff.coef_a[1];
    anc_limiter_ff_iir_coefs0_l[0].a2 = -iir_coef_limiter_attack_ff.coef_a[2];
    anc_limiter_ff_iir_coefs0_l[0].b0 = iir_coef_limiter_attack_ff.coef_b[0];
    anc_limiter_ff_iir_coefs0_l[0].b1 = iir_coef_limiter_attack_ff.coef_b[1];
    anc_limiter_ff_iir_coefs0_l[0].b2 = iir_coef_limiter_attack_ff.coef_b[2];

    anc_limiter_ff_iir_coefs0_l[1].a1 = -iir_coef_limiter_release_ff.coef_a[1];
    anc_limiter_ff_iir_coefs0_l[1].a2 = -iir_coef_limiter_release_ff.coef_a[2];
    anc_limiter_ff_iir_coefs0_l[1].b0 = iir_coef_limiter_release_ff.coef_b[0];
    anc_limiter_ff_iir_coefs0_l[1].b1 = iir_coef_limiter_release_ff.coef_b[1];
    anc_limiter_ff_iir_coefs0_l[1].b2 = iir_coef_limiter_release_ff.coef_b[2];

    anc_limiter_ff_iir_coefs1_l[0].a1 = -iir_coef_limiter_attack_ff.coef_a[1];
    anc_limiter_ff_iir_coefs1_l[0].a2 = -iir_coef_limiter_attack_ff.coef_a[2];
    anc_limiter_ff_iir_coefs1_l[0].b0 = iir_coef_limiter_attack_ff.coef_b[0];
    anc_limiter_ff_iir_coefs1_l[0].b1 = iir_coef_limiter_attack_ff.coef_b[1];
    anc_limiter_ff_iir_coefs1_l[0].b2 = iir_coef_limiter_attack_ff.coef_b[2];

    anc_limiter_ff_iir_coefs1_l[1].a1 = -iir_coef_limiter_release_ff.coef_a[1];
    anc_limiter_ff_iir_coefs1_l[1].a2 = -iir_coef_limiter_release_ff.coef_a[2];
    anc_limiter_ff_iir_coefs1_l[1].b0 = iir_coef_limiter_release_ff.coef_b[0];
    anc_limiter_ff_iir_coefs1_l[1].b1 = iir_coef_limiter_release_ff.coef_b[1];
    anc_limiter_ff_iir_coefs1_l[1].b2 = iir_coef_limiter_release_ff.coef_b[2];

    ff_limiter_att_l_old=iir_coef_limiter_attack_ff;
    ff_limiter_rls_l_old=iir_coef_limiter_release_ff;

#endif

#if defined(ANC_LIMITER_FF)
    codec->REG_248 &= ~CODEC_CODEC_IIR0_LMT_BYPASS;

    //update the threshold
    codec->REG_25C &= ~CODEC_CODEC_IIR0_LMT_TH_UPDATE;
    codec->REG_31C = SET_BITFIELD(codec->REG_31C, CODEC_CODEC_IIR0_LMT_TH, ANC_LIMITER_FF_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_25C |= CODEC_CODEC_IIR0_LMT_TH_UPDATE;

    codec->REG_300 = SET_BITFIELD(codec->REG_300, CODEC_CODEC_IIR0_LMT_LA_DELAY, ANC_LIMITER_FF_ATTACK_DELAY);
#else
    codec->REG_248 |= CODEC_CODEC_IIR0_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_ff_iir_coefs0_l[i].a1 = 0;
        anc_ff_iir_coefs0_l[i].a2 = 0;
        anc_ff_iir_coefs0_l[i].b0 = 0;
        anc_ff_iir_coefs0_l[i].b1 = 0;
        anc_ff_iir_coefs0_l[i].b2 = 0;

        anc_ff_iir_coefs1_l[i].a1 = 0;
        anc_ff_iir_coefs1_l[i].a2 = 0;
        anc_ff_iir_coefs1_l[i].b0 = 0;
        anc_ff_iir_coefs1_l[i].b1 = 0;
        anc_ff_iir_coefs1_l[i].b2 = 0;
    }

    codec->REG_248 &= ~CODEC_CODEC_IIR0_BYPASS;
    codec->REG_248 = SET_BITFIELD(codec->REG_248, CODEC_CODEC_IIR0_COUNT, IIR_FF_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR0);
    }
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_0);
#else
    codec->REG_248 |= CODEC_CODEC_IIR0_AUTO_STOP;
    codec->REG_248 |= CODEC_CODEC_IIR0_IIRA_ENABLE;
    codec->REG_248 |= CODEC_CODEC_IIR0_IIRB_ENABLE;
    codec->REG_248 |= CODEC_CODEC_IIR0_ENABLE;
#endif

    iir0_coef_using = 0;
}

static void anc_iir8_init(void)
{
    uint32_t iir_clk_value;

    //enable iir8 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR8;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_8);
    codec->REG_920 |= CODEC_CODEC_IIR8_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_8);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_8);
#else

    anc_iir_coefs  iir_coef_gain_ramp_ff1;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()){
        iir_coef_gain_ramp_ff1 = iir_coef_gain_ramp_ff1_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_ff1 = iir_coef_gain_ramp_ff1_normal;
    }

    codec->REG_920 &= ~CODEC_CODEC_IIR8_ENABLE;
    codec->REG_920 &= ~CODEC_CODEC_IIR8_IIRA_ENABLE;
    codec->REG_920 &= ~CODEC_CODEC_IIR8_IIRB_ENABLE;
    codec->REG_920 &= ~CODEC_CODEC_IIR8_COEF_SWAP;
    codec->REG_920 &= ~CODEC_CODEC_IIR8_AUTO_STOP;

    //exp smooth
    anc_gain_ff1_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp_ff1.coef_a[1];
    anc_gain_ff1_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp_ff1.coef_a[2];
    anc_gain_ff1_iir_coefs0_l[0].b0 = iir_coef_gain_ramp_ff1.coef_b[0];
    anc_gain_ff1_iir_coefs0_l[0].b1 = iir_coef_gain_ramp_ff1.coef_b[1];
    anc_gain_ff1_iir_coefs0_l[0].b2 = iir_coef_gain_ramp_ff1.coef_b[2];

    anc_gain_ff1_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp_ff1.coef_a[1];
    anc_gain_ff1_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp_ff1.coef_a[2];
    anc_gain_ff1_iir_coefs1_l[0].b0 = iir_coef_gain_ramp_ff1.coef_b[0];
    anc_gain_ff1_iir_coefs1_l[0].b1 = iir_coef_gain_ramp_ff1.coef_b[1];
    anc_gain_ff1_iir_coefs1_l[0].b2 = iir_coef_gain_ramp_ff1.coef_b[2];

    codec->REG_920 &= ~CODEC_CODEC_IIR8_GAINCAL_EXT_BYPASS;
#endif

    codec->REG_920 &= ~CODEC_CODEC_IIR8_GAINUSE_EXT_BYPASS;
    codec->REG_948 &= ~CODEC_CODEC_IIR8_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FF1)
    anc_limiter_ff1_iir_coefs0_l[0].a1 = -iir_coef_limiter_attack_ff1.coef_a[1];
    anc_limiter_ff1_iir_coefs0_l[0].a2 = -iir_coef_limiter_attack_ff1.coef_a[2];
    anc_limiter_ff1_iir_coefs0_l[0].b0 = iir_coef_limiter_attack_ff1.coef_b[0];
    anc_limiter_ff1_iir_coefs0_l[0].b1 = iir_coef_limiter_attack_ff1.coef_b[1];
    anc_limiter_ff1_iir_coefs0_l[0].b2 = iir_coef_limiter_attack_ff1.coef_b[2];

    anc_limiter_ff1_iir_coefs0_l[1].a1 = -iir_coef_limiter_release_ff1.coef_a[1];
    anc_limiter_ff1_iir_coefs0_l[1].a2 = -iir_coef_limiter_release_ff1.coef_a[2];
    anc_limiter_ff1_iir_coefs0_l[1].b0 = iir_coef_limiter_release_ff1.coef_b[0];
    anc_limiter_ff1_iir_coefs0_l[1].b1 = iir_coef_limiter_release_ff1.coef_b[1];
    anc_limiter_ff1_iir_coefs0_l[1].b2 = iir_coef_limiter_release_ff1.coef_b[2];

    anc_limiter_ff1_iir_coefs1_l[0].a1 = -iir_coef_limiter_attack_ff1.coef_a[1];
    anc_limiter_ff1_iir_coefs1_l[0].a2 = -iir_coef_limiter_attack_ff1.coef_a[2];
    anc_limiter_ff1_iir_coefs1_l[0].b0 = iir_coef_limiter_attack_ff1.coef_b[0];
    anc_limiter_ff1_iir_coefs1_l[0].b1 = iir_coef_limiter_attack_ff1.coef_b[1];
    anc_limiter_ff1_iir_coefs1_l[0].b2 = iir_coef_limiter_attack_ff1.coef_b[2];

    anc_limiter_ff1_iir_coefs1_l[1].a1 = -iir_coef_limiter_release_ff1.coef_a[1];
    anc_limiter_ff1_iir_coefs1_l[1].a2 = -iir_coef_limiter_release_ff1.coef_a[2];
    anc_limiter_ff1_iir_coefs1_l[1].b0 = iir_coef_limiter_release_ff1.coef_b[0];
    anc_limiter_ff1_iir_coefs1_l[1].b1 = iir_coef_limiter_release_ff1.coef_b[1];
    anc_limiter_ff1_iir_coefs1_l[1].b2 = iir_coef_limiter_release_ff1.coef_b[2];

    ff1_limiter_att_l_old=iir_coef_limiter_attack_ff1;
    ff1_limiter_rls_l_old=iir_coef_limiter_release_ff1;

#endif

#if defined(ANC_LIMITER_FF1)
    codec->REG_920 &= ~CODEC_CODEC_IIR8_LMT_BYPASS;

    //update the threshold
    codec->REG_948 &= ~CODEC_CODEC_IIR8_LMT_TH_UPDATE;
    codec->REG_A20 = SET_BITFIELD(codec->REG_A20, CODEC_CODEC_IIR8_LMT_TH, ANC_LIMITER_FF1_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR8_LMT_TH_UPDATE;

    codec->REG_9EC = SET_BITFIELD(codec->REG_9EC, CODEC_CODEC_IIR8_LMT_LA_DELAY, ANC_LIMITER_FF1_ATTACK_DELAY);
#else
    codec->REG_920 |= CODEC_CODEC_IIR8_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_ff1_iir_coefs0_l[i].a1 = 0;
        anc_ff1_iir_coefs0_l[i].a2 = 0;
        anc_ff1_iir_coefs0_l[i].b0 = 0;
        anc_ff1_iir_coefs0_l[i].b1 = 0;
        anc_ff1_iir_coefs0_l[i].b2 = 0;

        anc_ff1_iir_coefs1_l[i].a1 = 0;
        anc_ff1_iir_coefs1_l[i].a2 = 0;
        anc_ff1_iir_coefs1_l[i].b0 = 0;
        anc_ff1_iir_coefs1_l[i].b1 = 0;
        anc_ff1_iir_coefs1_l[i].b2 = 0;
    }

    codec->REG_920 &= ~CODEC_CODEC_IIR8_BYPASS;
    codec->REG_920 = SET_BITFIELD(codec->REG_920, CODEC_CODEC_IIR8_COUNT, IIR_FF1_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR8);
    }
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_8);
#else
    codec->REG_920 |= CODEC_CODEC_IIR8_AUTO_STOP;
    codec->REG_920 |= CODEC_CODEC_IIR8_IIRA_ENABLE;
    codec->REG_920 |= CODEC_CODEC_IIR8_IIRB_ENABLE;
    codec->REG_920 |= CODEC_CODEC_IIR8_ENABLE;
#endif

    iir8_coef_using = 0;
}

static void anc_iir9_init(void)
{
    uint32_t iir_clk_value;

    //enable iir9 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR9;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_9);
    codec->REG_924 |= CODEC_CODEC_IIR9_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_9);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_9);
#else

    anc_iir_coefs  iir_coef_gain_ramp_ff2;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()){
        iir_coef_gain_ramp_ff2 = iir_coef_gain_ramp_ff2_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_ff2 = iir_coef_gain_ramp_ff2_normal;
    }

    codec->REG_924 &= ~CODEC_CODEC_IIR9_ENABLE;
    codec->REG_924 &= ~CODEC_CODEC_IIR9_IIRA_ENABLE;
    codec->REG_924 &= ~CODEC_CODEC_IIR9_IIRB_ENABLE;
    codec->REG_924 &= ~CODEC_CODEC_IIR9_COEF_SWAP;
    codec->REG_924 &= ~CODEC_CODEC_IIR9_AUTO_STOP;

    //exp smooth
    anc_gain_ff2_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp_ff2.coef_a[1];
    anc_gain_ff2_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp_ff2.coef_a[2];
    anc_gain_ff2_iir_coefs0_l[0].b0 = iir_coef_gain_ramp_ff2.coef_b[0];
    anc_gain_ff2_iir_coefs0_l[0].b1 = iir_coef_gain_ramp_ff2.coef_b[1];
    anc_gain_ff2_iir_coefs0_l[0].b2 = iir_coef_gain_ramp_ff2.coef_b[2];

    anc_gain_ff2_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp_ff2.coef_a[1];
    anc_gain_ff2_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp_ff2.coef_a[2];
    anc_gain_ff2_iir_coefs1_l[0].b0 = iir_coef_gain_ramp_ff2.coef_b[0];
    anc_gain_ff2_iir_coefs1_l[0].b1 = iir_coef_gain_ramp_ff2.coef_b[1];
    anc_gain_ff2_iir_coefs1_l[0].b2 = iir_coef_gain_ramp_ff2.coef_b[2];

    codec->REG_924 &= ~CODEC_CODEC_IIR9_GAINCAL_EXT_BYPASS;
#endif

    codec->REG_924 &= ~CODEC_CODEC_IIR9_GAINUSE_EXT_BYPASS;
    codec->REG_948 &= ~CODEC_CODEC_IIR9_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FF2)
    anc_limiter_ff2_iir_coefs0_l[0].a1 = -iir_coef_limiter_attack_ff2.coef_a[1];
    anc_limiter_ff2_iir_coefs0_l[0].a2 = -iir_coef_limiter_attack_ff2.coef_a[2];
    anc_limiter_ff2_iir_coefs0_l[0].b0 = iir_coef_limiter_attack_ff2.coef_b[0];
    anc_limiter_ff2_iir_coefs0_l[0].b1 = iir_coef_limiter_attack_ff2.coef_b[1];
    anc_limiter_ff2_iir_coefs0_l[0].b2 = iir_coef_limiter_attack_ff2.coef_b[2];

    anc_limiter_ff2_iir_coefs0_l[1].a1 = -iir_coef_limiter_release_ff2.coef_a[1];
    anc_limiter_ff2_iir_coefs0_l[1].a2 = -iir_coef_limiter_release_ff2.coef_a[2];
    anc_limiter_ff2_iir_coefs0_l[1].b0 = iir_coef_limiter_release_ff2.coef_b[0];
    anc_limiter_ff2_iir_coefs0_l[1].b1 = iir_coef_limiter_release_ff2.coef_b[1];
    anc_limiter_ff2_iir_coefs0_l[1].b2 = iir_coef_limiter_release_ff2.coef_b[2];

    anc_limiter_ff2_iir_coefs1_l[0].a1 = -iir_coef_limiter_attack_ff2.coef_a[1];
    anc_limiter_ff2_iir_coefs1_l[0].a2 = -iir_coef_limiter_attack_ff2.coef_a[2];
    anc_limiter_ff2_iir_coefs1_l[0].b0 = iir_coef_limiter_attack_ff2.coef_b[0];
    anc_limiter_ff2_iir_coefs1_l[0].b1 = iir_coef_limiter_attack_ff2.coef_b[1];
    anc_limiter_ff2_iir_coefs1_l[0].b2 = iir_coef_limiter_attack_ff2.coef_b[2];

    anc_limiter_ff2_iir_coefs1_l[1].a1 = -iir_coef_limiter_release_ff2.coef_a[1];
    anc_limiter_ff2_iir_coefs1_l[1].a2 = -iir_coef_limiter_release_ff2.coef_a[2];
    anc_limiter_ff2_iir_coefs1_l[1].b0 = iir_coef_limiter_release_ff2.coef_b[0];
    anc_limiter_ff2_iir_coefs1_l[1].b1 = iir_coef_limiter_release_ff2.coef_b[1];
    anc_limiter_ff2_iir_coefs1_l[1].b2 = iir_coef_limiter_release_ff2.coef_b[2];

    ff2_limiter_att_l_old=iir_coef_limiter_attack_ff2;
    ff2_limiter_rls_l_old=iir_coef_limiter_release_ff2;

#endif

#if defined(ANC_LIMITER_FF2)
    codec->REG_924 &= ~CODEC_CODEC_IIR9_LMT_BYPASS;

    //update the threshold
    codec->REG_948 &= ~CODEC_CODEC_IIR9_LMT_TH_UPDATE;
    codec->REG_A24 = SET_BITFIELD(codec->REG_A24, CODEC_CODEC_IIR9_LMT_TH, ANC_LIMITER_FF2_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR9_LMT_TH_UPDATE;

    codec->REG_9EC = SET_BITFIELD(codec->REG_9EC, CODEC_CODEC_IIR9_LMT_LA_DELAY, ANC_LIMITER_FF2_ATTACK_DELAY);
#else
    codec->REG_924 |= CODEC_CODEC_IIR9_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_ff2_iir_coefs0_l[i].a1 = 0;
        anc_ff2_iir_coefs0_l[i].a2 = 0;
        anc_ff2_iir_coefs0_l[i].b0 = 0;
        anc_ff2_iir_coefs0_l[i].b1 = 0;
        anc_ff2_iir_coefs0_l[i].b2 = 0;

        anc_ff2_iir_coefs1_l[i].a1 = 0;
        anc_ff2_iir_coefs1_l[i].a2 = 0;
        anc_ff2_iir_coefs1_l[i].b0 = 0;
        anc_ff2_iir_coefs1_l[i].b1 = 0;
        anc_ff2_iir_coefs1_l[i].b2 = 0;
    }

    codec->REG_924 &= ~CODEC_CODEC_IIR9_BYPASS;
    codec->REG_924 = SET_BITFIELD(codec->REG_924, CODEC_CODEC_IIR9_COUNT, IIR_FF2_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR9);
    }
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_9);
#else
    codec->REG_924 |= CODEC_CODEC_IIR9_AUTO_STOP;
    codec->REG_924 |= CODEC_CODEC_IIR9_IIRA_ENABLE;
    codec->REG_924 |= CODEC_CODEC_IIR9_IIRB_ENABLE;
    codec->REG_924 |= CODEC_CODEC_IIR9_ENABLE;
#endif

    iir9_coef_using = 0;
}

static void anc_iir10_init(void)
{
    uint32_t iir_clk_value;

    //enable iir10 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR10;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_10);
    codec->REG_928 |= CODEC_CODEC_IIR10_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_10);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_10);
#else

    anc_iir_coefs  iir_coef_gain_ramp_ff3;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()){
        iir_coef_gain_ramp_ff3 = iir_coef_gain_ramp_ff3_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_ff3 = iir_coef_gain_ramp_ff3_normal;
    }

    codec->REG_928 &= ~CODEC_CODEC_IIR10_ENABLE;
    codec->REG_928 &= ~CODEC_CODEC_IIR10_IIRA_ENABLE;
    codec->REG_928 &= ~CODEC_CODEC_IIR10_IIRB_ENABLE;
    codec->REG_928 &= ~CODEC_CODEC_IIR10_COEF_SWAP;
    codec->REG_928 &= ~CODEC_CODEC_IIR10_AUTO_STOP;

    //exp smooth
    anc_gain_ff3_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp_ff3.coef_a[1];
    anc_gain_ff3_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp_ff3.coef_a[2];
    anc_gain_ff3_iir_coefs0_l[0].b0 = iir_coef_gain_ramp_ff3.coef_b[0];
    anc_gain_ff3_iir_coefs0_l[0].b1 = iir_coef_gain_ramp_ff3.coef_b[1];
    anc_gain_ff3_iir_coefs0_l[0].b2 = iir_coef_gain_ramp_ff3.coef_b[2];

    anc_gain_ff3_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp_ff3.coef_a[1];
    anc_gain_ff3_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp_ff3.coef_a[2];
    anc_gain_ff3_iir_coefs1_l[0].b0 = iir_coef_gain_ramp_ff3.coef_b[0];
    anc_gain_ff3_iir_coefs1_l[0].b1 = iir_coef_gain_ramp_ff3.coef_b[1];
    anc_gain_ff3_iir_coefs1_l[0].b2 = iir_coef_gain_ramp_ff3.coef_b[2];

    codec->REG_928 &= ~CODEC_CODEC_IIR10_GAINCAL_EXT_BYPASS;
#endif

    codec->REG_928 &= ~CODEC_CODEC_IIR10_GAINUSE_EXT_BYPASS;
    codec->REG_948 &= ~CODEC_CODEC_IIR10_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FF3)
    anc_limiter_ff3_iir_coefs0_l[0].a1 = -iir_coef_limiter_attack_ff3.coef_a[1];
    anc_limiter_ff3_iir_coefs0_l[0].a2 = -iir_coef_limiter_attack_ff3.coef_a[2];
    anc_limiter_ff3_iir_coefs0_l[0].b0 = iir_coef_limiter_attack_ff3.coef_b[0];
    anc_limiter_ff3_iir_coefs0_l[0].b1 = iir_coef_limiter_attack_ff3.coef_b[1];
    anc_limiter_ff3_iir_coefs0_l[0].b2 = iir_coef_limiter_attack_ff3.coef_b[2];

    anc_limiter_ff3_iir_coefs0_l[1].a1 = -iir_coef_limiter_release_ff3.coef_a[1];
    anc_limiter_ff3_iir_coefs0_l[1].a2 = -iir_coef_limiter_release_ff3.coef_a[2];
    anc_limiter_ff3_iir_coefs0_l[1].b0 = iir_coef_limiter_release_ff3.coef_b[0];
    anc_limiter_ff3_iir_coefs0_l[1].b1 = iir_coef_limiter_release_ff3.coef_b[1];
    anc_limiter_ff3_iir_coefs0_l[1].b2 = iir_coef_limiter_release_ff3.coef_b[2];

    anc_limiter_ff3_iir_coefs1_l[0].a1 = -iir_coef_limiter_attack_ff3.coef_a[1];
    anc_limiter_ff3_iir_coefs1_l[0].a2 = -iir_coef_limiter_attack_ff3.coef_a[2];
    anc_limiter_ff3_iir_coefs1_l[0].b0 = iir_coef_limiter_attack_ff3.coef_b[0];
    anc_limiter_ff3_iir_coefs1_l[0].b1 = iir_coef_limiter_attack_ff3.coef_b[1];
    anc_limiter_ff3_iir_coefs1_l[0].b2 = iir_coef_limiter_attack_ff3.coef_b[2];

    anc_limiter_ff3_iir_coefs1_l[1].a1 = -iir_coef_limiter_release_ff3.coef_a[1];
    anc_limiter_ff3_iir_coefs1_l[1].a2 = -iir_coef_limiter_release_ff3.coef_a[2];
    anc_limiter_ff3_iir_coefs1_l[1].b0 = iir_coef_limiter_release_ff3.coef_b[0];
    anc_limiter_ff3_iir_coefs1_l[1].b1 = iir_coef_limiter_release_ff3.coef_b[1];
    anc_limiter_ff3_iir_coefs1_l[1].b2 = iir_coef_limiter_release_ff3.coef_b[2];

    ff3_limiter_att_l_old=iir_coef_limiter_attack_ff3;
    ff3_limiter_rls_l_old=iir_coef_limiter_release_ff3;

#endif

#if defined(ANC_LIMITER_FF3)
    codec->REG_928 &= ~CODEC_CODEC_IIR10_LMT_BYPASS;

    //update the threshold
    codec->REG_948 &= ~CODEC_CODEC_IIR10_LMT_TH_UPDATE;
    codec->REG_A28 = SET_BITFIELD(codec->REG_A28, CODEC_CODEC_IIR10_LMT_TH, ANC_LIMITER_FF3_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR10_LMT_TH_UPDATE;

    codec->REG_9EC = SET_BITFIELD(codec->REG_9EC, CODEC_CODEC_IIR10_LMT_LA_DELAY, ANC_LIMITER_FF3_ATTACK_DELAY);
#else
    codec->REG_928 |= CODEC_CODEC_IIR10_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_ff3_iir_coefs0_l[i].a1 = 0;
        anc_ff3_iir_coefs0_l[i].a2 = 0;
        anc_ff3_iir_coefs0_l[i].b0 = 0;
        anc_ff3_iir_coefs0_l[i].b1 = 0;
        anc_ff3_iir_coefs0_l[i].b2 = 0;

        anc_ff3_iir_coefs1_l[i].a1 = 0;
        anc_ff3_iir_coefs1_l[i].a2 = 0;
        anc_ff3_iir_coefs1_l[i].b0 = 0;
        anc_ff3_iir_coefs1_l[i].b1 = 0;
        anc_ff3_iir_coefs1_l[i].b2 = 0;
    }

    codec->REG_928 &= ~CODEC_CODEC_IIR10_BYPASS;
    codec->REG_928 = SET_BITFIELD(codec->REG_928, CODEC_CODEC_IIR10_COUNT, IIR_FF3_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR10);
    }
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_10);
#else
    codec->REG_928 |= CODEC_CODEC_IIR10_AUTO_STOP;
    codec->REG_928 |= CODEC_CODEC_IIR10_IIRA_ENABLE;
    codec->REG_928 |= CODEC_CODEC_IIR10_IIRB_ENABLE;
    codec->REG_928 |= CODEC_CODEC_IIR10_ENABLE;
#endif

    iir10_coef_using = 0;
}

#if defined(AUDIO_ANC_TT_HW)
static void anc_iir1_init(void)
{
    uint32_t iir_clk_value;

    //enable iir1 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR1;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_1);
    codec->REG_24C |= CODEC_CODEC_IIR1_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_1);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_1);
#else
    codec->REG_24C &= ~CODEC_CODEC_IIR1_ENABLE;
    codec->REG_24C &= ~CODEC_CODEC_IIR1_IIRA_ENABLE;
    codec->REG_24C &= ~CODEC_CODEC_IIR1_IIRB_ENABLE;
    codec->REG_24C &= ~CODEC_CODEC_IIR1_COEF_SWAP;
    codec->REG_24C &= ~CODEC_CODEC_IIR1_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_tt;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_tt = iir_coef_gain_ramp_tt_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_tt = iir_coef_gain_ramp_tt_normal;
    }

    anc_gain_tt_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp_tt.coef_a[1];
    anc_gain_tt_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp_tt.coef_a[2];
    anc_gain_tt_iir_coefs0_l[0].b0 = iir_coef_gain_ramp_tt.coef_b[0];
    anc_gain_tt_iir_coefs0_l[0].b1 = iir_coef_gain_ramp_tt.coef_b[1];
    anc_gain_tt_iir_coefs0_l[0].b2 = iir_coef_gain_ramp_tt.coef_b[2];

    anc_gain_tt_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp_tt.coef_a[1];
    anc_gain_tt_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp_tt.coef_a[2];
    anc_gain_tt_iir_coefs1_l[0].b0 = iir_coef_gain_ramp_tt.coef_b[0];
    anc_gain_tt_iir_coefs1_l[0].b1 = iir_coef_gain_ramp_tt.coef_b[1];
    anc_gain_tt_iir_coefs1_l[0].b2 = iir_coef_gain_ramp_tt.coef_b[2];

    codec->REG_24C &= ~CODEC_CODEC_IIR1_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_24C &= ~CODEC_CODEC_IIR1_GAINUSE_EXT_BYPASS;
    codec->REG_25C &= ~CODEC_CODEC_IIR1_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
    anc_limiter_tt_iir_coefs0_l[0].a1 = -iir_coef_limiter_attack_tt.coef_a[1];
    anc_limiter_tt_iir_coefs0_l[0].a2 = -iir_coef_limiter_attack_tt.coef_a[2];
    anc_limiter_tt_iir_coefs0_l[0].b0 = iir_coef_limiter_attack_tt.coef_b[0];
    anc_limiter_tt_iir_coefs0_l[0].b1 = iir_coef_limiter_attack_tt.coef_b[1];
    anc_limiter_tt_iir_coefs0_l[0].b2 = iir_coef_limiter_attack_tt.coef_b[2];

    anc_limiter_tt_iir_coefs0_l[1].a1 = -iir_coef_limiter_release_tt.coef_a[1];
    anc_limiter_tt_iir_coefs0_l[1].a2 = -iir_coef_limiter_release_tt.coef_a[2];
    anc_limiter_tt_iir_coefs0_l[1].b0 = iir_coef_limiter_release_tt.coef_b[0];
    anc_limiter_tt_iir_coefs0_l[1].b1 = iir_coef_limiter_release_tt.coef_b[1];
    anc_limiter_tt_iir_coefs0_l[1].b2 = iir_coef_limiter_release_tt.coef_b[2];

    anc_limiter_tt_iir_coefs1_l[0].a1 = -iir_coef_limiter_attack_tt.coef_a[1];
    anc_limiter_tt_iir_coefs1_l[0].a2 = -iir_coef_limiter_attack_tt.coef_a[2];
    anc_limiter_tt_iir_coefs1_l[0].b0 = iir_coef_limiter_attack_tt.coef_b[0];
    anc_limiter_tt_iir_coefs1_l[0].b1 = iir_coef_limiter_attack_tt.coef_b[1];
    anc_limiter_tt_iir_coefs1_l[0].b2 = iir_coef_limiter_attack_tt.coef_b[2];

    anc_limiter_tt_iir_coefs1_l[1].a1 = -iir_coef_limiter_release_tt.coef_a[1];
    anc_limiter_tt_iir_coefs1_l[1].a2 = -iir_coef_limiter_release_tt.coef_a[2];
    anc_limiter_tt_iir_coefs1_l[1].b0 = iir_coef_limiter_release_tt.coef_b[0];
    anc_limiter_tt_iir_coefs1_l[1].b1 = iir_coef_limiter_release_tt.coef_b[1];
    anc_limiter_tt_iir_coefs1_l[1].b2 = iir_coef_limiter_release_tt.coef_b[2];

    tt_limiter_att_l_old=iir_coef_limiter_attack_tt;
    tt_limiter_rls_l_old=iir_coef_limiter_release_tt;

//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_24C |= CODEC_CODEC_IIR1_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_24C &= ~CODEC_CODEC_IIR1_LMT_BYPASS;
    }

    //update the threshold
    codec->REG_25C &= ~CODEC_CODEC_IIR1_LMT_TH_UPDATE;
    codec->REG_320 = SET_BITFIELD(codec->REG_320, CODEC_CODEC_IIR1_LMT_TH, ANC_LIMITER_TT_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_25C |= CODEC_CODEC_IIR1_LMT_TH_UPDATE;

    codec->REG_300 = SET_BITFIELD(codec->REG_300, CODEC_CODEC_IIR1_LMT_LA_DELAY, ANC_LIMITER_TT_ATTACK_DELAY);
#else
    codec->REG_24C |= CODEC_CODEC_IIR1_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_tt_iir_coefs0_l[i].a1 = 0;
        anc_tt_iir_coefs0_l[i].a2 = 0;
        anc_tt_iir_coefs0_l[i].b0 = 0;
        anc_tt_iir_coefs0_l[i].b1 = 0;
        anc_tt_iir_coefs0_l[i].b2 = 0;

        anc_tt_iir_coefs1_l[i].a1 = 0;
        anc_tt_iir_coefs1_l[i].a2 = 0;
        anc_tt_iir_coefs1_l[i].b0 = 0;
        anc_tt_iir_coefs1_l[i].b1 = 0;
        anc_tt_iir_coefs1_l[i].b2 =  0;
    }

    codec->REG_24C &= ~CODEC_CODEC_IIR1_BYPASS;
    codec->REG_24C = SET_BITFIELD(codec->REG_24C, CODEC_CODEC_IIR1_COUNT, IIR_TT_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR1);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_1);
#else
    codec->REG_24C |= CODEC_CODEC_IIR1_AUTO_STOP;
    codec->REG_24C |= CODEC_CODEC_IIR1_IIRA_ENABLE;
    codec->REG_24C |= CODEC_CODEC_IIR1_IIRB_ENABLE;
    codec->REG_24C |= CODEC_CODEC_IIR1_ENABLE;
#endif

    iir1_coef_using = 0;
}
#endif

static void anc_iir4_init(void)
{
    uint32_t iir_clk_value;

    //enable iir2 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR4;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_4);
    codec->REG_680 |= CODEC_CODEC_IIR4_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_4);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_4);
#else
    codec->REG_680 &= ~CODEC_CODEC_IIR4_ENABLE;
    codec->REG_680 &= ~CODEC_CODEC_IIR4_IIRA_ENABLE;
    codec->REG_680 &= ~CODEC_CODEC_IIR4_IIRB_ENABLE;
    codec->REG_680 &= ~CODEC_CODEC_IIR4_COEF_SWAP;
    codec->REG_680 &= ~CODEC_CODEC_IIR4_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_fb;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_fb = iir_coef_gain_ramp_fb_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_fb = iir_coef_gain_ramp_fb_normal;
    }
    anc_gain_fb_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp_fb.coef_a[1];
    anc_gain_fb_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp_fb.coef_a[2];
    anc_gain_fb_iir_coefs0_l[0].b0 = iir_coef_gain_ramp_fb.coef_b[0];
    anc_gain_fb_iir_coefs0_l[0].b1 = iir_coef_gain_ramp_fb.coef_b[1];
    anc_gain_fb_iir_coefs0_l[0].b2 = iir_coef_gain_ramp_fb.coef_b[2];

    anc_gain_fb_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp_fb.coef_a[1];
    anc_gain_fb_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp_fb.coef_a[2];
    anc_gain_fb_iir_coefs1_l[0].b0 = iir_coef_gain_ramp_fb.coef_b[0];
    anc_gain_fb_iir_coefs1_l[0].b1 = iir_coef_gain_ramp_fb.coef_b[1];
    anc_gain_fb_iir_coefs1_l[0].b2 = iir_coef_gain_ramp_fb.coef_b[2];

    codec->REG_680 &= ~CODEC_CODEC_IIR4_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_680 &= ~CODEC_CODEC_IIR4_GAINUSE_EXT_BYPASS;

    codec->REG_25C &= ~CODEC_CODEC_IIR4_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FB)
    anc_limiter_fb_iir_coefs0_l[0].a1 = -iir_coef_limiter_attack_fb.coef_a[1];
    anc_limiter_fb_iir_coefs0_l[0].a2 = -iir_coef_limiter_attack_fb.coef_a[2];
    anc_limiter_fb_iir_coefs0_l[0].b0 = iir_coef_limiter_attack_fb.coef_b[0];
    anc_limiter_fb_iir_coefs0_l[0].b1 = iir_coef_limiter_attack_fb.coef_b[1];
    anc_limiter_fb_iir_coefs0_l[0].b2 = iir_coef_limiter_attack_fb.coef_b[2];

    anc_limiter_fb_iir_coefs0_l[1].a1 = -iir_coef_limiter_release_fb.coef_a[1];
    anc_limiter_fb_iir_coefs0_l[1].a2 = -iir_coef_limiter_release_fb.coef_a[2];
    anc_limiter_fb_iir_coefs0_l[1].b0 = iir_coef_limiter_release_fb.coef_b[0];
    anc_limiter_fb_iir_coefs0_l[1].b1 = iir_coef_limiter_release_fb.coef_b[1];
    anc_limiter_fb_iir_coefs0_l[1].b2 = iir_coef_limiter_release_fb.coef_b[2];

    anc_limiter_fb_iir_coefs1_l[0].a1 = -iir_coef_limiter_attack_fb.coef_a[1];
    anc_limiter_fb_iir_coefs1_l[0].a2 = -iir_coef_limiter_attack_fb.coef_a[2];
    anc_limiter_fb_iir_coefs1_l[0].b0 = iir_coef_limiter_attack_fb.coef_b[0];
    anc_limiter_fb_iir_coefs1_l[0].b1 = iir_coef_limiter_attack_fb.coef_b[1];
    anc_limiter_fb_iir_coefs1_l[0].b2 = iir_coef_limiter_attack_fb.coef_b[2];

    anc_limiter_fb_iir_coefs1_l[1].a1 = -iir_coef_limiter_release_fb.coef_a[1];
    anc_limiter_fb_iir_coefs1_l[1].a2 = -iir_coef_limiter_release_fb.coef_a[2];
    anc_limiter_fb_iir_coefs1_l[1].b0 = iir_coef_limiter_release_fb.coef_b[0];
    anc_limiter_fb_iir_coefs1_l[1].b1 = iir_coef_limiter_release_fb.coef_b[1];
    anc_limiter_fb_iir_coefs1_l[1].b2 = iir_coef_limiter_release_fb.coef_b[2];

    fb_limiter_att_l_old=iir_coef_limiter_attack_fb;
    fb_limiter_rls_l_old=iir_coef_limiter_release_fb;

//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_680 |= CODEC_CODEC_IIR4_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_680 &= ~CODEC_CODEC_IIR4_LMT_BYPASS;
    }

    //update the threshold, 0dB: 0x7fffff
    codec->REG_25C &= ~CODEC_CODEC_IIR4_LMT_TH_UPDATE;
    codec->REG_32C = SET_BITFIELD(codec->REG_32C, CODEC_CODEC_IIR4_LMT_TH, ANC_LIMITER_FB_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_25C |= CODEC_CODEC_IIR4_LMT_TH_UPDATE;

    codec->REG_304 = SET_BITFIELD(codec->REG_304, CODEC_CODEC_IIR4_LMT_LA_DELAY, ANC_LIMITER_FB_ATTACK_DELAY);
#else
    codec->REG_680 |= CODEC_CODEC_IIR4_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_fb_iir_coefs0_l[i].a1 = 0;
        anc_fb_iir_coefs0_l[i].a2 = 0;
        anc_fb_iir_coefs0_l[i].b0 = 0;
        anc_fb_iir_coefs0_l[i].b1 = 0;
        anc_fb_iir_coefs0_l[i].b2 = 0;

        anc_fb_iir_coefs1_l[i].a1 = 0;
        anc_fb_iir_coefs1_l[i].a2 = 0;
        anc_fb_iir_coefs1_l[i].b0 = 0;
        anc_fb_iir_coefs1_l[i].b1 = 0;
        anc_fb_iir_coefs1_l[i].b2 = 0;
    }

    codec->REG_680 &= ~CODEC_CODEC_IIR4_BYPASS;
    codec->REG_680 = SET_BITFIELD(codec->REG_680, CODEC_CODEC_IIR4_COUNT, IIR_FB_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR4);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_4);
#else
    codec->REG_680 |= CODEC_CODEC_IIR4_AUTO_STOP;
    codec->REG_680 |= CODEC_CODEC_IIR4_IIRA_ENABLE;
    codec->REG_680 |= CODEC_CODEC_IIR4_IIRB_ENABLE;
    codec->REG_680 |= CODEC_CODEC_IIR4_ENABLE;
#endif

    iir4_coef_using = 0;
}

static void anc_iir11_init(void)
{
    uint32_t iir_clk_value;

    //enable iir2 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR11;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_11);
    codec->REG_92C |= CODEC_CODEC_IIR11_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_11);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_11);
#else
    codec->REG_92C &= ~CODEC_CODEC_IIR11_ENABLE;
    codec->REG_92C &= ~CODEC_CODEC_IIR11_IIRA_ENABLE;
    codec->REG_92C &= ~CODEC_CODEC_IIR11_IIRB_ENABLE;
    codec->REG_92C &= ~CODEC_CODEC_IIR11_COEF_SWAP;
    codec->REG_92C &= ~CODEC_CODEC_IIR11_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_fb1;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_fb1 = iir_coef_gain_ramp_fb1_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_fb1 = iir_coef_gain_ramp_fb1_normal;
    }
    anc_gain_fb1_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp_fb1.coef_a[1];
    anc_gain_fb1_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp_fb1.coef_a[2];
    anc_gain_fb1_iir_coefs0_l[0].b0 = iir_coef_gain_ramp_fb1.coef_b[0];
    anc_gain_fb1_iir_coefs0_l[0].b1 = iir_coef_gain_ramp_fb1.coef_b[1];
    anc_gain_fb1_iir_coefs0_l[0].b2 = iir_coef_gain_ramp_fb1.coef_b[2];

    anc_gain_fb1_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp_fb1.coef_a[1];
    anc_gain_fb1_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp_fb1.coef_a[2];
    anc_gain_fb1_iir_coefs1_l[0].b0 = iir_coef_gain_ramp_fb1.coef_b[0];
    anc_gain_fb1_iir_coefs1_l[0].b1 = iir_coef_gain_ramp_fb1.coef_b[1];
    anc_gain_fb1_iir_coefs1_l[0].b2 = iir_coef_gain_ramp_fb1.coef_b[2];

    codec->REG_92C &= ~CODEC_CODEC_IIR11_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_92C &= ~CODEC_CODEC_IIR11_GAINUSE_EXT_BYPASS;

    codec->REG_948 &= ~CODEC_CODEC_IIR11_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FB1)
    anc_limiter_fb1_iir_coefs0_l[0].a1 = -iir_coef_limiter_attack_fb1.coef_a[1];
    anc_limiter_fb1_iir_coefs0_l[0].a2 = -iir_coef_limiter_attack_fb1.coef_a[2];
    anc_limiter_fb1_iir_coefs0_l[0].b0 = iir_coef_limiter_attack_fb1.coef_b[0];
    anc_limiter_fb1_iir_coefs0_l[0].b1 = iir_coef_limiter_attack_fb1.coef_b[1];
    anc_limiter_fb1_iir_coefs0_l[0].b2 = iir_coef_limiter_attack_fb1.coef_b[2];

    anc_limiter_fb1_iir_coefs0_l[1].a1 = -iir_coef_limiter_release_fb1.coef_a[1];
    anc_limiter_fb1_iir_coefs0_l[1].a2 = -iir_coef_limiter_release_fb1.coef_a[2];
    anc_limiter_fb1_iir_coefs0_l[1].b0 = iir_coef_limiter_release_fb1.coef_b[0];
    anc_limiter_fb1_iir_coefs0_l[1].b1 = iir_coef_limiter_release_fb1.coef_b[1];
    anc_limiter_fb1_iir_coefs0_l[1].b2 = iir_coef_limiter_release_fb1.coef_b[2];

    anc_limiter_fb1_iir_coefs1_l[0].a1 = -iir_coef_limiter_attack_fb1.coef_a[1];
    anc_limiter_fb1_iir_coefs1_l[0].a2 = -iir_coef_limiter_attack_fb1.coef_a[2];
    anc_limiter_fb1_iir_coefs1_l[0].b0 = iir_coef_limiter_attack_fb1.coef_b[0];
    anc_limiter_fb1_iir_coefs1_l[0].b1 = iir_coef_limiter_attack_fb1.coef_b[1];
    anc_limiter_fb1_iir_coefs1_l[0].b2 = iir_coef_limiter_attack_fb1.coef_b[2];

    anc_limiter_fb1_iir_coefs1_l[1].a1 = -iir_coef_limiter_release_fb1.coef_a[1];
    anc_limiter_fb1_iir_coefs1_l[1].a2 = -iir_coef_limiter_release_fb1.coef_a[2];
    anc_limiter_fb1_iir_coefs1_l[1].b0 = iir_coef_limiter_release_fb1.coef_b[0];
    anc_limiter_fb1_iir_coefs1_l[1].b1 = iir_coef_limiter_release_fb1.coef_b[1];
    anc_limiter_fb1_iir_coefs1_l[1].b2 = iir_coef_limiter_release_fb1.coef_b[2];

    fb1_limiter_att_l_old=iir_coef_limiter_attack_fb1;
    fb1_limiter_rls_l_old=iir_coef_limiter_release_fb1;

//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_92C |= CODEC_CODEC_IIR11_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_92C &= ~CODEC_CODEC_IIR11_LMT_BYPASS;
    }

    //update the threshold, 0dB: 0x7fffff
    codec->REG_948 &= ~CODEC_CODEC_IIR11_LMT_TH_UPDATE;
    codec->REG_A2C = SET_BITFIELD(codec->REG_A2C, CODEC_CODEC_IIR11_LMT_TH, ANC_LIMITER_FB1_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR11_LMT_TH_UPDATE;

    codec->REG_9EC = SET_BITFIELD(codec->REG_9EC, CODEC_CODEC_IIR11_LMT_LA_DELAY, ANC_LIMITER_FB1_ATTACK_DELAY);
#else
    codec->REG_92C |= CODEC_CODEC_IIR11_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_fb1_iir_coefs0_l[i].a1 = 0;
        anc_fb1_iir_coefs0_l[i].a2 = 0;
        anc_fb1_iir_coefs0_l[i].b0 = 0;
        anc_fb1_iir_coefs0_l[i].b1 = 0;
        anc_fb1_iir_coefs0_l[i].b2 = 0;

        anc_fb1_iir_coefs1_l[i].a1 = 0;
        anc_fb1_iir_coefs1_l[i].a2 = 0;
        anc_fb1_iir_coefs1_l[i].b0 = 0;
        anc_fb1_iir_coefs1_l[i].b1 = 0;
        anc_fb1_iir_coefs1_l[i].b2 = 0;
    }

    codec->REG_92C &= ~CODEC_CODEC_IIR11_BYPASS;
    codec->REG_92C = SET_BITFIELD(codec->REG_92C, CODEC_CODEC_IIR11_COUNT, IIR_FB1_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR11);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_11);
#else
    codec->REG_92C |= CODEC_CODEC_IIR11_AUTO_STOP;
    codec->REG_92C |= CODEC_CODEC_IIR11_IIRA_ENABLE;
    codec->REG_92C |= CODEC_CODEC_IIR11_IIRB_ENABLE;
    codec->REG_92C |= CODEC_CODEC_IIR11_ENABLE;
#endif

    iir11_coef_using = 0;
}

#if defined(AUDIO_ANC_FB_MC_HW)
static POSSIBLY_UNUSED void anc_iir5_init(void)
{
    uint32_t iir_clk_value;

    //enable iir2 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR5;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_5);
    codec->REG_684 |= CODEC_CODEC_IIR5_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_5);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_5);
#else
    codec->REG_684 &= ~CODEC_CODEC_IIR5_ENABLE;
    codec->REG_684 &= ~CODEC_CODEC_IIR5_IIRA_ENABLE;
    codec->REG_684 &= ~CODEC_CODEC_IIR5_IIRB_ENABLE;
    codec->REG_684 &= ~CODEC_CODEC_IIR5_COEF_SWAP;
    codec->REG_684 &= ~CODEC_CODEC_IIR5_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_mc;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_mc = iir_coef_gain_ramp_mc_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_mc = iir_coef_gain_ramp_mc_normal;
    }
    anc_gain_mc_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp_mc.coef_a[1];
    anc_gain_mc_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp_mc.coef_a[2];
    anc_gain_mc_iir_coefs0_l[0].b0 = iir_coef_gain_ramp_mc.coef_b[0];
    anc_gain_mc_iir_coefs0_l[0].b1 = iir_coef_gain_ramp_mc.coef_b[1];
    anc_gain_mc_iir_coefs0_l[0].b2 = iir_coef_gain_ramp_mc.coef_b[2];

    anc_gain_mc_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp_mc.coef_a[1];
    anc_gain_mc_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp_mc.coef_a[2];
    anc_gain_mc_iir_coefs1_l[0].b0 = iir_coef_gain_ramp_mc.coef_b[0];
    anc_gain_mc_iir_coefs1_l[0].b1 = iir_coef_gain_ramp_mc.coef_b[1];
    anc_gain_mc_iir_coefs1_l[0].b2 = iir_coef_gain_ramp_mc.coef_b[2];

    codec->REG_684 &= ~CODEC_CODEC_IIR5_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_684 &= ~CODEC_CODEC_IIR5_GAINUSE_EXT_BYPASS;

    codec->REG_25C &= ~CODEC_CODEC_IIR5_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_MC)
    anc_limiter_mc_iir_coefs0_l[0].a1 = -iir_coef_limiter_attack_mc.coef_a[1];
    anc_limiter_mc_iir_coefs0_l[0].a2 = -iir_coef_limiter_attack_mc.coef_a[2];
    anc_limiter_mc_iir_coefs0_l[0].b0 = iir_coef_limiter_attack_mc.coef_b[0];
    anc_limiter_mc_iir_coefs0_l[0].b1 = iir_coef_limiter_attack_mc.coef_b[1];
    anc_limiter_mc_iir_coefs0_l[0].b2 = iir_coef_limiter_attack_mc.coef_b[2];

    anc_limiter_mc_iir_coefs0_l[1].a1 = -iir_coef_limiter_release_mc.coef_a[1];
    anc_limiter_mc_iir_coefs0_l[1].a2 =-iir_coef_limiter_release_mc.coef_a[2];
    anc_limiter_mc_iir_coefs0_l[1].b0 = iir_coef_limiter_release_mc.coef_b[0];
    anc_limiter_mc_iir_coefs0_l[1].b1 = iir_coef_limiter_release_mc.coef_b[1];
    anc_limiter_mc_iir_coefs0_l[1].b2 = iir_coef_limiter_release_mc.coef_b[2];

    anc_limiter_mc_iir_coefs1_l[0].a1 = -iir_coef_limiter_attack_mc.coef_a[1];
    anc_limiter_mc_iir_coefs1_l[0].a2 = -iir_coef_limiter_attack_mc.coef_a[2];
    anc_limiter_mc_iir_coefs1_l[0].b0 = iir_coef_limiter_attack_mc.coef_b[0];
    anc_limiter_mc_iir_coefs1_l[0].b1 = iir_coef_limiter_attack_mc.coef_b[1];
    anc_limiter_mc_iir_coefs1_l[0].b2 = iir_coef_limiter_attack_mc.coef_b[2];

    anc_limiter_mc_iir_coefs1_l[1].a1 = -iir_coef_limiter_release_mc.coef_a[1];
    anc_limiter_mc_iir_coefs1_l[1].a2 = -iir_coef_limiter_release_mc.coef_a[2];
    anc_limiter_mc_iir_coefs1_l[1].b0 = iir_coef_limiter_release_mc.coef_b[0];
    anc_limiter_mc_iir_coefs1_l[1].b1 = iir_coef_limiter_release_mc.coef_b[1];
    anc_limiter_mc_iir_coefs1_l[1].b2 = iir_coef_limiter_release_mc.coef_b[2];

    mc_limiter_att_l_old=iir_coef_limiter_attack_mc;
    mc_limiter_rls_l_old=iir_coef_limiter_release_mc;


//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_684 |= CODEC_CODEC_IIR5_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_684 &= ~CODEC_CODEC_IIR5_LMT_BYPASS;
    }

    //update the threshold, 0dB: 0x7fffff
    codec->REG_25C &= ~CODEC_CODEC_IIR5_LMT_TH_UPDATE;
    codec->REG_330 = SET_BITFIELD(codec->REG_330, CODEC_CODEC_IIR5_LMT_TH, ANC_LIMITER_MC_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_25C |= CODEC_CODEC_IIR5_LMT_TH_UPDATE;

    codec->REG_304 = SET_BITFIELD(codec->REG_304, CODEC_CODEC_IIR5_LMT_LA_DELAY, ANC_LIMITER_MC_ATTACK_DELAY);
#else
    codec->REG_684 |= CODEC_CODEC_IIR5_LMT_BYPASS;
#endif

    for (int i = 0;i < IIR_COUNTER; i++) {
        anc_mc_iir_coefs0_l[i].a1 = 0;
        anc_mc_iir_coefs0_l[i].a2 = 0;
        anc_mc_iir_coefs0_l[i].b0 = 0;
        anc_mc_iir_coefs0_l[i].b1 = 0;
        anc_mc_iir_coefs0_l[i].b2 = 0;

        anc_mc_iir_coefs1_l[i].a1 = 0;
        anc_mc_iir_coefs1_l[i].a2 = 0;
        anc_mc_iir_coefs1_l[i].b0 = 0;
        anc_mc_iir_coefs1_l[i].b1 = 0;
        anc_mc_iir_coefs1_l[i].b2 = 0;
    }

    codec->REG_684 &= ~CODEC_CODEC_IIR5_BYPASS;
    codec->REG_684 = SET_BITFIELD(codec->REG_684, CODEC_CODEC_IIR5_COUNT, IIR_MC_COUNTER);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_5);
#else
    codec->REG_684 |= CODEC_CODEC_IIR5_AUTO_STOP;
    codec->REG_684 |= CODEC_CODEC_IIR5_IIRA_ENABLE;
    codec->REG_684 |= CODEC_CODEC_IIR5_IIRB_ENABLE;
    codec->REG_684 |= CODEC_CODEC_IIR5_ENABLE;
#endif

    iir5_coef_using = 0;
}
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
static POSSIBLY_UNUSED void anc_iir16_init(void)
{
    uint32_t iir_clk_value;

    //enable iir2 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR16;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_16);
    codec->REG_940 |= CODEC_CODEC_IIR16_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_16);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_16);
#else
    codec->REG_940 &= ~CODEC_CODEC_IIR16_ENABLE;
    codec->REG_940 &= ~CODEC_CODEC_IIR16_IIRA_ENABLE;
    codec->REG_940 &= ~CODEC_CODEC_IIR16_IIRB_ENABLE;
    codec->REG_940 &= ~CODEC_CODEC_IIR16_COEF_SWAP;
    codec->REG_940 &= ~CODEC_CODEC_IIR16_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_mc1;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_mc1 = iir_coef_gain_ramp_mc1_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_mc1 = iir_coef_gain_ramp_mc1_normal;
    }
    anc_gain_mc1_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp_mc1.coef_a[1];
    anc_gain_mc1_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp_mc1.coef_a[2];
    anc_gain_mc1_iir_coefs0_l[0].b0 = iir_coef_gain_ramp_mc1.coef_b[0];
    anc_gain_mc1_iir_coefs0_l[0].b1 = iir_coef_gain_ramp_mc1.coef_b[1];
    anc_gain_mc1_iir_coefs0_l[0].b2 = iir_coef_gain_ramp_mc1.coef_b[2];

    anc_gain_mc1_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp_mc1.coef_a[1];
    anc_gain_mc1_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp_mc1.coef_a[2];
    anc_gain_mc1_iir_coefs1_l[0].b0 = iir_coef_gain_ramp_mc1.coef_b[0];
    anc_gain_mc1_iir_coefs1_l[0].b1 = iir_coef_gain_ramp_mc1.coef_b[1];
    anc_gain_mc1_iir_coefs1_l[0].b2 = iir_coef_gain_ramp_mc1.coef_b[2];

    codec->REG_940 &= ~CODEC_CODEC_IIR16_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_940 &= ~CODEC_CODEC_IIR16_GAINUSE_EXT_BYPASS;

    codec->REG_948 &= ~CODEC_CODEC_IIR16_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_MC1)
    anc_limiter_mc1_iir_coefs0_l[0].a1 = -iir_coef_limiter_attack_mc1.coef_a[1];
    anc_limiter_mc1_iir_coefs0_l[0].a2 = -iir_coef_limiter_attack_mc1.coef_a[2];
    anc_limiter_mc1_iir_coefs0_l[0].b0 = iir_coef_limiter_attack_mc1.coef_b[0];
    anc_limiter_mc1_iir_coefs0_l[0].b1 = iir_coef_limiter_attack_mc1.coef_b[1];
    anc_limiter_mc1_iir_coefs0_l[0].b2 = iir_coef_limiter_attack_mc1.coef_b[2];

    anc_limiter_mc1_iir_coefs0_l[1].a1 = -iir_coef_limiter_release_mc1.coef_a[1];
    anc_limiter_mc1_iir_coefs0_l[1].a2 =-iir_coef_limiter_release_mc1.coef_a[2];
    anc_limiter_mc1_iir_coefs0_l[1].b0 = iir_coef_limiter_release_mc1.coef_b[0];
    anc_limiter_mc1_iir_coefs0_l[1].b1 = iir_coef_limiter_release_mc1.coef_b[1];
    anc_limiter_mc1_iir_coefs0_l[1].b2 = iir_coef_limiter_release_mc1.coef_b[2];

    anc_limiter_mc1_iir_coefs1_l[0].a1 = -iir_coef_limiter_attack_mc1.coef_a[1];
    anc_limiter_mc1_iir_coefs1_l[0].a2 = -iir_coef_limiter_attack_mc1.coef_a[2];
    anc_limiter_mc1_iir_coefs1_l[0].b0 = iir_coef_limiter_attack_mc1.coef_b[0];
    anc_limiter_mc1_iir_coefs1_l[0].b1 = iir_coef_limiter_attack_mc1.coef_b[1];
    anc_limiter_mc1_iir_coefs1_l[0].b2 = iir_coef_limiter_attack_mc1.coef_b[2];

    anc_limiter_mc1_iir_coefs1_l[1].a1 = -iir_coef_limiter_release_mc1.coef_a[1];
    anc_limiter_mc1_iir_coefs1_l[1].a2 = -iir_coef_limiter_release_mc1.coef_a[2];
    anc_limiter_mc1_iir_coefs1_l[1].b0 = iir_coef_limiter_release_mc1.coef_b[0];
    anc_limiter_mc1_iir_coefs1_l[1].b1 = iir_coef_limiter_release_mc1.coef_b[1];
    anc_limiter_mc1_iir_coefs1_l[1].b2 = iir_coef_limiter_release_mc1.coef_b[2];

    mc1_limiter_att_l_old=iir_coef_limiter_attack_mc1;
    mc1_limiter_rls_l_old=iir_coef_limiter_release_mc1;


//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_940 |= CODEC_CODEC_IIR16_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_940 &= ~CODEC_CODEC_IIR16_LMT_BYPASS;
    }

    //update the threshold, 0dB: 0x7fffff
    codec->REG_948 &= ~CODEC_CODEC_IIR16_LMT_TH_UPDATE;
    codec->REG_A40 = SET_BITFIELD(codec->REG_A40, CODEC_CODEC_IIR16_LMT_TH, ANC_LIMITER_MC1_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR16_LMT_TH_UPDATE;

    codec->REG_9F4 = SET_BITFIELD(codec->REG_9F4, CODEC_CODEC_IIR16_LMT_LA_DELAY, ANC_LIMITER_MC1_ATTACK_DELAY);
#else
    codec->REG_940 |= CODEC_CODEC_IIR16_LMT_BYPASS;
#endif

    for (int i = 0;i < IIR_COUNTER; i++) {
        anc_mc1_iir_coefs0_l[i].a1 = 0;
        anc_mc1_iir_coefs0_l[i].a2 = 0;
        anc_mc1_iir_coefs0_l[i].b0 = 0;
        anc_mc1_iir_coefs0_l[i].b1 = 0;
        anc_mc1_iir_coefs0_l[i].b2 = 0;

        anc_mc1_iir_coefs1_l[i].a1 = 0;
        anc_mc1_iir_coefs1_l[i].a2 = 0;
        anc_mc1_iir_coefs1_l[i].b0 = 0;
        anc_mc1_iir_coefs1_l[i].b1 = 0;
        anc_mc1_iir_coefs1_l[i].b2 = 0;
    }

    codec->REG_940 &= ~CODEC_CODEC_IIR16_BYPASS;
    codec->REG_940 = SET_BITFIELD(codec->REG_940, CODEC_CODEC_IIR16_COUNT, IIR_MC1_COUNTER);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_16);
#else
    codec->REG_940 |= CODEC_CODEC_IIR16_AUTO_STOP;
    codec->REG_940 |= CODEC_CODEC_IIR16_IIRA_ENABLE;
    codec->REG_940 |= CODEC_CODEC_IIR16_IIRB_ENABLE;
    codec->REG_940 |= CODEC_CODEC_IIR16_ENABLE;
#endif

    iir16_coef_using = 0;
}
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
static void anc_iir2_init(void)
{
    uint32_t iir_clk_value;

#if defined(ANC_LIMITER_FF) || defined(SPKCALIB_LIMITER)
    anc_iir_coefs  iir_coef_attack_limiter;
    anc_iir_coefs  iir_coef_release_limiter;
#endif

#if defined(SPKCALIB_LIMITER)
    iir_coef_attack_limiter=iir_coef_limiter_attack_spkcalib;
    iir_coef_release_limiter=iir_coef_limiter_release_spkcalib;
#elif defined(ANC_LIMITER_FF)
    iir_coef_attack_limiter=iir_coef_limiter_attack_ff;
    iir_coef_release_limiter=iir_coef_limiter_release_ff;
#endif

    //enable iir2 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR2;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_2);
    codec->REG_250 |= CODEC_CODEC_IIR2_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_2);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_2);
#else

    anc_iir_coefs  iir_coef_gain_ramp_ff;
#if defined(AUDIO_ANC_SPKCALIB_HW)
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_ff = iir_coef_gain_ramp_spkcalib_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_ff = iir_coef_gain_ramp_spkcalib_normal;
    }
#else
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_ff = iir_coef_gain_ramp_ff_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_ff = iir_coef_gain_ramp_ff_normal;
    }
#endif
    codec->REG_250 &= ~CODEC_CODEC_IIR2_ENABLE;
    codec->REG_250 &= ~CODEC_CODEC_IIR2_IIRA_ENABLE;
    codec->REG_250 &= ~CODEC_CODEC_IIR2_IIRB_ENABLE;
    codec->REG_250 &= ~CODEC_CODEC_IIR2_COEF_SWAP;
    codec->REG_250 &= ~CODEC_CODEC_IIR2_AUTO_STOP;

    anc_gain_ff_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp_ff.coef_a[1];
    anc_gain_ff_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp_ff.coef_a[2];
    anc_gain_ff_iir_coefs0_r[0].b0 = iir_coef_gain_ramp_ff.coef_b[0];
    anc_gain_ff_iir_coefs0_r[0].b1 = iir_coef_gain_ramp_ff.coef_b[1];
    anc_gain_ff_iir_coefs0_r[0].b2 = iir_coef_gain_ramp_ff.coef_b[2];

    anc_gain_ff_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp_ff.coef_a[1];
    anc_gain_ff_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp_ff.coef_a[2];
    anc_gain_ff_iir_coefs1_r[0].b0 = iir_coef_gain_ramp_ff.coef_b[0];
    anc_gain_ff_iir_coefs1_r[0].b1 = iir_coef_gain_ramp_ff.coef_b[1];
    anc_gain_ff_iir_coefs1_r[0].b2 = iir_coef_gain_ramp_ff.coef_b[2];

    codec->REG_250 &= ~CODEC_CODEC_IIR2_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_250 &= ~CODEC_CODEC_IIR2_GAINUSE_EXT_BYPASS;
    codec->REG_25C &= ~CODEC_CODEC_IIR2_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FF) || defined(SPKCALIB_LIMITER)
    anc_limiter_ff_iir_coefs0_r[0].a1 = -iir_coef_attack_limiter.coef_a[1];
    anc_limiter_ff_iir_coefs0_r[0].a2 = -iir_coef_attack_limiter.coef_a[2];
    anc_limiter_ff_iir_coefs0_r[0].b0 = iir_coef_attack_limiter.coef_b[0];
    anc_limiter_ff_iir_coefs0_r[0].b1 = iir_coef_attack_limiter.coef_b[1];
    anc_limiter_ff_iir_coefs0_r[0].b2 = iir_coef_attack_limiter.coef_b[2];

    anc_limiter_ff_iir_coefs0_r[1].a1 = -iir_coef_release_limiter.coef_a[1];
    anc_limiter_ff_iir_coefs0_r[1].a2 = -iir_coef_release_limiter.coef_a[2];
    anc_limiter_ff_iir_coefs0_r[1].b0 = iir_coef_release_limiter.coef_b[0];
    anc_limiter_ff_iir_coefs0_r[1].b1 = iir_coef_release_limiter.coef_b[1];
    anc_limiter_ff_iir_coefs0_r[1].b2 = iir_coef_release_limiter.coef_b[2];

    anc_limiter_ff_iir_coefs1_r[0].a1 = -iir_coef_attack_limiter.coef_a[1];
    anc_limiter_ff_iir_coefs1_r[0].a2 = -iir_coef_attack_limiter.coef_a[2];
    anc_limiter_ff_iir_coefs1_r[0].b0 = iir_coef_attack_limiter.coef_b[0];
    anc_limiter_ff_iir_coefs1_r[0].b1 = iir_coef_attack_limiter.coef_b[1];
    anc_limiter_ff_iir_coefs1_r[0].b2 = iir_coef_attack_limiter.coef_b[2];

    anc_limiter_ff_iir_coefs1_r[1].a1 = -iir_coef_release_limiter.coef_a[1];
    anc_limiter_ff_iir_coefs1_r[1].a2 = -iir_coef_release_limiter.coef_a[2];
    anc_limiter_ff_iir_coefs1_r[1].b0 = iir_coef_release_limiter.coef_b[0];
    anc_limiter_ff_iir_coefs1_r[1].b1 = iir_coef_release_limiter.coef_b[1];
    anc_limiter_ff_iir_coefs1_r[1].b2 = iir_coef_release_limiter.coef_b[2];

    ff_limiter_att_r_old=iir_coef_limiter_attack_ff;
    ff_limiter_rls_r_old=iir_coef_limiter_release_ff;
#endif

#if defined(ANC_LIMITER_FF) || defined(SPKCALIB_LIMITER)
    codec->REG_250 &= ~CODEC_CODEC_IIR2_LMT_BYPASS;

    //update the threshold
    codec->REG_25C &= ~CODEC_CODEC_IIR2_LMT_TH_UPDATE;
    codec->REG_324 = SET_BITFIELD(codec->REG_324, CODEC_CODEC_IIR2_LMT_TH, ANC_LIMITER_FF_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_25C |= CODEC_CODEC_IIR2_LMT_TH_UPDATE;

    codec->REG_300 = SET_BITFIELD(codec->REG_300, CODEC_CODEC_IIR2_LMT_LA_DELAY, ANC_LIMITER_FF_ATTACK_DELAY);
#else
    codec->REG_250 |= CODEC_CODEC_IIR2_LMT_BYPASS;
#endif

    for (int i = 0;i < IIR_COUNTER; i++) {
        anc_ff_iir_coefs0_r[i].a1=0;
        anc_ff_iir_coefs0_r[i].a2=0;
        anc_ff_iir_coefs0_r[i].b0=0;
        anc_ff_iir_coefs0_r[i].b1=0;
        anc_ff_iir_coefs0_r[i].b2=0;

        anc_ff_iir_coefs1_r[i].a1=0;
        anc_ff_iir_coefs1_r[i].a2=0;
        anc_ff_iir_coefs1_r[i].b0=0;
        anc_ff_iir_coefs1_r[i].b1=0;
        anc_ff_iir_coefs1_r[i].b2=0;
    }

    codec->REG_250 &= ~CODEC_CODEC_IIR2_BYPASS;
    codec->REG_250 = SET_BITFIELD(codec->REG_250, CODEC_CODEC_IIR2_COUNT, IIR_FF_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR2);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_2);
#else
    codec->REG_250 |= CODEC_CODEC_IIR2_AUTO_STOP;
    codec->REG_250 |= CODEC_CODEC_IIR2_IIRA_ENABLE;
    codec->REG_250 |= CODEC_CODEC_IIR2_IIRB_ENABLE;
    codec->REG_250 |= CODEC_CODEC_IIR2_ENABLE;
#endif

    iir2_coef_using = 0;
}

static void anc_iir12_init(void)
{
    uint32_t iir_clk_value;

    //enable iir12 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR12;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_12);
    codec->REG_930 |= CODEC_CODEC_IIR12_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_12);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_12);
#else

    anc_iir_coefs  iir_coef_gain_ramp_ff1;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_ff1 = iir_coef_gain_ramp_ff1_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_ff1 = iir_coef_gain_ramp_ff1_normal;
    }

    codec->REG_930 &= ~CODEC_CODEC_IIR12_ENABLE;
    codec->REG_930 &= ~CODEC_CODEC_IIR12_IIRA_ENABLE;
    codec->REG_930 &= ~CODEC_CODEC_IIR12_IIRB_ENABLE;
    codec->REG_930 &= ~CODEC_CODEC_IIR12_COEF_SWAP;
    codec->REG_930 &= ~CODEC_CODEC_IIR12_AUTO_STOP;

    anc_gain_ff1_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp_ff1.coef_a[1];
    anc_gain_ff1_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp_ff1.coef_a[2];
    anc_gain_ff1_iir_coefs0_r[0].b0 = iir_coef_gain_ramp_ff1.coef_b[0];
    anc_gain_ff1_iir_coefs0_r[0].b1 = iir_coef_gain_ramp_ff1.coef_b[1];
    anc_gain_ff1_iir_coefs0_r[0].b2 = iir_coef_gain_ramp_ff1.coef_b[2];

    anc_gain_ff1_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp_ff1.coef_a[1];
    anc_gain_ff1_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp_ff1.coef_a[2];
    anc_gain_ff1_iir_coefs1_r[0].b0 = iir_coef_gain_ramp_ff1.coef_b[0];
    anc_gain_ff1_iir_coefs1_r[0].b1 = iir_coef_gain_ramp_ff1.coef_b[1];
    anc_gain_ff1_iir_coefs1_r[0].b2 = iir_coef_gain_ramp_ff1.coef_b[2];

    codec->REG_930 &= ~CODEC_CODEC_IIR12_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_930 &= ~CODEC_CODEC_IIR12_GAINUSE_EXT_BYPASS;
    codec->REG_948 &= ~CODEC_CODEC_IIR12_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FF1)
    anc_limiter_ff1_iir_coefs0_r[0].a1 = -iir_coef_limiter_attack_ff1.coef_a[1];
    anc_limiter_ff1_iir_coefs0_r[0].a2 = -iir_coef_limiter_attack_ff1.coef_a[2];
    anc_limiter_ff1_iir_coefs0_r[0].b0 = iir_coef_limiter_attack_ff1.coef_b[0];
    anc_limiter_ff1_iir_coefs0_r[0].b1 = iir_coef_limiter_attack_ff1.coef_b[1];
    anc_limiter_ff1_iir_coefs0_r[0].b2 = iir_coef_limiter_attack_ff1.coef_b[2];

    anc_limiter_ff1_iir_coefs0_r[1].a1 = -iir_coef_limiter_release_ff1.coef_a[1];
    anc_limiter_ff1_iir_coefs0_r[1].a2 = -iir_coef_limiter_release_ff1.coef_a[2];
    anc_limiter_ff1_iir_coefs0_r[1].b0 = iir_coef_limiter_release_ff1.coef_b[0];
    anc_limiter_ff1_iir_coefs0_r[1].b1 = iir_coef_limiter_release_ff1.coef_b[1];
    anc_limiter_ff1_iir_coefs0_r[1].b2 = iir_coef_limiter_release_ff1.coef_b[2];

    anc_limiter_ff1_iir_coefs1_r[0].a1 = -iir_coef_limiter_attack_ff1.coef_a[1];
    anc_limiter_ff1_iir_coefs1_r[0].a2 = -iir_coef_limiter_attack_ff1.coef_a[2];
    anc_limiter_ff1_iir_coefs1_r[0].b0 = iir_coef_limiter_attack_ff1.coef_b[0];
    anc_limiter_ff1_iir_coefs1_r[0].b1 = iir_coef_limiter_attack_ff1.coef_b[1];
    anc_limiter_ff1_iir_coefs1_r[0].b2 = iir_coef_limiter_attack_ff1.coef_b[2];

    anc_limiter_ff1_iir_coefs1_r[1].a1 = -iir_coef_limiter_release_ff1.coef_a[1];
    anc_limiter_ff1_iir_coefs1_r[1].a2 = -iir_coef_limiter_release_ff1.coef_a[2];
    anc_limiter_ff1_iir_coefs1_r[1].b0 = iir_coef_limiter_release_ff1.coef_b[0];
    anc_limiter_ff1_iir_coefs1_r[1].b1 = iir_coef_limiter_release_ff1.coef_b[1];
    anc_limiter_ff1_iir_coefs1_r[1].b2 = iir_coef_limiter_release_ff1.coef_b[2];

    ff1_limiter_att_r_old=iir_coef_limiter_attack_ff1;
    ff1_limiter_rls_r_old=iir_coef_limiter_release_ff1;
#endif

#if defined(ANC_LIMITER_FF1)
    codec->REG_930 &= ~CODEC_CODEC_IIR12_LMT_BYPASS;

    //update the threshold
    codec->REG_948 &= ~CODEC_CODEC_IIR12_LMT_TH_UPDATE;
    codec->REG_A30 = SET_BITFIELD(codec->REG_A30, CODEC_CODEC_IIR12_LMT_TH, ANC_LIMITER_FF1_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR12_LMT_TH_UPDATE;

    codec->REG_9F0 = SET_BITFIELD(codec->REG_9F0, CODEC_CODEC_IIR12_LMT_LA_DELAY, ANC_LIMITER_FF1_ATTACK_DELAY);
#else
    codec->REG_930 |= CODEC_CODEC_IIR12_LMT_BYPASS;
#endif

    for (int i = 0;i < IIR_COUNTER; i++) {
        anc_ff1_iir_coefs0_r[i].a1=0;
        anc_ff1_iir_coefs0_r[i].a2=0;
        anc_ff1_iir_coefs0_r[i].b0=0;
        anc_ff1_iir_coefs0_r[i].b1=0;
        anc_ff1_iir_coefs0_r[i].b2=0;

        anc_ff1_iir_coefs1_r[i].a1=0;
        anc_ff1_iir_coefs1_r[i].a2=0;
        anc_ff1_iir_coefs1_r[i].b0=0;
        anc_ff1_iir_coefs1_r[i].b1=0;
        anc_ff1_iir_coefs1_r[i].b2=0;
    }

    codec->REG_930 &= ~CODEC_CODEC_IIR12_BYPASS;
    codec->REG_930 = SET_BITFIELD(codec->REG_930, CODEC_CODEC_IIR12_COUNT, IIR_FF1_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR12);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_12);
#else
    codec->REG_930 |= CODEC_CODEC_IIR12_AUTO_STOP;
    codec->REG_930 |= CODEC_CODEC_IIR12_IIRA_ENABLE;
    codec->REG_930 |= CODEC_CODEC_IIR12_IIRB_ENABLE;
    codec->REG_930 |= CODEC_CODEC_IIR12_ENABLE;
#endif

    iir12_coef_using = 0;
}

static void anc_iir13_init(void)
{
    uint32_t iir_clk_value;

    //enable iir13 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR13;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_13);
    codec->REG_934 |= CODEC_CODEC_IIR13_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_13);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_13);
#else

    anc_iir_coefs  iir_coef_gain_ramp_ff2;

#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_ff2 = iir_coef_gain_ramp_ff2_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_ff2 = iir_coef_gain_ramp_ff2_normal;
    }

    codec->REG_934 &= ~CODEC_CODEC_IIR13_ENABLE;
    codec->REG_934 &= ~CODEC_CODEC_IIR13_IIRA_ENABLE;
    codec->REG_934 &= ~CODEC_CODEC_IIR13_IIRB_ENABLE;
    codec->REG_934 &= ~CODEC_CODEC_IIR13_COEF_SWAP;
    codec->REG_934 &= ~CODEC_CODEC_IIR13_AUTO_STOP;

    anc_gain_ff2_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp_ff2.coef_a[1];
    anc_gain_ff2_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp_ff2.coef_a[2];
    anc_gain_ff2_iir_coefs0_r[0].b0 = iir_coef_gain_ramp_ff2.coef_b[0];
    anc_gain_ff2_iir_coefs0_r[0].b1 = iir_coef_gain_ramp_ff2.coef_b[1];
    anc_gain_ff2_iir_coefs0_r[0].b2 = iir_coef_gain_ramp_ff2.coef_b[2];

    anc_gain_ff2_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp_ff2.coef_a[1];
    anc_gain_ff2_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp_ff2.coef_a[2];
    anc_gain_ff2_iir_coefs1_r[0].b0 = iir_coef_gain_ramp_ff2.coef_b[0];
    anc_gain_ff2_iir_coefs1_r[0].b1 = iir_coef_gain_ramp_ff2.coef_b[1];
    anc_gain_ff2_iir_coefs1_r[0].b2 = iir_coef_gain_ramp_ff2.coef_b[2];

    codec->REG_934 &= ~CODEC_CODEC_IIR13_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_934 &= ~CODEC_CODEC_IIR13_GAINUSE_EXT_BYPASS;
    codec->REG_948 &= ~CODEC_CODEC_IIR13_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FF2)
    anc_limiter_ff2_iir_coefs0_r[0].a1 = -iir_coef_limiter_attack_ff2.coef_a[1];
    anc_limiter_ff2_iir_coefs0_r[0].a2 = -iir_coef_limiter_attack_ff2.coef_a[2];
    anc_limiter_ff2_iir_coefs0_r[0].b0 = iir_coef_limiter_attack_ff2.coef_b[0];
    anc_limiter_ff2_iir_coefs0_r[0].b1 = iir_coef_limiter_attack_ff2.coef_b[1];
    anc_limiter_ff2_iir_coefs0_r[0].b2 = iir_coef_limiter_attack_ff2.coef_b[2];

    anc_limiter_ff2_iir_coefs0_r[1].a1 = -iir_coef_limiter_release_ff2.coef_a[1];
    anc_limiter_ff2_iir_coefs0_r[1].a2 = -iir_coef_limiter_release_ff2.coef_a[2];
    anc_limiter_ff2_iir_coefs0_r[1].b0 = iir_coef_limiter_release_ff2.coef_b[0];
    anc_limiter_ff2_iir_coefs0_r[1].b1 = iir_coef_limiter_release_ff2.coef_b[1];
    anc_limiter_ff2_iir_coefs0_r[1].b2 = iir_coef_limiter_release_ff2.coef_b[2];

    anc_limiter_ff2_iir_coefs1_r[0].a1 = -iir_coef_limiter_attack_ff2.coef_a[1];
    anc_limiter_ff2_iir_coefs1_r[0].a2 = -iir_coef_limiter_attack_ff2.coef_a[2];
    anc_limiter_ff2_iir_coefs1_r[0].b0 = iir_coef_limiter_attack_ff2.coef_b[0];
    anc_limiter_ff2_iir_coefs1_r[0].b1 = iir_coef_limiter_attack_ff2.coef_b[1];
    anc_limiter_ff2_iir_coefs1_r[0].b2 = iir_coef_limiter_attack_ff2.coef_b[2];

    anc_limiter_ff2_iir_coefs1_r[1].a1 = -iir_coef_limiter_release_ff2.coef_a[1];
    anc_limiter_ff2_iir_coefs1_r[1].a2 = -iir_coef_limiter_release_ff2.coef_a[2];
    anc_limiter_ff2_iir_coefs1_r[1].b0 = iir_coef_limiter_release_ff2.coef_b[0];
    anc_limiter_ff2_iir_coefs1_r[1].b1 = iir_coef_limiter_release_ff2.coef_b[1];
    anc_limiter_ff2_iir_coefs1_r[1].b2 = iir_coef_limiter_release_ff2.coef_b[2];

    ff2_limiter_att_r_old=iir_coef_limiter_attack_ff2;
    ff2_limiter_rls_r_old=iir_coef_limiter_release_ff2;
#endif

#if defined(ANC_LIMITER_FF2)
    codec->REG_934 &= ~CODEC_CODEC_IIR13_LMT_BYPASS;

    //update the threshold
    codec->REG_948 &= ~CODEC_CODEC_IIR13_LMT_TH_UPDATE;
    codec->REG_A34 = SET_BITFIELD(codec->REG_A34, CODEC_CODEC_IIR13_LMT_TH, ANC_LIMITER_FF2_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR13_LMT_TH_UPDATE;

    codec->REG_9F0 = SET_BITFIELD(codec->REG_9F0, CODEC_CODEC_IIR13_LMT_LA_DELAY, ANC_LIMITER_FF2_ATTACK_DELAY);
#else
    codec->REG_934 |= CODEC_CODEC_IIR13_LMT_BYPASS;
#endif

    for (int i = 0;i < IIR_COUNTER; i++) {
        anc_ff2_iir_coefs0_r[i].a1=0;
        anc_ff2_iir_coefs0_r[i].a2=0;
        anc_ff2_iir_coefs0_r[i].b0=0;
        anc_ff2_iir_coefs0_r[i].b1=0;
        anc_ff2_iir_coefs0_r[i].b2=0;

        anc_ff2_iir_coefs1_r[i].a1=0;
        anc_ff2_iir_coefs1_r[i].a2=0;
        anc_ff2_iir_coefs1_r[i].b0=0;
        anc_ff2_iir_coefs1_r[i].b1=0;
        anc_ff2_iir_coefs1_r[i].b2=0;
    }

    codec->REG_934 &= ~CODEC_CODEC_IIR13_BYPASS;
    codec->REG_934 = SET_BITFIELD(codec->REG_934, CODEC_CODEC_IIR13_COUNT, IIR_FF2_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR13);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_13);
#else
    codec->REG_934 |= CODEC_CODEC_IIR13_AUTO_STOP;
    codec->REG_934 |= CODEC_CODEC_IIR13_IIRA_ENABLE;
    codec->REG_934 |= CODEC_CODEC_IIR13_IIRB_ENABLE;
    codec->REG_934 |= CODEC_CODEC_IIR13_ENABLE;
#endif

    iir13_coef_using = 0;
}

static void anc_iir14_init(void)
{
    uint32_t iir_clk_value;

    //enable iir14 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR14;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_14);
    codec->REG_938 |= CODEC_CODEC_IIR14_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_14);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_14);
#else

    anc_iir_coefs  iir_coef_gain_ramp_ff3;

#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_ff3 = iir_coef_gain_ramp_ff3_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_ff3 = iir_coef_gain_ramp_ff3_normal;
    }

    codec->REG_938 &= ~CODEC_CODEC_IIR14_ENABLE;
    codec->REG_938 &= ~CODEC_CODEC_IIR14_IIRA_ENABLE;
    codec->REG_938 &= ~CODEC_CODEC_IIR14_IIRB_ENABLE;
    codec->REG_938 &= ~CODEC_CODEC_IIR14_COEF_SWAP;
    codec->REG_938 &= ~CODEC_CODEC_IIR14_AUTO_STOP;

    anc_gain_ff3_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp_ff3.coef_a[1];
    anc_gain_ff3_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp_ff3.coef_a[2];
    anc_gain_ff3_iir_coefs0_r[0].b0 = iir_coef_gain_ramp_ff3.coef_b[0];
    anc_gain_ff3_iir_coefs0_r[0].b1 = iir_coef_gain_ramp_ff3.coef_b[1];
    anc_gain_ff3_iir_coefs0_r[0].b2 = iir_coef_gain_ramp_ff3.coef_b[2];

    anc_gain_ff3_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp_ff3.coef_a[1];
    anc_gain_ff3_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp_ff3.coef_a[2];
    anc_gain_ff3_iir_coefs1_r[0].b0 = iir_coef_gain_ramp_ff3.coef_b[0];
    anc_gain_ff3_iir_coefs1_r[0].b1 = iir_coef_gain_ramp_ff3.coef_b[1];
    anc_gain_ff3_iir_coefs1_r[0].b2 = iir_coef_gain_ramp_ff3.coef_b[2];

    codec->REG_938 &= ~CODEC_CODEC_IIR14_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_938 &= ~CODEC_CODEC_IIR14_GAINUSE_EXT_BYPASS;
    codec->REG_948 &= ~CODEC_CODEC_IIR14_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FF3)
    anc_limiter_ff3_iir_coefs0_r[0].a1 = -iir_coef_limiter_attack_ff3.coef_a[1];
    anc_limiter_ff3_iir_coefs0_r[0].a2 = -iir_coef_limiter_attack_ff3.coef_a[2];
    anc_limiter_ff3_iir_coefs0_r[0].b0 = iir_coef_limiter_attack_ff3.coef_b[0];
    anc_limiter_ff3_iir_coefs0_r[0].b1 = iir_coef_limiter_attack_ff3.coef_b[1];
    anc_limiter_ff3_iir_coefs0_r[0].b2 = iir_coef_limiter_attack_ff3.coef_b[2];

    anc_limiter_ff3_iir_coefs0_r[1].a1 = -iir_coef_limiter_release_ff3.coef_a[1];
    anc_limiter_ff3_iir_coefs0_r[1].a2 = -iir_coef_limiter_release_ff3.coef_a[2];
    anc_limiter_ff3_iir_coefs0_r[1].b0 = iir_coef_limiter_release_ff3.coef_b[0];
    anc_limiter_ff3_iir_coefs0_r[1].b1 = iir_coef_limiter_release_ff3.coef_b[1];
    anc_limiter_ff3_iir_coefs0_r[1].b2 = iir_coef_limiter_release_ff3.coef_b[2];

    anc_limiter_ff3_iir_coefs1_r[0].a1 = -iir_coef_limiter_attack_ff3.coef_a[1];
    anc_limiter_ff3_iir_coefs1_r[0].a2 = -iir_coef_limiter_attack_ff3.coef_a[2];
    anc_limiter_ff3_iir_coefs1_r[0].b0 = iir_coef_limiter_attack_ff3.coef_b[0];
    anc_limiter_ff3_iir_coefs1_r[0].b1 = iir_coef_limiter_attack_ff3.coef_b[1];
    anc_limiter_ff3_iir_coefs1_r[0].b2 = iir_coef_limiter_attack_ff3.coef_b[2];

    anc_limiter_ff3_iir_coefs1_r[1].a1 = -iir_coef_limiter_release_ff3.coef_a[1];
    anc_limiter_ff3_iir_coefs1_r[1].a2 = -iir_coef_limiter_release_ff3.coef_a[2];
    anc_limiter_ff3_iir_coefs1_r[1].b0 = iir_coef_limiter_release_ff3.coef_b[0];
    anc_limiter_ff3_iir_coefs1_r[1].b1 = iir_coef_limiter_release_ff3.coef_b[1];
    anc_limiter_ff3_iir_coefs1_r[1].b2 = iir_coef_limiter_release_ff3.coef_b[2];

    ff3_limiter_att_r_old=iir_coef_limiter_attack_ff3;
    ff3_limiter_rls_r_old=iir_coef_limiter_release_ff3;
#endif

#if defined(ANC_LIMITER_FF3)
    codec->REG_938 &= ~CODEC_CODEC_IIR14_LMT_BYPASS;

    //update the threshold
    codec->REG_948 &= ~CODEC_CODEC_IIR14_LMT_TH_UPDATE;
    codec->REG_A38 = SET_BITFIELD(codec->REG_A38, CODEC_CODEC_IIR14_LMT_TH, ANC_LIMITER_FF3_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR14_LMT_TH_UPDATE;

    codec->REG_9F0 = SET_BITFIELD(codec->REG_9F0, CODEC_CODEC_IIR14_LMT_LA_DELAY, ANC_LIMITER_FF3_ATTACK_DELAY);
#else
    codec->REG_938 |= CODEC_CODEC_IIR14_LMT_BYPASS;
#endif

    for (int i = 0;i < IIR_COUNTER; i++) {
        anc_ff3_iir_coefs0_r[i].a1=0;
        anc_ff3_iir_coefs0_r[i].a2=0;
        anc_ff3_iir_coefs0_r[i].b0=0;
        anc_ff3_iir_coefs0_r[i].b1=0;
        anc_ff3_iir_coefs0_r[i].b2=0;

        anc_ff3_iir_coefs1_r[i].a1=0;
        anc_ff3_iir_coefs1_r[i].a2=0;
        anc_ff3_iir_coefs1_r[i].b0=0;
        anc_ff3_iir_coefs1_r[i].b1=0;
        anc_ff3_iir_coefs1_r[i].b2=0;
    }

    codec->REG_938 &= ~CODEC_CODEC_IIR14_BYPASS;
    codec->REG_938 = SET_BITFIELD(codec->REG_938, CODEC_CODEC_IIR14_COUNT, IIR_FF3_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR14);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_14);
#else
    codec->REG_938 |= CODEC_CODEC_IIR14_AUTO_STOP;
    codec->REG_938 |= CODEC_CODEC_IIR14_IIRA_ENABLE;
    codec->REG_938 |= CODEC_CODEC_IIR14_IIRB_ENABLE;
    codec->REG_938 |= CODEC_CODEC_IIR14_ENABLE;
#endif

    iir14_coef_using = 0;
}

static void anc_iir6_init(void)
{
#if defined(ANC_LIMITER_FB) || defined(PSAP_EQ_LIMITER)
    anc_iir_coefs  iir_coef_attack_limiter;
    anc_iir_coefs  iir_coef_release_limiter;
#endif
    uint32_t iir_clk_value;

    //enable iir6 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR6;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(PSAP_EQ_LIMITER)
    iir_coef_attack_limiter=iir_coef_limiter_attack_psap_eq;
    iir_coef_release_limiter=iir_coef_limiter_release_psap_eq;
#elif defined(ANC_LIMITER_FB)
    iir_coef_attack_limiter=iir_coef_limiter_attack_fb;
    iir_coef_release_limiter=iir_coef_limiter_release_fb;
#endif

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_6);
    codec->REG_688 |= CODEC_CODEC_IIR6_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_6);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_6);
#else
    codec->REG_688 &= ~CODEC_CODEC_IIR6_ENABLE;
    codec->REG_688 &= ~CODEC_CODEC_IIR6_IIRA_ENABLE;
    codec->REG_688 &= ~CODEC_CODEC_IIR6_IIRB_ENABLE;
    codec->REG_688 &= ~CODEC_CODEC_IIR6_COEF_SWAP;
    codec->REG_688 &= ~CODEC_CODEC_IIR6_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_fb;
#if defined(AUDIO_PSAP_EQ_HW)
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_fb=iir_coef_gain_ramp_psap_eq_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_fb=iir_coef_gain_ramp_psap_eq_normal;
    }
#else
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_fb=iir_coef_gain_ramp_fb_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_fb=iir_coef_gain_ramp_fb_normal;
    }
#endif
    anc_gain_fb_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp_fb.coef_a[1];
    anc_gain_fb_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp_fb.coef_a[2];
    anc_gain_fb_iir_coefs0_r[0].b0 = iir_coef_gain_ramp_fb.coef_b[0];
    anc_gain_fb_iir_coefs0_r[0].b1 = iir_coef_gain_ramp_fb.coef_b[1];
    anc_gain_fb_iir_coefs0_r[0].b2 = iir_coef_gain_ramp_fb.coef_b[2];

    anc_gain_fb_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp_fb.coef_a[1];
    anc_gain_fb_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp_fb.coef_a[2];
    anc_gain_fb_iir_coefs1_r[0].b0 = iir_coef_gain_ramp_fb.coef_b[0];
    anc_gain_fb_iir_coefs1_r[0].b1 = iir_coef_gain_ramp_fb.coef_b[1];
    anc_gain_fb_iir_coefs1_r[0].b2 = iir_coef_gain_ramp_fb.coef_b[2];

    codec->REG_688 &= ~CODEC_CODEC_IIR6_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_688 &= ~CODEC_CODEC_IIR6_GAINUSE_EXT_BYPASS;
    codec->REG_25C &= ~CODEC_CODEC_IIR6_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FB) || defined(PSAP_EQ_LIMITER)
    anc_limiter_fb_iir_coefs0_r[0].a1 = -iir_coef_attack_limiter.coef_a[1];
    anc_limiter_fb_iir_coefs0_r[0].a2 = -iir_coef_attack_limiter.coef_a[2];
    anc_limiter_fb_iir_coefs0_r[0].b0 = iir_coef_attack_limiter.coef_b[0];
    anc_limiter_fb_iir_coefs0_r[0].b1 = iir_coef_attack_limiter.coef_b[1];
    anc_limiter_fb_iir_coefs0_r[0].b2 = iir_coef_attack_limiter.coef_b[2];

    anc_limiter_fb_iir_coefs0_r[1].a1 = -iir_coef_release_limiter.coef_a[1];
    anc_limiter_fb_iir_coefs0_r[1].a2 = -iir_coef_release_limiter.coef_a[2];
    anc_limiter_fb_iir_coefs0_r[1].b0 = iir_coef_release_limiter.coef_b[0];
    anc_limiter_fb_iir_coefs0_r[1].b1 = iir_coef_release_limiter.coef_b[1];
    anc_limiter_fb_iir_coefs0_r[1].b2 = iir_coef_release_limiter.coef_b[2];

    anc_limiter_fb_iir_coefs1_r[0].a1 = -iir_coef_attack_limiter.coef_a[1];
    anc_limiter_fb_iir_coefs1_r[0].a2 = -iir_coef_attack_limiter.coef_a[2];
    anc_limiter_fb_iir_coefs1_r[0].b0 = iir_coef_attack_limiter.coef_b[0];
    anc_limiter_fb_iir_coefs1_r[0].b1 = iir_coef_attack_limiter.coef_b[1];
    anc_limiter_fb_iir_coefs1_r[0].b2 = iir_coef_attack_limiter.coef_b[2];

    anc_limiter_fb_iir_coefs1_r[1].a1 = -iir_coef_release_limiter.coef_a[1];
    anc_limiter_fb_iir_coefs1_r[1].a2 = -iir_coef_release_limiter.coef_a[2];
    anc_limiter_fb_iir_coefs1_r[1].b0 = iir_coef_release_limiter.coef_b[0];
    anc_limiter_fb_iir_coefs1_r[1].b1 = iir_coef_release_limiter.coef_b[1];
    anc_limiter_fb_iir_coefs1_r[1].b2 = iir_coef_release_limiter.coef_b[2];

    fb_limiter_att_r_old=iir_coef_limiter_attack_fb;
    fb_limiter_rls_r_old=iir_coef_limiter_release_fb;


//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_688 |= CODEC_CODEC_IIR6_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_688 &= ~CODEC_CODEC_IIR6_LMT_BYPASS;
    }

    //update the threshold, 0dB: 0x7fffff
    codec->REG_25C &= ~CODEC_CODEC_IIR6_LMT_TH_UPDATE;
    codec->REG_334 = SET_BITFIELD(codec->REG_334, CODEC_CODEC_IIR6_LMT_TH, ANC_LIMITER_FB_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_25C |= CODEC_CODEC_IIR6_LMT_TH_UPDATE;

    codec->REG_304 = SET_BITFIELD(codec->REG_304, CODEC_CODEC_IIR6_LMT_LA_DELAY, ANC_LIMITER_FB_ATTACK_DELAY);
#else
    codec->REG_688 |= CODEC_CODEC_IIR6_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_fb_iir_coefs0_r[i].a1 = 0;
        anc_fb_iir_coefs0_r[i].a2 = 0;
        anc_fb_iir_coefs0_r[i].b0 = 0;
        anc_fb_iir_coefs0_r[i].b1 = 0;
        anc_fb_iir_coefs0_r[i].b2 = 0;

        anc_fb_iir_coefs1_r[i].a1 = 0;
        anc_fb_iir_coefs1_r[i].a2 = 0;
        anc_fb_iir_coefs1_r[i].b0 = 0;
        anc_fb_iir_coefs1_r[i].b1 = 0;
        anc_fb_iir_coefs1_r[i].b2 = 0;
    }

    codec->REG_688 &= ~CODEC_CODEC_IIR6_BYPASS;
    codec->REG_688 = SET_BITFIELD(codec->REG_688, CODEC_CODEC_IIR6_COUNT, IIR_FB_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR6);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_6);
#else
    codec->REG_688 |= CODEC_CODEC_IIR6_AUTO_STOP;
    codec->REG_688 |= CODEC_CODEC_IIR6_IIRA_ENABLE;
    codec->REG_688 |= CODEC_CODEC_IIR6_IIRB_ENABLE;
    codec->REG_688 |= CODEC_CODEC_IIR6_ENABLE;
#endif

    iir6_coef_using = 0;
}

static void anc_iir15_init(void)
{
    uint32_t iir_clk_value;

    //enable iir15 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR15;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_15);
    codec->REG_93C |= CODEC_CODEC_IIR15_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_15);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_15);
#else
    codec->REG_93C &= ~CODEC_CODEC_IIR15_ENABLE;
    codec->REG_93C &= ~CODEC_CODEC_IIR15_IIRA_ENABLE;
    codec->REG_93C &= ~CODEC_CODEC_IIR15_IIRB_ENABLE;
    codec->REG_93C &= ~CODEC_CODEC_IIR15_COEF_SWAP;
    codec->REG_93C &= ~CODEC_CODEC_IIR15_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_fb1;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_fb1=iir_coef_gain_ramp_fb1_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_fb1=iir_coef_gain_ramp_fb1_normal;
    }

    anc_gain_fb1_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp_fb1.coef_a[1];
    anc_gain_fb1_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp_fb1.coef_a[2];
    anc_gain_fb1_iir_coefs0_r[0].b0 = iir_coef_gain_ramp_fb1.coef_b[0];
    anc_gain_fb1_iir_coefs0_r[0].b1 = iir_coef_gain_ramp_fb1.coef_b[1];
    anc_gain_fb1_iir_coefs0_r[0].b2 = iir_coef_gain_ramp_fb1.coef_b[2];

    anc_gain_fb1_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp_fb1.coef_a[1];
    anc_gain_fb1_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp_fb1.coef_a[2];
    anc_gain_fb1_iir_coefs1_r[0].b0 = iir_coef_gain_ramp_fb1.coef_b[0];
    anc_gain_fb1_iir_coefs1_r[0].b1 = iir_coef_gain_ramp_fb1.coef_b[1];
    anc_gain_fb1_iir_coefs1_r[0].b2 = iir_coef_gain_ramp_fb1.coef_b[2];

    codec->REG_93C &= ~CODEC_CODEC_IIR15_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_93C &= ~CODEC_CODEC_IIR15_GAINUSE_EXT_BYPASS;
    codec->REG_948 &= ~CODEC_CODEC_IIR15_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_FB1) || defined(PSAP_EQ_LIMITER)
    anc_limiter_fb1_iir_coefs0_r[0].a1 = -iir_coef_limiter_attack_fb1.coef_a[1];
    anc_limiter_fb1_iir_coefs0_r[0].a2 = -iir_coef_limiter_attack_fb1.coef_a[2];
    anc_limiter_fb1_iir_coefs0_r[0].b0 = iir_coef_limiter_attack_fb1.coef_b[0];
    anc_limiter_fb1_iir_coefs0_r[0].b1 = iir_coef_limiter_attack_fb1.coef_b[1];
    anc_limiter_fb1_iir_coefs0_r[0].b2 = iir_coef_limiter_attack_fb1.coef_b[2];

    anc_limiter_fb1_iir_coefs0_r[1].a1 = -iir_coef_limiter_release_fb1.coef_a[1];
    anc_limiter_fb1_iir_coefs0_r[1].a2 = -iir_coef_limiter_release_fb1.coef_a[2];
    anc_limiter_fb1_iir_coefs0_r[1].b0 = iir_coef_limiter_release_fb1.coef_b[0];
    anc_limiter_fb1_iir_coefs0_r[1].b1 = iir_coef_limiter_release_fb1.coef_b[1];
    anc_limiter_fb1_iir_coefs0_r[1].b2 = iir_coef_limiter_release_fb1.coef_b[2];

    anc_limiter_fb1_iir_coefs1_r[0].a1 = -iir_coef_limiter_attack_fb1.coef_a[1];
    anc_limiter_fb1_iir_coefs1_r[0].a2 = -iir_coef_limiter_attack_fb1.coef_a[2];
    anc_limiter_fb1_iir_coefs1_r[0].b0 = iir_coef_limiter_attack_fb1.coef_b[0];
    anc_limiter_fb1_iir_coefs1_r[0].b1 = iir_coef_limiter_attack_fb1.coef_b[1];
    anc_limiter_fb1_iir_coefs1_r[0].b2 = iir_coef_limiter_attack_fb1.coef_b[2];

    anc_limiter_fb1_iir_coefs1_r[1].a1 = -iir_coef_limiter_release_fb1.coef_a[1];
    anc_limiter_fb1_iir_coefs1_r[1].a2 = -iir_coef_limiter_release_fb1.coef_a[2];
    anc_limiter_fb1_iir_coefs1_r[1].b0 = iir_coef_limiter_release_fb1.coef_b[0];
    anc_limiter_fb1_iir_coefs1_r[1].b1 = iir_coef_limiter_release_fb1.coef_b[1];
    anc_limiter_fb1_iir_coefs1_r[1].b2 = iir_coef_limiter_release_fb1.coef_b[2];

    fb1_limiter_att_r_old=iir_coef_limiter_attack_fb1;
    fb1_limiter_rls_r_old=iir_coef_limiter_release_fb1;


//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_93C |= CODEC_CODEC_IIR15_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_93C &= ~CODEC_CODEC_IIR15_LMT_BYPASS;
    }

    //update the threshold, 0dB: 0x7fffff
    codec->REG_948 &= ~CODEC_CODEC_IIR15_LMT_TH_UPDATE;
    codec->REG_A3C = SET_BITFIELD(codec->REG_A3C, CODEC_CODEC_IIR15_LMT_TH, ANC_LIMITER_FB1_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR15_LMT_TH_UPDATE;

    codec->REG_9F0 = SET_BITFIELD(codec->REG_9F0, CODEC_CODEC_IIR15_LMT_LA_DELAY, ANC_LIMITER_FB1_ATTACK_DELAY);
#else
    codec->REG_93C |= CODEC_CODEC_IIR15_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_fb1_iir_coefs0_r[i].a1 = 0;
        anc_fb1_iir_coefs0_r[i].a2 = 0;
        anc_fb1_iir_coefs0_r[i].b0 = 0;
        anc_fb1_iir_coefs0_r[i].b1 = 0;
        anc_fb1_iir_coefs0_r[i].b2 = 0;

        anc_fb1_iir_coefs1_r[i].a1 = 0;
        anc_fb1_iir_coefs1_r[i].a2 = 0;
        anc_fb1_iir_coefs1_r[i].b0 = 0;
        anc_fb1_iir_coefs1_r[i].b1 = 0;
        anc_fb1_iir_coefs1_r[i].b2 = 0;
    }

    codec->REG_93C &= ~CODEC_CODEC_IIR15_BYPASS;
    codec->REG_93C = SET_BITFIELD(codec->REG_93C, CODEC_CODEC_IIR15_COUNT, IIR_FB1_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR15);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_15);
#else
    codec->REG_93C |= CODEC_CODEC_IIR15_AUTO_STOP;
    codec->REG_93C |= CODEC_CODEC_IIR15_IIRA_ENABLE;
    codec->REG_93C |= CODEC_CODEC_IIR15_IIRB_ENABLE;
    codec->REG_93C |= CODEC_CODEC_IIR15_ENABLE;
#endif

    iir15_coef_using = 0;
}

#if defined(AUDIO_ANC_FB_MC_HW)
static void anc_iir7_init(void)
{
    uint32_t iir_clk_value;

    //enable iir7 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR7;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_7);
    codec->REG_68C |= CODEC_CODEC_IIR7_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_7);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_7);
#else
    codec->REG_68C &= ~CODEC_CODEC_IIR7_ENABLE;
    codec->REG_68C &= ~CODEC_CODEC_IIR7_IIRA_ENABLE;
    codec->REG_68C &= ~CODEC_CODEC_IIR7_IIRB_ENABLE;
    codec->REG_68C &= ~CODEC_CODEC_IIR7_COEF_SWAP;
    codec->REG_68C &= ~CODEC_CODEC_IIR7_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_mc;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_mc = iir_coef_gain_ramp_mc_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_mc = iir_coef_gain_ramp_mc_normal;
    }

    anc_gain_mc_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp_mc.coef_a[1];
    anc_gain_mc_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp_mc.coef_a[2];
    anc_gain_mc_iir_coefs0_r[0].b0 = iir_coef_gain_ramp_mc.coef_b[0];
    anc_gain_mc_iir_coefs0_r[0].b1 = iir_coef_gain_ramp_mc.coef_b[1];
    anc_gain_mc_iir_coefs0_r[0].b2 = iir_coef_gain_ramp_mc.coef_b[2];

    anc_gain_mc_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp_mc.coef_a[1];
    anc_gain_mc_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp_mc.coef_a[2];
    anc_gain_mc_iir_coefs1_r[0].b0 = iir_coef_gain_ramp_mc.coef_b[0];
    anc_gain_mc_iir_coefs1_r[0].b1 = iir_coef_gain_ramp_mc.coef_b[1];
    anc_gain_mc_iir_coefs1_r[0].b2 = iir_coef_gain_ramp_mc.coef_b[2];

    codec->REG_68C &= ~CODEC_CODEC_IIR7_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_68C &= ~CODEC_CODEC_IIR7_GAINUSE_EXT_BYPASS;
    codec->REG_25C &= ~CODEC_CODEC_IIR7_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_MC)
    anc_limiter_mc_iir_coefs0_r[0].a1 = -iir_coef_limiter_attack_mc.coef_a[1];
    anc_limiter_mc_iir_coefs0_r[0].a2 = -iir_coef_limiter_attack_mc.coef_a[2];
    anc_limiter_mc_iir_coefs0_r[0].b0 = iir_coef_limiter_attack_mc.coef_b[0];
    anc_limiter_mc_iir_coefs0_r[0].b1 = iir_coef_limiter_attack_mc.coef_b[1];
    anc_limiter_mc_iir_coefs0_r[0].b2 = iir_coef_limiter_attack_mc.coef_b[2];

    anc_limiter_mc_iir_coefs0_r[1].a1 = -iir_coef_limiter_release_mc.coef_a[1];
    anc_limiter_mc_iir_coefs0_r[1].a2 = -iir_coef_limiter_release_mc.coef_a[2];
    anc_limiter_mc_iir_coefs0_r[1].b0 = iir_coef_limiter_release_mc.coef_b[0];
    anc_limiter_mc_iir_coefs0_r[1].b1 = iir_coef_limiter_release_mc.coef_b[1];
    anc_limiter_mc_iir_coefs0_r[1].b2 = iir_coef_limiter_release_mc.coef_b[2];

    anc_limiter_mc_iir_coefs1_r[0].a1 = -iir_coef_limiter_attack_mc.coef_a[1];
    anc_limiter_mc_iir_coefs1_r[0].a2 = -iir_coef_limiter_attack_mc.coef_a[2];
    anc_limiter_mc_iir_coefs1_r[0].b0 = iir_coef_limiter_attack_mc.coef_b[0];
    anc_limiter_mc_iir_coefs1_r[0].b1 = iir_coef_limiter_attack_mc.coef_b[1];
    anc_limiter_mc_iir_coefs1_r[0].b2 = iir_coef_limiter_attack_mc.coef_b[2];

    anc_limiter_mc_iir_coefs1_r[1].a1 = -iir_coef_limiter_release_mc.coef_a[1];
    anc_limiter_mc_iir_coefs1_r[1].a2 = -iir_coef_limiter_release_mc.coef_a[2];
    anc_limiter_mc_iir_coefs1_r[1].b0 = iir_coef_limiter_release_mc.coef_b[0];
    anc_limiter_mc_iir_coefs1_r[1].b1 = iir_coef_limiter_release_mc.coef_b[1];
    anc_limiter_mc_iir_coefs1_r[1].b2 = iir_coef_limiter_release_mc.coef_b[2];

    mc_limiter_att_r_old=iir_coef_limiter_attack_mc;
    mc_limiter_rls_r_old=iir_coef_limiter_release_mc;

//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_68C |= CODEC_CODEC_IIR7_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_68C &= ~CODEC_CODEC_IIR7_LMT_BYPASS;
    }

    //update the threshold, 0dB: 0x7fffff
    codec->REG_25C &= ~CODEC_CODEC_IIR7_LMT_TH_UPDATE;
    codec->REG_338 = SET_BITFIELD(codec->REG_338, CODEC_CODEC_IIR7_LMT_TH, ANC_LIMITER_MC_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_25C |= CODEC_CODEC_IIR7_LMT_TH_UPDATE;

    codec->REG_304 = SET_BITFIELD(codec->REG_304, CODEC_CODEC_IIR7_LMT_LA_DELAY, ANC_LIMITER_MC_ATTACK_DELAY);
#else
    codec->REG_68C |= CODEC_CODEC_IIR7_LMT_BYPASS;
#endif

    for(int i = 0; i < IIR_COUNTER; i++) {
        anc_mc_iir_coefs0_r[i].a1 = 0;
        anc_mc_iir_coefs0_r[i].a2 = 0;
        anc_mc_iir_coefs0_r[i].b0 = 0;
        anc_mc_iir_coefs0_r[i].b1 = 0;
        anc_mc_iir_coefs0_r[i].b2 = 0;

        anc_mc_iir_coefs1_r[i].a1 = 0;
        anc_mc_iir_coefs1_r[i].a2 = 0;
        anc_mc_iir_coefs1_r[i].b0 = 0;
        anc_mc_iir_coefs1_r[i].b1 = 0;
        anc_mc_iir_coefs1_r[i].b2 = 0;
    }

    codec->REG_68C &= ~CODEC_CODEC_IIR7_BYPASS;
    codec->REG_68C = SET_BITFIELD(codec->REG_68C, CODEC_CODEC_IIR7_COUNT, IIR_MC_COUNTER);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_7);
#else
    codec->REG_68C |= CODEC_CODEC_IIR7_AUTO_STOP;
    codec->REG_68C |= CODEC_CODEC_IIR7_IIRA_ENABLE;
    codec->REG_68C |= CODEC_CODEC_IIR7_IIRB_ENABLE;
    codec->REG_68C |= CODEC_CODEC_IIR7_ENABLE;
#endif

    iir7_coef_using = 0;
}
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
static void anc_iir17_init(void)
{
    uint32_t iir_clk_value;

    //enable iir17 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR17;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_17);
    codec->REG_944 |= CODEC_CODEC_IIR17_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_17);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_17);
#else
    codec->REG_944 &= ~CODEC_CODEC_IIR17_ENABLE;
    codec->REG_944 &= ~CODEC_CODEC_IIR17_IIRA_ENABLE;
    codec->REG_944 &= ~CODEC_CODEC_IIR17_IIRB_ENABLE;
    codec->REG_944 &= ~CODEC_CODEC_IIR17_COEF_SWAP;
    codec->REG_944 &= ~CODEC_CODEC_IIR17_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_mc1;
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_mc1 = iir_coef_gain_ramp_mc1_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_mc1 = iir_coef_gain_ramp_mc1_normal;
    }

    anc_gain_mc1_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp_mc1.coef_a[1];
    anc_gain_mc1_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp_mc1.coef_a[2];
    anc_gain_mc1_iir_coefs0_r[0].b0 = iir_coef_gain_ramp_mc1.coef_b[0];
    anc_gain_mc1_iir_coefs0_r[0].b1 = iir_coef_gain_ramp_mc1.coef_b[1];
    anc_gain_mc1_iir_coefs0_r[0].b2 = iir_coef_gain_ramp_mc1.coef_b[2];

    anc_gain_mc1_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp_mc1.coef_a[1];
    anc_gain_mc1_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp_mc1.coef_a[2];
    anc_gain_mc1_iir_coefs1_r[0].b0 = iir_coef_gain_ramp_mc1.coef_b[0];
    anc_gain_mc1_iir_coefs1_r[0].b1 = iir_coef_gain_ramp_mc1.coef_b[1];
    anc_gain_mc1_iir_coefs1_r[0].b2 = iir_coef_gain_ramp_mc1.coef_b[2];

    codec->REG_944 &= ~CODEC_CODEC_IIR17_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_944 &= ~CODEC_CODEC_IIR17_GAINUSE_EXT_BYPASS;
    codec->REG_948 &= ~CODEC_CODEC_IIR17_GAIN_EXT_SEL;

#if defined(ANC_LIMITER_MC1)
    anc_limiter_mc1_iir_coefs0_r[0].a1 = -iir_coef_limiter_attack_mc1.coef_a[1];
    anc_limiter_mc1_iir_coefs0_r[0].a2 = -iir_coef_limiter_attack_mc1.coef_a[2];
    anc_limiter_mc1_iir_coefs0_r[0].b0 = iir_coef_limiter_attack_mc1.coef_b[0];
    anc_limiter_mc1_iir_coefs0_r[0].b1 = iir_coef_limiter_attack_mc1.coef_b[1];
    anc_limiter_mc1_iir_coefs0_r[0].b2 = iir_coef_limiter_attack_mc1.coef_b[2];

    anc_limiter_mc1_iir_coefs0_r[1].a1 = -iir_coef_limiter_release_mc1.coef_a[1];
    anc_limiter_mc1_iir_coefs0_r[1].a2 = -iir_coef_limiter_release_mc1.coef_a[2];
    anc_limiter_mc1_iir_coefs0_r[1].b0 = iir_coef_limiter_release_mc1.coef_b[0];
    anc_limiter_mc1_iir_coefs0_r[1].b1 = iir_coef_limiter_release_mc1.coef_b[1];
    anc_limiter_mc1_iir_coefs0_r[1].b2 = iir_coef_limiter_release_mc1.coef_b[2];

    anc_limiter_mc1_iir_coefs1_r[0].a1 = -iir_coef_limiter_attack_mc1.coef_a[1];
    anc_limiter_mc1_iir_coefs1_r[0].a2 = -iir_coef_limiter_attack_mc1.coef_a[2];
    anc_limiter_mc1_iir_coefs1_r[0].b0 = iir_coef_limiter_attack_mc1.coef_b[0];
    anc_limiter_mc1_iir_coefs1_r[0].b1 = iir_coef_limiter_attack_mc1.coef_b[1];
    anc_limiter_mc1_iir_coefs1_r[0].b2 = iir_coef_limiter_attack_mc1.coef_b[2];

    anc_limiter_mc1_iir_coefs1_r[1].a1 = -iir_coef_limiter_release_mc1.coef_a[1];
    anc_limiter_mc1_iir_coefs1_r[1].a2 = -iir_coef_limiter_release_mc1.coef_a[2];
    anc_limiter_mc1_iir_coefs1_r[1].b0 = iir_coef_limiter_release_mc1.coef_b[0];
    anc_limiter_mc1_iir_coefs1_r[1].b1 = iir_coef_limiter_release_mc1.coef_b[1];
    anc_limiter_mc1_iir_coefs1_r[1].b2 = iir_coef_limiter_release_mc1.coef_b[2];

    mc1_limiter_att_r_old=iir_coef_limiter_attack_mc1;
    mc1_limiter_rls_r_old=iir_coef_limiter_release_mc1;

//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_944 |= CODEC_CODEC_IIR17_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_944 &= ~CODEC_CODEC_IIR17_LMT_BYPASS;
    }

    //update the threshold, 0dB: 0x7fffff
    codec->REG_948 &= ~CODEC_CODEC_IIR17_LMT_TH_UPDATE;
    codec->REG_A44 = SET_BITFIELD(codec->REG_A44, CODEC_CODEC_IIR17_LMT_TH, ANC_LIMITER_MC1_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_948 |= CODEC_CODEC_IIR17_LMT_TH_UPDATE;

    codec->REG_9F4 = SET_BITFIELD(codec->REG_9F4, CODEC_CODEC_IIR17_LMT_LA_DELAY, ANC_LIMITER_MC1_ATTACK_DELAY);
#else
    codec->REG_944 |= CODEC_CODEC_IIR17_LMT_BYPASS;
#endif

    for(int i = 0; i < IIR_COUNTER; i++) {
        anc_mc1_iir_coefs0_r[i].a1 = 0;
        anc_mc1_iir_coefs0_r[i].a2 = 0;
        anc_mc1_iir_coefs0_r[i].b0 = 0;
        anc_mc1_iir_coefs0_r[i].b1 = 0;
        anc_mc1_iir_coefs0_r[i].b2 = 0;

        anc_mc1_iir_coefs1_r[i].a1 = 0;
        anc_mc1_iir_coefs1_r[i].a2 = 0;
        anc_mc1_iir_coefs1_r[i].b0 = 0;
        anc_mc1_iir_coefs1_r[i].b1 = 0;
        anc_mc1_iir_coefs1_r[i].b2 = 0;
    }

    codec->REG_944 &= ~CODEC_CODEC_IIR17_BYPASS;
    codec->REG_944 = SET_BITFIELD(codec->REG_944, CODEC_CODEC_IIR17_COUNT, IIR_MC1_COUNTER);

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_17);
#else
    codec->REG_944 |= CODEC_CODEC_IIR17_AUTO_STOP;
    codec->REG_944 |= CODEC_CODEC_IIR17_IIRA_ENABLE;
    codec->REG_944 |= CODEC_CODEC_IIR17_IIRB_ENABLE;
    codec->REG_944 |= CODEC_CODEC_IIR17_ENABLE;
#endif

    iir17_coef_using = 0;
}
#endif
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
#if (defined(AUDIO_ANC_TT_HW) || defined(AUDIO_PSAP_DEHOWLING_HW))
static void anc_iir3_init(void)
{
    uint32_t iir_clk_value;

#if defined(ANC_LIMITER_TT) || defined(PSAP_DEHOWLING_LIMITER)
    anc_iir_coefs  iir_coef_attack_limiter;
    anc_iir_coefs  iir_coef_release_limiter;
#endif

    //enable iir3 clock
    iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
    iir_clk_value |= CODEC_EN_CLK_IIR_IIR3;
    codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);

#if defined(PSAP_DEHOWLING_LIMITER)
    iir_coef_attack_limiter=iir_coef_limiter_attack_psap_dehowling;
    iir_coef_release_limiter=iir_coef_limiter_release_psap_dehowling;
#elif defined(ANC_LIMITER_TT)
    iir_coef_attack_limiter=iir_coef_limiter_attack_tt;
    iir_coef_release_limiter=iir_coef_limiter_release_tt;
#endif

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_reset(ANC_IIR_ID_3);
    codec->REG_254 |= CODEC_CODEC_IIR3_GAINCAL_EXT_BYPASS;
    codec->REG_C1C &= ~(CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_3);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_STEP, g_anc_linear_ramp_step_curr);
    codec->REG_220 = SET_BITFIELD(codec->REG_220, CODEC_CODEC_IIR_RAMP_INTERVAL, CODEC_IIR_RAMP_INTVL_1_SAMP);
    codec->REG_C1C |= (CODEC_IIR0_RAMP_CFG_UPDATE << ANC_IIR_ID_3);
#else
    codec->REG_254 &= ~CODEC_CODEC_IIR3_ENABLE;
    codec->REG_254 &= ~CODEC_CODEC_IIR3_IIRA_ENABLE;
    codec->REG_254 &= ~CODEC_CODEC_IIR3_IIRB_ENABLE;
    codec->REG_254 &= ~CODEC_CODEC_IIR3_COEF_SWAP;
    codec->REG_254 &= ~CODEC_CODEC_IIR3_AUTO_STOP;

    anc_iir_coefs  iir_coef_gain_ramp_tt;
#if defined(AUDIO_PSAP_DEHOWLING_HW)
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_tt = iir_coef_gain_ramp_psap_dehowling_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_tt = iir_coef_gain_ramp_psap_dehowling_normal;
    }
#else
#ifdef ANC_FAST_CALIB_MODE
    if (analog_debug_get_anc_calib_mode()) {
        iir_coef_gain_ramp_tt = iir_coef_gain_ramp_tt_calib;
    } else
#endif
    {
        iir_coef_gain_ramp_tt = iir_coef_gain_ramp_tt_normal;
    }
#endif
    anc_gain_tt_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp_tt.coef_a[1];
    anc_gain_tt_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp_tt.coef_a[2];
    anc_gain_tt_iir_coefs0_r[0].b0 = iir_coef_gain_ramp_tt.coef_b[0];
    anc_gain_tt_iir_coefs0_r[0].b1 = iir_coef_gain_ramp_tt.coef_b[1];
    anc_gain_tt_iir_coefs0_r[0].b2 = iir_coef_gain_ramp_tt.coef_b[2];

    anc_gain_tt_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp_tt.coef_a[1];
    anc_gain_tt_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp_tt.coef_a[2];
    anc_gain_tt_iir_coefs1_r[0].b0 = iir_coef_gain_ramp_tt.coef_b[0];
    anc_gain_tt_iir_coefs1_r[0].b1 = iir_coef_gain_ramp_tt.coef_b[1];
    anc_gain_tt_iir_coefs1_r[0].b2 = iir_coef_gain_ramp_tt.coef_b[2];

    codec->REG_254 &= ~CODEC_CODEC_IIR3_GAINCAL_EXT_BYPASS;
#endif
    codec->REG_254 &= ~CODEC_CODEC_IIR3_GAINUSE_EXT_BYPASS;
    codec->REG_25C &= ~CODEC_CODEC_IIR3_GAIN_EXT_SEL;

#if (defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)) || (defined(PSAP_DEHOWLING_LIMITER) && defined(AUDIO_PSAP_DEHOWLING_HW))
    anc_limiter_tt_iir_coefs0_r[0].a1 = -iir_coef_attack_limiter.coef_a[1];
    anc_limiter_tt_iir_coefs0_r[0].a2 = -iir_coef_attack_limiter.coef_a[2];
    anc_limiter_tt_iir_coefs0_r[0].b0 = iir_coef_attack_limiter.coef_b[0];
    anc_limiter_tt_iir_coefs0_r[0].b1 = iir_coef_attack_limiter.coef_b[1];
    anc_limiter_tt_iir_coefs0_r[0].b2 = iir_coef_attack_limiter.coef_b[2];

    anc_limiter_tt_iir_coefs0_r[1].a1 = -iir_coef_release_limiter.coef_a[1];
    anc_limiter_tt_iir_coefs0_r[1].a2 = -iir_coef_release_limiter.coef_a[2];
    anc_limiter_tt_iir_coefs0_r[1].b0 = iir_coef_release_limiter.coef_b[0];
    anc_limiter_tt_iir_coefs0_r[1].b1 = iir_coef_release_limiter.coef_b[1];
    anc_limiter_tt_iir_coefs0_r[1].b2 = iir_coef_release_limiter.coef_b[2];

    anc_limiter_tt_iir_coefs1_r[0].a1 = -iir_coef_attack_limiter.coef_a[1];
    anc_limiter_tt_iir_coefs1_r[0].a2 = -iir_coef_attack_limiter.coef_a[2];
    anc_limiter_tt_iir_coefs1_r[0].b0 = iir_coef_attack_limiter.coef_b[0];
    anc_limiter_tt_iir_coefs1_r[0].b1 = iir_coef_attack_limiter.coef_b[1];
    anc_limiter_tt_iir_coefs1_r[0].b2 = iir_coef_attack_limiter.coef_b[2];

    anc_limiter_tt_iir_coefs1_r[1].a1 = -iir_coef_release_limiter.coef_a[1];
    anc_limiter_tt_iir_coefs1_r[1].a2 = -iir_coef_release_limiter.coef_a[2];
    anc_limiter_tt_iir_coefs1_r[1].b0 = iir_coef_release_limiter.coef_b[0];
    anc_limiter_tt_iir_coefs1_r[1].b1 = iir_coef_release_limiter.coef_b[1];
    anc_limiter_tt_iir_coefs1_r[1].b2 = iir_coef_release_limiter.coef_b[2];

    tt_limiter_att_r_old=iir_coef_limiter_attack_tt;
    tt_limiter_rls_r_old=iir_coef_limiter_release_tt;

//#ifdef ANC_FAST_CALIB_MODE
//    if (analog_debug_get_anc_calib_mode()) {
//        codec->REG_254 |= CODEC_CODEC_IIR3_LMT_BYPASS;
//    } else
//#endif
    {
        codec->REG_254 &= ~CODEC_CODEC_IIR3_LMT_BYPASS;
    }

    //update the threshold
    codec->REG_25C &= ~CODEC_CODEC_IIR3_LMT_TH_UPDATE;
    codec->REG_328 = SET_BITFIELD(codec->REG_328, CODEC_CODEC_IIR3_LMT_TH, ANC_LIMITER_TT_THREHOLD);
    hal_sys_timer_delay_us(1);
    codec->REG_25C |= CODEC_CODEC_IIR3_LMT_TH_UPDATE;

    codec->REG_300 = SET_BITFIELD(codec->REG_300, CODEC_CODEC_IIR3_LMT_LA_DELAY, ANC_LIMITER_TT_ATTACK_DELAY);
#else
    codec->REG_254 |= CODEC_CODEC_IIR3_LMT_BYPASS;
#endif

    for (int i = 0; i < IIR_COUNTER; i++) {
        anc_tt_iir_coefs0_r[i].a1 = 0;
        anc_tt_iir_coefs0_r[i].a2 = 0;
        anc_tt_iir_coefs0_r[i].b0 = 0;
        anc_tt_iir_coefs0_r[i].b1 = 0;
        anc_tt_iir_coefs0_r[i].b2 = 0;

        anc_tt_iir_coefs1_r[i].a1 = 0;
        anc_tt_iir_coefs1_r[i].a2 = 0;
        anc_tt_iir_coefs1_r[i].b0 = 0;
        anc_tt_iir_coefs1_r[i].b1 = 0;
        anc_tt_iir_coefs1_r[i].b2 = 0;
    }

    codec->REG_254 &= ~CODEC_CODEC_IIR3_BYPASS;
    codec->REG_254 = SET_BITFIELD(codec->REG_254, CODEC_CODEC_IIR3_COUNT, IIR_TT_COUNTER);

    if (anc_hw_notch_open_flag == true) {
        anc_hw_notch_enable(ANC_HW_NOTCH_IIR3);
    }

#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    anc_iir_reg_enable(ANC_IIR_ID_3);
#else
    codec->REG_254 |= CODEC_CODEC_IIR3_AUTO_STOP;
    codec->REG_254 |= CODEC_CODEC_IIR3_IIRA_ENABLE;
    codec->REG_254 |= CODEC_CODEC_IIR3_IIRB_ENABLE;
    codec->REG_254 |= CODEC_CODEC_IIR3_ENABLE;
#endif

    iir3_coef_using = 0;
}
#endif
#endif

#if defined(AUDIO_ANC_FIR_HW)
/* FIR GAIN_SEL: 4-bit field, sel = 6 + gain_db/6
 * sel 0~12 => -36~+36dB, step 6dB
 * 4:-12dB  5:-6dB  6:0dB  7:+6dB  8:+12dB
 */
#define ANC_FIR_GAIN_DB_STEP            (6)
#define ANC_FIR_GAIN_DB_MIN             (-36)
#define ANC_FIR_GAIN_DB_MAX             (36)

static int32_t g_anc_fir_gain_db = 0;

int32_t anc_fir_set_gain(int32_t gain_db)
{
    if ((gain_db > ANC_FIR_GAIN_DB_MAX) || (gain_db < ANC_FIR_GAIN_DB_MIN) ||
        ((gain_db % ANC_FIR_GAIN_DB_STEP) != 0)) {
        TRACE(2, "%s: invalid gain_db(%d)", __func__, gain_db);
        return -1;
    }

    g_anc_fir_gain_db = gain_db;

    TRACE(2, "%s: gain_db(%d)", __func__, gain_db);

    return 0;
}

/**
 * anc_fir_set_ch_gain - set FIR GAIN_SEL hardware gain by dB
 *
 * @fir_ch:   FIR channel, ANC_FIR_CH0 ~ ANC_FIR_CH3
 * @gain_db:  gain in dB, valid range [-36, +36], must be multiple of 6
 *            hardware mapping: sel = gain_db/6 + 6 (sel 0~12, 4-bit field)
 *            note: GAIN_SEL takes effect immediately, no ramp,
 *            for smooth gain change use anc_fir_gain_cfg() instead
 *
 * @return 0 on success, -1 on invalid parameter
 */
int32_t anc_fir_set_ch_gain(uint32_t fir_ch, int32_t gain_db)
{
    uint32_t sel;

    if ((gain_db > ANC_FIR_GAIN_DB_MAX) || (gain_db < ANC_FIR_GAIN_DB_MIN) ||
        ((gain_db % ANC_FIR_GAIN_DB_STEP) != 0)) {
        TRACE(2, "%s: invalid gain_db(%d)", __func__, gain_db);
        return -1;
    }

    sel = (uint32_t)(gain_db / ANC_FIR_GAIN_DB_STEP + ANC_FIR_GAIN_DB_STEP);

    switch (fir_ch) {
    case ANC_FIR_CH0:
        codec->REG_10C = SET_BITFIELD(codec->REG_10C, CODEC_FIR_GAIN_SEL_CH0, sel);
        break;
    case ANC_FIR_CH1:
        codec->REG_114 = SET_BITFIELD(codec->REG_114, CODEC_FIR_GAIN_SEL_CH1, sel);
        break;
    case ANC_FIR_CH2:
        codec->REG_11C = SET_BITFIELD(codec->REG_11C, CODEC_FIR_GAIN_SEL_CH2, sel);
        break;
    case ANC_FIR_CH3:
        codec->REG_124 = SET_BITFIELD(codec->REG_124, CODEC_FIR_GAIN_SEL_CH3, sel);
        break;
    default:
        TRACE(2, "%s: invalid fir_ch(%d)", __func__, fir_ch);
        return -1;
    }

    TRACE(4, "%s: ch(%d) gain_db(%d) sel(%u)", __func__, fir_ch, gain_db, sel);

    return 0;
}

static void anc_fir_ctrl_reg_open(enum ANC_TYPE_T anc_type, int32_t ch_map)
{
    TRACE(1, "%s: anc_type=0x%x, ch_map=0x%x ...", __func__, anc_type, ch_map);

    if (anc_type == ANC_FEEDFORWARD) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if ((ch_map & AUD_CHANNEL_MAP_CH0) && ff_l_fir_open_flag) {
            // setting the feedforward FIR filters;
            codec->REG_108 &= ~CODEC_STREAM0_FIR1_CH0;
            codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH0;
            codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH0;

            // feedforward left ch FIR sample clear
            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir0_sample[i] = 0;
            }

            // feedforward left ch FIR coefs settings
            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir0_coefs[i] = 0;
            }
            anc_fir0_coefs[0] = 32767 * 256;
            anc_fir_set_ch_gain(ANC_FIR_CH0, g_anc_fir_gain_db);
#ifdef ANC_FIR_WITH_FADE
            anc_fir_gain_cfg(ANC_FIR_CH0);
            anc_fir_ctrl->fir0_coef_using = FIR_COEF_USING;
            g_fir0_ramp_enabled = false;
#endif
            codec->REG_0D0 |= CODEC_CODEC_FF_CH0_FIR_EN;
        } else {
            codec->REG_0D0 &= ~CODEC_CODEC_FF_CH0_FIR_EN;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if ((ch_map & AUD_CHANNEL_MAP_CH1) && ff_r_fir_open_flag) {
            codec->REG_120 &= ~CODEC_STREAM0_FIR1_CH3;
            codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH3;
            codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH3;

            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir3_sample[i] = 0;
            }

            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir3_coefs[i] = 0;
            }
            anc_fir3_coefs[0] = 32767 * 256;
            anc_fir_set_ch_gain(ANC_FIR_CH3, g_anc_fir_gain_db);
#ifdef ANC_FIR_WITH_FADE
            anc_fir_gain_cfg(ANC_FIR_CH3);
            anc_fir_ctrl->fir3_coef_using = FIR_COEF_USING;
            g_fir3_ramp_enabled = false;
#endif
            codec->REG_0D0 |= CODEC_CODEC_FF_CH1_FIR_EN;
        } else {
            codec->REG_0D0 &= ~CODEC_CODEC_FF_CH1_FIR_EN;
        }
#endif
    }

    if (anc_type == ANC_TALKTHRU) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if ((ch_map & AUD_CHANNEL_MAP_CH0) && tt_l_fir_open_flag) {
            // setting the feedforward FIR filters;
            codec->REG_108 &= ~CODEC_STREAM0_FIR1_CH0;
            codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH0;
            codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH0;

            // feedforward left ch FIR sample clear
            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir0_sample[i] = 0;
            }

            // feedforward left ch FIR coefs settings
            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir0_coefs[i] = 0;
            }
            anc_fir0_coefs[0] = 32767 * 256;
            anc_fir_set_ch_gain(ANC_FIR_CH0, g_anc_fir_gain_db);
#ifdef ANC_FIR_WITH_FADE
            anc_fir_gain_cfg(ANC_FIR_CH0);
            anc_fir_ctrl->fir0_coef_using = FIR_COEF_USING;
            g_fir0_ramp_enabled = false;
#endif
            codec->REG_0D0 |= CODEC_CODEC_TT_CH0_FIR_EN;
        } else {
            codec->REG_0D0 &= ~CODEC_CODEC_TT_CH0_FIR_EN;
        }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if (((anc_tt_ch1_as_tws==1) || (ch_map & AUD_CHANNEL_MAP_CH1)) && tt_r_fir_open_flag) {
            codec->REG_118 &= ~CODEC_STREAM0_FIR1_CH2;
            codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH2;
            codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH2;

            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir2_sample[i] = 0;
            }

            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir2_coefs[i] = 0;
            }
            anc_fir2_coefs[0] = 32767 * 256;
            anc_fir_set_ch_gain(ANC_FIR_CH2, g_anc_fir_gain_db);
#ifdef ANC_FIR_WITH_FADE
            anc_fir_gain_cfg(ANC_FIR_CH2);
            anc_fir_ctrl->fir2_coef_using = FIR_COEF_USING;
            g_fir2_ramp_enabled = false;
#endif
            codec->REG_0D0 |= CODEC_CODEC_TT_CH1_FIR_EN;
        } else {
            codec->REG_0D0 &= ~CODEC_CODEC_TT_CH1_FIR_EN;
        }
#endif
    }

    if (anc_type == ANC_FEEDFORWARD1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if ((ch_map & AUD_CHANNEL_MAP_CH0) && ff1_l_fir_open_flag) {
            codec->REG_110 &= ~CODEC_STREAM0_FIR1_CH1;
            codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH1;
            codec->REG_104 &= ~CODEC_ANC_COEF_SEL_FIR_CH1;

            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir1_sample[i] = 0;
            }

            for (int i = 0; i < MAX_FIR_LEN; i++) {
                anc_fir1_coefs[i] = 0;
            }
            anc_fir1_coefs[0] = 32767 * 256;
            anc_fir_set_ch_gain(ANC_FIR_CH1, g_anc_fir_gain_db);
#ifdef ANC_FIR_WITH_FADE
            anc_fir_gain_cfg(ANC_FIR_CH1);
            anc_fir_ctrl->fir1_coef_using = FIR_COEF_USING;
            g_fir1_ramp_enabled = false;
#endif
            codec->REG_904 &= ~CODEC_CODEC_FF1_CH0_FIR_SEL;
            codec->REG_904 |= CODEC_CODEC_FF1_CH0_FIR_EN;
        } else {
            codec->REG_904 &= ~CODEC_CODEC_FF1_CH0_FIR_EN;
        }
#endif
    }
}

static int fir_filter_para_copy(aud_fir_item *fir_filtes_old, const aud_fir_item *fir_filtes_new)
{
    fir_filtes_old->fir_len = fir_filtes_new->fir_len;
    fir_filtes_old->fir_step = fir_filtes_new->fir_step;
    fir_filtes_old->fir_bypass_flag = fir_filtes_new->fir_bypass_flag;

    return 0;
}

static void anc_fir_comb_cfg(void)
{
    uint32_t fir0_len = 0;
    uint32_t fir1_len = 0;
    uint32_t fir2_len = 0;
    uint32_t fir3_len = 0;

    if (ff_l_fir_open_flag) {
        fir0_len = fir_ff_filtes_l_old.fir_len * fir_ff_filtes_l_old.fir_step;
    }
    if (ff1_l_fir_open_flag) {
        fir1_len = fir_ff1_filtes_l_old.fir_len * fir_ff1_filtes_l_old.fir_step;
    }
    if (tt_l_fir_open_flag) {
        fir0_len = fir_tt_filtes_l_old.fir_len * fir_tt_filtes_l_old.fir_step;
    }
    if (tt_r_fir_open_flag) {
        fir2_len = fir_tt_filtes_r_old.fir_len * fir_tt_filtes_r_old.fir_step;
    }
    if (ff_r_fir_open_flag) {
        fir3_len = fir_ff_filtes_r_old.fir_len * fir_ff_filtes_r_old.fir_step;
    }

    TRACE(0,"%s: fir0_len(%d), fir1_len(%d), fir2_len(%d), fir3_len(%d)", __func__, fir0_len, fir1_len, fir2_len, fir3_len);

    if (fir0_len > 2048) {
        // 4-ch FIR cascade
        codec->REG_158 = SET_BITFIELD(codec->REG_158, CODEC_FIR_COMB_CNT_CH0, 2);

        // FIR0 as master
        codec->REG_158 |= CODEC_FIR_COMB_MST_EN_CH0;
        codec->REG_158 &= ~CODEC_FIR_COMB_MST_EN_CH1;
        codec->REG_158 &= ~CODEC_FIR_COMB_MST_EN_CH2;
        codec->REG_158 &= ~CODEC_FIR_COMB_MST_EN_CH3;

        // Enable all fir cascade
        codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH0;
        codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH1;
        codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH2;
        codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH3;

        return;
    } else if (fir0_len > 1024 || fir2_len > 1024) {
        // FIR0 as master
        if (fir0_len > 1024) {
            codec->REG_158 |= CODEC_FIR_COMB_MST_EN_CH0;
            codec->REG_158 &= ~CODEC_FIR_COMB_MST_EN_CH1;
            codec->REG_158 = SET_BITFIELD(codec->REG_158, CODEC_FIR_COMB_CNT_CH0, 1);
            codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH0;
            codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH1;
        }
        if (fir2_len > 1024) {
            codec->REG_158 |= CODEC_FIR_COMB_MST_EN_CH2;
            codec->REG_158 &= ~CODEC_FIR_COMB_MST_EN_CH3;
            codec->REG_158 = SET_BITFIELD(codec->REG_158, CODEC_FIR_COMB_CNT_CH2, 1);
            codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH2;
            codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH3;
        }
    }

    if ((fir0_len <= 1024) && (fir0_len > 0)) {
        codec->REG_158 |= CODEC_FIR_COMB_MST_EN_CH0;
        codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH0;
        codec->REG_158 = SET_BITFIELD(codec->REG_158, CODEC_FIR_COMB_CNT_CH0, 0);
    }

    if ((fir1_len <= 1024) && (fir1_len > 0)) {
        codec->REG_158 |= CODEC_FIR_COMB_MST_EN_CH1;
        codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH1;
        codec->REG_158 = SET_BITFIELD(codec->REG_158, CODEC_FIR_COMB_CNT_CH0, 0);
    }

    if ((fir2_len <= 1024) && (fir2_len > 0)) {
        codec->REG_158 |= CODEC_FIR_COMB_MST_EN_CH2;
        codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH2;
        codec->REG_158 = SET_BITFIELD(codec->REG_158, CODEC_FIR_COMB_CNT_CH2, 0);
    }

    if ((fir3_len <= 1024) && (fir3_len > 0)) {
        codec->REG_158 |= CODEC_FIR_COMB_MST_EN_CH3;
        codec->REG_BDC |= CODEC_FIR_COMB_SLV_EN_CH3;
        codec->REG_158 = SET_BITFIELD(codec->REG_158, CODEC_FIR_COMB_CNT_CH2, 0);
    }
}

void anc_fir_open(struct_anc_fir_cfg *cfg, enum ANC_TYPE_T anc_type)
{
    aud_fir_item POSSIBLY_UNUSED *ff_filtes_l = &(cfg->anc_fir_cfg_ff_l);
    aud_fir_item POSSIBLY_UNUSED *ff1_filtes_l = &(cfg->anc_fir_cfg_ff1_l);
    aud_fir_item POSSIBLY_UNUSED *tt_filtes_l = &(cfg->anc_fir_cfg_tt_l);
    aud_fir_item POSSIBLY_UNUSED *tt_filtes_r = &(cfg->anc_fir_cfg_tt_r);
    aud_fir_item POSSIBLY_UNUSED *ff_filtes_r = &(cfg->anc_fir_cfg_ff_r);

    TRACE(1, "%s: anc_type=0x%x ...", __func__, anc_type);
    uint32_t fir_len = 0;

    if (anc_type == ANC_FEEDFORWARD) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            fir_filter_para_copy(&fir_ff_filtes_l_old, ff_filtes_l);
            if (ff_filtes_l->fir_len != 0) {
                codec->REG_108 = SET_BITFIELD(codec->REG_108, CODEC_FIR_ORDER_CH0, ff_filtes_l->fir_len);
                fir_len = ff_filtes_l->fir_len * ff_filtes_l->fir_step;
                codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH0;
                if (fir_len > 1024) {
                    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH1;
                }
                if (fir_len > 2048) {
                    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH2;
                    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH3;
                }
                ff_l_fir_open_flag = 1;
            } else {
                ff_l_fir_open_flag = 0;
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            fir_filter_para_copy(&fir_ff_filtes_r_old, ff_filtes_r);
            if (ff_filtes_r->fir_len != 0) {
                codec->REG_120 = SET_BITFIELD(codec->REG_120, CODEC_FIR_ORDER_CH3, ff_filtes_r->fir_len);
                fir_len = ff_filtes_r->fir_len * ff_filtes_r->fir_step;
                codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH3;
                if (fir_len > 1024) {
                    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH2;//TODO:need to check
                }
                ff_r_fir_open_flag = 1;
            } else {
                ff_r_fir_open_flag = 0;
            }
        }
#endif
    }

    if (anc_type == ANC_FEEDFORWARD1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            fir_filter_para_copy(&fir_ff1_filtes_l_old, ff1_filtes_l);
            if (ff1_filtes_l->fir_len != 0) {
                codec->REG_110 = SET_BITFIELD(codec->REG_110, CODEC_FIR_ORDER_CH0, ff1_filtes_l->fir_len);
                fir_len = ff1_filtes_l->fir_len * ff1_filtes_l->fir_step;
                codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH1;
                ff1_l_fir_open_flag = 1;
            } else {
                ff1_l_fir_open_flag = 0;
            }
        }
#endif
    }

    if (anc_type == ANC_TALKTHRU) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            fir_filter_para_copy(&fir_tt_filtes_l_old, tt_filtes_l);
            if (tt_filtes_l->fir_len != 0) {
                codec->REG_108 = SET_BITFIELD(codec->REG_108, CODEC_FIR_ORDER_CH0, tt_filtes_l->fir_len);
                fir_len = tt_filtes_l->fir_len * tt_filtes_l->fir_step;
                codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH0;
                if (fir_len > 1024) {
                    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH1;
                }
                if (fir_len > 2048) {
                    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH2;
                    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH3;
                }
                tt_l_fir_open_flag = 1;
            } else {
                tt_l_fir_open_flag = 0;
            }
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            fir_filter_para_copy(&fir_tt_filtes_r_old, tt_filtes_r);
            if (tt_filtes_r->fir_len != 0) {
                codec->REG_118 = SET_BITFIELD(codec->REG_118, CODEC_FIR_ORDER_CH2, tt_filtes_r->fir_len);
                fir_len = tt_filtes_r->fir_len * tt_filtes_r->fir_step;
                codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH2;
                if (fir_len > 1024) {
                    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH3;
                }
                tt_r_fir_open_flag = 1;
            } else {
                tt_r_fir_open_flag = 0;
            }
        }
#endif
    }

    anc_fir_ctrl_reg_open(anc_type, anc_output_ch_map);

    if (!ff_l_fir_open_flag
     && !tt_l_fir_open_flag
     && !ff1_l_fir_open_flag
     && !ff_r_fir_open_flag
     && !tt_r_fir_open_flag) {
        codec->REG_100 &= ~CODEC_FIR_STREAM_ENABLE_CH0;
        codec->REG_100 &= ~CODEC_FIR_STREAM_ENABLE_CH1;
        codec->REG_100 &= ~CODEC_FIR_STREAM_ENABLE_CH2;
        codec->REG_100 &= ~CODEC_FIR_STREAM_ENABLE_CH3;
    }

    anc_fir_comb_cfg();
}
#endif

static void anc_ctrl_reg_open(enum ANC_TYPE_T anc_type)
{
    TRACE(1,"%s", __func__);

    if (anc_type == ANC_FEEDFORWARD) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the FF gain;
            codec->REG_0D4 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH0;
            codec->REG_0D4 = SET_BITFIELD(codec->REG_0D4, CODEC_CODEC_ANC_MUTE_GAIN_FF_CH0, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_0D4 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH0;

            ff_ramp_gain_l = 0;
            ff_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                ff_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                ff_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                ff_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                ff_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                ff_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                ff_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            ff_filtes_l_old.total_gain = 512;
            ff_filtes_l_old.iir_counter = IIR_FF_COUNTER;
            ff_filtes_l_old.iir_bypass_flag = 0;

            anc_iir0_init();

#if defined(AUDIO_ANC_FIR_HW)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_FEEDFORWARD, AUD_CHANNEL_MAP_CH0);
            }
#endif
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            //set the FF gain;
            codec->REG_0D4 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH1;
            codec->REG_0D4 = SET_BITFIELD(codec->REG_0D4, CODEC_CODEC_ANC_MUTE_GAIN_FF_CH1, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_0D4 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH1;

            ff_ramp_gain_r = 0;
            ff_ramp_coef_r = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                ff_filtes_r_old.iir_coef[i].coef_a[0] = 0;
                ff_filtes_r_old.iir_coef[i].coef_a[1] = 0;
                ff_filtes_r_old.iir_coef[i].coef_a[2] = 0;
                ff_filtes_r_old.iir_coef[i].coef_b[0] = 0;
                ff_filtes_r_old.iir_coef[i].coef_b[1] = 0;
                ff_filtes_r_old.iir_coef[i].coef_b[2] = 0;
            }

            ff_filtes_r_old.total_gain = 512;
            ff_filtes_r_old.iir_counter = IIR_FF_COUNTER;
            ff_filtes_r_old.iir_bypass_flag = 0;

            anc_iir2_init();

#if defined(AUDIO_ANC_FIR_HW)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_FEEDFORWARD, AUD_CHANNEL_MAP_CH1);
            }
#endif
        }
#endif
    }

    if (anc_type == ANC_FEEDFORWARD1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the FF1 gain;
            codec->REG_8E0 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH0;
            codec->REG_8E0 = SET_BITFIELD(codec->REG_8E0, CODEC_CODEC_ANC_MUTE_GAIN_FF1_CH0, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_8E0 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH0;

            ff1_ramp_gain_l = 0;
            ff1_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                ff1_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                ff1_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                ff1_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                ff1_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                ff1_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                ff1_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            ff1_filtes_l_old.total_gain = 512;
            ff1_filtes_l_old.iir_counter = IIR_FF1_COUNTER;
            ff1_filtes_l_old.iir_bypass_flag = 0;

            anc_iir8_init();

#if defined(AUDIO_ANC_FIR_HW)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_FEEDFORWARD1, AUD_CHANNEL_MAP_CH0);
            }
#endif
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            //set the FF1 gain;
            codec->REG_8E0 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH1;
            codec->REG_8E0 = SET_BITFIELD(codec->REG_8E0, CODEC_CODEC_ANC_MUTE_GAIN_FF1_CH1, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_8E0 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH1;

            ff1_ramp_gain_r = 0;
            ff1_ramp_coef_r = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                ff1_filtes_r_old.iir_coef[i].coef_a[0] = 0;
                ff1_filtes_r_old.iir_coef[i].coef_a[1] = 0;
                ff1_filtes_r_old.iir_coef[i].coef_a[2] = 0;
                ff1_filtes_r_old.iir_coef[i].coef_b[0] = 0;
                ff1_filtes_r_old.iir_coef[i].coef_b[1] = 0;
                ff1_filtes_r_old.iir_coef[i].coef_b[2] = 0;
            }

            ff1_filtes_r_old.total_gain = 512;
            ff1_filtes_r_old.iir_counter = IIR_FF1_COUNTER;
            ff1_filtes_r_old.iir_bypass_flag = 0;

            anc_iir12_init();

#if defined(AUDIO_ANC_FIR_HW)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_FEEDFORWARD1, AUD_CHANNEL_MAP_CH1);
            }
#endif
        }
#endif
    }

    if (anc_type == ANC_FEEDFORWARD2) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the FF2 gain;
            codec->REG_8E4 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH0;
            codec->REG_8E4 = SET_BITFIELD(codec->REG_8E4, CODEC_CODEC_ANC_MUTE_GAIN_FF2_CH0, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_8E4 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH0;

            ff2_ramp_gain_l = 0;
            ff2_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                ff2_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                ff2_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                ff2_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                ff2_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                ff2_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                ff2_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            ff2_filtes_l_old.total_gain = 512;
            ff2_filtes_l_old.iir_counter = IIR_FF2_COUNTER;
            ff2_filtes_l_old.iir_bypass_flag = 0;

            anc_iir9_init();

#if defined(AUDIO_ANC_FIR_HW)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_FEEDFORWARD2, AUD_CHANNEL_MAP_CH0);
            }
#endif
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            //set the FF2 gain;
            codec->REG_8E4 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH1;
            codec->REG_8E4 = SET_BITFIELD(codec->REG_8E4, CODEC_CODEC_ANC_MUTE_GAIN_FF2_CH1, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_8E4 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH1;

            ff2_ramp_gain_r = 0;
            ff2_ramp_coef_r = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                ff2_filtes_r_old.iir_coef[i].coef_a[0] = 0;
                ff2_filtes_r_old.iir_coef[i].coef_a[1] = 0;
                ff2_filtes_r_old.iir_coef[i].coef_a[2] = 0;
                ff2_filtes_r_old.iir_coef[i].coef_b[0] = 0;
                ff2_filtes_r_old.iir_coef[i].coef_b[1] = 0;
                ff2_filtes_r_old.iir_coef[i].coef_b[2] = 0;
            }

            ff2_filtes_r_old.total_gain = 512;
            ff2_filtes_r_old.iir_counter = IIR_FF2_COUNTER;
            ff2_filtes_r_old.iir_bypass_flag = 0;

            anc_iir13_init();

#if defined(AUDIO_ANC_FIR_HW)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_FEEDFORWARD2, AUD_CHANNEL_MAP_CH1);
            }
#endif
        }
#endif
    }

    if (anc_type == ANC_FEEDFORWARD3) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the FF3 gain;
            codec->REG_8E8 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH0;
            codec->REG_8E8 = SET_BITFIELD(codec->REG_8E8, CODEC_CODEC_ANC_MUTE_GAIN_FF3_CH0, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_8E8 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH0;

            ff3_ramp_gain_l = 0;
            ff3_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                ff3_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                ff3_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                ff3_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                ff3_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                ff3_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                ff3_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            ff3_filtes_l_old.total_gain = 512;
            ff3_filtes_l_old.iir_counter = IIR_FF3_COUNTER;
            ff3_filtes_l_old.iir_bypass_flag = 0;

            anc_iir10_init();

#if defined(AUDIO_ANC_FIR_HW)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_FEEDFORWARD3, AUD_CHANNEL_MAP_CH0);
            }
#endif
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            //set the FF3 gain;
            codec->REG_8E8 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH1;
            codec->REG_8E8 = SET_BITFIELD(codec->REG_8E8, CODEC_CODEC_ANC_MUTE_GAIN_FF3_CH1, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_8E8 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH1;

            ff3_ramp_gain_r = 0;
            ff3_ramp_coef_r = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                ff3_filtes_r_old.iir_coef[i].coef_a[0] = 0;
                ff3_filtes_r_old.iir_coef[i].coef_a[1] = 0;
                ff3_filtes_r_old.iir_coef[i].coef_a[2] = 0;
                ff3_filtes_r_old.iir_coef[i].coef_b[0] = 0;
                ff3_filtes_r_old.iir_coef[i].coef_b[1] = 0;
                ff3_filtes_r_old.iir_coef[i].coef_b[2] = 0;
            }

            ff3_filtes_r_old.total_gain = 512;
            ff3_filtes_r_old.iir_counter = IIR_FF3_COUNTER;
            ff3_filtes_r_old.iir_bypass_flag = 0;

            anc_iir14_init();

#if defined(AUDIO_ANC_FIR_HW)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_FEEDFORWARD3, AUD_CHANNEL_MAP_CH1);
            }
#endif
        }
#endif
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_type == ANC_TALKTHRU) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(anc_output_ch_map&AUD_CHANNEL_MAP_CH0)
        {
            //set the TT gain;
            codec->REG_230 &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH0;
            codec->REG_230 = SET_BITFIELD(codec->REG_230, CODEC_CODEC_MUTE_GAIN_COEF_TT_CH0, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_230 |= CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH0;

            tt_ramp_gain_l = 0;
            tt_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                tt_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                tt_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                tt_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                tt_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                tt_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                tt_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            tt_filtes_l_old.total_gain = 512;
            tt_filtes_l_old.iir_counter = IIR_TT_COUNTER;
            tt_filtes_l_old.iir_bypass_flag = 0;

            anc_iir1_init();

            if (g_anc_bf_cfg.enable && g_anc_bf_cfg.tt_delay_flag) {
                TRACE(0, "anc bf enable, set ch0 delay num: %d ..", g_anc_bf_cfg.tt_delay_num);
                codec->REG_244 = SET_BITFIELD(codec->REG_244, CODEC_CODEC_TT_DELAY_CH0, g_anc_bf_cfg.tt_delay_num);
                codec->REG_244 |= CODEC_CODEC_TT_DELAY_UPDATE_CH0;
                hal_sys_timer_delay_us(1);
                codec->REG_244 &= ~CODEC_CODEC_TT_DELAY_UPDATE_CH0;
                codec->REG_244 |= CODEC_CODEC_TT_FIFO_EN_CH0;
                codec->REG_244 &= ~CODEC_CODEC_TT_FIFO_BYPASS_CH0;
            }

            codec->REG_22C |= CODEC_CODEC_TT_ENABLE_CH0;
        }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            //set the TT gain;
            codec->REG_230 &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH1;
            codec->REG_230 = SET_BITFIELD(codec->REG_230, CODEC_CODEC_MUTE_GAIN_COEF_TT_CH1, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_230 |= CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH1;

            tt_ramp_gain_r = 0;
            tt_ramp_coef_r = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                tt_filtes_r_old.iir_coef[i].coef_a[0] = 0;
                tt_filtes_r_old.iir_coef[i].coef_a[1] = 0;
                tt_filtes_r_old.iir_coef[i].coef_a[2] = 0;
                tt_filtes_r_old.iir_coef[i].coef_b[0] = 0;
                tt_filtes_r_old.iir_coef[i].coef_b[1] = 0;
                tt_filtes_r_old.iir_coef[i].coef_b[2] = 0;
            }

            tt_filtes_r_old.total_gain = 512;
            tt_filtes_r_old.iir_counter = IIR_TT_COUNTER;
            tt_filtes_r_old.iir_bypass_flag = 0;

            anc_iir3_init();

            if (g_anc_bf_cfg.enable && g_anc_bf_cfg.tt_delay_flag) {
                TRACE(0, "anc bf enable, set ch1 delay num: %d ..", g_anc_bf_cfg.tt_delay_num);
                codec->REG_244 = SET_BITFIELD(codec->REG_244, CODEC_CODEC_TT_DELAY_CH1, g_anc_bf_cfg.tt_delay_num);
                codec->REG_244 |= CODEC_CODEC_TT_DELAY_UPDATE_CH1;
                hal_sys_timer_delay_us(1);
                codec->REG_244 &= ~CODEC_CODEC_TT_DELAY_UPDATE_CH1;
                codec->REG_244 |= CODEC_CODEC_TT_FIFO_EN_CH1;
                codec->REG_244 &= ~CODEC_CODEC_TT_FIFO_BYPASS_CH1;
            }

            codec->REG_22C |= CODEC_CODEC_TT_ENABLE_CH1;
        }
#endif
    }
#endif

    if (anc_type == ANC_FEEDBACK) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the FB gain;
            codec->REG_0D8 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH0;
            codec->REG_0D8 = SET_BITFIELD(codec->REG_0D8, CODEC_CODEC_ANC_MUTE_GAIN_FB_CH0, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_0D8 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH0;

            fb_ramp_gain_l = 0;
            fb_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                fb_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                fb_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                fb_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                fb_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                fb_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                fb_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            fb_filtes_l_old.total_gain = 512;
            fb_filtes_l_old.iir_counter = IIR_FB_COUNTER;
            fb_filtes_l_old.iir_bypass_flag = 0;

            anc_iir4_init();

#if defined(AUDIO_ANC_FB_MC) ||defined(AUDIO_ANC_FB_MC_HW)
            if (analog_debug_get_anc_calib_mode()) {
                codec->REG_130 |= CODEC_CODEC_FB_CHECK_ENABLE_CH0;
            }

            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH0;
#endif
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            //set the FB gain;
            codec->REG_0D8 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH1;
            codec->REG_0D8 = SET_BITFIELD(codec->REG_0D8, CODEC_CODEC_ANC_MUTE_GAIN_FB_CH1, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_0D8 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH1;

            fb_ramp_gain_r = 0;
            fb_ramp_coef_r = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                fb_filtes_r_old.iir_coef[i].coef_a[0] = 0;
                fb_filtes_r_old.iir_coef[i].coef_a[1] = 0;
                fb_filtes_r_old.iir_coef[i].coef_a[2] = 0;
                fb_filtes_r_old.iir_coef[i].coef_b[0] = 0;
                fb_filtes_r_old.iir_coef[i].coef_b[1] = 0;
                fb_filtes_r_old.iir_coef[i].coef_b[2] = 0;
            }

            fb_filtes_r_old.total_gain = 512;
            fb_filtes_r_old.iir_counter = IIR_FB_COUNTER;
            fb_filtes_r_old.iir_bypass_flag = 0;

            anc_iir6_init();

#if defined(AUDIO_ANC_FB_MC) ||defined(AUDIO_ANC_FB_MC_HW)
            if (analog_debug_get_anc_calib_mode()) {
                codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;
            }
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH1;
#endif
        }
#endif
    }

    if (anc_type == ANC_FEEDBACK1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the FB1 gain;
            codec->REG_8EC &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH0;
            codec->REG_8EC = SET_BITFIELD(codec->REG_8EC, CODEC_CODEC_ANC_MUTE_GAIN_FB1_CH0, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_8EC |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH0;

            fb1_ramp_gain_l = 0;
            fb1_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                fb1_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                fb1_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                fb1_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                fb1_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                fb1_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                fb1_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            fb1_filtes_l_old.total_gain = 512;
            fb1_filtes_l_old.iir_counter = IIR_FB1_COUNTER;
            fb1_filtes_l_old.iir_bypass_flag = 0;

            anc_iir11_init();

#if defined(AUDIO_ANC_FB_MC1) ||defined(AUDIO_ANC_FB_MC1_HW)
            if (analog_debug_get_anc_calib_mode()) {
                codec->REG_C10 |= CODEC_MC1_KEEP_CH0;
            }

            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
#endif
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            //set the FB1 gain;
            codec->REG_8EC &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH1;
            codec->REG_8EC = SET_BITFIELD(codec->REG_8EC, CODEC_CODEC_ANC_MUTE_GAIN_FB1_CH1, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_8EC |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH1;

            fb1_ramp_gain_r = 0;
            fb1_ramp_coef_r = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                fb1_filtes_r_old.iir_coef[i].coef_a[0] = 0;
                fb1_filtes_r_old.iir_coef[i].coef_a[1] = 0;
                fb1_filtes_r_old.iir_coef[i].coef_a[2] = 0;
                fb1_filtes_r_old.iir_coef[i].coef_b[0] = 0;
                fb1_filtes_r_old.iir_coef[i].coef_b[1] = 0;
                fb1_filtes_r_old.iir_coef[i].coef_b[2] = 0;
            }

            fb1_filtes_r_old.total_gain = 512;
            fb1_filtes_r_old.iir_counter = IIR_FB1_COUNTER;
            fb1_filtes_r_old.iir_bypass_flag = 0;

            anc_iir15_init();

#if defined(AUDIO_ANC_FB_MC1) ||defined(AUDIO_ANC_FB_MC1_HW)
            if (analog_debug_get_anc_calib_mode()) {
                codec->REG_C10 |= CODEC_MC1_KEEP_CH1;
            }

            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
#endif
        }
#endif
    }

#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type == ANC_MUSICCANCLE) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the MC gain;
            codec->REG_234 &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH0;
            codec->REG_234 = SET_BITFIELD(codec->REG_234, CODEC_CODEC_MUTE_GAIN_COEF_MM_CH0, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_234 |= CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH0;

            mc_ramp_gain_l = 0;
            mc_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++)
            {
                mc_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                mc_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                mc_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                mc_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                mc_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                mc_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            mc_filtes_l_old.total_gain = 512;
            mc_filtes_l_old.iir_counter = IIR_MC_COUNTER;
            mc_filtes_l_old.iir_bypass_flag = 0;

            anc_iir5_init();
#if defined(AUDIO_ANC_FB_MC_FIR)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_MUSICCANCLE, AUD_CHANNEL_MAP_CH0);
            }
#endif
            //set MC delay.
            codec->REG_22C |= CODEC_CODEC_MM_FIFO_BYPASS_CH0;
            codec->REG_22C |= CODEC_CODEC_MM_ENABLE_CH0;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            //set the MC gain;
            codec->REG_234 &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH1;
            codec->REG_234 = SET_BITFIELD(codec->REG_234, CODEC_CODEC_MUTE_GAIN_COEF_MM_CH1, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_234 |= CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH1;

            mc_ramp_gain_r = 0;
            mc_ramp_coef_r = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                mc_filtes_r_old.iir_coef[i].coef_a[0] = 0;
                mc_filtes_r_old.iir_coef[i].coef_a[1] = 0;
                mc_filtes_r_old.iir_coef[i].coef_a[2] = 0;
                mc_filtes_r_old.iir_coef[i].coef_b[0] = 0;
                mc_filtes_r_old.iir_coef[i].coef_b[1] = 0;
                mc_filtes_r_old.iir_coef[i].coef_b[2] = 0;
            }

            mc_filtes_r_old.total_gain = 512;
            mc_filtes_r_old.iir_counter = IIR_MC_COUNTER;
            mc_filtes_r_old.iir_bypass_flag = 0;

            anc_iir7_init();

            //set MC delay.
            codec->REG_22C |= CODEC_CODEC_MM_FIFO_BYPASS_CH1;
            codec->REG_22C |= CODEC_CODEC_MM_ENABLE_CH1;
        }
#endif
    }
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_type == ANC_MUSICCANCLE1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the MC1 gain;
            codec->REG_90C &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH0;
            codec->REG_90C = SET_BITFIELD(codec->REG_90C, CODEC_CODEC_MUTE_GAIN_COEF_MM1_CH0, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_90C |= CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH0;

            mc1_ramp_gain_l = 0;
            mc1_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++)
            {
                mc1_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                mc1_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                mc1_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                mc1_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                mc1_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                mc1_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            mc1_filtes_l_old.total_gain = 512;
            mc1_filtes_l_old.iir_counter = IIR_MC1_COUNTER;
            mc1_filtes_l_old.iir_bypass_flag = 0;

            anc_iir16_init();
#if defined(AUDIO_ANC_FB_MC1_FIR)
            if (anc_fir_open_flag) {
                anc_fir_ctrl_reg_open(ANC_MUSICCANCLE, AUD_CHANNEL_MAP_CH0);
            }
#endif
            //set MC1 delay.
            codec->REG_908 |= CODEC_CODEC_MM1_FIFO_BYPASS_CH0;
            codec->REG_908 |= CODEC_CODEC_MM1_ENABLE_CH0;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            //set the MC1 gain;
            codec->REG_90C &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH1;
            codec->REG_90C = SET_BITFIELD(codec->REG_90C, CODEC_CODEC_MUTE_GAIN_COEF_MM1_CH1, 512);
            hal_sys_timer_delay_us(1);
            codec->REG_90C |= CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH1;

            mc1_ramp_gain_r = 0;
            mc1_ramp_coef_r = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                mc1_filtes_r_old.iir_coef[i].coef_a[0] = 0;
                mc1_filtes_r_old.iir_coef[i].coef_a[1] = 0;
                mc1_filtes_r_old.iir_coef[i].coef_a[2] = 0;
                mc1_filtes_r_old.iir_coef[i].coef_b[0] = 0;
                mc1_filtes_r_old.iir_coef[i].coef_b[1] = 0;
                mc1_filtes_r_old.iir_coef[i].coef_b[2] = 0;
            }

            mc1_filtes_r_old.total_gain = 512;
            mc1_filtes_r_old.iir_counter = IIR_MC1_COUNTER;
            mc1_filtes_r_old.iir_bypass_flag = 0;

            anc_iir17_init();

            //set MC1 delay.
            codec->REG_908 |= CODEC_CODEC_MM1_FIFO_BYPASS_CH1;
            codec->REG_908 |= CODEC_CODEC_MM1_ENABLE_CH1;
        }
#endif
    }
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
    if(anc_type == ANC_SPKCALIB) {
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the TT gain;
            spkcalib_ramp_gain_l = 512;
            spkcalib_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                spkcalib_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                spkcalib_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                spkcalib_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                spkcalib_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                spkcalib_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                spkcalib_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            spkcalib_filtes_l_old.total_gain = 512;
            spkcalib_filtes_l_old.iir_counter = IIR_SPKCALIB_COUNTER;
            spkcalib_filtes_l_old.iir_bypass_flag = 0;

            anc_iir2_init();

            codec->REG_33C |= CODEC_CODEC_TWS_ANC_EQ;
        }
    }
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
    if (anc_type == ANC_DEHOWLING) {
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the DEHOWLING gain;
            psap_dehowling_ramp_gain_l = 512;
            psap_dehowling_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                psap_dehowling_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                psap_dehowling_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                psap_dehowling_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                psap_dehowling_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                psap_dehowling_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                psap_dehowling_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            psap_dehowling_filtes_l_old.total_gain = 512;
            psap_dehowling_filtes_l_old.iir_counter = IIR_PSAP_DEHOWLING_COUNTER;
            psap_dehowling_filtes_l_old.iir_bypass_flag = 0;

            anc_iir3_init();

            //setting the TT FIR filters;
            codec->REG_110 &= ~CODEC_STREAM0_FIR1_CH1;

            codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH1;

            codec->REG_110 = SET_BITFIELD(codec->REG_110, CODEC_FIR_ORDER_CH1, FIR_DEHOWLING_ORDERS);

            //TT left ch FIR sample clear
            for (int i = 0; i < 512; i++) {
                anc_ff_fir_sample_r[i] = 0;
            }

            //for downsample; (feedforward left ch FIR coefs settings)
            for (int i = 0; i < FIR_DEHOWLING_ORDERS; i++) {
                anc_ff_fir_coefs_r[i] = fir_dehowling_coef_minimun[i];
            }
            //anc_ff_fir_coefs_r[0]=32767*256;

            codec->REG_114 = SET_BITFIELD(codec->REG_114, CODEC_FIR_GAIN_SEL_CH1, 6);

            codec->REG_0D0 &= ~CODEC_CODEC_TT0_FIR_EN;

            //setting the MC FIR filters;
            codec->REG_120 &= ~CODEC_STREAM0_FIR1_CH3;

            codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH3;

            codec->REG_120 = SET_BITFIELD(codec->REG_120, CODEC_FIR_ORDER_CH3, FIR_LEN);

            //enable fir delay.
            codec->REG_400 &= ~CODEC_PSAP_DEHOWL_FIR_EN_CH0;

            //for  delay(MC left ch FIR sample clear)
            for (int i = 0; i < 512; i++) {
                anc_fb_fir_sample_r[i] = 0;
            }

            //mc left ch FIR coefs settings
            for (int i = 0; i < FIR_LEN; i++) {
                anc_fb_fir_coefs_r[i] = 0;
            }
            anc_fb_fir_coefs_r[0] = 32767*256;

            //enable fir delay.
            codec->REG_400 |= CODEC_PSAP_DEHOWL_FIR_EN_CH0;

            dehowling_fir_delay = 0;

            codec->REG_124 = SET_BITFIELD(codec->REG_124, CODEC_FIR_GAIN_SEL_CH3, 6);

            codec->REG_0D0 &= ~CODEC_CODEC_MM0_FIR_EN;

            //enable dehowling.
            codec->REG_400 &= ~CODEC_PSAP_DEHOWL_ENABLE;
        }
    }
#endif
#if defined(AUDIO_PSAP_EQ_HW)
    if (anc_type == PSAP_EQ) {
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            //set the DEHOWLING gain;
            psap_eq_ramp_gain_l = 512;
            psap_eq_ramp_coef_l = 0;

            for (int i = 0; i < IIR_COUNTER; i++) {
                psap_eq_filtes_l_old.iir_coef[i].coef_a[0] = 0;
                psap_eq_filtes_l_old.iir_coef[i].coef_a[1] = 0;
                psap_eq_filtes_l_old.iir_coef[i].coef_a[2] = 0;
                psap_eq_filtes_l_old.iir_coef[i].coef_b[0] = 0;
                psap_eq_filtes_l_old.iir_coef[i].coef_b[1] = 0;
                psap_eq_filtes_l_old.iir_coef[i].coef_b[2] = 0;
            }

            psap_eq_filtes_l_old.total_gain = 512;
            psap_eq_filtes_l_old.iir_counter = IIR_PSAP_EQ_COUNTER;
            psap_eq_filtes_l_old.iir_bypass_flag = 0;

            anc_iir6_init();

            codec->REG_33C |= CODEC_CODEC_TWS_PSAP_EQ;

        }
    }
#endif
    if (((ff_open_flag == 1) || (tt_open_flag == 1) || (ff1_open_flag == 1) || (ff2_open_flag == 1) || (ff3_open_flag == 1))
        && ((fb_open_flag == 1) || (fb1_open_flag == 1))){
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 |= CODEC_CODEC_DUAL_ANC_CH0;
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 |= CODEC_CODEC_DUAL_ANC_CH1;
        }
#endif

    } else if ((fb_open_flag == 1) || (fb1_open_flag == 1)) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH0;
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH1;
        }
#endif
    } else if ((fb_open_flag == 0) && (fb1_open_flag == 0)) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            codec->REG_0D0 &= ~CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH0;
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            codec->REG_0D0 &= ~CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH1;
        }
#endif
    }

    if ((ff_open_flag == 1) || (ff1_open_flag == 1) || (ff2_open_flag == 1) || (ff3_open_flag == 1)
        || (fb_open_flag == 1) || (fb1_open_flag == 1) || (tt_open_flag == 1)) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                codec->REG_0D0 |= CODEC_CODEC_ANC_ENABLE_CH0;
            }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
            if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
                codec->REG_0D0 |= CODEC_CODEC_ANC_ENABLE_CH1;
            }
#endif
    }

}

static void anc_ctrl_reg_close(enum ANC_TYPE_T anc_type)
{
    uint32_t iir_clk_value;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {

        if (anc_type == ANC_FEEDFORWARD) {
            //set the FF gain;
            codec->REG_0D4 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH0;
            codec->REG_0D4 = SET_BITFIELD(codec->REG_0D4, CODEC_CODEC_ANC_MUTE_GAIN_FF_CH0, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_0D4 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH0;
        }
        if (anc_type == ANC_FEEDFORWARD1) {
            //set the FF1 gain;
            codec->REG_8E0 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH0;
            codec->REG_8E0 = SET_BITFIELD(codec->REG_8E0, CODEC_CODEC_ANC_MUTE_GAIN_FF1_CH0, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_8E0 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH0;
        }
        if (anc_type == ANC_FEEDFORWARD2) {
            //set the FF2 gain;
            codec->REG_8E4 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH0;
            codec->REG_8E4 = SET_BITFIELD(codec->REG_8E4, CODEC_CODEC_ANC_MUTE_GAIN_FF2_CH0, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_8E4 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH0;
        }
        if (anc_type == ANC_FEEDFORWARD3) {
            //set the FF3 gain;
            codec->REG_8E8 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH0;
            codec->REG_8E8 = SET_BITFIELD(codec->REG_8E8, CODEC_CODEC_ANC_MUTE_GAIN_FF3_CH0, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_8E8 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH0;
        }
#if defined(AUDIO_ANC_TT_HW)
        if (anc_type == ANC_TALKTHRU) {
            //set the TT gain;
            codec->REG_230 &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH0;
            codec->REG_230 = SET_BITFIELD(codec->REG_230, CODEC_CODEC_MUTE_GAIN_COEF_TT_CH0, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_230 |= CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH0;
        }
#endif
        if (anc_type == ANC_FEEDBACK) {
            //set the FB gain;
            codec->REG_0D8 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH0;
            codec->REG_0D8 = SET_BITFIELD(codec->REG_0D8, CODEC_CODEC_ANC_MUTE_GAIN_FB_CH0, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_0D8 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH0;

#if defined(AUDIO_ANC_FB_MC) ||defined(AUDIO_ANC_FB_MC_HW)
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH0;
            codec->REG_0DC &= ~CODEC_CODEC_FEEDBACK_MC_EN_CH0;
#endif
        }
        if (anc_type == ANC_FEEDBACK1) {
            //set the FB1 gain;
            codec->REG_8EC &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH0;
            codec->REG_8EC = SET_BITFIELD(codec->REG_8EC, CODEC_CODEC_ANC_MUTE_GAIN_FB1_CH0, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_8EC |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH0;
#if defined(AUDIO_ANC_FB_MC1) ||defined(AUDIO_ANC_FB_MC1_HW)
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH0;
            codec->REG_904 &= ~CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
#endif
        }
#if defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type == ANC_MUSICCANCLE) {
            //set the MC gain;
            codec->REG_234 &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH0;
            codec->REG_234 = SET_BITFIELD(codec->REG_234, CODEC_CODEC_MUTE_GAIN_COEF_MM_CH0, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_234 |= CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH0;
        }
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        if (anc_type == ANC_MUSICCANCLE1) {
            //set the MC1 gain;
            codec->REG_90C &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH0;
            codec->REG_90C = SET_BITFIELD(codec->REG_90C, CODEC_CODEC_MUTE_GAIN_COEF_MM1_CH0, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_90C |= CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH0;
        }
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
        if (anc_type == ANC_SPKCALIB) {
            //disable iir 1.
            codec->REG_33C &= ~CODEC_CODEC_TWS_ANC_EQ;
        }
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
        if (anc_type==ANC_DEHOWLING) {
            //disable fir delay.
            codec->REG_400 &= ~CODEC_PSAP_DEHOWL_FIR_EN_CH0;

            //disable dehowling.
            codec->REG_400 &= ~CODEC_PSAP_DEHOWL_ENABLE;
        }
#endif

        if (((ff_open_flag == 1) || (ff1_open_flag == 1) || (ff2_open_flag == 1) || (ff3_open_flag == 1) || (tt_open_flag == 1))
            && ((fb_open_flag == 1) || (fb1_open_flag == 1))) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 |= CODEC_CODEC_DUAL_ANC_CH0;
        } else if ((fb_open_flag == 1) || (fb1_open_flag == 1)) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH0;
        } else if ((fb_open_flag == 0) && (fb1_open_flag == 0)) {
            codec->REG_0D0 &= ~CODEC_CODEC_FEEDBACK_CH0;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH0;
        }

        if ((ff_open_flag == 1) && (ff1_open_flag == 1) && (ff2_open_flag == 1) && (ff3_open_flag == 1)
            && (fb_open_flag == 1) && (fb1_open_flag == 1) && (tt_open_flag == 1)) {
            codec->REG_0D0 &= ~CODEC_CODEC_ANC_ENABLE_CH0;
        }

        // TODO should cheange iir close logic
        if (ff_open_flag == 0) {
            //disable iir0 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR0;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (ff1_open_flag == 0) {
            //disable iir8 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR8;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (ff2_open_flag == 0) {
            //disable iir9 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR9;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (ff3_open_flag == 0) {
            //disable iir10 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR10;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (tt_open_flag == 0) {
            //disable iir1 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR1;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (fb_open_flag == 0) {
            //disable iir4 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR4;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (fb1_open_flag == 0) {
            //disable iir11 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR11;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (mc_open_flag == 0) {
            //disable iir5 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR5;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (mc1_open_flag == 0) {
            //disable iir16 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR16;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws == 1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {

#if defined(AUDIO_ANC_TT_HW)
        if (anc_type == ANC_TALKTHRU) {
            //set the TT gain;
            codec->REG_230 &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH1;
            codec->REG_230 = SET_BITFIELD(codec->REG_230, CODEC_CODEC_MUTE_GAIN_COEF_TT_CH1, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_230 |= CODEC_CODEC_MUTE_GAIN_UPDATE_TT_CH1;
        }
#endif

        if (tt_open_flag == 0) {
            //disable iir3 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR3;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
    }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {

        if (anc_type == ANC_FEEDFORWARD) {
            //set the FF gain;
            codec->REG_0D4 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH1;
            codec->REG_0D4 = SET_BITFIELD(codec->REG_0D4, CODEC_CODEC_ANC_MUTE_GAIN_FF_CH1, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_0D4 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF_CH1;
        }
        if (anc_type == ANC_FEEDFORWARD1) {
            //set the FF1 gain;
            codec->REG_8E0 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH1;
            codec->REG_8E0 = SET_BITFIELD(codec->REG_8E0, CODEC_CODEC_ANC_MUTE_GAIN_FF1_CH1, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_8E0 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF1_CH1;
        }
        if (anc_type == ANC_FEEDFORWARD2) {
            //set the FF2 gain;
            codec->REG_8E4 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH1;
            codec->REG_8E4 = SET_BITFIELD(codec->REG_8E4, CODEC_CODEC_ANC_MUTE_GAIN_FF2_CH1, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_8E4 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF2_CH1;
        }
        if (anc_type == ANC_FEEDFORWARD3) {
            //set the FF3 gain;
            codec->REG_8E8 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH1;
            codec->REG_8E8 = SET_BITFIELD(codec->REG_8E8, CODEC_CODEC_ANC_MUTE_GAIN_FF3_CH1, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_8E8 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FF3_CH1;
        }
        if (anc_type == ANC_FEEDBACK) {
            //set the FB gain;
            codec->REG_0D8 &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH1;
            codec->REG_0D8 = SET_BITFIELD(codec->REG_0D8, CODEC_CODEC_ANC_MUTE_GAIN_FB_CH1, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_0D8 |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB_CH1;

#if defined(AUDIO_ANC_FB_MC) ||defined(AUDIO_ANC_FB_MC_HW)
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH1;
            codec->REG_0DC &= ~CODEC_CODEC_FEEDBACK_MC_EN_CH1;
#endif
        }
        if (anc_type == ANC_FEEDBACK1) {
            //set the FB1 gain;
            codec->REG_8EC &= ~CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH1;
            codec->REG_8EC = SET_BITFIELD(codec->REG_8EC, CODEC_CODEC_ANC_MUTE_GAIN_FB1_CH1, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_8EC |= CODEC_CODEC_ANC_MUTE_GAIN_UPDATE_FB1_CH1;
#if defined(AUDIO_ANC_FB_MC1) ||defined(AUDIO_ANC_FB_MC1_HW)
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH1;
            codec->REG_904 &= ~CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
#endif
        }
#if defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type == ANC_MUSICCANCLE) {
            //set the TT gain;
            codec->REG_234 &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH1;
            codec->REG_234 = SET_BITFIELD(codec->REG_234, CODEC_CODEC_MUTE_GAIN_COEF_MM_CH1, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_234 |= CODEC_CODEC_MUTE_GAIN_UPDATE_MM_CH1;
        }
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        if (anc_type == ANC_MUSICCANCLE1) {
            //set the TT gain;
            codec->REG_90C &= ~CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH1;
            codec->REG_90C = SET_BITFIELD(codec->REG_90C, CODEC_CODEC_MUTE_GAIN_COEF_MM1_CH1, 0);
            hal_sys_timer_delay_us(1);
            codec->REG_90C |= CODEC_CODEC_MUTE_GAIN_UPDATE_MM1_CH1;
        }
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
        if (anc_type == ANC_DEHOWLING) {
            //disable fir delay.
            codec->REG_400 &= ~CODEC_PSAP_DEHOWL_FIR_EN_CH0;

            //disable dehowling.
            codec->REG_400 &= ~CODEC_PSAP_DEHOWL_ENABLE;
        }
#endif

        if (((ff_open_flag == 1) || (ff1_open_flag == 1) || (ff2_open_flag == 1) || (ff3_open_flag == 1) || (tt_open_flag == 1))
            && ((fb_open_flag == 1) || (fb1_open_flag == 1))) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 |= CODEC_CODEC_DUAL_ANC_CH1;
        } else if ((fb_open_flag == 1) || (fb1_open_flag == 1)) {
            codec->REG_0D0 |= CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH1;
        } else if ((fb_open_flag == 0) && (fb1_open_flag == 0)) {
            codec->REG_0D0 &= ~CODEC_CODEC_FEEDBACK_CH1;
            codec->REG_0D0 &= ~CODEC_CODEC_DUAL_ANC_CH1;
        }

        if ((ff_open_flag == 1) && (ff1_open_flag == 1) && (ff2_open_flag == 1) && (ff3_open_flag == 1)
            && (fb_open_flag == 1) && (fb1_open_flag == 1) && (tt_open_flag == 1)) {
            codec->REG_0D0 &= ~CODEC_CODEC_ANC_ENABLE_CH1;
        }

        // TODO should cheange iir close logic
        if (ff_open_flag == 0) {
            //disable iir2 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR2;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (ff1_open_flag == 0) {
            //disable iir12 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR12;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (ff2_open_flag == 0) {
            //disable iir13 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR13;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (ff3_open_flag == 0) {
            //disable iir14 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR14;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (fb_open_flag == 0) {
            //disable iir6 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR6;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (fb1_open_flag == 0) {
            //disable iir15 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR15;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (mc_open_flag==0) {
            //disable iir7 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR7;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
        if (mc1_open_flag==0) {
            //disable iir17 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR17;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
#if defined(AUDIO_PSAP_DEHOWLING_HW)
        if (psap_dehowling_open_flag == 0){
            //disable iir1 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR3;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
        if (spkcalib_open_flag == 0) {
            //disable iir1 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR2;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
#endif

#if defined(AUDIO_PSAP_EQ_HW)
        if (psap_eq_open_flag == 0) {
            //disable iir1 clock
            iir_clk_value = GET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC);
            iir_clk_value &= ~CODEC_EN_CLK_IIR_IIR6;
            codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, iir_clk_value);
        }
#endif
    }
#endif
}

int anc_opened(enum ANC_TYPE_T anc_type)
{
    int32_t open_flag=0;

    // todo anc switch logic
    if (anc_type & ANC_FEEDFORWARD){
        open_flag |= (ff_open_flag<<1);
    }
    if (anc_type & ANC_FEEDFORWARD1){
        open_flag |= (ff1_open_flag<<7);
    }
    if (anc_type & ANC_FEEDFORWARD2){
        open_flag |= (ff2_open_flag<<8);
    }
    if (anc_type & ANC_FEEDFORWARD3){
        open_flag |= (ff3_open_flag<<9);
    }
    if (anc_type & ANC_FEEDBACK){
        open_flag |= (fb_open_flag<<2);
    }
    if (anc_type & ANC_FEEDBACK1){
        open_flag |= (fb1_open_flag<<10);
    }
#if defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU){
        open_flag |= (tt_open_flag<<3);
    }
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type & ANC_MUSICCANCLE){
        open_flag |= (mc_open_flag<<4);
    }
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type & ANC_MUSICCANCLE1){
        open_flag |= (mc1_open_flag<<11);
    }
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
    if (anc_type & ANC_SPKCALIB) {
        open_flag |= (spkcalib_open_flag<<5);
    }
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
    if (anc_type & ANC_DEHOWLING) {
        open_flag |= (psap_dehowling_open_flag<<6);
    }
#endif
    return open_flag;
}

#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK)|| defined(ANC_TT_CHECK)
static int32_t howling_check_delay = 5000; // recovery time ms.
static int32_t howling_timer = 400; // ms.
static int32_t howling_set_gain_level = 0; // ms.

#define HOWLING_GAIN_0dB (512)
#define HOWLING_GAIN_m3dB (362)
#define HOWLING_GAIN_m6dB (256)
#define HOWLING_GAIN_m9dB (181)
#define HOWLING_GAIN_m12dB (128)
static void anc_howling_check_irq_handler(uint32_t status)
{
    //TRACE(1,"%s,", __func__);
    uint32_t howling_time=TICKS_TO_MS(hal_sys_timer_get());

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (status & CODEC_FB_CHECK_ERROR_TRIG_CH0) {
            TRACE(1,"howling_cnt_l:%d",howling_cnt_l);
            TRACE(1,"*Threshold:%10d,Data Energy :%10d",
                GET_BITFIELD(codec->REG_138, CODEC_CODEC_FB_CHECK_THRESHOLD_CH0),
                GET_BITFIELD(codec->REG_140, CODEC_CODEC_FB_CHECK_DATA_AVG_KEEP_CH0));

            if (howling_cnt_l == 0) {
#if defined(ANC_FF_CHECK)
                ff_howling_gain_l = HOWLING_GAIN_m3dB;
#elif defined(ANC_TT_CHECK)
                tt_howling_gain_l = HOWLING_GAIN_m3dB;
#elif defined(ANC_FB_CHECK)
                fb_howling_gain_l = HOWLING_GAIN_m3dB;
#endif
                howling_cnt_l = 1;
                howling_time_l = howling_time;
            } else if ((howling_cnt_l == 1) && (howling_time > (howling_time_l + howling_timer))) {
#if defined(ANC_FF_CHECK)
                ff_howling_gain_l = HOWLING_GAIN_m6dB;
#elif defined(ANC_TT_CHECK)
                tt_howling_gain_l = HOWLING_GAIN_m6dB;
#elif defined(ANC_FB_CHECK)
                fb_howling_gain_l = HOWLING_GAIN_m6dB;
#endif
                howling_cnt_l = 2;
                howling_time_l = howling_time;
            } else if ((howling_cnt_l == 2) && (howling_time > (howling_time_l + howling_timer))) {
#if defined(ANC_FF_CHECK)
                ff_howling_gain_l = HOWLING_GAIN_m9dB;
#elif defined(ANC_TT_CHECK)
                tt_howling_gain_l = HOWLING_GAIN_m9dB;
#elif defined(ANC_FB_CHECK)
                fb_howling_gain_l = HOWLING_GAIN_m9dB;
#endif
                howling_cnt_l = 3;
                howling_time_l = howling_time;
            } else if ((howling_cnt_l == 3) && (howling_time > (howling_time_l + howling_timer))) {
#if defined(ANC_FF_CHECK)
                ff_howling_gain_l = 0;
#elif defined(ANC_TT_CHECK)
                tt_howling_gain_l = 0;
#elif defined(ANC_FB_CHECK)
                fb_howling_gain_l = 0;
#endif
                howling_cnt_l = 4;
            }
#if defined(ANC_FF_CHECK)
            TRACE(1,"ff_howling_gain_l:%d", ff_howling_gain_l);
#elif defined(ANC_TT_CHECK)
            TRACE(1,"tt_howling_gain_l:%d", tt_howling_gain_l);
#elif defined(ANC_FB_CHECK)
            TRACE(1,"fb_howling_gain_l:%d", fb_howling_gain_l);
#endif

            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH0;

            hwtimer_stop(anc_howling_check_dev_timer_l);
            hwtimer_start(anc_howling_check_dev_timer_l, howling_check_delay);

#if defined(ANC_FF_CHECK)
            if (iir0_coef_using == 0) {
                iir0_gaina_cfg_gain();
            } else {
                iir0_gainb_cfg_gain();
            }
#elif defined(ANC_TT_CHECK)
            if (iir1_coef_using == 0) {
                iir1_gaina_cfg_gain();
            } else {
                iir1_gainb_cfg_gain();
            }
#elif defined(ANC_FB_CHECK)
            if (iir4_coef_using == 0) {
                iir4_gaina_cfg_gain();
            } else {
                iir4_gainb_cfg_gain();
            }
#endif
            codec->REG_130 |= CODEC_CODEC_FB_CHECK_ENABLE_CH0;
        }
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
        if (status & CODEC_FB_CHECK_ERROR_TRIG_CH1) {
            TRACE(1,"howling_cnt_r:%d",howling_cnt_r);
            TRACE(1,"*Threshold:%10d,Data Energy :%10d",
                GET_BITFIELD(codec->REG_13C, CODEC_CODEC_FB_CHECK_THRESHOLD_CH1),
                GET_BITFIELD(codec->REG_144, CODEC_CODEC_FB_CHECK_DATA_AVG_KEEP_CH1));

            if (howling_cnt_r == 0) {
#if defined(ANC_FF_CHECK)
                ff_howling_gain_r = HOWLING_GAIN_m3dB;
#elif defined(ANC_TT_CHECK)
                tt_howling_gain_r = HOWLING_GAIN_m3dB;
#elif defined(ANC_FB_CHECK)
                fb_howling_gain_r = HOWLING_GAIN_m3dB;
#endif
                howling_cnt_r = 1;
                howling_time_r = howling_time;
            } else if ((howling_cnt_r == 1)&&(howling_time > (howling_time_r + howling_timer))) {
#if defined(ANC_FF_CHECK)
                ff_howling_gain_r=HOWLING_GAIN_m6dB;
#elif defined(ANC_TT_CHECK)
                tt_howling_gain_r=HOWLING_GAIN_m6dB;
#elif defined(ANC_FB_CHECK)
                fb_howling_gain_r=HOWLING_GAIN_m6dB;
#endif
                howling_cnt_r=2;
                howling_time_r=howling_time;
            } else if ((howling_cnt_r == 2) && (howling_time > (howling_time_r + howling_timer))) {
#if defined(ANC_FF_CHECK)
                ff_howling_gain_r = HOWLING_GAIN_m9dB;
#elif defined(ANC_TT_CHECK)
                tt_howling_gain_r = HOWLING_GAIN_m9dB;
#elif defined(ANC_FB_CHECK)
                fb_howling_gain_r = HOWLING_GAIN_m9dB;
#endif
                howling_cnt_r = 3;
                howling_time_r = howling_time;
            } else if ((howling_cnt_r == 3) && (howling_time > (howling_time_r + howling_timer))) {
#if defined(ANC_FF_CHECK)
                ff_howling_gain_r = 0;
#elif defined(ANC_TT_CHECK)
                tt_howling_gain_r = 0;
#elif defined(ANC_FB_CHECK)
                fb_howling_gain_r = 0;
#endif
                howling_cnt_r = 4;
            }

#if defined(ANC_FF_CHECK)
            TRACE(1,"ff_howling_gain_r:%d", ff_howling_gain_r);
#elif defined(ANC_TT_CHECK)
            TRACE(1,"tt_howling_gain_r:%d", tt_howling_gain_r);
#elif defined(ANC_FB_CHECK)
            TRACE(1,"fb_howling_gain_r:%d", fb_howling_gain_r);
#endif

            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;

            hwtimer_stop(anc_howling_check_dev_timer_r);
            hwtimer_start(anc_howling_check_dev_timer_r, howling_check_delay);

#if defined(ANC_FF_CHECK)
            if (iir2_coef_using == 0) {
                iir2_gaina_cfg_gain();
            } else {
                iir2_gainb_cfg_gain();
            }
#elif defined(ANC_TT_CHECK)
            if(iir3_coef_using == 0) {
                iir3_gaina_cfg_gain();
            } else {
                iir3_gainb_cfg_gain();
            }
#elif defined(ANC_FB_CHECK)
            if(iir6_coef_using == 0) {
                iir6_gaina_cfg_gain();
            } else {
                iir6_gainb_cfg_gain();
            }
#endif
            codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;
        }
    }
#endif

#if defined(ANC_2CH_CHECK)
        if (status & CODEC_FB_CHECK_ERROR_TRIG_CH1) {
            TRACE(1,"tws_2ch_howling_cnt_l:%d",tws_2ch_howling_cnt_l);
            TRACE(1,"*Threshold:%10d,Data Energy :%10d",
                GET_BITFIELD(codec->REG_13C, CODEC_CODEC_FB_CHECK_THRESHOLD_CH1),
                GET_BITFIELD(codec->REG_144, CODEC_CODEC_FB_CHECK_DATA_AVG_KEEP_CH1));

            // Can add operation.

            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;

            hwtimer_stop(anc_tws_2ch_howling_check_dev_timer_l);
            hwtimer_start(anc_tws_2ch_howling_check_dev_timer_l, howling_check_delay);

            codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;
        }
#endif
}
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
static void anc_left_howling_check_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if defined(ANC_FF_CHECK)
    ff_howling_gain_l = HOWLING_GAIN_0dB;

    if (iir0_coef_using == 0) {
        iir0_gaina_cfg_gain();
    } else {
        iir0_gainb_cfg_gain();
    }
#elif defined(ANC_TT_CHECK)
    tt_howling_gain_l = HOWLING_GAIN_0dB;

    if (iir1_coef_using == 0) {
        iir1_gaina_cfg_gain();
    } else {
        iir1_gainb_cfg_gain();
    }
#elif defined(ANC_FB_CHECK)
    fb_howling_gain_l = HOWLING_GAIN_0dB;

    if (iir4_coef_using == 0) {
        iir4_gaina_cfg_gain();
    } else {
        iir4_gainb_cfg_gain();
    }
#endif
    howling_cnt_l = howling_set_gain_level;
    howling_time_l = 0;
}
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
static void anc_right_howling_check_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if defined(ANC_FF_CHECK)
    ff_howling_gain_r = HOWLING_GAIN_0dB;

    if (iir2_coef_using == 0) {
        iir2_gaina_cfg_gain();
    } else {
        iir2_gainb_cfg_gain();
    }
#elif defined(ANC_TT_CHECK)
    tt_howling_gain_r = HOWLING_GAIN_0dB;

    if (iir3_coef_using == 0) {
        iir3_gaina_cfg_gain();
    } else {
        iir3_gainb_cfg_gain();
    }
#elif defined(ANC_FB_CHECK)
    fb_howling_gain_r = HOWLING_GAIN_0dB;

    if (iir6_coef_using == 0) {
        iir6_gaina_cfg_gain();
    } else {
        iir6_gainb_cfg_gain();
    }
#endif
    howling_cnt_r = howling_set_gain_level;
    howling_time_r = 0;
}
#endif

#if defined(ANC_2CH_CHECK)
static void anc_tws_2ch_howling_check_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    tws_2ch_howling_cnt_l = 0;
    tws_2ch_howling_time_l = 0;
}
#endif

#endif

int32_t anc_process_set_cfg(const anc_process_cfg * anc_cfg)
{
    const anc_howling_check_cfg * howling_check_cfg = &(anc_cfg->howling_check_cfg);
    TRACE(1,"%s: recover_time=%d(ms), interval_time=%d, gain_level=%d", __func__,
                                            howling_check_cfg->howling_recover_time,
                                            howling_check_cfg->howling_interval_time,
                                            howling_check_cfg->howling_set_gain_level);

#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK)|| defined(ANC_TT_CHECK)
    howling_check_delay = ((MS_TO_TICKS(howling_check_cfg->howling_recover_time)));
    howling_timer = howling_check_cfg->howling_interval_time;
    howling_set_gain_level = howling_check_cfg->howling_set_gain_level;
#endif

    memcpy(&g_anc_bf_cfg, &(anc_cfg->bf_cfg), sizeof(anc_bf_cfg_t));
    TRACE(4,"%s: bf_enable=%d, tt_delay_num=%d, tt_pdu_mix_flag=%d, tt_pdu_off_flag=%d", __func__,
                                                                                        g_anc_bf_cfg.enable,
                                                                                        g_anc_bf_cfg.tt_delay_num,
                                                                                        g_anc_bf_cfg.tt_pdu_mix_flag,
                                                                                        g_anc_bf_cfg.tt_pdu_off_flag);
    TRACE(4,"%s: anc_ff_calib_gain=%d, anc_tt_calib_gain=%d, tt_delay_flag=%d", __func__,
                                                                                        g_anc_bf_cfg.anc_ff_calib_gain,
                                                                                        g_anc_bf_cfg.anc_tt_calib_gain,
                                                                                        g_anc_bf_cfg.tt_delay_flag);

    using_tt_as_ff_en = anc_cfg->using_tt_as_ff_en;
    return 0;
}

static void anc_ff_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (iir0_coef_using == 0) {
            iir0_gaina_cfg_gain();
        } else {
            iir0_gainb_cfg_gain();
        }
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (iir2_coef_using == 0) {
            iir2_gaina_cfg_gain();
        } else {
            iir2_gainb_cfg_gain();
        }
    }
#endif
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    g_ff_coef_gain_ramping = true;
    hwtimer_stop(anc_ff_switching_timer);
    hwtimer_start(anc_ff_switching_timer, anc_switching_coef_delay_ff);
#endif
}

static void anc_ff1_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (iir8_coef_using == 0) {
            iir8_gaina_cfg_gain();
        } else {
            iir8_gainb_cfg_gain();
        }
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (iir12_coef_using == 0) {
            iir12_gaina_cfg_gain();
        } else {
            iir12_gainb_cfg_gain();
        }
    }
#endif
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    g_ff1_coef_gain_ramping = true;
    hwtimer_stop(anc_ff1_switching_timer);
    hwtimer_start(anc_ff1_switching_timer, anc_switching_coef_delay_ff1);
#endif
}

static void anc_ff2_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (iir9_coef_using == 0) {
            iir9_gaina_cfg_gain();
        } else {
            iir9_gainb_cfg_gain();
        }
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (iir13_coef_using == 0) {
            iir13_gaina_cfg_gain();
        } else {
            iir13_gainb_cfg_gain();
        }
    }
#endif
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    g_ff2_coef_gain_ramping = true;
    hwtimer_stop(anc_ff2_switching_timer);
    hwtimer_start(anc_ff2_switching_timer, anc_switching_coef_delay_ff2);
#endif
}

static void anc_ff3_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (iir10_coef_using == 0) {
            iir10_gaina_cfg_gain();
        } else {
            iir10_gainb_cfg_gain();
        }
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (iir14_coef_using == 0) {
            iir14_gaina_cfg_gain();
        } else {
            iir14_gainb_cfg_gain();
        }
    }
#endif
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    g_ff3_coef_gain_ramping = true;
    hwtimer_stop(anc_ff3_switching_timer);
    hwtimer_start(anc_ff3_switching_timer, anc_switching_coef_delay_ff3);
#endif
}

#if defined(AUDIO_ANC_TT_HW)
static void anc_tt_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if(iir1_coef_using==0) {
            iir1_gaina_cfg_gain();
        } else {
            iir1_gainb_cfg_gain();
        }
    }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
        if(iir3_coef_using == 0) {
            iir3_gaina_cfg_gain();
        } else {
            iir3_gainb_cfg_gain();
        }
    }
#endif
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    g_tt_coef_gain_ramping = true;
    hwtimer_stop(anc_tt_switching_timer);
    hwtimer_start(anc_tt_switching_timer, anc_switching_coef_delay_tt);
#endif
    return;
}
#endif

static void anc_fb_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (iir4_coef_using == 0) {
            iir4_gaina_cfg_gain();
        } else {
            iir4_gainb_cfg_gain();
        }
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if(anc_output_ch_map&AUD_CHANNEL_MAP_CH1) {
        if(iir6_coef_using==0) {
            iir6_gaina_cfg_gain();
        } else {
            iir6_gainb_cfg_gain();
        }
    }
#endif
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    g_fb_coef_gain_ramping = true;
    hwtimer_stop(anc_fb_switching_timer);
    hwtimer_start(anc_fb_switching_timer, anc_switching_coef_delay_fb);
#endif
}

static void anc_fb1_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (iir11_coef_using == 0) {
            iir11_gaina_cfg_gain();
        } else {
            iir11_gainb_cfg_gain();
        }
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if(anc_output_ch_map&AUD_CHANNEL_MAP_CH1) {
        if (iir15_coef_using==0) {
            iir15_gaina_cfg_gain();
        } else {
            iir15_gainb_cfg_gain();
        }
    }
#endif
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    g_fb1_coef_gain_ramping = true;
    hwtimer_stop(anc_fb1_switching_timer);
    hwtimer_start(anc_fb1_switching_timer, anc_switching_coef_delay_fb1);
#endif
}

#if defined(AUDIO_PSAP_EQ_HW)
static void psap_eq_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
    if (iir6_coef_using == 0) {
        iir6_gaina_cfg_gain();
    } else {
        iir6_gainb_cfg_gain();
    }
}
#endif

#if defined(AUDIO_ANC_FB_MC_HW)
static void anc_mc_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (iir5_coef_using == 0) {
            iir5_gaina_cfg_gain();
        } else {
            iir5_gainb_cfg_gain();
        }
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (iir7_coef_using == 0) {
            iir7_gaina_cfg_gain();
        } else {
            iir7_gainb_cfg_gain();
        }
    }
#endif
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    g_mc_coef_gain_ramping = true;
    hwtimer_stop(anc_mc_switching_timer);
    hwtimer_start(anc_mc_switching_timer, anc_switching_coef_delay_mc);
#endif
}
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
static void anc_mc1_set_gain_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (iir16_coef_using == 0) {
            iir16_gaina_cfg_gain();
        } else {
            iir16_gainb_cfg_gain();
        }
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (iir17_coef_using == 0) {
            iir17_gaina_cfg_gain();
        } else {
            iir17_gainb_cfg_gain();
        }
    }
#endif
#if defined(ANC_IIR_LINEAR_SMOOTH_MODE)
    g_mc1_coef_gain_ramping = true;
    hwtimer_stop(anc_mc1_switching_timer);
    hwtimer_start(anc_mc1_switching_timer, anc_switching_coef_delay_mc1);
#endif
}
#endif

static void anc_ff_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    uint32_t lock;
    lock = int_lock();
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    g_ff_coef_gain_ramping = false;
#endif
    bool ff_reserve_flag = anc_ff_reserve_flag;

    if (anc_ff_reserve_flag) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef.anc_cfg_ff_l = anc_cfg_coef_new.anc_cfg_ff_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef.anc_cfg_ff_r = anc_cfg_coef_new.anc_cfg_ff_r;
        }
#endif
        anc_ff_reserve_flag = 0;
    } else {
        anc_ff_using_flag = 0;
    }
    int_unlock(lock);

    if (ff_reserve_flag) {
        anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDFORWARD);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        hwtimer_stop(anc_ff_switching_timer);
        hwtimer_start(anc_ff_switching_timer, anc_switching_coef_delay_ff);
#endif
    }
    return;
}

static void anc_ff1_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    uint32_t lock;
    lock = int_lock();
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    g_ff1_coef_gain_ramping = false;
#endif
    bool ff1_reserve_flag = anc_ff1_reserve_flag;

    if (anc_ff1_reserve_flag) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef.anc_cfg_ff1_l = anc_cfg_coef_new.anc_cfg_ff1_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef.anc_cfg_ff1_r = anc_cfg_coef_new.anc_cfg_ff1_r;
        }
#endif
        anc_ff1_reserve_flag = 0;
    } else {
        anc_ff1_using_flag = 0;
    }
    int_unlock(lock);

    if (ff1_reserve_flag) {
        anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDFORWARD1);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        hwtimer_stop(anc_ff1_switching_timer);
        hwtimer_start(anc_ff1_switching_timer, anc_switching_coef_delay_ff1);
#endif
    }
    return;
}

static void anc_ff2_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    uint32_t lock;
    lock = int_lock();
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    g_ff2_coef_gain_ramping = false;
#endif
    bool ff2_reserve_flag = anc_ff2_reserve_flag;

    if (anc_ff2_reserve_flag) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef.anc_cfg_ff2_l = anc_cfg_coef_new.anc_cfg_ff2_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef.anc_cfg_ff2_r = anc_cfg_coef_new.anc_cfg_ff2_r;
        }
#endif
        anc_ff2_reserve_flag = 0;
    } else {
        anc_ff2_using_flag = 0;
    }
    int_unlock(lock);

    if (ff2_reserve_flag) {
        anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDFORWARD2);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        hwtimer_stop(anc_ff2_switching_timer);
        hwtimer_start(anc_ff2_switching_timer, anc_switching_coef_delay_ff2);
#endif
    }
    return;
}

static void anc_ff3_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    uint32_t lock;
    lock = int_lock();
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    g_ff3_coef_gain_ramping = false;
#endif
    bool ff3_reserve_flag = anc_ff3_reserve_flag;

    if (anc_ff3_reserve_flag) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef.anc_cfg_ff3_l = anc_cfg_coef_new.anc_cfg_ff3_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef.anc_cfg_ff3_r = anc_cfg_coef_new.anc_cfg_ff3_r;
        }
#endif
        anc_ff3_reserve_flag = 0;
    } else {
        anc_ff3_using_flag = 0;
    }
    int_unlock(lock);

    if (ff3_reserve_flag) {
        anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDFORWARD3);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        hwtimer_stop(anc_ff3_switching_timer);
        hwtimer_start(anc_ff3_switching_timer, anc_switching_coef_delay_ff3);
#endif
    }
    return;
}

#if defined(AUDIO_ANC_TT_HW)
static void anc_tt_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    uint32_t lock;
    lock = int_lock();
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    g_tt_coef_gain_ramping = false;
#endif
    bool tt_reserve_flag = anc_tt_reserve_flag;

    if (anc_tt_reserve_flag) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef.anc_cfg_tt_l = anc_cfg_coef_new.anc_cfg_tt_l;
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            anc_cfg_coef.anc_cfg_tt_r = anc_cfg_coef_new.anc_cfg_tt_r;
        }
#endif
        anc_tt_reserve_flag = 0;
    } else {
        anc_tt_using_flag = 0;
    }
    int_unlock(lock);

    if (tt_reserve_flag) {
        anc_set_cfg_internal(&anc_cfg_coef, ANC_TALKTHRU);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        hwtimer_stop(anc_tt_switching_timer);
        hwtimer_start(anc_tt_switching_timer, anc_switching_coef_delay_tt);
#endif
    }
    return;
}
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
static void spkcalib_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    uint32_t lock;
    lock = int_lock();

    bool iir2_reserve_flag = spkcalib_reserve_flag;

    if (spkcalib_reserve_flag)
    {
        spkcalib_cfg = spkcalib_cfg_new;

        spkcalib_reserve_flag = 0;
        spkcalib_cfg_type = 0;
    } else {
        spkcalib_using_flag = 0;
    }
    int_unlock(lock);

    if (iir2_reserve_flag) {
        spkcalib_set_cfg_internal(&spkcalib_cfg);

        hwtimer_stop(spkcalib_switching_timer);
        hwtimer_start(spkcalib_switching_timer, spkcalib_switching_coef_delay);
    }
    return;
}
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
static void psap_dehowling_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    uint32_t lock;
    lock = int_lock();

    bool iir3_reserve_flag = psap_dehowling_reserve_flag;

    if (psap_dehowling_reserve_flag)
    {
        psap_dehowling_cfg = psap_dehowling_cfg_new;

        psap_dehowling_reserve_flag = 0;
        psap_dehowling_cfg_type = 0;
    } else {
        psap_dehowling_using_flag = 0;
    }
    int_unlock(lock);

    if (iir3_reserve_flag) {
        psap_dehowling_set_cfg_internal(&psap_dehowling_cfg);

        hwtimer_stop(psap_dehowling_switching_timer);
        hwtimer_start(psap_dehowling_switching_timer, psap_dehowling_switching_coef_delay);
    }
    return;
}
#endif

#if defined(AUDIO_PSAP_EQ_HW)
static void psap_eq_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);

    uint32_t lock;
    lock = int_lock();

    bool iir6_reserve_flag = psap_eq_reserve_flag;

    if (psap_eq_reserve_flag)
    {
        psap_eq_cfg = psap_eq_cfg_new;

        psap_eq_reserve_flag = 0;
        psap_eq_cfg_type = 0;
    } else {
        psap_eq_using_flag = 0;
    }
    int_unlock(lock);

    if (iir6_reserve_flag) {
        psap_eq_set_cfg_internal(&psap_eq_cfg);

        hwtimer_stop(psap_eq_switching_timer);
        hwtimer_start(psap_eq_switching_timer, psap_eq_switching_coef_delay);
    }
    return;
}
#endif

static void anc_fb_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
    uint32_t lock;
    lock = int_lock();
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    g_fb_coef_gain_ramping = false;
#endif
    bool fb_reserve_flag = anc_fb_reserve_flag;

    if (anc_fb_reserve_flag) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef.anc_cfg_fb_l = anc_cfg_coef_new.anc_cfg_fb_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef.anc_cfg_fb_r = anc_cfg_coef_new.anc_cfg_fb_r;
        }
#endif
        anc_fb_reserve_flag = 0;
    } else {
        anc_fb_using_flag = 0;
    }
    int_unlock(lock);

    if (fb_reserve_flag) {
        anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDBACK);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        hwtimer_stop(anc_fb_switching_timer);
        hwtimer_start(anc_fb_switching_timer, anc_switching_coef_delay_fb);
#endif
    }
    return;
}

static void anc_fb1_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
    uint32_t lock;
    lock = int_lock();
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    g_fb1_coef_gain_ramping = false;
#endif
    bool fb1_reserve_flag = anc_fb1_reserve_flag;

    if (anc_fb1_reserve_flag) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef.anc_cfg_fb1_l = anc_cfg_coef_new.anc_cfg_fb1_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef.anc_cfg_fb1_r = anc_cfg_coef_new.anc_cfg_fb1_r;
        }
#endif
        anc_fb1_reserve_flag = 0;
    } else {
        anc_fb1_using_flag = 0;
    }
    int_unlock(lock);

    if (fb1_reserve_flag) {
        anc_set_cfg_internal(&anc_cfg_coef, ANC_FEEDBACK1);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        hwtimer_stop(anc_fb1_switching_timer);
        hwtimer_start(anc_fb1_switching_timer, anc_switching_coef_delay_fb1);
#endif
    }
    return;
}

#if defined(AUDIO_ANC_FB_MC_HW)
static void anc_mc_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
    uint32_t lock;
    lock = int_lock();
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    g_mc_coef_gain_ramping = false;
#endif
    bool mc_reserve_flag = anc_mc_reserve_flag;

    if (anc_mc_reserve_flag) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef.anc_cfg_mc_l = anc_cfg_coef_new.anc_cfg_mc_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef.anc_cfg_mc_r = anc_cfg_coef_new.anc_cfg_mc_r;
        }
#endif
        anc_mc_reserve_flag = 0;
    } else {
        anc_mc_using_flag = 0;
    }
    int_unlock(lock);

    if (mc_reserve_flag) {
        anc_set_cfg_internal(&anc_cfg_coef, ANC_MUSICCANCLE);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        hwtimer_stop(anc_mc_switching_timer);
        hwtimer_start(anc_mc_switching_timer, anc_switching_coef_delay_mc);
#endif
    }
    return;
}
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
static void anc_mc1_switching_timer_handler(void *param)
{
    TRACE(1,"%s", __func__);
    uint32_t lock;
    lock = int_lock();
#ifdef ANC_IIR_LINEAR_SMOOTH_MODE
    g_mc1_coef_gain_ramping = false;
#endif
    bool mc1_reserve_flag = anc_mc1_reserve_flag;

    if (anc_mc1_reserve_flag) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_cfg_coef.anc_cfg_mc1_l = anc_cfg_coef_new.anc_cfg_mc1_l;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_cfg_coef.anc_cfg_mc1_r = anc_cfg_coef_new.anc_cfg_mc1_r;
        }
#endif
        anc_mc1_reserve_flag = 0;
    } else {
        anc_mc1_using_flag = 0;
    }
    int_unlock(lock);

    if (mc1_reserve_flag) {
        anc_set_cfg_internal(&anc_cfg_coef, ANC_MUSICCANCLE1);
#if !defined(ANC_IIR_LINEAR_SMOOTH_MODE)
        hwtimer_stop(anc_mc1_switching_timer);
        hwtimer_start(anc_mc1_switching_timer, anc_switching_coef_delay_mc1);
#endif
    }
    return;
}
#endif

#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) || defined(ANC_TT_CHECK)
static void anc_ff_fb_tt_check_init(void)
{
    hal_codec_anc_fb_check_set_irq_handler(anc_howling_check_irq_handler);

    fb_check_open_flag = 1;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)

    codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH0;
    codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH0;

    if (analog_debug_get_anc_calib_mode()) {
        codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH0_MSK;
    } else {
        codec->REG_778 |= CODEC_FB_CHECK_ERROR_TRIG_CH0_MSK;
    }
    codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH0;

    codec->REG_130 = SET_BITFIELD(codec->REG_130, CODEC_CODEC_FB_CHECK_ACC_SAMPLE_RATE_CH0, 3);
#if defined(ANC_FB_CHECK)
    codec->REG_130 = SET_BITFIELD(codec->REG_130, CODEC_CODEC_FB_CHECK_SRC_SEL_CH0, g_howling_check_data);
#elif defined(ANC_FF_CHECK)
    codec->REG_130 = SET_BITFIELD(codec->REG_130, CODEC_CODEC_FB_CHECK_SRC_SEL_CH0, g_howling_check_data);
#elif defined(ANC_TT_CHECK)
    codec->REG_130 = SET_BITFIELD(codec->REG_130, CODEC_CODEC_FB_CHECK_SRC_SEL_CH0, g_howling_check_data);
    codec->REG_33C |= CODEC_CODEC_PDU_MIX_EN_CH0;
#endif
    codec->REG_130 = SET_BITFIELD(codec->REG_130, CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH0, 64);
    codec->REG_130 = SET_BITFIELD(codec->REG_130, CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH0, 64);

    codec->REG_138 = SET_BITFIELD(codec->REG_138, CODEC_CODEC_FB_CHECK_THRESHOLD_CH0, ANC_HOWLING_THRESHOLD_0dB);
    codec->REG_130 |= CODEC_CODEC_FB_CHECK_ENABLE_CH0;

    ff_howling_gain_l = 512;
    fb_howling_gain_l = 512;
    tt_howling_gain_l = 512;

    howling_cnt_l = howling_set_gain_level;
    howling_time_l = 0;
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;
    codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;

    if (analog_debug_get_anc_calib_mode()) {
        codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
    } else {
        codec->REG_778 |= CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
    }
    codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH1;

    codec->REG_134 = SET_BITFIELD(codec->REG_134, CODEC_CODEC_FB_CHECK_ACC_SAMPLE_RATE_CH1, 3);
#if defined(ANC_FB_CHECK)
    codec->REG_134 = SET_BITFIELD(codec->REG_134, CODEC_CODEC_FB_CHECK_SRC_SEL_CH1, g_howling_check_data);
#elif defined(ANC_FF_CHECK)
    codec->REG_134 = SET_BITFIELD(codec->REG_134, CODEC_CODEC_FB_CHECK_SRC_SEL_CH1, g_howling_check_data);
#elif defined(ANC_TT_CHECK)
    codec->REG_134 = SET_BITFIELD(codec->REG_134, CODEC_CODEC_FB_CHECK_SRC_SEL_CH1, g_howling_check_data);
    codec->REG_33C |= CODEC_CODEC_PDU_MIX_EN_CH1;
#endif
    codec->REG_134 = SET_BITFIELD(codec->REG_134, CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH1, 64);
    codec->REG_134 = SET_BITFIELD(codec->REG_134, CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH1, 64);

    codec->REG_13C = SET_BITFIELD(codec->REG_13C, CODEC_CODEC_FB_CHECK_THRESHOLD_CH1, ANC_HOWLING_THRESHOLD_0dB);
    codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;

#if defined(ANC_2CH_CHECK)
    tws_2ch_howling_cnt_l = 0;
    tws_2ch_howling_time_l = 0;
#else
    ff_howling_gain_r = 512;
    fb_howling_gain_r = 512;
    tt_howling_gain_r = 512;

    howling_cnt_r = howling_set_gain_level;
    howling_time_r = 0;
#endif
#endif
    return;
}
#endif

static void anc_low_latency_mode(void)
{
    codec->REG_0C4 |= CODEC_CODEC_DAC_SINC_MODE_CH0 | CODEC_CODEC_DAC_SINC_MODE_CH1;
#ifdef AUDIO_ANC_768K_MODE
    codec->REG_0B4 |= CODEC_CODEC_DAC_SINC_CAS_CH0 | CODEC_CODEC_DAC_SINC_CAS_CH1;
    codec->REG_0A4 |= (CODEC_CODEC_ADC_SINC1_CAS_CH0(3) | CODEC_CODEC_ADC_SINC1_CAS_CH1(3)
                    | CODEC_CODEC_ADC_SINC1_CAS_CH2(3) | CODEC_CODEC_ADC_SINC1_CAS_CH3(3)
                    | CODEC_CODEC_ADC_SINC1_CAS_CH4(3));
    codec->REG_0A8 |= CODEC_CODEC_ADC_SINC1_CAS_CH5(3);
    codec->REG_BD8 |= CODEC_CODEC_ADC_SINC1_CAS_CH6(3) | CODEC_CODEC_ADC_SINC1_CAS_CH7(3)
                    | CODEC_CODEC_ADC_SINC1_CAS_CH8(3) | CODEC_CODEC_ADC_SINC1_CAS_CH9(3);
#else
    codec->REG_0A8 |= CODEC_CODEC_ADC_SINC2_MODE_CH0 | CODEC_CODEC_ADC_SINC2_MODE_CH1
                    | CODEC_CODEC_ADC_SINC2_MODE_CH2 | CODEC_CODEC_ADC_SINC2_MODE_CH3
                    | CODEC_CODEC_ADC_SINC2_MODE_CH4 | CODEC_CODEC_ADC_SINC2_MODE_CH5;
    codec->REG_BD8 |= CODEC_CODEC_ADC_SINC2_MODE_CH6 | CODEC_CODEC_ADC_SINC2_MODE_CH7
                    | CODEC_CODEC_ADC_SINC2_MODE_CH8 | CODEC_CODEC_ADC_SINC2_MODE_CH9;
#endif
}

int anc_open(enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;

    TRACE(1,"%s", __func__);

    if ((anc_type == ANC_FEEDFORWARD) && (ff_open_flag == 1))return err;
    if ((anc_type == ANC_FEEDFORWARD1) && (ff1_open_flag == 1))return err;
    if ((anc_type == ANC_FEEDFORWARD2) && (ff2_open_flag == 1))return err;
    if ((anc_type == ANC_FEEDFORWARD3) && (ff3_open_flag == 1))return err;
    if ((anc_type == ANC_FEEDBACK) && (fb_open_flag == 1))return err;
    if ((anc_type == ANC_FEEDBACK1) && (fb1_open_flag == 1))return err;
#if defined(AUDIO_ANC_TT_HW)
    if ((anc_type == ANC_TALKTHRU) && (tt_open_flag == 1))return err;
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
    if ((anc_type == ANC_MUSICCANCLE) && (mc_open_flag == 1))return err;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
    if ((anc_type == ANC_MUSICCANCLE1) && (mc1_open_flag == 1))return err;
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
    if ((anc_type == ANC_DEHOWLING) && (psap_dehowling_open_flag == 1))return err;
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
    if ((anc_type == ANC_SPKCALIB) && (spkcalib_open_flag == 1))return err;
#endif
#if defined(AUDIO_PSAP_EQ_HW)
    if ((anc_type == PSAP_EQ) && (psap_eq_open_flag == 1))return err;
#endif

    if (anc_ff_set_gain_timer == NULL) {
        anc_ff_set_gain_timer = hwtimer_alloc(anc_ff_set_gain_timer_handler, NULL);
        ASSERT(anc_ff_set_gain_timer, "Failed to alloc anc_ff_set_gain_timer");
    }
    if (anc_ff1_set_gain_timer == NULL) {
        anc_ff1_set_gain_timer = hwtimer_alloc(anc_ff1_set_gain_timer_handler, NULL);
        ASSERT(anc_ff1_set_gain_timer, "Failed to alloc anc_ff1_set_gain_timer");
    }
    if (anc_ff2_set_gain_timer == NULL) {
        anc_ff2_set_gain_timer = hwtimer_alloc(anc_ff2_set_gain_timer_handler, NULL);
        ASSERT(anc_ff2_set_gain_timer, "Failed to alloc anc_ff2_set_gain_timer");
    }
    if (anc_ff3_set_gain_timer == NULL) {
        anc_ff3_set_gain_timer = hwtimer_alloc(anc_ff3_set_gain_timer_handler, NULL);
        ASSERT(anc_ff3_set_gain_timer, "Failed to alloc anc_ff3_set_gain_timer");
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_tt_set_gain_timer == NULL) {
        anc_tt_set_gain_timer = hwtimer_alloc(anc_tt_set_gain_timer_handler, NULL);
        ASSERT(anc_tt_set_gain_timer, "Failed to alloc anc_tt_set_gain_timer");
    }
#endif
    if (anc_fb_set_gain_timer == NULL) {
        anc_fb_set_gain_timer = hwtimer_alloc(anc_fb_set_gain_timer_handler, NULL);
        ASSERT(anc_fb_set_gain_timer, "Failed to alloc anc_fb_set_gain_timer");
    }
    if (anc_fb1_set_gain_timer == NULL) {
        anc_fb1_set_gain_timer = hwtimer_alloc(anc_fb1_set_gain_timer_handler, NULL);
        ASSERT(anc_fb1_set_gain_timer, "Failed to alloc anc_fb1_set_gain_timer");
    }
#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_mc_set_gain_timer == NULL) {
        anc_mc_set_gain_timer = hwtimer_alloc(anc_mc_set_gain_timer_handler, NULL);
        ASSERT(anc_mc_set_gain_timer, "Failed to alloc anc_mc_set_gain_timer");
    }
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_mc1_set_gain_timer == NULL) {
        anc_mc1_set_gain_timer = hwtimer_alloc(anc_mc1_set_gain_timer_handler, NULL);
        ASSERT(anc_mc1_set_gain_timer, "Failed to alloc anc_mc1_set_gain_timer");
    }
#endif
#if defined(AUDIO_PSAP_EQ_HW)
    if (psap_eq_set_gain_timer == NULL) {
        psap_eq_set_gain_timer = hwtimer_alloc(psap_eq_set_gain_timer_handler, NULL);
        ASSERT(psap_eq_set_gain_timer, "Failed to alloc psap_eq_set_gain_timer");
    }
#endif

    if(anc_ff_switching_timer == NULL) {
        anc_ff_switching_timer = hwtimer_alloc(anc_ff_switching_timer_handler, NULL);
        ASSERT(anc_ff_switching_timer, "Failed to alloc anc_ff_switching_timer");
    }
    if(anc_ff1_switching_timer == NULL) {
        anc_ff1_switching_timer = hwtimer_alloc(anc_ff1_switching_timer_handler, NULL);
        ASSERT(anc_ff1_switching_timer, "Failed to alloc anc_ff1_switching_timer");
    }
    if(anc_ff2_switching_timer == NULL) {
        anc_ff2_switching_timer = hwtimer_alloc(anc_ff2_switching_timer_handler, NULL);
        ASSERT(anc_ff2_switching_timer, "Failed to alloc anc_ff2_switching_timer");
    }
    if(anc_ff3_switching_timer == NULL) {
        anc_ff3_switching_timer = hwtimer_alloc(anc_ff3_switching_timer_handler, NULL);
        ASSERT(anc_ff3_switching_timer, "Failed to alloc anc_ff3_switching_timer");
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_tt_switching_timer == NULL) {
        anc_tt_switching_timer = hwtimer_alloc(anc_tt_switching_timer_handler, NULL);
        ASSERT(anc_tt_switching_timer, "Failed to alloc anc_tt_switching_timer");
    }
#endif
    if (anc_fb_switching_timer == NULL) {
        anc_fb_switching_timer = hwtimer_alloc(anc_fb_switching_timer_handler, NULL);
        ASSERT(anc_fb_switching_timer, "Failed to alloc anc_fb_switching_timer");
    }
    if (anc_fb1_switching_timer == NULL) {
        anc_fb1_switching_timer = hwtimer_alloc(anc_fb1_switching_timer_handler, NULL);
        ASSERT(anc_fb1_switching_timer, "Failed to alloc anc_fb1_switching_timer");
    }
#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_mc_switching_timer == NULL) {
        anc_mc_switching_timer = hwtimer_alloc(anc_mc_switching_timer_handler, NULL);
        ASSERT(anc_mc_switching_timer, "Failed to anc_mc_switching_timer");
    }
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_mc1_switching_timer == NULL) {
        anc_mc1_switching_timer = hwtimer_alloc(anc_mc1_switching_timer_handler, NULL);
        ASSERT(anc_mc1_switching_timer, "Failed to anc_mc1_switching_timer");
    }
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
    if (spkcalib_switching_timer == NULL) {
        spkcalib_switching_timer = hwtimer_alloc(spkcalib_switching_timer_handler, NULL);
        ASSERT(spkcalib_switching_timer, "Failed to alloc spkcalib_switching_timer");
    }
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
    if (psap_dehowling_switching_timer == NULL) {
        psap_dehowling_switching_timer = hwtimer_alloc(psap_dehowling_switching_timer_handler, NULL);
        ASSERT(psap_dehowling_switching_timer, "Failed to alloc psap_dehowling_switching_timer");
    }
#endif
#if defined(AUDIO_PSAP_EQ_HW)
    if (psap_eq_switching_timer == NULL) {
        psap_eq_switching_timer = hwtimer_alloc(psap_eq_switching_timer_handler, NULL);
        ASSERT(psap_eq_switching_timer, "Failed to alloc psap_eq_switching_timer");
    }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) || defined(ANC_TT_CHECK)
    if (anc_howling_check_dev_timer_l == NULL) {
        anc_howling_check_dev_timer_l = hwtimer_alloc(anc_left_howling_check_timer_handler, NULL);
        ASSERT(anc_howling_check_dev_timer_l, "Failed to alloc usbdev_timer");
    }
#if defined(ANC_2CH_CHECK)
    if (anc_tws_2ch_howling_check_dev_timer_l == NULL) {
        anc_tws_2ch_howling_check_dev_timer_l = hwtimer_alloc(anc_tws_2ch_howling_check_timer_handler, NULL);
        ASSERT(anc_tws_2ch_howling_check_dev_timer_l, "Failed to alloc tws_2ch_timer");
    }
#endif
#endif
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) || defined(ANC_TT_CHECK)
    if( anc_howling_check_dev_timer_r == NULL) {
        anc_howling_check_dev_timer_r = hwtimer_alloc(anc_right_howling_check_timer_handler, NULL);
        ASSERT(anc_howling_check_dev_timer_r, "Failed to alloc usbdev_timer");
    }
#endif
#endif

    uint16_t clock_double = 1;
#ifdef AUDIO_ANC_768K_MODE
    clock_double = 2;
#endif

    // todo anc open logic
    if ((ff_open_flag == 0)
            && (ff1_open_flag == 0)
            && (ff2_open_flag == 0)
            && (ff3_open_flag == 0)
            && (fb_open_flag == 0)
            && (fb1_open_flag == 0)
#if defined(AUDIO_ANC_TT_HW)
            && (tt_open_flag == 0)
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
            && (mc_open_flag == 0)
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
            && (mc1_open_flag == 0)
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
            && (spkcalib_open_flag == 0)
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
            && (psap_dehowling_open_flag == 0)
#endif
#if defined(AUDIO_PSAP_EQ_HW)
            && (psap_eq_open_flag == 0)
#endif
      ) {
        if ((IIR_FF_COUNTER > 6)
            || (IIR_FF1_COUNTER > 6)
            || (IIR_FF2_COUNTER > 6)
            || (IIR_FF3_COUNTER > 6)
            || (IIR_TT_COUNTER > 6)
            || (IIR_FB_COUNTER > 6)
            || (IIR_FB1_COUNTER > 6)
            || (IIR_MC_COUNTER > 6)
            || (IIR_MC1_COUNTER > 6)
#if defined(AUDIO_ANC_SPKCALIB_HW)
            || (IIR_SPKCALIB_COUNTER > 6)
#endif
#if defined(AUDIO_PSAP_DEHOWLING_HW)
            || (IIR_PSAP_DEHOWLING_COUNTER > 6)
#endif
#if defined(AUDIO_PSAP_EQ_HW)
            || (IIR_PSAP_EQ_COUNTER > 6)
#endif
        ) {
            if (hal_cmu_get_audio_resample_status()) {
                hal_codec_iir_enable(48000000 * clock_double);
            } else {
                hal_codec_iir_enable(24576000 * 2 * clock_double);
            }
        } else {
            if (hal_cmu_get_audio_resample_status()) {
                hal_codec_iir_enable(24000000);
            } else {
                hal_codec_iir_enable(24576000);
            }
        }

        anc_low_latency_mode();

        anc_ctrl_reg_init();

#if defined(AUDIO_ANC_TT_CH1_AS_TWS)
        anc_tt_ch1_as_tws = 1;
#else
        anc_tt_ch1_as_tws = 0;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_mixed_limiter_open_flag) {
            anc_mixed_limiter_enable(AUD_CHANNEL_MAP_CH0, ANC_LIMITER_ONLY_ANC);
        }
        iir0_coef_using = 0;
        iir8_coef_using = 0;
        iir9_coef_using = 0;
        iir10_coef_using = 0;
#ifdef AUDIO_ANC_TT_HW
        iir1_coef_using = 0;
#endif
        iir4_coef_using = 0;
        iir11_coef_using = 0;
        iir5_coef_using = 0;
        iir16_coef_using = 0;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_mixed_limiter_open_flag) {
            anc_mixed_limiter_enable(AUD_CHANNEL_MAP_CH1, ANC_LIMITER_ONLY_ANC);
        }
        iir2_coef_using = 0;
        iir12_coef_using = 0;
        iir13_coef_using = 0;
        iir14_coef_using = 0;
        iir6_coef_using = 0;
        iir15_coef_using = 0;
        iir7_coef_using = 0;
        iir17_coef_using = 0;
#endif
    }

#if defined(ANC_FF_CHECK)
    if (anc_type == ANC_FEEDFORWARD) {
        anc_ff_fb_tt_check_init();
    }
#elif defined(ANC_TT_CHECK)
    if (anc_type == ANC_TALKTHRU) {
        anc_ff_fb_tt_check_init();
    }
#elif defined(ANC_FB_CHECK)
    if (anc_type == ANC_FEEDBACK) {
        anc_ff_fb_tt_check_init();
    }
#endif

    if (anc_type == ANC_FEEDFORWARD) {
        ff_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_ff_gain_l = (1 << GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_ff_gain_r = (1 << GAIN_Q);
        }
#endif
    }

    if (anc_type == ANC_FEEDFORWARD1) {
        ff1_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_ff1_gain_l = (1 << GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_ff1_gain_r = (1 << GAIN_Q);
        }
#endif
    }

    if (anc_type == ANC_FEEDFORWARD2) {
        ff2_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_ff2_gain_l = (1 << GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_ff2_gain_r = (1 << GAIN_Q);
        }
#endif
    }

    if (anc_type == ANC_FEEDFORWARD3) {
        ff3_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_ff3_gain_l = (1 << GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_ff3_gain_r = (1 << GAIN_Q);
        }
#endif
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_type == ANC_TALKTHRU) {
        tt_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_tt_gain_l = (1 << GAIN_Q);
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            max_tt_gain_r = (1 << GAIN_Q);
        }
#endif
    }
#endif

    if (anc_type == ANC_FEEDBACK) {
        fb_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_fb_gain_l = (1 << GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_fb_gain_r = (1 << GAIN_Q);
        }
#endif
    }

    if (anc_type == ANC_FEEDBACK1) {
        fb1_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_fb1_gain_l = (1 << GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_fb1_gain_r = (1 << GAIN_Q);
        }
#endif
    }

#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type == ANC_MUSICCANCLE) {
        mc_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_mc_gain_l = (1<<GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_mc_gain_r = (1<<GAIN_Q);
        }
#endif
    }
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_type == ANC_MUSICCANCLE1) {
        mc1_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_mc1_gain_l = (1<<GAIN_Q);
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_mc1_gain_r = (1<<GAIN_Q);
        }
#endif
    }
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
    if (anc_type == ANC_DEHOWLING) {
        psap_dehowling_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_psap_dehowling_gain_l = (1<<GAIN_Q);
        }
#endif
    }
#endif

#if defined(AUDIO_ANC_SPKCALIB_HW)
    if (anc_type == ANC_SPKCALIB) {
        spkcalib_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_spkcalib_gain_l = (1 << GAIN_Q);
        }
#endif    }
#endif

#if defined(AUDIO_PSAP_EQ_HW)
        if (anc_type == PSAP_EQ) {
            psap_eq_open_flag = 1;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
            if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
                max_psap_eq_gain_l = (1<<GAIN_Q);
            }
#endif
        }
#endif

    anc_ctrl_reg_open(anc_type);

    return err;
}

#if defined(AUDIO_ANC_FIR_HW)
void anc_fir_ctrl_reg_close(void)
{
    TRACE(1, "%s ...", __func__);

    codec->REG_868 = SET_BITFIELD(codec->REG_868, CODEC_SOFT_RSTN_FIR, 0x0);
    hal_codec_fir_disable();
    codec->REG_868 = SET_BITFIELD(codec->REG_868, CODEC_EN_CLK_FIR, 0x0);

    ff_l_fir_open_flag = 0;
    ff1_l_fir_open_flag = 0;
    ff_r_fir_open_flag = 0;
    tt_l_fir_open_flag = 0;
    tt_r_fir_open_flag = 0;
}
#endif

void anc_close(enum ANC_TYPE_T anc_type)
{
    if (anc_type == ANC_FEEDFORWARD) {
        TRACE(1,"%s: ANC_FEEDFORWARD",__func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_ff_gain_l = 0;
            ff_ramp_gain_l = 0;
#if defined(ANC_FF_CHECK)
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH0;
            codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH0;
            codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH0_MSK;
            ff_howling_gain_l = 0;
#if defined(ANC_2CH_CHECK)
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;
            codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
            codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
#endif
#endif
            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR0);
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_ff_gain_r = 0;
            ff_ramp_gain_r = 0;
#if defined(ANC_FF_CHECK)
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;
            codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
            codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
            ff_howling_gain_r = 0;
#endif
            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR2);
            }
        }
#endif
        ff_open_flag = 0;
#if defined(ANC_FF_CHECK)
        fb_check_open_flag = 0;
#endif
    }

    if (anc_type == ANC_FEEDFORWARD1) {
        TRACE(1,"%s: ANC_FEEDFORWARD1",__func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_ff1_gain_l = 0;
            ff1_ramp_gain_l = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR0);
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_ff1_gain_r = 0;
            ff1_ramp_gain_r = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR2);
            }
        }
#endif
        ff1_open_flag = 0;

    }

    if (anc_type == ANC_FEEDFORWARD2) {
        TRACE(1,"%s: ANC_FEEDFORWARD2",__func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_ff2_gain_l = 0;
            ff2_ramp_gain_l = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR0);
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_ff2_gain_r = 0;
            ff2_ramp_gain_r = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR2);
            }
        }
#endif
        ff2_open_flag = 0;
    }

    if (anc_type == ANC_FEEDFORWARD3) {
        TRACE(1,"%s: ANC_FEEDFORWARD3",__func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_ff3_gain_l = 0;
            ff3_ramp_gain_l = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR0);
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_ff3_gain_r = 0;
            ff3_ramp_gain_r = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR2);
            }
        }
#endif
        ff3_open_flag = 0;
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_type == ANC_TALKTHRU) {
        TRACE(1,"%s: ANC_TALKTHRU",__func__);

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_tt_gain_l = 0;
            tt_ramp_gain_l = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR1);
            }
#if defined(ANC_TT_CHECK)
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH0;
            codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH0;
            codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH0_MSK;
#if defined(ANC_2CH_CHECK)
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;
            codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
            codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
#endif
            tt_howling_gain_l = 0;
#endif
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            max_tt_gain_r = 0;
            tt_ramp_gain_r = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR3);
            }
#if defined(ANC_TT_CHECK)
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;
            codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
            codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
            tt_howling_gain_r = 0;
#endif
        }
#endif
        tt_open_flag = 0;
#if defined(ANC_TT_CHECK)
        fb_check_open_flag = 0;
#endif

    }
#endif

    if (anc_type == ANC_FEEDBACK) {
        TRACE(1,"%s: ANC_FEEDBACK",__func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_fb_gain_l = 0;
            fb_ramp_gain_l = 0;

#if defined(ANC_FB_CHECK)
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH0;
            codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH0;
            codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH0_MSK;
#if defined(ANC_2CH_CHECK)
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;
            codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
            codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
#endif
            fb_howling_gain_l = 0;
#endif
            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR4);
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_fb_gain_r = 0;
            fb_ramp_gain_r = 0;

#if defined(ANC_FB_CHECK)
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;
            codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
            codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
            fb_howling_gain_r = 0;
#endif
            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR6);
            }
        }
#endif
#if defined(ANC_FB_CHECK)
        fb_check_open_flag = 0;
#endif
        fb_open_flag = 0;
    }

    if (anc_type == ANC_FEEDBACK1) {
        TRACE(1,"%s: ANC_FEEDBACK1",__func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_fb1_gain_l = 0;
            fb1_ramp_gain_l = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR4);
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_fb1_gain_r = 0;
            fb1_ramp_gain_r = 0;

            if (anc_hw_notch_open_flag == true) {
                anc_hw_notch_disable(ANC_HW_NOTCH_IIR6);
            }
        }
#endif
        fb1_open_flag = 0;
    }

#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type == ANC_MUSICCANCLE) {
        TRACE(1,"%s: ANC_MUSICCANCLE",__func__);

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_mc_gain_l = 0;
            mc_ramp_gain_l = 0;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_mc_gain_r = 0;
            mc_ramp_gain_r = 0;
        }
#endif
        mc_open_flag = 0;
    }
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_type == ANC_MUSICCANCLE1) {
        TRACE(1,"%s: ANC_MUSICCANCLE1",__func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_mc1_gain_l = 0;
            mc1_ramp_gain_l = 0;
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            max_mc1_gain_r = 0;
            mc1_ramp_gain_r = 0;
        }
#endif
        mc1_open_flag = 0;
    }
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
    if (anc_type == ANC_DEHOWLING) {
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            psap_dehowling_ramp_gain_l = 0;
            max_psap_dehowling_gain_l = 0;
        }
        psap_dehowling_open_flag = 0;
    }
#endif
#if defined(AUDIO_ANC_SPKCALIB_HW)
    if (anc_type == ANC_SPKCALIB) {
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            max_spkcalib_gain_l = 0;
            spkcalib_ramp_gain_l = 0;
        }
        spkcalib_open_flag=0;
    }
#endif

    anc_ctrl_reg_close(anc_type);

    // todo anc switch logic
    if ((ff_open_flag == 0)
            && (ff1_open_flag==0)
            && (ff2_open_flag==0)
            && (ff3_open_flag==0)
            && (fb_open_flag==0)
            && (fb1_open_flag==0)
#if defined(AUDIO_ANC_TT_HW)
            && (tt_open_flag==0)
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
            && (mc_open_flag==0)
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
            && (mc1_open_flag==0)
#endif
      ) {
        hwtimer_stop(anc_ff_set_gain_timer);
        hwtimer_stop(anc_ff1_set_gain_timer);
        hwtimer_stop(anc_ff2_set_gain_timer);
        hwtimer_stop(anc_ff3_set_gain_timer);
        hwtimer_stop(anc_fb_set_gain_timer);
        hwtimer_stop(anc_fb1_set_gain_timer);

        hwtimer_stop(anc_ff_switching_timer);
        hwtimer_stop(anc_ff1_switching_timer);
        hwtimer_stop(anc_ff2_switching_timer);
        hwtimer_stop(anc_ff3_switching_timer);
        hwtimer_stop(anc_fb_switching_timer);
        hwtimer_stop(anc_fb1_switching_timer);

#if defined(AUDIO_ANC_FIR_HW)||defined(AUDIO_PSAP_DEHOWLING_HW)
        if (anc_fir_open_flag) {
            anc_fir_ctrl_reg_close();
            anc_fir_open_flag = 0;
        }
#endif

#if defined(AUDIO_PSAP_DEHOWLING_HW)
        dehowling_fir_delay = 0;
#endif
        hal_codec_iir_disable();
        codec->REG_06C = SET_BITFIELD(codec->REG_06C, CODEC_EN_CLK_IIR_ANC, 0x0);
    }

    return;
}

int anc_enable( void)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        codec->REG_0D0 |= CODEC_CODEC_ANC_ENABLE_CH0;

#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) || defined(ANC_TT_CHECK)
        codec->REG_130 |= CODEC_CODEC_FB_CHECK_ENABLE_CH0;
#if defined(ANC_2CH_CHECK)
            codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;
#endif
#endif
#if defined(AUDIO_ANC_TT_HW)
        codec->REG_22C |= CODEC_CODEC_TT_ENABLE_CH0;
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
        codec->REG_22C |= CODEC_CODEC_MM_ENABLE_CH0;
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        codec->REG_908 |= CODEC_CODEC_MM1_ENABLE_CH0;
#endif
    }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
        codec->REG_0D0 |= CODEC_CODEC_ANC_ENABLE_CH1;

#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) || defined(ANC_TT_CHECK)
        codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;
#endif
#if defined(AUDIO_ANC_TT_HW)
        codec->REG_22C |= CODEC_CODEC_TT_ENABLE_CH1;
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
        codec->REG_22C |= CODEC_CODEC_MM_ENABLE_CH1;
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
        codec->REG_908 |= CODEC_CODEC_MM1_ENABLE_CH1;
#endif
    }
#endif

    return ANC_NO_ERR;
}

int anc_disable(void)
{
    TRACE(1,"%s", __func__);

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if(anc_output_ch_map&AUD_CHANNEL_MAP_CH0) {
#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) || defined(ANC_TT_CHECK)
        codec->REG_0D0 &= ~CODEC_CODEC_ANC_ENABLE_CH0;
        hwtimer_stop(anc_howling_check_dev_timer_l);
#if defined(ANC_2CH_CHECK)
        hwtimer_stop(anc_tws_2ch_howling_check_dev_timer_l);
#endif
#if defined(ANC_TT_CHECK)
        codec->REG_33C &= ~CODEC_CODEC_PDU_MIX_EN_CH0;
#endif
#endif
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) || defined(ANC_TT_CHECK)
        codec->REG_0D0 &= ~CODEC_CODEC_ANC_ENABLE_CH1;
        hwtimer_stop(anc_howling_check_dev_timer_r);
#if defined(ANC_TT_CHECK)
        codec->REG_33C &= ~CODEC_CODEC_PDU_MIX_EN_CH1;
#endif
#endif
    }
#endif

    return ANC_NO_ERR;
}


int anc_set_ff_and_tt_gain(int32_t gain_ff_l, int32_t gain_ff_r,int32_t gain_tt_l, int32_t gain_tt_r)
{
    ANC_ERROR err=ANC_NO_ERR;

    //if(gain_ch_l==511||gain_ch_l==0||gain_ch_l==250)
    {
        TRACE(1,"gain_ff_l:%d,gain_tt_l:%d", gain_ff_l, gain_tt_l);
    }

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        ff_ramp_gain_l = gain_ff_l;
        if (iir0_coef_using == 0) {
            iir0_gaina_cfg_gain();
        } else {
            iir0_gainb_cfg_gain();
        }
#if defined(AUDIO_ANC_TT_HW)
        tt_ramp_gain_l = gain_tt_l;
        if (iir1_coef_using == 0) {
            iir1_gaina_cfg_gain();
        } else {
            iir1_gainb_cfg_gain();
        }
#endif
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        ff_ramp_gain_r = gain_ff_r;
        if (iir2_coef_using == 0) {
            iir2_gaina_cfg_gain();
        } else {
            iir2_gainb_cfg_gain();
        }
    }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#if defined(AUDIO_ANC_TT_HW)
        tt_ramp_gain_r = gain_tt_r;
        if (iir3_coef_using == 0) {
            iir3_gaina_cfg_gain();
        } else {
            iir3_gainb_cfg_gain();
        }
#endif
    }
#endif

    return err;
}

static float g_ff_adaptive_gain = 1;
int anc_set_gain2_float(float gain)
{
    if(gain > 1) {
        TRACE(2,"[%s] warning input value = %d/100 > 1",__func__,(int)(gain*100));
        g_ff_adaptive_gain = 1;

    } else if(gain < 0) {
        TRACE(2,"[%s] warning input value = %d/100 < 1",__func__,(int)(gain*100));
        g_ff_adaptive_gain = 0;
    } else {
        g_ff_adaptive_gain = gain;
    }
    return 0;
}

float anc_get_gain2_float(void)
{
    return g_ff_adaptive_gain;
}

int anc_set_ch_gain(int32_t gain_ch_l, int32_t gain_ch_r, enum ANC_TYPE_T anc_type, uint32_t ch_map)
{
    ANC_ERROR err = ANC_NO_ERR;

    if ((gain_ch_l == 511) || (gain_ch_l == 0) || (gain_ch_l == 250)) {
        TRACE(1,"[%s] anc_type:%d, gain_ch_l:%d,gain_ch_r:%d, ch_map:%d", __func__, anc_type, gain_ch_l, gain_ch_r, ch_map);
    }

    if (((anc_type==ANC_FEEDFORWARD) && (ff_open_flag==0)) || ((anc_type==ANC_FEEDBACK) && (fb_open_flag==0))
     || ((anc_type==ANC_FEEDFORWARD1) && (ff1_open_flag==0)) || ((anc_type==ANC_FEEDFORWARD2) && (ff2_open_flag==0))
     || ((anc_type==ANC_FEEDFORWARD3) && (ff3_open_flag==0)) || ((anc_type==ANC_FEEDBACK1) && (fb1_open_flag==0))
     || ((anc_type==ANC_TALKTHRU) && (tt_open_flag==0)) || ((anc_type==ANC_MUSICCANCLE) && (mc_open_flag==0))
     || ((anc_type==ANC_MUSICCANCLE1) && (mc1_open_flag==0))) {
        TRACE(1,"%s: anc_type=%d not opened", __func__, anc_type);
        return ANC_OTHER_ERR;
    }

    if (anc_type & ANC_FEEDFORWARD) {
        //Set the FF gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            ff_ramp_gain_l = gain_ch_l;
            if (iir0_coef_using == 0) {
                iir0_gaina_cfg_gain();
            } else {
                iir0_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            ff_ramp_gain_r = gain_ch_r;
            if (iir2_coef_using == 0) {
                iir2_gaina_cfg_gain();
            } else {
                iir2_gainb_cfg_gain();
            }
        }
#endif
    }

    if (anc_type & ANC_FEEDFORWARD1) {
        //Set the FF1 gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            ff1_ramp_gain_l = gain_ch_l;
            if (iir8_coef_using == 0) {
                iir8_gaina_cfg_gain();
            } else {
                iir8_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            ff1_ramp_gain_r = gain_ch_r;
            if (iir12_coef_using == 0) {
                iir12_gaina_cfg_gain();
            } else {
                iir12_gainb_cfg_gain();
            }
        }
#endif
    }

    if (anc_type & ANC_FEEDFORWARD2) {
        //Set the FF2 gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            ff2_ramp_gain_l = gain_ch_l;
            if (iir9_coef_using == 0) {
                iir9_gaina_cfg_gain();
            } else {
                iir9_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            ff2_ramp_gain_r = gain_ch_r;
            if (iir13_coef_using == 0) {
                iir13_gaina_cfg_gain();
            } else {
                iir13_gainb_cfg_gain();
            }
        }
#endif
    }

    if (anc_type & ANC_FEEDFORWARD3) {
        //Set the FF3 gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            ff3_ramp_gain_l = gain_ch_l;
            if (iir10_coef_using == 0) {
                iir10_gaina_cfg_gain();
            } else {
                iir10_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            ff3_ramp_gain_r = gain_ch_r;
            if (iir14_coef_using == 0) {
                iir14_gaina_cfg_gain();
            } else {
                iir14_gainb_cfg_gain();
            }
        }
#endif
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU) {
        //Set the TT gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            tt_ramp_gain_l = gain_ch_l;
            if (iir1_coef_using == 0) {
                iir1_gaina_cfg_gain();
            } else {
                iir1_gainb_cfg_gain();
            }
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws == 1) || (ch_map & AUD_CHANNEL_MAP_CH1)) {
            tt_ramp_gain_r = gain_ch_r;
            if (iir3_coef_using == 0) {
                iir3_gaina_cfg_gain();
            } else {
                iir3_gainb_cfg_gain();
            }
        }
#endif
    }
#endif

    if (anc_type & ANC_FEEDBACK) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        //Set the FB gain;
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            fb_ramp_gain_l = gain_ch_l;
            if (iir4_coef_using == 0) {
                iir4_gaina_cfg_gain();
            } else {
                iir4_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            fb_ramp_gain_r = gain_ch_r;
            if (iir6_coef_using == 0) {
                iir6_gaina_cfg_gain();
            } else {
                iir6_gainb_cfg_gain();
            }
        }
#endif
    }

    if (anc_type & ANC_FEEDBACK1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        //Set the FB1 gain;
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            fb1_ramp_gain_l = gain_ch_l;
            if (iir11_coef_using == 0) {
                iir11_gaina_cfg_gain();
            } else {
                iir11_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            fb1_ramp_gain_r = gain_ch_r;
            if (iir15_coef_using == 0) {
                iir15_gaina_cfg_gain();
            } else {
                iir15_gainb_cfg_gain();
            }
        }
#endif
    }

#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type & ANC_MUSICCANCLE) {
        //Set the MC gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            mc_ramp_gain_l = gain_ch_l;
            if (iir5_coef_using == 0) {
                iir5_gaina_cfg_gain();
            } else {
                iir5_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            mc_ramp_gain_r = gain_ch_r;
            if (iir7_coef_using == 0) {
                iir7_gaina_cfg_gain();
            } else {
                iir7_gainb_cfg_gain();
            }
        }
#endif
    }
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_type & ANC_MUSICCANCLE1) {
        //Set the MC1 gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (ch_map & AUD_CHANNEL_MAP_CH0) {
            mc1_ramp_gain_l = gain_ch_l;
            if (iir16_coef_using == 0) {
                iir16_gaina_cfg_gain();
            } else {
                iir16_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (ch_map & AUD_CHANNEL_MAP_CH1) {
            mc1_ramp_gain_r = gain_ch_r;
            if (iir17_coef_using == 0) {
                iir17_gaina_cfg_gain();
            } else {
                iir17_gainb_cfg_gain();
            }
        }
#endif
    }
#endif

    return err;
}

int anc_set_gain(int32_t gain_ch_l, int32_t gain_ch_r,enum ANC_TYPE_T anc_type)
{
    return anc_set_ch_gain(gain_ch_l, gain_ch_r, anc_type, anc_output_ch_map);

    // TODO: remove below code !!
    ANC_ERROR err = ANC_NO_ERR;

    if ((gain_ch_l == 511) || (gain_ch_l == 0) || (gain_ch_l == 250)) {
        TRACE(1,"anc_set_gain anc_type:0x%x, gain_ch_l:%d,gain_ch_r:%d", anc_type, gain_ch_l, gain_ch_r);
    }

    if (((anc_type==ANC_FEEDFORWARD) && (ff_open_flag==0)) || ((anc_type==ANC_FEEDBACK) && (fb_open_flag==0))
     || ((anc_type==ANC_FEEDFORWARD1) && (ff1_open_flag==0)) || ((anc_type==ANC_FEEDFORWARD2) && (ff2_open_flag==0))
     || ((anc_type==ANC_FEEDFORWARD3) && (ff3_open_flag==0)) || ((anc_type==ANC_FEEDBACK1) && (fb1_open_flag==0))
     || ((anc_type==ANC_TALKTHRU) && (tt_open_flag==0)) || ((anc_type==ANC_MUSICCANCLE) && (mc_open_flag==0))
     || ((anc_type==ANC_MUSICCANCLE1) && (mc1_open_flag==0))) {
        TRACE(1,"%s: anc_type=0x%x not opened", __func__, anc_type);
        return ANC_OTHER_ERR;
    }

    //TRACE(1,"iir0_iira_stop_status_sync:%d,iir0_iirb_stop_status_sync:%d",anc_iir0_control->codec_iir0_iira_stop_status_sync,anc_iir0_control->codec_iir0_iirb_stop_status_sync);
    //TRACE(1,"%s: iir0_coef_using:%d,iir1_coef_using:%d,iir2_coef_using:%d,iir3_coef_using:%d", __func__,iir0_coef_using,iir1_coef_using,iir2_coef_using,iir3_coef_using);

    if (anc_type & ANC_FEEDFORWARD) {
        gain_ch_l = (uint32_t)(gain_ch_l * g_ff_adaptive_gain);
        gain_ch_r = (uint32_t)(gain_ch_r * g_ff_adaptive_gain);
        // TRACE(0,"!!!!!!! type =% d internal gain = %d coef = %d",anc_type,gain_ch_l,(int)(100*g_ff_adaptive_gain));
    }

    if (anc_type & ANC_FEEDFORWARD) {
        //Set the FF gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            ff_ramp_gain_l = gain_ch_l;
            if (iir0_coef_using == 0) {
                iir0_gaina_cfg_gain();
            } else {
                iir0_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            ff_ramp_gain_r = gain_ch_r;
            if (iir2_coef_using == 0) {
                iir2_gaina_cfg_gain();
            } else {
                iir2_gainb_cfg_gain();
            }
        }
#endif
    }

    if (anc_type & ANC_FEEDFORWARD1) {
        //Set the FF1 gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            ff1_ramp_gain_l = gain_ch_l;
            if (iir8_coef_using == 0) {
                iir8_gaina_cfg_gain();
            } else {
                iir8_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            ff1_ramp_gain_r = gain_ch_r;
            if (iir12_coef_using == 0) {
                iir12_gaina_cfg_gain();
            } else {
                iir12_gainb_cfg_gain();
            }
        }
#endif
    }

    if (anc_type & ANC_FEEDFORWARD2) {
        //Set the FF2 gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            ff2_ramp_gain_l = gain_ch_l;
            if (iir9_coef_using == 0) {
                iir9_gaina_cfg_gain();
            } else {
                iir9_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            ff2_ramp_gain_r = gain_ch_r;
            if (iir13_coef_using == 0) {
                iir13_gaina_cfg_gain();
            } else {
                iir13_gainb_cfg_gain();
            }
        }
#endif
    }

    if (anc_type & ANC_FEEDFORWARD3) {
        //Set the FF3 gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            ff3_ramp_gain_l = gain_ch_l;
            if (iir10_coef_using == 0) {
                iir10_gaina_cfg_gain();
            } else {
                iir10_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            ff3_ramp_gain_r = gain_ch_r;
            if (iir14_coef_using == 0) {
                iir14_gaina_cfg_gain();
            } else {
                iir14_gainb_cfg_gain();
            }
        }
#endif
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU) {
        //Set the TT gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            tt_ramp_gain_l = gain_ch_l;
            if (iir1_coef_using == 0) {
                iir1_gaina_cfg_gain();
            } else {
                iir1_gainb_cfg_gain();
            }
        }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            tt_ramp_gain_r = gain_ch_r;
            if (iir3_coef_using == 0) {
                iir3_gaina_cfg_gain();
            } else {
                iir3_gainb_cfg_gain();
            }
        }
#endif
    }
#endif

    if (anc_type & ANC_FEEDBACK) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        //Set the FB gain;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            fb_ramp_gain_l = gain_ch_l;
            if (iir4_coef_using == 0) {
                iir4_gaina_cfg_gain();
            } else {
                iir4_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            fb_ramp_gain_r = gain_ch_r;
            if (iir6_coef_using == 0) {
                iir6_gaina_cfg_gain();
            } else {
                iir6_gainb_cfg_gain();
            }
        }
#endif
    }

    if (anc_type & ANC_FEEDBACK1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        //Set the FB1 gain;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            fb1_ramp_gain_l = gain_ch_l;
            if (iir11_coef_using == 0) {
                iir11_gaina_cfg_gain();
            } else {
                iir11_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            fb1_ramp_gain_r = gain_ch_r;
            if (iir15_coef_using == 0) {
                iir15_gaina_cfg_gain();
            } else {
                iir15_gainb_cfg_gain();
            }
        }
#endif
    }

#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type & ANC_MUSICCANCLE) {
        //Set the MC gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            mc_ramp_gain_l = gain_ch_l;
            if (iir5_coef_using == 0) {
                iir5_gaina_cfg_gain();
            } else {
                iir5_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            mc_ramp_gain_r = gain_ch_r;
            if (iir7_coef_using == 0) {
                iir7_gaina_cfg_gain();
            } else {
                iir7_gainb_cfg_gain();
            }
        }
#endif
    }
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_type & ANC_MUSICCANCLE1) {
        //Set the MC1 gain;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            mc1_ramp_gain_l = gain_ch_l;
            if (iir16_coef_using == 0) {
                iir16_gaina_cfg_gain();
            } else {
                iir16_gainb_cfg_gain();
            }
        }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            mc1_ramp_gain_r = gain_ch_r;
            if (iir17_coef_using == 0) {
                iir17_gaina_cfg_gain();
            } else {
                iir17_gainb_cfg_gain();
            }
        }
#endif
    }
#endif

    return err;
}

int anc_set_gain_f32(float gain_l, float gain_r, enum ANC_TYPE_T type)
{
    return anc_set_gain((int32_t)(gain_l * 512), (int32_t)(gain_r * 512), type);
}

int anc_set_ch_gain_f32(float gain_l, float gain_r, enum ANC_TYPE_T type, uint32_t ch_map)
{
    return anc_set_ch_gain((int32_t)(gain_l * 512), (int32_t)(gain_r * 512), type, ch_map);
}

int anc_get_gain(int32_t *gain_ch_l, int32_t *gain_ch_r,enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;
    *gain_ch_l = 0;
    *gain_ch_r = 0;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (anc_type & ANC_FEEDFORWARD) {
            //Get the FF gain;
            *gain_ch_l = ff_ramp_gain_l;
        }
        if (anc_type & ANC_FEEDFORWARD1) {
            //Get the FF1 gain;
            *gain_ch_l = ff1_ramp_gain_l;
        }
        if (anc_type & ANC_FEEDFORWARD2) {
            //Get the FF2 gain;
            *gain_ch_l = ff2_ramp_gain_l;
        }
        if (anc_type & ANC_FEEDFORWARD3) {
            //Get the FF3 gain;
            *gain_ch_l = ff3_ramp_gain_l;
        }

        if (anc_type & ANC_FEEDBACK) {
            //Get the FB gain;
            *gain_ch_l = fb_ramp_gain_l;
        }
        if (anc_type & ANC_FEEDBACK1) {
            //Get the FB1 gain;
            *gain_ch_l = fb1_ramp_gain_l;
        }
#if defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //Set the TT gain;
            *gain_ch_l = tt_ramp_gain_l;
        }
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //Set the MC gain;
            *gain_ch_l = mc_ramp_gain_l;
        }
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //Set the MC1 gain;
            *gain_ch_l = mc1_ramp_gain_l;
        }
#endif
    }
#endif
#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#if defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //Set the TT gain;
            *gain_ch_r = tt_ramp_gain_r;
        }
#endif
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (anc_type & ANC_FEEDFORWARD) {
            //Get the FF gain;
            *gain_ch_r = ff_ramp_gain_r;
        }
        if (anc_type & ANC_FEEDFORWARD1) {
            //Get the FF1 gain;
            *gain_ch_r = ff1_ramp_gain_r;
        }
        if (anc_type & ANC_FEEDFORWARD2) {
            //Get the FF2 gain;
            *gain_ch_r = ff2_ramp_gain_r;
        }
        if (anc_type & ANC_FEEDFORWARD3) {
            //Get the FF3 gain;
            *gain_ch_r = ff3_ramp_gain_r;
        }
        if (anc_type & ANC_FEEDBACK) {
            //Get the FB gain;
            *gain_ch_r = fb_ramp_gain_r;
        }
        if (anc_type & ANC_FEEDBACK1) {
            //Get the FB1 gain;
            *gain_ch_r = fb1_ramp_gain_r;
        }
#if defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //Set the MC gain;
            *gain_ch_r = mc_ramp_gain_r;
        }
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //Set the MC gain;
            *gain_ch_r = mc1_ramp_gain_r;
        }
#endif
    }
#endif
    //  TRACE(1,"anc_get_gain gain_ch_l:%d,gain_ch_r:%d",*gain_ch_l,*gain_ch_r);
    return err;
}

int anc_get_cfg_gain(int32_t *gain_ch_l, int32_t *gain_ch_r,enum ANC_TYPE_T anc_type)
{
    ANC_ERROR err = ANC_NO_ERR;
    *gain_ch_l = 512;
    *gain_ch_r = 512;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (anc_type & ANC_FEEDFORWARD) {
            //Get the max FF gain;
            *gain_ch_l = max_ff_gain_l;
        }
        if (anc_type & ANC_FEEDFORWARD1) {
            //Get the max FF1 gain;
            *gain_ch_l = max_ff1_gain_l;
        }
        if (anc_type & ANC_FEEDFORWARD2) {
            //Get the max FF2 gain;
            *gain_ch_l = max_ff2_gain_l;
        }
        if (anc_type & ANC_FEEDFORWARD3) {
            //Get the max FF3 gain;
            *gain_ch_l = max_ff3_gain_l;
        }
        if (anc_type & ANC_FEEDBACK) {
            //Get the max FB gain;
            *gain_ch_l = max_fb_gain_l;
        }
        if (anc_type & ANC_FEEDBACK1) {
            //Get the max FB1 gain;
            *gain_ch_l = max_fb1_gain_l;
        }
#if defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //Get the TT gain;
            *gain_ch_l = max_tt_gain_l;
        }
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //Get the MC gain;
            *gain_ch_l = max_mc_gain_l;
        }
#endif
#if defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //Get the MC1 gain;
            *gain_ch_l = max_mc1_gain_l;
        }
#endif
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#if defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //Get the TT gain;
            *gain_ch_r = max_tt_gain_r;
        }
#endif
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        if (anc_type & ANC_FEEDFORWARD) {
            //Get the max FF gain;
            *gain_ch_r = max_ff_gain_r;
        }
        if (anc_type & ANC_FEEDFORWARD1) {
            //Get the max FF1 gain;
            *gain_ch_r = max_ff1_gain_r;
        }
        if (anc_type & ANC_FEEDFORWARD2) {
            //Get the max FF2 gain;
            *gain_ch_r = max_ff2_gain_r;
        }
        if (anc_type & ANC_FEEDFORWARD3) {
            //Get the max FF3 gain;
            *gain_ch_r = max_ff3_gain_r;
        }
        if (anc_type & ANC_FEEDBACK) {
            //Get the max FB gain;
            *gain_ch_r = max_fb_gain_r;
        }
        if (anc_type & ANC_FEEDBACK1) {
            //Get the max FB1 gain;
            *gain_ch_r = max_fb1_gain_r;
        }
#if defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //Get the MC gain;
            *gain_ch_r = max_mc_gain_r;
        }
#endif
#if defined(AUDIO_ANC_FB_MC1_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //Get the MC1 gain;
            *gain_ch_r = max_mc1_gain_r;
        }
#endif
    }
#endif

    //TRACE(1,"anc_get_cfg_gain gain_ch_l:%d,gain_ch_r:%d",*gain_ch_l,*gain_ch_r);
    return err;
}

int32_t anc_get_ramping_gain(int32_t *gain_ch_l, int32_t *gain_ch_r, enum ANC_TYPE_T anc_type)
{
    *gain_ch_l = 0;
    *gain_ch_r = 0;

    if(anc_type == ANC_FEEDFORWARD) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(iir0_coef_using == 0) {
            *gain_ch_l = GET_BITFIELD(codec->REG_2A0, CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_l = GET_BITFIELD(codec->REG_2A4, CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FF L]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_2A0, CODEC_CODEC_IIR0_GAINA_EXT_OUT_SYNC),
                                                                GET_BITFIELD(codec->REG_2A4, CODEC_CODEC_IIR0_GAINB_EXT_OUT_SYNC));
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(iir2_coef_using == 0) {
            *gain_ch_r = GET_BITFIELD(codec->REG_2B0, CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_r = GET_BITFIELD(codec->REG_2B4, CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FF R]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_2B0, CODEC_CODEC_IIR2_GAINA_EXT_OUT_SYNC),
                                                                GET_BITFIELD(codec->REG_2B4, CODEC_CODEC_IIR2_GAINB_EXT_OUT_SYNC));
#endif
    }

    if(anc_type == ANC_FEEDFORWARD1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(iir8_coef_using == 0) {
            *gain_ch_l = GET_BITFIELD(codec->REG_99C, CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_l = GET_BITFIELD(codec->REG_9A0, CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FF1]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_99C, CODEC_CODEC_IIR8_GAINA_EXT_OUT_SYNC),
                                                               GET_BITFIELD(codec->REG_9A0, CODEC_CODEC_IIR8_GAINB_EXT_OUT_SYNC));
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(iir12_coef_using == 0) {
            *gain_ch_r = GET_BITFIELD(codec->REG_9BC, CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_r = GET_BITFIELD(codec->REG_9C0, CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FF1]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_9BC, CODEC_CODEC_IIR12_GAINA_EXT_OUT_SYNC),
                                                               GET_BITFIELD(codec->REG_9C0, CODEC_CODEC_IIR12_GAINB_EXT_OUT_SYNC));
#endif
    }

    if(anc_type == ANC_FEEDFORWARD2) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(iir9_coef_using == 0) {
            *gain_ch_l = GET_BITFIELD(codec->REG_9A4, CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_l = GET_BITFIELD(codec->REG_9A8, CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FF2]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_9A4, CODEC_CODEC_IIR9_GAINA_EXT_OUT_SYNC),
                                                               GET_BITFIELD(codec->REG_9A8, CODEC_CODEC_IIR9_GAINB_EXT_OUT_SYNC));
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(iir13_coef_using == 0) {
            *gain_ch_r = GET_BITFIELD(codec->REG_9C4, CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_r = GET_BITFIELD(codec->REG_9C8, CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FF2]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_9C4, CODEC_CODEC_IIR13_GAINA_EXT_OUT_SYNC),
                                                              GET_BITFIELD(codec->REG_9C8, CODEC_CODEC_IIR13_GAINB_EXT_OUT_SYNC));
#endif
    }

    if(anc_type == ANC_FEEDFORWARD3) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(iir10_coef_using == 0) {
            *gain_ch_l = GET_BITFIELD(codec->REG_9AC, CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_l = GET_BITFIELD(codec->REG_9B0, CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FF3]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_9AC, CODEC_CODEC_IIR10_GAINA_EXT_OUT_SYNC),
                                                               GET_BITFIELD(codec->REG_9B0, CODEC_CODEC_IIR10_GAINB_EXT_OUT_SYNC));
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(iir14_coef_using == 0) {
            *gain_ch_r = GET_BITFIELD(codec->REG_9CC, CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_r = GET_BITFIELD(codec->REG_9D0, CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FF3]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_9CC, CODEC_CODEC_IIR14_GAINA_EXT_OUT_SYNC),
                                                               GET_BITFIELD(codec->REG_9D0, CODEC_CODEC_IIR14_GAINB_EXT_OUT_SYNC));
#endif
    }

#if defined(AUDIO_ANC_TT_HW)
    if(anc_type == ANC_TALKTHRU) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(iir1_coef_using == 0) {
            *gain_ch_l = GET_BITFIELD(codec->REG_2A8,CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_l = GET_BITFIELD(codec->REG_2AC,CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_TT]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_2A8, CODEC_CODEC_IIR1_GAINA_EXT_OUT_SYNC),
                                                              GET_BITFIELD(codec->REG_2AC, CODEC_CODEC_IIR1_GAINB_EXT_OUT_SYNC));
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(iir3_coef_using == 0) {
            *gain_ch_r = GET_BITFIELD(codec->REG_2B8,CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_r = GET_BITFIELD(codec->REG_2BC,CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_TT]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_2B8, CODEC_CODEC_IIR3_GAINA_EXT_OUT_SYNC),
                                                              GET_BITFIELD(codec->REG_2BC, CODEC_CODEC_IIR3_GAINB_EXT_OUT_SYNC));
#endif
    }
#endif

    if(anc_type == ANC_FEEDBACK) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(iir4_coef_using == 0) {
            *gain_ch_l = GET_BITFIELD(codec->REG_2C0, CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_l = GET_BITFIELD(codec->REG_2C4, CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FB]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_2C0, CODEC_CODEC_IIR4_GAINA_EXT_OUT_SYNC),
                                                              GET_BITFIELD(codec->REG_2C4, CODEC_CODEC_IIR4_GAINB_EXT_OUT_SYNC));
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(iir6_coef_using == 0) {
            *gain_ch_r = GET_BITFIELD(codec->REG_2D0, CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_r = GET_BITFIELD(codec->REG_2D4, CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FB]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_2D0, CODEC_CODEC_IIR6_GAINA_EXT_OUT_SYNC),
                                                              GET_BITFIELD(codec->REG_2D4, CODEC_CODEC_IIR6_GAINB_EXT_OUT_SYNC));
#endif
    }

    if(anc_type == ANC_FEEDBACK1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(iir11_coef_using == 0) {
            *gain_ch_l = GET_BITFIELD(codec->REG_9B4, CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_l = GET_BITFIELD(codec->REG_9B8, CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FB1]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_9B4, CODEC_CODEC_IIR11_GAINA_EXT_OUT_SYNC),
                                                               GET_BITFIELD(codec->REG_9B8, CODEC_CODEC_IIR11_GAINB_EXT_OUT_SYNC));
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(iir15_coef_using == 0) {
            *gain_ch_r = GET_BITFIELD(codec->REG_9D4, CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_r = GET_BITFIELD(codec->REG_9D8, CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_FB1]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_9D4, CODEC_CODEC_IIR15_GAINA_EXT_OUT_SYNC),
                                                               GET_BITFIELD(codec->REG_9D8, CODEC_CODEC_IIR15_GAINB_EXT_OUT_SYNC));
#endif
    }

#if defined(AUDIO_ANC_FB_MC_HW)
    if(anc_type == ANC_MUSICCANCLE) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(iir5_coef_using == 0) {
            *gain_ch_l = GET_BITFIELD(codec->REG_2C8,CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_l = GET_BITFIELD(codec->REG_2CC,CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_MC]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_2C8, CODEC_CODEC_IIR5_GAINA_EXT_OUT_SYNC),
                                                              GET_BITFIELD(codec->REG_2CC, CODEC_CODEC_IIR5_GAINB_EXT_OUT_SYNC));
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(iir7_coef_using == 0) {
            *gain_ch_r = GET_BITFIELD(codec->REG_2D8,CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_r = GET_BITFIELD(codec->REG_2DC,CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_MC]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_2D8, CODEC_CODEC_IIR7_GAINA_EXT_OUT_SYNC),
                                                              GET_BITFIELD(codec->REG_2DC, CODEC_CODEC_IIR7_GAINB_EXT_OUT_SYNC));
#endif
    }
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    if(anc_type == ANC_MUSICCANCLE1) {
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        if(iir16_coef_using == 0) {
            *gain_ch_l = GET_BITFIELD(codec->REG_9DC,CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_l = GET_BITFIELD(codec->REG_9E0,CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_MC1]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_9DC, CODEC_CODEC_IIR16_GAINA_EXT_OUT_SYNC),
                                                               GET_BITFIELD(codec->REG_9E0, CODEC_CODEC_IIR16_GAINB_EXT_OUT_SYNC));
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        if(iir17_coef_using == 0) {
            *gain_ch_r = GET_BITFIELD(codec->REG_9E4,CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC);
        } else {
            *gain_ch_r = GET_BITFIELD(codec->REG_9E8,CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC);
        }
        TRACE(0, "[%s][ANC_MC1]:gaina=%d, gainb=%d", __func__, GET_BITFIELD(codec->REG_9E4, CODEC_CODEC_IIR17_GAINA_EXT_OUT_SYNC),
                                                               GET_BITFIELD(codec->REG_9E8, CODEC_CODEC_IIR17_GAINB_EXT_OUT_SYNC));
#endif
    }
#endif

    return 0;
}



void  anc_set_ch_map( int32_t ch_map )
{
    TRACE(1,"%s ch_map:%d", __func__, ch_map);

#if defined(AUDIO_PSAP_EQ_HW)
    anc_output_ch_map = AUD_CHANNEL_MAP_CH0;
#else
    anc_output_ch_map = ch_map;
#endif

    return;
}

void  anc_howling_check_enable(int32_t flag )
{
    uint32_t lock;

    TRACE(1,"%s flag:%d", __func__,flag);

    lock = int_lock();
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
#if defined(ANC_FF_CHECK) || defined(ANC_FB_CHECK) || defined(ANC_TT_CHECK)
        if (fb_check_open_flag == 1) {
            if (flag == 0) {
                codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH0;
                codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH0_MSK;
                codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH0;
#if defined(ANC_2CH_CHECK)
                codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;
                codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
                codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
#if defined(ANC_TT_CHECK)
                codec->REG_33C &= ~CODEC_CODEC_PDU_MIX_EN_CH1;
#endif
#endif
#if defined(ANC_TT_CHECK)
                codec->REG_33C &= ~CODEC_CODEC_PDU_MIX_EN_CH0;
#endif
            } else {
                codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH0;
                codec->REG_778 |= CODEC_FB_CHECK_ERROR_TRIG_CH0_MSK;
                codec->REG_130 |= CODEC_CODEC_FB_CHECK_ENABLE_CH0;
#if defined(ANC_2CH_CHECK)
                codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
                codec->REG_778 |= CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
                codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;
#if defined(ANC_TT_CHECK)
                codec->REG_33C |= CODEC_CODEC_PDU_MIX_EN_CH1;
#endif
#endif
#if defined(ANC_TT_CHECK)
                codec->REG_33C |= CODEC_CODEC_PDU_MIX_EN_CH0;
#endif
            }
        }
#endif
    }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
#if defined(ANC_FF_CHECK) || defined(ANC_FB_CHECK) || defined(ANC_TT_CHECK)
        if (fb_check_open_flag == 1) {
            if(flag == 0) {
                codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;
                codec->REG_778 &= ~CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
                codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
#if defined(ANC_TT_CHECK)
                codec->REG_33C &= ~CODEC_CODEC_PDU_MIX_EN_CH1;
#endif
            } else {
                codec->REG_774 = CODEC_FB_CHECK_ERROR_TRIG_CH1;
                codec->REG_778 |= CODEC_FB_CHECK_ERROR_TRIG_CH1_MSK;
                codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;
#if defined(ANC_TT_CHECK)
                codec->REG_33C |= CODEC_CODEC_PDU_MIX_EN_CH1;
#endif
            }
        }
#endif
    }
#endif
    int_unlock(lock);

    return;
}

void anc_howling_gain_reset(void)
{
    TRACE(1,"%s", __func__);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
#if defined(ANC_FF_CHECK)
        ff_howling_gain_l = HOWLING_GAIN_0dB;
        if (iir0_coef_using == 0) {
            iir0_gaina_cfg_gain();
        } else {
            iir0_gainb_cfg_gain();
        }
#elif defined(ANC_TT_CHECK)
        tt_howling_gain_l = HOWLING_GAIN_0dB;
        if (iir1_coef_using == 0) {
            iir1_gaina_cfg_gain();
        } else {
            iir1_gainb_cfg_gain();
        }
#elif defined(ANC_FB_CHECK)
        fb_howling_gain_l = HOWLING_GAIN_0dB;
        if (iir4_coef_using == 0) {
            iir4_gaina_cfg_gain();
        } else {
            iir4_gainb_cfg_gain();
        }
#endif
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#if defined(ANC_FF_CHECK)
        ff_howling_gain_r = HOWLING_GAIN_0dB;
        if (iir2_coef_using == 0) {
            iir2_gaina_cfg_gain();
        } else {
            iir2_gainb_cfg_gain();
        }
#elif defined(ANC_FB_CHECK)
        tt_howling_gain_r = HOWLING_GAIN_0dB;
        if (iir2_coef_using == 0) {
            iir3_gaina_cfg_gain();
        } else {
            iir3_gainb_cfg_gain();
        }
#elif defined(ANC_FB_CHECK)
        fb_howling_gain_r = HOWLING_GAIN_0dB;
        if (iir6_coef_using == 0) {
            iir6_gaina_cfg_gain();
        } else {
            iir6_gainb_cfg_gain();
        }
#endif
    }
#endif
}

int anc_howling_check_data_select(ANC_HOWLING_DATA_SEL sel)
{
    TRACE(0, "%s: %d", __func__, sel);
    g_howling_check_data = sel;

    return 0;
}


int anc_set_switching_delay(ANC_SWITCHING_DELAY  anc_switching_delay,enum ANC_TYPE_T anc_type)
{
    anc_iir_coefs  iir_coef_gain_ramp;
    int anc_switching_coef_delay;
    int anc_switching_gain_delay;


    TRACE(1,"%s:anc_switching_delay:%d,anc_type:%d", __func__,anc_switching_delay,anc_type);

    uint32_t lock;
    lock = int_lock();

   switch(anc_switching_delay) {
        case ANC_SWITCHING_DELAY_50ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay1;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG/8;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY1 + ANC_SET_GAIN_DELAY_LONG/8;
        break;

        case ANC_SWITCHING_DELAY_100ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay2;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG/4;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY2 + ANC_SET_GAIN_DELAY_LONG/4;
        break;

        case ANC_SWITCHING_DELAY_200ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay3;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG/4;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY3 + ANC_SET_GAIN_DELAY_LONG/4;
        break;

        case ANC_SWITCHING_DELAY_450ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay4;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY4 + ANC_SET_GAIN_DELAY_LONG;
        break;

        case ANC_SWITCHING_DELAY_650ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay5;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY5 + ANC_SET_GAIN_DELAY_LONG;
        break;

        case ANC_SWITCHING_DELAY_850ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay6;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY6 + ANC_SET_GAIN_DELAY_LONG;
        break;

        case ANC_SWITCHING_DELAY_1300ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay7;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY7 + ANC_SET_GAIN_DELAY_LONG;
        break;

        case ANC_SWITCHING_DELAY_1600ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay8;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY8 + ANC_SET_GAIN_DELAY_LONG;
        break;

        case ANC_SWITCHING_DELAY_1900ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay9;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY9 + ANC_SET_GAIN_DELAY_LONG;
        break;

        case ANC_SWITCHING_DELAY_2200ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay10;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY10 + ANC_SET_GAIN_DELAY_LONG;
        break;

        case ANC_SWITCHING_DELAY_2600ms:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay11;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY11 + ANC_SET_GAIN_DELAY_LONG;
        break;

        default:
        iir_coef_gain_ramp = iir_coef_gain_ramp_delay4;
        anc_switching_gain_delay = ANC_SET_GAIN_DELAY_LONG;
        anc_switching_coef_delay = ANC_SET_GAIN_TIME_DELAY4 + ANC_SET_GAIN_DELAY_LONG;
        break;
   }

    if (anc_type & ANC_FEEDFORWARD) {
        anc_switching_gain_delay_ff = anc_switching_gain_delay;
        anc_switching_coef_delay_ff = anc_switching_coef_delay;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        codec->REG_248 &= ~CODEC_CODEC_IIR0_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_gain_ff_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff_iir_coefs0_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff_iir_coefs0_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff_iir_coefs0_l[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_ff_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff_iir_coefs1_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff_iir_coefs1_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff_iir_coefs1_l[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_248 |= CODEC_CODEC_IIR0_ENABLE;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        codec->REG_250 &= ~CODEC_CODEC_IIR2_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_gain_ff_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff_iir_coefs0_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff_iir_coefs0_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff_iir_coefs0_r[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_ff_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff_iir_coefs1_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff_iir_coefs1_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff_iir_coefs1_r[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_250 |= CODEC_CODEC_IIR2_ENABLE;
#endif
    }

    if (anc_type & ANC_FEEDFORWARD1) {
        anc_switching_gain_delay_ff1 = anc_switching_gain_delay;
        anc_switching_coef_delay_ff1 = anc_switching_coef_delay;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        codec->REG_920 &= ~CODEC_CODEC_IIR8_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_gain_ff1_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff1_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff1_iir_coefs0_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff1_iir_coefs0_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff1_iir_coefs0_l[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_ff1_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff1_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff1_iir_coefs1_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff1_iir_coefs1_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff1_iir_coefs1_l[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_920 |= CODEC_CODEC_IIR8_ENABLE;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        codec->REG_930 &= ~CODEC_CODEC_IIR12_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_gain_ff1_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff1_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff1_iir_coefs0_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff1_iir_coefs0_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff1_iir_coefs0_r[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_ff1_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff1_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff1_iir_coefs1_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff1_iir_coefs1_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff1_iir_coefs1_r[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_930 |= CODEC_CODEC_IIR12_ENABLE;
#endif
    }

    if (anc_type & ANC_FEEDFORWARD2) {
        anc_switching_gain_delay_ff2 = anc_switching_gain_delay;
        anc_switching_coef_delay_ff2 = anc_switching_coef_delay;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        codec->REG_924 &= ~CODEC_CODEC_IIR9_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_gain_ff2_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff2_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff2_iir_coefs0_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff2_iir_coefs0_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff2_iir_coefs0_l[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_ff2_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff2_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff2_iir_coefs1_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff2_iir_coefs1_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff2_iir_coefs1_l[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_924 |= CODEC_CODEC_IIR9_ENABLE;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        codec->REG_934 &= ~CODEC_CODEC_IIR13_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_gain_ff2_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff2_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff2_iir_coefs0_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff2_iir_coefs0_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff2_iir_coefs0_r[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_ff2_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff2_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff2_iir_coefs1_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff2_iir_coefs1_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff2_iir_coefs1_r[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_934 |= CODEC_CODEC_IIR13_ENABLE;
#endif
    }

    if (anc_type & ANC_FEEDFORWARD3) {
        anc_switching_gain_delay_ff3 = anc_switching_gain_delay;
        anc_switching_coef_delay_ff3 = anc_switching_coef_delay;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        codec->REG_928 &= ~CODEC_CODEC_IIR10_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_gain_ff3_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff3_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff3_iir_coefs0_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff3_iir_coefs0_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff3_iir_coefs0_l[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_ff3_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff3_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff3_iir_coefs1_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff3_iir_coefs1_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff3_iir_coefs1_l[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_928 |= CODEC_CODEC_IIR10_ENABLE;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        codec->REG_938 &= ~CODEC_CODEC_IIR14_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_gain_ff3_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff3_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff3_iir_coefs0_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff3_iir_coefs0_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff3_iir_coefs0_r[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_ff3_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_ff3_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_ff3_iir_coefs1_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_ff3_iir_coefs1_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_ff3_iir_coefs1_r[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_938 |= CODEC_CODEC_IIR14_ENABLE;
#endif
    }

#if defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU ) {
        anc_switching_gain_delay_tt = anc_switching_gain_delay;
        anc_switching_coef_delay_tt = anc_switching_coef_delay;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        codec->REG_24C &= ~CODEC_CODEC_IIR1_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_gain_tt_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_tt_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_tt_iir_coefs0_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_tt_iir_coefs0_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_tt_iir_coefs0_l[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_tt_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_tt_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_tt_iir_coefs1_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_tt_iir_coefs1_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_tt_iir_coefs1_l[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_24C |= CODEC_CODEC_IIR1_ENABLE;
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
        codec->REG_254 &= ~CODEC_CODEC_IIR3_ENABLE;
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
            anc_gain_tt_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_tt_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_tt_iir_coefs0_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_tt_iir_coefs0_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_tt_iir_coefs0_r[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_tt_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_tt_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_tt_iir_coefs1_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_tt_iir_coefs1_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_tt_iir_coefs1_r[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_254 |= CODEC_CODEC_IIR3_ENABLE;
#endif
    }
#endif

    if (anc_type & ANC_FEEDBACK) {
        anc_switching_gain_delay_fb = anc_switching_gain_delay;
        anc_switching_coef_delay_fb = anc_switching_coef_delay;

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        codec->REG_680 &= ~CODEC_CODEC_IIR4_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_gain_fb_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_fb_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_fb_iir_coefs0_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_fb_iir_coefs0_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_fb_iir_coefs0_l[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_fb_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_fb_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_fb_iir_coefs1_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_fb_iir_coefs1_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_fb_iir_coefs1_l[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_680 |= CODEC_CODEC_IIR4_ENABLE;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        codec->REG_688 &= ~CODEC_CODEC_IIR6_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_gain_fb_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_fb_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_fb_iir_coefs0_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_fb_iir_coefs0_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_fb_iir_coefs0_r[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_fb_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_fb_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_fb_iir_coefs1_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_fb_iir_coefs1_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_fb_iir_coefs1_r[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_688 |= CODEC_CODEC_IIR6_ENABLE;
#endif
    }

    if (anc_type & ANC_FEEDBACK1) {
        anc_switching_gain_delay_fb1 = anc_switching_gain_delay;
        anc_switching_coef_delay_fb1 = anc_switching_coef_delay;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        codec->REG_92C &= ~CODEC_CODEC_IIR11_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_gain_fb1_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_fb1_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_fb1_iir_coefs0_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_fb1_iir_coefs0_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_fb1_iir_coefs0_l[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_fb1_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_fb1_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_fb1_iir_coefs1_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_fb1_iir_coefs1_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_fb1_iir_coefs1_l[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_92C |= CODEC_CODEC_IIR11_ENABLE;
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        codec->REG_93C &= ~CODEC_CODEC_IIR15_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_gain_fb1_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_fb1_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_fb1_iir_coefs0_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_fb1_iir_coefs0_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_fb1_iir_coefs0_r[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_fb1_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_fb1_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_fb1_iir_coefs1_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_fb1_iir_coefs1_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_fb1_iir_coefs1_r[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_93C |= CODEC_CODEC_IIR15_ENABLE;
#endif
    }

#if defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type & ANC_MUSICCANCLE) {
        anc_switching_gain_delay_mc = anc_switching_gain_delay;
        anc_switching_coef_delay_mc = anc_switching_coef_delay;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        codec->REG_684 &= ~CODEC_CODEC_IIR5_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_gain_mc_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_mc_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_mc_iir_coefs0_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_mc_iir_coefs0_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_mc_iir_coefs0_l[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_mc_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_mc_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_mc_iir_coefs1_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_mc_iir_coefs1_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_mc_iir_coefs1_l[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_684 |= CODEC_CODEC_IIR5_ENABLE;
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        codec->REG_68C &= ~CODEC_CODEC_IIR7_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_gain_mc_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_mc_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_mc_iir_coefs0_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_mc_iir_coefs0_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_mc_iir_coefs0_r[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_mc_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_mc_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_mc_iir_coefs1_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_mc_iir_coefs1_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_mc_iir_coefs1_r[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_68C |= CODEC_CODEC_IIR7_ENABLE;
#endif
    }
#endif

#if defined(AUDIO_ANC_FB_MC1_HW)
    if (anc_type & ANC_MUSICCANCLE1) {
        anc_switching_gain_delay_mc1 = anc_switching_gain_delay;
        anc_switching_coef_delay_mc1 = anc_switching_coef_delay;
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
        codec->REG_940 &= ~CODEC_CODEC_IIR16_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
            anc_gain_mc1_iir_coefs0_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_mc1_iir_coefs0_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_mc1_iir_coefs0_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_mc1_iir_coefs0_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_mc1_iir_coefs0_l[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_mc1_iir_coefs1_l[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_mc1_iir_coefs1_l[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_mc1_iir_coefs1_l[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_mc1_iir_coefs1_l[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_mc1_iir_coefs1_l[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_940 |= CODEC_CODEC_IIR16_ENABLE;
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
        codec->REG_944 &= ~CODEC_CODEC_IIR17_ENABLE;
        if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
            anc_gain_mc1_iir_coefs0_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_mc1_iir_coefs0_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_mc1_iir_coefs0_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_mc1_iir_coefs0_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_mc1_iir_coefs0_r[0].b2 = iir_coef_gain_ramp.coef_b[2];

            anc_gain_mc1_iir_coefs1_r[0].a1 = -iir_coef_gain_ramp.coef_a[1];
            anc_gain_mc1_iir_coefs1_r[0].a2 = -iir_coef_gain_ramp.coef_a[2];
            anc_gain_mc1_iir_coefs1_r[0].b0 = iir_coef_gain_ramp.coef_b[0];
            anc_gain_mc1_iir_coefs1_r[0].b1 = iir_coef_gain_ramp.coef_b[1];
            anc_gain_mc1_iir_coefs1_r[0].b2 = iir_coef_gain_ramp.coef_b[2];
        }
        codec->REG_944 |= CODEC_CODEC_IIR17_ENABLE;
#endif
    }
#endif
    int_unlock(lock);

    return 0;
}

int anc_howling_set(ANC_HOWLING_WINDOW window, ANC_HOWLING_THRESHOLD threshold)
{
#if defined(ANC_FB_CHECK) || defined(ANC_FF_CHECK) || defined(ANC_TT_CHECK)
    float threshold_multiple = 0;
    uint32_t acc_window = 0;
    uint32_t trig_window = 0;
    uint32_t check_threshold = 0;

    uint32_t lock;
    lock = int_lock();
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        if (fb_check_open_flag) {
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH0;

            switch(window) {
                case ANC_HOWLING_WINDOW_32:
                threshold_multiple = 0.25f;
                acc_window = window;
                trig_window = window;
                break;

                case ANC_HOWLING_WINDOW_64:
                threshold_multiple = 1.0f;
                acc_window = window;
                trig_window = window;
                break;

                case ANC_HOWLING_WINDOW_128:
                threshold_multiple = 4.0f;
                acc_window = window;
                trig_window = window;
                break;

                case ANC_HOWLING_WINDOW_256:
                threshold_multiple = 16.0f;
                acc_window = window;
                trig_window = window;
                break;

                case ANC_HOWLING_WINDOW_512:
                threshold_multiple = 64.0f;
                acc_window = window;
                trig_window = window;
                break;

                default:
                acc_window = ANC_HOWLING_WINDOW_64;
                trig_window = ANC_HOWLING_WINDOW_64;
                threshold_multiple = 1.0f;
                break;
             }

            switch(threshold) {
                case ANC_HOWLING_THRESHOLD_m12dB:
                case ANC_HOWLING_THRESHOLD_m10dB:
                case ANC_HOWLING_THRESHOLD_m8dB:
                case ANC_HOWLING_THRESHOLD_m6dB:
                case ANC_HOWLING_THRESHOLD_m4dB:
                case ANC_HOWLING_THRESHOLD_m2dB:
                case ANC_HOWLING_THRESHOLD_0dB:
                case ANC_HOWLING_THRESHOLD_2dB:
                case ANC_HOWLING_THRESHOLD_4dB:
                case ANC_HOWLING_THRESHOLD_6dB:
                case ANC_HOWLING_THRESHOLD_8dB:
                case ANC_HOWLING_THRESHOLD_10dB:
                case ANC_HOWLING_THRESHOLD_12dB:
                check_threshold = (uint32_t)(threshold*threshold_multiple);
                break;

                default:
                check_threshold = (uint32_t)(ANC_HOWLING_THRESHOLD_0dB*threshold_multiple);
                break;
             }
            TRACE(1,"%s:acc_window:%d,trig_window:%d", __func__, acc_window,trig_window);
            TRACE(1,"%s:check_threshold:0x%x", __func__, check_threshold);

            codec->REG_130 = SET_BITFIELD(codec->REG_130, CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH0, acc_window);
            codec->REG_130 = SET_BITFIELD(codec->REG_130, CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH0, trig_window);
            codec->REG_138 = SET_BITFIELD(codec->REG_138, CODEC_CODEC_FB_CHECK_THRESHOLD_CH0, check_threshold);
            codec->REG_130 |= CODEC_CODEC_FB_CHECK_ENABLE_CH0;
        }
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)) || defined(ANC_2CH_CHECK)
#if defined(ANC_2CH_CHECK)
    if (1) {
#else
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#endif
        if (fb_check_open_flag) {
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_ENABLE_CH1;

            switch(window) {
                case ANC_HOWLING_WINDOW_32:
                threshold_multiple = 0.25f;
                acc_window = window;
                trig_window = window;
                break;

                case ANC_HOWLING_WINDOW_64:
                threshold_multiple = 1.0f;
                acc_window = window;
                trig_window = window;
                break;

                case ANC_HOWLING_WINDOW_128:
                threshold_multiple=4.0f;
                acc_window=window;
                trig_window=window;
                break;

                case ANC_HOWLING_WINDOW_256:
                threshold_multiple = 16.0f;
                acc_window = window;
                trig_window = window;
                break;

                case ANC_HOWLING_WINDOW_512:
                threshold_multiple = 64.0f;
                acc_window = window;
                trig_window = window;
                break;

                default:
                acc_window = ANC_HOWLING_WINDOW_64;
                trig_window = ANC_HOWLING_WINDOW_64;
                threshold_multiple = 1.0f;
                break;
             }

            switch(threshold)
            {
                case ANC_HOWLING_THRESHOLD_m6dB:
                case ANC_HOWLING_THRESHOLD_m4dB:
                case ANC_HOWLING_THRESHOLD_m2dB:
                case ANC_HOWLING_THRESHOLD_0dB:
                case ANC_HOWLING_THRESHOLD_2dB:
                case ANC_HOWLING_THRESHOLD_4dB:
                case ANC_HOWLING_THRESHOLD_6dB:
                check_threshold = (uint32_t)(threshold * threshold_multiple);
                break;

                default:
                check_threshold = (uint32_t)(ANC_HOWLING_THRESHOLD_0dB * threshold_multiple);
                break;
             }
            TRACE(1,"%s:acc_window:%d,trig_window:%d", __func__,acc_window,trig_window);
            TRACE(1,"%s:check_threshold:0x%x", __func__,check_threshold);

            codec->REG_134 = SET_BITFIELD(codec->REG_134, CODEC_CODEC_FB_CHECK_ACC_WINDOW_CH1, acc_window);
            codec->REG_134 = SET_BITFIELD(codec->REG_134, CODEC_CODEC_FB_CHECK_TRIG_WINDOW_CH1, trig_window);
            codec->REG_13C = SET_BITFIELD(codec->REG_13C, CODEC_CODEC_FB_CHECK_THRESHOLD_CH1, check_threshold);
            codec->REG_134 |= CODEC_CODEC_FB_CHECK_ENABLE_CH1;
        }
    }
#endif
    int_unlock(lock);
#endif
    return 0;
}

int anc_adc_data_select(ANC_ADC_DATA data_select)
{
#if defined(AUDIO_ANC_FB_MC) ||defined(AUDIO_ANC_FB_MC_HW)
    TRACE(1,"%s:data_select:%d", __func__,data_select);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        switch(data_select) {
            case ANC_ADC_ONLY_ADC:
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH0;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH0;
            break;

            case ANC_ADC_ONLY_MC:
            codec->REG_130 |= CODEC_CODEC_FB_CHECK_KEEP_CH0;
            codec->REG_0DC &= ~CODEC_CODEC_FEEDBACK_MC_EN_CH0;
            break;

            case ANC_ADC_ADC_ADD_MC:
            codec->REG_130 |= CODEC_CODEC_FB_CHECK_KEEP_CH0;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH0;
            break;

            default:
            codec->REG_130 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH0;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH0;
            break;
        }
    }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        switch(data_select) {
            case ANC_ADC_ONLY_ADC:
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH1;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH1;
            break;

            case ANC_ADC_ONLY_MC:
            codec->REG_134 |= CODEC_CODEC_FB_CHECK_KEEP_CH1;
            codec->REG_0DC &= ~CODEC_CODEC_FEEDBACK_MC_EN_CH1;
            break;

            case ANC_ADC_ADC_ADD_MC:
            codec->REG_134 |= CODEC_CODEC_FB_CHECK_KEEP_CH1;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH1;
            break;

            default:
            codec->REG_134 &= ~CODEC_CODEC_FB_CHECK_KEEP_CH1;
            codec->REG_0DC |= CODEC_CODEC_FEEDBACK_MC_EN_CH1;
            break;
        }
    }
#endif
#endif
    return 0;
}

#if defined(AUDIO_ANC_FB_MC1) || defined(AUDIO_ANC_FB_MC1_HW)
int anc_mc1_adc_data_select(ANC_ADC_DATA data_select)
{
    TRACE(1,"%s:data_select:%d", __func__,data_select);
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
        switch(data_select) {
            case ANC_ADC_ONLY_ADC:
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH0;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            break;

            case ANC_ADC_ONLY_MC:
            codec->REG_C10 |= CODEC_MC1_KEEP_CH0;
            // fb1 mc en ch not work, should be use fb1 calib gain to workaround
            codec->REG_904 &= ~CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0, 0);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            break;

            case ANC_ADC_ADC_ADD_MC:
            codec->REG_C10 |= CODEC_MC1_KEEP_CH0;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            break;

            default:
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH0;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH0;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH0, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH0;
            break;
        }
    }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
        switch(data_select) {
            case ANC_ADC_ONLY_ADC:
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH1;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            break;

            case ANC_ADC_ONLY_MC:
            codec->REG_C10 |= CODEC_MC1_KEEP_CH1;
            codec->REG_904 &= ~CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1, 0);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            break;

            case ANC_ADC_ADC_ADD_MC:
            codec->REG_C10 |= CODEC_MC1_KEEP_CH1;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            break;

            default:
            codec->REG_C10 &= ~CODEC_MC1_KEEP_CH1;
            codec->REG_904 |= CODEC_CODEC_FEEDBACK1_MC_EN_CH1;
            //set the FB1 calib gain;
            codec->REG_900 &= ~CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            codec->REG_8FC = SET_BITFIELD(codec->REG_8FC, CODEC_CODEC_ANC_CALIB_GAIN_COEF_FB1_CH1, CALIB_GAIN_Q);
            codec->REG_900 |= CODEC_CODEC_ANC_CALIB_GAIN_UPDATE_FB1_CH1;
            break;
        }
    }
#endif
    return 0;
}
#endif

int anc_limiter_enable(enum ANC_TYPE_T anc_type)
{
    TRACE(1,"%s anc_type:%d", __func__,anc_type);

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
#if defined(ANC_LIMITER_FF)
        if (anc_type & ANC_FEEDFORWARD) {
            //Enable the FF limiter;
            codec->REG_248 &= ~CODEC_CODEC_IIR0_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF1)
        if (anc_type & ANC_FEEDFORWARD1) {
            //Enable the FF1 limiter;
            codec->REG_920 &= ~CODEC_CODEC_IIR8_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF2)
        if (anc_type & ANC_FEEDFORWARD2) {
            //Enable the FF2 limiter;
            codec->REG_924 &= ~CODEC_CODEC_IIR9_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF3)
        if (anc_type & ANC_FEEDFORWARD3) {
            //Enable the FF3 limiter;
            codec->REG_928 &= ~CODEC_CODEC_IIR10_LMT_BYPASS;
        }
#endif

#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //Enable the TT limiter;
            codec->REG_24C &= ~CODEC_CODEC_IIR1_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB)
        if (anc_type & ANC_FEEDBACK) {
            //Enable the FB limiter;
            codec->REG_680 &= ~CODEC_CODEC_IIR4_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB1)
        if (anc_type & ANC_FEEDBACK1) {
            //Enable the FB1 limiter;
            codec->REG_92C &= ~CODEC_CODEC_IIR11_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //Enable the MC limiter;
            codec->REG_684 &= ~CODEC_CODEC_IIR5_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //Enable the MC limiter;
            codec->REG_940 &= ~CODEC_CODEC_IIR16_LMT_BYPASS;
        }
#endif
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //Enable the TT limiter;
            codec->REG_254 &= ~CODEC_CODEC_IIR3_LMT_BYPASS;
        }
#endif
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
#if defined(ANC_LIMITER_FF)
        if (anc_type & ANC_FEEDFORWARD) {
            //Enable the FF limiter;
            codec->REG_250 &= ~CODEC_CODEC_IIR2_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF1)
        if (anc_type & ANC_FEEDFORWARD1) {
            //Enable the FF1 limiter;
            codec->REG_930 &= ~CODEC_CODEC_IIR12_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF2)
        if (anc_type & ANC_FEEDFORWARD2) {
            //Enable the FF2 limiter;
            codec->REG_934 &= ~CODEC_CODEC_IIR13_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF3)
        if (anc_type & ANC_FEEDFORWARD3) {
            //Enable the FF3 limiter;
            codec->REG_938 &= ~CODEC_CODEC_IIR14_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB)
        if (anc_type & ANC_FEEDBACK) {
            //Enable the FB limiter;
            codec->REG_688 &= ~CODEC_CODEC_IIR6_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB1)
        if (anc_type & ANC_FEEDBACK1) {
            //Enable the FB1 limiter;
            codec->REG_93C &= ~CODEC_CODEC_IIR15_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //Enable the MC limiter;
            codec->REG_68C &= ~CODEC_CODEC_IIR7_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC1) && defined(AUDIO_ANC_FB_MC1_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //Enable the MC limiter;
            codec->REG_944 &= ~CODEC_CODEC_IIR17_LMT_BYPASS;
        }
#endif
    }
#endif

    return 0;
}

int anc_limiter_disable(enum ANC_TYPE_T anc_type)
{
    TRACE(1,"%s anc_type:%d", __func__,anc_type);

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
#if defined(ANC_LIMITER_FF)
        if (anc_type & ANC_FEEDFORWARD) {
            //Enable the FF limiter;
            codec->REG_248 |= CODEC_CODEC_IIR0_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF1)
        if (anc_type & ANC_FEEDFORWARD1) {
            //Enable the FF1 limiter;
            codec->REG_920 |= CODEC_CODEC_IIR8_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF2)
        if (anc_type & ANC_FEEDFORWARD2) {
            //Enable the FF2 limiter;
            codec->REG_924 |= CODEC_CODEC_IIR9_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF3)
        if (anc_type & ANC_FEEDFORWARD3) {
            //Enable the FF3 limiter;
            codec->REG_928 |= CODEC_CODEC_IIR10_LMT_BYPASS;
        }
#endif

#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //Enable the TT limiter;
            codec->REG_24C |= CODEC_CODEC_IIR1_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB)
        if (anc_type & ANC_FEEDBACK) {
            //Enable the FB limiter;
            codec->REG_680 |= CODEC_CODEC_IIR4_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB1)
        if (anc_type & ANC_FEEDBACK1) {
            //Enable the FB1 limiter;
            codec->REG_92C |= CODEC_CODEC_IIR11_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //Enable the MC limiter;
            codec->REG_684 |= CODEC_CODEC_IIR5_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //Enable the MC limiter;
            codec->REG_940 |= CODEC_CODEC_IIR16_LMT_BYPASS;
        }
#endif
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //Enable the TT limiter;
            codec->REG_254 |= CODEC_CODEC_IIR3_LMT_BYPASS;
        }
#endif
    }
#endif
#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
#if defined(ANC_LIMITER_FF)
        if (anc_type & ANC_FEEDFORWARD) {
            //Enable the FF limiter;
            codec->REG_250 |= CODEC_CODEC_IIR2_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF1)
        if (anc_type & ANC_FEEDFORWARD1) {
            //Enable the FF1 limiter;
            codec->REG_930 |= CODEC_CODEC_IIR12_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF2)
        if (anc_type & ANC_FEEDFORWARD2) {
            //Enable the FF2 limiter;
            codec->REG_934 |= CODEC_CODEC_IIR13_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FF3)
        if (anc_type & ANC_FEEDFORWARD3) {
            //Enable the FF3 limiter;
            codec->REG_938 |= CODEC_CODEC_IIR14_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB)
        if (anc_type & ANC_FEEDBACK) {
            //Enable the FB limiter;
            codec->REG_688 |= CODEC_CODEC_IIR6_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_FB1)
        if (anc_type & ANC_FEEDBACK1) {
            //Enable the FB1 limiter;
            codec->REG_93C |= CODEC_CODEC_IIR15_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //Enable the MC limiter;
            codec->REG_68C |= CODEC_CODEC_IIR7_LMT_BYPASS;
        }
#endif
#if defined(ANC_LIMITER_MC1) && defined(AUDIO_ANC_FB_MC1_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //Enable the MC limiter;
            codec->REG_944 |= CODEC_CODEC_IIR17_LMT_BYPASS;
        }
#endif
    }
#endif

    return 0;
}

int anc_limiter_threhold_set(enum ANC_TYPE_T anc_type,int32_t threhold_db)
{
    int32_t threhold;
    if(threhold_db>0) {
        threhold = 0x7fffff;
    } else {
        threhold = (int32_t)(db_to_float(threhold_db) * 0x7fffff);
    }

    TRACE(1,"%s threhold_db:%d,threhold:0x%x", __func__, threhold_db, threhold);

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH0)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH0) {
#if defined(ANC_LIMITER_FF)
        if (anc_type & ANC_FEEDFORWARD) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR0_LMT_TH_UPDATE;
            codec->REG_31C = SET_BITFIELD(codec->REG_31C, CODEC_CODEC_IIR0_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR0_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_FF1)
        if (anc_type & ANC_FEEDFORWARD1) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR8_LMT_TH_UPDATE;
            codec->REG_A20 = SET_BITFIELD(codec->REG_A20, CODEC_CODEC_IIR8_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR8_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_FF2)
        if (anc_type & ANC_FEEDFORWARD2) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR9_LMT_TH_UPDATE;
            codec->REG_A24 = SET_BITFIELD(codec->REG_A24, CODEC_CODEC_IIR9_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR9_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_FF3)
        if (anc_type & ANC_FEEDFORWARD3) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR9_LMT_TH_UPDATE;
            codec->REG_A28 = SET_BITFIELD(codec->REG_A28, CODEC_CODEC_IIR10_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR10_LMT_TH_UPDATE;
        }
#endif

#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR1_LMT_TH_UPDATE;
            codec->REG_320 = SET_BITFIELD(codec->REG_320, CODEC_CODEC_IIR1_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR1_LMT_TH_UPDATE;
        }
#endif

#if defined(ANC_LIMITER_FB)
        if (anc_type & ANC_FEEDBACK) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR4_LMT_TH_UPDATE;
            codec->REG_32C = SET_BITFIELD(codec->REG_32C, CODEC_CODEC_IIR4_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR4_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_FB1)
        if (anc_type & ANC_FEEDBACK1) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR11_LMT_TH_UPDATE;
            codec->REG_A2C = SET_BITFIELD(codec->REG_A2C, CODEC_CODEC_IIR11_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR11_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR5_LMT_TH_UPDATE;
            codec->REG_330 = SET_BITFIELD(codec->REG_330, CODEC_CODEC_IIR5_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR5_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_MC1) && defined(AUDIO_ANC_FB_MC1_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR15_LMT_TH_UPDATE;
            codec->REG_A3C = SET_BITFIELD(codec->REG_A3C, CODEC_CODEC_IIR15_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR15_LMT_TH_UPDATE;
        }
#endif
    }
#endif

#if (defined(AUDIO_ANC_TT_CH1_AS_TWS) || (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1))
    if ((anc_tt_ch1_as_tws==1) || (anc_output_ch_map & AUD_CHANNEL_MAP_CH1)) {
#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
        if (anc_type & ANC_TALKTHRU) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR3_LMT_TH_UPDATE;
            codec->REG_328 = SET_BITFIELD(codec->REG_328, CODEC_CODEC_IIR3_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR3_LMT_TH_UPDATE;
        }
#endif
    }
#endif

#if (ANC_AUD_OUTPUT_PATH_SPEAKER_DEV & AUD_CHANNEL_MAP_CH1)
    if (anc_output_ch_map & AUD_CHANNEL_MAP_CH1) {
#if defined(ANC_LIMITER_FF)
        if (anc_type & ANC_FEEDFORWARD) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR2_LMT_TH_UPDATE;
            codec->REG_324 = SET_BITFIELD(codec->REG_324, CODEC_CODEC_IIR2_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR2_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_FF1)
        if (anc_type & ANC_FEEDFORWARD1) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR12_LMT_TH_UPDATE;
            codec->REG_A30 = SET_BITFIELD(codec->REG_A30, CODEC_CODEC_IIR12_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR12_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_FF2)
        if (anc_type & ANC_FEEDFORWARD2) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR13_LMT_TH_UPDATE;
            codec->REG_A34 = SET_BITFIELD(codec->REG_A34, CODEC_CODEC_IIR13_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR13_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_FF3)
        if (anc_type & ANC_FEEDFORWARD3) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR14_LMT_TH_UPDATE;
            codec->REG_A38 = SET_BITFIELD(codec->REG_A38, CODEC_CODEC_IIR14_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR14_LMT_TH_UPDATE;
        }
#endif

#if defined(ANC_LIMITER_FB)
        if (anc_type & ANC_FEEDBACK) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR6_LMT_TH_UPDATE;
            codec->REG_334 = SET_BITFIELD(codec->REG_334, CODEC_CODEC_IIR6_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR6_LMT_TH_UPDATE;
        }
#endif
#if defined(ANC_LIMITER_FB1)
        if (anc_type & ANC_FEEDBACK1) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR15_LMT_TH_UPDATE;
            codec->REG_A3C = SET_BITFIELD(codec->REG_A3C, CODEC_CODEC_IIR15_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR15_LMT_TH_UPDATE;
        }
#endif

#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
        if (anc_type & ANC_MUSICCANCLE) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_25C &= ~CODEC_CODEC_IIR7_LMT_TH_UPDATE;
            codec->REG_338 = SET_BITFIELD(codec->REG_338, CODEC_CODEC_IIR7_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_25C |= CODEC_CODEC_IIR7_LMT_TH_UPDATE;
        }
#endif
    }
#endif
#if defined(ANC_LIMITER_MC1) && defined(AUDIO_ANC_FB_MC1_HW)
        if (anc_type & ANC_MUSICCANCLE1) {
            //limiter threshold, 0dB: 0x7fffff
            codec->REG_948 &= ~CODEC_CODEC_IIR17_LMT_TH_UPDATE;
            codec->REG_A44 = SET_BITFIELD(codec->REG_A44, CODEC_CODEC_IIR17_LMT_TH, threhold);
            hal_sys_timer_delay_us(1);
            codec->REG_948 |= CODEC_CODEC_IIR17_LMT_TH_UPDATE;
        }
#endif

    return 0;
}

static int32_t anc_limiter_get_gain(enum ANC_TYPE_T anc_type, int32_t ch_map)
{
    TRACE(1,"%s anc_type:%d, ch_map:0x%x", __func__, anc_type, ch_map);
    uint32_t iir_id = 0;

#if defined(ANC_LIMITER_FF)
    if (anc_type & ANC_FEEDFORWARD) {
        if (ch_map == AUD_CHANNEL_MAP_CH0) {
            if ((codec->REG_248 & CODEC_CODEC_IIR0_LMT_BYPASS) == 0) {
                iir_id = ANC_IIR_ID_0;
            } else {
                TRACE(0, "FF L limiter bypass !!!");
            }
        }

        if (ch_map == AUD_CHANNEL_MAP_CH1) {
            if ((codec->REG_250 & CODEC_CODEC_IIR2_LMT_BYPASS) == 0) {
                iir_id = ANC_IIR_ID_2;
            } else {
                TRACE(0, "FF R limiter bypass !!!");
            }
        }

    }
#endif

#if defined(ANC_LIMITER_TT) && defined(AUDIO_ANC_TT_HW)
    if (anc_type & ANC_TALKTHRU) {
        if (ch_map == AUD_CHANNEL_MAP_CH0) {
            if ((codec->REG_24C & CODEC_CODEC_IIR1_LMT_BYPASS) == 0) {
                iir_id = ANC_IIR_ID_1;
            } else {
                TRACE(0, "TT L limiter bypass !!!");
            }
        }

        if (ch_map == AUD_CHANNEL_MAP_CH1) {
            if ((codec->REG_254 & CODEC_CODEC_IIR3_LMT_BYPASS) == 0) {
                iir_id = ANC_IIR_ID_3;
            } else {
                TRACE(0, "TT R limiter bypass !!!");
            }
        }
    }
#endif

#if defined(ANC_LIMITER_FB)
    if (anc_type & ANC_FEEDBACK) {
        if (ch_map == AUD_CHANNEL_MAP_CH0) {
            if ((codec->REG_680 & CODEC_CODEC_IIR4_LMT_BYPASS) == 0) {
                iir_id = ANC_IIR_ID_4;
            } else {
                TRACE(0, "FB L limiter bypass !!!");
            }
        }

        if (ch_map == AUD_CHANNEL_MAP_CH1) {
            if ((codec->REG_688 & CODEC_CODEC_IIR6_LMT_BYPASS) == 0) {
                iir_id = ANC_IIR_ID_6;
            } else {
                TRACE(0, "FB R limiter bypass !!!");
            }
        }
    }
#endif

#if defined(ANC_LIMITER_MC) && defined(AUDIO_ANC_FB_MC_HW)
    if (anc_type & ANC_MUSICCANCLE) {
        if (ch_map == AUD_CHANNEL_MAP_CH0) {
            if ((codec->REG_684 & CODEC_CODEC_IIR5_LMT_BYPASS) == 0) {
                iir_id = ANC_IIR_ID_5;
            } else {
                TRACE(0, "MC L limiter bypass !!!");
            }
        }

        if (ch_map == AUD_CHANNEL_MAP_CH1) {
            if ((codec->REG_68C & CODEC_CODEC_IIR7_LMT_BYPASS) == 0) {
            iir_id = ANC_IIR_ID_7;
            } else {
                TRACE(0, "MC R limiter bypass !!!");
            }
        }
    }
#endif

    codec->REG_224 = SET_BITFIELD(codec->REG_224, CODEC_CODEC_IIR_LMT_DBG_SEL, iir_id);
    int32_t gs_gain = GET_BITFIELD(codec->REG_170, CODEC_CODEC_IIR_GS_DBG_OUT_SYNC);

    return gs_gain;
}

int32_t anc_limiter_get_gain_f32(enum ANC_TYPE_T anc_type, int32_t ch_map, float *gain)
{
    if (gain == NULL) {
        return -1;
    }

    *gain = (float)anc_limiter_get_gain(anc_type, ch_map) / (float)FIXED_GAIN_RAMP_Q;

    return 0;
}