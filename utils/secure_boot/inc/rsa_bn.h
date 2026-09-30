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
#ifndef __RSA_BN_H__
#define __RSA_BN_H__

#include "stdint.h"
#include "stdbool.h"
#include "rsa.h"

void rsa_bn_print(const uint32_t *a, uint32_t nwords);

uint32_t rsa_bn_get_n0_inv(const uint32_t n[]);

void rsa_bn_get_rr(uint32_t rr[], const uint32_t n[]);

int rsa_bn_get_pub_key(struct RSAPublicKey *key, const uint32_t n[], uint32_t nwords);

#endif
