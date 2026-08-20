/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "lfs_flash.h"

#if (FS_FLASH_SIZE == 0)
#undef FS_FLASH_SIZE
#endif
#if !defined(FS_FLASH_SIZE)
#define FS_FLASH_SIZE                   0x378000
#endif

#if (FS_FLASH_ADDR == 0)
#undef FS_FLASH_ADDR
#endif
#if !defined(FS_FLASH_ADDR)
#define FS_FLASH_ADDR                   0x400000
#endif

/* Logic partition on flash devices */
const hal_logic_partition_t hal_partitions[] =
{
    [HAL_PARTITION_BOOTLOADER] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "boot1",
            .partition_start_addr       = 0x0,
            .partition_length           = 0x10000, //64k bytes
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_BOOT1] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "boot2A",
            .partition_start_addr       = 0x10000, 
            .partition_length           = 0x10000, //64k bytes
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_BOOT1_REDUND] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "boot2B",
            .partition_start_addr       = 0x20000, 
            .partition_length           = 0x10000, //64k bytes
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_PARAMETER_1] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "boot_info",
            .partition_start_addr       = 0x30000, //boot information need protect
            .partition_length           = 0x2000,  //8k bytes
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_RTOSA] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "RTOSA",
            .partition_start_addr       = 0x38000,
            .partition_length           = 0x580000, //5.5M bytes
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_RTOSB] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "RTOSB",
            .partition_start_addr       = 0x5B8000,
            .partition_length           = 0x580000, //5.5M bytes
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_LITTLEFS] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "littleFS", //for little fs module
            .partition_start_addr       = FS_FLASH_ADDR,
            .partition_length           = FS_FLASH_SIZE,
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_OTA_TEMP] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "boot1_sec",
            .partition_start_addr       = 0xFE0000,
            .partition_length           = 0x10000, //64k bytes
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_PARAMETER_2] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "KV", //for KV module
            .partition_start_addr       = 0xFF0000,
            .partition_length           = 0x2000, //8K bytes
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_ENV] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "factory",
            .partition_start_addr       = 0xFFE000,
            .partition_length           = 0x2000,
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
    [HAL_PARTITION_ENV_REDUND] =
    {
            .partition_owner            = HAL_FLASH_EMBEDDED,
            .partition_description      = "factory_backup",
            .partition_start_addr       = 0xFFE000,
            .partition_length           = 0x2000,
            .partition_options          = PAR_OPT_READ_EN | PAR_OPT_WRITE_EN,
    },
};