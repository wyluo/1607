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
#ifdef MULTI_CORE_TEST
#include <string.h>
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "mem_test.h"
#include "pt_app.h"
#include "pt_app_cli.h"

//#define WORK_QUEUE_TEST

#ifdef WORK_QUEUE_TEST
static enum PT_WORK_RET_T test_work_entry(pt_work_param_t *param)
{
    static int round = 0;

    enum PT_WORK_RET_T ret = PT_WORK_RET_CONTINUE;

    TRACE(0, "[%s]: round: %d", __func__, round);
    hal_sys_timer_delay(MS_TO_TICKS(10));
    round++;

    if (round > 5) {
        ret = PT_WORK_RET_SUCCESS;
    }
    return ret;
}

static void test_work_exit(enum PT_WORK_RET_T ret)
{
    if (ret == PT_WORK_RET_CONTINUE) {
        TRACE(0, "=====> TEST TASK CONTINUE ...");
    } else {
        if (ret == PT_WORK_RET_SUCCESS) {
            TRACE(0, "=====> TEST TASK SUCCESS !!!");
        } else {
            TRACE(0, "=====> TEST TASK ERROR ###");
        }
    }
}
#endif

#if defined(MULTI_CORE_TEST_WITH_CPU)
static enum PT_WORK_RET_T cpu_test_entry(pt_work_param_t *param)
{
#ifdef CPU_TEST
    mem_test_run_case_by_id(MTEST_CASE_CPU);
#endif

#ifdef CPU_MP_TEST
    mem_test_run_case_by_id(MTEST_CASE_CPU_MAX_PWR);
#endif

    return PT_WORK_RET_SUCCESS;
}
#endif

#ifdef MULTI_CORE_TEST_WITH_DMA
int mem_test_entry_dma(uint32_t times, bool start);
static enum PT_WORK_RET_T dma_test_entry(pt_work_param_t *param)
{
#ifdef DMA_TEST
    int ret;

    ret = mem_test_entry_dma(1, true);
    if (ret) {
        mem_test_set_module_state(MTEST_MODULE_DMA, MTEST_CASE_DMA_XFER, MEM_TEST_FAILED);
        mem_test_save_error2(MTEST_ERRCODE_DMA, 0, 0, 0);
        mem_test_update_info();
        hal_cmu_simu_fail();
        test_exit();
    }
    mem_test_set_module_state(MTEST_MODULE_DMA, MTEST_CASE_DMA_XFER, MEM_TEST_PASSED);
#endif
    return PT_WORK_RET_SUCCESS;
}
#endif

#ifdef MULTI_CORE_TEST_WITH_FLASH
static enum PT_WORK_RET_T flash_test_entry(pt_work_param_t *param)
{
#if defined(PROGRAMMER) && defined(NORFLASH_TEST)
    norflash_test(NULL);
#endif
    return PT_WORK_RET_SUCCESS;
}
#endif

POSSIBLY_UNUSED static void work_setup(pt_work_entry_t entry, pt_work_param_t param, pt_work_exit_t exit)
{
    pt_work_t work;

    work.entry = entry;
    work.exit  = exit;
    work.param = param;
    pt_work_enqueue(&work);
}


POSSIBLY_UNUSED static void multi_work_setup(void)
{
    pt_work_queue_init();

#ifdef WORK_QUEUE_TEST
    work_setup(test_work_entry, NULL, test_work_exit);
#endif

#ifdef MULTI_CORE_TEST_WITH_CPU
    work_setup(cpu_test_entry, NULL, NULL);
#endif

#ifdef MULTI_CORE_TEST_WITH_FLASH
    work_setup(flash_test_entry, NULL, NULL);
#endif

#ifdef MULTI_CORE_TEST_WITH_DMA
    work_setup(dma_test_entry, NULL, NULL);
#endif

}

POSSIBLY_UNUSED static void multi_work_stop(void)
{
#ifdef MULTI_CORE_TEST_WITH_DMA
    mem_test_entry_dma(0, false);
#endif
}

static void multi_core_test_exit(void)
{
    mem_test_init_subsys();
}

int multi_core_test(void *arguments)
{
    int err = 0;
    uint32_t state[8];
    uint32_t time = hal_sys_timer_get();

    mem_test_set_module_tag(MTEST_MODULE_SENS);
    mem_test_set_module_case_tag(MTEST_CASE_SENS_SRAM);

    multi_work_setup();

    err = pt_app_entry((void *)state);
    TRACE(0, "[PT_APP_ENTRY]: cost %d ms", TICKS_TO_MS(hal_sys_timer_get() - time));

    multi_work_stop();

    if (err) {
        TRACE(0, "#### MULTI CORE TEST ERROR %d ####", err);
#ifdef PT_CLI_SENS
        if (state[2] & 0x03) {
            if (state[2] & 0x2) {
                mem_test_set_module_state(MTEST_MODULE_SENS, MTEST_CASE_SENS_SRAM, MEM_TEST_FAILED);
            }
        }
#endif
#ifdef PT_CLI_BTH
        if (state[2] & 0x0C) {
            if (state[2] & 0x4) {
                mem_test_set_module_state(MTEST_MODULE_BTH, MTEST_CASE_BTHCI, MEM_TEST_FAILED);
            }
            if (state[2] & 0x8) {
                mem_test_set_module_state(MTEST_MODULE_BTH, MTEST_CASE_BTH_SRAM, MEM_TEST_FAILED);
            }
        }
#endif
#ifdef PT_CLI_DSP
        if (state[2] & 0x30) {
            mem_test_set_module_state(MTEST_MODULE_DSP, MTEST_CASE_DSP_SRAM, MEM_TEST_FAILED);
        }
#endif
        mem_test_save_error2(MTEST_ERRCODE_MULTI, state[0], state[1], state[2]);
        mem_test_update_info();
        hal_cmu_simu_fail();
        test_exit();
    } else {
        TRACE(0, ">>>> MULTI CORE TEST SUCCESS <<<<");
#ifdef PT_CLI_BTH
        mem_test_set_module_state(MTEST_MODULE_BTH,  MTEST_CASE_BTHCI,     MEM_TEST_PASSED);
        mem_test_set_module_state(MTEST_MODULE_BTH,  MTEST_CASE_BTH_SRAM,  MEM_TEST_PASSED);
#elif defined(BTHCI_TEST)
        mem_test_set_module_state(MTEST_MODULE_BTHCI,  MTEST_CASE_BTHCI,     MEM_TEST_PASSED);
#endif
#ifdef PT_CLI_SENS
        mem_test_set_module_state(MTEST_MODULE_SENS, MTEST_CASE_SENS_SRAM, MEM_TEST_PASSED);
#endif
#ifdef PT_CLI_DSP
        mem_test_set_module_state(MTEST_MODULE_DSP,  MTEST_CASE_DSP_SRAM,  MEM_TEST_PASSED);
#endif
    }
    multi_core_test_exit();
    return err;
}

MTEST_CASE_DEF(multi_core_test_inst,
    "MULTI_CORE_TEST",
    MTEST_MODULE_BTH,
    MTEST_CASE_BTH_SRAM,
    MTEST_ERRCODE_BTHCI,
    multi_core_test,
    NULL,
    NULL);

#endif
