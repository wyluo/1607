/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __VQE_TYPE_H__
#define __VQE_TYPE_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef short   VQE_PCM_T;
// typedef int     VQE_PCM_T;
// #error "Invalid SAMPLE_BYTES!!!"

typedef struct {
int (*init)(int sample_rate, int frame_len, int channel_num, void *other);
int (*deinit)(void);
int (*tx_process)(VQE_PCM_T *pcm_buf[], int frame_len);
int (*rx_process)(VQE_PCM_T *pcm_buf[], int frame_len);
} vqe_impl_t;


#ifdef __cplusplus
}
#endif

#endif