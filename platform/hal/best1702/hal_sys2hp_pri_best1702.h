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
#ifndef __HAL_SYS2HP_PRI_BEST1702_H__
#define __HAL_SYS2HP_PRI_BEST1702_H__

#include "plat_addr_map.h"

#if defined(HP_CMU_BASE)

#include "cmsis_nvic.h"
#include "hal_location.h"
#include "hal_rmt_ipc_pri.h"
#include "hal_trace.h"
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(reg_hpcmu)

#define SYS2HP_CHAN_QTY                    (HAL_RMT_IPC_CHAN_1 + 1)

#define _SYS2HP_FUNC_API0(stem, name)      hal_ ## stem ## _ ## name
#define _SYS2HP_FUNC_API1(stem, name)      _SYS2HP_FUNC_API0(stem, name)

#define SYS2HP_FUNC_API(name)              _SYS2HP_FUNC_API1(SYS2HP_IPC_NAME, name)

#define _SYS2HP_CFG_NAME(stem)             stem ## _cfg
#define SYS2HP_CFG_NAME(stem)              _SYS2HP_CFG_NAME(stem)

#ifndef SYS2HP_CHAN_RECORD_LOC
#define SYS2HP_CHAN_RECORD_LOC             SYNC_FLAGS_LOC
#endif

static struct CMU_T * const cmu = (struct CMU_T *)SYS_CMU_BASE;
static struct HPCMU_T * const hpcmu = (struct HPCMU_T *)HP_CMU_BASE;

static const IRQn_Type rx_irq_id[SYS2HP_CHAN_QTY];
static const IRQn_Type tx_irq_id[SYS2HP_CHAN_QTY];

static const uint16_t chan_msg_num[SYS2HP_CHAN_QTY] = {
    SYS2HP_CHAN_MSG_CNT,
    RMT_IPC_DEFAULT_CHAN_MSG_CNT,
};

static struct HAL_RMT_IPC_CH_CTRL_T sys2hp_chan_ctrl[SYS2HP_CHAN_QTY];

SYS2HP_CHAN_RECORD_LOC
static struct HAL_RMT_IPC_CH_CFG_T sys2hp_chan_cfg[SYS2HP_CHAN_QTY];
SYS2HP_CHAN_RECORD_LOC
static struct HAL_RMT_IPC_MSG_T  sys2hp_send_msg[SYS2HP_CHAN_MSG_CNT + RMT_IPC_DEFAULT_CHAN_MSG_CNT];

static int hal_sys2hp_peer_irq_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

    if (type != HAL_RMT_IPC_IRQ_DATA_IND) {
        return 1;
    }

#if defined(CHIP_SUBSYS_M55C3) || defined(CHIP_SUBSYS_DSP)
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = HPCMU_HP2SYS_DATA_IND_SET;
    } else {
        value = HPCMU_HP2SYS_DATA1_IND_SET;
    }
    value <<= SYS2HP_BIT_OFFSET;

    hpcmu->HP2SYS_IRQ_SET = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_SYS2HP_DATA_IND_SET;
    } else {
        value = CMU_SYS2HP_DATA1_IND_SET;
    }
    value <<= SYS2HP_BIT_OFFSET;

    cmu->SYS2HP_IRQ_SET = value;
#endif

    return 0;
}

static int hal_sys2hp_local_irq_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#if defined(CHIP_SUBSYS_M55C3) || defined(CHIP_SUBSYS_DSP)
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2HP_DATA_IND_CLR;
        } else {
            value = HPCMU_SYS2HP_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2HP_DATA1_IND_CLR;
        } else {
            value = HPCMU_SYS2HP_DATA1_DONE_CLR;
        }
    }
    value <<= SYS2HP_BIT_OFFSET;

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        cmu->SYS2HP_IRQ_CLR = value;
        // Flush the clear operation immediately
        __DMB();
        cmu->SYS2HP_IRQ_CLR;
    } else {
        hpcmu->HP2SYS_IRQ_CLR = value;
        __DMB();
        hpcmu->HP2SYS_IRQ_CLR;
    }
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = HPCMU_HP2SYS_DATA_IND_CLR;
        } else {
            value = CMU_HP2SYS_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = HPCMU_HP2SYS_DATA1_IND_CLR;
        } else {
            value = CMU_HP2SYS_DATA1_DONE_CLR;
        }
    }
    value <<= SYS2HP_BIT_OFFSET;

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        hpcmu->HP2SYS_IRQ_CLR = value;
        // Flush the clear operation immediately
        __DMB();
        hpcmu->HP2SYS_IRQ_CLR;
    } else {
        cmu->SYS2HP_IRQ_CLR = value;
        __DMB();
        cmu->SYS2HP_IRQ_CLR;
    }
#endif
    __DMB();

    return 0;
}

static int hal_sys2hp_local_irq_mask_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;
    //if(id == 0)
       // TRACE(0, "%s, %d, %d", __func__, id, type);
#if defined(CHIP_SUBSYS_M55C3) || defined(CHIP_SUBSYS_DSP)
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = HPCMU_SYS2HP_DATA_MSK_SET;
        } else {
            value = HPCMU_HP2SYS_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = HPCMU_SYS2HP_DATA1_MSK_SET;
        } else {
            value = HPCMU_HP2SYS_DATA1_MSK_SET;
        }
    }
    value <<= SYS2HP_BIT_OFFSET;

    hpcmu->HP2SYS_MASK_SET = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_HP2SYS_DATA_MSK_SET;
        } else {
            value = CMU_SYS2HP_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_HP2SYS_DATA1_MSK_SET;
        } else {
            value = CMU_SYS2HP_DATA1_MSK_SET;
        }
    }
    value <<= SYS2HP_BIT_OFFSET;

    cmu->SYS2HP_MASK_SET = value;
#endif

    return 0;
}

static int hal_sys2hp_local_irq_mask_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;
    //if(id == 0)
        //TRACE(0, "%s, %d, %d", __func__, id, type);

#if defined(CHIP_SUBSYS_M55C3) || defined(CHIP_SUBSYS_DSP)
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = HPCMU_SYS2HP_DATA_MSK_CLR;
        } else {
            value = HPCMU_HP2SYS_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = HPCMU_SYS2HP_DATA1_MSK_CLR;
        } else {
            value = HPCMU_HP2SYS_DATA1_MSK_CLR;
        }
    }
    value <<= SYS2HP_BIT_OFFSET;

    hpcmu->HP2SYS_MASK_CLR = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_HP2SYS_DATA_MSK_CLR;
        } else {
            value = CMU_SYS2HP_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_HP2SYS_DATA1_MSK_CLR;
        } else {
            value = CMU_SYS2HP_DATA1_MSK_CLR;
        }
    }
    value <<= SYS2HP_BIT_OFFSET;

    cmu->SYS2HP_MASK_CLR = value;
    cmu->SYS2HP_MASK_CLR;
    __DSB();
#endif

    return 0;
}

int SYS2HP_FUNC_API(rx_irq_pending)(enum HAL_RMT_IPC_CHAN_T id)
{
    uint32_t value;

#if defined(CHIP_SUBSYS_M55C3) || defined(CHIP_SUBSYS_DSP)
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = HPCMU_SYS2HP_DATA_INTR;
    } else {
        value = HPCMU_SYS2HP_DATA1_INTR;
    }
    value <<= SYS2HP_BIT_OFFSET;

    return !!(hpcmu->HP2SYS_IRQ_RX_STATUS & value);
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_HP2SYS_DATA_INTR;
    } else {
        value = CMU_HP2SYS_DATA1_INTR;
    }
    value <<= SYS2HP_BIT_OFFSET;

    return !!(cmu->SYS2HP_IRQ_RX_STATUS & value);
#endif
}

static void hal_sys2hp_irq_init(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;
    uint32_t value;

#if defined(CHIP_SUBSYS_M55C3) || defined(CHIP_SUBSYS_DSP)
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = HPCMU_SYS2HP_DATA_DONE_CLR | HPCMU_HP2SYS_DATA_IND_CLR;
    } else {
        value = HPCMU_SYS2HP_DATA1_DONE_CLR | HPCMU_HP2SYS_DATA1_IND_CLR;
    }
    value <<= SYS2HP_BIT_OFFSET;

    hpcmu->HP2SYS_IRQ_CLR = value;
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        value = CMU_HP2SYS_DATA_DONE_CLR | CMU_SYS2HP_DATA_IND_CLR;
    } else {
        value = CMU_HP2SYS_DATA1_DONE_CLR | CMU_SYS2HP_DATA1_IND_CLR;
    }
    value <<= SYS2HP_BIT_OFFSET;

    cmu->SYS2HP_IRQ_CLR = value;
    cmu->SYS2HP_IRQ_CLR;
    __DSB();
#endif

    hal_sys2hp_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
    hal_sys2hp_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static void hal_sys2hp_peer_tx_irq_set(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2hp_peer_irq_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_sys2hp_local_tx_irq_clear(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2hp_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_DONE);
}

static void hal_sys2hp_rx_irq_suspend(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2hp_local_irq_mask_clear(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_sys2hp_rx_irq_resume(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2hp_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static void hal_sys2hp_rx_done_id32(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

    hal_sys2hp_local_irq_clear(id, HAL_RMT_IPC_IRQ_DATA_IND);
    hal_sys2hp_local_irq_mask_set(id, HAL_RMT_IPC_IRQ_DATA_IND);
}

static int hal_sys2hp_irq_active(uint32_t id32, uint32_t type)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;
    uint32_t value;

#if defined(CHIP_SUBSYS_M55C3) || defined(CHIP_SUBSYS_DSP)
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = HPCMU_SYS2HP_DATA_INTR_MSK;
        } else {
            value = HPCMU_HP2SYS_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = HPCMU_SYS2HP_DATA1_INTR_MSK;
        } else {
            value = HPCMU_HP2SYS_DATA1_INTR_MSK;
        }
    }
    value <<= SYS2HP_BIT_OFFSET;

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        return !!(hpcmu->HP2SYS_IRQ_RX_STATUS & value);
    } else {
        return !!(hpcmu->HP2SYS_IRQ_TX_STATUS & value);
    }
#else
    if (id == HAL_RMT_IPC_CHAN_0) {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_HP2SYS_DATA_INTR_MSK;
        } else {
            value = CMU_SYS2HP_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            value = CMU_HP2SYS_DATA1_INTR_MSK;
        } else {
            value = CMU_SYS2HP_DATA1_INTR_MSK;
        }
    }
    value <<= SYS2HP_BIT_OFFSET;

    if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
        return !!(cmu->SYS2HP_IRQ_RX_STATUS & value);
    } else {
        return !!(cmu->SYS2HP_IRQ_TX_STATUS & value);
    }
#endif
}

#if defined(CHIP_SUBSYS_M55C3) || defined(CHIP_SUBSYS_DSP)
SYS2HP_CFG_QUAL
#endif
const struct HAL_RMT_IPC_CFG_T SYS2HP_CFG_NAME(SYS2HP_IPC_NAME);

static void hal_sys2hp_rx_irq_handler(void)
{
    hal_rmt_ipc_rx_irq_handler(&SYS2HP_CFG_NAME(SYS2HP_IPC_NAME));
}

static void hal_sys2hp_tx_irq_handler(void)
{
    hal_rmt_ipc_tx_irq_handler(&SYS2HP_CFG_NAME(SYS2HP_IPC_NAME));
}

const struct HAL_RMT_IPC_CFG_T SYS2HP_CFG_NAME(SYS2HP_IPC_NAME) = {
    .name = SYS2HP_IPC_NAME_STR,
#if defined(CHIP_SUBSYS_M55C3) || defined(CHIP_SUBSYS_DSP)
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)SYS_CFG_PTR_LOC,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)HP_CFG_PTR_LOC,
#else
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)HP_CFG_PTR_LOC,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)SYS_CFG_PTR_LOC,
#endif

    .wake_lock_en =
#ifdef WAKE_LOCK_ENABLE
        true,
#else
        false,
#endif
    .chan_num = SYS2HP_CHAN_QTY,
    .total_msg_num = ARRAY_SIZE(sys2hp_send_msg),
    .chan_ctrl = &sys2hp_chan_ctrl[0],
    .chan_cfg = &sys2hp_chan_cfg[0],
    .send_msg_list = &sys2hp_send_msg[0],
    .chan_msg_num = &chan_msg_num[0],

    .rx_irq_id = &rx_irq_id[0],
    .tx_irq_id = &tx_irq_id[0],

#ifdef OPENAMP_ENABLE
    .openamp_rsc_start = (uint32_t)__resource_table_start__ ,
    .openamp_rsc_end = (uint32_t)__resource_table_end__,
#endif

    .irq_init = hal_sys2hp_irq_init,
    .peer_tx_irq_set = hal_sys2hp_peer_tx_irq_set,
    .local_tx_irq_clear = hal_sys2hp_local_tx_irq_clear,
    .rx_irq_suspend = hal_sys2hp_rx_irq_suspend,
    .rx_irq_resume = hal_sys2hp_rx_irq_resume,
    .rx_done = hal_sys2hp_rx_done_id32,
    .irq_active = hal_sys2hp_irq_active,
    .rx_irq_entry = hal_sys2hp_rx_irq_handler,
    .tx_irq_entry = hal_sys2hp_tx_irq_handler,
#ifdef CORE_SLEEP_POWER_DOWN
    // Already restored in cmu
    .pm_notif_handler = NULL,
#endif
};
#endif

#endif
