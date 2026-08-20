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
#include <stddef.h>
#include "hal_trace.h"
#include "dma_polling_algo.h"
#include "dma_polling_demo.h"
#include "dma_polling_anc.h"
#include <string.h>

#ifdef DMA_POLLING_ON_DSP

int32_t dma_polling_algo_user_init(void)
{

    DMA_CUR_REGISTER_CB()(true);

    return 0;
}
#else
int32_t dma_polling_algo_user_init(void)
{
    return 0;
}
#endif
