/*
 * Copyright (c) 2014, Mentor Graphics Corporation
 * All rights reserved.
 * Copyright (c) 2017 Xilinx, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**************************************************************************
 * FILE NAME
 *
 *       bes_bht2m55_rproc.c
 *
 * DESCRIPTION
 *
 *       This file define Xilinx ZynqMP R5 to A53 platform specific 
 *       remoteproc implementation.
 *
 **************************************************************************/

#include <metal/atomic.h>
#include <metal/assert.h>
#include <metal/device.h>
#include <metal/irq.h>
#include <metal/utilities.h>
#include <openamp/rpmsg_virtio.h>
#include "platform_info.h"

#include "hal_trace.h"
#include "dsp_m55.h"

static struct remoteproc *remote_dev;

static int bes_bth2m55_proc_irq_handler(int vect_id, void *data)
{
	struct remoteproc_priv *prproc;

	if (!remote_dev) {
		TRACE(0, "remote is not ready");
		return METAL_IRQ_HANDLED;
	}

	prproc = remote_dev->priv;
	remoteproc_get_notification(remote_dev,
			RSC_NOTIFY_ID_ANY);

	atomic_flag_clear(&prproc->ipi_nokick);
	return METAL_IRQ_HANDLED;
}

static struct remoteproc *
bes_bth2m55_proc_init(struct remoteproc *rproc,
            struct remoteproc_ops *ops, void *arg)
{
	struct remoteproc_priv *prproc = arg;
	struct metal_device *kick_dev;
	unsigned int irq_vect;
	int ret;

	if (!rproc || !prproc || !ops)
		return NULL;
	ret = metal_device_open(prproc->kick_dev_bus_name,
				prproc->kick_dev_name,
				&kick_dev);
	if (ret) {
		TRACE(0, "failed to open polling device: %d.\r\n", ret);
		return NULL;
	}
	rproc->priv = prproc;
	prproc->kick_dev = kick_dev;
	prproc->kick_io = metal_device_io_region(kick_dev, 0);
	if (!prproc->kick_io)
		goto err1;
	atomic_store(&prproc->ipi_nokick, 2);
	/* Register interrupt handler and enable interrupt */
	irq_vect = (uintptr_t)kick_dev->irq_info;
	metal_irq_register(irq_vect, bes_bth2m55_proc_irq_handler, rproc);
	metal_irq_enable(irq_vect);

	rproc->ops = ops;
	remote_dev = rproc;
	return rproc;
err1:
	metal_device_close(kick_dev);
	return NULL;
}

static void bes_bth2m55_proc_remove(struct remoteproc *rproc)
{
	struct remoteproc_priv *prproc;
	struct metal_device *dev;

	if (!rproc)
		return;
	prproc = rproc->priv;
	dev = prproc->kick_dev;
	if (dev) {
		metal_irq_disable((uintptr_t)dev->irq_info);
		metal_irq_unregister((uintptr_t)dev->irq_info);
	}
	metal_device_close(prproc->kick_dev);
}

static void *
bes_bth2m55_proc_mmap(struct remoteproc *rproc, metal_phys_addr_t *pa,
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

	/* if (!attribute) */
	/* 	attribute = NORM_SHARED_NCACHE | PRIV_RW_USER_RW; */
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
	return mem->pa;
}

static int bes_bth2m55_proc_notify(struct remoteproc *rproc, uint32_t id)
{
	struct remoteproc_priv *prproc;

	(void)id;
	if (!rproc)
		return -1;

	prproc = rproc->priv;

    dsp_m55_send(NULL, 0);
	return 0;
}

/* processor operations from r5 to a53. It defines
 * notification operation and remote processor managementi operations. */
struct remoteproc_ops bes_bth2m55_proc_ops = {
	.init = bes_bth2m55_proc_init,
	.remove = bes_bth2m55_proc_remove,
	.mmap = bes_bth2m55_proc_mmap,
	.notify = bes_bth2m55_proc_notify,
	.start = NULL,
	.stop = NULL,
	.shutdown = NULL,
};

