/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#ifndef __CHANNEL_SOUNDING_MEMEROY_H__
#define __CHANNEL_SOUNDING_MEMEROY_H__

#include "co_log.h"
#include "cobuf.h"

#ifdef __cplusplus
extern "C" {
#endif

#if CS_HEAP_DEBUG
#define CS_HEAP_LOG LOG_IMM
#else
#define CS_HEAP_LOG(...) ((void)0)
#endif

#define CS_MEMORY_ALLOCATE(allocator, name, size) \
    ({ uint8_t *tmp = (uint8_t *)allocator(size); CS_HEAP_LOG("%s: [%d] chsd %s malloc %p, %d bytes", __func__, __LINE__, name, tmp, size); tmp; })
#define CS_MEMORY_RECYCLE(recycler, name, buf) \
    do { CS_HEAP_LOG("%s: [%d] chsd %s free %p", __func__, __LINE__, name, buf); recycler(buf); } while(0)
#define CS_MEMORY_CAREFUL_RECYCLE(recycler, name, buf) \
    do { typeof(buf) _buf = (buf); if (_buf) { CS_MEMORY_RECYCLE(recycler, name, _buf); buf = NULL; } } while(0)

#define CS_CO_ALLOCATOR                 cobuf_malloc
#define CS_CO_RECYCLER                  cobuf_free

#define CS_PPB_ALLOCATOR                ppb_alloc
#define CS_PPB_AUTO_GROW_ALLOCATOR      ppb_auto_grow_alloc
#define CS_PPB_RECYCLER                 ppb_free

#define CS_MALLOC(size)                 CS_MEMORY_ALLOCATE(CS_CO_ALLOCATOR, "co", (size))
#define CS_FREE(buf)                    CS_MEMORY_RECYCLE(CS_CO_RECYCLER, "co", (buf))
#define CS_CAREFUL_FREE(buf)            CS_MEMORY_CAREFUL_RECYCLE(CS_CO_RECYCLER, "co", (buf))

#define CS_PPB_MALLOC(size)             CS_MEMORY_ALLOCATE(CS_PPB_ALLOCATOR, "ppb", (size))
#define CS_PPB_AUTO_GROW_MALLOC(size)   CS_MEMORY_ALLOCATE(CS_PPB_AUTO_GROW_ALLOCATOR, "ppb_auto_grow", (size))
#define CS_PPB_FREE(buf)                CS_MEMORY_RECYCLE(CS_PPB_RECYCLER, "ppb", (buf))
#define CS_PPB_CAREFUL_FREE(buf)        CS_MEMORY_CAREFUL_RECYCLE(CS_PPB_RECYCLER, "ppb", (buf))

#ifdef __cplusplus
}
#endif

#endif // __CHANNEL_SOUNDING_BUFFER_H__
