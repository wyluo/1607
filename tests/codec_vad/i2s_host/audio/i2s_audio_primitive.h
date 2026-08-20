/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifndef __I2S_AUDIO_PRIMITIVE_H__
#define __I2S_AUDIO_PRIMITIVE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef void (*AUD_STREAM_MEMCPY_HDLR_T)(uint8_t *d, uint8_t *s, uint32_t samp_num);

void audio_data_gen(uint8_t *buf, uint32_t samp_rate, uint32_t samp_size, uint32_t chan_num, uint32_t samp_num);
void audio_data_dump(uint8_t *buf, uint32_t samp_size, uint32_t chan_num, uint32_t samp_num);

void memcpy_24bit_1ch_to_16bit_8ch_h8_l16(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_32bit_1ch_to_16bit_8ch_h16_l16(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_32bit_1ch_to_16bit_8ch_l16_h16(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_16bit_1ch_to_16bit_8ch(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_16bit_1ch_to_16bit_4ch(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_16bit_1ch_to_16bit_2ch(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_32bit_1ch_to_32bit_8ch(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_32bit_1ch_to_32bit_4ch(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_32bit_1ch_to_32bit_2ch(uint8_t *d, uint8_t *s, uint32_t samp_num);

void memcpy_16bit_1ch_mono_to_16bit_2ch_stereo(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_32bit_1ch_mono_to_32bit_2ch_stereo(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_24bit_1ch_mono_to_h24_32bit_2ch_stereo(uint8_t *d, uint8_t *s, uint32_t samp_num);
void memcpy_24bit_1ch_mono_to_l24_32bit_2ch_stereo(uint8_t *d, uint8_t *s, uint32_t samp_num);
#ifdef __cplusplus
}
#endif

#endif
