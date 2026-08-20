#ifndef __I2S_MISC_H__
#define __I2S_MISC_H__
#include "i2s_audio.h"

void audio_tdm_raw_data_dump(const char *s, uint32_t samp_size,
    uint32_t chan_num, uint8_t *buf, uint32_t len,
    uint32_t fpos, uint32_t fnum, bool all_chan, uint32_t mask);

void dump_stream_info(struct i2s_aud_stream_info_t *c, bool up);

void tdm_slot_mcopy_32b_4ch_from_adc_32b_4ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num);

void tdm_slot_mcopy_32b_4ch_from_adc_24b_4ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num);

void tdm_slot_mcopy_32b_4ch_from_adc_32b_3ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num);

void tdm_slot_mcopy_32b_4ch_from_adc_24b_3ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num);

void tdm_slot_mcopy_32b_4ch_from_adc_32b_2ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num);

void tdm_slot_mcopy_32b_4ch_from_adc_24b_2ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num);

void audio_memcpy_to_i32_stereo_from_i32_stereo_4ch(uint8_t *src, uint8_t *dst, int count);
void audio_memcpy_to_l24_i32_stereo_from_h24_i32_stereo_4ch(uint8_t *src, uint8_t *dst, int count);
void audio_memcpy_to_l24_i32_mono_from_h24_i32_stereo_4ch(uint8_t *src, uint8_t *dst, int count);
void audio_memcpy_to_i32_mono_from_i32_stereo_4ch(uint8_t *src, uint8_t *dst, int count);

#endif

