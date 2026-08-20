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
#include "hal_timer.h"
#include "hal_trace.h"

static uint32_t create_flag = 0;

static uint32_t cpu_freq = 0;
static uint32_t pre_ticks = 0;
static uint32_t start_ticks = 0;
static uint32_t end_ticks = 0;
static uint32_t used_mips = 0;

void calculate_mips_create(void)
{
    ASSERT(create_flag == 0, "[%s] calculate mips has been created", __func__);

    cpu_freq = hal_sys_timer_calc_cpu_freq(100, 0) / 1000000;
    TRACE(1,"\nsys freq calc : %d M\n", cpu_freq);

    create_flag = 1;
}

void calculate_mips_destroy(void)
{
    create_flag = 0;
}

void calculate_mips_run_start(void)
{
    start_ticks = hal_sys_timer_get();
}

void calculate_mips_run_end(void)
{
    end_ticks = hal_sys_timer_get();
    used_mips = (end_ticks - start_ticks) * cpu_freq / (start_ticks - pre_ticks);
    // TRACE(3,"[%s] Usage: %d / %d (ticks).", __func__, end_ticks - start_ticks, start_ticks - pre_ticks);
    TRACE(2,"[%s] Usage: %d (MIPS).", __func__, used_mips);
    pre_ticks = start_ticks;
}