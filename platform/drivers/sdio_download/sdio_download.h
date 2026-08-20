/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __SDIO_DOWNLOAD_H__
#define __SDIO_DOWNLOAD_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_sdio_host.h"

enum SDIO_DOWNLOAD_DEVICE_ID_T {
    SDIO_DOWNLOAD_DEVICE_ID_2002 = 0,
    SDIO_DOWNLOAD_DEVICE_ID_2005,
};

struct SDIO_DOWNLOAD_CONFIG_T {
    uint8_t *aligned_buf;   //4-byte aligned
    uint32_t buf_size;      //at least 33KB
    uint8_t device_ver;     //0~255
    enum SDIO_DOWNLOAD_DEVICE_ID_T device_id;
};

enum HAL_SDIO_ERR sdio_download_init(enum HAL_SDIO_HOST_ID_T id, struct SDIO_DOWNLOAD_CONFIG_T *cfg);

enum HAL_SDIO_ERR sdio_download_firmware(const uint8_t *code, uint32_t code_len);
enum HAL_SDIO_ERR sdio_get_download_info(const uint8_t *code, uint32_t code_len, uint32_t *load_addr, uint32_t *crc32);
enum HAL_SDIO_ERR sdio_run_firmware(uint32_t load_addr);

enum HAL_SDIO_ERR sdio_send_reboot_command(void);
enum HAL_SDIO_ERR sdio_send_shutdown_command(void);
enum HAL_SDIO_ERR sdio_send_flashboot_command(void);

enum HAL_SDIO_ERR sdio_set_bootmode(uint32_t bootmode);
enum HAL_SDIO_ERR sdio_clr_bootmode(uint32_t bootmode);
enum HAL_SDIO_ERR sdio_get_bootmode(uint32_t *bootmode);

enum HAL_SDIO_ERR sdio_download_programmer(const uint8_t *code, uint32_t code_len);

#ifdef __cplusplus
}
#endif

#endif

