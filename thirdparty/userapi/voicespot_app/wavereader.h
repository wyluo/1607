#ifndef WAVEREADER_H
#define WAVEREADER_H

#include <stdint.h>

struct WaveReader
{
    uint32_t head; /* 1st element */
    uint32_t size;
    float *buf;
};

#ifdef __cplusplus
extern "C" {
#endif

void wavereader_create(struct WaveReader *st, float *waveform, uint32_t size);

void wavereader_reset(struct WaveReader *st);

int32_t wavereader_read(struct WaveReader *st, float *data, uint32_t len);

int32_t wavereader_read2(struct WaveReader *st, float *data, uint32_t len, int stride);

#ifdef __cplusplus
}
#endif

#endif