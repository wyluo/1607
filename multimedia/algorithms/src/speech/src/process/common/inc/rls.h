#ifndef RLS_H
#define RLS_H

#include <stdint.h>
#include "custom_allocator.h"

typedef struct
{
    custom_allocator *allocator;

    float lambda;
    float *Pmatrix;
} RlsState;

#ifdef __cplusplus
extern "C" {
#endif

RlsState *rls_create(float lambda, uint32_t nfft, custom_allocator *allocator);

void rls_destroy(RlsState *st);

void rls_process(RlsState* st, const float* in, const float* ref, float* out, float* err, uint32_t nfft, float* hflt);
void rls_update(RlsState* st, const int32_t *update, const float* in, const float* ref, const float* err, uint32_t nfft, float* hflt);

void rls_update_in_ns7(RlsState *st, const float *in, const float *ref, float *err, uint32_t nfft, float* hflt);
void rls_process_in_ns7(RlsState* st, float* in, const float* ref, uint32_t nfft, int32_t supp_times, float* hflt);

void rls_update_for_comp(RlsState *st, const float *in, const float *ref, float *err, uint32_t nfft, float* speech_prob, float speech_prob_thd, float* hflt);
void rls_process_for_comp(RlsState* st, const float* in, float* ref, float* out, float* err, uint32_t nfft, float* speech_prob, float speech_prob_thd, float* hflt);
#ifdef __cplusplus
}
#endif

#endif
