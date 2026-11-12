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
#include "hal_cmu.h"
#ifdef CHIP_SUBSYS_SENS
#include CHIP_SPECIFIC_HDR(reg_senscmu)
#elif defined(CHIP_SUBSYS_CSP)
#include CHIP_SPECIFIC_HDR(reg_cspcmu)
#else
#include CHIP_SPECIFIC_HDR(reg_cmu)
#endif
#ifdef AON_CMU_BASE
#include CHIP_SPECIFIC_HDR(reg_aoncmu)
#endif
#include "cmsis.h"
#include "hal_analogif.h"
#include "hal_bootmode.h"
#include "hal_cache.h"
#include "hal_chipid.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_norflash.h"
#include "hal_sleep.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_cpudump.h"
#include "pmu.h"

#if defined(CHIP_HAS_USB) && (defined(MCU_HIGH_PERFORMANCE_MODE) && !(defined(ULTRA_LOW_POWER) || defined(OSC_26M_X4_AUD2BB)))
#define USB_PLL_INIT_ON
#endif
#if (!defined(ULTRA_LOW_POWER) && !defined(OSC_26M_X4_AUD2BB)) || \
        (!defined(FLASH_LOW_SPEED) && !defined(OSC_26M_X4_AUD2BB)) || \
        (defined(PSRAM_ENABLE) && !defined(PSRAM_LOW_SPEED))
#define AUD_PLL_INIT_ON
#endif

typedef void (*HAL_POWER_DOWN_WAKEUP_HANDLER)(void);

#ifdef CHIP_SUBSYS_SENS
static struct SENSCMU_T * const cmu = (struct SENSCMU_T *)SENS_CMU_BASE;
#elif defined(CHIP_SUBSYS_CSP)
static struct CSPCMU_T * const cmu = (struct CSPCMU_T *)CSP_CMU_BASE;
#else
static struct CMU_T * const cmu = (struct CMU_T *)CMU_BASE;
#endif
#ifdef AON_CMU_BASE
static struct AONCMU_T * const POSSIBLY_UNUSED aoncmu = (struct AONCMU_T *)AON_CMU_BASE;
#endif

#ifdef HAL_CMU_VALID_CRYSTAL_FREQ
static const uint32_t valid_crystal_freq_list[] = HAL_CMU_VALID_CRYSTAL_FREQ;
static uint32_t BOOT_DATA_LOC crystal_freq = HAL_CMU_DEFAULT_CRYSTAL_FREQ;

void BOOT_TEXT_FLASH_LOC hal_cmu_set_crystal_freq_index(uint32_t index)
{
    if (index >= ARRAY_SIZE(valid_crystal_freq_list)) {
        index %= ARRAY_SIZE(valid_crystal_freq_list);
    }
    crystal_freq = valid_crystal_freq_list[index];
}

uint32_t BOOT_TEXT_FLASH_LOC hal_cmu_get_default_crystal_freq(void)
{
    return HAL_CMU_DEFAULT_CRYSTAL_FREQ;
}

uint32_t BOOT_TEXT_SRAM_LOC hal_cmu_get_crystal_freq(void)
{
    return crystal_freq;
}
#endif

void hal_cmu_write_lock(void)
{
    cmu->WRITE_UNLOCK = 0xCAFE0000;
}

void hal_cmu_write_unlock(void)
{
    cmu->WRITE_UNLOCK = 0xCAFE0001;
}

#ifdef ARM_CMSE
CMSE_API void TZ_hal_cmu_sys_reboot_S(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_GLOBAL);
}
#endif

void hal_cmu_sys_reboot(void)
{
#if !defined(ARM_CMNS)
    hal_cmu_reset_set(HAL_CMU_MOD_GLOBAL);
#else
    TZ_hal_cmu_sys_reboot_S();
#endif
}

#ifndef CMU_CHIP_SPECIFIC_ADDR_CACHEABLE
int hal_cmu_address_cacheable(uint32_t addr)
{
#if defined(APSRAM_REGION_SIZE) && (APSRAM_REGION_SIZE > 0)
    if ((addr >= APSRAM_BASE) && (addr < (APSRAM_BASE + APSRAM_REGION_SIZE))) {
        return true;
    }
#endif

#if defined(PSRAM_REGION_SIZE) && (PSRAM_REGION_SIZE > 0)
    if ((addr >= PSRAM_BASE) && (addr < (PSRAM_BASE + PSRAM_REGION_SIZE))) {
        return true;
    }
#endif

#if defined(FLASH_SIZE) && (FLASH_SIZE > 0)
    if ((addr >= FLASH_BASE) && (addr < (FLASH_BASE + FLASH_SIZE))) {
        return true;
    }
#if (FLASH_BASE != FLASHX_BASE)
    if ((addr >= FLASHX_BASE) && (addr < (FLASHX_BASE + FLASH_SIZE))) {
        return true;
    }
#endif
#endif

#if defined(FLASH1_SIZE) && (FLASH1_SIZE > 0)
    if ((addr >= FLASH1_BASE) && (addr < (FLASH1_BASE + FLASH1_SIZE))) {
        return true;
    }
#if (FLASH1_BASE != FLASH1X_BASE)
    if ((addr >= FLASH1X_BASE) && (addr < (FLASH1X_BASE + FLASH1_SIZE))) {
        return true;
    }
#endif
#endif

#if defined(FLASH2_SIZE) && (FLASH2_SIZE > 0)
    if ((addr >= FLASH2_BASE) && (addr < (FLASH2_BASE + FLASH2_SIZE))) {
        return true;
    }
#if (FLASH2_BASE != FLASH2X_BASE)
    if ((addr >= FLASH2X_BASE) && (addr < (FLASH2X_BASE + FLASH2_SIZE))) {
        return true;
    }
#endif
#endif

    return false;
}
#endif

void hal_cmu_simu_init(void)
{
#if defined(CHIP_BEST1501SIMU)
    cmu->MISC_0F8 = 0;
#else
    cmu->SIMU_RES = 0;
#endif
}

void hal_cmu_simu_pass(void)
{
#if defined(CHIP_BEST1501SIMU)
    cmu->MISC_0F8 = CMU_SIMU_RES_PASSED;
#else
    cmu->SIMU_RES = CMU_SIMU_RES_PASSED;
#endif
}

void hal_cmu_simu_fail(void)
{
#if defined(CHIP_BEST1501SIMU)
    cmu->MISC_0F8 = CMU_SIMU_RES_FAILED;
#else
    cmu->SIMU_RES = CMU_SIMU_RES_FAILED;
#endif
}

void hal_cmu_simu_finish(void)
{
#if defined(CHIP_BEST1501SIMU)
    cmu->MISC_0F8 = CMU_SIMU_RES_FINISHED;
#else
    cmu->SIMU_RES = CMU_SIMU_RES_FINISHED;
#endif
}

void hal_cmu_simu_tag(uint8_t shift)
{
#if defined(CHIP_BEST1501SIMU)
    cmu->MISC_0F8 |= (1 << shift);
#else
    cmu->SIMU_RES |= (1 << shift);
#endif
}

void hal_cmu_simu_set_val(uint32_t val)
{
#if defined(CHIP_BEST1501SIMU)
    cmu->MISC_0F8 = val;
#else
    cmu->SIMU_RES = val;
#endif
}

uint32_t hal_cmu_simu_get_val(void)
{
#if defined(CHIP_BEST1501SIMU)
    return cmu->MISC_0F8;
#else
    return cmu->SIMU_RES;
#endif
}

int BOOT_TEXT_FLASH_LOC hal_cmu_flash_all_select_pll(enum HAL_CMU_PLL_T pll)
{
    hal_cmu_flash_select_pll(pll);
#ifdef FLASH1_CTRL_BASE
    hal_cmu_flash1_select_pll(pll);
#endif
#ifdef FLASH2_CTRL_BASE
    hal_cmu_flash2_select_pll(pll);
#endif
    return 0;
}

void hal_cmu_subsys_setup(void)
{
    // Get chip id
    hal_chipid_init();

    hal_sys_timer_open();

#ifndef NO_CMU_INIT
    int ret;
    enum HAL_CMU_FREQ_T freq;

    // Set system/flash/memory clocks to 26M before disabling faster clocks (X2/X4/PLL)
    // in hal_cmu_module_init_state() or hal_cmu_init_pll_selection()
#if defined(SUBSYS_FLASH_BOOT) && !defined(NO_FLASH_INIT)
    hal_norflash_set_boot_freq(HAL_CMU_FREQ_26M);
#endif
    hal_cmu_sys_set_freq(HAL_CMU_FREQ_26M);

    hal_cmu_module_init_state();

#ifdef CPU_PC_DUMP
    // Enable cpudump module
    hal_cpudump_enable(HAL_CPUDUMP_ID_0);
#endif

    // Set ISPI module freq
    hal_cmu_ispi_set_freq(HAL_CMU_PERIPH_FREQ_26M);
    // Open analogif (ISPI)
    ret = hal_analogif_open();
    if (ret) {
        hal_cmu_simu_tag(31);
        do { volatile int i = 0; i++; } while (1);
    }

#if defined(CALIB_SLOW_TIMER) && !defined(SLOW_TIMER_USE_EXT_XTAL)
    // Calib slow timer after determining the crystal freq
    hal_sys_timer_calib();
#endif

    // Enable OSC X2/X4 in cmu after enabling their source in hal_chipid_init()
    hal_cmu_osc_x2_enable();
    hal_cmu_osc_x4_enable();

    // Init PLL selection
    hal_cmu_init_pll_selection();

    // Sleep setting
#ifdef NO_LPU_26M
    while (hal_cmu_lpu_init(HAL_CMU_LPU_CLK_NONE) == -1);
#else
    while (hal_cmu_lpu_init(HAL_CMU_LPU_CLK_26M) == -1);
#endif

    // Init system clock
    freq = HAL_CMU_FREQ_26M;
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, freq);
#ifdef IDLE_MIN_SYS_FREQ_MHZ
    hal_sysfreq_inc_min_freq(MACRO_CONCAT(MACRO_CONCAT(HAL_CMU_FREQ_, IDLE_MIN_SYS_FREQ_MHZ), M));
#endif

    // Init flash
#if defined(SUBSYS_FLASH_BOOT) && !defined(NO_FLASH_INIT)
    hal_norflash_init(HAL_FLASH_ID_0);
#endif
#endif // !NO_CMU_INIT
}

#if !(defined(CHIP_ROLE_CP) || defined(CHIP_SUBSYS_SENS) || defined(CHIP_SUBSYS_CSP) || (defined(CHIP_SUBSYS_BTH) ^ defined(BTH_AS_MAIN_MCU)))

#if defined(CHIP_BEST1501) || defined(CHIP_BEST1501P) || defined(CHIP_BEST2000) || \
        defined(CHIP_BEST2300) || defined(CHIP_BEST2300A) || defined(CHIP_BEST2300P)
void hal_cmu_set_wakeup_pc(uint32_t pc)
{
    uint32_t *wake_pc =
#ifdef CHIP_BEST2000
        (uint32_t *)REGRET_BASE;
#else
        (uint32_t *)&aoncmu->WAKEUP_PC;

    STATIC_ASSERT(sizeof(HAL_POWER_DOWN_WAKEUP_HANDLER) <= sizeof(uint32_t), "Invalid func ptr size");
#endif

    *wake_pc = pc;
}

void hal_cmu_rom_wakeup_check(void)
{
    union HAL_HW_BOOTMODE_T hw;
    uint32_t sw;
    HAL_POWER_DOWN_WAKEUP_HANDLER *wake_fn =
#ifdef CHIP_BEST2000
        (HAL_POWER_DOWN_WAKEUP_HANDLER *)REGRET_BASE;
#else
        (HAL_POWER_DOWN_WAKEUP_HANDLER *)&aoncmu->WAKEUP_PC;
#endif

    hw = hal_rom_hw_bootmode_get();
    if (hw.watchdog == 0 && hw.global == 0) {
        sw = hal_sw_bootmode_get();
        if ((sw & HAL_SW_BOOTMODE_POWER_DOWN_WAKEUP) && *wake_fn) {
            (*wake_fn)();
        }
    }

    *wake_fn = NULL;
}
#endif

#ifndef HAL_CMU_USB_ROM_SELECT_CLOCK_SOURCE
enum HAL_CMU_USB_CLOCK_SEL_T hal_cmu_usb_rom_select_clock_source(int pll_en, unsigned int crystal)
{
    enum HAL_CMU_USB_CLOCK_SEL_T sel;

    if (pll_en) {
        sel = HAL_CMU_USB_CLOCK_SEL_PLL;
    } else {
        if (crystal == 24000000) {
            sel = HAL_CMU_USB_CLOCK_SEL_24M_X2;
        } else if (crystal == 48000000) {
            sel = HAL_CMU_USB_CLOCK_SEL_48M;
        } else {
            sel = HAL_CMU_USB_CLOCK_SEL_26M_X2;
        }
    }

    hal_cmu_usb_rom_set_clock_source(sel);

    return sel;
}
#endif

__STATIC_FORCEINLINE int hal_cmu_flash_all_set_freq(enum HAL_CMU_FREQ_T freq)
{
    hal_cmu_flash_set_freq(freq);
#ifdef FLASH1_CTRL_BASE
    hal_cmu_flash1_set_freq(freq);
#endif
#ifdef FLASH2_CTRL_BASE
    hal_cmu_flash2_set_freq(freq);
#endif
    return 0;
}

#ifdef ROM_IN_FLASH
SRAM_TEXT_LOC
#endif
void hal_cmu_flash_all_reset_clear(int reset)
{
    if (reset) {
        // Reset flash controller (for JTAG reset and run)
        hal_cmu_reset_set(HAL_CMU_MOD_O_FLASH);
        hal_cmu_reset_set(HAL_CMU_MOD_H_FLASH);
    }
    // Enable flash controller (reset by default in BEST1400)
    hal_cmu_reset_clear(HAL_CMU_MOD_H_FLASH);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_FLASH);
#ifdef FLASH1_CTRL_BASE
    if (reset) {
        hal_cmu_reset_set(HAL_CMU_MOD_O_FLASH1);
        hal_cmu_reset_set(HAL_CMU_MOD_H_FLASH1);
    }
    hal_cmu_reset_clear(HAL_CMU_MOD_H_FLASH1);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_FLASH1);
#endif
#ifdef FLASH2_CTRL_BASE
    if (reset) {
        hal_cmu_reset_set(HAL_CMU_MOD_O_FLASH2);
        hal_cmu_reset_set(HAL_CMU_MOD_H_FLASH2);
    }
    hal_cmu_reset_clear(HAL_CMU_MOD_H_FLASH2);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_FLASH2);
#endif
}

#ifndef HAL_CMU_PLL_T
void hal_cmu_rom_enable_pll(void)
{
#ifdef CHIP_HAS_USB
    hal_cmu_sys_select_pll(HAL_CMU_PLL_USB);
    hal_cmu_flash_all_select_pll(HAL_CMU_PLL_USB);
    hal_cmu_pll_enable(HAL_CMU_PLL_USB, HAL_CMU_PLL_USER_SYS);
#else
    hal_cmu_sys_select_pll(HAL_CMU_PLL_AUD);
    hal_cmu_flash_all_select_pll(HAL_CMU_PLL_AUD);
    hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_SYS);
#endif
}

void hal_cmu_programmer_enable_pll(void)
{
    hal_cmu_flash_all_select_pll(HAL_CMU_PLL_AUD);
    hal_cmu_sys_select_pll(HAL_CMU_PLL_AUD);
    hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_SYS);
}

void BOOT_TEXT_FLASH_LOC hal_cmu_init_pll_selection(void)
{
    // !!!!!!
    // CAUTION:
    // hal_cmu_pll_enable()/hal_cmu_pll_disable() must be called after hal_chipid_init(),
    // for the init div values are extracted in hal_chipid_init().
    // !!!!!!

#if defined(CHIP_BEST1000) || defined(CHIP_BEST2000)
#ifdef CHIP_HAS_USB
    // Enable USB PLL before switching (clock mux requirement)
    // -- USB PLL might not be started in ROM
    hal_cmu_pll_enable(HAL_CMU_PLL_USB, HAL_CMU_PLL_USER_SYS);
#endif
    hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_SYS);
#else // !(best1000 || best2000)
    // Disable the PLL which might be enabled in ROM
#ifdef CHIP_HAS_USB
    hal_cmu_pll_disable(HAL_CMU_PLL_USB, HAL_CMU_PLL_USER_ALL);
#else
    hal_cmu_pll_disable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_ALL);
#endif
#endif // !(best1000 || best2000)

#ifdef FLASH_LOW_SPEED
#ifdef CHIP_HAS_USB
    // Switch flash clock to USB PLL, and then shutdown USB PLL,
    // to save power consumed in clock divider
    hal_cmu_flash_all_select_pll(HAL_CMU_PLL_USB);
#endif
#else
    // Switch flash clock to audio PLL
    hal_cmu_flash_all_select_pll(HAL_CMU_PLL_AUD);
#endif

#ifdef CHIP_HAS_PSRAM
#ifdef PSRAM_LOW_SPEED
#ifdef CHIP_HAS_USB
    // Switch psram clock to USB PLL, and then shutdown USB PLL,
    // to save power consumed in clock divider
    hal_cmu_mem_select_pll(HAL_CMU_PLL_USB);
#endif
#else
    // Switch psram clock to audio PLL
    hal_cmu_mem_select_pll(HAL_CMU_PLL_AUD);
#endif
#endif

    // Select system PLL after selecting flash/psram PLLs
#ifdef ULTRA_LOW_POWER
    hal_cmu_low_freq_mode_init();
#else
#if defined(MCU_HIGH_PERFORMANCE_MODE) && defined(CHIP_HAS_USB)
    // Switch system clocks to USB PLL
    hal_cmu_sys_select_pll(HAL_CMU_PLL_USB);
#else
    // Switch system clocks to audio PLL
    hal_cmu_sys_select_pll(HAL_CMU_PLL_AUD);
#endif
#endif

#if defined(CHIP_BEST1000) || defined(CHIP_BEST2000)
#ifndef USB_PLL_INIT_ON
    // Disable USB PLL after switching (clock mux requirement)
    hal_cmu_pll_disable(HAL_CMU_PLL_USB, HAL_CMU_PLL_USER_SYS);
#endif
#ifndef AUD_PLL_INIT_ON
    hal_cmu_pll_disable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_SYS);
#endif
#else // !(best1000 || best2000)
#ifdef USB_PLL_INIT_ON
    hal_cmu_pll_enable(HAL_CMU_PLL_USB, HAL_CMU_PLL_USER_SYS);
#endif
#ifdef AUD_PLL_INIT_ON
    hal_cmu_pll_enable(HAL_CMU_PLL_AUD, HAL_CMU_PLL_USER_SYS);
#endif
#endif // !(best1000 || best2000)

#if defined(MCU_HIGH_PERFORMANCE_MODE) && !defined(ULTRA_LOW_POWER) && defined(OSC_26M_X4_AUD2BB)
#error "Error configuration: MCU_HIGH_PERFORMANCE_MODE has no effect"
#endif
}
#endif // !HAL_CMU_PLL_T

#if !defined(ARM_CMNS)
static void BOOT_TEXT_FLASH_LOC hal_cmu_periph_init_pll_div(void)
{
#ifdef PERIPH_PLL_FREQ
    hal_cmu_periph_set_div(1);
#endif
}
#endif

#ifdef ROM_IN_FLASH
SRAM_TEXT_LOC
#endif
void hal_cmu_rom_setup(void)
{
    int reset_flash;

    hal_cmu_lpu_wait_26m_ready();
    hal_cmu_simu_init();
    hal_cmu_rom_clock_init();
    hal_sys_timer_open();

    // Init sys clock
    hal_cmu_sys_set_freq(HAL_CMU_FREQ_26M);

#ifdef ROM_IN_FLASH
    // Wait until norflash becomes idle
    hal_sys_timer_delay(MS_TO_TICKS(3));
#endif
    // Init flash clock (this should be done before load_boot_settings, for security register read)
#ifndef CHIP_BEST1501SIMU
    hal_cmu_flash_all_set_freq(HAL_CMU_FREQ_26M);
#endif
#ifdef ROM_IN_FLASH
    reset_flash = false;
#else
    reset_flash = true;
#endif
    hal_cmu_flash_all_reset_clear(reset_flash);

    // TODO: Check why system crashes when ROM_IN_FLASH=1 and INSRAM_RUN=0
    // Disable cache (for JTAG reset and run)
    hal_cache_disable(HAL_CACHE_ID_I_CACHE);
    hal_cache_disable(HAL_CACHE_ID_D_CACHE);

    // Init APB clock
    hal_cmu_apb_init_div();
}

void hal_cmu_programmer_setup(void)
{
#ifdef PROGRAMMER_HAL_FULL_INIT
    hal_iomux_set_default_config();
#elif defined(PROGRAMMER_HAL_CHIP_INIT)
    hal_cmu_programmer_chip_init();
#endif

#ifdef JTAG_ENABLE
    hal_iomux_set_jtag();
    hal_cmu_jtag_clock_enable();
#endif
#ifdef CLOCK_OUT_ID
    hal_iomux_set_clock_out();
    hal_cmu_clock_out_enable((enum HAL_CMU_CLOCK_OUT_ID_T)CLOCK_OUT_ID);
#endif

    hal_sys_timer_open();

    // Set system/flash/memory clocks to 26M before disabling faster clocks (X2/X4/PLL)
    // in hal_cmu_module_init_state() or hal_cmu_init_pll_selection()
#ifndef NO_NORFLASH_DRV
#ifdef PROGRAMMER_INFLASH
    hal_norflash_set_boot_freq(HAL_CMU_FREQ_26M);
#else
    hal_cmu_flash_all_set_freq(HAL_CMU_FREQ_26M);
#endif
#endif

#ifdef CHIP_HAS_PSRAM
    hal_cmu_mem_set_freq(HAL_CMU_FREQ_26M);
#endif
    hal_cmu_sys_set_freq(HAL_CMU_FREQ_26M);

#ifdef PROGRAMMER_HAL_FULL_INIT
    hal_cmu_module_init_state();

#ifdef NO_LPU_26M
    while (hal_cmu_lpu_init(HAL_CMU_LPU_CLK_NONE) == -1);
#else
    while (hal_cmu_lpu_init(HAL_CMU_LPU_CLK_26M) == -1);
#endif
#endif

#ifndef FPGA
    int ret;

    // Open analogif (ISPI)
    ret = hal_analogif_open();
    if (ret) {
        hal_cmu_simu_tag(31);
        do { volatile int i = 0; i++; } while (1);
    }
    // Init chip id (might be pmu/rf rev id)
    hal_chipid_init();

    // Init clock settings in ana/rf/pmu
    pmu_boot_init();

    // Enable OSC X2/X4 in cmu after enabling their source in hal_chipid_init()
    hal_cmu_osc_x2_enable();
    hal_cmu_osc_x4_enable();

    // Enable PLL for flash (and system)
    hal_cmu_programmer_enable_pll();
#endif
}

#if defined(FPGA) || defined(HOST_SIMU)
void BOOT_TEXT_FLASH_LOC hal_cmu_fpga_setup(void)
{
    hal_sys_timer_open();

    hal_cmu_apb_init_div();

    // Set system/flash/memory clocks to 26M before disabling faster clocks (X2/X4/PLL)
    // in hal_cmu_module_init_state() or hal_cmu_init_pll_selection()
    hal_cmu_sys_set_freq(HAL_CMU_FREQ_26M);

    hal_cmu_module_init_state();

    hal_cmu_ispi_set_freq(HAL_CMU_PERIPH_FREQ_26M);

    hal_cmu_periph_init_pll_div();

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_52M);
#ifdef IDLE_MIN_SYS_FREQ_MHZ
    hal_sysfreq_inc_min_freq(MACRO_CONCAT(MACRO_CONCAT(HAL_CMU_FREQ_, IDLE_MIN_SYS_FREQ_MHZ), M));
#endif
}

#else // !FPGA
void BOOT_TEXT_FLASH_LOC hal_cmu_setup(void)
{
    int ret;
    enum HAL_CMU_FREQ_T freq;

#if !defined(ARM_CMNS)
    hal_iomux_set_default_config();
#ifdef JTAG_ENABLE
    hal_iomux_set_jtag();
    hal_cmu_jtag_clock_enable();
#endif
#ifdef CLOCK_OUT_ID
    hal_iomux_set_clock_out();
    hal_cmu_clock_out_enable((enum HAL_CMU_CLOCK_OUT_ID_T)CLOCK_OUT_ID);
#endif
#endif

    hal_sys_timer_open();
    hal_hw_bootmode_init();

#if !defined(ARM_CMNS)
    // Set system/flash/memory clocks to 26M before disabling faster clocks (X2/X4/PLL)
    // in hal_cmu_module_init_state() or hal_cmu_init_pll_selection()
#ifndef NO_FLASH_INIT
    hal_norflash_set_boot_freq(HAL_CMU_FREQ_26M);
#endif
#if defined(CHIP_HAS_PSRAM) && !defined(NO_PSRAM_INIT)
    hal_cmu_mem_set_freq(HAL_CMU_FREQ_26M);
#endif
    hal_cmu_sys_set_freq(HAL_CMU_FREQ_26M);
#endif

    // arm_cmns: Init ram map and ram retention map
    hal_cmu_module_init_state();

#if !defined(ARM_CMNS) && defined(CPU_PC_DUMP)
    // Enable cpudump module
    hal_cpudump_enable(HAL_CPUDUMP_ID_0);
#endif

    // arm_cmns: Init ISPI ctrl/cs and chip id
    // Set ISPI module freq
    hal_cmu_ispi_set_freq(HAL_CMU_PERIPH_FREQ_26M);
    // Open analogif (ISPI)
    ret = hal_analogif_open();
    if (ret) {
        hal_cmu_simu_tag(31);
        do { volatile int i = 0; i++; } while (1);
    }
    // Init chip id (might be pmu/rf rev id)
    hal_chipid_init();

#if !defined(ARM_CMNS)
    // Init clock settings in ana/rf/pmu
    pmu_boot_init();

    // Enable OSC X2/X4 in cmu after enabling their source in pmu_boot_init()
    hal_cmu_osc_x2_enable();
    hal_cmu_osc_x4_enable();

    // Init peripheral pll div
    hal_cmu_periph_init_pll_div();

    // Sleep setting
#ifdef NO_LPU_26M
    while (hal_cmu_lpu_init(HAL_CMU_LPU_CLK_NONE) == -1);
#else
    while (hal_cmu_lpu_init(HAL_CMU_LPU_CLK_26M) == -1);
#endif
    // Init sys freq after applying the sleep setting (which might change sys freq)
#ifdef NO_LPU_26M
   hal_sys_timer_delay(MS_TO_TICKS(20));
#endif
#endif // !ARM_CMNS

    // arm_cmns: Get sys pll sel
    // Init PLL selection
    hal_cmu_init_pll_selection();

#ifdef CALIB_SLOW_TIMER
    // Calib slow timer after determining the crystal freq
    hal_sys_timer_calib();
#endif

    // Init system clock
#ifdef ULTRA_LOW_POWER
    freq = HAL_CMU_FREQ_52M;
#else
    freq = HAL_CMU_FREQ_104M;
#endif
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, freq);
#ifdef IDLE_MIN_SYS_FREQ_MHZ
    hal_sysfreq_inc_min_freq(MACRO_CONCAT(MACRO_CONCAT(HAL_CMU_FREQ_, IDLE_MIN_SYS_FREQ_MHZ), M));
#endif

    // Init flash
#if !defined(ARM_CMNS) && !defined(NO_FLASH_INIT)
    hal_norflash_init(HAL_FLASH_ID_0);
#endif
}

#endif // !FPGA

#endif // !(CHIP_ROLE_CP || CHIP_SUBSYS_SENS || CHIP_SUBSYS_CSP || (CHIP_SUBSYS_BTH ^ BTH_AS_MAIN_MCU))

