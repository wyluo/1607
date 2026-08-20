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
#if defined(PT_SVR)
#include "string.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"
#if defined(PT_CLI_SENS)
#include "sensor_hub.h"
#endif
#if defined(PT_CLI_BTH)
#include "bt_host.h"
#endif
#include "rpc_pipe.h"
#include "pt_app.h"
#include "pt_app_svr.h"

#if defined(PT_SVR_SENS)
#define SVR_CORE_ID     PT_CORE_SENS
#define SVR_CORE_FREQ   MTEST_SENS_CORE_FREQ
#define SVR_DEV_NAME    "SVR_SENS_CORE"
#endif

#if defined(PT_SVR_BTH)
#define SVR_CORE_ID     PT_CORE_BTH
#define SVR_CORE_FREQ   MTEST_BTH_CORE_FREQ
#define SVR_DEV_NAME    "SVR_BTH_CORE"
#endif

uint32_t mem_test_exec_cb(void *arg);
uint32_t bt_test_exec_cb(void *arg);

void mem_test_entry_dma(uint32_t time, bool start);
int pt_svr_boot(void *arguments)
{
    int r = 0;
    enum PT_CORE_T core = SVR_CORE_ID;

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, SVR_CORE_FREQ);
    TRACE(0, "[%s], CPU freq: %d Hz", SVR_DEV_NAME, hal_sys_timer_calc_cpu_freq(5, 0));

    pt_test_init(PT_MEM_TEST);
    pt_test_init(PT_BT_TEST);

    pt_open(core);

#ifdef MEM_TC
    pt_setup_test(core, 1<<PT_MEM_TEST,  mem_test_exec_cb, NULL);
#endif

#ifdef BTH_TC
    pt_setup_test(core, 1<<PT_BT_TEST,   bt_test_exec_cb, NULL);
#endif

    pt_ping(core);

    while (1) {
        pt_loop(core);
#ifdef PT_SVR_HIGH_LOAD
#ifdef DMA_TEST
        mem_test_entry_dma(1, true);
        mem_test_entry_dma(1, false);
#endif
#ifdef CPU_MP_TEST
void cpu_m33_max_pwr_test(void);
        cpu_m33_max_pwr_test();
#endif
#endif
    }

    return r;
}
#endif /* PT_SVR */

