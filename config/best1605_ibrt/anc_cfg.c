/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

/*

//ff

Filter1_B=[     42462788,    -84862242,     42399478];
Filter1_A=[    134217728,   -268358003,    134140286];

Filter2_B=[    135905569,   -267224817,    131334465];
Filter2_A=[    134217728,   -267224817,    133022306];

Filter3_B=[    132936489,   -263935268,    131067941];
Filter3_A=[    134217728,   -263935268,    129786702];

Filter4_B=[    131758190,   -257297054,    126191415];
Filter4_A=[    134217728,   -257297054,    123731878];

*/

#define IIR_COUNTER_FF_L (6)
#define IIR_COUNTER_FF_R (6)
#define IIR_COUNTER_FB_L (5)
#define IIR_COUNTER_FB_R (5)

static const struct_anc_cfg POSSIBLY_UNUSED AncFirCoef_50p7k_mode0 = {
    .anc_cfg_ff_l = {
       // .total_gain = 440,
        .total_gain = 350,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FF_L,

        .iir_coef[0].coef_b={42462788,    -84862242,     42399478},
        .iir_coef[0].coef_a={134217728,   -268358003,    134140286},

        .iir_coef[1].coef_b={135905569,   -267224817,    131334465},
        .iir_coef[1].coef_a={134217728,   -267224817,    133022306},

        .iir_coef[2].coef_b={132936489,   -263935268,    131067941},
        .iir_coef[2].coef_a={134217728,   -263935268,    129786702},

        .iir_coef[3].coef_b={131758190,   -257297054,    126191415},
        .iir_coef[3].coef_a={134217728,   -257297054,    123731878},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
    .anc_cfg_ff_r = {
      //  .total_gain = 382,
        .total_gain = 350,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FF_R,

        .iir_coef[0].coef_b={42462788,    -84862242,     42399478},
        .iir_coef[0].coef_a={134217728,   -268358003,    134140286},

        .iir_coef[1].coef_b={135905569,   -267224817,    131334465},
        .iir_coef[1].coef_a={134217728,   -267224817,    133022306},

        .iir_coef[2].coef_b={132936489,   -263935268,    131067941},
        .iir_coef[2].coef_a={134217728,   -263935268,    129786702},

        .iir_coef[3].coef_b={131758190,   -257297054,    126191415},
        .iir_coef[3].coef_a={134217728,   -257297054,    123731878},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
     .adc_gain_offset=(0)*4,
    },

/*

Filter1_B=[     27461831,    -54408898,     27001841];
Filter1_A=[    134217728,   -216605724,     82606056];

Filter2_B=[    138294078,   -267600712,    129323227];
Filter2_A=[    134217728,   -267600712,    133399577];

Filter3_B=[    134500015,   -268177932,    133678688];
Filter3_A=[    134217728,   -268177932,    133960975];

Filter4_B=[    133629164,   -264794659,    131257050];
Filter4_A=[    134217728,   -264794659,    130668486];

*/

    .anc_cfg_fb_l = {
        .total_gain = 350,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FB_L,

        .iir_coef[0].coef_b={  27461831,    -54408898,     27001841},
        .iir_coef[0].coef_a={134217728,   -216605724,     82606056},

        .iir_coef[1].coef_b={138294078,   -267600712,    129323227},
        .iir_coef[1].coef_a={134217728,   -267600712,    133399577},

        .iir_coef[2].coef_b={134500015,   -268177932,    133678688},
        .iir_coef[2].coef_a={134217728,   -268177932,    133960975},

        .iir_coef[3].coef_b={133629164,   -264794659,    131257050},
        .iir_coef[3].coef_a={134217728,   -264794659,    130668486},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/

        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
    .anc_cfg_fb_r = {
        .total_gain = 350,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FB_R,

        .iir_coef[0].coef_b={  27461831,    -54408898,     27001841},
        .iir_coef[0].coef_a={134217728,   -216605724,     82606056},

        .iir_coef[1].coef_b={138294078,   -267600712,    129323227},
        .iir_coef[1].coef_a={134217728,   -267600712,    133399577},

        .iir_coef[2].coef_b={134500015,   -268177932,    133678688},
        .iir_coef[2].coef_a={134217728,   -268177932,    133960975},

        .iir_coef[3].coef_b={133629164,   -264794659,    131257050},
        .iir_coef[3].coef_a={134217728,   -264794659,    130668486},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
     .adc_gain_offset=(0)*4,
    },

};


/*

//ff

Filter1_B=[     42463913,    -84860822,     42396935];
Filter1_A=[    134217728,   -268353516,    134135801];

Filter2_B=[    136002894,   -267154076,    131168209];
Filter2_A=[    134217728,   -267154076,    132953376];

Filter3_B=[    132863566,   -263674901,    130888668];
Filter3_A=[    134217728,   -263674901,    129534506];

Filter4_B=[    131621817,   -256639526,    125746382];
Filter4_A=[    134217728,   -256639526,    123150471];

*/

static const struct_anc_cfg POSSIBLY_UNUSED AncFirCoef_48k_mode0 = {
    .anc_cfg_ff_l = {
       // .total_gain = 440,
        .total_gain = 312,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FF_L,

        .iir_coef[0].coef_b={42463913,    -84860822,     42396935},
        .iir_coef[0].coef_a={134217728,   -268353516,    134135801},

        .iir_coef[1].coef_b={136002894,   -267154076,    131168209},
        .iir_coef[1].coef_a={134217728,   -267154076,    132953376},

        .iir_coef[2].coef_b={132863566,   -263674901,    130888668},
        .iir_coef[2].coef_a={134217728,   -263674901,    129534506},

        .iir_coef[3].coef_b={131621817,   -256639526,    125746382},
        .iir_coef[3].coef_a={134217728,   -256639526,    123150471},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
    .anc_cfg_ff_r = {
      //  .total_gain = 382,
        .total_gain = 288,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FF_R,

        .iir_coef[0].coef_b={42463913,    -84860822,     42396935},
        .iir_coef[0].coef_a={134217728,   -268353516,    134135801},

        .iir_coef[1].coef_b={136002894,   -267154076,    131168209},
        .iir_coef[1].coef_a={134217728,   -267154076,    132953376},

        .iir_coef[2].coef_b={132863566,   -263674901,    130888668},
        .iir_coef[2].coef_a={134217728,   -263674901,    129534506},

        .iir_coef[3].coef_b={131621817,   -256639526,    125746382},
        .iir_coef[3].coef_a={134217728,   -256639526,    123150471},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},
/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },


/*

Filter1_B=[     27172676,    -53803459,     26691412];
Filter1_A=[    134217728,   -214195429,     80219070];

Filter2_B=[    138529480,   -267551490,    129040578];
Filter2_A=[    134217728,   -267551490,    133352330];

Filter3_B=[    134516353,   -268162980,    133647489];
Filter3_A=[    134217728,   -268162980,    133946114];

Filter4_B=[    133595549,   -264581113,    131087955];
Filter4_A=[    134217728,   -264581113,    130465777];

*/

    .anc_cfg_fb_l = {
        .total_gain = 511,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FB_L,

        .iir_coef[0].coef_b={  27172676,    -53803459,     26691412},
        .iir_coef[0].coef_a={134217728,   -214195429,     80219070},

        .iir_coef[1].coef_b={138529480,   -267551490,    129040578},
        .iir_coef[1].coef_a={134217728,   -267551490,    133352330},

        .iir_coef[2].coef_b={134516353,   -268162980,    133647489},
        .iir_coef[2].coef_a={134217728,   -268162980,    133946114},

        .iir_coef[3].coef_b={133595549,   -264581113,    131087955},
        .iir_coef[3].coef_a={134217728,   -264581113,    130465777},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
    .anc_cfg_fb_r = {
        .total_gain = 511,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FB_R,

        .iir_coef[0].coef_b={  27172676,    -53803459,     26691412},
        .iir_coef[0].coef_a={134217728,   -214195429,     80219070},

        .iir_coef[1].coef_b={138529480,   -267551490,    129040578},
        .iir_coef[1].coef_a={134217728,   -267551490,    133352330},

        .iir_coef[2].coef_b={134516353,   -268162980,    133647489},
        .iir_coef[2].coef_a={134217728,   -268162980,    133946114},

        .iir_coef[3].coef_b={133595549,   -264581113,    131087955},
        .iir_coef[3].coef_a={134217728,   -264581113,    130465777},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },

#if (AUD_SECTION_STRUCT_VERSION != 1)


/*
1.0000000000000000,-1.5858874672928407,0.6974239598044429,0.2832267077115959,-0.3117526885614825,0.1400624733614886,
Filter1_B=[      4751756,     -5230342,      2349858];
Filter1_A=[     16777216,    -26606777,     11700832];


1.0000000000000000,-1.7971697583202608,0.8159624512785459,0.9540998606028980,-1.7971697583202608,0.8618625906756480,
Filter2_B=[     16007139,    -30151505,     14459655];
Filter2_A=[     16777216,    -30151505,     13689578];


1.0000000000000000,-1.9694050640918992,0.9705681145972464,0.3200483744622364,-0.6223829329788905,0.3034976090220014,
Filter3_B=[      5369521,    -10441853,      5091845];
Filter3_A=[     16777216,    -33041134,     16283431];


1.0000000000000000,-1.9921619776276678,0.9921812243512138,0.9968660174712476,-1.9921712178765081,0.9953059666311256,
Filter4_B=[     16724636,    -33423087,     16698463];
Filter4_A=[     16777216,    -33422932,     16646039];
*/

/*

1.0000000000000000,-1.9868580074509832,0.9869011854430232,1.1834688902733632,-2.3614075958038656,1.1779451659756268,
Filter1_B=[     19855313,    -39617845,     19762640];
Filter1_A=[     16777216,    -33333946,     16557454];


1.0000000000000000,-1.0329261527674278,0.0418392318218667,0.5812322628931170,-1.0329261527674278,0.4606069689287498,
Filter2_B=[      9751459,    -17329625,      7727703];
Filter2_A=[     16777216,    -17329625,       701946];


1.0000000000000000,-1.9576081396140492,0.9591185490154677,1.0729914166044796,-1.9576081396140492,0.8861271324109881,
Filter3_B=[     18001809,    -32843215,     14866746];
Filter3_A=[     16777216,    -32843215,     16091339];


1.0000000000000000,-1.9197071583239940,0.9219883336398085,0.7545642546264146,-1.4392920140632206,0.6870089347526202,
Filter4_B=[     12659487,    -24147313,     11526097];
Filter4_A=[     16777216,    -32207342,     15468397];


1.0000000000000000,-1.9102108535747602,0.9139876710346515,0.9829076121866517,-1.9102108535747602,0.9310800588479999,
Filter5_B=[     16490453,    -32048020,     15620931];
Filter5_A=[     16777216,    -32048020,     15334169];
*/

    .anc_cfg_mc_l = {
        .total_gain = 1228,

        .iir_bypass_flag=0,
        .iir_counter=5,

        .iir_coef[0].coef_b={19855313,    -39617845,     19762640},
        .iir_coef[0].coef_a={16777216,    -33333946,     16557454},

        .iir_coef[1].coef_b={9751459,    -17329625,      7727703},
        .iir_coef[1].coef_a={16777216,    -17329625,       701946},

        .iir_coef[2].coef_b={18001809,    -32843215,     14866746},
        .iir_coef[2].coef_a={16777216,    -32843215,     16091339},

        .iir_coef[3].coef_b={12659487,    -24147313,     11526097},
        .iir_coef[3].coef_a={16777216,    -32207342,     15468397},

        .iir_coef[4].coef_b={16490453,    -32048020,     15620931},
        .iir_coef[4].coef_a={16777216,    -32048020,     15334169},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
    .anc_cfg_mc_r = {
        .total_gain = 1331,

        .iir_bypass_flag=0,
        .iir_counter=5,

        .iir_coef[0].coef_b={19855313,    -39617845,     19762640},
        .iir_coef[0].coef_a={16777216,    -33333946,     16557454},

        .iir_coef[1].coef_b={9751459,    -17329625,      7727703},
        .iir_coef[1].coef_a={16777216,    -17329625,       701946},

        .iir_coef[2].coef_b={18001809,    -32843215,     14866746},
        .iir_coef[2].coef_a={16777216,    -32843215,     16091339},

        .iir_coef[3].coef_b={12659487,    -24147313,     11526097},
        .iir_coef[3].coef_a={16777216,    -32207342,     15468397},

        .iir_coef[4].coef_b={16490453,    -32048020,     15620931},
        .iir_coef[4].coef_a={16777216,    -32048020,     15334169},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
#endif
};

/*
//ff

Filter1_B=[     42465729,    -84858529,     42392831];
Filter1_A=[    134217728,   -268346271,    134128558];

Filter2_B=[    136159949,   -267039705,    130899919];
Filter2_A=[    134217728,   -267039705,    132842140];

Filter3_B=[    132746107,   -263254540,    130599907];
Filter3_A=[    134217728,   -263254540,    129128286];

Filter4_B=[    131402980,   -255575175,    125032243];
Filter4_A=[    134217728,   -255575175,    122217496];

*/

static const struct_anc_cfg POSSIBLY_UNUSED AncFirCoef_44p1k_mode0 = {
    .anc_cfg_ff_l = {
       // .total_gain = 440,
        .total_gain =312,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FF_L,

        .iir_coef[0].coef_b={42465729,    -84858529,     42392831},
        .iir_coef[0].coef_a={134217728,   -268346271,    134128558},

        .iir_coef[1].coef_b={136159949,   -267039705,    130899919},
        .iir_coef[1].coef_a={134217728,   -267039705,    132842140},

        .iir_coef[2].coef_b={132746107,   -263254540,    130599907},
        .iir_coef[2].coef_a={134217728,   -263254540,    129128286},

        .iir_coef[3].coef_b={131402980,   -255575175,    125032243},
        .iir_coef[3].coef_a={ 134217728,   -255575175,    122217496},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
    .anc_cfg_ff_r = {
      //  .total_gain = 382,
        .total_gain = 288,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FF_R,

        .iir_coef[0].coef_b={42465729,    -84858529,     42392831},
        .iir_coef[0].coef_a={134217728,   -268346271,    134128558},

        .iir_coef[1].coef_b={136159949,   -267039705,    130899919},
        .iir_coef[1].coef_a={134217728,   -267039705,    132842140},

        .iir_coef[2].coef_b={132746107,   -263254540,    130599907},
        .iir_coef[2].coef_a={134217728,   -263254540,    129128286},

        .iir_coef[3].coef_b={131402980,   -255575175,    125032243},
        .iir_coef[3].coef_a={ 134217728,   -255575175,    122217496},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
     .adc_gain_offset=(0)*4,
    },

/*

Filter1_B=[     26719020,    -52852829,     26204379];
Filter1_A=[    134217728,   -210410903,     76474119];

Filter2_B=[    138909433,   -267471808,    128584365];
Filter2_A=[    134217728,   -267471808,    133276071];

Filter3_B=[    134542733,   -268138827,    133597115];
Filter3_A=[    134217728,   -268138827,    133922120];

Filter4_B=[    133541379,   -264235686,    130815458];
Filter4_A=[    134217728,   -264235686,    130139109];

*/

    .anc_cfg_fb_l = {
        .total_gain = 511,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FB_L,

        .iir_coef[0].coef_b={26719020,    -52852829,     26204379},
        .iir_coef[0].coef_a={134217728,   -210410903,     76474119},

        .iir_coef[1].coef_b={138909433,   -267471808,    128584365},
        .iir_coef[1].coef_a={134217728,   -267471808,    133276071},

        .iir_coef[2].coef_b={134542733,   -268138827,    133597115},
        .iir_coef[2].coef_a={134217728,   -268138827,    133922120},

        .iir_coef[3].coef_b={133541379,   -264235686,    130815458},
        .iir_coef[3].coef_a={134217728,   -264235686,    130139109},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
    .anc_cfg_fb_r = {
        .total_gain = 511,

        .iir_bypass_flag=0,
        .iir_counter=IIR_COUNTER_FB_R,

        .iir_coef[0].coef_b={26719020,    -52852829,     26204379},
        .iir_coef[0].coef_a={134217728,   -210410903,     76474119},

        .iir_coef[1].coef_b={138909433,   -267471808,    128584365},
        .iir_coef[1].coef_a={134217728,   -267471808,    133276071},

        .iir_coef[2].coef_b={134542733,   -268138827,    133597115},
        .iir_coef[2].coef_a={134217728,   -268138827,    133922120},

        .iir_coef[3].coef_b={133541379,   -264235686,    130815458},
        .iir_coef[3].coef_a={134217728,   -264235686,    130139109},

        .iir_coef[4].coef_b={0x8000000,0,0},
        .iir_coef[4].coef_a={0x8000000,0,0},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

/*        .fir_bypass_flag=1,
        .fir_len = AUD_COEF_LEN,
        .fir_coef =
        {
            32767,
        },
*/
        .dac_gain_offset=0,
     .adc_gain_offset=(0)*4,
    },
#if (AUD_SECTION_STRUCT_VERSION != 1)

/*

Filter1_B=[     19847881,    -39594823,     19747071];
Filter1_A=[     16777216,    -33314517,     16538159];

Filter2_B=[      9442890,    -16603187,      7330251];
Filter2_A=[     16777216,    -16603187,        -4075];

Filter3_B=[     18107639,    -32779315,     14701642];
Filter3_A=[     16777216,    -32779315,     16032065];

Filter4_B=[     12666347,    -24058210,     11437046];
Filter4_A=[     16777216,    -32089673,     15357640];

Filter5_B=[     16466312,    -31915122,     15523589];
Filter5_A=[     16777216,    -31915122,     15212684];
*/

    .anc_cfg_mc_l = {
        .total_gain = 1228,

        .iir_bypass_flag=0,
        .iir_counter=5,

        .iir_coef[0].coef_b={19847881,    -39594823,     19747071},
        .iir_coef[0].coef_a={16777216,    -33314517,     16538159},

        .iir_coef[1].coef_b={9442890,    -16603187,      7330251},
        .iir_coef[1].coef_a={16777216,    -16603187,        -4075},

        .iir_coef[2].coef_b={18107639,    -32779315,     14701642},
        .iir_coef[2].coef_a={16777216,    -32779315,     16032065},

        .iir_coef[3].coef_b={12666347,    -24058210,     11437046},
        .iir_coef[3].coef_a={16777216,    -32089673,     15357640},

        .iir_coef[4].coef_b={16466312,    -31915122,     15523589},
        .iir_coef[4].coef_a={16777216,    -31915122,     15212684},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
    .anc_cfg_mc_r = {
        .total_gain = 1331,

        .iir_bypass_flag=0,
        .iir_counter=5,

        .iir_coef[0].coef_b={19847881,    -39594823,     19747071},
        .iir_coef[0].coef_a={16777216,    -33314517,     16538159},

        .iir_coef[1].coef_b={9442890,    -16603187,      7330251},
        .iir_coef[1].coef_a={16777216,    -16603187,        -4075},

        .iir_coef[2].coef_b={18107639,    -32779315,     14701642},
        .iir_coef[2].coef_a={16777216,    -32779315,     16032065},

        .iir_coef[3].coef_b={12666347,    -24058210,     11437046},
        .iir_coef[3].coef_a={16777216,    -32089673,     15357640},

        .iir_coef[4].coef_b={16466312,    -31915122,     15523589},
        .iir_coef[4].coef_a={16777216,    -31915122,     15212684},

        .iir_coef[5].coef_b={0x8000000,0,0},
        .iir_coef[5].coef_a={0x8000000,0,0},

        .dac_gain_offset=0,
        .adc_gain_offset=(0)*4,
    },
#endif

};

const struct_anc_cfg * anc_coef_list_50p7k[ANC_COEF_LIST_NUM] = {
    &AncFirCoef_50p7k_mode0,
};

const struct_anc_cfg * anc_coef_list_48k[ANC_COEF_LIST_NUM] = {
    &AncFirCoef_48k_mode0,
};

const struct_anc_cfg * anc_coef_list_44p1k[ANC_COEF_LIST_NUM] = {
    &AncFirCoef_44p1k_mode0,
};

static const struct_psap_cfg POSSIBLY_UNUSED hwlimiter_para_44p1k_mode0 = {
    .psap_cfg_l = {
        .psap_total_gain = 811,
        .psap_band_num = 2,
        .psap_band_gain={0x3f8bd79e, 0x08000000},
        .psap_iir_coef[0].iir0.coef_b={0x04fa1dfc, 0x0c6d6b7e, 0x08000000, 0x00000000},
        .psap_iir_coef[0].iir0.coef_a={0x08000000, 0x0c6d6b7e, 0x04fa1dfc, 0x00000000},
        .psap_iir_coef[0].iir1.coef_b={0x04f9f115, 0x11279bfc, 0x1404d0c8, 0x08000000},
        .psap_iir_coef[0].iir1.coef_a={0x08000000, 0x1404d0c8, 0x11279bfc, 0x04f9f115},
        .psap_cpd_cfg[0]={0x5740, 0x0000, 0x4e02, 0x0000, 0x3b85, 0x0000, 0x7cf7, 0x0309, 0x7ff0, 0x0010, 0x7333, 0x0ccd, 0},
        .psap_limiter_cfg={524287, 0x7cf7, 0x0309, 0x7ff0, 0x0010, 127},
        .psap_dehowling_cfg.dehowling_delay=0,
        .psap_dehowling_cfg.dehowling_l.total_gain=0,
        .psap_dehowling_cfg.dehowling_l.iir_bypass_flag=0,
        .psap_dehowling_cfg.dehowling_l.iir_counter=1,
        .psap_dehowling_cfg.dehowling_l.iir_coef[0].coef_b={0x08000000, 0xf096cb51, 0x07733cd7},
        .psap_dehowling_cfg.dehowling_l.iir_coef[0].coef_a={0x08000000, 0xf096cb51, 0x07733cd7},
        .psap_dehowling_cfg.dehowling_l.dac_gain_offset=0,
        .psap_dehowling_cfg.dehowling_l.adc_gain_offset=0,
        .psap_type = 3,
        .psap_dac_gain_offset=0,
        .psap_adc_gain_offset=0,
    }
};
static const struct_psap_cfg POSSIBLY_UNUSED hwlimiter_para_48k_mode0 = {
    .psap_cfg_l = {
        .psap_total_gain = 811,
        .psap_band_num = 2,
        .psap_band_gain={0x3f8bd79e, 0x08000000},
        .psap_iir_coef[0].iir0.coef_b={0x0364529c, 0x09dd9c0b, 0x08000000, 0x00000000},
        .psap_iir_coef[0].iir0.coef_a={0x08000000, 0x09dd9c0b, 0x0364529c, 0x00000000},
        .psap_iir_coef[0].iir1.coef_b={0x0361ed64, 0x0cc9bec2, 0x109eeca2, 0x08000000},
        .psap_iir_coef[0].iir1.coef_a={0x08000000, 0x109eeca2, 0x0cc9bec2, 0x0361ed64},
        .psap_cpd_cfg[0]={0x5740, 0x0000, 0x4e02, 0x0000, 0x3b85, 0x0000, 0x7cf7, 0x0309, 0x7ff0, 0x0010, 0x7333, 0x0ccd, 0},
        .psap_limiter_cfg={524287, 0x7cf7, 0x0309, 0x7ff0, 0x0010, 127},
        .psap_dehowling_cfg.dehowling_delay=0,
        .psap_dehowling_cfg.dehowling_l.total_gain=0,
        .psap_dehowling_cfg.dehowling_l.iir_bypass_flag=0,
        .psap_dehowling_cfg.dehowling_l.iir_counter=1,
        .psap_dehowling_cfg.dehowling_l.iir_coef[0].coef_b={0x08000000, 0xf08a323c, 0x077e4bc1},
        .psap_dehowling_cfg.dehowling_l.iir_coef[0].coef_a={0x08000000, 0xf08a323c, 0x077e4bc1},
        .psap_dehowling_cfg.dehowling_l.dac_gain_offset=0,
        .psap_dehowling_cfg.dehowling_l.adc_gain_offset=0,
        .psap_type = 3,
        .psap_dac_gain_offset=0,
        .psap_adc_gain_offset=0,
    }
};
static const struct_psap_cfg POSSIBLY_UNUSED hwlimiter_para_50p7k_mode0 = {
    .psap_cfg_l = {
        .psap_total_gain = 811,
        .psap_band_num = 2,
        .psap_band_gain={0x3f8bd79e, 0x08000000},
        .psap_iir_coef[0].iir0.coef_b={0x03c46400, 0x0a8a3bd5, 0x08000000, 0x00000000},
        .psap_iir_coef[0].iir0.coef_a={0x08000000, 0x0a8a3bd5, 0x03c46400, 0x00000000},
        .psap_iir_coef[0].iir1.coef_b={0x03c305c1, 0x0de12c8a, 0x118f7298, 0x08000000},
        .psap_iir_coef[0].iir1.coef_a={0x08000000, 0x118f7298, 0x0de12c8a, 0x03c305c1},
        .psap_cpd_cfg[0]={0x5740, 0x0000, 0x4e02, 0x0000, 0x3b85, 0x0000, 0x7cf7, 0x0309, 0x7ff0, 0x0010, 0x7333, 0x0ccd, 0},
        .psap_limiter_cfg={524287, 0x7cf7, 0x0309, 0x7ff0, 0x0010, 127},
        .psap_dehowling_cfg.dehowling_delay=0,
        .psap_dehowling_cfg.dehowling_l.total_gain=0,
        .psap_dehowling_cfg.dehowling_l.iir_bypass_flag=0,
        .psap_dehowling_cfg.dehowling_l.iir_counter=1,
        .psap_dehowling_cfg.dehowling_l.iir_coef[0].coef_b={0x08000000, 0xf08d9c03, 0x077b49d0},
        .psap_dehowling_cfg.dehowling_l.iir_coef[0].coef_a={0x08000000, 0xf08d9c03, 0x077b49d0},
        .psap_dehowling_cfg.dehowling_l.dac_gain_offset=0,
        .psap_dehowling_cfg.dehowling_l.adc_gain_offset=0,
        .psap_type = 3,
        .psap_dac_gain_offset=0,
        .psap_adc_gain_offset=0,
    }
};

const struct_psap_cfg * hwlimiter_para_list_50p7k[HWLIMITER_PARA_LIST_NUM] = {
    &hwlimiter_para_50p7k_mode0,
};

const struct_psap_cfg * hwlimiter_para_list_48k[HWLIMITER_PARA_LIST_NUM] = {
    &hwlimiter_para_48k_mode0,
};

const struct_psap_cfg * hwlimiter_para_list_44p1k[HWLIMITER_PARA_LIST_NUM] = {
    &hwlimiter_para_44p1k_mode0,
};

static const struct_psap_cfg POSSIBLY_UNUSED PsapFirCoef_50p7k_mode0 = {
    .psap_cfg_l = {
        .psap_total_gain = 723,
        .psap_band_num = 9,
        .psap_band_gain={0, 476222470, 672682118, 534330399, 950188747, 1066129310, 1066129310, 424433723, 0},
        .psap_iir_coef[0].iir0.coef_b={131557370, -265754754, 134217728, 0},
        .psap_iir_coef[0].iir0.coef_a={134217728, -265754754, 131557370, 0},
        .psap_iir_coef[0].iir1.coef_b={-131557370, 397299677, -399959783, 134217728},
        .psap_iir_coef[0].iir1.coef_a={134217728, -399959783, 397299677, -131557370},
        .psap_iir_coef[1].iir0.coef_b={129986488, -264152445, 134217728, 0},
        .psap_iir_coef[1].iir0.coef_a={134217728, -264152445, 129986488, 0},
        .psap_iir_coef[1].iir1.coef_b={-129986488, 394107454, -398337669, 134217728},
        .psap_iir_coef[1].iir1.coef_a={134217728, -398337669, 394107454, -129986488},
        .psap_iir_coef[2].iir0.coef_b={125134130, -259108702, 134217728, 0},
        .psap_iir_coef[2].iir0.coef_a={134217728, -259108702, 125134130, 0},
        .psap_iir_coef[2].iir1.coef_b={-125134129, 384097929, -393171000, 134217728},
        .psap_iir_coef[2].iir1.coef_a={134217728, -393171000, 384097929, -125134129},
        .psap_iir_coef[3].iir0.coef_b={120220377, -253849171, 134217728, 0},
        .psap_iir_coef[3].iir0.coef_a={134217728, -253849171, 120220377, 0},
        .psap_iir_coef[3].iir1.coef_b={-120220366, 373726258, -387683554, 134217728},
        .psap_iir_coef[3].iir1.coef_a={134217728, -387683554, 373726258, -120220366},
        .psap_iir_coef[4].iir0.coef_b={109848832, -242200690, 134217728, 0},
        .psap_iir_coef[4].iir0.coef_a={134217728, -242200690, 109848832, 0},
        .psap_iir_coef[4].iir1.coef_b={-109848632, 351018377, -375156857, 134217728},
        .psap_iir_coef[4].iir1.coef_a={134217728, -375156857, 351018377, -109848632},
        .psap_iir_coef[5].iir0.coef_b={81171724, -205166742, 134217728, 0},
        .psap_iir_coef[5].iir0.coef_a={134217728, -205166742, 81171724, 0},
        .psap_iir_coef[5].iir1.coef_b={-81156770, 281801460, -331721088, 134217728},
        .psap_iir_coef[5].iir1.coef_a={134217728, -331721088, 281801460, -81156770},
        .psap_iir_coef[6].iir0.coef_b={66181540, -181899702, 134217728, 0},
        .psap_iir_coef[6].iir0.coef_a={134217728, -181899702, 66181540, 0},
        .psap_iir_coef[6].iir1.coef_b={-66113394, 241306967, -301500735, 134217728},
        .psap_iir_coef[6].iir1.coef_a={134217728, -301500735, 241306967, -66113394},
        .psap_iir_coef[7].iir0.coef_b={62863906, -176244865, 134217728, 0},
        .psap_iir_coef[7].iir0.coef_a={134217728, -176244865, 62863906, 0},
        .psap_iir_coef[7].iir1.coef_b={-62771443, 231892680, -293809571, 134217728},
        .psap_iir_coef[7].iir1.coef_a={134217728, -293809571, 231892680, -62771443},
        .psap_cpd_cfg[0]={27069, 0, 27069, 0, 10505, -29491, 32689, 79, 32766, 2, 29491, 3277, 0},
        .psap_cpd_cfg[1]={27069, 0, 27069, 0, 10505, -29491, 32689, 79, 32766, 2, 29491, 3277, 0},
        .psap_cpd_cfg[2]={27069, 0, 27069, 0, 10505, -29491, 32689, 79, 32766, 2, 29491, 3277, 0},
        .psap_cpd_cfg[3]={27069, 0, 27069, 0, 10505, -29491, 32689, 79, 32766, 2, 29491, 3277, 0},
        .psap_cpd_cfg[4]={27069, 0, 27069, 0, 10505, -29491, 32689, 79, 32766, 2, 29491, 3277, 0},
        .psap_cpd_cfg[5]={27069, 0, 27069, 0, 10505, -29491, 32689, 79, 32766, 2, 29491, 3277, 0},
        .psap_cpd_cfg[6]={27069, 0, 27069, 0, 10505, -29491, 32689, 79, 32766, 2, 29491, 3277, 0},
        .psap_cpd_cfg[7]={27069, 0, 27069, 0, 10505, -29491, 32689, 79, 32766, 2, 29491, 3277, 0},
        .psap_limiter_cfg={524287, 31991, 777, 32752, 16, 0},
        .psap_dac_gain_offset=0,
        .psap_adc_gain_offset=-12,
    }

};

const struct_psap_cfg * psap_coef_list_50p7k[PSAP_COEF_LIST_NUM] = {
    &PsapFirCoef_50p7k_mode0,
};

const struct_psap_cfg * psap_coef_list_48k[PSAP_COEF_LIST_NUM] = {
    &PsapFirCoef_50p7k_mode0,
};

const struct_psap_cfg * psap_coef_list_44p1k[PSAP_COEF_LIST_NUM] = {
    &PsapFirCoef_50p7k_mode0,
};
