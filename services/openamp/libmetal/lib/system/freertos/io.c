/*
 * Copyright (c) 2017, Xilinx Inc. and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/*
 * @file	freertos/io.c
 * @brief	FreeRTOS libmetal io operations
 */

#define METAL_INTERNAL
#include <metal/io.h>

void metal_sys_io_mem_map(struct metal_io_region *io)
{
    unsigned long p;
    size_t psize;
    void *va;

    va = io->virt;
    psize = io->size;
    if (psize) {
        if (psize >> io->page_shift)
            psize = (size_t)1 << io->page_shift;
        for (p = 0; p <= (io->size >> io->page_shift); p++) {
            metal_machine_io_mem_map(va, io->physmap[p], psize, io->mem_flags);
            va += psize;
        }
    }
}
/*
 * Copyright (c) 2018, Pinecone Inc. and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <metal/cache.h>
#include <metal/io.h>

static uint64_t metal_io_read_(struct metal_io_region *io, unsigned long offset, memory_order order, int width)
{
    uint64_t value = 0;

    metal_io_block_read(io, offset, &value, width);
    return value;
}

static void metal_io_write_(struct metal_io_region *io, unsigned long offset, uint64_t value, memory_order order, int width)
{
    metal_io_block_write(io, offset, &value, width);
}

static int metal_io_block_read_(struct metal_io_region *io, unsigned long offset, void *restrict dst, memory_order order, int len)
{
    uint32_t va = (uint32_t)metal_io_virt(io, offset);
    uint32_t nc_va = va;
#if defined(PSRAMUHS_BASE)
    if ((va > PSRAMUHS_BASE) && (va < (PSRAMUHS_BASE + PSRAMUHS_SIZE))){
        nc_va = (uint32_t)PSRAMUHS_C_TO_NC(va);
    }
    // TRACE(0,"%s va:%p nc_va:%p len:%d",__func__,va,nc_va,len);
#endif
    metal_cache_invalidate((void *)va, len);

    uint8_t *dst_ptr = (uint8_t *)dst;
    uint8_t *nc_va_ptr = (uint8_t *)nc_va;

    for (size_t i = 0; i < len; i++)
    {
        *dst_ptr = *nc_va_ptr;
        dst_ptr++;
        nc_va_ptr++;
    }
    return len;
}

static int metal_io_block_write_(struct metal_io_region *io, unsigned long offset, const void *restrict src, memory_order order, int len)
{
    uint32_t va = (uint32_t)metal_io_virt(io, offset);
    uint32_t nc_va = va;
#if defined(PSRAMUHS_BASE)
    if ((va > PSRAMUHS_BASE) && (va < (PSRAMUHS_BASE + PSRAMUHS_SIZE))){
        nc_va = (uint32_t)PSRAMUHS_C_TO_NC(va);
    }
    // TRACE(0,"%s va:%p nc_va:%p len:%d",__func__,va,nc_va,len);
#endif
    uint8_t *src_ptr = (uint8_t *)src;
    uint8_t *nc_va_ptr = (uint8_t *)nc_va;

    for (size_t i = 0; i < len; i++)
    {
        *nc_va_ptr = *src_ptr;
        nc_va_ptr++;
        src_ptr++;
    }
    metal_cache_flush((void *)va, len);

    return len;
}

static void metal_io_block_set_(struct metal_io_region *io, unsigned long offset, unsigned char value, memory_order order, int len)
{
    uint32_t va = (uint32_t)metal_io_virt(io, offset);
    uint32_t nc_va = va;
#if defined(PSRAMUHS_BASE)
    if ((va > PSRAMUHS_BASE) && (va < (PSRAMUHS_BASE + PSRAMUHS_SIZE))){
        nc_va = (uint32_t)PSRAMUHS_C_TO_NC(va);
    }
    // TRACE(0,"%s va:%p nc_va:%p len:%d",__func__,va,nc_va,len);
#endif
    uint8_t *nc_va_ptr = (uint8_t *)nc_va;

    for (size_t i = 0; i < len; i++)
    {
        *nc_va_ptr = value;
        nc_va_ptr++;
    }
    metal_cache_flush((void *)va, len);
}

static void metal_io_close_(struct metal_io_region *io)
{
}

static uintptr_t up_addrenv_va_to_pa(void *va)
{
    return (uintptr_t)va;
}

static void *up_addrenv_pa_to_va(uintptr_t pa)
{
    return (void *)pa;
}

static metal_phys_addr_t metal_io_offset_to_phys_(struct metal_io_region *io, unsigned long offset)
{
    return up_addrenv_va_to_pa((char *)io->virt + offset);
}

static unsigned long metal_io_phys_to_offset_(struct metal_io_region *io, metal_phys_addr_t phys)
{
    return (char *)up_addrenv_pa_to_va(phys) - (char *)io->virt;
}

static metal_phys_addr_t metal_io_phys_start_;

static struct metal_io_region metal_io_region_ = {
    .virt = NULL,
    .physmap = &metal_io_phys_start_,
    .size = (size_t)-1,
    .page_shift = sizeof(metal_phys_addr_t) * CHAR_BIT,
    .page_mask = (metal_phys_addr_t)-1,
    .mem_flags = 0,
    .ops = {
        .read = metal_io_read_,
        .write = metal_io_write_,
        .block_read = metal_io_block_read_,
        .block_write = metal_io_block_write_,
        .block_set = metal_io_block_set_,
        .close = metal_io_close_,
        .offset_to_phys = metal_io_offset_to_phys_,
        .phys_to_offset = metal_io_phys_to_offset_,
    },
};

struct metal_io_ops *metal_io_get_ops(void)
{
    return &metal_io_region_.ops;
}

struct metal_io_region *metal_io_get_region(void)
{
    return &metal_io_region_;
}
