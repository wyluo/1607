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

#include "hal_sysfreq.h"
#include "cmsis_os.h"
#include "xeasy_thread.h"
#include "xtlv.h"
#include "rpmsg_src.h"
#include "speaker_af.h"
#include "rpmsg_cmd.h"
#include "rpmsg_sink.h"
#include "rpmsg_mic.h"
#include "inner_debug.h"
#include "xmemory.h"
#include "rpmsg_audio.h"

typedef struct {
    xeasy_thread_ctx_t *thread_handle;
    xeasy_thread_ctx_t *rec_thread_handle;
    void *handle_rpmsg_src;
    void *handle_capture;
} rpmsg_audio_ctx_t;

static void handle_rx_data(rpmsg_audio_ctx_t *ctx)
{
    int used = 0;
    //here data size must be 4k, if not 192k2ch16bits will be noise
    uint8_t data[4096] = {0};
    int ret = rpmsg_src_read_data(ctx->handle_rpmsg_src, data, sizeof(data), &used);
    CHECK_RET_RETURN_NULL(ret < 0, "rpmsg_src_read_data");
#ifdef LOOP_PLAY_RECORD_SUPPORT
    if (used != 0) {
        rpmsg_mic_write(data, used);
    }
#endif
    if (used == 0) {
        return;
    }
    rpmsg_sink_write(data, used);
}

static void handle_tx_data(rpmsg_audio_ctx_t *ctx)
{
    uint8_t data[480] = {0};
    int ret = rpmsg_mic_read(data, sizeof(data));
    dprt("Tx %d", ret);
    if (ret <= 0) {
        osDelay(5);
        return;
    }
    rpmsg_src_write_data(ctx->handle_rpmsg_src, data, ret);
}

static void handle_cmd(rpmsg_audio_ctx_t *ctx)
{
    uint8_t *cmd = NULL;
    uint32_t len = 0;
    int ret = rpmsg_src_read_cmd(ctx->handle_rpmsg_src, &cmd, &len);
    if (ret < 0) {
        return;
    }
    if (len == 0) {
        return;
    }
    if (cmd == NULL) {
        return;
    }
#ifdef RPMSG_AUDIO_DEBUG
    pkg_dump((xpkg_t *)cmd, len);
#endif
    int dir = rpmsg_cmd_get_dir(cmd, len);
    dprt("dir:%x", dir);
    if (dir == 0) {
        rpmsg_sink_ctl(cmd, len);
    }
    if (dir == 1) {
        rpmsg_mic_ctl(cmd, len);
    }
    xmemory_free(cmd);
}

static void rpmsg_audio_thread(void *thread_handle, void *user_data)
{
    CHECK_RET_RETURN_NULL(!thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!user_data, "user_data == NULL\n");
    rpmsg_audio_ctx_t *ctx = (rpmsg_audio_ctx_t *)user_data;

    while (xeasy_thread_is_running((xeasy_thread_ctx_t *)thread_handle)) {
        if (ctx->handle_rpmsg_src == NULL) {
            osDelay(5);
            continue;
        }
        handle_cmd(ctx);
        handle_rx_data(ctx);
        osDelay(1);
    }
}

static void rpmsg_audio_rec_thread(void *thread_handle, void *user_data)
{
    CHECK_RET_RETURN_NULL(!thread_handle, "thread_handle == NULL\n");
    CHECK_RET_RETURN_NULL(!user_data, "user_data == NULL\n");
    rpmsg_audio_ctx_t *ctx = (rpmsg_audio_ctx_t *)user_data;

    while (xeasy_thread_is_running((xeasy_thread_ctx_t *)thread_handle)) {
        if (ctx->handle_rpmsg_src == NULL) {
            osDelay(5);
            continue;
        }
        handle_tx_data(ctx);
        osDelay(1);
    }
}

void rpmsg_audio_close(void *handle)
{
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    rpmsg_audio_ctx_t *ctx = (rpmsg_audio_ctx_t *)handle;
    rpmsg_audio_stop(ctx);
    if (ctx->handle_rpmsg_src) {
        rpmsg_src_close(ctx->handle_rpmsg_src);
        ctx->handle_rpmsg_src = NULL;
    }
    if (ctx->thread_handle) {
        xeasy_thread_close(ctx->thread_handle);
        ctx->thread_handle = NULL;
    }
    if (ctx->rec_thread_handle) {
        xeasy_thread_close(ctx->rec_thread_handle);
        ctx->rec_thread_handle = NULL;
    }
    xmemory_free(ctx);
}

void *rpmsg_audio_open(void *rdev, void *platform_data)
{
    CHECK_RET_RETURN(!rdev, NULL, "!rdev");
    rpmsg_audio_ctx_t *ctx = NULL;
    do {
        ctx = (rpmsg_audio_ctx_t *)xmemory_malloc(sizeof(rpmsg_audio_ctx_t));
        CHECK_RET_BREAK(!ctx, "xmemory_malloc");
        memset(ctx, 0, sizeof(rpmsg_audio_ctx_t));

        ctx->handle_rpmsg_src = rpmsg_src_open(rdev, platform_data);
        CHECK_RET_BREAK(!ctx->handle_rpmsg_src, "rpmsg_src_open");

        xeasy_thread_attr_t attr = xeasy_thread_get_attr("rpmsg_audio_thread", 8 * 1024, rpmsg_audio_thread, ctx);
        attr.priority = osPriorityHigh;
        ctx->thread_handle = xeasy_thread_open(&attr);
        CHECK_RET_BREAK(!ctx->thread_handle, "xeasy_thread_open");

        xeasy_thread_attr_t rec_attr = xeasy_thread_get_attr("rpmsg_audio_rec_thread", 4 * 1024, rpmsg_audio_rec_thread, ctx);
        // rec_attr.priority = osPriorityHigh;
        ctx->rec_thread_handle = xeasy_thread_open(&rec_attr);
        CHECK_RET_BREAK(!ctx->rec_thread_handle, "xeasy_thread_open");
        return ctx;
    } while (0);
    rpmsg_audio_close(ctx);
    return NULL;
}

int rpmsg_audio_start(void *handle)
{

    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    rpmsg_audio_ctx_t *ctx = (rpmsg_audio_ctx_t *)handle;
    CHECK_RET_RETURN(!ctx->thread_handle, -1, "thread_handle == NULL\n");
    if (ctx->handle_rpmsg_src) {
        rpmsg_src_start(ctx->handle_rpmsg_src);
    }
    xeasy_thread_start(ctx->thread_handle);
    xeasy_thread_start(ctx->rec_thread_handle);
    TRACE(0, "## rpmsg audio inited.");
    return 0;
}

void rpmsg_audio_stop(void *handle)
{
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    rpmsg_audio_ctx_t *ctx = (rpmsg_audio_ctx_t *)handle;
    CHECK_RET_RETURN_NULL(!ctx->thread_handle, "thread_handle == NULL\n");
    xeasy_thread_stop(ctx->thread_handle);
    xeasy_thread_stop(ctx->rec_thread_handle);
    if (ctx->handle_rpmsg_src) {
        rpmsg_src_stop(ctx->handle_rpmsg_src);
    }
    TRACE(0, "## rpmsg audio uninit.");
}
#if 0
extern uint32_t af_open(void);
static void rpmsg_audio_test_env() {
    dprt("[before] sys freq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_0, HAL_CMU_FREQ_390M);
    dprt("[after] sys freq calc : %d\n", hal_sys_timer_calc_cpu_freq(5, 0));
    af_open();
    dprt("call af_open end");
}

int rpmsg_audio_test(int argc, char* argv[]) {
    dprt("rpmsg_audio_test\n");
    rpmsg_audio_test_env();

    struct rpmsg_device *rpdev = (struct rpmsg_device *)argv[1];
    void* platform_data = (void*)argv[2];

    void* handle = rpmsg_audio_open(rpdev, platform_data);
    CHECK_RET_RETURN(!handle, -1, "rpmsg_audio_open");
    rpmsg_audio_start(handle);

    // while(1) { osDelay(1000); }

    // rpmsg_audio_close(handle);
    // handle = NULL;
    return 0;
}
#endif
