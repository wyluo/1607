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
#include "tinyrec_types.h"
#include "tinyrec_device.h"
#include "tinyrec_errno.h"

/******************************************************************************
 * Private Functions
 *****************************************************************************/
static int device_pcm_open(struct TINYREC_RECORDER_T *recorder)
{
    return TINYREC_OK;
}

static int device_pcm_start(struct TINYREC_RECORDER_T *recorder)
{
    return TINYREC_OK;
}

static int device_pcm_stop(struct TINYREC_RECORDER_T *recorder)
{
    return TINYREC_OK;
}

static int device_pcm_close(struct TINYREC_RECORDER_T *recorder)
{
    return TINYREC_OK;
}

/******************************************************************************
 * Extern Device Ops
 *****************************************************************************/
const struct TINYREC_DEVICE_OPS_T tinyrec_device_pcm_ops = {
    .open  = device_pcm_open,
    .start = device_pcm_start,
    .close = device_pcm_close,
    .stop  = device_pcm_stop,
};