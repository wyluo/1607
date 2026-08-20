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
#ifndef __HAL_SHA1_H__
#define __HAL_SHA1_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

void hal_hmac_sha1_open(void);

void hal_hmac_sha1_close(void);

int hal_pbkdf2_sha1_f(const char *passphrase, const u8 *ssid,
                      size_t ssid_len, int iterations, size_t count,
                      u8 *digest);

#ifdef __cplusplus
}
#endif
#endif /* __HAL_SHA1_H__ */
