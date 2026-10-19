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

#if defined(BTH_CMU_BASE)

#include "cmsis_nvic.h"
#include "hal_ipc_notify_api.h"
#include "hal_ipc_notify.h"
#include "hal_location.h"
#include "hal_rmt_ipc_pri.h"
#include "hal_trace.h"
#define CMU_HDR_CHECK_SUBSYS
#include CHIP_SPECIFIC_HDR(reg_cmu)
#include CHIP_SPECIFIC_HDR(reg_bthcmu)

#define SYS2BTH_CHAN_QTY                    (HAL_RMT_IPC_CHAN_1 + 1)
#define HIFI2BTH_CHAN_START                 (HAL_RMT_IPC_CHAN_2)

#ifndef SYS2BTH_CHAN_MSG_CNT
#define SYS2BTH_CHAN_MSG_CNT                8
#endif

#ifdef BTH_AS_MAIN_MCU
#define SYS_CFG_PTR_LOC                     (M55_MAILBOX_BASE + 0)
#define BTH_CFG_PTR_LOC                     (M55_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= M55_MAILBOX_SIZE, "M55_MAILBOX_SIZE too small");
#else
#define SYS_CFG_PTR_LOC                     (BTHC0_MAILBOX_BASE + 0)
#define BTH_CFG_PTR_LOC                     (BTHC0_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *))
STATIC_ASSERT((2 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= BTHC0_MAILBOX_SIZE, "BTH_MAILBOX_SIZE too small");
#endif

#ifdef BTH_AS_MAIN_MCU
#define SYS_CFG_PTR_LOC1                    (HIFI4_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *) * 2)
#define BTH_CFG_PTR_LOC1                    (HIFI4_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *) * 3)
STATIC_ASSERT((4 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= HIFI4_MAILBOX_SIZE, "HIFI4_MAILBOX_SIZE too small");
#else
#define SYS_CFG_PTR_LOC1                    (BTHC0_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *) * 2)
#define BTH_CFG_PTR_LOC1                    (BTHC0_MAILBOX_BASE + sizeof(struct HAL_RMT_IPC_CFG_T *) * 3)
STATIC_ASSERT((4 * sizeof(struct HAL_RMT_IPC_CFG_T *)) <= BTHC0_MAILBOX_SIZE, "BTH_MAILBOX_SIZE too small");
#endif

static struct CMU_T * const cmu = (struct CMU_T *)SYS_CMU_BASE;
static struct BTHCMU_T * const bthcmu = (struct BTHCMU_T *)BTH_CMU_BASE;

static const IRQn_Type rx_irq_id[SYS2BTH_CHAN_QTY] = {
    BTH2SYS_DATA_IRQn,
    BTH2SYS_DATA1_IRQn,
};

static const IRQn_Type tx_irq_id[SYS2BTH_CHAN_QTY] = {
    SYS2BTH_DONE_IRQn,
    SYS2BTH_DONE1_IRQn,
};

static const uint16_t chan_msg_num[SYS2BTH_CHAN_QTY] = {
    SYS2BTH_CHAN_MSG_CNT,
    RMT_IPC_DEFAULT_CHAN_MSG_CNT,
};

static const IRQn_Type rx_irq_id1[SYS2BTH_CHAN_QTY] = {
    BTH2SYS_DATA2_IRQn,
    BTH2SYS_DATA3_IRQn,
};

static const IRQn_Type tx_irq_id1[SYS2BTH_CHAN_QTY] = {
    SYS2BTH_DONE2_IRQn,
    SYS2BTH_DONE3_IRQn,
};

static const uint16_t chan_msg_num1[SYS2BTH_CHAN_QTY] = {
    SYS2BTH_CHAN_MSG_CNT,
    RMT_IPC_DEFAULT_CHAN_MSG_CNT,
};

const struct HAL_RMT_IPC_CFG_T m55_bth_cfg;
const struct HAL_RMT_IPC_CFG_T hifi4_bth_cfg;

static struct HAL_RMT_IPC_CH_CTRL_T sys2bth_chan_ctrl[SYS2BTH_CHAN_QTY];
SYNC_FLAGS_LOC
static struct HAL_RMT_IPC_CH_CFG_T sys2bth_chan_cfg[SYS2BTH_CHAN_QTY];
SYNC_FLAGS_LOC
static struct HAL_RMT_IPC_MSG_T sys2bth_send_msg[SYS2BTH_CHAN_MSG_CNT + RMT_IPC_DEFAULT_CHAN_MSG_CNT];

static struct HAL_RMT_IPC_CH_CTRL_T sys2bth_chan_ctrl1[SYS2BTH_CHAN_QTY];
SYNC_FLAGS_LOC
static struct HAL_RMT_IPC_CH_CFG_T sys2bth_chan_cfg1[SYS2BTH_CHAN_QTY];
SYNC_FLAGS_LOC
static struct HAL_RMT_IPC_MSG_T sys2bth_send_msg1[SYS2BTH_CHAN_MSG_CNT + RMT_IPC_DEFAULT_CHAN_MSG_CNT];

static int hal_sys2bth_peer_irq_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

    if (type != HAL_RMT_IPC_IRQ_DATA_IND) {
        return 1;
    }

#ifdef CHIP_SUBSYS_BTH
    if(id < HAL_RMT_IPC_CHAN_2) {
        if (id == HAL_RMT_IPC_CHAN_0) {
            value = BTH_CMU_BTH2SYS_DATA_IND_SET;
        } else {
            value = BTH_CMU_BTH2SYS_DATA1_IND_SET;
        }

        bthcmu->BTH2SYS_IRQ_SET = value;
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            value = BTH_CMU_BTH2SYS_DATA2_IND_SET;
        } else {
            value = BTH_CMU_BTH2SYS_DATA3_IND_SET;
        }

        bthcmu->BTH2SYS_IRQ_SET1 = value;
    }
#else
    if(id < HAL_RMT_IPC_CHAN_2) {
        if (id == HAL_RMT_IPC_CHAN_0) {
            value = CMU_SYS2BTH_DATA_IND_SET;
        } else {
            value = CMU_SYS2BTH_DATA1_IND_SET;
        }

        cmu->SYS2BTH_IRQ_SET = value;
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            value = CMU_SYS2BTH_DATA2_IND_SET;
        } else {
            value = CMU_SYS2BTH_DATA3_IND_SET;
        }

        cmu->SYS2BTH_IRQ_SET1 = value;
    }
#endif

    return 0;
}

static int hal_sys2bth_local_irq_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if(id < HAL_RMT_IPC_CHAN_2) {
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
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = CMU_SYS2BTH_DATA2_IND_CLR;
            } else {
                value = BTH_CMU_SYS2BTH_DATA2_DONE_CLR;
            }
        } else {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = CMU_SYS2BTH_DATA3_IND_CLR;
            } else {
                value = BTH_CMU_SYS2BTH_DATA3_DONE_CLR;
            }
        }

        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            cmu->SYS2BTH_IRQ_CLR1 = value;
            // Flush the clear operation immediately
            __DMB();
            cmu->SYS2BTH_IRQ_CLR1;
        } else {
            bthcmu->BTH2SYS_IRQ_CLR1 = value;
            __DMB();
            bthcmu->BTH2SYS_IRQ_CLR1;
        }
    }
#else
    if(id < HAL_RMT_IPC_CHAN_2) {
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
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = BTH_CMU_BTH2SYS_DATA2_IND_CLR;
            } else {
                value = CMU_BTH2SYS_DATA2_DONE_CLR;
            }
        } else {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = BTH_CMU_BTH2SYS_DATA3_IND_CLR;
            } else {
                value = CMU_BTH2SYS_DATA3_DONE_CLR;
            }
        }

        if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
            bthcmu->BTH2SYS_IRQ_CLR1 = value;
            // Flush the clear operation immediately
            __DMB();
            bthcmu->BTH2SYS_IRQ_CLR1;
        } else {
            cmu->SYS2BTH_IRQ_CLR1 = value;
            __DMB();
            cmu->SYS2BTH_IRQ_CLR1;
        }
    }
#endif
    __DMB();

    return 0;
}

static int hal_sys2bth_local_irq_mask_set(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if(id < HAL_RMT_IPC_CHAN_2) {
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

        bthcmu->BTH2SYS_IRQ_SET = value;
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = BTH_CMU_SYS2BTH_DATA2_MSK_SET;
            } else {
                value = BTH_CMU_BTH2SYS_DATA2_MSK_SET;
            }
        } else {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = BTH_CMU_SYS2BTH_DATA3_MSK_SET;
            } else {
                value = BTH_CMU_BTH2SYS_DATA3_MSK_SET;
            }
        }

        bthcmu->BTH2SYS_IRQ_SET1 = value;
    }
#else
    if(id < HAL_RMT_IPC_CHAN_2) {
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

        cmu->SYS2BTH_IRQ_SET = value;
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = CMU_BTH2SYS_DATA2_MSK_SET;
            } else {
                value = CMU_SYS2BTH_DATA2_MSK_SET;
            }
        } else {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = CMU_BTH2SYS_DATA3_MSK_SET;
            } else {
                value = CMU_SYS2BTH_DATA3_MSK_SET;
            }
        }

        cmu->SYS2BTH_IRQ_SET1 = value;
    }
#endif

    return 0;
}

static int hal_sys2bth_local_irq_mask_clear(enum HAL_RMT_IPC_CHAN_T id, enum HAL_RMT_IPC_IRQ_TYPE_T type)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if(id < HAL_RMT_IPC_CHAN_2) {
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

        bthcmu->BTH2SYS_IRQ_CLR = value;
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = BTH_CMU_SYS2BTH_DATA2_MSK_CLR;
            } else {
                value = BTH_CMU_BTH2SYS_DATA2_MSK_CLR;
            }
        } else {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = BTH_CMU_SYS2BTH_DATA3_MSK_CLR;
            } else {
                value = BTH_CMU_BTH2SYS_DATA3_MSK_CLR;
            }
        }

        bthcmu->BTH2SYS_IRQ_CLR1 = value;
    }
#else
    if(id < HAL_RMT_IPC_CHAN_2) {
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

        cmu->SYS2BTH_IRQ_CLR = value;
        cmu->SYS2BTH_IRQ_CLR;
        __DSB();
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = CMU_BTH2SYS_DATA2_MSK_CLR;
            } else {
                value = CMU_SYS2BTH_DATA2_MSK_CLR;
            }
        } else {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = CMU_BTH2SYS_DATA3_MSK_CLR;
            } else {
                value = CMU_SYS2BTH_DATA3_MSK_CLR;
            }
        }

        cmu->SYS2BTH_IRQ_CLR1 = value;
        cmu->SYS2BTH_IRQ_CLR1;
        __DSB();
    }
#endif

    return 0;
}

int hal_sys2bth_rx_irq_pending(enum HAL_RMT_IPC_CHAN_T id)
{
    uint32_t value;

#ifdef CHIP_SUBSYS_BTH
    if(id < HAL_RMT_IPC_CHAN_2) {
        if (id == HAL_RMT_IPC_CHAN_0) {
            value = BTH_CMU_SYS2BTH_DATA_INTR;
        } else {
            value = BTH_CMU_SYS2BTH_DATA1_INTR;
        }

        return !!(bthcmu->BTH2SYS_IRQ_SET & value);
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            value = BTH_CMU_SYS2BTH_DATA2_INTR;
        } else {
            value = BTH_CMU_SYS2BTH_DATA3_INTR;
        }

        return !!(bthcmu->BTH2SYS_IRQ_SET1 & value);
    }
#else
    if(id < HAL_RMT_IPC_CHAN_2) {
        if (id == HAL_RMT_IPC_CHAN_0) {
            value = CMU_BTH2SYS_DATA_INTR;
        } else {
            value = CMU_BTH2SYS_DATA1_INTR;
        }

        return !!(cmu->SYS2BTH_IRQ_SET & value);
    } else  {
        if (id == HAL_RMT_IPC_CHAN_2) {
            value = CMU_BTH2SYS_DATA2_INTR;
        } else {
            value = CMU_BTH2SYS_DATA3_INTR;
        }

        return !!(cmu->SYS2BTH_IRQ_SET1 & value);
    }
#endif
}

static void hal_sys2bth_irq_init(uint32_t id32)
{
    enum HAL_RMT_IPC_CHAN_T id = (enum HAL_RMT_IPC_CHAN_T)id32;

#ifdef CHIP_SUBSYS_BTH
    if(id < HAL_RMT_IPC_CHAN_2) {
        if (id == HAL_RMT_IPC_CHAN_0) {
            bthcmu->BTH2SYS_IRQ_CLR = BTH_CMU_SYS2BTH_DATA_DONE_CLR | BTH_CMU_BTH2SYS_DATA_IND_CLR;
        } else {
            bthcmu->BTH2SYS_IRQ_CLR = BTH_CMU_SYS2BTH_DATA1_DONE_CLR | BTH_CMU_BTH2SYS_DATA1_IND_CLR;
        }
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            bthcmu->BTH2SYS_IRQ_CLR1 = BTH_CMU_SYS2BTH_DATA2_DONE_CLR | BTH_CMU_BTH2SYS_DATA2_IND_CLR;
        } else {
            bthcmu->BTH2SYS_IRQ_CLR1 = BTH_CMU_SYS2BTH_DATA3_DONE_CLR | BTH_CMU_BTH2SYS_DATA3_IND_CLR;
        }
    }
#else
    if(id < HAL_RMT_IPC_CHAN_2) {
        if (id == HAL_RMT_IPC_CHAN_0) {
            cmu->SYS2BTH_IRQ_CLR = CMU_BTH2SYS_DATA_DONE_CLR | CMU_SYS2BTH_DATA_IND_CLR;
        } else {
            cmu->SYS2BTH_IRQ_CLR = CMU_BTH2SYS_DATA1_DONE_CLR | CMU_SYS2BTH_DATA1_IND_CLR;
        }
        cmu->SYS2BTH_IRQ_CLR;
        __DSB();
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            cmu->SYS2BTH_IRQ_CLR1 = CMU_BTH2SYS_DATA2_DONE_CLR | CMU_SYS2BTH_DATA2_IND_CLR;
        } else {
            cmu->SYS2BTH_IRQ_CLR1 = CMU_BTH2SYS_DATA3_DONE_CLR | CMU_SYS2BTH_DATA3_IND_CLR;
        }
        cmu->SYS2BTH_IRQ_CLR1;
        __DSB();
    }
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
    if(id < HAL_RMT_IPC_CHAN_2) {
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

        return !!(bthcmu->BTH2SYS_IRQ_SET & value);
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = BTH_CMU_SYS2BTH_DATA2_INTR_MSK;
            } else {
                value = BTH_CMU_BTH2SYS_DATA2_INTR_MSK;
            }
        } else {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = BTH_CMU_SYS2BTH_DATA3_INTR_MSK;
            } else {
                value = BTH_CMU_BTH2SYS_DATA3_INTR_MSK;
            }
        }

        return !!(bthcmu->BTH2SYS_IRQ_SET1 & value);
    }
#else
    if(id < HAL_RMT_IPC_CHAN_2) {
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

        return !!(cmu->SYS2BTH_IRQ_SET & value);
    } else {
        if (id == HAL_RMT_IPC_CHAN_2) {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = CMU_BTH2SYS_DATA2_INTR_MSK;
            } else {
                value = CMU_SYS2BTH_DATA2_INTR_MSK;
            }
        } else {
            if (type == HAL_RMT_IPC_IRQ_DATA_IND) {
                value = CMU_BTH2SYS_DATA3_INTR_MSK;
            } else {
                value = CMU_SYS2BTH_DATA3_INTR_MSK;
            }
        }

        return !!(cmu->SYS2BTH_IRQ_SET1 & value);
    }
#endif
}

static void hal_m55_bth_irq_init(uint32_t id32)
{
    hal_sys2bth_irq_init(id32);
}

static void hal_m55_bth_peer_tx_irq_set(uint32_t id32)
{
    hal_sys2bth_peer_tx_irq_set(id32);
}

static void hal_m55_bth_local_tx_irq_clear(uint32_t id32)
{
    hal_sys2bth_local_tx_irq_clear(id32);
}

static void hal_m55_bth_rx_irq_suspend(uint32_t id32)
{
    hal_sys2bth_rx_irq_suspend(id32);
}

static void hal_m55_bth_rx_irq_resume(uint32_t id32)
{
    hal_sys2bth_rx_irq_resume(id32);
}

static void hal_m55_bth_rx_done_id32(uint32_t id32)
{
    hal_sys2bth_rx_done_id32(id32);
}

static int hal_m55_bth_irq_active(uint32_t id32, uint32_t type)
{
    return hal_sys2bth_irq_active(id32, type);
}

static void hal_m55_bth_rx_irq_handler(void)
{
    hal_rmt_ipc_rx_irq_handler(&m55_bth_cfg);
}

static void hal_m55_bth_tx_irq_handler(void)
{
    hal_rmt_ipc_tx_irq_handler(&m55_bth_cfg);
}

#ifdef CORE_SLEEP_POWER_DOWN
static int hal_m55_bth_pm_notif_handler(enum HAL_PM_STATE_T state)
{
    return hal_rmt_ipc_pm_notif_handler(&m55_bth_cfg, state);
}
#endif

const struct HAL_RMT_IPC_CFG_T m55_bth_cfg = {
    .name = "M55-BTH",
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

    .irq_init = hal_m55_bth_irq_init,
    .peer_tx_irq_set = hal_m55_bth_peer_tx_irq_set,
    .local_tx_irq_clear = hal_m55_bth_local_tx_irq_clear,
    .rx_irq_suspend = hal_m55_bth_rx_irq_suspend,
    .rx_irq_resume = hal_m55_bth_rx_irq_resume,
    .rx_done = hal_m55_bth_rx_done_id32,
    .irq_active = hal_m55_bth_irq_active,
    .rx_irq_entry = hal_m55_bth_rx_irq_handler,
    .tx_irq_entry = hal_m55_bth_tx_irq_handler,
#ifdef CORE_SLEEP_POWER_DOWN
    .pm_notif_handler = hal_m55_bth_pm_notif_handler,
#endif
};

static void hal_hifi4_bth_irq_init(uint32_t id32)
{
    hal_sys2bth_irq_init(HIFI2BTH_CHAN_START + id32);
}

static void hal_hifi4_bth_peer_tx_irq_set(uint32_t id32)
{
    hal_sys2bth_peer_tx_irq_set(HIFI2BTH_CHAN_START + id32);
}

static void hal_hifi4_bth_local_tx_irq_clear(uint32_t id32)
{
    hal_sys2bth_local_tx_irq_clear(HIFI2BTH_CHAN_START + id32);
}

static void hal_hifi4_bth_rx_irq_suspend(uint32_t id32)
{
    hal_sys2bth_rx_irq_suspend(HIFI2BTH_CHAN_START + id32);
}

static void hal_hifi4_bth_rx_irq_resume(uint32_t id32)
{
    hal_sys2bth_rx_irq_resume(HIFI2BTH_CHAN_START + id32);
}

static void hal_hifi4_bth_rx_done_id32(uint32_t id32)
{
    hal_sys2bth_rx_done_id32(HIFI2BTH_CHAN_START + id32);
}

static int hal_hifi4_bth_irq_active(uint32_t id32, uint32_t type)
{
    return hal_sys2bth_irq_active(HIFI2BTH_CHAN_START + id32, type);
}

static void hal_hifi4_bth_rx_irq_handler(void)
{
    hal_rmt_ipc_rx_irq_handler(&hifi4_bth_cfg);
}

static void hal_hifi4_bth_tx_irq_handler(void)
{
    hal_rmt_ipc_tx_irq_handler(&hifi4_bth_cfg);
}

#ifdef CORE_SLEEP_POWER_DOWN
static int hal_hifi4_bth_pm_notif_handler(enum HAL_PM_STATE_T state)
{
    return hal_rmt_ipc_pm_notif_handler(&hifi4_bth_cfg, state);
}
#endif

const struct HAL_RMT_IPC_CFG_T hifi4_bth_cfg = {
    .name = "HIFI4-BTH",
#ifdef CHIP_SUBSYS_BTH
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)SYS_CFG_PTR_LOC1,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)BTH_CFG_PTR_LOC1,
#else
    .peer_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)BTH_CFG_PTR_LOC1,
    .local_chan_cfg_pp = (struct HAL_RMT_IPC_CH_CFG_T **)SYS_CFG_PTR_LOC1,
#endif

    .wake_lock_en = true,
    .chan_num = SYS2BTH_CHAN_QTY,
    .total_msg_num = ARRAY_SIZE(sys2bth_send_msg1),
    .chan_ctrl = &sys2bth_chan_ctrl1[0],
    .chan_cfg = &sys2bth_chan_cfg1[0],
    .send_msg_list = &sys2bth_send_msg1[0],
    .chan_msg_num = &chan_msg_num1[0],

    .rx_irq_id = &rx_irq_id1[0],
    .tx_irq_id = &tx_irq_id1[0],

#ifdef OPENAMP_ENABLE
    .openamp_rsc_start = (uint32_t)__resource_table_start__ ,
    .openamp_rsc_end = (uint32_t)__resource_table_end__,
#endif

    .irq_init = hal_hifi4_bth_irq_init,
    .peer_tx_irq_set = hal_hifi4_bth_peer_tx_irq_set,
    .local_tx_irq_clear = hal_hifi4_bth_local_tx_irq_clear,
    .rx_irq_suspend = hal_hifi4_bth_rx_irq_suspend,
    .rx_irq_resume = hal_hifi4_bth_rx_irq_resume,
    .rx_done = hal_hifi4_bth_rx_done_id32,
    .irq_active = hal_hifi4_bth_irq_active,
    .rx_irq_entry = hal_hifi4_bth_rx_irq_handler,
    .tx_irq_entry = hal_hifi4_bth_tx_irq_handler,
#ifdef CORE_SLEEP_POWER_DOWN
    .pm_notif_handler = hal_hifi4_bth_pm_notif_handler,
#endif
};

static struct HAL_IPC_NOTIFY_CH_CFG_T sys2bth_ipc_notify_chan_cfg[SYS2BTH_CHAN_QTY];
static void hal_sys2bth_ipc_notify_rx_irq_handler(void);
static void hal_sys2bth_ipc_notify_tx_irq_handler(void);

static const struct HAL_IPC_NOTIFY_CFG_T sys2bth_ipc_notify_cfg = {
    .name = "SYS2BTH",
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

int hal_sys2bth_ipc_notify_open(enum HAL_RMT_IPC_CHAN_T id, HAL_SYS2BTH_NOTIFY_IRQ_HANDLER rxhandler, HAL_SYS2BTH_NOTIFY_IRQ_HANDLER txhandler)
{
    return hal_ipc_notify_internal_open(&sys2bth_ipc_notify_cfg, id, rxhandler, txhandler);
}

int hal_sys2bth_ipc_notify_start_recv(enum HAL_RMT_IPC_CHAN_T id)
{
    return hal_ipc_notify_internal_start_recv(&sys2bth_ipc_notify_cfg, id);
}

int hal_sys2bth_ipc_notify_interrupt_core(enum HAL_RMT_IPC_CHAN_T id)
{
    return hal_ipc_notify_internal_peer_irq_set(&sys2bth_ipc_notify_cfg, (uint32_t)id);
}

int hal_sys2bth_ipc_notify_close(enum HAL_RMT_IPC_CHAN_T id)
{
    return hal_ipc_notify_internal_close(&sys2bth_ipc_notify_cfg, (uint32_t)id);
}

#endif
