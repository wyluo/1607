/**
 * @file ota_config.h
 * @author BES AI team
 * @version 0.1
 * @date 2020-06-20
 * 
 * @copyright Copyright (c) 2015-2020 BES Technic.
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
 */

/**
 * NOTE: This file is used to initialize the BES OTA related configurations
 * 
 */

#ifndef __OTA_CONFIG_H__
#define __OTA_CONFIG_H__

#ifdef __cplusplus
extern "C"{
#endif

/*****************************header include********************************/
#include "nvrecord_extension.h"
#include "norflash_api.h"

/******************************macro defination*****************************/

/******************************type defination******************************/
#ifdef COMBO_CUSBIN_IN_FLASH
typedef COMBO_CONTENT_INFO_T CONTENT_INFO_T;
typedef NV_COMBO_IMAGE_INFO_T CUSTOM_IMAGE_HEADER_T;
#endif

typedef enum
{
    OTA_STORE_NULL      = 0,
    OTA_STORE_IN_FLASH,
    OTA_STORE_IN_EMMC,
}OTA_STORAGE_TYPE_E;

typedef void (*APPLY_CB_T)(uint32_t startAddr, uint32_t imageLen);
typedef void (*START_CB_T)(void);
typedef void (*RECEPTION_DONE_CB_T)(void);
typedef uint8_t (*PROCESS_CB_T)(uint8_t event,uint8_t* parm0, uint32_t* parm1);

typedef struct
{
    uint8_t user;
    uint8_t norflashId;
    uint32_t startAddr;
    uint32_t length;
    START_CB_T start;
    RECEPTION_DONE_CB_T reception_done;
    APPLY_CB_T apply;
    OTA_STORAGE_TYPE_E storageType;
    uint32_t newImageDstFlashOffset;
    char * filePath;
#ifdef COMBO_CUSBIN_IN_FLASH
    PROCESS_CB_T process;
#endif
} BES_OTA_USER_INFO_T;
/****************************function declearation**************************/
void bes_ota_init_handler(void);
uint32_t ota_get_user_max_len(uint8_t user);

OTA_STORAGE_TYPE_E ota_get_user_store_type(uint8_t user);

char* ota_get_user_file_path(uint8_t user);

uint32_t ota_get_user_start_dest_flash_offset(uint8_t user);

enum NORFLASH_API_MODULE_ID_T ota_get_user_flash_module(uint8_t user);

uint32_t ota_get_user_start_addr(uint8_t user);

APPLY_CB_T ota_get_user_apply_cb(uint8_t user);

START_CB_T ota_get_user_start_cb(uint8_t user);

RECEPTION_DONE_CB_T ota_get_user_reception_done_cb(uint8_t user);

#ifdef COMBO_CUSBIN_IN_FLASH
PROCESS_CB_T ota_get_user_process_cb(uint8_t user);
#endif

#ifdef __cplusplus
}
#endif

#endif /* #ifndef __OTA_CONFIG_H__ */