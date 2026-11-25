#ifndef STFT_H
#define STFT_H

#include <stdint.h>

typedef struct
{
    uint32_t block_size;
    uint32_t nfft;
    void *fft_lookup;
    float *window;
    uint8_t *work_buf;
    uint32_t work_buf_len;
} stft_instance;

void stft(void *fft_lookup, int16_t *in, uint32_t block_size, uint32_t stride, int16_t *inbuf, float *window, float *ft, uint32_t nfft, uint8_t *work_buf, uint32_t work_buf_len);

void stft_f32(void *fft_lookup, float *in, uint32_t block_size, uint32_t stride, float *inbuf, float *window, float *ft, uint32_t nfft, uint8_t *work_buf, uint32_t work_buf_len);

uint32_t stft_needed_size(uint32_t nfft);

void istft(void *fft_lookup, int16_t *out, uint32_t block_size, uint32_t stride, float *outbuf, float *window, float *ft, uint32_t nfft, uint8_t *work_buf, uint32_t work_buf_len);

void istft_f32(void *fft_lookup, float *out, uint32_t block_size, uint32_t stride, float *outbuf, float *window, float *ft, uint32_t nfft, uint8_t *work_buf, uint32_t work_buf_len);

int32_t stft_init_v2(stft_instance *S, uint32_t block_size, uint32_t nfft, void *fft_lookup, float *window, uint8_t *work_buf, uint32_t work_buf_len);

void stft_v2(stft_instance *S, int16_t *in, uint32_t stride, int16_t *inbuf, float *ft);

void stft_v2_f32(stft_instance *S, float *in, uint32_t stride, float *inbuf, float *ft);

void istft_v2(stft_instance *S, int16_t *out, uint32_t stride, float *outbuf, float *ft);

void istft_v2_f32(stft_instance *S, float *out, uint32_t stride, float *outbuf, float *ft);

#endif