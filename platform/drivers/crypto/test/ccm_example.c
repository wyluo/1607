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

static int ccm_encrypt_decrypt_test(crypto_xcm_type_t type,
                                    const uint8_t *key, size_t keybits,
                                    const uint8_t *iv, size_t iv_len,
                                    const uint8_t *add, size_t add_len,
                                    const uint8_t *input, size_t in_len)
{
    int ret;
    uint8_t tag_buf[16];
    uint8_t ciphertext[TEST_DATA_LEN_MAX] = {0};
    uint8_t plaintext[TEST_DATA_LEN_MAX] = {0};

    if (in_len > TEST_DATA_LEN_MAX) {
        PRINT("in_len err, line %d", __LINE__);
        return -1;
    }

    ret = crypto_ccm_encrypt_and_tag(type,
                                     key,
                                     keybits,
                                     in_len,
                                     iv,
                                     iv_len,
                                     add,
                                     add_len,
                                     input,
                                     ciphertext,
                                     tag_buf,
                                     sizeof(tag_buf));
    if (ret != 0) {
        PRINT("crypto_ccm_encrypt_and_tag failed, line %d", __LINE__);
        return ret;
    }

    ret = crypto_ccm_auth_decrypt(type,
                                  key,
                                  keybits,
                                  in_len,
                                  iv,
                                  iv_len,
                                  add,
                                  add_len,
                                  ciphertext,
                                  plaintext,
                                  (const uint8_t *)tag_buf,
                                  sizeof(tag_buf));
    if (ret != 0) {
        PRINT("crypto_ccm_auth_decrypt failed, line %d", __LINE__);
        return ret;
    }

    if (crypto_memcmp(plaintext, input, in_len)) {
        PRINT("%s-%u test FAIL", type == CRYPTO_CCM_AES ? "AES-CCM" : "SM4-CCM", keybits);
    } else {
        PRINT("%s-%u test PASS", type == CRYPTO_CCM_AES ? "AES-CCM" : "SM4-CCM", keybits);
    }

    return ret;
}

/* Intialization Vector */
//51a1eef33a8d9930d359a692 //7ff2aa5a
POSSIBLY_UNUSED static const uint8_t iv[] = {
    0x51, 0xa1, 0xee, 0xf3,
    0x3a, 0x8d, 0x99, 0x30,
    0xd3, 0x59, 0xa6, 0x92,
    //0x7f, 0xf2, 0xaa, 0x5a,
};

/* Private Key */
//112233445566778899aabbccddeeff00
POSSIBLY_UNUSED static const uint8_t key_128[] = {
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00,
};

//112233445566778899aabbccddeeff001122334455667788
POSSIBLY_UNUSED static const uint8_t key_192[] = {
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88,
};

//112233445566778899aabbccddeeff00112233445566778899aabbccddeeff00
POSSIBLY_UNUSED static const uint8_t key_256[] = {
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0x00,
};

/* The additional data to authenticate */
//5512ef2697ec1858c2a8bc22ff2592aa
POSSIBLY_UNUSED static const uint8_t add_data[] = {
    0x55, 0x12, 0xef, 0x26, 0x97, 0xec, 0x18, 0x58, 0xc2, 0xa8, 0xbc, 0x22, 0xff, 0x25, 0x92, 0xaa,
};

int ccm_example_entry(void)
{
    const char *test_data = "Authenticated encryption in GCM mode";

    ccm_encrypt_decrypt_test(CRYPTO_CCM_AES, key_128, sizeof(key_128) * 8,
        iv, sizeof(iv), add_data, sizeof(add_data), (const uint8_t *)test_data, strlen(test_data));
    ccm_encrypt_decrypt_test(CRYPTO_CCM_AES, key_192, sizeof(key_192) * 8,
        iv, sizeof(iv), add_data, sizeof(add_data), (const uint8_t *)test_data, strlen(test_data));
    ccm_encrypt_decrypt_test(CRYPTO_CCM_AES, key_256, sizeof(key_256) * 8,
        iv, sizeof(iv), add_data, sizeof(add_data), (const uint8_t *)test_data, strlen(test_data));

    ccm_encrypt_decrypt_test(CRYPTO_CCM_SM4, key_128, sizeof(key_128) * 8,
        iv, sizeof(iv), add_data, sizeof(add_data), (const uint8_t *)test_data, strlen(test_data));

    return 0;
}
