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
#ifndef THIRDPARTY_IOS_FIND_MY_FINDMY_API_FINDMY_API_SYSTEM_H_
#define THIRDPARTY_IOS_FIND_MY_FINDMY_API_FINDMY_API_SYSTEM_H_

#include "hal_trace.h"
#include "findmy_internal.h"
#include "app_thread.h"

#ifndef FINDMY_TRACE_LEVEL
#define FINDMY_TRACE(attr, str, ...)        TR_INFO(attr, str, ##__VA_ARGS__)
#define FINDMY_TRACE_IMM(attr, str, ...)    TR_INFO((attr) | TR_ATTR_IMM, str, ##__VA_ARGS__)
#define FINDMY_DUMP8(str, buf, cnt)         DUMP8(str, buf, cnt)
#define FINDMY_DUMP16(str, buf, cnt)        DUMP16(str, buf, cnt)
#define FINDMY_DUMP32(str, buf, cnt)        DUMP32(str, buf, cnt)
#endif

#define FINDMY_APP_MESSAGE_BODY     APP_MESSAGE_BODY

#ifdef __cplusplus
extern "C" {
#endif

/********************************SYSTEM API**********************************/

void findmy_api_heap_init(uint8_t *heap_buf, uint32_t heap_buf_size);
void *findmy_api_heap_malloc(uint32_t size);
void findmy_api_heap_free(void *buf);

void findmy_api_set_threadhandle(void *handler);
void findmy_api_send_msg(uint32_t msgId, uint8_t conidx);

/*********************************FLASH API**********************************/

void findmy_api_flash_callback(void *param);
int findmy_api_flash_init(void);
int findmy_api_flash_get_token(uint8_t *record, uint32_t len);
int findmy_api_flash_update_token(findmy_token_info_t *token);

/*********************************SENSOR API***********************************/

void findmy_api_get_batt_level(uint16_t *currVoltMv, uint8_t *currLevel, uint8_t *status);

/*********************************TIMER API************************************/
uint32_t findmy_api_ms_to_ticks(uint32_t ms);

/**********************************SYSTEM API**********************************/
void findmy_system_reset(void);

#ifdef __cplusplus
}
#endif

#endif  // THIRDPARTY_IOS_FIND_MY_FINDMY_API_FINDMY_API_SYSTEM_H_
