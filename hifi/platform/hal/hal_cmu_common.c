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

#include CHIP_SPECIFIC_HDR(reg_cmu)
#ifdef AON_CMU_BASE
#include CHIP_SPECIFIC_HDR(reg_aoncmu)
#endif
#include "cmsis.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "hal_chipid.h"

// SIMU_RES
#define CMU_SIMU_RES_PASSED                 (0x9A55)
#define CMU_SIMU_RES_FAILED                 (0xFA11)

static struct CMU_T * const POSSIBLY_UNUSED cmu = (struct CMU_T *)CMU_BASE;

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

}

void hal_cmu_write_unlock(void)
{

}

void hal_cmu_sys_reboot(void)
{
    hal_cmu_reset_set(HAL_CMU_MOD_GLOBAL);
}

void hal_cmu_simu_init(void)
{

}

void hal_cmu_simu_pass(void)
{

}

void hal_cmu_simu_fail(void)
{

}

void hal_cmu_simu_tag(uint8_t shift)
{

}

void hal_cmu_simu_set_val(uint32_t val)
{
    cmu->SIMU_RES = val;
}

uint32_t hal_cmu_simu_get_val(void)
{
    return cmu->SIMU_RES;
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

#ifdef CLOCK_OUT_ID
    hal_iomux_set_clock_out();
    hal_cmu_clock_out_enable((enum HAL_CMU_CLOCK_OUT_ID_T)CLOCK_OUT_ID);
#endif

    hal_sys_timer_open();

#ifdef NO_CMU_INIT

    // Init RAM retention state and DMA config
    hal_cmu_module_init_state();

#else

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
