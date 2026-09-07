/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "hal_dma.h"
#include "hal_aud.h"
#include "hal_i2s.h"
#include "hal_iomux.h"
#include "hal_cmu.h"
#include "string.h"

/* tanwenchen add,2020-11-18 */
//#define I2S_DATA_OUTPUT

//mcu i2s id and number config
#define I2S1_ID              HAL_I2S_ID_1
#define I2S1_TX_NO           HAL_AUDMA_I2S1_TX
#define I2S1_RX_NO           HAL_AUDMA_I2S1_RX

#define I2S_FRAME_SIZE (1024*2)
#define I2S_FRAME_NUM 4
#define I2S_BUF_ALIGN __attribute__((aligned(0x100)))

static uint8_t I2S_BUF_ALIGN i2s_rx_buf[I2S_FRAME_NUM][I2S_FRAME_SIZE];
static uint8_t I2S_BUF_ALIGN i2s_tx_buf[I2S_FRAME_NUM][I2S_FRAME_SIZE];
static struct HAL_DMA_DESC_T i2s_rx_dma_desc[I2S_FRAME_NUM];
static struct HAL_DMA_DESC_T i2s_tx_dma_desc[I2S_FRAME_NUM];

int codec_test_output_pcmpatten(uint8_t *buf, uint32_t len);

uint32_t i2s1_rx_cnt = 0;
static void i2s1_rx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    i2s1_rx_cnt++;
    uint8_t *buf = NULL;
    uint32_t len = 0;
    uint32_t cur_src_addr = 0;

    cur_src_addr = hal_audma_get_cur_dst_addr(chan);

    if (cur_src_addr >= (uint32_t)i2s_rx_buf[0] &&
        cur_src_addr < (uint32_t)i2s_rx_buf[2]){
        buf = i2s_rx_buf[2];
        len = (0xFFF&lli->ctrl) * 2 * 2;
    }else if (cur_src_addr >= (uint32_t)i2s_rx_buf[2] &&
        cur_src_addr < (uint32_t)i2s_rx_buf[3]){
        buf = i2s_rx_buf[0];
        len = (0xFFF&lli->ctrl) * 2 * 2;
    }
    TRACE(0, "[%s] %x size:%d dst:%p size:%d", __func__, lli->dst, 0xFFF&lli->ctrl, buf, len);
    DUMP16("%04x ", buf, 10);
}

uint32_t i2s1_tx_cnt = 0;
static void i2s1_tx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    i2s1_tx_cnt++;
    uint8_t *buf = NULL;
    uint32_t len = 0;
    uint32_t cur_src_addr = 0;

    cur_src_addr = hal_audma_get_cur_src_addr(chan);

    if (cur_src_addr >= (uint32_t)i2s_tx_buf[0] &&
        cur_src_addr < (uint32_t)i2s_tx_buf[2]){
        buf = i2s_tx_buf[2];
        len = (0xFFF&lli->ctrl) * 2 * 2;
    }else if (cur_src_addr >= (uint32_t)i2s_tx_buf[2] &&
        cur_src_addr < (uint32_t)i2s_tx_buf[3]){
        buf = i2s_tx_buf[0];
        len = (0xFFF&lli->ctrl) * 2 * 2;
    }
    TRACE(0, "[%s] %x size:%d dst:%p size:%d", __func__, lli->src, 0xFFF&lli->ctrl, buf, len);
    DUMP16("%04x ", buf, 10);
    if (buf){
        codec_test_output_pcmpatten(buf, len);
    }
}

void i2s1_test(void)
{
    int i;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    struct HAL_I2S_CONFIG_T i2s_cfg;
    int ret;

    TRACE(0,"I2S1: Start configuration");

    hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);

    ret = hal_i2s_open(I2S1_ID, AUD_STREAM_PLAYBACK, HAL_I2S_MODE_MASTER);
    ASSERT(ret == 0, "Failed to open i2s tx master");

    ret = hal_i2s_open(I2S1_ID, AUD_STREAM_CAPTURE, HAL_I2S_MODE_MASTER);
    ASSERT(ret == 0, "Failed to open i2s rx master");

    memset(&i2s_cfg, 0, sizeof(i2s_cfg));
    i2s_cfg.use_dma = true;
    i2s_cfg.sync_start = true;
    i2s_cfg.chan_sep_buf = false;
    i2s_cfg.bits = AUD_BITS_16;
    i2s_cfg.channel_num = AUD_CHANNEL_NUM_2;
    i2s_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
    i2s_cfg.sample_rate = AUD_SAMPRATE_48000;
    ret = hal_i2s_setup_stream(I2S1_ID, AUD_STREAM_PLAYBACK, &i2s_cfg);
    ASSERT(ret == 0, "Failed to setup i2s tx stream");
    i2s_cfg.sync_start = false;
    ret = hal_i2s_setup_stream(I2S1_ID, AUD_STREAM_CAPTURE, &i2s_cfg);
    ASSERT(ret == 0, "Failed to setup i2s rx stream");

    memset(i2s_tx_buf, 0 , sizeof(i2s_tx_buf));
    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.dst = 0; //useless
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;

    dma_cfg.dst_periph = I2S1_TX_NO;
    dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
    dma_cfg.handler = i2s1_tx_handler;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.src_tsize = sizeof(i2s_tx_buf[0]) / 2;
    dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
    dma_cfg.try_burst = 1;
    dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;
    dma_cfg.ch = hal_audma_get_chan(dma_cfg.dst_periph, HAL_DMA_HIGH_PRIO);

    for (i = 0; i < I2S_FRAME_NUM; i++) {
        dma_cfg.src = (uint32_t)&i2s_tx_buf[i][0];
        TRACE(0, "i2s_tx_buf idx:%d src:%x size:%d tc:%d", i, dma_cfg.src, dma_cfg.src_tsize, (i + 1) % (I2S_FRAME_NUM / 2) == 0);
        ret = hal_audma_init_desc(&i2s_tx_dma_desc[i], &dma_cfg, &i2s_tx_dma_desc[(i + 1) % I2S_FRAME_NUM], (i + 1) % (I2S_FRAME_NUM / 2) == 0);
        ASSERT(ret == 0, "Failed to init dma desc for tx");
    }

    ret = hal_audma_sg_start(&i2s_tx_dma_desc[0], &dma_cfg);
    ASSERT(ret == 0, "Failed to start dma sg for tx");

    memset(i2s_rx_buf, 0 , sizeof(i2s_rx_buf));
    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
    //dma_cfg.dst_periph = HAL_AUDMA_PERIPH_QTY; // useless
    dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
    dma_cfg.handler = i2s1_rx_handler;
    dma_cfg.src = 0; // useless
    dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.src_periph = I2S1_RX_NO;
    dma_cfg.src_tsize = sizeof(i2s_rx_buf[0]) / 2;
    dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
    dma_cfg.try_burst = 1;
    dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;
    dma_cfg.ch = hal_audma_get_chan(dma_cfg.src_periph, HAL_DMA_HIGH_PRIO);

    for (i = 0; i < I2S_FRAME_NUM; i++) {
        dma_cfg.dst = (uint32_t)&i2s_rx_buf[i][0];
        TRACE(0, "i2s_rx_buf idx:%d src:%x size:%d tc:%d", i, dma_cfg.dst, dma_cfg.src_tsize, (i + 1) % (I2S_FRAME_NUM / 2) == 0);
        ret = hal_audma_init_desc(&i2s_rx_dma_desc[i], &dma_cfg, &i2s_rx_dma_desc[(i + 1) % I2S_FRAME_NUM], (i + 1) % (I2S_FRAME_NUM / 2) == 0);
        ASSERT(ret == 0, "Failed to init dma desc for rx");
    }

    ret = hal_audma_sg_start(&i2s_rx_dma_desc[0], &dma_cfg);
    ASSERT(ret == 0, "Failed to start dma sg for rx");

    ret = hal_i2s_start_stream(I2S1_ID, AUD_STREAM_PLAYBACK);
    ASSERT(ret == 0, "Failed to start i2s tx stream");

    ret = hal_i2s_start_stream(I2S1_ID, AUD_STREAM_CAPTURE);

    ASSERT(ret == 0, "Failed to start i2s rx stream");

    TRACE(0,"I2S1: Configuration done");
}


 
