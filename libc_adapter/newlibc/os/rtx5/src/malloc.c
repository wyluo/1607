/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <malloc.h>
#include <stdint.h>
#include <string.h>
#include "rtx_lib.h"
#include "cmsis.h"

size_t __wrap__malloc_usable_size_r(struct _reent *reent, void *aptr)
{
    return 0;
}

void *__wrap__malloc_r(struct _reent *reent, size_t nbytes)
{
    void * ptr = NULL;
    uint32_t lock;

    if (nbytes == 0) {
        return NULL;
    }
    lock = int_lock();
    ptr = osRtxMemoryAlloc(osRtxInfo.mem.common, nbytes, 1U);
    int_unlock(lock);

    return ptr;
}

void *__wrap__memalign_r(struct _reent *reent, size_t align, size_t nbytes)
{
    void * ptr = NULL;
    uint32_t lock;

    if (nbytes == 0) {
        return NULL;
    }
    lock = int_lock();
    ptr = osRtxMemoryAlloc(osRtxInfo.mem.common, nbytes, 1U);
    int_unlock(lock);

    return ptr;
}

void *__wrap__realloc_r(struct _reent *reent, void *aptr, size_t nbytes)
{
    void * ptr = NULL;
    uint32_t lock;

    lock = int_lock();
    if (nbytes) {
        ptr = osRtxMemoryAlloc(osRtxInfo.mem.common, nbytes, 1U);
        if (ptr && aptr) {
            memcpy(ptr, aptr, nbytes);
            osRtxMemoryFree(osRtxInfo.mem.common, aptr);
        }
    } else {
        osRtxMemoryFree(osRtxInfo.mem.common, aptr);
    }
    int_unlock(lock);

    return ptr;
}

void *__wrap__calloc_r(struct _reent *reent, size_t nitems, size_t size)
{
    size_t real_size;
    void *ptr = NULL;
    uint32_t lock;

    if (nitems == 0 || size == 0) {
        return NULL;
    }
    lock = int_lock();
    real_size = (size_t)(nitems * size);
    ptr = osRtxMemoryAlloc(osRtxInfo.mem.common, real_size, 1U);
    if (ptr != NULL) {
        (void)memset(ptr, 0, real_size);
    }
    int_unlock(lock);

    return ptr;
}

void __wrap__free_r(struct _reent *reent, void *aptr)
{
    uint32_t lock;

    if (aptr == NULL) {
        return;
    }
    lock = int_lock();
    osRtxMemoryFree(osRtxInfo.mem.common, aptr);
    int_unlock(lock);
}

void *zalloc(size_t size)
{
    void *ptr = NULL;
    uint32_t lock;

    if (size == 0) {
        return NULL;
    }
    lock = int_lock();
    ptr = osRtxMemoryAlloc(osRtxInfo.mem.common, size, 1U);
    if (ptr != NULL) {
        (void)memset(ptr, 0, size);
    }
    int_unlock(lock);

    return ptr;
}

