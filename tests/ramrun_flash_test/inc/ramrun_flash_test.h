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
#ifndef __RAMRUN_FLASH_TEST_H__
#define __RAMRUN_FLASH_TEST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "tool_msg.h"
#include "stdint.h"
#define FLASH_SECTOR_SIZE     0x1000
#define FLASH_BLOCK_SIZE      0x8000

#ifndef FLASH_TEST_BUFF_SIZE
#define FLASH_TEST_BUFF_SIZE FLASH_SECTOR_SIZE
#endif

#define TEST_CASE_CURRENT             (0x1 << 0)
#define TEST_CASE_READ_SFDT           (0x1 << 1)
#define TEST_CASE_CHIP_ERASE          (0x1 << 2)
#define TEST_CASE_ERASE_PROGRAM       (0x1 << 3)
#define TEST_CASE_WRITE_PATTERN_SEQ   (0x1 << 4)
#define TEST_CASE_READ_PATTERN_SEQ    (0x1 << 5)
#define TEST_CASE_WRITE_PATTERN       (0x1 << 6)
#define TEST_CASE_READ_PATTERN        (0x1 << 7)
#define TEST_CASE_BL_STRESS           (0x1 << 8)
#define TEST_CASE_SCRATCH             (0x1 << 9)
#define TEST_CASE_VT_SCAN             (0x1 << 10)
#define TEST_CASE_SECURITY            (0x1 << 11)
#define TEST_CASE_READ_STATUS         (0x1 << 12)

#define TEST_CASE_PERFORMANCE         (0x1 << 20)
#define TEST_CASE_CUSTOMIZED_1        (0x1 << 21)
#define TEST_CASE_CUSTOMIZED_2        (0x1 << 22)

#define TEST_CASE_DUMP                (0x1 << 30)


#define SET_TEST_CASE_BMP(a,b)    flash_test_set_test_case_bmp(a,b)
#define SET_TEST_CASE_PASS(a,b)   flash_test_set_test_case_pass(a,b)
#define GET_TEST_CASE_RESULT(a)    flash_test_get_test_case_result(a)

void flash_test_set_test_case_bmp(enum HAL_FLASH_ID_T id, uint32_t case_id);
void flash_test_set_test_case_pass(enum HAL_FLASH_ID_T id, uint32_t case_id);
bool flash_test_get_test_case_result(enum HAL_FLASH_ID_T id);

uint32_t get_flash_base_addr(enum HAL_FLASH_ID_T id);
void flash_test_puya_bl_stress(enum HAL_FLASH_ID_T id);
void flash_test_puya_scratch(enum HAL_FLASH_ID_T id);
void flash_test_puya_vt_scan(enum HAL_FLASH_ID_T id);
int flash_test_performance(enum HAL_FLASH_ID_T id);

void set_flash_valid(enum HAL_FLASH_ID_T id);
void flash_test_security(enum HAL_FLASH_ID_T id);

#ifdef __cplusplus
}
#endif

#endif

