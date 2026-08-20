/***************************************************************************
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
 ***************************************************************************/
#include "stdio.h"
#include "string.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_sdmmc.h"

#ifdef SDMMC_ENABLE

#define SDEMMC_ID        HAL_SDMMC_ID_0

void sdmmc_get_info(uint32_t *sector_count, uint32_t *sector_size)
{
    hal_sdmmc_info(SDEMMC_ID, sector_count, sector_size);
}

int sdmmc_card_open(void)
{
    int ret =0;
    #ifdef USB_HIGH_SPEED
    struct HAL_SDMMC_CONFIG_T emmc_cfg;

    memset(&emmc_cfg, 0, sizeof(struct HAL_SDMMC_CONFIG_T));

    emmc_cfg.yield = false;
    emmc_cfg.ddr_mode = false;
    emmc_cfg.volt_switch = false;//useless
    emmc_cfg.bus_speed = 48 * 1000 * 1000;//sdr52
    emmc_cfg.bus_width = HAL_SDMMC_BUS_WIDTH_4;
    emmc_cfg.device_type = HAL_SDMMC_DEVICE_TYPE_EMMC;
    #endif
    hal_sdmmc_set_delay_func((HAL_SDMMC_DELAY_FUNC)osDelay);
    #ifdef USB_HIGH_SPEED
    ret = hal_sdmmc_open(SDEMMC_ID, &emmc_cfg);
    #else
    ret = hal_sdmmc_open(SDEMMC_ID, NULL);
    #endif
    TRACE(1, "RST HAL SDMMC :%d \n",ret);
    return ret;
}

void sdmmc_card_close(void)
{
    hal_sdmmc_close(SDEMMC_ID);
}

int sdmmc_read(uint32_t start_block, uint32_t block_count, uint8_t *dest)
{
    int ret =0;
    ret = hal_sdmmc_read_blocks(SDEMMC_ID, start_block, block_count, dest);
    return ret;
}

int sdmmc_write(uint32_t start_block, uint32_t block_count, uint8_t *dest)
{
    int ret =0;
    ret = hal_sdmmc_write_blocks(SDEMMC_ID, start_block, block_count, dest);
    return ret;
}

#endif
