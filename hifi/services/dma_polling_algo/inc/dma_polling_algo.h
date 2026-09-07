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
#ifndef __DMA_POLLING_ALGO_H__
#define __DMA_POLLING_ALGO_H__

#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>
#define DMA_POLLING_CONCAT2(a,b)        a##b
#define DMA_POLLING_CONCAT(a,b)         DMA_POLLING_CONCAT2(a,b)

#define DMA_POLLING_STRINGIFY2(x)       #x
#define DMA_POLLING_STRINGIFY(x)        DMA_POLLING_STRINGIFY2(x)

#define DMA_POLLING_ALGO_DECLARE(name) \
    int32_t DMA_POLLING_CONCAT(dma_polling_algo_, DMA_POLLING_CONCAT(name, _register_cb))(bool en)

#define DMA_POLLING_ALGO_REGISTER(name) \
    DMA_POLLING_ALGO_DECLARE(name)

#define DMA_POLLING_ALGO_FUNC(name)     DMA_POLLING_CONCAT(dma_polling_algo_, DMA_POLLING_CONCAT(name, _register_cb))

#define DMA_POLLING_SELECTED(name)      DMA_POLLING_CONCAT(DMA_POLLING_ALGO_, name)
#define DMA_POLLING_CHECK(x)            x

#define DMA_CUR_REGISTER_CB()     DMA_POLLING_ALGO_FUNC(DMA_POLLING_ALGO)

int32_t dma_polling_algo_user_init(void);

#ifdef __cplusplus
}
#endif

#endif
