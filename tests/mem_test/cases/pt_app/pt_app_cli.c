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
#ifdef PT_CLI
#include "string.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_key.h"
#if defined(PT_CLI_SENS)
#include "sensor_hub.h"
#endif
#if defined(PT_CLI_BTH)
#include "bt_host.h"
#endif
#include "rpc_pipe.h"
#include "pt_app_cli.h"

//#define PT_CLI_AT
//#define PT_CLI_KEY

static int cli_exit = 0;
static uint32_t cli_test_done = 0;
static uint32_t cli_test_error = 0;
static uint32_t cli_test_flag = 0;

POSSIBLY_UNUSED uint32_t bth_case_mask  = (1<<PT_BT_TEST) | (1<<PT_MEM_TEST);
POSSIBLY_UNUSED uint32_t sens_case_mask = (1<<PT_BT_TEST) | (1<<PT_MEM_TEST);
POSSIBLY_UNUSED uint32_t dsp_case_mask = (1<<PT_BT_TEST) | (1<<PT_MEM_TEST);

static enum PT_STATE_T cli_state = STATE_NULL;
static struct PT_RESULT_T cli_res;

static uint8_t pt_cli_user_map = 0;

void pt_cli_request(enum PT_CLI_USER_T user)
{
    int lock;

    lock = int_lock();
    if ((pt_cli_user_map & user) == 0) {
        pt_cli_user_map |= user;
    }
    if (cli_exit) {
        cli_exit = 0;
    }
    int_unlock(lock);
    TRACE(0, "[%s]:=======> user=%d, map=%x, cli_exit=%d", __func__,
        user, pt_cli_user_map, cli_exit);
}

void pt_cli_release(enum PT_CLI_USER_T user)
{
    int lock;

    lock = int_lock();
    if (pt_cli_user_map & user) {
        pt_cli_user_map &= ~user;
    }
    if (pt_cli_user_map == 0) {
        cli_exit = 1;
    }
    int_unlock(lock);
    TRACE(0, "[%s]:=======> user=%d, map=%x, cli_exit=%d", __func__,
        user, pt_cli_user_map, cli_exit);
}

void pt_cli_rst_flag(void)
{
    uint32_t lock;

    lock = int_lock();

    cli_test_done  = 0;
    cli_test_error = 0;
    cli_test_flag  = 0;

    int_unlock(lock);
}

int pt_cli_set_flag(enum PT_CORE_T core, uint32_t case_id)
{
    uint32_t offs = core * PT_TEST_CASE_QTY;
    uint32_t mask = 1<<case_id;
    uint32_t val = mask << offs;
    uint32_t lock;

    lock = int_lock();

    if (cli_res.finish) {
        cli_res.finish = false;
    }
    cli_test_done &= ~val;
    cli_test_error &= ~val;
    cli_test_flag |= val;
    int_unlock(lock);

    TRACE(0, "[%s]: flag=%x, error=%x, done=%x", __func__,
        cli_test_flag, cli_test_error, cli_test_done);

    return 0;
}

POSSIBLY_UNUSED static int pt_cli_run_test(void)
{
    pt_cli_rst_flag();
    pt_cli_set_flag(PT_CORE_BTH, PT_MEM_TEST);
    pt_cli_set_flag(PT_CORE_SENS, PT_MEM_TEST);

    pt_ping(PT_CORE_SENS);
    pt_ping(PT_CORE_BTH);
    pt_start_test(PT_CORE_SENS, 1<<PT_MEM_TEST);
    pt_start_test(PT_CORE_BTH, 1<<PT_MEM_TEST);

    return 0;
}

#ifdef PT_WORK_QUEUE
#define WORK_MAX_NUM 10
static pt_work_t work_list[WORK_MAX_NUM];
static enum PT_WORK_RET_T work_ret[WORK_MAX_NUM];
static bool work_queue_inited = false;
static uint32_t work_w_idx = 0;
static uint32_t work_r_idx = 0;

void pt_work_queue_init(void)
{
    uint32_t i;

    if (work_queue_inited) {
        return;
    }
    for (i = 0; i < ARRAY_SIZE(work_list); i++) {
        work_list[i].entry = 0;
        work_list[i].param = 0;
        work_list[i].exit = 0;
        work_ret[i] = PT_WORK_RET_SUCCESS;
    }
    work_w_idx = 0;
    work_r_idx = 0;
    pt_cli_request(PT_CLI_USER_WORK);
    work_queue_inited = true;
}

int pt_work_enqueue(pt_work_t *work)
{
    uint32_t lock;

    ASSERT(work != NULL, "[%s]: null ptr", __func__);
    ASSERT(work_w_idx < WORK_MAX_NUM, "[%s]: queue is full, w_idx=%d, r_idx=%d",
        __func__, work_w_idx, work_r_idx);

    lock = int_lock();
    work_ret[work_w_idx] = PT_WORK_RET_CONTINUE;
    work_list[work_w_idx++] = *work;
    int_unlock(lock);

    return 0;
}

int pt_work_dequeue(pt_work_t *work)
{
    if (work_r_idx == work_w_idx) {
        TRACE(0, "[%s]: queue is empty, w_idx=%d, r_idx=%d", __func__,work_w_idx, work_r_idx);
        return -1;
    } else {
        pt_work_t *pw;
        uint32_t lock;

        lock = int_lock();
        pw = &work_list[work_r_idx++];
        if (work) {
            *work = *pw;
        }
        if (work_r_idx == work_w_idx) {
            work_r_idx = work_w_idx = 0;
        }
        int_unlock(lock);
    }
    return 0;
}

pt_work_t *pt_work_queue_touch(void)
{
    if (work_r_idx == work_w_idx) {
        return NULL;
    }
       return &work_list[work_r_idx];
}

int pt_work_get_r_idx(void)
{
    return work_r_idx;
}

void pt_work_queue_exit(enum PT_WORK_RET_T ret, int idx)
{
    bool exit = true;
    int i;

    work_ret[idx] = ret;
    for (i = 0; i < ARRAY_SIZE(work_list); i++) {
        if (work_ret[i] != PT_WORK_RET_SUCCESS) {
            exit = false;
            break;
        }
    }
    if (exit) {
        pt_cli_release(PT_CLI_USER_WORK);
    }
}

void pt_work_queue_run(void)
{
    int r_idx;
    pt_work_t *work;
    enum PT_WORK_RET_T ret;

    work = pt_work_queue_touch();
    if (work == NULL) {
        return;
    }
    r_idx = pt_work_get_r_idx();
    if (work->entry) {
        ret = work->entry(work->param);
        if (work->exit) {
            work->exit(ret);
        }
        if (ret == PT_WORK_RET_SUCCESS || ret == PT_WORK_RET_ERROR) {
            pt_work_dequeue(NULL);
        }
        pt_work_queue_exit(ret, r_idx);
    }
}
#endif /* PT_WORK_QUEUE */

#ifdef PT_CLI_AT
enum CLI_AT_STATE_T {
    CLI_AT_STATE_IDLE,
    CLI_AT_STATE_START,
    CLI_AT_STATE_ONGOING,
    CLI_AT_STATE_DONE,
    CLI_AT_STATE_AGAIN,
    CLI_AT_STATE_STOP,
};

#define CLI_AT_MAX_TEST_CNT 0x7FFFFFFF
typedef struct {
    bool one_shot;
    bool start;
    enum CLI_AT_STATE_T state;
    uint32_t max_cnt;
    uint32_t cur_cnt;
} cli_at_ctrl_t;

static cli_at_ctrl_t cli_at_ctrl;

static int pt_cli_at_init(bool init)
{
    uint32_t lock;
    cli_at_ctrl_t *c = &cli_at_ctrl;

    TRACE(0, "[%s]: init=%d", __func__, init);
    lock = int_lock();

    c->max_cnt = CLI_AT_MAX_TEST_CNT;
    c->cur_cnt = 0;
    c->one_shot = false;
    c->start = false;
    c->state = CLI_AT_STATE_IDLE;

    int_unlock(lock);
    return 0;
}

static int pt_cli_at_start(bool force, int cnt)
{
    cli_at_ctrl_t *c = &cli_at_ctrl;

    if (c->state == CLI_AT_STATE_IDLE
        || c->state == CLI_AT_STATE_STOP
        || force) {

        pt_cli_request(PT_CLI_USER_AT);

        uint32_t lock = int_lock();
        c->cur_cnt = cnt;
        c->state = CLI_AT_STATE_START;
        c->start = true;
        int_unlock(lock);

        TRACE(0, "[%s]: force=%d, AT_TEST_CNT:%d/%d", __func__, force, cnt, c->max_cnt);
        return 0;
    }
    return -1;
}

static int pt_cli_at_stop(void)
{
    cli_at_ctrl_t *c = &cli_at_ctrl;

    if (c->start) {
        TRACE(0, "[%s]", __func__);
        c->start = false;
        pt_cli_release(PT_CLI_USER_AT);
    }
    return 0;
}

static void pt_cli_at_loop(void)
{
    int exit;
    enum CLI_AT_STATE_T cur_state, next_state;
    cli_at_ctrl_t *c = &cli_at_ctrl;

    if (!c->start) {
        return;
    }

    exit = 0;
    do {
        cur_state = c->state;
        next_state = cur_state;

        switch (cur_state) {
        case CLI_AT_STATE_IDLE:
            break;
        case CLI_AT_STATE_START:
            pt_cli_run_test();
            next_state = CLI_AT_STATE_ONGOING;
            break;
        case CLI_AT_STATE_ONGOING:
            if (pt_cli_get_test_result(NULL)) {
                next_state = CLI_AT_STATE_DONE;
            }
            break;
        case CLI_AT_STATE_DONE:
            if (c->one_shot) {
                next_state = CLI_AT_STATE_STOP;
            } else {
                next_state = CLI_AT_STATE_AGAIN;
            }
            break;
        case CLI_AT_STATE_AGAIN:
            if (c->one_shot) {
                next_state = CLI_AT_STATE_STOP;
                break;
            }
            if (c->cur_cnt < c->max_cnt) {
                c->cur_cnt++;
                pt_cli_at_start(true, c->cur_cnt);
                break;
            }
            next_state = CLI_AT_STATE_STOP;
            break;
        case CLI_AT_STATE_STOP:
            pt_cli_at_stop();
            break;
        }
        if (cur_state != next_state) {
            TRACE(0, "at fsm switch state: [%d] --> [%d]", cur_state, next_state);
            c->state= next_state;
        } else {
            exit = 1;
        }
    } while (!exit);
}
#endif /* PT_CLI_AT */

#if defined(PT_CLI_KEY)
static int pt_cli_key_event_process(uint32_t key_code, uint8_t key_event)
{
    TRACE(0, "%s: code=%x, event=%x", __func__, key_code, key_event);

    if (key_event == HAL_KEY_EVENT_CLICK && key_code == HAL_KEY_CODE_PWR) {
        pt_cli_run_test();
    }
    return 0;
}
#endif
POSSIBLY_UNUSED static int check_test_result(enum PT_CORE_T core, uint32_t case_id, uint32_t result,
    uint8_t *log, uint32_t log_size)
{
    uint32_t offs = core * PT_TEST_CASE_QTY;
    uint32_t mask = 1<<case_id;
    uint32_t lock;
    int err = 0;

    TRACE(0, "[%s]: ====> core=%d, case_id=%d, result=%d", __func__, core, case_id, result);

    lock = int_lock();

    if (result == 0) {
        cli_test_done |= (mask << offs);
        TRACE(0, ">>>> TEST SUCCESS(%x/%x)  <<<< ", cli_test_done, cli_test_flag);
    } else {
        cli_test_error |= (mask << offs);
        TRACE(0, "#### TEST ERROR(%x/%x) ####", cli_test_error, cli_test_flag);
        pt_test_print_log(case_id, log, log_size);
        err = 1;
    }

    if (cli_test_flag == (cli_test_done|cli_test_error)) {
        TRACE(0, "==== TEST FINISH ==== ");

        cli_res.id = cli_test_flag;
        cli_res.state = cli_test_done;
        cli_res.error = cli_test_error;
        cli_res.finish = true;
        TRACE(0, "====> All test okay");

        pt_cli_release(PT_CLI_USER_MTEST);
#ifdef PT_CLI_AT
        if (cli_test_error == 0) {
            pt_cli_at_start(false, 0);
        }
#endif
    }

    int_unlock(lock);

    return err;
}

#if defined(PT_CLI_BTH)
static void cli_bth_ispi_enable(bool enable)
{
    static bool ispi_enabled = false;

    if (enable == ispi_enabled) {
        return;
    }
    if (enable) {
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_PMU, HAL_IOMUX_ISPI_OWNER_BTH);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_ANA, HAL_IOMUX_ISPI_OWNER_BTH);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RF, HAL_IOMUX_ISPI_OWNER_BTH);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_XTAL, HAL_IOMUX_ISPI_OWNER_BTH);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RC, HAL_IOMUX_ISPI_OWNER_BTH);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_ITNPMU, HAL_IOMUX_ISPI_OWNER_BTH);
    } else {
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_PMU, HAL_IOMUX_ISPI_OWNER_SYS);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_ANA, HAL_IOMUX_ISPI_OWNER_SYS);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RF, HAL_IOMUX_ISPI_OWNER_SYS);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_XTAL, HAL_IOMUX_ISPI_OWNER_SYS);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_RC, HAL_IOMUX_ISPI_OWNER_SYS);
        hal_iomux_ispi_access_enable(HAL_IOMUX_ISPI_MOD_ITNPMU, HAL_IOMUX_ISPI_OWNER_SYS);
    }
    ispi_enabled = enable;
}

POSSIBLY_UNUSED static void bth_test_done_cb(uint32_t case_id, uint32_t result,
    uint8_t *log_data, uint32_t log_size)
{
    int err = 0;

    err = check_test_result(PT_CORE_BTH, case_id, result, log_data, log_size);
    if (!err) {
        cli_bth_ispi_enable(false);
    }
}
#endif

#if defined(PT_CLI_SENS)
POSSIBLY_UNUSED static void sens_test_done_cb(uint32_t case_id, uint32_t result,
    uint8_t *log_data, uint32_t log_size)
{
    check_test_result(PT_CORE_SENS, case_id, result, log_data, log_size);
}
#endif

#if defined(PT_CLI_DSP)
POSSIBLY_UNUSED static void dsp_test_done_cb(uint32_t case_id, uint32_t result,
    uint8_t *log_data, uint32_t log_size)
{
    check_test_result(PT_CORE_DSP_CP, case_id, result, log_data, log_size);
}
#endif

POSSIBLY_UNUSED static void pt_cli_wait_boot_done(enum PT_CORE_T core)
{
    TRACE(0, "wait core[%d] handshake", core);
    hal_sys_timer_delay(MS_TO_TICKS(10));

    while (1) {
        if (pt_core_is_connected(core)) {
            TRACE(0, "core[%d] handshake done", core);
            break;
        }
    }
}

static void cli_init(bool init)
{
    if (init) {
#ifdef PT_CLI_KEY
        pt_cli_request(PT_CLI_USER_KEY);
        hal_key_open(0, pt_cli_key_event_process);
#endif

#ifdef PT_CLI_AT
        pt_cli_at_init(true);
#endif

#ifdef PT_CLI_BTH
        cli_bth_ispi_enable(true);
#endif
    } else {
#ifdef PT_CLI_BTH
        cli_bth_ispi_enable(false);
#endif

#ifdef PT_CLI_KEY
        hal_key_close();
#endif

#ifdef PT_CLI_AT
        pt_cli_at_init(false);
#endif
    }
}

static int cli_open(void)
{
    int r = 0;

    if ((cli_state & (STATE_OPEN_CLOSE | STATE_START_STOP)) != STATE_NULL) {
        TRACE(0, "[%s]: error state=%x", __func__, cli_state);
        return -1;
    }
    TRACE(0, "[%s]: bth_case_mask=%x, sens_case_mask=%x", __func__, bth_case_mask, sens_case_mask);

    cli_init(true);

#ifdef PT_CLI_BTH
    pt_open(PT_CORE_BTH);
    pt_cli_wait_boot_done(PT_CORE_BTH);
    pt_cli_set_flag(PT_CORE_BTH, PT_BT_TEST);
    pt_cli_set_flag(PT_CORE_BTH, PT_MEM_TEST);
#endif

#ifdef PT_CLI_SENS
    pt_open(PT_CORE_SENS);
    pt_cli_wait_boot_done(PT_CORE_SENS);
    pt_cli_set_flag(PT_CORE_SENS, PT_BT_TEST);
    pt_cli_set_flag(PT_CORE_SENS, PT_MEM_TEST);
#endif

#ifdef PT_CLI_DSP
    pt_open(PT_CORE_DSP_CP);
#if 0
    pt_cli_wait_boot_done(PT_CORE_DSP_CP);
    pt_cli_set_flag(PT_CORE_DSP_CP, PT_BT_TEST);
    pt_cli_set_flag(PT_CORE_DSP_CP, PT_MEM_TEST);
#endif
#endif

#ifdef PT_CLI_BTH
    pt_setup_test(PT_CORE_BTH, bth_case_mask, NULL, bth_test_done_cb);
#endif

#ifdef PT_CLI_SENS
    pt_setup_test(PT_CORE_SENS, sens_case_mask, NULL, sens_test_done_cb);
#endif

#if 0//def PT_CLI_DSP
    pt_setup_test(PT_CORE_DSP_CP, dsp_case_mask, NULL, dsp_test_done_cb);
#endif

    cli_state |= STATE_OPEN_CLOSE;
    return r;
}

static int cli_start(void)
{
    if ((cli_state & (STATE_OPEN_CLOSE | STATE_START_STOP)) != (STATE_OPEN_CLOSE)) {
        TRACE(0, "[%s]: error state=%x", __func__, cli_state);
        return -1;
    }
#ifdef PT_CLI_BTH
    pt_start_test(PT_CORE_BTH, bth_case_mask);
#endif

#ifdef PT_CLI_SENS
    pt_start_test(PT_CORE_SENS, sens_case_mask);
#endif

#if 0//def PT_CLI_DSP
    pt_start_test(PT_CORE_DSP_CP, dsp_case_mask);
#endif

    cli_state |= STATE_START_STOP;
    TRACE(0, "[%s]: done", __func__);
    return 0;
}

static int cli_stop(void)
{
    int r = 0;

    if ((cli_state & (STATE_OPEN_CLOSE | STATE_START_STOP)) != (STATE_OPEN_CLOSE | STATE_START_STOP)) {
        TRACE(0, "[%s]: error state=%x", __func__, cli_state);
        return -1;
    }

    cli_state &= ~STATE_START_STOP;
    TRACE(0, "[%s]: done", __func__);
    return r;
}

static int cli_close(void)
{
    int r = 0;

    if ((cli_state & (STATE_START_STOP | STATE_OPEN_CLOSE)) != STATE_OPEN_CLOSE) {
        TRACE(0, "[%s]: error state=%x", __func__, cli_state);
        return -1;
    }

#ifdef PT_CLI_BTH
    r += pt_close(PT_CORE_BTH);
#endif

#ifdef PT_CLI_SENS
    r +=pt_close(PT_CORE_SENS);
#endif

#if 0//def PT_CLI_DSP
    r +=pt_close(PT_CORE_DSP_CP);
#endif

    cli_init(false);

    TRACE(0, "[%s]: done", __func__);
    return r;
}

static int cli_loop(void)
{
    int exit = 0;

#ifdef PT_CLI_BTH
    pt_loop(PT_CORE_BTH);
#endif
#ifdef PT_CLI_SENS
    pt_loop(PT_CORE_SENS);
#endif

#if 0//def PT_CLI_DSP
    pt_loop(PT_CORE_DSP_CP);
#endif

#ifdef PT_CLI_AT
    pt_cli_at_loop();
#endif

#ifdef PT_WORK_QUEUE
    pt_work_queue_run();
#endif

    if (cli_exit) {
        exit = cli_exit;
        cli_exit = 0;
        TRACE(0, "cli will exit ...");
    }
    return exit;
}

static int cli_check_result(void)
{
    int err = 0;

    err = (int)cli_test_error;
    if (err) {
        TRACE(0, "error=%x, done=%x, flag=%x", cli_test_error, cli_test_done, cli_test_flag);
        TRACE(0, "MULTI CORE TEST ERROR %d", err);
    } else {
        TRACE(0, "MULTI CORE TEST SUCCESS!!");
    }
    return err;
}

int pt_cli_boot(void *arguments)
{
    int r = 0, exit = 0;

    TRACE(0, "[%s]: enter loop", __func__);

    r = cli_open();
    ASSERT(r==0, "%s: open failed", __func__);

    r = cli_start();
    ASSERT(r==0, "%s: start failed", __func__);

    while (1) {
        exit = cli_loop();
        if (exit) {
            cli_check_result();
            break;
        }
    }
    cli_stop();
    ASSERT(r==0, "%s: stop failed", __func__);

    cli_close();
    ASSERT(r==0, "%s: close failed", __func__);

    return r;
}

bool pt_cli_get_test_result(struct PT_RESULT_T *res)
{
    if (cli_res.finish) {
        if (res) {
            *res = cli_res;
        }
        return true;
    }
    return false;
}

#endif
