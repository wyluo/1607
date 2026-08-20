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

#ifndef __EAUDIO_RESAMPLER_H__
#define __EAUDIO_RESAMPLER_H__

#include "eaudio_defines.h"
#include "eaudio_buffer.h"

#if defined(__cplusplus)
extern "C" {
#endif

typedef struct eaudio_resampler {
    char idle;
    void *handle;
    eaudio_format_t src_format;
    eaudio_format_t dst_format;
    unsigned char *resample_buff;
    unsigned int resample_buff_len;
} eaudio_resampler_t;

int eaudio_resampler_init(void);
eaudio_resampler_t *eaudio_resampler_alloc(eaudio_channel_num_t channel_num, eaudio_bits_t bits,
                      eaudio_samplerate_t sample_rate_src, eaudio_samplerate_t sample_rate_dst);
void eaudio_resampler_free(eaudio_resampler_t *resampler);
int eaudio_resampler_process(eaudio_resampler_t *resampler, const short *data_in,
    unsigned int data_in_len, short *data_out, unsigned int data_out_len, short *real_in_len, short *real_out_len);

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_RESAMPLER_H__ */