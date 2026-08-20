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
#include "hal_location.h"
#include "hal_rmt_ipc_pri.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "string.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif

#ifndef RMT_IPC_DEBUG
#define RMT_IPC_DEBUG                       0
#endif

#define RMT_IPC_MAX_CHAN_CNT                8

#define RMT_IPC_RX_DEBUG                    ((RMT_IPC_DEBUG) >> ((RMT_IPC_MAX_CHAN_CNT) * 0))
#define RMT_IPC_TX_DEBUG                    ((RMT_IPC_DEBUG) >> ((RMT_IPC_MAX_CHAN_CNT) * 1))
#define RMT_IPC_TX_DONE_DEBUG               ((RMT_IPC_DEBUG) >> ((RMT_IPC_MAX_CHAN_CNT) * 2))

#define RESERVED_DATA_PTR_START             0xFFFF0000

SRAM_BSS_LOC
static uint32_t chan_wake_alloc_map;
SRAM_BSS_LOC
static uint32_t chan_tx_busy_map;

static void _rmt_ipc_tx_busy(uint32_t wake_lock_idx, bool busy)
{
    uint32_t mask;

    mask = (1 << wake_lock_idx);

    if (busy) {
        if (chan_tx_busy_map == 0) {
            hal_bus_wake_lock(HAL_BUS_WAKE_LOCK_USER_RMT_IPC);
        }
        chan_tx_busy_map |= mask;
    } else {
        chan_tx_busy_map &= ~mask;
        if (chan_tx_busy_map == 0) {
            hal_bus_wake_unlock(HAL_BUS_WAKE_LOCK_USER_RMT_IPC);
        }
    }
}

static uint32_t _rmt_ipc_rx_irq_cb(struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl, const void *data, uint32_t len, uint32_t session)
{
    HAL_RMT_IPC_RX_IRQ_HANDLER rx_handler = NULL;
    uint32_t processed;

#ifdef RMT_IPC_SESSION_CALLBACK
    if (session) {
        if (session > chan_ctrl->session_cb_num) {
            TR_WARN(0, "%s-RX:%u: Bad session=%u (should <=%u)",
                chan_ctrl->ipc_cfg->name, chan_ctrl->chan, session, chan_ctrl->session_cb_num);
            return len;
        }

        if (chan_ctrl->rx_session_cb_list) {
            rx_handler = chan_ctrl->rx_session_cb_list[session - 1];
        }
        if (rx_handler == NULL) {
            TR_WARN(0, "%s-RX:%u: RX hdlr missing for session=%u",
                chan_ctrl->ipc_cfg->name, chan_ctrl->chan, session);
            return len;
        }
    } else
#endif
    {
        rx_handler = chan_ctrl->rx_irq_handler;
    }

    chan_ctrl->chan_rx_busy = true;
    chan_ctrl->chan_in_rx_hdlr = true;
    processed = rx_handler(data, len);
    chan_ctrl->chan_in_rx_hdlr = false;

    return processed;
}

void hal_rmt_ipc_rx_irq_handler_by_chan(struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl)
{
    const struct HAL_RMT_IPC_CFG_T *cfg;
    struct HAL_RMT_IPC_CH_CFG_T *chan_cfg;
    const struct HAL_RMT_IPC_MSG_T *msg_ptr;
    uint32_t chan;
    uint32_t rpos;
    uint32_t wpos;
    uint32_t session = 0;
    uint32_t len;
    const void *data;
    uint32_t processed;

    cfg = chan_ctrl->ipc_cfg;
    chan = chan_ctrl->chan;

#ifdef RMT_IPC_UNIFIED_IRQ
    chan_ctrl->rx_suspended = true;
    cfg->irq_disable(chan, HAL_RMT_IPC_IRQ_DATA_IND);
#else
    if (!cfg->irq_active(chan, HAL_RMT_IPC_IRQ_DATA_IND)) {
        return;
    }

    cfg->rx_irq_suspend(chan);
#endif

    if (!chan_ctrl->chan_opened) {
        return;
    }

    if (chan_ctrl->rx_irq_handler == NULL) {
        TR_WARN(0, "%s-RX:%u: Handler missing", cfg->name, chan);
        return;
    }

    if (chan_ctrl->rx_pending_msg.data_ptr) {
        // Previous unfinished message
        msg_ptr = &chan_ctrl->rx_pending_msg;
        chan_cfg = chan_ctrl->rx_chan_cfg;
        rpos = chan_cfg->rpos;
        // Just for debug
        wpos = chan_cfg->wpos;
    } else {
        // New message
        chan_cfg = chan_ctrl->rx_chan_cfg;
        if (!chan_cfg && chan_ctrl->tx_chan_cfg) {
            // First rx irq
            chan_cfg = *cfg->peer_chan_cfg_pp;
            TR_INFO(0, "%s-RX:%u: Got peer=%p (%p)", cfg->name, chan, cfg->peer_chan_cfg_pp, chan_cfg);

            chan_cfg = &chan_cfg[chan];
            chan_ctrl->rx_chan_cfg = chan_cfg;
            chan_ctrl->rx_msg_list = (const struct HAL_RMT_IPC_MSG_T *)chan_cfg->msg_list_ptr;
            chan_ctrl->rx_msg_num = chan_cfg->msg_num;
            TR_INFO(0, "%s-RX:%u: Got rxChanCfg=%p rxMsgList=%p rxMsgNum=%u",
                cfg->name, chan, chan_cfg, chan_ctrl->rx_msg_list, chan_ctrl->rx_msg_num);
        }

        if (!chan_ctrl->rx_msg_list) {
            // No message slots -- just for irq
            _rmt_ipc_rx_irq_cb(chan_ctrl, NULL, 0, 0);
            goto _rx_done;
        }

        rpos = chan_cfg->rpos;
        wpos = chan_cfg->wpos;
        if (rpos == wpos) {
            msg_ptr = NULL;
        } else {
            msg_ptr = &chan_ctrl->rx_msg_list[rpos];
        }
    }

    while (msg_ptr) {
#ifdef RMT_IPC_SESSION_CALLBACK
        session = msg_ptr->session;
#endif
        len = msg_ptr->len;
        data = (const void *)msg_ptr->data_ptr;

        if ((RMT_IPC_RX_DEBUG) & (1 << chan)) {
            uint32_t msg_data[2];
            if (data && (uint32_t)data < RESERVED_DATA_PTR_START) {
                msg_data[0] = *(uint32_t *)data;
                msg_data[1] = *((uint32_t *)data + 1);
            } else {
                msg_data[0] = 0;
                msg_data[1] = 0;
            }
            TR_INFO(0, "%s-RX:%u:%u: rpos=%u wpos=%u len=%u data=%p content=0x%08X 0x%08X",
                cfg->name, chan, session, rpos, wpos, len, data, msg_data[0], msg_data[1]);
        }

        processed = _rmt_ipc_rx_irq_cb(chan_ctrl, data, len, session);
        // Check if flow control needed
        if (chan_ctrl->chan_rx_busy && data && processed < len) {
            chan_ctrl->rx_pending_msg.len = len - processed;
            chan_ctrl->rx_pending_msg.data_ptr = (uint32_t)data + processed;
#ifdef RMT_IPC_SESSION_CALLBACK
            chan_ctrl->rx_pending_msg.session = msg_ptr->session;
#endif
            break;
        }
        rpos++;
        if (rpos >= chan_ctrl->rx_msg_num) {
            rpos = 0;
        }
        chan_cfg->rpos = rpos;
        wpos = chan_cfg->wpos;
        __DSB();
        if (rpos == wpos) {
            msg_ptr = NULL;
            break;
        } else {
            msg_ptr = &chan_ctrl->rx_msg_list[rpos];
            // TODO: Toggle rx done irq each time after continuously processing N msg,
            // so that msg slots can be freed in time
        }
    }

    if (msg_ptr == NULL) {
        chan_ctrl->rx_pending_msg.data_ptr = 0;
_rx_done:
        // Auto rx done, or already rx done in rx handler
        if (!chan_ctrl->chan_manual_rx_done) {
            chan_ctrl->chan_rx_busy = false;
        }
        if (!chan_ctrl->chan_rx_busy) {
            cfg->rx_done(chan);
#ifdef RMT_IPC_UNIFIED_IRQ
            chan_ctrl->rx_suspended = false;
            if (chan_ctrl->rx_started) {
                cfg->irq_enable(chan, HAL_RMT_IPC_IRQ_DATA_IND);
            }
#endif
        }
    }
}

void hal_rmt_ipc_tx_irq_handler_by_chan(struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl)
{
    const struct HAL_RMT_IPC_CFG_T *cfg;
    const struct HAL_RMT_IPC_CH_CFG_T *chan_cfg;
    const struct HAL_RMT_IPC_MSG_T *msg_ptr;
    uint32_t chan;
    uint32_t tx_done_pos;
    uint32_t rpos;
    uint32_t wpos;
    const void *data;
    uint32_t len;
    uint32_t session = 0;
    HAL_RMT_IPC_TX_IRQ_HANDLER tx_handler = NULL;

    cfg = chan_ctrl->ipc_cfg;
    chan = chan_ctrl->chan;

#ifndef RMT_IPC_UNIFIED_IRQ
    if (!cfg->irq_active(chan, HAL_RMT_IPC_IRQ_DATA_DONE)) {
        return;
    }
#endif

    cfg->local_tx_irq_clear(chan);

    if (!chan_ctrl->chan_opened) {
        return;
    }

    if (!chan_ctrl->tx_msg_list) {
        // No message slots -- just for irq
        if (chan_ctrl->tx_irq_handler) {
            chan_ctrl->tx_irq_handler(NULL, 0);
        }
        if (cfg->wake_lock_en) {
            // Allow sleep
            _rmt_ipc_tx_busy(chan_ctrl->wake_lock_idx, false);
        }
        return;
    }

    tx_done_pos = chan_ctrl->tx_done_pos;
    chan_cfg = chan_ctrl->tx_chan_cfg;
    rpos = chan_cfg->rpos;
    if (tx_done_pos == rpos) {
        msg_ptr = NULL;
    } else {
        msg_ptr = &chan_ctrl->tx_msg_list[tx_done_pos];
    }

    while (msg_ptr) {
        // Save msg info
        data = (const void *)ADDR_DEV_TO_CPU(msg_ptr->data_ptr);
        len = msg_ptr->len;
#ifdef RMT_IPC_SESSION_CALLBACK
        session = msg_ptr->session;
#endif

        if ((RMT_IPC_TX_DONE_DEBUG) & (1 << chan)) {
            uint32_t msg_data[2];
            if (data && (uint32_t)data < RESERVED_DATA_PTR_START) {
                msg_data[0] = *(uint32_t *)data;
                msg_data[1] = *((uint32_t *)data + 1);
            } else {
                msg_data[0] = 0;
                msg_data[1] = 0;
            }
            TR_INFO(0, "%s-DONE:%u:%u: done=%u rpos=%u len=%u data=%p content=0x%08X 0x%08X",
                cfg->name, chan, session, tx_done_pos, rpos, len, data, msg_data[0], msg_data[1]);
        }

        // Free this tx slot
        tx_done_pos++;
        if (tx_done_pos >= chan_ctrl->tx_msg_num) {
            tx_done_pos = 0;
        }
        chan_ctrl->tx_done_pos = tx_done_pos;

#ifdef RMT_IPC_SESSION_CALLBACK
        if (session) {
            if (session > chan_ctrl->session_cb_num) {
                TR_WARN(0, "%s-DONE:%u: Bad session=%u (should <=%u)",
                    cfg->name, chan, session, chan_ctrl->session_cb_num);
            }

            if (chan_ctrl->tx_session_cb_list) {
                tx_handler = chan_ctrl->tx_session_cb_list[session - 1];
            }
        } else
    #endif
        {
            tx_handler = chan_ctrl->tx_irq_handler;
        }

        // Invoke tx irq callback
        if (tx_handler) {
#ifdef RMT_IPC_SEND_DATA_RELAY
            if (cfg->data_relay_conv && data && len) {
                const void *dst = data;
                data = cfg->data_relay_conv(chan_ctrl, dst, len, true);
                if (data == NULL) {
                    TR_WARN(0, "%s-TxIrq:%u: Failed to get relay src: %p", cfg->name, chan, dst);
                }
            }
#endif
            tx_handler(data, len);
        };
        // Get newest rpos
        rpos = chan_cfg->rpos;
        if (tx_done_pos == rpos) {
            msg_ptr = NULL;
            break;
        } else {
            msg_ptr = &chan_ctrl->tx_msg_list[tx_done_pos];
        }
    }

    rpos = chan_cfg->rpos;
    wpos = chan_cfg->wpos;
    if (rpos == wpos) {
        if (cfg->wake_lock_en) {
            // Allow sleep
            _rmt_ipc_tx_busy(chan_ctrl->wake_lock_idx, false);
        }
    } else {
        cfg->peer_tx_irq_set(chan);
    }
}

#if !defined(RMT_IPC_UNIFIED_IRQ) && defined(CORE_SLEEP_POWER_DOWN)
int hal_rmt_ipc_pm_notif_handler(const struct HAL_RMT_IPC_CFG_T *cfg, enum HAL_PM_STATE_T state)
{
    struct HAL_RMT_IPC_CH_CTRL_T *all_chan_ctrl;

    all_chan_ctrl = cfg->chan_ctrl;

    if (state == HAL_PM_STATE_POWER_DOWN_WAKEUP) {
        for (uint32_t i = 0; i < cfg->chan_num; i++) {
            if (all_chan_ctrl[i].chan_opened) {
                cfg->irq_init(i);
            }
        }
    }

    return 0;
}
#endif

static int _rmt_ipc_check_config(const struct HAL_RMT_IPC_CFG_T *cfg)
{
    if (!cfg->name) {
        return -1;
    }
    if (cfg->local_chan_cfg_pp) {
        if (!cfg->peer_chan_cfg_pp) {
            return -11;
        }
    } else {
        if (cfg->peer_chan_cfg_pp) {
            return -21;
        }
    }
    if (!cfg->chan_num) {
        return -31;
    }
    if (!cfg->chan_ctrl) {
        return -32;
    }
    if (cfg->local_chan_cfg_pp) {
        if (!cfg->chan_cfg) {
            return -41;
        }
        if (cfg->total_msg_num || cfg->send_msg_list || cfg->chan_msg_num) {
            if (!cfg->total_msg_num) {
                return -51;
            }
            if (!cfg->send_msg_list) {
                return -52;
            }
            if (!cfg->chan_msg_num) {
                return -53;
            }
        }
    } else {
        if (cfg->chan_cfg) {
            return -81;
        }
        if (cfg->total_msg_num) {
            return -84;
        }
        if (cfg->send_msg_list) {
            return -85;
        }
        if (cfg->chan_msg_num) {
            return -86;
        }
    }
#ifdef RMT_IPC_UNIFIED_IRQ
    if (!cfg->rx_irq_bit) {
        return -91;
    }
    if (!cfg->tx_irq_bit) {
        return -92;
    }
#else
    if (!cfg->rx_irq_id) {
        return -91;
    }
    if (!cfg->tx_irq_id) {
        return -92;
    }
#endif
    if (!cfg->irq_init) {
        return -101;
    }
    if (!cfg->peer_tx_irq_set) {
        return -102;
    }
    if (!cfg->local_tx_irq_clear) {
        return -103;
    }
    if (!cfg->rx_done) {
        return -104;
    }
    if (!cfg->irq_active) {
        return -105;
    }
#ifdef RMT_IPC_UNIFIED_IRQ
    if (!cfg->irq_enable) {
        return -120;
    }
    if (!cfg->irq_disable) {
        return -121;
    }
    if (!cfg->irq_entry_register) {
        return -122;
    }
#else
    if (!cfg->rx_irq_suspend) {
        return -130;
    }
    if (!cfg->rx_irq_resume) {
        return -131;
    }
    if (!cfg->rx_irq_entry) {
        return -132;
    }
    if (!cfg->tx_irq_entry) {
        return -133;
    }
#endif
    return 0;
}

#ifdef RMT_IPC_UNIFIED_IRQ
static void _rmt_ipc_rx_irq_handler(uint32_t bit, void *param)
{
    const struct HAL_RMT_IPC_CFG_T *cfg;
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    enum HAL_RMT_IPC_CHAN_T chan;

    chan_ctrl = (struct HAL_RMT_IPC_CH_CTRL_T *)param;
    if (!chan_ctrl) {
        ASSERT(false, "%s:%u: Bad param: chan_ctrl=0", __func__, bit);
    }
    cfg = chan_ctrl->ipc_cfg;
    if (!chan_ctrl) {
        ASSERT(false, "%s:%u: Bad param: cfg=0", __func__, bit);
    }
    chan = chan_ctrl->chan;
    if (chan >= cfg->chan_num) {
        ASSERT(false, "%s:%u: Bad param: chan=%u (should < %u)", __func__, bit, chan, cfg->chan_num);
    }
    if (bit != cfg->rx_irq_bit[chan]) {
        ASSERT(false, "%s:%u: Bad param: bit=%u (should = %u)", __func__, bit, bit, cfg->rx_irq_bit[chan]);
    }

    hal_rmt_ipc_rx_irq_handler_by_chan(chan_ctrl);
}

static void _rmt_ipc_tx_irq_handler(uint32_t bit, void *param)
{
    const struct HAL_RMT_IPC_CFG_T *cfg;
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    enum HAL_RMT_IPC_CHAN_T chan;

    chan_ctrl = (struct HAL_RMT_IPC_CH_CTRL_T *)param;
    if (!chan_ctrl) {
        ASSERT(false, "%s:%u: Bad param: chan_ctrl=0", __func__, bit);
    }
    cfg = chan_ctrl->ipc_cfg;
    if (!chan_ctrl) {
        ASSERT(false, "%s:%u: Bad param: cfg=0", __func__, bit);
    }
    chan = chan_ctrl->chan;
    if (chan >= cfg->chan_num) {
        ASSERT(false, "%s:%u: Bad param: chan=%u (should < %u)", __func__, bit, chan, cfg->chan_num);
    }
    if (bit != cfg->tx_irq_bit[chan]) {
        ASSERT(false, "%s:%u: Bad param: bit should = %u", __func__, bit, cfg->tx_irq_bit[chan]);
    }

    hal_rmt_ipc_tx_irq_handler_by_chan(chan_ctrl);
}
#endif

int hal_rmt_ipc_open(enum HAL_RMT_IPC_CORE_T core, enum HAL_RMT_IPC_CHAN_T chan,
                     HAL_RMT_IPC_RX_IRQ_HANDLER rxhandler, HAL_RMT_IPC_TX_IRQ_HANDLER txhandler,
                     int manual_rx_done, HAL_RMT_IPC_EP_T *ep_out)
{
    struct HAL_RMT_IPC_CFG_T *cfg;
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    int ret;
    uint32_t lock;
    uint32_t wake_lock_idx = ~0UL;
    uint32_t msg_pos;
    uint32_t i;

    if (chan >= RMT_IPC_MAX_CHAN_CNT) {
        TR_INFO(0, "RMT_IPC-OPEN: Bad chan=%u", chan);
        return 1;
    }

    if (rxhandler == NULL) {
        TR_INFO(0, "RMT_IPC-OPEN: rxhandler null");
        return 2;
    }

    cfg = (struct HAL_RMT_IPC_CFG_T *)hal_rmt_ipc_get_cfg(core);
    if (cfg == NULL) {
        TR_INFO(0, "RMT_IPC-OPEN: Failed to get cfg: core=%u", core);
        return 3;
    }

    ret = _rmt_ipc_check_config(cfg);
    if (ret) {
        TR_INFO(0, "RMT_IPC-OPEN: Bad cfg: core=%u chan=%u ret=%d", core, chan, ret);
        return ret;
    }

    if (chan >= cfg->chan_num) {
        TR_INFO(0, "%s-OPEN:%u: Chan should < %u", cfg->name, chan, cfg->chan_num);
        return 4;
    }

    manual_rx_done = !!manual_rx_done;

    chan_ctrl = &cfg->chan_ctrl[chan];

    if (chan_ctrl->chan_opened) {
        TR_INFO(0, "%s-OPEN:%u: Already opened", cfg->name, chan);
        return 5;
    }

    memset(chan_ctrl, 0, sizeof(*chan_ctrl));

    if (cfg->chan_cfg) {
        memset(&cfg->chan_cfg[chan], 0, sizeof(cfg->chan_cfg[chan]));

        if (cfg->total_msg_num && cfg->chan_msg_num[chan]) {
            msg_pos = 0;
            for (i = 0; i < chan; i++) {
                msg_pos += cfg->chan_msg_num[i];
            }
            if (msg_pos > cfg->total_msg_num) {
                TR_INFO(0, "%s-OPEN:%u: Bad msg_pos=%u (should < %u)",
                    cfg->name, chan, msg_pos, cfg->total_msg_num);
                return 11;
            }
            if (msg_pos + cfg->chan_msg_num[chan] > cfg->total_msg_num) {
                TR_INFO(0, "%s-OPEN:%u: Bad chan msg num. msg_pos=%u num=%u total=%u",
                    cfg->name, chan, msg_pos, cfg->chan_msg_num[chan], cfg->total_msg_num);
                return 12;
            }

            chan_ctrl->tx_msg_list = cfg->send_msg_list + msg_pos;
            chan_ctrl->tx_msg_num = cfg->chan_msg_num[chan];

            memset(chan_ctrl->tx_msg_list, 0,
                sizeof(struct HAL_RMT_IPC_MSG_T) * chan_ctrl->tx_msg_num);

            cfg->chan_cfg[chan].msg_num = chan_ctrl->tx_msg_num;
            cfg->chan_cfg[chan].msg_list_ptr = ADDR_CPU_TO_DEV((uint32_t)(chan_ctrl->tx_msg_list));
        }
        cfg->chan_cfg[chan].chan_ctrl_ptr = ADDR_CPU_TO_DEV((uint32_t)chan_ctrl);
#ifdef OPENAMP_ENABLE
        cfg->chan_cfg[chan].openamp_rsc_start = ADDR_CPU_TO_DEV(cfg->openamp_rsc_start);
        cfg->chan_cfg[chan].openamp_rsc_end = ADDR_CPU_TO_DEV(cfg->openamp_rsc_end);
#endif

        chan_ctrl->tx_chan_cfg = &cfg->chan_cfg[chan];
    }

    chan_ctrl->ipc_cfg = cfg;

    if (cfg->wake_lock_en) {
        lock = int_lock();
        for (wake_lock_idx = 0; wake_lock_idx < sizeof(chan_wake_alloc_map) * 8; wake_lock_idx++) {
            if ((chan_wake_alloc_map & (1 << wake_lock_idx)) == 0) {
                chan_wake_alloc_map |= (1 << wake_lock_idx);
                break;
            }
        }
        int_unlock(lock);
        if (wake_lock_idx >= sizeof(chan_wake_alloc_map) * 8) {
            TR_INFO(0, "%s-OPEN:%u: Failed to alloc wake lock idx", cfg->name, chan);
            return 21;
        }
    }

    chan_ctrl->wake_lock_idx = wake_lock_idx;
    chan_ctrl->chan = chan;
    chan_ctrl->chan_manual_rx_done = manual_rx_done;

    chan_ctrl->rx_irq_handler = rxhandler;
    chan_ctrl->tx_irq_handler = txhandler;

    if (ep_out) {
        *ep_out = chan_ctrl;
    }

    if (cfg->local_chan_cfg_pp) {
        *cfg->local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T *)ADDR_CPU_TO_DEV(cfg->chan_cfg);
        __DSB();
    }

#ifndef RMT_IPC_UNIFIED_IRQ
    // Stop IRQs by default
    NVIC_DisableIRQ(cfg->rx_irq_id[chan]);
    NVIC_DisableIRQ(cfg->tx_irq_id[chan]);

    NVIC_SetVector(cfg->rx_irq_id[chan], cfg->rx_irq_entry);
    NVIC_SetPriority(cfg->rx_irq_id[chan], IRQ_PRIORITY_NORMAL);

    NVIC_SetVector(cfg->tx_irq_id[chan], cfg->tx_irq_entry);
    NVIC_SetPriority(cfg->tx_irq_id[chan], IRQ_PRIORITY_NORMAL);
#endif

    cfg->irq_init(chan);

#ifdef RMT_IPC_UNIFIED_IRQ
    cfg->irq_entry_register(cfg->rx_irq_bit[chan], _rmt_ipc_rx_irq_handler, chan_ctrl);
    cfg->irq_entry_register(cfg->tx_irq_bit[chan], _rmt_ipc_tx_irq_handler, chan_ctrl);
    // Enable TX IRQ
    cfg->irq_enable(chan, HAL_RMT_IPC_IRQ_DATA_DONE);
#else
    // Enable TX IRQ
    NVIC_ClearPendingIRQ(cfg->tx_irq_id[chan]);
    NVIC_EnableIRQ(cfg->tx_irq_id[chan]);
#endif

#if !defined(RMT_IPC_UNIFIED_IRQ) && defined(CORE_SLEEP_POWER_DOWN)
    lock = int_lock();

    if (cfg->pm_notif_handler) {
        const struct HAL_RMT_IPC_CH_CTRL_T *all_chan_ctrl;

        all_chan_ctrl = cfg->chan_ctrl;
        for (i = 0; i < cfg->chan_num; i++) {
            if (all_chan_ctrl[i].chan_opened) {
                break;
            }
        }
        if (i >= cfg->chan_num) {
            hal_pm_notif_register(HAL_PM_USER_HAL, cfg->pm_notif_handler);
        }
    }
#endif

    chan_ctrl->chan_opened = true;

#if !defined(RMT_IPC_UNIFIED_IRQ) && defined(CORE_SLEEP_POWER_DOWN)
    int_unlock(lock);
#endif

    TR_INFO(0, "%s-OPEN:%u: peer=%p (n/a) local=%p (%p)",
        cfg->name, chan, cfg->peer_chan_cfg_pp, cfg->local_chan_cfg_pp, cfg->local_chan_cfg_pp ? *cfg->local_chan_cfg_pp : NULL);
    TR_INFO(0, "%s-OPEN:%u: txChanCfg=%p txMsgList=%p txMsgNum=%u manualRxDone=%d",
        cfg->name, chan, chan_ctrl->tx_chan_cfg, chan_ctrl->tx_msg_list, chan_ctrl->tx_msg_num, chan_ctrl->chan_manual_rx_done);

    return 0;
}

static struct HAL_RMT_IPC_CH_CTRL_T *_rmt_ipc_ep_to_chan_ctrl(HAL_RMT_IPC_EP_T ep)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;

    chan_ctrl = (struct HAL_RMT_IPC_CH_CTRL_T *)ep;
    return chan_ctrl;
}

int hal_rmt_ipc_close(HAL_RMT_IPC_EP_T ep)
{
    uint32_t lock;
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    const struct HAL_RMT_IPC_CFG_T *cfg;
    uint32_t chan;

    if (ep == NULL) {
        return -100;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    cfg = chan_ctrl->ipc_cfg;
    chan = chan_ctrl->chan;

#ifndef RMT_IPC_UNIFIED_IRQ
    // Stop IRQs by default
    NVIC_DisableIRQ(cfg->rx_irq_id[chan]);
    NVIC_DisableIRQ(cfg->tx_irq_id[chan]);
#endif

    // Clear IRQs generated by local
    cfg->irq_init(chan);

#ifdef RMT_IPC_UNIFIED_IRQ
    // IRQs have been disabled by irq_init()
    cfg->irq_entry_register(cfg->rx_irq_bit[chan], NULL, NULL);
    cfg->irq_entry_register(cfg->tx_irq_bit[chan], NULL, NULL);
#endif

    lock = int_lock();

    if (cfg->wake_lock_en) {
        // Release tx busy state
        _rmt_ipc_tx_busy(chan_ctrl->wake_lock_idx, false);
        chan_wake_alloc_map &= ~(1 << chan_ctrl->wake_lock_idx);
    }

#if !defined(RMT_IPC_UNIFIED_IRQ) && defined(CORE_SLEEP_POWER_DOWN)
    if (cfg->pm_notif_handler) {
        uint32_t i;
        const struct HAL_RMT_IPC_CH_CTRL_T *all_chan_ctrl;

        chan_ctrl->chan_opened = false;

        all_chan_ctrl = cfg->chan_ctrl;
        for (i = 0; i < cfg->chan_num; i++) {
            if (all_chan_ctrl[i].chan_opened) {
                break;
            }
        }
        if (i >= cfg->chan_num) {
            hal_pm_notif_deregister(HAL_PM_USER_HAL, cfg->pm_notif_handler);
        }
    }
#endif

    int_unlock(lock);

    if (chan_ctrl->tx_msg_list) {
        memset(chan_ctrl->tx_msg_list, 0,
            sizeof(struct HAL_RMT_IPC_MSG_T) * chan_ctrl->tx_msg_num);
    }
    if (chan_ctrl->tx_chan_cfg) {
        memset(chan_ctrl->tx_chan_cfg, 0, sizeof(*chan_ctrl->tx_chan_cfg));
    }
    memset(chan_ctrl, 0, sizeof(*chan_ctrl));

    return 0;
}

int hal_rmt_ipc_start_recv(HAL_RMT_IPC_EP_T ep)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    const struct HAL_RMT_IPC_CFG_T *cfg;
    uint32_t lock;
    uint32_t chan;

    if (ep == NULL) {
        return -100;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    cfg = chan_ctrl->ipc_cfg;
    chan = chan_ctrl->chan;

    lock = int_lock();

#ifdef RMT_IPC_UNIFIED_IRQ
    chan_ctrl->rx_started = true;
    if (!chan_ctrl->rx_suspended) {
        cfg->irq_enable(chan, HAL_RMT_IPC_IRQ_DATA_IND);
    }
#else
    NVIC_ClearPendingIRQ(cfg->rx_irq_id[chan]);
    NVIC_EnableIRQ(cfg->rx_irq_id[chan]);

    if (chan_ctrl->rx_msg_list) {
        // Check if there is any previous unfinished message
        if (chan_ctrl->rx_pending_msg.data_ptr) {
            cfg->rx_irq_resume(chan);
        }
    }
#endif

    int_unlock(lock);

    return 0;
}

int hal_rmt_ipc_stop_recv(HAL_RMT_IPC_EP_T ep)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    const struct HAL_RMT_IPC_CFG_T *cfg;
    uint32_t chan;

    if (ep == NULL) {
        return -100;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    cfg = chan_ctrl->ipc_cfg;
    chan = chan_ctrl->chan;

#ifdef RMT_IPC_UNIFIED_IRQ
    uint32_t lock;

    lock = int_lock();
    chan_ctrl->rx_started = false;
    cfg->irq_disable(chan, HAL_RMT_IPC_IRQ_DATA_IND);
    int_unlock(lock);
#else
    NVIC_DisableIRQ(cfg->rx_irq_id[chan]);
#endif

    return 0;
}

static int _rmt_ipc_send(HAL_RMT_IPC_EP_T ep, const void *data, unsigned int len,
                         unsigned int *seq, unsigned int session)
{
    uint32_t lock;
    int ret;
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    struct HAL_RMT_IPC_CH_CFG_T *chan_cfg;
    const struct HAL_RMT_IPC_CFG_T *cfg;
    struct HAL_RMT_IPC_MSG_T *msg_list;
    uint32_t chan;
    uint32_t msg_num;
    uint32_t tx_done_pos;
    uint32_t wpos;
    uint32_t next_wpos;
    const void *send_data;
    uint32_t msg_seq = 0;

    if (ep == NULL) {
        return -100;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    cfg = chan_ctrl->ipc_cfg;
    chan = chan_ctrl->chan;
    chan_cfg = chan_ctrl->tx_chan_cfg;
    msg_list = chan_ctrl->tx_msg_list;
    msg_num = chan_ctrl->tx_msg_num;

    ret = -1;

    lock = int_lock();

    if (chan_cfg && msg_list) {
        tx_done_pos = chan_ctrl->tx_done_pos;
        wpos = chan_cfg->wpos;

        next_wpos = wpos + 1;
        if (next_wpos >= msg_num) {
            next_wpos = 0;
        }
        if (next_wpos == tx_done_pos) {
            // Message FIFO full
            goto _exit;
        }

        send_data = data;
#ifdef RMT_IPC_SEND_DATA_RELAY
        if (cfg->data_relay_conv && data && len) {
            send_data = cfg->data_relay_conv(chan_ctrl, data, len, false);
            if (!send_data) {
                goto _exit;
            }
        }
#endif

        if ((RMT_IPC_TX_DEBUG) & (1 << chan)) {
            uint32_t msg_data[2];
            if (data && (uint32_t)data < RESERVED_DATA_PTR_START) {
                msg_data[0] = *(uint32_t *)data;
                msg_data[1] = *((uint32_t *)data + 1);
            } else {
                msg_data[0] = 0;
                msg_data[1] = 0;
            }
            TR_INFO(0, "%s-TX:%u:%u: wpos=%u done=%u len=%u data=%p content=0x%08X 0x%08X",
                cfg->name, chan, session, wpos, tx_done_pos, len, data, msg_data[0], msg_data[1]);
        }

#ifdef RMT_IPC_SESSION_CALLBACK
        msg_list[wpos].session = session;
#endif
        msg_list[wpos].len = len;
        msg_list[wpos].data_ptr = (uint32_t)ADDR_CPU_TO_DEV(send_data);

        chan_cfg->wpos = next_wpos;
        chan_cfg->wpos;
        __DSB();
    }

    cfg->peer_tx_irq_set(chan);

    if (cfg->wake_lock_en) {
        // Prohibit sleep here
        _rmt_ipc_tx_busy(chan_ctrl->wake_lock_idx, true);
    }

    msg_seq = chan_ctrl->tx_seq;
    chan_ctrl->tx_seq = msg_seq + 1;

    ret = 0;

_exit:
    int_unlock(lock);

    if (ret == 0) {
#ifdef RMT_IPC_SEND_CALLBACK
        HAL_RMT_IPC_SEND_CALLBACK send_cb = chan_ctrl->send_cb;

        if (send_cb) {
            send_cb();
        }
#endif
        if (seq) {
            *seq = msg_seq;
        }
    }

    return ret;
}

int hal_rmt_ipc_send_seq_session(HAL_RMT_IPC_EP_T ep, const void *data, unsigned int len,
                                 unsigned int *seq, unsigned int session)
{
#ifdef RMT_IPC_SESSION_CALLBACK
    return _rmt_ipc_send(ep, data, len, seq, session);
#else
    return hal_rmt_ipc_send_seq(ep, data, len, seq);
#endif
}

int hal_rmt_ipc_send_seq(HAL_RMT_IPC_EP_T ep, const void *data, unsigned int len, unsigned int *seq)
{
    return _rmt_ipc_send(ep, data, len, seq, 0);
}

int hal_rmt_ipc_send(HAL_RMT_IPC_EP_T ep, const void *data, unsigned int len)
{
    return hal_rmt_ipc_send_seq(ep, data, len, NULL);
}

int hal_rmt_ipc_rx_done(HAL_RMT_IPC_EP_T ep)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    struct HAL_RMT_IPC_CH_CFG_T *chan_cfg;
    const struct HAL_RMT_IPC_CFG_T *cfg;
    uint32_t chan;
    uint32_t rpos;
    uint32_t wpos;
    uint32_t lock;

    if (ep == NULL) {
        return -100;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    chan_cfg = chan_ctrl->rx_chan_cfg;
    if (!chan_cfg && chan_ctrl->tx_chan_cfg) {
        // Peer not opened
        return 0;
    }

    cfg = chan_ctrl->ipc_cfg;
    chan = chan_ctrl->chan;

    lock = int_lock();
    if (chan_ctrl->chan_in_rx_hdlr) {
        // Tell IRQ to ignore the return value of rx handler
        chan_ctrl->chan_rx_busy = false;
    } else {
        if (chan_ctrl->rx_msg_list) {
            // Clean up previous unfinished message if any
            chan_ctrl->rx_pending_msg.data_ptr = 0;
            rpos = chan_cfg->rpos;
            wpos = chan_cfg->wpos;
            if (rpos != wpos) {
                // Resume if there is any previous unprocessed message
#ifdef RMT_IPC_UNIFIED_IRQ
                chan_ctrl->rx_suspended = false;
                if (chan_ctrl->rx_started) {
                    cfg->irq_enable(chan, HAL_RMT_IPC_IRQ_DATA_IND);
                }
#else
                cfg->rx_irq_resume(chan);
#endif
                goto _exit;
            }
        }
        if (chan_ctrl->chan_rx_busy) {
            chan_ctrl->chan_rx_busy = false;
            cfg->rx_done(chan);
#ifdef RMT_IPC_UNIFIED_IRQ
            chan_ctrl->rx_suspended = false;
            if (chan_ctrl->rx_started) {
                cfg->irq_enable(chan, HAL_RMT_IPC_IRQ_DATA_IND);
            }
#endif
        }
    }
_exit:
    int_unlock(lock);

    return 0;
}

int hal_rmt_ipc_tx_irq_run(HAL_RMT_IPC_EP_T ep)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    uint32_t lock;

    if (ep == NULL) {
        return -100;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);

    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    lock = int_lock();
#ifdef RMT_IPC_UNIFIED_IRQ
    if (chan_ctrl->ipc_cfg->irq_active(chan_ctrl->chan, HAL_RMT_IPC_IRQ_DATA_DONE))
#endif
    {
        hal_rmt_ipc_tx_irq_handler_by_chan(chan_ctrl);
    }
    int_unlock(lock);

    return 0;
}

int hal_rmt_ipc_tx_any_active(HAL_RMT_IPC_EP_T ep)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    struct HAL_RMT_IPC_CH_CFG_T *chan_cfg;
    uint32_t rpos;
    uint32_t wpos;

    if (ep == NULL) {
        return false;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);

    if (!chan_ctrl->chan_opened) {
        return false;
    }

    chan_cfg = chan_ctrl->tx_chan_cfg;
    if (!chan_cfg) {
        return false;
    }

    rpos = chan_cfg->rpos;
    wpos = chan_cfg->wpos;

    return (rpos != wpos);
}

int hal_rmt_ipc_tx_active(HAL_RMT_IPC_EP_T ep, unsigned int seq)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    struct HAL_RMT_IPC_CH_CFG_T *chan_cfg;
    uint32_t rpos;
    uint32_t wpos;
    uint32_t msg_seq;
    uint32_t seq_diff;
    uint32_t active_tx_msg_num;
    uint32_t lock;

    if (ep == NULL) {
        return false;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);

    if (!chan_ctrl->chan_opened) {
        return false;
    }

    chan_cfg = chan_ctrl->tx_chan_cfg;
    if (!chan_cfg) {
        return false;
    }

    lock = int_lock();
    rpos = chan_cfg->rpos;
    wpos = chan_cfg->wpos;
    msg_seq = chan_ctrl->tx_seq;
    int_unlock(lock);

    if (rpos == wpos) {
        return false;
    }

    seq_diff = msg_seq - seq;
    if (rpos < wpos) {
        active_tx_msg_num = wpos - rpos;
    } else {
        active_tx_msg_num = chan_ctrl->tx_msg_num + wpos - rpos;
    }

    return (seq_diff <= active_tx_msg_num);
}

int hal_rmt_ipc_opened(HAL_RMT_IPC_EP_T ep)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;

    if (ep == NULL) {
        return false;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);

    return chan_ctrl->chan_opened;
}

int hal_rmt_ipc_peer_opened(HAL_RMT_IPC_EP_T ep)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;

    if (ep == NULL) {
        return false;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return false;
    }

    // If got rx chan cfg
    return !!chan_ctrl->rx_chan_cfg;
}

int hal_rmt_ipc_get_ep(enum HAL_RMT_IPC_CORE_T core, enum HAL_RMT_IPC_CHAN_T chan, HAL_RMT_IPC_EP_T *ep_out)
{
    const struct HAL_RMT_IPC_CFG_T *cfg;

    if (ep_out == NULL) {
        return -1;
    }

    cfg = hal_rmt_ipc_get_cfg(core);
    if (cfg == NULL) {
        TR_INFO(0, "rmt_ipc_get_id: Failed to get cfg: core=%u", core);
        return 1;
    }

    if (chan >= cfg->chan_num) {
        return 2;
    }

    *ep_out = (HAL_RMT_IPC_EP_T)(&cfg->chan_ctrl[chan]);
    return 0;
}

int hal_rmt_ipc_update_cfg_loc(enum HAL_RMT_IPC_CORE_T core, void *peer_loc, void *local_loc)
{
    struct HAL_RMT_IPC_CFG_T *cfg;

    cfg = (struct HAL_RMT_IPC_CFG_T *)hal_rmt_ipc_get_cfg(core);
    if (cfg == NULL) {
        TR_INFO(0, "rmt_ipc_update_cfg_ptr: Failed to get cfg: core=%u", core);
        return 1;
    }

    cfg->peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)peer_loc;
    cfg->local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)local_loc;
    return 0;
}

#ifdef RMT_IPC_SEND_CALLBACK
int hal_rmt_ipc_register_send_callback(HAL_RMT_IPC_EP_T ep, HAL_RMT_IPC_SEND_CALLBACK cb)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;

    if (ep == NULL) {
        return -100;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);

    chan_ctrl->send_cb = cb;
    return 0;
}
#endif

#ifdef OPENAMP_ENABLE
int hal_rmt_ipc_get_rsc_table(HAL_RMT_IPC_EP_T ep, uint32_t *rsc_addr, uint32_t *rsc_sz)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    struct HAL_RMT_IPC_CH_CFG_T *chan_cfg;
    uint32_t start, end;
    uint32_t cnt = 100;

    if (!ep) {
        return -1;
    }

    while (!hal_rmt_ipc_peer_opened(ep) && cnt) {
        osDelay(10);
        cnt--;
    }
    if (cnt == 0) {
        TR_INFO(0, "Error: IPC can not open peer");
        return -2;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl) {
        TR_INFO(0, "rmt_ipc_get_rsc_table: Failed to get chan ctrl: ep=0x%08X", (uint32_t)ep);
        return -3;
    }

    chan_cfg = chan_ctrl->rx_chan_cfg;
    if (!chan_cfg) {
        TR_INFO(0, "rmt_ipc_get_rsc_table: Failed to get chan cfg: ep=0x%08X chan=%u",
            (uint32_t)ep, chan_ctrl->chan);
        return -4;
    }

    start = chan_cfg->openamp_rsc_start;
    end = chan_cfg->openamp_rsc_end;
    *rsc_addr  = start;
    *rsc_sz  = end - start;

    return 0;
}
#endif

#ifdef RMT_IPC_SESSION_CALLBACK
int hal_rmt_ipc_session_init(HAL_RMT_IPC_EP_T ep,
                             HAL_RMT_IPC_RX_IRQ_HANDLER *rx_list,
                             HAL_RMT_IPC_TX_IRQ_HANDLER *tx_list,
                             unsigned int list_num)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;

    if (ep == NULL) {
        return -100;
    }

    if (list_num == 0) {
        return 1;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    if (chan_ctrl->rx_session_cb_list || chan_ctrl->tx_session_cb_list || chan_ctrl->session_cb_num) {
        return 3;
    }

    for (int i = 0; i < list_num; i++) {
        if (rx_list) {
            rx_list[i] = NULL;
        }
        if (tx_list) {
            tx_list[i] = NULL;
        }
    }

    chan_ctrl->rx_session_cb_list = rx_list;
    chan_ctrl->tx_session_cb_list = tx_list;
    chan_ctrl->session_cb_num = list_num;

    return 0;
}

int hal_rmt_ipc_session_deinit(HAL_RMT_IPC_EP_T ep)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;

    if (ep == NULL) {
        return -100;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    chan_ctrl->session_cb_num = 0;
    chan_ctrl->rx_session_cb_list = NULL;
    chan_ctrl->tx_session_cb_list = NULL;

    return 0;
}

int hal_rmt_ipc_session_register(HAL_RMT_IPC_EP_T ep, unsigned int session,
                                 HAL_RMT_IPC_RX_IRQ_HANDLER rxhandler, HAL_RMT_IPC_TX_IRQ_HANDLER txhandler)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;
    HAL_RMT_IPC_RX_IRQ_HANDLER *rx_hdlr_ptr = NULL;
    HAL_RMT_IPC_TX_IRQ_HANDLER *tx_hdlr_ptr = NULL;

    if (ep == NULL) {
        return -100;
    }

    if (rxhandler == NULL && txhandler == NULL) {
        return 1;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    if (session > chan_ctrl->session_cb_num) {
        return 3;
    }

    if (chan_ctrl->rx_session_cb_list) {
        rx_hdlr_ptr = &chan_ctrl->rx_session_cb_list[session - 1];
    }
    if (chan_ctrl->tx_session_cb_list) {
        tx_hdlr_ptr = &chan_ctrl->tx_session_cb_list[session - 1];
    }
    if (rx_hdlr_ptr == NULL && tx_hdlr_ptr == NULL) {
        return 4;
    }
    if ((rx_hdlr_ptr && *rx_hdlr_ptr) || (tx_hdlr_ptr && *tx_hdlr_ptr)) {
        return 5;
    }

    if (rxhandler && rx_hdlr_ptr == NULL) {
        return 6;
    }
    if (txhandler && tx_hdlr_ptr == NULL) {
        return 7;
    }

    if (rxhandler && rx_hdlr_ptr) {
        *rx_hdlr_ptr = rxhandler;
    }
    if (txhandler && tx_hdlr_ptr) {
        *tx_hdlr_ptr = txhandler;
    }

    return 0;
}

int hal_rmt_ipc_session_deregister(HAL_RMT_IPC_EP_T ep, unsigned int session)
{
    struct HAL_RMT_IPC_CH_CTRL_T *chan_ctrl;

    if (ep == NULL) {
        return -100;
    }

    chan_ctrl = _rmt_ipc_ep_to_chan_ctrl(ep);
    if (!chan_ctrl->chan_opened) {
        return 2;
    }

    if (session > chan_ctrl->session_cb_num) {
        return 3;
    }

    if (chan_ctrl->rx_session_cb_list) {
        chan_ctrl->rx_session_cb_list[session - 1] = NULL;
    }
    if (chan_ctrl->tx_session_cb_list) {
        chan_ctrl->tx_session_cb_list[session - 1] = NULL;
    }

    return 0;
}
#endif

#ifndef RMT_IPC_UNIFIED_IRQ
void hal_rmt_ipc_rx_irq_handler(const struct HAL_RMT_IPC_CFG_T *cfg)
{
    uint32_t chan;
    struct HAL_RMT_IPC_CH_CTRL_T * all_chan_ctrl;

    all_chan_ctrl = cfg->chan_ctrl;

    for (chan = 0; chan < cfg->chan_num; chan++) {
        if (NVIC_GetActive(cfg->rx_irq_id[chan])) {
            hal_rmt_ipc_rx_irq_handler_by_chan(&all_chan_ctrl[chan]);
        }
    }
}

void hal_rmt_ipc_tx_irq_handler(const struct HAL_RMT_IPC_CFG_T *cfg)
{
    uint32_t chan;
    struct HAL_RMT_IPC_CH_CTRL_T *all_chan_ctrl;

    all_chan_ctrl = cfg->chan_ctrl;

    for (chan = 0; chan < cfg->chan_num; chan++) {
        if (NVIC_GetActive(cfg->tx_irq_id[chan])) {
            hal_rmt_ipc_tx_irq_handler_by_chan(&all_chan_ctrl[chan]);
        }
    }
}
#endif
