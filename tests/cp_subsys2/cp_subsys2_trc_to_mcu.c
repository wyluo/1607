/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifdef CP_SUBSYS2_TRC_TO_MCU

#include <stdbool.h>

#include "plat_types.h"
#include "hal_rmt_ipc.h"
#include "hal_trace.h"
#include "rmt_trace_client.h"
#ifdef USE_TRACE_ID
#include "hal_trace_id.h"
#endif
#include "hwtimer_list.h"

#ifdef CP_SUBSYS2_RMT_TRC_IN_MSG_CHAN
#define RMT_TRC_CHAN_ID                     HAL_RMT_IPC_CHAN_0
#else
#define RMT_TRC_CHAN_ID                     HAL_RMT_IPC_CHAN_1
#endif

#ifndef CP_SUBSYS2_RMT_TRC_TAG
#define CP_SUBSYS2_RMT_TRC_TAG               "CP2_S"
#endif

static HAL_RMT_IPC_EP_T rmt_ipc_ep;

#ifdef CP_SUBSYS2_RMT_TRC_IN_MSG_CHAN
static bool session_inited = false;
static HAL_RMT_IPC_RX_IRQ_HANDLER rx_session_cb_list[1];
static HAL_RMT_IPC_TX_IRQ_HANDLER tx_session_cb_list[1];
#endif

static int cp_subsys2_trc_send(const void *data, unsigned int len, unsigned int *seq)
{
#ifdef CP_SUBSYS2_RMT_TRC_IN_MSG_CHAN
    if (session_inited == true) {
        return hal_rmt_ipc_send_seq_session(rmt_ipc_ep, data, len, seq, RMT_TRC_IPC_SESSION_ID);
    } else {
        return 1;
    }
#else
    return hal_rmt_ipc_send_seq(rmt_ipc_ep, data, len, seq);
#endif
}

static void cp_subsys2_trc_tx_irq_run(void)
{
    hal_rmt_ipc_tx_irq_run(rmt_ipc_ep);
}

#ifdef USE_TRACE_ID
static const char cp_subsys2_trc_tag[] = {TAG_VAL_CPU_MCU0,'0',};
#else
static const char cp_subsys2_trc_tag[] = CP_SUBSYS2_RMT_TRC_TAG"/";
#endif

static const struct RMT_TRC_CLIENT_CFG_T cp_subsys2_cfg = {
    .tag = cp_subsys2_trc_tag,
    .send_cb = cp_subsys2_trc_send,
    .tx_irq_run_cb = cp_subsys2_trc_tx_irq_run,
};

void cp_subsys2_trace_to_mcu(void)
{
    int ret;

#ifdef CP_SUBSYS2_RMT_TRC_IN_MSG_CHAN
    ret = hal_rmt_ipc_get_ep(HAL_RMT_IPC_CORE_CORE0, RMT_TRC_CHAN_ID, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_get_ep failed: %d", ret);
#else
    ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_CORE0, RMT_TRC_CHAN_ID, rmt_trace_client_rx_handler,
                           rmt_trace_client_tx_handler, false, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);
#endif

    ret = rmt_trace_client_open(&cp_subsys2_cfg);
    ASSERT(ret == 0, "rmt_trace_client_open failed: %d", ret);
}

#ifdef CP_SUBSYS2_RMT_TRC_IN_MSG_CHAN
void cp_subsys2_trace_session_register(void)
{
    int ret;

    if (session_inited == false) {
        ret = hal_rmt_ipc_session_init(rmt_ipc_ep, rx_session_cb_list, tx_session_cb_list,
                                       ARRAY_SIZE(rx_session_cb_list));
        ASSERT(ret == 0, "hal_rmt_ipc_session_init failed: %d", ret);

        ret = hal_rmt_ipc_session_register(rmt_ipc_ep, RMT_TRC_IPC_SESSION_ID,
                                           rmt_trace_client_rx_handler,
                                           rmt_trace_client_tx_handler);
        ASSERT(ret == 0, "hal_rmt_ipc_session_register failed: %d", ret);

        session_inited = true;
    }
}
#endif

#endif

