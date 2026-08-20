/*
 * Copyright (c) 2016, Xilinx Inc. and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * @file	freertos/zynqmp_r5/sys.c
 * @brief	machine specific system primitives implementation.
 */

#include <metal/compiler.h>
#include <metal/io.h>
#include <metal/sys.h>
#include <stdint.h>
#include "cmsis.h"
#include "hal_cache.h"

#define MPU_REGION_SIZE_MIN 0x20

void sys_irq_restore_enable(unsigned int flags)
{
	int_unlock_global(flags);
}

unsigned int sys_irq_save_disable(void)
{
	uint32_t flags = int_lock_global();
	return flags;
}

void metal_machine_cache_flush(void *addr, unsigned int len)
{
//     if (!addr && !len)
//         hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);
//     else
// #if defined(__ARM_ARCH_ISA_ARM)
//         L1C_CleanInvalidateCacheRange(1, (uint32_t)addr, (uint32_t)addr+len);
// #else
//         hal_cache_sync(HAL_CACHE_ID_D_CACHE, addr, len);
// #endif
}

void metal_machine_cache_invalidate(void *addr, unsigned int len)
{
//     if (!addr && !len)
//         hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);
//     else
// #if defined(__ARM_ARCH_ISA_ARM)
//         L1C_CleanInvalidateCacheRange(0, (uint32_t)addr, (uint32_t)addr+len);
// #else
//         hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, len);
// #endif
}

/**
 * @brief poll function until some event happens
 */
void metal_weak metal_generic_default_poll(void)
{
	metal_asm volatile("wfi");
}

void *metal_machine_io_mem_map(void *va, metal_phys_addr_t pa,
			       size_t size, unsigned int flags)
{
#if 0
	size_t rsize = MPU_REGION_SIZE_MIN;
	metal_phys_addr_t base_pa;

	if (!flags)
		return va;
	while (1) {
		if (rsize < size) {
			rsize <<= 1;
			continue;
		} else {
			base_pa = pa & ~(rsize - 1);
			if ((base_pa + rsize) < (pa + size)) {
				rsize <<= 1;
				continue;
			}
			break;
		}
	}
	/* Xil_SetMPURegion(base_pa, rsize, flags); */
#endif
	return va;
}
