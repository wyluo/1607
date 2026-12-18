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
#include "crypto_drv.h"
#include "hal_trace.h"
#include "hexdump.h"
#include <string.h>

#if 1
    #define PRINT(s, ...)       TRACE(0, s, ##__VA_ARGS__)
#else
    #define PRINT(s, ...)       TRACE_DUMMY(0, s, ##__VA_ARGS__)
#endif

#define TEST_DATA_LEN_MAX       128

static int ecb_test(const uint8_t *key, uint32_t keybits,
                    const uint8_t *data, uint32_t data_len)
{
    int ret;
    size_t olen;
    uint8_t ciphertext[TEST_DATA_LEN_MAX] = {0};
    uint8_t plaintext[TEST_DATA_LEN_MAX] = {0};

    ret = crypto_aes_ecb(CRYPTO_SCA_OP_ENCRYPT,
                         key,
                         keybits,
                         data,
                         data_len,
                         ciphertext,
                         &olen);
    if (ret != 0) {
        PRINT("crypto_aes_ecb failed, line %d", __LINE__);
        return ret;
    }

    ret = crypto_aes_ecb(CRYPTO_SCA_OP_DECRYPT,
                         key,
                         keybits,
                         ciphertext,
                         olen,
                         plaintext,
                         &olen);
    if (ret != 0) {
        PRINT("crypto_aes_ecb failed, line %d", __LINE__);
        return ret;
    }

    ret = crypto_memcmp(plaintext, data, data_len);
    if (ret != 0) {
        PRINT("crypto_memcmp failed, line %d", __LINE__);
    }

    return ret;
}

static int cbc_test(uint8_t iv[16],
                    const uint8_t *key, uint32_t keybits,
                    const uint8_t *data, uint32_t data_len)
{
    int ret;
    size_t olen;
    uint8_t nounce_counter[16] = {0};
    uint8_t ciphertext[TEST_DATA_LEN_MAX] = {0};
    uint8_t plaintext[TEST_DATA_LEN_MAX] = {0};

    memcpy(nounce_counter, iv, sizeof(nounce_counter));

    ret = crypto_aes_cbc(CRYPTO_SCA_OP_ENCRYPT,
                         key,
                         keybits,
                         iv,
                         data,
                         data_len,
                         ciphertext,
                         &olen);
    if (ret != 0) {
        PRINT("crypto_aes_cbc failed, line %d", __LINE__);
        return ret;
    }

    ret = crypto_aes_cbc(CRYPTO_SCA_OP_DECRYPT,
                         key,
                         keybits,
                         nounce_counter,
                         ciphertext,
                         olen,
                         plaintext,
                         &olen);
    if (ret != 0) {
        PRINT("crypto_aes_cbc failed, line %d", __LINE__);
        return ret;
    }

    ret = crypto_memcmp(plaintext, data, data_len);
    if (ret != 0) {
        PRINT("crypto_memcmp failed, line %d", __LINE__);
    }

    return ret;
}

static int ctr_test(uint8_t iv[16], uint8_t stream_block[16],
                    const uint8_t *key, uint32_t keybits,
                    const uint8_t *data, uint32_t data_len)
{
    int ret;
    size_t olen;
    uint8_t nounce_counter[16] = {0};
    uint8_t strblk[16] = {0};
    size_t nc_off = 0;
    uint8_t ciphertext[TEST_DATA_LEN_MAX] = {0};
    uint8_t plaintext[TEST_DATA_LEN_MAX] = {0};

    memcpy(nounce_counter, iv, sizeof(nounce_counter));
    memcpy(strblk, stream_block, sizeof(strblk));

    ret = crypto_aes_ctr(CRYPTO_SCA_OP_ENCRYPT,
                         key,
                         keybits,
                         &nc_off,
                         iv,
                         stream_block,
                         data,
                         data_len,
                         ciphertext,
                         &olen);
    if (ret != 0) {
        PRINT("crypto_aes_ctr failed, line %d", __LINE__);
        return ret;
    }

    nc_off = 0;
    ret = crypto_aes_ctr(CRYPTO_SCA_OP_DECRYPT,
                         key,
                         keybits,
                         &nc_off,
                         nounce_counter,
                         strblk,
                         ciphertext,
                         olen,
                         plaintext,
                         &olen);
    if (ret != 0) {
        PRINT("crypto_aes_ctr failed, line %d", __LINE__);
        return ret;
    }

    ret = crypto_memcmp(plaintext, data, data_len);
    if (ret != 0) {
        PRINT("crypto_memcmp failed, line %d", __LINE__);
    }

    memset(nounce_counter, 0, sizeof(nounce_counter));
    memset(strblk, 0, sizeof(strblk));
    return ret;
}

#define CHECK_RET_RESULT(ret)           \
    do {                                \
        if ((ret) == 0) {               \
            PRINT("\t\t\t\t\t\tPASS!"); \
        } else {                        \
            PRINT("\t\t\t\t\t\tFAIL");  \
        }                               \
    } while(0)

int aes_example_entry(void)
{
    int ret;
    uint8_t iv[] =  {0x50, 0x3D, 0x62, 0x65, 0x73, 0x74, 0x31, 0x35,
                     0x30, 0x32, 0x70, 0x0A, 0x4B, 0x45, 0x52, 0x4E,
                    };
    uint8_t str_blk[] =  {0xAD, 0x4A, 0xAE, 0x49, 0x00, 0x94, 0x4F, 0xF4,
                          0x60, 0x30, 0x13, 0xF0, 0x91, 0xFC, 0xE4, 0xE7,
                         };
    const uint8_t key[] = {0x0A, 0x74, 0x68, 0x69, 0x72, 0x64, 0x70, 0x61,
                           0x72, 0x74, 0x79, 0x3A, 0x20, 0x36, 0x37, 0x39,
                          };
    const char *data_nopad = "aes crypto encryption-decryption";
    const char *data_pkcs7 = "aes crypto encryption-decryption test";

    PRINT("AES-ECB NOPAD encryption/decryption...");
    ret = ecb_test(key, sizeof(key) * 8, (const uint8_t *)data_nopad, strlen(data_nopad));
    CHECK_RET_RESULT(ret);

    PRINT("AES-CBC NOPAD encryption/decryption...");
    ret = cbc_test((uint8_t *)iv, key, sizeof(key) * 8,
        (const uint8_t *)data_nopad, strlen(data_nopad));
    CHECK_RET_RESULT(ret);

    PRINT("AES-CTR encryption/decryption...");
    ret = ctr_test((uint8_t *)iv, (uint8_t *)str_blk, key, sizeof(key) * 8,
        (const uint8_t *)data_pkcs7, strlen(data_pkcs7));
    CHECK_RET_RESULT(ret);

    return ret;
}
