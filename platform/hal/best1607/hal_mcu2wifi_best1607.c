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
#include "cmsis.h"
#include "plat_addr_map.h"

#ifdef WIFI_CMU_BASE

#include "cmsis_nvic.h"
#include "hal_ipc_notify_api.h"
#include "hal_ipc_notify.h"
#include "hal_location.h"
#include "hal_rmt_ipc_pri.h"
#include "hal_trace.h"

#ifdef CHIP_SUBSYS_BTH
#include CHIP_SPECIFIC_HDR(reg_bthcmu)
#else
#include CHIP_SPECIFIC_HDR(reg_cmu)
#endif
#include CHIP_SPECIFIC_HDR(reg_wificmu)

#define MCU2WIFI_CHAN_QTY                   (HAL_RMT_IPC_CHAN_1 + 1)

#ifndef MCU2WIFI_CHAN_MSG_CNT
#define MCU2WIFI_CHAN_MSG_CNT               3
#endif

#define MCU_CFG_PTR_LOC                     (WIFI_MAILBOX_BASE + 0)
#define WIFI_CFG_PTR_LOC                    (WIFI_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))

STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= WIFI_MAILBOX_SIZE, "WIFI_MAILBOX_SIZE too small");

static const uint16_t chan_msg_num[MCU2WIFI_CHAN_QTY] = {
    MCU2WIFI_CHAN_MSG_CNT,
    RMT_IPC_DEFAULT_CHAN_MSG_CNT,
};

static struct HAL_RMT_IPC_CH_CTRL_T mcu2wifi_chan_ctrl[MCU2WIFI_CHAN_QTY];
static struct HAL_RMT_IPC_CH_CFG_T mcu2wifi_chan_cfg[MCU2WIFI_CHAN_QTY];
static struct HAL_RMT_IPC_MSG_T mcu2wifi_send_msg[MCU2WIFI_CHAN_MSG_CNT + RMT_IPC_DEFAULT_CHAN_MSG_CNT];
const struct HAL_RMT_IPC_CFG_T mcu2wifi_cfg;

#ifdef CHIP_SUBSYS_BTH
static struct BTHCMU_T * const cmu = (struct BTHCMU_T *)BTH_CMU_BASE;
#else
static struct CMU_T * const cmu = (struct CMU_T *)CMU_BASE;
#endif
static struct WIFICMU_T * const wificmu = (struct WIFICMU_T *)WIFI_CMU_BASE;

static const IRQn_Type rx_irq_id[MCU2WIFI_CHAN_QTY] = {
    WIFI2MCU_DATA_IRQn,
    WIFI2MCU_DATA1_IRQn,
};

static const IRQn_Type tx_irq_id[MCU2WIFI_CHAN_QTY] = {
    MCU2WIFI_DONE_IRQn,
    MCU2WIFI_DONE1_IRQn,
};

static int hal_mcu2wifi_peer_irq_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

    if (type != HAL_RMT_IPC_IRQ_DATA_IND) {
        return 1;
    }

#ifdef CHIP_SUBSYS_WIFI
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = WIFI_CMU_WIFI2MCU_DATA_IND_SET;
    } else {
        value = WIFI_CMU_WIFI2MCU_DATA1_IND_SET;
    }

    wificmu->WIFI2MCU_IRQ_SET = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_MCU2WIFI_DATA_IND_SET;
    } else {
        value = CMU_MCU2WIFI_DATA1_IND_SET;
    }

    cmu->MCU2WIFI_IRQ_SET = value;
#endif

    return 0;
}

static int hal_mcu2wifi_local_irq_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_WIFI
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_MCU2WIFI_DATA_IND_CLR;
        } else {
            value = WIFI_CMU_MCU2WIFI_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_MCU2WIFI_DATA1_IND_CLR;
        } else {
            value = WIFI_CMU_MCU2WIFI_DATA1_DONE_CLR;
        }
    }

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        cmu->MCU2WIFI_IRQ_CLR = value;
        // Flush the clear operation immediately
        __DMB();
        cmu->MCU2WIFI_IRQ_CLR;
    } else {
        wificmu->WIFI2MCU_IRQ_CLR = value;
        __DMB();
        wificmu->WIFI2MCU_IRQ_CLR;
    }
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = WIFI_CMU_WIFI2MCU_DATA_IND_CLR;
        } else {
            value = CMU_WIFI2MCU_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = WIFI_CMU_WIFI2MCU_DATA1_IND_CLR;
        } else {
            value = CMU_WIFI2MCU_DATA1_DONE_CLR;
        }
    }

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        wificmu->WIFI2MCU_IRQ_CLR = value;
        // Flush the clear operation immediately
        __DMB();
        wificmu->WIFI2MCU_IRQ_CLR;
    } else {
        cmu->MCU2WIFI_IRQ_CLR = value;
        __DMB();
        cmu->MCU2WIFI_IRQ_CLR;
    }
#endif
    __DMB();

    return 0;
}

static int hal_mcu2wifi_local_irq_mask_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_WIFI
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = WIFI_CMU_MCU2WIFI_DATA_MSK_SET;
        } else {
            value = WIFI_CMU_WIFI2MCU_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = WIFI_CMU_MCU2WIFI_DATA1_MSK_SET;
        } else {
            value = WIFI_CMU_WIFI2MCU_DATA1_MSK_SET;
        }
    }

    wificmu->WIFI2MCU_IRQ_SET = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_WIFI2MCU_DATA_MSK_SET;
        } else {
            value = CMU_MCU2WIFI_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_WIFI2MCU_DATA1_MSK_SET;
        } else {
            value = CMU_MCU2WIFI_DATA1_MSK_SET;
        }
    }

    cmu->MCU2WIFI_IRQ_SET = value;
#endif

    return 0;
}

static int hal_mcu2wifi_local_irq_mask_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_WIFI
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = WIFI_CMU_MCU2WIFI_DATA_MSK_CLR;
        } else {
            value = WIFI_CMU_WIFI2MCU_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = WIFI_CMU_MCU2WIFI_DATA1_MSK_CLR;
        } else {
            value = WIFI_CMU_WIFI2MCU_DATA1_MSK_CLR;
        }
    }

    wificmu->WIFI2MCU_IRQ_CLR = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_WIFI2MCU_DATA_MSK_CLR;
        } else {
            value = CMU_MCU2WIFI_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_WIFI2MCU_DATA1_MSK_CLR;
        } else {
            value = CMU_MCU2WIFI_DATA1_MSK_CLR;
        }
    }

    cmu->MCU2WIFI_IRQ_CLR = value;
#endif

    return 0;
}

int hal_mcu2wifi_rx_irq_pending(enum HAL_RMT_IPC_CHAN_T id)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_WIFI
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = WIFI_CMU_MCU2WIFI_DATA_INTR;
    } else {
        value = WIFI_CMU_MCU2WIFI_DATA1_INTR;
    }

    return !!(wificmu->WIFI2MCU_IRQ_SET & value);
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_WIFI2MCU_DATA_INTR;
    } else {
        value = CMU_WIFI2MCU_DATA1_INTR;
    }

    return !!(cmu->MCU2WIFI_IRQ_SET & value);
#endif
}

static int hal_mcu2wifi_irq_active(uint32_t id, uint32_t type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_WIFI
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = WIFI_CMU_MCU2WIFI_DATA_INTR_MSK;
        } else {
            value = WIFI_CMU_WIFI2MCU_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = WIFI_CMU_MCU2WIFI_DATA1_INTR_MSK;
        } else {
            value = WIFI_CMU_WIFI2MCU_DATA1_INTR_MSK;
        }
    }

    return !!(wificmu->WIFI2MCU_IRQ_SET & value);
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_WIFI2MCU_DATA_INTR_MSK;
        } else {
            value = CMU_MCU2WIFI_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_WIFI2MCU_DATA1_INTR_MSK;
        } else {
            value = CMU_MCU2WIFI_DATA1_INTR_MSK;
        }
    }

    return !!(cmu->MCU2WIFI_IRQ_SET & value);
#endif
}

static void hal_mcu2wifi_irq_init(uint32_t id)
{
#ifdef CHIP_SUBSYS_WIFI
    if (id == HAL_RMT_IPC_CHAN_0) {
        wificmu->WIFI2MCU_IRQ_CLR = WIFI_CMU_MCU2WIFI_DATA_DONE_CLR | WIFI_CMU_WIFI2MCU_DATA_IND_CLR;
    } else {
        wificmu->WIFI2MCU_IRQ_CLR = WIFI_CMU_MCU2WIFI_DATA1_DONE_CLR | WIFI_CMU_WIFI2MCU_DATA1_IND_CLR;
    }
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        cmu->MCU2WIFI_IRQ_CLR = CMU_WIFI2MCU_DATA_DONE_CLR | CMU_MCU2WIFI_DATA_IND_CLR;
    } else {
        cmu->MCU2WIFI_IRQ_CLR = CMU_WIFI2MCU_DATA1_DONE_CLR | CMU_MCU2WIFI_DATA1_IND_CLR;
    }
#endif

    hal_mcu2wifi_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
    hal_mcu2wifi_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static void hal_mcu2wifi_peer_tx_irq_set(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2wifi_peer_irq_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2wifi_local_tx_irq_clear(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2wifi_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static void hal_mcu2wifi_rx_done_id32(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2wifi_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_IND);
    hal_mcu2wifi_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2wifi_rx_irq_suspend(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2wifi_local_irq_mask_clear(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2wifi_rx_irq_resume(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2wifi_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2wifi_rx_irq_handler(void)
{
    hal_rmt_ipc_rx_irq_handler(&mcu2wifi_cfg);
}

static void hal_mcu2wifi_tx_irq_handler(void)
{
    hal_rmt_ipc_tx_irq_handler(&mcu2wifi_cfg);
}

#ifdef CORE_SLEEP_POWER_DOWN
static int hal_mcu2wifi_pm_notif_handler(enum HAL_PM_STATE_T state)
{
    return hal_rmt_ipc_pm_notif_handler(&mcu2wifi_cfg, state);
}
#endif

const struct HAL_RMT_IPC_CFG_T mcu2wifi_cfg = {
    .name = "MCU2WIFI",
#ifdef CHIP_SUBSYS_WIFI
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)MCU_CFG_PTR_LOC,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)WIFI_CFG_PTR_LOC,
#else
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)WIFI_CFG_PTR_LOC,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)MCU_CFG_PTR_LOC,
#endif
    .wake_lock_en = true,
    .chan_num = MCU2WIFI_CHAN_QTY,
    .total_msg_num = ARRAY_SIZE(mcu2wifi_send_msg),

    .chan_ctrl = &mcu2wifi_chan_ctrl[0],
    .chan_cfg = &mcu2wifi_chan_cfg[0],
    .send_msg_list = &mcu2wifi_send_msg[0],
    .chan_msg_num = &chan_msg_num[0],

    .rx_irq_id = &rx_irq_id[0],
    .tx_irq_id = &tx_irq_id[0],

#ifdef OPENAMP_ENABLE
    .openamp_rsc_start = (uint32_t)__resource_table_start__,
    .openamp_rsc_end = (uint32_t)__resource_table_end__,
#endif

    .irq_init = hal_mcu2wifi_irq_init,
    .peer_tx_irq_set = hal_mcu2wifi_peer_tx_irq_set,
    .local_tx_irq_clear = hal_mcu2wifi_local_tx_irq_clear,
    .rx_done = hal_mcu2wifi_rx_done_id32,
    .irq_active = hal_mcu2wifi_irq_active,
    .rx_irq_suspend = hal_mcu2wifi_rx_irq_suspend,
    .rx_irq_resume = hal_mcu2wifi_rx_irq_resume,
    .rx_irq_entry = hal_mcu2wifi_rx_irq_handler,
    .tx_irq_entry = hal_mcu2wifi_tx_irq_handler,
#ifdef CORE_SLEEP_POWER_DOWN
    .pm_notif_handler = hal_mcu2wifi_pm_notif_handler,
#else
    .pm_notif_handler = NULL,
#endif

#ifdef RMT_IPC_SEND_DATA_RELAY
    .data_relay_conv =  NULL,
#endif
};

#endif
