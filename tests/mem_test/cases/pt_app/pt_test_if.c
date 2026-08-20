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
#ifdef PT_APP
#include "cmsis.h"
#include "string.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "pt_test_if.h"

#define CASE_ENUM(e) case e: return "["#e"]"

const char *pt_cmd_to_string(uint32_t cmd)
{
    switch (cmd) {
    CASE_ENUM(PT_CMD_PING           );
    CASE_ENUM(PT_CMD_TEST_SETUP     );
    CASE_ENUM(PT_CMD_TEST_GO        );
    CASE_ENUM(PT_CMD_BT_TEST_START  );
    CASE_ENUM(PT_CMD_MEM_TEST_START );
    CASE_ENUM(PT_CMD_TEST_STALL     );
    CASE_ENUM(PT_CMD_TEST_DONE      );
    CASE_ENUM(PT_CMD_BT_TEST_DONE   );
    CASE_ENUM(PT_CMD_MEM_TEST_DONE  );
    }
    return "[ ]";
}

#define MS_TO_DLY_CNT(ms, dly) (((ms*1000)+(dly)-1)/(dly))

void rpc_pipe_get_delay_param(enum PT_CMD_T cmd, uint32_t *pdly, uint32_t *pcnt, uint8_t *pwait)
{
    uint32_t dly = 0, cnt = 0;
    uint8_t wait = 1;

    switch (cmd) {
    case PT_CMD_PING          :
    case PT_CMD_BT_TEST_START :
    case PT_CMD_MEM_TEST_START:
    case PT_CMD_TEST_GO:
    case PT_CMD_BT_TEST_DONE  :
    case PT_CMD_MEM_TEST_DONE :
        dly = 512;
        cnt = MS_TO_DLY_CNT(1000, dly);
        break;
    default:
        dly = 512;
        cnt = MS_TO_DLY_CNT(2000, dly);
        break;
    }
#ifdef RPC_PIPE_NO_WAIT
    wait = 0;
#endif
    *pdly = dly;
    *pcnt = cnt;
    *pwait = wait;
}

#if defined(PT_SVR)

#ifdef MEM_TC
#include "mem_tc.h"

#if defined(PT_SVR_BTH)
#define MEM_TC_BUF_SIZE (0x10000)
#endif

#if defined(PT_SVR_SENS)
#define MEM_TC_BUF_SIZE (0x10000)
#endif

static mem_test_log_t mem_test_log;
static uint32_t mem_tc_buf[MEM_TC_BUF_SIZE/4];

static void mem_test_init(void)
{
    uint32_t addr = (uint32_t)mem_tc_buf;
    uint32_t size = sizeof(mem_tc_buf);

    mem_test_log.cfg.mem_addr = addr;
    mem_test_log.cfg.mem_size = size;
    mem_test_log.result = 0;
    mem_test_log.retval = 0;
    TRACE(0, "[%s]: mem test addr: %x, size=%x", __func__, addr, size);
}

static void mem_test_err_notify(const char *s, uint32_t addr, uint32_t val, uint32_t patt)
{
    mem_test_log.err.addr = addr;
    mem_test_log.err.val  = val;
    mem_test_log.err.patt = patt;
    mem_test_log.result = 0xFA11;

    TRACE(0, "[%s]: addr=0x%x, val=0x%x, patt=0x%x", s, addr, val, patt);
}

uint32_t mem_test_exec_cb(void *arg)
{
    int ret = 0;
    uint32_t addr = mem_test_log.cfg.mem_addr;
    uint32_t size = mem_test_log.cfg.mem_size;

    TRACE(0, "[%s]: mem test addr: %x, size=%x", __func__, addr, size);

    mem_test_setup_error_notify(mem_test_err_notify);
    ret = mem_device_test_suite(addr, size);
    mem_test_log.retval = ret;
    if (ret) {
        TRACE(0, "====> [%s]: TEST ERROR,   err=%d", __func__, ret);
    } else {
        TRACE(0, "====> [%s]: TEST SUCCESS, err=%d", __func__, ret);
    }
    return ret;
}
#endif /* MEM_TC */

#ifdef BTH_TC
void bt_conn_test(void);
void bt_conn_loop(void);
bool bt_conn_test_done(void);

static bt_test_log_t bt_test_log;

static void bt_test_init(void)
{
    bt_test_log.result = 0;
    bt_test_log.retval = 0;
    TRACE(0, "[%s]: bth test init done", __func__);
}

uint32_t bt_test_exec_cb(void *arg)
{
    int err = 0;

#ifdef PT_SVR_SENS
    bt_test_log.result = 0x9A55;
    bt_test_log.retval = 0;
#endif

#ifdef PT_SVR_BTH
#define BTH_CONN_WAIT_DLY 2
    volatile int wait_tick = 1000 / BTH_CONN_WAIT_DLY;
    bool done = false;

    bt_test_log.result = 0xFA11;
    bt_test_log.retval = 1;

    bt_conn_test();

    while (1) {
        bt_conn_loop();
        done = bt_conn_test_done();
        if (done) {
            bt_test_log.result = 0x9A55;
            bt_test_log.retval = 0;
            break;
        }
        if (wait_tick == 0) {
            break;
        }
        wait_tick--;
        hal_sys_timer_delay(MS_TO_TICKS(BTH_CONN_WAIT_DLY));
    }
#endif
    err = bt_test_log.retval;
    if (err) {
        TRACE(0, "====> [%s]: TEST ERROR,   err=%d", __func__, err);
    } else {
        TRACE(0, "====> [%s]: TEST SUCCESS, err=%d", __func__, err);
    }
    return err;
}
#endif /* BTH_TC */

void *pt_test_get_log(enum PT_TEST_CASE_T id, uint32_t *log_size)
{
    void *log = NULL;

    switch (id) {
#ifdef MEM_TC
    case PT_MEM_TEST:
        *log_size = sizeof(mem_test_log);
        log = (void *)&mem_test_log;
        break;
#endif
#ifdef BTH_TC
    case PT_BT_TEST:
        *log_size = sizeof(bt_test_log);
        log = (void *)&bt_test_log;
        break;
#endif
    default:
        ASSERT(false, "%s: invalid id=%d", __func__, id);
        break;
    }
    return log;
}

void pt_test_init(enum PT_TEST_CASE_T id)
{
    switch (id) {
#ifdef MEM_TC
    case PT_MEM_TEST:
        mem_test_init();
        break;
#endif
#ifdef BTH_TC
    case PT_BT_TEST:
        bt_test_init();
        break;
#endif
    default:
        ASSERT(false, "%s: invalid id=%d", __func__, id);
        break;
    }
}

#endif /* PT_SVR */

static void mem_test_log_print(uint8_t *log, uint32_t log_size)
{
    if (log_size != sizeof(mem_test_log_t)) {
        TRACE(0, "WARN: bad log_size=%d", log_size);
        return;
    }
    mem_test_log_t *l = (mem_test_log_t *)log;
    TRACE(0, "---- mem_test_log(%x) ----", (int)log);
    TRACE(0, "cfg.addr = %x", l->cfg.mem_addr);
    TRACE(0, "cfg.size = %x", l->cfg.mem_size);
    TRACE(0, "err.addr = %x", l->err.addr);
    TRACE(0, "err.val  = %x", l->err.val);
    TRACE(0, "err.patt = %x", l->err.patt);
    TRACE(0, "result   = %x", l->result);
    TRACE(0, "retval   = %x", l->retval);
    TRACE(0, "---- ---- ---- ---- ---- ----");
}

static void bt_test_log_print(uint8_t *log, uint32_t log_size)
{
    if (log_size != sizeof(bt_test_log_t)) {
        TRACE(0, "WARN: bad log_size=%d", log_size);
        return;
    }
    bt_test_log_t *l = (bt_test_log_t *)log;
    TRACE(0, "---- bt_test_log(%x) ----", (int)log);
    TRACE(0, "result   = %x", l->result);
    TRACE(0, "retval   = %x", l->retval);
    TRACE(0, "---- ---- ---- ---- ---- ----");
}

void pt_test_print_log(enum PT_TEST_CASE_T id, uint8_t *log, uint32_t log_size)
{
    switch (id) {
    case PT_MEM_TEST:
        mem_test_log_print(log, log_size);
        break;
    case PT_BT_TEST:
        bt_test_log_print(log, log_size);
        break;
    default:
        break;
    }
}

#endif
