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
#include <string.h>
#include "tinyrec_types.h"
#include "tinyrec_encode.h"
#include "tinyrec_log.h"
#include "tinyrec_errno.h"

/******************************************************************************
 * Private Functions
 *****************************************************************************/
static int encode_null_open(struct TINYREC_RECORDER_T *recorder)
{
    return TINYREC_OK;
}

static int encode_null_process(struct TINYREC_RECORDER_T *recorder, void *data, uint32_t size, uint8_t *out, uint32_t *out_size)
{
    memcpy(out, data, size);
    *out_size = size;
    return TINYREC_OK;
}

static int encode_null_close(struct TINYREC_RECORDER_T *recorder)
{
    return TINYREC_OK;
}

/******************************************************************************
 * Extern Encode Ops
 *****************************************************************************/
const struct TINYREC_ENCODE_OPS_T tinyrec_encode_null_ops = {
    .open    = encode_null_open,
    .process = encode_null_process,
    .close   = encode_null_close,
};