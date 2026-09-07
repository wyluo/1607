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
#ifdef DSP_HIFI4_TRC_TO_MCU

#include "plat_types.h"
#include "hal_rmt_ipc.h"
#include "hal_trace.h"
#include "rmt_trace_client.h"

#ifdef BTH_AS_MAIN_MCU
#if (defined(CHIP_BEST1600) || defined(CHIP_BEST1603)) && !defined(DSP_HIFI4_RMT_TRC_IN_MSG_CHAN)
#error "DSP_HIFI4_RMT_TRC_IN_MSG_CHAN should be used with DSP_HIFI4_TRC_TO_MCU"
#endif
#endif

#ifdef DSP_HIFI4_RMT_TRC_IN_MSG_CHAN
#define RMT_TRC_CHAN_ID         HAL_RMT_IPC_CHAN_0
#else
#define RMT_TRC_CHAN_ID         HAL_RMT_IPC_CHAN_1
#endif

static const char dsp_trc_tag[] = " DSP/";
static HAL_RMT_IPC_EP_T rmt_ipc_ep;

#ifdef DSP_HIFI4_RMT_TRC_IN_MSG_CHAN
static HAL_RMT_IPC_RX_IRQ_HANDLER rx_session_cb_list[1];
static HAL_RMT_IPC_TX_IRQ_HANDLER tx_session_cb_list[1];
#endif

static int dsp_trc_send(const void *data, unsigned int len, unsigned int *seq)
{
#ifdef DSP_HIFI4_RMT_TRC_IN_MSG_CHAN
    return hal_rmt_ipc_send_seq_session(rmt_ipc_ep, data, len, seq, RMT_TRC_IPC_SESSION_ID);
#else
    return hal_rmt_ipc_send_seq(rmt_ipc_ep, data, len, seq);
#endif
}

static void dsp_trc_tx_irq_run(void)
{
    hal_rmt_ipc_tx_irq_run(rmt_ipc_ep);
}

static const struct RMT_TRC_CLIENT_CFG_T dsp_cfg = {
    .tag = dsp_trc_tag,
    .send_cb = dsp_trc_send,
    .tx_irq_run_cb = dsp_trc_tx_irq_run,
};

void dsp_trace_to_sys(void)
{
    int ret;
    enum HAL_RMT_IPC_CORE_T core;

    core = HAL_RMT_IPC_CORE_MCU;

#ifdef DSP_HIFI4_RMT_TRC_IN_MSG_CHAN
    ret = hal_rmt_ipc_get_ep(core, RMT_TRC_CHAN_ID, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_get_ep failed: %d", ret);
#else
    ret = hal_rmt_ipc_open(core, RMT_TRC_CHAN_ID, rmt_trace_client_rx_handler,
                            rmt_trace_client_tx_handler, false, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);
#endif

    ret = rmt_trace_client_open(&dsp_cfg);
    ASSERT(ret == 0, "rmt_trace_client_open failed: %d", ret);
}

#ifdef DSP_HIFI4_RMT_TRC_IN_MSG_CHAN
void dsp_trace_session_register(void)
{
    int ret;

    ret = hal_rmt_ipc_session_init(rmt_ipc_ep, rx_session_cb_list, tx_session_cb_list, ARRAY_SIZE(rx_session_cb_list));
    ASSERT(ret == 0, "hal_rmt_ipc_session_init failed: %d", ret);

    ret = hal_rmt_ipc_session_register(rmt_ipc_ep, RMT_TRC_IPC_SESSION_ID, rmt_trace_client_rx_handler, rmt_trace_client_tx_handler);
    ASSERT(ret == 0, "hal_rmt_ipc_session_register failed: %d", ret);
}
#endif

#endif

