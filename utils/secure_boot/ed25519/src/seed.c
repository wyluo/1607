/***************************************************************************
 *
 * Software License for BES Modified Version of ED25519 Library
 *
 * Copyright 2015-2019 BES
 * Copyright (c) 2015 Orson Peters <orsonpeters@gmail.com>.
 *
 ****************************************************************************/
#include "ed25519.h"

#ifndef ED25519_NO_SEED

#ifdef _WIN32
#include <windows.h>
#include <wincrypt.h>
#else
#include <stdio.h>
#endif
#include <string.h>

#define SEED_DEBUG

int ed25519_create_seed(unsigned char *seed) {
#ifdef SEED_DEBUG
  const char tt[] = {
  0xea, 0xcc, 0x53, 0x80, 0xc8, 0x5a, 0x25, 0xf9,
  0x62, 0xc9, 0x21, 0x97, 0x92, 0x62, 0xd0, 0x40,
  0x70, 0x7d, 0xa4, 0x6c, 0x19, 0x76, 0x0a, 0xe5,
  0xc8, 0x49, 0xee, 0x76, 0x7c, 0x57, 0x2e, 0xff
  };

  memcpy(seed, tt, sizeof(tt));
#else
#ifdef _WIN32
    HCRYPTPROV prov;

    if (!CryptAcquireContext(&prov, NULL, NULL, PROV_RSA_FULL, CRYPT_VERIFYCONTEXT))  {
        return 1;
    }

    if (!CryptGenRandom(prov, 32, seed))  {
        CryptReleaseContext(prov, 0);
        return 1;
    }

    CryptReleaseContext(prov, 0);
#else
    FILE *f = fopen("/dev/urandom", "rb");

    if (f == NULL) {
        return 1;
    }

    fread(seed, 1, 32, f);
    fclose(f);
#endif
#endif

    return 0;
}

#endif
