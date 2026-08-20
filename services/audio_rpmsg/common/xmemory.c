/*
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
 * Date: 2024-01-22
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "heap_api.h"

#ifndef XMEMORY_HEAP_SIZE
#define XMEMORY_HEAP_SIZE (64 * 1024)
#endif

static uint8_t g_xmemory_array[XMEMORY_HEAP_SIZE] __attribute__((aligned(4)));
static multi_heap_handle_t g_heap = NULL;

int xmemory_init(void)
{
    g_heap = heap_register(g_xmemory_array, sizeof(g_xmemory_array));
    if (!g_heap) {
        return -1;
    }
    return 0;
}

void xmemory_uninit(void)
{
    if (g_heap) {
        g_heap = NULL;
    }
}

void *xmemory_malloc(int size)
{
    if (g_heap) {
        return heap_malloc(g_heap, size);
    }
    return NULL;
}

void *xmemory_calloc(size_t nmemb, size_t size)
{
    if (nmemb == 0 || size == 0) {
        return NULL;
    }
    void *p = xmemory_malloc(nmemb * size);
    if (p) {
        memset(p, 0, nmemb * size);
    }
    return p;
}

void xmemory_free(void *p)
{
    if (p && g_heap) {
        heap_free(g_heap, p);
    }
}
