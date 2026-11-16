#ifndef FIXED_BEAMFORMING_H
#define FIXED_BEAMFORMING_H

#include <stdint.h>
#include "custom_allocator.h"

typedef struct
{
    custom_allocator *allocator;

    int32_t sample_rate;
    int32_t nfft;
    int32_t ps_size;

    int32_t min_idx;
    int32_t max_idx;

    float *H;
} FixedBFState;

typedef struct
{
    float dist;
    int32_t min_frequency;
    int32_t max_frequency;
} FixedBFConfig;

#ifdef __cplusplus
extern "C" {
#endif

FixedBFState *fixed_bf_create(int32_t sample_rate, int32_t nfft, custom_allocator *allocator);

void fixed_bf_set_config(FixedBFState *st, const FixedBFConfig *cfg);

void fixed_bf_destroy(FixedBFState *st);

void fixed_bf_process(FixedBFState *st, float *ftF, float *ftR, float *ftOut, uint32_t nfft);

#ifdef __cplusplus
}
#endif

#endif
