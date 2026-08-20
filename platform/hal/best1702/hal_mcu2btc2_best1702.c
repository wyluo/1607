/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include "plat_addr_map.h"

#ifdef BT_CMU_BASE

#include "cmsis_nvic.h"
#include "hal_location.h"
#include "hal_ipc_notify_api.h"
#include "hal_ipc_notify.h"
#include "hal_rmt_ipc_pri.h"
#include "hal_trace.h"
#ifdef CHIP_SUBSYS_BTH
#include CHIP_SPECIFIC_HDR(reg_bthcmu)
#else
#include CHIP_SPECIFIC_HDR(reg_cmu)
#endif
#include CHIP_SPECIFIC_HDR(reg_btcmu)

#define MCU2BTC2_CHAN_QTY                   (HAL_RMT_IPC_CHAN_1 + 1)

#ifndef MCU2BTC2_CHAN_MSG_CNT
#define MCU2BTC2_CHAN_MSG_CNT               RMT_IPC_DEFAULT_CHAN_MSG_CNT
#endif

#define BTC2_MAILBOX_BASE                   (BT_RAM_BASE + BT_INTESYS_MEM_OFFSET + 0x10)
#define BTC2_MAILBOX_SIZE                   0x10

#define MCU_CFG_PTR_LOC                     (BTC2_MAILBOX_BASE + 0)
#define BTC2_CFG_PTR_LOC                    (BTC2_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))

STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= BTC2_MAILBOX_SIZE, "BTC2_MAILBOX_SIZE too small");

#ifdef CHIP_SUBSYS_BTH
static struct BTHCMU_T * const bthcmu = (struct BTHCMU_T *)BTH_CMU_BASE;
#else
static struct CMU_T * const cmu = (struct CMU_T *)CMU_BASE;
#endif
static struct BTCMU_T * const btcmu = (struct BTCMU_T *)BT_CMU_BASE;

static const IRQn_Type rx_irq_id[MCU2BTC2_CHAN_QTY] = {
    ISDATA2_IRQn,
    ISDATA3_IRQn,
};

static const IRQn_Type tx_irq_id[MCU2BTC2_CHAN_QTY] = {
    ISDONE2_IRQn,
    ISDONE3_IRQn,
};

static const uint16_t chan_msg_num[MCU2BTC2_CHAN_QTY] = {
    MCU2BTC2_CHAN_MSG_CNT,
    RMT_IPC_DEFAULT_CHAN_MSG_CNT,
};

static struct HAL_RMT_IPC_CH_CTRL_T mcu2btc2_chan_ctrl[MCU2BTC2_CHAN_QTY];
SYNC_FLAGS_LOC
static struct HAL_RMT_IPC_CH_CFG_T mcu2btc2_chan_cfg[MCU2BTC2_CHAN_QTY];
SYNC_FLAGS_LOC
static struct HAL_RMT_IPC_MSG_T mcu2btc2_send_msg[MCU2BTC2_CHAN_MSG_CNT + RMT_IPC_DEFAULT_CHAN_MSG_CNT];

static int hal_mcu2btc2_peer_irq_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

    if (type != HAL_RMT_IPC_IRQ_DATA_IND) {
        return 1;
    }

#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = BTH_CMU_MCU2BT_DATA2_IND_SET;
    } else {
        value = BTH_CMU_MCU2BT_DATA3_IND_SET;
    }

    bthcmu->ISIRQ1_SET = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_SYS2BTC_DATA2_IND_SET;
    } else {
        value = CMU_SYS2BTC_DATA3_IND_SET;
    }

    cmu->ISIRQ_SET = value;
#endif

    return 0;
}

static int hal_mcu2btc2_local_irq_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        value = BT_CMU_BT2MCU_DATA2_IND_CLR;
    } else {
        value = BTH_CMU_BT2MCU_DATA2_DONE_CLR;
    }
    if (id == HAL_RMT_IPC_CHAN_1) {
        value <<= 1;
    }

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        btcmu->ISIRQ1_CLR = value;
        // Flush the clear operation immediately
        __DMB();
        btcmu->ISIRQ1_CLR;
    } else {
        bthcmu->ISIRQ1_CLR = value;
        __DMB();
        bthcmu->ISIRQ1_CLR;
    }
#else
    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        value = BT_CMU_BT2SENS_DATA2_IND_CLR;
    } else {
        value = CMU_BTC2SYS_DATA2_DONE_CLR;
    }
    if (id == HAL_RMT_IPC_CHAN_1) {
        value <<= 1;
    }

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        btcmu->ISIRQ1_CLR = value;
        // Flush the clear operation immediately
        __DMB();
        btcmu->ISIRQ1_CLR;
    } else {
        cmu->ISIRQ_CLR = value;
        __DMB();
        cmu->ISIRQ_CLR;
    }
#endif
    __DMB();

    return 0;
}

static int hal_mcu2btc2_local_irq_mask_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        value = BTH_CMU_BT2MCU_DATA2_MSK_SET;
    } else {
        value = BTH_CMU_MCU2BT_DATA2_MSK_SET;
    }
    if (id == HAL_RMT_IPC_CHAN_1) {
        value <<= 1;
    }

    bthcmu->ISIRQ1_SET = value;
#else
    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        value = CMU_BTC2SYS_DATA2_MSK_SET;
    } else {
        value = CMU_SYS2BTC_DATA2_MSK_SET;
    }
    if (id == HAL_RMT_IPC_CHAN_1) {
        value <<= 1;
    }

    cmu->ISIRQ_SET = value;
#endif

    return 0;
}

static int hal_mcu2btc2_local_irq_mask_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        value = BTH_CMU_BT2MCU_DATA2_MSK_CLR;
    } else {
        value = BTH_CMU_MCU2BT_DATA2_MSK_CLR;
    }
    if (id == HAL_RMT_IPC_CHAN_1) {
        value <<= 1;
    }

    bthcmu->ISIRQ1_CLR = value;
#else
    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        value = CMU_BTC2SYS_DATA2_MSK_CLR;
    } else {
        value = CMU_SYS2BTC_DATA2_MSK_CLR;
    }
    if (id == HAL_RMT_IPC_CHAN_1) {
        value <<= 1;
    }

    cmu->ISIRQ_CLR = value;
#endif

    return 0;
}

int hal_mcu2btc2_rx_irq_pending(enum HAL_RMT_IPC_CHAN_T id)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = BTH_CMU_BT2MCU_DATA2_INTR;
    } else {
        value = BTH_CMU_BT2MCU_DATA3_INTR;
    }

    return !!(bthcmu->ISIRQ1_SET & value);
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_BTC2SYS_DATA2_INTR;
    } else {
        value = CMU_BTC2SYS_DATA3_INTR;
    }

    return !!(cmu->ISIRQ_SET & value);
#endif
}

static void hal_mcu2btc2_irq_init(uint32_t id)
{
#ifdef CHIP_SUBSYS_BTH
    if (id == HAL_RMT_IPC_CHAN_0) {
        bthcmu->ISIRQ1_CLR = BTH_CMU_BT2MCU_DATA2_DONE_CLR | BTH_CMU_MCU2BT_DATA2_IND_CLR;
    } else {
        bthcmu->ISIRQ1_CLR = BTH_CMU_BT2MCU_DATA3_DONE_CLR | BTH_CMU_MCU2BT_DATA3_IND_CLR;
    }
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        cmu->ISIRQ_CLR = CMU_BTC2SYS_DATA2_DONE_CLR | CMU_SYS2BTC_DATA2_IND_CLR;
    } else {
        cmu->ISIRQ_CLR = CMU_BTC2SYS_DATA3_DONE_CLR | CMU_SYS2BTC_DATA3_IND_CLR;
    }
#endif

    hal_mcu2btc2_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
    hal_mcu2btc2_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static void hal_mcu2btc2_peer_tx_irq_set(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2btc2_peer_irq_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2btc2_local_tx_irq_clear(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2btc2_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static void hal_mcu2btc2_rx_irq_suspend(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2btc2_local_irq_mask_clear(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2btc2_rx_irq_resume(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2btc2_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2btc2_rx_done_id32(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2btc2_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_IND);
    hal_mcu2btc2_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static int hal_mcu2btc2_irq_active(uint32_t id, uint32_t type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        value = BTH_CMU_BT2MCU_DATA2_INTR_MSK;
    } else {
        value = BTH_CMU_MCU2BT_DATA2_INTR_MSK;
    }
    if (id == HAL_RMT_IPC_CHAN_1) {
        value <<= 1;
    }

    return !!(bthcmu->ISIRQ1_SET & value);
#else
    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        value = CMU_BTC2SYS_DATA2_INTR_MSK;
    } else {
        value = CMU_SYS2BTC_DATA2_INTR_MSK;
    }
    if (id == HAL_RMT_IPC_CHAN_1) {
        value <<= 1;
    }

    return !!(cmu->ISIRQ_SET & value);
#endif
}

const struct HAL_RMT_IPC_CFG_T mcu2btc2_cfg;

static void hal_mcu2btc2_rx_irq_handler(void)
{
    hal_rmt_ipc_rx_irq_handler(&mcu2btc2_cfg);
}

static void hal_mcu2btc2_tx_irq_handler(void)
{
    hal_rmt_ipc_tx_irq_handler(&mcu2btc2_cfg);
}

#ifdef CORE_SLEEP_POWER_DOWN
static int hal_mcu2btc2_pm_notif_handler(enum HAL_PM_STATE_T state)
{
    return hal_rmt_ipc_pm_notif_handler(&mcu2btc2_cfg, state);
}
#endif

const struct HAL_RMT_IPC_CFG_T mcu2btc2_cfg = {
    .name = "MCU2BTC2",
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)MCU_CFG_PTR_LOC,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)BTC2_CFG_PTR_LOC,

    .wake_lock_en = true,
    .chan_num = MCU2BTC2_CHAN_QTY,
    .total_msg_num = ARRAY_SIZE(mcu2btc2_send_msg),
    .chan_ctrl = &mcu2btc2_chan_ctrl[0],
    .chan_cfg = &mcu2btc2_chan_cfg[0],
    .send_msg_list = &mcu2btc2_send_msg[0],
    .chan_msg_num = &chan_msg_num[0],

    .rx_irq_id = &rx_irq_id[0],
    .tx_irq_id = &tx_irq_id[0],

#ifdef OPENAMP_ENABLE
    .openamp_rsc_start = (uint32_t)__resource_table_start__ ,
    .openamp_rsc_end = (uint32_t)__resource_table_end__,
#endif

    .irq_init = hal_mcu2btc2_irq_init,
    .peer_tx_irq_set = hal_mcu2btc2_peer_tx_irq_set,
    .local_tx_irq_clear = hal_mcu2btc2_local_tx_irq_clear,
    .rx_irq_suspend = hal_mcu2btc2_rx_irq_suspend,
    .rx_irq_resume = hal_mcu2btc2_rx_irq_resume,
    .rx_done = hal_mcu2btc2_rx_done_id32,
    .irq_active = hal_mcu2btc2_irq_active,
    .rx_irq_entry = hal_mcu2btc2_rx_irq_handler,
    .tx_irq_entry = hal_mcu2btc2_tx_irq_handler,
#ifdef CORE_SLEEP_POWER_DOWN
    .pm_notif_handler = hal_mcu2btc2_pm_notif_handler,
#endif
};

static struct HAL_IPC_NOTIFY_CH_CFG_T mcu2btc2_ipc_notify_chan_cfg[MCU2BTC2_CHAN_QTY];
static void hal_mcu2btc2_ipc_notify_rx_irq_handler(void);
static void hal_mcu2btc2_ipc_notify_tx_irq_handler(void);

static const struct HAL_IPC_NOTIFY_CFG_T mcu2btc2_ipc_notify_cfg = {
    .name = "MCU2BTC2",
    //.core = HAL_IPC_NOTIFY_CORE_SYS_BTC2,
    .core = HAL_IPC_NOTIFY_CORE_SYS_BTC,

    .irq_init = hal_mcu2btc2_irq_init,
    .peer_tx_irq_set = hal_mcu2btc2_peer_tx_irq_set,
    .local_tx_irq_clear = hal_mcu2btc2_local_tx_irq_clear,

    .rx_done = hal_mcu2btc2_rx_done_id32,
    .irq_active = hal_mcu2btc2_irq_active,
    .rx_irq_entry = hal_mcu2btc2_ipc_notify_rx_irq_handler,
    .tx_irq_entry = hal_mcu2btc2_ipc_notify_tx_irq_handler,
    .chan_num = MCU2BTC2_CHAN_QTY,
    .chan_cfg = &mcu2btc2_ipc_notify_chan_cfg[0],

    .rx_irq_id = &rx_irq_id[0],
    .tx_irq_id = &tx_irq_id[0],

};

static void hal_mcu2btc2_ipc_notify_rx_irq_handler(void)
{
    hal_ipc_notify_internal_rx_irq_handler(&mcu2btc2_ipc_notify_cfg);
}

static void hal_mcu2btc2_ipc_notify_tx_irq_handler(void)
{
    hal_ipc_notify_internal_tx_irq_handler(&mcu2btc2_ipc_notify_cfg);
}

int hal_mcu2btc2_ipc_notify_open(enum HAL_RMT_IPC_CHAN_T id, HAL_MCU2BTC2_NOTIFY_IRQ_HANDLER rxhandler, HAL_MCU2BTC2_NOTIFY_IRQ_HANDLER txhandler)
{
    return hal_ipc_notify_internal_open(&mcu2btc2_ipc_notify_cfg, id, rxhandler, txhandler);
}

int hal_mcu2btc2_ipc_notify_start_recv(enum HAL_RMT_IPC_CHAN_T id)
{
    return hal_ipc_notify_internal_start_recv(&mcu2btc2_ipc_notify_cfg, id);
}

int hal_mcu2btc2_ipc_notify_interrupt_core(enum HAL_RMT_IPC_CHAN_T id)
{
    return hal_ipc_notify_internal_peer_irq_set(&mcu2btc2_ipc_notify_cfg, (uint32_t)id);
}

int hal_mcu2btc2_ipc_notify_close(enum HAL_RMT_IPC_CHAN_T id)
{
    return hal_ipc_notify_internal_close(&mcu2btc2_ipc_notify_cfg, (uint32_t)id);
}

#endif
