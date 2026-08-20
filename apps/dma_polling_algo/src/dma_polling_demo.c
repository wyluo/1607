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
#include "dma_polling_algo.h"
#include "audio_dump.h"
#include "dma_polling_demo.h"
#include "dma_polling_srv.h"
#include "dma_polling_stream.h"

// #define DMA_POLLING_AUDIO_DUMP
#define ALGO_NAME        demo
#define IS_ALGO_SELECTED (DMA_POLLING_CHECK(DMA_POLLING_SELECTED(ALGO_NAME)) == 1)

#ifdef DMA_POLLING_ON_DSP
int32_t dma_polling_demo_open()
{

    return 0;
}

int32_t dma_polling_demo_close(void)
{

    return 0;
}

static int32_t dma_polling_demo_cmd_handler(void *cfg, uint32_t len)
{

    return 0;
}

static int32_t dma_polling_demo_process(void *buf, uint32_t len)
{
    TRACE(0, "[%s]", __func__);

    return 0;
}

static void dma_polling_demo_init(bool init)
{
    if (init) {
        dma_polling_demo_open();
    } else {
        dma_polling_demo_close();
    }
}

static const dma_polling_algo_t DMA_POLLING_CONCAT(ALGO_NAME, _algo) = {
    .name = DMA_POLLING_STRINGIFY(ALGO_NAME),
    .irq_period_ms = 0,
    .init = dma_polling_demo_init,
    .cfg  = dma_polling_demo_cmd_handler,
    .proc = dma_polling_demo_process,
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
int32_t app_dma_polling_demo_open(void)
{
    TRACE(0, "[%s]", __func__);

#if IS_ALGO_SELECTED
    dma_polling_capture_stream_on(true);
#else
    TRACE(0, "[%s] no define the algo", __func__);
#endif

    return 0;
}

int32_t app_dma_polling_demo_close(void)
{
    TRACE(0, "[%s]", __func__);

#if IS_ALGO_SELECTED
    dma_polling_capture_stream_on(false);
#else
    TRACE(0, "[%s] no define the algo", __func__);
#endif

    return 0;
}
#endif
