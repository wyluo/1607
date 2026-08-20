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
#include "cmsis.h"
#ifdef COMMON_IRQ_ENTRY
#include "cmsis_nvic.h"
#endif
#if defined(CHIP_HAS_DDR) && defined(DDR_ENABLE) && defined(DDR_BOOT_INIT)
#include "ddr.h"
#endif
#if defined(CHIP_HAS_APSRAM) && defined(APSRAM_ENABLE)
#include "hal_apsram.h"
#endif
#include "hal_cache.h"
#include "hal_cmu.h"
#include "hal_location.h"
#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
#include "hal_norflash.h"
#endif
#if defined(CHIP_HAS_PSRAM) && defined(PSRAM_ENABLE)
#include "hal_psram.h"
#endif
#if defined(CHIP_HAS_PSRAMUHS) && defined(PSRAMUHS_ENABLE)
#include "hal_psramuhs.h"
#endif
#include "hal_timer.h"
#include "hal_trace.h"
#ifdef __ARMCC_VERSION
#include "link_sym_armclang.h"
#endif

#if !defined(NOSTD) && defined(ACCURATE_DB_TO_FLOAT)
#include "math.h"
#endif
#include "mpu_cfg.h"
#include "system_utils.h"
#include "tool_msg.h"
#include <string.h>

BOOT_BSS_LOC
struct irq_masked_address irq_masked_addr;

BOOT_BSS_LOC
struct irq_masked_address irq_g_masked_addr;

#if defined(__GNUC__) && !defined(__ARMCC_VERSION)
// CAUTION:
// O2 option in GCC 10 will optimize the copy loop to an invokation of memcpy,
// whereas memcpy might be located in RAM and not initialized yet.
#define BOOT_CODE_OPT_ATTR                  __attribute__((optimize("no-tree-loop-distribute-patterns")))
#else
#define BOOT_CODE_OPT_ATTR
#endif

#if !defined(__ARM_ARCH_ISA_ARM) || defined(CONFIG_BOOT_RUNFROMFLASH)
// -----------------------------------------------------------
// Boot initialization
// CAUTION: This function and all the functions it called must
//          NOT access global data/bss, for the global data/bss
//          is not available at that time.
// -----------------------------------------------------------
extern uint32_t __boot_text_sram_start_flash__[];
extern uint32_t __boot_text_sram_end_flash__[];
extern uint32_t __boot_data_sram_start_flash__[];
extern uint32_t __boot_data_sram_end_flash__[];
extern uint32_t __boot_text_data_sram_start__[];
extern uint32_t __boot_data_sram_start__[];
extern uint32_t __boot_bss_sram_start__[];
extern uint32_t __boot_bss_sram_end__[];

extern uint32_t __sram_text_start_flash__[];
extern uint32_t __sram_text_end_flash__[];
extern uint32_t __sram_text_data_start__[];
extern uint32_t __sram_data_start_flash__[];
extern uint32_t __sram_data_end_flash__[];
extern uint32_t __sram_data_start__[];
extern uint32_t __sram_bss_start__[];
extern uint32_t __sram_bss_end__[];
extern uint32_t __fast_sram_text_data_start__[];
extern uint32_t __fast_sram_text_data_end__[];
extern uint32_t __fast_sram_text_start_flash__[];
extern uint32_t __fast_sram_text_end_flash__[];

#ifdef RAM_NC_BASE
extern uint32_t __sram_nc_data_start_flash__[];
extern uint32_t __sram_nc_data_end_flash__[];
extern uint32_t __sram_nc_data_start__[];
extern uint32_t __sram_nc_data_end__[];
extern uint32_t __sram_nc_bss_start__[];
extern uint32_t __sram_nc_bss_end__[];
#endif

#ifdef RAM_EXTRA0_BASE
extern uint32_t __ram_extra0_text_data_start_flash__[];
extern uint32_t __ram_extra0_text_data_end_flash__[];
extern uint32_t __ram_extra0_text_data_start__[];
extern uint32_t __ram_extra0_text_data_end__[];
extern uint32_t __ram_extra0_bss_start__[];
extern uint32_t __ram_extra0_bss_end__[];
#endif

#ifdef RAM_EXTRA1_BASE
extern uint32_t __ram_extra1_text_data_start_flash__[];
extern uint32_t __ram_extra1_text_data_end_flash__[];
extern uint32_t __ram_extra1_text_data_start__[];
extern uint32_t __ram_extra1_text_data_end__[];
extern uint32_t __ram_extra1_bss_start__[];
extern uint32_t __ram_extra1_bss_end__[];
#endif

#ifdef AON_MAILBOX_BASE
extern uint32_t __aon_mbx_data_start_load__[];
extern uint32_t __aon_mbx_data_end_load__[];
extern uint32_t __aon_mbx_data_start__[];
extern uint32_t __aon_mbx_bss_start__[];
extern uint32_t __aon_mbx_bss_end__[];
#endif

#ifdef ARM_CMSE
extern uint32_t __sram_nsc_text_start__[];
extern uint32_t __sram_nsc_text_start_flash__[];
extern uint32_t __sram_nsc_text_end_flash__[];
#endif

#if defined(APSRAM_ENABLE) && !defined(APSRAM_USE_PSRAM_CFG)
extern uint32_t __apsram_text_data_start__[];
extern uint32_t __apsram_text_data_start_flash__[];
extern uint32_t __apsram_text_data_end_flash__[];
extern uint32_t __apsram_bss_start__[];
extern uint32_t __apsram_bss_end__[];
extern uint32_t __apsram_nc_data_start_flash__[];
extern uint32_t __apsram_nc_data_end_flash__[];
extern uint32_t __apsram_nc_data_start__[];
extern uint32_t __apsram_nc_data_end__[];
extern uint32_t __apsram_nc_bss_start__[];
extern uint32_t __apsram_nc_bss_end__[];
#endif

#if defined(PSRAM_ENABLE) || \
        (defined(APSRAM_ENABLE) && defined(APSRAM_USE_PSRAM_CFG))
extern uint32_t __psram_text_data_start__[];
extern uint32_t __psram_text_data_start_flash__[];
extern uint32_t __psram_text_data_end_flash__[];
extern uint32_t __psram_bss_start__[];
extern uint32_t __psram_bss_end__[];
extern uint32_t __psram_nc_data_start_flash__[];
extern uint32_t __psram_nc_data_end_flash__[];
extern uint32_t __psram_nc_data_start__[];
extern uint32_t __psram_nc_data_end__[];
extern uint32_t __psram_nc_bss_start__[];
extern uint32_t __psram_nc_bss_end__[];
#endif

#if defined(PSRAMUHS_ENABLE) && (MCU_PSRAMUHS_SIZE != 0)
extern uint32_t __psramuhs_text_data_start__[];
extern uint32_t __psramuhs_text_data_start_flash__[];
extern uint32_t __psramuhs_text_data_end_flash__[];
extern uint32_t __psramuhs_bss_start__[];
extern uint32_t __psramuhs_bss_end__[];
extern uint32_t __psramuhs_nc_data_start_flash__[];
extern uint32_t __psramuhs_nc_data_end_flash__[];
extern uint32_t __psramuhs_nc_data_start__[];
extern uint32_t __psramuhs_nc_data_end__[];
extern uint32_t __psramuhs_nc_bss_start__[];
extern uint32_t __psramuhs_nc_bss_end__[];
#endif

#if defined(DDR_ENABLE) && defined(DDR_BOOT_INIT)
extern uint32_t __ddr_data_start__[];
extern uint32_t __ddr_data_start_flash__[];
extern uint32_t __ddr_data_end_flash__[];
extern uint32_t __ddr_bss_start__[];
extern uint32_t __ddr_bss_end__[];
#endif


#if defined(CP_IN_SAME_EE)
extern uint32_t __cp_always_on_data_sram_start_flash__[];
extern uint32_t __cp_always_on_data_sram_start[];
extern uint32_t __cp_always_on_data_sram_end[];
extern uint32_t __cp_always_on_bss_sram_start[];
extern uint32_t __cp_always_on_bss_sram_end[];
#endif

void BOOT_TEXT_FLASH_LOC BOOT_CODE_OPT_ATTR boot_init_boot_sections(void)
{
    uint32_t *dst, *src;

    for (dst = __boot_text_data_sram_start__, src = __boot_text_sram_start_flash__;
            src < __boot_text_sram_end_flash__;
            dst++, src++) {
        *dst = *src;
    }
#ifdef MAIN_RAM_USE_SYS_RAM
    hal_cache_boot_sync_all(HAL_CACHE_ID_D_CACHE);
#else
    __DSB();
    __ISB();
#endif
    memcpy((void *)__boot_data_sram_start__, (const void *)__boot_data_sram_start_flash__,
           (uint32_t)__boot_data_sram_end_flash__ - (uint32_t)__boot_data_sram_start_flash__);

    memset((void *)__boot_bss_sram_start__, 0,
           (uint32_t)__boot_bss_sram_end__ - (uint32_t)__boot_bss_sram_start__);
}

#ifndef COMPRESS_SRAM_CODE
void BOOT_TEXT_FLASH_LOC BOOT_CODE_OPT_ATTR boot_init_sram_sections(void)
{
    memcpy((void *)__sram_text_data_start__, (const void *)__sram_text_start_flash__,
           (uint32_t)__sram_text_end_flash__ - (uint32_t)__sram_text_start_flash__);
    memcpy((void *)__sram_data_start__, (const void *)__sram_data_start_flash__,
           (uint32_t)__sram_data_end_flash__ - (uint32_t)__sram_data_start_flash__);
    memcpy((void *)__fast_sram_text_data_start__, (const void *)__fast_sram_text_start_flash__,
           (uint32_t)__fast_sram_text_end_flash__ - (uint32_t)__fast_sram_text_start_flash__);

#ifdef AON_MAILBOX_BASE
    memcpy((void *)__aon_mbx_data_start__, (const void *)__aon_mbx_data_start_load__,
           (uint32_t)__aon_mbx_data_end_load__ - (uint32_t)__aon_mbx_data_start_load__);
#endif

#if defined(CP_IN_SAME_EE) && defined(CP_ALWAYS_ON_DATA)
    memcpy((void *)__cp_always_on_data_sram_start, (const void *)__cp_always_on_data_sram_start_flash__,
           (uint32_t)__cp_always_on_data_sram_end - (uint32_t)__cp_always_on_data_sram_start);
    memset((void *)__cp_always_on_bss_sram_start, 0,
           (uint32_t)__cp_always_on_bss_sram_end - (uint32_t)__cp_always_on_bss_sram_start);
#endif

#ifdef MAIN_RAM_USE_SYS_RAM
    hal_cache_boot_sync_all(HAL_CACHE_ID_D_CACHE);
#else
    __DSB();
    __ISB();
#endif

    memset((void *)__sram_bss_start__, 0,
           (uint32_t)__sram_bss_end__ - (uint32_t)__sram_bss_start__);

#ifdef RAM_NC_BASE
    memcpy((void *)__sram_nc_data_start__, (const void *)__sram_nc_data_start_flash__,
           (uint32_t)__sram_nc_data_end_flash__ - (uint32_t)__sram_nc_data_start_flash__);
    memset((void *)__sram_nc_bss_start__, 0,
           (uint32_t)__sram_nc_bss_end__ - (uint32_t)__sram_nc_bss_start__);
#endif

#ifdef RAM_EXTRA0_BASE
    memcpy((void *)__ram_extra0_text_data_start__, (const void *)__ram_extra0_text_data_start_flash__,
           (uint32_t)__ram_extra0_text_data_end_flash__ - (uint32_t)__ram_extra0_text_data_start_flash__);
    memset((void *)__ram_extra0_bss_start__, 0,
           (uint32_t)__ram_extra0_bss_end__ - (uint32_t)__ram_extra0_bss_start__);
#endif

#ifdef RAM_EXTRA1_BASE
    memcpy((void *)__ram_extra1_text_data_start__, (const void *)__ram_extra1_text_data_start_flash__,
           (uint32_t)__ram_extra1_text_data_end_flash__ - (uint32_t)__ram_extra1_text_data_start_flash__);
    memset((void *)__ram_extra1_bss_start__, 0,
           (uint32_t)__ram_extra1_bss_end__ - (uint32_t)__ram_extra1_bss_start__);
#endif

#ifdef AON_MAILBOX_BASE
    memset((void *)__aon_mbx_bss_start__, 0,
           (uint32_t)__aon_mbx_bss_end__ - (uint32_t)__aon_mbx_bss_start__);
#endif
}
#endif

#if defined(APSRAM_ENABLE) && !defined(APSRAM_USE_PSRAM_CFG)
void BOOT_TEXT_FLASH_LOC BOOT_CODE_OPT_ATTR boot_init_apsram_sections(void)
{
#if (APSRAM_SIZE > 0)
    memcpy((void *)__apsram_text_data_start__, (const void *)__apsram_text_data_start_flash__,
           (uint32_t)__apsram_text_data_end_flash__ - (uint32_t)__apsram_text_data_start_flash__);
#ifdef CACHE_TYPE_SPLIT
    // Sync D-Cache so that I-Cache can see the changes
    hal_cache_boot_sync_dcache();
#endif
    __DSB();
    __ISB();

    memset((void *)__apsram_bss_start__, 0,
           (uint32_t)__apsram_bss_end__ - (uint32_t)__apsram_bss_start__);

    memcpy((void *)__apsram_nc_data_start__, (const void *)__apsram_nc_data_start_flash__,
           (uint32_t)__apsram_nc_data_end_flash__ - (uint32_t)__apsram_nc_data_start_flash__);

    memset((void *)__apsram_nc_bss_start__, 0,
           (uint32_t)__apsram_nc_bss_end__ - (uint32_t)__apsram_nc_bss_start__);
#endif
}
#endif

#if !defined(COMPRESS_PSRAM_CODE)
#if defined(PSRAM_ENABLE) || \
        (defined(APSRAM_ENABLE) && defined(APSRAM_USE_PSRAM_CFG))
void BOOT_TEXT_FLASH_LOC BOOT_CODE_OPT_ATTR boot_init_psram_sections(void)
{
#if (PSRAM_SIZE != 0)
    memcpy((void *)__psram_text_data_start__, (const void *)__psram_text_data_start_flash__,
           (uint32_t)__psram_text_data_end_flash__ - (uint32_t)__psram_text_data_start_flash__);
#if (defined(__ICACHE_PRESENT) && (__ICACHE_PRESENT == 1U)) || \
        (defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U))
    // Sync D-Cache so that I-Cache can see the changes
    hal_cache_boot_sync_all(HAL_CACHE_ID_D_CACHE);
#endif
    __DSB();
    __ISB();

    memset((void *)__psram_bss_start__, 0,
           (uint32_t)__psram_bss_end__ - (uint32_t)__psram_bss_start__);

    memcpy((void *)__psram_nc_data_start__, (const void *)__psram_nc_data_start_flash__,
           (uint32_t)__psram_nc_data_end_flash__ - (uint32_t)__psram_nc_data_start_flash__);

    memset((void *)__psram_nc_bss_start__, 0,
           (uint32_t)__psram_nc_bss_end__ - (uint32_t)__psram_nc_bss_start__);
#endif
}
#endif
#endif

#if defined(PSRAMUHS_ENABLE)
void BOOT_TEXT_FLASH_LOC BOOT_CODE_OPT_ATTR boot_init_psramuhs_sections(void)
{
#if (MCU_PSRAMUHS_SIZE != 0)
    memcpy((void *)__psramuhs_text_data_start__, (const void *)__psramuhs_text_data_start_flash__,
           (uint32_t)__psramuhs_text_data_end_flash__ - (uint32_t)__psramuhs_text_data_start_flash__);
#if (defined(__ICACHE_PRESENT) && (__ICACHE_PRESENT == 1U)) || \
        (defined(__DCACHE_PRESENT) && (__DCACHE_PRESENT == 1U))
    // Sync D-Cache so that I-Cache can see the changes
    hal_cache_boot_sync_all(HAL_CACHE_ID_D_CACHE);
#endif
    __DSB();
    __ISB();

    memset((void *)__psramuhs_bss_start__, 0,
           (uint32_t)__psramuhs_bss_end__ - (uint32_t)__psramuhs_bss_start__);

    memcpy((void *)__psramuhs_nc_data_start__, (const void *)__psramuhs_nc_data_start_flash__,
           (uint32_t)__psramuhs_nc_data_end_flash__ - (uint32_t)__psramuhs_nc_data_start_flash__);

    memset((void *)__psramuhs_nc_bss_start__, 0,
           (uint32_t)__psramuhs_nc_bss_end__ - (uint32_t)__psramuhs_nc_bss_start__);
#endif
}
#endif

#if defined(ARM_CMSE) && (RAM_NSC_SIZE != 0)
void BOOT_TEXT_FLASH_LOC BOOT_CODE_OPT_ATTR boot_init_security_sections(void)
{
    memcpy((void *)__sram_nsc_text_start__, (const void *)__sram_nsc_text_start_flash__,
           (uint32_t)__sram_nsc_text_end_flash__ - (uint32_t)__sram_nsc_text_start_flash__);
    __DSB();
    __ISB();
}
#endif

void BOOT_TEXT_FLASH_LOC BOOT_CODE_OPT_ATTR BootInit(void)
{
#ifdef MPU_INIT_TABLE
    // Init memory map
    mpu_boot_cfg();
#endif

#ifndef NO_CACHE
    // Enable icache
    hal_cache_enable(HAL_CACHE_ID_I_CACHE);
    // Enable write buffer
    hal_cache_writebuffer_enable(HAL_CACHE_ID_D_CACHE);
    // Enable write back
    hal_cache_writeback_enable(HAL_CACHE_ID_D_CACHE);
    // Enable dcache
    hal_cache_enable(HAL_CACHE_ID_D_CACHE);
#endif

#if !defined(FPGA)
    // Init GOT base register
    GotBaseInit();
#endif

#if !defined( NANDFLASH_BUILD) && !defined(ROM_BUILD)
    boot_init_boot_sections();
#endif

#if defined( FPGA) || defined(HOST_SIMU)
    hal_cmu_fpga_setup();
#else
    hal_cmu_setup();
#endif

#if !defined(NANDFLASH_BUILD) && !defined(ROM_BUILD)
    boot_init_sram_sections();
#endif

#if defined(ARM_CMSE) && (RAM_NSC_SIZE != 0)
    boot_init_security_sections();
#endif

#ifdef COMMON_IRQ_ENTRY
    // Init common irq entry after initializing all the sram sections
    NVIC_InitCommonIrqEntry();
#endif

#if defined(APSRAM_ENABLE)
#if defined(CHIP_HAS_APSRAM) && !defined(ARM_CMNS) && !defined(NO_APSRAM_INIT)
    hal_apsram_init();
#endif
#if !defined(APSRAM_USE_PSRAM_CFG)
    boot_init_apsram_sections();
#endif
#endif

#if defined(PSRAM_ENABLE) || \
        (defined(APSRAM_ENABLE) && defined(APSRAM_USE_PSRAM_CFG))
#if defined(CHIP_HAS_PSRAM) && !defined(ARM_CMNS) && \
        !defined(NO_PSRAM_INIT) && !defined(APSRAM_USE_PSRAM_CFG)
    hal_psram_init();
#endif
    boot_init_psram_sections();
#endif

#if defined(PSRAMUHS_ENABLE)
#if defined(CHIP_HAS_PSRAMUHS) && !defined(ARM_CMNS)
    hal_cmu_dsp_clock_enable();
    hal_cmu_dsp_reset_clear();
    hal_psramuhs_init();
#endif
    boot_init_psramuhs_sections();
#endif
}
#endif

int subsys_check_boot_struct(uint32_t boot_struct_addr, uint32_t *code_start_addr)
{
    volatile struct boot_hdr_t *boot_hdr;
    uint32_t code_start;
    uint32_t magic;

    boot_hdr = (struct boot_hdr_t *)boot_struct_addr;

#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
    enum HAL_NORFLASH_RET_T ret;
    enum HAL_FLASH_ID_T id;
    uint32_t addr;

    addr = (uint32_t)&boot_hdr->magic;
    id = hal_norflash_addr_to_id(addr);
    ASSERT(id < HAL_FLASH_ID_NUM, "%s: addr not in flash: 0x%08X", __func__, addr);
    ret = hal_norflash_read(id, addr, (uint8_t *)&magic, sizeof(boot_hdr->magic));
    ASSERT(ret == HAL_NORFLASH_OK, "%s: Failed to read flash: %d", __func__, ret);
#else
    // Ignore possible first reading error
    boot_hdr->magic;
    hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, (uint32_t)&boot_hdr->magic, sizeof(boot_hdr->magic));
    hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, (uint32_t)&boot_hdr->magic, sizeof(boot_hdr->magic));
    magic = boot_hdr->magic;
#endif

    TR_INFO(0, "%s: boot_addr=%p magic=0x%08X", __func__, boot_hdr, magic);

    if (magic != BOOT_MAGIC_NUMBER) {
        return 1;
    }

    code_start = (uint32_t)(boot_hdr + 1) | 1;

    TR_INFO(0, "%s: code_start=0x%08X", __func__, code_start);

    *code_start_addr = code_start;

    return 0;
}

#ifdef ROM_IN_FLASH
void BOOT_TEXT_FLASH_LOC boot_init_rom_in_flash(void)
{
#ifdef __ARMCC_VERSION
    // Workaround to include .code_start_addr section
    extern uint32_t __code_start_addr[];
    asm volatile("" : : "r"(__code_start_addr));
#endif

#ifndef INTSRAM_RUN
    // Enable icache
    hal_cache_enable(HAL_CACHE_ID_I_CACHE);
    // Enable dcache
    hal_cache_enable(HAL_CACHE_ID_D_CACHE);
#endif

    // Init ram code and data
    boot_init_boot_sections();
    boot_init_sram_sections();
}
#endif

// -----------------------------------------------------------
// Mutex flag
// -----------------------------------------------------------

int BOOT_TEXT_SRAM_LOC mutex_flag_lock(MUTEX_FLAG_T *flag)
{
    MUTEX_FLAG_T busy;

    do {
        busy = (MUTEX_FLAG_T)__LDREXB((unsigned char *)flag);
        if (busy) {
            __CLREX();
            return -1;
        }
    } while (__STREXB(true, (unsigned char *)flag));
    __DMB();

    return 0;
}

void BOOT_TEXT_SRAM_LOC mutex_flag_unlock(MUTEX_FLAG_T *flag)
{
    *flag = false;
    __DMB();
}

// -----------------------------------------------------------
// Misc
// -----------------------------------------------------------

float db_to_float(float db)
{
    float coef;

#if !defined(NOSTD) && defined(ACCURATE_DB_TO_FLOAT)
    // The math lib will consume 4K+ bytes of space
    coef = powf(10, db / 20);
#else
    static const float factor_m9db      = 0.354813389234;
    static const float factor_m3db      = 0.707945784384;
    static const float factor_m1db      = 0.891250938134;
    static const float factor_m0p5db    = 0.944060876286;
    static const float factor_m0p1db    = 0.988553094657;

    coef = 1.0;

    if (db < 0) {
        while (1) {
            if (db <= -9.0) {
                db += 9.0;
                coef *= factor_m9db;
            } else if (db <= -3.0) {
                db += 3.0;
                coef *= factor_m3db;
            } else if (db <= -1.0) {
                db += 1.0;
                coef *= factor_m1db;
            } else if (db <= -0.5) {
                db += 0.5;
                coef *= factor_m0p5db;
            } else if (db <= -0.1 / 2) {
                db += 0.1;
                coef *= factor_m0p1db;
            } else {
                break;
            }
        }
    } else if (db > 0) {
        while (1) {
            if (db >= 9.0) {
                db -= 9.0;
                coef /= factor_m9db;
            } else if (db >= 3.0) {
                db -= 3.0;
                coef /= factor_m3db;
            } else if (db >= 1.0) {
                db -= 1.0;
                coef /= factor_m1db;
            } else if (db >= 0.5) {
                db -= 0.5;
                coef /= factor_m0p5db;
            } else if (db >= 0.1 / 2) {
                db -= 0.1;
                coef /= factor_m0p1db;
            } else {
                break;
            }
        }
    }
#endif

    return coef;
}

uint32_t get_msb_pos(uint32_t val)
{
    uint32_t lead_zero;

    lead_zero = __CLZ(val);
    return (lead_zero >= 32) ? 32 : 31 - lead_zero;
}

uint32_t get_lsb_pos(uint32_t val)
{
    return __CLZ(__RBIT(val));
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

// --------------------------------
// Calendar time conversion functions
// --------------------------------

// Hardware RTC month is 1 to 12, day of week is 1 to 7.

#define LEAPS_THRU_END_OF(y)                                  ((y) / 4 - (y) / 100 + (y) / 400)

static const uint8_t days_in_month[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

uint8_t rtc_calendar_is_invalid(struct RTC_CALENDAR_FORMAT_T *calendar, const bool check_real_week)
{
    uint8_t error_val = 0;
    char month_buf[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

    if (calendar->year < 1970) {
        error_val |= (1 << 0);
    }

    if (calendar->week > 7 || calendar->week < 1) {
        error_val |= (1 << 1);
    }

    if (calendar->hour > 23 || calendar->minute > 59 || calendar->second > 59) {
        error_val |= (1 << 2);
    }

    if (calendar->month == 2) {
        if (rtc_is_leap_year(calendar->year)) {
            month_buf[1] += 1;
        }
    }

    if (calendar->month > 12 || calendar->month < 1 ||
            calendar->day > month_buf[calendar->month - 1] || calendar->day < 1) {
        error_val |= (1 << 3);
    }

    if (check_real_week) {
        struct RTC_CALENDAR_FORMAT_T calendar_ref;
        uint32_t unix = rtc_calendar_to_unix(calendar);

        rtc_unix_to_calendar(&unix, &calendar_ref);
        if (calendar_ref.week != calendar->week) {
            error_val |= (1 << 4);
        }
    }

    return error_val;
}

int rtc_is_leap_year(unsigned int year)
{
    return (!(year % 4) && (year % 100)) || !(year % 400);
}

uint32_t rtc_calendar_to_unix(struct RTC_CALENDAR_FORMAT_T *calendar)
{
    unsigned int mon, year;

    mon = calendar->month;
    year = calendar->year;

    /* 1..12 -> 11,12,1..10 */
    if (0 >= (int) (mon -= 2)) {
        mon += 12;    /* Puts Feb last since it has leap day */
        year -= 1;
    }

    return ((((unsigned long)
          (year/4 - year/100 + year/400 + 367*mon/12 + calendar->day) +
          year*365 - 719499
        )*24 + calendar->hour /* now have hours */
      )*60 + calendar->minute /* now have minutes */
    )*60 + calendar->second; /* finally seconds */
}

void rtc_unix_to_calendar(uint32_t *unix, struct RTC_CALENDAR_FORMAT_T *calendar)
{
    uint32_t seconds_per_day = 86400;
    int16_t days = *unix / seconds_per_day;
    uint32_t total_days = days;
    uint32_t seconds_remaining = *unix % seconds_per_day;
    unsigned int month, year;

    calendar->hour = seconds_remaining / 3600;
    calendar->minute = (seconds_remaining % 3600) / 60;
    calendar->second = seconds_remaining % 60;

    year = 1970 + days / 365;
    days -= (year - 1970) * 365
          + LEAPS_THRU_END_OF(year - 1)
          - LEAPS_THRU_END_OF(1970 - 1);
    if (days < 0) {
        year -= 1;
        days += 365 + rtc_is_leap_year(year);
    }
    calendar->year = year;

    for (month = 0; month < 11; month++) {
        int newdays = days - days_in_month[month];
        if (month == 1 && rtc_is_leap_year(year)) {
            newdays--;
        }
        if (newdays < 0)
            break;
        days = newdays;
    }
    calendar->month = month + 1;
    calendar->day = days + 1;

    // 1970.1.1 is Thursday
    calendar->week = (4 + total_days) % 7;
    if (calendar->week == 0) {
        calendar->week = 7;
    }
}

#ifdef IRQ_INFO_TRC
#include "string.h"
#include "app_utils.h"

#define MAX_IRQ_HISTORY     20

typedef struct {
    IRQn_Type irq_id;
    uint32_t in_time;
    uint32_t out_time;
    uint8_t valid;
} IrqHistory;

static IrqHistory irq_history[MAX_IRQ_HISTORY];
static uint8_t history_index = 0;

static void init_irq_history(void)
{
    memset(irq_history, 0, sizeof(irq_history));
    history_index = 0;
}

BOOT_TEXT_SRAM_LOC
static void irq_entery_cb(IRQn_Type irq)
{
    if (irq > SysTick_IRQn) {
        uint8_t idx = history_index;

        irq_history[idx].irq_id  = irq;
        irq_history[idx].in_time = hal_fast_sys_timer_get();
    }
}

BOOT_TEXT_SRAM_LOC
static void irq_exit_cb(IRQn_Type irq)
{
    uint8_t idx = history_index;
    if ((irq > SysTick_IRQn) && (irq_history[idx].irq_id == irq)) {
        history_index = (history_index + 1) % MAX_IRQ_HISTORY;

        irq_history[idx].out_time = hal_fast_sys_timer_get();
        irq_history[idx].valid = 1;
    }
}

void open_irq_history(void)
{
    init_irq_history();

    NVIC_RegisterIrqEntryCallback(irq_entery_cb);
    NVIC_RegisterIrqExitCallback(irq_exit_cb);
}

void print_irq_history(void)
{
    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_1, HAL_CMU_FREQ_208M);

    uint32_t lock = int_lock();
    REL_TRACE_NOTS(0,"Last %d IRQ Execution History:", MAX_IRQ_HISTORY);
    REL_TRACE_NOTS(0,"----------------------------------------------------------");
    REL_TRACE_NOTS(0,"| %-4s | %-4s | %-9s | %-9s | %-9s |", "idx", "IRQ", "in", "out", "run");
    REL_TRACE_NOTS(0,"----------------------------------------------------------");

    for (int i = 0; i < MAX_IRQ_HISTORY; i++) {
        int idx = (history_index - 1 - i + MAX_IRQ_HISTORY) % MAX_IRQ_HISTORY;
        IrqHistory *h = &irq_history[idx];

        if (!h->valid) continue;

        REL_TRACE_NOTS(0,"| %4d | %4d | %9uus | %9uus | %9dus |", idx, h->irq_id,
                        FAST_TICKS_TO_US(h->in_time),
                        FAST_TICKS_TO_US(h->out_time),
                        (int)FAST_TICKS_TO_US(h->out_time - h->in_time));
    }
    REL_TRACE_NOTS(0,"----------------------------------------------------------");
    int_unlock(lock);

    hal_sysfreq_req(HAL_SYSFREQ_USER_APP_1, HAL_CMU_FREQ_32K);
}
#endif
