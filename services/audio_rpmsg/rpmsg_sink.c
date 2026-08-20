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
#include <string.h>
#include <unistd.h>
#include "cmsis_os.h"
#include "xeasy_thread.h"
#include "inner_debug.h"
#include "rpmsg_cmd.h"
#include "speaker_af.h"
#include "xtlv.h"
#include "xmemory.h"
#include "rpmsg_sink.h"

typedef struct {
    void *handle_sink;
    hw_param_t hw_param;
    int state;
} rpmsg_sink_ctx_t;

static rpmsg_sink_ctx_t *g_ctx = NULL;
static int rpmsg_sink_volume = 50;  //0~100
static int _rpmsg_sink_set_vol(void *handle);

static void _rpmsg_sink_stop(void *handle)
{
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    rpmsg_sink_ctx_t *ctx = (rpmsg_sink_ctx_t *)handle;
    ctx->state = 0;
    if (ctx->handle_sink) {
        speaker_af_stop(ctx->handle_sink);
        speaker_af_close(ctx->handle_sink);
        ctx->handle_sink = NULL;
    }
}

static int _rpmsg_sink_start(void *handle)
{
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    rpmsg_sink_ctx_t *ctx = (rpmsg_sink_ctx_t *)handle;
    CHECK_RET_RETURN(ctx->hw_param.rate == 0, -1, "rate invalid");
    CHECK_RET_RETURN(ctx->hw_param.ch == 0, -1, "ch invalid");
    CHECK_RET_RETURN(ctx->hw_param.bits == 0, -1, "bits invalid");
    do {
        int ret = -1;
        uint32_t rate = ctx->hw_param.rate;
        uint8_t ch = ctx->hw_param.ch;
        uint8_t bits = ctx->hw_param.bits;
        dprt("rate:%u ch:%d bits:%d", rate, ch, bits);
        ctx->handle_sink = speaker_af_open(rate, ch, bits);
        CHECK_RET_BREAK(!ctx->handle_sink, "sink_open error");
        ret = speaker_af_start(ctx->handle_sink);
        CHECK_RET_BREAK(ret != 0, "sink_start error");
        _rpmsg_sink_set_vol(handle);
        ctx->state = 1;
        return 0;
    } while (0);
    return -1;
}

static void _rpmsg_sink_close(void *handle)
{
    CHECK_RET_RETURN_NULL(!handle, "handle == NULL\n");
    rpmsg_sink_ctx_t *ctx = (rpmsg_sink_ctx_t *)handle;
    _rpmsg_sink_stop(ctx);
    xmemory_free(ctx);
}

static void *_rpmsg_sink_open()
{
    rpmsg_sink_ctx_t *ctx = NULL;
    do {
        ctx = (rpmsg_sink_ctx_t *)xmemory_malloc(sizeof(rpmsg_sink_ctx_t));
        CHECK_RET_BREAK(!ctx, "xmemory_malloc");
        memset(ctx, 0, sizeof(rpmsg_sink_ctx_t));
        return ctx;
    } while (0);

    _rpmsg_sink_close(ctx);
    return NULL;
}

static int _rpmsg_sink_set_hw_param(void *handle, uint32_t rate, uint8_t ch, uint8_t bits)
{
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    rpmsg_sink_ctx_t *ctx = (rpmsg_sink_ctx_t *)handle;
    log_i("## sink rate:%d ch:%d bits:%d", rate, ch, bits);
    ctx->hw_param.rate = rate;
    ctx->hw_param.ch = ch;
    ctx->hw_param.bits = bits;
    return 0;
}

static int _rpmsg_sink_write(void *handle, uint8_t *buf, int len)
{
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    rpmsg_sink_ctx_t *ctx = (rpmsg_sink_ctx_t *)handle;
    CHECK_RET_RETURN(!ctx->handle_sink, -1, "ctx->handle_sink == NULL\n");
    CHECK_RET_RETURN(!buf, -1, "buf == NULL\n");
    CHECK_RET_RETURN(len <= 0, -1, "len invalid\n");
    int ret = speaker_af_write(ctx->handle_sink, buf, len);
    return ret;
}

static int _rpmsg_sink_set_vol(void *handle)
{
    CHECK_RET_RETURN(!handle, -1, "handle == NULL\n");
    rpmsg_sink_ctx_t *ctx = (rpmsg_sink_ctx_t *)handle;
    CHECK_RET_RETURN(!ctx->handle_sink, -1, "ctx->handle_sink == NULL\n");

    int vol = rpmsg_sink_volume * 16 / 100;
    speaker_af_volume_set((uint8_t)vol);

    return 0;
}

static int handle_cmd_open(uint8_t *cmd, int len)
{
    g_ctx = _rpmsg_sink_open();
    return 0;
}

static int handle_cmd_hw_param(uint8_t *cmd, int len)
{
    if (!g_ctx) {
        return -1;
    }
    do {
        int ret = -1;
        hw_param_t *hw_param = (hw_param_t *)rpmsg_cmd_get_hw_param(cmd, len);
        CHECK_RET_BREAK(!hw_param, "rpmsg_cmd_get_hw_param error");
        ret = _rpmsg_sink_set_hw_param(g_ctx, hw_param->rate, hw_param->ch, hw_param->bits);
        CHECK_RET_BREAK(ret != 0, "_rpmsg_sink_set_hw_param error");
        return 0;
    } while (0);
    return -1;
}

static int handle_cmd_trigger(uint8_t *cmd, int len)
{
    if (!g_ctx) {
        return -1;
    }
    int trigger = rpmsg_cmd_get_trigger(cmd, len);
    CHECK_RET_RETURN(trigger < 0, -1, "rpmsg_cmd_get_trigger error");
    log_i("## sink trigger:%d", trigger);
    switch (trigger) {
    case TRIGGE_STOP:
        _rpmsg_sink_stop(g_ctx);
        break;
    case TRIGGE_START:
        _rpmsg_sink_start(g_ctx);
        break;
    case TRIGGE_PAUSE_PUSH:
        break;
    case TRIGGE_PAUSE_RELEASE:
        break;
    case TRIGGE_SUSPEND:
        break;
    case TRIGGE_RESUME:
        break;
    case TRIGGE_DRAIN:
        break;
    default:
        dprt("trigger unknown type(%d)", trigger);
        break;
    }
    return 0;
}

static void handle_cmd_close(uint8_t *cmd, int len)
{
    if (!g_ctx) {
        return;
    }
    _rpmsg_sink_close(g_ctx);
    g_ctx = NULL;
}

static int handle_cmd_set_vol(uint8_t *cmd, int len)
{
    CHECK_RET_RETURN(!cmd, -1, "cmd == NULL\n");
    CHECK_RET_RETURN(len <= 0, -1, "len invalid\n");
    int vol = rpmsg_cmd_get_vol_param(cmd, len);
    if (vol >= 0)
        rpmsg_sink_volume = vol;
    TRACE(0,"The volume is set to %d", rpmsg_sink_volume);
    if (!g_ctx) {
        return -1;
    }

    _rpmsg_sink_set_vol(g_ctx);
    return 0;
}

void rpmsg_sink_ctl(uint8_t *cmd, int len)
{
    CHECK_RET_RETURN_NULL(!cmd, "cmd == NULL\n");
    xpkg_t *pkg = (xpkg_t *)cmd;
    log_i("## sink cmd:%d", pkg->header.type);
    if (pkg->header.type == BES_SND_RPMSG_CMD_OPEN) {
        handle_cmd_open(cmd, len);
    }
    if (pkg->header.type == BES_SND_RPMSG_CMD_HW_PARAM) {
        handle_cmd_hw_param(cmd, len);
    }
    if (pkg->header.type == BES_SND_RPMSG_CMD_TRIGGER) {
        handle_cmd_trigger(cmd, len);
    }
    if (pkg->header.type == BES_SND_RPMSG_CMD_CLOSE) {
        handle_cmd_close(cmd, len);
    }
    if (pkg->header.type == BES_SND_RPMSG_CMD_SET_VOL) {
        handle_cmd_set_vol(cmd, len);
    }
}

int rpmsg_sink_write(uint8_t *buf, int len)
{
    if (!g_ctx) {
        return -1;
    }
    dprt("%d", len);
    int ret = _rpmsg_sink_write(g_ctx, buf, len);
    return ret;
}

int rpmsg_sink_state()
{
    if (!g_ctx) {
        return 0;
    }
    return g_ctx->state;
}
