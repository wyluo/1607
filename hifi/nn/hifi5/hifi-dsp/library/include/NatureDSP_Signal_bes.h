/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#ifndef __NATUREDSP_SIGNAL_BES_H__
#define __NATUREDSP_SIGNAL_BES_H__

#include "NatureDSP_types.h"

#ifdef __cplusplus
extern "C" {
#endif

void vec_sqare32x32_self(int64_t * restrict z, const int32_t * restrict y, int N);
void vec_sqare32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
void vec_sqare32x32_cross(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
void vec_sqare_sub32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
void vec_sqare_sub32x32_cross(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
void vec_cpx_mutl_32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
void vec_cpx_mutl_conj_32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
void vec_point_mul32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
void vec_point_mul_f32(float *restrict z, const float32_t * restrict x, const float32_t * restrict y, int N);
void vec_smooth_add_shift3_64x64(int64_t * restrict z, const int64_t * restrict x, int N);
void vec_smooth_add_shift2_64x64(int64_t * restrict z, const int64_t * restrict x, int N);
void vec_smooth_add_shift1_64x64(int64_t * restrict z, const int64_t * restrict x, int N);
void vec_smooth_add_shift8_64x64(int64_t * restrict z, const int64_t * restrict x, int N);
void vec_cpx_mul_real_32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
void vec_cpx_mul_const_32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict val, int N);
int64_t vec_mul_sum_32x32_fast(const int32_t * restrict x, const int32_t * restrict y, int N);
int64_t vec_mul_sum_32x32_fast_with_shift(const int32_t * restrict x, const int32_t * restrict y, int rsh, int N);
int64_t vec_mul_sum_32x32_fast_with_shiftsum(const int32_t * restrict x, const int32_t * restrict y, int rsh, int N);
int64_t vec_squ_sum_32x32_fast(const int32_t * restrict x, int N);
int64_t vec_squ_sum_32x32_fast_with_shift(const int32_t * restrict x, int rsh, int N);
void vec_sub32x32_fast(int32_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
void vec_sub64x64_fast(int64_t * restrict z, const int64_t * restrict x, const int64_t * restrict y, int N);
int vec_bexp64(const int64_t * restrict x, int N);
void vec_shift_64_to_32(int32_t * restrict y, const int64_t * restrict x, int t, int N);
void vec_add64x64_fast(int64_t * restrict z, const int64_t * restrict x, const int64_t * restrict y, int N);
void vec_add_const_64x64(int64_t * restrict z, const int64_t * restrict x, const int64_t * restrict val, int N);
void vec_32x32_equal_32(int32_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N);
int64_t vec_sum_q63(const int64_t * restrict x, int rsh, int N);
void vec_cpx_mul_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void vec_cpx_self_power_f32(const float * restrict x, float *restrict z, int32_t N);
void vec_cpx_self_power_smooth_f32(const float * restrict x, float *restrict z, float g, int32_t N);
void vec_sub_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void vec_cpx_cross_power_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void vec_cpx_cross_power_smooth_f32(const float * restrict x, const float * restrict y, float *restrict z, float g, int32_t N);
void vec_div_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void vec_point_mul_add_eps_f32(float *restrict z, const float * restrict x, const float * restrict y, int N);
void vec_prevent_over_const1(float *restrict z, const float * restrict x, int N);
void vec_get_real_and_image_of_complex(const float *restrict comple, float *restrict real, float * restrict image, int N);
void vec_tmp1_interface_f32(float *restrict z, const float * restrict x, const float * restrict y, int N);
void vec_tmp2_interface_f32(float *restrict z, const float * restrict x, int N);
void vec_sum_f32(const float *restrict x, float *z, int N);
void vec_fill_1_f32(float *restrict x, int N);
void vec_point_mul_acc_f32(const float32_t * restrict x, const float32_t * restrict y, float32_t * restrict z, int N);
void vec_div_and_sqrt_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void vec_const1_sub_vector_then_min_vector_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void vec_const1_sub_vector_then_min_const1_f32(const float * restrict x, float *restrict z, int32_t N);
void vec_sub_and_abs_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void vec_tmp3_interface_f32(float *restrict z, const float * restrict x, const float * restrict y, const float * restrict b, int N);
void vec_smooth_f32(const float * restrict x, const float * restrict y, float *restrict z, float g, int32_t N);
void vec_tmp4_interface_f32(float *restrict z, const float * restrict x, const float * restrict y, int N);
void vec_add_const1_f32(float *restrict z, const float * restrict x, int N);
void vec_fill_0_f32(float *restrict x, int N);
void vec_tmp5_interface_f32(float *restrict z, const float * restrict x, const float * restrict y, int N);
void vec_neg_f32(float *restrict z, const float * restrict x, int N);
void vec_mul_gamma_f32(float *restrict z, const float * restrict x, float gamma, int N);
void vec_recip_f32(float *restrict z, const float * restrict x, int N);
void vec_const1_sub_vector_f32(const float * restrict x, float *restrict z, int32_t N);
void vec_add_const_f32(float *restrict z, const float * restrict x, float cons, int N);
void const_div_vec_f32(float *restrict z, const float * restrict x, float cons, int N);
void vec_prevent_less_than_const(float *restrict z, const float * restrict x, const float cons, int N);
void vec_point_mul_sqrt_add_f32(float *restrict z, const float * restrict x, const float * restrict y, float cons, int N);
void vec_fill_q31(int32_t * restrict x, int32_t cons, int32_t N);
void vec_apply_gain_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void vec_cpx_div_const_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void vec_memcpy_f32(const float * restrict x, float *restrict z, int32_t N);
void vec_cpx_mult_real_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N);
void conv_f32(const float * restrict x, int32_t N, const float * restrict y, int32_t L, float *restrict z);
void vec_cmplx_mag_f32(const float * restrict x, float *restrict z, int32_t N);

#ifdef __cplusplus
}
#endif

#endif /* __NATUREDSP_SIGNAL_BES_H__ */
