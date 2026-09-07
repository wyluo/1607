/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include "dsp_hifi4_ipc.h"
#if defined(DSP_HIFI4_TRC_TO_MCU) && defined(DSP_HIFI4_RMT_TRC_IN_MSG_CHAN)
#include "dsp_trc_to_mcu.h"
#endif
#include "hal_trace.h"

#define IPC_CHAN_ID                         HAL_RMT_IPC_CHAN_0

static HAL_RMT_IPC_EP_T rmt_ipc_ep;

int dsp_hifi4_ipc_open(HAL_RMT_IPC_RX_IRQ_HANDLER rxhandler, HAL_RMT_IPC_TX_IRQ_HANDLER txhandler)
{
    int ret = 0;
    HAL_RMT_IPC_RX_IRQ_HANDLER rel_rx_hdlr = NULL;
    HAL_RMT_IPC_TX_IRQ_HANDLER rel_tx_hdlr = NULL;

    rel_rx_hdlr = rxhandler;
    rel_tx_hdlr = txhandler;

    ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_MCU, IPC_CHAN_ID,
                            rel_rx_hdlr, rel_tx_hdlr, false, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

#if defined(DSP_HIFI4_TRC_TO_MCU) && defined(DSP_HIFI4_RMT_TRC_IN_MSG_CHAN)
    dsp_trace_session_register();
#endif

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);

    return 0;
}

int dsp_hifi4_ipc_close(void)
{
    hal_rmt_ipc_stop_recv(rmt_ipc_ep);
    hal_rmt_ipc_close(rmt_ipc_ep);
    return 0;
}

int dsp_hifi4_ipc_opened(void)
{
    return hal_rmt_ipc_opened(rmt_ipc_ep);
}

int dsp_hifi4_send_seq(const void *data, unsigned int len, unsigned int *seq)
{
    return hal_rmt_ipc_send_seq(rmt_ipc_ep, data, len, seq);
}

int dsp_hifi4_send(const void *data, unsigned int len)
{
    return hal_rmt_ipc_send(rmt_ipc_ep, data, len);
}

int dsp_hifi4_tx_active(unsigned int seq)
{
    return hal_rmt_ipc_tx_active(rmt_ipc_ep, seq);
}

int dsp_hifi4_tx_irq_run(void)
{
    return hal_rmt_ipc_tx_irq_run(rmt_ipc_ep);
}
