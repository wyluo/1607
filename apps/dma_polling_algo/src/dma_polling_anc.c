/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "string.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#include "hal_cache.h"
#include "audio_dump.h"
#include "dma_polling_anc.h"
#include "dma_polling_srv.h"
#include "dma_polling_stream.h"
#include "dma_polling_algo.h"

// #define DMA_POLLING_AUDIO_DUMP
#define ALGO_NAME        anc
#define IS_ALGO_SELECTED (DMA_POLLING_CHECK(DMA_POLLING_SELECTED(ALGO_NAME)) == 1)

#ifdef DMA_POLLING_ON_DSP
static int32_t _polling_algo_anc_open(void)
{

    return 0;
}

static int32_t _polling_algo_anc_close(void)
{

    return 0;
}

static int32_t _polling_algo_anc_cmd_handler(void *cfg, uint32_t len)
{
// TODO: add cmd operation

    return 0;
}

static int32_t _polling_algo_anc_process(void *buf, uint32_t len)
{
    TRACE(0, "[%s]", __func__);

    return 0;
}

static void _polling_algo_anc_init(bool init)
{
    if (init) {
        _polling_algo_anc_open();
    } else {
        _polling_algo_anc_close();
    }
}

static const dma_polling_algo_t DMA_POLLING_CONCAT(ALGO_NAME, _algo) = {
    .name = DMA_POLLING_STRINGIFY(ALGO_NAME),
    .irq_period_ms = 0,
    .init = _polling_algo_anc_init,
    .cfg  = _polling_algo_anc_cmd_handler,
    .proc = _polling_algo_anc_process,
};

DMA_POLLING_ALGO_REGISTER(ALGO_NAME)
{
    TRACE(0, "[%s]", __func__);

    if (en) {
        dma_polling_algo_register(&DMA_POLLING_CONCAT(ALGO_NAME, _algo));
        dma_polling_algo_select(DMA_POLLING_STRINGIFY(ALGO_NAME));
    }

    return 0;
}
#else
DMA_POLLING_ALGO_REGISTER(ALGO_NAME)
{
    TRACE(0, "[%s]", __func__);

    return 0;
}
#endif

#ifdef DMA_POLLING_ON_APP
int32_t app_dma_polling_anc_open(void)
{
    TRACE(0, "[%s]", __func__);

#if IS_ALGO_SELECTED
    dma_polling_capture_stream_on(true);

    return 0;
#else
    TRACE(0, "[%s] no define the algo", __func__);

    return -1;
#endif
}

int32_t app_dma_polling_anc_close(void)
{
    TRACE(0, "[%s]", __func__);

#if IS_ALGO_SELECTED
    dma_polling_capture_stream_on(false);

    return 0;
#else
    TRACE(0, "[%s] no define the algo", __func__);

    return -1;
#endif
}
#endif
