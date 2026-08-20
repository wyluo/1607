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
#ifndef __MEM_TEST_H__
#define __MEM_TEST_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_trace.h"
#include "hal_uart.h"

#ifdef MTEST_NO_TRACE
#define MT_TRACE(n, str, ...)   TRACE_DUMMY(n, str, ##__VA_ARGS__)
#else
#define MT_TRACE(n, str, ...)   hal_uart_printf(str, ##__VA_ARGS__)
#endif

#include "mem_test_base.h"
#include "mem_test_app.h"

int shm_full_test(void *arguments);

int bthci_test(void *arguments);

int multi_core_test(void *arguments);

int graphic_test(void *arguments);

int cpu_test(void *arguments);

int cpu_max_pwr_test(void *arguments);

int dma_test(void *arguments);

int norflash_test(void *arguments);

int norflash_simple_test(void *arguments);

int mtest_gpadc_test(void *arguments);

int spi_interrupt_test(void *arguments);

int spi_itf_test(void *arguments);

int cap_sens_itf_test(void *arguments);

int mem_test_cp(void *arguments);

int single_uart_test(void *arguments);

int mtest_pmu_wdt_test(void *arguments);

void sleep_test(void);

void audio_test(void);

void mem_test(void);

void bth_mem_test(void);

void bt_calib_test(void);

void mem_test_misc_handler(int flag);

void mtest_load_flash_bin_test(void);

#ifdef __cplusplus
}
#endif

#endif

