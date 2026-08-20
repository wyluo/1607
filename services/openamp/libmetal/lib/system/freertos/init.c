/*
 * Copyright (c) 2016, Xilinx Inc. and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * @file	freertos/init.c
 * @brief	FreeRTOS libmetal initialization.
 */

#define METAL_INTERNAL

#include <metal/sys.h>
#include <metal/utilities.h>
#include <metal/device.h>
#include "heap_api.h"

struct metal_state _metal;

#define METAL_HEAP_SIZE (16 * 1024)

static uint32_t metal_heap[METAL_HEAP_SIZE / sizeof(uint32_t)];

static heap_handle_t metal_heap_handle;

int metal_sys_init(const struct metal_init_params *params)
{
    metal_heap_handle = heap_register(metal_heap, METAL_HEAP_SIZE);

	metal_unused(params);
	metal_bus_register(&metal_generic_bus);
	return 0;
}

void metal_sys_finish(void)
{
	metal_bus_unregister(&metal_generic_bus);
}


void *metal_heap_malloc(size_t size)
{
    return multi_heap_malloc(metal_heap_handle, size);
}

void metal_heap_free(void *p)
{
    return multi_heap_free(metal_heap_handle, p);
}

