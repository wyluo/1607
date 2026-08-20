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
/* This file populates resource table for BM remote
 * for use by the Linux Master */

#include <openamp/open_amp.h>
#include "bes_rsc_table.h"

/* Place resource table in special ELF section */
#define __section_t(S)          __attribute__((__section__(#S)))
#define __resource              //__section_t(.resource_table)

#define RPMSG_IPU_C0_FEATURES        1

/* VirtIO rpmsg device id */
#define VIRTIO_ID_RPMSG_             7

/* Remote supports Name Service announcement */
#define VIRTIO_RPMSG_F_NS           0

#define NUM_VRINGS                  0x02
#define VRING_ALIGN                 16
#define RING_TX                     FW_RSC_U32_ADDR_ANY
#define RING_RX                     FW_RSC_U32_ADDR_ANY
#define VRING_SIZE                  512

#define NUM_TABLE_ENTRIES           2

#define VDEV_SIZE                   0x4000

#define RESOURCE_TABLE_SIZE         0x1000

#define SHARED_MEM_SIZE             0x40000UL

#define SHARED_MEM_BASE             0x83C00000

#define RESOURCE_TABLE_BASE         (SHARED_MEM_BASE - RESOURCE_TABLE_SIZE)

#define SHARED_MEM_PA1              (RESOURCE_TABLE_BASE - SHARED_MEM_SIZE)

#define SHARED_MEM_PA0              (SHARED_MEM_PA1 - SHARED_MEM_SIZE)

#define VDEV1_VRING_TX_ADDRESS      (SHARED_MEM_PA0 - SHARED_MEM_SIZE)
#define VDEV1_VRING_RX_ADDRESS      (VDEV1_VRING_TX_ADDRESS - VDEV_SIZE)

#define VDEV1_START_ADDR            (VDEV1_VRING_RX_ADDRESS) // 0x83B77000

#define VDEV0_VRING_TX_ADDRESS      (VDEV1_START_ADDR - VDEV_SIZE)
#define VDEV0_VRING_RX_ADDRESS      (VDEV0_VRING_TX_ADDRESS - VDEV_SIZE)

#define VDEV0_START_ADDR             (VDEV0_VRING_RX_ADDRESS) //0x83B6F000

const struct remote_resource_table __resource resources = {
	/* Version */
	1,
	/* NUmber of table entries */
	NUM_TABLE_ENTRIES,
	/* reserved fields */
	{0, 0,},

	/* Offsets of rsc entries */
	{
		offsetof(struct remote_resource_table, rpmsg_vdev0),
		offsetof(struct remote_resource_table, rpmsg_vdev1),
	},

	/* Virtio device entry */
	{
		RSC_VDEV, VIRTIO_ID_RPMSG_, 0, RPMSG_IPU_C0_FEATURES, 0, 0, 0,
		NUM_VRINGS, {0, 0},
	},

	/* Vring rsc entry - part of vdev rsc entry */
	{RING_TX, VRING_ALIGN, VRING_SIZE, 1, 0},
	{RING_RX, VRING_ALIGN, VRING_SIZE, 2, 0},

	/* Virtio device entry */
	{
		RSC_VDEV, VIRTIO_ID_RPMSG_, 3, RPMSG_IPU_C0_FEATURES, 0, 0, 0,
		NUM_VRINGS, {0, 0},
	},

	/* Vring rsc entry - part of vdev rsc entry */
	{RING_TX, VRING_ALIGN, VRING_SIZE, 4, 0},
	{RING_RX, VRING_ALIGN, VRING_SIZE, 5, 0},
};

const struct remote_memory_map share_memory_table[NUM_TABLE_ENTRIES] = {
	{SHARED_MEM_PA0, SHARED_MEM_SIZE, VDEV0_VRING_RX_ADDRESS, VDEV0_VRING_TX_ADDRESS},
	{SHARED_MEM_PA1, SHARED_MEM_SIZE, VDEV1_VRING_RX_ADDRESS, VDEV1_VRING_TX_ADDRESS},
};

#include "hal_timer.h"

void *get_resource_table (int rsc_id, int *len)
{
	TRACE(0, "resource table ver: %d local: %p ", resources.version, &resources);

	struct remote_resource_table *rst_psram = (struct remote_resource_table *)(RESOURCE_TABLE_BASE);

	memcpy(rst_psram, &resources, sizeof(resources));

	while (rst_psram->offset[0] != resources.offset[0]) {
		TRACE(0, "VER l = %d, r = %d", resources.offset[0], rst_psram->offset[0]);
		hal_sys_timer_delay(MS_TO_TICKS(500));
	}

	(void)rsc_id;
	*len = sizeof(resources);
	// return &resources;
	return rst_psram;
}

void *get_memory_map (int dev_id)
{
	return (void *)&share_memory_table[dev_id];
}

