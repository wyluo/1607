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
#include "tinyrec_list.h"
#include "tinyrec_mm.h"
#include "tinyrec_device.h"
#include "tinyrec_encode.h"
#include "tinyrec_file.h"
#include "tinyrec_core.h"
#include "tinyrec_errno.h"

/******************************************************************************
 * Macro Definitions
 *****************************************************************************/
#ifndef TINYREC_THREAD_STACK_SIZE
#define TINYREC_THREAD_STACK_SIZE   (1024 * 6) /* opus encoding needs large stack */
#endif

#ifndef TINYREC_OUT_BUF_SIZE
#define TINYREC_OUT_BUF_SIZE        (1024 * 4) /* typical nand nvm page size 4KiB */
#endif

#ifndef TINYREC_RINGBUF_FRAMES
#define TINYREC_RINGBUF_FRAMES      (2)
#endif

/******************************************************************************
 * Static Variables
 *****************************************************************************/
static TINYREC_DECLARE_LIST(g_all_recorders);
static osMutexId_t g_lock;
static volatile int g_init_state;

/******************************************************************************
 * Helper Functions
 ******************************************************************************/
static inline struct TINYREC_OUT_BUF_T *tinyrec_get_active_out_buf(struct TINYREC_RECORDER_T *recorder)
{
    return &recorder->out_buf[recorder->out_buf_idx & 0x1];
}

static inline void tinyrec_advance_out_buf(struct TINYREC_RECORDER_T *recorder)
{
    recorder->out_buf_idx++;
}

static inline uint32_t tinyrec_write_out_buf(struct TINYREC_OUT_BUF_T *out_buf, uint8_t *data, uint32_t size)
{
    uint32_t write_len = out_buf->free_size >= size ? size : out_buf->free_size;
    memcpy(out_buf->data + out_buf->size - out_buf->free_size, data, write_len);
    out_buf->free_size -= write_len;

    return write_len;
}

static inline void tinyrec_reset_out_buf(struct TINYREC_OUT_BUF_T *out_buf)
{
    out_buf->free_size = out_buf->size;
}

/******************************************************************************
 * Private Functions
 ******************************************************************************/
static bool tinyrec_state_can_config_device(enum TINYREC_STATE_E state)
{
    return state == TINYREC_STATE_IDLE;
}

static bool tinyrec_state_can_start_record(enum TINYREC_STATE_E state)
{
    switch (state) {
    case TINYREC_STATE_READY:
    case TINYREC_STATE_STOPPED:
        return true;
    default:
        return false;
    }
}

static bool tinyrec_state_can_pause(enum TINYREC_STATE_E state)
{
    return state == TINYREC_STATE_RECORDING;
}

static bool tinyrec_state_can_resume(enum TINYREC_STATE_E state)
{
    return state == TINYREC_STATE_PAUSED;
}

static bool tinyrec_state_can_finish_record(enum TINYREC_STATE_E state)
{
    switch (state) {
    case TINYREC_STATE_RECORDING:
    case TINYREC_STATE_PAUSED:
    case TINYREC_STATE_ERROR:
        return true;
    default:
        return false;
    }
}

static bool tinyrec_state_can_transition(enum TINYREC_STATE_E old_state, enum TINYREC_STATE_E new_state)
{
    switch (old_state) {
    case TINYREC_STATE_IDLE:
        return (new_state == TINYREC_STATE_READY ||
                new_state == TINYREC_STATE_ERROR);

    case TINYREC_STATE_READY:
        return (new_state == TINYREC_STATE_RECORDING ||
                new_state == TINYREC_STATE_ERROR);

    case TINYREC_STATE_RECORDING:
        return (new_state == TINYREC_STATE_PAUSED ||
                new_state == TINYREC_STATE_FLUSHING ||
                new_state == TINYREC_STATE_ERROR);

    case TINYREC_STATE_PAUSED:
        return (new_state == TINYREC_STATE_RECORDING ||
                new_state == TINYREC_STATE_FLUSHING ||
                new_state == TINYREC_STATE_ERROR);

    case TINYREC_STATE_FLUSHING:
        return (new_state == TINYREC_STATE_STOPPED ||
                new_state == TINYREC_STATE_ERROR);

    case TINYREC_STATE_STOPPED:
        return (new_state == TINYREC_STATE_RECORDING ||
                new_state == TINYREC_STATE_ERROR);

    case TINYREC_STATE_ERROR:
        return (new_state == TINYREC_STATE_FLUSHING ||
                new_state == TINYREC_STATE_STOPPED);

    default:
        return false;
    }
}

static int tinyrec_state_set(struct TINYREC_RECORDER_T *recorder, enum TINYREC_STATE_E new_state)
{
    enum TINYREC_STATE_E old_state;

    osMutexAcquire(recorder->lock, osWaitForever);
    old_state = recorder->state;
    if (old_state == new_state) {
        osMutexRelease(recorder->lock);
        return TINYREC_OK;
    }

    if (!tinyrec_state_can_transition(old_state, new_state)) {
        TINYREC_LOG_WARN("[state] transition rejected, rec=%p, from=%d, to=%d",
                          recorder, old_state, new_state);
        osMutexRelease(recorder->lock);
        return TINYREC_ERR_INVALID_STATE;
    }

    recorder->state = new_state;
    osMutexRelease(recorder->lock);

    TINYREC_LOG_INFO("[state] changed, rec=%p, from=%d, to=%d",
                     recorder, old_state, new_state);
    return TINYREC_OK;
}

static void tinyrec_release_out_bufs(struct TINYREC_RECORDER_T *recorder)
{
    if (recorder->out_buf[0].data) {
        tinyrec_heap_free(recorder->out_buf[0].data);
        recorder->out_buf[0].data = NULL;
    }
    recorder->out_buf[0].size = 0;
    recorder->out_buf[0].free_size = 0;

    if (recorder->out_buf[1].data) {
        tinyrec_heap_free(recorder->out_buf[1].data);
        recorder->out_buf[1].data = NULL;
    }
    recorder->out_buf[1].size = 0;
    recorder->out_buf[1].free_size = 0;
    recorder->out_buf_idx = 0;
}

static int tinyrec_process_one_frame(struct TINYREC_RECORDER_T *recorder)
{
    int ret;
    struct TINYREC_OUT_BUF_T *active_out_buf;
    struct TINYREC_OUT_BUF_T *next_out_buf = NULL;
    uint32_t free_size;

    ret = tinyrec_ringbuf_read(&recorder->pcm_rb, recorder->pcm_frame_buf, recorder->frame_size);
    if (tinyrec_is_error(ret)) {
        return ret;
    }

    ret = recorder->encode_ops->process(recorder, recorder->pcm_frame_buf, recorder->frame_size,
                                        recorder->pcm_encode_buf, &recorder->pcm_encode_size);
    if (tinyrec_is_error(ret)) {
        return ret;
    }
    ASSERT(recorder->pcm_encode_size <= TINYREC_OUT_BUF_SIZE, "pcm_encode_size(%d) > TINYREC_OUT_BUF_SIZE(%d)", \
        recorder->pcm_encode_size, TINYREC_OUT_BUF_SIZE);

    active_out_buf = tinyrec_get_active_out_buf(recorder);
    free_size = active_out_buf->free_size;
    if (free_size > recorder->pcm_encode_size) {
        tinyrec_write_out_buf(active_out_buf, recorder->pcm_encode_buf, recorder->pcm_encode_size);
    } else {
        tinyrec_write_out_buf(active_out_buf, recorder->pcm_encode_buf, free_size);
        tinyrec_advance_out_buf(recorder);
        next_out_buf = tinyrec_get_active_out_buf(recorder);
        tinyrec_write_out_buf(next_out_buf, recorder->pcm_encode_buf + free_size,
                              recorder->pcm_encode_size - free_size);
    }

    if (next_out_buf) {
        ret = recorder->file_ops->write(recorder, active_out_buf->data, active_out_buf->size);
        if (tinyrec_is_error(ret)) {
            return ret;
        }
        tinyrec_reset_out_buf(active_out_buf);
    }

    return TINYREC_OK;
}

static void tinyrec_cleanup_device_base(struct TINYREC_RECORDER_T *recorder)
{
    if (recorder->pcm_encode_buf) {
        tinyrec_heap_free(recorder->pcm_encode_buf);
        recorder->pcm_encode_buf = NULL;
    }

    if (recorder->pcm_frame_buf) {
        tinyrec_heap_free(recorder->pcm_frame_buf);
        recorder->pcm_frame_buf = NULL;
    }

    if (recorder->resource_status & TINYREC_DEVICE_OPENED) {
        recorder->device_ops->close(recorder);
        recorder->resource_status &= ~TINYREC_DEVICE_OPENED;
    }

    if (recorder->resource_status & TINYREC_DEVICE_BOUND) {
        tinyrec_device_unbind(recorder);
        recorder->resource_status &= ~TINYREC_DEVICE_BOUND;
    }

    if (recorder->resource_status & TINYREC_RINGBUF_INITED) {
        tinyrec_ringbuf_deinit(&recorder->pcm_rb);
        recorder->resource_status &= ~TINYREC_RINGBUF_INITED;
    }

    recorder->frame_size = 0;
}

static void tinyrec_cleanup_record_session(struct TINYREC_RECORDER_T *recorder)
{
    if (recorder->cfg.file_cfg.filename) {
        tinyrec_heap_free(recorder->cfg.file_cfg.filename);
        recorder->cfg.file_cfg.filename = NULL;
    }

    if (recorder->resource_status & TINYREC_FILE_BOUND) {
        tinyrec_file_unbind(recorder);
        recorder->resource_status &= ~TINYREC_FILE_BOUND;
    }

    if (recorder->resource_status & TINYREC_ENCODE_BOUND) {
        tinyrec_encode_unbind(recorder);
        recorder->resource_status &= ~TINYREC_ENCODE_BOUND;
    }
}

static int tinyrec_finish_record(struct TINYREC_RECORDER_T *recorder, bool discard)
{
    int ret;
    int first_err = recorder->first_error;
    uint32_t tail_size = 0;

    if (recorder->frame_size == 0) {
        TINYREC_LOG_ERROR("[core] finish failed, rec=%p, reason=invalid_frame_size", recorder);
        return TINYREC_ERR_INTERNAL;
    }

    tail_size = tinyrec_ringbuf_data_len(&recorder->pcm_rb) % recorder->frame_size;

    if (tail_size > 0 && tail_size < recorder->frame_size) {
        ret = tinyrec_ringbuf_fill_zero(&recorder->pcm_rb, recorder->frame_size - tail_size);
        if (tinyrec_is_error(ret) && first_err == TINYREC_OK) {
            first_err = ret;
        }
    }

    while (tinyrec_ringbuf_data_len(&recorder->pcm_rb) >= recorder->frame_size) {
        ret = tinyrec_process_one_frame(recorder);
        if (tinyrec_is_error(ret)) {
            if (first_err == TINYREC_OK) {
                first_err = ret;
            }
            break;
        }
    }

    if (recorder->resource_status & TINYREC_FILE_OPENED) {
        struct TINYREC_OUT_BUF_T *active_out_buf = tinyrec_get_active_out_buf(recorder);
        uint32_t used_size = 0;

        if (active_out_buf->data) {
            used_size = active_out_buf->size - active_out_buf->free_size;
            if (used_size > 0) {
                ret = recorder->file_ops->write(recorder, active_out_buf->data, used_size);
                if (tinyrec_is_error(ret) && first_err == TINYREC_OK) {
                    first_err = ret;
                }
            }
        }

        if (!discard) {
            ret = recorder->file_ops->close(recorder);
            if (tinyrec_is_error(ret) && first_err == TINYREC_OK) {
                first_err = ret;
            }
            TINYREC_LOG_INFO("[core] finalize done, rec=%p", recorder);
        } else {
            ret = recorder->file_ops->discard(recorder);
            if (tinyrec_is_error(ret) && first_err == TINYREC_OK) {
                first_err = ret;
            }
            TINYREC_LOG_INFO("[core] discard done, rec=%p", recorder);
        }
        recorder->resource_status &= ~TINYREC_FILE_OPENED;
    }

    if (recorder->resource_status & TINYREC_ENCODE_OPENED) {
        ret = recorder->encode_ops->close(recorder);
        if (tinyrec_is_error(ret) && first_err == TINYREC_OK) {
            first_err = ret;
        }
        recorder->resource_status &= ~TINYREC_ENCODE_OPENED;
    }

    if (recorder->resource_status & TINYREC_DEVICE_STARTED) {
        ret = recorder->device_ops->stop(recorder);
        if (tinyrec_is_error(ret) && first_err == TINYREC_OK) {
            first_err = ret;
        }
        recorder->resource_status &= ~TINYREC_DEVICE_STARTED;
    }

    tinyrec_release_out_bufs(recorder);
    return first_err;
}

static struct TINYREC_RECORDER_T *tinyrec_get_recorder(TINYREC_HANDLE_T handle)
{
    struct TINYREC_RECORDER_T *recorder = (struct TINYREC_RECORDER_T *)handle;
    struct tinyrec_list *node = NULL;

    if (handle == NULL) {
        return NULL;
    }

    osMutexAcquire(g_lock, osWaitForever);
    tinyrec_list_for_each(&g_all_recorders, node) {
        if (node == &recorder->node) {
            osMutexRelease(g_lock);
            return recorder;
        }
    }
    osMutexRelease(g_lock);

    return NULL;
}

static int tinyrec_submit_worker_cmd(struct TINYREC_RECORDER_T *recorder,
                                     enum TINYREC_WORKER_CMD_E cmd)
{
    int result;

    osMutexAcquire(recorder->lock, osWaitForever);
    if (recorder->destroying && cmd != TINYREC_WORKER_CMD_DESTROY) {
        osMutexRelease(recorder->lock);
        return TINYREC_ERR_INVALID_STATE;
    }
    if (recorder->worker_cmd != TINYREC_WORKER_CMD_NONE) {
        osMutexRelease(recorder->lock);
        return TINYREC_ERR_BUSY;
    }
    if (cmd == TINYREC_WORKER_CMD_DESTROY) {
        recorder->destroying = true;
    }
    recorder->worker_result = TINYREC_OK;
    recorder->worker_cmd = cmd;
    osMutexRelease(recorder->lock);

    osThreadFlagsSet(recorder->thread_id, 0x1);
    osSemaphoreAcquire(recorder->worker_sync, osWaitForever);

    osMutexAcquire(recorder->lock, osWaitForever);
    result = recorder->worker_result;
    osMutexRelease(recorder->lock);
    return result;
}

static void tinyrec_set_first_error(struct TINYREC_RECORDER_T *recorder, int err)
{
    if (tinyrec_is_error(err) && recorder->first_error == TINYREC_OK) {
        recorder->first_error = err;
    }
}

static void tinyrec_worker_complete_cmd(struct TINYREC_RECORDER_T *recorder, int result)
{
    osMutexAcquire(recorder->lock, osWaitForever);
    recorder->worker_result = result;
    recorder->worker_cmd = TINYREC_WORKER_CMD_NONE;
    osMutexRelease(recorder->lock);

    osSemaphoreRelease(recorder->worker_sync);
}

static void tinyrec_worker(void *arg)
{
    struct TINYREC_RECORDER_T *recorder = (struct TINYREC_RECORDER_T *)arg;

    while (1) {
        int ret = 0;
        enum TINYREC_WORKER_CMD_E cmd = TINYREC_WORKER_CMD_NONE;

        osThreadFlagsWait(CMSIS_V1_SIGNAL_ANY, osFlagsWaitAny, osWaitForever);

        osMutexAcquire(recorder->lock, osWaitForever);
        cmd = recorder->worker_cmd;
        osMutexRelease(recorder->lock);

        if (cmd == TINYREC_WORKER_CMD_DEVICE) {
            int sampbytes;

            if (!tinyrec_state_can_config_device(recorder->state)) {
                tinyrec_worker_complete_cmd(recorder, TINYREC_ERR_INVALID_STATE);
                continue;
            }

            recorder->cfg.device_cfg = recorder->pending_device_cfg;
            sampbytes = recorder->cfg.device_cfg.bit_depth == 16 ? 2 : 4;
            recorder->frame_size = (uint64_t)recorder->cfg.device_cfg.samprate * recorder->cfg.device_cfg.channels *
                                   sampbytes * recorder->cfg.device_cfg.frame_ms / 1000;

            ret = tinyrec_ringbuf_init(&recorder->pcm_rb, recorder->frame_size * TINYREC_RINGBUF_FRAMES);
            if (tinyrec_is_error(ret)) {
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status |= TINYREC_RINGBUF_INITED;

            ret = tinyrec_device_bind(recorder);
            if (tinyrec_is_error(ret)) {
                tinyrec_cleanup_device_base(recorder);
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status |= TINYREC_DEVICE_BOUND;

            recorder->pcm_frame_buf = tinyrec_heap_alloc(recorder->frame_size);
            recorder->pcm_encode_buf = tinyrec_heap_alloc(recorder->frame_size);
            if (recorder->pcm_frame_buf == NULL || recorder->pcm_encode_buf == NULL) {
                tinyrec_cleanup_device_base(recorder);
                tinyrec_worker_complete_cmd(recorder, TINYREC_ERR_NO_MEMORY);
                continue;
            }

            ret = recorder->device_ops->open(recorder);
            if (tinyrec_is_error(ret)) {
                tinyrec_cleanup_device_base(recorder);
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status |= TINYREC_DEVICE_OPENED;
            tinyrec_state_set(recorder, TINYREC_STATE_READY);
            tinyrec_worker_complete_cmd(recorder, TINYREC_OK);
            continue;
        }

        if (cmd == TINYREC_WORKER_CMD_RECORD) {
            if (!tinyrec_state_can_start_record(recorder->state)) {
                tinyrec_worker_complete_cmd(recorder, TINYREC_ERR_INVALID_STATE);
                continue;
            }

            recorder->cfg.encode_cfg = recorder->pending_encode_cfg;
            recorder->cfg.file_cfg = recorder->pending_file_cfg;
            recorder->pending_file_cfg.filename = NULL;
            recorder->out_buf_idx = 0;
            recorder->first_error = TINYREC_OK;

            ret = tinyrec_encode_bind(recorder);
            if (tinyrec_is_error(ret)) {
                tinyrec_cleanup_record_session(recorder);
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status |= TINYREC_ENCODE_BOUND;

            ret = tinyrec_file_bind(recorder);
            if (tinyrec_is_error(ret)) {
                tinyrec_cleanup_record_session(recorder);
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status |= TINYREC_FILE_BOUND;

            ret = recorder->file_ops->open(recorder);
            if (tinyrec_is_error(ret)) {
                tinyrec_cleanup_record_session(recorder);
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status |= TINYREC_FILE_OPENED;

            ret = recorder->encode_ops->open(recorder);
            if (tinyrec_is_error(ret)) {
                recorder->file_ops->discard(recorder);
                recorder->resource_status &= ~TINYREC_FILE_OPENED;
                tinyrec_cleanup_record_session(recorder);
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status |= TINYREC_ENCODE_OPENED;

            recorder->out_buf[0].data = tinyrec_heap_alloc(TINYREC_OUT_BUF_SIZE);
            recorder->out_buf[1].data = tinyrec_heap_alloc(TINYREC_OUT_BUF_SIZE);
            recorder->out_buf[0].size = TINYREC_OUT_BUF_SIZE;
            recorder->out_buf[0].free_size = TINYREC_OUT_BUF_SIZE;
            recorder->out_buf[1].size = TINYREC_OUT_BUF_SIZE;
            recorder->out_buf[1].free_size = TINYREC_OUT_BUF_SIZE;
            if (recorder->out_buf[0].data == NULL || recorder->out_buf[1].data == NULL) {
                tinyrec_finish_record(recorder, true);
                tinyrec_cleanup_record_session(recorder);
                tinyrec_worker_complete_cmd(recorder, TINYREC_ERR_NO_MEMORY);
                continue;
            }

            ret = recorder->device_ops->start(recorder);
            if (tinyrec_is_error(ret)) {
                tinyrec_finish_record(recorder, true);
                tinyrec_cleanup_record_session(recorder);
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status |= TINYREC_DEVICE_STARTED;
            tinyrec_state_set(recorder, TINYREC_STATE_RECORDING);
            tinyrec_worker_complete_cmd(recorder, TINYREC_OK);
            continue;
        }

        if (cmd == TINYREC_WORKER_CMD_PAUSE) {
            if (!tinyrec_state_can_pause(recorder->state)) {
                tinyrec_worker_complete_cmd(recorder, TINYREC_ERR_INVALID_STATE);
                continue;
            }
            ret = recorder->device_ops->stop(recorder);
            if (tinyrec_is_error(ret)) {
                tinyrec_set_first_error(recorder, ret);
                tinyrec_state_set(recorder, TINYREC_STATE_ERROR);
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status &= ~TINYREC_DEVICE_STARTED;
            tinyrec_state_set(recorder, TINYREC_STATE_PAUSED);
            tinyrec_worker_complete_cmd(recorder, TINYREC_OK);
            continue;
        }

        if (cmd == TINYREC_WORKER_CMD_RESUME) {
            if (!tinyrec_state_can_resume(recorder->state)) {
                tinyrec_worker_complete_cmd(recorder, TINYREC_ERR_INVALID_STATE);
                continue;
            }
            ret = recorder->device_ops->start(recorder);
            if (tinyrec_is_error(ret)) {
                tinyrec_set_first_error(recorder, ret);
                tinyrec_state_set(recorder, TINYREC_STATE_ERROR);
                tinyrec_worker_complete_cmd(recorder, ret);
                continue;
            }
            recorder->resource_status |= TINYREC_DEVICE_STARTED;
            tinyrec_state_set(recorder, TINYREC_STATE_RECORDING);
            tinyrec_worker_complete_cmd(recorder, TINYREC_OK);
            continue;
        }

        if (cmd == TINYREC_WORKER_CMD_STOP || cmd == TINYREC_WORKER_CMD_QUIT) {
            enum TINYREC_STATE_E finish_state = recorder->state;

            if (!tinyrec_state_can_finish_record(finish_state)) {
                tinyrec_worker_complete_cmd(recorder, TINYREC_ERR_INVALID_STATE);
                continue;
            }
            tinyrec_state_set(recorder, TINYREC_STATE_FLUSHING);
            ret = tinyrec_finish_record(recorder, cmd == TINYREC_WORKER_CMD_QUIT);
            if (tinyrec_is_error(ret) && finish_state != TINYREC_STATE_ERROR) {
                tinyrec_set_first_error(recorder, ret);
                tinyrec_state_set(recorder, TINYREC_STATE_ERROR);
            } else {
                tinyrec_state_set(recorder, TINYREC_STATE_STOPPED);
            }
            tinyrec_cleanup_record_session(recorder);
            tinyrec_worker_complete_cmd(recorder, ret);
            continue;
        }

        if (cmd == TINYREC_WORKER_CMD_DESTROY) {
            if (tinyrec_state_can_finish_record(recorder->state)) {
                enum TINYREC_STATE_E finish_state = recorder->state;

                tinyrec_state_set(recorder, TINYREC_STATE_FLUSHING);
                ret = tinyrec_finish_record(recorder, true);
                if (tinyrec_is_error(ret) && finish_state != TINYREC_STATE_ERROR) {
                    tinyrec_set_first_error(recorder, ret);
                    tinyrec_state_set(recorder, TINYREC_STATE_ERROR);
                } else {
                    tinyrec_state_set(recorder, TINYREC_STATE_STOPPED);
                }
            }

            if (recorder->resource_status & TINYREC_DEVICE_STARTED) {
                recorder->device_ops->stop(recorder);
                recorder->resource_status &= ~TINYREC_DEVICE_STARTED;
            }

            tinyrec_release_out_bufs(recorder);

            if (recorder->resource_status & TINYREC_ENCODE_OPENED) {
                recorder->encode_ops->close(recorder);
                recorder->resource_status &= ~TINYREC_ENCODE_OPENED;
            }

            if (recorder->resource_status & TINYREC_FILE_OPENED) {
                recorder->file_ops->discard(recorder);
                recorder->resource_status &= ~TINYREC_FILE_OPENED;
            }

            tinyrec_cleanup_record_session(recorder);
            tinyrec_cleanup_device_base(recorder);
            recorder->worker_exit_req = true;
        }

        if (recorder->worker_exit_req) {
            tinyrec_worker_complete_cmd(recorder, TINYREC_OK);
            osThreadExit();
        }

        while (1) {
            if (recorder->state == TINYREC_STATE_ERROR ||
                recorder->state == TINYREC_STATE_PAUSED ||
                recorder->state == TINYREC_STATE_FLUSHING ||
                recorder->frame_size == 0 ||
                recorder->pcm_frame_buf == NULL ||
                recorder->pcm_encode_buf == NULL ||
                recorder->encode_ops == NULL ||
                recorder->file_ops == NULL) {
                break;
            }

            if (tinyrec_ringbuf_data_len(&recorder->pcm_rb) < recorder->frame_size) {
                break;
            }

            ret = tinyrec_process_one_frame(recorder);
            if (tinyrec_is_error(ret)) {
                tinyrec_set_first_error(recorder, ret);
                tinyrec_state_set(recorder, TINYREC_STATE_ERROR);
                break;
            }
        }
    }
}

/******************************************************************************
 * Public Functions
 ******************************************************************************/
TINYREC_HANDLE_T tinyrec_core_create(void)
{
    struct TINYREC_RECORDER_T *recorder = NULL;

    uint32_t lock = int_lock();
    if (g_init_state == 0) {
        g_init_state = 1;
        int_unlock(lock);

        g_lock = osMutexNew(NULL);
        ASSERT(g_lock != NULL, "g_lock is NULL");
        tinyrec_heap_init();
        if (tinyrec_device_init() != TINYREC_OK ||
            tinyrec_encode_init() != TINYREC_OK ||
            tinyrec_file_init() != TINYREC_OK) {
            osMutexDelete(g_lock);
            g_lock = NULL;
            g_init_state = 0;
            return NULL;
        }
        g_init_state = 2;
    } else {
        int_unlock(lock);
        if (g_init_state == 1) {
            while (g_init_state == 1) {
                osDelay(1);
            }
        }
        if (g_init_state != 2) {
            return NULL;
        }
    }

    recorder = tinyrec_heap_alloc(sizeof(struct TINYREC_RECORDER_T));
    if (recorder == NULL) {
        TINYREC_LOG_ERROR("[core] recorder create failed, reason=alloc_fail");
        return NULL;
    }
    memset(recorder, 0, sizeof(struct TINYREC_RECORDER_T));

    recorder->worker_exit_req = false;
    recorder->first_error = TINYREC_OK;
    recorder->resource_status = 0;

    recorder->lock = osMutexNew(NULL);
    if (recorder->lock == NULL) {
        tinyrec_heap_free(recorder);
        TINYREC_LOG_ERROR("[core] recorder create failed, reason=lock_create_fail");
        return NULL;
    }
    recorder->worker_sync = osSemaphoreNew(1, 0, NULL);
    if (recorder->worker_sync == NULL) {
        osMutexDelete(recorder->lock);
        tinyrec_heap_free(recorder);
        TINYREC_LOG_ERROR("[core] recorder create failed, reason=worker_sync_create_fail");
        return NULL;
    }

    osThreadAttr_t thread_attr;
    memset(&thread_attr, 0, sizeof(osThreadAttr_t));
    thread_attr.name = "tinyrec_worker";
    thread_attr.attr_bits = osThreadJoinable;
    thread_attr.stack_size = TINYREC_THREAD_STACK_SIZE;
    thread_attr.priority = osPriorityHigh;

    recorder->thread_id = osThreadNew(tinyrec_worker, recorder, &thread_attr);
    if (recorder->thread_id == NULL) {
        osSemaphoreDelete(recorder->worker_sync);
        osMutexDelete(recorder->lock);
        tinyrec_heap_free(recorder);
        TINYREC_LOG_ERROR("[core] recorder create failed, reason=thread_create_fail");
        return NULL;
    }

    recorder->state = TINYREC_STATE_IDLE;

    osMutexAcquire(g_lock, osWaitForever);
    tinyrec_list_add_tail(&g_all_recorders, &recorder->node);
    osMutexRelease(g_lock);

    TINYREC_LOG_INFO("[core] recorder created, rec=%p", recorder);
    return (TINYREC_HANDLE_T)recorder;
}

int tinyrec_core_device(TINYREC_HANDLE_T handle, struct TINYREC_DEVICE_CFG_T *device_cfg)
{
    int ret;
    struct TINYREC_RECORDER_T *recorder = tinyrec_get_recorder(handle);

    if (recorder == NULL) {
        TINYREC_LOG_WARN("[core] device config failed, rec=%p, reason=rec_not_found", handle);
        return TINYREC_ERR_NOT_FOUND;
    }

    if (device_cfg == NULL) {
        TINYREC_LOG_WARN("[core] device config failed, rec=%p, reason=null_device_cfg", handle);
        return TINYREC_ERR_INVALID_ARG;
    }

    if (device_cfg->dev_id >= TINYREC_DEVICE_NUM) {
        TINYREC_LOG_WARN("[core] device config failed, rec=%p, dev=%d, reason=invalid_dev",
                         handle, device_cfg->dev_id);
        return TINYREC_ERR_INVALID_ARG;
    }

    if (device_cfg->bit_depth != 16 && device_cfg->bit_depth != 24) {
        TINYREC_LOG_WARN("[core] device config failed, rec=%p, bit_depth=%d, reason=unsupported",
                         handle, device_cfg->bit_depth);
        return TINYREC_ERR_UNSUPPORTED;
    }

    if (device_cfg->samprate == 0 || device_cfg->channels == 0 || device_cfg->frame_ms == 0) {
        return TINYREC_ERR_INVALID_ARG;
    }

    osMutexAcquire(recorder->lock, osWaitForever);
    recorder->pending_device_cfg = *device_cfg;
    osMutexRelease(recorder->lock);

    ret = tinyrec_submit_worker_cmd(recorder, TINYREC_WORKER_CMD_DEVICE);
    if (tinyrec_is_error(ret)) {
        TINYREC_LOG_ERROR("[core] device config failed, rec=%p, ret=%d", handle, ret);
        return ret;
    }

    TINYREC_LOG_INFO("[core] device config done, rec=%p, dev=%d, rate=%d, bits=%d, \
                      ch=%d, frame_ms=%d, frame_size=%d", handle,
                      recorder->cfg.device_cfg.dev_id, recorder->cfg.device_cfg.samprate,
                      recorder->cfg.device_cfg.bit_depth, recorder->cfg.device_cfg.channels,
                      recorder->cfg.device_cfg.frame_ms, recorder->frame_size);
    return TINYREC_OK;
}

int tinyrec_core_record(TINYREC_HANDLE_T handle, struct TINYREC_FILE_CFG_T *file_cfg, struct TINYREC_ENCODE_CFG_T *encode_cfg)
{
    int ret;
    struct TINYREC_RECORDER_T *recorder = tinyrec_get_recorder(handle);

    if (recorder == NULL) {
        TINYREC_LOG_WARN("[core] record failed, rec=%p, reason=rec_not_found", handle);
        return TINYREC_ERR_NOT_FOUND;
    }

    if (file_cfg == NULL || encode_cfg == NULL) {
        TINYREC_LOG_WARN("[core] record failed, rec=%p, reason=invalid_arg", handle);
        return TINYREC_ERR_INVALID_ARG;
    }

    if (file_cfg->fmt_id >= TINYREC_FILE_FORMAT_NUM) {
        TINYREC_LOG_WARN("[core] record failed, rec=%p, fmt=%d, reason=invalid_fmt",
                         handle, file_cfg->fmt_id);
        return TINYREC_ERR_INVALID_ARG;
    }

    if (encode_cfg->enc_id >= TINYREC_ENCODE_NUM) {
        TINYREC_LOG_WARN("[core] record failed, rec=%p, enc=%d, reason=invalid_enc",
                         handle, encode_cfg->enc_id);
        return TINYREC_ERR_INVALID_ARG;
    }

    if (file_cfg->filename == NULL || file_cfg->filename[0] == '\0') {
        TINYREC_LOG_WARN("[core] record failed, rec=%p, reason=invalid_filename", handle);
        return TINYREC_ERR_INVALID_ARG;
    }

    osMutexAcquire(recorder->lock, osWaitForever);
    recorder->pending_file_cfg = *file_cfg;
    recorder->pending_file_cfg.filename = tinyrec_heap_alloc(strlen(file_cfg->filename) + 1);
    if (recorder->pending_file_cfg.filename == NULL) {
        osMutexRelease(recorder->lock);
        TINYREC_LOG_ERROR("[core] record failed, rec=%p, reason=alloc_filename", handle);
        return TINYREC_ERR_NO_MEMORY;
    }
    strcpy(recorder->pending_file_cfg.filename, file_cfg->filename);
    recorder->pending_encode_cfg = *encode_cfg;
    osMutexRelease(recorder->lock);

    ret = tinyrec_submit_worker_cmd(recorder, TINYREC_WORKER_CMD_RECORD);
    if (tinyrec_is_error(ret)) {
        if (recorder->pending_file_cfg.filename != NULL) {
            tinyrec_heap_free(recorder->pending_file_cfg.filename);
            recorder->pending_file_cfg.filename = NULL;
        }
        TINYREC_LOG_ERROR("[core] record failed, rec=%p, ret=%d", handle, ret);
        return ret;
    }

    TINYREC_LOG_INFO("[core] record started, rec=%p, fmt=%d, enc=%d, bitrate=%d", recorder,
                     recorder->cfg.file_cfg.fmt_id, recorder->cfg.encode_cfg.enc_id,
                     recorder->cfg.encode_cfg.bitrate);
    return TINYREC_OK;
}

int tinyrec_core_pause(TINYREC_HANDLE_T handle)
{
    int ret;
    struct TINYREC_RECORDER_T *recorder = tinyrec_get_recorder(handle);
    if (recorder == NULL) {
        TINYREC_LOG_WARN("[core] pause failed, rec=%p, reason=rec_not_found", handle);
        return TINYREC_ERR_NOT_FOUND;
    }

    ret = tinyrec_submit_worker_cmd(recorder, TINYREC_WORKER_CMD_PAUSE);
    TINYREC_LOG_INFO("[core] pause done, rec=%p, ret=%d", handle, ret);
    return ret;
}

int tinyrec_core_resume(TINYREC_HANDLE_T handle)
{
    int ret;
    struct TINYREC_RECORDER_T *recorder = tinyrec_get_recorder(handle);
    if (recorder == NULL) {
        TINYREC_LOG_WARN("[core] resume failed, rec=%p, reason=rec_not_found", handle);
        return TINYREC_ERR_NOT_FOUND;
    }

    ret = tinyrec_submit_worker_cmd(recorder, TINYREC_WORKER_CMD_RESUME);
    TINYREC_LOG_INFO("[core] resume done, rec=%p, ret=%d", handle, ret);
    return ret;
}

int tinyrec_core_stop(TINYREC_HANDLE_T handle)
{
    int ret;
    struct TINYREC_RECORDER_T *recorder = tinyrec_get_recorder(handle);
    if (recorder == NULL) {
        TINYREC_LOG_WARN("[core] stop failed, rec=%p, reason=rec_not_found", handle);
        return TINYREC_ERR_NOT_FOUND;
    }

    ret = tinyrec_submit_worker_cmd(recorder, TINYREC_WORKER_CMD_STOP);
    TINYREC_LOG_INFO("[core] stop done, rec=%p, ret=%d", handle, ret);
    return ret;
}

int tinyrec_core_quit(TINYREC_HANDLE_T handle)
{
    int ret;
    struct TINYREC_RECORDER_T *recorder = tinyrec_get_recorder(handle);
    if (recorder == NULL) {
        TINYREC_LOG_WARN("[core] quit failed, rec=%p, reason=rec_not_found", handle);
        return TINYREC_ERR_NOT_FOUND;
    }

    ret = tinyrec_submit_worker_cmd(recorder, TINYREC_WORKER_CMD_QUIT);
    TINYREC_LOG_INFO("[core] quit done, rec=%p, ret=%d", handle, ret);
    return ret;
}

int tinyrec_core_destroy(TINYREC_HANDLE_T handle)
{
    int ret;
    struct TINYREC_RECORDER_T *recorder = tinyrec_get_recorder(handle);
    if (recorder == NULL) {
        TINYREC_LOG_WARN("[core] destroy failed, rec=%p, reason=rec_not_found", handle);
        return TINYREC_ERR_NOT_FOUND;
    }

    ret = tinyrec_submit_worker_cmd(recorder, TINYREC_WORKER_CMD_DESTROY);
    if (tinyrec_is_error(ret)) {
        TINYREC_LOG_WARN("[core] destroy failed, rec=%p, ret=%d", handle, ret);
        return ret;
    }

    if (recorder->thread_id) {
        osThreadJoin(recorder->thread_id);
        recorder->thread_id = NULL;
    }

    if (recorder->worker_sync) {
        osSemaphoreDelete(recorder->worker_sync);
        recorder->worker_sync = NULL;
    }

    if (recorder->lock) {
        osMutexDelete(recorder->lock);
        recorder->lock = NULL;
    }

    osMutexAcquire(g_lock, osWaitForever);
    tinyrec_list_del(&recorder->node);
    osMutexRelease(g_lock);
    tinyrec_heap_free(recorder);

    TINYREC_LOG_INFO("[core] destroy done, rec=%p", handle);
    return TINYREC_OK;
}

int tinyrec_core_pcm_push_data(TINYREC_HANDLE_T handle, uint8_t *data, uint32_t size)
{
    struct TINYREC_RECORDER_T *recorder = tinyrec_get_recorder(handle);

    if (recorder == NULL) {
        TINYREC_LOG_WARN("[core] push failed, rec=%p, reason=rec_not_found", handle);
        return TINYREC_ERR_NOT_FOUND;
    }

    if (recorder->cfg.device_cfg.dev_id != TINYREC_DEVICE_PCM) {
        TINYREC_LOG_WARN("[core] push rejected, rec=%p, reason=dev_not_pcm", handle);
        return TINYREC_ERR_INVALID_ARG;
    }

    return tinyrec_core_push_data(recorder, data, size);
}

int tinyrec_core_push_data(struct TINYREC_RECORDER_T *recorder, uint8_t *data, uint32_t size)
{
    if (data == NULL) {
        TINYREC_LOG_WARN("[core] push failed, rec=%p, reason=invalid_arg", recorder);
        return TINYREC_ERR_INVALID_ARG;
    }

    if (size == 0) {
        return TINYREC_OK;
    }

    osMutexAcquire(recorder->lock, osWaitForever);
    if (recorder->destroying || recorder->state != TINYREC_STATE_RECORDING) {
        TINYREC_LOG_WARN("[core] push rejected, rec=%p, state=%d, reason=invalid_state",
                         recorder, recorder->state);
        osMutexRelease(recorder->lock);
        return TINYREC_ERR_INVALID_STATE;
    }
    osMutexRelease(recorder->lock);

    if (tinyrec_ringbuf_write(&recorder->pcm_rb, data, size) != TINYREC_OK) {
        TINYREC_LOG_ERROR("[core] push failed, rec=%p, size=%d, reason=rb_write_fail",
                         recorder, size);
        return TINYREC_ERR_FULL;
    }

    osThreadFlagsSet(recorder->thread_id, 0x1);
    return TINYREC_OK;
}