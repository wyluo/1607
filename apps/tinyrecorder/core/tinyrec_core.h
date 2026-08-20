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
#ifndef __TINYREC_CORE_H__
#define __TINYREC_CORE_H__

#include "tinyrec.h"
#include "tinyrec_types.h"

#ifdef __cplusplus
extern "C" {
#endif

TINYREC_HANDLE_T tinyrec_core_create(void);
int tinyrec_core_device(TINYREC_HANDLE_T handle, struct TINYREC_DEVICE_CFG_T *device_cfg);
int tinyrec_core_record(TINYREC_HANDLE_T handle, struct TINYREC_FILE_CFG_T *file_cfg, struct TINYREC_ENCODE_CFG_T *encode_cfg);
int tinyrec_core_pause(TINYREC_HANDLE_T handle);
int tinyrec_core_resume(TINYREC_HANDLE_T handle);
int tinyrec_core_stop(TINYREC_HANDLE_T handle);
int tinyrec_core_quit(TINYREC_HANDLE_T handle);
int tinyrec_core_destroy(TINYREC_HANDLE_T handle);
int tinyrec_core_pcm_push_data(TINYREC_HANDLE_T handle, uint8_t *data, uint32_t size);
int tinyrec_core_push_data(struct TINYREC_RECORDER_T *recorder, uint8_t *data, uint32_t size);

#ifdef __cplusplus
}
#endif

#endif /* __TINYREC_CORE_H__ */
