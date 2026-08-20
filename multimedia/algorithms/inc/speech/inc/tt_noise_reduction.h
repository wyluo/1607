#ifndef TT_NOISE_REDUCTION_H
#define TT_NOISE_REDUCTION_H

#include <stdint.h>
#include "custom_allocator.h"
#include "aud_section.h"

#define MAX_TT_BLOCK_SIZE  (80)

typedef struct
{
    float alpha;
    int32_t denoise_dB[2];
    float noise_psd_dB[MAX_TT_BLOCK_SIZE + 1];
    int32_t start_freq;
    int32_t end_freq;
} TtNsConfig;

struct TtNsState_;

typedef struct TtNsState_ TtNsState;

typedef int32_t (*tt_ns_callback)(float *coeffs, uint32_t num,  enum AUD_CHANNEL_MAP_T map);

TtNsState *tt_ns_create(int32_t sample_rate, int32_t block_size, uint8_t mode, TtNsConfig *cfg, custom_allocator *allocator);

void tt_ns_destroy(TtNsState *st);

void tt_ns_process(TtNsState *st, float *pcm_buf, uint32_t pcm_len, tt_ns_callback cb, enum AUD_CHANNEL_MAP_T map);

void tt_ns_process_q23(TtNsState *st, int32_t *pcm_buf, uint32_t pcm_len, tt_ns_callback cb, enum AUD_CHANNEL_MAP_T map);

void tt_ns_set_cfg(TtNsState *st, TtNsConfig *cfg);

void tt_ns_reset_coeff(TtNsState *st);

void tt_ns_noise_estimate(TtNsState *st, float *pcm_buf, uint32_t pcm_len);

#endif
