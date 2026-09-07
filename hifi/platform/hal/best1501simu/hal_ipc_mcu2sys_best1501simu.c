/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include CHIP_SPECIFIC_HDR(hal_ipc_mcu2sys)
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(reg_syscmu)

//base 40000000
// MCU-CMU BTH2SYS_IRQ_SET 134H
#define CMU_SYS2BTH_DATA_DONE_SET            (1 << 0)
#define CMU_SYS2BTH_DATA1_DONE_SET           (1 << 1)
#define CMU_BTH2SYS_DATA_IND_SET             (1 << 2)
#define CMU_BTH2SYS_DATA1_IND_SET            (1 << 3)
#define CMU_SYS2BTH_DATA_MSK_SET             (1 << 4)
#define CMU_SYS2BTH_DATA1_MSK_SET            (1 << 5)
#define CMU_BTH2SYS_DATA_MSK_SET             (1 << 6)
#define CMU_BTH2SYS_DATA1_MSK_SET            (1 << 7)
#define CMU_SYS_ALLIRQ_MSK_SET               (1 << 8)


// MCU-CMU BTH2SYS_IRQ_CLR 134H
#define CMU_SYS2BTH_DATA_DONE_CLR            (1 << 0)
#define CMU_SYS2BTH_DATA1_DONE_CLR           (1 << 1)
#define CMU_BTH2SYS_DATA_IND_CLR             (1 << 2)
#define CMU_BTH2SYS_DATA1_IND_CLR            (1 << 3)
#define CMU_SYS2BTH_DATA_MSK_CLR             (1 << 4)
#define CMU_SYS2BTH_DATA1_MSK_CLR            (1 << 5)
#define CMU_BTH2SYS_DATA_MSK_CLR             (1 << 6)
#define CMU_BTH2SYS_DATA1_MSK_CLR            (1 << 7)
#define CMU_SYS_ALLIRQ_MSK_CLR               (1 << 8)

#define CMU_SYS2BTH_DATA_INTR_MSK            (1 << 13)
#define CMU_SYS2BTH_DATA1_INTR_MSK           (1 << 14)
#define CMU_BTH2SYS_DATA_INTR_MSK            (1 << 15)
#define CMU_BTH2SYS_DATA1_INTR_MSK           (1 << 16)

//base 50000000
// SYS-CMU BTH2SYS_IRQ_SET a0H
#define SYSCMU_BTH2SYS_DATA_DONE_SET            (1 << 0)
#define SYSCMU_BTH2SYS_DATA1_DONE_SET           (1 << 1)
#define SYSCMU_SYS2BTH_DATA_IND_SET             (1 << 2)
#define SYSCMU_SYS2BTH_DATA1_IND_SET            (1 << 3)
#define SYSCMU_BTH_ALLIRQ_MSK_SET               (1 << 4)
#define SYSCMU_BTH2SYS_DATA_MSK_SET             (1 << 13)
#define SYSCMU_BTH2SYS_DATA1_MSK_SET            (1 << 14)
#define SYSCMU_SYS2BTH_DATA_MSK_SET             (1 << 15)
#define SYSCMU_SYS2BTH_DATA1_MSK_SET            (1 << 16)


// SYS-CMU BTH2SYS_IRQ_CLR a4H
#define SYSCMU_BTH2SYS_DATA_DONE_CLR            (1 << 0)
#define SYSCMU_BTH2SYS_DATA1_DONE_CLR           (1 << 1)
#define SYSCMU_SYS2BTH_DATA_IND_CLR             (1 << 2)
#define SYSCMU_SYS2BTH_DATA1_IND_CLR            (1 << 3)
#define SYSCMU_BTH_ALLIRQ_MSK_CLR               (1 << 4)
#define SYSCMU_BTH2SYS_DATA_MSK_CLR             (1 << 13)
#define SYSCMU_BTH2SYS_DATA1_MSK_CLR            (1 << 14)
#define SYSCMU_SYS2BTH_DATA_MSK_CLR             (1 << 15)
#define SYSCMU_SYS2BTH_DATA1_MSK_CLR            (1 << 16)

#define SYSCMU_BTH2SYS_DATA_INTR_MSK            (1 << 21)
#define SYSCMU_BTH2SYS_DATA1_INTR_MSK           (1 << 22)
#define SYSCMU_SYS2BTH_DATA_INTR_MSK            (1 << 23)
#define SYSCMU_SYS2BTH_DATA1_INTR_MSK           (1 << 24)

static bool mcu2sys_chan_opened[HAL_IPC_SUB_ID_QTY] = { false, false, };

static const IRQn_Type mcu2sys_rx_irq_id[HAL_IPC_SUB_ID_QTY] = {
#ifdef CHIP_SUBSYS_DSP
    BTH2SYS_DATA_IRQn,
    BTH2SYS_DATA1_IRQn,
#else
    SYS2BTH_DATA_IRQn,
    SYS2BTH_DATA1_IRQn,
#endif
};

static const IRQn_Type mcu2sys_tx_irq_id[HAL_IPC_SUB_ID_QTY] = {
#ifdef CHIP_SUBSYS_DSP
    SYS2BTH_DATA_IRQn,
    SYS2BTH_DATA1_IRQn,
#else
    BTH2SYS_DATA_IRQn,
    BTH2SYS_DATA1_IRQn,
#endif
};

static struct HAL_IPC_IRQ_CB_T mcu2sys_irq_handler[HAL_IPC_SUB_ID_QTY] = {{NULL,}};
static void * mcu2sys_ctx[HAL_IPC_SUB_ID_QTY] = {NULL,};

static struct CMU_T * const mcucmu = (struct CMU_T *)BTH_CMU_BASE;
static struct SYSCMU_T * const syscmu = (struct SYSCMU_T *)DSP_CMU_BASE;

int hal_ipc_mcu2sys_peer_irq_set(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

    if (type != HAL_IPC_IRQ_DATA_IND) {
        return 1;
    }

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        value = SYSCMU_SYS2BTH_DATA_IND_SET;
    } else {
        value = SYSCMU_SYS2BTH_DATA1_IND_SET;
    }

    syscmu->SYS2MCU_IRQ_SET = value;

#else
    if (id == HAL_IPC_SUB_ID_0) {
        value = CMU_BTH2SYS_DATA_IND_SET;
    } else {
        value = CMU_BTH2SYS_DATA1_IND_SET;
    }

    mcucmu->MCU2SYS_IRQ_SET = value;
#endif
    return 0;
}

int hal_ipc_mcu2sys_local_irq_clear(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;
    uint32_t lock;

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_BTH2SYS_DATA_IND_CLR;
        } else {
            value = SYSCMU_BTH2SYS_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_BTH2SYS_DATA1_IND_CLR;
        } else {
            value = SYSCMU_BTH2SYS_DATA1_DONE_CLR;
        }
    }

    if (type == HAL_IPC_IRQ_DATA_IND) {
        lock = int_lock_global();
        mcucmu->MCU2SYS_IRQ_CLR = value;
        // Flush the clear operation immediately
        mcucmu->MCU2SYS_IRQ_CLR;
        int_unlock_global(lock);
    } else {
        syscmu->SYS2MCU_IRQ_CLR = value;
    }
#else
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = SYSCMU_SYS2BTH_DATA_IND_CLR;
        } else {
            value = CMU_SYS2BTH_DATA_DONE_CLR;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = SYSCMU_SYS2BTH_DATA1_IND_CLR;
        } else {
            value = CMU_SYS2BTH_DATA1_DONE_CLR;
        }
    }

    if (type == HAL_IPC_IRQ_DATA_IND) {
        lock = int_lock_global();
        syscmu->SYS2MCU_IRQ_CLR = value;
        // Flush the clear operation immediately
        syscmu->SYS2MCU_IRQ_CLR;
        int_unlock_global(lock);
    } else {
        mcucmu->MCU2SYS_IRQ_CLR = value;
    }
#endif

    return 0;
}


int hal_ipc_mcu2sys_local_irq_mask_set(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = SYSCMU_BTH2SYS_DATA_MSK_SET;
        } else {
            value = SYSCMU_SYS2BTH_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = SYSCMU_BTH2SYS_DATA1_MSK_SET;
        } else {
            value = SYSCMU_SYS2BTH_DATA1_MSK_SET;
        }
    }

    syscmu->SYS2MCU_IRQ_SET = value;
#else
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTH_DATA_MSK_SET;
        } else {
            value = CMU_BTH2SYS_DATA_MSK_SET;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTH_DATA1_MSK_SET;
        } else {
            value = CMU_BTH2SYS_DATA1_MSK_SET;
        }
    }

    mcucmu->MCU2SYS_IRQ_SET = value;
#endif

    return 0;
}

int hal_ipc_mcu2sys_local_irq_mask_clear(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = SYSCMU_BTH2SYS_DATA_MSK_CLR;
        } else {
            value = SYSCMU_SYS2BTH_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = SYSCMU_BTH2SYS_DATA1_MSK_CLR;
        } else {
            value = SYSCMU_SYS2BTH_DATA1_MSK_CLR;
        }
    }

    syscmu->SYS2MCU_IRQ_CLR = value;
#else
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTH_DATA_MSK_CLR;
        } else {
            value = CMU_BTH2SYS_DATA_MSK_CLR;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTH_DATA1_MSK_CLR;
        } else {
            value = CMU_BTH2SYS_DATA1_MSK_CLR;
        }
    }

    mcucmu->MCU2SYS_IRQ_CLR = value;
#endif

    return 0;
}

int hal_ipc_mcu2sys_irq_active(enum HAL_IPC_SUB_ID_T id, enum HAL_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

    if (!mcu2sys_chan_opened[id]){
        return 0;
    }

#ifdef CHIP_SUBSYS_DSP
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = SYSCMU_BTH2SYS_DATA_INTR_MSK;
        } else {
            value = SYSCMU_SYS2BTH_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = SYSCMU_BTH2SYS_DATA1_INTR_MSK;
        } else {
            value = SYSCMU_SYS2BTH_DATA1_INTR_MSK;
        }
    }

    return !!(syscmu->SYS2MCU_IRQ_SET & value);
#else
    if (id == HAL_IPC_SUB_ID_0) {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTH_DATA_INTR_MSK;
        } else {
            value = CMU_BTH2SYS_DATA_INTR_MSK;
        }
    } else {
        if (type == HAL_IPC_IRQ_DATA_IND) {
            value = CMU_SYS2BTH_DATA1_INTR_MSK;
        } else {
            value = CMU_BTH2SYS_DATA1_INTR_MSK;
        }
    }

    return !!(mcucmu->MCU2SYS_IRQ_SET & value);
#endif
}


int hal_ipc_mcu2sys_rx_irq_pending(enum HAL_IPC_SUB_ID_T id)
{
    return 0;
}

int hal_ipc_mcu2sys_start_recv(enum HAL_IPC_SUB_ID_T id)
{
    if (id >= HAL_IPC_SUB_ID_QTY) {
        return 1;
    }

    NVIC_ClearPendingIRQ(mcu2sys_rx_irq_id[id]);
    NVIC_EnableIRQ(mcu2sys_rx_irq_id[id]);

    return 0;
}


int hal_ipc_mcu2sys_stop_recv(enum HAL_IPC_SUB_ID_T id)
{
    if (id >= HAL_IPC_SUB_ID_QTY) {
        return 1;
    }

    NVIC_DisableIRQ(mcu2sys_rx_irq_id[id]);

    return 0;
}

static void hal_ipc_mcu2sys_rx_irq_handler(void)
{
    int id = 0;
    bool manual_handler = false;

    for (id = HAL_IPC_SUB_ID_0; id < HAL_IPC_SUB_ID_QTY; id++) {
        if (mcu2sys_irq_handler[id].manual_rx_handler){
            TRACE_HAL_IPC_D("%s manual", __func__);
            mcu2sys_irq_handler[id].manual_rx_handler(mcu2sys_ctx[id]);
            manual_handler = true;
        }
    }

    if (!manual_handler){
        for (id = HAL_IPC_SUB_ID_0; id < HAL_IPC_SUB_ID_QTY; id++) {
            if (hal_ipc_mcu2sys_irq_active(id, HAL_IPC_IRQ_DATA_IND)) {
                TRACE_HAL_IPC_D("%s %d", __func__, id);
                hal_ipc_mcu2sys_local_irq_mask_clear(id, HAL_IPC_IRQ_DATA_IND);
                if (mcu2sys_irq_handler[id].rx_handler){
                    mcu2sys_irq_handler[id].rx_handler(HAL_IPC_CORE_AP_SYS, id);
                }
                hal_ipc_mcu2sys_local_irq_clear(id, HAL_IPC_IRQ_DATA_IND);
                hal_ipc_mcu2sys_local_irq_mask_set(id, HAL_IPC_IRQ_DATA_IND);
            }
        }
    }
}

static void hal_ipc_mcu2sys_tx_irq_handler(void)
{
    int id = 0;
    bool manual_handler = false;

    for (id = HAL_IPC_SUB_ID_0; id < HAL_IPC_SUB_ID_QTY; id++) {
        if (mcu2sys_irq_handler[id].manual_tx_handler){
            TRACE_HAL_IPC_D("%s manual", __func__);
            mcu2sys_irq_handler[id].manual_tx_handler(mcu2sys_ctx[id]);
            manual_handler = true;
        }
    }

    if (!manual_handler){
        for (id = HAL_IPC_SUB_ID_0; id < HAL_IPC_SUB_ID_QTY; id++) {
            if (hal_ipc_mcu2sys_irq_active(id, HAL_IPC_IRQ_DATA_DONE)) {
                TRACE_HAL_IPC_D("%s %d", __func__, id);
                hal_ipc_mcu2sys_local_irq_clear(id, HAL_IPC_IRQ_DATA_DONE);
                if (mcu2sys_irq_handler[id].tx_handler){
                    mcu2sys_irq_handler[id].tx_handler(HAL_IPC_CORE_AP_SYS, id);
                }
            }
        }
    }
}

int hal_ipc_mcu2sys_open(void*ctx, enum HAL_IPC_SUB_ID_T id, struct HAL_IPC_IRQ_CB_T irq_cb)
{
    if (id >= HAL_IPC_SUB_ID_QTY) {
        return 1;
    }
    TRACE_HAL_IPC_I("%s id:%d", __func__, id);
    mcu2sys_irq_handler[id] = irq_cb;

    if (!mcu2sys_chan_opened[id]) {
        mcu2sys_ctx[id] = ctx;
        // Stop IRQs by default
        NVIC_DisableIRQ(mcu2sys_rx_irq_id[id]);
        NVIC_DisableIRQ(mcu2sys_tx_irq_id[id]);

        NVIC_SetVector(mcu2sys_rx_irq_id[id], (uint32_t)hal_ipc_mcu2sys_rx_irq_handler);
        NVIC_SetPriority(mcu2sys_rx_irq_id[id], IRQ_PRIORITY_NORMAL);

        NVIC_SetVector(mcu2sys_tx_irq_id[id], (uint32_t)hal_ipc_mcu2sys_tx_irq_handler);
        NVIC_SetPriority(mcu2sys_tx_irq_id[id], IRQ_PRIORITY_NORMAL);

        hal_ipc_mcu2sys_local_irq_mask_set(id, HAL_IPC_IRQ_DATA_IND);
        hal_ipc_mcu2sys_local_irq_mask_set(id, HAL_IPC_IRQ_DATA_DONE);

#ifdef CHIP_SUBSYS_DSP
        if (id == HAL_IPC_SUB_ID_0) {
            syscmu->SYS2MCU_IRQ_CLR = SYSCMU_BTH2SYS_DATA_DONE_CLR | SYSCMU_SYS2BTH_DATA_IND_CLR;
        } else {
            syscmu->SYS2MCU_IRQ_CLR = SYSCMU_BTH2SYS_DATA1_DONE_CLR | SYSCMU_SYS2BTH_DATA1_IND_CLR;
        }
#else
        if (id == HAL_IPC_SUB_ID_0) {
            mcucmu->MCU2SYS_IRQ_CLR = CMU_SYS2BTH_DATA_DONE_CLR | CMU_BTH2SYS_DATA_IND_CLR;
        } else {
            mcucmu->MCU2SYS_IRQ_CLR = CMU_SYS2BTH_DATA1_DONE_CLR | CMU_BTH2SYS_DATA1_IND_CLR;
        }
#endif
        // Enable TX IRQ
        NVIC_ClearPendingIRQ(mcu2sys_tx_irq_id[id]);
        NVIC_EnableIRQ(mcu2sys_tx_irq_id[id]);
    }

    mcu2sys_chan_opened[id] = true;

    return 0;
}

int hal_ipc_mcu2sys_close(enum HAL_IPC_SUB_ID_T id)
{
    if (id >= HAL_IPC_SUB_ID_QTY) {
        return 1;
    }
    TRACE_HAL_IPC_I("%s id:%d", __func__, id);
    mcu2sys_chan_opened[id] = false;
    mcu2sys_irq_handler[id].manual_rx_handler = NULL;
    mcu2sys_irq_handler[id].manual_tx_handler = NULL;
    mcu2sys_irq_handler[id].rx_handler = NULL;
    mcu2sys_irq_handler[id].tx_handler = NULL;

    // Stop IRQs by default
    NVIC_DisableIRQ(mcu2sys_rx_irq_id[id]);
    NVIC_DisableIRQ(mcu2sys_tx_irq_id[id]);
    return 0;
}

