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
#include "string.h"
#include "cmsis.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_key.h"
#if defined(PT_CLI_SENS) || defined(PT_SVR_SENS)
#include "sensor_hub.h"
#endif
#if defined(PT_CLI_BTH) || defined(PT_SVR_BTH)
#include "bt_host.h"
#endif
#if defined(PT_CLI_DSP) || defined(PT_SVR_DSP)
#include "dsp_loader.h"
#endif
#include "rpc_pipe.h"
#include "pt_app.h"
#include "pt_app_cli.h"
#include "pt_app_svr.h"

#if defined(PT_CLI) && defined(PT_SVR)
#error "PT_CLI and PT_SVR cannot be defined at the same time!"
#endif

#ifdef PT_CLI
#define  DEV_NAME "CLI"
#endif
#ifdef PT_SVR
#define DEV_NAME "SVR"
#endif

//#define PT_DEBUG

#if 0
#define PTQ_TRACE TRACE
#else
#define PTQ_TRACE(...) do{ }while(0)
#endif

#ifdef PT_DEBUG
#define PT_TRACE TRACE
#else
#define PT_TRACE(...) do{ }while(0)
#endif

struct PT_CORE_MAP_T {
    enum PT_CORE_T core;
    enum RPC_PIPE_ID_T pipe_id;
};

typedef struct {
    int rsp_cnt;
    int req_cnt;
    uint32_t rsp_time;
    uint32_t req_time;
} ping_msg_log_t;

static int handshake_map = 0;
static ping_msg_log_t ping_log[PT_CORE_QTY];
static struct PT_TEST_INST_T pt_tst_info[PT_CORE_QTY][PT_TEST_CASE_QTY];

const static struct PT_CORE_MAP_T pt_core_map[] = {
    {PT_CORE_SENS,   RPC_PIPE_ID_0},
    {PT_CORE_BTH,    RPC_PIPE_ID_1},
    {PT_CORE_DSP_CP, RPC_PIPE_ID_2},
    {PT_CORE_SYS,    RPC_PIPE_ID_3},
    {PT_CORE_BTC,    RPC_PIPE_ID_4},
};

#define QUEUE_MSG_NUM 10
typedef struct {
    struct RPC_PIPE_MSG_T msg[QUEUE_MSG_NUM];
    int rpos;
    int wpos;
    int num;
} msg_queue_t;

enum MQ_CHAN_T {
    MQ_RX_CHAN,
    MQ_TX_CHAN,

    MQ_CHAN_QTY
};

static msg_queue_t msg_queue[MQ_CHAN_QTY];
static msg_queue_t *gmq = NULL;

static void msg_queue_init(void)
{
    if (gmq == NULL) {
        gmq = msg_queue;
        gmq[MQ_RX_CHAN].rpos = 0;
        gmq[MQ_RX_CHAN].wpos = 0;
        gmq[MQ_RX_CHAN].num = QUEUE_MSG_NUM;
        gmq[MQ_TX_CHAN].rpos = 0;
        gmq[MQ_TX_CHAN].wpos = 0;
        gmq[MQ_TX_CHAN].num = QUEUE_MSG_NUM;
        PT_TRACE(0, "[%s]: done", __func__);
    }
}

static bool msg_queue_is_empty(enum MQ_CHAN_T chan)
{
    bool empty = false;
    msg_queue_t *q = &gmq[chan];

    if (q->rpos == q->wpos) {
        empty = true;
    }
    return empty;
}

static int msg_queue_enqueue(enum MQ_CHAN_T chan, struct RPC_PIPE_MSG_T *msg)
{
    int lock;
    int r = 0;
    msg_queue_t *q = &gmq[chan];

    lock = int_lock();
    if (q->wpos == q->num) {
        if (q->rpos < q->wpos) {
            ASSERT(0, "queue[%d] enqueue: full,wpos=%d,rpos=%d", chan, q->wpos, q->rpos);
        } else {
            q->rpos = q->wpos = 0;
            PTQ_TRACE(0, "queue[%d] enqueue: rst wpos/rpos", chan);
        }
    }
    q->msg[q->wpos++] = *msg;
    int_unlock(lock);
    PTQ_TRACE(0, "queue[%d] enqueue: okay, wpos=%d, rpos=%d", chan, q->wpos, q->rpos);
    return r;
}

static int msg_queue_dequeue(enum MQ_CHAN_T chan, struct RPC_PIPE_MSG_T *msg)
{
    int lock;
    int r = 0;
    msg_queue_t *q = &gmq[chan];

    lock = int_lock();
    if (q->rpos == q->wpos) {
        ASSERT(0, "queue[%d] dequeue: empty, wpos=%d, rpos=%d", chan, q->wpos, q->rpos);
    }
    if (q->rpos < q->wpos) {
        *msg = q->msg[q->rpos++];
        PTQ_TRACE(0, "queue[%d] dequeue okay, wpos=%d, rpos=%d", chan, q->wpos, q->rpos);
        if (q->rpos == q->wpos) {
            q->rpos = q->wpos = 0;
            PTQ_TRACE(0, "queue[%d] dequeue: rst wpos/rpos", chan);
        }
        goto _exit;
    }
    ASSERT(0, "queue[%d] dequeue error: wpos=%d, rpos=%d", chan, q->wpos, q->rpos);
_exit:
    int_unlock(lock);
    return r;
}

#define CASE_ENUM(e, f) case e: return "["#f"]"

const char *pt_core_to_string(enum PT_CORE_T core)
{
    switch (core) {
    CASE_ENUM(PT_CORE_SENS, SENS);
    CASE_ENUM(PT_CORE_BTH, BTH);
    CASE_ENUM(PT_CORE_BTC, BTC);
    CASE_ENUM(PT_CORE_DSP_CP, DSP);
    CASE_ENUM(PT_CORE_SYS, SYS);
    CASE_ENUM(PT_CORE_QTY, QTY);
    }
    return "[ ]";
}

static enum RPC_PIPE_ID_T pt_core_to_pipe_id(enum PT_CORE_T core)
{
    int i;

    for (i = 0; i < ARRAY_SIZE(pt_core_map); i++) {
        if (pt_core_map[i].core == core) {
            return pt_core_map[i].pipe_id;
        }
    }
    ASSERT(false, "%s: invalid core %d", __func__, core);
    return RPC_PIPE_QTY;
}

static enum PT_CORE_T pt_pipe_id_to_core(enum RPC_PIPE_ID_T id)
{
    int i;

    for (i = 0; i < ARRAY_SIZE(pt_core_map); i++) {
        if (pt_core_map[i].pipe_id == id) {
            return pt_core_map[i].core;
        }
    }
    ASSERT(false, "%s: invalid pipe id %d", __func__, id);
    return PT_CORE_QTY;
}

POSSIBLY_UNUSED static void test_inst_init(void)
{
    PT_TRACE(0, "[%s]: done", __func__);
}

POSSIBLY_UNUSED static void test_inst_setup(struct PT_TEST_INST_T *p, uint32_t id,
    PT_TEST_EXEC_CB_T exec_cb, PT_TEST_DONE_CB_T done_cb)
{
    uint32_t lock;

    PT_TRACE(0, "[%s]: p->id=%d", __func__, p->id);

    lock = int_lock();
    p->ongoing = false;
    p->id = id;
    p->exec_cb = exec_cb;
    p->done_cb = done_cb;
    int_unlock(lock);
}

POSSIBLY_UNUSED static void test_inst_set_result(struct PT_TEST_INST_T *p, uint32_t result,
    uint8_t *log_data, uint32_t log_size)
{
    uint32_t lock;

    PT_TRACE(0, "[%s]: p->id=%d", __func__, p->id);
    ASSERT(log_size <= sizeof(p->log_buff), "%s: invalid log_size %d", __func__, log_size);

    lock = int_lock();
    p->result = result;
    memcpy((void *)(p->log_buff), (void *)log_data, log_size);
    p->log_size = log_size;
    int_unlock(lock);
}

POSSIBLY_UNUSED static void test_inst_set_done(struct PT_TEST_INST_T *p)
{
    uint32_t lock;;

    PT_TRACE(0, "[%s]: p->id=%d", __func__, p->id);

    lock = int_lock();

    if (p->ongoing) {
        p->ongoing = false;
        p->done = true;;
        if (p->done_cb) {
            p->done_cb(p->id, p->result, p->log_buff, p->log_size);
        }
    }

    int_unlock(lock);
}

POSSIBLY_UNUSED static void test_inst_clr_done(struct PT_TEST_INST_T *p)
{
    PT_TRACE(0, "[%s]: p->id=%d", __func__, p->id);

    if (p->done) {
        p->done = false;
    }
}

POSSIBLY_UNUSED static void test_inst_run_exec(struct PT_TEST_INST_T *p)
{
    PT_TRACE(0, "[%s]: p->id=%d", __func__, p->id);

    if (p->ongoing && !p->done) {
        if (p->exec_cb) {
            p->result = p->exec_cb(NULL);
            p->done = true;
            p->ongoing = false;
        }
    }
}

POSSIBLY_UNUSED static void test_inst_set_ongoing(struct PT_TEST_INST_T *p)
{
    uint32_t lock;

    PT_TRACE(0, "[%s]: p->id=%d", __func__, p->id);

    lock = int_lock();

    if (!p->ongoing) {
        p->done = false;
        p->result = 0;
        p->ongoing = true;;
    }

    int_unlock(lock);
}

static void test_inst_clr_ongoing(struct PT_TEST_INST_T *p)
{
    uint32_t lock = int_lock();

    if (p->ongoing) {
        p->ongoing = false;;
    }

    int_unlock(lock);

    PT_TRACE(0, "[%s]: p->id=%d", __func__, p->id);
}

static int pt_send_reply(struct RPC_PIPE_MSG_T *msg)
{
    int r = 0;
    enum RPC_PIPE_ID_T id = rpc_pipe_get_pipe_id(msg);

    PT_TRACE(0, "[%s]: cmd=%d", __func__, msg->cmd);
    r = rpc_pipe_send_rsp(id, msg->cmd, 0);
    return r;
}

static int pt_handle_ping(struct RPC_PIPE_MSG_T *msg, bool recv)
{
    enum RPC_PIPE_ID_T id = rpc_pipe_get_pipe_id(msg);
    enum PT_CORE_T core = pt_pipe_id_to_core(id);
    const char *core_name = pt_core_to_string(core);
    ping_msg_log_t *log = &ping_log[core];
    uint16_t reply = msg->header.reply;
    int need_reply = 0;

    if (recv) {
        if (reply) {
            // recv ping response
            log->rsp_time = hal_sys_timer_get();
            log->rsp_cnt++;
            PT_TRACE(0, "[RECV][PING][RSP]: time=%d, cnt=%d", log->rsp_time, log->rsp_cnt);

            if (log->rsp_cnt == log->req_cnt) {
                POSSIBLY_UNUSED uint32_t period = log->rsp_time - log->req_time;

                TRACE(0, "[%s]%s:rsp_time=%d, req_time=%d",
                    DEV_NAME, core_name, log->rsp_time, log->req_time);
                TRACE(0, "[%s]%s:[PING][TX-RX][TIME]: %d ms",
                    DEV_NAME, core_name, TICKS_TO_MS(period));
            } else {
                TRACE(0, "[%s]%s:WARN: error ping: rsp_cnt=%d, req_cnt=%d",
                    DEV_NAME, core_name, log->rsp_cnt, log->req_cnt);
                log->req_cnt = 0;
                log->rsp_cnt = 0;
            }
        } else {
            // recv ping request
#ifdef PT_CLI
            if ((handshake_map & (1<<core)) == 0) {
                handshake_map |= (1<<core);
                TRACE(0, "core[%d] handshake okay", core);
            }
#endif
            need_reply = 1;
            log->req_time = msg->param;
            log->req_cnt  = msg->result;
            PT_TRACE(0, "[RECV][PING][REQ]: time=%d, cnt=%d", log->req_time, log->req_cnt);
        }
    } else {
        if (!reply) {
            // send ping request
            PT_TRACE(0, "[SEND][PING][REQ][DONE]: time=%d, cnt=%d", log->req_time, log->req_cnt);
        } else {
            // send ping response
            PT_TRACE(0, "[SEND][PING][RSP][DONE]: time=%d, cnt=%d", log->req_time, log->req_cnt);
        }
    }
    return need_reply;
}

bool pt_core_is_connected(enum PT_CORE_T core)
{
    return !!(handshake_map & (1<<core));
}

static void pt_app_send_msg_handler(struct RPC_PIPE_MSG_T *msg, int reply)
{
    uint32_t cmd = msg->cmd;
    enum RPC_PIPE_ID_T id = rpc_pipe_get_pipe_id(msg);
    enum PT_CORE_T core = pt_pipe_id_to_core(id);
    const char *core_name = pt_core_to_string(core);
    const char *s = pt_cmd_to_string(cmd);

    if (cmd == PT_CMD_PING) {
        pt_handle_ping(msg, false);
    }
    if (!reply) {
        TRACE(0, "[%s]%s[SEND][MSG][HDLR][CMD]: %s", DEV_NAME, core_name, s);
    } else {
        TRACE(0, "[%s]%s[SEND][MSG][HDLR][RSP]: %s", DEV_NAME, core_name, s);
    }
}

static void pt_app_recv_msg_handler(struct RPC_PIPE_MSG_T *msg, int reply)
{
    uint32_t cmd = msg->cmd;
    enum RPC_PIPE_ID_T id = rpc_pipe_get_pipe_id(msg);
    enum PT_CORE_T core = pt_pipe_id_to_core(id);
    const char *core_name = pt_core_to_string(core);
    const char *s = pt_cmd_to_string(cmd);
    int r;
    int need_reply = 0;

    if (reply) {
        TRACE(0, "[%s]%s[RECV][MSG][HDLR][RSP]: %s", DEV_NAME, core_name, s);
    } else {
        TRACE(0, "[%s]%s[RECV][MSG][HDLR][CMD]: %s", DEV_NAME, core_name, s);
    }
    if (cmd == PT_CMD_PING) {
        need_reply = pt_handle_ping(msg, true);
    }
    if (need_reply || !reply) {
        r = msg_queue_enqueue(MQ_RX_CHAN, msg);
        ASSERT(r==0, "[%s]: enqueue failed, r=%d", DEV_NAME, r);
    }
}

POSSIBLY_UNUSED static int handle_cmd_test_done(struct RPC_PIPE_MSG_T *msg)
{
    enum RPC_PIPE_ID_T id = rpc_pipe_get_pipe_id(msg);
    enum PT_CORE_T core = pt_pipe_id_to_core(id);
    uint32_t case_id= msg->param;

    PT_TRACE(0, "========> [%s]: param=0x%x, result=0x%x", __func__, msg->param, msg->result);

    ASSERT(case_id < PT_TEST_CASE_QTY, "[%s]: invalid case_id=%d", __func__, case_id);

    struct PT_TEST_INST_T *p = &pt_tst_info[core][case_id];
    test_inst_set_result(p, msg->result, msg->ext_data, msg->ext_size);
    test_inst_set_done(p);
    return 0;
}

POSSIBLY_UNUSED static int handle_cmd_test_setup(struct RPC_PIPE_MSG_T *msg)
{
    POSSIBLY_UNUSED enum RPC_PIPE_ID_T id = rpc_pipe_get_pipe_id(msg);
    POSSIBLY_UNUSED enum PT_CORE_T core = pt_pipe_id_to_core(id);
    POSSIBLY_UNUSED uint32_t case_mask = msg->param;

    PT_TRACE(0, "=======> [%s]: id=%d, core=%d, case_mask=%x", __func__, id, core, case_mask);
    return 0;
}

POSSIBLY_UNUSED static int handle_cmd_test_run(struct RPC_PIPE_MSG_T *msg)
{
    enum RPC_PIPE_ID_T id = rpc_pipe_get_pipe_id(msg);
    enum PT_CORE_T core = pt_pipe_id_to_core(id);
    uint32_t case_mask= msg->param;

    PT_TRACE(0, "=========> [%s]: id=%d, core=%d, case_mask=%x", __func__, id, core, case_mask);
    pt_start_test(core, (enum PT_TEST_CASE_T)case_mask);
    return 0;
}

static void pt_app_recv_msg_task(void)
{
    uint32_t cmd;
    struct RPC_PIPE_MSG_T msg;
    int r = 0, reply = 1;
    enum MQ_CHAN_T chan = MQ_RX_CHAN;

    do {
        if (msg_queue_is_empty(chan)) {
            return;
        }
        r = msg_queue_dequeue(chan, &msg);
        if (r) {
            return;
        }
        cmd = msg.cmd;
        switch (cmd) {
        case PT_CMD_PING           :
            reply = 1;
            break;
#ifdef PT_CLI
        case PT_CMD_TEST_DONE      :
        case PT_CMD_BT_TEST_DONE   :
        case PT_CMD_MEM_TEST_DONE  :
            r = handle_cmd_test_done(&msg);
            break;
#endif
#ifdef PT_SVR
        case PT_CMD_TEST_SETUP     :
            r = handle_cmd_test_setup(&msg);
            break;
        case PT_CMD_TEST_GO        :
        case PT_CMD_BT_TEST_START  :
        case PT_CMD_MEM_TEST_START :
            pt_send_reply(&msg);
            reply = 0;
            r = handle_cmd_test_run(&msg);
            break;
#endif
        case PT_CMD_TEST_STALL     :
        default:
            TRACE(0, "[%s] WARN: unknown cmd",__func__);
            r = -1;
            break;
        }
        if (!r) {
            if (reply) {
                r = pt_send_reply(&msg);
                if (r) {
                    ASSERT(0, "[%s]: send reply failed, r=%d", __func__, r);
                }
            }
        } else {
            ASSERT(0, "[%s]: process failed, r=%d", __func__, r);
        }
    } while (1);
}

static void pt_app_send_msg_task(void)
{
    int r = 0;
    enum RPC_PIPE_ID_T id;
    enum MQ_CHAN_T chan = MQ_TX_CHAN;
    struct RPC_PIPE_MSG_T msg;

    do {
        if (msg_queue_is_empty(chan)) {
            return;
        }
        r = msg_queue_dequeue(chan, &msg);
        if (r) {
            return;
        }
        id = rpc_pipe_get_pipe_id(&msg);
        if (rpc_pipe_is_ext_msg(&msg)) {
            r = rpc_pipe_send_cmd_ext(id, msg.cmd, msg.param, msg.result, msg.ext_data, msg.ext_size);
        } else {
            r = rpc_pipe_send_cmd(id, msg.cmd, msg.param, msg.result);
        }
        ASSERT(r==0, "[%s]: send msg failed r=%d, id=%d, msg=%x/%x/%x",
            __func__, r, id, msg.cmd, msg.param, msg.result);
    } while (1);
}

#if defined(PT_SVR) && defined(PT_SVR_BTH)
#include "bt_host_core.h"
#endif

#if defined(PT_SVR) && defined(PT_SVR_SENS)
#include "sensor_hub_core.h"
#endif

#if defined(PT_CLI_DSP) || defined(PT_SVR_DSP)
typedef unsigned int (*DSP_RX_IRQ_HANDLER)(const void *data, unsigned int len);
typedef void (*DSP_TX_IRQ_HANDLER)(const void *data, unsigned int len);

static int dsp_core_send(const void *data, unsigned int len)
{
    ASSERT(0, "[%s]: FAKE", __func__);
    return 0;
}
#endif

int pt_open(enum PT_CORE_T core)
{
    int r = 0;
    enum RPC_PIPE_ID_T id = pt_core_to_pipe_id(core);
    RPC_PIPE_RPC_SEND_CB_T cb = NULL;

    PT_TRACE(0, "[%s]: core=%d", __func__, core);

    // client & server: init msg queue and test inst
    handshake_map &= ~(1<<core);
    test_inst_init();
    msg_queue_init();

    if (0) {
    }
#if defined(PT_CLI_BTH) || defined(PT_SVR_BTH)
    else if (core == PT_CORE_BTH) {
        cb = bt_host_send;
    }
#endif
#if defined(PT_CLI_SENS) || defined(PT_SVR_SENS)
    else if (core == PT_CORE_SENS) {
        cb = sensor_hub_send;
    }
#endif
#if defined(PT_CLI_DSP) || defined(PT_SVR_DSP)
    else if (core == PT_CORE_DSP_CP) {
        cb = dsp_core_send;
    }
#endif
    else {
        ASSERT(0, "[%s]: invalid core %d", __func__, core);
    }
    ASSERT(cb != NULL, "[%s]: null cb", __func__);

    // client & server: init rpc pipe
    rpc_pipe_init(id, true);
    r = rpc_pipe_open(id, cb);
    ASSERT(r == 0, "[%s]: open rpc pipe failed %d, id=%d", __func__, r, id);

    rpc_pipe_setup_msg_send_callback(id, pt_app_send_msg_handler);
    rpc_pipe_setup_msg_recv_callback(id, pt_app_recv_msg_handler);

    POSSIBLY_UNUSED RPC_PIPE_RX_DATA_HDLR_T rx_hdlr = NULL;
    POSSIBLY_UNUSED RPC_PIPE_TX_DATA_HDLR_T tx_hdlr = NULL;

    rx_hdlr = rpc_pipe_get_rx_handler(id);
    tx_hdlr = rpc_pipe_get_tx_handler(id);

    // client: open rpc device for pt core
#ifdef PT_CLI
    if (0) {
    }
#if defined(PT_CLI_BTH)
    else if (core == PT_CORE_BTH) {
        r = bt_host_open(rx_hdlr, tx_hdlr);
    }
#endif
#if defined(PT_CLI_SENS)
    else if (core == PT_CORE_SENS) {
        r = sensor_hub_open(rx_hdlr, tx_hdlr);
    }
#endif
#if defined(PT_CLI_DSP)
    else if (core == PT_CORE_DSP_CP) {
        r = dsp_open();
    }
#endif
    else {
        ASSERT(0, "[%s]: invalid core %d", __func__, core);
        return -2;
    }
#endif

    // server: setup rpc irq data handler for pt core
#ifdef PT_SVR
    if (0) {
    }
#if defined(PT_SVR_BTH)
    else if (core == PT_CORE_BTH) {
        bt_host_core_register_rx_irq_handler(rx_hdlr);
        bt_host_core_register_tx_done_irq_handler(tx_hdlr);
    }
#endif
#if defined(PT_SVR_SENS)
    else if (core == PT_CORE_SENS) {
        sensor_hub_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rx_hdlr);
        sensor_hub_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, tx_hdlr);
    }
#endif
#if defined(PT_SVR_DSP)
    else if (core == PT_CORE_DSP_CP) {
        TRACE(0, "TODO: DSP core setup irq handler");
    }
#endif
    else {
        ASSERT(0, "[%s]: invalid core %d", __func__, core);
    }
#endif

    PT_TRACE(0, "[%s]: done", __func__);
    return 0;
}

int pt_close(enum PT_CORE_T core)
{
    int r = 0;
    enum RPC_PIPE_ID_T id = pt_core_to_pipe_id(core);

    PT_TRACE(0, "[%s]: core=%d", __func__, core);

#ifdef PT_CLI
    if (0) {
    }
#ifdef PT_CLI_BTH
    else if (core == PT_CORE_BTH) {
        r = bt_host_close();
    }
#endif
#ifdef PT_CLI_SENS
    else if (core == PT_CORE_SENS) {
        r = sensor_hub_close();
    }
#endif
#if defined(PT_SVR_DSP)
    else if (core == PT_CORE_DSP_CP) {
        TRACE(0, "TODO: DSP core close");
    }
#endif
    else {
        ASSERT(0, "[%s]: invalid core %d", __func__, core);
    }
#endif

#ifdef PT_SVR
    if (0) {
    }
#if defined(PT_SVR_BTH)
    else if (core == PT_CORE_BTH) {
        bt_host_core_register_rx_irq_handler(NULL);
        bt_host_core_register_tx_done_irq_handler(NULL);
    }
#endif
#if defined(PT_SVR_SENS)
    else if (core == PT_CORE_SENS) {
        sensor_hub_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, NULL);
        sensor_hub_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, NULL);
    }
#endif
#if defined(PT_SVR_DSP)
    else if (core == PT_CORE_DSP_CP) {
        TRACE(0, "TODO: DSP core clear irq handler");
    }
#endif
    else {
        ASSERT(0, "[%s]: invalid core %d", __func__, core);
    }
#endif

    // client & server: close rpc pipe
    r = rpc_pipe_close(id);
    ASSERT(r==0, "[%s]: close rpc pipe failed %d, pid=%d", __func__, r, id);
    rpc_pipe_init(id, false);

    PT_TRACE(0, "[%s]: done", __func__);
    return 0;
}

int pt_cmd_enqueue(enum RPC_PIPE_ID_T id, uint32_t cmd, uint32_t param, uint32_t result)
{
    int r = 0;
    struct RPC_PIPE_MSG_T msg;

    memset((void *)&msg, 0, sizeof(msg));
    r = rpc_pipe_pack_msg(id, &msg, cmd, param, result, false, false, NULL, 0);
    r = msg_queue_enqueue(MQ_TX_CHAN, &msg);

    return r;
}

int pt_setup_test(enum PT_CORE_T core, enum PT_TEST_CASE_T case_id,
    PT_TEST_EXEC_CB_T exec_cb, PT_TEST_DONE_CB_T done_cb)
{
    int r = 0;
    int i;

    PT_TRACE(0, "[%s]: core=%d, case_id=0x%x", __func__, core, case_id);

    for (i = 0; i < PT_TEST_CASE_QTY; i++) {
        struct PT_TEST_INST_T *pi = &pt_tst_info[core][i];
        if (case_id & (1<<i)) {
            test_inst_setup(pi, i, exec_cb, done_cb);
        }
    }

#ifdef PT_CLI
    enum RPC_PIPE_ID_T pid = pt_core_to_pipe_id(core);
    r = pt_cmd_enqueue(pid, PT_CMD_TEST_SETUP, case_id, 0);
    PT_TRACE(0, "[%s]: done, r=%d", __func__, r);
#endif
    return r;
}

int pt_ping(enum PT_CORE_T core)
{
    int r = 0;
    enum RPC_PIPE_ID_T pid = pt_core_to_pipe_id(core);
    ping_msg_log_t *log = &ping_log[core];

    log->req_time = hal_sys_timer_get();
    log->req_cnt++;
#ifdef PT_CLI
    r = pt_cmd_enqueue(pid, PT_CMD_PING, log->req_time, log->req_cnt);
#else
    r = rpc_pipe_send_cmd(pid, PT_CMD_PING, log->req_time, log->req_cnt);
#endif
    PT_TRACE(0, "[%s]: done, r=%d", __func__, r);
    return r;
}

int pt_start_test(enum PT_CORE_T core, enum PT_TEST_CASE_T case_id)
{
    int r = 0;
    int i;

    PT_TRACE(0, "[%s]: core=%d", __func__, core);

    for (i = 0; i < PT_TEST_CASE_QTY; i++) {
        struct PT_TEST_INST_T *p = &pt_tst_info[core][i];
        if (case_id & (1<<i)) {
            test_inst_set_ongoing(p);
#ifdef PT_SVR
            enum RPC_PIPE_ID_T pid = pt_core_to_pipe_id(core);

            PT_TRACE(0, "[SVR][PT_START_TEST]: run exec[%d] start", i);
            test_inst_run_exec(p);

            void *log = NULL;
            uint32_t log_size = 0;

            log = pt_test_get_log(i, &log_size);
            rpc_pipe_send_cmd_ext(pid, PT_CMD_TEST_DONE, p->id, p->result, log, log_size);
            test_inst_clr_done(p);
            PT_TRACE(0, "[SVR][PT_START_TEST]: run exec[%d] done", i);
#endif
        }
    }

#ifdef PT_CLI
    enum RPC_PIPE_ID_T pid = pt_core_to_pipe_id(core);

    r = pt_cmd_enqueue(pid, PT_CMD_TEST_GO, case_id, 0);
    PT_TRACE(0, "[%s]: done, r=%d", __func__, r);
#endif
    return r;
}

int pt_stop_test(enum PT_CORE_T core, enum PT_TEST_CASE_T case_id)
{
    int r = 0;
    int i;

    PT_TRACE(0, "[%s]: core=%d", __func__, core);

#ifdef PT_CLI
    enum RPC_PIPE_ID_T pid = pt_core_to_pipe_id(core);
    r = pt_cmd_enqueue(pid, PT_CMD_TEST_STALL, case_id, 0);
#endif

    for (i = 0; i < PT_TEST_CASE_QTY; i++) {
        struct PT_TEST_INST_T *pi = &pt_tst_info[core][i];
        if (case_id & (1<<i)) {
            test_inst_clr_ongoing(pi);
        }
    }
    PT_TRACE(0, "[%s]: done, r=%d", __func__, r);
    return r;
}

void pt_loop(enum PT_CORE_T core)
{
    pt_app_recv_msg_task();
    pt_app_send_msg_task();
}

////////////////////////////////// PT ENTRY ///////////////////////////////
bool pt_get_test_result(struct PT_RESULT_T *res)
{
#if defined(PT_CLI)
    return pt_cli_get_test_result(res);
#else
    return false;
#endif
}

int pt_app_entry(void *arguments)
{
    int err = 0;

    TRACE(0, "[%s]:", __func__);

#if defined(PT_SVR)
    err = pt_svr_boot(NULL);

#elif defined(PT_CLI)
    pt_cli_request(PT_CLI_USER_MTEST);
    pt_cli_boot(NULL);

    if (arguments != NULL) {
        struct PT_RESULT_T res;
        bool success;
        uint32_t *state = (uint32_t *)arguments;

        success = pt_get_test_result(&res);
        ASSERT(success==true, "%s: get test result failed", __func__);
        state[0] = res.id;
        state[1] = res.state;
        state[2] = res.error;
        err = res.error;
    }
#else
#error "PT_SVR or PT_CLI should be defined !!"
#endif

    return err;
}

#endif
