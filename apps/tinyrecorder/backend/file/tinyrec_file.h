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
#ifndef __TINYREC_FILE_H__
#define __TINYREC_FILE_H__

#include "tinyrec_types.h"

#ifdef __cplusplus
extern "C" {
#endif

struct TINYREC_FILE_OPS_T {
    int (*open)(struct TINYREC_RECORDER_T *recorder);
    int (*write)(struct TINYREC_RECORDER_T *recorder, uint8_t *data, uint32_t size);
    int (*close)(struct TINYREC_RECORDER_T *recorder);
    int (*discard)(struct TINYREC_RECORDER_T *recorder);
};

int tinyrec_file_init(void);
int tinyrec_file_bind(struct TINYREC_RECORDER_T *recorder);
int tinyrec_file_unbind(struct TINYREC_RECORDER_T *recorder);

#ifdef __cplusplus
}
#endif

#endif /* __TINYREC_FILE_H__ */