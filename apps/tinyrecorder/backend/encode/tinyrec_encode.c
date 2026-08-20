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
#include "tinyrec_log.h"
#include "tinyrec_encode.h"
#include "tinyrec_errno.h"
#include "cmsis_os.h"

/******************************************************************************
 * Type Definitions
 *****************************************************************************/
struct TINYREC_ENCODE_T {
    const struct TINYREC_ENCODE_OPS_T *ops;
    bool                               exclusive;
};

/******************************************************************************
 * Static Variables
 *****************************************************************************/
extern const struct TINYREC_ENCODE_OPS_T tinyrec_encode_null_ops;
extern const struct TINYREC_ENCODE_OPS_T tinyrec_encode_opus_ops;

static const struct TINYREC_ENCODE_T g_encoders[TINYREC_ENCODE_NUM] = {
    [TINYREC_ENCODE_NULL] = {
        .ops       = &tinyrec_encode_null_ops,
        .exclusive = false,
    },
    [TINYREC_ENCODE_OPUS] = {
        .ops       = &tinyrec_encode_opus_ops,
        .exclusive = false,
    },
};

static uint32_t g_encode_ref_count[TINYREC_ENCODE_NUM] = {0};
static osMutexId_t g_encode_lock;

/******************************************************************************
 * Public Functions
 *****************************************************************************/
int tinyrec_encode_init(void)
{
    if (g_encode_lock == NULL) {
        g_encode_lock = osMutexNew(NULL);
        if (g_encode_lock == NULL) {
            return TINYREC_ERR_NO_MEMORY;
        }
    }

    return TINYREC_OK;
}

int tinyrec_encode_bind(struct TINYREC_RECORDER_T *recorder)
{
    int enc_id = recorder->cfg.encode_cfg.enc_id;

    osMutexAcquire(g_encode_lock, osWaitForever);
    if (g_encoders[enc_id].exclusive && g_encode_ref_count[enc_id] != 0) {
        osMutexRelease(g_encode_lock);
        TINYREC_LOG_WARN("[encode] bind rejected, rec=%p, enc=%d, reason=exclusive", recorder, enc_id);
        return TINYREC_ERR_RESOURCE_BUSY;
    }

    recorder->encode_ops = g_encoders[enc_id].ops;
    g_encode_ref_count[enc_id]++;
    osMutexRelease(g_encode_lock);
    TINYREC_LOG_INFO("[encode] bind done, rec=%p, enc=%d", recorder, enc_id);
    return TINYREC_OK;
}

int tinyrec_encode_unbind(struct TINYREC_RECORDER_T *recorder)
{
    int enc_id = recorder->cfg.encode_cfg.enc_id;

    osMutexAcquire(g_encode_lock, osWaitForever);
    if (g_encode_ref_count[enc_id] == 0) {
        osMutexRelease(g_encode_lock);
        TINYREC_LOG_ERROR("[encode] unbind failed, ref_count already 0");
        return TINYREC_ERR_INTERNAL;
    }
    recorder->encode_ops = NULL;
    g_encode_ref_count[enc_id]--;
    osMutexRelease(g_encode_lock);
    TINYREC_LOG_INFO("[encode] unbind done, rec=%p, enc=%d", recorder, enc_id);
    return TINYREC_OK;
}