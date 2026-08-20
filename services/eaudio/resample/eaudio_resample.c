/**************************************[*************************************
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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eaudio_defines.h"
#include "eaudio_resample.h"

#include "audio_resample_ex.h"
#include "resample_coef.h"

static const int16_t filter_any_up256_len64[] = {
    #include "resample_any_up256_filter64.txt"
};
const struct RESAMPLE_COEF_T resample_coef_any_up256_len64 = {
    .upsample_factor = 256,
    .downsample_factor = 0,
    .phase_coef_num = 64,
    .total_coef_num = ARRAY_SIZE(filter_any_up256_len64),
    .coef_group = filter_any_up256_len64,
};

void *eaudio_resample_get_coef(eaudio_channel_num_t channel_num, eaudio_bits_t bits,
        eaudio_samplerate_t sample_rate_src, eaudio_samplerate_t sample_rate_dst)
{
    return (void *)&resample_coef_any_up256_len64;
}