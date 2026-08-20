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
#include "tool_msg.h"
#include "stdint.h"
#include "cmsis_nvic.h"
#include "export_fn_rom.h"
#include "flash_programmer.h"
#include "hal_bootmode.h"
#include "hal_cache.h"
#include "hal_chipid.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_norflash.h"
#include "hal_sysfreq.h"
#include "hal_uart.h"
#include "hal_wdt.h"
#include "mpu_cfg.h"
#include "hwtimer_list.h"
#include "plat_addr_map.h"
#include "pmu.h"
#include "stdint.h"
#include "string.h"
#include "tool_msg.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "norflash_drv.h"
#ifdef CHIP_HAS_USB
#include "usb_cdc.h"
#endif
#ifdef __ARMCC_VERSION
#include "link_sym_armclang.h"
#endif
#include "ramrun_flash_test.h"

static const enum HAL_UART_ID_T dld_uart =
#if defined(UART1_BASE) && defined(DOWNLOAD_UART)
    (HAL_UART_ID_0 + DOWNLOAD_UART);
#else
    HAL_UART_ID_0;
#endif

extern uint32_t __StackTop[];
extern uint32_t __StackLimit[];
extern uint32_t __pgm_bss_start__[];
extern uint32_t __pgm_bss_end__[];

int send_debug_event(const void *buf, size_t len)
{
    return 0;
}

static int uart_download_enabled(void)
{
#ifdef SINGLE_WIRE_DOWNLOAD
    return true;
#endif
    return !!(hal_sw_bootmode_get() & HAL_SW_BOOTMODE_DLD_TRANS_UART);
}
bool  task_yield(void)
{
   return true;
}

#if defined(FLASH_CHIP_ERASE) || defined(FLASH_ERASE_PROGRAM) || defined(FLASH_WRITE_PATTERN_SEQ) ||\
    defined(FLASH_WRITE_PATTERN) || defined(FLASH_READ_PATTERN) || defined(FLASH_READ_PATTERN_SEQ)
#ifndef FLASH_VERIFY
#define FLASH_VERIFY
#endif
#endif

#ifdef FLASH_CURRENT_TEST
#ifdef FLASH_VERIFY
#ERR: FLASH_CURRENT_TEST cannot open FLASH_VERIFY
#endif
#endif

// #define READ_USE_READ_FUNCTION
#define FLASH_CURRENT_KEEP_TIME_MS (10*1000)

static uint32_t test_case_bmp[HAL_FLASH_ID_NUM] = {0x0, };
static uint32_t test_case_result[HAL_FLASH_ID_NUM] = {0x0, };

uint8_t w_buff[FLASH_TEST_BUFF_SIZE];
uint8_t r_buff[FLASH_TEST_BUFF_SIZE];

uint8_t base_val = 0x55;

#ifndef READ_LOOP_COUNT
#define READ_LOOP_COUNT 20
#endif

void _set_pattern_seq(uint8_t *buff, uint8_t val, uint32_t len)
{
    uint32_t i;
    uint8_t val1 = val;
    bool is_plus = val == 0 ? true : false;

    for(i = 0; i < len; i++) {
        if(is_plus) {
            buff[i] = val1++;
        } else {
            buff[i] = val1--;
        }
    }
}

void _count_down(uint32_t sec_num, uint8_t *tra)
{
    uint32_t start_time,end_time;

    TRACE(1, "%s", tra);
    TRACE(1, "count down %d seconds...", sec_num);
    TRACE_FLUSH();
    start_time = hal_sys_timer_get();
    do {
        if(sec_num == 0) {
            break;
        }
        end_time = hal_sys_timer_get();
        if(TICKS_TO_MS(end_time - start_time) >= 1000) {
            TRACE_FLUSH();
            start_time = hal_sys_timer_get();
            sec_num --;
        }
    }while(1);

    TRACE(1, "%s start", tra);
    TRACE_FLUSH();
}

void flash_test_set_test_case_bmp(enum HAL_FLASH_ID_T id, uint32_t case_id)
{
    test_case_bmp[id] |= case_id;
}

void flash_test_set_test_case_pass(enum HAL_FLASH_ID_T id, uint32_t case_id)
{
    test_case_result[id] |= case_id;
}

bool flash_test_get_test_case_result(enum HAL_FLASH_ID_T id)
{
    TRACE(1, "[TEST BMP]: 0x%08x, [TEST RESULT]: 0x%08x", test_case_bmp[id], test_case_result[id]);
    if(test_case_result[id] == test_case_bmp[id]) {
        return true;
    } else {
        return false;
    }
}

uint32_t get_flash_base_addr(enum HAL_FLASH_ID_T id)
{
    if(id == HAL_FLASH_ID_0) {
        return FLASH_NC_BASE;
    }
#ifdef FLASH1_NC_BASE
    else if(id == HAL_FLASH_ID_1) {
        return FLASH1_NC_BASE;
    }
#endif
#ifdef FLASH2_NC_BASE
    else if(id == HAL_FLASH_ID_2) {
        return FLASH2_NC_BASE;
    }
#endif

    return FLASH_NC_BASE;
}

#if defined(FLASH_CALIB_SEQ_PATTERN)
static void _write_calib_seq_pattern(enum HAL_FLASH_ID_T id)
{
#define CALIB_SEQ_PATTERN_DATA                  \
    { \
        /* QSPI */ \
        0xF0F0F0F0, 0xA5A5A5A5, 0x00FF00FF, 0x55AA55AA, \
        /* OSPI */ \
        0xFF00FF00, 0xAA55AA55, 0xFF00FF00, 0xAA55AA55, \
        0xFFFF0000, 0xFFFF0000, 0xAAAA5555, 0xAAAA5555, \
    }
    uint32_t data[] =  CALIB_SEQ_PATTERN_DATA;
    uint32_t addr;

    if(id == HAL_FLASH_ID_0) {
        addr = FLASH0_CALIB_SEQ_ADDR;
    }
#ifdef FLASH1_CTRL_BASE
    else if (id == HAL_FLASH_ID_1) {
        addr = FLASH1_CALIB_SEQ_ADDR;
    }
#endif
#ifdef FLASH2_CTRL_BASE
    else if (id == HAL_FLASH_ID_2) {
        addr = FLASH2_CALIB_SEQ_ADDR;
    }
#endif
    else {
        ASSERT(0, "%s: invalid id, id = %d", __func__, id);
    }
    TRACE_IMM(1, "%s: addr = 0x%x", __func__, addr);
    hal_norflash_erase(id, addr, FLASH_SECTOR_SIZE);
    hal_norflash_write(id, addr, (uint8_t*)data, sizeof(data));
}

#endif
void before_open(void)
{
    TRACE(1, "IDLE(BEFORE OPEN)");
    uint32_t start_time = hal_sys_timer_get();
    uint32_t end_time;

    do {
       end_time = hal_sys_timer_get();
       if(TICKS_TO_MS(end_time - start_time) >= FLASH_CURRENT_KEEP_TIME_MS) {
           break;
       }
    }while(1);
    TRACE(1, "IDLE(BEFORE OPEN) done");
    TRACE_FLUSH();
}

void flash_test_idle(void)
{
    uint32_t start_time = hal_sys_timer_get();
    uint32_t end_time;

    TRACE(1, "FLASH IDLE");
    TRACE_FLUSH();
    do {
       osDelay(1000);
       end_time = hal_sys_timer_get();
       if(TICKS_TO_MS(end_time - start_time) >= FLASH_CURRENT_KEEP_TIME_MS) {
           break;
       }
    } while(1);
    TRACE(1, "FLASH IDLE done");
    TRACE_FLUSH();
}

void flash_test_read(enum HAL_FLASH_ID_T id)
{
    volatile uint32_t *flash_base = (uint32_t*)get_flash_base_addr(id);
    uint32_t total_size = 0;
    volatile uint32_t i;
    uint8_t val = 0;
    uint32_t read_time = 0;
    uint32_t start, end;

    TRACE(1, "FLASH READ, ADDR = 0x%x", (uint32_t)flash_base);
    hal_norflash_get_size(id, &total_size,  NULL, NULL, NULL);
#ifdef FLASH_TEST_SIZE
    total_size = FLASH_TEST_SIZE;
#else
    total_size = total_size;
#endif

    start = hal_sys_timer_get();
    while(1) {
        for(i = 0; i < total_size; i++) {
            val = *(flash_base + i);
            //TRACE(1, "@0x%x val = 0x%02x",(uint32_t)(flash_base + i), val);
            //TRACE_FLUSH();
        }
        end = hal_sys_timer_get();
        read_time = TICKS_TO_MS(end - start);
        if(read_time > FLASH_CURRENT_KEEP_TIME_MS) {
            break;
        } else {
             TRACE(1, "FLASH READ: %dms", read_time);
        }
    }
    TRACE(1, "val = 0x%02x", val);
    TRACE(1, "FLASH READ done");
}

int flash_test_program(enum HAL_FLASH_ID_T id)
{
    uint32_t *flash_base = (uint32_t*)get_flash_base_addr(id);
    uint32_t total_size = 0, sector_size = 0;
    uint32_t addr;
    uint32_t i;
    uint32_t err_cnt = 0;
    uint8_t *p = NULL;

    p = p;
    hal_norflash_get_size(id, &total_size,  NULL, &sector_size, NULL);
#ifdef FLASH_TEST_SIZE
    total_size = FLASH_TEST_SIZE;
#else
    total_size = total_size;
#endif
    TRACE(1, "FLASH PRORAM, ADDR = 0x%x, SIZE = 0x%x PATTERN = 0x%2x",
            (uint32_t)flash_base, total_size, base_val);
    memset(w_buff, base_val, sizeof(w_buff));
    base_val = base_val == 0x55 ? 0xAA : 0x55;

    for(i = 0; i < total_size/sizeof(w_buff); i++) {
        addr = (uint32_t)flash_base + i*sizeof(w_buff);
        hal_norflash_write(id, addr, w_buff, sizeof(w_buff));

#ifdef FLASH_VERIFY
       // hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, sizeof(w_buff));
       // hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, sizeof(w_buff));
        uint32_t j;

#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
        if(id == HAL_FLASH_ID_0) {
            p = (uint8_t*)addr;
        } else {
            p = (uint8_t*)r_buff;
            hal_norflash_read(id, addr, r_buff, sizeof(r_buff));
        }
#else
        p = (uint8_t*)addr;
#endif

        uint32_t block_err_cnt = 0;
        for(j = 0; j < sizeof(w_buff); j++) {
            if(p[j] != w_buff[j]) {
                TRACE(1, "%s: @0x%08x(0x%02x) != (0x%02x)", __func__, addr + j, p[j], w_buff[j]);
                TRACE_FLUSH();
                err_cnt ++;
                block_err_cnt ++;
                goto _ERR;
            }
        }

        if((i) % 256 == 0 && i > 0) {
            TRACE(1, "PROGRAM VERIFY@0x%08x done", addr);
        }

#else
        if((i) % 256 == 0 && i > 0) {
            TRACE(1, "PROGRAM @0x%08x done", addr);
        }

#endif
    }

    if(err_cnt > 0) {
        TRACE(1, "%s: error bytes: 0x%x", __func__, err_cnt);
        TRACE_FLUSH();
        goto _ERR;
    }

#ifdef FLASH_VERIFY
    TRACE(1, "FLASH PROGRAM<with verify> PASS");
#else
    TRACE(1, "FLASH PROGRAM done");
#endif
    return 0;
_ERR:
#ifdef FLASH_VERIFY
    TRACE(1, "FLASH PROGRAM<with verify> NG");
#else
    TRACE(1, "FLASH PROGRAM fail");
#endif
    return err_cnt;
}

int flash_test_chip_erase(enum HAL_FLASH_ID_T id)
{
    uint32_t *flash_base = (uint32_t*)get_flash_base_addr(id);
    uint32_t total_size = 0, sector_size = 0;
    uint32_t addr = 0;
    uint32_t i;
    uint32_t err_cnt = 0;
    uint32_t start_time,end_time;
    uint8_t *p = NULL;

    SET_TEST_CASE_BMP(id, TEST_CASE_CHIP_ERASE);
    addr = addr;
    p = p;
    hal_norflash_get_size(id, &total_size,  NULL, &sector_size, NULL);
#ifdef FLASH_TEST_SIZE
    total_size = FLASH_TEST_SIZE;
#else
    total_size = total_size;
#endif

#ifdef FLASH_VERIFY
    TRACE(1, "FLASH CHIP ERASE<with verify>, ADDR = 0x%x, SIZE = 0x%x", (uint32_t)flash_base, total_size);
#else
    TRACE(1, "FLASH CHIP ERASE, ADDR = 0x%x, SIZE = 0x%x", (uint32_t)flash_base, total_size);
#endif
    memset(w_buff, 0, sizeof(w_buff));
    start_time = hal_sys_timer_get();
    hal_norflash_erase_chip(id);
    end_time = hal_sys_timer_get();
    for(i = 0; i < total_size/sizeof(w_buff); i++) {
        addr = (uint32_t)flash_base + i*sizeof(w_buff);
        //hal_norflash_write(id, addr, w_buff, sizeof(w_buff));
        //hal_norflash_erase(id, addr, sizeof(w_buff));
#ifdef FLASH_VERIFY
        //hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, sizeof(w_buff));
        //hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, sizeof(w_buff));
        uint32_t j;
#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
        if(id == HAL_FLASH_ID_0) {
            p = (uint8_t*)addr;
        } else {
            p = (uint8_t*)r_buff;
            hal_norflash_read(id, addr, r_buff, sizeof(r_buff));
        }
#else
        p = (uint8_t*)addr;
#endif
        uint32_t block_err_cnt = 0;
        for(j = 0; j < sizeof(r_buff); j++) {
            if(p[j] != 0xff) {
                err_cnt ++;
                block_err_cnt ++;
                TRACE(1, "%s: @0x%08x (0x%02x) != (0xff)", __func__, addr + j, p[j]);
                TRACE_FLUSH();
                goto _ERR;
            }
        }
        if(block_err_cnt == 0) {
            //TRACE(1, "%s: @0x%08x verify done", __func__, addr + j);
            //TRACE_FLUSH();
        }
#endif
    }

    if(err_cnt > 0) {
        TRACE(1, "%s: error bytes: 0x%x", __func__, err_cnt);
        TRACE_FLUSH();
        goto _ERR;
    }
#ifdef FLASH_VERIFY
    TRACE(1, "FLASH CHIP ERASE: %d(ms)", TICKS_TO_MS(end_time - start_time));
    TRACE(1, "FLASH CHIP ERASE<with verify> PASS");
#else
    TRACE(1, "FLASH CHIP ERASE TIME: %d(ms)", TICKS_TO_MS(end_time - start_time));
    TRACE(1, "FLASH CHIP ERASE PASS");
#endif
    SET_TEST_CASE_PASS(id, TEST_CASE_CHIP_ERASE);
    return 0;
_ERR:
#ifdef FLASH_VERIFY
    TRACE(1, "FLASH CHIP ERASE<with verify> NG");
#else
    TRACE(1, "FLASH CHIP ERASE fail");
#endif
    return 1;
}

int _flash_test_erase(enum HAL_FLASH_ID_T id)
{
    uint32_t *flash_base = (uint32_t*)get_flash_base_addr(id);
    uint32_t total_size = 0, sector_size = 0;
    uint32_t addr = 0;
    uint32_t i;
    uint32_t err_cnt = 0;
    uint8_t *p = NULL;

    addr = addr;
    p = p;
    hal_norflash_get_size(id, &total_size,  NULL, &sector_size, NULL);
#ifdef FLASH_TEST_SIZE
        total_size = FLASH_TEST_SIZE;
#else
        total_size = total_size;
#endif

    TRACE(1, "FLASH ERASE, ADDR = 0x%x, SIZE = 0x%x, ERASE_SIZE = 0x%x", (uint32_t)flash_base, total_size, sizeof(w_buff));

    memset(w_buff, 0, sizeof(w_buff));

    for(i = 0; i < total_size/sizeof(w_buff); i++) {
        addr = (uint32_t)flash_base + i*sizeof(w_buff);
        hal_norflash_erase(id, addr, sizeof(w_buff));
#ifdef FLASH_VERIFY
        //hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, sizeof(w_buff));
        //hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, sizeof(w_buff));
        uint32_t j;
#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
        if(id == HAL_FLASH_ID_0) {
            p = (uint8_t*)addr;
        }
        else {
            p = (uint8_t*)r_buff;
            hal_norflash_read(id, addr, r_buff, sizeof(r_buff));
        }
#else
        p = (uint8_t*)addr;
#endif
        uint32_t block_err_cnt = 0;
        for(j = 0; j < sizeof(w_buff); j++) {
            if(p[j] != 0xff) {
                err_cnt ++;
                block_err_cnt ++;
                TRACE(1, "%s: @0x%08x (0x%02x) != (0xff)", __func__, addr + j, p[j]);
                TRACE_FLUSH();
#ifndef  FLASH_TEST_SCAN_ALL
                goto _ERR;
#endif
            }
        }
        // if(block_err_cnt == 0) {
            //TRACE(1, "%s: @0x%08x verify done", __func__, addr + j);
            //TRACE_FLUSH();
        if((i) % 256 == 0 && i > 0) {
            TRACE(1, "ERASE VERIFY@0x%08x done", addr);
        }
#else
        if((i) % 256 == 0 && i > 0) {
            TRACE(1, "ERASE @0x%08x done", addr);
        }
#endif

    }

    if(err_cnt > 0) {
        TRACE(1, "%s: error bytes: 0x%x", __func__, err_cnt);
        TRACE_FLUSH();
        goto _ERR;
    }
#ifdef FLASH_VERIFY
    TRACE(1, "FLASH ERASE<with verify> PASS");
#else
    TRACE(1, "FLASH ERASE done");
#endif
    return 0;
_ERR:
#ifdef FLASH_VERIFY
        TRACE(1, "FLASH ERASE<with verify> NG");
#else
        TRACE(1, "FLASH ERASE fail");
#endif
    return err_cnt;
}

void flash_write_pattern_seq(enum HAL_FLASH_ID_T id)
{
    uint32_t *flash_base = (uint32_t*)get_flash_base_addr(id);
    uint32_t total_size = 0, sector_size = 0;
    uint32_t addr;
    uint32_t i,j = 0;
    uint32_t err_cnt = 0;
    int ret;
    uint8_t *p = NULL;
    uint8_t val = 0;

    SET_TEST_CASE_BMP(id, TEST_CASE_WRITE_PATTERN_SEQ);
    j = j; p = p;
    hal_norflash_get_size(id, &total_size,  NULL, &sector_size, NULL);
#ifdef FLASH_TEST_SIZE
    total_size = FLASH_TEST_SIZE;
#else
    total_size = total_size;
#endif

    TRACE(1, "FLASH WRITE PATTERN TEST, ADDR = 0x%x, SIZE = 0x%x, PATTERN = 0x00,0x01...0xff", (uint32_t)flash_base, total_size);

    for(i = 0; i < sizeof(w_buff); i++) {
        w_buff[i] = val++;
    }

    for(i = 0; i < total_size/sizeof(w_buff); i++) {
        addr = (uint32_t)flash_base + i*sizeof(w_buff);

        ret = hal_norflash_erase(id, addr, sizeof(w_buff));
        if(ret) {
            TRACE(1, "%s: hal_norflash_erase(0x%x) fail. ret = %d", __func__, addr, ret);
            TRACE_FLUSH();
        }
#ifdef FLASH_VERIFY
        uint32_t block_err_cnt = 0;
#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
        if(id == HAL_FLASH_ID_0) {
            p = (uint8_t*)addr;
        } else {
            p = (uint8_t*)r_buff;
            hal_norflash_read(id, addr, r_buff, sizeof(r_buff));
        }
#else
        p = (uint8_t*)addr;
#endif
        for(j = 0; j < sizeof(w_buff); j++) {
            if(p[j] != 0xff) {
                TRACE(1, "%s: ERASE VERIFY @0x%08x(0x%02x) != (0xff)", __func__, addr + j, p[j]);
                TRACE_FLUSH();
                DUMP8("0x%x,", p + j, 16);
                TRACE_FLUSH();
                err_cnt ++;
                block_err_cnt ++;
#ifndef  FLASH_TEST_SCAN_ALL
                goto _ERR;
#endif
            }
        }
#endif
        ret = hal_norflash_write(id, addr, w_buff, sizeof(w_buff));
        if(ret) {
            TRACE(1, "%s: hal_norflash_write(0x%08x) fail. ret = %d", __func__, addr, ret);
            TRACE_FLUSH();
        }

#ifdef FLASH_VERIFY
       // hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, sizeof(w_buff));
       // hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, sizeof(w_buff));

#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
        if(id == HAL_FLASH_ID_0) {
            p = (uint8_t*)addr;
        }
        else {
            p = (uint8_t*)r_buff;
            hal_norflash_read(id, addr, r_buff, sizeof(r_buff));
        }
#else
        p = (uint8_t*)addr;
#endif
        for(j = 0; j < sizeof(w_buff); j++) {
            if(p[j] != w_buff[j]) {
                TRACE(1, "%s: WRITE VERIFY @0x%08x(0x%02x) != (0x%02x)", __func__, addr + j, p[j], w_buff[j]);
                TRACE_FLUSH();
                DUMP8("0x%x,", p + j, 16);
                TRACE_FLUSH();
                err_cnt ++;
                block_err_cnt ++;
#ifndef  FLASH_TEST_SCAN_ALL
                goto _ERR;
#endif
            }
        }

        if((i % 256 == 0) && block_err_cnt == 0) {
           TRACE(1, "FLASH WRITE PATTERN TEST: @0x%08x verify done", addr);
           TRACE_FLUSH();
        }
        i ++;
#endif

    }

    if(err_cnt > 0) {
        TRACE(1, "%s: error bytes: 0x%x", __func__, err_cnt);
        TRACE_FLUSH();
        goto _ERR;
    }

    TRACE(1, "FLASH WRITE PATTERN TEST PASS");
    SET_TEST_CASE_PASS(id, TEST_CASE_WRITE_PATTERN_SEQ);
    return;
_ERR:
    TRACE(1, "FLASH WRITE PATTERN TEST NG");

}

void flash_read_pattern_seq(enum HAL_FLASH_ID_T id)
{
    uint32_t *flash_base = (uint32_t*)get_flash_base_addr(id);
    uint32_t total_size = 0, sector_size = 0;
    uint32_t addr = 0;
    uint32_t i,j = 0;
    uint32_t err_cnt = 0;
    uint8_t *p = NULL;
    uint8_t val = 0;

    SET_TEST_CASE_BMP(id, TEST_CASE_READ_PATTERN_SEQ);
    j = j; p = p; addr = addr;
    hal_norflash_get_size(id, &total_size,  NULL, &sector_size, NULL);
#ifdef FLASH_TEST_SIZE
    total_size = FLASH_TEST_SIZE;
#else
    total_size = total_size;
#endif

    TRACE(1, "FLASH READ PATTERN TEST, ADDR = 0x%x, SIZE = 0x%x, PATTERN = 0x00,0x01...0xff", (uint32_t)flash_base, total_size);
    for(i = 0; i < sizeof(w_buff); i++) {
        w_buff[i] = val++;
    }

    for(i = 0; i < total_size/sizeof(w_buff); i++) {
        addr = (uint32_t)flash_base + i*sizeof(w_buff);

#ifdef FLASH_VERIFY
        uint32_t block_err_cnt = 0;
#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
        if(id == HAL_FLASH_ID_0) {
            p = (uint8_t*)addr;
        } else {
            p = (uint8_t*)r_buff;
            hal_norflash_read(id, addr, r_buff, sizeof(r_buff));
        }
#else
        p = (uint8_t*)addr;
#endif
        for(j = 0; j < sizeof(w_buff); j++) {
            if(p[j] != w_buff[j]) {
                TRACE(1, "%s: VERIFY @0x%08x(0x%02x) != (0x%02x)", __func__, addr + j, p[j], w_buff[j]);
                TRACE_FLUSH();
                DUMP8("0x%x,", p + j, 16);
                TRACE_FLUSH();
                err_cnt ++;
                block_err_cnt ++;
#ifndef  FLASH_TEST_SCAN_ALL
                goto _ERR;
#endif
            }
        }

        if((i % 256 == 0) && block_err_cnt == 0) {
           TRACE(1, "FLASH READ PATTERN TEST: @0x%08x verify done", addr);
           TRACE_FLUSH();
        }
        i ++;
#endif
    }

    if(err_cnt > 0) {
        TRACE(1, "%s: error bytes: 0x%x", __func__, err_cnt);
        TRACE_FLUSH();
        goto _ERR;
    }

    TRACE(1, "FLASH READ PATTERN TEST PASS");
    SET_TEST_CASE_PASS(id, TEST_CASE_READ_PATTERN_SEQ);
    return;
_ERR:
    TRACE(1, "FLASH READ PATTERN TEST NG");

}

void flash_test_read_sfdt(enum HAL_FLASH_ID_T id)
{
    uint8_t addr = 0xff;
    uint8_t val = 0;
    uint32_t i;
    int ret;

    SET_TEST_CASE_BMP(id, TEST_CASE_READ_SFDT);
    TRACE(1, "FLASH READ SFDT");
    TRACE_FLUSH();
    for(i = 0; i <= 0xff; i++) {
        addr = i;
        ret = hal_norflash_read_sfdp_reg(id, addr, &val, sizeof(val));
        if(ret) {
            goto _ERR;
        }
        TRACE(1, "SFDP[%02x] = 0x%x", addr, val);
    }
    TRACE(1, "FLASH READ SFDT PASS");
    TRACE_FLUSH();
    SET_TEST_CASE_PASS(id, TEST_CASE_READ_SFDT);
    return;
_ERR:
    TRACE(1, "FLASH READ SFDT NG");
    TRACE_FLUSH();
}

#ifdef FLASH_TEST_READ_SR
void flash_test_read_sr(enum HAL_FLASH_ID_T id)
{
    uint16_t val = 0;
#ifdef FLASH_DUAL_CHIP
    uint16_t val1 = 0;
#endif

    SET_TEST_CASE_BMP(id, TEST_CASE_READ_SFDT);
    TRACE(1, "FLASH READ SR");
    TRACE_FLUSH();

#ifdef FLASH_DUAL_CHIP
    norflash_pre_operation(id);
    norflash_dual_chip_read_status(id, &val, &val1);
    norflash_post_operation(id);
    TRACE(1, "DUAL CHIP FLASH[%d] STATUS: 0x%04X, STATUS1: 0x%04X", id, val, val1);
#else
    norflash_pre_operation(id);
    norflash_read_status(id, &val);
    norflash_post_operation(id);
    TRACE(1, "FLASH[%d] STATUS: 0x%04X", id,  val);
#endif

    TRACE(1, "FLASH READ SR PASS");
    TRACE_FLUSH();
    SET_TEST_CASE_PASS(id, TEST_CASE_READ_SFDT);
    return;
}

#endif

int _flash_test_write_pattern(enum HAL_FLASH_ID_T id, uint8_t *pattern)
{
    uint32_t *flash_base = (uint32_t*)get_flash_base_addr(id);
    uint32_t total_size = 0, sector_size = 0, pattern_size = 0;
    uint32_t page_num;
    uint32_t addr;
    uint32_t addr_1;
    uint32_t i,j = 0;
    uint32_t err_cnt = 0;
    int ret;
    uint8_t *p = NULL;
    uint32_t index = 0;
    uint32_t n = 0;
    j = j; p = p;
    uint32_t block_err_cnt = 0;

    block_err_cnt = block_err_cnt; index = index;

    TRACE(1, "WRITE PATTERN TEST, ADDR = 0x%x, pattern: page[0]_0x%02x, page[1]_0x%02x",
             (uint32_t)flash_base, pattern[0],pattern[1]);
    hal_norflash_get_size(id, &total_size,  NULL, &sector_size, NULL);
#ifdef FLASH_TEST_SIZE
    total_size = FLASH_TEST_SIZE;
#else
    total_size = total_size;
#endif

    pattern_size = 512;
    for(i = 0; i < total_size/sizeof(w_buff); i++) {
        addr = (uint32_t)flash_base + i*sizeof(w_buff);
        for(page_num = 0; page_num < sizeof(r_buff)/pattern_size; page_num ++) {
            addr_1 = addr +  page_num * pattern_size;
            if(i == 0) {
                if(page_num == 0) {
                    n = 0;
                } else {
                    if(page_num % 4 == 0) {
                        n = n;
                    } else {
                        n = n == 0 ? 1:0;
                    }
                }
            } else {
                if(page_num % 4 == 0) {
                    n = n;
                } else {
                    n = n == 0 ? 1:0;
                }
            }

            if(pattern[0] == 0x00 && pattern[1] == 0x01) {
                _set_pattern_seq(w_buff, 0, pattern_size);
            } else if(pattern[0] == 0x01 && pattern[1] == 0x00) {
                _set_pattern_seq(w_buff, 0xff, pattern_size);
            } else {
                memset(w_buff, pattern[n], pattern_size);
            }

            //TRACE(1, "%s: write 0x%x, pattern: 0x%02x", __func__, addr_1, pattern[n]);
            ret = hal_norflash_write(id, addr_1, w_buff, pattern_size);
            if(ret) {
                TRACE(1, "%s: hal_norflash_write(0x%08x) fail. ret = %d", __func__, addr_1, ret);
                TRACE_FLUSH();
            }

#ifdef FLASH_VERIFY
           // hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, sizeof(w_buff));
           // hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, sizeof(w_buff));

#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
            if(id == HAL_FLASH_ID_0) {
                p = (uint8_t*)addr_1;
            } else {
                p = (uint8_t*)r_buff;
                hal_norflash_read(id, addr_1, r_buff, sizeof(r_buff));
            }
#else
            p = (uint8_t*)addr_1;
#endif
            for(j = 0; j < pattern_size; j++) {
                if(p[j] != w_buff[j]) {
                    TRACE(1, "%s: WRITE VERIFY @0x%08x(0x%02x) != (0x%02x)", __func__, addr_1 + j, p[j], w_buff[j]);
                    TRACE_FLUSH();
                    DUMP8("0x%x,", p + j, 16);
                    TRACE_FLUSH();
                    err_cnt ++;
                    block_err_cnt ++;
#ifndef  FLASH_TEST_SCAN_ALL
                    goto _ERR;
#endif
                }
            }
#endif

        }

        if((i % 256 == 0) && block_err_cnt == 0) {
           TRACE(1, "WRITE PATTERN TEST: @0x%08x verify done", addr);
           TRACE_FLUSH();
        }

    }

    if(err_cnt > 0) {
        TRACE(1, "%s: error bytes: 0x%x", __func__, err_cnt);
        TRACE_FLUSH();
        goto _ERR;
    }
    TRACE(1, "WRITE PATTERN TEST: ADDR = 0x%x, pattern: page[0]_0x%02x, page[1]_0x%02x",
    (uint32_t)flash_base, pattern[0], pattern[1]);
    TRACE(1, "WRITE PATTERN TEST PASS");
    TRACE_FLUSH();
    return 0;
_ERR:
    TRACE(1, "WRITE PATTERN TEST, ADDR = 0x%x, pattern: page[0]_0x%02x, page[1]_0x%02x",
        (uint32_t)flash_base, pattern[0],
pattern[1]);
    TRACE(1, "WRITE PATTERN TEST FAIL");
    TRACE_FLUSH();
    return 1;
}

int _flash_test_read_pattern(enum HAL_FLASH_ID_T id, uint8_t *pattern)
{
    uint32_t *flash_base = (uint32_t*)get_flash_base_addr(id);
    uint32_t total_size = 0, sector_size = 0, pattern_size = 0;
    uint32_t page_num;
    uint32_t addr;
    uint32_t addr_1 = 0;
    uint32_t i,j = 0;
    uint8_t *p = NULL;
    uint32_t index = 0;
    uint32_t n = 0;

    j = j; p = p; index = index; addr_1 = addr_1;

    TRACE(1, "READ PATTERN TEST, ADDR = 0x%x, pattern: page[0]_0x%02x, page[1]_0x%02x",
            (uint32_t)flash_base, pattern[0],pattern[1]);
    hal_norflash_get_size(id, &total_size,  NULL, &sector_size, NULL);
#ifdef FLASH_TEST_SIZE
    total_size = FLASH_TEST_SIZE;
#else
    total_size = total_size;
#endif

    pattern_size = 512;

    for(i = 0; i < total_size/sizeof(w_buff); i++) {
        addr = (uint32_t)flash_base + i*sizeof(w_buff);
        for(page_num = 0; page_num < sizeof(r_buff)/pattern_size; page_num ++) {
            addr_1 = addr +  page_num * pattern_size;
            if(i == 0) {
                if(page_num == 0) {
                    n = 0;
                } else {
                    if(page_num % 4 == 0) {
                        n = n;
                    } else {
                        n = n == 0 ? 1:0;
                    }
                }
            } else {
                if(page_num % 4 == 0) {
                    n = n;
                } else {
                    n = n == 0 ? 1:0;
                }
            }

            if(pattern[0] == 0x00 && pattern[1] == 0x01) {
                _set_pattern_seq(w_buff, 0, pattern_size);
            } else if(pattern[0] == 0x01 && pattern[1] == 0x00) {
                _set_pattern_seq(w_buff, 0xff, pattern_size);
            } else {
                memset(w_buff, pattern[n], pattern_size);
            }

            //TRACE(1, "%s: write 0x%x", __func__, addr_1);

#if 1 //def FLASH_VERIFY

            // hal_cache_invalidate(HAL_CACHE_ID_I_CACHE, addr, sizeof(w_buff));
            // hal_cache_invalidate(HAL_CACHE_ID_D_CACHE, addr, sizeof(w_buff));

#ifdef NO_SUBSYS_FLASH_ADDR_ACCESS
            if(id == HAL_FLASH_ID_0) {
                p = (uint8_t*)addr_1;
            } else {
                p = (uint8_t*)r_buff;
                hal_norflash_read(id, addr_1, r_buff, sizeof(r_buff));
            }
#else
            p = (uint8_t*)addr_1;
#endif
            for(j = 0; j < pattern_size; j++) {
                if(p[j] != w_buff[j]) {
                    TRACE(1, "%s: VERIFY FAIL @0x%08x(0x%02x) != (0x%02x)", __func__, addr_1 + j, p[j], w_buff[j]);
                    TRACE_FLUSH();
                    DUMP8("0x%x,", p + j, 16);
                    TRACE_FLUSH();
#ifndef  FLASH_TEST_SCAN_ALL
                    goto _ERR;
#endif
                }
            }
            //TRACE(1, "%s: write 0x%x done", __func__, addr_1);
            //TRACE(1, "%s: @0x%08x verify done", __func__, addr_1);
#endif
        }
        if(i % 256 == 0) {
           TRACE(1, "READ PATTERN TEST: @0x%08x verify done", addr);
           TRACE_FLUSH();
        }

    }

    //TRACE(1, "READ PATTERN TEST, ADDR = 0x%x, pattern: page[0]_0x%02x, page[1]_0x%02x",
    //         (uint32_t)flash_base,
    //         pattern[0],
    //         pattern[1]);
    TRACE(1, "READ PATTERN TEST, PASS");
    TRACE_FLUSH();
    return 0;
#ifndef  FLASH_TEST_SCAN_ALL
_ERR:
#endif
    //TRACE(1, "READ PATTERN TEST, ADDR = 0x%x, pattern: page[0]_0x%02x, page[1]_0x%02x", (uint32_t)flash_base, pattern[0], pattern[1]);
    TRACE(1, "READ PATTERN TEST, NG");TRACE_FLUSH();
    return 1;
}

#ifdef FLASH_UART0
void _reopen(void)
{
    hal_trace_close();
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
    for(uint32_t i = 0; i < 5; i++) {
        TRACE(1, "WAIT...%d", i);
        TRACE_FLUSH();
        osDelay(1000);
    }
}
#endif

void flash_test_current(enum HAL_FLASH_ID_T id)
{
    SET_TEST_CASE_BMP(id, TEST_CASE_CURRENT);
    TRACE(1, "FLASH CURRENT TEST");
    TRACE(1, "\n");
    flash_test_chip_erase(id);

    TRACE(1, "\n");
    _count_down(3,(uint8_t*)"FLASH PROGRAM");
    flash_test_program(id);

    TRACE(1, "\n");
    _count_down(3,(uint8_t*)"FLASH READ");
    flash_test_read(id);

    TRACE(1, "\n");
    _count_down(3,(uint8_t*)"FLASH ERASE");
    _flash_test_erase(id);

    TRACE(1, "\n");
    _count_down(3,(uint8_t*)"FLASH IDLE");
    flash_test_idle();


    TRACE(1, "\n");
    TRACE(1, "FLASH CURRENT TEST done");
    SET_TEST_CASE_PASS(id, TEST_CASE_CURRENT);
}

void flash_test_write_pattern(enum HAL_FLASH_ID_T id)
{
    uint8_t pattern[2] = {0x55, 0xAA,};
    int ret;

    SET_TEST_CASE_BMP(id, TEST_CASE_WRITE_PATTERN);
 #ifdef FLASH_PATTERN_00FF
    pattern[0] = 0x00;
    pattern[1] = 0xFF;
 #endif

 #ifdef FLASH_PATTERN_FF00
    pattern[0] = 0xFF;
    pattern[1] = 0x00;
 #endif

 #ifdef FLASH_PATTERN_55AA
    pattern[0] = 0x55;
    pattern[1] = 0xAA;
 #endif

 #ifdef FLASH_PATTERN_AA55
    pattern[0] = 0xAA;
    pattern[1] = 0x55;
 #endif

 #ifdef FLASH_PATTERN_0001
    pattern[0] = 0x00;
    pattern[1] = 0x01;
 #endif

 #ifdef FLASH_PATTERN_0100
    pattern[0] = 0x01;
    pattern[1] = 0x00;
 #endif

    TRACE(1, "FLASH WRITE PATTERN TEST");
    TRACE(1, "\n");
    ret = _flash_test_erase(id);
    if(ret) {
        goto _ERR;
    }

    ret = _flash_test_write_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }

    TRACE(1, "\n");
    TRACE(1, "FLASH WRITE PATTERN TEST DONE");
    SET_TEST_CASE_PASS(id, TEST_CASE_WRITE_PATTERN);
    return;
 _ERR:
    TRACE(1, "\n");
    TRACE(1, "FLASH WRITE PATTERN TEST NG");
    return;
}

void flash_test_read_pattern(enum HAL_FLASH_ID_T id)
{
    uint8_t pattern[2] = {0x55, 0xAA,};
    uint32_t test_num = 0;
    const uint32_t read_loop_count = READ_LOOP_COUNT;
    int ret;

    SET_TEST_CASE_BMP(id, TEST_CASE_READ_PATTERN);
 #ifdef FLASH_PATTERN_00FF
    pattern[0] = 0x00;
    pattern[1] = 0xFF;
 #endif

 #ifdef FLASH_PATTERN_FF00
    pattern[0] = 0xFF;
    pattern[1] = 0x00;
 #endif

 #ifdef FLASH_PATTERN_55AA
    pattern[0] = 0x55;
    pattern[1] = 0xAA;
 #endif

 #ifdef FLASH_PATTERN_AA55
    pattern[0] = 0xAA;
    pattern[1] = 0x55;
 #endif

 #ifdef FLASH_PATTERN_0001
    pattern[0] = 0x00;
    pattern[1] = 0x01;
 #endif

 #ifdef FLASH_PATTERN_0100
    pattern[0] = 0x01;
    pattern[1] = 0x00;
 #endif

    TRACE(1, "FLASH READ PATTERN TEST");
    TRACE(1, "\n");
    TRACE(1, "read count = %d", read_loop_count);
    do {
        TRACE(1, "test num = %d", test_num);
        ret = _flash_test_read_pattern(id, pattern);
        if(ret) {
            goto _ERR;
        }
        test_num ++;
        TRACE(1, "\n");
    }while(test_num < read_loop_count);

    TRACE(1, "FLASH READ PATTERN TEST done");
    SET_TEST_CASE_PASS(id, TEST_CASE_READ_PATTERN);
    return;
_ERR:
    TRACE(1, "FLASH ERASE PROGRAM TEST NG");
    return;
}


void flash_erase_program_test(enum HAL_FLASH_ID_T id)
{
    int ret;

    SET_TEST_CASE_BMP(id, TEST_CASE_ERASE_PROGRAM);
    TRACE(1, "FLASH ERASE PROGRAM TEST");
    TRACE(1, "\n");
    ret = _flash_test_erase(id);
    if(ret) {
        goto _ERR;
    }

    ret = flash_test_program(id);
    if(ret) {
        goto _ERR;
    }

    ret = _flash_test_erase(id);
    if(ret) {
        goto _ERR;
    }
    ret = flash_test_program(id);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");
    TRACE(1, "FLASH ERASE PROGRAM TEST DONE");
    SET_TEST_CASE_PASS(id, TEST_CASE_ERASE_PROGRAM);
    return;
_ERR:
    TRACE(1, "\n");
    TRACE(1, "FLASH ERASE PROGRAM TEST NG");

}

// CHIP_ERASE -> WRITE CKBD(00FF) -> READ CKBD(00FF) ->
// CHIP_ERASE -> WRITE ICKBD(FF00) -> READ ICKBD(FF00) ->
// CHIP_ERASE
void flash_customized_1(enum HAL_FLASH_ID_T id)
{
    int ret;
    uint8_t pattern[2];
    uint32_t *reg = (uint32_t*)0x400000F4;

    SET_TEST_CASE_BMP(id, TEST_CASE_CUSTOMIZED_1);
    TRACE(1, "FLASH CUSTOMIZED_1 TEST");
    TRACE(1, "\n");

    ret = flash_test_chip_erase(id);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    pattern[0] = 0x00;
    pattern[1] = 0xFF;
    ret = _flash_test_write_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = _flash_test_read_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = flash_test_chip_erase(id);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    pattern[0] = 0xFF;
    pattern[1] = 0x00;
    ret = _flash_test_write_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = _flash_test_read_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = flash_test_chip_erase(id);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");
    TRACE(1, "FLASH CUSTOMIZED_1 TEST DONE");
    *reg = 0x9A55;
    SET_TEST_CASE_PASS(id, TEST_CASE_CUSTOMIZED_1);
    return;
_ERR:
    TRACE(1, "\n");
    TRACE(1, "FLASH CUSTOMIZED_1 TEST NG");
    *reg = 0xFA11;
}


// CHIP_ERASE -> WRITE CKBD(00FF) -> READ CKBD(00FF) ->
// CHIP_ERASE -> WRITE ICKBD(FF00) -> READ ICKBD(FF00) ->
// CHIP_ERASE -> WRITE SEQ  (0001) -> READ SEQ  (0001) ->
// CHIP_ERASE

void flash_customized_2(enum HAL_FLASH_ID_T id)
{
    int ret;
    uint8_t pattern[2];
    // uint32_t *reg = (uint32_t*)0x400000F4;

    SET_TEST_CASE_BMP(id, TEST_CASE_CUSTOMIZED_2);
    TRACE(1, "FLASH CUSTOMIZED_2 TEST");
    TRACE(1, "\n");

    ret = flash_test_chip_erase(id);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    pattern[0] = 0x00;
    pattern[1] = 0xFF;
    ret = _flash_test_write_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = _flash_test_read_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = flash_test_chip_erase(id);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    pattern[0] = 0xFF;
    pattern[1] = 0x00;
    ret = _flash_test_write_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = _flash_test_read_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = flash_test_chip_erase(id);
    if(ret) {
        goto _ERR;
    }

    pattern[0] = 0x00;
    pattern[1] = 0x01;
    ret = _flash_test_write_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = _flash_test_read_pattern(id, pattern);
    if(ret) {
        goto _ERR;
    }
    TRACE(1, "\n");

    ret = flash_test_chip_erase(id);
    if(ret) {
        goto _ERR;
    }

    TRACE(1, "\n");
    TRACE(1, "FLASH CUSTOMIZED_2 TEST DONE");

    // *reg = 0x9A55;
    SET_TEST_CASE_PASS(id, TEST_CASE_CUSTOMIZED_2);
    return;
_ERR:
    TRACE(1, "\n");
    TRACE(1, "FLASH CUSTOMIZED_2 TEST NG");
    // *reg = 0xFA11;
}


void flash_test_dump(enum HAL_FLASH_ID_T id)
{

    uint32_t *flash_base = (uint32_t*)get_flash_base_addr(id);
    uint32_t total_size = 0;
    uint32_t i;
    uint32_t read_time = 0;
    uint32_t start, end;
    const uint32_t line_len = 16;

    SET_TEST_CASE_BMP(id, TEST_CASE_DUMP);
    hal_norflash_get_size(id, &total_size,  NULL, NULL, NULL);
#ifdef FLASH_TEST_SIZE
    total_size = FLASH_TEST_SIZE;
#else
    total_size = total_size;
#endif

    TRACE(1, "FLASH DUMP, ADDR = 0x%x, TOTAL SIZE: 0x%x",
        (uint32_t)flash_base, total_size);
    start = hal_sys_timer_get();

    for(i = 0; i < total_size/line_len; i++) {
        //val = *(flash_base + i*line_len);
        //TRACE(1, "@0x%x val = 0x%02x",(uint32_t)(flash_base + i), val);
        //TRACE_FLUSH();
        DUMP8("0x%02x ",(uint8_t*)flash_base + i*line_len, line_len);
        TRACE_FLUSH();
    }
    end = hal_sys_timer_get();
    read_time = TICKS_TO_MS(end - start);
    TRACE(1, "FLASH DUMP: %dms", read_time);
    TRACE(1, "FLASH DUMP done");
    SET_TEST_CASE_PASS(id, TEST_CASE_DUMP);
}

#if defined(FLASH1_CTRL_BASE) && defined(CHIP_BEST2003) && defined(USE_MULTI_FLASH)
static void _init_flash1(void)
{
    hal_cmu_set_flash0_size(HAL_FLASH0_SIZE_32M);
    hal_cmu_flash1_io_enable();
    hal_cmu_clock_enable(HAL_CMU_MOD_H_FLASH1);
    hal_cmu_clock_enable(HAL_CMU_MOD_O_FLASH1);
    hal_cmu_reset_clear(HAL_CMU_MOD_H_FLASH1);
    hal_cmu_reset_clear(HAL_CMU_MOD_O_FLASH1);
}
#endif

static void _flash_test(void)
{
    TRACE(1, "%s",__func__);
#if 0
    uint32_t *reg = (uint32_t*)0x40000004;
    *reg = 0x1;
    while(1);
#endif
    int ret;
    int boot_flash_ret = -1;
    uint8_t flash_id[HAL_NORFLASH_DEVICE_ID_LEN];
#ifdef FLASH_DUAL_CHIP
    uint8_t flash_id1[HAL_NORFLASH_DEVICE_ID_LEN];
#endif
    struct HAL_NORFLASH_CONFIG_T cfg;
    enum HAL_FLASH_ID_T flash_ctrl_id;

#ifdef FLASH_CURRENT_IDLE_BEFORE_OPEN
    before_open();
#endif

    cfg = *hal_norflash_get_init_config();
#ifdef FLASH_USED_QSPI
    hal_iomux_set_flash_qspi();
    TRACE(1, "CALL hal_iomux_set_flash_qspi");
#endif
#if defined(FLASH1_CTRL_BASE) && defined(CHIP_BEST2003) && defined(USE_MULTI_FLASH)
    _init_flash1();
#endif
    for (flash_ctrl_id = HAL_FLASH_ID_0; flash_ctrl_id < HAL_FLASH_ID_NUM; flash_ctrl_id++) {
#ifdef FLASH_DUAL_CHIP
        if (FLASH_IS_DUAL_CHIP(flash_ctrl_id)) {
            TRACE(0, "### DUAL-CHIP ###");
        } else {
            TRACE(0, "### SINGLE-CHIP ###");
        }
#endif
        ret = hal_norflash_open(flash_ctrl_id, &cfg);
#ifdef FLASH_DUAL_CHIP
        if (FLASH_IS_DUAL_CHIP(flash_ctrl_id)) {
            hal_norflash_dual_chip_get_id(flash_ctrl_id, flash_id, flash_id1, ARRAY_SIZE(flash_id));
            TRACE(0, "FLASH_ID:%u: %02X-%02X-%02X / %02X-%02X-%02X", flash_ctrl_id,
                flash_id[0], flash_id[1], flash_id[2],
                flash_id1[0], flash_id1[1], flash_id1[2]);
        } else
#endif
        {
            do {
                hal_norflash_get_id(flash_ctrl_id, flash_id, ARRAY_SIZE(flash_id));
                TRACE(0, "FLASH_ID:%u: %02X-%02X-%02X", flash_ctrl_id, flash_id[0], flash_id[1], flash_id[2]);
                if(flash_ctrl_id == 0) {
                    break;
                }
            }while(0);
        }

        if (ret) {
            TRACE(0, "hal_norflash_open(%d) ret = %d", flash_ctrl_id, ret);
        } else {
#ifdef FLASH_UNIQUE_ID
            uint8_t unique_id[HAL_NORFLASH_UNIQUE_ID_LEN + HAL_NORFLASH_CP_ID_LEN];
#ifdef FLASH_DUAL_CHIP
            if (FLASH_IS_DUAL_CHIP(flash_ctrl_id)) {
                uint8_t unique_id1[HAL_NORFLASH_UNIQUE_ID_LEN + HAL_NORFLASH_CP_ID_LEN];
                hal_norflash_dual_chip_get_unique_id(flash_ctrl_id, unique_id, unique_id1, ARRAY_SIZE(unique_id));
                TRACE(0, "UNIQUE_ID:%u:A:", flash_ctrl_id);
                DUMP8("%02X ", unique_id, ARRAY_SIZE(unique_id));
                TRACE(0, "UNIQUE_ID:%u:B:", flash_ctrl_id);
                DUMP8("%02X ", unique_id1, ARRAY_SIZE(unique_id));
            } else
#endif
            {
                hal_norflash_get_unique_id(flash_ctrl_id, unique_id, ARRAY_SIZE(unique_id));
                TRACE(0, "UNIQUE_ID:%u:", flash_ctrl_id);
                DUMP8("%02X ", unique_id, ARRAY_SIZE(unique_id));
            }
#endif
            hal_norflash_show_sfdp_check_param(flash_ctrl_id);
            hal_norflash_show_calib_result(flash_ctrl_id);
            if(cfg.mode & HAL_NORFLASH_OP_MODE_DTR) {
                 TRACE(1, "flash(%d) is DTR MODE", flash_ctrl_id);
            } else {
                 TRACE(1, "flash(%d) is SDR MODE", flash_ctrl_id);
            }

#if defined(FLASH_SECURITY_REGISTER) && defined(FLASH_SECURITY_REGISTER_TEST)
            set_flash_valid(flash_ctrl_id);
#endif
            TRACE(1, "FLASH(%d) CFG mode: 0x%08x, opt: 0x%08x", flash_ctrl_id, cfg.mode, cfg.opt);
        }

        if(ret == 0) {
#if defined(FLASH_CALIB_SEQ_PATTERN)
            {
                struct HAL_NORFLASH_CONFIG_T cfg1;
                TRACE(1, "flash(%d) write calib seq pattern", flash_ctrl_id);
                _write_calib_seq_pattern(flash_ctrl_id);
                TRACE(1, "flash(%d) done", flash_ctrl_id);
                memcpy((uint8_t*)&cfg1,(uint8_t*)hal_norflash_get_init_config(),sizeof(cfg1));
                cfg1.opt |= HAL_NORFLASH_OPT_CALIB_SEQ_PATTERN;
                TRACE(1, "flash(%d) reopen", flash_ctrl_id);
                ret = hal_norflash_reopen(flash_ctrl_id, &cfg1);
                if(ret) {
                    TRACE(1, "flash(%d) reopen fail", flash_ctrl_id);
                    continue;
                } else {
                    TRACE(1, "flash(%d) reopen done", flash_ctrl_id);
                }
                hal_norflash_show_calib_result(flash_ctrl_id);
            }
#endif
            TRACE(1, "\n");
            TRACE(1, "FLASH ID: %d", flash_ctrl_id);
#ifdef FLASH_CURRENT_TEST
            TRACE(1, "\n");
            flash_test_current(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#ifdef FLASH_SFDP_TEST
            TRACE(1, "\n");
            flash_test_read_sfdt(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#ifdef FLASH_CHIP_ERASE
            TRACE(1, "\n");
            flash_test_chip_erase(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#ifdef FLASH_TEST_READ_SR
            TRACE(1, "\n");
            flash_test_read_sr(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#ifdef FLASH_ERASE_PROGRAM
            TRACE(1, "\n");
            flash_erase_program_test(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#ifdef FLASH_WRITE_PATTERN_SEQ
            TRACE(1, "\n");
            flash_write_pattern_seq(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#ifdef FLASH_READ_PATTERN_SEQ
            TRACE(1, "\n");
            flash_read_pattern_seq(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#if defined(FLASH_WRITE_PATTERN)
            TRACE(1, "\n");
            flash_test_write_pattern(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#if defined(FLASH_READ_PATTERN)
            TRACE(1, "\n");
            flash_test_read_pattern(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#if defined(FLASH_CUSTOMIZED_1)
            TRACE(1, "\n");
            flash_customized_1(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#if defined(FLASH_CUSTOMIZED_2)
            TRACE(1, "\n");
            flash_customized_2(flash_ctrl_id);
            TRACE(1, "\n");
#endif

#if defined(FLASH_TEST_BL_STRESS)
            flash_test_puya_bl_stress(flash_ctrl_id);
#endif

#if defined(FLASH_TEST_SCRATCH)
            flash_test_puya_scratch(flash_ctrl_id);
#endif

#if defined(FLASH_TEST_PUYA_VT_SCAN)
            flash_test_puya_vt_scan(flash_ctrl_id);
#endif

#if defined(FLASH_TEST_PERFORMANCE)
            flash_test_performance(flash_ctrl_id);
#endif

#if defined(FLASH_SECURITY_REGISTER_TEST)
            flash_test_security(flash_ctrl_id);
#endif

#if defined(FLASH_TEST_DUMP)
            TRACE(1, "\n");
            flash_test_dump(flash_ctrl_id);
            TRACE(1, "\n");
#endif
            if(GET_TEST_CASE_RESULT(flash_ctrl_id)) {
                TRACE(1, "\n[FLASH %d]\nFlash Verify Pass!Flash Verify Pass!Flash Verify Pass!\n", flash_ctrl_id);
            } else {
                TRACE(1, "\n[FLASH %d]\nFlash Verify Failed!Flash Verify Failed!Flash Verify Failed!\n", flash_ctrl_id);
            }
        }
    }

    TRACE(1, "SWITCH I2C");
    TRACE_FLUSH();
    osDelay(1000);
    hal_iomux_set_analog_i2c();
#if 1
    uint32_t *reg = (uint32_t*)0x40000004;
    *reg = 0x1;
    while(1);
#endif
    // Check boot flash status after opening all the flash
    ASSERT(boot_flash_ret == 0, "Failed to open boot norflash: %d", boot_flash_ret);
}

void flash_test_main(void)
{
    uint32_t *dst;

    for (dst = __pgm_bss_start__; dst < __pgm_bss_end__; dst++) {
        *dst = 0;
    }

#ifdef DEBUG
    for (dst = (uint32_t *)(__get_MSP() - 4); dst >= __StackLimit; dst--) {
        *dst = 0xCCCCCCCC;
    }
#endif

    NVIC_InitVectors();
#ifdef UNALIGNED_ACCESS
    SystemInit();
#endif
#ifdef MPU_INIT_TABLE
    // Init memory map
    mpu_boot_cfg();
#endif
    hal_cmu_programmer_setup();
    hal_dma_open();
    hwtimer_init();
#ifdef FLASH1_CTRL_BASE
#ifdef PROGRAMMER_INFLASH
//    boot_flash_ctrl_id = HAL_FLASH_ID_0;
#else
//    boot_flash_ctrl_id = pmu_get_boot_flash_ctrl_id();
#endif
#endif

    bool uart_dld;
    enum HAL_TRACE_TRANSPORT_T transport;
    enum HAL_TRACE_TRANSPORT_T main_trace_transport;
    enum HAL_TRACE_TRANSPORT_T alt_trace_transport;

#if defined(UART2_BASE) && (DEBUG_PORT == 3)
    main_trace_transport = HAL_TRACE_TRANSPORT_UART2;
#elif defined(UART1_BASE) && (DEBUG_PORT == 2)
    main_trace_transport = HAL_TRACE_TRANSPORT_UART1;
#elif (DEBUG_PORT == 1)
    main_trace_transport = HAL_TRACE_TRANSPORT_UART0;
#else
    main_trace_transport = HAL_TRACE_TRANSPORT_QTY;
#endif

#ifdef UART1_BASE
    if ((main_trace_transport - HAL_TRACE_TRANSPORT_UART0) == (dld_uart - HAL_UART_ID_0)) {
        alt_trace_transport = (dld_uart == HAL_UART_ID_0) ? HAL_TRACE_TRANSPORT_UART1 : HAL_TRACE_TRANSPORT_UART0;
    } else {
        alt_trace_transport = main_trace_transport;
    }
#else
    alt_trace_transport = HAL_TRACE_TRANSPORT_QTY;
#endif

    uart_dld = uart_download_enabled();
    transport = uart_dld ? alt_trace_transport : main_trace_transport;

#ifndef NO_UART_IOMUX
    if (transport == HAL_TRACE_TRANSPORT_UART0) {
        hal_iomux_set_uart0();
#ifdef UART1_BASE
    } else {
        if (!uart_dld) {
            hal_iomux_set_analog_i2c();
        }
        if (0) {
        } if (transport == HAL_TRACE_TRANSPORT_UART1) {
            hal_iomux_set_uart1();
#ifdef UART2_BASE
        } if (transport == HAL_TRACE_TRANSPORT_UART2) {
            hal_iomux_set_uart2();
#endif
        }
#endif
    }
#endif
    hal_trace_open(transport);

#ifdef FORCE_ANALOG_I2C
    hal_iomux_set_analog_i2c();
#endif

#ifdef PROGRAMMER_WATCHDOG
    programmer_watchdog_init();
#endif

#ifdef FLASH_UART0
       _reopen();
#else
       hal_iomux_set_analog_i2c();
#endif

   // hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_52M);
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);

    TRACE(1, "CPU freq: %u", hal_sys_timer_calc_cpu_freq(5, 0));
#ifdef CLOCK_OUT_MCU_FLASH
    hal_iomux_set_clock_out();
    hal_cmu_clock_out_enable(HAL_CMU_CLOCK_OUT_MCU_FLASH0);
#endif

    _flash_test();

    SAFE_PROGRAM_STOP();
}

void flash_test_start(void)
{
    // Init Got Base
    GotBaseInit();

    // Set stack pointer
    __set_MSP((uint32_t)__StackTop);
#ifdef __ARM_ARCH_8M_MAIN__
    __set_MSPLIM((uint32_t)__StackLimit);
#endif
    // Always use MSP and set privileged mode
    __set_CONTROL(0);
    __ISB();

    // Jump to main
    flash_test_main();
}
void programmer_start(void) __attribute__((weak,alias("flash_test_start")));

#define EXEC_STRUCT_LOC                 __attribute__((section(".exec_struct")))

const struct exec_struct_t EXEC_STRUCT_LOC exec_struct = {
    .entry = (uint32_t)programmer_start,
    .param = 0,
    .sp = 0,
    .exec_addr = (uint32_t)&exec_struct,
};

