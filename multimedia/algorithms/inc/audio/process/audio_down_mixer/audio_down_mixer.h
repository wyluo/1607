/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#ifndef __AUDIO_DOWN_MIXER_H__
#define __AUDIO_DOWN_MIXER_H__

#ifdef __cplusplus
extern "C" {
#endif

#define ADM_CH_NUM            8   // 7.1 is 8 || 5.1 is 6
#define ADM_OUT_CH_NUM        2
#define ADM_FRAME_SIZE        48

#define ADM_SAMPLE_RATE             48000
#define ADM_SAMPLE_BITS             16
#define ADM_SAMPLE_SIZE             2

#define ADM_STEREO_CHANNEL          2
#define ADM_STEREO_CHANNEL_LEFT     0
#define ADM_STEREO_CHANNEL_RIGHT    1

typedef enum {
    ADM_LEFT = 0,
    ADM_LOW_FREQ_EFFECTS,
    ADM_CENTER,
    ADM_RIGHT,
    ADM_LEFT_SURROUND,
    ADM_RIGHT_SURROUND,
    ADM_BACK_SURROUND_LEFT,
    ADM_BACK_SURROUND_RIGHT,
    ADM_CHANNEL_NUM
} ADM_CHANNEL_EN;

#ifdef AUDIO_DOWN_MIXER_PROC_V2
typedef struct
{
    int32_t enable;
    int32_t sample_rate;
    int32_t frame_size;
    int32_t sample_bits;
    int32_t stereo_channel_role;

    int16_t * pcm_buf;
    int16_t * pcm_buf_backup;

    //int16_t * fir_coeff_buf;
} AudioDownMixerState;
#else
typedef struct
{
    int32_t enable;
    int32_t sample_rate;
    int32_t frame_size;
    int32_t sample_bits;
    int32_t stereo_channel_role;

    float *pcm_buf;
    float *fir_coeff_buf;
} AudioDownMixerState;
#endif

AudioDownMixerState *audio_down_mixer_create(int32_t sample_rate, int32_t frame_size, int32_t sample_bits, int32_t role);

int32_t audio_down_mixer_process(AudioDownMixerState *st, int16_t *input_pcm, int16_t *output_pcm, int32_t pcm_len, int32_t ch_num);

int32_t audio_down_mixer_destroy(AudioDownMixerState *st);

#ifdef __cplusplus
}
#endif

#endif
