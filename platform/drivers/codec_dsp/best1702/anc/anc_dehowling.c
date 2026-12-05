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

#include <stdio.h>
#include <string.h>
#include <stddef.h>

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_codec)
#include "cmsis.h"
#include "hal_trace.h"
#include "anc_process.h"
#include "anc_internal.h"

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;

#define PSAP_DEHOWLING_FIR_LEN (128)
#define FIR_DEHOWLING_ORDERS   (220)

#define PSAP_DEHOWLING_LIMITER_ATT_TIME (13.42f) // ms
#define PSAP_DEHOWLING_LIMITER_RELEASE_TIME (10) // ms

#define PSAP_DEHOWLING_LIMITER_ATT_B1 (134217728/(uint32_t)(PSAP_DEHOWLING_LIMITER_ATT_TIME*100))
#define PSAP_DEHOWLING_LIMITER_ATT_A1 (134217728 -PSAP_DEHOWLING_LIMITER_ATT_B1)

#define PSAP_DEHOWLING_LIMITER_RELEASE_B1 (134217728/(uint32_t)(PSAP_DEHOWLING_LIMITER_RELEASE_TIME*100))
#define PSAP_DEHOWLING_LIMITER_RELEASE_A1 (134217728-PSAP_DEHOWLING_LIMITER_RELEASE_B1)

static const anc_iir_coefs   iir_coef_limiter_attack_psap_dehowling = {
    .coef_b = {0,    PSAP_DEHOWLING_LIMITER_ATT_B1,     0},
    .coef_a = {134217728,    -PSAP_DEHOWLING_LIMITER_ATT_A1,     0},
};
static const anc_iir_coefs   iir_coef_limiter_release_psap_dehowling = {
    .coef_b = {0,    PSAP_DEHOWLING_LIMITER_RELEASE_B1,     0},
    .coef_a = {134217728,    -PSAP_DEHOWLING_LIMITER_RELEASE_A1,     0},
};

static const int32_t POSSIBLY_UNUSED fir_dehowling_coef_linear[FIR_DEHOWLING_ORDERS] = {
    32767 * 256,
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
static int32_t dehowling_fir_delay = 0;

static void anc_dehowling_set_fir_delay(int32_t delay)
{
    if (delay < 0 || delay >= PSAP_DEHOWLING_FIR_LEN) {
        return;
    }
    if (dehowling_fir_delay == delay) {
        return;
    }
    TRACE(1, "%s: new delay:%d", __func__, delay);
    codec->REG_400 &= ~CODEC_PSAP_DEHOWL_FIR_EN_CH0;
    dehowling_fir_delay = delay;
    int order = GET_BITFIELD(codec->REG_120, CODEC_FIR_ORDER_CH3);
    for (int i = 0; i < order; i++) {
        ANC_FIR3_COEFS[i] = 0;
    }
    ANC_FIR3_COEFS[dehowling_fir_delay] = 32767 * 256;
    codec->REG_400 |= CODEC_PSAP_DEHOWL_FIR_EN_CH0;
}

void anc_dehowling_pre_set_cfg(const void *cfg)
{
    if (cfg == NULL) {
        TRACE(1, "%s: cfg is null", __func__);
        return;
    }

    anc_dehowling_set_fir_delay(((const dehowling_config *)cfg)->dehowling_delay);
}

void anc_dehowling_open_post(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    anc_type_config_t *cfg = anc_get_type_config(anc_type);

    if (cfg == NULL || !(map & AUD_CHANNEL_MAP_CH0)) {
        return;
    }

    //set the DEHOWLING gain;
    if (cfg->ramp_gain_l) {
        *cfg->ramp_gain_l = 512;
    }
    if (cfg->ramp_coef_l) {
        *cfg->ramp_coef_l = 0;
    }

    if (cfg->old_item_l) {
        for (int i = 0; i < IIR_COUNTER; i++) {
            cfg->old_item_l->iir_coef[i].coef_a[0] = 0;
            cfg->old_item_l->iir_coef[i].coef_a[1] = 0;
            cfg->old_item_l->iir_coef[i].coef_a[2] = 0;
            cfg->old_item_l->iir_coef[i].coef_b[0] = 0;
            cfg->old_item_l->iir_coef[i].coef_b[1] = 0;
            cfg->old_item_l->iir_coef[i].coef_b[2] = 0;
        }

        cfg->old_item_l->total_gain = 512;
        cfg->old_item_l->iir_counter = IIR_PSAP_DEHOWLING_COUNTER;
        cfg->old_item_l->iir_bypass_flag = 0;
    }

    // DEHOWLING borrows IIR3, override limiter coefs with PSAP_DEHOWLING's own.
    // The IIR desc group is reached via the type config, no direct reference
    // to tt_desc_group.
    if (cfg->iir_init_common_l != NULL && cfg->iir_desc_l != NULL) {
        anc_iir_init_common_desc_t common_override = *cfg->iir_init_common_l;
        common_override.limiter_attack = &iir_coef_limiter_attack_psap_dehowling;
        common_override.limiter_release = &iir_coef_limiter_release_psap_dehowling;
        common_override.limiter_attack_old = NULL;
        common_override.limiter_release_old = NULL;
        anc_iir_init_common_desc(&common_override, cfg->iir_desc_l, &cfg->runtime_cfg);
    }

    //setting the TT FIR filters;
    codec->REG_110 &= ~CODEC_STREAM0_FIR1_CH1;
    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH1;
    codec->REG_110 = SET_BITFIELD(codec->REG_110, CODEC_FIR_ORDER_CH1, FIR_DEHOWLING_ORDERS);

    //TT left ch FIR sample clear
    for (int i = 0; i < 512; i++) {
        ANC_FIR1_SAMPLE[i] = 0;
    }

    //for downsample; (feedforward left ch FIR coefs settings)
    for (int i = 0; i < FIR_DEHOWLING_ORDERS; i++) {
        ANC_FIR1_COEFS[i] = fir_dehowling_coef_minimun[i];
    }
    //ANC_FIR1_COEFS[0]=32767*256;

    codec->REG_114 = SET_BITFIELD(codec->REG_114, CODEC_FIR_GAIN_SEL_CH1, 6);

    //setting the MC FIR filters;
    codec->REG_120 &= ~CODEC_STREAM0_FIR1_CH3;
    codec->REG_100 |= CODEC_FIR_STREAM_ENABLE_CH3;
    codec->REG_120 = SET_BITFIELD(codec->REG_120, CODEC_FIR_ORDER_CH3, PSAP_DEHOWLING_FIR_LEN);

    //enable fir delay.
    codec->REG_400 &= ~CODEC_PSAP_DEHOWL_FIR_EN_CH0;

    //for  delay(MC left ch FIR sample clear)
    for (int i = 0; i < 512; i++) {
        ANC_FIR3_SAMPLE[i] = 0;
    }

    //mc left ch FIR coefs settings
    for (int i = 0; i < PSAP_DEHOWLING_FIR_LEN; i++) {
        ANC_FIR3_COEFS[i] = 0;
    }
    ANC_FIR3_COEFS[0] = 32767 * 256;

    //enable fir delay.
    codec->REG_400 |= CODEC_PSAP_DEHOWL_FIR_EN_CH0;
    dehowling_fir_delay = 0;
    codec->REG_124 = SET_BITFIELD(codec->REG_124, CODEC_FIR_GAIN_SEL_CH3, 6);

    //enable dehowling.
    codec->REG_400 &= ~CODEC_PSAP_DEHOWL_ENABLE;
}

void anc_dehowling_close_post(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    anc_type_config_t *cfg = anc_get_type_config(anc_type);

    if (cfg == NULL || !(map & AUD_CHANNEL_MAP_CH0)) {
        return;
    }

    if (cfg->ramp_gain_l) {
        *cfg->ramp_gain_l = 0;
    }
    if (cfg->max_gain_l) {
        *cfg->max_gain_l = 0;
    }
    dehowling_fir_delay = 0;
    codec->REG_400 &= ~CODEC_PSAP_DEHOWL_FIR_EN_CH0;
    codec->REG_400 &= ~CODEC_PSAP_DEHOWL_ENABLE;
}

int anc_set_dehowling_cfg(const dehowling_config *cfg)
{
    uint32_t lock;

    TRACE(1,"%s:dehowling", __func__);

    if (cfg == NULL) {
        TRACE(1,"%s: cfg is null", __func__);
        return ANC_OTHER_ERR;
    }

    anc_type_config_t *config = anc_get_type_config(ANC_DEHOWLING);

    if (config == NULL || config->open_flag == NULL || *(config->open_flag) == 0){
        TRACE(1,"%s: dehowling not opened", __func__);
        return ANC_OTHER_ERR;
    }

    lock = int_lock();

    bool psap_using_flag = *(config->using_flag);

    dehowling_config *cfg_new = (dehowling_config *)
        ((char *)config->cfg_new_l - offsetof(dehowling_config, dehowling_l));
    dehowling_config *cfg_cur = (dehowling_config *)config->cfg_base;

    *cfg_new = *cfg;

    if (*(config->using_flag) == 0){
        *(config->using_flag) = 1;
        *(config->reserve_flag) = 0;
        *cfg_cur = *cfg_new;
    }else{
        *(config->reserve_flag) = 1;
    }

    int_unlock(lock);

    if (psap_using_flag == 0){
        anc_set_cfg_internal((const struct_anc_cfg *)config->cfg_base, ANC_DEHOWLING);
    }

    return 0;
}
