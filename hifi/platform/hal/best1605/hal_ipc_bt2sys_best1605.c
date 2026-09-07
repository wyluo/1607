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
#include "cmsis_nvic.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include <string.h>
#include CHIP_SPECIFIC_HDR(hal_ipc_bt2sys)
#include CHIP_SPECIFIC_HDR(reg_btcmu)
#include CHIP_SPECIFIC_HDR(reg_cmu)

static bool bt2sys_chan_opened[HAL_IPC_SUB_ID_QTY] = { false, false,  };

static const IRQn_Type bt2sys_rx_irq_id[HAL_IPC_SUB_ID_QTY] = {
#ifdef CHIP_SUBSYS_DSP
    BTC2SYS_DATA_IRQn,
    BTC2SYS_DATA1_IRQn,
#else
    ISDATA_IRQn,
    ISDATA1_IRQn,
#endif
};

static const IRQn_Type bt2sys_tx_irq_id[HAL_IPC_SUB_ID_QTY] = {
#ifdef CHIP_SUBSYS_DSP
    SYS2BTC_DATA_IRQn,
    SYS2BTC_DATA1_IRQn,
#else
    ISDONE_IRQn,
    ISDONE1_IRQn,
#endif
};

static struct HAL_IPC_IRQ_CB_T bt2sys_irq_handler[HAL_IPC_SUB_ID_QTY] = {{NULL,}};
static void * bt2sys_ctx[HAL_IPC_SUB_ID_QTY] = {NULL,};

static struct CMU_T * const POSSIBLY_UNUSED syscmu = (struct CMU_T *)CMU_BASE;
static struct BTCMU_T * const POSSIBLY_UNUSED btcmu = (struct BTCMU_T *)BT_CMU_BASE;


int hal_ipc_bt2sys_peer_irq_set(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

    if (type != HAL_IPC_IRQ_DATA_IND) {
        return 1;
    }

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        value = CMU_SYS2BTC_DATA_IND_SET;
    } else {
        value = CMU_SYS2BTC_DATA1_IND_SET;
    }

    syscmu->ISIRQ_SET = value;

#else
    if (id == HAL_IPC_SUB_ID_0) {
        value = BT_CMU_BTC2SYS_DATA_IND_SET;
    } else {
        value = BT_CMU_BTC2SYS_DATA1_IND_SET;
    }

    btcmu->ISIRQ_SET = value;
#endif

    return 0;
}

int hal_ipc_bt2sys_local_irq_clear(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;
    uint32_t lock;

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = BT_CMU_BTC2SYS_DATA_IND_CLR;
        } else {
            value = CMU_BTC2SYS_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = BT_CMU_BTC2SYS_DATA1_IND_CLR;
        } else {
            value = CMU_BTC2SYS_DATA1_DONE_CLR;
        }
    }

    if (type == HAL_IPC_IRQ_DATA_IND) {
        lock = int_lock_global();
        btcmu->ISIRQ_CLR = value;
        // Flush the clear operation immediately
        btcmu->ISIRQ_CLR;
        int_unlock_global(lock);
    } else {
        syscmu->ISIRQ_CLR = value;
    }
#else
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTC_DATA_IND_CLR;
        } else {
            value = BT_CMU_SYS2BTC_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTC_DATA1_IND_CLR;
        } else {
            value = BT_CMU_SYS2BTC_DATA1_DONE_CLR;
        }
    }

    if (type == HAL_IPC_IRQ_DATA_IND) {
        lock = int_lock_global();
        syscmu->ISIRQ_CLR = value;
        // Flush the clear operation immediately
        syscmu->ISIRQ_CLR;
        int_unlock_global(lock);
    } else {
        btcmu->ISIRQ_CLR = value;
    }
#endif

    return 0;
}


int hal_ipc_bt2sys_local_irq_mask_set(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_BTC2SYS_DATA_MSK_SET;
        } else {
            value = CMU_SYS2BTC_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_BTC2SYS_DATA1_MSK_SET;
        } else {
            value = CMU_SYS2BTC_DATA1_MSK_SET;
        }
    }

    syscmu->ISIRQ_SET = value;
#else
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = BT_CMU_SYS2BTC_DATA_MSK_SET;
        } else {
            value = BT_CMU_BTC2SYS_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = BT_CMU_SYS2BTC_DATA1_MSK_SET;
        } else {
            value = BT_CMU_BTC2SYS_DATA1_MSK_SET;
        }
    }

    btcmu->BT2MCUIRQ_SET = value;
#endif

    return 0;
}

int hal_ipc_bt2sys_local_irq_mask_clear(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_BTC2SYS_DATA_MSK_CLR;
        } else {
            value = CMU_SYS2BTC_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_BTC2SYS_DATA1_MSK_CLR;
        } else {
            value = CMU_SYS2BTC_DATA1_MSK_CLR;
        }
    }

    syscmu->ISIRQ_CLR = value;
#else
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = BT_CMU_SYS2BTC_DATA_MSK_CLR;
        } else {
            value = BT_CMU_BTC2SYS_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = BT_CMU_SYS2BTC_DATA1_MSK_CLR;
        } else {
            value = BT_CMU_BTC2SYS_DATA1_MSK_CLR;
        }
    }

    btcmu->ISIRQ_CLR = value;
#endif

    return 0;
}

int hal_ipc_bt2sys_irq_active(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_BTC2SYS_DATA_INTR_MSK;
        } else {
            value = CMU_SYS2BTC_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_BTC2SYS_DATA1_INTR_MSK;
        } else {
            value = CMU_SYS2BTC_DATA1_INTR_MSK;
        }
    }

    return !!(syscmu->ISIRQ_SET & value);
#else
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = BT_CMU_SYS2BTC_DATA_INTR_MSK;
        } else {
            value = BT_CMU_BTC2SYS_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = BT_CMU_SYS2BTC_DATA1_INTR_MSK;
        } else {
            value = BT_CMU_BTC2SYS_DATA1_INTR_MSK;
        }
    }

    return !!(btcmu->BT2MCUIRQ_SET & value);
#endif
}


int hal_ipc_bt2sys_rx_irq_pending(enum HAL_IPC_SUB_ID_T id)
{
    return 0;
}

int hal_ipc_bt2sys_start_recv(enum HAL_IPC_SUB_ID_T id)
{
    if (id >= HAL_IPC_SUB_ID_QTY) {
        return 1;
    }

    NVIC_ClearPendingIRQ(bt2sys_rx_irq_id[id]);
    NVIC_EnableIRQ(bt2sys_rx_irq_id[id]);

    return 0;
}


int hal_ipc_bt2sys_stop_recv(enum HAL_IPC_SUB_ID_T id)
{
    if (id >= HAL_IPC_SUB_ID_QTY) {
        return 1;
    }

    NVIC_DisableIRQ(bt2sys_rx_irq_id[id]);

    return 0;
}

static void hal_ipc_bt2sys_rx_irq_handler(void)
{
    int id = 0;
    bool manual_handler = false;

    for (id = HAL_IPC_SUB_ID_0; id < HAL_IPC_SUB_ID_QTY; id++) {
        if (bt2sys_irq_handler[id].manual_rx_handler){
            TRACE_HAL_IPC_D("%s manual", __func__);
            bt2sys_irq_handler[id].manual_rx_handler(bt2sys_ctx[id]);
            manual_handler = true;
        }
    }

    if (!manual_handler){
        for (id = HAL_IPC_SUB_ID_0; id < HAL_IPC_SUB_ID_QTY; id++) {
            if (hal_ipc_bt2sys_irq_active(id, HAL_IPC_IRQ_DATA_IND)) {
                TRACE_HAL_IPC_D("%s %d", __func__, id);
                hal_ipc_bt2sys_local_irq_mask_clear(id, HAL_IPC_IRQ_DATA_IND);
                if (bt2sys_irq_handler[id].rx_handler){
                    bt2sys_irq_handler[id].rx_handler(HAL_IPC_CORE_BT_SYS, id);
                }
                hal_ipc_bt2sys_local_irq_clear(id, HAL_IPC_IRQ_DATA_IND);
                hal_ipc_bt2sys_local_irq_mask_set(id, HAL_IPC_IRQ_DATA_IND);
            }
        }
    }
}

static void hal_ipc_bt2sys_tx_irq_handler(void)
{
    int id = 0;
    bool manual_handler = false;

    for (id = HAL_IPC_SUB_ID_0; id < HAL_IPC_SUB_ID_QTY; id++) {
        if (bt2sys_irq_handler[id].manual_tx_handler){
            TRACE_HAL_IPC_D("%s manual", __func__);
            bt2sys_irq_handler[id].manual_tx_handler(bt2sys_ctx[id]);
            manual_handler = true;
        }
    }

    if (!manual_handler){
        for (id = HAL_IPC_SUB_ID_0; id < HAL_IPC_SUB_ID_QTY; id++) {
            if (hal_ipc_bt2sys_irq_active(id, HAL_IPC_IRQ_DATA_DONE)) {
                TRACE_HAL_IPC_D("%s %d", __func__, id);
                hal_ipc_bt2sys_local_irq_clear(id, HAL_IPC_IRQ_DATA_DONE);
                if (bt2sys_irq_handler[id].tx_handler){
                    bt2sys_irq_handler[id].tx_handler(HAL_IPC_CORE_BT_SYS, id);
                }
            }
        }
    }
}

int hal_ipc_bt2sys_open(void*ctx, enum HAL_IPC_SUB_ID_T id, struct HAL_IPC_IRQ_CB_T irq_cb)
{
    if (id >= HAL_IPC_SUB_ID_QTY) {
        return 1;
    }

    bt2sys_irq_handler[id] = irq_cb;

    if (!bt2sys_chan_opened[id]) {
        bt2sys_ctx[id] = ctx;
        // Stop IRQs by default
        NVIC_DisableIRQ(bt2sys_rx_irq_id[id]);
        NVIC_DisableIRQ(bt2sys_tx_irq_id[id]);

        NVIC_SetVector(bt2sys_rx_irq_id[id], (uint32_t)hal_ipc_bt2sys_rx_irq_handler);
        NVIC_SetPriority(bt2sys_rx_irq_id[id], IRQ_PRIORITY_NORMAL);

        NVIC_SetVector(bt2sys_tx_irq_id[id], (uint32_t)hal_ipc_bt2sys_tx_irq_handler);
        NVIC_SetPriority(bt2sys_tx_irq_id[id], IRQ_PRIORITY_NORMAL);

        hal_ipc_bt2sys_local_irq_mask_set(id, HAL_IPC_IRQ_DATA_IND);
        hal_ipc_bt2sys_local_irq_mask_set(id, HAL_IPC_IRQ_DATA_DONE);

#ifdef CHIP_SUBSYS_DSP
        if (id == HAL_IPC_SUB_ID_0) {
            syscmu->ISIRQ_CLR = CMU_BTC2SYS_DATA_DONE_CLR | CMU_SYS2BTC_DATA_IND_CLR;
        } else {
            syscmu->ISIRQ_CLR = CMU_BTC2SYS_DATA1_DONE_CLR | CMU_SYS2BTC_DATA1_IND_CLR;
        }
#else
        if (id == HAL_IPC_SUB_ID_0) {
            btcmu->ISIRQ_CLR = BT_CMU_SYS2BTC_DATA_DONE_CLR | BT_CMU_BTC2SYS_DATA_IND_CLR;
        } else {
            btcmu->ISIRQ_CLR = BT_CMU_SYS2BTC_DATA1_DONE_CLR | BT_CMU_BTC2SYS_DATA1_IND_CLR;
        }
#endif
        // Enable TX IRQ
        NVIC_ClearPendingIRQ(bt2sys_tx_irq_id[id]);
        NVIC_EnableIRQ(bt2sys_tx_irq_id[id]);
    }

    bt2sys_chan_opened[id] = true;

    return 0;
}

int hal_ipc_bt2sys_close(enum HAL_IPC_SUB_ID_T id)
{
    if (id >= HAL_IPC_SUB_ID_QTY) {
        return 1;
    }

    bt2sys_chan_opened[id] = false;
    bt2sys_irq_handler[id].manual_rx_handler = NULL;
    bt2sys_irq_handler[id].manual_tx_handler = NULL;
    bt2sys_irq_handler[id].rx_handler = NULL;
    bt2sys_irq_handler[id].tx_handler = NULL;

    // Stop IRQs by default
    NVIC_DisableIRQ(bt2sys_rx_irq_id[id]);
    NVIC_DisableIRQ(bt2sys_tx_irq_id[id]);
    return 0;
}

