/***************************************************************************
 *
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
 ****************************************************************************/
#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_cache.h"
#include "hal_cmu.h"
#include "reg_xdma.h"
#include "hal_dma.h"
#include "hal_trace.h"
#include "hal_location.h"
#include <string.h>

#ifdef XDMA0_BASE

#include CHIP_SPECIFIC_HDR(hal_dmacfg)

struct HAL_XDMA_FIFO_ADDR_T {
    uint32_t count;
    const uint32_t *addr;
};

struct HAL_XDMA_FIFO_PERIPH_T {
    uint32_t count;
    const enum HAL_DMA_PERIPH_T *periph;
};

enum HAL_XDMA_INST_T {
    HAL_XDMA_INST_0,
#ifdef XDMA1_BASE
    HAL_XDMA_INST_1,
#endif
#ifdef XDMA2_BASE
    HAL_XDMA_INST_2,
#endif
#ifdef XDMA3_BASE
    HAL_XDMA_INST_3,
#endif
    HAL_XDMA_INST_QTY
};

static struct XDMA_T * const xdma[HAL_XDMA_INST_QTY] = {
    (struct XDMA_T *)XDMA0_BASE,
#ifdef XDMA1_BASE
    (struct XDMA_T *)XDMA1_BASE,
#endif
#ifdef XDMA2_BASE
    (struct XDMA_T *)XDMA2_BASE,
#endif
#ifdef XDMA3_BASE
    (struct XDMA_T *)XDMA3_BASE,
#endif
};

static const int16_t irq_type[HAL_XDMA_INST_QTY] = {
    XDMA0_IRQn,
#ifdef XDMA1_BASE
    XDMA1_IRQn,
#endif
#ifdef XDMA2_BASE
    XDMA2_IRQn,
#endif
#ifdef XDMA3_BASE
    XDMA3_IRQn,
#endif
};

static void hal_dma0_irq_handler(void);
#ifdef XDMA1_BASE
static void hal_dma1_irq_handler(void);
#endif
#ifdef XDMA2_BASE
static void hal_dma2_irq_handler(void);
#endif
#ifdef XDMA3_BASE
static void hal_dma3_irq_handler(void);
#endif

static const uint32_t irq_entry[HAL_XDMA_INST_QTY] = {
    (uint32_t)hal_dma0_irq_handler,
#ifdef XDMA1_BASE
    (uint32_t)hal_dma1_irq_handler,
#endif
#ifdef XDMA2_BASE
    (uint32_t)hal_dma2_irq_handler,
#endif
#ifdef XDMA3_BASE
    (uint32_t)hal_dma3_irq_handler,
#endif
};

static const uint8_t chan_start[HAL_XDMA_INST_QTY] = {
    DMA0_CHAN_START,
#ifdef XDMA1_BASE
    DMA1_CHAN_START,
#endif
#ifdef XDMA2_BASE
    DMA2_CHAN_START,
#endif
#ifdef XDMA3_BASE
    DMA3_CHAN_START,
#endif
};

static const uint8_t chan_num[HAL_XDMA_INST_QTY] = {
    DMA0_CHAN_NUM,
#ifdef XDMA1_BASE
    DMA1_CHAN_NUM,
#endif
#ifdef XDMA2_BASE
    DMA2_CHAN_NUM,
#endif
#ifdef XDMA3_BASE
    DMA3_CHAN_NUM,
#endif
};

static const struct HAL_XDMA_FIFO_ADDR_T fifo_addr[HAL_XDMA_INST_QTY] = {
    {
        .count = ARRAY_SIZE(dma0_fifo_addr),
        .addr = dma0_fifo_addr,
    },
#ifdef XDMA1_BASE
    {
        .count = ARRAY_SIZE(dma1_fifo_addr),
        .addr = dma1_fifo_addr,
    },
#endif
#ifdef XDMA2_BASE
    {
        .count = ARRAY_SIZE(dma2_fifo_addr),
        .addr = dma2_fifo_addr,
    },
#endif
#ifdef XDMA3_BASE
    {
        .count = ARRAY_SIZE(dma3_fifo_addr),
        .addr = dma3_fifo_addr,
    },
#endif
};

static const struct HAL_XDMA_FIFO_PERIPH_T fifo_periph[HAL_XDMA_INST_QTY] = {
    {
        .count = ARRAY_SIZE(dma0_fifo_periph),
        .periph = dma0_fifo_periph,
    },
#ifdef XDMA1_BASE
    {
        .count = ARRAY_SIZE(dma1_fifo_periph),
        .periph = dma1_fifo_periph,
    },
#endif
#ifdef XDMA2_BASE
    {
        .count = ARRAY_SIZE(dma2_fifo_periph),
        .periph = dma2_fifo_periph,
    },
#endif
#ifdef XDMA3_BASE
    {
        .count = ARRAY_SIZE(dma3_fifo_periph),
        .periph = dma3_fifo_periph,
    },
#endif
};

#ifdef CORE_SLEEP_POWER_DOWN
static uint32_t saved_dma_regs[HAL_XDMA_INST_QTY];
#endif

SYNC_FLAGS_LOC static struct HAL_DMA_DESC_T g_desc[HAL_XDMA_INST_QTY][XDMA_NUMBER_CHANNELS];
static bool chan_enabled[HAL_XDMA_INST_QTY][XDMA_NUMBER_CHANNELS];

static HAL_DMA_IRQ_HANDLER_T handler[HAL_XDMA_INST_QTY][XDMA_NUMBER_CHANNELS];

static bool xdma_opened = false;
static HAL_DMA_DELAY_FUNC dma_delay = NULL;
static const char * const err_invalid_inst = "Invalid XDMA inst: %u";
static const char * const err_invalid_chan = "Invalid XDMA %u chan: %u";

#ifdef DMA_DEBUG
#if defined(XDMA3_BASE) && (DMA3_CHAN_NUM > DMA0_CHAN_NUM)
#define MAX_CHAN_NUM03                      DMA3_CHAN_NUM
#else
#define MAX_CHAN_NUM03                      DMA0_CHAN_NUM
#endif
#if defined(XDMA2_BASE) && (DMA2_CHAN_NUM > MAX_CHAN_NUM03)
#define MAX_CHAN_NUM02                      DMA2_CHAN_NUM
#else
#define MAX_CHAN_NUM02                      MAX_CHAN_NUM03
#endif
#if defined(XDMA1_BASE) && (DMA1_CHAN_NUM > MAX_CHAN_NUM02)
#define MAX_CHAN_NUM_PER_INST               DMA1_CHAN_NUM
#else
#define MAX_CHAN_NUM_PER_INST               MAX_CHAN_NUM02
#endif
static void *chan_user[HAL_XDMA_INST_QTY][MAX_CHAN_NUM_PER_INST];
static uint32_t debug_user_map[HAL_XDMA_INST_QTY];
STATIC_ASSERT(sizeof(debug_user_map[0]) * 8 >= MAX_CHAN_NUM_PER_INST, "debug_user_map size too small");
#endif

static inline int get_index_from_periph(enum HAL_DMA_PERIPH_T periph, enum HAL_XDMA_INST_T *pinst, uint8_t *pidx)
{
    enum HAL_XDMA_INST_T inst;
    int i;

    for (inst = 0; inst < HAL_XDMA_INST_QTY; inst++) {
        for (i = 0; i < fifo_periph[inst].count; i++) {
            if (fifo_periph[inst].periph[i] == periph) {
                *pinst = inst;
                *pidx = i;
                return 0;
            }
        }
    }

    return 1;
}

static inline uint32_t hal_dma_get_periph_addr(enum HAL_DMA_PERIPH_T periph)
{
    int ret;
    enum HAL_XDMA_INST_T inst;
    uint8_t index;

    ret = get_index_from_periph(periph, &inst, &index);
    if (ret) {
        return 0;
    }

    return fifo_addr[inst].addr[index];
}

static inline uint8_t generate_chan(enum HAL_XDMA_INST_T inst, uint8_t hwch)
{
    return ((inst << 4) | (hwch & 0xF));
}

static inline enum HAL_XDMA_INST_T get_inst_from_chan(uint8_t ch)
{
    return (enum HAL_XDMA_INST_T)(ch >> 4);
}

static inline uint8_t get_hwch_from_chan(uint8_t ch)
{
    return (ch & 0xF);
}

static void hal_dma_ch_enable(enum HAL_XDMA_INST_T inst, uint8_t hwch)
{
    uint32_t reg_val = xdma[inst]->DMAC_CHEN_L;
    reg_val |= 1 << (hwch + 8);
    reg_val |= 1 << (hwch);
    xdma[inst]->DMAC_CHEN_L = reg_val;
}

static bool hal_dma_chan_busy_inst(enum HAL_XDMA_INST_T inst, uint8_t hwch)
{
    return !!(xdma[inst]->DMAC_CHEN_L & (1 << hwch));
}

static enum HAL_DMA_RET_T hal_dma_set_ctl(const struct HAL_DMA_CH_CFG_T *cfg, uint32_t *ctl_l, uint32_t *ctl_h)
{
    uint32_t master = 0;
    uint32_t src_addr_inc = 0;
    uint32_t dst_addr_inc = 0;
    uint8_t ar_len = 0;
    uint8_t aw_len = 0;
    enum HAL_DMA_FLOW_CONTROL_T type;

    if((cfg->src & 0x7) &&  cfg->src_width == HAL_DMA_WIDTH_DBL_WORD) {
        return HAL_DMA_ERR_SRC_ADDR;
    }

    if((cfg->dst & 0x7) &&  cfg->dst_width == HAL_DMA_WIDTH_DBL_WORD) {
        return HAL_DMA_ERR_DST_ADDR;
    }

    if (cfg->master == HAL_DMA_MASTER_DEFAULT) {
        master = 0;
    } else if (cfg->master == HAL_DMA_MASTER_1) {
        master |= (XDMA_SMS | XDMA_DMS);
    } else if (cfg->master == HAL_DMA_MASTER_SRC1_DST0) {
        master |= XDMA_SMS;
    } else if (cfg->master == HAL_DMA_MASTER_SRC0_DST1) {
        master |= XDMA_DMS;
    } else {
        master = 0;
    }

    ar_len = (1 << (cfg->src_bsize + 1)) - 1;
    aw_len = (1 << (cfg->dst_bsize + 1)) - 1;

    type = cfg->type & ~HAL_DMA_FLOW_FLAG_MASK;

    switch (type) {
        case HAL_DMA_FLOW_M2M_DMA:
            src_addr_inc = 0;
            dst_addr_inc = 0;
            break;
        case HAL_DMA_FLOW_M2P_DMA:
        case HAL_DMA_FLOW_M2P_PERIPH:
            src_addr_inc = 0;
            dst_addr_inc = XDMA_DINC_DIS;
            break;
        case HAL_DMA_FLOW_P2M_DMA:
        case HAL_DMA_FLOW_P2M_PERIPH:
            src_addr_inc = XDMA_SINC_DIS;
            dst_addr_inc = 0;
            break;
        case HAL_DMA_FLOW_P2P_DMA:
        case HAL_DMA_FLOW_P2P_DSTPERIPH:
        case HAL_DMA_FLOW_P2P_SRCPERIPH:
            src_addr_inc = XDMA_SINC_DIS;
            dst_addr_inc = XDMA_DINC_DIS;
            break;
        default:
            return HAL_DMA_ERR_TYPE;
            break;
    }

    if (cfg->type & HAL_DMA_FLOW_FLAG_SI) {
        src_addr_inc = 0;
    }
    if (cfg->type & HAL_DMA_FLOW_FLAG_DI) {
        dst_addr_inc = 0;
    }
    if (cfg->type & HAL_DMA_FLOW_FLAG_NO_SI) {
        src_addr_inc = XDMA_SINC_DIS;
    }
    if (cfg->type & HAL_DMA_FLOW_FLAG_NO_DI) {
        dst_addr_inc = XDMA_DINC_DIS;
    }

    *ctl_l = XDMA_SRC_TR_WIDTH(cfg->src_width) |
             XDMA_DST_TR_WIDTH(cfg->dst_width) |
             XDMA_SRC_MSIZE(cfg->src_bsize) |
             XDMA_DST_MSIZE(cfg->dst_bsize) |
             XDMA_AR_CACHE(2) |
             XDMA_AW_CACHE(2) |
             master |
             src_addr_inc |
             dst_addr_inc;

    *ctl_h = XDMA_ARLEN_EN |
             XDMA_AWLEN_EN |
             XDMA_ARLEN(ar_len) |
             XDMA_AWLEN(aw_len);

    return HAL_DMA_OK;
}

static void hal_dma_handle_chan_irq(enum HAL_XDMA_INST_T inst, uint8_t hwch)
{
    uint32_t remains;
    bool errint;
    struct HAL_DMA_DESC_T *lli;
    uint32_t status;
    uint32_t err_mask = 0;
    uint32_t total_size;
    errint = false;
    lli = NULL;

    uint8_t ch = generate_chan(inst, hwch);

    err_mask = XDMA_ENABLE_LLI_RD_DEC_ERR_INTSIGNAL |
               XDMA_ENABLE_LLI_WR_DEC_ERR_INTSIGNAL |
               XDMA_ENABLE_LLI_RD_SLV_ERR_INTSIGNAL |
               XDMA_ENABLE_LLI_WR_SLV_ERR_INTSIGNAL;

    status = xdma[inst]->CH[hwch].INTSTATUS_L;
    xdma[inst]->CH[hwch].INTCLEAR_L = status;

    if ((status & err_mask) != 0) {
        errint = true;
    }

    if (handler[inst][hwch]) {
        total_size = xdma[inst]->CH[hwch].BLOCK_TS + 1;
        remains = total_size - (xdma[inst]->CH[hwch].STATUS_L & XDMA_CMPLTD_BLK_TFR_SIZE_MASK);
        lli = (struct HAL_DMA_DESC_T *)(xdma[inst]->CH[hwch].LLP_L & XDMA_LOC_L_MASK);
        lli = ADDR_DEV_TO_CPU(lli);
        handler[inst][hwch](ch, remains, errint, lli);
    }
}

static void hal_dma_irq_handler(enum HAL_XDMA_INST_T inst)
{
    uint8_t hwch;

    for (hwch = 0; hwch < chan_num[inst]; hwch++) {
        if ((xdma[inst]->DMAC_INTSTATUS & (1 << hwch)) == 0) {
            continue;
        }
        hal_dma_handle_chan_irq(inst, hwch);
    }
}

static void hal_dma0_irq_handler(void)
{
    hal_dma_irq_handler(HAL_XDMA_INST_0);
}

#ifdef XDMA1_BASE
static void hal_dma1_irq_handler(void)
{
    hal_dma_irq_handler(HAL_XDMA_INST_1);
}
#endif

#ifdef XDMA2_BASE
static void hal_dma2_irq_handler(void)
{
    hal_dma_irq_handler(HAL_XDMA_INST_2);
}
#endif

#ifdef XDMA3_BASE
static void hal_dma3_irq_handler(void)
{
    hal_dma_irq_handler(HAL_XDMA_INST_3);
}
#endif

static enum HAL_DMA_RET_T hal_dma_set_lli_ctl(struct HAL_DMA_DESC_T *desc, const struct HAL_DMA_CH_CFG_T *cfg, int tc_irq)
{
    uint32_t ctl_l = 0;
    uint32_t ctl_h = 0;
    enum HAL_DMA_RET_T ret;

    ret = hal_dma_set_ctl(cfg, &ctl_l, &ctl_h);
    if (ret != HAL_DMA_OK) {
        return ret;
    }

    ctl_h |= XDMA_SHADOWREG_OR_LLI_VALID;
    if (tc_irq == 1) {
        ctl_h |= XDMA_IOC_BLKTFR;
    }
    desc->ctl_hi = ctl_h;
    desc->ctrl = ctl_l;

    return HAL_DMA_OK;
}

static void hal_dma_channel_config(const struct HAL_DMA_CH_CFG_T *cfg)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint8_t src_per, dst_per;
    enum HAL_XDMA_INST_T periph_inst;
    int ret;
    enum HAL_DMA_FLOW_CONTROL_T type;

    inst = get_inst_from_chan(cfg->ch);
    hwch = get_hwch_from_chan(cfg->ch);

    type = cfg->type & ~HAL_DMA_FLOW_FLAG_MASK;

    xdma[inst]->CH[hwch].CFG_L =  XDMA_SRC_MULTBLK_TYPE(0x3) | XDMA_DST_MULTBLK_TYPE(0x3);

    if (type == HAL_DMA_FLOW_M2M_DMA || type == HAL_DMA_FLOW_M2P_DMA ||
            type == HAL_DMA_FLOW_M2P_PERIPH) {
        src_per = 0;
    } else {
        ret = get_index_from_periph(cfg->src_periph, &periph_inst, &src_per);
        ASSERT(ret == 0, "Failed to get src periph: %d", cfg->src_periph);
        ASSERT(inst == periph_inst, "Mismatch inst in chan=0x%02x and src periph %d", cfg->ch, cfg->src_periph);
    }

    if (type == HAL_DMA_FLOW_M2M_DMA || type == HAL_DMA_FLOW_P2M_DMA ||
            type == HAL_DMA_FLOW_P2M_PERIPH) {
        dst_per = 0;
    } else {
        ret = get_index_from_periph(cfg->dst_periph, &periph_inst, &dst_per);
        ASSERT(ret == 0, "Failed to get dst periph: %d", cfg->dst_periph);
        ASSERT(inst == periph_inst, "Mismatch inst in chan=0x%02x and dst periph %d", cfg->ch, cfg->dst_periph);
    }

    switch (type) {
        case HAL_DMA_FLOW_P2P_DSTPERIPH:
            type = 7;
            break;
        case HAL_DMA_FLOW_M2P_PERIPH:
            type = 6;
            break;
        case HAL_DMA_FLOW_P2M_PERIPH:
            type = 4;
            break;
        case HAL_DMA_FLOW_P2P_SRCPERIPH:
            type = 5;
            break;
        default:
            break;
    }

    xdma[inst]->CH[hwch].CFG_H = XDMA_TT_FC(type) | XDMA_DST_PER(dst_per) | XDMA_SRC_PER(src_per);
    xdma[inst]->CH[hwch].EXTENDED_REG_L = XDMA_CH_LLI_CACHE_RD(2);
}

uint32_t hal_dma_get_cur_src_addr(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < XDMA_NUMBER_CHANNELS, err_invalid_chan, inst, hwch);

    return ADDR_DEV_TO_CPU(xdma[inst]->CH[hwch].SAR_L);
}

uint32_t hal_dma_get_cur_dst_addr(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < XDMA_NUMBER_CHANNELS, err_invalid_chan, inst, hwch);

    return ADDR_DEV_TO_CPU(xdma[inst]->CH[hwch].DAR_L);
}

void hal_dma_get_irq_list(const int16_t **irq, uint32_t *cnt)
{
    if (irq && cnt) {
        *irq = irq_type;
        *cnt = ARRAY_SIZE(irq_type);
    }
}

void hal_dma_cancel(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint32_t reg_val;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    reg_val = xdma[inst]->DMAC_CHEN_L;
    reg_val |= 1 << (hwch + 8);
    reg_val &= ~(1 << hwch);
    xdma[inst]->DMAC_CHEN_L = reg_val;
}

void hal_dma_stop(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint32_t reg_val;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    reg_val = xdma[inst]->DMAC_CHEN_L;
    reg_val |= 1 << (hwch + 24);
    reg_val |= 1 << (hwch + 16);
    xdma[inst]->DMAC_CHEN_L = reg_val;

    hal_dma_cancel(ch);
}

uint32_t hal_dma_get_sg_remain_size(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint32_t remains = 0;
    uint32_t total_size = 0;
    const struct HAL_DMA_DESC_T *desc, *first;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);
    total_size = xdma[inst]->CH[hwch].BLOCK_TS + 1;
    remains = total_size - (xdma[inst]->CH[hwch].STATUS_L & XDMA_CMPLTD_BLK_TFR_SIZE_MASK);
    first = (const struct HAL_DMA_DESC_T *)(xdma[inst]->CH[hwch].LLP_L & XDMA_LOC_L_MASK);
    first = ADDR_DEV_TO_CPU(first);
    desc = first;
    while (desc) {
        remains += (desc->block_ts + 1);
        desc = (const struct HAL_DMA_DESC_T *)desc->lli;
        desc = ADDR_DEV_TO_CPU(desc);
        if (desc == first) {
            break;
        }
    }
    return remains;
}

enum HAL_DMA_RET_T hal_dma_init_desc( struct HAL_DMA_DESC_T *desc,
                                      const struct HAL_DMA_CH_CFG_T *cfg,
                                      const struct HAL_DMA_DESC_T *next,
                                      int tc_irq )
{
    uint32_t src_addr;
    uint32_t dst_addr;
    enum HAL_DMA_FLOW_CONTROL_T type;
    enum HAL_DMA_RET_T ret;

    if (cfg->src_tsize > HAL_DMA_MAX_DESC_XFER_SIZE) {
        return HAL_DMA_ERR_TSIZE;
    }

    type = cfg->type & ~HAL_DMA_FLOW_FLAG_MASK;

    memset(desc, 0, sizeof(struct HAL_DMA_DESC_T));

    if (type == HAL_DMA_FLOW_M2M_DMA || type == HAL_DMA_FLOW_M2P_DMA ||
            type == HAL_DMA_FLOW_M2P_PERIPH) {
        src_addr = ADDR_CPU_TO_DEV(cfg->src);
    } else {
        src_addr = hal_dma_get_periph_addr(cfg->src_periph);
    }
    if (type == HAL_DMA_FLOW_M2M_DMA || type == HAL_DMA_FLOW_P2M_DMA ||
            type == HAL_DMA_FLOW_P2M_PERIPH) {
        dst_addr = ADDR_CPU_TO_DEV(cfg->dst);
    } else {
        dst_addr = hal_dma_get_periph_addr(cfg->dst_periph);
    }

    desc->src = src_addr;
    desc->dst = dst_addr;

    desc->block_ts = cfg->src_tsize - 1;
    desc->lli = (uint32_t)ADDR_CPU_TO_DEV(next) | XDMA_LOC_ALIGN_MODE;
    ret = hal_dma_set_lli_ctl(desc, cfg, tc_irq);
    if (ret != HAL_DMA_OK) {
        return ret;
    }

    if (next == NULL) {
        desc->ctl_hi |= XDMA_SHADOWREG_OR_LLI_LAST;
    }

    return HAL_DMA_OK;
}

enum HAL_DMA_RET_T hal_dma_sg_2d_start(const struct HAL_DMA_DESC_T *desc,
                                       const struct HAL_DMA_CH_CFG_T *cfg,
                                       const struct HAL_DMA_2D_CFG_T *src_2d,
                                       const struct HAL_DMA_2D_CFG_T *dst_2d)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint32_t lock;
    uint32_t reg_val;
    uint32_t irq_mask = 0;

    inst = get_inst_from_chan(cfg->ch);
    hwch = get_hwch_from_chan(cfg->ch);

    if (!chan_enabled[inst][hwch]) {
        return HAL_DMA_ERR_NOT_EN;
    }
    if (hal_dma_chan_busy_inst(inst, hwch)) {
        return HAL_DMA_ERR_BUSY;
    }

    hal_dma_channel_config(cfg);

    reg_val= (uint32_t)ADDR_CPU_TO_DEV(desc);
    xdma[inst]->CH[hwch].LLP_L = reg_val | XDMA_LOC_ALIGN_MODE;

    if (cfg->handler != NULL) {
        irq_mask = XDMA_ENABLE_DMA_TFR_DONE_INTSTAT |
                   XDMA_ENABLE_BLOCK_TFR_DONE_INTSTAT |
                   XDMA_ENABLE_LLI_RD_DEC_ERR_INTSIGNAL |
                   XDMA_ENABLE_LLI_WR_DEC_ERR_INTSIGNAL |
                   XDMA_ENABLE_LLI_RD_SLV_ERR_INTSIGNAL |
                   XDMA_ENABLE_LLI_WR_SLV_ERR_INTSIGNAL;
        handler[inst][hwch] = cfg->handler;
    } else {
        irq_mask = 0;
    }

    xdma[inst]->CH[hwch].INTSIGNAL_ENABLE_L = irq_mask;
    xdma[inst]->CH[hwch].INTSTATUS_ENABLE_L = irq_mask;

    lock = int_lock();
    if (cfg->start_cb) {
        cfg->start_cb(cfg->ch);
    }
    hal_dma_ch_enable(inst, hwch);
    int_unlock(lock);

    return HAL_DMA_OK;
}

enum HAL_DMA_RET_T hal_dma_sg_start(const struct HAL_DMA_DESC_T *desc, const struct HAL_DMA_CH_CFG_T *cfg)
{
    return hal_dma_sg_2d_start(desc, cfg, NULL, NULL);
}

enum HAL_DMA_RET_T hal_dma_start(const struct HAL_DMA_CH_CFG_T *cfg)
{
    enum HAL_DMA_RET_T ret;
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;

    inst = get_inst_from_chan(cfg->ch);
    hwch = get_hwch_from_chan(cfg->ch);

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < XDMA_NUMBER_CHANNELS, err_invalid_chan, inst, hwch);

    if (!chan_enabled[inst][hwch]) {
        return HAL_DMA_ERR_NOT_EN;
    }
    if (hal_dma_chan_busy_inst(inst, hwch)) {
        return HAL_DMA_ERR_BUSY;
    }

    ret = hal_dma_init_desc(&g_desc[inst][hwch], cfg, NULL, 1);
    if (ret != HAL_DMA_OK) {
        return ret;
    }

    ret = hal_dma_sg_start(&g_desc[inst][hwch], cfg);
    if (ret != HAL_DMA_OK) {
        return ret;
    }

    return HAL_DMA_OK;
}

static void hal_dma_open_inst(enum HAL_XDMA_INST_T inst)
{
    hal_cmu_xdma_clock_enable((uint32_t)xdma[inst]);

    xdma[inst]->DMAC_CFG = 0;
    xdma[inst]->DMAC_CFG |= XDMA_DMAC_EN;
    xdma[inst]->DMAC_COM_INTCLEAR = INT_MASK_ALL;

    for (int i = 0; i < chan_num[inst]; i++) {
        chan_enabled[inst][i] = false;
    }

    NVIC_SetVector(irq_type[inst], irq_entry[inst]);
    NVIC_SetPriority(irq_type[inst], IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(irq_type[inst]);
    NVIC_EnableIRQ(irq_type[inst]);

    xdma[inst]->DMAC_CFG |= XDMA_INT_EN | XDMA_DMAC_REQ_SYNC(REQ_SYNC_ALL);
    xdma[inst]->DMAC_COM_INTSTATUS_ENABLE |= INT_MASK_ALL;
    xdma[inst]->DMAC_COM_INTSIGNAL_ENABLE |= INT_MASK_ALL;
}

void hal_dma_open(void)
{
    enum HAL_XDMA_INST_T inst;

    if (xdma_opened) {
        return;
    }

    for (inst = HAL_XDMA_INST_0; inst < HAL_XDMA_INST_QTY; inst++) {
        hal_dma_open_inst(inst);
    }

    xdma_opened = true;
}

static void hal_dma_close_inst(enum HAL_XDMA_INST_T inst)
{
    NVIC_DisableIRQ(irq_type[inst]);
    //to do
}

void hal_dma_close(void)
{
    enum HAL_XDMA_INST_T inst;

    if (!xdma_opened) {
        return;
    }

    for (inst = 0; inst < HAL_XDMA_INST_QTY; inst++) {
        hal_dma_close_inst(inst);
    }

    xdma_opened = false;
}

uint32_t hal_dma_get_base_addr(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint32_t addr;

    inst = get_inst_from_chan(ch);
    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);

    addr = (uint32_t)(xdma[inst]);
    return addr;
}

uint8_t hal_dma_get_chan(enum HAL_DMA_PERIPH_T periph, enum HAL_DMA_GET_CHAN_T policy)
{
    uint8_t i, hwch;
    enum HAL_XDMA_INST_T inst;
    uint8_t got = HAL_DMA_CHAN_NONE;
    uint32_t lock;
    uint32_t start;
    uint32_t end;
    int ret;

    ASSERT(policy <= HAL_DMA_LOW_PRIO_ONLY, "Invalid DMA policy: %d", policy);

    if (periph == HAL_DMA_PERIPH_NULL) {
        return got;
    }

    if (HAL_DMA0_MEM <= periph && periph <= HAL_DMA3_MEM) {
        if (0) {
#ifdef XDMA1_BASE
        } else if (periph == HAL_DMA1_MEM) {
            inst = HAL_XDMA_INST_1;
#endif
#ifdef XDMA2_BASE
        } else if (periph == HAL_DMA2_MEM) {
            inst = HAL_XDMA_INST_2;
#endif
#ifdef XDMA3_BASE
        } else if (periph == HAL_DMA3_MEM) {
            inst = HAL_XDMA_INST_3;
#endif
        } else {
            inst = HAL_XDMA_INST_0;
        }
    } else {
        ret = get_index_from_periph(periph, &inst, &i);
        ASSERT(ret == 0, "Invalid DMA periph: %d", periph);
    }

    start = chan_start[inst];
    end = start + chan_num[inst];

    lock = int_lock();
    for (i = start; i < end; i++) {
        if (policy <= HAL_DMA_HIGH_PRIO) {
            hwch = i;
        } else {
            hwch = end - 1 - i;
            if (policy == HAL_DMA_LOW_PRIO_ONLY && (hwch + 2) < end) {
                break;
            }
        }
        if (!chan_enabled[inst][hwch] && !hal_dma_chan_busy_inst(inst, hwch)) {
            chan_enabled[inst][hwch] = true;
            got = generate_chan(inst, hwch);
            xdma[inst]->CH[hwch].INTCLEAR_L = INT_MASK_ALL;
            break;
        }
    }
    int_unlock(lock);

    return got;
}

bool hal_dma_chan_busy(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < chan_num[inst], err_invalid_chan, inst, hwch);

    return hal_dma_chan_busy_inst(inst, hwch);
}

bool hal_dma_busy(void)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint32_t start;
    uint32_t end;

    for (inst = HAL_XDMA_INST_0; inst < HAL_XDMA_INST_QTY; inst++) {
        start = chan_start[inst];
        end = start + chan_num[inst];
        for (hwch = start; hwch < end; hwch++) {
            if (hal_dma_chan_busy_inst(inst, hwch)) {
                return true;
            }
        }
    }

    return false;
}

void hal_dma_free_chan(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    if (ch == HAL_DMA_CHAN_NONE || chan_enabled[inst][hwch] == false) {
        return;
    }

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < XDMA_NUMBER_CHANNELS, err_invalid_chan, inst, hwch);
    ASSERT(chan_enabled[inst][hwch], "XDMA chan not enabled: inst=%u hwch=%u", inst, hwch);

    chan_enabled[inst][hwch] = false;

    hal_dma_cancel(ch);
}

void hal_dma_record_busy_chan(void)
{
#ifdef DMA_DEBUG
    enum HAL_XDMA_INST_T inst;
    int hwch;

    for (inst = HAL_XDMA_INST_0; inst < HAL_XDMA_INST_QTY; inst++) {
        debug_user_map[inst] = 0;
        for (hwch = chan_start[inst]; hwch < chan_num[inst]; hwch++) {
            if (hal_dma_chan_busy_inst(inst, hwch)) {
                debug_user_map[inst] |= (1 << hwch);
            }
        }
    }
#endif
}

void hal_dma_print_busy_chan(void)
{
#ifdef DMA_DEBUG
    enum HAL_XDMA_INST_T inst;
    int hwch;

    for (inst = HAL_XDMA_INST_0; inst < HAL_XDMA_INST_QTY; inst++) {
        for (hwch = chan_start[inst]; hwch < chan_num[inst]; hwch++) {
            if (debug_user_map[inst] & (1 << hwch)) {
                TRACE(0, "*** DMA CHAN BUSY: %u-%u %8X", inst, hwch, (uint32_t)chan_user[inst][hwch]);
            }
        }
    }
#endif
}

HAL_DMA_DELAY_FUNC hal_dma_set_delay_func(HAL_DMA_DELAY_FUNC new_func)
{
    HAL_DMA_DELAY_FUNC old_func = dma_delay;
    dma_delay = new_func;
    return old_func;
}

enum HAL_DMA_RET_T hal_dma_irq_run_chan(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < XDMA_NUMBER_CHANNELS, err_invalid_chan, inst, hwch);

    if ((xdma[inst]->DMAC_INTSTATUS & (1 << hwch)) == 0) {
        return HAL_DMA_ERR_NO_IRQ;
    }

    hal_dma_handle_chan_irq(inst, hwch);

    return HAL_DMA_OK;
}

#ifdef CORE_SLEEP_POWER_DOWN
void hal_dma_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_XDMA_INST_T inst;

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return;
    }

    for (inst = (enum HAL_XDMA_INST_T)0; inst < HAL_XDMA_INST_QTY; inst++) {
        saved_dma_regs[inst] = xdma[inst]->DMAC_CFG;
    }
}

void hal_dma_wakeup(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_XDMA_INST_T inst;

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return;
    }

    for (inst = (enum HAL_XDMA_INST_T)0; inst < HAL_XDMA_INST_QTY; inst++) {
        xdma[inst]->DMAC_CFG = saved_dma_regs[inst];
    }
}
#endif

void SRAM_TEXT_LOC hal_dma_get_cur_src_remain_and_addr(uint8_t ch, uint32_t *remain, uint32_t *src)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint32_t lock;
    uint32_t t_size;
    uint32_t size[2];
    uint32_t srcaddr[2];

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < XDMA_NUMBER_CHANNELS, err_invalid_chan, inst, hwch);

    lock = int_lock();
    size[0] = xdma[inst]->CH[hwch].STATUS_L;
    srcaddr[0] = xdma[inst]->CH[hwch].SAR_L;
    size[1] = xdma[inst]->CH[hwch].STATUS_L;
    srcaddr[1] = xdma[inst]->CH[hwch].SAR_L;
    int_unlock(lock);

    size[0] = GET_BITFIELD(size[0], XDMA_CMPLTD_BLK_TFR_SIZE);
    size[1] = GET_BITFIELD(size[1], XDMA_CMPLTD_BLK_TFR_SIZE);

    t_size = xdma[inst]->CH[hwch].BLOCK_TS;
    if (size[0] == size[1]) {
        *remain = t_size - size[0] + 1;
        *src = ADDR_DEV_TO_CPU(srcaddr[0]);
    } else {
        *remain = t_size - size[1] + 1;
        *src = ADDR_DEV_TO_CPU(srcaddr[1]);
    }

    return;
}

void hal_dma_tc_irq_enable(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint32_t lock;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < XDMA_NUMBER_CHANNELS, err_invalid_chan, inst, hwch);

    lock = int_lock();
    xdma[inst]->CH[hwch].CTL_H |= XDMA_IOC_BLKTFR;
    int_unlock(lock);
}

void hal_dma_tc_irq_disable(uint8_t ch)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint32_t lock;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < XDMA_NUMBER_CHANNELS, err_invalid_chan, inst, hwch);

    lock = int_lock();
    xdma[inst]->CH[hwch].CTL_H &= ~XDMA_IOC_BLKTFR;
    int_unlock(lock);
}

void hal_dma_set_burst_addr_inc(uint8_t ch, const struct HAL_DMA_BURST_ADDR_INC_T *inc)
{
    enum HAL_XDMA_INST_T inst;
    uint8_t hwch;
    uint32_t lock;

    inst = get_inst_from_chan(ch);
    hwch = get_hwch_from_chan(ch);

    ASSERT(inst < HAL_XDMA_INST_QTY, err_invalid_inst, inst);
    ASSERT(hwch < XDMA_NUMBER_CHANNELS, err_invalid_chan, inst, hwch);

    lock = int_lock();
    if (inc && inc->src_inc_en) {
        xdma[inst]->CH[hwch].CTL_L &= ~XDMA_SINC_DIS;
    } else {
        xdma[inst]->CH[hwch].CTL_L |= XDMA_SINC_DIS;
    }
    if (inc && inc->dst_inc_en) {
        xdma[inst]->CH[hwch].CTL_L &= ~XDMA_DINC_DIS;
    } else {
        xdma[inst]->CH[hwch].CTL_L |= XDMA_DINC_DIS;
    }
    int_unlock(lock);
}

void hal_dma_clear_burst_addr_inc(uint8_t ch)
{
    hal_dma_set_burst_addr_inc(ch, NULL);
}

void hal_dma_set_desc_burst_addr_inc(struct HAL_DMA_DESC_T *desc, const struct HAL_DMA_BURST_ADDR_INC_T *inc)
{
    if (inc && inc->src_inc_en) {
        desc->ctrl &= ~XDMA_SINC_DIS;
    } else {
        desc->ctrl |= XDMA_SINC_DIS;
    }
    if (inc && inc->dst_inc_en) {
        desc->ctrl &= ~XDMA_DINC_DIS;
    } else {
        desc->ctrl |= XDMA_DINC_DIS;
    }
}

void hal_dma_clear_desc_burst_addr_inc(struct HAL_DMA_DESC_T *desc)
{
    hal_dma_set_desc_burst_addr_inc(desc, NULL);
}

#endif
