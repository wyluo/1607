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
#ifndef SM_FFTWRAP_H
#define SM_FFTWRAP_H

#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif

void *spx_sm_fft_init(int size, void *sm_malloc(size_t));

void spx_sm_fft_destroy(void *table, void sm_free(void *));

void spx_sm_fft(void *table, float *in, float *out);

void spx_sm_ifft(void *table, float *in, float *out);

#ifdef __cplusplus
}
#endif

#endif
