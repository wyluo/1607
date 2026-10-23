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
#ifndef __HAL_SYS2BTH_PRI_BEST1700_H__
#define __HAL_SYS2BTH_PRI_BEST1700_H__

#include "plat_addr_map.h"

#if defined(BTH_CMU_BASE)

#include "cmsis_nvic.h"
#include "hal_ipc_notify_api.h"
#include "hal_ipc_notify.h"
#include "hal_location.h"
#include "hal_rmt_ipc_pri.h"
#include "hal_trace.h"
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(reg_bthcmu)
#include CHIP_SPECIFIC_HDR(ipc_data_relay)
#include "string.h"

#define SYS2BTH_CHAN_QTY                    (HAL_RMT_IPC_CHAN_1 + 1)

#define _SYS2BTH_FUNC_API0(stem, name)      hal_ ## stem ## _ ## name
#define _SYS2BTH_FUNC_API1(stem, name)      _SYS2BTH_FUNC_API0(stem, name)

#define SYS2BTH_FUNC_API(name)              _SYS2BTH_FUNC_API1(SYS2BTH_IPC_NAME, name)

#define _SYS2BTH_CFG_NAME(stem)             stem ## _cfg
#define SYS2BTH_CFG_NAME(stem)              _SYS2BTH_CFG_NAME(stem)

#ifndef SYS2BTH_CHAN_RECORD_LOC
#define SYS2BTH_CHAN_RECORD_LOC             SYNC_FLAGS_LOC
#endif

static struct CMU_T * const cmu = (struct CMU_T *)SYS_CMU_BASE;
static struct BTHCMU_T * const bthcmu = (struct BTHCMU_T *)BTH_CMU_BASE;

static const IRQn_Type rx_irq_id[SYS2BTH_CHAN_QTY];
static const IRQn_Type tx_irq_id[SYS2BTH_CHAN_QTY];

static const uint16_t chan_msg_num[SYS2BTH_CHAN_QTY] = {
    SYS2BTH_CHAN_MSG_CNT,
    RMT_IPC_DEFAULT_CHAN_MSG_CNT,
};

static struct HAL_RMT_IPC_CH_CTRL_T sys2bth_chan_ctrl[SYS2BTH_CHAN_QTY];
SYS2BTH_CHAN_RECORD_LOC
static struct HAL_RMT_IPC_CH_CFG_T sys2bth_chan_cfg[SYS2BTH_CHAN_QTY];
SYS2BTH_CHAN_RECORD_LOC
static struct HAL_RMT_IPC_MSG_T sys2bth_send_msg[SYS2BTH_CHAN_MSG_CNT + RMT_IPC_DEFAULT_CHAN_MSG_CNT];

#ifdef SYS2BTH_SEND_DATA_RELAY
#define SYS2BTH_RELAY_BUF_SIZE              0x800
AON_MBX_BUF_LOC
static uint32_t send_data_buf[SYS2BTH_RELAY_BUF_SIZE / 4];
static struct IPC_DATA_RELAY_CFG_T data_relay_cfg = {
    .buf = &send_data_buf[0],
    .len = sizeof(send_data_buf),
    .rpos = 0,
    .wpos = 0,
};

static const void *sys2bth_data_relay_conv(const struct HAL_RMT_IPC_CH_CTRL_T *chan, const void *data, uint32_t len, int to_src)
{
    if (chan != &sys2bth_chan_ctrl[0]) {
        return data;
    }
    return ipc_data_relay_convert(&data_relay_cfg, data, len, to_src);
}
#endif

static int hal_sys2bth_peer_irq_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

    if (type != HAL_RMT_IPC_IRQ_DATA_IND) {
        return 1;
    }

#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = BTH_CMU_BTH2SYS_DATA_IND_SET;
    } else {
        value = BTH_CMU_BTH2SYS_DATA1_IND_SET;
    }
    value <<= SYS2BTH_BIT_OFFSET;

    bthcmu->BTH2SYS_IRQ_SET = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_SYS2BTH_DATA_IND_SET;
    } else {
        value = CMU_SYS2BTH_DATA1_IND_SET;
    }
    value <<= SYS2BTH_BIT_OFFSET;

    cmu->SYS2BTH_IRQ_SET = value;
#endif

    return 0;
}

static int hal_sys2bth_local_irq_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTH_DATA_IND_CLR;
        } else {
            value = BTH_CMU_SYS2BTH_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTH_DATA1_IND_CLR;
        } else {
            value = BTH_CMU_SYS2BTH_DATA1_DONE_CLR;
        }
    }
    value <<= SYS2BTH_BIT_OFFSET;

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        cmu->SYS2BTH_IRQ_CLR = value;
        // Flush the clear operation immediately
        __DMB();
        cmu->SYS2BTH_IRQ_CLR;
    } else {
        bthcmu->BTH2SYS_IRQ_CLR = value;
        __DMB();
        bthcmu->BTH2SYS_IRQ_CLR;
    }
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = BTH_CMU_BTH2SYS_DATA_IND_CLR;
        } else {
            value = CMU_BTH2SYS_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = BTH_CMU_BTH2SYS_DATA1_IND_CLR;
        } else {
            value = CMU_BTH2SYS_DATA1_DONE_CLR;
        }
    }
    value <<= SYS2BTH_BIT_OFFSET;

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        bthcmu->BTH2SYS_IRQ_CLR = value;
        // Flush the clear operation immediately
        __DMB();
        bthcmu->BTH2SYS_IRQ_CLR;
    } else {
        cmu->SYS2BTH_IRQ_CLR = value;
        __DMB();
        cmu->SYS2BTH_IRQ_CLR;
    }
#endif
    __DMB();

    return 0;
}

static int hal_sys2bth_local_irq_mask_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = BTH_CMU_SYS2BTH_DATA_MSK_SET;
        } else {
            value = BTH_CMU_BTH2SYS_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = BTH_CMU_SYS2BTH_DATA1_MSK_SET;
        } else {
            value = BTH_CMU_BTH2SYS_DATA1_MSK_SET;
        }
    }
    value <<= SYS2BTH_BIT_OFFSET;

    bthcmu->BTH2SYS_MASK_SET = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_BTH2SYS_DATA_MSK_SET;
        } else {
            value = CMU_SYS2BTH_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_BTH2SYS_DATA1_MSK_SET;
        } else {
            value = CMU_SYS2BTH_DATA1_MSK_SET;
        }
    }
    value <<= SYS2BTH_BIT_OFFSET;

    cmu->SYS2BTH_MASK_SET = value;
#endif

    return 0;
}

static int hal_sys2bth_local_irq_mask_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = BTH_CMU_SYS2BTH_DATA_MSK_CLR;
        } else {
            value = BTH_CMU_BTH2SYS_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = BTH_CMU_SYS2BTH_DATA1_MSK_CLR;
        } else {
            value = BTH_CMU_BTH2SYS_DATA1_MSK_CLR;
        }
    }
    value <<= SYS2BTH_BIT_OFFSET;

    bthcmu->BTH2SYS_MASK_CLR = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_BTH2SYS_DATA_MSK_CLR;
        } else {
            value = CMU_SYS2BTH_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_BTH2SYS_DATA1_MSK_CLR;
        } else {
            value = CMU_SYS2BTH_DATA1_MSK_CLR;
        }
    }
    value <<= SYS2BTH_BIT_OFFSET;

    cmu->SYS2BTH_MASK_CLR = value;
    cmu->SYS2BTH_MASK_CLR;
    __DSB();
#endif

    return 0;
}

int SYS2BTH_FUNC_API(rx_irq_pending)(enum HAL_RMT_IPC_CHAN_T id)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = BTH_CMU_SYS2BTH_DATA_INTR;
    } else {
        value = BTH_CMU_SYS2BTH_DATA1_INTR;
    }
    value <<= SYS2BTH_BIT_OFFSET;

    return !!(bthcmu->BTH2SYS_IRQ_RX_STATUS & value);
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_BTH2SYS_DATA_INTR;
    } else {
        value = CMU_BTH2SYS_DATA1_INTR;
    }
    value <<= SYS2BTH_BIT_OFFSET;

    return !!(cmu->SYS2BTH_IRQ_RX_STATUS & value);
#endif
}

static void hal_sys2bth_irq_init(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = BTH_CMU_SYS2BTH_DATA_DONE_CLR | BTH_CMU_BTH2SYS_DATA_IND_CLR;
    } else {
        value = BTH_CMU_SYS2BTH_DATA1_DONE_CLR | BTH_CMU_BTH2SYS_DATA1_IND_CLR;
    }
    value <<= SYS2BTH_BIT_OFFSET;

    bthcmu->BTH2SYS_IRQ_CLR = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_BTH2SYS_DATA_DONE_CLR | CMU_SYS2BTH_DATA_IND_CLR;
    } else {
        value = CMU_BTH2SYS_DATA1_DONE_CLR | CMU_SYS2BTH_DATA1_IND_CLR;
    }
    value <<= SYS2BTH_BIT_OFFSET;

    cmu->SYS2BTH_IRQ_CLR = value;
    cmu->SYS2BTH_IRQ_CLR;
    __DSB();
#endif

    hal_sys2bth_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
    hal_sys2bth_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static void hal_sys2bth_peer_tx_irq_set(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2bth_peer_irq_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_sys2bth_local_tx_irq_clear(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2bth_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static void hal_sys2bth_rx_irq_suspend(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2bth_local_irq_mask_clear(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_sys2bth_rx_irq_resume(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2bth_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_sys2bth_rx_done_id32(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2bth_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_IND);
    hal_sys2bth_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static int hal_sys2bth_irq_active(uint32_t id32, uint32_t type)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = BTH_CMU_SYS2BTH_DATA_INTR_MSK;
        } else {
            value = BTH_CMU_BTH2SYS_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = BTH_CMU_SYS2BTH_DATA1_INTR_MSK;
        } else {
            value = BTH_CMU_BTH2SYS_DATA1_INTR_MSK;
        }
    }
    value <<= SYS2BTH_BIT_OFFSET;

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        return !!(bthcmu->BTH2SYS_IRQ_RX_STATUS & value);
    } else {
        return !!(bthcmu->BTH2SYS_IRQ_TX_STATUS & value);
    }
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_BTH2SYS_DATA_INTR_MSK;
        } else {
            value = CMU_SYS2BTH_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_BTH2SYS_DATA1_INTR_MSK;
        } else {
            value = CMU_SYS2BTH_DATA1_INTR_MSK;
        }
    }
    value <<= SYS2BTH_BIT_OFFSET;

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        return !!(cmu->SYS2BTH_IRQ_RX_STATUS & value);
    } else {
        return !!(cmu->SYS2BTH_IRQ_TX_STATUS & value);
    }
#endif
}

const struct HAL_RMT_IPC_CFG_T SYS2BTH_CFG_NAME(SYS2BTH_IPC_NAME);

static void hal_sys2bth_rx_irq_handler(void)
{
    hal_rmt_ipc_rx_irq_handler(&SYS2BTH_CFG_NAME(SYS2BTH_IPC_NAME));
}

static void hal_sys2bth_tx_irq_handler(void)
{
    hal_rmt_ipc_tx_irq_handler(&SYS2BTH_CFG_NAME(SYS2BTH_IPC_NAME));
}

const struct HAL_RMT_IPC_CFG_T SYS2BTH_CFG_NAME(SYS2BTH_IPC_NAME) = {
    .name = SYS2BTH_IPC_NAME_STR,
#ifdef CHIP_SUBSYS_BTH
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)SYS_CFG_PTR_LOC,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)BTH_CFG_PTR_LOC,
#else
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)BTH_CFG_PTR_LOC,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)SYS_CFG_PTR_LOC,
#endif

    .wake_lock_en = true,

    .chan_num = SYS2BTH_CHAN_QTY,
    .total_msg_num = ARRAY_SIZE(sys2bth_send_msg),
    .chan_ctrl = &sys2bth_chan_ctrl[0],
    .chan_cfg = &sys2bth_chan_cfg[0],
    .send_msg_list = &sys2bth_send_msg[0],
    .chan_msg_num = &chan_msg_num[0],

    .rx_irq_id = &rx_irq_id[0],
    .tx_irq_id = &tx_irq_id[0],

#ifdef OPENAMP_ENABLE
    .openamp_rsc_start = (uint32_t)__resource_table_start__ ,
    .openamp_rsc_end = (uint32_t)__resource_table_end__,
#endif

    .irq_init = hal_sys2bth_irq_init,
    .peer_tx_irq_set = hal_sys2bth_peer_tx_irq_set,
    .local_tx_irq_clear = hal_sys2bth_local_tx_irq_clear,
    .rx_irq_suspend = hal_sys2bth_rx_irq_suspend,
    .rx_irq_resume = hal_sys2bth_rx_irq_resume,
    .rx_done = hal_sys2bth_rx_done_id32,
    .irq_active = hal_sys2bth_irq_active,
    .rx_irq_entry = hal_sys2bth_rx_irq_handler,
    .tx_irq_entry = hal_sys2bth_tx_irq_handler,
#ifdef CORE_SLEEP_POWER_DOWN
    // Already restored in cmu
    .pm_notif_handler = NULL,
#endif
#if defined(RMT_IPC_SEND_DATA_RELAY) && defined(SYS2BTH_SEND_DATA_RELAY)
    .data_relay_conv = sys2bth_data_relay_conv,
#endif
};

static struct HAL_IPC_NOTIFY_CH_CFG_T sys2bth_ipc_notify_chan_cfg[SYS2BTH_CHAN_QTY];
static void hal_sys2bth_ipc_notify_rx_irq_handler(void);
static void hal_sys2bth_ipc_notify_tx_irq_handler(void);

static const struct HAL_IPC_NOTIFY_CFG_T sys2bth_ipc_notify_cfg = {
    .name = SYS2BTH_IPC_NAME_STR,
    .core = HAL_IPC_NOTIFY_CORE_SYS_BTH,

    .irq_init = hal_sys2bth_irq_init,
    .peer_tx_irq_set = hal_sys2bth_peer_tx_irq_set,
    .local_tx_irq_clear = hal_sys2bth_local_tx_irq_clear,

    .rx_done = hal_sys2bth_rx_done_id32,
    .irq_active = hal_sys2bth_irq_active,
    .rx_irq_entry = hal_sys2bth_ipc_notify_rx_irq_handler,
    .tx_irq_entry = hal_sys2bth_ipc_notify_tx_irq_handler,
    .chan_num = SYS2BTH_CHAN_QTY,
    .chan_cfg = &sys2bth_ipc_notify_chan_cfg[0],

    .rx_irq_id = &rx_irq_id[0],
    .tx_irq_id = &tx_irq_id[0],
};

static void hal_sys2bth_ipc_notify_rx_irq_handler(void)
{
    hal_ipc_notify_internal_rx_irq_handler(&sys2bth_ipc_notify_cfg);
}

static void hal_sys2bth_ipc_notify_tx_irq_handler(void)
{
    hal_ipc_notify_internal_tx_irq_handler(&sys2bth_ipc_notify_cfg);
}

int SYS2BTH_FUNC_API(ipc_notify_open)(enum HAL_RMT_IPC_CHAN_T id, HAL_SYS2BTH_NOTIFY_IRQ_HANDLER rxhandler, HAL_SYS2BTH_NOTIFY_IRQ_HANDLER txhandler)
{
    return hal_ipc_notify_internal_open(&sys2bth_ipc_notify_cfg, id, rxhandler, txhandler);
}

int SYS2BTH_FUNC_API(ipc_notify_start_recv)(enum HAL_RMT_IPC_CHAN_T id)
{
    return hal_ipc_notify_internal_start_recv(&sys2bth_ipc_notify_cfg, id);
}

int SYS2BTH_FUNC_API(ipc_notify_interrupt_core)(enum HAL_RMT_IPC_CHAN_T id)
{
    return hal_ipc_notify_internal_peer_irq_set(&sys2bth_ipc_notify_cfg, (uint32_t)id);
}

int SYS2BTH_FUNC_API(ipc_notify_close)(enum HAL_RMT_IPC_CHAN_T id)
{
    return hal_ipc_notify_internal_close(&sys2bth_ipc_notify_cfg, (uint32_t)id);
}

#endif

#endif
