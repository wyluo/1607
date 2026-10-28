/***************************************************************************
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
 ****************************************************************************/
#include "app_mcpp_algo.h"
#include "plat_types.h"
#include "hal_trace.h"
#include "string.h"

#define FRAMEWORK_DEFAULT_BUF_SIZE       (1024 * 50)
#define FRAMEWORK_CALL_BUF_SIZE          (1024 * 50)
#define FRAMEWORK_AUDIO_BUF_SIZE         (1024 * 50)
#define FRAMEWORK_DEMO_BUF_SIZE          (1024 * 50)

#if defined(FREEMAN_ENABLED_STERO)
#define FRAMEWORK_VOICE_ASSIST_BUF_SIZE  (1024 * 60)
#else
#define FRAMEWORK_VOICE_ASSIST_BUF_SIZE  (1024 * 30)
#endif

#ifdef VOICE_ASSIST_ASC_ENABLED
#define FRAMEWORK_ASC_BUF_SIZE  (1024 * 30)
#else
#define FRAMEWORK_ASC_BUF_SIZE  (1024 * 0)
#endif

#ifdef MEMMAP_CMD_01
#define FRAMEWORK_CALL_FIR_LMS_SUM_BUF_SIZE (FRAMEWORK_CALL_BUF_SIZE + FRAMEWORK_AUDIO_BUF_SIZE + FRAMEWORK_VOICE_ASSIST_BUF_SIZE)
#endif

uint32_t get_mcpp_algo_heap_buffer_size(const char *name)
{
    uint32_t heap_buf_size = FRAMEWORK_DEFAULT_BUF_SIZE;

    /**
     * If multiple users may exist at the same time when MCPP is used,
     * Please set the buffer size to the sum of multiple users buffer sizes.
    */
    if (strcmp(name, "CALL") == 0) {
        heap_buf_size = FRAMEWORK_CALL_BUF_SIZE;
    } else if (strcmp(name, "AUDIO") == 0) {
        heap_buf_size = FRAMEWORK_AUDIO_BUF_SIZE + FRAMEWORK_VOICE_ASSIST_BUF_SIZE;
    } else if (strcmp(name, "DEMO") == 0) {
        heap_buf_size = FRAMEWORK_DEMO_BUF_SIZE;
    } else if (strcmp(name, "FIR_LMS") == 0) {
        heap_buf_size = FRAMEWORK_VOICE_ASSIST_BUF_SIZE + FRAMEWORK_AUDIO_BUF_SIZE;
    } else if (strcmp(name, "ASC") == 0) {
        heap_buf_size = FRAMEWORK_ASC_BUF_SIZE + FRAMEWORK_VOICE_ASSIST_BUF_SIZE;
    } else if (strcmp(name, "LEA_CALL") == 0) {
        heap_buf_size = FRAMEWORK_CALL_BUF_SIZE;
    }

#ifdef MEMMAP_CMD_01
    heap_buf_size = FRAMEWORK_CALL_FIR_LMS_SUM_BUF_SIZE;
#endif

    TRACE(0, "[%s] name:%s, heap_size:%d", __func__, name, heap_buf_size);
    return heap_buf_size;
}

#ifdef PCM_PROCESS_HEAP_USE_EXTERNAL_BUFF

#ifndef PCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE
#define PCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE   (1024 * 60)
#endif

__attribute__((aligned(32)))
static uint8_t mcpp_algo_external_heap_buf_impl[PCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE] = {0};

uint8_t *get_mcpp_algo_external_heap_buffer(const char *name, uint32_t *buf_size)
{
    uint32_t required = get_mcpp_algo_heap_buffer_size(name);
    ASSERT(required <= PCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE,
        "%s: required=%u > external_buf_size=%u, please increase PCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE",
        __func__, required, PCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE);

    if (buf_size != NULL) {
        *buf_size = PCM_PROCESS_EXTERNAL_HEAP_BUF_SIZE;
    }
    return mcpp_algo_external_heap_buf_impl;
}

#endif /* PCM_PROCESS_HEAP_USE_EXTERNAL_BUFF */
