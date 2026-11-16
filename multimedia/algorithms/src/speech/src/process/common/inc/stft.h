#ifndef STFT_H
#define STFT_H

#include <stdint.h>

void stft(void *fft_lookup, int16_t *in, uint32_t block_size, uint32_t stride, int16_t *inbuf, float *window, float *ft, uint32_t nfft, uint8_t *work_buf, uint32_t work_buf_len);

void stft_f32(void *fft_lookup, float *in, uint32_t block_size, uint32_t stride, float *inbuf, float *window, float *ft, uint32_t nfft, uint8_t *work_buf, uint32_t work_buf_len);

uint32_t stft_needed_size(uint32_t nfft);

void istft(void *fft_lookup, int16_t *out, uint32_t block_size, uint32_t stride, float *outbuf, float *window, float *ft, uint32_t nfft, uint8_t *work_buf, uint32_t work_buf_len);;

void istft_f32(void *fft_lookup, float *out, uint32_t block_size, uint32_t stride, float *outbuf, float *window, float *ft, uint32_t nfft, uint8_t *work_buf, uint32_t work_buf_len);

#endif