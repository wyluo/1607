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
#include <string.h>

#if 1
    #define PRINT(s, ...)       TRACE(0, s, ##__VA_ARGS__)
#else
    #define PRINT(s, ...)       TRACE_DUMMY(0, s, ##__VA_ARGS__)
#endif

static int sha1_verify(const uint8_t *message,
                       size_t message_size,
                       const uint8_t *ref_hash)
{
    int ret;
    uint8_t hash[20];

    ret = crypto_sha1(message, message_size, hash);
    if (ret) {
        PRINT("crypto_sha1 failed!");
        goto end;
    }
    if (crypto_memcmp(hash, ref_hash, sizeof(hash)) != 0) {
        PRINT("sha1 hash compare with reference failed!");
        ret = -1;
        goto end;
    }

    PRINT("\t\t\tPASS!");

end:
    return ret;
}

static int sha256_verify(const uint8_t *message,
                         size_t message_size,
                         const uint8_t *ref_hash,
                         uint8_t is_224)
{
    int ret;
    uint8_t hash[32] = {0};
    uint32_t hash_size;

    if (is_224) {
        hash_size = 28;
        ret = crypto_sha224(message, message_size, hash);
    } else {
        hash_size = 32;
        ret = crypto_sha256(message, message_size, hash);
    }
    if (ret) {
        PRINT("crypto_sha%s failed!", is_224 ? "224" : "256");
        goto end;
    }

    if (crypto_memcmp(hash, ref_hash, hash_size) != 0) {
        PRINT("sha%s hash compare with reference failed!", is_224 ? "224" : "256");
        ret = -1;
        goto end;
    }

    PRINT("\t\t\tPASS!");

end:
    return ret;
}

static int sm3_verify(const uint8_t *message,
                      size_t message_size,
                      const uint8_t *ref_hash)
{
    int ret;
    uint8_t hash[32] = {0};

    ret = crypto_sm3(message, message_size, hash);
    if (ret) {
        PRINT("crypto_dgst failed!");
        goto end;
    }
    if (crypto_memcmp(hash, ref_hash, sizeof(hash)) != 0) {
        PRINT("sm3 hash compare with reference failed!");
        ret = -1;
        goto end;
    }

    PRINT("\t\t\tPASS!");

end:
    return ret;
}

static const uint8_t message_hash[] = {
    0x6d, 0x65, 0x73, 0x73, 0x61, 0x67, 0x65, 0x31,
    0x32, 0x33, 0x0a
};

static const uint8_t sha1_hash_reference[] = {
    0x66, 0xbd, 0x00, 0x32, 0x2f, 0x48, 0x0c, 0xe1,
    0xc8, 0xee, 0xa6, 0x51, 0x70, 0xbb, 0xe2, 0x09,
    0xd9, 0xda, 0x22, 0x89
};

static const uint8_t sha224_hash_reference[] = {
    0x54, 0x1c, 0x4d, 0xa6, 0xc5, 0xf7, 0xa7, 0x51,
    0xed, 0x69, 0xac, 0x87, 0xbc, 0xeb, 0x83, 0xda,
    0x76, 0x22, 0x62, 0x75, 0x13, 0x5b, 0xb2, 0xd0,
    0x78, 0x46, 0xd7, 0xe4
};

static const uint8_t sha256_hash_reference[] = {
    0xf0, 0x10, 0x9d, 0xb9, 0xf3, 0x61, 0x9a, 0xa5,
    0xfb, 0x0f, 0x53, 0x3e, 0x1c, 0xa1, 0x45, 0x61,
    0x47, 0xb0, 0x1b, 0x43, 0xa4, 0xb8, 0x07, 0x64,
    0x46, 0x14, 0x1e, 0x2a, 0x85, 0x95, 0xb1, 0xc9
};

static const uint8_t sm3_hash_reference[] = {
    0x2e, 0x75, 0x7b, 0x00, 0xcd, 0xff, 0x4a, 0x90,
    0xda, 0xdf, 0xb5, 0xeb, 0xad, 0x80, 0x5b, 0x65,
    0xb2, 0x49, 0x21, 0x06, 0x4f, 0x84, 0x1c, 0x1e,
    0xf2, 0xf0, 0x37, 0x91, 0x8e, 0xdb, 0xeb, 0xb1
};

int hash_example_entry(void)
{
    int ret;

    PRINT("SHA1 example...");
    ret = sha1_verify(message_hash,
                      sizeof(message_hash),
                      sha1_hash_reference);
    if (ret != 0) {
        return ret;
    }

    PRINT("SHA224 example...");
    ret = sha256_verify(message_hash,
                        sizeof(message_hash),
                        sha224_hash_reference,
                        1);
    if (ret != 0) {
        return ret;
    }

    PRINT("SHA256 example...");
    ret = sha256_verify(message_hash,
                        sizeof(message_hash),
                        sha256_hash_reference,
                        0);
    if (ret != 0) {
        return ret;
    }

    PRINT("SM3 example...");
    ret = sm3_verify(message_hash,
                     sizeof(message_hash),
                     sm3_hash_reference);
    return ret;
}
