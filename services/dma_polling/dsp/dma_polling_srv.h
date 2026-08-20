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
#ifndef __DMA_POLLING_SRV_H__
#define __DMA_POLLING_SRV_H__

#include "stdint.h"
#include "stdbool.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DMA_POLLING_ALGO_NAME_MAX   (16)
#define DMA_POLLING_ALGO_MAX_NUM    (4)

typedef void (*DMA_POLLING_ALGO_INIT_CALLBACK_T)(bool init);
typedef int32_t (*DMA_POLLING_ALGO_CFG_CALLBACK_T)(void *cfg, uint32_t len);
typedef int32_t (*DMA_POLLING_ALGO_PROC_CALLBACK_T)(void *buf, uint32_t len);

typedef struct {
    char name[DMA_POLLING_ALGO_NAME_MAX];
    uint32_t irq_period_ms;
    DMA_POLLING_ALGO_INIT_CALLBACK_T init;
    DMA_POLLING_ALGO_CFG_CALLBACK_T  cfg;
    DMA_POLLING_ALGO_PROC_CALLBACK_T proc;
} dma_polling_algo_t;

int32_t dma_polling_algo_register(const dma_polling_algo_t *algo);
int32_t dma_polling_algo_select(const char *name);
const dma_polling_algo_t *dma_polling_algo_get_current(void);

uint32_t dma_polling_srv_core_init(void);
int32_t  dma_polling_srv_open(void);
int32_t  dma_polling_srv_close(void);
uint32_t dma_polling_srv_deinit(void);
uint32_t dma_polling_srv_set_irq_ms(uint32_t irq_ms, uint32_t ch_num, uint32_t sample_rate, uint32_t sample_bytes);

#ifdef __cplusplus
}
#endif

#endif /* __DMA_POLLING_SRV_H__ */
