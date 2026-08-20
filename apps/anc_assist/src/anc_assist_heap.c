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
#include "hal_trace.h"
#include "heap_api.h"
#include "anc_assist_heap.h"
#include "app_anc_assist_comm.h"

// The extra 512 bytes are reserved to support multi-heap (EXT_HEAP_ENABLE_MULTI_HEAP)
#define HEAP_FIFO_BUFFER_SIZE (ASSIST_QUEUE_BUF_PCM_NUM * sizeof(float) * VOICE_ASSIST_CH_NUM + 512 + sizeof(anc_assist_fifo_t))

#ifndef USE_AON_HEAP
#define EXT_HEAP_ENABLE_MULTI_HEAP
#define HEAP_BUFF_SIZE HEAP_FIFO_BUFFER_SIZE
#include "ext_heap.h"
static ALIGNED(4) uint8_t anc_assist_heap_buff[HEAP_BUFF_SIZE];
#endif

int anc_assist_heap_init(void)
{
#ifndef USE_AON_HEAP
    ext_heap_init(anc_assist_heap_buff);
#else
    aon_mbx_heap_init();
#endif

    return 0;
}

void *anc_assist_heap_malloc(size_t size)
{
    void *ptr;
#ifndef USE_AON_HEAP
    ptr = ext_malloc(size);
#else
    ptr = aon_mbx_heap_malloc(size);
#endif

    return ptr;
}

void *anc_assist_heap_callloc(size_t nmemb, size_t size)
{
    void *ptr;
#ifndef USE_AON_HEAP
    ptr = ext_calloc(nmemb, size);
#else
    ptr = aon_mbx_heap_calloc(nmemb, size);
#endif

    return ptr;
}

void anc_assist_heap_free(void *p)
{

}
