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

/**
 * BLE PTS SMP test commands
 * Only calls interfaces from bthost/host/src/stack/
 */

#include <string.h>
#include "app_pts_bthost.h"
#include "gap_service.h"
#include "gap_i.h"
#include "smp_i.h"
#include "bt_common_define.h"
#include "bthost_logger.h"
#include "bt_callback_func.h"

#if defined(BQB_PROFILE_TEST)

/* ---------------- hex parse helper (same pattern as gap_test_cmd.c) --------------- */

static int pts_smp_is_hex(char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
}

static uint8_t pts_smp_hex_val(char c)
{
    if (c >= '0' && c <= '9')
    {
        return (uint8_t)(c - '0');
    }
    if (c >= 'a' && c <= 'f')
    {
        return (uint8_t)(c - 'a' + 10);
    }
    return (uint8_t)(c - 'A' + 10);
}

static uint16_t pts_smp_scan_hex(const char **p, const char *end, uint8_t *out, int max_len)
{
    int count = 0;
    while (count < max_len && *p < end)
    {
        while (*p < end && !pts_smp_is_hex(**p))
        {
            (*p)++;
        }
        if (*p + 1 >= end)
        {
            break;
        }
        if (!pts_smp_is_hex(**p) || !pts_smp_is_hex(*(*p + 1)))
        {
            break;
        }
        out[count++] = (uint8_t)((pts_smp_hex_val(**p) << 4) | pts_smp_hex_val(*(*p + 1)));
        (*p) += 2;
    }
    return (uint16_t)count;
}

/* -------------------------------- static state -------------------------------- */

static uint8_t g_smp_Ra[16];
static uint8_t g_smp_Rb[16];
static uint8_t g_smp_A[7];
static uint8_t g_smp_B[7];

/* -------------------------------- key result callback -------------------------------- */

static void pts_smp_key_callback(void *priv, int error_code, const uint8_t *key)
{
    if (error_code || key == NULL)
    {
        CO_LOG_ERR_1(error_code, key);
    }
    else
    {
        CO_LOG_INFO_4(BT_STS_SECURITY_KEY,
                      CO_COMBINE_UINT32_LE(key + 12), CO_COMBINE_UINT32_LE(key + 8),
                      CO_COMBINE_UINT32_LE(key + 4),  CO_COMBINE_UINT32_LE(key));
    }
}

/* iltk→ltk chained from smp_linkkey_to_iltk */
static void pts_smp_iltk_to_ltk_cb(void *priv, int error_code, const uint8_t *key)
{
    if (error_code || key == NULL)
    {
        CO_LOG_ERR_1(error_code, key);
    }
    else
    {
        smp_iltk_to_ltk(key, pts_smp_key_callback, NULL);
    }
}

/* ilk→linkkey chained from smp_ltk_to_ilk */
static void pts_smp_ilk_to_linkkey_cb(void *priv, int error_code, const uint8_t *key)
{
    if (error_code || key == NULL)
    {
        CO_LOG_ERR_1(error_code, key);
    }
    else
    {
        smp_ilk_to_linkkey(key, pts_smp_key_callback, NULL);
    }
}

/* key_T generated → generate mackey+ltk using stored Ra/Rb/A/B */
static void pts_smp_gen_ltk_callback(void *priv, int error_code, const uint8_t *key)
{
    if (error_code || key == NULL)
    {
        CO_LOG_ERR_1(error_code, key);
    }
    else
    {
        CO_LOG_INFO_4(BT_STS_SECURITY_KEY,
                      CO_COMBINE_UINT32_LE(key + 12), CO_COMBINE_UINT32_LE(key + 8),
                      CO_COMBINE_UINT32_LE(key + 4),  CO_COMBINE_UINT32_LE(key));
        smp_f5_gen_mackey_ltk(key, g_smp_Ra, g_smp_Rb, g_smp_A, g_smp_B,
                              pts_smp_key_callback, pts_smp_key_callback, NULL);
    }
}

/* ============================================================
 *  AES-CMAC fixed-vector tests
 * ============================================================ */

static void pts_smp_cmac_0(const char *param, uint32_t param_len)
{
    static const uint8_t key[16] =
    {
        0x3c, 0x4f, 0xcf, 0x09,  0x88, 0x15, 0xf7, 0xab,
        0xa6, 0xd2, 0xae, 0x28,  0x16, 0x15, 0x7e, 0x2b
    };
    smp_aes_cmac(key, NULL, 0, pts_smp_key_callback, NULL);
}

static void pts_smp_cmac_16(const char *param, uint32_t param_len)
{
    static const uint8_t key[16] =
    {
        0x3c, 0x4f, 0xcf, 0x09,  0x88, 0x15, 0xf7, 0xab,
        0xa6, 0xd2, 0xae, 0x28,  0x16, 0x15, 0x7e, 0x2b
    };
    static const uint8_t m[16] =
    {
        0x2a, 0x17, 0x93, 0x73,  0x11, 0x7e, 0x3d, 0xe9,
        0x96, 0x9f, 0x40, 0x2e,  0xe2, 0xbe, 0xc1, 0x6b
    };
    smp_aes_cmac(key, m, 16, pts_smp_key_callback, NULL);
}

static void pts_smp_cmac_40(const char *param, uint32_t param_len)
{
    static const uint8_t key[16] =
    {
        0x3c, 0x4f, 0xcf, 0x09,  0x88, 0x15, 0xf7, 0xab,
        0xa6, 0xd2, 0xae, 0x28,  0x16, 0x15, 0x7e, 0x2b
    };
    static const uint8_t m[40] =
    {
        0x11, 0xe4, 0x5c, 0xa3,  0x46, 0x1c, 0xc8, 0x30,
        0x51, 0x8e, 0xaf, 0x45,  0xac, 0x6f, 0xb7, 0x9e,
        0x9c, 0xac, 0x03, 0x1e,  0x57, 0x8a, 0x2d, 0xae,
        0x2a, 0x17, 0x93, 0x73,  0x11, 0x7e, 0x3d, 0xe9,
        0x96, 0x9f, 0x40, 0x2e,  0xe2, 0xbe, 0xc1, 0x6b
    };
    smp_aes_cmac(key, m, 40, pts_smp_key_callback, NULL);
}

static void pts_smp_cmac_64(const char *param, uint32_t param_len)
{
    static const uint8_t key[16] =
    {
        0x3c, 0x4f, 0xcf, 0x09,  0x88, 0x15, 0xf7, 0xab,
        0xa6, 0xd2, 0xae, 0x28,  0x16, 0x15, 0x7e, 0x2b
    };
    static const uint8_t m[64] =
    {
        0x10, 0x37, 0x6c, 0xe6,  0x7b, 0x41, 0x2b, 0xad,
        0x17, 0x9b, 0x4f, 0xdf,  0x45, 0x24, 0x9f, 0xf6,
        0xef, 0x52, 0x0a, 0x1a,  0x19, 0xc1, 0xfb, 0xe5,
        0x11, 0xe4, 0x5c, 0xa3,  0x46, 0x1c, 0xc8, 0x30,
        0x51, 0x8e, 0xaf, 0x45,  0xac, 0x6f, 0xb7, 0x9e,
        0x9c, 0xac, 0x03, 0x1e,  0x57, 0x8a, 0x2d, 0xae,
        0x2a, 0x17, 0x93, 0x73,  0x11, 0x7e, 0x3d, 0xe9,
        0x96, 0x9f, 0x40, 0x2e,  0xe2, 0xbe, 0xc1, 0x6b
    };
    smp_aes_cmac(key, m, 64, pts_smp_key_callback, NULL);
}

/* ============================================================
 *  Parametric AES primitives
 * ============================================================ */

/* [BLE,smp_test_cmac|K(16) m(0..64)] */
static void pts_smp_cmac(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t key[16];
    uint8_t m[64];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, key, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, m, 64);
    smp_aes_cmac(key, m, len, pts_smp_key_callback, NULL);
}

/* [BLE,smp_test_e|Key(16) Plain(16)] */
static void pts_smp_encrypt_data(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t key[16];
    uint8_t plain_text[16];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, key, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, plain_text, 16);
    if (len != 16)
    {
        return;
    }
    smp_e(key, plain_text, pts_smp_key_callback, NULL);
}

/* [BLE,smp_test_host_enc|0 or 1] */
static void pts_smp_encrypt_by_host(const char *param, uint32_t param_len)
{
    gap_use_aes_encrypt_by_host_enable((*param == '0') ? false : true);
}

/* [BLE,smp_test_xor|Ka(16) Kb(16)] */
static void pts_smp_xor(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t Ka[16];
    uint8_t Kb[16];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, Ka, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, Kb, 16);
    if (len != 16)
    {
        return;
    }
    smp_aes_key_xor(Ka, Kb, pts_smp_key_callback, NULL);
}

/* [BLE,smp_test_shift|K(16)] */
static void pts_smp_shift(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t key[16];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, key, 16);
    if (len != 16)
    {
        return;
    }
    smp_aes_key_shift(key, pts_smp_key_callback, NULL);
}

/* ============================================================
 *  f4 (numeric comparison confirm value — raw CMAC over Z||PKax||PKbx)
 * ============================================================ */

/* [BLE,smp_f4_numeric|PKbx(32) PKax(32) Rb(16)] */
static void pts_smp_f4_numeric(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t Z_PKax_PKbx[65];
    uint8_t Rb[16];
    uint16_t len;

    memset(Z_PKax_PKbx, 0, sizeof(Z_PKax_PKbx));
    len = pts_smp_scan_hex(&param, end, Z_PKax_PKbx + 33, 32);
    if (len != 32)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, Z_PKax_PKbx + 1, 32);
    if (len != 32)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, Rb, 16);
    if (len != 16)
    {
        return;
    }
    smp_aes_cmac(Rb, Z_PKax_PKbx, 65, pts_smp_key_callback, NULL);
}

static void pts_smp_f4(const char *param, uint32_t param_len)
{
    const char PKbx_PKax_Rb[] =
        "e69d350e 480103cc dbfdf4ac 1191f4ef"
        "b9a5f9e9 a7832c5e 2cbe97f2 d203b020" /* PKbx */
        "fdc57ff4 49dd4f6b fb7c9df1 c29acb59"
        "2ae7d4ee fbfc0a90 9abbf632 3d8b1855" /* PKax */
        "abae2b71 ecb2ffff 3e7377d1 5484cbd5" /* Rb */
        ;
    pts_smp_f4_numeric(PKbx_PKax_Rb, sizeof(PKbx_PKax_Rb) - 1);
}

/* ============================================================
 *  f5 helpers
 * ============================================================ */

/* [BLE,smp_f5_step|M(16)] — one AES-E step with the fixed PTS key_T */
static void pts_smp_f5_step(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    static const uint8_t key_T[16] =
    {
        0x89, 0x69, 0xac, 0x8d,  0xdb, 0x4b, 0x62, 0x97,
        0x88, 0x32, 0x88, 0xde,  0x20, 0x8f, 0x12, 0x3c
    };
    uint8_t m[16];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, m, 16);
    if (len != 16)
    {
        return;
    }
    smp_e(key_T, m, pts_smp_key_callback, NULL);
}

/* Fixed-vector f5 key_T derivation */
static void pts_smp_f5_key_T(const char *param, uint32_t param_len)
{
    const char K_m[] =
        "be83605A db0b3760 38a5f5aa 9183886C" /* salt */
        "98a6bf73 f3348d86 f166f8b4 136b7999"
        "9b7d390a a6101034 05adc857 a33402ec" /* DHKey */
        ;
    pts_smp_cmac(K_m, sizeof(K_m) - 1);
}

/* Fixed-vector f5 gen mackey+ltk (uses pre-loaded Ra/Rb/A/B) */
static void pts_smp_f5_gen_key(const char *param, uint32_t param_len)
{
    static const uint8_t key_T[16] =
    {
        0x89, 0x69, 0xac, 0x8d,  0xdb, 0x4b, 0x62, 0x97,
        0x88, 0x32, 0x88, 0xde,  0x20, 0x8f, 0x12, 0x3c
    };
    smp_f5_gen_mackey_ltk(key_T, g_smp_Ra, g_smp_Rb, g_smp_A, g_smp_B,
                          pts_smp_key_callback, pts_smp_key_callback, NULL);
}

/* [BLE,smp_f5_gen_ltk|DHKey(32) Ra(16) Rb(16) A(7) B(7)] */
static void pts_smp_f5_gen_ltk(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t DHKey[32];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, DHKey, 32);
    if (len != 32)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, g_smp_Ra, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, g_smp_Rb, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, g_smp_A, 7);
    if (len != 7)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, g_smp_B, 7);
    if (len != 7)
    {
        return;
    }
    smp_f5_gen_key_T(DHKey, pts_smp_gen_ltk_callback, NULL);
}

static void pts_smp_f5(const char *param, uint32_t param_len)
{
    const char DHKey_Ra_Rb_A_B[] =
        "98a6bf73 f3348d86 f166f8b4 136b7999"
        "9b7d390a a6101034 05adc857 a33402ec" /* DHKey */
        "abae2b71 ecb2ffff 3e7377d1 5484cbd5" /* Ra */
        "cfc43dff f7836512 6e5fa725 cce7e8a6" /* Rb */
        "cebf3737125600"                       /* A */
        "c1cf2d7013a700"                       /* B */
        ;
    pts_smp_f5_gen_ltk(DHKey_Ra_Rb_A_B, sizeof(DHKey_Ra_Rb_A_B) - 1);
}

/* ============================================================
 *  f6 (DH-key check)
 * ============================================================ */

/* [BLE,smp_f6_dhkey_check|MacKey(16) Ra(16) Rb(16) rb(16) IOCAPa(3) A(7) B(7)] */
static void pts_smp_f6_dhkey_check(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t MacKey[16], Ra[16], Rb[16], rb[16], IOCAPa[3];
    uint8_t A_and_TYPE[7], B_and_TYPE[7];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, MacKey, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, Ra, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, Rb, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, rb, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, IOCAPa, 3);
    if (len != 3)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, A_and_TYPE, 7);
    if (len != 7)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, B_and_TYPE, 7);
    if (len != 7)
    {
        return;
    }
    smp_f6(MacKey, Ra, Rb, rb, IOCAPa, A_and_TYPE, B_and_TYPE, pts_smp_key_callback, NULL);
}

static void pts_smp_f6(const char *param, uint32_t param_len)
{
    const char MacKey_Ra_Rb_rb_IOCAP_A_B[] =
        "206e63ce 206a3ffd 024a08a1 76f16529" /* MacKey */
        "abae2b71 ecb2ffff 3e7377d1 5484cbd5" /* Ra */
        "cfc43dff f7836521 6e5fa725 cce7e8a6" /* Rb */
        "c80f2d0c d242da08 54bb53b4 3b34a312" /* rb */
        "020101"                               /* IOcap */
        "cebf3737125600"                       /* A */
        "c1cf2d7013a700"                       /* B */
        ;
    pts_smp_f6_dhkey_check(MacKey_Ra_Rb_rb_IOCAP_A_B, sizeof(MacKey_Ra_Rb_rb_IOCAP_A_B) - 1);
}

/* ============================================================
 *  g2 (numeric comparison user confirm value)
 * ============================================================ */

/* [BLE,smp_g2_user_check_value|PKax(32) PKbx(32) Ra(16) Rb(16)] */
static void pts_smp_g2_user_confirm_value(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t PKax[32], PKbx[32], Ra[16], Rb[16];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, PKax, 32);
    if (len != 32)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, PKbx, 32);
    if (len != 32)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, Ra, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, Rb, 16);
    if (len != 16)
    {
        return;
    }
    smp_g2(PKax, PKbx, Ra, Rb, pts_smp_key_callback, NULL);
}

static void pts_smp_g2(const char *param, uint32_t param_len)
{
    const char PKax_PKbx_Ra_Rb[] =
        "e69d350e 480103cc dbfdf4ac 1191f4ef"
        "b9a5f9e9 a7832c5e 2cbe97f2 d203b020" /* PKax */
        "fdc57ff4 49dd4f6b fb7c9df1 c29acb59"
        "2ae7d4ee fbfc0a90 9abbf632 3d8b1855" /* PKbx */
        "abae2b71 ecb2ffff 3e7377d1 5484cbd5" /* Ra */
        "cfc43dff f7836521 6e5fa725 cce7e8a6" /* Rb */
        ;
    pts_smp_g2_user_confirm_value(PKax_PKbx_Ra_Rb, sizeof(PKax_PKbx_Ra_Rb) - 1);
}

/* ============================================================
 *  ah (RPA hash)
 * ============================================================ */

/* [BLE,smp_ah_irk_prand|IRK(16) prand(3)] */
static void pts_smp_ah_irk_prand(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t IRK[16], prand[3];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, IRK, 16);
    if (len != 16)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, prand, 3);
    if (len != 3)
    {
        return;
    }
    smp_ah(IRK, prand, pts_smp_key_callback, NULL);
}

static void pts_smp_ah(const char *param, uint32_t param_len)
{
    const char IRK_Prand[] =
        "9b7d390a a6101034 05adc857 a33402ec" /* IRK */
        "948170"                               /* prand */
        ;
    pts_smp_ah_irk_prand(IRK_Prand, sizeof(IRK_Prand) - 1);
}

/* ============================================================
 *  h6, h7 (key conversion)
 * ============================================================ */

static void pts_smp_h6(const char *param, uint32_t param_len)
{
    static const uint8_t key[16] =
    {
        0x9b, 0x7d, 0x39, 0x0a,  0xa6, 0x10, 0x10, 0x34,
        0x05, 0xad, 0xc8, 0x57,  0xa3, 0x34, 0x02, 0xec
    };
    static const uint8_t key_id[4] = { 0x72, 0x62, 0x65, 0x6c };
    smp_h6(key, key_id, pts_smp_key_callback, NULL);
}

static void pts_smp_h7(const char *param, uint32_t param_len)
{
    static const uint8_t salt[16] =
    {
        0x31, 0x70, 0x6d, 0x74,  0x00, 0x00, 0x00, 0x00,
        0x00, 0x00, 0x00, 0x00,  0x00, 0x00, 0x00, 0x00
    };
    static const uint8_t key[16] =
    {
        0x9b, 0x7d, 0x39, 0x0a,  0xa6, 0x10, 0x10, 0x34,
        0x05, 0xad, 0xc8, 0x57,  0xa3, 0x34, 0x02, 0xec
    };
    smp_h7(salt, key, pts_smp_key_callback, NULL);
}

/* ============================================================
 *  Local IRK / CSRK dump
 * ============================================================ */

static void pts_smp_lirk(const char *param, uint32_t param_len)
{
    const uint8_t *irk = gap_get_local_irk();
    CO_LOG_INFO_4(BT_STS_LOCAL_IRK,
                  CO_COMBINE_UINT32_LE(irk + 12), CO_COMBINE_UINT32_LE(irk + 8),
                  CO_COMBINE_UINT32_LE(irk + 4),  CO_COMBINE_UINT32_LE(irk));
}

static void pts_smp_lcsrk(const char *param, uint32_t param_len)
{
    const uint8_t *csrk = gap_get_local_csrk();
    CO_LOG_INFO_4(BT_STS_LOCAL_CSRK,
                  CO_COMBINE_UINT32_LE(csrk + 12), CO_COMBINE_UINT32_LE(csrk + 8),
                  CO_COMBINE_UINT32_LE(csrk + 4),  CO_COMBINE_UINT32_LE(csrk));
}

/* ============================================================
 *  CTKD: linkkey ↔ LTK conversions
 * ============================================================ */

/* [BLE,smp_lk_to_ltk|ct2(1) linkkey(16)] */
static void pts_smp_linkkey_to_ltk(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t linkkey[16], ct2 = 0;
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, &ct2, 1);
    if (len != 1)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, linkkey, 16);
    if (len != 16)
    {
        return;
    }
    smp_linkkey_to_iltk(linkkey, ct2 ? true : false, pts_smp_iltk_to_ltk_cb, NULL);
}

/* [BLE,smp_ltk_to_lk|ct2(1) ltk(16)] */
static void pts_smp_ltk_to_linkkey(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t ltk[16], ct2 = 0;
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, &ct2, 1);
    if (len != 1)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, ltk, 16);
    if (len != 16)
    {
        return;
    }
    smp_ltk_to_ilk(ltk, ct2 ? true : false, pts_smp_ilk_to_linkkey_cb, NULL);
}

/* Fixed-vector ltk→lk (ct2=1 and ct2=0) */
static void pts_smp_ltk_to_lk(const char *param, uint32_t param_len)
{
    const char ct2_ltk1[] = "01" "64bf4f33 336c06bd 584b26e3 bcf98d36";
    const char ct2_ltk0[] = "00" "64bf4f33 336c06bd 584b26e3 bcf98d36";
    pts_smp_ltk_to_linkkey(ct2_ltk1, sizeof(ct2_ltk1) - 1);
    pts_smp_ltk_to_linkkey(ct2_ltk0, sizeof(ct2_ltk0) - 1);
}

/* Fixed-vector lk→ltk (ct2=1 and ct2=0) */
static void pts_smp_lk_to_ltk(const char *param, uint32_t param_len)
{
    const char ct2_linkkey1[] = "01" "00010203 04050607 08090001 02030405";
    const char ct2_linkkey0[] = "00" "00010203 04050607 08090001 02030405";
    pts_smp_linkkey_to_ltk(ct2_linkkey1, sizeof(ct2_linkkey1) - 1);
    pts_smp_linkkey_to_ltk(ct2_linkkey0, sizeof(ct2_linkkey0) - 1);
}

/* ============================================================
 *  PTS mode flags
 * ============================================================ */

static void pts_smp_set_use_passkey(const char *param, uint32_t param_len)
{
    gap_pts_set_use_passkey_entry();
}
static void pts_smp_set_use_oob(const char *param, uint32_t param_len)
{
    gap_pts_set_use_oob_method();
}
static void pts_smp_set_no_mitm(const char *param, uint32_t param_len)
{
    gap_pts_set_no_mitm_auth();
}
static void pts_smp_set_display_only(const char *param, uint32_t param_len)
{
    gap_pts_set_display_only();
}
static void pts_smp_set_keyboard_only(const char *param, uint32_t param_len)
{
    gap_pts_set_keyboard_only();
}
static void pts_smp_set_no_bonding(const char *param, uint32_t param_len)
{
    gap_pts_set_no_bonding();
}
static void pts_smp_set_dist_irk_only(const char *param, uint32_t param_len)
{
    gap_pts_set_dist_irk_only();
}
static void pts_smp_set_dist_csrk(const char *param, uint32_t param_len)
{
    gap_pts_set_dist_csrk();
}
static void pts_smp_gen_link_key(const char *param, uint32_t param_len)
{
    gap_pts_gen_linkkey_from_ltk();
}

/* [BLE,smp_dont_auto_start_auth|01] */
static void pts_smp_dont_auto_start_auth(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t dont = 0;
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, &dont, 1);
    if (len != 1)
    {
        return;
    }
    gap_pts_set_dont_start_smp(dont ? true : false);
}

/* ============================================================
 *  CTKD address helpers
 * ============================================================ */

static void pts_smp_ctkd_set_ble_addr(const char *param, uint32_t param_len)
{
    gap_set_le_public_address((bt_bdaddr_t *)bt_callback_get_address());
}

static void pts_smp_ctkd_set_bt_addr(const char *param, uint32_t param_len)
{
    bt_bdaddr_t *ble_address = (bt_bdaddr_t *)bt_callback_get_ble_address();

    gap_set_bt_public_address(ble_address);
    gap_set_le_public_address(ble_address);
}

/* ============================================================
 *  Pairing initiation / security request
 * ============================================================ */

/* [BLE,smp_start_auth|conidx(1)] */
static void pts_smp_start_authentication(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;
    smp_requirements_t req;
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, &conidx, 1);
    if (len != 1)
    {
        return;
    }

    req.io_cap          = SMP_IO_NO_INPUT_NO_OUTPUT;
    req.has_oob_data    = 0;
    req.auth_req        = SMP_AUTH_BONDING;
    req.max_enc_key_size = 16;
    req.init_key_dist   = 0x07; /* LTK|CSRK|IRK */
    req.resp_key_dist   = 0x07;
    gap_send_pairing_request(gap_zero_based_ble_conidx_as_hdl(conidx), &req);
}

/* [BLE,smp_start_security|conidx(1)] */
static void pts_smp_start_security(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t conidx = 0;
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, &conidx, 1);
    if (len != 1)
    {
        return;
    }
    gap_send_security_request(gap_zero_based_ble_conidx_as_hdl(conidx), 0);
}

/* ============================================================
 *  OOB / passkey / numeric confirm inputs
 * ============================================================ */

/* [BLE,smp_input_tk|tk(16)] */
static void pts_smp_input_oob_legacy_tk(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t tk[16];
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, tk, 16);
    if (len != 16)
    {
        return;
    }
    gap_input_oob_legacy_tk(BT_ADDR_TYPE_PUBLIC, NULL, tk);
}

/* [BLE,smp_input_passkey|BCD-6digits(3)] */
static void pts_smp_input_6_digit_passkey(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t digit[3];
    uint32_t passkey;
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, digit, 3);
    if (len != 3)
    {
        return;
    }
    passkey = ((uint32_t)((digit[0] >> 4) & 0x0f)) * 100000 +
              ((uint32_t)((digit[0] >> 0) & 0x0f)) * 10000  +
              ((uint32_t)((digit[1] >> 4) & 0x0f)) * 1000   +
              ((uint32_t)((digit[1] >> 0) & 0x0f)) * 100    +
              ((uint32_t)((digit[2] >> 4) & 0x0f)) * 10     +
              ((uint32_t)((digit[2] >> 0) & 0x0f)) * 1;
    gap_input_6_digit_passkey(BT_ADDR_TYPE_PUBLIC, NULL, passkey);
}

/* ============================================================
 *  Key size / security level
 * ============================================================ */

/* [BLE,smp_set_key_size|Default(1) Conidx(1) KeyLen(1) MITM(1)] */
static void pts_smp_set_key_size(const char *param, uint32_t param_len)
{
    const char *end = param + param_len;
    uint8_t set_default = 0, conidx = 0, key_size = 0, mitm_auth = 0;
    uint16_t len;

    len = pts_smp_scan_hex(&param, end, &set_default, 1);
    if (len != 1)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, &conidx, 1);
    if (len != 1)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, &key_size, 1);
    if (len != 1)
    {
        return;
    }
    len = pts_smp_scan_hex(&param, end, &mitm_auth, 1);
    if (len != 1)
    {
        return;
    }

    if (set_default)
    {
        gap_set_default_key_size(key_size);
        gap_set_default_auth_req(mitm_auth);
    }
    else
    {
        uint16_t connhdl = gap_zero_based_ble_conidx_as_hdl(conidx);
        gap_set_key_strength(connhdl, key_size);
        gap_set_security_level(connhdl,
                               mitm_auth ? GAP_SEC_AUTHENTICATED : GAP_SEC_UNAUTHENTICATED);
    }
}

/* ============================================================
 *  Command table
 * ============================================================ */

static const app_bt_host_cmd_table_t g_smp_pts_cmd_table[] =
{
    /* AES-CMAC fixed vectors */
    { "smp_cmac_0",              pts_smp_cmac_0            },
    { "smp_cmac_16",             pts_smp_cmac_16           },
    { "smp_cmac_40",             pts_smp_cmac_40           },
    { "smp_cmac_64",             pts_smp_cmac_64           },
    /* f4/f5/f6/g2 fixed vectors */
    { "smp_test_f4",             pts_smp_f4                },
    { "smp_test_f5",             pts_smp_f5                },
    { "smp_test_f5_key_T",       pts_smp_f5_key_T          },
    { "smp_test_f5_gen_key",     pts_smp_f5_gen_key        },
    { "smp_test_f6",             pts_smp_f6                },
    { "smp_test_g2",             pts_smp_g2                },
    { "smp_test_ah",             pts_smp_ah                },
    { "smp_test_h6",             pts_smp_h6                },
    { "smp_test_h7",             pts_smp_h7                },
    /* IRK / CSRK dump */
    { "smp_test_lirk",           pts_smp_lirk              },
    { "smp_test_lcsrk",          pts_smp_lcsrk             },
    /* CTKD fixed vectors */
    { "smp_test_ltk_to_lk",      pts_smp_ltk_to_lk         },
    { "smp_test_lk_to_ltk",      pts_smp_lk_to_ltk         },
    /* PTS mode flags */
    { "smp_set_use_passkey",     pts_smp_set_use_passkey   },
    { "smp_set_use_oob",         pts_smp_set_use_oob       },
    { "smp_set_no_mitm",         pts_smp_set_no_mitm       },
    { "smp_set_display_only",    pts_smp_set_display_only  },
    { "smp_set_keyboard_only",   pts_smp_set_keyboard_only },
    { "smp_set_no_bonding",      pts_smp_set_no_bonding    },
    { "smp_gen_link_key",        pts_smp_gen_link_key      },
    { "smp_set_dist_irk_only",   pts_smp_set_dist_irk_only },
    { "smp_set_dist_csrk",       pts_smp_set_dist_csrk     },
    /* CTKD address helpers */
    { "smp_ctkd_set_ble_addr",   pts_smp_ctkd_set_ble_addr },
    { "smp_ctkd_set_bt_addr",    pts_smp_ctkd_set_bt_addr  },
    /* Parametric primitives */
    { "smp_test_host_enc",       pts_smp_encrypt_by_host       },
    { "smp_test_e",              pts_smp_encrypt_data          },
    { "smp_test_xor",            pts_smp_xor                   },
    { "smp_test_shift",          pts_smp_shift                 },
    { "smp_test_cmac",           pts_smp_cmac                  },
    { "smp_f4_numeric",          pts_smp_f4_numeric            },
    { "smp_f5_gen_ltk",          pts_smp_f5_gen_ltk            },
    { "smp_f5_step",             pts_smp_f5_step               },
    { "smp_f6_dhkey_check",      pts_smp_f6_dhkey_check        },
    { "smp_g2_user_check_value", pts_smp_g2_user_confirm_value },
    { "smp_ah_irk_prand",        pts_smp_ah_irk_prand          },
    { "smp_lk_to_ltk",           pts_smp_linkkey_to_ltk        },
    { "smp_ltk_to_lk",           pts_smp_ltk_to_linkkey        },
    { "smp_input_tk",            pts_smp_input_oob_legacy_tk   },
    { "smp_input_passkey",       pts_smp_input_6_digit_passkey },
    { "smp_start_auth",          pts_smp_start_authentication  },
    { "smp_start_security",      pts_smp_start_security        },
    { "smp_set_key_size",        pts_smp_set_key_size          },
    { "smp_dont_auto_start_auth", pts_smp_dont_auto_start_auth  },
};

#endif /// BQB_PROFILE_TEST

/* ============================================================
 *  Registration
 * ============================================================ */

void app_pts_ble_smp_cmd_init(void)
{
#if defined(BQB_PROFILE_TEST)
    app_bt_host_add_cmd_table(
        sizeof(g_smp_pts_cmd_table) / sizeof(g_smp_pts_cmd_table[0]),
        g_smp_pts_cmd_table);
#endif
}
