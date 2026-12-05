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

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_codec)
#include "cmsis.h"
#include "hal_trace.h"
#include "anc_process.h"
#include "anc_internal.h"

static struct CODEC_T * const codec = (struct CODEC_T *)CODEC_BASE;

/* ===== limiter coefficients (module-private) ===== */

#define SPKCALIB_LIMITER_ATT_TIME (13.42f) // ms
#define SPKCALIB_LIMITER_RELEASE (10) // ms

#define SPKCALIB_LIMITER_ATT_B1 (134217728/(uint32_t)(SPKCALIB_LIMITER_ATT_TIME*100))
#define SPKCALIB_LIMITER_ATT_A1 (134217728 -SPKCALIB_LIMITER_ATT_B1)

#define SPKCALIB_LIMITER_RELEASE_B1 (134217728/(uint32_t)(SPKCALIB_LIMITER_RELEASE*100))
#define SPKCALIB_LIMITER_RELEASE_A1 (134217728-SPKCALIB_LIMITER_RELEASE_B1)

static const anc_iir_coefs iir_coef_limiter_attack_spkcalib = {
    .coef_b = {0,    SPKCALIB_LIMITER_ATT_B1,     0},
    .coef_a = {134217728,    -SPKCALIB_LIMITER_ATT_A1,     0},
};
static const anc_iir_coefs iir_coef_limiter_release_spkcalib = {
    .coef_b = {0,    SPKCALIB_LIMITER_RELEASE_B1,     0},
    .coef_a = {134217728,    -SPKCALIB_LIMITER_RELEASE_A1,     0},
};

/* ===== open/close post hooks (wired in anc_type_configs[]) ===== */

void anc_spkcalib_open_post(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    anc_type_config_t *cfg = anc_get_type_config(anc_type);

    if (cfg == NULL || !(map & AUD_CHANNEL_MAP_CH0)) {
        return;
    }

    //set the TT gain;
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
        cfg->old_item_l->iir_counter = IIR_SPKCALIB_COUNTER;
        cfg->old_item_l->iir_bypass_flag = 0;
    }

    // SPKCALIB borrows IIR2 (FF_R): override limiter coefs with SPKCALIB's
    // own, so FF_R's _old cache is never polluted. The iir desc group is
    // reached via the type config, no direct reference to ff_desc_group.
    if (cfg->iir_init_common_l != NULL && cfg->iir_desc_l != NULL) {
        anc_iir_init_common_desc_t common_override = *cfg->iir_init_common_l;
        common_override.limiter_attack = &iir_coef_limiter_attack_spkcalib;
        common_override.limiter_release = &iir_coef_limiter_release_spkcalib;
        common_override.limiter_attack_old = NULL;
        common_override.limiter_release_old = NULL;
        anc_iir_init_common_desc(&common_override, cfg->iir_desc_l, &cfg->runtime_cfg);
    }

    codec->REG_33C |= CODEC_CODEC_TWS_ANC_EQ;
}

void anc_spkcalib_close_post(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map)
{
    (void)anc_type;

    if (!(map & AUD_CHANNEL_MAP_CH0)) {
        return;
    }

    //disable iir 1.
    codec->REG_33C &= ~CODEC_CODEC_TWS_ANC_EQ;
}

/* ===== public config API (declared in anc_process.h) ===== */

int anc_set_spkcalib_cfg(const struct_spkcalib_cfg *cfg)
{
    uint32_t lock;
    anc_type_config_t *config;

    TRACE(1, "%s:spkcalib", __func__);

    if (cfg == NULL) {
        TRACE(1, "%s: cfg is null", __func__);
        return ANC_OTHER_ERR;
    }

    config = anc_get_type_config(ANC_SPKCALIB);
    if (config == NULL || config->open_flag == NULL || *(config->open_flag) == 0) {
        TRACE(1, "%s: spkcalib not opened", __func__);
        return ANC_OTHER_ERR;
    }

    lock = int_lock();

    bool spkcal_using_flag = *(config->using_flag);

    *(config->cfg_new_l) = cfg->spkcalib_cfg_l;

    if (*(config->using_flag) == 0) {
        *(config->using_flag) = 1;
        *(config->reserve_flag) = 0;
        *(config->cfg_l) = *(config->cfg_new_l);
    } else {
        *(config->reserve_flag) = 1;
    }

    int_unlock(lock);

    if (spkcal_using_flag == 0) {
        anc_set_cfg_internal((const struct_anc_cfg *)config->cfg_base, ANC_SPKCALIB);
    }

    return 0;
}
