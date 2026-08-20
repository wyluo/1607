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

#include <metal/atomic.h>
#include <metal/assert.h>
#include <metal/device.h>
#include <metal/irq.h>
#include <metal/utilities.h>
#include <openamp/rpmsg_virtio.h>
#include "hal_cmu.h"
#include "hal_transq.h"
#include "reg_transq.h"
#include "transq_msg.h"
#include "hal_trace.h"
#include "cmsis_nvic.h"
#include "platform_info.h"
#include "rsc_table.h"

/* TRANSQ REGs OFFSET */
#define RMT_TRIG      0x00000003    /* TRANSQ trigger register offset */
#define OBS           0x00000004    /* TRANSQ observation register offset */
#define ISR           0x00000010    /* TRANSQ interrupt status register offset */
#define RMT_IMR       0x00000003    /* TRANSQ interrupt mask register offset */
#define IER           0x00000008     /* TRANSQ interrupt enable register offset */
#define IDR           0x0000001C    /* TRANSQ interrupt disable register offset */


void WEAK transq_lock_init(void)
{
    return;
}
uint32_t WEAK transq_lock(void)
{
    return int_lock();
}
void WEAK transq_unlock(uint32_t cpsr)
{
    int_unlock(cpsr);
}

static struct remoteproc *rproc_priv;
volatile uint32_t receive_flag = 0;

static void bth_proc_rx_irq_handler(void *data)
{
    struct remoteproc *rproc = rproc_priv;
    remoteproc_get_notification(rproc, RSC_NOTIFY_ID_ANY);
    return;
}

static struct remoteproc *
bth_proc_init(struct remoteproc *rproc,
            const struct remoteproc_ops *ops, void *arg)
{
    int ret = 0;
    int rsc_size = 0;

    struct remoteproc_priv *prproc = arg;

    if (!rproc || !ops)
        return NULL;

    uint32_t rsc_table = (uint32_t)get_resource_table(1, &rsc_size);
    rproc->rsc_table = (void *)rsc_table;
    rproc->rsc_len = rsc_size;

    rproc_priv = rproc;
    rproc->priv = prproc;
    rproc->ops = ops;

#ifndef RTOS
    atomic_store(&prproc->ipi_nokick, 1);
#endif

    transq_msg_register(TRANSQ_MSG_TYPE_RPMSG_NOTIFY, bth_proc_rx_irq_handler, false);;

    TRACE(0, "%s", __func__);

    (void) ret;

    return rproc;
}

static void bth_proc_remove(struct remoteproc *rproc)
{
    TRACE(0,"%s",__func__);

    if (!rproc)
        return;

    return;
}

static void *
bth_proc_mmap(struct remoteproc *rproc, metal_phys_addr_t *pa, metal_phys_addr_t *da, size_t size, unsigned int attribute, struct metal_io_region **io)
{
    struct remoteproc_mem *mem = NULL;
    metal_phys_addr_t lpa, lda;
    struct metal_io_region *tmpio;

    lpa = *pa;
    lda = *da;

    if (lpa == METAL_BAD_PHYS && lda == METAL_BAD_PHYS)
        return NULL;
    if (lpa == METAL_BAD_PHYS)
        lpa = lda;
    if (lda == METAL_BAD_PHYS)
        lda = lpa;

    if (!attribute)
        attribute = NORM_SHARED_NCACHE | PRIV_RW_USER_RW;

    *pa = lpa;
    *da = lda;
    tmpio =  metal_io_get_region();
    if (io)
    {
        mem = metal_allocate_memory(sizeof(struct remoteproc_mem));
        if (!mem)
            return NULL;
        *io = tmpio;

        remoteproc_init_mem(mem, NULL, lpa, lda, size, tmpio);
        TRACE(0, "%s mem:%p io %p lpa:%p", __func__, mem,io,(void *)lpa);
        /* va is the same as pa in this platform */
        remoteproc_add_mem(rproc, mem);
    }

    return metal_io_phys_to_virt(tmpio, lpa);
}

static TRANSQ_MSG_T transq_msg;

static int bth_proc_notify(struct remoteproc *rproc, uint32_t id)
{
    (void)id;
    if (!rproc)
        return -1;

    memset(&transq_msg, 0, sizeof(transq_msg));
    transq_msg.type = TRANSQ_MSG_TYPE_RPMSG_NOTIFY;
    transq_msg.pri = HAL_TRANSQ_PRI_NORMAL;
    transq_msg.user_data = rproc;
    transq_msg.user_data_len = sizeof(uint32_t);
    transq_msg_tx(&transq_msg);
    return 0;
}

/* processor operations from r5 to a53. It defines
 * notification operation and remote processor managementi operations. */
struct remoteproc_ops bth_proc_ops = {
    .init     = bth_proc_init,
    .remove   = bth_proc_remove,
    .mmap     = bth_proc_mmap,
    .notify   = bth_proc_notify,
    .start    = NULL,
    .stop     = NULL,
    .shutdown = NULL,
};
