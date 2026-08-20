/*
* Copyright 2015-2024 BES.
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
* Date: 2024-01-19
*/


#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <openamp/open_amp.h>

#include "hal_sysfreq.h"
#include "cmsis_os.h"
#include "xeasy_thread.h"
#include "inner_debug.h"
#include "xpipe_buffer.h"
#include "xqueue_list.h"
#include "xmemory.h"
#include "rpmsg_src.h"

#define PIPE_BUFFER_MAX_SIZE            (32 * 1024)
#define RPMSG_CHANNEL_DATA              "rpmsg_channel_snd_data"
#define RPMSG_CHANNEL_CMD               "rpmsg_channel_snd_cmd"

typedef struct {
    void *platform_data;
    struct rpmsg_device *rdev;

    struct rpmsg_endpoint rpmsg_endpoint_data;
    struct rpmsg_endpoint rpmsg_endpoint_cmd;

    xeasy_thread_ctx_t *thread_handle;
    void *xpipe_buffer_recv;

    void *queue_list_cmd;

} rpmsg_src_ctx_t;

static rpmsg_src_ctx_t *g_rpmsg_src_ctx = NULL;

static void monitor_speed(int time_ms, int len)
{
    static int sum_len = 0;
    static uint32_t last_time = 0;
    sum_len += len;
    uint32_t now = GET_CURRENT_MS();
    if (last_time == 0) {
        last_time = now;
    }
    if (now < last_time) {
        return;
    }
    if (now >= last_time && now - last_time < time_ms) {
        return;
    }
    last_time = now;

    TRACE(0, "%d ms|write %d", time_ms, sum_len);
    sum_len = 0;
}

static int rpmsg_endpoint_data_recv(struct rpmsg_endpoint *ept, void *data, size_t len, uint32_t src, void *priv)
{
    monitor_speed(1000, len);
    CHECK_RET_RETURN(!g_rpmsg_src_ctx, -1, "g_rpmsg_src_ctx == NULL");
    // iprt("Data rx %d", len);
    int available, i = 0; 
    do {
        available = xpipe_buffer_available_length(g_rpmsg_src_ctx->xpipe_buffer_recv);
        if (available >= len) {
            break;
        }
        if ( ++i >= 10)
            return 0;
        osDelay(2);
    } while(1);
    xpipe_buffer_write(g_rpmsg_src_ctx->xpipe_buffer_recv, data, len);

    return 0;
}

static int rpmsg_endpoint_data_cmd(struct rpmsg_endpoint *ept, void *data, size_t len, uint32_t src, void *priv)
{
    CHECK_RET_RETURN(!g_rpmsg_src_ctx, -1, "g_rpmsg_src_ctx == NULL");
    char *cmd = (char *)data;
    // HEX_CHAR_DUMP("CMD:", data, len);
    xbuff_queue_push(g_rpmsg_src_ctx->queue_list_cmd, cmd, len);
    return 0;
}

static void rpmsg_endpoint_unbind(struct rpmsg_endpoint *ept)
{
    (void)ept;
    dprt("unexpected Remote endpoint destroy\r\n");
    // shutdown_req = 1;
}

void rpmsg_src_close(void *handle)
{
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    rpmsg_src_ctx_t *ctx = (rpmsg_src_ctx_t *)handle;

    rpmsg_src_stop(ctx);
    if (ctx->xpipe_buffer_recv) {
        xpipe_buffer_close(ctx->xpipe_buffer_recv);
        ctx->xpipe_buffer_recv = NULL;
    }

    if (ctx->queue_list_cmd) {
        xbuff_queue_close(ctx->queue_list_cmd);
        ctx->queue_list_cmd = NULL;
    }

    if (ctx->thread_handle) {
        xeasy_thread_close(ctx->thread_handle);
        ctx->thread_handle = NULL;
    }
    rpmsg_destroy_ept(&ctx->rpmsg_endpoint_data);
    rpmsg_destroy_ept(&ctx->rpmsg_endpoint_cmd);
    xmemory_free(ctx);
    g_rpmsg_src_ctx = NULL;
}

void *rpmsg_src_open(void *rdev, void *platform_data)
{
    CHECK_RET_RETURN(!rdev, NULL, "!rdev");
    rpmsg_src_ctx_t *ctx = NULL;
    int ret;
    do {
        ctx = (rpmsg_src_ctx_t *)xmemory_malloc(sizeof(rpmsg_src_ctx_t));
        CHECK_RET_BREAK(!ctx, "xmemory_malloc");
        memset(ctx, 0, sizeof(rpmsg_src_ctx_t));

        ctx->platform_data = platform_data;
        ctx->rdev = (struct rpmsg_device *)rdev;

        ret = rpmsg_create_ept(&ctx->rpmsg_endpoint_data, ctx->rdev, RPMSG_CHANNEL_DATA, RPMSG_ADDR_ANY, RPMSG_ADDR_ANY, rpmsg_endpoint_data_recv, rpmsg_endpoint_unbind);
        CHECK_RET_BREAK(ret < 0, "rpmsg_create_ept data");

        ret = rpmsg_create_ept(&ctx->rpmsg_endpoint_cmd, ctx->rdev, RPMSG_CHANNEL_CMD, RPMSG_ADDR_ANY, RPMSG_ADDR_ANY, rpmsg_endpoint_data_cmd, rpmsg_endpoint_unbind);
        CHECK_RET_BREAK(ret < 0, "rpmsg_create_ept cmd");

        ctx->xpipe_buffer_recv = xpipe_buffer_open(PIPE_BUFFER_MAX_SIZE);
        CHECK_RET_BREAK(!ctx->xpipe_buffer_recv, "xpipe_buffer_open");

        ctx->queue_list_cmd = xbuff_queue_open("queue_list_rpmsg_cmd");
        CHECK_RET_BREAK(!ctx->queue_list_cmd, "xbuff_queue_open");

        g_rpmsg_src_ctx = ctx;
        return ctx;
    } while (0);

    rpmsg_src_close(ctx);
    return NULL;
}

int rpmsg_src_start(void *handle)
{
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    return 0;
}

void rpmsg_src_stop(void *handle)
{
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    iprt("rpmsg_src_stop\n");
}

int rpmsg_src_write_data(void *handle, uint8_t *data, int len)
{
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    CHECK_RET_RETURN(!data, -1, "data == NULL\n");
    rpmsg_src_ctx_t *ctx = (rpmsg_src_ctx_t *)handle;
    return rpmsg_send(&ctx->rpmsg_endpoint_data, data, len);
}

int rpmsg_src_write_audio_data(uint8_t *data, int len)
{
    CHECK_RET_RETURN(!data, -1, "data == NULL\n");
    if (!g_rpmsg_src_ctx) {
        return -1;
    }
    return rpmsg_send(&g_rpmsg_src_ctx->rpmsg_endpoint_data, data, len);
}

int rpmsg_src_read_data(void *handle, uint8_t *data, int len, int *used)
{
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    CHECK_RET_RETURN(!data, -1, "data == NULL\n");
    if (used) {
        *used = 0;
    }
    rpmsg_src_ctx_t *ctx = (rpmsg_src_ctx_t *)handle;
    CHECK_RET_RETURN(!ctx->xpipe_buffer_recv, -1, "ctx->xpipe_buffer_recv == NULL\n");

    int want_read = len;
    int filled = xpipe_buffer_filled_length(ctx->xpipe_buffer_recv);
    if (filled < len) {
        want_read = filled;
    }
    xpipe_buffer_read(ctx->xpipe_buffer_recv, data, want_read);
    if (used) {
        *used = want_read;
    }
    return 0;
}

int rpmsg_src_read_cmd(void *handle, uint8_t **cmd, uint32_t *len)
{
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    rpmsg_src_ctx_t *ctx = (rpmsg_src_ctx_t *)handle;
    int ret = -1;
    ret = xbuff_queue_front_and_dequeue(ctx->queue_list_cmd, cmd, len);
    return ret;
}
