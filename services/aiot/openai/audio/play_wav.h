#ifndef _PLAY_WAV_H_
#define _PLAY_WAV_H_

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */

#include <stdint.h>

struct wav_header {
    uint32_t riff_id;
    uint32_t riff_sz;
    uint32_t riff_fmt;
    uint32_t fmt_id;
    uint32_t fmt_sz;
    uint16_t audio_format;
    uint16_t num_channels;
    uint32_t sample_rate;
    uint32_t byte_rate;
    uint16_t block_align;
    uint16_t bits_per_sample;
    uint32_t data_id;
    uint32_t data_sz;
};

int openai_pcm2wav(int samplerate, int channels, int bits, uint8_t *pcm_buffer, int pcm_buffer_len, uint8_t *wav_buffer, int wav_buffer_len);
int openai_play_wav(uint8_t *wav_buffer, int wav_buffer_len);
int openai_play_wav_async(uint8_t *wav_buffer, int wav_buffer_len);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif  // _PLAY_WAV_H_