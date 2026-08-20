/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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

#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <hal_trace.h>
#include "blend_utils.h"

#if ENABLE_NEON

#include <arm_neon.h>

/************************ blend functions *************************/

enum {
    IDX_R = 0,
    IDX_G = 1,
    IDX_B = 2,
    IDX_A = 3,
};

static inline float addf(float a, float b)
{
    float r;
    float32x4_t va, vb, vc;
    va = vld1q_f32(&a);
    vb = vld1q_f32(&b);
    vc = vaddq_f32(va, vb);
    vst1q_f32(&r, vc);
    return r;
}

static inline float subf(float a, float b)
{
    float r;
    float32x4_t va, vb, vc;
    va = vld1q_f32(&a);
    vb = vld1q_f32(&b);
    vc = vsubq_f32(va, vb);
    vst1q_f32(&r, vc);
    return r;
}

static inline float mulf(float a, float b)
{
    float r;
    float32x4_t va, vb, vc;
    va = vld1q_f32(&a);
    vb = vld1q_f32(&b);
    vc = vmulq_f32(va, vb);
    vst1q_f32(&r, vc);
    return r;
}

static inline float divf(float a, float b)
{
    float r;
    float32x4_t va, vb, vc;
    va = vld1q_f32(&a);
    vb = vld1q_f32(&b);
    vb = vrecpeq_f32(vb);
    vc = vmulq_f32(va, vb);
    vst1q_f32(&r, vc);
    return r;
}


#define CHECK_RA(ra) \
    do {    \
        if (ra < 0.004f) \
            ra = 1.00f; \
        if (ra > 1.99f)  \
            ra = 1.99f;  \
    } while(0);

/* D = S */
static void blend_none(uint8_t *dst, uint8_t *src, int pixels)
{
    memcpy(dst, src, pixels*4);
}

/*  S + D * (1.0f - Sa) */
static inline void _blend_src_over(uint8_t *dst, uint8_t *src)
{
    float Sr = (float)src[IDX_R];
    float Sg = (float)src[IDX_G];
    float Sb = (float)src[IDX_B];
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = (float)dst[IDX_R];
    float Dg = (float)dst[IDX_G];
    float Db = (float)dst[IDX_B];
    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = addf(Sa, mulf(Da, subf(1.0f, Sa)));
    CHECK_RA(Ra);

    float Rr = addf(Sr, mulf(Dr, subf(1.0f, Sa)));
    float Rg = addf(Sg, mulf(Dg, subf(1.0f, Sa)));
    float Rb = addf(Sb, mulf(Db, subf(1.0f, Sa)));

    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_src_over(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_src_over(dst, src);
        src += 4;
        dst += 4;
    }
}

/*  D + S * (1.0f - Da) */
static inline void _blend_dst_over(uint8_t *dst, uint8_t *src)
{
    float Sr = (float)src[IDX_R];
    float Sg = (float)src[IDX_G];
    float Sb = (float)src[IDX_B];
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = (float)dst[IDX_R];
    float Dg = (float)dst[IDX_G];
    float Db = (float)dst[IDX_B];
    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = addf(Da, mulf(Sa, subf(1.0f, Da)));
    CHECK_RA(Ra);

    float Rr = addf(Dr, mulf(Sr, subf(1.0f, Da)));
    float Rg = addf(Dg, mulf(Sg, subf(1.0f, Da)));
    float Rb = addf(Db, mulf(Sb, subf(1.0f, Da)));

    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_dst_over(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_dst_over(dst, src);
        src += 4;
        dst += 4;
    }
}

/*  S * (1.0f - Da) */
static inline void _blend_src_out(uint8_t *dst, uint8_t *src)
{
    float Sr = (float)src[IDX_R];
    float Sg = (float)src[IDX_G];
    float Sb = (float)src[IDX_B];
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = mulf(Sa, subf(1.0f, Da));
    CHECK_RA(Ra);

    float Rr = mulf(Sr, subf(1.0f, Da));
    float Rg = mulf(Sg, subf(1.0f, Da));
    float Rb = mulf(Sb, subf(1.0f, Da));

    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_src_out(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_src_out(dst, src);
        src += 4;
        dst += 4;
    }
}

/*  D * (1.0f - Sa) */
static inline void _blend_dst_out(uint8_t *dst, uint8_t *src)
{
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = (float)dst[IDX_R];
    float Dg = (float)dst[IDX_G];
    float Db = (float)dst[IDX_B];
    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = mulf(Da, subf(1.0f, Sa));
    CHECK_RA(Ra);

    float Rr = mulf(Dr, subf(1.0f, Sa));
    float Rg = mulf(Dg, subf(1.0f, Sa));
    float Rb = mulf(Db, subf(1.0f, Sa));

    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_dst_out(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_dst_out(dst, src);
        src += 4;
        dst += 4;
    }
}

/*  S * Da */
static inline void _blend_src_in(uint8_t *dst, uint8_t *src)
{
    float Sr = (float)src[IDX_R];
    float Sg = (float)src[IDX_G];
    float Sb = (float)src[IDX_B];
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = mulf(Sa, Da);
    CHECK_RA(Ra);

    float Rr = mulf(Sr, Da);
    float Rg = mulf(Sg, Da);
    float Rb = mulf(Sb, Da);

    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_src_in(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_src_in(dst, src);
        src += 4;
        dst += 4;
    }
}

/*  D * Sa */
static inline void _blend_dst_in(uint8_t *dst, uint8_t *src)
{
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = (float)dst[IDX_R];
    float Dg = (float)dst[IDX_G];
    float Db = (float)dst[IDX_B];
    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = mulf(Da, Sa);
    CHECK_RA(Ra);

    float Rr = mulf(Dr, Sa);
    float Rg = mulf(Dg, Sa);
    float Rb = mulf(Db, Sa);

    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_dst_in(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_dst_in(dst, src);
        src += 4;
        dst += 4;
    }
}

/* S * (1.0f - Da) + D * (1.0f - Sa) + S * D
 * or S * D */
static inline void _blend_multiply(uint8_t *dst, uint8_t *src)
{
    float Sr = (float)src[IDX_R];
    float Sg = (float)src[IDX_G];
    float Sb = (float)src[IDX_B];
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = (float)dst[IDX_R];
    float Dg = (float)dst[IDX_G];
    float Db = (float)dst[IDX_B];
    float Da = divf((float)dst[IDX_A], 255.0f);

#if 1
    float Ra = addf(addf(mulf(Sa, subf(1.0f, Da)), mulf(Da, subf(1.0f, Sa))), mulf(Sa, Da));
    CHECK_RA(Ra);

    float Rr = addf(addf(mulf(Sr, subf(1.0f, Da)), mulf(Dr, subf(1.0f, Sa))), mulf(Sr, Dr));
    float Rg = addf(addf(mulf(Sg, subf(1.0f, Da)), mulf(Dg, subf(1.0f, Sa))), mulf(Sg, Dg));
    float Rb = addf(addf(mulf(Sb, subf(1.0f, Da)), mulf(Db, subf(1.0f, Sa))), mulf(Sb, Db));
#else
    float Ra = mulf(Sa, Da);
    CHECK_RA(Ra);

    float Rr = mulf(Sr, Dr);
    float Rg = mulf(Sg, Dg);
    float Rb = mulf(Sb, Db);
#endif
    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_multiply(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_multiply(dst, src);
        src += 4;
        dst += 4;
    }
}

/* S + D - S * D */
static inline void _blend_screen(uint8_t *dst, uint8_t *src)
{
    float Sr = divf((float)src[IDX_R], 255.0f);
    float Sg = divf((float)src[IDX_G], 255.0f);
    float Sb = divf((float)src[IDX_B], 255.0f);
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = divf((float)dst[IDX_R], 255.0f);
    float Dg = divf((float)dst[IDX_G], 255.0f);
    float Db = divf((float)dst[IDX_B], 255.0f);
    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = subf(addf(Sa, Da), mulf(Sa, Da));
    CHECK_RA(Ra);

    float Rr = divf(subf(addf(Sr, Dr), mulf(Sr, Dr)), Ra);
    float Rg = divf(subf(addf(Sg, Dg), mulf(Dg, Dg)), Ra);
    float Rb = divf(subf(addf(Sb, Db), mulf(Sb, Db)), Ra);

    dst[IDX_R] = (uint8_t)mulf(Rr, 255.0f);
    dst[IDX_G] = (uint8_t)mulf(Rg, 255.0f);
    dst[IDX_B] = (uint8_t)mulf(Rb, 255.0f);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_screen(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_screen(dst, src);
        src += 4;
        dst += 4;
    }
}

/*  S + D */
static inline void _blend_additive(uint8_t *dst, uint8_t *src)
{
    float Sr = (float)src[IDX_R];
    float Sg = (float)src[IDX_G];
    float Sb = (float)src[IDX_B];
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = (float)dst[IDX_R];
    float Dg = (float)dst[IDX_G];
    float Db = (float)dst[IDX_B];
    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = addf(Sa, Da);
    CHECK_RA(Ra);

    float Rr = addf(Sr, Dr);
    float Rg = addf(Sg, Dg);
    float Rb = addf(Sb, Db);

    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_additive(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_additive(dst, src);
        src += 4;
        dst += 4;
    }
}

/* D * (1.0f - S) */
static inline void _blend_subtract(uint8_t *dst, uint8_t *src)
{
    float Sr = divf((float)src[IDX_R], 255.0f);
    float Sg = divf((float)src[IDX_G], 255.0f);
    float Sb = divf((float)src[IDX_B], 255.0f);
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = divf((float)dst[IDX_R], 255.0f);
    float Dg = divf((float)dst[IDX_G], 255.0f);
    float Db = divf((float)dst[IDX_B], 255.0f);
    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = mulf(Da, subf(1.0f, Sa));
    CHECK_RA(Ra);

    float Rr = divf(mulf(Dr, subf(1.0f, Sr)), Ra);
    float Rg = divf(mulf(Dg, subf(1.0f, Sg)), Ra);
    float Rb = divf(mulf(Db, subf(1.0f, Sb)), Ra);

    dst[IDX_R] = (uint8_t)mulf(Rr, 255.0f);
    dst[IDX_G] = (uint8_t)mulf(Rg, 255.0f);
    dst[IDX_B] = (uint8_t)mulf(Rb, 255.0f);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_subtract(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_subtract(dst, src);
        src += 4;
        dst += 4;
    }
}

/* min(SrcOver, DstOver) */
static inline void _blend_darken(uint8_t *dst, uint8_t *src)
{
    float Sr = (float)src[IDX_R];
    float Sg = (float)src[IDX_G];
    float Sb = (float)src[IDX_B];
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = (float)dst[IDX_R];
    float Dg = (float)dst[IDX_G];
    float Db = (float)dst[IDX_B];
    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = addf(Sa, mulf(Da, subf(1.0f, Sa)));
    float Ra_d = addf(Da, mulf(Sa, subf(1.0f, Da)));
    if (Ra > Ra_d)
        Ra = Ra_d;
    CHECK_RA(Ra);

    float Rr = addf(Sr, mulf(Dr, subf(1.0f, Sa)));
    float Rg = addf(Sg, mulf(Dg, subf(1.0f, Sa)));
    float Rb = addf(Sb, mulf(Db, subf(1.0f, Sa)));

    float Rr_d = addf(Dr, mulf(Sr, subf(1.0f, Da)));
    float Rg_d = addf(Dg, mulf(Sg, subf(1.0f, Da)));
    float Rb_d = addf(Db, mulf(Sb, subf(1.0f, Da)));

    if (Rr > Rr_d)
        Rr = Rr_d;
    if (Rg > Rg_d)
        Rg = Rg_d;
    if (Rb > Rb_d)
        Rb = Rb_d;

    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_darken(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_darken(dst, src);
        src += 4;
        dst += 4;
    }
}

/* max(SrcOver, DstOver) */
static inline void _blend_lighten(uint8_t *dst, uint8_t *src)
{
    float Sr = (float)src[IDX_R];
    float Sg = (float)src[IDX_G];
    float Sb = (float)src[IDX_B];
    float Sa = divf((float)src[IDX_A], 255.0f);

    float Dr = (float)dst[IDX_R];
    float Dg = (float)dst[IDX_G];
    float Db = (float)dst[IDX_B];
    float Da = divf((float)dst[IDX_A], 255.0f);

    float Ra = addf(Sa, mulf(Da, subf(1.0f, Sa)));
    float Ra_d = addf(Da, mulf(Sa, subf(1.0f, Da)));
    if (Ra < Ra_d)
        Ra = Ra_d;
    CHECK_RA(Ra);

    float Rr = addf(Sr, mulf(Dr, subf(1.0f, Sa)));
    float Rg = addf(Sg, mulf(Dg, subf(1.0f, Sa)));
    float Rb = addf(Sb, mulf(Db, subf(1.0f, Sa)));

    float Rr_d = addf(Dr, mulf(Sr, subf(1.0f, Da)));
    float Rg_d = addf(Dg, mulf(Sg, subf(1.0f, Da)));
    float Rb_d = addf(Db, mulf(Sb, subf(1.0f, Da)));

    if (Rr < Rr_d)
        Rr = Rr_d;
    if (Rg < Rg_d)
        Rg = Rg_d;
    if (Rb < Rb_d)
        Rb = Rb_d;

    dst[IDX_R] = (uint8_t)divf(Rr, Ra);
    dst[IDX_G] = (uint8_t)divf(Rg, Ra);
    dst[IDX_B] = (uint8_t)divf(Rb, Ra);
    dst[IDX_A] = (uint8_t)mulf(Ra, 255.0f);
}
static void blend_lighten(uint8_t *dst, uint8_t *src, int pixels)
{
    for (int i = 0; i < pixels; i++) {
        _blend_lighten(dst, src);
        src += 4;
        dst += 4;
    }
}

/**************************** load buffer functions ***************************/

#define OPA2A(a, opa)    ((opa > 0) ? (255-opa) : a)
static int loadbuf_rgba8888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 4);
        buf[IDX_R] = (c >> 0) & 0xff;
        buf[IDX_G] = (c >> 8) & 0xff;
        buf[IDX_B] = (c >> 16) & 0xff;
        buf[IDX_A] = OPA2A((c >> 24) & 0xff, opa);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int loadbuf_bgra8888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 4);
        buf[IDX_B] = (c >> 0) & 0xff;
        buf[IDX_G] = (c >> 8) & 0xff;
        buf[IDX_R] = (c >> 16) & 0xff;
        buf[IDX_A] = OPA2A((c >> 24) & 0xff, opa);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int loadbuf_argb8888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 4);
        buf[IDX_A] = OPA2A((c >> 0) & 0xff, opa);
        buf[IDX_R] = (c >> 8) & 0xff;
        buf[IDX_G] = (c >> 16) & 0xff;
        buf[IDX_B] = (c >> 24) & 0xff;
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int loadbuf_abgr8888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 4);
        buf[IDX_A] = OPA2A((c >> 0) & 0xff, opa);
        buf[IDX_B] = (c >> 8) & 0xff;
        buf[IDX_G] = (c >> 16) & 0xff;
        buf[IDX_R] = (c >> 24) & 0xff;
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int loadbuf_rgbx8888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 4);
        buf[IDX_R] = (c >> 0) & 0xff;
        buf[IDX_G] = (c >> 8) & 0xff;
        buf[IDX_B] = (c >> 16) & 0xff;
        buf[IDX_A] = opa;
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int loadbuf_bgrx8888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 4);
        buf[IDX_B] = (c >> 0) & 0xff;
        buf[IDX_G] = (c >> 8) & 0xff;
        buf[IDX_A] = (c >> 16) & 0xff;
        buf[IDX_A] = opa;
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int loadbuf_xrgb8888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 4);
        buf[IDX_A] = opa;
        buf[IDX_R] = (c >> 8) & 0xff;
        buf[IDX_G] = (c >> 16) & 0xff;
        buf[IDX_B] = (c >> 24) & 0xff;
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int loadbuf_xbgr8888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 4);
        buf[IDX_A] = opa;
        buf[IDX_B] = (c >> 8) & 0xff;
        buf[IDX_G] = (c >> 16) & 0xff;
        buf[IDX_R] = (c >> 24) & 0xff;
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int loadbuf_rgb888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 3);
        buf[IDX_R] = (c >> 0) & 0xff;
        buf[IDX_G] = (c >> 8) & 0xff;
        buf[IDX_B] = (c >> 16) & 0xff;
        buf[IDX_A] = opa;
        buf += 4;
        colorp += 3;
    }
    return pixels * 3;
}

static int loadbuf_bgr888(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 3);
        buf[IDX_B] = (c >> 0) & 0xff;
        buf[IDX_G] = (c >> 8) & 0xff;
        buf[IDX_R] = (c >> 16) & 0xff;
        buf[IDX_A] = opa;
        buf += 4;
        colorp += 3;
    }
    return pixels * 3;
}

static int loadbuf_rgb565(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 2);
        buf[IDX_R] = ((c >> 0) & 0x1f) << 3;
        buf[IDX_G] = ((c >> 5) & 0x3f) << 2;
        buf[IDX_B] = ((c >> 11) & 0x1f) << 3;
        buf[IDX_A] = opa;
        buf += 4;
        colorp += 2;
    }
    return pixels * 2;
}

static int loadbuf_bgr565(uint8_t *buf, uint8_t *colorp, int pixels, blend_opacity_t opa)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        memcpy(&c, colorp, 2);
        buf[IDX_B] = ((c >> 0) & 0x1f) << 3;
        buf[IDX_G] = ((c >> 5) & 0x3f) << 2;
        buf[IDX_R] = ((c >> 11) & 0x1f) << 3;
        buf[IDX_A] = opa;
        buf += 4;
        colorp += 2;
    }
    return pixels * 2;
}

/********************************* store buffer functions ******************************/

static int storebuf_rgba8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_R];
        c |= buf[IDX_G] << 8;
        c |= buf[IDX_B] << 16;
        c |= buf[IDX_A] << 24;
        memcpy(colorp, &c, 4);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int storebuf_bgra8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_B];
        c |= buf[IDX_G] << 8;
        c |= buf[IDX_R] << 16;
        c |= buf[IDX_A] << 24;
        memcpy(colorp, &c, 4);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int storebuf_argb8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_A];
        c |= buf[IDX_R] << 8;
        c |= buf[IDX_G] << 16;
        c |= buf[IDX_B] << 24;
        memcpy(colorp, &c, 4);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int storebuf_abgr8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_A];
        c |= buf[IDX_B] << 8;
        c |= buf[IDX_G] << 16;
        c |= buf[IDX_R] << 24;
        memcpy(colorp, &c, 4);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int storebuf_rgbx8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_R];
        c |= buf[IDX_G] << 8;
        c |= buf[IDX_B] << 16;
        c |= buf[IDX_A] << 24;
        memcpy(colorp, &c, 4);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int storebuf_bgrx8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_B];
        c |= buf[IDX_G] << 8;
        c |= buf[IDX_R] << 16;
        c |= buf[IDX_A] << 24;
        memcpy(colorp, &c, 4);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int storebuf_xrgb8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_A];
        c |= buf[IDX_R] << 8;
        c |= buf[IDX_G] << 16;
        c |= buf[IDX_B] << 24;
        memcpy(colorp, &c, 4);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int storebuf_xbgr8888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_A];
        c |= buf[IDX_R] << 8;
        c |= buf[IDX_G] << 16;
        c |= buf[IDX_B] << 24;
        memcpy(colorp, &c, 4);
        buf += 4;
        colorp += 4;
    }
    return pixels * 4;
}

static int storebuf_rgb888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_R];
        c |= buf[IDX_G] << 8;
        c |= buf[IDX_B] << 16;
        memcpy(colorp, &c, 3);
        buf += 4;
        colorp += 3;
    }
    return pixels * 3;
}

static int storebuf_bgr888(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = buf[IDX_B];
        c |= buf[IDX_G] << 8;
        c |= buf[IDX_R] << 16;
        memcpy(colorp, &c, 3);
        buf += 4;
        colorp += 3;
    }
    return pixels * 3;
}

static int storebuf_rgb565(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = (buf[IDX_R] >> 3) & 0x1f;
        c |= ((buf[IDX_G] >> 2) & 0x3f) << 5;
        c |= ((buf[IDX_B] >> 3) & 0x1f) << 11;
        memcpy(colorp, &c, 2);
        buf += 4;
        colorp += 2;
    }
    return pixels * 2;
}

static int storebuf_bgr565(uint8_t *buf, uint8_t *colorp, int pixels)
{
    uint32_t c = 0;
    for (int i = 0; i < pixels; i++) {
        c = (buf[IDX_B] >> 3) & 0x1f;
        c |= ((buf[IDX_G] >> 2) & 0x3f) << 5;
        c |= ((buf[IDX_R] >> 3) & 0x1f) << 11;
        memcpy(colorp, &c, 2);
        buf += 4;
        colorp += 2;
    }
    return pixels * 2;
}

/**************************** blend pipeline ********************************/

struct blend_func {
    int index;
    void *func;
};

static struct blend_func loadbuf_func_list[] = {
    { BLEND_COLOR_RGBA8888, loadbuf_rgba8888 },
    { BLEND_COLOR_BGRA8888, loadbuf_bgra8888 },
    { BLEND_COLOR_ARGB8888, loadbuf_argb8888 },
    { BLEND_COLOR_ABGR8888, loadbuf_abgr8888 },
    { BLEND_COLOR_RGBX8888, loadbuf_rgbx8888 },
    { BLEND_COLOR_BGRX8888, loadbuf_bgrx8888 },
    { BLEND_COLOR_XRGB8888, loadbuf_xrgb8888 },
    { BLEND_COLOR_XBGR8888, loadbuf_xbgr8888 },
    { BLEND_COLOR_RGB888, loadbuf_rgb888 },
    { BLEND_COLOR_BGR888, loadbuf_bgr888 },
    { BLEND_COLOR_RGB565, loadbuf_rgb565 },
    { BLEND_COLOR_BGR565, loadbuf_bgr565 },
};

static struct blend_func storebuf_func_list[] = {
    { BLEND_COLOR_RGBA8888, storebuf_rgba8888 },
    { BLEND_COLOR_BGRA8888, storebuf_bgra8888 },
    { BLEND_COLOR_ARGB8888, storebuf_argb8888 },
    { BLEND_COLOR_ABGR8888, storebuf_abgr8888 },
    { BLEND_COLOR_RGBX8888, storebuf_rgbx8888 },
    { BLEND_COLOR_BGRX8888, storebuf_bgrx8888 },
    { BLEND_COLOR_XRGB8888, storebuf_xrgb8888 },
    { BLEND_COLOR_XBGR8888, storebuf_xbgr8888 },
    { BLEND_COLOR_RGB888, storebuf_rgb888 },
    { BLEND_COLOR_BGR888, storebuf_bgr888 },
    { BLEND_COLOR_RGB565, storebuf_rgb565 },
    { BLEND_COLOR_BGR565, storebuf_bgr565 },
};

static struct blend_func blend_func_list[] = {
    { BLEND_NONE, blend_none },
    { BLEND_SRC_OVER, blend_src_over },
    { BLEND_DST_OVER, blend_dst_over },
    { BLEND_SRC_IN, blend_src_in },
    { BLEND_DST_IN, blend_dst_in },
    { BLEND_SRC_OUT, blend_src_out },
    { BLEND_DST_OUT, blend_dst_out },
    { BLEND_MULTIPLY, blend_multiply },
    { BLEND_SCREEN, blend_screen },
    { BLEND_DARKEN, blend_darken },
    { BLEND_LIGHTEN, blend_lighten },
    { BLEND_ADDITIVE, blend_additive },
    { BLEND_SUBTRACT, blend_subtract },
};

static int blend_pipeline_init(blend_pipeline_t *pipe,
                               blend_color_format_t src_format,
                               blend_color_format_t dst_format,
                               blend_mode_t blend)
{
    if (!pipe)
        return -1;

    pipe->load_srcbuf = NULL;
    pipe->load_dstbuf = NULL;
    pipe->store_dstbuf = NULL;
    pipe->blend = NULL;

    for (int i = 0; i < sizeof(loadbuf_func_list)/sizeof(struct blend_func); i++) {
        if (src_format == loadbuf_func_list[i].index) {
            pipe->load_srcbuf = loadbuf_func_list[i].func;
            break;
        }
    }

    for (int i = 0; i < sizeof(loadbuf_func_list)/sizeof(struct blend_func); i++) {
        if (dst_format == loadbuf_func_list[i].index) {
            pipe->load_dstbuf = loadbuf_func_list[i].func;
            break;
        }
    }

    for (int i = 0; i < sizeof(storebuf_func_list)/sizeof(struct blend_func); i++) {
        if (dst_format == storebuf_func_list[i].index) {
            pipe->store_dstbuf = storebuf_func_list[i].func;
            break;
        }
    }

    for (int i = 0; i < sizeof(blend_func_list)/sizeof(struct blend_func); i++) {
        if (blend == blend_func_list[i].index) {
            pipe->blend = blend_func_list[i].func;
            break;
        }
    }

    if (!pipe->load_srcbuf || !pipe->load_dstbuf || !pipe->store_dstbuf || !pipe->blend)
        return -1;
    return 0;
}

static uint8_t *blend_rotate(blend_buffer_t *buf, blend_rect_t *rect, blend_transform_t *transform,
                            int x, int y)
{
    /* Use rect center point as the rotation base point */
    float cx = (float)rect->x + (float)rect->w/2;
    float cy = (float)rect->y + (float)rect->h/2;
#if 0
    float fx = (float)x;
    float fy = (float)y;
    float radius = sqrtf(powf(fx-cx, 2.0f)+powf(fy-cy, 2.0f));
    float radian = atan2f(fy-cy, fx-cx) + DEG2RAD(transform->rotate);
    int rotated_x = (int)roundf((radius * cosf(radian) + cx));
    int rotated_y = (int)roundf((radius * sinf(radian) + cy));
#else
    float fx = (float)x - cx;
    float fy = (float)y - cy;
    float cv = transform->cos_r;
    float sv = transform->sin_r;
    float tx = fx * cv - fy * sv;
    float ty = fy * cv + fx * sv;
    int rotated_x = (int)roundf(tx) + cx;
    int rotated_y = (int)roundf(ty) + cy;
#endif

    if (rotated_x >= 0 && rotated_x < buf->width &&
        rotated_y >= 0 && rotated_y < buf->height) {
        int bpp = blend_bytes_per_pixel(buf->format);
        int offs = (rotated_y * buf->width + rotated_x) * bpp;
        return (buf->data + offs);
    }
    return NULL;
}

int blend_blit_neon(blend_buffer_t *dst, blend_buffer_t *src, blend_rect_t *rect,
               blend_transform_t *transform, blend_mode_t blend, blend_opacity_t opa)
{
    int ret = 0;
    int target_x = 0;
    int target_y = 0;
    bool need_transform = false;
    uint32_t src_bpp, dst_bpp;
    uint32_t src_stride, dst_stride;
    uint32_t scaled_w, scaled_h;
    uint8_t *src_buf = NULL;
    uint8_t *dst_buf = NULL;
    blend_rect_t src_rect;
    blend_rect_t dst_rect;
    blend_pipeline_t pipe;

    if (!dst || !src)
        return -1;
    if (!dst->data || !src->data)
        return -1;

    if (rect) {
        src_rect.x = rect->x;
        src_rect.y = rect->y;
        src_rect.w = (rect->x + rect->w > src->width) ? (src->width - rect->x) : rect->w;
        src_rect.h = (rect->y + rect->h > src->height) ? (src->height - rect->y) : rect->h;
    } else {
        src_rect.x = 0;
        src_rect.y = 0;
        src_rect.w = src->width;
        src_rect.h = src->height;
    }

    scaled_w = src_rect.w;
    scaled_h = src_rect.h;

    if (transform) {
        target_x = transform->target_x;
        target_y = transform->target_y;

        if (transform->rotate > 0)
            need_transform = true;

        if (transform->scale_x != 1.0f) {
            need_transform = true;
            scaled_w = (uint32_t)roundf(src_rect.w * transform->scale_x);
        }
        if (transform->scale_y != 1.0f) {
            need_transform = true;
            scaled_h = (uint32_t)roundf(src_rect.h * transform->scale_y);
        }
    }

    dst_rect.x = (target_x < dst->width) ? target_x : 0;
    dst_rect.y = (target_y < dst->height) ? target_y : 0;
    dst_rect.w = dst->width - dst_rect.x;
    dst_rect.h = dst->height - dst_rect.y;

    if (dst_rect.w > scaled_w)
        dst_rect.w = scaled_w;
    if (dst_rect.h > scaled_h)
        dst_rect.h = scaled_h;

#if 0
    TRACE(0, "## blend_blit_sw: src_rect [%d, %d, %d, %d], dst_rect [%d, %d, %d, %d]",
            src_rect.x, src_rect.y, src_rect.w, src_rect.h,
            dst_rect.x, dst_rect.y, dst_rect.w, dst_rect.h);
#endif

    if (dst_rect.w == 0 || dst_rect.h == 0 ||
        src_rect.w == 0 || src_rect.h == 0)
        return 0;

    src_buf = BLEND_MALLOC(dst_rect.w * 4);
    if (!src_buf) {
        ret = -1;
        goto exit;
    }

    dst_buf = BLEND_MALLOC(dst_rect.w * 4);
    if (!dst_buf) {
        ret = -1;
        goto exit;
    }

    if (blend_pipeline_init(&pipe, src->format, dst->format, blend) != 0) {
        ret = -1;
        goto exit;
    }

    src_bpp = blend_bytes_per_pixel(src->format);
    dst_bpp = blend_bytes_per_pixel(dst->format);

    src_stride = src->width * src_bpp;
    dst_stride = dst->width * dst_bpp;

    if (!need_transform) {
        uint32_t src_offs = src_rect.x * src_bpp;
        uint32_t dst_offs = dst_rect.x * dst_bpp;

        uint8_t *src_row = src->data + (src_rect.y * src_stride);
        uint8_t *dst_row = dst->data + (dst_rect.y * dst_stride);

        for (int y = 0; y < dst_rect.h; y++) {
            uint8_t *s = src_row + src_offs;
            uint8_t *d = dst_row + dst_offs;
            int pixels = dst_rect.w;

            pipe.load_srcbuf(src_buf, s, pixels, opa);
            pipe.load_dstbuf(dst_buf, d, pixels, 0);
            pipe.blend(dst_buf, src_buf, pixels);
            pipe.store_dstbuf(dst_buf, d, pixels);

            src_row += src_stride;
            dst_row += dst_stride;
        }

    } else {
        for (int y = 0; y < dst_rect.h; y++) {
            int dst_y = y + dst_rect.y;
            int src_y = (int)roundf((float)y / transform->scale_y) + src_rect.y;
            for (int x = 0; x < dst_rect.w; x++) {
                int dst_x = x + dst_rect.x;
                int src_x = (int)roundf((float)x / transform->scale_x) + src_rect.x;
                uint8_t *s = src->data + (src_y * src_stride + src_x * src_bpp);
                uint8_t *d;
                if (transform->rotate > 0) {
                    d = blend_rotate(dst, &dst_rect, transform, dst_x, dst_y);
                    if (!d)
                        continue;
                } else {
                    d = dst->data + (dst_y * dst_stride + dst_x * dst_bpp);
                }

                pipe.load_srcbuf(src_buf, s, 1, opa);
                pipe.load_dstbuf(dst_buf, d, 1, 0);
                pipe.blend(dst_buf, src_buf, 1);
                pipe.store_dstbuf(dst_buf, d, 1);

                /* simple fix the skipped pixels */
                if (x > 0 && x < dst_rect.w && y > 0 && y < dst_rect.h) {
                    if (transform->rotate > 0 && transform->rotate < 180) {
                        d += dst_bpp;
                        pipe.store_dstbuf(dst_buf, d, 1);
                        d += dst_stride;
                        pipe.store_dstbuf(dst_buf, d, 1);
                    } else if (transform->rotate > 180 && transform->rotate < 360) {
                        d -= dst_bpp;
                        pipe.store_dstbuf(dst_buf, d, 1);
                        d -= dst_stride;
                        pipe.store_dstbuf(dst_buf, d, 1);
                    }
                }
            }
        }
    }

exit:
    if (src_buf)
        BLEND_FREE(src_buf);
    if (dst_buf)
        BLEND_FREE(dst_buf);
    return ret;
}

int blend_clear_neon(blend_buffer_t *dst, uint32_t rgba)
{
    blend_pipeline_t pipe;
    uint32_t bpp;

    if (!dst)
        return -1;
    if (!dst->data)
        return -1;

    if (blend_pipeline_init(&pipe, BLEND_COLOR_RGBA8888, dst->format, BLEND_NONE) != 0)
        return -1;

    bpp = blend_bytes_per_pixel(dst->format);

    for (int y = 0; y < dst->height; y++) {
        uint8_t *row = dst->data + (y * dst->width * bpp);
        for (int x = 0; x < dst->width; x++) {
            uint8_t *p = row + x * bpp;
            pipe.store_dstbuf((uint8_t *)&rgba, p, 1);
        }
    }
    return 0;
}

#endif /* ENABLE_NEON */
