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
#include "plat_types.h"
#include "anc_process.h"
#include "psap_process.h"
#include "hal_trace.h"

#define ANC_DEFAULT_SMOOTH_TIME_MS      (500)

WEAK int32_t anc_fir_set_gain(int32_t gain_db)
{
    TRACE(1, "%s, WEAK function !!! gain_db(%d)", __func__, gain_db);

    return -1;
}

WEAK int32_t psap_ramp_get_time(void)
{
    TRACE(0, "%s, WEAK function !!!", __func__);

    return ANC_DEFAULT_SMOOTH_TIME_MS;
}

WEAK int32_t anc_ramp_get_time(void)
{
    TRACE(0, "%s, WEAK function !!!", __func__);

    return ANC_DEFAULT_SMOOTH_TIME_MS;
}

WEAK int32_t anc_hw_notch_set_status(bool flag)
{
    TRACE(1, "%s, WEAK function !!! flag(%d)", __func__, flag);

    return 0;
}

WEAK int32_t anc_fir_set_status(bool flag)
{
    TRACE(1, "%s, WEAK function !!! flag(%d)", __func__, flag);

    return 0;
}

WEAK int32_t psap_hw_notch_set_status(bool flag)
{
    TRACE(1, "%s, WEAK function !!! flag(%d)", __func__, flag);

    return 0;
}

WEAK int32_t anc_ramp_set_time(uint32_t ms)
{
    TRACE(1, "%s, WEAK function !!! ms(%u)", __func__, ms);

    return 0;
}

WEAK int32_t psap_ramp_set_time(uint32_t ms)
{
    TRACE(1, "%s, WEAK function !!! ms(%u)", __func__, ms);

    return 0;
}

WEAK int32_t anc_process_set_cfg(const anc_process_cfg *temp_anc_cfg)
{
    TRACE(0, "%s, WEAK function !!!", __func__);

    return 0;
}

WEAK int32_t anc_enable_iir_fade(enum ANC_TYPE_T type, enum AUD_CHANNEL_MAP_T map, bool en)
{
    TRACE(3, "%s, WEAK function !!! type(%d) map(0x%x) en(%d)", __func__, type, map, en);

    return 0;
}

WEAK int anc_howling_check_data_select(ANC_HOWLING_DATA_SEL sel)
{
    TRACE(1, "%s, WEAK function !!! sel(%d)", __func__, sel);

    return 0;
}

WEAK int32_t anc_fir_ramp_set_time(uint32_t ms)
{
    TRACE(1, "%s, WEAK function !!! ms(%u)", __func__, ms);

    return 0;
}

WEAK int anc_howling_check_set_default_data(void)
{
    TRACE(0, "%s, WEAK function !!!", __func__);

    return 0;
}

WEAK int anc_howling_check_set_status(bool flag)
{
    TRACE(1, "%s, WEAK function !!! flag(%d)", __func__, flag);

    return 0;
}

WEAK int anc_howling_check_set_2ch_mode(bool en)
{
    TRACE(1, "%s, WEAK function !!! en(%d)", __func__, en);

    return 0;
}

WEAK int32_t anc_mixed_limiter_set_status(bool flag)
{
    TRACE(1, "%s, WEAK function !!! flag(%d)", __func__, flag);

    return 0;
}

WEAK void anc_tt_pass_mc_enable(bool en)
{
    TRACE(1, "%s, WEAK function !!! en(%d)", __func__, en);
}
