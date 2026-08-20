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
#ifdef RPC_PIPE
#include "cmsis.h"
#include "string.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "rpc_pipe.h"
#include "pt_test_if.h"

//#define RPC_PIPE_DEBUG

#define PIPE_TRACE TRACE
#define PIPE_WARN  TRACE
//#define PIPE_TRACE do { } while(0)

#ifdef RPC_PIPE_DEBUG
#define PIPE_DBG TRACE
#else
#define PIPE_DBG(...) do{ }while(0)
#endif

struct RPC_PIPE_CTL_T {
    uint8_t open : 1;
    uint8_t wait_done : 1;
    uint8_t wait : 1;
    uint8_t init : 1;
    uint8_t rsv  : 4;

    uint8_t wait_cmd;
    uint32_t wait_cnt;
    uint32_t wait_dly;
};

static struct RPC_PIPE_CTL_T pipe_ctl[RPC_PIPE_QTY];

static struct RPC_PIPE_MSG_T pipe_cmd_msg[RPC_PIPE_QTY];
static struct RPC_PIPE_MSG_T pipe_rsp_msg[RPC_PIPE_QTY];

static RPC_PIPE_RPC_SEND_CB_T rpc_send_cb[RPC_PIPE_QTY];

static RPC_PIPE_MSG_RECV_CB_T msg_recv_cb[RPC_PIPE_QTY];
static RPC_PIPE_MSG_SEND_CB_T msg_send_cb[RPC_PIPE_QTY];

static void pipe_tx_data_common_hdlr(uint16_t hdr_id, const void *data, unsigned int len)
{
    struct RPC_PIPE_MSG_HDR_T *h = (struct RPC_PIPE_MSG_HDR_T *)data;
    enum RPC_PIPE_ID_T pipe_id = RPC_PIPE_QTY;

    PIPE_DBG(0, "[PIPE][TX][COMM][HDLR]: hdr=%x,data=%x,len=%d",hdr_id,(uint32_t)data,len);
    if (len < sizeof(*h)) {
        return;
    }
    struct RPC_PIPE_MSG_T *m = (struct RPC_PIPE_MSG_T *)data;

    switch (hdr_id) {
    case RPC_PIPE_MSG_HDR_0:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_0;
        }
        break;
    case RPC_PIPE_MSG_HDR_1:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_1;
        }
        break;
    case RPC_PIPE_MSG_HDR_2:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_2;
        }
        break;
    case RPC_PIPE_MSG_HDR_3:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_3;
        }
        break;
    case RPC_PIPE_MSG_HDR_4:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_4;
        }
        break;
    }
    if (pipe_id < RPC_PIPE_QTY) {
        struct RPC_PIPE_CTL_T *c = &pipe_ctl[pipe_id];
        if (c->wait && (c->wait_cmd == m->cmd)) {
            c->wait_done = 1;
            PIPE_DBG(0, "[PIPE][TX][COMM][HDLR]: cmd[%x] wait done", c->wait_cmd);
        }
        if (msg_send_cb[pipe_id]) {
            msg_send_cb[pipe_id](m, m->header.reply);
        }
    }
}

static void pipe_tx_data_hdlr0(const void *data, unsigned int len)
{
    pipe_tx_data_common_hdlr(RPC_PIPE_MSG_HDR_0, data, len);
}

static void pipe_tx_data_hdlr1(const void *data, unsigned int len)
{
    pipe_tx_data_common_hdlr(RPC_PIPE_MSG_HDR_1, data, len);
}

static void pipe_tx_data_hdlr2(const void *data, unsigned int len)
{
    pipe_tx_data_common_hdlr(RPC_PIPE_MSG_HDR_2, data, len);
}

static void pipe_tx_data_hdlr3(const void *data, unsigned int len)
{
    pipe_tx_data_common_hdlr(RPC_PIPE_MSG_HDR_3, data, len);
}

static void pipe_tx_data_hdlr4(const void *data, unsigned int len)
{
    pipe_tx_data_common_hdlr(RPC_PIPE_MSG_HDR_4, data, len);
}

static unsigned int pipe_rx_data_common_hdlr(uint16_t hdr_id, const void *data, unsigned int len)
{
    struct RPC_PIPE_MSG_HDR_T *h = (struct RPC_PIPE_MSG_HDR_T *)data;
    enum RPC_PIPE_ID_T pipe_id = RPC_PIPE_QTY;

    PIPE_DBG(0, "[PIPE][RX][COMM][HDLR]: hdr=%x,data=%x,len=%d",hdr_id,(uint32_t)data,len);

    if (len < sizeof(*h)) {
        return len;
    }
    struct RPC_PIPE_MSG_T *m = (struct RPC_PIPE_MSG_T *)data;

    switch (hdr_id) {
    case RPC_PIPE_MSG_HDR_0:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_0;
        }
        break;
    case RPC_PIPE_MSG_HDR_1:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_1;
        }
        break;
    case RPC_PIPE_MSG_HDR_2:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_2;
        }
        break;
    case RPC_PIPE_MSG_HDR_3:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_3;
        }
        break;
    case RPC_PIPE_MSG_HDR_4:
        if (m->header.id == hdr_id) {
            pipe_id = RPC_PIPE_ID_4;
        }
        break;
    default:
        break;
    }
    PIPE_DBG(0, "[PIPE][RX][COMM][HDLR]: pipe[%d]",pipe_id);
    if (pipe_id < RPC_PIPE_QTY) {
        if (msg_recv_cb[pipe_id]) {
            msg_recv_cb[pipe_id](m, m->header.reply);
        }
    }
    return len;
}

static unsigned int pipe_rx_data_hdlr0(const void *data, unsigned int len)
{
    return pipe_rx_data_common_hdlr(RPC_PIPE_MSG_HDR_0, data, len);
}

static unsigned int pipe_rx_data_hdlr1(const void *data, unsigned int len)
{
    return pipe_rx_data_common_hdlr(RPC_PIPE_MSG_HDR_1, data, len);
}

static unsigned int pipe_rx_data_hdlr2(const void *data, unsigned int len)
{
    return pipe_rx_data_common_hdlr(RPC_PIPE_MSG_HDR_2, data, len);
}

static unsigned int pipe_rx_data_hdlr3(const void *data, unsigned int len)
{
    return pipe_rx_data_common_hdlr(RPC_PIPE_MSG_HDR_3, data, len);
}

static unsigned int pipe_rx_data_hdlr4(const void *data, unsigned int len)
{
    return pipe_rx_data_common_hdlr(RPC_PIPE_MSG_HDR_4, data, len);
}

void rpc_pipe_setup_rpc_send_callback(enum RPC_PIPE_ID_T id, RPC_PIPE_RPC_SEND_CB_T callback)
{
    rpc_send_cb[id] = callback;
    PIPE_TRACE(0, "[setup rpc send cb]: id=%d, cb=%x", id, (uint32_t)callback);
}

void rpc_pipe_setup_msg_recv_callback(enum RPC_PIPE_ID_T id, RPC_PIPE_MSG_RECV_CB_T callback)
{
    PIPE_TRACE(0, "[setup msg recv cb]: id=%d, cb=%x", id, (uint32_t)callback);
    msg_recv_cb[id] = callback;
}

void rpc_pipe_setup_msg_send_callback(enum RPC_PIPE_ID_T id, RPC_PIPE_MSG_SEND_CB_T callback)
{
    PIPE_TRACE(0, "[setup msg send cb]: id=%d, cb=%x", id, (uint32_t)callback);
    msg_send_cb[id] = callback;
}

static void rpc_pipe_msg_init(enum RPC_PIPE_ID_T id)
{
    memset((void *)&pipe_cmd_msg[id], 0, sizeof(struct RPC_PIPE_MSG_T));
    memset((void *)&pipe_rsp_msg[id], 0, sizeof(struct RPC_PIPE_MSG_T));

    PIPE_TRACE(0, "[%s]: done", __func__);
}

int rpc_pipe_init(enum RPC_PIPE_ID_T id, bool init)
{
    struct RPC_PIPE_CTL_T *c = &pipe_ctl[id];

    if ((!!c->init) == init) {
        return 0;
    }
    if (init) {
        memset((void *)c, 0, sizeof(struct RPC_PIPE_CTL_T));
        c->init = 1;
    } else {
        memset((void *)c, 0, sizeof(struct RPC_PIPE_CTL_T));
    }
    PIPE_TRACE(0, "pipe[%d] %s done", id, init ? "init" : "deinit");
    return 0;
}

int rpc_pipe_open(enum RPC_PIPE_ID_T id, RPC_PIPE_RPC_SEND_CB_T callback)
{
    struct RPC_PIPE_CTL_T *c = &pipe_ctl[id];

    PIPE_TRACE(0, "[%s]: pipe[%d]", __func__, id);

    if (!c->init) {
        PIPE_TRACE(0, "[%s]: not inited", __func__);
        return -1;
    }
    if (c->open) {
        PIPE_TRACE(0, "[%s]: already opened", __func__);
        return 0;
    }
    rpc_pipe_msg_init(id);
    rpc_pipe_setup_rpc_send_callback(id, callback);
    c->open = 1;
    return 0;
}

int rpc_pipe_close(enum RPC_PIPE_ID_T id)
{
    struct RPC_PIPE_CTL_T *c = &pipe_ctl[id];

    if (c->open) {
        rpc_pipe_setup_rpc_send_callback(id, NULL);
        c->open = 0;
    }
    PIPE_TRACE(0, "[%s]: pipe[%d] done", __func__, id);
    return 0;
}

static int rpc_pipe_send_msg(enum RPC_PIPE_ID_T id, struct RPC_PIPE_MSG_T *msg)
{
    int r = 0;
    struct RPC_PIPE_CTL_T *c = &pipe_ctl[id];

//    PIPE_TRACE(0, "pipe[%d] send msg ...",id);
    c->wait_done = 0;
    if (rpc_send_cb[id]) {
        r = rpc_send_cb[id]((const void *)msg, sizeof(struct RPC_PIPE_MSG_T));
    }
    return r;
}

static int rpc_pipe_prepare_send(enum RPC_PIPE_ID_T id, struct RPC_PIPE_MSG_T *msg)
{
    uint8_t wait = 0;
    uint32_t dly = 0, cnt = 0;
    struct RPC_PIPE_CTL_T *c = &pipe_ctl[id];

    PIPE_DBG(0, "pipe[%d] prepare wait ...", id);

    rpc_pipe_get_delay_param(msg->cmd, &dly, &cnt, &wait);
    c->wait_cmd = msg->cmd;
    c->wait_dly = dly;
    c->wait_cnt = cnt;
    c->wait = wait;

    return 0;
}

int rpc_pipe_send_complete(enum RPC_PIPE_ID_T id)
{
    struct RPC_PIPE_CTL_T *c = &pipe_ctl[id];
    uint32_t cnt = c->wait_cnt;
    uint32_t dly = c->wait_dly;
    int done = 0, r = 0;

    if (!c->wait) {
        return 0;
    }
    PIPE_DBG(0, "[%s]: pipe[%d] wait cmd[%d] ,dly=%d, cnt=%d...", __func__, id, c->wait_cmd, dly, cnt);
    PIPE_DBG(0, "TIME0=[%d]", TICKS_TO_US(hal_sys_timer_get()));
    do {
        if (c->wait_done) {
            done = 1;
            c->wait = 0;
            PIPE_DBG(0, "[%s]: pipe[%d] wait done !", __func__, id);
            break;
        }
        if (!c->wait) {
            PIPE_DBG(0, "[%s]: no wait", __func__);
            break;
        }
        if (cnt == 0) {
            hal_trace_flush_output();
            ASSERT(0, "[%s]: pipe[%d] wait timeout %d US !", __func__, id, c->wait_cnt*c->wait_dly);
            break;
        }
        cnt--;
        hal_sys_timer_delay(US_TO_TICKS(dly));
    } while(1);

    PIPE_DBG(0, "TIME1=[%d]", TICKS_TO_US(hal_sys_timer_get()));
    if (!done) {
        if (c->wait && !c->wait_done) {
            r = -1;
            hal_trace_flush_output();
            ASSERT(0, "[%s]: r=%d", __func__, r);
        }
    }
    return r;
}

static int rpc_pipe_clear_wait(enum RPC_PIPE_ID_T id)
{
    struct RPC_PIPE_CTL_T *c = &pipe_ctl[id];

    if (c->wait) {
        c->wait = 0;
        c->wait_cnt = 0;
        c->wait_dly = 0;
        c->wait_done = 0;
    }
    return 0;
}

static int setup_ext_data(struct RPC_PIPE_MSG_T *msg, uint8_t *ext_data, uint32_t ext_size)
{
    ASSERT(ext_size <= sizeof(msg->ext_data), "[%s]: invalid ext_size=%d", __func__, ext_size);

    msg->ext_size = ext_size;
    if ((ext_size > 0) && (ext_data != NULL)) {
        memcpy((void *)&msg->ext_data[0], (void *)ext_data, ext_size);
    }
    return 0;
}

static void zero_ext_data(struct RPC_PIPE_MSG_T *msg)
{
    msg->ext_size = 0;
}

bool rpc_pipe_is_ext_msg(struct RPC_PIPE_MSG_T *msg)
{
    return msg->ext_size > 0 ? true : false;
}

int rpc_pipe_pack_msg(enum RPC_PIPE_ID_T id, struct RPC_PIPE_MSG_T *msg,
    uint32_t cmd, uint32_t param, uint32_t result, bool reply,
    bool extend, uint8_t *ext_data, uint32_t ext_size)
{
    uint16_t hdr_id = 0;

    if (id == RPC_PIPE_ID_0) {
        hdr_id = RPC_PIPE_MSG_HDR_0;
    } else if (id == RPC_PIPE_ID_1) {
        hdr_id = RPC_PIPE_MSG_HDR_1;
    } else if (id == RPC_PIPE_ID_2) {
        hdr_id = RPC_PIPE_MSG_HDR_2;
    } else {
        hal_trace_flush_output();
        ASSERT(0, "invalid PIPE ID %d", id);
        return -1;
    }
    msg->header.id = hdr_id;
    msg->header.reply = reply ? 1 : 0;
    msg->cmd = cmd;
    msg->param = param;
    msg->result = result;
    if (extend) {
        msg->ext_size = ext_size;
        ASSERT(ext_size < sizeof(msg->ext_data), "%s: invalid ext_size=%d", __func__, ext_size);
        if (ext_size > 0) {
            ASSERT(ext_data != NULL, "%s: null ptr", __func__);
            memcpy((void *)msg->ext_data, (void *)ext_data, ext_size);
        }
    }
    return 0;
}

int rpc_pipe_send_common(enum RPC_PIPE_ID_T id, struct RPC_PIPE_MSG_T *msg,
    uint32_t cmd, uint32_t param, uint32_t result, bool reply)
{
    int r = 0;
    uint32_t lock;

    PIPE_TRACE(0, "[PIPE-%d][SEND][COMM]:0x%x/0x%x/0x%x/%d", id, cmd, param, result, reply);

    lock = int_lock();
    rpc_pipe_pack_msg(id, msg, cmd, param, result, reply, false, NULL, 0);
    rpc_pipe_prepare_send(id, msg);
    int_unlock(lock);

    r = rpc_pipe_send_msg(id, msg);
    if (r) {
        hal_trace_flush_output();
        ASSERT(0, "send msg failed %d", r);
        rpc_pipe_clear_wait(id);
        goto _exit;
    }
    r = rpc_pipe_send_complete(id);
    if (r) {
        hal_trace_flush_output();
        ASSERT(0, "wait msg ack failed %d", r);
        rpc_pipe_clear_wait(id);
    }
_exit:
    return r;
}

int rpc_pipe_send_cmd(enum RPC_PIPE_ID_T id, uint32_t cmd, uint32_t param, uint32_t result)
{
    struct RPC_PIPE_MSG_T *msg = &pipe_cmd_msg[id];

    zero_ext_data(msg);
    return rpc_pipe_send_common(id, msg, cmd, param, result, false);
}

int rpc_pipe_send_cmd_ext(enum RPC_PIPE_ID_T id, uint32_t cmd, uint32_t param, uint32_t result,
    uint8_t *ext_data, uint32_t ext_size)
{
    struct RPC_PIPE_MSG_T *msg = &pipe_cmd_msg[id];

    setup_ext_data(msg, ext_data, ext_size);
    return rpc_pipe_send_common(id, msg, cmd, param, result, false);
}

int rpc_pipe_send_rsp(enum RPC_PIPE_ID_T id, uint32_t cmd, uint32_t result)
{
    struct RPC_PIPE_MSG_T *msg = &pipe_rsp_msg[id];

    zero_ext_data(msg);
    return rpc_pipe_send_common(id, msg, cmd, 0, result, true);
}

RPC_PIPE_TX_DATA_HDLR_T rpc_pipe_get_tx_handler(enum RPC_PIPE_ID_T id)
{
    RPC_PIPE_TX_DATA_HDLR_T hdlr = NULL;

    switch (id) {
    case RPC_PIPE_ID_0:
        hdlr = pipe_tx_data_hdlr0;
        break;
    case RPC_PIPE_ID_1:
        hdlr = pipe_tx_data_hdlr1;
        break;
    case RPC_PIPE_ID_2:
        hdlr = pipe_tx_data_hdlr2;
        break;
    case RPC_PIPE_ID_3:
        hdlr = pipe_tx_data_hdlr3;
        break;
    case RPC_PIPE_ID_4:
        hdlr = pipe_tx_data_hdlr4;
        break;
    default:
        break;
    }
    ASSERT(hdlr != NULL, "%s: null hdlr, id=%d", __func__, id);
    PIPE_DBG(0, "[%s]: pipe[%d]: hdlr=%x", __func__, id, (uint32_t)hdlr);
    return hdlr;
}

RPC_PIPE_RX_DATA_HDLR_T rpc_pipe_get_rx_handler(enum RPC_PIPE_ID_T id)
{
    RPC_PIPE_RX_DATA_HDLR_T hdlr = NULL;

    switch (id) {
    case RPC_PIPE_ID_0:
        hdlr = pipe_rx_data_hdlr0;
        break;
    case RPC_PIPE_ID_1:
        hdlr = pipe_rx_data_hdlr1;
        break;
    case RPC_PIPE_ID_2:
        hdlr = pipe_rx_data_hdlr2;
        break;
    case RPC_PIPE_ID_3:
        hdlr = pipe_rx_data_hdlr3;
        break;
    case RPC_PIPE_ID_4:
        hdlr = pipe_rx_data_hdlr4;
        break;
    default:
        break;
    }
    ASSERT(hdlr != NULL, "%s: null hdlr, id=%d", __func__, id);
    PIPE_DBG(0, "[%s]: pipe[%d]: hdlr=%x", __func__, id, (uint32_t)hdlr);
    return hdlr;
}

enum RPC_PIPE_ID_T rpc_pipe_get_pipe_id(struct RPC_PIPE_MSG_T *msg)
{
    enum RPC_PIPE_ID_T id = RPC_PIPE_QTY;

    switch (msg->header.id) {
    case RPC_PIPE_MSG_HDR_0:
        id = RPC_PIPE_ID_0;
        break;
    case RPC_PIPE_MSG_HDR_1:
        id = RPC_PIPE_ID_1;
        break;
    case RPC_PIPE_MSG_HDR_2:
        id = RPC_PIPE_ID_2;
        break;
    case RPC_PIPE_MSG_HDR_3:
        id = RPC_PIPE_ID_3;
        break;
    case RPC_PIPE_MSG_HDR_4:
        id = RPC_PIPE_ID_4;
        break;
    default:
        break;
    }
    ASSERT(id < RPC_PIPE_QTY, "[%s]: invalid msg header id: %x", __func__, msg->header.id);
    return id;
}

#endif
