/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

#if !(defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_SENS) || \
    (defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)))

/***************************************************************************
 * Header Files
 ****************************************************************************/
#include <string.h>

#include "cmsis.h"
#include "cmsis_nvic.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "dsp_loader.h"

#ifndef BTH_AS_MAIN_MCU
#include "hal_cache.h"
#endif
#include "hal_cmu.h"
#include "hal_psc.h"
#include "hal_rmt_ipc.h"
#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "hal_timer.h"

#include "plat_addr_map.h"

#include "rx_dsp_hifi4_trc.h"

#if defined(SUBSYS_CUSTOMIZED_COPY)
#include "system_subsys.h"
#endif

#include "tool_msg.h"

/***************************************************************************
 * Prototype Declaration
 ****************************************************************************/
#ifdef DSP_COMBINE_BIN
extern uint32_t __dsp_hifi4_code_start_flash[];
extern uint32_t __dsp_hifi4_code_end_flash[];
#endif

/***************************************************************************
 * Private Type
 ****************************************************************************/
struct dsp_memory_map_t {
    uint32_t reset_vector_addr;
    uint32_t iram_start;
    uint32_t iram_end;
    uint32_t dram_start;
    uint32_t dram_end;
    uint32_t sram_start;
    uint32_t sram_end;
    uint32_t srom_start;
    uint32_t srom_end;
};

struct dsp_segments_info_t {
    uint32_t start_addr;
    uint32_t end_addr;
    uint32_t store_addr;
};

struct dsp_binary_struct_t {
    struct boot_hdr_t hdr;
    struct dsp_memory_map_t memory_map;
    struct dsp_segments_info_t segments_info[0];
};

/***************************************************************************
 * Private Data
 ****************************************************************************/
static bool dsp_hifi4_inited = false;
static uint32_t dsp_load_base = 0;

/***************************************************************************
 * Private Function
 ****************************************************************************/
static void dsp_wdt_irq_handler(void)
{
    TRACE(0, "%s", __func__);
    NVIC_ClearPendingIRQ(DSP_WDT_IRQn);
    NVIC_DisableIRQ(DSP_WDT_IRQn);
}

static void dsp_wdt_start(void)
{
    NVIC_SetVector(DSP_WDT_IRQn, (uint32_t)dsp_wdt_irq_handler);
    NVIC_SetPriority(DSP_WDT_IRQn, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ(DSP_WDT_IRQn);
    NVIC_EnableIRQ(DSP_WDT_IRQn);;
}

static int dsp_load_code(uint32_t load_base)
{
#if !defined(DSP_BOOT_FROM_PSRAM) && !defined(DSP_BOOT_FROM_SRAM)
    int use_manual_copy = 1;
    uint32_t segment_index = 0;
    POSSIBLY_UNUSED uint32_t *dst = NULL, *src = NULL;
    uint32_t *dst_start = NULL, *dst_end = NULL, *src_start = NULL;
    struct dsp_binary_struct_t *dsp_boot_struct = NULL;
    struct dsp_segments_info_t *segments_loader = NULL;

#ifdef DSP_HIFI4_ADDR_CPU_TO_DEV
    uint32_t *old_dst_end = NULL;
    uint32_t *old_dst_start = NULL;
    uint32_t *last_dst_start = NULL;
#endif

    dsp_boot_struct = (struct dsp_binary_struct_t *)load_base;
    segments_loader = dsp_boot_struct->segments_info;

    for(; ; segment_index++) {
        /**
         * TODO: In the old procedure, we use start_addr, end_addr, and store_addr
         * to ensure the segment end, but it's not safe.
         */
        if (segments_loader[segment_index].start_addr == 0 ||
            segments_loader[segment_index].end_addr == 0 ||
            segments_loader[segment_index].store_addr == 0) {
            break;
        }

        dst_end   = (uint32_t *)segments_loader[segment_index].end_addr;
        dst_start = (uint32_t *)segments_loader[segment_index].start_addr;
        src_start = (uint32_t *)(load_base + (segments_loader[segment_index].store_addr -
                                 dsp_boot_struct->memory_map.srom_start));

        TRACE(0, "start_addr:%p end_addr:%p store_addr:%08x @:%p",
              dst_start, dst_end, segments_loader[segment_index].store_addr, src_start);

        if (dst_start > dst_end) {
            /**
             * COMMENT: Catch segment infomation fault, so we return an error code.
             */
            return -10;
        } else if (dst_start == dst_end) {
            /**
             * COMMENT: This segment is empty; therefore, skip loading it.
             */
            continue;
        }

#ifdef DSP_HIFI4_ADDR_CPU_TO_DEV
        old_dst_end = dst_end;
        old_dst_start = dst_start;
        dst_end = (uint32_t *)dsp_hifi4_addr_cpu_to_dev((uint32_t)dst_end);
        dst_start = (uint32_t *)dsp_hifi4_addr_cpu_to_dev((uint32_t)dst_start);
        /**
         * COMMENT: Compare variables to reduce debug trace output.
         */
        if ((uint32_t)dst_start - (uint32_t)last_dst_start >= 0x00100000) {
            TRACE(0, "dst_start: (%08x => %08x) end: (%08x => %08x)",
                  (uint32_t)old_dst_start, (uint32_t)dst_start,
                  (uint32_t)old_dst_end, (uint32_t)dst_end);
        }
        last_dst_start = dst_start;
#endif

#ifdef SUBSYS_CUSTOMIZED_COPY
        use_manual_copy =
            subsys_customized_copy((void *)dst_start, (void *)src_start,
                                   (dst_end - dst_start) * sizeof(uint32_t));
#endif
        if (use_manual_copy) {
            /**
             * TODO: When unaligned access is disabled, such operations may generate
             * a processor fault.
             */
            memcpy((void *)dst_start, (void *)src_start,
                   (dst_end - dst_start) * sizeof(uint32_t));
#ifdef DSP_MEM_CHECK
            __DSB();
            for (dst = dst_start, src = src_start; dst < dst_end; dst++, src++) {
                if (*dst != *src){
                    TRACE(0, "%p != %p %08x/%08x", dst, src, *dst, *src);
                    return -11;
                }
            }
#endif
        }
    }
#ifndef BTH_AS_MAIN_MCU
    // TODO: selectively sync cache instead of syncing all to ensure consistency
    hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);
#endif
#endif
    return 0;
}

static int dsp_ipc_update(struct dsp_binary_struct_t *dsp_boot_struct)
{
    int ret = 0;
#if defined(CHIP_BEST1600) || defined(CHIP_BEST1603)
    void *peer_loc = NULL;
    void *local_loc = NULL;
    uint32_t ipc_mailbox_start = 0;

    ipc_mailbox_start  = dsp_boot_struct->memory_map.dram_end - HIFI4_MAILBOX_SIZE;
#if defined(DSP_HIFI4_TRC_TO_MCU) && defined(RMT_TRC_IN_MSG_CHAN)
    ipc_mailbox_start += sizeof(struct HAL_RMT_IPC_CFG_T *) * 2;
#endif
#ifdef DSP_HIFI4_ADDR_CPU_TO_DEV
    ipc_mailbox_start  = dsp_hifi4_addr_cpu_to_dev(ipc_mailbox_start);
#endif

    *(volatile uint32_t *)(ipc_mailbox_start) = dsp_boot_struct->memory_map.dram_end;

#ifdef BTH_AS_MAIN_MCU
    peer_loc  = (void *)(ipc_mailbox_start);
    local_loc = (void *)(ipc_mailbox_start + sizeof(struct HAL_RMT_IPC_CFG_T *));
#else
    peer_loc  = (void *)(ipc_mailbox_start + sizeof(struct HAL_RMT_IPC_CFG_T *));
    local_loc = (void *)(ipc_mailbox_start);
#endif

    ret = hal_rmt_ipc_update_cfg_loc(HAL_RMT_IPC_CORE_SYS_HIFIC0, peer_loc, local_loc);
    if (ret) {
        TRACE(0, "ipc update cfg loc failed/%d", ret);
        return -20;
    }
#endif
    return ret;
}

static int dsp_check_and_startup(uint32_t load_base, uint32_t load_size)
{
    int ret = 0;
    struct dsp_binary_struct_t *dsp_boot_struct = NULL;

    dsp_boot_struct = (struct dsp_binary_struct_t *)load_base;

    TRACE(0, "binary_struct ver:%04x ", dsp_boot_struct->hdr.version);
    TRACE(0, "hifi reset vector addr:0x%x ", dsp_boot_struct->memory_map.reset_vector_addr);
    TRACE(0, "iram:%08x~%08x dram:%08x~%08x sram:%08x~%08x srom:%08x~%08x",
          dsp_boot_struct->memory_map.iram_start, dsp_boot_struct->memory_map.iram_end,
          dsp_boot_struct->memory_map.dram_start, dsp_boot_struct->memory_map.dram_end,
          dsp_boot_struct->memory_map.sram_start, dsp_boot_struct->memory_map.sram_end,
          dsp_boot_struct->memory_map.srom_start, dsp_boot_struct->memory_map.srom_end);

#if (HIFI4_ITCM_SIZE > 0)
    ASSERT(dsp_boot_struct->memory_map.iram_start == HIFI4_ITCM_BASE, \
            "%s: Bad itcm s-addr=0x%X", __func__, HIFI4_ITCM_BASE);
    ASSERT(dsp_boot_struct->memory_map.iram_end == (HIFI4_ITCM_BASE + HIFI4_ITCM_SIZE), \
            "%s: Bad itcm e-addr=0x%X", __func__, (HIFI4_ITCM_BASE + HIFI4_ITCM_SIZE));
#endif
#if (HIFI4_DTCM_SIZE > 0)
    ASSERT(dsp_boot_struct->memory_map.dram_start == HIFI4_DTCM_BASE, \
            "%s: Bad dtcm s-addr=0x%X", __func__, HIFI4_DTCM_BASE);
    ASSERT(dsp_boot_struct->memory_map.dram_end == (HIFI4_DTCM_BASE + HIFI4_DTCM_SIZE), \
            "%s: Bad dtcm e-addr=0x%X", __func__, (HIFI4_DTCM_BASE + HIFI4_DTCM_SIZE));
#endif
#if(HIFI4_SYS_RAM_SIZE > 0)
    ASSERT(dsp_boot_struct->memory_map.sram_start == HIFI4_SYS_RAM_BASE, \
            "%s: Bad sram s-addr=0x%X", __func__, HIFI4_SYS_RAM_BASE);
    ASSERT(dsp_boot_struct->memory_map.sram_end == (HIFI4_SYS_RAM_BASE + HIFI4_SYS_RAM_SIZE), \
            "%s: Bad sram e-addr=0x%X", __func__, (HIFI4_SYS_RAM_BASE + HIFI4_SYS_RAM_SIZE));
#endif

    dsp_load_base = load_base;

    hal_cmu_dsp_cpu_reset_clear(dsp_boot_struct->memory_map.reset_vector_addr);

#ifdef RTOS
    osDelay(2);
#else
    hal_sys_timer_delay_us(2000);
#endif

    ret = dsp_load_code(load_base);
    if (ret) {
        goto __exit_dsp_check_and_startup;
    }

    ret = dsp_ipc_update(dsp_boot_struct);
    if (ret) {
        goto __exit_dsp_check_and_startup;
    }

    hal_cmu_dsp_start_cpu();

    dsp_wdt_start();

#ifdef DSP_HIFI4_TRC_TO_MCU
    dsp_hifi4_trace_server_open();
#endif

__exit_dsp_check_and_startup:
    return ret;
}

static int dsp_preload_bin(uint32_t *code_start_addr, uint32_t *code_size)
{
    uint8_t *src = NULL;
    uint8_t *dst = NULL;
    uint32_t load_size = 0;

#if defined(DSP_COMBINE_BIN)
    src = (uint8_t *)__dsp_hifi4_code_start_flash;
#elif defined(DSP_BIN_BASE)
    src = (uint8_t *)DSP_BIN_BASE;
#endif

#if defined(DSP_COMBINE_BIN)
    load_size = (uint32_t)__dsp_hifi4_code_end_flash - (uint32_t)__dsp_hifi4_code_start_flash;
#endif

#if defined(DSP_BOOT_FROM_PSRAM) || defined(DSP_BOOT_FROM_SRAM)
    if (load_size == 0) {
        load_size = HIFI4_PSRAM_SIZE;
    } else if (load_size > HIFI4_PSRAM_SIZE) {
        ASSERT(0, "dsp binary file load size overflow dsp psram size");
    }

    dst = (uint8_t *)HIFI4_PSRAM_BASE;

    memcpy(dst, src, load_size);

    /**
     * ATTENTION: load size must be aligned to the cache line boundary
     */
    hal_cache_sync(HAL_CACHE_ID_D_CACHE, (uint32_t)dst, load_size);
#else
    dst = src;
#endif

    *code_start_addr = (uint32_t)dst;
    *code_size = load_size;

    return 0;
}

static int dsp_powerup(void)
{
    hal_psc_sys_dsp_enable();
    hal_cmu_dsp_clock_enable();
    hal_cmu_dsp_reset_clear();

    return 0;
}

static int dsp_shutdown(void)
{
#ifdef DSP_HIFI4_TRC_TO_MCU
    dsp_hifi4_trace_server_close();
#endif

    hal_cmu_dsp_reset_set();
    hal_cmu_dsp_clock_disable();
    hal_psc_sys_dsp_disable();

    return 0;
}

/***************************************************************************
 * Public Function
 ****************************************************************************/
int dsp_open(void)
{
    int ret = 0;
    uint32_t code_size = 0;
    uint32_t code_start_addr = 0;

    if (dsp_hifi4_inited) {
        return 1;
    }

    dsp_powerup();

    dsp_preload_bin(&code_start_addr, &code_size);

    if (code_start_addr == 0) {
        TRACE(0, "%s code_start_addr is NULL", __func__);
        ret = -1;
        goto __exit_dsp_open;
    }

    TRACE(0, "%s code_start/0x%08x code_size/0x%08x", __func__, code_start_addr, code_size);

    ret = dsp_check_and_startup(code_start_addr, code_size);
    if (ret) {
        goto __exit_dsp_open;
    }

    dsp_hifi4_inited = true;

    TRACE(0, "dsp open done");

__exit_dsp_open:
    return ret;
}

int dsp_close(void)
{
    if (!dsp_hifi4_inited) {
        return 1;
    }

    dsp_shutdown();

    dsp_hifi4_inited = false;
    return 0;
}

uint32_t dsp_get_load_base(void)
{
    if (!dsp_load_base) {
        ASSERT(0, "%s: Bad load base", __func__);
    }

    return dsp_load_base;
}

#endif
