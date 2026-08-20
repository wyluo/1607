/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "stdlib.h"
#include "hal_cache.h"
#include "hal_psram.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "plat_addr_map.h"
#include "mem_test.h"
#include "mem_test_base.h"

#ifdef PSRAM_WINDOW_TEST_FT

static uint8_t ft_width0 = 0, ft_width1 = 0;
static uint8_t ft_len0 = 0, ft_len1 = 0;

void psram_window_2d_analysis(void * const array, uint8_t row_column_num, uint8_t inc_delay, int byte_pos, const struct HAL_PSRAM_RECTANGLE_T *new_rectangle)
{
    if (byte_pos == 0) {
        ft_len0 = (new_rectangle ->x_end - new_rectangle ->x_start) * inc_delay;
        ft_width0 = (new_rectangle ->y_end - new_rectangle ->y_start) * inc_delay;
    } else {
        ft_len1 = (new_rectangle ->x_end - new_rectangle ->x_start) * inc_delay;
        ft_width1 = (new_rectangle ->y_end - new_rectangle ->y_start) * inc_delay;
    }
}

uint32_t psram_window_scan_test(void)
{
    uint32_t code = 0;

    // pmu_open();
    hal_psram_window_2d_cb_register(psram_window_2d_analysis);
    hal_psram_init();
    TRACE_IMM(0, "psram window%x:(0x%x, 0x%x)", 0, ft_len0, ft_width0);
    code |= (ft_len0 << 8) | ft_width0;
    TRACE_IMM(0, "psram window%x:(0x%x, 0x%x)", 1, ft_len1, ft_width1);
    code |= (ft_len1 << 24) | (ft_width1 << 16);

    return code;

}

static int mem_test_psram_window_test(void *param)
{
    uint32_t code = 0;
    mtest_info_t *info = NULL;

    TRACE(1, "%s: start", __func__);

    hal_cmu_simu_tag(MTEST_MODULE_PSRAM);
    mem_test_set_module_tag(MTEST_MODULE_PSRAM);
    mem_test_set_module_state(MTEST_MODULE_PSRAM, MTEST_CASE_PSRAM_WINDOW, MEM_TEST_FAILED);

    info = mtest_get_mt_info();

    code = psram_window_scan_test();
    info->psram_info[0] = code & (0xffff);
    info->psram_info[1] = code >> 16;

    mem_test_set_module_state(MTEST_MODULE_PSRAM, MTEST_CASE_PSRAM_WINDOW, MEM_TEST_PASSED);
    TRACE(1, "========> PSRAM WINDOW TEST SUCCESS !!");
    return 0;
}

MTEST_CASE_DEF(psram_window_test_inst,
    "PSRAM_WINDOW_TEST",
    MTEST_MODULE_PSRAM,
    MTEST_CASE_PSRAM_WINDOW,
    MTEST_ERRCODE_PSRAM,
    mem_test_psram_window_test,
    NULL,
    NULL);
#endif
