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
#include "plat_addr_map.h"
#include "plat_types.h"
#include "hwtimer_list.h"
#define IGNORE_HAL_TIMER_RAW_API_CHECK
#include "hal_timer_raw.h"
#include "hal_trace.h"
#include "stdio.h"
#include "cmsis.h"

#if defined(ROM_BUILD) && !defined(SIMU) && !defined(FPGA) && !defined(__NuttX__)
#error "The user of raw timer API must be unique. Now rom is using raw timer API."
#endif

#ifdef CHIP_AS_SUBSYS
// Avoid hwtimer reentrance when rmt trace enabled
#define HWTIMER_CHECK_REENT
#endif

#if !(defined(ASYNC_TIMER_V1) || defined(CHIP_BEST2005) || defined(CHIP_BEST2007P) || defined(CHIP_BEST2008))
#define CHECK_ACTIVE_NULL_IN_IRQ
#define CHECK_ACTIVE_ELAPSED_TIME
#endif
#ifdef CHIP_BEST1700
#define IRQ_ELAPSED_TIME_WORKAROUND
#endif

#ifndef HWTIMER_NUM
#define HWTIMER_NUM                     15
#endif

#define HWTIMER_START_DELTA             2

#ifdef HWTIMER_DEBUG
#define HWTIMER_ASSERT(c, s, ...)       \
    do { \
        if (!(c)) { \
            TRACE_FLUSH(); \
            hwtimer_dump(); \
            dump_debug_info(); \
            ASSERT(false, s, ##__VA_ARGS__); \
        } \
    } while (0)
#define SAVE_INFO(op, timer)            save_debug_info(op, __builtin_return_address(0), timer)
#define SAVE_INFO_CALLER(op, timer)     save_debug_info(op, caller, timer)
#define CALLER_PARAM                    , const void *caller
#define CALLER_ARG                      , __builtin_return_address(0)
#else
#define HWTIMER_ASSERT(c, s, ...)       ASSERT(c, s, ##__VA_ARGS__)
#define SAVE_INFO(op, timer)
#define SAVE_INFO_CALLER(op, timer)
#define CALLER_PARAM
#define CALLER_ARG
#endif

enum HWTIMER_STATE_T {
    HWTIMER_STATE_FREE = 0,
    HWTIMER_STATE_ALLOC,
    HWTIMER_STATE_ACTIVE,
    HWTIMER_STATE_FIRED,
    HWTIMER_STATE_CALLBACK,

    HWTIMER_STATE_QTY
};

enum HWTIMER_DEBUG_OP_T {
    HWTIMER_DEBUG_OP_NONE,
    HWTIMER_DEBUG_OP_START,
    HWTIMER_DEBUG_OP_STOP,
    HWTIMER_DEBUG_OP_FIRED,
};

struct HWTIMER_T {
    enum HWTIMER_STATE_T state;
    struct HWTIMER_T *next;
    uint32_t time;
    HWTIMER_CALLBACK_T callback;
    void *param;
};

struct HWTIMER_LIST_T {
    struct HWTIMER_T timer[HWTIMER_NUM];
    struct HWTIMER_T *free;
    struct HWTIMER_T *active;
    struct HWTIMER_T *fired;
};

struct HWTIMER_DEBUG_INFO_T {
    enum HWTIMER_DEBUG_OP_T op;
    uint32_t cur_time;
    uint32_t caller;
    uint32_t timer;
    uint32_t timer_time;
    uint32_t active;
};

static bool hwtimer_inited = false;
static struct HWTIMER_LIST_T hwtimer_list;

static uint32_t err_irq_active_null = 0;
static uint32_t err_irq_early = 0;
#ifdef HWTIMER_CHECK_REENT
static bool hwtimer_in_proc = false;
#endif

#ifdef HWTIMER_DEBUG
static uint32_t err_stop_in_cb = 0;

static struct HWTIMER_DEBUG_INFO_T debug_info[100];
static uint32_t debug_info_idx;

static void save_debug_info(enum HWTIMER_DEBUG_OP_T op, const void *caller, const struct HWTIMER_T *timer)
{
    struct HWTIMER_DEBUG_INFO_T *info;

    info = &debug_info[debug_info_idx];
    debug_info_idx++;
    if (debug_info_idx >= ARRAY_SIZE(debug_info)) {
        debug_info_idx = 0;
    }

    info->op = op;
    info->caller = (uint32_t)caller;
    info->timer = (uint32_t)timer;
    info->timer_time = timer->time;
    info->cur_time = hal_sys_timer_get();
    info->active = (uint32_t)hwtimer_list.active;
}

static void dump_debug_info(void)
{
    uint32_t i;
    uint32_t j;
    uint32_t cur_idx;
    uint32_t lock;
    const char *op_str;
    struct HWTIMER_DEBUG_INFO_T *info;

    lock = int_lock();

    // Save current index before any trace operation to avoid trace changing it (e.g., rmt trace timer)
    cur_idx = debug_info_idx;

    TRACE(TR_ATTR_NO_TS, "------");
    TRACE(TR_ATTR_NO_TS, "HWTIMER DEBUG INFO DUMP:");
    TRACE_FLUSH();

    TRACE(TR_ATTR_NO_TS, "err_irq_active_null=%u", err_irq_active_null);
    TRACE(TR_ATTR_NO_TS, "err_irq_early=%u", err_irq_early);
    TRACE(TR_ATTR_NO_TS, "err_stop_in_cb=%u", err_stop_in_cb);

    for (i = 0; i < ARRAY_SIZE(debug_info); i++) {
        j = cur_idx + i;
        if (j >= ARRAY_SIZE(debug_info)) {
            j -= ARRAY_SIZE(debug_info);
        }
        info = &debug_info[j];
        if (info->op != HWTIMER_DEBUG_OP_NONE) {
            if (info->op == HWTIMER_DEBUG_OP_START) {
                op_str = "START";
            } else if (info->op == HWTIMER_DEBUG_OP_STOP) {
                op_str = "STOP ";
            } else if (info->op == HWTIMER_DEBUG_OP_FIRED) {
                op_str = "FIRE ";
            } else {
                op_str = "BAD  ";
            }
            TRACE(TR_ATTR_NO_TS, "[%2u/0x%08X]: %s lr=0x%08X active=0x%08X timer=0x%08X (0x%08X)",
                i, info->cur_time, op_str, info->caller, info->active, info->timer, info->timer_time);
        }
        if (((i + 1) % 20) == 0) {
            TRACE_FLUSH();
        }
    }

    int_unlock(lock);

    TRACE(TR_ATTR_NO_TS, "------");
    TRACE_OUTPUT_LINEFEED();
    TRACE_FLUSH();
}
#endif

static int hwtimer_set_proc_flag(void)
{
#ifdef HWTIMER_CHECK_REENT
    if (hwtimer_in_proc) {
        return 1;
    }
    hwtimer_in_proc = true;
    // Ensure instruction to set the var has been run
    asm volatile("" ::: "memory");
#endif
    return 0;
}

static void hwtimer_clear_proc_flag(void)
{
#ifdef HWTIMER_CHECK_REENT
    hwtimer_in_proc = false;
#endif
}

static void hwtimer_handler(void)
{
    struct HWTIMER_T *pre;
    struct HWTIMER_T *last;
    uint32_t lock;
    int proc_ret;
    uint32_t cur_time;
    int diff;

    lock = int_lock();
    proc_ret = hwtimer_set_proc_flag();
    if (proc_ret) {
        ASSERT(false, "%s: Failed to set proc flag", __func__);
        goto _exit;
    }

    if (hwtimer_list.active == NULL) {
        err_irq_active_null++;
        TRACE(0, "HWTIMER irq when active is null: might be deleted? %u", err_irq_active_null);
#ifdef CHECK_ACTIVE_NULL_IN_IRQ
        HWTIMER_ASSERT(hal_timer_is_enabled() == 0, "HWTIMER collapsed: irq when active is null");
#endif
        goto _exit;
    }

    cur_time = hal_sys_timer_get();
    diff = (int)(hwtimer_list.active->time - cur_time);
#ifdef IRQ_ELAPSED_TIME_WORKAROUND
    if (diff > 0) {
        cur_time = hal_cmu_retry_sys_timer_get();
        diff = (int)(hwtimer_list.active->time - cur_time);
    }
#endif
    if (diff > 0) {
        err_irq_early++;
        TRACE(0, "HWTIMER irq early (cur=0x%08X act=0x%08X): old active deleted? %u",
            cur_time, hwtimer_list.active->time, err_irq_early);
#ifdef CHECK_ACTIVE_ELAPSED_TIME
        HWTIMER_ASSERT(hal_timer_is_enabled(), "HWTIMER collapsed: irq occurred too early");
#endif
        goto _exit;
    }

    pre = hwtimer_list.active;
    // TODO: Check state here ?
    pre->state = HWTIMER_STATE_FIRED;
    last = hwtimer_list.active->next;
    while (last && (int)(last->time - cur_time) <= 0) {
        pre = last;
        // TODO: Check state here ?
        pre->state = HWTIMER_STATE_FIRED;
        last = last->next;
    }
    pre->next = NULL;
    hwtimer_list.fired = hwtimer_list.active;
    hwtimer_list.active = last;
    if (last) {
        diff = (int)(last->time - cur_time);
        // TODO: Check (diff > 0) here ?
        hal_timer_start(diff);
#ifdef CHECK_ACTIVE_NULL_IN_IRQ
    } else {
        hal_timer_stop();
#endif
    }

    while (hwtimer_list.fired) {
        last = hwtimer_list.fired;
        hwtimer_list.fired = last->next;
        // TODO: Check state here ?
        last->state = HWTIMER_STATE_CALLBACK;
        last->next = NULL;
        SAVE_INFO(HWTIMER_DEBUG_OP_FIRED, last);
        // Now this timer can be restarted, but not stopped or freed
        if (last->callback) {
            hwtimer_clear_proc_flag();
            int_unlock(lock);
            last->callback(last->param);
            lock = int_lock();
            hwtimer_set_proc_flag();
        }
        if (last->state == HWTIMER_STATE_CALLBACK) {
            last->state = HWTIMER_STATE_ALLOC;
        }
    }

_exit:
    if (proc_ret == 0) {
        hwtimer_clear_proc_flag();
    }
    int_unlock(lock);
}

void hwtimer_init(void)
{
    int i;

    if (hwtimer_inited) {
        return;
    }
    hwtimer_inited = true;

    for (i = 0; i < HWTIMER_NUM - 1; i++) {
        hwtimer_list.timer[i].state = HWTIMER_STATE_FREE;
        hwtimer_list.timer[i].next = &hwtimer_list.timer[i + 1];
    }
    hwtimer_list.timer[HWTIMER_NUM - 1].next = NULL;
    hwtimer_list.free = &hwtimer_list.timer[0];
    hwtimer_list.active = NULL;
    hwtimer_list.fired = NULL;
    hal_timer_setup(HAL_TIMER_TYPE_ONESHOT, hwtimer_handler);
}

HWTIMER_ID hwtimer_alloc(HWTIMER_CALLBACK_T callback, void *param)
{
    struct HWTIMER_T *timer;
    uint32_t lock;
    int proc_ret;

    timer = NULL;

    lock = int_lock();
    proc_ret = hwtimer_set_proc_flag();
    if (proc_ret) {
        goto _exit;
    }

    if (hwtimer_list.free != NULL) {
        timer = hwtimer_list.free;
        hwtimer_list.free = hwtimer_list.free->next;
    }

_exit:
    if (proc_ret == 0) {
        hwtimer_clear_proc_flag();
    }
    int_unlock(lock);

    if (timer == NULL) {
        return NULL;
    }

    HWTIMER_ASSERT(timer->state == HWTIMER_STATE_FREE, "HWTIMER-ALLOC: Invalid state: %d", timer->state);
    timer->state = HWTIMER_STATE_ALLOC;
    timer->callback = callback;
    timer->param = param;
    timer->next = NULL;

    return timer;
}

enum E_HWTIMER_T hwtimer_free(HWTIMER_ID id)
{
    enum E_HWTIMER_T ret;
    struct HWTIMER_T *timer;
    uint32_t lock;
    int proc_ret;

    timer = (struct HWTIMER_T *)id;

    if (timer < &hwtimer_list.timer[0] || timer > &hwtimer_list.timer[HWTIMER_NUM - 1]) {
        return E_HWTIMER_INVAL_ID;
    }

    ret = E_HWTIMER_OK;

    lock = int_lock();
    proc_ret = hwtimer_set_proc_flag();
    if (proc_ret) {
        ret = E_HWTIMER_IN_PROC;
        goto _exit;
    }

    if (timer->state != HWTIMER_STATE_ALLOC) {
        ret = E_HWTIMER_INVAL_ST;
        goto _exit;
    }
    timer->state = HWTIMER_STATE_FREE;

    timer->next = hwtimer_list.free;
    hwtimer_list.free = timer;

_exit:
    if (proc_ret == 0) {
        hwtimer_clear_proc_flag();
    }
    int_unlock(lock);

    return ret;
}

static enum E_HWTIMER_T __hwtimer_start_int(HWTIMER_ID id, int update, HWTIMER_CALLBACK_T callback, void *param, unsigned int ticks CALLER_PARAM)
{
    enum E_HWTIMER_T ret;
    struct HWTIMER_T *timer;
    struct HWTIMER_T *pre;
    struct HWTIMER_T *next;
    uint32_t lock;
    uint32_t cur_time;
    int diff;
    int proc_ret;

    if (ticks > HWTIMER_MAX_TICKS) {
        return E_HWTIMER_BAD_TICKS;
    }

    timer = (struct HWTIMER_T *)id;

    if (timer < &hwtimer_list.timer[0] || timer > &hwtimer_list.timer[HWTIMER_NUM - 1]) {
        return E_HWTIMER_INVAL_ID;
    }

    ret = E_HWTIMER_OK;

    lock = int_lock();
    proc_ret = hwtimer_set_proc_flag();
    if (proc_ret) {
        ret = E_HWTIMER_IN_PROC;
        goto _exit;
    }

    if (timer->state != HWTIMER_STATE_ALLOC && timer->state != HWTIMER_STATE_CALLBACK) {
        ret = E_HWTIMER_INVAL_ST;
        goto _exit;
    }
    timer->state = HWTIMER_STATE_ACTIVE;

    if (update) {
        timer->callback = callback;
        timer->param = param;
    }

    cur_time = hal_sys_timer_get();
    timer->time = cur_time + ticks;

    if (hwtimer_list.active == NULL) {
        timer->next = NULL;
        hwtimer_list.active = timer;
        hal_timer_start(ticks);
    } else {
        diff = (int)(hwtimer_list.active->time - cur_time);
#ifdef HWTIMER_DEBUG
        int remain = (int)hal_timer_get_raw_value();
        HWTIMER_ASSERT(remain == 0 || ABS(remain - diff) <= HWTIMER_START_DELTA,
            "HWTIMER-START collapsed: remain=%u diff=%u",
            remain, diff);
#endif
        if (diff > (int)ticks) {
            timer->next = hwtimer_list.active;
            hwtimer_list.active = timer;
            hal_timer_stop();
            hal_timer_start(ticks);
        } else {
            pre = hwtimer_list.active;
            next = hwtimer_list.active->next;
            while (next && (int)(next->time - cur_time) < (int)ticks) {
                pre = next;
                next = next->next;
            }
            pre->next = timer;
            timer->next = next;
        }
    }

    SAVE_INFO_CALLER(HWTIMER_DEBUG_OP_START, timer);

_exit:
    if (proc_ret == 0) {
        hwtimer_clear_proc_flag();
    }
    int_unlock(lock);

    return ret;
}

enum E_HWTIMER_T hwtimer_start(HWTIMER_ID id, unsigned int ticks)
{
    return __hwtimer_start_int(id, 0, NULL, NULL, ticks CALLER_ARG);
}

enum E_HWTIMER_T hwtimer_update_then_start(HWTIMER_ID id, HWTIMER_CALLBACK_T callback, void *param, unsigned int ticks)
{
    return __hwtimer_start_int(id, 1, callback, param, ticks CALLER_ARG);
}

enum E_HWTIMER_T hwtimer_update(HWTIMER_ID id, HWTIMER_CALLBACK_T callback, void *param)
{
    enum E_HWTIMER_T ret;
    struct HWTIMER_T *timer;
    uint32_t lock;
    int proc_ret;

    timer = (struct HWTIMER_T *)id;

    if (timer < &hwtimer_list.timer[0] || timer > &hwtimer_list.timer[HWTIMER_NUM - 1]) {
        return E_HWTIMER_INVAL_ID;
    }

    ret = E_HWTIMER_OK;

    lock = int_lock();
    proc_ret = hwtimer_set_proc_flag();
    if (proc_ret) {
        ret = E_HWTIMER_IN_PROC;
        goto _exit;
    }

    if (timer->state == HWTIMER_STATE_ALLOC || timer->state == HWTIMER_STATE_CALLBACK) {
        timer->callback = callback;
        timer->param = param;
    } else {
        ret = E_HWTIMER_INVAL_ST;
    }

_exit:
    if (proc_ret == 0) {
        hwtimer_clear_proc_flag();
    }
    int_unlock(lock);

    return ret;
}

enum E_HWTIMER_T hwtimer_stop(HWTIMER_ID id)
{
    enum E_HWTIMER_T ret;
    struct HWTIMER_T *timer;
    struct HWTIMER_T *pre;
    struct HWTIMER_T *next;
    uint32_t lock;
    int proc_ret;
    uint32_t cur_time;
    int diff;

    timer = (struct HWTIMER_T *)id;

    if (timer < &hwtimer_list.timer[0] || timer > &hwtimer_list.timer[HWTIMER_NUM - 1]) {
        return E_HWTIMER_INVAL_ID;
    }

    ret = E_HWTIMER_OK;

    lock = int_lock();
    proc_ret = hwtimer_set_proc_flag();
    if (proc_ret) {
        ret = E_HWTIMER_IN_PROC;
        goto _exit;
    }

    if (timer->state == HWTIMER_STATE_ALLOC) {
        // Already stopped
        goto _exit;
    } else if (timer->state == HWTIMER_STATE_ACTIVE) {
        // Active timer
        cur_time = hal_sys_timer_get();
        if (hwtimer_list.active == timer) {
#ifdef HWTIMER_DEBUG
            diff = (int)(hwtimer_list.active->time - cur_time);
            int remain = (int)hal_timer_get_raw_value();
            HWTIMER_ASSERT(remain == 0 || ABS(remain - diff) <= HWTIMER_START_DELTA,
                "HWTIMER-START collapsed: remain=%u diff=%u",
                remain, diff);
#endif
            hal_timer_stop();
            next = hwtimer_list.active->next;
            hwtimer_list.active = next;
            if (next) {
                diff = (int)(next->time - cur_time);
                if (diff < 0) {
                    diff = 0;
                }
                hal_timer_start(diff);
            }
        } else if (hwtimer_list.active) {
            pre = hwtimer_list.active;
            next = hwtimer_list.active->next;
            while (next && next != timer) {
                pre = next;
                next = next->next;
            }
            if (next == timer) {
                pre->next = next->next;
            } else {
                ret = E_HWTIMER_NOT_FOUND;
            }
        } else {
            ret = E_HWTIMER_NOT_FOUND;
        }
        HWTIMER_ASSERT(ret == E_HWTIMER_OK, "HWTIMER-STOP collapsed: active timer 0x%08x not in list 0x%08x",
            (uint32_t)timer, (uint32_t)hwtimer_list.active);
    } else if (timer->state == HWTIMER_STATE_FIRED) {
        // Fired timer
        if (hwtimer_list.fired == timer) {
            // The timer handler is preempted
            hwtimer_list.fired = hwtimer_list.fired->next;
        } else if (hwtimer_list.fired) {
            pre = hwtimer_list.fired;
            next = hwtimer_list.fired->next;
            while (next && next != timer) {
                pre = next;
                next = next->next;
            }
            if (next == timer) {
                pre->next = next->next;
            } else {
                ret = E_HWTIMER_NOT_FOUND;
            }
        } else {
            ret = E_HWTIMER_NOT_FOUND;
        }
        HWTIMER_ASSERT(ret == E_HWTIMER_OK, "HWTIMER-STOP collapsed: fired timer 0x%08x not in list 0x%08x",
            (uint32_t)timer, (uint32_t)hwtimer_list.fired);
    } else if (timer->state == HWTIMER_STATE_CALLBACK) {
        // The timer handler is preempted and timer is being handled
#ifdef HWTIMER_DEBUG
        err_stop_in_cb++;
#endif
        ret = E_HWTIMER_IN_CALLBACK;
    } else {
        // Invalid state
        ret = E_HWTIMER_INVAL_ST;
    }

    if (ret == E_HWTIMER_OK) {
        timer->state = HWTIMER_STATE_ALLOC;
        timer->next = NULL;
    }

    SAVE_INFO(HWTIMER_DEBUG_OP_STOP, timer);

_exit:
    if (proc_ret == 0) {
        hwtimer_clear_proc_flag();
    }
    int_unlock(lock);

    return ret;
}

int hwtimer_active(HWTIMER_ID id)
{
    struct HWTIMER_T *timer;

    timer = (struct HWTIMER_T *)id;

    if (timer < &hwtimer_list.timer[0] || timer > &hwtimer_list.timer[HWTIMER_NUM - 1]) {
        return false;
    }

    if (timer->state == HWTIMER_STATE_ACTIVE || timer->state == HWTIMER_STATE_FIRED) {
        return true;
    }

    return false;
}

static int hwtimer_get_index(HWTIMER_ID id)
{
    struct HWTIMER_T *timer;
    int i;

    timer = (struct HWTIMER_T *)id;

    if (timer < &hwtimer_list.timer[0] || timer > &hwtimer_list.timer[HWTIMER_NUM - 1]) {
        return -1;
    }

    for (i = 0; i < HWTIMER_NUM; i++) {
        if (timer == &hwtimer_list.timer[i]) {
            return i;
        }
    }

    return -1;
}

void hwtimer_dump(void)
{
    int i;
    int idx;
    int cnt;
    bool checked[HWTIMER_NUM];
    char buf[100], *pos;
    const char *end = buf + sizeof(buf);
    struct HWTIMER_T *timer;
    uint32_t lock;
    enum HWTIMER_STATE_T state;

    for (i = 0; i < HWTIMER_NUM; i++) {
        checked[i] = false;
    }

    TRACE(TR_ATTR_NO_TS, "------");
    TRACE(TR_ATTR_NO_TS, "HWTIMER LIST DUMP");

    lock = int_lock();

    for (i = 0; i < 3; i++) {
        pos = buf;
        if (i == 0) {
            pos += format_string(pos, end - pos, "ACTIVE: ");
            timer = hwtimer_list.active;
            state = HWTIMER_STATE_ACTIVE;
        } else if (i == 1) {
            pos += format_string(pos, end - pos, "FIRED : ");
            timer = hwtimer_list.fired;
            state = HWTIMER_STATE_FIRED;
        } else {
            pos += format_string(pos, end - pos, "FREE  : ");
            timer = hwtimer_list.free;
            state = HWTIMER_STATE_FREE;
        }
        cnt = 0;
        while (timer) {
            if (cnt && ((state == HWTIMER_STATE_ACTIVE && (cnt % 4) == 0) ||
                    (state != HWTIMER_STATE_ACTIVE && (cnt % 8) == 0))) {
                TRACE(TR_ATTR_NO_TS, "%s", buf);
                pos = buf;
                pos += format_string(pos, end - pos, "        ", timer);
            }
            idx = hwtimer_get_index(timer);
            if (idx == -1) {
                pos += format_string(pos, end - pos, "<NA: %p>", timer);
                break;
            } else if (checked[idx]) {
                pos += format_string(pos, end - pos, "<DUP: %d>", idx);
                break;
            } else if (timer->state != state) {
                pos += format_string(pos, end - pos, "<ST-%d: %d> ", timer->state, idx);
            } else if (state == HWTIMER_STATE_ACTIVE) {
                pos += format_string(pos, end - pos, "%2d-0x%08X ", idx, timer->time);
            } else {
                pos += format_string(pos, end - pos, "%d ", idx);
            }
            checked[idx] = true;
            timer = timer->next;
            cnt++;
        }
        TRACE(TR_ATTR_NO_TS, "%s", buf);
    }

    pos = buf;
    pos += format_string(pos, end - pos, "ALLOC : ");
    cnt = 0;
    for (i = 0; i < HWTIMER_NUM; i++) {
        if (!checked[i]) {
            if (cnt == 8) {
                TRACE(TR_ATTR_NO_TS, "%s", buf);
                pos = buf;
                pos += format_string(pos, end - pos, "        ", timer);
            }
            if (hwtimer_list.timer[i].state == HWTIMER_STATE_ALLOC) {
                pos += format_string(pos, end - pos, "%d ", i);
            } else {
                pos += format_string(pos, end - pos, "<ST-%d: %d> ", hwtimer_list.timer[i].state, i);
            }
            cnt++;
        }
    }

    int_unlock(lock);

    TRACE(TR_ATTR_NO_TS, "%s", buf);
    TRACE(TR_ATTR_NO_TS, "------");
    TRACE_OUTPUT_LINEFEED();
}

#ifdef HWTIMER_TEST

#define HWTIMER_TEST_NUM                (HWTIMER_NUM + 2)
#define HWTIMER_TEST_FIRST_START_NUM    3
#if (HWTIMER_TEST_FIRST_START_NUM >= HWTIMER_TEST_NUM)
#error "Bad HWTIMER_TEST_FIRST_START_NUM"
#endif

#define HWTIMER_TEST_INTERVAL           (16 * 10)

static HWTIMER_ID test_id[HWTIMER_TEST_NUM];
static int test_index[HWTIMER_TEST_NUM];
static bool timer_irq_on;

static int timer_get_index(HWTIMER_ID id)
{
    struct HWTIMER_T *timer;
    int i;

    timer = (struct HWTIMER_T *)id;

    if (timer < &hwtimer_list.timer[0] || timer > &hwtimer_list.timer[HWTIMER_NUM - 1]) {
        return -1;
    }

    for (i = 0; i < HWTIMER_NUM; i++) {
        if (timer == &hwtimer_list.timer[i]) {
            break;;
        }
    }

    return i;
}

static void timer_stop_test(int id)
{
    int ret;

    ret = hwtimer_stop(test_id[id]);
    TRACE(0, "[0x%08X] Stop %2u: ret=%d", hal_sys_timer_get(), test_index[id], ret);
}

static void timer_callback(void *param)
{
    int i;
    int ret;
    int id;

    id = (int)param;

    TRACE(0, "[0x%08X] TIMER-CALLBACK: %2u", hal_sys_timer_get(), test_index[id]);

    if (id == 0) {
        if (!timer_irq_on) {
            timer_irq_on = true;
            for (i = HWTIMER_TEST_FIRST_START_NUM; i < HWTIMER_TEST_NUM; i++) {
                ret = 0;
                test_id[i] = hwtimer_alloc(timer_callback, (void *)i);
                if (test_id[i]) {
                    test_index[i] = timer_get_index(test_id[i]);
                    ret = hwtimer_start(test_id[i], (i + 1 - 1) * HWTIMER_TEST_INTERVAL);
                }
                TRACE(0, "[0x%08X] START-TIMER-%2u: %2u / %p: ret=%d", hal_sys_timer_get(), i, test_index[i], test_id[i], ret);
            }
        }
    } else if (id == 1) {
        hal_sys_timer_delay(3 * HWTIMER_TEST_INTERVAL);
        timer_stop_test(2);
        hwtimer_dump();
        i = 0;
        ret = hwtimer_start(test_id[i], HWTIMER_TEST_INTERVAL);
        TRACE(0, "[0x%08X] START-TIMER-%2u: %2u / %p: ret=%d", hal_sys_timer_get(), i, test_index[i], test_id[i], ret);
    } else if (id == 5) {
        timer_stop_test(8);
    }
    hwtimer_dump();
}

void hwtimer_test(void)
{
    int i;
    int ret;
    uint32_t lock;

    hwtimer_init();

    lock = int_lock();
    for (i = 0; i < HWTIMER_TEST_FIRST_START_NUM; i++) {
        ret = 0;
        test_id[i] = hwtimer_alloc(timer_callback, (void *)i);
        if (test_id[i]) {
            test_index[i] = timer_get_index(test_id[i]);
            ret = hwtimer_start(test_id[i], (i + 1) * HWTIMER_TEST_INTERVAL);
        }
        TRACE(0, "[0x%08X] START-TIMER-%2u: %2u / %p: ret=%d", hal_sys_timer_get(), i, test_index[i], test_id[i], ret);
    }
    int_unlock(lock);

    hwtimer_dump();

    while (1) {
        for (i = 0; i < HWTIMER_TEST_NUM; i++) {
            if (hwtimer_active(test_id[i])) {
                break;
            }
        }
        if (i >= HWTIMER_TEST_NUM) {
            break;
        }
    }
}

#endif

