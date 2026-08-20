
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

#include "hal_timer.h"
#include "cmsis_os.h"
#include "rpmsg_cmd.h"
#include "xeasy_thread.h"
#include "xpipe_buffer.h"
#include "xtlv.h"
#include "inner_debug.h"
#include "mic_af.h"
#include "xthread.h"
#include "xmemory.h"

#define PIPE_BUFFER_MAX_SIZE            (16 * 1024)
#define MIC_PTHREAD_STACK_SIZE          (4096)
#define SNDRV_PCM_TRIGGER_STOP          0
#define SNDRV_PCM_TRIGGER_START         1
#define SNDRV_PCM_TRIGGER_PAUSE_PUSH    3
#define SNDRV_PCM_TRIGGER_PAUSE_RELEASE 4
#define SNDRV_PCM_TRIGGER_SUSPEND       5
#define SNDRV_PCM_TRIGGER_RESUME        6
#define SNDRV_PCM_TRIGGER_DRAIN         7

typedef struct {
    int channels;
    int rates;
    int bits;
} mic_parameter_t;

typedef struct {
    void *fifo_buf_ctx;
    mic_parameter_t mic_param;
} rpmsg_mic_ctx_t;

static rpmsg_mic_ctx_t *g_mic_ctx = NULL;

static XTLV *rpmsg_get_xtlv_by_tag(uint8_t *buf, int len, int tag)
{
    xpkg_t *pkg = (xpkg_t *)buf;
    log_i("type:%x", pkg->header.type);
    log_i("xtlv_count:%d", pkg->header.xtlv_count);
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

static int write_data(unsigned char *buf, unsigned int len)
{
    if (!g_mic_ctx || !g_mic_ctx->fifo_buf_ctx) {
        return -1;
    }
    int fill_len = len;
    int remain_len = xpipe_buffer_available_length(g_mic_ctx->fifo_buf_ctx);
    if (len > remain_len) {
        log_i("drop data :%d", len - remain_len);
        fill_len = remain_len;
    }
    int ret = xpipe_buffer_write(g_mic_ctx->fifo_buf_ctx, buf, fill_len);
    if (ret != 0) {
        return -1;
    }
    return fill_len;
}

static int read_data(uint8_t *buf, int len, int timeout_ms)
{
    uint32_t start = TICKS_TO_MS(hal_sys_timer_get());
    int fill_len = 0;
    int ret = -1;
    do {
        if (!g_mic_ctx || !g_mic_ctx->fifo_buf_ctx) {
            break;
        }
        fill_len = xpipe_buffer_filled_length(g_mic_ctx->fifo_buf_ctx);
        if (fill_len < len) {
            osDelay(5);
        } else {
            ret = xpipe_buffer_read(g_mic_ctx->fifo_buf_ctx, buf, len);
            if (ret != 0) {
                break;
            }
            return len;
        }
        if (TICKS_TO_MS(hal_sys_timer_get()) - start > timeout_ms) {
            break;
        }
    } while (1);
    return ret;
}

static void input_data(unsigned char *buf, unsigned int len, void *user_data)
{
    (void)user_data;
    write_data(buf, len);
}

static void mic_stop(void)
{
    mic_af_stop();
    mic_af_close();
    mic_af_unregister_output_callback(input_data, NULL);
}

static int mic_start(void)
{
    int ret = -1;
    do {
        mic_af_reset();
        mic_af_register_output_callback(input_data, NULL);
        ret = mic_af_open(g_mic_ctx->mic_param.rates, g_mic_ctx->mic_param.channels, g_mic_ctx->mic_param.bits);
        CHECK_RET_BREAK(ret < 0, "mic_af_open failed");
        ret = mic_af_start();
        CHECK_RET_BREAK(ret < 0, "mic_af_start failed");
        return 0;
    } while (0);
    mic_stop();
    return ret;
}

static void handle_cmd_close(uint8_t *cmd, int len)
{
    if (g_mic_ctx->fifo_buf_ctx) {
        xpipe_buffer_close(g_mic_ctx->fifo_buf_ctx);
        g_mic_ctx->fifo_buf_ctx = NULL;
    }
    memset(g_mic_ctx, 0, sizeof(rpmsg_mic_ctx_t));
    xmemory_free(g_mic_ctx);
    g_mic_ctx = NULL;
}

static int handle_cmd_open(uint8_t *cmd, int len)
{
    CHECK_RET_RETURN(g_mic_ctx, -1, "reopen");
    do {
        g_mic_ctx = (rpmsg_mic_ctx_t *)xmemory_calloc(1, sizeof(rpmsg_mic_ctx_t));
        CHECK_RET_BREAK(!g_mic_ctx, "xmemory_malloc");
        g_mic_ctx->fifo_buf_ctx = xpipe_buffer_open(PIPE_BUFFER_MAX_SIZE);
        CHECK_RET_BREAK(!g_mic_ctx->fifo_buf_ctx, "fifo xmemory_malloc");
        return 0;
    } while (0);
    if (g_mic_ctx) {
        if (g_mic_ctx->fifo_buf_ctx) {
            xpipe_buffer_close(g_mic_ctx->fifo_buf_ctx);
            g_mic_ctx->fifo_buf_ctx = NULL;
        }
        xmemory_free(g_mic_ctx);
        g_mic_ctx = NULL;
    }
    return -1;
}

static int handle_cmd_hw_param(uint8_t *cmd, int len)
{
    XTLV *xtlv_hw_param = rpmsg_get_xtlv_by_tag(cmd, len, BES_SND_RPMSG_XTLV_TAG_HW_PARAM);
    if (!xtlv_hw_param) {
        wprt("No BES_SND_RPMSG_XTLV_TAG_HW_PARAM");
        return -1;
    }
    hw_param_t hw_param = {0};
    memcpy(&hw_param, xtlv_hw_param->value, xtlv_hw_param->len);
    log_i("mic rate:%d ch:%d bits:%d", hw_param.rate, hw_param.ch, hw_param.bits);
    g_mic_ctx->mic_param.bits = hw_param.bits;
    g_mic_ctx->mic_param.channels = hw_param.ch;
    g_mic_ctx->mic_param.rates = hw_param.rate;
    return 0;
}

static int handle_cmd_trigger(uint8_t *cmd, int len)
{
    if (!g_mic_ctx) {
        return -1;
    }
    XTLV *xtlv_trigger = rpmsg_get_xtlv_by_tag(cmd, len, BES_SND_RPMSG_XTLV_TAG_TRIGGER);
    if (!xtlv_trigger) {
        wprt("No BES_SND_RPMSG_XTLV_TAG_TRIGGER");
        return -1;
    }
    int trigger_cmd = -1;
    memcpy(&trigger_cmd, xtlv_trigger->value, xtlv_trigger->len);
    log_i("## trigger cmd %#x", trigger_cmd);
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
        wprt("Trigger Cmd[%#x] Not Support.", trigger_cmd);
    } break;
    default: {
        eprt("Error Trigger Cmd[%#x].", trigger_cmd);
    } break;
    }
    return 0;
}

void rpmsg_mic_ctl(uint8_t *cmd, int len)
{
    CHECK_RET_RETURN_NULL(!cmd, "cmd == NULL\n");
    xpkg_t *pkg = (xpkg_t *)cmd;
    log_i("## mic cmd:%d", pkg->header.type);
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
    return read_data(buf, len, 30);
}

int rpmsg_mic_write(uint8_t *buf, int len)
{
    return write_data(buf, len);
}
