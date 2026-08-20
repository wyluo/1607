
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

#if defined(UTILS_ESHELL_EN)

#include "app_eshell.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "eshell.h"
#include "hal_timer.h"
#include "string.h"
#include <stdlib.h>
#define IGNORE_HAL_TIMER_RAW_API_CHECK
#include "hal_timer_raw.h"
#include "hal_timer_fast_irq.h"
#ifdef TIMER2_BASE
#include "hal_timer_user_irq.h"
#endif

#ifdef TIMER2_BASE
#define USER_TIMER_ENABLE   1
#endif

uint32_t timer_id = 0;
uint32_t periodic_timer_cnt = 0;

static POSSIBLY_UNUSED uint32_t periodic_fast_timer_cnt = 0;
#ifdef USER_TIMER_ENABLE
static uint32_t periodic_user_timer_cnt = 0;
#endif

#define FAST_TIMER_SYSFREQ_USER       HAL_SYSFREQ_USER_APP_1
#ifdef USER_TIMER_ENABLE
#define USER_TIMER_SYSFREQ_USER       HAL_SYSFREQ_USER_APP_2
#endif

static void oneshot_timer_handler(uint32_t elapsed)
{
    eshell_putstring("oneshot_timer_handler elapased:%d", elapsed);
    if (timer_id == 0) {
        hal_timer_stop();
    } else if (timer_id == 1) {
        hal_fast_timer_stop();
#ifdef USER_TIMER_ENABLE
    } else if (timer_id == 2) {
        hal_user_timer_stop();
#endif
    }
}

static void periodic_timer_handler(uint32_t elapsed)
{
    periodic_timer_cnt++;
    eshell_putstring("periodic_timer_handler elapased:%d, periodic_timer_cnt:%d", elapsed, periodic_timer_cnt);
}

static void timer_test(uint32_t timer_id, enum HAL_TIMER_TYPE_T intr_type, uint32_t periodic_ms)
{
    void *timer_handler = (intr_type == HAL_TIMER_TYPE_ONESHOT) ? oneshot_timer_handler : \
                          ((intr_type == HAL_TIMER_TYPE_PERIODIC) ? periodic_timer_handler : NULL);
    if (timer_id == 0) {
        hal_timer_setup(intr_type, timer_handler);
        hal_timer_start(MS_TO_TICKS(periodic_ms));
    } else if (timer_id == 1) {
        hal_fast_timer_setup(intr_type, timer_handler);
        hal_fast_timer_start(MS_TO_FAST_TICKS(periodic_ms));
#ifdef USER_TIMER_ENABLE
    } else if (timer_id == 2) {
        hal_user_timer_setup(intr_type, timer_handler);
        hal_user_timer_start(MS_TO_FAST_TICKS(periodic_ms));
#endif
    }
}

static void unitest_timer(int argc, char *argv[])
{
    if (argc < 4) {
        eshell_putstring("Usage: \r\n");
        eshell_putstring("  utest_timer timer_id intr_type(0/1/2) periodic_ms\r\n");
#ifdef USER_TIMER_ENABLE
        eshell_putstring("  timer_id: 0-slow_timer 1-fast_timer 2-user_timer\r\n");
#else
        eshell_putstring("  timer_id: 0-slow_timer 1-fast_timer\r\n");
#endif
        eshell_putstring("  intr_type: 1-oneshot 2-periodic\r\n");
        return;
    }

    timer_id = atoi(argv[1]);
    enum HAL_TIMER_TYPE_T intr_type = (enum HAL_TIMER_TYPE_T)atoi(argv[2]);
    uint32_t periodic_ms = atoi(argv[3]);

#ifdef USER_TIMER_ENABLE
    if ((timer_id < 0) || (timer_id > 2)) {
        eshell_putstring("timer_id err, id_range: 0-slow_timer 1-fast_timer 2-user_timer\r\n");
#else
    if ((timer_id < 0) || (timer_id > 1)) {
        eshell_putstring("timer_id err, id_range: 0-slow_timer 1-fast_timer\r\n");
#endif
        return;
    }
    if ((intr_type < 1) || (intr_type > 2)) {
        eshell_putstring("intr_type err, type_range: 1-oneshot 2-periodic\r\n");
        return;
    }

    timer_test(timer_id, intr_type, periodic_ms);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_UNIT_TEST, "utest_timer", "usage: utest_timer timer_id intr_type(1/2) periodic_ms", unitest_timer);

#endif

