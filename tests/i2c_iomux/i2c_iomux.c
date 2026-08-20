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
#include "plat_types.h"
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_trace.h"
#ifdef PROGRAMMER
#include "tool_msg.h"

#define EXEC_STRUCT_LOC                 __attribute__((section(".exec_struct")))
#define START_LOC
#else
#define START_LOC                       __attribute__((section(".boot_loader")))
#endif

extern uint32_t __pgm_bss_start__[];
extern uint32_t __pgm_bss_end__[];

#ifdef SINGLE_WIRE_UART_PMU
#include "tool_msg.h"
#include "hal_bootmode.h"

#ifndef OTA_BOOT_SIZE
#define OTA_BOOT_SIZE   0x18000
#endif
#ifndef OTA_CODE_OFFSET
#define OTA_CODE_OFFSET 0x20000
#endif
#define COPY_NEW_IMAGE  0x5a5a5a5a

typedef void (*FLASH_ENTRY)(void);

int programmer_inflash_is_single_line_download_mode(void)
{
    uint32_t bootmode = hal_sw_bootmode_get();

    return (bootmode & HAL_SW_BOOTMODE_SINGLE_LINE_DOWNLOAD);
}

int START_LOC ProgrammerInflashEnterApp(void)
{
    struct boot_struct_t * boot_struct = (struct boot_struct_t *)(FLASH_NC_BASE + OTA_CODE_OFFSET);
    uint32_t addr = FLASH_NC_BASE + OTA_BOOT_SIZE;

    // First read (and also flush the controller prefetch buffer)
    *(volatile uint32_t *)(addr + 0x400);
    uint32_t magic_number = *(volatile uint32_t *)addr;

    if (programmer_inflash_is_single_line_download_mode() \
        || (COPY_NEW_IMAGE == magic_number) \
        || (BOOT_MAGIC_NUMBER != boot_struct->hdr.magic)) {
        // jump to bth flash
        boot_struct = (struct boot_struct_t *)(FLASH1_NC_BASE);
        // Second read
        if (BOOT_MAGIC_NUMBER == boot_struct->hdr.magic) {
            FLASH_ENTRY entry;

            // Ensure in thumb state
            entry = (FLASH_ENTRY)(&boot_struct->hdr + 1);
            entry = (FLASH_ENTRY)((uint32_t)entry | 1);
            entry();
            //can't run to here
            return 1;
        }
    } else {
        // jump to sys flash
        boot_struct = (struct boot_struct_t *)(FLASH_NC_BASE + OTA_CODE_OFFSET);
        if (BOOT_MAGIC_NUMBER == boot_struct->hdr.magic) {
            FLASH_ENTRY entry;

            // Ensure in thumb state
            entry = (FLASH_ENTRY)(&boot_struct->hdr + 1);
            entry = (FLASH_ENTRY)((uint32_t)entry | 1);
            entry();
            //can't run to here
            return 1;
        }
    }

    return 0;
}
#endif

int START_LOC i2c_iomux_start(void)
{
#ifdef PROGRAMMER
    uint32_t *dst;

    for (dst = __pgm_bss_start__; dst < __pgm_bss_end__; dst++) {
        *dst = 0;
    }
#else
    // Init ram code and data
    boot_init_boot_sections();
    boot_init_sram_sections();
#endif

    // Set slave i2c iomux
    hal_iomux_set_analog_i2c();

    // Stop CPU from accessing flash
#ifdef JTAG_ENABLE
    // CAUTION: SWD mode still needs manual PMU configuration on early chips
    hal_iomux_set_jtag();
    hal_cmu_jtag_clock_enable();
    // Prefer i2c mode if i2c iomux conflicts with jtag iomux
    hal_iomux_set_analog_i2c();
    // SVC handler is an endless loop in ROM codes
    asm volatile("svc 0");
#else
    // When CPU is reset or disabled, JTAG/SWD will NOT work either
    hal_cmu_clock_set_mode(HAL_CMU_MOD_H_MCU, HAL_CMU_CLK_MANUAL);
    // Never disable CPU clock before resetting it.
    // Otherwise the on-going CPU transaction might NOT be finished.
    // (E.g., the flash read access transaction)
    hal_cmu_reset_set(HAL_CMU_MOD_H_MCU);
#endif

    // Cannot reach here
    SAFE_PROGRAM_STOP();

    return 0;
}

#ifdef PROGRAMMER
const struct exec_struct_t EXEC_STRUCT_LOC exec_struct = {
    .entry = (uint32_t)i2c_iomux_start,
    .param = 0,
    .sp = 0,
    .exec_addr = (uint32_t)&exec_struct,
};

int programmer_start(void) __attribute__((weak,alias("i2c_iomux_start")));
#else
int Boot_Loader(void) __attribute__((weak,alias("i2c_iomux_start")));
#endif
