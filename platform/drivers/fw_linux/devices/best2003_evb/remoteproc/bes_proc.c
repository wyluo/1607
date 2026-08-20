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
#include "hal_trace.h"
#include "cmsis_nvic.h"
#include "bes_platform.h"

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

static struct remoteproc_priv *rproc_priv;
static struct TRANSQ_T *transq_reg = (struct TRANSQ_T *)TRANSQ1_BASE;
static struct TRANSQ_T *transq_peer_reg = (struct TRANSQ_T *)TRANSQ1_PEER_BASE;
volatile uint32_t receive_flag = 0;

static int bth_proc_rx_irq_handler(void)
{
	uint32_t lock;
	uint64_t intr_status;
	struct remoteproc_priv *prproc;

	prproc = rproc_priv;

	while (1)
	{
		intr_status = transq_peer_reg->RMT_MIS_E;
		intr_status = intr_status << 32;
		intr_status |= transq_peer_reg->RMT_MIS;
		// TRACE(0, "%s %lld", __func__, intr_status);
		if (intr_status == 0)
		{
#ifdef RTOS
			osSemaphoreRelease(prproc->sem_notify);
#else
			atomic_flag_clear(&prproc->ipi_nokick);
#endif
			break;
		}

		lock = transq_lock();
		transq_peer_reg->RMT_INTMASK &= ~RMT_IMR;
		transq_peer_reg->RMT_INTMASK;
		transq_unlock(lock);

		transq_peer_reg->RMT_ISC.RMT_INTCLR = RMT_IMR;

		lock = transq_lock();
		transq_peer_reg->RMT_INTMASK |= RMT_IMR;
		transq_peer_reg->RMT_INTMASK;
		transq_unlock(lock);

	}

	TRACE(0, "%s out %d", __func__, receive_flag);
	return 0;
}

static int bth_proc_tx_irq_handler(void)
{
	uint32_t lock;
	uint64_t intr_status;
	uint32_t intr_status0;
	uint32_t intr_status1;
	// TRACE(0, "%s", __func__);
	intr_status0 = transq_reg->LERR_MIS;
	intr_status1 = transq_reg->LERR_MIS_E;

	if (intr_status0)
		transq_reg->LERR_ISC.LERR_INTCLR = intr_status0;
	if (intr_status1)
		transq_reg->LERR_ISC_E.LERR_INTCLR = intr_status1;

	while (1)
	{
		intr_status = transq_reg->LDONE_MIS_E;
		intr_status = intr_status << 32;
		intr_status |= transq_reg->LDONE_MIS;

		if (intr_status == 0)
		{
			break;
		}
		lock = transq_lock();
		transq_reg->LDONE_ISC.LDONE_INTCLR = RMT_IMR;
		transq_unlock(lock);
	}
	TRACE(0, "%s out ", __func__);
	return 0;
}

static int bth_transq_mailbox_init(struct remoteproc *rproc)
{
	uint32_t ctrl;

	hal_cmu_clock_enable(HAL_CMU_MOD_P_TRANSQ1);
	hal_cmu_reset_clear(HAL_CMU_MOD_P_TRANSQ1);

	transq_reg->RMT_INTMASK |= RMT_IMR;
	transq_reg->LERR_INTMASK |= RMT_IMR;
	transq_reg->LDONE_INTMASK |= RMT_IMR;

	transq_reg->RMT_ISC.RMT_INTCLR = ~0UL;
	transq_reg->LDONE_ISC.LDONE_INTCLR = ~0UL;
	transq_reg->LERR_ISC.LERR_INTCLR = ~0UL;

	ctrl = CTRL_REMOTE_IRQ_EN | CTRL_LOCAL_ERR_IRQ_EN;
	ctrl |= CTRL_LOCAL_DONE_IRQ_EN;

	transq_reg->CTRL = ctrl;

	// rx
	NVIC_SetVector(TRANSQ1_RMT_IRQn, (uint32_t)bth_proc_rx_irq_handler);
	NVIC_SetPriority(TRANSQ1_RMT_IRQn, IRQ_PRIORITY_NORMAL);
	NVIC_ClearPendingIRQ(TRANSQ1_RMT_IRQn);
	NVIC_EnableIRQ(TRANSQ1_RMT_IRQn);
	// tx
	NVIC_SetVector(TRANSQ1_LCL_IRQn, (uint32_t)bth_proc_tx_irq_handler);
	NVIC_SetPriority(TRANSQ1_LCL_IRQn, IRQ_PRIORITY_NORMAL);
	NVIC_ClearPendingIRQ(TRANSQ1_LCL_IRQn);
	NVIC_EnableIRQ(TRANSQ1_LCL_IRQn);

	return 0;
}

static struct remoteproc *
bth_proc_init(struct remoteproc *rproc,
            const struct remoteproc_ops *ops, void *arg)
{
	int ret;
	struct remoteproc_priv *prproc = arg;

	if (!rproc || !ops)
		return NULL;

	rproc->priv = prproc;
	rproc->ops = ops;

	ret = bth_transq_mailbox_init(rproc);

	TRACE(0, "%s", __func__);

	(void) ret;

	rproc_priv = rproc->priv;
	return rproc;
}

static void bth_proc_remove(struct remoteproc *rproc)
{
	// struct metal_device *dev;

	if (!rproc)
		return;
	// prproc = rproc->priv;
	NVIC_DisableIRQ(TRANSQ1_RMT_IRQn);
	NVIC_DisableIRQ(TRANSQ1_LCL_IRQn);

	transq_reg->CTRL = 0;

	hal_cmu_reset_set(HAL_CMU_MOD_P_TRANSQ1);
	hal_cmu_clock_disable(HAL_CMU_MOD_P_TRANSQ1);

	return;
}

static void *
bth_proc_mmap(struct remoteproc *rproc, metal_phys_addr_t *pa,
			metal_phys_addr_t *da, size_t size,
			unsigned int attribute, struct metal_io_region **io)
{
	struct remoteproc_mem *mem;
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
	mem = metal_allocate_memory(sizeof(*mem));
	if (!mem)
		return NULL;
	tmpio = metal_allocate_memory(sizeof(*tmpio));
	if (!tmpio) {
		metal_free_memory(mem);
		return NULL;
	}
	remoteproc_init_mem(mem, NULL, lpa, lda, size, tmpio);
	/* va is the same as pa in this platform */
	metal_io_init(tmpio, (void *)lpa, &mem->pa, size,
		      sizeof(metal_phys_addr_t) << 3, attribute, NULL);
	remoteproc_add_mem(rproc, mem);
	*pa = lpa;
	*da = lda;
	if (io)
		*io = tmpio;

	TRACE(0, "%s io %p mem %p", __func__, tmpio, mem);

	return metal_io_phys_to_virt(tmpio, mem->pa);
}

static int bth_proc_notify(struct remoteproc *rproc, uint32_t id)
{
	(void)id;
	if (!rproc)
		return -1;
	uint32_t lock;
	lock = transq_lock();
	transq_reg->RMT_INTSET = RMT_TRIG;
	transq_unlock(lock);

	TRACE(0, "%s", __func__);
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
