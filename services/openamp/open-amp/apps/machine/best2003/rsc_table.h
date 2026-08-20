/*
 * Copyright (c) 2014, Mentor Graphics Corporation
 * All rights reserved.
 *
 * Copyright (C) 2015 Xilinx, Inc.  All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* This file populates resource table for BM remote
 * for use by the Linux Master */

#ifndef RSC_TABLE_H_
#define RSC_TABLE_H_

#include <stddef.h>
#include <openamp/open_amp.h>

#if defined __cplusplus
extern "C" {
#endif

#define NO_RESOURCE_ENTRIES         1

#define NUM_TABLE_ENTRIES           1

/*  // real sizeof struct vring ~= 0x1B8, so set to 0x200
    sizeof(struct vring) +
    (struct vring_desc)=16*VRING_SIZE +
    max(struct vring_avail)=4+2*VRING_SIZE +
    max(struct vring_used)=4+8*VRING_SIZE
*/
#define VRING_BUF_SIZE              0x200
/*
    shbuf is after vring rx/tx, only HOST manage the shbuf, REMOTE should not alloc buffer from shbuf
*/
#define SHARED_MEM_SIZE             (OPENAMP_SHBUF_SIZE-VRING_BUF_SIZE*2)

/* Resource table for the given remote */
struct remote_resource_table {
	unsigned int version;
	unsigned int num;
	unsigned int reserved[2];
	unsigned int offset[NO_RESOURCE_ENTRIES];
	/* rpmsg vdev entry */
	struct fw_rsc_vdev rpmsg_vdev;
	struct fw_rsc_vdev_vring rpmsg_vring0;
	struct fw_rsc_vdev_vring rpmsg_vring1;
}__attribute__((aligned(8)));

struct remote_memory_map {
	unsigned int mem_addr;
	unsigned int mem_size;
	unsigned int vring_rx_addr;
	unsigned int vring_tx_addr;
} __attribute__((packed, aligned(0x100)));

void *get_resource_table (int rsc_id, int *len);
void *get_memory_map (int dev_id);

#if defined __cplusplus
}
#endif

#endif /* RSC_TABLE_H_ */
