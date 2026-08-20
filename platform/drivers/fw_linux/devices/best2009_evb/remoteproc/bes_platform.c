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
#include <errno.h>
#include "bes_platform.h"
#include "bes_rsc_table.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif

#define _rproc_wait() asm volatile("wfi")


static struct remoteproc_priv proc_priv;
static struct remoteproc rproc_inst;

/* External functions */
extern int init_system(void);
extern void cleanup_system(void);

/* processor operations from r5 to a53. It defines
 * notification operation and remote processor managementi operations. */
extern struct remoteproc_ops bth_proc_ops;

/* RPMsg virtio shared buffer pool */
static struct rpmsg_virtio_shm_pool shpool[2];

struct remote_resource_table *prst_tbl;

static struct remoteproc *
platform_create_proc(int proc_id, int rsc_id)
{
	void *rsc_table;
	int rsc_size;
	int ret;
	metal_phys_addr_t pa;
	struct remote_memory_map *mem_table;

	(void) proc_id;
	rsc_table = get_resource_table(rsc_id, &rsc_size);

	/* Initialize remoteproc instance */
	if (!remoteproc_init(&rproc_inst, &bth_proc_ops, &proc_priv))
		return NULL;

	/*
	 * Mmap shared memories
	 */
	prst_tbl = (struct remote_resource_table *)rsc_table;
	/* mmap resource table */
	pa = (metal_phys_addr_t)rsc_table;
	(void *)remoteproc_mmap(&rproc_inst, &pa,
				NULL, rsc_size,
				NORM_NSHARED_NCACHE|PRIV_RW_USER_RW,
				&rproc_inst.rsc_io);

	for (uint8_t i = 0; i < prst_tbl->num; i ++) {
		mem_table = (struct remote_memory_map *)get_memory_map(i);
		/* mmap shared memory */
		pa = mem_table->mem_addr;
		(void *)remoteproc_mmap(&rproc_inst, &pa,
					NULL, (mem_table->mem_size - 1),
					NORM_NSHARED_NCACHE|PRIV_RW_USER_RW,
					NULL);
	}
	/* parse resource table to remoteproc */
	ret = remoteproc_set_rsc_table(&rproc_inst, rsc_table, rsc_size);
	if (ret) {
		TRACE(0, "Failed to intialize remoteproc %d \r\n", ret);
		remoteproc_remove(&rproc_inst);
		return NULL;
	}
	TRACE(0, "Initialize remoteproc successfully %p.\r\n", rproc_inst.rsc_io);

	return &rproc_inst;
}

void platform_poll(const void *priv)
{
	int ret;
	struct remoteproc *rproc = (struct remoteproc *)priv;
	struct remoteproc_priv *prproc;
	unsigned int flags;

	prproc = rproc->priv;
#ifdef RTOS
	while (1) {
		ret = osSemaphoreAcquire(prproc->sem_notify, osWaitForever);
		// TRACE(0, "%s %p %d os %d" , __func__, rproc, ret, osOK);
		if(!ret){
			ret = remoteproc_get_notification(rproc, RSC_NOTIFY_ID_ANY);
			if (ret) {
				TRACE(0, "%s notify %d" , __func__, ret);
			}
		}
	}
#else
	while (1) {
		flags = metal_irq_save_disable();
		if (!(atomic_flag_test_and_set(&prproc->ipi_nokick))) {
			metal_irq_restore_enable(flags);
			ret = remoteproc_get_notification(rproc, RSC_NOTIFY_ID_ANY);
			if (ret)
				TRACE(0, "%s notify %d" , __func__, ret);
			break;
		}
		_rproc_wait();
		metal_irq_restore_enable(flags);
	}
#endif
	(void)flags;
	return;
}

#ifdef RTOS
osThreadId rpmsg_poll_thread_id = NULL;
osThreadDef(platform_poll, osPriorityHigh, 1, (4*1024), "platform_poll");
#endif

int platform_init(uint32_t proc_id, uint32_t rsc_id, void **platform)
{
	struct remoteproc *rproc;
	struct remoteproc_priv *rproc_priv;

	if (!platform) {
		TRACE(0, "Failed to initialize platform,"
			   "NULL pointer to store platform data.\r\n");
		return -EINVAL;
	}
	/* Initialize HW system components */
	init_system();

	rproc = platform_create_proc(0, rsc_id);
	if (!rproc) {
		TRACE(0, "Failed to create remoteproc device. %d %d \r\n", proc_id, rsc_id);
		return -EINVAL;
	}

	rproc_priv = rproc->priv;
#ifdef RTOS
	rproc_priv->sem_notify = osSemaphoreNew(1, 0, NULL);
#else
	atomic_store(&rproc_priv->ipi_nokick, 1);
#endif

#ifdef RTOS
	rpmsg_poll_thread_id = osThreadCreate(osThread(platform_poll), rproc);
	if (rpmsg_poll_thread_id == NULL)
	{
		TRACE(0, "%s %d fail to create rpmsg poll task",__func__,__LINE__);
		return -EINVAL;
	}
#endif

	*platform = rproc;
	return 0;
}

struct  rpmsg_device *
platform_create_rpmsg_vdev(void *platform, unsigned int vdev_index,
			   unsigned int role,
			   void (*rst_cb)(struct virtio_device *vdev),
			   rpmsg_ns_bind_cb ns_bind_cb)
{
	struct remoteproc *rproc = platform;
	struct rpmsg_virtio_device *rpmsg_vdev;
	struct remote_memory_map *mem_table;
	struct virtio_device *vdev;
	void *shbuf;
	struct metal_io_region *shbuf_io;
	int ret;

	mem_table = (struct remote_memory_map *)get_memory_map(vdev_index);

	rpmsg_vdev = metal_allocate_memory(sizeof(*rpmsg_vdev));
	if (!rpmsg_vdev)
		return NULL;

	shbuf_io = remoteproc_get_io_with_pa(rproc, mem_table->mem_addr);
	if (!shbuf_io)
		goto err1;
	shbuf = metal_io_phys_to_virt(shbuf_io, mem_table->mem_addr);

	TRACE(0, "creating remoteproc virtio\r\n");

	if (role == VIRTIO_DEV_DRIVER) {
		if (vdev_index == 1) {
			prst_tbl->rpmsg_vdev1_vring0.da = mem_table->vring_tx_addr;
			prst_tbl->rpmsg_vdev1_vring1.da = mem_table->vring_rx_addr;
		} else {
			prst_tbl->rpmsg_vdev0_vring0.da = mem_table->vring_tx_addr;
			prst_tbl->rpmsg_vdev0_vring1.da = mem_table->vring_rx_addr;
		}
	}

	vdev = remoteproc_create_virtio(rproc, vdev_index, role, rst_cb);
	if (!vdev) {
		TRACE(0, "failed remoteproc_create_virtio\r\n");
		goto err1;
	}

	TRACE(0, "initializing rpmsg shared buffer pool\r\n");
	/* Only RPMsg virtio master needs to initialize the shared buffers pool */
	rpmsg_virtio_init_shm_pool(&shpool[vdev_index], shbuf, mem_table->mem_size);

	TRACE(0, "initializing rpmsg vdev\r\n");
	/* RPMsg virtio slave can set shared buffers pool argument to NULL */
	ret =  rpmsg_init_vdev(rpmsg_vdev, vdev, ns_bind_cb, shbuf_io, &shpool[vdev_index]);
	if (ret) {
		TRACE(0, "failed rpmsg_init_vdev\r\n");
		goto err2;
	}
	TRACE(0, "finish initial rpmsg vdev\r\n");
	return rpmsg_virtio_get_rpmsg_device(rpmsg_vdev);
err2:
	remoteproc_remove_virtio(rproc, vdev);
err1:
	metal_free_memory(rpmsg_vdev);
	return NULL;
}

void platform_release_rpmsg_vdev(struct rpmsg_device *rpdev, void *platform)
{
	struct rpmsg_virtio_device *rpvdev;
	struct remoteproc *rproc;

	rpvdev = metal_container_of(rpdev, struct rpmsg_virtio_device, rdev);
	rproc = platform;

	rpmsg_deinit_vdev(rpvdev);
	remoteproc_remove_virtio(rproc, rpvdev->vdev);
}

void platform_cleanup(void *platform)
{
	struct remoteproc *rproc = platform;

	if (rproc)
		remoteproc_remove(rproc);
	cleanup_system();
}
