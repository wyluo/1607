/***************************************************************************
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
 ****************************************************************************/
#include "hal_trace.h"
#include "hal_codec.h"
#include "hal_timer.h"
#include "hal_aud.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "mcu_dsp_m55_app.h"
#include "app_dsp_m55.h"
#include "app_rpc_api.h"
#include "audioflinger.h"
#include "app_utils.h"
#include "tgt_hardware.h"
#include "string.h"
#include "reg_dma.h"
#include "hal_dma.h"
#include "rpc_m55_dsp.h"
#ifdef DMA_POLLING_SRV_CORE
#include "mcx.h"
#else
#include "dma_polling_srv.h"
#endif
#include "dma_polling_cli.h"
#include "dma_polling_config.h"

#define COMM_DMA_POLL_AUDIO_WAIT_RSP_TIMEOUT_MS 500

#define DMA_POLL_AUDIO_M55_USER      APP_DSP_M55_USER_DMA_AUDIO

#ifdef DMA_POLLING_SRV_CORE
#define MCX_NODE_CONCAT(prefix, suffix) prefix##suffix
#define MCX_NODE_MAP(suffix) MCX_NODE_CONCAT(MCX_NODE_, suffix)

#define MCX_NODE_CORE MCX_NODE_MAP(DMA_POLLING_SRV_CORE)

#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
static mcx_type_t g_dma_polling_type = 0;
static mcx_endpoint_t g_dma_polling_ep;
#endif
#endif

#ifndef offsetof
#define offsetof(t, m)                      OFFSETOF(t, m)
#endif

#ifndef DMA_POLLING_SRV_CORE
extern void app_dsp_m55_dma_polling_handler(void *ptr, uint32_t len);
#endif

static void remote_core_init(void)
{
    TRACE(0, "[%s]", __func__);
#ifdef DMA_POLLING_SRV_CORE
#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_status_t status = MCX_OK;
    mcx_type_alloc("dma_polling", &g_dma_polling_type, &status);
    if (status != MCX_OK) {
        TRACE(1, "mcx_type_alloc failed: %d", status);
        return;
    }

    g_dma_polling_ep = mcx_endpoint_open(MCX_NODE_CORE, g_dma_polling_type, &status);
    if (status != MCX_OK) {
        TRACE(2, "%s, mcx_endpoint_open failed: %d", __func__, status);
        return;
    }
#else
    mcx_type_init(MCX_TYPE_DMA_POLLING, MCX_NODE_CORE);
#endif
#endif
}

static void remote_core_deinit(void)
{
    TRACE(0, "[%s]", __func__);
#ifdef DMA_POLLING_SRV_CORE
#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_status_t status = MCX_OK;
    mcx_close(g_dma_polling_ep, &status);
    if (status != MCX_OK) {
        TRACE(2, "%s, mcx_close failed: %d", __func__, status);
        return;
    }
#else
    mcx_type_deinit(MCX_TYPE_DMA_POLLING, MCX_NODE_CORE);
#endif
#endif
}

static int dma_polling_cli_init(dma_polling_cmd_t *cmd)
{
    if (cmd == NULL) {
        TRACE(0, "[%s] ERROR: cmd is NULL", __func__);
        return -1;
    }
    cmd->status = DAP_STATUS_INIT;
#ifdef DMA_POLLING_SRV_CORE
#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_send(g_dma_polling_ep, (const uint8_t *)cmd, sizeof(dma_polling_cmd_t), NULL);
#else
    mcx_send(MCX_TYPE_DMA_POLLING, MCX_NODE_CORE, (const uint8_t *)cmd, sizeof(dma_polling_cmd_t));
#endif
#else
    app_dsp_m55_dma_polling_handler((void *)cmd, sizeof(dma_polling_cmd_t));
#endif
    TRACE(0, "[%s] done", __func__);

    return 0;
}

static int dma_polling_cli_open(dma_polling_cmd_t *cmd)
{
    if (cmd == NULL) {
        TRACE(0, "[%s] ERROR: cmd is NULL", __func__);
        return -1;
    }
    cmd->status = DAP_STATUS_OPEN;
#ifdef DMA_POLLING_SRV_CORE
#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_send(g_dma_polling_ep, (const uint8_t *)cmd, sizeof(dma_polling_cmd_t), NULL);
#else
    mcx_send(MCX_TYPE_DMA_POLLING, MCX_NODE_CORE, (const uint8_t *)cmd, sizeof(dma_polling_cmd_t));
#endif
#else
    app_dsp_m55_dma_polling_handler((void *)cmd, sizeof(dma_polling_cmd_t));
#endif
    TRACE(0, "[%s] done", __func__);

    return 0;
}

static void dma_polling_cli_close(void)
{
    dma_polling_cmd_t cmd;

    memset(&cmd, 0, sizeof(cmd));
    cmd.status = DAP_STATUS_CLOSE;
#ifdef DMA_POLLING_SRV_CORE
#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_send(g_dma_polling_ep, (const uint8_t *)&cmd, sizeof(dma_polling_cmd_t), NULL);
#else
    mcx_send(MCX_TYPE_DMA_POLLING, MCX_NODE_CORE, (const uint8_t *)&cmd, sizeof(dma_polling_cmd_t));
#endif
#else
    app_dsp_m55_dma_polling_handler((void *)&cmd, sizeof(dma_polling_cmd_t));
#endif
    TRACE(0, "[%s] done", __func__);
}

static void dma_polling_cli_deinit(void)
{
    dma_polling_cmd_t cmd;

    memset(&cmd, 0, sizeof(cmd));
    cmd.status = DAP_STATUS_DEINIT;
#ifdef DMA_POLLING_SRV_CORE
#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_send(g_dma_polling_ep, (const uint8_t *)&cmd, sizeof(dma_polling_cmd_t), NULL);
#else
    mcx_send(MCX_TYPE_DMA_POLLING, MCX_NODE_CORE, (const uint8_t *)&cmd, sizeof(dma_polling_cmd_t));
#endif
#else
    app_dsp_m55_dma_polling_handler((void *)&cmd, sizeof(dma_polling_cmd_t));
#endif

    remote_core_deinit();

    TRACE(0, "[%s] done", __func__);
}

static int dma_polling_cli_set_cfg(dma_polling_cmd_t *cmd)
{
    if (cmd == NULL) {
        TRACE(0, "[%s] ERROR: cmd is NULL", __func__);
        return -1;
    }
    cmd->status = DAP_STATUS_SEND;
#ifdef DMA_POLLING_SRV_CORE
#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_send(g_dma_polling_ep, (const uint8_t *)cmd, sizeof(dma_polling_cmd_t), NULL);
#else
    mcx_send(MCX_TYPE_DMA_POLLING, MCX_NODE_CORE, (const uint8_t *)cmd, sizeof(dma_polling_cmd_t));
#endif
#else
    app_dsp_m55_dma_polling_handler((void *)cmd, sizeof(dma_polling_cmd_t));
#endif
    TRACE(0, "[%s] done", __func__);

    return 0;
}

static void dma_polling_get_mic_index(uint32_t mic_cfg, dma_polling_cmd_t *cmd)
{
    uint32_t pos   = 0;
    uint32_t index = 0;

    if (cmd == NULL) {
        TRACE(0, "[%s] ERROR: cmd is NULL", __func__);
        return;
    }

    for (int i = 0; i < MIC_QTY; ++i) {
        cmd->mic_index[i] = MIC_QTY;
    }

    while (mic_cfg) {
        if (mic_cfg & 0x1) {
            uint32_t bit_mask = (0x1 << pos);
            if (bit_mask & ANC_FF_MIC_CH_L) {
                cmd->mic_index[MIC_FF_L] = index;
            } else if (bit_mask & ANC_FF_MIC_CH_R) {
                cmd->mic_index[MIC_FF_R] = index;
            } else if (bit_mask & ANC_FB_MIC_CH_L) {
                cmd->mic_index[MIC_FB_L] = index;
            } else if (bit_mask & ANC_FB_MIC_CH_R) {
                cmd->mic_index[MIC_FB_R] = index;
            } else if (bit_mask & ANC_TALK_MIC_CH_L) {
                cmd->mic_index[MIC_TALK_L] = index;
            } else if (bit_mask & ANC_TALK_MIC_CH_R) {
                cmd->mic_index[MIC_TALK_R] = index;
            } else if (bit_mask & ANC_REF_MIC_CH_L) {
                cmd->mic_index[MIC_REF_L] = index;
            } else if (bit_mask & ANC_REF_MIC_CH_R) {
                cmd->mic_index[MIC_REF_R] = index;
            }
            index++;
        }

        pos++;
        mic_cfg >>= 1;
    }

    TRACE(0, "[%s] ff_l:%d ff_r:%d fb_l:%d fb_r:%d talk_l:%d talk_r:%d ref_l:%d ref_r:%d",
          __func__,
          cmd->mic_index[MIC_FF_L], cmd->mic_index[MIC_FF_R],
          cmd->mic_index[MIC_FB_L], cmd->mic_index[MIC_FB_R],
          cmd->mic_index[MIC_TALK_L], cmd->mic_index[MIC_TALK_R],
          cmd->mic_index[MIC_REF_L], cmd->mic_index[MIC_REF_R]);
}

int dma_polling_init_sample_blocks(uint32_t id, uint32_t sample_blocks)
{
    dma_polling_cmd_t cmd;
    uint32_t dst_ch;
    uint32_t dma_base;
    uint32_t ret;
    struct AF_STREAM_CONFIG_T *stream_cfg = NULL;

    TRACE(0, "[%s] id:%d sample_blocks:%d", __func__, id, sample_blocks);

    if (sample_blocks == 0) {
        TRACE(0, "[%s] ERROR: irq_ms is 0", __func__);
        return -1;
    }

    remote_core_init();

    memset(&cmd, 0, sizeof(dma_polling_cmd_t));
    ret = af_stream_get_cfg(id, AUD_STREAM_CAPTURE, &stream_cfg, false);
    if (ret != 0 || stream_cfg == NULL) {
        TRACE(0, "[%s] ERROR: af_stream_get_cfg failed, ret:%d stream_cfg:%p", __func__, ret, stream_cfg);
        ASSERT(0, "[%s] ERROR: ret:%d", __func__, ret);
        return -2;
    }

    cmd.channel_num = stream_cfg->channel_num;
    cmd.channel_map = stream_cfg->channel_map;
    cmd.sample_rate = stream_cfg->sample_rate;
    cmd.sample_bytes = (stream_cfg->bits + 8) / 16 * 2;
    cmd.data_ptr = stream_cfg->data_ptr;
    cmd.data_size = stream_cfg->data_size;
    cmd.dma_irq_ms = 0;
    cmd.sample_blocks = sample_blocks;
    dma_polling_get_mic_index(stream_cfg->channel_map, &cmd);
    dst_ch = af_stream_get_dma_chan(id, AUD_STREAM_CAPTURE);
    dma_base = hal_dma_get_base_addr(dst_ch);
    cmd.dma_reg_ptr = dma_base + offsetof(struct DMA_T, CH[0]) + (dst_ch & 0xF) * sizeof(struct DMA_CH_T) + 4;

    TRACE(0, "[%s] sample_blocks:%d ch_num:%d rate:%d bytes:%d data_size:%d",
          __func__, sample_blocks, cmd.channel_num, cmd.sample_rate, cmd.sample_bytes, cmd.data_size);

    dma_polling_cli_init(&cmd);

    return 0;
}

int dma_polling_init_ms(uint32_t id, uint32_t irq_ms)
{
    dma_polling_cmd_t cmd;
    uint32_t dst_ch;
    uint32_t dma_base;
    uint32_t ret;
    struct AF_STREAM_CONFIG_T *stream_cfg = NULL;

    TRACE(0, "[%s] id:%d irq_ms:%d", __func__, id, irq_ms);

    if (irq_ms == 0) {
        TRACE(0, "[%s] ERROR: irq_ms is 0", __func__);
        return -1;
    }

    remote_core_init();

    memset(&cmd, 0, sizeof(dma_polling_cmd_t));
    ret = af_stream_get_cfg(id, AUD_STREAM_CAPTURE, &stream_cfg, false);
    if (ret != 0 || stream_cfg == NULL) {
        TRACE(0, "[%s] ERROR: af_stream_get_cfg failed, ret:%d stream_cfg:%p", __func__, ret, stream_cfg);
        ASSERT(0, "[%s] ERROR: ret:%d", __func__, ret);
        return -2;
    }

    cmd.channel_num = stream_cfg->channel_num;
    cmd.channel_map = stream_cfg->channel_map;
    cmd.sample_rate = stream_cfg->sample_rate;
    cmd.sample_bytes = (stream_cfg->bits + 8) / 16 * 2;
    cmd.data_ptr = stream_cfg->data_ptr;
    cmd.data_size = stream_cfg->data_size;
    cmd.dma_irq_ms = irq_ms;
    cmd.sample_blocks = 0;
    dma_polling_get_mic_index(stream_cfg->channel_map, &cmd);
    dst_ch = af_stream_get_dma_chan(id, AUD_STREAM_CAPTURE);
    dma_base = hal_dma_get_base_addr(dst_ch);
    cmd.dma_reg_ptr = dma_base + offsetof(struct DMA_T, CH[0]) + (dst_ch & 0xF) * sizeof(struct DMA_CH_T) + 4;

    TRACE(0, "[%s] irq_ms:%d ch_num:%d rate:%d bytes:%d data_size:%d",
          __func__, irq_ms, cmd.channel_num, cmd.sample_rate, cmd.sample_bytes, cmd.data_size);

    dma_polling_cli_init(&cmd);

    return 0;
}

int dma_polling_open(void)
{
    dma_polling_cmd_t cmd;

    TRACE(0, "[%s]", __func__);
    memset(&cmd, 0, sizeof(dma_polling_cmd_t));
    dma_polling_cli_open(&cmd);

    return 0;
}

int dma_polling_set_irq_ms(uint32_t irq_ms)
{
    dma_polling_cmd_t cmd;

    if (irq_ms == 0) {
        TRACE(0, "[%s] ERROR: irq_ms is 0", __func__);
        return -1;
    }

    memset(&cmd, 0, sizeof(dma_polling_cmd_t));
    cmd.dma_irq_ms = irq_ms;
    TRACE(0, "[%s] irq_ms:%d", __func__, irq_ms);
    dma_polling_cli_set_cfg(&cmd);

    return 0;
}

int dma_polling_close(void)
{
    TRACE(0, "[%s]", __func__);
    dma_polling_cli_close();

    return 0;
}

int dma_polling_deinit(void)
{
    TRACE(0, "[%s]", __func__);
    dma_polling_cli_deinit();

    return 0;
}
