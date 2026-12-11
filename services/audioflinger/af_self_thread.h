/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

/*
 * Self thread support for audioflinger.
 *
 * This header isolates the RTOS (cmsis_os.h) dependency introduced by the
 * self thread feature away from the OS-agnostic public header audioflinger.h.
 *
 * The caller is responsible for guarding the inclusion with
 * AF_SELF_THREAD_SUPPORT, following the same convention used for other
 * optional feature headers in this directory (e.g. codec_int.h under
 * AF_DEVICE_INT_CODEC). When the macro is undefined, the caller must not
 * include this file, so that no OS header is ever pulled in.
 *
 * Usage:
 *   #ifdef AF_SELF_THREAD_SUPPORT
 *   #include "af_self_thread.h"
 *   #endif
 */
#ifndef AF_SELF_THREAD_H
#define AF_SELF_THREAD_H

#include "cmsis_os.h"
#include "hal_aud.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Bind list entry for batch bind/unbind of streams to a self thread */
struct AF_SELF_THREAD_BIND_ENTRY_T {
    enum AUD_STREAM_ID_T id;
    enum AUD_STREAM_T    stream;
};

/* ---- Thread lifecycle layer ---- */

/**
 * @brief Create a self thread instance (alloc + create).
 *
 * Allocates a free slot internally and creates a dedicated thread.
 * The caller does not need to know the internal array index.
 *
 * @param name       Thread name (NUL-terminated; copied internally, may be NULL)
 * @param stack_mem  Pointer to caller-provided stack memory, or NULL for dynamic allocation.
 *                  Must be paired with a non-zero stack_size (mismatched pairs are rejected).
 * @param stack_size Stack size in bytes. When stack_mem is non-NULL, must match the actual
 *                  buffer size (8-byte aligned, minimum 72 bytes after alignment).
 *                  0 for RTOS default when dynamically allocated (stack_mem == NULL).
 * @param priority   Thread priority (osPriorityNone to use the default osPriorityAboveNormal)
 * @return Thread ID (tid) on success, NULL on failure
 */
osThreadId_t af_self_thread_create(const char *name, void *stack_mem,
                                   uint32_t stack_size, osPriority_t priority);

/**
 * @brief Destroy a self thread instance by tid.
 *
 * Terminates the thread and destroys its run_lock_mutex.
 * Uses osThreadJoinable + osThreadJoin for deterministic teardown: the
 * thread is created joinable and joined after it sets exited, guaranteeing
 * the stack is no longer in use before stack_mem is reclaimed. If the
 * thread does not set exited within the grace timeout, returns
 * AF_RES_FAILD without reclaiming (the caller may retry).
 * If streams are still bound (stream_mask != 0), auto-clears the
 * mask and traces a warning (defensive cleanup, does not replace
 * explicit unbind by the caller).
 *
 * @param tid  Thread ID returned by af_self_thread_create
 * @return AF_RES_SUCCESS on success, AF_RES_FAILD on error
 */
uint32_t af_self_thread_destroy(osThreadId_t tid);

/**
 * @brief Set the priority of a self thread instance by tid.
 *
 * @note Self threads do NOT participate in the automatic priority boost
 * mechanism of af_set_priority()/af_reset_priority(), which only operates
 * on the shared af_thread_tid. Callers must manage self thread priority
 * explicitly via this API.
 *
 * @param tid      Thread ID returned by af_self_thread_create
 * @param priority New thread priority
 * @return AF_RES_SUCCESS on success, AF_RES_FAILD on error
 */
uint32_t af_self_thread_set_priority(osThreadId_t tid, osPriority_t priority);

/* ---- Stream binding layer ---- */

/**
 * @brief Bind multiple (id,stream) pairs to a self thread by tid.
 *
 * If a stream is already bound to another thread, it is unbound
 * from the old thread and rebind to the new one (with a trace warning).
 * Must be called before af_stream_open().
 *
 * @param bind_list  Array of (id,stream) entries to bind
 * @param list_size  Number of entries in bind_list
 * @param tid        Thread ID returned by af_self_thread_create
 * @return AF_RES_SUCCESS on success, AF_RES_FAILD on error
 */
uint32_t af_stream_bind_self_thread(
    const struct AF_SELF_THREAD_BIND_ENTRY_T *bind_list,
    uint32_t list_size,
    osThreadId_t tid);

/**
 * @brief Unbind multiple (id,stream) pairs from their bound thread.
 *
 * Automatically finds which thread each (id,stream) is bound to
 * and clears the corresponding bit in stream_mask.
 * Must be called after af_stream_close(); rejects any stream that is
 * still open to avoid racing with the active DMA IRQ handler.
 *
 * @param bind_list  Array of (id,stream) entries to unbind
 * @param list_size  Number of entries in bind_list
 * @return AF_RES_SUCCESS on success, AF_RES_FAILD on error
 */
uint32_t af_stream_unbind_self_thread(
    const struct AF_SELF_THREAD_BIND_ENTRY_T *bind_list,
    uint32_t list_size);

#ifdef __cplusplus
}
#endif

#endif /* AF_SELF_THREAD_H */
