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
#include "hal_tdm.h"
#include "hal_iomux.h"
#include "hal_cmu.h"
#include "string.h"

/* tanwenchen add,2020-11-18 */
//#define I2S_DATA_OUTPUT

#ifdef TDM_DEBUG
#define HAL_TDM_TRACE(attr, str, ...) TRACE(attr, str, ##__VA_ARGS__)
#define HAL_TDM_ERROR(attr, str, ...) TRACE(attr, str, ##__VA_ARGS__)
#else
#define HAL_TDM_TRACE(attr, str, ...) TRACE_DUMMY(attr, str, ##__VA_ARGS__)
#define HAL_TDM_ERROR(attr, str, ...) TRACE(attr, str, ##__VA_ARGS__)
#endif

//mcu i2s id and number config
#if 1 // i2s1
#define I2S_ID              HAL_I2S_ID_1
#define TDM_TX_NO           HAL_AUDMA_I2S1_TX
#define TDM_RX_NO           HAL_AUDMA_I2S1_RX
#else // i2s0
#define I2S_ID              HAL_I2S_ID_0
#define TDM_TX_NO           HAL_AUDMA_I2S0_TX
#define TDM_RX_NO           HAL_AUDMA_I2S0_RX
#endif

// sample_rate:48KHz/dma_irq_interval:10ms ((48000*0.01*8*16)/8)*2(ab_buf)=15360(Byte)=3840*4
#define TDM_FRAME_SIZE (3840)
#define TDM_FRAME_NUM 4
#define TDM_BUF_ALIGN __attribute__((aligned(0x100)))

static uint8_t TDM_BUF_ALIGN *tdm_rx_p[TDM_FRAME_NUM];
static uint8_t TDM_BUF_ALIGN *tdm_tx_p[TDM_FRAME_NUM];
static struct HAL_DMA_DESC_T *tdm_rx_dma_desc_p[TDM_FRAME_NUM];
static struct HAL_DMA_DESC_T *tdm_tx_dma_desc_p[TDM_FRAME_NUM];

static uint8_t TDM_BUF_ALIGN tdm_rx[TDM_FRAME_NUM][TDM_FRAME_SIZE];
static uint8_t TDM_BUF_ALIGN tdm_tx[TDM_FRAME_NUM][TDM_FRAME_SIZE];
static struct HAL_DMA_DESC_T tdm_rx_dma_desc[TDM_FRAME_NUM];
static struct HAL_DMA_DESC_T tdm_tx_dma_desc[TDM_FRAME_NUM];

static uint32_t tx_dma_irq_cnt = 1;
static uint8_t tdm_on = 1;
static uint8_t tdm0_rx_chnl = 0;

uint32_t get_dsp_timer_ms();

int codec_test_output_pcmpatten(uint8_t *buf, uint32_t len);

static void tdm_rx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    uint8_t *buf = NULL;
    uint32_t len = 0;
    uint32_t cur_src_addr = 0;
    int16_t *ch1_p = NULL;

    cur_src_addr = hal_audma_get_cur_dst_addr(chan);

    if (cur_src_addr >= (uint32_t)tdm_rx_p[0] &&
        cur_src_addr < (uint32_t)tdm_rx_p[2]){
        buf = tdm_rx_p[2];
        len = (0xFFF&lli->ctrl) * 2 * 2;
    }else if (cur_src_addr >= (uint32_t)tdm_rx_p[2] &&
        cur_src_addr < (uint32_t)tdm_rx_p[3]){
        buf = tdm_rx_p[0];
        len = (0xFFF&lli->ctrl) * 2 * 2;
    }

    HAL_TDM_TRACE(0, "[%s] dst:%08x size:%d dst:%08x size:%d", __func__, lli->dst, 0xFFF&lli->ctrl, (uint32_t)buf, len);
    HAL_TDM_TRACE(0, "tdm rx size:%d,%dms", len,get_dsp_timer_ms());
    //DUMP16("%d ", buf, 8);
    ch1_p = (int16_t *)buf;
    HAL_TDM_TRACE(0, "[%s]: %d:%d:%d:%d:%d:%d", __func__, *(ch1_p+0*8), *(ch1_p+1*8), *(ch1_p+2*8), *(ch1_p+3*8), *(ch1_p+4*8), *(ch1_p+5*8));
}

static void tdm_tx_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    uint8_t *buf = NULL;
    uint32_t len = 0;
    uint32_t cur_src_addr = 0;
    int16_t *ch1_p = NULL;

    cur_src_addr = hal_audma_get_cur_src_addr(chan);

    if (cur_src_addr >= (uint32_t)tdm_tx_p[0] &&
        cur_src_addr < (uint32_t)tdm_tx_p[2]){
        buf = tdm_tx_p[2];
        len = (0xFFF&lli->ctrl) * 2 * 2;
    }else if (cur_src_addr >= (uint32_t)tdm_tx_p[2] &&
        cur_src_addr < (uint32_t)tdm_tx_p[3]){
        buf = tdm_tx_p[0];
        len = (0xFFF&lli->ctrl) * 2 * 2;
    }
    HAL_TDM_TRACE(0, "[%s] src:%08x size:%d dst:%08x size:%d", __func__, lli->src, 0xFFF&lli->ctrl, (uint32_t)buf, len);
    HAL_TDM_TRACE(0, "tdm tx size:%d,%dms", len,get_dsp_timer_ms());
    //DUMP16("%d ", buf, 8);
    ch1_p = (int16_t *)buf;
    HAL_TDM_TRACE(0, "[%s]: %d:%d:%d:%d:%d:%d", __func__, *(ch1_p+0*8), *(ch1_p+1*8), *(ch1_p+2*8), *(ch1_p+3*8), *(ch1_p+4*8), *(ch1_p+5*8));
    if (buf){
        codec_test_output_pcmpatten(buf, len);
    }
    //memset(buf, 0, sizeof(buf));
    tx_dma_irq_cnt++;
}

static struct HAL_DMA_CH_CFG_T dma_cfg_bak;
void tdm_test(void)
{
    int i;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    struct HAL_TDM_CONFIG_T tdm_cfg;
    int ret;

    TRACE(0,"TDM: Start configuration");

    hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_AUD);

    ret = hal_tdm_open(I2S_ID, AUD_STREAM_PLAYBACK, HAL_I2S_MODE_MASTER);
    //ret = hal_tdm_open(I2S_ID, AUD_STREAM_PLAYBACK, HAL_I2S_MODE_SLAVE);
    ASSERT(ret == 0, "Failed to open tdm tx stream");

    ret = hal_tdm_open(I2S_ID, AUD_STREAM_CAPTURE, HAL_I2S_MODE_MASTER);
    //ret = hal_tdm_open(I2S_ID, AUD_STREAM_CAPTURE, HAL_I2S_MODE_SLAVE);
    ASSERT(ret == 0, "Failed to open tdm rx stream");

    memset(&tdm_cfg, 0, sizeof(tdm_cfg));

    tdm_cfg.mode = HAL_TDM_MODE_FS_ASSERTED_AT_FIRST;
    tdm_cfg.edge = HAL_TDM_FS_EDGE_POSEDGE;
    tdm_cfg.data_offset = 0;
    tdm_cfg.sync_start = 0;
    tdm_cfg.bits = AUD_BITS_16;
    tdm_cfg.channel_num = AUD_CHANNEL_NUM_8;
    tdm_cfg.cycles = HAL_TDM_CYCLES_128;
    tdm_cfg.fs_cycles = HAL_TDM_FS_CYCLES_1;
    tdm_cfg.slot_cycles = HAL_TDM_SLOT_CYCLES_16;
#ifdef I2S_MCLK_IN
    tdm_cfg.ext_mclk_freq= HAL_I2S_MCLK_12P288M;
#endif
    TRACE(4, "tdm_cfg: cycle = %d, fs_cycles = %d, slot_cycles = %d,wait = %d.",
        tdm_cfg.cycles, tdm_cfg.fs_cycles, tdm_cfg.slot_cycles,tdm_cfg.sync_start);

    ret = hal_tdm_setup_stream(I2S_ID, AUD_STREAM_PLAYBACK, 48000, &tdm_cfg);
    ASSERT(ret == 0, "Failed to setup tdm tx stream");

    ret = hal_tdm_setup_stream(I2S_ID, AUD_STREAM_CAPTURE, 48000, &tdm_cfg);
    ASSERT(ret == 0, "Failed to setup tdm rx stream");

    //memset(tdm_tx_buf, 0, sizeof(tdm_tx_buf));
    memset(&dma_cfg, 0, sizeof(dma_cfg));

    for (i = 0; i < TDM_FRAME_NUM; i++)
    {
        tdm_tx_dma_desc_p[i] = (struct HAL_DMA_DESC_T *)SRAM_C_TO_NC((uint32_t)&tdm_tx_dma_desc[i]);
        tdm_tx_p[i] = (uint8_t *)SRAM_C_TO_NC((uint32_t)&tdm_tx[i][0]);
        TRACE(0, "tdm_tx_dma_desc_p[%d] uncache: %p", i, tdm_tx_dma_desc_p[i]);
        TRACE(0, "tdm_tx_p[%d] uncache: %p", i, tdm_tx_p[i]);
    }

    dma_cfg.dst = 0; //useless
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;

    dma_cfg.dst_periph = TDM_TX_NO;
    dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
    dma_cfg.handler = tdm_tx_handler;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.src_tsize = sizeof(tdm_tx[0]) / 2;
    dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
    dma_cfg.try_burst = 1;
    dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;
    dma_cfg.ch = hal_audma_get_chan(dma_cfg.dst_periph, HAL_DMA_HIGH_PRIO);
    hal_dma_tc_irq_disable(dma_cfg.ch);
    hal_dma_tc_irq_enable(dma_cfg.ch);

    for (i = 0; i < TDM_FRAME_NUM; i++) {
        dma_cfg.src = (uint32_t)tdm_tx_p[i];
        //TRACE(0, "i2s_tx_buf idx:%d src:%p size:%d tc:%d", i, dma_cfg.src, dma_cfg.src_tsize, (i + 1) % (I2S_FRAME_NUM / 2) == 0);
        ret = hal_audma_init_desc(tdm_tx_dma_desc_p[i], &dma_cfg, tdm_tx_dma_desc_p[(i + 1) % TDM_FRAME_NUM], (i + 1) % (TDM_FRAME_NUM / 2) == 0);
        ASSERT(ret == 0, "Failed to init dma desc for tx");
    }

    ret = hal_audma_sg_start(tdm_tx_dma_desc_p[0], &dma_cfg);
    ASSERT(ret == 0, "Failed to start dma sg for tx");

    //memset(tdm_rx_buf, 0, sizeof(tdm_rx_buf));
    memset(&dma_cfg, 0, sizeof(dma_cfg));

    for (i = 0; i < TDM_FRAME_NUM; i++)
    {
        tdm_rx_dma_desc_p[i] = (struct HAL_DMA_DESC_T *)SRAM_C_TO_NC((uint32_t)&tdm_rx_dma_desc[i]);
        tdm_rx_p[i] = (uint8_t *)SRAM_C_TO_NC((uint32_t)&tdm_rx[i][0]);
        TRACE(0, "tdm_rx_dma_desc_p[%d] uncache: %p", i, tdm_rx_dma_desc_p[i]);
        TRACE(0, "tdm_rx_p[%d] uncache: %p", i, tdm_rx_p[i]);
    }

    dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
    //dma_cfg.dst_periph = HAL_AUDMA_PERIPH_QTY; // useless
    dma_cfg.dst_width = HAL_DMA_WIDTH_HALFWORD;
    dma_cfg.handler = tdm_rx_handler;
    dma_cfg.src = 0; // useless
    dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.src_periph = TDM_RX_NO;
    dma_cfg.src_tsize = sizeof(tdm_rx[0]) / 2;
    dma_cfg.src_width = HAL_DMA_WIDTH_HALFWORD;
    dma_cfg.try_burst = 1;
    dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;
    dma_cfg.ch = hal_audma_get_chan(dma_cfg.src_periph, HAL_DMA_HIGH_PRIO);
    tdm0_rx_chnl = dma_cfg.ch;
    dma_cfg_bak = dma_cfg;

    for (i = 0; i < TDM_FRAME_NUM; i++) {
        dma_cfg.dst = (uint32_t)tdm_rx_p[i];
        //TRACE(0, "i2s_rx_buf idx:%d src:%p size:%d tc:%d", i, dma_cfg.dst, dma_cfg.src_tsize, (i + 1) % (I2S_FRAME_NUM / 2) == 0);
        ret = hal_audma_init_desc(tdm_rx_dma_desc_p[i], &dma_cfg, tdm_rx_dma_desc_p[(i + 1) % TDM_FRAME_NUM], (i + 1) % (TDM_FRAME_NUM / 2) == 0);
        ASSERT(ret == 0, "Failed to init dma desc for rx");
    }

    ret = hal_audma_sg_start(tdm_rx_dma_desc_p[0], &dma_cfg);
    ASSERT(ret == 0, "Failed to start dma sg for rx");

    ret = hal_tdm_start_stream(I2S_ID, AUD_STREAM_PLAYBACK);
    ASSERT(ret == 0, "Failed to start tdm tx stream");

    ret = hal_tdm_start_stream(I2S_ID, AUD_STREAM_CAPTURE);
    ASSERT(ret == 0, "Failed to start tdm rx stream");

    TRACE(0,"TDM: Configuration done");

}

void tdm_capture_dma_start(void)
{
    hal_audma_sg_start(&tdm_rx_dma_desc[0], &dma_cfg_bak);
    hal_tdm_start_stream(I2S_ID, AUD_STREAM_CAPTURE);

    tdm_on = 1;
}

void tdm_capture_dma_stop(void)
{
    hal_dma_stop(tdm0_rx_chnl);
    hal_tdm_stop_stream(I2S_ID, AUD_STREAM_CAPTURE);

    tdm_on = 0;
}

void tdm_process_test(void)
{
    static uint32_t test_cnt_bak = 0xff;
    static uint32_t start_cnt = 0;
    static uint32_t stop_cnt = 0;
    if (test_cnt_bak != tx_dma_irq_cnt)
    {
        test_cnt_bak = tx_dma_irq_cnt;
        if (start_cnt == 3)
        {
            start_cnt = 0;
            tdm_capture_dma_stop();
        }
        else if (stop_cnt == 2)
        {
            stop_cnt = 0;
            tdm_capture_dma_start();
        }
        else
        {
            if (tdm_on)
            {
                start_cnt++;
            }
            else
            {
                stop_cnt++;
            }
        }
    }
    else
    {

    }
}

