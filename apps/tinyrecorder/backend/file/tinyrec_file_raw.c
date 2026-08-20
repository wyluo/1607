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
#include "tinyrec_mm.h"
#include "tinyrec_log.h"
#include "tinyrec_file.h"
#include "tinyrec_errno.h"
#include <stdio.h>
#include <string.h>
#if defined(AOS_FS_ENABLE)
#include "fs/fs.h"
#endif

/******************************************************************************
 * Type Definitions
 *****************************************************************************/
struct TINYREC_FILE_RAW_CTX_T {
    char *name;
    FILE *fd;
};

/******************************************************************************
 * Private Functions
 *****************************************************************************/
static int file_raw_open(struct TINYREC_RECORDER_T *recorder)
{
    struct TINYREC_FILE_RAW_CTX_T *ctx = tinyrec_heap_alloc(sizeof(struct TINYREC_FILE_RAW_CTX_T));
    if (ctx == NULL) {
        TINYREC_LOG_ERROR("[file_raw] open failed, rec=%p, reason=alloc_ctx_failed", recorder);
        return TINYREC_ERR_NO_MEMORY;
    }

    int len = strlen(recorder->cfg.file_cfg.filename);
    ctx->name = tinyrec_heap_alloc(len + 1);
    if (ctx->name == NULL) {
        TINYREC_LOG_ERROR("[file_raw] open failed, rec=%p, reason=alloc_name_failed", recorder);
        tinyrec_heap_free(ctx);
        return TINYREC_ERR_NO_MEMORY;
    }
    memcpy(ctx->name, recorder->cfg.file_cfg.filename, len + 1);

    ctx->fd = fopen(ctx->name, "wb");
    if (ctx->fd == NULL) {
        TINYREC_LOG_ERROR("[file_raw] open failed, rec=%p, name=%s", recorder, ctx->name);
        tinyrec_heap_free(ctx->name);
        tinyrec_heap_free(ctx);
        return TINYREC_ERR_IO;
    }

    struct TINYREC_RAW_FILE_HEADER_T header;
    memset(&header, 0, sizeof(struct TINYREC_RAW_FILE_HEADER_T));
    header.samprate   = recorder->cfg.device_cfg.samprate;
    header.bit_depth  = recorder->cfg.device_cfg.bit_depth;
    header.channels   = recorder->cfg.device_cfg.channels;
    header.frame_ms   = recorder->cfg.device_cfg.frame_ms;
    header.frame_size = recorder->frame_size;

    if (fwrite(&header, 1, sizeof(struct TINYREC_RAW_FILE_HEADER_T), ctx->fd) != \
        sizeof(struct TINYREC_RAW_FILE_HEADER_T)) {
        TINYREC_LOG_ERROR("[file_raw] open failed, rec=%p, reason=write_header_failed", recorder);
        fclose(ctx->fd);
        tinyrec_heap_free(ctx->name);
        tinyrec_heap_free(ctx);
        return TINYREC_ERR_IO;
    }

    recorder->file_ctx = ctx;
    TINYREC_LOG_INFO("[file_raw] open done, rec=%p, name=%s", recorder, ctx->name);
    return TINYREC_OK;
}

static int file_raw_write(struct TINYREC_RECORDER_T *recorder, uint8_t *data, uint32_t size)
{
    struct TINYREC_FILE_RAW_CTX_T *ctx = recorder->file_ctx;
    if (ctx == NULL) {
        TINYREC_LOG_WARN("[file_raw] write failed, rec=%p, reason=null_ctx", recorder);
        return TINYREC_ERR_INTERNAL;
    }

    FILE *fd = ctx->fd;
    if (fd == NULL) {
        TINYREC_LOG_WARN("[file_raw] write failed, rec=%p, reason=null_fd", recorder);
        return TINYREC_ERR_INTERNAL;
    }

    size_t written_len = fwrite(data, 1, size, fd);
    if (written_len != size) {
        TINYREC_LOG_ERROR("[file_raw] write failed, rec=%p, ret=%u", recorder, written_len);
        return TINYREC_ERR_IO;
    }

    TINYREC_LOG_DBG("[file_raw] write done, rec=%p, size=%u", recorder, written_len);
    return TINYREC_OK;
}

static int file_raw_close(struct TINYREC_RECORDER_T *recorder)
{
    struct TINYREC_FILE_RAW_CTX_T *ctx = recorder->file_ctx;
    if (ctx == NULL) {
        TINYREC_LOG_WARN("[file_raw] close failed, rec=%p, reason=null_ctx", recorder);
        return TINYREC_ERR_INTERNAL;
    }

    FILE *fd = ctx->fd;
    if (fd == NULL) {
        TINYREC_LOG_WARN("[file_raw] close failed, rec=%p, reason=null_fd", recorder);
        return TINYREC_ERR_INTERNAL;
    }

    fclose(fd);
    ctx->fd = NULL;

    TINYREC_LOG_INFO("[file_raw] close done, rec=%p, name=%s", recorder, ctx->name);
    tinyrec_heap_free(ctx->name);
    tinyrec_heap_free(ctx);

    recorder->file_ctx = NULL;
    return TINYREC_OK;
}

static int file_raw_discard(struct TINYREC_RECORDER_T *recorder)
{
    struct TINYREC_FILE_RAW_CTX_T *ctx = recorder->file_ctx;
    if (ctx == NULL) {
        TINYREC_LOG_WARN("[file_raw] discard failed, rec=%p, reason=null_ctx", recorder);
        return TINYREC_ERR_INTERNAL;
    }

    FILE *fd = ctx->fd;
    char *name = ctx->name;

    if (name == NULL) {
        TINYREC_LOG_WARN("[file_raw] discard failed, rec=%p, reason=null_name", recorder);
        return TINYREC_ERR_INTERNAL;
    }

    if (fd) {
        fclose(fd);
        ctx->fd = NULL;
    }
    remove(name);

    TINYREC_LOG_INFO("[file_raw] discard done, rec=%p, name=%s", recorder, name);
    tinyrec_heap_free(name);
    tinyrec_heap_free(ctx);

    recorder->file_ctx = NULL;
    return TINYREC_OK;
}

/******************************************************************************
 * Extern File Ops
 *****************************************************************************/
const struct TINYREC_FILE_OPS_T tinyrec_file_raw_ops = {
    .open    = file_raw_open,
    .write   = file_raw_write,
    .close   = file_raw_close,
    .discard = file_raw_discard,
};