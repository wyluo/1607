#ifndef ANC_PZSZ_FREQ_CALC_H
#define ANC_PZSZ_FREQ_CALC_H

#include <stdint.h>
#include "custom_allocator.h"

// #define USE_LOCAL_PZ

typedef enum
{
    ANC_PZSZ_FREQ_CALC_STAGE_IDLE = 0,
    ANC_PZSZ_FREQ_CALC_STAGE_PNC,
    ANC_PZSZ_FREQ_CALC_STAGE_ANC,
    ANC_PZSZ_FREQ_CALC_STAGE_NUM,
} ANC_PZSZ_FREQ_CALC_STAGE;

struct anc_pzsz_freq_calc_inst_
{
    custom_allocator *allocator;

    int sample_rate;
    int frame_size;
    int nfft;
    int nfft2;
    int ovlp;
    float *ebuf;
    float *dbuf;
    float *xbuf;
    float *Dbuf;
    float *Xbuf;
    float *Ebuf;

    void *fft_lookup;
    float *fft_time;
    float *fft_freq;

    float *pz_cache_data;
    float *sz_cache_data;
    float *pz_cache_freq;
    float *sz_cache_freq;
    int pz_count;
    int sz_count;

    float *Wopt;
    int min_idx;
    int max_idx;

#ifdef USE_LOCAL_PZ
    float *local_Pz;
#endif

    ANC_PZSZ_FREQ_CALC_STAGE last_stage;
};

typedef struct anc_pzsz_freq_calc_inst_ anc_pzsz_freq_calc_inst;

#ifdef __cplusplus
extern "C" {
#endif

anc_pzsz_freq_calc_inst* anc_pzsz_freq_calc_create(int32_t sample_rate, int32_t frame_size, custom_allocator* allocator);

void anc_pzsz_freq_calc_destroy(anc_pzsz_freq_calc_inst* inst);

int32_t anc_pzsz_freq_calc_process(anc_pzsz_freq_calc_inst *inst, float *ff_buf, float *fb_buf, float *ref_buf, uint32_t pcm_len, ANC_PZSZ_FREQ_CALC_STAGE stage);

float *anc_pzsz_freq_calc_get_Pz(anc_pzsz_freq_calc_inst *inst);

float *anc_pzsz_freq_calc_get_Sz(anc_pzsz_freq_calc_inst *inst);

float anc_pzsz_freq_calc_get_TF_feature(anc_pzsz_freq_calc_inst* inst);

void anc_pzsz_freq_calc_reset_cache(anc_pzsz_freq_calc_inst *inst);

#ifdef __cplusplus
}
#endif

#endif
