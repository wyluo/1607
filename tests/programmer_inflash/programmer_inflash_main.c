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
#include "cmsis_nvic.h"
#include "hal_cache.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_norflash.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "mpu_cfg.h"
#include "tool_msg.h"
#include "tgt_hardware.h"
#include "system_utils.h"

#if defined(OTA_BOOT_TO_DUAL_CHIP) || defined(USER_SECURE_BOOT) || \
    (defined(OTA_REBOOT_FLASH_REMAP) && (FLASH_SIZE > NORFLASH_4BYTE_ADDR_SIZE(0)))
#define FLASH_INIT_BEFORE_CHECK
#endif

#ifdef USER_SECURE_BOOT
#include "user_secure_boot.h"
#endif

#ifdef OTA_BOOT_TO_DUAL_CHIP
#define OTA_BOOT_LOC                    BOOT_TEXT_SRAM_LOC NOINLINE
#define OTA_BOOT_STR(s)                 CONST_STR_BOOT_SRAM(s)
#define DISABLE_ALL_IRQS()              NVIC_DisableAllIRQs_Ram()
#else
#define OTA_BOOT_LOC                    BOOT_TEXT_FLASH_LOC
#define OTA_BOOT_STR(s)                 (s)
#define DISABLE_ALL_IRQS()              NVIC_DisableAllIRQs()
#endif

typedef void (*FLASH_ENTRY)(void);

extern void programmer_main(void);

extern uint32_t programmer_get_magic_number(void);
extern bool programmer_need_run_bflash(void);

uint32_t get_download_uart_baud_rate(void)
{
    return DOWNLOAD_UART_BAUD_RATE;
}

int OTA_BOOT_LOC ProgrammerInflashEnterApp(void)
{
    struct boot_struct_t * boot_struct;

    boot_struct = (struct boot_struct_t *)(FLASH_NC_BASE + OTA_CODE_OFFSET);

    if (BOOT_MAGIC_NUMBER == boot_struct->hdr.magic)
    {
        FLASH_ENTRY entry;
#ifdef FLASH_INIT_BEFORE_CHECK
        TRACE_FLUSH();
#endif
        // Disable all IRQs
        DISABLE_ALL_IRQS();
        // Ensure in thumb state
        entry = (FLASH_ENTRY)(&boot_struct->hdr + 1);
        entry = (FLASH_ENTRY)((uint32_t)entry | 1);
        entry();
        //can't run to here
        return 0;
    }

    return -1;
}

int OTA_BOOT_LOC WEAK ProgrammerInflashCheckBootToApp(void)
{
    return 1;
}

int OTA_BOOT_LOC WEAK ProgrammerInflashCheckBootToMini(void)
{
    return 0;
}

void OTA_BOOT_LOC programmer_app_boot(void)
{
#if defined(USER_SECURE_BOOT)
    if (user_secure_boot_check() == 0) {
        user_secure_boot_jump_to_next_entry();
    }
#else
    if (ProgrammerInflashCheckBootToApp()) {
        ProgrammerInflashEnterApp();
    }
#endif

    return;
}

void BOOT_TEXT_FLASH_LOC ProgrammerInflashBootInit(void)
{
#ifndef FLASH_INIT_BEFORE_CHECK
    programmer_app_boot();
#endif
#ifdef MPU_INIT_TABLE
    mpu_boot_cfg();
#endif

    // Enable icache
    hal_cache_enable(HAL_CACHE_ID_I_CACHE);
    // Enable write buffer
    hal_cache_writebuffer_enable(HAL_CACHE_ID_D_CACHE);
    // Enable dcache
    hal_cache_enable(HAL_CACHE_ID_D_CACHE);

    // Init boot sections
    boot_init_boot_sections();
}
void boot_loader_pre_init_hook(void) __attribute__((alias("ProgrammerInflashBootInit")));

static void OTA_BOOT_LOC programmer_system_setup(void)
{

    NVIC_InitVectors();
#ifdef UNALIGNED_ACCESS
    SystemInit();
#endif

    // Ensure flash is idle
    hal_sys_timer_delay(MS_TO_TICKS(2));

    // Init sys/flash freq
    hal_cmu_programmer_setup();

#ifdef DEBUG
    enum HAL_TRACE_TRANSPORT_T transport = HAL_TRACE_TRANSPORT_QTY;

    hal_dma_open();
#if (DEBUG_PORT == 1)
    hal_iomux_set_uart0();
    transport = HAL_TRACE_TRANSPORT_UART0;
#else
    hal_iomux_set_analog_i2c();
#if (DEBUG_PORT == 2)
    hal_iomux_set_uart1();
    transport = HAL_TRACE_TRANSPORT_UART1;
#elif (DEBUG_PORT == 3)
    hal_iomux_set_uart2();
    transport = HAL_TRACE_TRANSPORT_UART2;
#elif (DEBUG_PORT == 4)
    hal_iomux_set_uart3();
    transport = HAL_TRACE_TRANSPORT_UART3;
#elif (DEBUG_PORT == 5)
    hal_iomux_set_uart4();
    transport = HAL_TRACE_TRANSPORT_UART4;
#endif
#endif
    hal_trace_open(transport);
#endif
}
#if defined(FLASH_INIT_BEFORE_CHECK) || defined(NO_DOWNLOAD_FEATURE)
void OTA_BOOT_LOC programmer_pre_boot_setup(void)
{
    int ret;

    programmer_system_setup();

    // Init flash
#ifdef OTA_BOOT_TO_DUAL_CHIP
    ret = hal_norflash_set_dual_chip_mode(HAL_FLASH_ID_0, true, false);
#else
    ret = hal_norflash_init(HAL_FLASH_ID_0);
#endif
    if (ret != HAL_NORFLASH_OK) {
        SAFE_PROGRAM_STOP();
    }

#ifdef OTA_BOOT_TO_DUAL_CHIP
    // From now on all the codes should be in ram, until dual chip mode is closed
#endif
}
#endif

#ifdef OTA_BOOT_TO_DUAL_CHIP
void OTA_BOOT_LOC programmer_post_boot_setup(void)
{
    hal_norflash_set_dual_chip_mode(HAL_FLASH_ID_0, false, false);
    // From now on flash XIP is allowed
}
#endif

int OTA_BOOT_LOC programmer_inflash_main(int argc, char *argv[])
{
#if defined(FLASH_INIT_BEFORE_CHECK) || defined(NO_DOWNLOAD_FEATURE)
    programmer_pre_boot_setup();

#ifdef FLASH_INIT_BEFORE_CHECK
    programmer_app_boot();

#ifdef OTA_BOOT_TO_DUAL_CHIP
    programmer_post_boot_setup();
#endif
#endif
#endif

#ifndef NO_DOWNLOAD_FEATURE
#if !(defined(FLASH_INIT_BEFORE_CHECK) || defined(NO_DOWNLOAD_FEATURE))
    programmer_system_setup();
#endif
    programmer_main();
#endif

#ifdef UNCONDITIONAL_ENTER_SINGLE_WIRE_DOWNLOAD
    if (ProgrammerInflashEnterApp() < 0) {
        //enter app failed,try reboot.
        hal_cmu_sys_reboot();
    }
#endif

    return 0;
}
int _start(int,  char **) __attribute__((weak,alias("programmer_inflash_main")));
