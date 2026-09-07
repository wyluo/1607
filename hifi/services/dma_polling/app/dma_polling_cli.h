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
#ifndef __DMA_POLLING_CLI_H__
#define __DMA_POLLING_CLI_H__

#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

int dma_polling_init_sample_blocks(uint32_t id, uint32_t sample_blocks);
int dma_polling_init_ms(uint32_t id, uint32_t irq_ms);
int dma_polling_set_irq_ms(uint32_t irq_ms);
int dma_polling_open(void);
int dma_polling_close(void);
int dma_polling_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* __DMA_POLLING_CLI_H__ */
