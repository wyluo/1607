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
#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_cache.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_norflash.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "main_entry.h"
#include "tool_msg.h"

#define OTA_CTRL_BLOCK_MAGIC            0xBE5707A0

#ifdef OTA_BOOT_TO_DUAL_CHIP
#define OTA_BOOT_LOC                    BOOT_TEXT_SRAM_LOC NOINLINE
#define OTA_BOOT_STR(s)                 CONST_STR_BOOT_SRAM(s)
#define FLASH_RESET_REMAP(id)           hal_norflash_reset_remap(id)
#define FLASH_CONFIG_REMAP(id, rid, addr, len, offset) \
                                        hal_norflash_config_remap(id, rid, addr, len, offset)
#define FLASH_ENABLE_REMAP(id, rid)     hal_norflash_enable_remap(id, rid)
#define DISABLE_ALL_IRQS()              NVIC_DisableAllIRQs_Ram()
#else
#define OTA_BOOT_LOC                    BOOT_TEXT_FLASH_LOC
#define OTA_BOOT_STR(s)                 (s)
#define FLASH_RESET_REMAP(id)           hal_norflash_boot_reset_remap(id)
#define FLASH_CONFIG_REMAP(id, rid, addr, len, offset) \
                                        hal_norflash_boot_config_remap(id, rid, addr, len, offset)
#define FLASH_ENABLE_REMAP(id, rid)     hal_norflash_boot_enable_remap(id, rid)
#define DISABLE_ALL_IRQS()              NVIC_DisableAllIRQs()
#endif

#ifdef OTA_BARE_BOOT
#define OTA_TRACE(...)
#define OTA_TRACE_FLASH()
#else
#define OTA_TRACE(str, ...)             TRACE_IMM(str, ##__VA_ARGS__)
#define OTA_TRACE_FLASH()               TRACE_FLUSH()
#endif

#define BOOT_WORD_A                     0xAAAAAAAA
#define BOOT_WORD_B                     0xBBBBBBBB

#define NORFLASH_REMAP_ID               HAL_NORFLASH_REMAP_ID_0
#define NORFLASH_REMAP_SWAP_ID          (NORFLASH_REMAP_ID + 1)

extern uint32_t __ota_boot_info_start[];
extern uint32_t __ota_boot_info_bak_start[];

typedef void (*FLASH_ENTRY)(void);

struct OTA_CTRL_BLOCK_T {
    uint32_t magic;
    uint32_t version;
    uint32_t type;
};

OTA_BOOT_LOC
void ota_boot(void)
{
    const struct OTA_CTRL_BLOCK_T *ctrl_m, *ctrl_b, *ctrl;
    enum HAL_NORFLASH_RET_T ret;
    const struct boot_struct_t *boot_struct;
    FLASH_ENTRY entry;
    uint32_t lock;
    uint32_t addr, len;
    int32_t offset;
    bool retry_done = false;
    bool remap = false;

#ifdef OTA_BOOT_TO_DUAL_CHIP
    OTA_TRACE(0, OTA_BOOT_STR("OTA boot to dual flash chip"));
    OTA_TRACE_FLASH();

    ret = hal_norflash_set_dual_chip_mode(HAL_FLASH_ID_0, true, false);
    ASSERT(ret == HAL_NORFLASH_OK, OTA_BOOT_STR("%s: Failed to enable dual chip mode: %d"), __func__, ret);
    //hal_cache_disable(HAL_CACHE_ID_I_CACHE);
    //hal_cache_disable(HAL_CACHE_ID_D_CACHE);
#else
#if defined(OTA_BARE_BOOT) && (FLASH_SIZE > NORFLASH_4BYTE_ADDR_SIZE(0))
    ret = hal_norflash_init(HAL_FLASH_ID_0);
    ASSERT(ret == HAL_NORFLASH_OK, OTA_BOOT_STR("%s: Failed to init flash: %d"), __func__, ret);
#endif
#endif

    ctrl_m = (const struct OTA_CTRL_BLOCK_T *)&__ota_boot_info_start[0];
    ctrl_b = (const struct OTA_CTRL_BLOCK_T *)&__ota_boot_info_bak_start[0];

    if (ctrl_m->magic == OTA_CTRL_BLOCK_MAGIC) {
        ctrl = ctrl_m;
    } else if (ctrl_b->magic == OTA_CTRL_BLOCK_MAGIC) {
        ctrl = ctrl_b;
    } else {
        OTA_TRACE(0, OTA_BOOT_STR("WARNING: Both ctrl block is bad: [%p]=0x%08X [%p]=0x%08X"),
            &ctrl_m->magic, ctrl_m->magic, &ctrl_b->magic, ctrl_b->magic);
        ctrl = NULL;
    }

    if (ctrl) {
        OTA_TRACE(0, OTA_BOOT_STR("Use ctrl block %s at %p"),
            (ctrl == ctrl_m) ? OTA_BOOT_STR("MAIN") : OTA_BOOT_STR("BACKUP"), ctrl);
    }

    FLASH_RESET_REMAP(HAL_FLASH_ID_0);

    if (ctrl && ctrl->type == BOOT_WORD_B) {
        // Remap boot
_retry_remap:
        addr = FLASH_BASE + (OTA_CODE_OFFSET);
        len = (OTA_REMAP_OFFSET);
        offset = (OTA_REMAP_OFFSET);
        lock = int_lock();
        ret = FLASH_CONFIG_REMAP(HAL_FLASH_ID_0, NORFLASH_REMAP_ID, addr, len, offset);
        if (ret != HAL_NORFLASH_OK) {
            OTA_TRACE(0, OTA_BOOT_STR("*** ERROR: Failed to config remap: %d"), ret);
            goto _err;
        }
        ret = FLASH_ENABLE_REMAP(HAL_FLASH_ID_0, NORFLASH_REMAP_ID);
        if (ret != HAL_NORFLASH_OK) {
            OTA_TRACE(0, OTA_BOOT_STR("*** ERROR: Failed to enable remap: %d"), ret);
            goto _err;
        }
        hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, len);
        hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, len);
#ifdef OTA_BOOT_REMAP_SWAP
        ret = FLASH_CONFIG_REMAP(HAL_FLASH_ID_0, NORFLASH_REMAP_SWAP_ID, addr + offset, len, -offset);
        if (ret != HAL_NORFLASH_OK) {
            OTA_TRACE(0, OTA_BOOT_STR("*** ERROR: Failed to config remap swap: %d"), ret);
            goto _err;
        }
        ret = FLASH_ENABLE_REMAP(HAL_FLASH_ID_0, NORFLASH_REMAP_SWAP_ID);
        if (ret != HAL_NORFLASH_OK) {
            OTA_TRACE(0, OTA_BOOT_STR("*** ERROR: Failed to enable remap swap: %d"), ret);
            goto _err;
        }
        hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr + offset, len);
        hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr + offset, len);
#endif
        int_unlock(lock);
        remap = true;
        OTA_TRACE(0, OTA_BOOT_STR("---> Remap boot"));
    } else {
        if (!(ctrl && ctrl->type == BOOT_WORD_A)) {
            if (ctrl) {
                OTA_TRACE(0, OTA_BOOT_STR("WARNING: The type of ctrl block %s is bad: 0x%08X"),
                    (ctrl == ctrl_m) ? OTA_BOOT_STR("MAIN") : OTA_BOOT_STR("BACKUP"), ctrl->type);
            }
            OTA_TRACE(0, OTA_BOOT_STR("Assuming normal boot"));
        }
_retry_normal:
        // Normal boot
        remap = false;
        OTA_TRACE(0, OTA_BOOT_STR("---> Normal boot"));
    }

#ifdef FLASH_DEC_ENABLE
    hal_norflash_dec_enable(HAL_FLASH_ID_0);
    hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, (uint32_t)(FLASH_NC_BASE + FLASH_DEC_OFFSET), FLASH_DEC_SIZE);
    hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, (uint32_t)(FLASH_NC_BASE + FLASH_DEC_OFFSET), FLASH_DEC_SIZE);
    OTA_TRACE(0, OTA_BOOT_STR("DEC ENABLE"));
#endif
    boot_struct = (const struct boot_struct_t *)(FLASH_NC_BASE + OTA_CODE_OFFSET);
    if (boot_struct->hdr.magic == BOOT_MAGIC_NUMBER) {
        entry = (FLASH_ENTRY)((uint32_t)(&boot_struct->hdr + 1));
        entry = (FLASH_ENTRY)((uint32_t)entry | 1);
        OTA_TRACE_FLASH();
        // Disable all IRQs
        DISABLE_ALL_IRQS();
        entry();

        OTA_TRACE(0, OTA_BOOT_STR("Returning from normal code"));
    } else {
        OTA_TRACE(0, OTA_BOOT_STR("*** ERROR: Code magic is bad: [%p]=0x%08X"),
            &boot_struct->hdr.magic, boot_struct->hdr.magic);
        if (retry_done) {
            goto _err;
        } else {
            retry_done = true;
            if (remap) {
                FLASH_RESET_REMAP(HAL_FLASH_ID_0);
                OTA_TRACE(0, OTA_BOOT_STR("Retrying normal boot"));
                goto _retry_normal;
            } else {
                OTA_TRACE(0, OTA_BOOT_STR("Retrying remap boot"));
                goto _retry_remap;
            }
        }
    }

_err:
#ifdef OTA_BOOT_TO_DUAL_CHIP
    ret = hal_norflash_set_dual_chip_mode(HAL_FLASH_ID_0, false, false);
    ASSERT(ret == HAL_NORFLASH_OK, OTA_BOOT_STR("%s: Failed to disable dual chip mode: %d"), __func__, ret);
#endif

    return;
}

#ifdef OTA_BARE_BOOT

extern void boot_loader_entry_hook(void);

#define OTA_BOOT_START_SECTION              __attribute__((section(".boot_loader")))

BOOT_TEXT_FLASH_LOC
void ota_boot_init(void)
{
    // Enable icache
    hal_cache_enable(HAL_CACHE_ID_I_CACHE);
    // Enable write buffer
    hal_cache_writebuffer_enable(HAL_CACHE_ID_D_CACHE);
    // Enable dcache
    hal_cache_enable(HAL_CACHE_ID_D_CACHE);

    // Init ram code and data
    boot_init_boot_sections();
    boot_init_sram_sections();
}

void OTA_BOOT_START_SECTION ota_boot_start(void)
{
#ifdef BOOT_LOADER_ENTRY_HOOK
    boot_loader_entry_hook();
#endif
    ota_boot_init();
    ota_boot();
}

void Boot_Loader(void) __attribute__((alias("ota_boot_start")));

#else // !OTA_BARE_BOOT

// GDB can set a breakpoint on the main function only if it is
// declared as below, when linking with STD libraries.
int MAIN_ENTRY(int argc, char *argv[])
{
    hal_audma_open();
    hal_gpdma_open();

#if (DEBUG_PORT == 2)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
#else
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#endif

#if !defined(SIMU) && !defined(FPGA)
    uint8_t flash_id[HAL_NORFLASH_DEVICE_ID_LEN];
#ifdef FLASH_DUAL_CHIP
    if (FLASH_IS_DUAL_CHIP(HAL_FLASH_ID_0)) {
        uint8_t flash_id1[HAL_NORFLASH_DEVICE_ID_LEN];
        hal_norflash_dual_chip_get_id(HAL_FLASH_ID_0, flash_id, flash_id1, ARRAY_SIZE(flash_id));
        OTA_TRACE(0, OTA_BOOT_STR("FLASH_ID: %02X-%02X-%02X / %02X-%02X-%02X"),
            flash_id[0], flash_id[1], flash_id[2],
            flash_id1[0], flash_id1[1], flash_id1[2]);
    } else
#endif
    {
        hal_norflash_get_id(HAL_FLASH_ID_0, flash_id, ARRAY_SIZE(flash_id));
        OTA_TRACE(0, OTA_BOOT_STR("FLASH_ID: %02X-%02X-%02X"), flash_id[0], flash_id[1], flash_id[2]);
    }
#endif

    ota_boot();

    SAFE_PROGRAM_STOP();
    return 0;
}

#endif // !OTA_BARE_BOOT

