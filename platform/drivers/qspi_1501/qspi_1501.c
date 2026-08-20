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
#include "plat_types.h"
#include "cmsis.h"
#include "cmsis.h"
#include "hal_norflaship.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "string.h"
#include "qspi_1501.h"
#include "hal_dma.h"

enum HAL_FLASH_ID_T ctrl_id;

#define QSPI_TX_DMA

#ifdef QSPI_TX_DMA
static struct HAL_DMA_CH_CFG_T dma_cfg;
static struct HAL_DMA_DESC_T dma_desc[2];

static QSPI_1501_IRQ_HANDLER_T dma_irq_handler;
static void qspi_1501_dma_handler(uint8_t chan, uint32_t remain_tsize, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    if (dma_irq_handler)
        dma_irq_handler();
}
void qspi_1501_set_dma_handler(QSPI_1501_IRQ_HANDLER_T handler)
{
    dma_irq_handler = handler;
}



#ifdef SWAP_BYTE_ORDER

/**
 *   use dma channel's 2d dma mode to exchange byte's order.
 *   example: buf{1,2/,3,4,/5,6,/7,8} -> dest_port{2,1,/4,3,/6,5,/8,7}
 *   description of 2d dma:
 *       for(int i = 0 ; i < ycount; i++ )
 *       {
 *           y = y0 + ymodify * i;
 *           for (int j = 0; j < xcount; j++){
 *               x = xmodify * j  + j;
 *               fetch_addr = x + y;
 *           }
 *       }
 *
 *   2d dma setting:
 *      dma_cfg.src = buf + 1;
 *      src_2d.xmodify = -2;
 *      src_2d.xcount = 2;
 *      src_2d.ymodify = 2;
 *      src_2d.ycount = dma_cfg.src_tsize/src_2d.xcount;
 *
 *      y0 = 0(default, unsetable);
*/

static void dma_cfg_save(struct HAL_DMA_CH_CFG_T *cfg)
{
    ASSERT(NULL != cfg , "%s NULL pointer", __func__ );
    cfg->dst_bsize = dma_cfg.dst_bsize ;
    cfg->dst_width = dma_cfg.dst_width ;
    cfg->src_bsize = dma_cfg.src_bsize ;
    cfg->src_width = dma_cfg.src_width ;

    dma_cfg.dst_bsize = HAL_DMA_BSIZE_1;
    dma_cfg.dst_width = HAL_DMA_WIDTH_BYTE;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_1;
    dma_cfg.src_width = HAL_DMA_WIDTH_BYTE;

}

static void dma_cfg_restore(struct HAL_DMA_CH_CFG_T *cfg)
{
    dma_cfg.dst_bsize = cfg->dst_bsize ;
    dma_cfg.dst_width = cfg->dst_width ;
    dma_cfg.src_bsize = cfg->src_bsize ;
    dma_cfg.src_width = cfg->src_width ;
}

#endif

static uint32_t qspi_1501_start_tx_dma(enum HAL_FLASH_ID_T id, const uint8_t *buf, uint32_t len)
{
    enum HAL_DMA_RET_T ret;
    uint32_t total_xfer;
    uint32_t xfer;

    if (len < 64) {
        return len;
    }

    ASSERT(!((uint32_t)buf&0x3), "Unaligned addr:%p", buf);
    ASSERT(!((uint32_t)len&0x3), "Unaligned len:0x%x", len);
    ASSERT(len < 2*(HAL_DMA_MAX_DESC_XFER_SIZE&~0x3), "Buffer is too long 0x%x", len);

    norflaship_dmactrl_tx_en(id, true);
    norflaship_blksize(id, len);
    norflaship_busy_wait(id);

    dma_cfg.src = (uint32_t)buf;

#ifdef SWAP_BYTE_ORDER
    struct HAL_DMA_CH_CFG_T cfg;
    dma_cfg_save(&cfg);
    dma_cfg.src += 1;
#endif
    total_xfer = (len & ~0x3);
    xfer = (HAL_DMA_MAX_DESC_XFER_SIZE & ~0x3);
    if (xfer < total_xfer) {
        dma_cfg.src_tsize = xfer;
        ret = hal_dma_init_desc(&dma_desc[0], &dma_cfg, &dma_desc[1], 0);
        if (ret != HAL_DMA_OK) {
            ASSERT(false, "%s Failed to init dma desc: %d", __func__, ret);
        }
        dma_cfg.src += xfer;
        dma_cfg.src_tsize = total_xfer - xfer;
        ret = hal_dma_init_desc(&dma_desc[1], &dma_cfg, NULL, 1);
    } else {
        dma_cfg.src_tsize = total_xfer;
        ret = hal_dma_init_desc(&dma_desc[0], &dma_cfg, NULL, 1);
    }
    if (ret != HAL_DMA_OK) {
        ASSERT(false, "%s Failed to init dma desc: %d", __func__, ret);
    }
#ifdef SWAP_BYTE_ORDER
    struct HAL_DMA_2D_CFG_T src_2d;

    src_2d.xmodify = 2;
    src_2d.xcount = dma_cfg.src_tsize / 2;
    src_2d.ymodify = -1;
    src_2d.ycount = 2;
    ret = hal_dma_sg_2d_start(&dma_desc[0], &dma_cfg, &src_2d, NULL);
    dma_cfg_restore(&cfg);
#else
    ret = hal_dma_sg_start(&dma_desc[0], &dma_cfg);
#endif
    if (ret != HAL_DMA_OK) {
        ASSERT(false, "%s: Failed to start dma: %d", __func__, ret);
    }

    return len - total_xfer;
}

static void qspi_1501_dma_busy_wait(enum HAL_FLASH_ID_T id)
{
    if (dma_cfg.ch == HAL_DMA_CHAN_NONE) {
        return;
    }
    while (hal_dma_chan_busy(dma_cfg.ch));

    hal_dma_free_chan(dma_cfg.ch);
    dma_cfg.ch = HAL_DMA_CHAN_NONE;

    if (dma_cfg.type == HAL_DMA_FLOW_P2M_DMA) {
        norflaship_dmactrl_rx_en(id, false);
    } else {
        norflaship_dmactrl_tx_en(id, false);
    }
}
#endif

void qspi_1501_send_cmd(uint8_t cmd)
{
    TRACE(0, "%s, cmd:0x%x", __func__, cmd);
    norflaship_ext_tx_cmd(ctrl_id, cmd, 0);
}

void qspi_1501_send_cmd_data(uint8_t cmd, uint8_t *buffer, uint32_t len)
{
    uint32_t remains = len;
    bool dma_en = false;;

    //TRACE(0, "%s, cmd:0x%x, len:%u", __func__, cmd, len);

    norflaship_clear_txfifo(ctrl_id);

#ifdef QSPI_TX_DMA
    remains = qspi_1501_start_tx_dma(ctrl_id, buffer, len);
    if (remains < len) {
        dma_en = true;
    }
#endif

    if (!dma_en) {
#if (CHIP_FLASH_CTRL_VER >= 3) && defined(UNALIGNED_ACCESS)
        remains = norflaship_write4_txfifo_start(ctrl_id, buffer, len);
#else
        remains = norflaship_write_txfifo_start(ctrl_id, buffer, len);
#endif
    }

    norflaship_ext_tx_cmd(ctrl_id, cmd, len);

#ifdef QSPI_TX_DMA
    if (dma_en) {
        qspi_1501_dma_busy_wait(ctrl_id);
    }
#endif

    while (remains > 0) {
        buffer += len - remains;
        len = remains;
#if (CHIP_FLASH_CTRL_VER >= 3) && defined(UNALIGNED_ACCESS)
        remains = norflaship_write4_txfifo_cont(ctrl_id, buffer, len);
#else
        remains = norflaship_write_txfifo_cont(ctrl_id, buffer, len);
#endif
    }

    norflaship_busy_wait(ctrl_id);
}

void qspi_1501_send_cmd_qspi_data(uint8_t cmd , uint8_t *buffer, uint32_t len)
{
    uint8_t dummy_buf[3];
    uint32_t remains = len;
    bool dma_en = false;;

    //TRACE(0, "%s, cmd:0x%x, len:%u", __func__, cmd, len);

    norflaship_clear_txfifo(ctrl_id);

    // for R132B3D, cmd, dummy, addr, dummy, data
    // add "dummy, addr, dummy" manually
    dummy_buf[0] = 0x0;
    dummy_buf[1] = 0x2c;
    dummy_buf[2] = 0x0;
    norflaship_write_txfifo(ctrl_id, dummy_buf, 3);

#ifdef QSPI_TX_DMA
    remains = qspi_1501_start_tx_dma(ctrl_id, buffer, len);
    if (remains < len) {
        dma_en = true;
    }
#endif

    if (!dma_en) {
#if (CHIP_FLASH_CTRL_VER >= 3) && defined(UNALIGNED_ACCESS)
        remains = norflaship_write4_txfifo_start(ctrl_id, buffer, len);
#else
        remains = norflaship_write_txfifo_start(ctrl_id, buffer, len);
#endif
    }

    norflaship_ext_tx_cmd_4io(ctrl_id, cmd, len+3); // add 3 byte for R132B3D "dummy, addr, dummy"

    if (dma_en) {
        // wait dma done in asynchronous mode
    } else {
        while (remains > 0) {
            buffer += len - remains;
            len = remains;
#if (CHIP_FLASH_CTRL_VER >= 3) && defined(UNALIGNED_ACCESS)
            remains = norflaship_write4_txfifo_cont(ctrl_id, buffer, len);
#else
            remains = norflaship_write_txfifo_cont(ctrl_id, buffer, len);
#endif
        }

        norflaship_busy_wait(ctrl_id);
    }
}


#ifdef QSPI_DMA_LINKLIST
#define MAX_QSPI_DMA_DESCS   100

static struct HAL_DMA_DESC_T desc_bank[MAX_QSPI_DMA_DESCS];

/**
 * qspi_1501_send_data
 *
 *  use dma link list mode,  send out multi dma frames out
 *
 *  returns : data length left to send
*/
uint32_t qspi_1501_send_data(uint8_t cmd, uint8_t * buffer,
                     uint32_t len)
{
    enum HAL_DMA_RET_T ret;
    uint8_t dummy_buf[3];
    uint32_t remain = 0;
    uint32_t dma_frame_sz = HAL_DMA_MAX_DESC_XFER_SIZE & ~0x03;
    struct HAL_DMA_DESC_T *desc = NULL;
    uint32_t desc_cnt = (len - 1) / dma_frame_sz + 1;
    TRACE(3, "%s %d desc_cnt:%d len:%d", __func__, __LINE__, desc_cnt, len);
    if (desc_cnt > MAX_QSPI_DMA_DESCS) {
        ASSERT(false, "%s: alloc memeory(size:%d) fail", __func__,
               sizeof(struct HAL_DMA_DESC_T) * desc_cnt);
    }
    desc = desc_bank;
    if (len % dma_frame_sz) {
        remain = len % dma_frame_sz;
    }
    ASSERT(desc, "%s: alloc memeory(size:%d) fail", __func__,
           sizeof(struct HAL_DMA_DESC_T) * desc_cnt);
    norflaship_clear_txfifo(ctrl_id);
    // for R132B3D, cmd, dummy, addr, dummy, data
    // add "dummy, addr, dummy" manually
    dummy_buf[0] = 0x0;
    dummy_buf[1] = 0x3c;
    dummy_buf[2] = 0x0;

    norflaship_write_txfifo(ctrl_id, dummy_buf, 3);
    norflaship_dmactrl_tx_en(ctrl_id, true);
    // set trans mode
    norflaship_set_transcmp(ctrl_id, 0);
    norflaship_set_transsize_control(ctrl_id, 0);

    dma_cfg.src = (uint32_t)buffer;
#ifdef SWAP_BYTE_ORDER
    struct HAL_DMA_CH_CFG_T cfg;
    dma_cfg_save(&cfg);
    dma_cfg.src += 1;
#endif
    if (desc_cnt == 1) {
        dma_cfg.src_tsize = len;
        ret = hal_dma_init_desc(&desc[0], &dma_cfg, NULL, 1);
        if (ret != HAL_DMA_OK) {
            goto _err_exit;
        }
#ifdef SWAP_BYTE_ORDER
        struct HAL_DMA_2D_CFG_T src_2d;
        src_2d.xmodify = -2;
        src_2d.xcount  = 2;
        src_2d.ymodify = 2;
        src_2d.ycount  = dma_cfg.src_tsize / 2;
        ret = hal_dma_sg_2d_start(&desc[0], &dma_cfg, &src_2d, NULL);
#else
        ret = hal_dma_sg_start(&desc[0], &dma_cfg);
#endif
        remain = 0;
    } else {
        int i = 0;
        for (i = 0; i < desc_cnt - 1; i++) {
            dma_cfg.src_tsize = dma_frame_sz;
            ret =
                hal_dma_init_desc(&desc[i], &dma_cfg, &desc[i + 1],
                          0);
            if (ret != HAL_DMA_OK) {
                goto _err_exit;
            }
            dma_cfg.src += dma_frame_sz;
        }
        ret = hal_dma_init_desc(&desc[i], &dma_cfg, NULL, 1);
        if (ret != HAL_DMA_OK) {
            goto _err_exit;
        }
#ifdef SWAP_BYTE_ORDER
        struct HAL_DMA_2D_CFG_T src_2d;
        src_2d.xmodify = -2;
        src_2d.xcount  = 2;
        src_2d.ymodify = 2;
        src_2d.ycount  = dma_cfg.src_tsize / 2;
        ret = hal_dma_sg_2d_start(&desc[0], &dma_cfg, &src_2d, NULL);
#else
        ret = hal_dma_sg_start(&desc[0], &dma_cfg);
#endif
    }
_err_exit:

#ifdef SWAP_BYTE_ORDER
        dma_cfg_restore(&cfg);
#endif

    if (ret != HAL_DMA_OK) {
        TRACE(3, "%s %d", __func__, __LINE__);
        hal_dma_free_chan(dma_cfg.ch);
        return len;
    }
    norflaship_ext_tx_cmd_4io(ctrl_id, cmd, len + 3);    // add 3 byte for R132B3D "dummy, addr, dummy"
    TRACE(3, "%s %d", __func__, __LINE__);
    return remain;
}
#endif

void qspi_1501_recv_cmd_data(uint8_t cmd,
    uint8_t *param, uint32_t param_len, uint8_t *buffer, uint32_t len)
{
    uint32_t i;
    //TRACE(0, "%s, cmd:0x%x, len:%u", __func__, cmd, len);

    norflaship_clear_fifos(ctrl_id);
    if (param && param_len > 0) {
        norflaship_write_txfifo(ctrl_id, param, param_len);
    } else {
        param_len = 0;
    }

    norflaship_ext_rx_cmd(ctrl_id, cmd, param_len, len);

    for (i = 0; i < len; i++) {
        norflaship_rxfifo_empty_wait(ctrl_id);
        buffer[i] = norflaship_read_rxfifo(ctrl_id);
    }
}

static enum HAL_CMU_FREQ_T qspi_clk_to_cmu_freq(uint32_t clk)
{
    enum HAL_CMU_FREQ_T freq;

    if (clk >= 196*1000*1000) {
        freq = HAL_CMU_FREQ_208M;
    } else if (clk >= 96*1000*1000) {
        freq = HAL_CMU_FREQ_104M;
    } else if (clk >= 64*1000*1000) {
        freq = HAL_CMU_FREQ_78M;
    } else if (clk >= 48*1000*1000) {
        freq = HAL_CMU_FREQ_52M;
    } else {
        freq = HAL_CMU_FREQ_26M;
    }

    return freq;
}

int qspi_1501_init(enum HAL_FLASH_ID_T id, uint32_t src_clk, uint32_t speed)
{
    enum HAL_CMU_FREQ_T freq;
    enum HAL_CMU_PLL_T pll;
    bool pll_en = false;
    uint32_t div;
#ifdef QSPI_TX_DMA
    enum HAL_DMA_PERIPH_T periph;
    uint8_t ch;
#endif

    ctrl_id = id;
    freq = qspi_clk_to_cmu_freq(src_clk);
#ifdef OSC_26M_X4_AUD2BB
    if (freq > HAL_CMU_FREQ_104M) {
        pll_en = true;
#ifdef FREQ_78M_USE_PLL
    } else if (freq == HAL_CMU_FREQ_78M) {
        pll_en = true;
#endif
    }
#else
    if (freq > HAL_CMU_FREQ_52M) {
        pll_en = true;
    }
#endif
    // Check which pll src
    pll = HAL_CMU_PLL_AUD;
    if (id == HAL_FLASH_ID_0) {
        if (pll_en) {
            hal_cmu_pll_enable(pll, HAL_CMU_PLL_USER_FLASH);
        }
        hal_cmu_flash_set_freq(freq);
        hal_cmu_clock_enable(HAL_CMU_MOD_O_FLASH);
        hal_cmu_clock_enable(HAL_CMU_MOD_H_FLASH);
        hal_cmu_reset_clear(HAL_CMU_MOD_O_FLASH);
        hal_cmu_reset_clear(HAL_CMU_MOD_H_FLASH);
    } else {
        hal_cmu_flash1_io_enable();
        if (pll_en) {
            hal_cmu_pll_enable(pll, HAL_CMU_PLL_USER_FLASH1);
        }
        hal_cmu_flash1_set_freq(freq);
        hal_cmu_clock_enable(HAL_CMU_MOD_O_FLASH1);
        hal_cmu_clock_enable(HAL_CMU_MOD_H_FLASH1);
        hal_cmu_reset_clear(HAL_CMU_MOD_O_FLASH1);
        hal_cmu_reset_clear(HAL_CMU_MOD_H_FLASH1);
    }
    norflaship_busy_wait(id);
#if (CHIP_FLASH_CTRL_VER >= 2)
    norflaship_nand_sel(id, false);
#endif

#if (CHIP_FLASH_CTRL_VER >= 2)
    // Set the direction of 4 IO pins to output when in idle
    norflaship_set_idle_io_dir(id, 0);
#endif

#if 0
    //0x4 48M 20ms
    //0x8 24M 40ms
    //0xa 20M
    //0x10 12M 80ms
    div = 0x10;
#else
    div = src_clk / speed;
    if (div == 0) {
        div = 1;
    }
#endif
    norflaship_div(id, div);
    // TODO: Adjust timing in case of reading failure
    norflaship_samdly(id, 1);

    norflaship_clear_fifos(id);
    norflaship_busy_wait(id);

    // Quit from quad/dual continuous read mode
    norflaship_quad_mode(id, 0);
    norflaship_dual_mode(id, 0);
    norflaship_continuous_read_off(id);

#ifdef QSPI_TX_DMA
    if (id == HAL_FLASH_ID_0)
        periph = HAL_GPDMA_FLASH0;
    else
        periph = HAL_GPDMA_FLASH1;

    ch = hal_gpdma_get_chan(periph, HAL_DMA_HIGH_PRIO);
    if (ch == HAL_DMA_CHAN_NONE) {
        return -1;
    }
    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.handler = qspi_1501_dma_handler;
    dma_cfg.dst = 0;
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_8;
    dma_cfg.dst_periph = periph;
    dma_cfg.dst_width = HAL_DMA_WIDTH_WORD;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_8;
    dma_cfg.src_periph = 0;
    dma_cfg.src_width = HAL_DMA_WIDTH_BYTE;
    dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;
    dma_cfg.try_burst = 0;
    dma_cfg.ch = ch;
    norflaship_dma_tx_threshold(id, NORFLASHIP_TXFIFO_SIZE / 2);
    norflaship_dma_rx_threshold(id, NORFLASHIP_RXFIFO_SIZE / 2);
#endif

    return 0;
}

