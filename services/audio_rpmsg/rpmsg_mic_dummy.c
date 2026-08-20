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

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rpmsg_cmd.h"
#include "xtlv.h"
#include "cmsis_os.h"
#include "xeasy_thread.h"
#include "inner_debug.h"
#include "xpipe_buffer.h"
#include "xmemory.h"

#define PIPE_BUFFER_MAX_SIZE (8 * 1024)

#define SNDRV_PCM_TRIGGER_STOP 0
#define SNDRV_PCM_TRIGGER_START 1
#define SNDRV_PCM_TRIGGER_PAUSE_PUSH 3
#define SNDRV_PCM_TRIGGER_PAUSE_RELEASE 4
#define SNDRV_PCM_TRIGGER_SUSPEND 5
#define SNDRV_PCM_TRIGGER_RESUME 6
#define SNDRV_PCM_TRIGGER_DRAIN 7
#define MIC_SUPPORT_CHANNEL_NUMS 2

int rpmsg_src_write_audio_data(uint8_t *data, int len);
typedef struct {
    int channels;
    int rates;
    int bits;
    int data_size_10ms;
    uint8_t *data;
} mic_parameter_t;

struct hw_param_s {
    uint32_t rate;
    uint8_t ch;
    uint8_t bits;
    uint8_t data[6];
} __attribute__((packed));

typedef struct {
    void *handle_mic;
    void *xpipe_buffer_recv;
    xeasy_thread_ctx_t *thread_handle;
    mic_parameter_t mic_param;
    int thread_running;
} rpmsg_mic_ctx_t;

static rpmsg_mic_ctx_t *g_ctx = NULL;

static XTLV *rpmsg_get_xtlv_by_tag(uint8_t *buf, int len, int tag)
{
    xpkg_t *pkg = (xpkg_t *)buf;
    dprt("type:%x", pkg->header.type);
    dprt("xtlv_count:%d", pkg->header.xtlv_count);
    uint8_t *ptr = (uint8_t *)pkg->body;
    int xtlv_len;
    int i;
    for (i = 0; i < pkg->header.xtlv_count; i++) {
        XTLV *tmp = (XTLV *)ptr;
        dprt("Tag:%#x", tmp->tag);
        if (tmp->tag == tag) {
            tmp->len = MATH_NTOHS(tmp->len);
            return tmp;
        }
        xtlv_len = MATH_NTOHS(tmp->len) + sizeof(XTLV);
        ptr = ptr + xtlv_len;
    }
    return NULL;
}

static void fill_pcm_data(void *pipe, uint8_t *data, int len)
{
    CHECK_RET_RETURN_NULL(!pipe, "pipe == NULL");
    int available = xpipe_buffer_available_length(pipe);
    if (len > available) {
        xpipe_buffer_write(pipe, data, available);
        eprt("drop data:%d", len - available);
    } else {
        xpipe_buffer_write(pipe, data, len);
        wprt("fill data:%d %d", len, xpipe_buffer_filled_length(pipe));
    }
}

extern int app_os_init();
static int handle_cmd_open(uint8_t *cmd, int len)
{
    // static int inited = 0;
    // if(!inited) {
    //     inited = 1;
    //     app_os_init();
    // }
    do {
        g_ctx = (rpmsg_mic_ctx_t *)xmemory_calloc(1, sizeof(rpmsg_mic_ctx_t));
        g_ctx->xpipe_buffer_recv = xpipe_buffer_open(PIPE_BUFFER_MAX_SIZE);
        CHECK_RET_BREAK(!g_ctx->xpipe_buffer_recv, "xpipe_buffer_open");
    } while (0);

    return 0;
}

static int handle_cmd_hw_param(uint8_t *cmd, int len)
{
    dprt(" ");
    if (!g_ctx) {
        return -1;
    }

    XTLV *xtlv_hw_param = rpmsg_get_xtlv_by_tag(cmd, len, BES_SND_RPMSG_XTLV_TAG_HW_PARAM);
    if (!xtlv_hw_param) {
        wprt("No BES_SND_RPMSG_XTLV_TAG_HW_PARAM");
        return -1;
    }
    struct hw_param_s hw_param = {0};
    dprt("len:%d", xtlv_hw_param->len);
    memcpy(&hw_param, xtlv_hw_param->value, xtlv_hw_param->len);
    iprt("rate:%d ch:%d bits:%d", hw_param.rate, hw_param.ch, hw_param.bits);
#if 1
    g_ctx->mic_param.bits = hw_param.bits;
    g_ctx->mic_param.channels = hw_param.ch;
    g_ctx->mic_param.rates = hw_param.rate;
#else
    g_ctx->mic_param.bits = 16;
    g_ctx->mic_param.channels = 1;
    g_ctx->mic_param.rates = 16000;
#endif

    int new_data_len = (hw_param.rate / 100) * MIC_SUPPORT_CHANNEL_NUMS * (hw_param.bits >> 3);
    if (new_data_len != g_ctx->mic_param.data_size_10ms) {
        if (g_ctx->mic_param.data) {
            xmemory_free(g_ctx->mic_param.data);
            g_ctx->mic_param.data = NULL;
        }
        g_ctx->mic_param.data = (uint8_t *)xmemory_malloc(new_data_len);
        if (g_ctx->mic_param.data) {
            g_ctx->mic_param.data_size_10ms = new_data_len;
        }
    }
    return 0;
}

static int mic_start()
{
    int ret = -1;
    if (!g_ctx) {
        return ret;
    }
    ret = 0;
    return ret;
}

static void mic_stop()
{
}

static int handle_cmd_trigger(uint8_t *cmd, int len)
{
    dprt(" ");
    if (!g_ctx) {
        return -1;
    }
    XTLV *xtlv_trigger = rpmsg_get_xtlv_by_tag(cmd, len, BES_SND_RPMSG_XTLV_TAG_TRIGGER);
    if (!xtlv_trigger) {
        wprt("No BES_SND_RPMSG_XTLV_TAG_TRIGGER");
        return -1;
    }
    int trigger_cmd = -1;
    memcpy(&trigger_cmd, xtlv_trigger->value, xtlv_trigger->len);
    wprt("trigger_cmd %#x", trigger_cmd);
    switch (trigger_cmd) {
    case SNDRV_PCM_TRIGGER_START: {
        mic_start();
    } break;
    case SNDRV_PCM_TRIGGER_STOP: {
        mic_stop();
    } break;
    case SNDRV_PCM_TRIGGER_PAUSE_PUSH:
    case SNDRV_PCM_TRIGGER_PAUSE_RELEASE:
    case SNDRV_PCM_TRIGGER_SUSPEND:
    case SNDRV_PCM_TRIGGER_RESUME:
    case SNDRV_PCM_TRIGGER_DRAIN: {
        dprt("Trigger Cmd[%#x] Not Support.", trigger_cmd);
    } break;
    default: {
        eprt("Error Trigger Cmd[%#x].", trigger_cmd);
    } break;
    }
    return 0;
}

static void handle_cmd_close(uint8_t *cmd, int len)
{
    dprt(" ");
    if (!g_ctx) {
        return;
    }
    g_ctx->thread_running = 0;
    if (g_ctx->thread_handle) {
        xeasy_thread_close(g_ctx->thread_handle);
        g_ctx->thread_handle = NULL;
    }
    if (g_ctx->mic_param.data) {
        xmemory_free(g_ctx->mic_param.data);
        g_ctx->mic_param.data = NULL;
    }
    mic_stop();
    if (g_ctx->xpipe_buffer_recv) {
        xpipe_buffer_close(g_ctx->xpipe_buffer_recv);
        g_ctx->xpipe_buffer_recv = NULL;
    }
    memset(g_ctx, 0, sizeof(rpmsg_mic_ctx_t));
    xmemory_free(g_ctx);
    g_ctx = NULL;
}

void rpmsg_mic_ctl(uint8_t *cmd, int len)
{
    CHECK_RET_RETURN_NULL(!cmd, "cmd == NULL\n");
    xpkg_t *pkg = (xpkg_t *)cmd;
    // dprt("type:%d", pkg->header.type);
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
}

int rpmsg_mic_read(uint8_t *buf, int len)
{
    if (!g_ctx || (g_ctx->xpipe_buffer_recv == NULL)) {
        osDelay(10);
        // eprt("");
        return 0;
    }
    int filled_size = xpipe_buffer_filled_length(g_ctx->xpipe_buffer_recv);
    if (filled_size == 0) {
        // osDelay(10);
        // eprt("");
        return 0;
    }
    int read_min_size = filled_size < len ? filled_size : len;
    int ret = xpipe_buffer_read(g_ctx->xpipe_buffer_recv, buf, read_min_size);
    if (ret < 0) {
        // eprt("");
        return 0;
    }
    return read_min_size;
}

int rpmsg_mic_write(uint8_t *buf, int len)
{
    if (!g_ctx || !g_ctx->xpipe_buffer_recv) {
        return 0;
    }
    fill_pcm_data(g_ctx->xpipe_buffer_recv, (uint8_t *)buf, len);
    return 0;
}
