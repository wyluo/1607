/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef _WIFI_SECTION_H_
#define _WIFI_SECTION_H_
#include "plat_types.h"

#include "wifi_section_conn.h"
#ifdef XPLAY_INFO_IN_FLASH
#include "wifi_section_xplay.h"
#endif
#ifdef MALINKER_INFO_IN_FLASH
#include "wifi_section_malinker.h"
#endif
#ifdef NAN_INFO_IN_FLASH
#include "wifi_section_nan.h"
#endif

// increase by 1 if the wifi section's whole data structure is changed and the content needs to be rebuilt
#define WIFI_SECTION_MAJOR_VERSION 0
// increase by 1 if the new items are appended to the tail of the former wifi section's data structure
#define WIFI_SECTION_MINOR_VERSION 0

#define WIFI_SECTION_SIZE NORFLASH_API_SECTOR_MAX_SIZE      // one flash sector size
#define WIFI_SECTION_PAGE_SIZE NORFLASH_API_PAGE_MAX_SIZE   // one flash page size
#define WIFI_SECTION_HEADER_SIZE sizeof(WIFI_SECTION_HEADER_T)  // magic number and valid length
#define WIFI_SECTION_MAGIC_NUMBER 0x4E455854
#define WIFI_SECTION_VALID_LEN (sizeof(WIFI_SECTION_T) - sizeof(WIFI_SECTION_HEADER_T))

// TODO: should be increased if WIFI_SECTION_MIRROR_RAM_SIZE exceeds this value

#define WIFI_SECTION_MIRROR_RAM_SIZE 0x1000

#define set_bit(x, y) ((x) |= (1 << (y)))
#define clr_bit(x, y) ((x) &= ~(1 << (y)))
#define reverse_bit(x, y) ((x) ^= (1 << (y)))
#define get_bit(x, y) ((x) >> (y) & 1)

typedef enum {
    WIFI_SECTION_REBUILD_ALL = 0,
    WIFI_SECTION_REBUILD_SDK_ONLY = 1,
    WIFI_SECTION_REBUILD_CUSTOMER_ONLY = 2,
} WIFI_SECTION_REBUILD_TYPE_E;

/* wifi section header data structure */
typedef struct
{
    uint32_t magicNumber;
    uint16_t majorVersion;  // should be WIFI_SECTION_MAJOR_VERSION
    uint16_t minorVersion;  // should be WIFI_SECTION_MINOR_VERSION
    uint32_t validLen;      // should be the valid content in this wifi section version
    uint32_t crc32;         // crc32 of following valid values in the wifi section
} WIFI_SECTION_HEADER_T;

typedef struct {
    WIFI_SECTION_HEADER_T header;

    WIFI_SECTION_CONN_INFO_T wifi_conn_info;
#ifdef XPLAY_INFO_IN_FLASH
    uint8_t xplay_info[WIFI_SECTION_XPLAY_INFO_SIZE];
#endif
#ifdef MALINKER_INFO_IN_FLASH
    uint8_t malinker_info[WIFI_SECTION_MALINKER_INFO_SIZE];
#endif
#ifdef NAN_INFO_IN_FLASH
    uint8_t nan_info[WIFI_SECTION_NAN_INFO_SIZE];
#endif

    uint8_t sdk_owned_end[0];
    uint8_t customer_owned_start[0];
    // TODO: If wanna OTA to update the wifi section, two choices:
    // 1. Change above data structures and increase WIFI_SECTION_MAJOR_VERSION.
    //     Then the wifi section will be rebuilt and the whole history information will be cleared
    // 2. Don't touch above data structures but just add new items here and increase WIFI_SECTION_MINOR_VERSION.
    //     Then the wifi section will keep all the whole hisotry.
} WIFI_SECTION_T;

typedef union {
    WIFI_SECTION_T wifi_section;
    /*
     * dummy data, just make sure the mirror buffer's size is
     * "WIFI_SECTION_MIRROR_RAM_SIZE"
     */
    uint8_t dummy_data[WIFI_SECTION_MIRROR_RAM_SIZE];
} WIFI_SECTION_MIRROR_BUF_T;

#ifdef __cplusplus
extern "C" {
#endif

extern WIFI_SECTION_T* wifi_section_p;

int wifi_section_get_ptr(void** ptr, int* size);

void wifi_section_update(void);

void wifi_section_norflash_callback(void* param);

int wifi_section_touch_cause_flush(void);

void wifi_section_sector_clear(void);

void wifi_section_flash_flush(void);

int wifi_section_flash_flush_in_sleep(void);

void wifi_section_execute_async_flush(void);

void wifi_section_update_runtime_userdata(void);

void wifi_section_rebuild(WIFI_SECTION_REBUILD_TYPE_E rebuild_type);

uint32_t wifi_section_pre_write_operation(void);

void wifi_section_post_write_operation(uint32_t lock);

int wifi_section_open();

void wifi_section_init(void);

#ifdef __cplusplus
}
#endif
#endif  //_WIFI_SECTION_H_
