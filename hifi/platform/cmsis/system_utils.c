/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include "cmsis.h"
#include "hal_cmu.h"
#include "cmsis_nvic.h"
#include "hal_location.h"
#include "hwtimer_list.h"

#if defined(RAM_EXTRA0_SIZE) && (RAM_EXTRA0_SIZE > 0)
extern uint32_t __ram_extra0_bss_start__[];
extern uint32_t __ram_extra0_bss_end__[];
#endif

uint32_t get_msb_pos(uint32_t val)
{
    int i;

    for (i = 31; i >= 0; i--) {
        if (val & (1 << i)) {
            break;
        }
    }
    if (i < 0) {
        i = 32;
    }
    return i;
}

uint32_t get_lsb_pos(uint32_t val)
{
    int i;

    for (i = 0; i < 32; i++) {
        if (val & (1 << i)) {
            break;
        }
    }
    return i;
}

uint32_t integer_sqrt(uint32_t val)
{
    unsigned int msb;
    unsigned int x;
    unsigned int y;

    if (val == 0) {
        return 0;
    }

    for (msb = 31; msb > 0; msb--) {
        if (val & (1 << msb)) {
            break;
        }
    }

    x = ((1 << msb) + 1) / 2;

    while (1) {
        y = (x + val / x) / 2;
        if (y >= x) {
            break;
        }
        x = y;
    }

    return x;
}

uint32_t integer_sqrt_nearest(uint32_t val)
{
    unsigned int s;

    s = integer_sqrt(val * 4);
    return (s + 1) / 2;
}

void system_subsys_init(void)
{
    NVIC_InitVectors();

#if defined(RAM_EXTRA0_SIZE) && (RAM_EXTRA0_SIZE > 0)
    for (uint32_t *dst = __ram_extra0_bss_start__; dst < __ram_extra0_bss_end__; dst++) {
        *dst = 0;
    }
#endif

    hal_cmu_subsys_setup();
}

void __bss_init(uint32_t *table_start, uint32_t *table_end)
{
    uint32_t *zero_table_start__, *dst, *bss_start__, *bss_end__;

    for (zero_table_start__ = table_start; zero_table_start__ < table_end; zero_table_start__+=2) {
        bss_start__ = (uint32_t *)*(zero_table_start__);
        bss_end__ = (uint32_t *)*(zero_table_start__ + 1);
        for (dst = bss_start__; dst < bss_end__; dst++) {
            *dst = 0;
        }
    }
}

#include "system_subsys.h"

extern uint32_t _memmap_mem_iram0_start[];
extern uint32_t _memmap_mem_iram0_end[];

extern uint32_t _memmap_mem_dram0_start[];
extern uint32_t _memmap_mem_dram0_end[];

extern uint32_t _memmap_mem_sram_start[];
extern uint32_t _memmap_mem_sram_end[];

extern uint32_t _data_start[];
extern uint32_t _data_end[];

#define SUBSYS_IMAGE_DESC_VERSION               0

#ifdef SUBSYS_FLASH_BOOT
#define RESET_HANDLER_LOC_SUBSYS                __attribute__((section(".boot_loader")))
#else // !SUBSYS_FLASH_BOOT
#define RESET_HANDLER_LOC_SUBSYS                __attribute__((section(".reset_handler_subsys")))
#define IMG_DESC_LOC                            __attribute__((section(".img_desc_subsys")))
#define CODE_SEG_MAP_LOC                        __attribute__((section(".code_seg_map")))

IMG_DESC_LOC
const struct SUBSYS_IMAGE_DESC_T subsys_image_desc = {
    .version = SUBSYS_IMAGE_DESC_VERSION,
};

#ifdef SUBSYS_IMAGE_SEGMENT
CODE_SEG_MAP_LOC
const struct CODE_SEG_MAP_ITEM_T code_seg_map[] = {
     {
        .exec_addr = (uint32_t)_memmap_mem_iram0_start,
        .load_offset = (uint32_t)_memmap_mem_iram0_end,
        .size = (uint32_t)2,
    },
         {
        .exec_addr = (uint32_t)_memmap_mem_dram0_start,
        .load_offset = (uint32_t)_memmap_mem_dram0_end,
        .size = (uint32_t)2,
    },
         {
        .exec_addr = (uint32_t)_memmap_mem_sram_start,
        .load_offset = (uint32_t)_memmap_mem_sram_end,
        .size = (uint32_t)2,
    },
};

extern uint32_t __code_seg_map_start[];
extern uint32_t __code_seg_map_end[];
extern uint32_t __code_seg_map_offset[];

SUBSYS_SEGMENT_LOC
const struct SUBSYS_SEGMENT code_seg = {
    .seg_name = ".code_seg_map",

};

#endif // SUBSYS_IMAGE_SEGMENT
#endif // !SUBSYS_FLASH_BOOT
