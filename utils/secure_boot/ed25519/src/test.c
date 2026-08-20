/***************************************************************************
 *
 * Software License for BES Modified Version of ED25519 Library
 *
 * Copyright 2015-2019 BES
 * Copyright (c) 2015 Orson Peters <orsonpeters@gmail.com>.
 *
 ****************************************************************************/
#ifndef HOST_TOOL_BUILD

//#include <stdlib.h>
//#include <stdio.h>
#include <string.h>
//#include <time.h>

/* #define ED25519_DLL */
#include "ed25519.h"

#include "src/ge.h"
#include "src/sc.h"

#include "hal_trace.h"

// Supported from openssl 3.0 onwards
// (1) Sign a file:
// openssl pkeyutl -sign -rawin -in message.bin -inkey pri.pem -out message.sig
// (2) Verify a file:
// openssl pkeyutl -verify -rawin -in message.bin -sigfile message.sig -pubin -inkey pub.pem

static const unsigned char public_key[32] = {
  0x26, 0x4c, 0x68, 0x28, 0x70, 0xa6, 0x6f, 0x5c,
  0x64, 0x23, 0x6f, 0x2b, 0x5a, 0xb4, 0x6a, 0x72,
  0x1e, 0x76, 0xbc, 0xa3, 0x94, 0x46, 0x9a, 0xcb,
  0xb5, 0xe6, 0x47, 0xd3, 0xa2, 0xe5, 0x1a, 0xfc
};

static const unsigned char private_key[64] = {
  0xa8, 0xd0, 0xed, 0xc8, 0x2d, 0x7f, 0xa2, 0xc4,
  0x62, 0xe2, 0xa4, 0x21, 0x76, 0xf2, 0xa9, 0xbb,
  0x52, 0x0c, 0x1f, 0xf2, 0x97, 0xae, 0x14, 0x7a,
  0x9b, 0xbc, 0x05, 0x70, 0x94, 0x43, 0x8d, 0x67,
  0xe7, 0x94, 0xfd, 0xbe, 0x31, 0x19, 0x1a, 0x75,
  0x3c, 0x28, 0x81, 0x38, 0x42, 0x7a, 0x04, 0x74,
  0xf9, 0xee, 0xca, 0xc8, 0xb3, 0x4b, 0xc2, 0x59,
  0xfc, 0x01, 0x99, 0x61, 0x62, 0xb6, 0x7b, 0x70
};

int ed25519_test(void)
{
    //unsigned char public_key[32], private_key[64], seed[32], scalar[32];
    //unsigned char other_public_key[32], other_private_key[64];
    //unsigned char shared_secret[32], other_shared_secret[32];
    unsigned char signature[64];

    //clock_t start;
    //clock_t end;
    //int i;

    const unsigned char message[] = "Hello, world!";
    const int message_len = strlen((char*) message);

#if 0
    /* create a random seed, and a keypair out of that seed */
    ed25519_create_seed(seed);
    ed25519_create_keypair(public_key, private_key, seed);
#endif

    TRACE(0, "ED25519 SIGN");
    /* create signature on the message with the keypair */
    ed25519_sign(signature, message, message_len, public_key, private_key);

    TRACE(0, "ED25519 VERIFY (SW HASH)");
    /* verify the signature */
    if (ed25519_verify(0, signature, message, message_len, public_key)) {
        TRACE(0, "valid signature\n");
    } else {
        TRACE(0, "invalid signature\n");
        return 1;
    }

    TRACE(0, "ED25519 VERIFY (HW HASH)");
    /* verify the signature */
    if (ed25519_verify(1, signature, message, message_len, public_key)) {
        TRACE(0, "valid signature\n");
    } else {
        TRACE(0, "invalid signature\n");
        return 2;
    }

#if 0
    /* create scalar and add it to the keypair */
    ed25519_create_seed(scalar);
    ed25519_add_scalar(public_key, private_key, scalar);

    /* create signature with the new keypair */
    ed25519_sign(signature, message, message_len, public_key, private_key);

    /* verify the signature with the new keypair */
    if (ed25519_verify(0, signature, message, message_len, public_key)) {
        TRACE(0, "valid signature\n");
    } else {
        TRACE(0, "invalid signature\n");
    }

    /* make a slight adjustment and verify again */
    signature[44] ^= 0x10;
    if (ed25519_verify(0, signature, message, message_len, public_key)) {
        TRACE(0, "did not detect signature change\n");
    } else {
        TRACE(0, "correctly detected signature change\n");
    }

    /* generate two keypairs for testing key exchange */
    ed25519_create_seed(seed);
    ed25519_create_keypair(public_key, private_key, seed);
    ed25519_create_seed(seed);
    ed25519_create_keypair(other_public_key, other_private_key, seed);

    /* create two shared secrets - from both perspectives - and check if they're equal */
    ed25519_key_exchange(shared_secret, other_public_key, private_key);
    ed25519_key_exchange(other_shared_secret, public_key, other_private_key);

    for (i = 0; i < 32; ++i) {
        if (shared_secret[i] != other_shared_secret[i]) {
            TRACE(0, "key exchange was incorrect\n");
            break;
        }
    }

    if (i == 32) {
        TRACE(0, "key exchange was correct\n");
    }

    /* test performance */
    TRACE(0, "testing seed generation performance: ");
    start = clock();
    for (i = 0; i < 10000; ++i) {
        ed25519_create_seed(seed);
    }
    end = clock();

    TRACE(0, "%fus per seed\n", ((double) ((end - start) * 1000)) / CLOCKS_PER_SEC / i * 1000);


    TRACE(0, "testing key generation performance: ");
    start = clock();
    for (i = 0; i < 10000; ++i) {
        ed25519_create_keypair(public_key, private_key, seed);
    }
    end = clock();

    TRACE(0, "%fus per keypair\n", ((double) ((end - start) * 1000)) / CLOCKS_PER_SEC / i * 1000);

    TRACE(0, "testing sign performance: ");
    start = clock();
    for (i = 0; i < 10000; ++i) {
        ed25519_sign(signature, message, message_len, public_key, private_key);
    }
    end = clock();

    TRACE(0, "%fus per signature\n", ((double) ((end - start) * 1000)) / CLOCKS_PER_SEC / i * 1000);

    TRACE(0, "testing verify performance: ");
    start = clock();
    for (i = 0; i < 10000; ++i) {
        ed25519_verify(0, signature, message, message_len, public_key);
    }
    end = clock();

    TRACE(0, "%fus per signature\n", ((double) ((end - start) * 1000)) / CLOCKS_PER_SEC / i * 1000);


    TRACE(0, "testing keypair scalar addition performance: ");
    start = clock();
    for (i = 0; i < 10000; ++i) {
        ed25519_add_scalar(public_key, private_key, scalar);
    }
    end = clock();

    TRACE(0, "%fus per keypair\n", ((double) ((end - start) * 1000)) / CLOCKS_PER_SEC / i * 1000);

    TRACE(0, "testing public key scalar addition performance: ");
    start = clock();
    for (i = 0; i < 10000; ++i) {
        ed25519_add_scalar(public_key, NULL, scalar);
    }
    end = clock();

    TRACE(0, "%fus per key\n", ((double) ((end - start) * 1000)) / CLOCKS_PER_SEC / i * 1000);

    TRACE(0, "testing key exchange performance: ");
    start = clock();
    for (i = 0; i < 10000; ++i) {
        ed25519_key_exchange(shared_secret, other_public_key, private_key);
    }
    end = clock();

    TRACE(0, "%fus per shared secret\n", ((double) ((end - start) * 1000)) / CLOCKS_PER_SEC / i * 1000);
#endif

    return 0;
}

#endif
