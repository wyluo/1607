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
#ifndef __MEM_TEST_CASE_IMPORT_H__
#define __MEM_TEST_CASE_IMPORT_H__

#ifdef __cplusplus
extern "C" {
#endif

/* The instance for each test case */
extern MTEST_CASE_INST_T cpu_test_inst;

extern MTEST_CASE_INST_T cpu_mp_test_inst;

extern MTEST_CASE_INST_T dma_test_inst;

extern MTEST_CASE_INST_T pmu_wdt_test_inst;

extern MTEST_CASE_INST_T gpadc_test_inst;

extern MTEST_CASE_INST_T cap_sens_test_inst;

extern MTEST_CASE_INST_T spi_irq_test_inst;

extern MTEST_CASE_INST_T spi_itf_test_inst;

extern MTEST_CASE_INST_T graphic_test_inst;

extern MTEST_CASE_INST_T bthci_test_inst;

extern MTEST_CASE_INST_T multi_core_test_inst;

extern MTEST_CASE_INST_T shm_test_inst;

extern MTEST_CASE_INST_T single_uart_test_inst;

extern MTEST_CASE_INST_T cp_test_inst;

extern MTEST_CASE_INST_T norflash_test_inst;

extern MTEST_CASE_INST_T psram_test_inst;

extern MTEST_CASE_INST_T psram_window_test_inst;
/* TODO: Add new test case instance here */

/* The instance list */
static MTEST_CASE_INST_T *mt_inst_list[] = {
#ifdef SHM_TEST
    &shm_test_inst,
#endif

#if defined(MULTI_CORE_TEST)
    &multi_core_test_inst,
#elif defined(BTHCI_TEST)
    &bthci_test_inst,
#endif

#ifdef GRAPHIC_TEST
    &graphic_test_inst,
#endif

#ifdef CPU_TEST
    &cpu_test_inst,
#endif

#ifdef CPU_MP_TEST
    &cpu_mp_test_inst,
#endif

#if defined(DMA_TEST) && !defined(MULTI_CORE_TEST_WITH_DMA)
    &dma_test_inst,
#endif

#if defined(NORFLASH_TEST) && !defined(MULTI_CORE_TEST_WITH_FLASH)
    &norflash_test_inst,
#endif

#ifdef GPADC_TEST
    &gpadc_test_inst,
#endif

#ifdef SPI_TEST
#ifdef SPI_IRQ_TEST
    &spi_irq_test_inst,
#endif

#ifdef PMU_ITF_TEST
    &spi_itf_test_inst,
#endif
#endif /* SPI_TEST */

#ifdef CAP_SENS_ITF_TEST
    &cap_sens_test_inst,
#endif

#ifdef PSRAM_WINDOW_TEST_FT
    &psram_window_test_inst,
#endif

#ifdef PSRAM_PROD_TEST
    &psram_test_inst,
#endif

#if defined(CP_IN_SAME_EE) && defined(CP_TEST)
    &cp_test_inst,
#endif

#ifdef SINGLE_UART_TEST
    &single_uart_test_inst,
#endif

#ifdef PMU_WDT_LOAD_TEST
    &pmu_wdt_test_inst,
#endif

    /* TODO: Add new test case instance here */

    NULL,
};

#ifdef __cplusplus
}
#endif

#endif
