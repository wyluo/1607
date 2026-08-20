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

#include "eaudio.h"
#include "eaudio_defines.h"
#include "eaudio_resampler.h"
#include "eaudio_resample.h"

#include "audio_resample_ex.h"
#include "resample_coef.h"

#define EAUDIO_RESAMPLER_BUFF_SIZE (1024)
#define EAUDIO_RESAMPLER_NUM    (EAUDIO_STREAM_NUM*EAUDIO_STREAM_TRACK_NUM_PER_STREAM)

static eaudio_resampler_t resamplers[EAUDIO_RESAMPLER_NUM];
static unsigned char resample_buff[EAUDIO_RESAMPLER_NUM][EAUDIO_RESAMPLER_BUFF_SIZE];

int eaudio_resampler_init(void)
{
    int i = 0;
    for (i = 0; i < EAUDIO_RESAMPLER_NUM; ++i) {
        resamplers[i].idle   = 1;
        resamplers[i].handle = NULL;
        resamplers[i].resample_buff     = resample_buff[i];
        resamplers[i].resample_buff_len = EAUDIO_RESAMPLER_BUFF_SIZE;
    }

    return 0;
}

eaudio_resampler_t *eaudio_resampler_alloc(eaudio_channel_num_t channel_num, eaudio_bits_t bits,
                      eaudio_samplerate_t sample_rate_src, eaudio_samplerate_t sample_rate_dst)
{
    int ret = 0, i = 0;
    struct RESAMPLE_CFG_T cfg;
    unsigned int resample_buf_len = 0;
    unsigned char *resample_buf = NULL;
    eaudio_resampler_t *resampler = NULL;

    for (i = 0; i < EAUDIO_RESAMPLER_NUM; ++i) {
        if (resamplers[i].idle) {
            resampler = &resamplers[i];
            resampler->idle = 0;
            break;
        }
    }

    if (resampler != NULL) {
        resampler->src_format.bits = bits;
        resampler->src_format.channel_num = channel_num;
        resampler->src_format.sample_rate = sample_rate_src;

        resampler->dst_format.bits = bits;
        resampler->dst_format.channel_num = channel_num;
        resampler->dst_format.sample_rate = sample_rate_dst;

        resample_buf     = resampler->resample_buff;
        resample_buf_len = resampler->resample_buff_len;

        cfg.bits  = bits;
        cfg.chans = channel_num;
        cfg.buf   = resample_buf;
        cfg.size  = resample_buf_len;
        cfg.coef  = eaudio_resample_get_coef(channel_num, bits, sample_rate_src, sample_rate_dst);
        cfg.ratio_step = (float)sample_rate_src / sample_rate_dst;
        ret = audio_resample_ex_open(&cfg, &resampler->handle);
        if (ret != 0) {
            EAUDIO_LOGD("eaudio_resampler_alloc:error,open resample failed,error=%d", ret);

            eaudio_resampler_free(resampler);
            return NULL;
        }
        else
        {
            return resampler;
        }
    }
    else {
        EAUDIO_LOGD("eaudio_resampler_alloc:error,alloc resampler failed,error");
    }

    return NULL;
}

void eaudio_resampler_free(eaudio_resampler_t *resampler)
{
    if (resampler != NULL) {
        resampler->idle = 1;
        audio_resample_ex_close(resampler->handle);
    }
}

int eaudio_resampler_process(eaudio_resampler_t *resampler, const short *data_in,
    unsigned int data_in_len, short *data_out, unsigned int data_out_len, short *real_in_len, short *real_out_len)
{
    int ret = 0;
    unsigned int in_size, out_size;
    RESAMPLE_ID resample_id = resampler->handle;

    struct RESAMPLE_IO_BUF_T io_static;
    struct RESAMPLE_IO_BUF_T *io = &io_static;

    io->out_cyclic_start = NULL;
    io->out_cyclic_end = NULL;
    io->in_size  = data_in_len;
    io->in       = data_in;
    io->out      = data_out;
    io->out_size = data_out_len;
    ret = audio_resample_ex_run(resample_id, io, &in_size, &out_size);

    EAUDIO_ASSERT(ret == RESAMPLE_STATUS_OUT_FULL || ret == RESAMPLE_STATUS_IN_EMPTY ||
               ret == RESAMPLE_STATUS_DONE, "eaudio_resampler_process:error,audio_resample_ex_run:ret=%d", ret);

    *real_in_len  = in_size;
    *real_out_len = out_size;

    return 0;
}