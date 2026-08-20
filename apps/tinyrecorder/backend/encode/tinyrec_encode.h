/*****************************************************************************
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
 *****************************************************************************/
#ifndef __TINYREC_ENCODE_H__
#define __TINYREC_ENCODE_H__

#include "tinyrec_types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct TINYREC_ENCODE_OPS_T {
    int (*open)(struct TINYREC_RECORDER_T *recorder);
    int (*process)(struct TINYREC_RECORDER_T *recorder, void *data, uint32_t size, uint8_t *out, uint32_t *out_size);
    int (*close)(struct TINYREC_RECORDER_T *recorder);
};

int tinyrec_encode_init(void);
int tinyrec_encode_bind(struct TINYREC_RECORDER_T *recorder);
int tinyrec_encode_unbind(struct TINYREC_RECORDER_T *recorder);

#ifdef __cplusplus
}
#endif

#endif /* __TINYREC_ENCODE_H__ */