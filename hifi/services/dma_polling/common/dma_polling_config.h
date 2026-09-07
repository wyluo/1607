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
#ifndef __DMA_POLLING_CONFIG_H__
#define __DMA_POLLING_CONFIG_H__

#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    DAP_STATUS_INIT,
    DAP_STATUS_OPEN,
    DAP_STATUS_GET,
    DAP_STATUS_SEND,
    DAP_STATUS_RECV,
    DAP_STATUS_CLOSE,
    DAP_STATUS_DEINIT,

    DAP_STATUS_QTY
} DAP_STATUS_T;

typedef enum {
    MIC_FF = 0,
    MIC_FF_L,
    MIC_FF_R,
    MIC_FF1_L,
    MIC_FF1_R,
    MIC_FB,
    MIC_FB_L,
    MIC_FB_R,
    MIC_TALK,
    MIC_TALK_L,
    MIC_TALK_R,
    MIC_REF,
    MIC_REF_L,
    MIC_REF_R,
    MIC_QTY
} MIC_CHANNEL_INDEX_E;

typedef struct {
    DAP_STATUS_T status;
    uint8_t  *data_ptr;
    uint32_t data_size;
    uint32_t dma_reg_ptr;
    uint32_t dma_irq_ms;
    uint32_t sample_rate;
    uint32_t channel_map;
    uint32_t channel_num;
    uint32_t sample_bytes;
    uint32_t sample_blocks;
    uint32_t algo_name;
    uint8_t  mic_index[MIC_QTY];
} dma_polling_cmd_t;

#ifdef __cplusplus
}
#endif

#endif /* __DMA_POLLING_CONFIG_H__ */
