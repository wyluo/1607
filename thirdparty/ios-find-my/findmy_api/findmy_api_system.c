/***************************************************************************
 *
 * Copyright 2020-2030 BES.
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
#include "findmy_api_system.h"
#include "factory_section.h"
#include "heap_api.h"
#include "app_thread.h"
#include "app_battery.h"
#include "norflash_api.h"
#include "hal_timer.h"

extern uint8_t __findmy_info_start[];
extern uint8_t __findmy_info_end[];

static enum HAL_FLASH_ID_T findmy_flash_id = HAL_FLASH_ID_NUM;
#define FINDMY_INFO_START_ADDR   (__findmy_info_start)
#define FINDMY_INFO_FLASH_LEN    (__findmy_info_end - __findmy_info_start)
#define FINDMY_INFO_BACKUP_ADDR  (__findmy_info_start + FINDMY_INFO_FLASH_LEN / 2)

/********************************SYSTEM API**********************************/

static heap_handle_t findmy_heap;

void findmy_api_heap_init(uint8_t *heap_buf, uint32_t heap_buf_size)
{
    findmy_heap = heap_register(heap_buf, heap_buf_size);
    return;
}

void *findmy_api_heap_malloc(uint32_t size)
{
    void *buf = NULL;
    if (size == 0) {
        FINDMY_TRACE(0, "%s failed due to size 0", __func__);
        goto exit;
    }
    buf = heap_malloc(findmy_heap, size);
    if (buf == NULL) {
        FINDMY_TRACE(0, "%s failed", __func__);
        goto exit;
    }
    memset(buf, 0x00, size);
exit:
    return buf;
}

void findmy_api_heap_free(void *buf)
{
    if (buf == NULL) {
        FINDMY_TRACE(0, "%s failed", __func__);
        return;
    }
    heap_free(findmy_heap, buf);
}

void findmy_api_set_threadhandle(void *handler)
{
    app_set_threadhandle(APP_MODUAL_FINDMY, (APP_MOD_HANDLER_T)handler);
}

void findmy_api_send_msg(uint32_t msgId, uint8_t conidx)
{
    APP_MESSAGE_BLOCK msg;

    msg.mod_id = APP_MODUAL_FINDMY;
    msg.msg_body.message_id = msgId;
    msg.msg_body.message_Param0 = conidx;
    app_mailbox_put(&msg);

    return;
}


/*********************************FLASH API**********************************/

void findmy_api_flash_callback(void *param)
{
    NORFLASH_API_OPERA_RESULT *result = (NORFLASH_API_OPERA_RESULT*)param;
    FINDMY_TRACE(6, "%s:type=%d,addr=0x%x,len=0x%x,rem=%d,rst=%d,suspend=%d",
                __func__,
                result->type,
                result->addr,
                result->len,
                result->remain_num,
                result->result,
                result->suspend_num);
}

int findmy_api_flash_init(void)
{
    uint32_t sector_size = 0;
    uint32_t block_size = 0;
    uint32_t page_size = 0;
    enum NORFLASH_API_RET_T ret;

    findmy_flash_id = norflash_api_get_dev_id_by_addr((uint32_t)__findmy_info_start);
    hal_norflash_get_size(findmy_flash_id, NULL, &block_size, &sector_size, &page_size);
     FINDMY_TRACE(0, "FindMy start addr: 0x%0x, len:0x%0x, backup addr:0x%0x",
        (uint32_t)FINDMY_INFO_START_ADDR, (uint32_t)FINDMY_INFO_FLASH_LEN, (uint32_t)FINDMY_INFO_BACKUP_ADDR);
    ret = norflash_api_register(NORFLASH_API_MODULE_ID_FINDMY,
                    findmy_flash_id,
                    (uint32_t)__findmy_info_start,
                    (uint32_t)(__findmy_info_end - __findmy_info_start),
                    block_size,
                    sector_size,
                    page_size,
                    FINDMY_INFO_FLASH_LEN,
                    findmy_api_flash_callback);
    FINDMY_TRACE(0, "%s ret:%d", __func__, ret);
    return ret;
}

int findmy_api_flash_get_token(uint8_t *record, uint32_t len)
{
    enum NORFLASH_API_RET_T ret = norflash_api_read(NORFLASH_API_MODULE_ID_FINDMY,
                                                    (uint32_t)FINDMY_INFO_START_ADDR,
                                                    record,
                                                    len);
    return ret;
}

int findmy_api_flash_update_token(findmy_token_info_t *token)
{
    enum NORFLASH_API_RET_T ret = NORFLASH_API_OK;

    ret |= hal_norflash_disable_protection(findmy_flash_id);
    ret |= norflash_api_erase(NORFLASH_API_MODULE_ID_FINDMY,
                             (uint32_t)FINDMY_INFO_START_ADDR, FINDMY_INFO_FLASH_LEN, false);
    ret |= norflash_api_write(NORFLASH_API_MODULE_ID_FINDMY,
                             (uint32_t)FINDMY_INFO_START_ADDR, (uint8_t *)token, sizeof(findmy_token_info_t), false);

    return ret;
}

/*********************************SENSOR API***********************************/

void findmy_api_get_batt_level(uint16_t *currVoltMv, uint8_t *currLevel, uint8_t *status)
{
    app_battery_get_info(currVoltMv, currLevel, (enum APP_BATTERY_STATUS_T *)status);
}

uint32_t findmy_api_ms_to_ticks(uint32_t ms)
{
    return MS_TO_TICKS(ms);
}

/**********************************SYSTEM API**********************************/
void findmy_system_reset(void)
{
    hal_cmu_reset_pulse(HAL_CMU_AON_MCU);
}
