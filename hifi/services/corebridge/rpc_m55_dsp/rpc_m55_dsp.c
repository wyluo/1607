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
#include "cmsis.h"
#include "plat_types.h"
#include "hal_trace.h"
#include "string.h"
#include "dsp_hifi4_ipc.h"
#include "hal_timer.h"
#include "app_rpc.h"
#include "rpc_queue.h"
#include "rpc_m55_dsp.h"
#include "stream_dma_rpc.h"
#include "dsp_hifi_core.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif

#define M55_DSP_TRACE(s,...)     TRACE(s, ##__VA_ARGS__)

// #define RPC_M55_DSP_RAW_LOG_DUMP_EN
#define SEND_DATA_RETRY_NUMBER (20)

#ifndef RPC_M55_DSP_RX_BUFF_SIZE
#define RPC_M55_DSP_RX_BUFF_SIZE (2048)
#endif

#ifndef RPC_M55_DSP_TX_BUFF_SIZE
#define RPC_M55_DSP_TX_BUFF_SIZE (2048)
#endif

#ifndef M55_DSP_SEMA_MAX_NUM
#define M55_DSP_SEMA_MAX_NUM (65535u)
#endif

extern uint32_t __rpc_m55_dsp_cmd_table_start[];
extern uint32_t __rpc_m55_dsp_cmd_table_end[];

#define M55_DSP_TASK_CMD_PTR_FROM_ENTRY_INDEX(entryIndex)   \
    ((rpc_cmd_inst_t *)                    \
    ((uint32_t)__rpc_m55_dsp_cmd_table_start +             \
    (entryIndex)*sizeof(rpc_cmd_inst_t)))

 enum SEMA_STATUS {
    SEMA_OK = 0,
    SEMA_ERROR = -1,
    SEMA_TIMEOUT = -2,
};

#ifndef RTOS
typedef unsigned int sema_id_t;
#else
typedef osSemaphoreId sema_id_t;
osSemaphoreDef(m55_dsp_tx_queue_sema);
osSemaphoreDef(m55_dsp_rx_queue_sema);
osSemaphoreDef(m55_dsp_cmd_tx_done_sema);
osSemaphoreDef(m55_dsp_cmd_wait_rsp_sema);
#endif

typedef struct {
    volatile sema_id_t tx_queue_sema;
    volatile sema_id_t rx_queue_sema;
    volatile sema_id_t cmd_tx_done_sema;
    volatile sema_id_t cmd_wait_rsp_sema;
    CQueue tx_queue;
    CQueue rx_queue;
    uint8_t *tx_queue_buff;
    uint8_t *rx_queue_buff;
    uint16_t tx_queue_len;
    uint16_t rx_queue_len;
    uint16_t tx_queue_num;
    uint16_t rx_queue_num;
    uint16_t cmd_seq;
    bool core_ctx_inited;
} rpc_core_ctx_t;

rpc_core_ctx_t m55_dsp_core_ctx = {
    .core_ctx_inited= false,
};

static volatile uint8_t m55_dsp_tx_buff[RPC_M55_DSP_TX_BUFF_SIZE];
static volatile uint8_t m55_dsp_rx_buff[RPC_M55_DSP_RX_BUFF_SIZE];

static dsp_core_rx_irq_handler_t core_rx_handler[CORE_IRQ_HDLR_ID_QTY];
static dsp_core_tx_done_irq_handler_t core_tx_handler[CORE_IRQ_HDLR_ID_QTY];

void dsp_core_register_rx_irq_handler(enum CORE_IRQ_HDLR_ID_T id, dsp_core_rx_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "[%s]: Bad id=%d", __func__, id);
    core_rx_handler[id] = irqHandler;
}

void dsp_core_register_tx_done_irq_handler(enum CORE_IRQ_HDLR_ID_T id, dsp_core_tx_done_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "[%s]: Bad id=%d", __func__, id);
    core_tx_handler[id] = irqHandler;
}

static rpc_core_ctx_t* m55_dsp_get_ctx(void)
{
    return &m55_dsp_core_ctx;
}

static int32_t tx_queue_sema_wait(void)
{
    int ret = -1;
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
#ifndef RTOS
    if (ctx->tx_queue_sema > 0) {
        ctx->tx_queue_sema--;
        ret = 0;
    }
#else
    osSemaphoreWait(ctx->tx_queue_sema, osWaitForever);
#endif
    return ret;
}

static void tx_queue_sema_set(void)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
#ifndef RTOS
    ctx->tx_queue_sema++;
#else
    osSemaphoreRelease(ctx->tx_queue_sema);
#endif
}

static int32_t rx_queue_sema_wait(void)
{
    int ret = -1;
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
#ifndef RTOS
    if (ctx->rx_queue_sema > 0) {
        ctx->rx_queue_sema--;
        ret = 0;
    }
#else
    osSemaphoreWait(ctx->rx_queue_sema, osWaitForever);
#endif
    return ret;
}

static void rx_queue_sema_set(void)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
#ifndef RTOS
    ctx->rx_queue_sema++;
#else
    osSemaphoreRelease(ctx->rx_queue_sema);
#endif
}

static int32_t cmd_tx_done_sema_wait(void)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
#ifndef RTOS
    for(;;) {
        if (!ctx->cmd_tx_done_sema) {
            /* TRACE(0, "wait for cmd"); */
            __asm__ volatile ("waiti 0");
            continue;
        }
        ctx->cmd_tx_done_sema--;
        return 0;
    }
#else
    osSemaphoreWait(ctx->cmd_tx_done_sema, osWaitForever);
    return 0;
#endif
}

static void cmd_tx_done_sema_set(void)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
#ifndef RTOS
    ctx->cmd_tx_done_sema++;
#else
    osSemaphoreRelease(ctx->cmd_tx_done_sema);
#endif
}

static int32_t cmd_rsp_sema_wait(uint32_t timeout)
{
    uint32_t cnt = 0;
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();

#ifndef RTOS
    uint32_t stime = 0, etime = 0;
    stime = hal_sys_timer_get();
    while (++cnt < timeout)
    {
        if (!(ctx->cmd_wait_rsp_sema)) {
            __asm__ volatile ("waiti 0");
            continue;
        }
    }

    etime = hal_sys_timer_get();

    M55_DSP_TRACE(0,"got rsp sema:%d cnt:%d/%d %d", \
                ctx->cmd_wait_rsp_sema, \
                cnt,timeout, (etime-stime));
    if (cnt == timeout) {
        return -1;
    } else {
        return cnt;
    }
#else
    //TODO
    osSemaphoreWait(ctx->cmd_wait_rsp_sema, timeout);
    return cnt;
#endif
}

static void cmd_rsp_sema_set(void)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
#ifndef RTOS
    ctx->cmd_wait_rsp_sema++;
#else
    osSemaphoreRelease(ctx->cmd_wait_rsp_sema);
#endif
}

static unsigned int m55_dsp_data_received(const void* data, unsigned int len)
{
#ifdef RPC_M55_DSP_RAW_LOG_DUMP_EN
    M55_DSP_TRACE(0, "%s %d", __func__, len);
    DUMP8("0x%02x ", data, len);
#endif

    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    rpc_queue_push(&ctx->rx_queue, data, len, &ctx->rx_queue_num);
    // notify rx thread
    rx_queue_sema_set();
    return len;
}

static void m55_dsp_data_tx_done(const void* data, unsigned int len)
{
    M55_DSP_TRACE(0, "%s", __func__);

    cmd_tx_done_sema_set();
}

#ifdef DMA_AUDIO_APP
#define DMA_AUD_RSP_CMD(cmd) (0x8000|(cmd))
void app_dma_audio_check_conflict_cmd(void)
{
    //FIXME: check rpc app msg id
#if 0
    uint32_t i;
    uint16_t cmd_code[] = {DMA_MSG_ID_RPC, DMA_AUD_RSP_CMD(DMA_MSG_ID_RPC)};
    app_dsp_m55_bridge_instant_cmd_instance_t *inst_i = NULL;
    app_dsp_m55_bridge_task_cmd_instance_t *inst_t = NULL;

    for (i = 0; i < ARRAY_SIZE(cmd_code); i++) {
        inst_i = app_dsp_m55_bridge_find_instant_cmd_entry(cmd_code[i]);
        ASSERT(inst_i==NULL, "%s: inst cmd 0x%x conflict", __func__, cmd_code[i]);
        inst_t = app_dsp_m55_bridge_find_task_cmd_entry(cmd_code[i]);
        ASSERT(inst_t==NULL, "%s: task cmd 0x%x conflict", __func__, cmd_code[i]);
    }
#endif
}

static bool app_dma_audio_cmd_filter(const void *data, unsigned int len)
{
    struct DMA_MSG_HDR_T msg;

    if (len < sizeof(struct DMA_MSG_HDR_T)) {
        return false;
    }
    memcpy(&msg, data, sizeof(struct DMA_MSG_HDR_T));
    if (msg.id == DMA_MSG_ID_RPC) {
        return true;
    }
    return false;
}
#endif /* DMA_AUDIO_APP */

static unsigned int m55_dsp_rx_irq_handler(const void *data, unsigned int len)
{
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;
    uint32_t ret = len;

    if ((len == sizeof("Ready")) && (strncmp((char *)data, "Ready", strlen("Ready")) == 0)) {
        TRACE_IMM(0, "[%s] done", __func__);
        return ret;
    }

#ifdef DMA_AUDIO_APP
    if (app_dma_audio_cmd_filter(data, len)) {
        i = CORE_IRQ_HDLR_PRIO_HIGH;
    }
#endif
    if (core_rx_handler[i]) {
        ret = core_rx_handler[i](data, len);
    }
    return ret;
}

static void m55_dsp_tx_irq_handler(const void *data, unsigned int len)
{
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;

#ifdef DMA_AUDIO_APP
    if (app_dma_audio_cmd_filter(data, len)) {
        i = CORE_IRQ_HDLR_PRIO_HIGH;
    }
#endif
    if (core_tx_handler[i]) {
        core_tx_handler[i](data, len);
    }
}

static void m55_dsp_init_handler(void)
{
    TRACE(1, "[%s]: ", __func__);

    dsp_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, m55_dsp_data_received);
    dsp_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, m55_dsp_data_tx_done);
}

static void m55_dsp_core_open(void)
{
    int ret;
    m55_dsp_init_handler();
    ret = dsp_hifi4_ipc_open(m55_dsp_rx_irq_handler, m55_dsp_tx_irq_handler);
    ASSERT(ret == 0, "dsp_hifi4_ipc_open failed: %d", ret);
}

static int m55_dsp_send(const void *data, uint32_t len)
{
    int32_t retry = SEND_DATA_RETRY_NUMBER;
    int ret;

    do {
        ret = dsp_hifi4_send(data, len);
        if (ret != 0) {
            osDelay(1);
        }
    } while (retry-- && ret);

    ASSERT(ret == 0, "%s: Failed.to-send.msg:%d", __func__, ret);

    return 0;
}

static rpc_cmd_inst_t* m55_dsp_get_task_cmd_entry(uint16_t cmdcode)
{
    uint32_t index;
    for (index = 0;
        index < ((uint32_t)__rpc_m55_dsp_cmd_table_end-
        (uint32_t)__rpc_m55_dsp_cmd_table_start)/sizeof(rpc_cmd_inst_t);
        index++) {
        if (M55_DSP_TASK_CMD_PTR_FROM_ENTRY_INDEX(index)->cmdcode == cmdcode) {
            return M55_DSP_TASK_CMD_PTR_FROM_ENTRY_INDEX(index);
        }
    }

    ASSERT(0, "[%s] find cmdcode index failed, wrong_cmdcode=%x", __func__, cmdcode);
    return NULL;
}

static void m55_dsp_print_cmdcode(uint16_t cmdCode, uint16_t seq,uint8_t *p_buff)
{
    POSSIBLY_UNUSED rpc_cmd_inst_t* pInstance =
        m55_dsp_get_task_cmd_entry(cmdCode);

    M55_DSP_TRACE(1,"dsp2m55:-------TRS: cmdcode=%s seq = %d ------->", \
              pInstance->cmd_code_str,seq);
}

static void m55_dsp_transmit_data(
    rpc_cmd_inst_t* pCmdInstance,
    uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    rpc_core_data_t dataPacket;
    dataPacket.cmdcode = cmdcode;
    dataPacket.cmdseq = ctx->cmd_seq++;

    ASSERT(length <= RPC_MAX_DATA_PACKET_SIZE,
        "rpc_dsp2m55 tx size %d > max %d", length,
        RPC_MAX_DATA_PACKET_SIZE);

    m55_dsp_print_cmdcode(cmdcode, dataPacket.cmdseq,p_buff);

    memcpy(dataPacket.content, p_buff, length);
    m55_dsp_send((const uint8_t *)&dataPacket, length+sizeof(dataPacket.cmdcode) + sizeof(dataPacket.cmdseq));

#ifdef RPC_M55_DSP_RAW_LOG_DUMP_EN
    DUMP8("0x%02x ", (uint8_t*)(&dataPacket), length + sizeof(dataPacket.cmdcode) + sizeof(dataPacket.cmdseq));
#endif

    // uint32_t currentMs = hal_sys_timer_get();
    cmd_tx_done_sema_wait();
    // M55_DSP_TRACE(0, "tx cost %d", hal_sys_timer_get()-currentMs);

    if (pCmdInstance->cmd_transmit_done_handler) {
        pCmdInstance->cmd_transmit_done_handler(
            cmdcode, p_buff, length);
    }
}

static void m55_dsp_send_cmd_rsp_handler(uint8_t *p_buff, uint16_t length)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    rpc_cmd_inst_t* POSSIBLY_UNUSED cmdEntry;
    rpc_core_data_t cmddata;

    ASSERT(length <= RPC_MAX_DATA_PACKET_SIZE,
        "%s: length(%d) out of range(%d)", __func__,
        length, RPC_MAX_DATA_PACKET_SIZE);

    cmddata.cmdcode = M55_DSP_TASK_CMD_RSP;
    cmddata.cmdseq = ctx->cmd_seq++;
    memcpy(cmddata.content, p_buff, length);

    cmdEntry = m55_dsp_get_task_cmd_entry(*(uint16_t *)p_buff);
    M55_DSP_TRACE(2,"dsp2m55:-------TRS RSP to cmdcode=%s seq = %d------->", \
          cmdEntry->cmd_code_str,cmddata.cmdseq);

#ifdef RPC_M55_DSP_RAW_LOG_DUMP_EN
    DUMP8("0x%02x ", (uint8_t*)&cmddata, length + sizeof(cmddata.cmdseq) + sizeof(cmddata.cmdcode));
#endif

    m55_dsp_send((const uint8_t *)&cmddata, length + sizeof(cmddata.cmdcode) + sizeof(cmddata.cmdseq));

    cmd_tx_done_sema_wait();
}

static void m55_dsp_cmd_rsp_recevied_handler(uint8_t *p_buff, uint16_t length)
{
    //real cmd code responsed
    uint16_t rspcode = ((p_buff[1] << 8) | p_buff[0]);
    rpc_cmd_inst_t* pInstance =
                m55_dsp_get_task_cmd_entry(rspcode);

     M55_DSP_TRACE(2,"dsp2m55:<-----------RCV_RSP: cmdcode=%s-------", \
          pInstance->cmd_code_str);

    uint32_t timeout_ms = pInstance->cmd_wait_rsp_timeout_ms;
    if (pInstance->cmd_rsp_received_handle) {
        pInstance->cmd_rsp_received_handle(&p_buff[2],
            length - 2);
        if (timeout_ms > 0) {
            cmd_rsp_sema_set();
        }
    } else {
        M55_DSP_TRACE(0,"dsp2m55:rsp no handler");
    }
}

RPC_M55_DSP_TASK_CMD_TO_ADD(M55_DSP_TASK_CMD_RSP,
                            "m55_dsp task cmd rsp",
                            m55_dsp_send_cmd_rsp_handler,
                            m55_dsp_cmd_rsp_recevied_handler,
                            0,
                            NULL,
                            NULL,
                            NULL);

static void m55_dsp_tx_process_handler(uint8_t* p_data_buff, uint16_t length)
{
#ifdef RPC_M55_DSP_RAW_LOG_DUMP_EN
    DUMP8("0x%02x ", p_data_buff, length);
#endif

    rpc_cmd_data_t *dataPacket = (rpc_cmd_data_t*)p_data_buff;

    rpc_cmd_inst_t* pInstance =
        m55_dsp_get_task_cmd_entry(dataPacket->cmdcode);
    if (pInstance->cmd_transmit_handler) {
        pInstance->cmd_transmit_handler(&dataPacket->content[0], \
                                           length - sizeof(dataPacket->cmdcode));
    }
}

#ifndef RTOS
static void m55_dsp_tx_event_run(void)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    int ret;
    ret = tx_queue_sema_wait();
    if (ret == SEMA_OK) {
            if (rpc_get_queue_length(&ctx->tx_queue) > 0) {
                uint8_t send_tmp_buffer[512];
                uint16_t send_length =
                    rpc_queue_get_next_entry_length(
                        &ctx->tx_queue);

                ASSERT(send_length <= sizeof(send_tmp_buffer),
                    "send data size %d is bigger than tmp tx buf size!", send_length);

                if (send_length > 0) {
                    rpc_queue_pop(&ctx->tx_queue, send_tmp_buffer, send_length, &ctx->tx_queue_num);
                    m55_dsp_tx_process_handler(send_tmp_buffer, send_length);
                }
            }
    }
}
#endif

static void m55_dsp_rx_process_handler(uint8_t* p_data_buff, uint16_t length)
{
    rpc_core_data_t* pDataPacket = (rpc_core_data_t *)p_data_buff;

    rpc_cmd_inst_t* pInstance =
        m55_dsp_get_task_cmd_entry(pDataPacket->cmdcode);

    if (M55_DSP_TASK_CMD_RSP != pDataPacket->cmdcode) {
        M55_DSP_TRACE(0,"dsp2m55:<-----------RCV:cmdcode=%s seq = %d len=%d-------", \
                pInstance->cmd_code_str, pDataPacket->cmdseq ,length);
    }else {
        M55_DSP_TRACE(2,"dsp2m55:<-----------RCV_RSP: cmdcode=%s seq = %d len %d-------", \
                pInstance->cmd_code_str,pDataPacket->cmdseq,length);
    }

#ifdef RPC_M55_DSP_RAW_LOG_DUMP_EN
    DUMP8("0x%02x ", p_data_buff, length);
#endif
    if (pInstance->cmd_received_handler) {
        pInstance->cmd_received_handler(pDataPacket->content, \
                length-sizeof(pDataPacket->cmdcode) - sizeof(pDataPacket->cmdseq));
    }
}

#ifndef RTOS
void m55_dsp_rx_event_run(void)
{
    int ret;
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();

    ret = rx_queue_sema_wait();
    if (ret == SEMA_OK) {
        if (rpc_get_queue_length(&ctx->rx_queue) > 0) {
            uint8_t rcv_tmp_buffer[512];

            uint16_t rcv_length =
                rpc_queue_get_next_entry_length(
                    &ctx->rx_queue);

            ASSERT(rcv_length <= sizeof(rcv_tmp_buffer),
                "received data size %d is bigger than tmp rx buf size!", rcv_length);
            if (rcv_length > 0) {
                rpc_queue_pop(&ctx->rx_queue, rcv_tmp_buffer, rcv_length, &ctx->rx_queue_num);
                m55_dsp_rx_process_handler(rcv_tmp_buffer, rcv_length);
            }
        }
    }
}
#endif

int32_t rpc_m55_dsp_send_cmd(uint16_t cmdcode,const uint8_t *p_buff, uint16_t length)
{
    ASSERT(length <= RPC_MAX_DATA_PACKET_SIZE,
        "core bridge tx size %d > max %d", length,
        RPC_MAX_DATA_PACKET_SIZE);

    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    rpc_cmd_data_t dataPacket;
    dataPacket.cmdcode = cmdcode;
    memcpy(dataPacket.content, p_buff, length);

    rpc_queue_push(&ctx->tx_queue, (const uint8_t*)&dataPacket, sizeof(cmdcode) + length, &ctx->tx_queue_num);

    // notify tx thread
    tx_queue_sema_set();
    return 0;
}

int32_t rpc_m55_dsp_send_data_no_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    rpc_cmd_inst_t* pInstance =
            m55_dsp_get_task_cmd_entry(cmdcode);

    ASSERT(0 == pInstance->cmd_wait_rsp_timeout_ms, \
           "%s: cmdCode:0x%x wait rsp timeout:%d should be 0", __func__, \
           pInstance->cmd_wait_rsp_timeout_ms, \
           cmdcode);

    m55_dsp_transmit_data(pInstance, cmdcode, p_buff, length);
    return 0;
}

int32_t rpc_m55_dsp_send_data_wait_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length)
{
    rpc_cmd_inst_t* pInstance =
            m55_dsp_get_task_cmd_entry(cmdcode);

    ASSERT(pInstance->cmd_wait_rsp_timeout_ms > 0, \
           "%s: cmdCode:0x%x wait rsp timeout:%d should be > 0", __func__, \
           pInstance->cmd_wait_rsp_timeout_ms, \
           cmdcode);

    m55_dsp_transmit_data(pInstance, cmdcode, p_buff, length);

    uint32_t POSSIBLY_UNUSED stime = 0, etime = 0;

    stime = hal_sys_timer_get();

    int32_t returnValue = 0;
    returnValue = cmd_rsp_sema_wait(pInstance->cmd_wait_rsp_timeout_ms);
    etime = hal_sys_timer_get();

#ifndef RTOS
    if ((0 == returnValue) || (-1 == returnValue))
#else
    if (returnValue != osOK)
#endif
    {
        M55_DSP_TRACE(2,"%s err = %d",__func__,returnValue);
        M55_DSP_TRACE(2,"dsp2m55:wait rsp to cmdcode=%s timeout(%d)", \
              pInstance->cmd_code_str, \
              (etime-stime)/16000);

        if (pInstance->cmd_wait_rsp_timeout_handle)
        {
            pInstance->cmd_wait_rsp_timeout_handle(
                p_buff,length);
        }
    }
    return 0;
}

int32_t rpc_m55_dsp_send_cmd_rsp(uint16_t rsp_code, uint8_t *p_buff, uint16_t length)
{
    ASSERT(length <= RPC_MAX_DATA_PACKET_SIZE,
        "dsp2m55 tx size %d > max %d", length,
        RPC_MAX_DATA_PACKET_SIZE);

    rpc_cmd_data_t dataPacket;
    dataPacket.cmdcode = rsp_code;
    memcpy(dataPacket.content, p_buff, length);

    rpc_cmd_inst_t* cmdEntry =
            m55_dsp_get_task_cmd_entry(M55_DSP_TASK_CMD_RSP);
    cmdEntry->cmd_transmit_handler((uint8_t*)&dataPacket, length + sizeof(dataPacket.cmdcode));

    return 0;
}

void rpc_m55_dsp_cmd_table_check(void)
{
    POSSIBLY_UNUSED uint32_t tableLen = (uint32_t)__rpc_m55_dsp_cmd_table_end - (uint32_t)__rpc_m55_dsp_cmd_table_start;
    M55_DSP_TRACE(0, "start:%p end:%p len:%d size:%d", \
                __rpc_m55_dsp_cmd_table_start, \
                __rpc_m55_dsp_cmd_table_end, \
                tableLen, \
                sizeof(rpc_cmd_inst_t));
    DUMP8("0x%02x ", (uint8_t*)__rpc_m55_dsp_cmd_table_start, sizeof(rpc_cmd_inst_t));
    DUMP8("0x%02x ", (uint8_t*)__rpc_m55_dsp_cmd_table_start + 1*sizeof(rpc_cmd_inst_t), sizeof(rpc_cmd_inst_t));
    DUMP8("0x%02x ", (uint8_t*)__rpc_m55_dsp_cmd_table_start + 2*sizeof(rpc_cmd_inst_t), sizeof(rpc_cmd_inst_t));

    rpc_cmd_inst_t* POSSIBLY_UNUSED pInstance = NULL;
    pInstance = M55_DSP_TASK_CMD_PTR_FROM_ENTRY_INDEX(0);
    M55_DSP_TRACE(1,"m552dsp:-------TRS: cmdcode=%s cmd = %d %p------->", \
              pInstance->cmd_code_str,pInstance->cmdcode, pInstance);

    pInstance = M55_DSP_TASK_CMD_PTR_FROM_ENTRY_INDEX(1);
    M55_DSP_TRACE(1,"m552dsp:-------TRS: cmdcode=%s cmd = %d %p------->", \
              pInstance->cmd_code_str,pInstance->cmdcode, pInstance);

    pInstance = M55_DSP_TASK_CMD_PTR_FROM_ENTRY_INDEX(2);
    M55_DSP_TRACE(1,"m552dsp:-------TRS: cmdcode=%s cmd = %d %p------->", \
              pInstance->cmd_code_str,pInstance->cmdcode, pInstance);

}

void rpc_m55_dsp_fetch_tx_queue(uint16_t cmd_code,
                                uint8_t *buffer,
                                uint16_t *length,
                                uint16_t threshold)
{
    int32_t ret;
    rpc_core_ctx_t *ctx = m55_dsp_get_ctx();
    int32_t tx_queue_len = rpc_get_queue_length(&ctx->tx_queue);

    while (tx_queue_len > 0) {
        uint8_t send_tmp_buffer[RPC_MAX_DATA_PACKET_SIZE];
        rpc_cmd_data_t *pDataPacket = NULL;
        uint16_t entry_len = rpc_queue_get_next_entry_length(&ctx->tx_queue);

        if (entry_len > 0) {
            pDataPacket = (rpc_cmd_data_t *)send_tmp_buffer;
            rpc_queue_pop(&ctx->tx_queue, send_tmp_buffer, entry_len, &ctx->tx_queue_num);
            tx_queue_len = tx_queue_len - APP_RPC_QUEUE_DATA_LEN_BYTES - entry_len;
        } else {
            continue;
        }

        if ((cmd_code != pDataPacket->cmdcode) ||
            (entry_len - sizeof(pDataPacket->cmdcode) > threshold) || (*length >= threshold)) {
            // push back
            ret = rpc_queue_push(&ctx->tx_queue, (const uint8_t *)pDataPacket, entry_len, &ctx->tx_queue_num);
            if (ret) {
                TRACE(3, "fetch_tx_queue:push back failed");
            }
        } else if (cmd_code == pDataPacket->cmdcode) {
            memcpy(buffer, pDataPacket->content, entry_len - sizeof(pDataPacket->cmdcode));
            buffer += (entry_len - sizeof(pDataPacket->cmdcode));
            *length += (entry_len - sizeof(pDataPacket->cmdcode));
        }
    }
}

uint32_t rpc_m55_dsp_get_tx_queue_cnt(void)
{
    rpc_core_ctx_t *ctx = m55_dsp_get_ctx();
    uint32_t cnt = ctx->tx_queue_num;

    return cnt;
}

void m55_bth_dsp_fetch_txcmd(uint16_t cmd_code, uint8_t *buffer, uint16_t *length, uint16_t threshold)
{
    int32_t nRet;
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    uint16_t rpc_queue_len = rpc_get_queue_length(&ctx->tx_queue);
    while(rpc_queue_len > 0) {
        uint8_t send_tmp_buffer[RPC_MAX_DATA_PACKET_SIZE+2];
        rpc_cmd_data_t *dataPacket = NULL;
        uint16_t tx_length = rpc_queue_get_next_entry_length(&ctx->tx_queue);
        if(tx_length > 0)
        {
            dataPacket = (rpc_cmd_data_t*)send_tmp_buffer;
            rpc_queue_pop(&ctx->tx_queue,send_tmp_buffer,tx_length,&ctx->tx_queue_num);
            rpc_queue_len = rpc_queue_len-tx_length-2;

        }
        else
        {
            continue;
        }
        if ((cmd_code != dataPacket->cmdcode) || (tx_length - sizeof(dataPacket->cmdcode) > threshold) ||
            (*length >= threshold)) {
            // push back
            nRet = rpc_queue_push(&ctx->tx_queue, (const uint8_t*)dataPacket, tx_length, &ctx->tx_queue_num);
            if (nRet) {
                TRACE(3, "fetch_tx_queue:push back failed");
            }
        } else if (cmd_code == dataPacket->cmdcode) {
            memcpy(buffer, dataPacket->content, tx_length - sizeof(dataPacket->cmdcode));
            buffer += (tx_length - sizeof(dataPacket->cmdcode));
            *length += (tx_length - sizeof(dataPacket->cmdcode));
        }

    }
}

void rpc_m55_dsp_ctx_init(void)
{
    m55_dsp_core_open();
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    if(!ctx->core_ctx_inited) {
#ifndef RTOS
        ctx->tx_queue_sema = 0;
        ctx->rx_queue_sema = 0;
        ctx->cmd_tx_done_sema = 0;
        ctx->cmd_wait_rsp_sema = 0;
#else
        ctx->tx_queue_sema = osSemaphoreCreate(osSemaphore(m55_dsp_tx_queue_sema), 0);
        ctx->rx_queue_sema = osSemaphoreCreate(osSemaphore(m55_dsp_rx_queue_sema), 0);
        ctx->cmd_tx_done_sema = osSemaphoreCreate(osSemaphore(m55_dsp_cmd_tx_done_sema), 0);
        ctx->cmd_wait_rsp_sema = osSemaphoreCreate(osSemaphore(m55_dsp_cmd_wait_rsp_sema), 0);
#endif
        ctx->cmd_seq = 0;
        ctx->core_ctx_inited = true;

        ctx->tx_queue_buff = (uint8_t *)m55_dsp_tx_buff;
        ctx->tx_queue_len = sizeof(m55_dsp_tx_buff);
        memset(&ctx->tx_queue, 0, sizeof(ctx->tx_queue));
        rpc_queue_init(&ctx->tx_queue, ctx->tx_queue_buff, ctx->tx_queue_len);

        ctx->rx_queue_buff = (uint8_t *)m55_dsp_rx_buff;
        ctx->rx_queue_len = sizeof(m55_dsp_rx_buff);
        memset(&ctx->rx_queue, 0, sizeof(ctx->rx_queue));
        rpc_queue_init(&ctx->rx_queue, ctx->rx_queue_buff, ctx->rx_queue_len);
    }
    TRACE(0, "send Ready");
    m55_dsp_send("Ready", sizeof("Ready"));
    cmd_tx_done_sema_wait();
    rpc_m55_dsp_cmd_table_check();
}

#ifndef RTOS
void rpc_m55_dsp_event_run(void)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    if(ctx->core_ctx_inited) {
        m55_dsp_tx_event_run();
        m55_dsp_rx_event_run();
    }
}

bool rpc_m55_dsp_event_arrived(void)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    if ((ctx->rx_queue_sema > 0) || (ctx->tx_queue_sema > 0)) {
        return true;
    } else {
        return false;
    }
}
#endif

#ifdef RTOS
void m55_dsp_rx_thread_run(void const *pvParameters)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    ( void ) pvParameters;
    for(;;){
        rx_queue_sema_wait();
        if (rpc_get_queue_length(&ctx->rx_queue) > 0) {
            uint8_t rcv_tmp_buffer[512];

            uint16_t rcv_length =
                rpc_queue_get_next_entry_length(
                    &ctx->rx_queue);

            ASSERT(rcv_length <= sizeof(rcv_tmp_buffer),
                "received data size %d is bigger than tmp rx buf size!", rcv_length);
            if (rcv_length > 0) {
                rpc_queue_pop(&ctx->rx_queue, rcv_tmp_buffer, rcv_length, &ctx->rx_queue_num);
                m55_dsp_rx_process_handler(rcv_tmp_buffer, rcv_length);
            }
        }
        // TRACE_IMM(0, "%s, %d\n", __func__, __LINE__);
    }
}

void m55_dsp_tx_thread_run(void const *pvParameters)
{
    rpc_core_ctx_t* ctx = m55_dsp_get_ctx();
    ( void ) pvParameters;
    for(;;){
        tx_queue_sema_wait();
        if (rpc_get_queue_length(&ctx->tx_queue) > 0) {
            uint8_t send_tmp_buffer[512];
            uint16_t send_length =
                rpc_queue_get_next_entry_length(
                    &ctx->tx_queue);

            ASSERT(send_length <= sizeof(send_tmp_buffer),
                "send data size %d is bigger than tmp tx buf size!", send_length);

            if (send_length > 0) {
                rpc_queue_pop(&ctx->tx_queue, send_tmp_buffer, send_length, &ctx->tx_queue_num);
                m55_dsp_tx_process_handler(send_tmp_buffer, send_length);
            }
        }
        // TRACE_IMM(0, "%s, %d\n", __func__, __LINE__);
    }
}
#endif

static void demo_no_rsp_cmd_rx_received_handler(uint8_t *param, uint16_t len)
{
    TRACE(0, "%s, rx done", __func__);
}

RPC_M55_DSP_TASK_CMD_TO_ADD(M55_DSP_TASK_CMD_DEMO_REQ_NO_RSP,
                            "M55_DSP_TASK_CMD_DEMO_REQ_NO_RSP",
                            NULL,
                            demo_no_rsp_cmd_rx_received_handler,
                            0,
                            NULL,
                            NULL,
                            NULL);

static void m55_dsp_core_receive_disable_dsp_handler(uint8_t* ptr, uint16_t len)
{
    // TRACE_IMM(0, "%s done", __func__);
    // osDelay(10);
    // Avoid other task to run when the M55 need to disable DSP
    POSSIBLY_UNUSED uint32_t lock = int_lock();
    while(1) {
        XT_WAITI(XCHAL_EXCM_LEVEL);
    }
}

RPC_M55_DSP_TASK_CMD_TO_ADD(M55_DSP_TASK_CMD_DISABLE_DSP,
                            "m55_dsp task disable dsp",
                            NULL,
                            m55_dsp_core_receive_disable_dsp_handler,
                            0,
                            NULL,
                            NULL,
                            NULL);

static void m55_dsp_core_transmit_set_freq_req_handler(uint8_t* ptr, uint16_t len)
{
    rpc_m55_dsp_send_data_no_rsp(M55_DSP_TASK_CMD_AXI_SYSFREQ_REQ, ptr, len);
}

RPC_M55_DSP_TASK_CMD_TO_ADD(M55_DSP_TASK_CMD_AXI_SYSFREQ_REQ,
                            "bth_dsp task dsp requst freq",
                            m55_dsp_core_transmit_set_freq_req_handler,
                            NULL,
                            0,
                            NULL,
                            NULL,
                            NULL);

