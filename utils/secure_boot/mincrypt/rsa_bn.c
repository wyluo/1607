/***************************************************************************
 *
 * Copyright 2022 BES.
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
#include "rsa_bn.h"
#include "string.h"

#ifdef HOST_TOOL_BUILD
#include "stdio.h"
#ifndef TRACE
#define TRACE(n, str, ...)              do { printf(str, __VA_ARGS__); } while (0)
#endif
static _inline uint32_t __CLZ(uint32_t v)
{
    uint32_t i = 32;

    while (i--) {
        if (v & (1 << i)) {
            return 31 - i;
        }
    }
    return 32;
}
#else
#include "cmsis.h"
#include "hal_timer.h"
#include "hal_trace.h"
#endif

#define DEFAULT_NWORDS      (RSANUMBYTES / 4)

#define MAX_NWORDS          (RSANUMBYTES / 4 * 2 + 1)

void rsa_bn_mul_u32_u32(uint32_t p[2], uint32_t x, uint32_t y)
{
    uint64_t z = (uint64_t)x * y;
    p[1] = (uint32_t)(z >> 32);
    p[0] = (uint32_t)z;
}

uint32_t rsa_bn_div_u64_u32(uint32_t *pq, uint32_t *pr, const uint32_t u[2], uint32_t v)
{
    uint64_t u64v, q64v;

    u64v = (uint64_t)u[1] << 32 | u[0];
    q64v = u64v / v;
    if (pq) {
        *pq = (uint32_t)q64v;
    }
    if (pr) {
        *pr = u64v % v;
    }
    return (uint32_t)(q64v >> 32);
}

void rsa_bn_power_of_2(uint32_t out[], uint32_t nwords, uint32_t exp)
{
    uint32_t i, n, bits;

    n = exp / 32;
    bits = exp % 32;

    for (i = 0; i < nwords; i++) {
        out[i] = 0;
    }
    out[n] |= (1 << bits);
}

void rsa_bn_set_u32(uint32_t out[], uint32_t nwords, uint32_t v)
{
    uint32_t i;

    out[0] = v;
    for (i = 1; i < nwords; i++) {
        out[i] = 0;
    }
}

void rsa_bn_set_val(uint32_t out[], const uint32_t n[], uint32_t nwords)
{
    uint32_t i;

    for (i = 0; i < nwords; i++) {
        out[i] = n[i];
    }
}

int rsa_bn_is_0(const uint32_t n[], uint32_t nwords)
{
    uint32_t i;

    for (i = 0; i < nwords; i++) {
        if (n[i]) {
            return false;
        }
    }

    return true;
}

uint32_t rsa_bn_valid_words(const uint32_t n[], uint32_t nwords)
{
    uint32_t i;

    for (i = 0; i < nwords; i++) {
        if (n[nwords - 1 - i]) {
            return nwords - i;
        }
    }
    return 0;
}

uint32_t rsa_bn_shift_left(uint32_t out[], const uint32_t n[], uint32_t nwords, uint32_t shift)
{
    uint32_t i, bit_words, bits;
    uint32_t ov1, ov2, next_ov;
    uint32_t h_bits;
    uint32_t mask;

    if (shift >= 32) {
        bit_words = shift / 32;
        bits = shift % 32;
        for (i = 0; i < nwords; i++) {
            if (i < bit_words) {
                out[i] = 0;
            } else {
                out[i] = n[i - bit_words];
            }
        }
        ov1 = n[nwords - bit_words] << bits;
        if (bits == 0) {
            return ov1;
        }
    } else {
        bits = shift;
        ov1 = 0;
    }

    h_bits = 32 - bits;
    mask = ~((uint32_t)(1 << h_bits) - 1);
    //mask = ~((uint32_t)~0UL >> bits);
    ov2 = 0;
    for (i = 0; i < nwords; i++) {
        next_ov = (n[i] & mask) >> h_bits;
        out[i] = (n[i] << bits) | ov2;
        ov2 = next_ov;
    }

    return (ov1 | ov2);
}

void rsa_bn_shift_right(uint32_t out[], const uint32_t n[], uint32_t nwords, uint32_t shift)
{
    uint32_t i, bit_words, bits;
    uint32_t h_bits;
    uint32_t mask;
    uint32_t ov, next_ov;

    if (shift >= 32) {
        bit_words = shift / 32;
        bits = shift % 32;
        for (i = 0; i < nwords; i++) {
            if ((i + bit_words) < nwords) {
                out[i] = n[i + bit_words];
            } else {
                out[i] = 0;
            }
        }
        if (bits == 0) {
            return;
        }
    } else {
        bits = shift;
    }

    mask = (1 << bits) - 1;

    h_bits = 32 - bits;
    ov = 0;
    i = nwords;
    while (i--) {
        next_ov = (n[i] & mask) << h_bits;
        out[i] = (n[i] >> bits) | ov;
        ov = next_ov;
    }
}

void rsa_bn_div_bn_u32(uint32_t q[], uint32_t *pr, const uint32_t u[], uint32_t nwords, uint32_t v)
{
    uint32_t i;
    uint32_t dw[2], r;
    uint32_t shift;

    shift = __CLZ(v);

    v <<= shift;
    r = rsa_bn_shift_left(q, u, nwords, shift);

    i = nwords;
    while (i--) {
        dw[1] = r;
        dw[0] = q[i];
        rsa_bn_div_u64_u32(&q[i], &r, dw, v);
    }

    if (pr) {
        r >>= shift;
        *pr = r;
    }
}

int rsa_bn_compare_bn_u32(const uint32_t a[], uint32_t nwords, uint32_t b)
{
    uint32_t i;

    for (i = 1; i < nwords; i++) {
        if (a[i]) {
            return 1;
        }
    }
    if (a[0] > b) {
        return 1;
    }
    if (a[0] < b) {
        return -1;
    }
    return 0;
}

int rsa_bn_compare(const uint32_t a[], const uint32_t b[], uint32_t nwords)
{
    while (nwords--) {
        if (a[nwords] > b[nwords])
            return 1;
        if (a[nwords] < b[nwords])
            return -1;
    }

    return 0;
}

int rsa_bn_is_equal(const uint32_t a[], const uint32_t b[], uint32_t nwords)
{
    return (rsa_bn_compare(a, b, nwords) == 0);
}

int rsa_bn_qhat_bad(uint32_t qhat, uint32_t mul, uint32_t h_limit, uint32_t l_limit)
{
    uint32_t dw[2];

    rsa_bn_mul_u32_u32(dw, qhat, mul);
    if (dw[1] < h_limit)
        return 0;
    else if (dw[1] > h_limit)
        return 1;
    else if (dw[0] > l_limit)
        return 1;

    return 0;
}

uint32_t rsa_bn_mult_sub(uint32_t ah, uint32_t a[], const uint32_t b[], uint32_t nwords, uint32_t m)
{
    uint32_t i;
    uint32_t dw[2];
    uint32_t borrow, next_borrow;

    if (m == 0) {
        return ah;
    }

    borrow = 0;

    for (i = 0; i < nwords; i++) {
        rsa_bn_mul_u32_u32(dw, m, b[i]);
        if (a[i] < borrow) {
            next_borrow = 1;
        } else {
            next_borrow = 0;
        }
        a[i] -= borrow;

        if (a[i] < dw[0]) {
            next_borrow++;
        }
        a[i] -= dw[0];
        borrow = next_borrow + dw[1];
    }

    ah -= borrow;

    return ah;
}

uint32_t rsa_bn_add(uint32_t out[], const uint32_t a[], const uint32_t b[], uint32_t nwords)
{
    uint32_t ov;
    uint32_t i;

    ov = 0;

    for (i = 0; i < nwords; i++) {
        out[i] = a[i] + ov;
        if (out[i] < ov) {
            ov = 1;
        } else {
            ov = 0;
        }

        out[i] += b[i];
        if (out[i] < b[i]) {
            ov++;
        }
    }

    return ov;
}

void rsa_bn_subtract(uint32_t out[], const uint32_t a[], const uint32_t b[], uint32_t nwords)
{
    uint32_t borrow, next_borrow;
    uint32_t i;

    borrow = 0;

    for (i = 0; i < nwords; i++) {
        if (a[i] < borrow) {
            next_borrow = 1;
        } else {
            next_borrow = 0;
        }
        out[i] = a[i] - borrow;

        if (out[i] < b[i]) {
            next_borrow++;
        }
        out[i] -= b[i];
        borrow = next_borrow;
    }
}

void rsa_bn_multiply(uint32_t out[], const uint32_t x[], const uint32_t y[], uint32_t nwords)
{
    uint32_t i, j;
    uint32_t ov;
    uint32_t dw[2];

    for (i = 0; i < nwords; i++) {
        out[i] = 0;
    }

    for (i = 0; i < nwords; i++) {
        if (y[i] == 0) {
            continue;
        }
        ov = 0;
        for (j = 0; i + j < nwords; j++) {
            rsa_bn_mul_u32_u32(dw, x[i], y[j]);

            dw[0] += ov;
            if (dw[0] < ov) {
                dw[1]++;
            }
            dw[0] += out[i + j];
            if (dw[0] < out[i + j]) {
                dw[1]++;
            }

            out[i + j] = dw[0];
            ov = dw[1];
        }
    }
}

void rsa_bn_div(uint32_t q[], uint32_t r[], const uint32_t u[], uint32_t un, const uint32_t v[], uint32_t vn)
{
    static uint32_t v_norm[DEFAULT_NWORDS];

    uint32_t shift;
    uint32_t v_cnt, u_cnt;
    uint32_t i;
    uint32_t ov;
    uint32_t qhat, rhat;
    uint32_t dw[2];
    uint32_t *r_tmp;
    int qhat_bad;
    int ret;

    rsa_bn_set_u32(q, un, 0);
    rsa_bn_set_u32(r, un, 0);

    v_cnt = (int)rsa_bn_valid_words(v, vn);
    if (v_cnt == 0) {
        return;
    }
    if (v_cnt == 1) {
        rsa_bn_div_bn_u32(q, &r[0], u, un, v[0]);
        return;
    }

    u_cnt = (int)rsa_bn_valid_words(u, un);
    if (u_cnt < v_cnt) {
        rsa_bn_set_val(r, u, un);
        return;
    }
    if (u_cnt == v_cnt) {
        ret = rsa_bn_compare(u, v, (uint32_t)v_cnt);
        if (ret < 0) {
            rsa_bn_set_val(r, u, un);
            return;
        } else if (ret == 0) {
            rsa_bn_set_u32(q, un, 1);
            return;
        }
    }

    shift = __CLZ(v[v_cnt - 1]);

    rsa_bn_shift_left(v_norm, v, v_cnt, shift);
    dw[0] = rsa_bn_shift_left(r, u, u_cnt, shift);

    i = u_cnt - v_cnt + 1;
    while (i--) {
        qhat_bad = true;
        dw[1] = dw[0];
        dw[0] = r[i + v_cnt - 1];

        ov = rsa_bn_div_u64_u32(&qhat, &rhat, dw, v_norm[v_cnt - 1]);
        if (ov) {
            qhat = (uint32_t)~0UL;
            rhat = r[i + v_cnt - 1];
            rhat += v_norm[v_cnt - 1];
            if (rhat < v_norm[v_cnt - 1]) {
                qhat_bad = false;
            }
        }

        if (qhat && qhat_bad) {
            qhat_bad = rsa_bn_qhat_bad(qhat, v_norm[v_cnt - 2], rhat, r[i + v_cnt - 2]);
        }
        if (qhat && qhat_bad) {
            qhat--;
            rhat += v_norm[v_cnt - 1];
            if (rhat >= v_norm[v_cnt - 1]) {
                if (rsa_bn_qhat_bad(qhat, v_norm[v_cnt - 2], rhat, r[i + v_cnt - 2])) {
                    qhat--;
                }
            }
        }
        q[i] = qhat;
        r_tmp = &r[i];

        ov = rsa_bn_mult_sub(dw[1], r_tmp, v_norm, (uint32_t)v_cnt, qhat);
        if (ov) {
            q[i]--;
            ov = rsa_bn_add(r_tmp, r_tmp, v_norm, (uint32_t)v_cnt);
        }

        dw[0] = r[i + v_cnt - 1];
    }

    for (i = v_cnt; i < u_cnt; i++) {
        r[i] = 0;
    }

    rsa_bn_shift_right(r, r, v_cnt, shift);
}

void rsa_bn_mod_inv(uint32_t inv[], const uint32_t u[], const uint32_t v[], uint32_t nwords)
{
    static uint32_t u1[DEFAULT_NWORDS];
    static uint32_t u3[DEFAULT_NWORDS];
    static uint32_t v1[DEFAULT_NWORDS];
    static uint32_t v3[DEFAULT_NWORDS];
    static uint32_t t1[DEFAULT_NWORDS];
    static uint32_t t3[DEFAULT_NWORDS];
    static uint32_t  q[DEFAULT_NWORDS];
    static uint32_t  w[DEFAULT_NWORDS];

    int odd_loop = false;

    rsa_bn_set_u32(u1, nwords, 1);
    rsa_bn_set_val(u3, u, nwords);
    rsa_bn_set_u32(v1, nwords, 0);
    rsa_bn_set_val(v3, v, nwords);

    while (!rsa_bn_is_0(v3, nwords)) {
        rsa_bn_div(q, t3, u3, nwords, v3, nwords);
        rsa_bn_multiply(w, q, v1, nwords);
        rsa_bn_add(t1, u1, w, nwords);

        rsa_bn_set_val(u1, v1, nwords);
        rsa_bn_set_val(v1, t1, nwords);
        rsa_bn_set_val(u3, v3, nwords);
        rsa_bn_set_val(v3, t3, nwords);

        odd_loop = !odd_loop;
    }

    if (odd_loop) {
        rsa_bn_subtract(inv, v, u1, nwords);
    } else {
        rsa_bn_set_val(inv, u1, nwords);
    }

    if (rsa_bn_compare_bn_u32(u3, nwords, 1) != 0) {
        rsa_bn_set_u32(inv, 0, nwords);
    }
}

void rsa_bn_modulo(uint32_t r[], const uint32_t u[], uint32_t un,
                   const uint32_t v[], uint32_t vn)
{

    static uint32_t quo[MAX_NWORDS];
    static uint32_t rem[MAX_NWORDS];

    rsa_bn_div(quo, rem, u, un, v, vn);
    rsa_bn_set_val(r, rem, vn);
}

void rsa_bn_print(const uint32_t *a, uint32_t nwords)
{
    while (nwords--) {
        TRACE(TR_ATTR_NO_TS | TR_ATTR_NO_LF, "%08X", a[nwords]);
    }
}

uint32_t rsa_bn_get_n0_inv(const uint32_t n[])
{
    static uint32_t b[DEFAULT_NWORDS];
    static uint32_t mi[DEFAULT_NWORDS];

    rsa_bn_power_of_2(b, DEFAULT_NWORDS, 32);
    rsa_bn_mod_inv(mi, n, b, DEFAULT_NWORDS);
    return ((uint32_t)~0UL - mi[0] + 1);
}

void rsa_bn_get_rr(uint32_t rr[], const uint32_t n[])
{
    static uint32_t r[MAX_NWORDS];

    rsa_bn_power_of_2(r, sizeof(r) / sizeof(r[0]), RSANUMBYTES * 8 * 2);
    rsa_bn_modulo(rr, r, sizeof(r) / sizeof(r[0]), n, DEFAULT_NWORDS);
}

int rsa_bn_get_pub_key(struct RSAPublicKey *key, const uint32_t n[], uint32_t nwords)
{
    uint32_t i;

    if (nwords != DEFAULT_NWORDS) {
        return 1;
    }

    if (key->n < n) {
        for (i = 0; i < DEFAULT_NWORDS; i++) {
            key->n[i] = n[i];
        }
    } else if (key->n > n) {
        i = DEFAULT_NWORDS;
        while (i--) {
            key->n[i] = n[i];
        }
    }

    key->n0inv = rsa_bn_get_n0_inv(key->n);
    rsa_bn_get_rr(key->rr, key->n);

    return 0;
}
