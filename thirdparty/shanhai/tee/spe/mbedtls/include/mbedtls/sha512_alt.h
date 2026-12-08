
/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef _SHA512_ALT_H_
#define _SHA512_ALT_H_

#ifdef __cplusplus
extern "C" {
#endif

#if defined(MBEDTLS_SHA512_ALT)
#include "hash_alt.h"
/*
 * \brief          SHA-1 context structure
 */
typedef sec_hash_ctx mbedtls_sha512_context;

#define mbedtls_sha512_init             bcm_sha512_init
#define mbedtls_sha512_free             bcm_sha512_free
#define mbedtls_sha512_clone            bcm_sha512_clone
#define mbedtls_sha512_starts_ret       bcm_sha512_starts_ret
#define mbedtls_sha512_update_ret       bcm_sha512_update_ret
#define mbedtls_sha512_finish_ret       bcm_sha512_finish_ret
#define mbedtls_internal_sha512_process bcm_internal_sha512_process
#define mbedtls_sha512_starts           bcm_sha512_starts
#define mbedtls_sha512_update           bcm_sha512_update
#define mbedtls_sha512_finish           bcm_sha512_finish
#define mbedtls_sha512_process          bcm_sha512_process

// int bcm_internal_sha512_process( mbedtls_sha512_context *ctx,
//                                 const unsigned char data[64] );

// int bcm_internal_sha224_process( mbedtls_sha512_context *ctx,
//                                 const unsigned char data[64] );

#endif /*MBEDTLS_SHA512_ALT*/

#ifdef __cplusplus
}
#endif

#endif /*_SHA512_ALT_H_*/