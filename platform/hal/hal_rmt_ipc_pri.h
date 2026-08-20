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
#ifndef __HAL_RMT_IPC_PRI_H__
#define __HAL_RMT_IPC_PRI_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_addr_map.h"
#include "plat_types.h"
#include "cmsis.h"
#ifdef RMT_IPC_UNIFIED_IRQ
#include "hal_cmu.h"
#endif
#include "hal_rmt_ipc.h"
#include "hal_sleep.h"
#ifdef __ICCARM__
#include "link_sym_iar.h"
#endif

#if defined(OPENAMP_ENABLE) && !defined(__ICCARM__)
extern uint32_t __resource_table_start__[];
extern uint32_t __resource_table_end__[];
#endif

#define RMT_IPC_DEFAULT_CHAN_MSG_CNT            5

struct HAL_RMT_IPC_MSG_T;
struct HAL_RMT_IPC_CH_CTRL_T;

typedef void (*HAL_RMT_IPC_IRQ_INIT)(uint32_t chan);
typedef void (*HAL_RMT_IPC_PEER_TX_IRQ_SET)(uint32_t chan);
typedef void (*HAL_RMT_IPC_LOCAL_TX_IRQ_CLEAR)(uint32_t chan);
typedef void (*HAL_RMT_IPC_RX_DONE)(uint32_t chan);
typedef int (*HAL_RMT_IPC_IRQ_ACTIVE)(uint32_t chan, uint32_t type);
#ifdef RMT_IPC_UNIFIED_IRQ
typedef void (*HAL_RMT_IPC_IRQ_ENTRY_REGISTER)(uint32_t bit, HAL_CMU_IPC_IRQ_ENTRY entry, void *param);
typedef void (*HAL_RMT_IPC_IRQ_ENABLE)(uint32_t chan, uint32_t type);
typedef void (*HAL_RMT_IPC_IRQ_DISABLE)(uint32_t chan, uint32_t type);
#else
typedef void (*HAL_RMT_IPC_IRQ_ENTRY)(void);
typedef void (*HAL_RMT_IPC_RX_IRQ_SUSPEND)(uint32_t chan);
typedef void (*HAL_RMT_IPC_RX_IRQ_RESUME)(uint32_t chan);
typedef int (*HAL_RMT_IPC_PM_NOTIF_HANDLER)(enum HAL_PM_STATE_T state);
#endif
typedef const void * (*HAL_RMT_IPC_DATA_RELAY_CONV)(const struct HAL_RMT_IPC_CH_CTRL_T *chan, const void *data, uint32_t len, int to_src);

enum HAL_RMT_IPC_IRQ_TYPE_T {
    HAL_RMT_IPC_IRQ_DATA_IND,
    HAL_RMT_IPC_IRQ_DATA_DONE,

    HAL_RMT_IPC_IRQ_TYPE_QTY
};

// This structure is seen by both sides (so no macro inside)
struct HAL_RMT_IPC_MSG_T {
    uint32_t session;                       // session id
    uint32_t len;                           // message data length in bytes
    uint32_t data_ptr;                      // pointer to the message data
};

// This structure is seen by both sides (so no macro inside)
struct HAL_RMT_IPC_CH_CFG_T {
    volatile uint16_t rpos;                 // next read position
    volatile uint16_t wpos;                 // next write position
    uint16_t reserved;
    uint16_t msg_num;                       // total number of message slot in the list
    uint32_t msg_list_ptr;                  // pointer to message slot list
    uint32_t chan_ctrl_ptr;                 // pointer to chan ctrl structure
    uint32_t openamp_rsc_start;
    uint32_t openamp_rsc_end;
};

// This structure is seen by sending side only
struct HAL_RMT_IPC_CH_CTRL_T {
    const struct HAL_RMT_IPC_CFG_T * ipc_cfg;
    struct HAL_RMT_IPC_CH_CFG_T * tx_chan_cfg;

    struct HAL_RMT_IPC_CH_CFG_T * rx_chan_cfg;
    struct HAL_RMT_IPC_MSG_T rx_pending_msg;

    struct HAL_RMT_IPC_MSG_T * tx_msg_list;
    const struct HAL_RMT_IPC_MSG_T * rx_msg_list;
    uint16_t tx_msg_num;
    uint16_t rx_msg_num;

    volatile uint32_t tx_seq;
    volatile uint16_t tx_done_pos;

    uint8_t wake_lock_idx;
    uint8_t chan;

#ifdef RMT_IPC_UNIFIED_IRQ
    bool rx_suspended;
    bool rx_started;
#endif

    bool chan_manual_rx_done;
    bool chan_in_rx_hdlr;
    volatile bool chan_rx_busy;
    bool chan_opened;

    HAL_RMT_IPC_RX_IRQ_HANDLER rx_irq_handler;
    HAL_RMT_IPC_TX_IRQ_HANDLER tx_irq_handler;
#ifdef RMT_IPC_SESSION_CALLBACK
    HAL_RMT_IPC_RX_IRQ_HANDLER *rx_session_cb_list;
    HAL_RMT_IPC_TX_IRQ_HANDLER *tx_session_cb_list;
    uint32_t session_cb_num;
#endif
#ifdef RMT_IPC_SEND_CALLBACK
    HAL_RMT_IPC_SEND_CALLBACK send_cb;
#endif
};

// This structure is seen by sending side only
struct HAL_RMT_IPC_CFG_T {
    const char * name;
    struct HAL_RMT_IPC_CH_CFG_T ** peer_chan_cfg_pp;
    struct HAL_RMT_IPC_CH_CFG_T ** local_chan_cfg_pp;

    bool wake_lock_en;
    uint8_t chan_num;
    uint16_t total_msg_num;

    struct HAL_RMT_IPC_CH_CTRL_T * chan_ctrl;
    struct HAL_RMT_IPC_CH_CFG_T * chan_cfg;
    struct HAL_RMT_IPC_MSG_T * send_msg_list;
    const uint16_t * chan_msg_num;

#ifdef RMT_IPC_UNIFIED_IRQ
    const uint8_t * rx_irq_bit;
    const uint8_t * tx_irq_bit;
#else
    const IRQn_Type * rx_irq_id;
    const IRQn_Type * tx_irq_id;
#endif

#ifdef OPENAMP_ENABLE
    uint32_t openamp_rsc_start;
    uint32_t openamp_rsc_end;
#endif

    HAL_RMT_IPC_IRQ_INIT irq_init;
    HAL_RMT_IPC_PEER_TX_IRQ_SET peer_tx_irq_set;
    HAL_RMT_IPC_LOCAL_TX_IRQ_CLEAR local_tx_irq_clear;
    HAL_RMT_IPC_RX_DONE rx_done;
    HAL_RMT_IPC_IRQ_ACTIVE irq_active;
#ifdef RMT_IPC_UNIFIED_IRQ
    HAL_RMT_IPC_IRQ_ENABLE irq_enable;
    HAL_RMT_IPC_IRQ_DISABLE irq_disable;
    HAL_RMT_IPC_IRQ_ENTRY_REGISTER irq_entry_register;
#else
    HAL_RMT_IPC_RX_IRQ_SUSPEND rx_irq_suspend;
    HAL_RMT_IPC_RX_IRQ_RESUME rx_irq_resume;
    HAL_RMT_IPC_IRQ_ENTRY rx_irq_entry;
    HAL_RMT_IPC_IRQ_ENTRY tx_irq_entry;
    HAL_RMT_IPC_PM_NOTIF_HANDLER pm_notif_handler;
#endif
#ifdef RMT_IPC_SEND_DATA_RELAY
    HAL_RMT_IPC_DATA_RELAY_CONV data_relay_conv;
#endif
};

const struct HAL_RMT_IPC_CFG_T *hal_rmt_ipc_get_cfg(enum HAL_RMT_IPC_CORE_T core);

void hal_rmt_ipc_rx_irq_handler_by_chan(struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl);

void hal_rmt_ipc_tx_irq_handler_by_chan(struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl);

#ifndef RMT_IPC_UNIFIED_IRQ
void hal_rmt_ipc_rx_irq_handler(const struct HAL_RMT_IPC_CFG_T *cfg);

void hal_rmt_ipc_tx_irq_handler(const struct HAL_RMT_IPC_CFG_T *cfg);

int hal_rmt_ipc_pm_notif_handler(const struct HAL_RMT_IPC_CFG_T *cfg, enum HAL_PM_STATE_T state);
#endif

#ifdef __cplusplus
}
#endif

#endif
