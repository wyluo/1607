
/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef HIFI4_MATH_H
#define HIFI4_MATH_H
#include <stdint.h>
#include <NatureDSP_Signal_fft.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum{
    HIFI_SUCCESS,
    HIFI_FAIL
} hifi4_status;

typedef struct hifi4_fft_ctx_t{
    fft_handle_t *hd_rfft;
    fft_handle_t *hd_rifft;
    int32_t      Nfft;
    int32_t         N_bits;
} hifi4_fft_ctx;

//FFT
hifi4_status hifi4_fft_init_q31(hifi4_fft_ctx *ctx, uint16_t fft_len);
int32_t hifi4_rfft_q31(hifi4_fft_ctx *ctx, int32_t *in, int32_t *out, uint8_t ifft_flag);

hifi4_status hifi4_fft_init_q15(hifi4_fft_ctx *ctx, uint16_t fft_len);
int32_t hifi4_rfft_q15(hifi4_fft_ctx *ctx, int16_t *in, int16_t *out, uint8_t ifft_flag);


//VECTOR
float hifi4_lognf(float x);
float hifi4_log2f(float x);
//out[i] = loge(in[i]);
void hifi4_vec_lognf(float *out,float *in, int32_t N);
void hifi4_vec_log10f(float *out,float *in, int32_t N);

float hifi4_tanhf(float x);
float hifi4_powf(float x, float y);
//z[i] = x[i]^y[i];
void hifi4_vec_powf(float *z, float *x, float *y, int32_t N);

//VECTOR SHIFT
int32_t hifi4_vec_get_shift_f32(float *x, int32_t N);
void hifi4_vec_shift_f32(float *out, float *in, int32_t t, int32_t N);
void hifi4_vec_amplfy_f32(float *out, float *in, const float s, int32_t N);
int32_t hifi4_vec_get_shift_q31(int32_t *x, int32_t N);
int32_t hifi4_vec_get_shift_q31_fast(int32_t *x, int32_t N);
int32_t hifi4_vec_get_shift_q63(int64_t *x, int32_t N);
void hifi4_vec_shift_q31(int32_t *out, int32_t *in, int32_t t, int32_t N);
void hifi4_vec_shift_q31_fast(int32_t *out, int32_t *in, int32_t t, int32_t N);
//void hifi4_vec_amplfy_q31(int32_t *out, int32_t *in, const int32_t s, int32_t N);
int32_t hifi4_vec_get_shift_q15(int16_t *x, int32_t N);
void hifi4_vec_shift_q15(int16_t *out, int16_t *in, int32_t t, int32_t N);
//void hifi4_vec_amplfy_q15(int16_t *out, int16_t *in, const int16_t s, int32_t N);

void hifi4_vec_int2float(float *out, int32_t *in, int32_t t, int32_t N);
void hifi4_vec_float2int(int32_t *out, float *in, int32_t t, int32_t N);

float hifi4_vec_dot_f32(float *x, float *y, int32_t N);
void hifi4_vec_add_f32(float *out, float *in1, float *in2, int32_t N);
void hifi4_vec_add_q31(int32_t *out, int32_t *in1, int32_t *in2, int32_t N);
void hifi4_vec_add_q63_fast(int64_t *out, int64_t *in1, int64_t *in2, int32_t N);

void hifi4_vec_add_q31_fast(int32_t *out, int32_t *in1, int32_t *in2, int32_t N);
void hifi4_vec_sub_q31_fast(int32_t *out, int32_t *in1, int32_t *in2, int32_t N);
void hifi4_vec_sub_q63_fast(int64_t *out, int64_t *in1, int64_t *in2, int32_t N);

void hifi4_vec_add_q15(int16_t *out, int16_t *in1, int16_t *in2, int32_t N);
float hifi4_vec_sum_q63(int64_t *x, int rsh, int N);

void hifi4_vec_divide_q31(float *out, int32_t *in1, int32_t *in2, int32_t N);
void hifi4_vec_divide_q63(float *out, int64_t *in1, int64_t *in2, int32_t N);
void hifi4_vec_divide_q31_with_shift(float *out, int32_t *in1, int32_t *in2, int32_t N, int16_t shift);
void hifi4_vec_divide_q63_with_shift(float *out, int64_t *in1, int64_t *in2, int32_t N, int16_t shift);
void hifi4_vec_divq31_mul_recq63_with_shift(float *out, int32_t *in1, int32_t *in2, int64_t *in3, int32_t N, int16_t shift);
void hifi4_vec_recip_q63_with_shift(float *out, int64_t *in, int32_t N, int16_t shift);

//mul
void hifi4_vec_sqare_self_q31 (int64_t *z, int32_t *y,int N);
void hifi4_vec_sqare_q31 (int64_t *z, int32_t *x,int32_t *y,int N);
void hifi4_vec_sqare_cross_q31 (int64_t *z, int32_t *x,int32_t *y,int N);
void hifi4_vec_sqare_sub_q31 (int64_t *z, int32_t *x,int32_t *y,int N);
void hifi4_vec_sqare_sub_cross_q31 (int64_t *z, int32_t *x,int32_t *y,int N);
void hifi4_vec_cpx_mutl_q31 (int64_t *z, int32_t *x,int32_t *y,int N);
void hifi4_vec_cpx_mutl_conj_q31 (int64_t *z, int32_t *x,int32_t *y,int N);
void hifi4_vec_smooth_add_shift3_q63 (int64_t *px, int64_t *x, int N);
void hifi4_vec_smooth_add_shift8_q63 (int64_t *px, int64_t *x, int N);
void hifi4_vec_point_mul_q31 (int64_t *z,int32_t *x,int32_t *y,int N);
void hifi4_vec_point_mul_f32(float *z, float *x, float *y, int N);
void hifi4_vec_cpx_mul_real_q31 (int64_t *z,  int32_t *x, int32_t *y,int N);
void hifi4_vec_cpx_mul_const_q31 (int64_t *z, int32_t *x, int32_t val,int N);
void hifi4_vec_point_mul_32x32e32_q31(int32_t *z, int32_t *x, int32_t *y, int N);

//add
void hifi4_vec_add_const_q63(int64_t *z, int64_t *x, int64_t val, int N);

int64_t hifi4_vec_mul_sum_q31_fast (int32_t *x, int32_t *y,int N);
int64_t hifi4_vec_mul_sum_q31_fast_with_shift (int32_t *x, int32_t *y, int rsh, int N);
int64_t hifi4_vec_mul_sum_q31_fast_with_shiftsum (int32_t *x, int32_t *y, int rsh, int N);
int64_t hifi4_vec_squ_sum_q31_fast (int32_t *x, int N);
int64_t hifi4_vec_squ_sum_q31_fast_with_shift (int32_t *x, int rsh, int N);
void hifi4_vec_shift_64_to_32(int32_t *y, int64_t *x, int32_t t, int32_t N);

// simd for float algorithm
/* complex vector A multiply complex vector B */
void hifi4_vec_cpx_mul_f32(float *x, float *y, float *z, int32_t N);
/* self power spectrum */
void hifi4_vec_cpx_self_power_f32(float *x, float *z, int32_t N);
/* smooth self power spectrum */
void hifi4_vec_cpx_self_power_smooth_f32(float *x, float *z, float g, int32_t N);
/* complex vector A subtraction complex vector B */
void hifi4_vec_sub_f32(const float *x, const float *y, float *z, int32_t N);
/* cross power spectrum */
void hifi4_vec_cpx_cross_power_f32(const float *x, const float *y, float *z, int32_t N);
/* smooth cross power spectrum */
void hifi4_vec_cpx_cross_power_smooth_f32(float *x, float *y, float *z, float g, int32_t N);
/* float vector divide  */
void hifi4_vec_div_f32(float *x, float *y, float *z, int32_t N);
/* vector point multiply add eps */
void hifi4_vec_point_mul_add_eps_f32(float *z, const float *x,const float *y, int N);
/* prevent the value of vector over 1 */
void hifi4_vec_prevent_over_const1(float *z, const float *x, int N);
/* get the real and image of complex vector z, store them in x and y */
void hifi4_vec_get_real_and_image_of_complex(const float *z, float *x, float *y, int N);
/* vector point multiply then sqrt, then add const 10 */
void hifi4_vec_tmp1_interface_f32(float *z, float *x, float *y, int N);
/* self power spectrum then sqrt */
void hifi4_vec_tmp2_interface_f32(float *z, float *x, int N);
/* sum all value of the vector A, return a result */
void hifi4_vec_sum_f32(const float *x, float *z, int N);
/* fill 1 to vector */
void hifi4_vec_fill_1_f32(float *x, int N);
/* vector point multiply and accumulation */
void hifi4_vec_point_mul_acc_f32(const float32_t *x,const float32_t *y, float *z, int N);
/* vector divide, then sqrt */
void hifi4_vec_div_and_sqrt_f32(const float *x, const float *, float *z, int32_t N);
/* 1 sub vector x, then compare with vector y, the res store in vector z */
void hifi4_vec_const1_sub_vector_then_min_vector_f32(const float *x, const float *y, float *z, int32_t N);
/* 1 sub vector x, then compare with 1, the res store in vector z */
void hifi4_vec_const1_sub_vector_then_min_const1_f32(const float *x, float *z, int32_t N);
/* vector A subtraction vector B, then abs the res */
void hifi4_vec_sub_and_abs_f32(const float *x, const float *y, float *z, int32_t N);
/* vector A point mul vector B get res1, vector C add EPS get res2, then res1 div res2 */
void hifi4_vec_tmp3_interface_f32(float *z, const float *x,const float *y, const float *b, int N);
/* smooth vector using g */
void hifi4_vec_smooth_f32(const float *x, const float *y, float *z, float g, int32_t N);
/* temp interface for embedded ns4 */
void hifi4_vec_tmp4_interface_f32(float *z, const float *x,const float *y, int N);
/* vector A add const1 */
void hifi4_vec_add_const1_f32(float *z, const float *x, int N);
/* vector A fill 0 */
void hifi4_vec_fill_0_f32(float *x, int N);
/* vector A add vector B, then multiply 0.5 */
void hifi4_vec_tmp5_interface_f32(float *z, const float *x, const float *y, int N);
/* get negation of vector A */
void hifi4_vec_neg_f32(float *z, const float *x, int N);
/* vector multiply const gamma */
void hifi4_vec_mul_gamma_f32(float *z, const float *x, float gamma, int N);
/* get reciprocal of vector A */
void hifi4_vec_recip_f32(float *z, const float *x, int N);
/* 1 sub vector x */
void hifi4_vec_const1_sub_vector_f32(const float *x, float *z, int32_t N);
/* vector add const */
void hifi4_vec_add_const_f32(float *z, const float *x, float cons, int N);
/* const div vector */
void hifi4_const_div_vec_f32(float *z, const float *x, float cons, int N);
/* prevent the value of vector less than a const */
void hifi4_vec_prevent_less_than_const(float *z, const float *x, const float cons, int N);
/* vector A point mul vector B, then sqrt, then add const */
void hifi4_vec_point_mul_sqrt_add_f32(float *z, const float *x,const float *y, float cons, int N);
/* fill integer to vector x */
void hifi4_vec_fill_q31(int32_t *x, int32_t cons, int32_t N);
/* apply gain */
void hifi4_vec_apply_gain_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
/* complex vector div const vector */
void hifi4_vec_cpx_div_const_f32(const float *x, const float *y, float *z, int32_t N);
/* float point vector memcpy */
void hifi4_vec_memcpy_f32(const float *x, float *z, int32_t N);
#ifdef __cplusplus
}
#endif

//iir_init
#define HIFI4_BQRIIR32X16_DF1_SCRATCH_SIZE( N, M )    ( 4*(N) )
size_t hifi_iir_alloc_f32(int32_t M);
size_t hifi_iir_alloc_q31xq15(int32_t M);
void *hifi_iir_init_f32(void *iir_buf, int32_t M, float *coef_sos, int16_t gain);
void *hifi_iir_init_q31xq15(void *iir_buf, int32_t M, int16_t *coef_sos, int16_t *coef_g, int16_t gain);
void hifi4_iir_f32(void *iir, float *z, float *x, int32_t N);
void hifi4_iir_q31xq15(void *iir, char *s, int32_t *z, int32_t *x, int32_t N);

#endif //HIFI4_MATH_H
