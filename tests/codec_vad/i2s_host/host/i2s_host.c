/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "hal_trace.h"
#include "hal_timer.h"
#include "i2s_host.h"
#include "i2s_host_core.h"

struct i2s_host_cntl {
    uint32_t status;
};

static struct i2s_host_cntl g_cntl;
static i2s_host_core_t g_host_core;
static i2s_host_core_t *core_ctx = NULL;

static inline void i2s_host_lock_thread(void)
{
}

static inline void i2s_host_unlock_thread(void)
{
}

static void host_base_init(void)
{
    core_ctx = &g_host_core;
}

static void host_sub_module_init(void)
{
    TRACE(1, "%s", __func__);

#ifdef HOST_CMD
    TRACE(1, "init cmd");
    host_cmd_init(true, (void *)core_ctx);
#endif

#ifdef TERM_DEVICE
    TRACE(1, "open terminal");
    terminal_open(TERMINAL_ID_0);
    core_ctx->term = terminal_device_get(TERMINAL_ID_0);
#ifdef HOST_CMD
    terminal_register_handler(TERMINAL_ID_0, TERMINAL_HDLR_ID_0, host_cmd_handler);
#endif
#endif

#ifdef I2S_DEVICE
    TRACE(1, "init i2s device");
    i2s_device_init(I2S_DEVICE_ID_0, core_ctx->trans_ops);
    core_ctx->device = (void *)i2s_device_get();
#endif

#ifdef MEM_DEVICE
    TRACE(1, "init mem device");
    mem_device_open(MEM_DEVICE_ID_0);
    core_ctx->device = (void *)mem_device_get(MEM_DEVICE_ID_0);
#endif

#ifdef HOST_AUDIO
    TRACE(1, "init audio");
    i2s_audio_stream_init(true, (void *)core_ctx);
    core_ctx->aud_ops = i2s_audio_stream_get_ops();
#endif
}

static void host_sub_module_boot(void)
{
    TRACE(1, "%s", __func__);

#ifdef I2S_DEVICE
    TRACE(1, "boot i2s device");
    i2s_device_boot(core_ctx->device);
#endif

#ifdef MEM_DEVICE
    TRACE(1, "boot mem device");
    mem_device_boot(MEM_DEVICE_ID_0);
#endif

#ifdef TERM_DEVICE
    TRACE(1, "start terminal");
    terminal_start(TERMINAL_ID_0);
#endif

}

int i2s_play_stream_start(void)
{
    int r = 0;

#ifdef I2S_DEVICE
    i2s_device_t *i2s_dev = (i2s_device_t *)core_ctx->device;
    ASSERT(i2s_dev != NULL, "[%s]: null i2s_dev", __func__);
    ASSERT(i2s_dev->ops != NULL, "[%s]: null ops", __func__);
    if (i2s_dev->ops->play) {
        r = i2s_dev->ops->play(true);
        ASSERT(r==0, "%s: i2s device error %d", __func__, r);
    }
#endif

#ifdef HOST_AUDIO
    r = core_ctx->aud_ops->start_play();
    ASSERT(r==0, "%s: i2s audio error %d", __func__, r);
#endif

    return r;
}

int i2s_play_stream_stop(void)
{
    int r = 0;

#ifdef I2S_DEVICE
    i2s_device_t *i2s_dev = (i2s_device_t *)core_ctx->device;
    ASSERT(i2s_dev != NULL, "[%s]: null i2s_dev", __func__);
    ASSERT(i2s_dev->ops != NULL, "[%s]: null ops", __func__);
    if (i2s_dev->ops->play) {
        r = i2s_dev->ops->play(false);
        ASSERT(r==0, "%s: i2s device error %d", __func__, r);
    }
#endif

#ifdef HOST_AUDIO
    r = core_ctx->aud_ops->stop_play();
    ASSERT(r==0, "%s: i2s audio error %d", __func__, r);
#endif
    return r;
}

int i2s_play_stream_setup_handler(I2S_AUD_STREAM_HANDLER_T handler)
{
#ifdef HOST_AUDIO
    return core_ctx->aud_ops->setup_stream_handler(I2S_AUD_STREAM_ID_PLAY, handler);
#else
    return 0;
#endif
}

int i2s_play_stream_remove_handler()
{
#ifdef HOST_AUDIO
    return core_ctx->aud_ops->remove_stream_handler(I2S_AUD_STREAM_ID_PLAY);
#else
    return 0;
#endif
}

int i2s_call_stream_start(void)
{
    int r = 0;

#ifdef I2S_DEVICE
    i2s_device_t *i2s_dev = (i2s_device_t *)core_ctx->device;
    ASSERT(i2s_dev != NULL, "[%s]: null i2s_dev", __func__);
    ASSERT(i2s_dev->ops != NULL, "[%s]: null ops", __func__);
    if (i2s_dev->ops->call) {
        r = i2s_dev->ops->call(true);
        ASSERT(r==0, "%s: i2s device error %d", __func__, r);
    }
#endif

#ifdef HOST_AUDIO
    r = core_ctx->aud_ops->start_call();
    ASSERT(r==0, "%s: i2s audio error %d", __func__, r);
#endif
    return r;
}

int i2s_call_stream_stop(void)
{
    int r = 0;

#ifdef I2S_DEVICE
    i2s_device_t *i2s_dev = (i2s_device_t *)core_ctx->device;
    ASSERT(i2s_dev != NULL, "[%s]: null i2s_dev", __func__);
    ASSERT(i2s_dev->ops != NULL, "[%s]: null ops", __func__);
    if (i2s_dev->ops->call) {
        r = i2s_dev->ops->call(false);
        ASSERT(r==0, "%s: i2s device error %d", __func__, r);
    }
#endif

#ifdef HOST_AUDIO
    r = core_ctx->aud_ops->stop_call();
    ASSERT(r==0, "%s: i2s audio error %d", __func__, r);
#endif
    return r;
}

int i2s_call_stream_setup_handler(I2S_AUD_STREAM_HANDLER_T handler_tx, I2S_AUD_STREAM_HANDLER_T handler_rx)
{
    int r = 0;

#ifdef HOST_AUDIO
    r = core_ctx->aud_ops->setup_stream_handler(I2S_AUD_STREAM_ID_CALL_TX, handler_tx);
    r += core_ctx->aud_ops->setup_stream_handler(I2S_AUD_STREAM_ID_CALL_RX, handler_rx);
#endif
    return r;
}

int i2s_call_stream_remove_handler()
{
    int r = 0;

#ifdef HOST_AUDIO
    r =  core_ctx->aud_ops->remove_stream_handler(I2S_AUD_STREAM_ID_CALL_TX);
    r += core_ctx->aud_ops->remove_stream_handler(I2S_AUD_STREAM_ID_CALL_RX);
#endif
    return r;
}

int i2s_record_stream_start(void)
{
    int r = 0;

#ifdef I2S_DEVICE
    i2s_device_t *i2s_dev = (i2s_device_t *)core_ctx->device;
    ASSERT(i2s_dev != NULL, "[%s]: null i2s_dev", __func__);
    ASSERT(i2s_dev->ops != NULL, "[%s]: null ops", __func__);
    if (i2s_dev->ops->record) {
        r = i2s_dev->ops->record(true);
        ASSERT(r==0, "%s: i2s device error %d", __func__, r);
    }
#endif

#ifdef HOST_AUDIO
    r = core_ctx->aud_ops->start_record();
    ASSERT(r==0, "%s: start rec error %d", __func__, r);
#endif
    return r;
}

int i2s_record_stream_stop(void)
{
    int r = 0;

#ifdef I2S_DEVICE
    i2s_device_t *i2s_dev = (i2s_device_t *)core_ctx->device;
    ASSERT(i2s_dev != NULL, "[%s]: null i2s_dev", __func__);
    ASSERT(i2s_dev->ops != NULL, "[%s]: null ops", __func__);
    if (i2s_dev->ops->record) {
        r = i2s_dev->ops->record(false);
        ASSERT(r==0, "%s: i2s device error %d", __func__, r);
    }
#endif

#ifdef HOST_AUDIO
    r = core_ctx->aud_ops->stop_record();
    ASSERT(r==0, "%s: stop rec error %d", __func__, r);
#endif

    return r;
}

int i2s_record_stream_setup_handler(I2S_AUD_STREAM_HANDLER_T handler)
{
#ifdef HOST_AUDIO
    return core_ctx->aud_ops->setup_stream_handler(I2S_AUD_STREAM_ID_RECORD, handler);
#else
    return 0;
#endif
}

int i2s_record_stream_remove_handler()
{
#ifdef HOST_AUDIO
    return core_ctx->aud_ops->remove_stream_handler(I2S_AUD_STREAM_ID_RECORD);
#else
    return 0;
#endif
}

int i2s_host_stream_open(enum I2S_HOST_STREAM_T stream, struct I2S_HOST_STREAM_CFG_T *cfg)
{
    return 0;
}

int i2s_host_stream_close(enum I2S_HOST_STREAM_T stream)
{
    return 0;
}

int i2s_host_stream_start(enum I2S_HOST_STREAM_T stream)
{
    int ret = 0;

    if (stream == I2S_HOST_PLAY_STREAM) {
        ret = i2s_play_stream_start();
    } else if (stream == I2S_HOST_RECORD_STREAM) {
        ret = i2s_record_stream_start();
    } else if (stream == I2S_HOST_CALL_STREAM) {
        ret = i2s_call_stream_start();
    }
    return ret;
}

int i2s_host_stream_stop(enum I2S_HOST_STREAM_T stream)
{
    int ret = 0;

    if (stream == I2S_HOST_PLAY_STREAM) {
        ret = i2s_play_stream_stop();
    } else if (stream == I2S_HOST_RECORD_STREAM) {
        ret = i2s_record_stream_stop();
    } else if (stream == I2S_HOST_CALL_STREAM) {
        ret = i2s_call_stream_stop();
    }
    return ret;
}

int i2s_host_stream_setup_data_handler(enum I2S_HOST_STREAM_T stream, I2S_AUD_STREAM_HANDLER_T hdlr)
{
    return 0;
}

int i2s_host_call_stream_setup_data_handler(I2S_AUD_STREAM_HANDLER_T rx_hdlr,
    I2S_AUD_STREAM_HANDLER_T tx_hdlr)
{
    return 0;
}

int i2s_host_open(void)
{
    TRACE(1, "%s", __func__);

    if (g_cntl.status & I2S_HOST_STATUS_OPEN_CLOSE) {
        TRACE(1, "%s: has opened", __func__);
        return -1;
    }

    i2s_host_lock_thread();

    host_base_init();
    host_sub_module_init();
    host_sub_module_boot();
    g_cntl.status |= I2S_HOST_STATUS_OPEN_CLOSE;

    i2s_host_unlock_thread();
    return 0;
}

int i2s_host_close(void)
{
    TRACE(1, "%s", __func__);

    if (!(g_cntl.status & I2S_HOST_STATUS_OPEN_CLOSE)) {
        TRACE(1, "%s: not opened", __func__);
        return -1;
    }

    i2s_host_lock_thread();
    g_cntl.status &= ~I2S_HOST_STATUS_OPEN_CLOSE;

    i2s_host_unlock_thread();
    return 0;
}

void i2s_host_thread(void const *argument)
{
#ifdef TERM_DEVICE
    terminal_run(TERMINAL_ID_0);
#endif
#ifdef HOST_AUDIO
    if (core_ctx->aud_ops->exec) {
        core_ctx->aud_ops->exec();
    }
#endif
}

void i2s_host_test(void)
{
    TRACE(1, "%s", __func__);

    i2s_host_open();

    while (1) {
        i2s_host_thread(NULL);
    }
}

