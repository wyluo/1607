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
#ifndef __HAL_LOCATION_H__
#define __HAL_LOCATION_H__

#ifdef __cplusplus
extern "C" {
#endif

#define HAL_SEC_CONCAT_2(a, b)          a.b
#define HAL_SEC_CONCAT_3(a, b, c)       a.b.c

#define HAL_SEC_TO_STR_A(s)             #s
#define HAL_SEC_TO_STR(s)               HAL_SEC_TO_STR_A(s)

#define HAL_SEC_NAME_ATTR(s)            __attribute__((section(s)))

#define HAL_SEC_DEF(section, name)      HAL_SEC_NAME_ATTR(HAL_SEC_TO_STR(HAL_SEC_CONCAT_2(section, name))) name
#ifdef __COUNTER__
#define HAL_SEC_LOC(section)            HAL_SEC_NAME_ATTR(HAL_SEC_TO_STR(HAL_SEC_CONCAT_3(section, __LINE__, __COUNTER__)))
#else
#define HAL_SEC_LOC(section)            HAL_SEC_NAME_ATTR(HAL_SEC_TO_STR(HAL_SEC_CONCAT_2(section, __LINE__)))
#endif


#define BOOT_TEXT_SRAM_LOC
#define BOOT_TEXT_SRAM_DEF(n)           n

#define BOOT_TEXT_FLASH_LOC
#define BOOT_TEXT_FLASH_DEF(n)          n

#define BOOT_RODATA_SRAM_LOC
#define BOOT_RODATA_SRAM_DEF(n)         n

#define BOOT_RODATA_FLASH_LOC
#define BOOT_RODATA_FLASH_DEF(n)        n

#define BOOT_DATA_LOC
#define BOOT_DATA_DEF(n)                n

#define BOOT_BSS_LOC
#define BOOT_BSS_DEF(n)                 n

#define SRAM_TEXT_LOC
#define SRAM_TEXT_DEF(n)                n

#define SRAM_RODATA_LOC
#define SRAM_RODATA_DEF(n)              n

#define SRAM_DATA_LOC
#define SRAM_DATA_DEF(n)                n

#define SRAM_STACK_LOC
#define SRAM_STACK_DEF(n)               n

#define SRAM_BSS_LOC
#define SRAM_BSS_DEF(n)                 n

#define RAM_EXTRA0_TEXT_LOC             HAL_SEC_LOC(.ram_extra0_text)
#define RAM_EXTRA0_TEXT_DEF(n)          HAL_SEC_DEF(.ram_extra0_text, n)

#define RAM_EXTRA0_RODATA_LOC           HAL_SEC_LOC(.ram_extra0_rodata)
#define RAM_EXTRA0_RODATA_DEF(n)        HAL_SEC_DEF(.ram_extra0_rodata, n)

#define RAM_EXTRA0_DATA_LOC             HAL_SEC_LOC(.ram_extra0_data)
#define RAM_EXTRA0_DATA_DEF(n)          HAL_SEC_DEF(.ram_extra0_data, n)

#define RAM_EXTRA0_BSS_LOC              HAL_SEC_LOC(.ram_extra0_bss)
#define RAM_EXTRA0_BSS_DEF(n)           HAL_SEC_DEF(.ram_extra0_bss, n)

#define FRAM_TEXT_LOC
#define FRAM_TEXT_DEF(n)                n

#define FLASH_TEXT_LOC                  HAL_SEC_LOC(.flash_text)
#define FLASH_TEXT_DEF(n)               HAL_SEC_DEF(.flash_text, n)
#define FLASH_RODATA_LOC                HAL_SEC_LOC(.flash_rodata)
#define FLASH_RODATA_DEF(n)             HAL_SEC_DEF(.flash_rodata, n)

#define REBOOT_CUSTOM_PARAM_LOC
#define REBOOT_CUSTOM_PARAM_DEF(n)      n

#define PSRAMUHS_TEXT_LOC
#define PSRAMUHS_TEXT_DEF(n)            n

#define SYNC_DATA_LOC                   DTCM_DATA_LOC
#define SYNC_DATA_DEF(n)                DTCM_DATA_DEF(n)
#define SYNC_FLAGS_LOC                  DTCM_BSS_LOC
#define SYNC_FLAGS_DEF(n)               DTCM_BSS_DEF(n)

#define AON_MBX_DATA_LOC                HAL_SEC_LOC(.aon_mbx_data)
#define AON_MBX_DATA_DEF(n)             HAL_SEC_DEF(.aon_mbx_data, n)
#define AON_MBX_BSS_LOC                 HAL_SEC_LOC(.aon_mbx_bss)
#define AON_MBX_BSS_DEF(n)              HAL_SEC_DEF(.aon_mbx_bss, n)
#define AON_MBX_BUF_LOC                 HAL_SEC_LOC(.aon_mbx_buf)
#define AON_MBX_BUF_DEF(n)              HAL_SEC_DEF(.aon_mbx_buf, n)

#define DTCM_DATA_LOC                   HAL_SEC_LOC(.dtcm.data)
#define DTCM_DATA_DEF(n)                HAL_SEC_DEF(.dtcm.data, n)

#define DTCM_BSS_LOC                    HAL_SEC_LOC(.dtcm.bss)
#define DTCM_BSS_DEF(n)                 HAL_SEC_DEF(.dtcm.bss, n)

#define ITCM_TEXT_LOC                   HAL_SEC_LOC(.itcm_text)
#define ITCM_TEXT_DEF(n)                HAL_SEC_DEF(.itcm_text, n)

#if (PSRAM_ENABLE)
#define PSRAM_TEXT_LOC                  HAL_SEC_LOC(.psram_text)
#define PSRAM_TEXT_DEF(n)               HAL_SEC_DEF(.psram_text, n)
#define PSRAM_RODATA_LOC                HAL_SEC_LOC(.psram_rodata)
#define PSRAM_RODATA_DEF(n)             HAL_SEC_DEF(.psram_rodata, n)
#define PSRAM_DATA_LOC                  HAL_SEC_LOC(.psram_data)
#define PSRAM_DATA_DEF(n)               HAL_SEC_DEF(.psram_data, n)
#define PSRAM_STACK_LOC                 ALIGNED(8) HAL_SEC_LOC(.psram_data)
#define PSRAM_STACK_DEF(n)              ALIGNED(8) HAL_SEC_LOC(.psram_data, n)
#define PSRAM_BSS_LOC                   HAL_SEC_LOC(.psram_bss)
#define PSRAM_BSS_DEF(n)                HAL_SEC_DEF(.psram_bss, n)
#else
#define PSRAM_TEXT_LOC
#define PSRAM_TEXT_DEF(n)               n
#define PSRAM_RODATA_LOC
#define PSRAM_RODATA_DEF(n)             n
#define PSRAM_DATA_LOC
#define PSRAM_DATA_DEF(n)               n
#define PSRAM_STACK_LOC
#define PSRAM_STACK_DEF(n)              n
#define PSRAM_BSS_LOC
#define PSRAM_BSS_DEF(n)                n
#endif

#ifdef __cplusplus
}
#endif

#endif
