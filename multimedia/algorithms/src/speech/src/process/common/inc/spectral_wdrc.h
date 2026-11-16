#ifndef SPECTRAL_WDRC_H
#define SPECTRAL_WDRC_H

#include <stdint.h>
#include "wdrc.h"
#include "custom_allocator.h"

#define MAX_SPECTRAL_BAND_NUM (4)

typedef struct
{
    uint32_t band_num;
    uint32_t freqs[MAX_SPECTRAL_BAND_NUM - 1];
} SpectralWdrcConfig;

typedef struct
{
    custom_allocator *allocator;

    uint32_t nfft;
    float win_rms;
    uint32_t band_num;
    uint32_t *freqs_idx;
} SpectralWdrcState;

#ifdef __cplusplus
extern "C" {
#endif

SpectralWdrcState *spectral_wdrc_create(uint32_t sample_rate, float *win, bool half_win, uint32_t nfft, SpectralWdrcConfig *cfg, custom_allocator *allocator);

void spectral_wdrc_destroy(SpectralWdrcState *st);

int32_t spectral_wdrc_process(SpectralWdrcState *st, float *ft, uint32_t nfft, wdrc_config *cfg);

#ifdef __cplusplus
}
#endif

#endif
