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
#include "tinyrec_file.h"
#include "tinyrec_errno.h"
#include "cmsis_os.h"

/******************************************************************************
 * Type Definitions
 *****************************************************************************/
struct TINYREC_FILE_T {
    const struct TINYREC_FILE_OPS_T *ops;
    bool                             exclusive;
};

/******************************************************************************
 * Static Variables
 *****************************************************************************/
extern const struct TINYREC_FILE_OPS_T tinyrec_file_raw_ops;

static const struct TINYREC_FILE_T g_files[TINYREC_FILE_FORMAT_NUM] = {
    [TINYREC_FILE_FORMAT_RAW] = {
        .ops = &tinyrec_file_raw_ops,
        .exclusive = false,
    },
};

static uint32_t g_file_ref_count[TINYREC_FILE_FORMAT_NUM] = {0};
static osMutexId_t g_file_lock;

/******************************************************************************
 * Public Functions
 *****************************************************************************/
int tinyrec_file_init(void)
{
    if (g_file_lock == NULL) {
        g_file_lock = osMutexNew(NULL);
        if (g_file_lock == NULL) {
            return TINYREC_ERR_NO_MEMORY;
        }
    }

    return TINYREC_OK;
}

int tinyrec_file_bind(struct TINYREC_RECORDER_T *recorder)
{
    int fmt_id = recorder->cfg.file_cfg.fmt_id;

    osMutexAcquire(g_file_lock, osWaitForever);
    if (g_files[fmt_id].exclusive && g_file_ref_count[fmt_id] != 0) {
        osMutexRelease(g_file_lock);
        TINYREC_LOG_WARN("[file] bind rejected, rec=%p, fmt=%d, reason=exclusive", recorder, fmt_id);
        return TINYREC_ERR_RESOURCE_BUSY;
    }

    recorder->file_ops = g_files[fmt_id].ops;
    g_file_ref_count[fmt_id]++;
    osMutexRelease(g_file_lock);

    TINYREC_LOG_INFO("[file] bind done, rec=%p, fmt=%d", recorder, fmt_id);
    return TINYREC_OK;
}

int tinyrec_file_unbind(struct TINYREC_RECORDER_T *recorder)
{
    int fmt_id = recorder->cfg.file_cfg.fmt_id;

    osMutexAcquire(g_file_lock, osWaitForever);
    if (g_file_ref_count[fmt_id] == 0) {
        osMutexRelease(g_file_lock);
        TINYREC_LOG_ERROR("[file] unbind failed, ref_count already 0");
        return TINYREC_ERR_INTERNAL;
    }
    recorder->file_ops = NULL;
    g_file_ref_count[fmt_id]--;
    osMutexRelease(g_file_lock);

    TINYREC_LOG_INFO("[file] unbind done, rec=%p, fmt=%d", recorder, fmt_id);
    return TINYREC_OK;
}