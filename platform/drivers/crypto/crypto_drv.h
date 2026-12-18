/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef __CRYPTO_DRV_H__
#define __CRYPTO_DRV_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

/*
 ===============================================================================
                           ###### Related definitions ######
 ===============================================================================
*/
/****************************** General definitions ***************************/
struct crypto_driver_cfg_t {
    size_t heap_len;
    uintptr_t heap_addr;
};

/**************************** SCA related definitions *************************/
typedef enum {
    CRYPTO_SCA_OP_NONE    = -1,
    CRYPTO_SCA_OP_DECRYPT = 0,
    CRYPTO_SCA_OP_ENCRYPT = 1,
} crypto_sca_operation_t;

typedef enum {
    CRYPTO_CCM_AES = 9,
    CRYPTO_GCM_AES = 10,
    CRYPTO_CCM_SM4 = 13,
    CRYPTO_GCM_SM4 = 14
} crypto_xcm_type_t;

/*************************** CCM related definitions **************************/
struct crypto_eng_ccm_ctx;
typedef struct crypto_ccm_ctx {
    struct crypto_eng_ccm_ctx *ccm;
} crypto_ccm_ctx_t;

/*************************** GCM related definitions **************************/
struct crypto_eng_gcm_ctx;
typedef struct crypto_gcm_ctx {
    struct crypto_eng_gcm_ctx *gcm;
} crypto_gcm_ctx_t;

/*
 ===============================================================================
                                ###### API ######
 ===============================================================================
*/
/********************************* common API *********************************/
int crypto_driver_init(struct crypto_driver_cfg_t *cfg);
void crypto_driver_deinit(void);

int crypto_memcmp(const void *m1, const void *m2, size_t n);

/****************************** TRNG related API ******************************/
int crypto_trng_read(uint8_t *buf, size_t buf_len);

/****************************** HASH related API ******************************/
int crypto_sha1(const uint8_t *input, size_t ilen, uint8_t output[20]);
int crypto_sha224(const uint8_t *input, size_t ilen, uint8_t output[24]);
int crypto_sha256(const uint8_t *input, size_t ilen, uint8_t output[32]);
int crypto_sm3(const uint8_t *input, size_t ilen, uint8_t output[32]);

/******************************* AES related API ******************************/
int crypto_aes_ecb(crypto_sca_operation_t op_mode,
                   const uint8_t *key, size_t keybits,
                   const uint8_t *input, size_t ilen,
                   uint8_t *output, size_t *olen);
int crypto_aes_cbc(crypto_sca_operation_t op_mode,
                   const uint8_t *key, size_t keybits,
                   const uint8_t *iv,
                   const uint8_t *input, size_t ilen,
                   uint8_t *output, size_t *olen);
int crypto_aes_ofb(crypto_sca_operation_t op_mode,
                   const uint8_t *key, size_t keybits,
                   size_t *iv_off, const uint8_t *iv,
                   uint8_t stream_block[16],
                   const uint8_t *input, size_t ilen,
                   uint8_t *output, size_t *olen);
int crypto_aes_ctr(crypto_sca_operation_t op_mode,
                   const uint8_t *key, size_t keybits,
                   size_t *nc_off,
                   uint8_t nonce_counter[16],
                   uint8_t stream_block[16],
                   const uint8_t *input, size_t ilen,
                   uint8_t *output, size_t *olen);

/******************************* CCM related API ******************************/
int crypto_ccm_encrypt_and_tag(crypto_xcm_type_t type,
                               const uint8_t *key,
                               size_t keybits,
                               size_t length,
                               const uint8_t *iv, size_t iv_len,
                               const uint8_t *add, size_t add_len,
                               const uint8_t *input, uint8_t *output,
                               uint8_t *tag, size_t tag_len);
int crypto_ccm_auth_decrypt(crypto_xcm_type_t type,
                            const uint8_t *key,
                            size_t keybits,
                            size_t length,
                            const uint8_t *iv, size_t iv_len,
                            const uint8_t *add, size_t add_len,
                            const uint8_t *input, uint8_t *output,
                            const uint8_t *tag, size_t tag_len);

int crypto_ccm_init(crypto_ccm_ctx_t *ctx, int32_t alg);
int crypto_ccm_free(crypto_ccm_ctx_t *ctx);
int crypto_ccm_set_key(crypto_ccm_ctx_t *ctx,
                       const uint8_t *key,
                       size_t keybits);
int crypto_ccm_start(crypto_ccm_ctx_t *ctx,
                     int32_t op,
                     const uint8_t *nonce,
                     size_t nonce_len,
                     size_t taglen,
                     uint64_t aadlen,
                     uint64_t payload_len);
int crypto_ccm_update_aad(crypto_ccm_ctx_t *ctx,
                          size_t aadlen,
                          const uint8_t *aad);
int crypto_ccm_update(crypto_ccm_ctx_t *ctx,
                      size_t inlen,
                      const uint8_t *in,
                      uint8_t *out);
int crypto_ccm_finish(crypto_ccm_ctx_t *ctx,
                      uint8_t *tag, size_t taglen);

/******************************* GCM related API ******************************/
int crypto_gcm_crypt_and_tag(crypto_sca_operation_t mode,
                             crypto_xcm_type_t type,
                             const uint8_t *key,
                             size_t keybits,
                             size_t length,
                             const uint8_t *iv,
                             size_t iv_len,
                             const uint8_t *add,
                             size_t add_len,
                             const uint8_t *input,
                             uint8_t *output,
                             size_t tag_len,
                             uint8_t *tag);
int crypto_gcm_auth_decrypt(crypto_xcm_type_t type,
                            const uint8_t *key,
                            size_t keybits,
                            size_t length,
                            const uint8_t *iv,
                            size_t iv_len,
                            const uint8_t *add,
                            size_t add_len,
                            const uint8_t *tag,
                            size_t tag_len,
                            const uint8_t *input,
                            uint8_t *output);

int crypto_gcm_init(crypto_gcm_ctx_t *ctx, int32_t alg);
int crypto_gcm_free(crypto_gcm_ctx_t *ctx);
int crypto_gcm_set_key(crypto_gcm_ctx_t *ctx,
                       const uint8_t *key,
                       size_t keybits);
int crypto_gcm_start(crypto_gcm_ctx_t *ctx,
                     int32_t op,
                     const uint8_t *iv,
                     uint64_t iv_len);
int crypto_gcm_update_aad(crypto_gcm_ctx_t *ctx,
                          size_t aadlen,
                          const uint8_t *aad);
int crypto_gcm_update(crypto_gcm_ctx_t *ctx,
                      size_t inlen,
                      const uint8_t *in,
                      uint8_t *out);
int crypto_gcm_finish(crypto_gcm_ctx_t *ctx,
                      uint8_t *tag, size_t taglen);

#ifdef __cplusplus
}
#endif

#endif
