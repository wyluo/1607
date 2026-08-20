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

#ifndef __EAUDIO_RESAMPLE_H__
#define __EAUDIO_RESAMPLE_H__

#include "eaudio_defines.h"

#if defined(__cplusplus)
extern "C" {
#endif

void *eaudio_resample_get_coef(eaudio_channel_num_t channel_num, eaudio_bits_t bits,
        eaudio_samplerate_t sample_rate_src, eaudio_samplerate_t sample_rate_dst);

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_RESAMPLE_H__ */