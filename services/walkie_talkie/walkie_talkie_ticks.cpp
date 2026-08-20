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
#include "hal_trace.h"
#include "cmsis_os.h"
#include "walkie_talkie_ticks.h"
#include "walkie_talkie_dbg.h"
#include "walkie_talkie_config.h"
#include "hal_timer.h"
#include "hwtimer_list.h"
#include "bt_drv_interface.h"
#include "list.h"

#define MAX_TIMER_HANDER                  (3)

typedef struct
{
    HWTIMER_ID timer_id;
    void (*timer_calllback)(void *param);
    uint32_t prev_time;
    bool is_enable;
    bool is_start_check;
} WALKIE_HW_CAULATE_TIMER;

typedef struct
{
    uint32_t ticks;
    WALKIE_HW_CAULATE_TIMER wt_hw_timer;
    list_t* wt_timer_list;
}WT_TICKS_ENV_T;

typedef struct
{
    void (*handler)(void* param);
    uint32_t timeout;
}WT_TIMER_HDL_T;

osPoolDef (timer_list_mempool, MAX_TIMER_HANDER, WT_TIMER_HDL_T);
static osPoolId timer_list_mempool = NULL;

static WT_TICKS_ENV_T wt_ticks_env;

static void wt_ticks_timer_list_free(void* data)
{
    osPoolFree (timer_list_mempool, data);
}

void wt_ticks_set_hwtimer_start_check(bool flag)
{
    wt_ticks_env.wt_hw_timer.is_start_check = flag;
}

bool wt_ticks_is_hwtimer_start_check()
{
    return wt_ticks_env.wt_hw_timer.is_start_check;
}

static void wt_ticks_timeout_handler(void *param)
{
    WT_TIMER_HDL_T *iter = NULL;
    list_t *list = wt_ticks_env.wt_timer_list;

    hwtimer_start(wt_ticks_env.wt_hw_timer.timer_id, MS_TO_TICKS(WALKIE_HW_TIMER_CYCLE_MS));

    wt_ticks_env.ticks += 1;
    for ( list_node_t *node = list_begin(list); node != list_end(list); node = list_next(node))
    {
        iter = (WT_TIMER_HDL_T*)list_node_data(node);
        if (wt_ticks_env.ticks % iter->timeout == 0)
        {
            iter->handler(param);
        }
    }
}

uint32_t wt_ticks_get_kick_off_ticks()
{
    return wt_ticks_env.wt_hw_timer.prev_time;
}

void wt_ticks_init()
{
    wt_ticks_env.ticks                         = 0;
    wt_ticks_env.wt_hw_timer.timer_id          = NULL,
    wt_ticks_env.wt_hw_timer.timer_calllback   = NULL,
    wt_ticks_env.wt_hw_timer.prev_time         = 0,
    wt_ticks_env.wt_hw_timer.is_enable         = false,
    wt_ticks_env.wt_hw_timer.is_start_check    = false,
    wt_ticks_env.wt_hw_timer.timer_calllback = wt_ticks_timeout_handler;

    if (wt_ticks_env.wt_hw_timer.timer_id == NULL)
    {
        wt_ticks_env.wt_hw_timer.timer_id = hwtimer_alloc(wt_ticks_env.wt_hw_timer.timer_calllback, NULL);
        ASSERT(wt_ticks_env.wt_hw_timer.timer_id, "W-T-TICK:no timer");
    }

    if (NULL == timer_list_mempool)
    {
        timer_list_mempool = osPoolCreate(osPool(timer_list_mempool));
    }
    wt_ticks_env.wt_timer_list =  list_new(wt_ticks_timer_list_free, NULL, NULL);
    ASSERT(wt_ticks_env.wt_timer_list, "W-T-TICK:timer list created fail!");
}

void wt_ticks_deinit()
{
     wt_ticks_env.ticks = 0;
    if (wt_ticks_env.wt_hw_timer.is_enable)
    {
        hwtimer_stop(wt_ticks_env.wt_hw_timer.timer_id);
    }
    hwtimer_free(wt_ticks_env.wt_hw_timer.timer_id);
    wt_ticks_env.wt_hw_timer.timer_id = NULL;

    list_clear(wt_ticks_env.wt_timer_list);
}

void wt_ticks_kick_off()
{
    if (!wt_ticks_env.wt_hw_timer.is_enable)
    {
        hwtimer_start(wt_ticks_env.wt_hw_timer.timer_id, 5 * MS_TO_TICKS(WALKIE_HW_TIMER_CYCLE_MS));
        wt_ticks_env.wt_hw_timer.prev_time = btdrv_syn_get_cis_curr_time();
        wt_ticks_env.wt_hw_timer.is_enable = true;
    }
    else
    {
        LOG_W("W-T-TICK:timer already kick off!");
    }
}

void wt_ticks_stop()
{
    hwtimer_stop(wt_ticks_env.wt_hw_timer.timer_id);
    wt_ticks_env.wt_hw_timer.is_enable = false;
    wt_ticks_env.wt_hw_timer.is_start_check = false;
}

// unit = 10ms
bool wt_ticks_register_handler(uint32_t timeout, void handler(void *param))
{
    bool result;

    if (handler == NULL)
    {
        return false;
    }

    if (list_length(wt_ticks_env.wt_timer_list) >= MAX_TIMER_HANDER)
    {
        LOG_W("MAX_TIMER_HANDER:only support %d timer cb", MAX_TIMER_HANDER);
        return false;
    }

    WT_TIMER_HDL_T* timer_handler = (WT_TIMER_HDL_T*)osPoolCAlloc(timer_list_mempool);
    if (NULL == timer_handler)
    {
        LOG_E("MAX_TIMER_HANDER:Allocate timer handler fail!");
        return false;
    }

    timer_handler->handler  = handler;
    timer_handler->timeout  = timeout;
    result = list_append(wt_ticks_env.wt_timer_list, (void*)timer_handler);

    return result;
}

