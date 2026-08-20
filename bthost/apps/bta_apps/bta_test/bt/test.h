/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __BES_BTA_TEST_H__
#define __BES_BTA_TEST_H__

#include <string.h>
#include <ctype.h>

#include "test_logger.h"
#include "args_parser.h"

#include "bt_types.h"


#ifdef __cplusplus
extern "C" {
#endif

#define TEST_MAX_TABLE_NUM  (15)


typedef struct
{
    const char* string;
    void (*cmd_function)(const char* p, uint32_t p_len);
} cmd_table_item_t;


bool test_register_cmd_table(const char *p_name, const cmd_table_item_t *p_item, uint16_t num);
bool test_unregister_cmd_table(const char *p_name);


bool get_test_btAddr(bt_bdaddr_t *p_btAddr);
bool get_test_bleAddr(ble_bdaddr_t *p_bleAddr);

bool parse_btAddr(const char *p, uint32_t p_len, bt_bdaddr_t *p_btAddr);
bool parse_bleAddr(const char *p, uint32_t p_len, ble_bdaddr_t *p_bleAddr);

#ifdef __cplusplus
}
#endif

#endif
