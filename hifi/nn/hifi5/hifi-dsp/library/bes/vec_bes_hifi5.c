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

#include "common.h"
#include "NatureDSP_Signal_bes.h"

void vec_sqare32x32_self(int64_t * restrict z, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0;
    ae_int64  Acc;

    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(y);
    ae_int64 * restrict pz = (ae_int64 *)z;
    ae_valign y_align;

    if (N <= 0) return;

    y_align = AE_LA64_PP(py);
    AE_LA32X2_IP(y0, y_align, py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        Acc = 0;
        AE_MULAAD32_HH_LL(Acc, y0, y0);
        AE_LA32X2_IP(y0, y_align, py);
        AE_S64_IP(Acc, pz, 8);
    }
}

void vec_sqare32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0, x0;
    ae_int64  Acc;

    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(y);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int64 * restrict pz = (ae_int64 *)z;
    ae_valign y_align;

    if (N <= 0) return;

    y_align = AE_LA64_PP(py);
    AE_LA32X2_IP(y0, y_align, py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        Acc = 0;
        AE_L32X2_IP(x0, px, 8);
        AE_MULAAD32_HH_LL(Acc, x0, y0);
        AE_LA32X2_IP(y0, y_align, py);
        AE_S64_IP(Acc, pz, 8);
    }
}

void vec_cpx_mutl_32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0, x0;
    ae_int64  AccI;
    ae_int64  AccQ;
    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(y);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int64 * restrict pz = (ae_int64 *)z;
    ae_valign y_align;

    if (N <= 0) return;

    y_align = AE_LA64_PP(py);
    AE_LA32X2_IP(y0, y_align, py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        AccI = 0;
        AccQ = 0;
        AE_L32X2_IP(x0, px, 8);
        AE_MULASD32_HH_LL(AccI, x0, y0);
        AE_MULAAD32_HL_LH(AccQ, x0, y0);
        AE_LA32X2_IP(y0, y_align, py);
        AE_S64_IP(AccI, pz, 8);
        AE_S64_IP(AccQ, pz, 8);
    }
}

void vec_cpx_mutl_conj_32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0, x0;
    ae_int64  AccI;
    ae_int64  AccQ;
    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(y);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int64 * restrict pz = (ae_int64 *)z;
    ae_valign y_align;

    if (N <= 0) return;

    y_align = AE_LA64_PP(py);
    AE_LA32X2_IP(y0, y_align, py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        AccI = 0;
        AccQ = 0;
        AE_L32X2_IP(x0, px, 8);
        AE_MULAAD32_HH_LL(AccI, x0, y0);
        AE_MULSAD32_HL_LH(AccQ, x0, y0);
        AE_LA32X2_IP(y0, y_align, py);
        AE_S64_IP(AccI, pz, 8);
        AE_S64_IP(AccQ, pz, 8);
    }
}

void vec_sqare_sub32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0, x0;
    ae_int64  Acc;

    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(y);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int64 * restrict pz = (ae_int64 *)z;
    ae_valign y_align;

    if (N <= 0) return;

    y_align = AE_LA64_PP(py);
    AE_LA32X2_IP(y0, y_align, py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        Acc = 0;
        AE_L32X2_IP(x0, px, 8);
        AE_MULASD32_HH_LL(Acc, x0, y0);
        AE_LA32X2_IP(y0, y_align, py);
        AE_S64_IP(Acc, pz, 8);
    }
}

void vec_sqare32x32_cross(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0, x0;
    ae_int64  Acc;

    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(y);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int64 * restrict pz = (ae_int64 *)z;
    ae_valign y_align;

    if (N <= 0) return;

    y_align = AE_LA64_PP(py);
    AE_LA32X2_IP(y0, y_align, py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        Acc = 0;
        AE_L32X2_IP(x0, px, 8);
        AE_MULAAD32_HL_LH(Acc, x0, y0);
        AE_LA32X2_IP(y0, y_align, py);
        AE_S64_IP(Acc, pz, 8);
    }
}

void vec_sqare_sub32x32_cross(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0, x0;
    ae_int64  Acc;

    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(y);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int64 * restrict pz = (ae_int64 *)z;
    ae_valign y_align;

    if (N <= 0) return;

    y_align = AE_LA64_PP(py);
    AE_LA32X2_IP(y0, y_align, py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        Acc = 0;
        AE_L32X2_IP(x0, px, 8);
        AE_MULASD32_HL_LH(Acc, x0, y0);
        AE_LA32X2_IP(y0, y_align, py);
        AE_S64_IP(Acc, pz, 8);
    }
}

/* N%2 should be 0 */
void vec_point_mul32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0, x0;

    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(y);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int64x2 * restrict pz = (ae_int64x2 *)z;
    ae_valign y_align;

    if (N <= 0) return;

    y_align = AE_LA64_PP(py);
    AE_LA32X2_IP(y0, y_align, py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        AE_L32X2_IP(x0, px, 8);
        pz[n] = AE_MUL32X2_vector(x0, y0);
        AE_LA32X2_IP(y0, y_align, py);
    }
}

void vec_point_mul_f32(float *restrict z, const float32_t * restrict x, const float32_t * restrict y, int N)
{
    int n;

    xtfloatx2 vxf, vyf, res;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 *restrict pz = (xtfloatx2 *)z;
    ae_valign y_align;

    NASSERT(x);
    NASSERT(y);

    y_align = AE_LA64_PP(py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(vxf, px, 8);
        XT_LASX2IP(vyf, y_align, py);
        res = XT_MUL_SX2(vxf, vyf);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_cpx_mul_real_32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0, x0;

    const ae_int32 * restrict  py = (const ae_int32 *)(y);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int64x2 * restrict pz = (ae_int64x2 *)z;

    if (N <= 0) return;
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        y0 = AE_MOVDA32X2(py[n], py[n]);
        AE_L32X2_IP(x0, px, 8);
        pz[n] = AE_MUL32X2_vector(x0, y0);
    }
}

void vec_cpx_mul_const_32x32(int64_t * restrict z, const int32_t * restrict x, const int32_t * restrict val, int N)
{
    int n;
    ae_int32x2 y0, x0;

    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(val);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int64x2 * restrict pz = (ae_int64x2 *)z;

    if (N <= 0) return;
    /* y0 = AE_MOVDA32X2(py[0], py[0]); */
    y0 = py[0];
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        AE_L32X2_IP(x0, px, 8);
        pz[n] = AE_MUL32X2_vector(x0, y0);
    }
}

/* AE_ADD64X2_vector */
/* AE_SUB64X2_vector */
/* N%2 should be 0 */
void vec_smooth_add_shift3_64x64(int64_t * restrict z, const int64_t * restrict x, int N)
{
    int n;
    ae_int64x2 x0, y0;
    ae_int64x2 z0, t0;

    const ae_int64x2 * restrict  px = (const ae_int64x2 *)(x);
    ae_int64x2 * restrict pz = (ae_int64x2 *)z;

    if (N <= 0) return;
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        x0 = px[n];
        y0 = pz[n];
        z0 = AE_SUB64X2_vector(x0, y0);
        t0 = AE_SRAI64X2_vector(z0, 3);
        pz[n] = AE_ADD64X2_vector(t0, y0);
    }
}

void vec_smooth_add_shift2_64x64(int64_t * restrict z, const int64_t * restrict x, int N)
{
    int n;
    ae_int64x2 x0, y0;
    ae_int64x2 z0, t0;

    const ae_int64x2 * restrict  px = (const ae_int64x2 *)(x);
    ae_int64x2 * restrict pz = (ae_int64x2 *)z;

    if (N <= 0) return;
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        x0 = px[n];
        y0 = pz[n];
        z0 = AE_SUB64X2_vector(x0, y0);
        t0 = AE_SRAI64X2_vector(z0, 2);
        pz[n] = AE_ADD64X2_vector(t0, y0);
    }
}

void vec_smooth_add_shift1_64x64(int64_t * restrict z, const int64_t * restrict x, int N)
{
    int n;
    ae_int64x2 x0, y0;
    ae_int64x2 z0, t0;

    const ae_int64x2 * restrict  px = (const ae_int64x2 *)(x);
    ae_int64x2 * restrict pz = (ae_int64x2 *)z;

    if (N <= 0) return;
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        x0 = px[n];
        y0 = pz[n];
        z0 = AE_SUB64X2_vector(x0, y0);
        t0 = AE_SRAI64X2_vector(z0, 1);
        pz[n] = AE_ADD64X2_vector(t0, y0);
    }
}

void vec_smooth_add_shift8_64x64(int64_t * restrict z, const int64_t * restrict x, int N)
{
    int n;
    ae_int64x2 x0, y0;
    ae_int64x2 z0, t0;

    const ae_int64x2 * restrict  px = (const ae_int64x2 *)(x);
    ae_int64x2 * restrict pz = (ae_int64x2 *)z;

    if (N <= 0) return;
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        x0 = px[n];
        y0 = pz[n];
        z0 = AE_SUB64X2_vector(x0, y0);
        t0 = AE_SRAI64X2_vector(z0, 8);
        pz[n] = AE_ADD64X2_vector(t0, y0);
    }
}

void vec_add64x64_fast(int64_t * restrict z, const int64_t * restrict x, const int64_t * restrict y, int N)
{
    int n;

    ae_int64  x0, x1, y0, y1, z0, z1;
    const ae_int64 * restrict px = (const ae_int64 *)x;
    const ae_int64 * restrict py = (const ae_int64 *)y;
    ae_int64 * restrict pz = (ae_int64 *)z;

    NASSERT_ALIGN8(x);
    NASSERT_ALIGN8(y);
    NASSERT((N & 3) == 0);

    if (N <= 0) return;

    __Pragma("loop_count min=1")
    for (n = 0; n < (N >> 1); n++)
    {
        AE_L64_IP(x0, px, sizeof(ae_int64));
        AE_L64_IP(x1, px, sizeof(ae_int64));
        AE_L64_IP(y0, py, sizeof(ae_int64));
        AE_L64_IP(y1, py, sizeof(ae_int64));
        z0 = AE_ADD64(x0, y0);
        z1 = AE_ADD64(x1, y1);
        AE_S64_IP(z0, pz, sizeof(ae_int64));
        AE_S64_IP(z1, pz, sizeof(ae_int64));
    }
}

void vec_add_const_64x64(int64_t * restrict z, const int64_t * restrict x, const int64_t * restrict val, int N)
{
    int n;
    ae_int64x2 x0, y0;

    const ae_int64x2 * restrict  py = (const ae_int64x2 *)(val);
    const ae_int64x2 * restrict  px = (const ae_int64x2 *)(x);
    ae_int64x2 * restrict pz = (ae_int64x2 *)z;

    y0 = py[0];
    if (N <= 0) return;
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        x0 = px[n];
        pz[n] = AE_ADD64X2_vector(x0, y0);
    }
}

int64_t vec_mul_sum_32x32_fast(const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2  vxw, vyw;
    ae_int64    a0;

    const ae_int32x2 * restrict  px = (const ae_int32x2 *)   x;
    const ae_int32x2 * restrict  py = (const ae_int32x2 *)   y;

    NASSERT_ALIGN8(x);
    NASSERT((N & 3) == 0);

    if (N <= 0) return 0;
    a0 = AE_ZERO64();

    __Pragma("loop_count min=1")
    for (n = 0; n < (N >> 1); n++)
    {
        AE_L32X2_IP(vxw, px, 8);
        AE_L32X2_IP(vyw, py, 8);
        AE_MULAAD32_HH_LL(a0, vxw, vyw);
    }
    return_int64(a0);
}

int64_t vec_mul_sum_32x32_fast_with_shift(const int32_t * restrict x, const int32_t * restrict y, int rsh, int N)
{
    int n;
    ae_int32x2  vxw, vyw, x0, y0;
    ae_int64    a0;

    WUR_AE_SAR(rsh);

    const ae_int32x2 * restrict  px = (const ae_int32x2 *)   x;
    const ae_int32x2 * restrict  py = (const ae_int32x2 *)   y;

    NASSERT_ALIGN8(x);
    NASSERT((N & 3) == 0);

    if (N <= 0) return 0;
    a0 = AE_ZERO64();

    __Pragma("loop_count min=1")
    for (n = 0; n < (N >> 1); n++)
    {
        AE_L32X2_IP(x0, px, 8);
        AE_L32X2_IP(y0, py, 8);
        vxw = AE_SRAS32(x0);
        vyw = AE_SRAS32(y0);
        AE_MULAAD32_HH_LL(a0, vxw, vyw);
    }
    return a0;
}

int64_t vec_mul_sum_32x32_fast_with_shiftsum(const int32_t * restrict x, const int32_t * restrict y, int rsh, int N)
{
    int n;
    ae_int32x2  vxw, vyw, x0;
    ae_int64    a0;

    WUR_AE_SAR(rsh);

    const ae_int32x2 * restrict  px = (const ae_int32x2 *)   x;
    const ae_int32x2 * restrict  py = (const ae_int32x2 *)   y;

    NASSERT_ALIGN8(x);
    NASSERT((N & 3) == 0);

    if (N <= 0) return 0;
    a0 = AE_ZERO64();

    __Pragma("loop_count min=1")
    for (n = 0; n < (N >> 1); n++)
    {
        AE_L32X2_IP(x0, px, 8);
        AE_L32X2_IP(vyw, py, 8);
        vxw = AE_SRAS32(x0);
        AE_MULAAD32_HH_LL(a0, vxw, vyw);
    }
    return a0;
}

int64_t vec_squ_sum_32x32_fast(const int32_t * restrict x, int N)
{
    int n;
    ae_int32x2  vxw;
    ae_int64    a0;

    const ae_int32x2 * restrict  px = (const ae_int32x2 *)   x;

    NASSERT_ALIGN8(x);
    NASSERT((N & 3) == 0);

    if (N <= 0) return 0;
    a0 = AE_ZERO64();

    __Pragma("loop_count min=1")
    for (n = 0; n < (N >> 1); n++)
    {
        AE_L32X2_IP(vxw, px, 8);
        AE_MULAAD32_HH_LL(a0, vxw, vxw);
    }
    return_int64(a0);
}

int64_t vec_squ_sum_32x32_fast_with_shift(const int32_t * restrict x, int rsh, int N)
{
    int n;
    ae_int32x2  vxw, x0;
    ae_int64    a0;

    WUR_AE_SAR(rsh);

    const ae_int32x2 * restrict  px = (const ae_int32x2 *)   x;

    NASSERT_ALIGN8(x);
    NASSERT((N & 3) == 0);

    if (N <= 0) return 0;
    a0 = AE_ZERO64();

    __Pragma("loop_count min=1")
    for (n = 0; n < (N >> 1); n++)
    {
        AE_L32X2_IP(x0, px, 8);
        vxw = AE_SRAS32(x0);
        AE_MULAAD32_HH_LL(a0, vxw, vxw);
    }
    return a0;
}

void vec_sub32x32_fast(int32_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;

    ae_int32x2  x0, x1, y0, y1, z0, z1;
    const ae_int32x2 * restrict px = (const ae_int32x2 *)x;
    const ae_int32x2 * restrict py = (const ae_int32x2 *)y;
    ae_int32x2 * restrict pz = (ae_int32x2 *)z;

    NASSERT_ALIGN8(x);
    NASSERT_ALIGN8(y);
    NASSERT((N & 3) == 0);

    if (N <= 0) return;

    __Pragma("loop_count min=1")
    for (n = 0; n < (N >> 2); n++)
    {
        AE_L32X2_IP(x0, px, sizeof(ae_int32x2));
        AE_L32X2_IP(x1, px, sizeof(ae_int32x2));
        AE_L32X2_IP(y0, py, sizeof(ae_int32x2));
        AE_L32X2_IP(y1, py, sizeof(ae_int32x2));
        z0 = AE_SUB32S(x0, y0);
        z1 = AE_SUB32S(x1, y1);
        AE_S32X2_IP(z0, pz, sizeof(ae_int32x2));
        AE_S32X2_IP(z1, pz, sizeof(ae_int32x2));
    }
}

void vec_sub64x64_fast(int64_t * restrict z, const int64_t * restrict x, const int64_t * restrict y, int N)
{
    int n;

    ae_int64  x0, x1, y0, y1, z0, z1;
    const ae_int64 * restrict px = (const ae_int64 *)x;
    const ae_int64 * restrict py = (const ae_int64 *)y;
    ae_int64 * restrict pz = (ae_int64 *)z;

    NASSERT_ALIGN8(x);
    NASSERT_ALIGN8(y);
    NASSERT((N & 3) == 0);

    if (N <= 0) return;

    __Pragma("loop_count min=1")
    for (n = 0; n < (N >> 1); n++)
    {
        AE_L64_IP(x0, px, sizeof(ae_int64));
        AE_L64_IP(x1, px, sizeof(ae_int64));
        AE_L64_IP(y0, py, sizeof(ae_int64));
        AE_L64_IP(y1, py, sizeof(ae_int64));
        z0 = AE_SUB64(x0, y0);
        z1 = AE_SUB64(x1, y1);
        AE_S64_IP(z0, pz, sizeof(ae_int64));
        AE_S64_IP(z1, pz, sizeof(ae_int64));
    }
}

int vec_bexp64(const int64_t * restrict x, int N)
{
    ae_int64                  vA0, vB0, vB1;
    int                         k, exp_val, a, b;
    const ae_int64 * restrict px = (const ae_int64 *)x;

    if (N <= 0) return 0;
    exp_val = 63;
    vB0 = 0;
    vB1 = 0;

    /* find max value and min value */
    for (k = 0; k < N; k++)
    {
        AE_L64_IP(vA0, px, 8);
        vB0 = AE_MIN64(vB0, vA0);
        vB1 = AE_MAX64(vB1, vA0);
    }

    /* get shift from max and min */
    a = AE_NSA64(vB0);
    b = AE_NSA64(vB1);
    exp_val = XT_MIN(exp_val, a);
    exp_val = XT_MIN(exp_val, b);

    return exp_val;
}

void vec_shift_64_to_32(int32_t * restrict y, const int64_t * restrict x, int t, int N)
{
    int n;
    ae_int32    yy0, yy1;
    ae_int32x2  a0;
    ae_int64    x0, x1, y0, y1;
    const ae_int64 * restrict px = (const ae_int64 *)x;
    ae_int32x2 * restrict py = (ae_int32x2 *)y;

    NASSERT_ALIGN8(x);
    NASSERT_ALIGN8(y);
    NASSERT((t >= -63) && (t <= 63));

    if (N <= 0) return;
    t = XT_MAX(XT_MIN(t, 63), -63);

    n = RUR_AE_SAR();
    WUR_AE_SAR(t);
    t = n;

    __Pragma("loop_count min=1")
    for (n = 0; n < (N >> 1); n++)
    {
        AE_L64_IP(x0, px, 8);
        AE_L64_IP(x1, px, 8);
        y0 = AE_SRAS64(x0);
        y1 = AE_SRAS64(x1);
        yy0 = AE_MOVINT32_FROMINT64(y0);
        yy1 = AE_MOVINT32_FROMINT64(y1);
        a0 = AE_MOVDA32X2(yy0, yy1);
        AE_S32X2_IP(a0, py, 8);
    }

    WUR_AE_SAR(t);
}

void vec_32x32_equal_32(int32_t * restrict z, const int32_t * restrict x, const int32_t * restrict y, int N)
{
    int n;
    ae_int32x2 y0, x0;

    const ae_int32x2 * restrict  py = (const ae_int32x2 *)(y);
    const ae_int32x2 * restrict  px = (const ae_int32x2 *)(x);
    ae_int32x2 * restrict pz = (ae_int32x2 *)z;
    ae_valign y_align;

    if (N <= 0) return;

    y_align = AE_LA64_PP(py);
    AE_LA32X2_IP(y0, y_align, py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        AE_L32X2_IP(x0, px, 8);
        pz[n] = AE_INT32X2_MUL_INT32X2(x0, y0);
        AE_LA32X2_IP(y0, y_align, py);
    }
}

int64_t vec_sum_q63(const int64_t * restrict x, int rsh, int N)
{
    int n;
    ae_int64 x0, acc, rsh_x0;
    const ae_int64 * restrict px = (const ae_int64 *)x;

    acc = AE_ZERO64();
    WUR_AE_SAR(rsh);

    __Pragma("loop_count min=1")
    for (n = 0; n < N; n++)
    {
        AE_L64_IP(x0, px, 8);
        rsh_x0 = AE_SRAS64(x0);
        acc = AE_ADD64(acc, rsh_x0);
    }
    return acc;
}

void vec_cpx_mul_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 d0, d1, res;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res = XT_MULC_S(d0, d1);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_cpx_self_power_f32(const float * restrict x, float *restrict z, int32_t N)
{
    xtfloatx2 d0, res;
    float res1;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    float * restrict pz = (float *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_MULCCONJ_S(d0, d0);
        res1 = XT_HIGH_S(res);
        XT_xtfloat_storeip(res1, pz, 4);
    }
}

void vec_cpx_self_power_smooth_f32(const float * restrict x, float *restrict z, float g, int32_t N)
{
    /* xrms = gamma*xrms + (1 - gamma)*square(x) */
    /* simplify: xrms = gamma*(xrms - square(x)) + square(x) */
    xtfloatx2 d0, res;
    /* float g1 = 1.f-g; // not for simplify method */
    float res1, res2, res3, res4, tmp_z;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    float * restrict pz = (float *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        tmp_z = pz[n];
        XT_LSX2IP(d0, px, 8);
        res = XT_MULCCONJ_S(d0, d0);
        res1 = XT_HIGH_S(res);
#if (1)
        res2 = XT_SUB_S(tmp_z, res1);
        res3 = XT_MUL_S(g, res2);
        res4 = XT_ADD_S(res3, res1);
#else
        res2 = XT_MUL_S(g, tmp_z);
        res3 = XT_MUL_S(g1, res1);
        res4 = XT_ADD_S(res2, res3);
#endif
        pz[n] = res4;
    }
}

void vec_sub_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 d0, d1, res;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res = XT_SUB_SX2(d0, d1);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_cpx_cross_power_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 d0, d1, res;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res = XT_MULCCONJ_S(d0, d1);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_cpx_cross_power_smooth_f32(const float * restrict x, const float * restrict y, float *restrict z, float g, int32_t N)
{
    /* Reference vec_cpx_self_power_smooth_f32 */
    xtfloatx2 d0, d1, res, res2, res3, res4, tmp_z;
    xtfloatx2 g1 = (xtfloatx2)g;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        tmp_z = pz[n];
        res = XT_MULCCONJ_S(d0, d1);
        res2 = XT_SUB_SX2(tmp_z, res);
        res3 = XT_MUL_SX2(g1, res2);
        res4 = XT_ADD_SX2(res3, res);
        /* XT_xtfloatx2_storeip(res4, pz, 8); */
        pz[n] = res4;
    }
}

void vec_div_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 res, d0, d1;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res = XT_DIV_SX2(d0, d1);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_point_mul_add_eps_f32(float *restrict z, const float * restrict x, const float * restrict y, int N)
{
    int n;
    xtfloatx2 vxf, vyf, res, res2;
    xtfloatx2 eps = (xtfloatx2)1e-7f;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 *restrict pz = (xtfloatx2 *)z;
    ae_valign y_align;

    NASSERT(x);
    NASSERT(y);

    y_align = AE_LA64_PP(py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(vxf, px, 8);
        XT_LASX2IP(vyf, y_align, py);
        res = XT_MUL_SX2(vxf, vyf);
        res2 = XT_ADD_SX2(res, eps);
        XT_xtfloatx2_storeip(res2, pz, 8);
    }
}

void vec_prevent_over_const1(float *restrict z, const float * restrict x, int N)
{
    xtfloatx2 res, d0;
    xtfloatx2 cons = XT_CONST_S(1);
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_MIN_SX2(d0, cons);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_get_real_and_image_of_complex(const float *restrict comple, float *restrict real, float * restrict image, int N)
{
    xtfloatx2 d0, res1, res2;
    const xtfloatx2 * restrict comp = (const xtfloatx2 *)comple;
    float * restrict re = real;
    float * restrict im = image;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, comp, 8);
        res1 = XT_HIGH_S(d0);
        res2 = XT_LOW_S(d0);
        XT_xtfloat_storeip(res1, re, 4);
        XT_xtfloat_storeip(res2, im, 4);
    }
}

void vec_tmp1_interface_f32(float *restrict z, const float * restrict x, const float * restrict y, int N)
{
    int n;
    xtfloatx2 vxf, vyf, res, res2, res3;
    xtfloatx2 v_10 = (xtfloatx2)10.f;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 *restrict pz = (xtfloatx2 *)z;
    ae_valign y_align;

    NASSERT(x);
    NASSERT(y);

    y_align = AE_LA64_PP(py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(vxf, px, 8);
        XT_LASX2IP(vyf, y_align, py);
        res = XT_MUL_SX2(vxf, vyf); /* point mul */
        res2 = XT_SQRT_SX2(res);    /* get sqrt */
        res3 = XT_ADD_SX2(res2, v_10); /* add const 10 */
        XT_xtfloatx2_storeip(res3, pz, 8);
    }
}

void vec_tmp2_interface_f32(float *restrict z, const float * restrict x, int N)
{
    xtfloatx2 d0, res;
    float res1, res2;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    float * restrict pz = (float *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_MULCCONJ_S(d0, d0);
        res1 = XT_HIGH_S(res);
        res2 = XT_SQRT_S(res1);
        XT_xtfloat_storeip(res2, pz, 4);
    }
}

void vec_sum_f32(const float *restrict x, float *z, int N)
{
    xtfloatx2 d0;
    float res1, res2;
    xtfloatx2 acc = XT_CONST_S(0);
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        acc = XT_ADD_SX2(acc, d0);
    }
    res1 = XT_HIGH_S(acc);
    res2 = XT_LOW_S(acc);
    *z = XT_ADD_S(res1, res2);
}

void vec_fill_1_f32(float *restrict x, int N)
{
    xtfloatx2 cons_1 = XT_CONST_S(1);
    xtfloatx2 * restrict magx2 = (xtfloatx2 *)x;

    for (int i = 0; i < ((N & (~1)) >> 1); i++)
    {
        XT_xtfloatx2_storeip(cons_1, magx2, 8);
    }
}

void vec_point_mul_acc_f32(const float32_t * restrict x, const float32_t * restrict y, float32_t * restrict z, int N)
{
    int n;
    xtfloatx2 vxf, vyf, res;
    float res1, res2;
    xtfloatx2 acc = XT_CONST_S(0);
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    ae_valign y_align;

    NASSERT(x);
    NASSERT(y);

    y_align = AE_LA64_PP(py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(vxf, px, 8);
        XT_LASX2IP(vyf, y_align, py);
        res = XT_MUL_SX2(vxf, vyf);
        acc = XT_ADD_SX2(acc, res);
    }
    res1 = XT_HIGH_S(acc);
    res2 = XT_LOW_S(acc);
    (*z) = XT_ADD_S(res1, res2);
}

void vec_div_and_sqrt_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 res, res2, d0, d1;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res = XT_DIV_SX2(d0, d1);
        res2 = XT_SQRT_SX2(res);
        XT_xtfloatx2_storeip(res2, pz, 8);
    }
}

void vec_const1_sub_vector_then_min_vector_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 res, res2, d0, d1;
    xtfloatx2 const1 = XT_CONST_S(1);
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res = XT_SUB_SX2(const1, d0);
        res2 = XT_MIN_SX2(res, d1);
        XT_xtfloatx2_storeip(res2, pz, 8);
    }
}

void vec_const1_sub_vector_then_min_const1_f32(const float * restrict x, float *restrict z, int32_t N)
{
    xtfloatx2 res, res2, d0;
    xtfloatx2 const1 = XT_CONST_S(1);
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_SUB_SX2(const1, d0);
        res2 = XT_MIN_SX2(res, const1);
        XT_xtfloatx2_storeip(res2, pz, 8);
    }
}

void vec_sub_and_abs_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 d0, d1, res, res2;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res = XT_SUB_SX2(d0, d1);
        res2 = XT_ABS_SX2(res);
        XT_xtfloatx2_storeip(res2, pz, 8);
    }
}

void vec_tmp3_interface_f32(float *restrict z, const float * restrict x, const float * restrict y, const float * restrict b, int N)
{
    int n;
    xtfloatx2 vxf, vyf, vbf, res, res2, res3;
    xtfloatx2 eps = (xtfloatx2)1e-7f;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    const xtfloatx2 * restrict pb = (const xtfloatx2 *)b;
    xtfloatx2 *restrict pz = (xtfloatx2 *)z;

    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(vxf, px, 8);
        XT_LSX2IP(vyf, py, 8);
        XT_LSX2IP(vbf, pb, 8);
        res = XT_MUL_SX2(vxf, vyf);
        res2 = XT_ADD_SX2(vbf, eps);
        res3 = XT_DIV_SX2(res, res2);
        XT_xtfloatx2_storeip(res3, pz, 8);
    }
}

void vec_smooth_f32(const float * restrict x, const float * restrict y, float *restrict z, float g, int32_t N)
{
    /* out = gamma*xrms + (1 - gamma)*square(x) */
    xtfloatx2 d0, d1;
    xtfloatx2 g2 = (xtfloatx2)g;
    xtfloatx2 cons = XT_CONST_S(1);
    xtfloatx2 g1 = XT_SUB_SX2(cons, g2);
    xtfloatx2 res1, res2, res3;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res1 = XT_MUL_SX2(g2, d0);
        res2 = XT_MUL_SX2(g1, d1);
        res3 = XT_ADD_SX2(res1, res2);
        XT_xtfloatx2_storeip(res3, pz, 8);
    }
}

void vec_tmp4_interface_f32(float *restrict z, const float * restrict x, const float * restrict y, int N)
{
    xtfloatx2 d0, d1;
    xtfloatx2 res, res1, res2, res3;
    xtfloatx2 cons = XT_CONST_S(1);
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res1 = XT_ADD_SX2(d0, cons);
        res2 = XT_MUL_SX2(res1, d1);
        res3 = XT_ADD_SX2(d1, cons);
        res = XT_DIV_SX2(res2, res3);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_add_const1_f32(float *restrict z, const float * restrict x, int N)
{
    xtfloatx2 d0, res;
    xtfloatx2 cons = XT_CONST_S(1);
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_ADD_SX2(d0, cons);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_fill_0_f32(float *restrict x, int N)
{
    xtfloatx2 cons_0 = XT_CONST_S(0);
    xtfloatx2 * restrict magx2 = (xtfloatx2 *)x;

    for (int i = 0; i < ((N & (~1)) >> 1); i++)
    {
        XT_xtfloatx2_storeip(cons_0, magx2, 8);
    }
}

void vec_tmp5_interface_f32(float *restrict z, const float * restrict x, const float * restrict y, int N)
{
    xtfloatx2 d0, d1, res, res2;
    xtfloatx2 cons = XT_CONST_S(3); /* 3 stand for 0.5 */
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_LSX2IP(d1, py, 8);
        res = XT_ADD_SX2(d0, d1);
        res2 = XT_MUL_SX2(res, cons);
        XT_xtfloatx2_storeip(res2, pz, 8);
    }
}

void vec_neg_f32(float *restrict z, const float * restrict x, int N)
{
    xtfloatx2 d0, res;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_NEG_SX2(d0);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_mul_gamma_f32(float *restrict z, const float * restrict x, float gamma, int N)
{
    xtfloatx2 d0, res;
    xtfloatx2 gammax2 = (xtfloatx2)gamma;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_MUL_SX2(d0, gammax2);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_recip_f32(float *restrict z, const float * restrict x, int N)
{
    xtfloatx2 d0, res;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_RECIP_SX2(d0);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_const1_sub_vector_f32(const float * restrict x, float *restrict z, int32_t N)
{
    xtfloatx2 res, d0;
    xtfloatx2 const1 = XT_CONST_S(1);
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_SUB_SX2(const1, d0);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_add_const_f32(float *restrict z, const float * restrict x, float cons, int N)
{
    xtfloatx2 d0, res;
    xtfloatx2 cons1 = (xtfloatx2)cons;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_ADD_SX2(d0, cons1);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void const_div_vec_f32(float *restrict z, const float * restrict x, float cons, int N)
{
    xtfloatx2 d0, res;
    xtfloatx2 cons1 = (xtfloatx2)cons;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_DIV_SX2(cons1, d0);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_prevent_less_than_const(float *restrict z, const float * restrict x, const float cons, int N)
{
    xtfloatx2 res, d0;
    xtfloatx2 cons2 = (xtfloatx2)cons;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_MAX_SX2(d0, cons2);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_point_mul_sqrt_add_f32(float *restrict z, const float * restrict x, const float * restrict y, float cons, int N)
{
    int n;
    xtfloatx2 vxf, vyf, res, res2, res3;
    xtfloatx2 v_cons = (xtfloatx2)cons;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    const xtfloatx2 * restrict py = (const xtfloatx2 *)y;
    xtfloatx2 *restrict pz = (xtfloatx2 *)z;
    ae_valign y_align;

    NASSERT(x);
    NASSERT(y);

    y_align = AE_LA64_PP(py);
    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(vxf, px, 8);
        XT_LASX2IP(vyf, y_align, py);
        res = XT_MUL_SX2(vxf, vyf);
        res2 = XT_SQRT_SX2(res);
        res3 = XT_ADD_SX2(res2, v_cons);
        XT_xtfloatx2_storeip(res3, pz, 8);
    }
}

void vec_fill_q31(int32_t * restrict x, int32_t cons, int32_t N)
{
    int n;
    ae_int32x2 consx2 = (ae_int32x2)cons;
    ae_int32x2 * restrict  px = (ae_int32x2 *)x;

    for (n = 0; n < ((N & (~1)) >> 1); n++)
    {
        AE_S32X2_IP(consx2, px, 8);
    }
}

void vec_apply_gain_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 res, d0, d1;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        d1 = (xtfloatx2)y[n];
        XT_LSX2IP(d0, px, 8);
        res = XT_MUL_SX2(d0, d1);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_cpx_div_const_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 res, d0, d1;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        d1 = (xtfloatx2)y[n];
        XT_LSX2IP(d0, px, 8);
        res = XT_DIV_SX2(d0, d1);
        XT_xtfloatx2_storeip(res, pz, 8);
    }
}

void vec_memcpy_f32(const float * restrict x, float *restrict z, int32_t N)
{
    xtfloatx2 d0;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        XT_xtfloatx2_storeip(d0, pz, 8);
    }
}

void vec_cpx_mult_real_f32(const float * restrict x, const float * restrict y, float *restrict z, int32_t N)
{
    xtfloatx2 d0, d1, res;
    float temp;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    xtfloatx2 * restrict pz = (xtfloatx2 *)z;
    ae_valign x_align, z_align;

    x_align = AE_LA64_PP(px);
    z_align = AE_ZALIGN64();
    for (int n = 0; n < N; n++)
    {
        XT_LASX2IP(d0, x_align, px);
        temp = y[n];
        d1 = (xtfloatx2)temp;
        res = XT_MUL_SX2(d0, d1);
        XT_SASX2IP(res, z_align, pz);
    }
    AE_SA64POS_FP(z_align, pz);
}

void conv_f32(const  float * restrict x, int32_t N, const float * restrict y, int32_t L, float *restrict z)
{
    float32_t x_rev[N], y_padded[L + 2 * (N - 1)];

    for (int i = 0; i < N; i++)
    {
        x_rev[i] = x[N - 1 - i];
    }

    for (int i = 0; i < (N - 1); i++)
    {
        y_padded[i] = 0.0f;
        y_padded[L + N - 1 + i] = 0.0f;
    }
    for (int i = 0; i < L; i++)
    {
        y_padded[i + (N - 1)] = y[i];
    }

    xtfloatx2 *zx2p = (xtfloatx2 *) z;
    xtfloatx2 data0, data1, data01;

    for (int i = 0; i < (((L + N) & (~1)) >> 1); i++)
    {
        xtfloatx2 z0 = 0.0F;
        xtfloatx2 *y0 = (xtfloatx2 *) &y_padded[2 * i + 0];
        XT_LSX2IP(data1, y0, 8);
        for (int j = 0; j < (((N + 1) & (~1)) >> 1); j++)
        {
            data0 = data1;
            XT_LSX2IP(data1, y0, 8);
            data01 = XT_SEL32_LH_SX2(data0, data1);
            XT_MADD_SX2(z0, data0, ((xtfloatx2) x_rev[2 * j]));
            if ((2 * j + 1) < N)
            {
                XT_MADD_SX2(z0, data01, ((xtfloatx2) x_rev[2 * j + 1]));
            }
        }
        XT_xtfloatx2_storeip(z0, zx2p, 8);
    }
}

void vec_cmplx_mag_f32(const float * restrict x, float *restrict z, int32_t N)
{
    xtfloatx2 d0, res;
    float res1, res2;
    const xtfloatx2 * restrict px = (const xtfloatx2 *)x;
    float * restrict pz = (float *)z;

    for (int n = 0; n < ((N & (~1)) >> 1); n++)
    {
        XT_LSX2IP(d0, px, 8);
        res = XT_MULCCONJ_S(d0, d0);
        res1 = XT_HIGH_S(res);
        res2 = XT_SQRT_S(res1);
        XT_xtfloat_storeip(res2, pz, 4);
    }
}
