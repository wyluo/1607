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
#include "speech_test.h"
#include "hal_norflash.h"
#include "aud_section.h"

typedef struct {
    int     type;
    int     gain;
    int     fc;
    int     Q;
} test_iir_param_t;

typedef struct {
    uint8_t             reserved[AUDIO_SECTION_CFG_RESERVED_LEN];
    test_iir_param_t    iir_param;
} audio_section_iir_param_t;

void audio_section_test(void)
{
    uint8_t flash_id[HAL_NORFLASH_DEVICE_ID_LEN];
    hal_norflash_get_id(HAL_FLASH_ID_0, flash_id, ARRAY_SIZE(flash_id));
    TRACE(3,"FLASH_ID: %02X-%02X-%02X", flash_id[0], flash_id[1], flash_id[2]);
    ASSERT(hal_norflash_opened(HAL_FLASH_ID_0), "Failed to init flash: %d", hal_norflash_get_open_state(HAL_FLASH_ID_0));

    // TRACE(2,"[%s] flash status = %d", __func__, hal_norflash_get_open_state(HAL_FLASH_ID_0));
    // uint32_t actualFlashSize = hal_norflash_get_flash_total_size(HAL_FLASH_ID_0);
    // if (FLASH_SIZE != actualFlashSize)
    // {
    //     TRACE(0,"Wrong FLASH_SIZE defined in common.mk!");
    //     TRACE(2,"FLASH_SIZE is defined as 0x%x while the actual chip flash size is 0x%x!", FLASH_SIZE, actualFlashSize);
    //     TRACE(1,"Please change the FLASH_SIZE in common.mk to 0x%x to enable the OTA feature.", actualFlashSize);
    //     ASSERT(false, "");
    // }

    audio_section_iir_param_t test_write_cfg;
    test_write_cfg.iir_param.type = 2;
    test_write_cfg.iir_param.gain = 13;
    test_write_cfg.iir_param.fc = 65;
    test_write_cfg.iir_param.Q = 70;

    TRACE(1,"**********[%s] Write**********", __func__);
    TRACE(1,"type = %d", test_write_cfg.iir_param.type);
    TRACE(1,"gain = %d", test_write_cfg.iir_param.gain);
    TRACE(1,"fc = %d", test_write_cfg.iir_param.fc);
    TRACE(1,"Q = %d", test_write_cfg.iir_param.Q);
    TRACE(0,"***************END***************");

    audio_section_store_cfg(AUDIO_SECTION_DEVICE_AUDIO, (uint8_t *)&test_write_cfg, sizeof(audio_section_iir_param_t));

    audio_section_iir_param_t test_read_cfg;
    audio_section_load_cfg(AUDIO_SECTION_DEVICE_AUDIO, (uint8_t *)&test_read_cfg, sizeof(audio_section_iir_param_t));
    TRACE(1,"**********[%s] Read**********", __func__);
    TRACE(1,"type = %d", test_read_cfg.iir_param.type);
    TRACE(1,"gain = %d", test_read_cfg.iir_param.gain);
    TRACE(1,"fc = %d", test_read_cfg.iir_param.fc);
    TRACE(1,"Q = %d", test_read_cfg.iir_param.Q);
    TRACE(0,"***************END***************");
}