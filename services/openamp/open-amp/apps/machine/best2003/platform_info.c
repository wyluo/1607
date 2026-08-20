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
#include "platform_info.h"
#include "rsc_table.h"
#include "a7_cmd.h"
#include "mcu_audio.h"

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
static struct rpmsg_virtio_shm_pool shpool;

static struct remoteproc *
platform_create_proc(int proc_index, int rsc_index)
{
    int ret;
    metal_phys_addr_t pa;

    (void)proc_index;

    /* Initialize remoteproc instance */
    if (!remoteproc_init(&rproc_inst, &bth_proc_ops, &proc_priv))
        return NULL;

    /*
     * Mmap shared memories
     * Or shall we constraint that they will be set as carved out
     * in the resource table?
     */
    /* mmap resource table */
    pa = (metal_phys_addr_t)rproc_inst.rsc_table;
    (void *)remoteproc_mmap(&rproc_inst, &pa,
                            NULL, rproc_inst.rsc_len,
                            NORM_NSHARED_NCACHE | PRIV_RW_USER_RW,
                            &rproc_inst.rsc_io);

    /* parse resource table to remoteproc */
    ret = remoteproc_set_rsc_table(&rproc_inst, (struct resource_table *)rproc_inst.rsc_table, rproc_inst.rsc_len);
    if (ret)
    {
        TRACE(0, "Failed to intialize remoteproc %d ", ret);
        remoteproc_remove(&rproc_inst);
        return NULL;
    }
    TRACE(0, "Initialize remoteproc successfully rsc_io:%p rst: %p", rproc_inst.rsc_io, rproc_inst.rsc_table);

    return &rproc_inst;
}

int platform_init(int argc, char *argv[], void **platform)
{
    unsigned long proc_id = 0;
    unsigned long rsc_id = 0;
    struct remoteproc *rproc;

    if (!platform)
    {
        TRACE(0, "Failed to initialize platform,"
                 "NULL pointer to store platform data.\r\n");
        return -EINVAL;
    }
    /* Initialize HW system components */
    init_system();

    rproc = platform_create_proc(proc_id, rsc_id);
    if (!rproc)
    {
        TRACE(0, "Failed to create remoteproc device. %ld %ld \r\n", proc_id, rsc_id);
        return -EINVAL;
    }

    *platform = rproc;
    return 0;
}

struct rpmsg_device *platform_create_rpmsg_vdev(void *platform, unsigned int vdev_index,
                                                unsigned int role,
                                                void (*rst_cb)(struct virtio_device *vdev),
                                                rpmsg_ns_bind_cb ns_bind_cb)
{
    struct remoteproc *rproc = platform;
    struct rpmsg_virtio_device *rpmsg_vdev = NULL;
    struct remote_memory_map *mem_table = NULL;
    struct virtio_device *vdev;
    void *shbuf;
    struct metal_io_region *shbuf_io;
    int ret;

    mem_table = (struct remote_memory_map *)get_memory_map(vdev_index);

    rpmsg_vdev = metal_allocate_memory(sizeof(*rpmsg_vdev));
    TRACE(0, "creating remoteproc virtio rproc->rsc_table:%p rpmsg_vdev:%p", rproc->rsc_table, rpmsg_vdev);

    if (!rpmsg_vdev)
        return NULL;

    shbuf_io = remoteproc_get_io_with_pa(rproc, (metal_phys_addr_t)rproc->rsc_table);
    TRACE(0, "creating remoteproc virtio shbuf_io:%p", shbuf_io);

    if (!shbuf_io)
        goto err1;
    shbuf = metal_io_phys_to_virt(shbuf_io, mem_table->mem_addr);

    /* TODO: can we have a wrapper for the following two functions? */
    vdev = remoteproc_create_virtio(rproc, vdev_index, role, rst_cb);
    if (!vdev)
    {
        TRACE(0, "failed remoteproc_create_virtio\r\n");
        goto err1;
    }

    TRACE(0, "initializing rpmsg shared buffer pool\r\n");
    /* Only RPMsg virtio master needs to initialize the shared buffers pool */
    rpmsg_virtio_init_shm_pool(&shpool, shbuf, mem_table->mem_size);

    TRACE(0, "initializing rpmsg vdev\r\n");
    /* RPMsg virtio slave can set shared buffers pool argument to NULL */
    ret = rpmsg_init_vdev(rpmsg_vdev, vdev, ns_bind_cb,
                          shbuf_io,
                          &shpool);
    if (ret)
    {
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

extern volatile uint32_t receive_flag;

void platform_poll(void const *priv)
{
    struct remoteproc *rproc = (struct remoteproc *)priv;
    unsigned int flags;

    (void)flags;

    while (1)
    {

        TRACE(0, "%s %p remoteproc_get_notification", __func__, rproc);
        remoteproc_get_notification(rproc, RSC_NOTIFY_ID_ANY);
        osDelay(100);
    }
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

static volatile int amp_state = 0;
void amp_set_peer_state(int state)
{
    amp_state = state;
}

int amp_wait_peer_ready(void)
{
    return amp_state;
}

void amp_notify_peer_ready(int state)
{
    A7_CMD_T cmd = {A7_CMD_TYPE_AMP_READY, state, 0};
#ifdef __ARM_ARCH_ISA_ARM
    a7_cmd_send2(&cmd);
#else
    mcu_cmd_send(&cmd);
#endif
}