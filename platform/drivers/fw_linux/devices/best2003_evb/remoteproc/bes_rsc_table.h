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

#ifndef RSC_TABLE_H_
#define RSC_TABLE_H_

#include <stddef.h>
#include <openamp/open_amp.h>

#if defined __cplusplus
extern "C" {
#endif

#define NO_RESOURCE_ENTRIES         8

/* Resource table for the given remote */
struct remote_resource_table {
	unsigned int version;
	unsigned int num;
	unsigned int reserved[2];
	unsigned int offset[NO_RESOURCE_ENTRIES];
	/* rpmsg vdev entry */
	struct fw_rsc_vdev rpmsg_vdev0;
	struct fw_rsc_vdev_vring rpmsg_vdev0_vring0;
	struct fw_rsc_vdev_vring rpmsg_vdev0_vring1;
	/* rpmsg vdev entry */
	struct fw_rsc_vdev rpmsg_vdev1;
	struct fw_rsc_vdev_vring rpmsg_vdev1_vring0;
	struct fw_rsc_vdev_vring rpmsg_vdev1_vring1;
}__attribute__((packed, aligned(0x100)));

struct remote_memory_map {
	unsigned int mem_addr;
	unsigned int mem_size;
	unsigned int vring_rx_addr;
	unsigned int vring_tx_addr;
} __attribute__((packed, aligned(0x100)));

void *get_memory_map (int dev_id);
void *get_resource_table (int rsc_id, int *len);

#if defined __cplusplus
}
#endif

#endif /* RSC_TABLE_H_ */
