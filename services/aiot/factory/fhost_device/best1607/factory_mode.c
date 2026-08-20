/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "hal_cmu.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_bootmode.h"
#include "hal_norflash.h"
#include "hal_sleep.h"
#include "factory_mode.h"
#include "hal_sysfreq.h"
#include "bwifi_interface.h"
#ifdef RTOS
#include "cmsis_os.h"
#ifdef KERNEL_RTX
#include "rt_Time.h"
#endif
#endif

#ifdef __cplusplus
#define EXTERN_C                        extern "C"
#else
#define EXTERN_C                        extern
#endif

EXTERN_C void rwnx_nonsig_test_mode(void);

static uint8_t rf_test_flags = 0;

uint8_t factory_get_rf_test_flags(void)
{
    return rf_test_flags;
}

void factory_mode_wifi_test(void const *arg)
{
    int POSSIBLY_UNUSED ret;
    uint8_t band = 0;

    TR_INFO(TR_MOD(MAIN), "test band =%d",band);

    rf_test_flags = 1;
#ifndef __WIFI_RF_TEST_ONLY__
    bwifi_init();
#endif
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_MODE);
    hal_sw_bootmode_clear(HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE);
    rwnx_nonsig_test_mode();
    TRACE(0,"exit wifi rf test ");

    while(1) {
        osDelay(1000);
    }

    SAFE_PROGRAM_STOP();
}

osThreadDef(factory_mode_wifi_test, osPriorityAboveNormal, 1, (6144), "wifi_rf_test");
void wifi_rf_test_entry()
{
    if (hal_sw_bootmode_get() & (HAL_SW_BOOTMODE_TEST_MODE | HAL_SW_BOOTMODE_TEST_NOSIGNALINGMODE)) {
        osThreadId thread_id = osThreadCreate(osThread(factory_mode_wifi_test), NULL);
        ASSERT(thread_id != NULL, "Failed to create console thread");
        while (1) {
            osDelay(1000);
        }

    }
}
