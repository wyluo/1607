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
#ifndef __HAL_MCU2CP_PRI_BEST1700_H__
#define __HAL_MCU2CP_PRI_BEST1700_H__

#if !defined(CHIP_SUBSYS_BTH) && !defined(CHIP_SUBSYS_WIFI)

#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_location.h"
#include "hal_rmt_ipc_pri.h"
#include "hal_trace.h"
#include CHIP_SPECIFIC_HDR(reg_cmu)

#define MCU2CP_CHAN_QTY                     (HAL_RMT_IPC_CHAN_1 + 1)

#define _MCU2CP_FUNC_API0(stem, name)       hal_ ## stem ## _ ## name
#define _MCU2CP_FUNC_API1(stem, name)       _MCU2CP_FUNC_API0(stem, name)

#define MCU2CP_FUNC_API(name)               _MCU2CP_FUNC_API1(MCU2CP_IPC_NAME, name)

#define _MCU2CP_BITFIELD0(stem, name)       CMU_ ## stem ## _ ## name
#define _MCU2CP_BITFIELD1(stem, name)       _MCU2CP_BITFIELD0(stem, name)
#define MCU2CP_BITFIELD(name)               _MCU2CP_BITFIELD1(MCU2CP_BIT_NAME, name)
#define CP2MCU_BITFIELD(name)               _MCU2CP_BITFIELD1(CP2MCU_BIT_NAME, name)

#define _MCU2CP_CFG_NAME(stem)              stem ## _cfg
#define MCU2CP_CFG_NAME(stem)               _MCU2CP_CFG_NAME(stem)

static struct CMU_T * const cmu = (struct CMU_T *)CMU_BASE;

static const IRQn_Type rx_irq_id[MCU2CP_CHAN_QTY];
static const IRQn_Type tx_irq_id[MCU2CP_CHAN_QTY];

static const uint16_t chan_msg_num[MCU2CP_CHAN_QTY] = {
    MCU2CP_CHAN_MSG_CNT,
    RMT_IPC_DEFAULT_CHAN_MSG_CNT,
};

static struct HAL_RMT_IPC_CH_CTRL_T mcu2cp_chan_ctrl[MCU2CP_CHAN_QTY];
SYNC_FLAGS_LOC
static struct HAL_RMT_IPC_CH_CFG_T mcu2cp_chan_cfg[MCU2CP_CHAN_QTY];
SYNC_FLAGS_LOC
static struct HAL_RMT_IPC_MSG_T mcu2cp_send_msg[MCU2CP_CHAN_MSG_CNT + RMT_IPC_DEFAULT_CHAN_MSG_CNT];

static int hal_mcu2cp_peer_irq_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CP_ROLE
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CP2MCU_BITFIELD(DATA_IND_SET);
        } else {
            value = MCU2CP_BITFIELD(DATA_DONE_SET);
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CP2MCU_BITFIELD(DATA1_IND_SET);
        } else {
            value = MCU2CP_BITFIELD(DATA1_DONE_SET);
        }
    }

    cmu->CP2MCU_IRQ_SET = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = MCU2CP_BITFIELD(DATA_IND_SET);
        } else {
            value = CP2MCU_BITFIELD(DATA_DONE_SET);
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = MCU2CP_BITFIELD(DATA1_IND_SET);
        } else {
            value = CP2MCU_BITFIELD(DATA1_DONE_SET);
        }
    }

    cmu->MCU2CP_IRQ_SET = value;
#endif

    return 0;
}

static int hal_mcu2cp_local_irq_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CP_ROLE
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = MCU2CP_BITFIELD(DATA_IND_CLR);
        } else {
            value = CP2MCU_BITFIELD(DATA_DONE_CLR);
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = MCU2CP_BITFIELD(DATA1_IND_CLR);
        } else {
            value = CP2MCU_BITFIELD(DATA1_DONE_CLR);
        }
    }

    cmu->MCU2CP_IRQ_CLR = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CP2MCU_BITFIELD(DATA_IND_CLR);
        } else {
            value = MCU2CP_BITFIELD(DATA_DONE_CLR);
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CP2MCU_BITFIELD(DATA1_IND_CLR);
        } else {
            value = MCU2CP_BITFIELD(DATA1_DONE_CLR);
        }
    }

    cmu->CP2MCU_IRQ_CLR = value;
#endif
    __DMB();
    cmu->CP2MCU_IRQ_CLR;
    __DMB();

    return 0;
}

static int hal_mcu2cp_local_irq_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CP_ROLE
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = MCU2CP_BITFIELD(DATA_IND_SET);
        } else {
            value = CP2MCU_BITFIELD(DATA_DONE_SET);
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = MCU2CP_BITFIELD(DATA1_IND_SET);
        } else {
            value = CP2MCU_BITFIELD(DATA1_DONE_SET);
        }
    }

    cmu->MCU2CP_IRQ_SET = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CP2MCU_BITFIELD(DATA_IND_SET);
        } else {
            value = MCU2CP_BITFIELD(DATA_DONE_SET);
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CP2MCU_BITFIELD(DATA1_IND_SET);
        } else {
            value = MCU2CP_BITFIELD(DATA1_DONE_SET);
        }
    }

    cmu->CP2MCU_IRQ_SET = value;
#endif

    return 0;
}

int MCU2CP_FUNC_API(rx_irq_pending)(enum HAL_RMT_IPC_CHAN_T id)
{
    uint32_t value;

#ifdef CP_ROLE
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = MCU2CP_BITFIELD(DATA_IND_SET);
    } else {
        value = MCU2CP_BITFIELD(DATA1_IND_SET);
    }

    return !!(cmu->MCU2CP_IRQ_SET & value);
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CP2MCU_BITFIELD(DATA_IND_SET);
    } else {
        value = CP2MCU_BITFIELD(DATA1_IND_SET);
    }

    return !!(cmu->CP2MCU_IRQ_SET & value);
#endif
}

static void hal_mcu2cp_irq_init(uint32_t id)
{
#ifdef CP_ROLE
    if (id == HAL_RMT_IPC_CHAN_0) {
        cmu->CP2MCU_IRQ_CLR = MCU2CP_BITFIELD(DATA_DONE_CLR) | CP2MCU_BITFIELD(DATA_IND_CLR);
    } else {
        cmu->CP2MCU_IRQ_CLR = MCU2CP_BITFIELD(DATA1_DONE_CLR) | CP2MCU_BITFIELD(DATA1_IND_CLR);
    }
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        cmu->MCU2CP_IRQ_CLR = CP2MCU_BITFIELD(DATA_DONE_CLR) | MCU2CP_BITFIELD(DATA_IND_CLR);
    } else {
        cmu->MCU2CP_IRQ_CLR = CP2MCU_BITFIELD(DATA1_DONE_CLR) | MCU2CP_BITFIELD(DATA1_IND_CLR);
    }
#endif

    cmu->CP2MCU_IRQ_CLR;
    __DSB();
}

static void hal_mcu2cp_peer_tx_irq_set(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2cp_peer_irq_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2cp_local_tx_irq_clear(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2cp_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static void hal_mcu2cp_rx_irq_suspend(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2cp_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2cp_rx_irq_resume(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2cp_local_irq_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_mcu2cp_rx_done_id32(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_mcu2cp_peer_irq_set(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static int hal_mcu2cp_irq_active(uint32_t id, uint32_t type)
{
    uint32_t value;

#ifdef CP_ROLE
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = MCU2CP_BITFIELD(DATA_IND_SET);
        } else {
            value = CP2MCU_BITFIELD(DATA_DONE_SET);
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = MCU2CP_BITFIELD(DATA1_IND_SET);
        } else {
            value = CP2MCU_BITFIELD(DATA1_DONE_SET);
        }
    }

    return !!(cmu->MCU2CP_IRQ_SET & value);
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CP2MCU_BITFIELD(DATA_IND_SET);
        } else {
            value = MCU2CP_BITFIELD(DATA_DONE_SET);
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CP2MCU_BITFIELD(DATA1_IND_SET);
        } else {
            value = MCU2CP_BITFIELD(DATA1_DONE_SET);
        }
    }

    return !!(cmu->CP2MCU_IRQ_SET & value);
#endif
}

const struct HAL_RMT_IPC_CFG_T MCU2CP_CFG_NAME(MCU2CP_IPC_NAME);

static void hal_mcu2cp_rx_irq_handler(void)
{
    hal_rmt_ipc_rx_irq_handler(&MCU2CP_CFG_NAME(MCU2CP_IPC_NAME));
}

static void hal_mcu2cp_tx_irq_handler(void)
{
    hal_rmt_ipc_tx_irq_handler(&MCU2CP_CFG_NAME(MCU2CP_IPC_NAME));
}

const struct HAL_RMT_IPC_CFG_T MCU2CP_CFG_NAME(MCU2CP_IPC_NAME) = {
    .name = MCU2CP_IPC_NAME_STR,
#ifdef CP_ROLE
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)MCU_CFG_PTR_LOC,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)CP_CFG_PTR_LOC,
#else
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)CP_CFG_PTR_LOC,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)MCU_CFG_PTR_LOC,
#endif

    .wake_lock_en =
#ifdef WAKE_LOCK_ENABLE
        true,
#else
        false,
#endif
    .chan_num = MCU2CP_CHAN_QTY,
    .total_msg_num = ARRAY_SIZE(mcu2cp_send_msg),
    .chan_ctrl = &mcu2cp_chan_ctrl[0],
    .chan_cfg = &mcu2cp_chan_cfg[0],
    .send_msg_list = &mcu2cp_send_msg[0],
    .chan_msg_num = &chan_msg_num[0],

    .rx_irq_id = &rx_irq_id[0],
    .tx_irq_id = &tx_irq_id[0],

#ifdef OPENAMP_ENABLE
    .openamp_rsc_start = (uint32_t)__resource_table_start__ ,
    .openamp_rsc_end = (uint32_t)__resource_table_end__,
#endif

    .irq_init = hal_mcu2cp_irq_init,
    .peer_tx_irq_set = hal_mcu2cp_peer_tx_irq_set,
    .local_tx_irq_clear = hal_mcu2cp_local_tx_irq_clear,
    .rx_irq_suspend = hal_mcu2cp_rx_irq_suspend,
    .rx_irq_resume = hal_mcu2cp_rx_irq_resume,
    .rx_done = hal_mcu2cp_rx_done_id32,
    .irq_active = hal_mcu2cp_irq_active,
    .rx_irq_entry = hal_mcu2cp_rx_irq_handler,
    .tx_irq_entry = hal_mcu2cp_tx_irq_handler,
#ifdef CORE_SLEEP_POWER_DOWN
    .pm_notif_handler = NULL,
#endif
};

#endif
#endif
