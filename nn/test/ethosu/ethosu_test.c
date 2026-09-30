/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_sysfreq.h"

#include "ethosu_driver.h"

#ifdef TFLITE_IF_TEST
#include "tflite_if_test.h"
#elif defined(EXECUTORCH_IF_TEST)
#include "executorch_if_test.h"
#elif defined(ETHOSU_DRIVER_TEST)
#include "ethosu_driver_test.h"
#elif defined(ETHOSU_PLATFORM_TEST)
#include "ethosu_platform_test.h"
#endif

// #define U55_CLOCK_OUT

void ethosu_test(uint32_t freq_mhz)
{
    POSSIBLY_UNUSED int user_id = ethosu_bes_open();

    if (freq_mhz == 192) {
#ifdef CORE_SUPPORT_AXI_FREQ
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_APP_0, HAL_CMU_AXI_FREQ_192M);
#endif
        hal_cmu_u55_set_freq(HAL_CMU_U55_FREQ_192M);
    } else if (freq_mhz == 96) {
#ifdef CORE_SUPPORT_AXI_FREQ
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_APP_0, HAL_CMU_AXI_FREQ_96M);
#endif
        hal_cmu_u55_set_freq(HAL_CMU_U55_FREQ_96M);
    } else {
        if (freq_mhz != 24) {
            TRACE(0, "[%s] Don't support this freq(%d), set freq=24M", __func__, freq_mhz);
        }
#ifdef CORE_SUPPORT_AXI_FREQ
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_APP_0, HAL_CMU_AXI_FREQ_24M);
#endif
        hal_cmu_u55_set_freq(HAL_CMU_U55_FREQ_24M);
    }

    TRACE(2, "[%s] CPU freq: %u", __func__, hal_sys_timer_calc_cpu_freq(5, 0));

#ifdef U55_CLOCK_OUT
    hal_iomux_set_clock_out();
    hal_cmu_clock_out_enable((enum HAL_CMU_CLOCK_OUT_ID_T)HAL_CMU_CLOCK_OUT_HP_U55);
#endif

#ifdef TFLITE_IF_TEST
    tflite_if_test();
#elif defined(EXECUTORCH_IF_TEST)
    executorch_if_test();
#elif defined(ETHOSU_DRIVER_TEST)
    ethosu_driver_test();
#elif defined(ETHOSU_PLATFORM_TEST)
    ethosu_platform_test();
#else
    ASSERT(0, "[%s] Enable test case", __func__);
#endif

#ifndef U55_CLOCK_OUT
    ethosu_bes_close(user_id);
#endif
}
