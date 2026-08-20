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
#include "tinyrec.h"
#include "core/tinyrec_core.h"

/******************************************************************************
 * Public Functions
 ******************************************************************************/
TINYREC_HANDLE_T tinyrec_create(void)
{
    return tinyrec_core_create();
}

int tinyrec_device(TINYREC_HANDLE_T handle, struct TINYREC_DEVICE_CFG_T *device_cfg)
{
    return tinyrec_core_device(handle, device_cfg);
}

int tinyrec_record(TINYREC_HANDLE_T handle, struct TINYREC_FILE_CFG_T *file_cfg, struct TINYREC_ENCODE_CFG_T *encode_cfg)
{
    return tinyrec_core_record(handle, file_cfg, encode_cfg);
}

int tinyrec_pause(TINYREC_HANDLE_T handle)
{
    return tinyrec_core_pause(handle);
}

int tinyrec_resume(TINYREC_HANDLE_T handle)
{
    return tinyrec_core_resume(handle);
}

int tinyrec_stop(TINYREC_HANDLE_T handle)
{
    return tinyrec_core_stop(handle);
}

int tinyrec_quit(TINYREC_HANDLE_T handle)
{
    return tinyrec_core_quit(handle);
}

int tinyrec_destroy(TINYREC_HANDLE_T handle)
{
    return tinyrec_core_destroy(handle);
}

int tinyrec_pcm_push_data(TINYREC_HANDLE_T handle, uint8_t *data, uint32_t size)
{
    return tinyrec_core_pcm_push_data(handle, data, size);
}
