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

#ifndef __METAL_ALLOC__H__
#error "Include metal/alloc.h instead of metal/cmsis/alloc.h"
#endif

#ifndef __METAL_CMSIS_ALLOC_H__
#define __METAL_CMSIS_ALLOC_H__

#include <metal/log.h>

#ifdef __cplusplus
extern "C" {
#endif

extern void *__cmsis_metal_allocate_memory(unsigned int size);
extern void __cmsis_metal_free_memory(void *ptr);

static inline void *metal_allocate_memory(unsigned int size)
{
    void *alloc_ptr = __cmsis_metal_allocate_memory(size);

    if (alloc_ptr) {
        metal_dbg("alloc allocate memory success size/0x%x addr/%p",
                    size, alloc_ptr);
    } else {
        metal_warn("alloc allocate memory failed size/0x%x", size);
    }
    return alloc_ptr;
}

static inline void metal_free_memory(void *ptr)
{
    if (ptr) {
        metal_dbg("alloc try free memory addr/%p",ptr);
        __cmsis_metal_free_memory(ptr);
    } else {
        metal_err("alloc try free memory addr/%p", ptr);
    }
}

#ifdef __cplusplus
}
#endif

#endif /* __METAL_CMSIS_ALLOC_H__ */
