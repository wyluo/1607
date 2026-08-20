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
#include "tinyrec_device.h"
#include "tinyrec_errno.h"
#include "cmsis_os.h"

/******************************************************************************
 * Type Definitions
 *****************************************************************************/
struct TINYREC_DEVICE_T {
    const struct TINYREC_DEVICE_OPS_T *ops;
    bool                               exclusive;
};

/******************************************************************************
 * Static Variables
 *****************************************************************************/
extern const struct TINYREC_DEVICE_OPS_T tinyrec_device_codec_ops;
extern const struct TINYREC_DEVICE_OPS_T tinyrec_device_pcm_ops;

static const struct TINYREC_DEVICE_T g_devices[TINYREC_DEVICE_NUM] = {
    [TINYREC_DEVICE_CODEC] = {
        .ops       = &tinyrec_device_codec_ops,
        .exclusive = true,
    },

    [TINYREC_DEVICE_PCM] = {
        .ops       = &tinyrec_device_pcm_ops,
        .exclusive = false,
    },
};

static uint32_t g_device_ref_count[TINYREC_DEVICE_NUM] = {0};
static osMutexId_t g_device_lock;

/******************************************************************************
 * Public Functions
 *****************************************************************************/
int tinyrec_device_init(void)
{
    if (g_device_lock == NULL) {
        g_device_lock = osMutexNew(NULL);
        if (g_device_lock == NULL) {
            return TINYREC_ERR_NO_MEMORY;
        }
    }

    return TINYREC_OK;
}

int tinyrec_device_bind(struct TINYREC_RECORDER_T *recorder)
{
    int dev_id = recorder->cfg.device_cfg.dev_id;

    osMutexAcquire(g_device_lock, osWaitForever);
    if (g_devices[dev_id].exclusive && g_device_ref_count[dev_id] != 0) {
        osMutexRelease(g_device_lock);
        TINYREC_LOG_WARN("[device] bind rejected, rec=%p, dev=%d, reason=exclusive", recorder, dev_id);
        return TINYREC_ERR_RESOURCE_BUSY;
    }

    recorder->device_ops = g_devices[dev_id].ops;
    g_device_ref_count[dev_id]++;
    osMutexRelease(g_device_lock);

    TINYREC_LOG_INFO("[device] bind done, rec=%p, dev=%d", recorder, dev_id);
    return TINYREC_OK;
}

int tinyrec_device_unbind(struct TINYREC_RECORDER_T *recorder)
{
    int dev_id = recorder->cfg.device_cfg.dev_id;

    osMutexAcquire(g_device_lock, osWaitForever);
    if (g_device_ref_count[dev_id] == 0) {
        osMutexRelease(g_device_lock);
        TINYREC_LOG_ERROR("[device] unbind failed, ref_count already 0");
        return TINYREC_ERR_INTERNAL;
    }
    recorder->device_ops = NULL;
    g_device_ref_count[dev_id]--;
    osMutexRelease(g_device_lock);

    TINYREC_LOG_INFO("[device] unbind done, rec=%p, dev=%d", recorder, dev_id);
    return TINYREC_OK;
}