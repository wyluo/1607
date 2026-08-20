/*
 * Copyright (c) 2014, Mentor Graphics Corporation
 * All rights reserved.
 * Copyright (c) 2015 Xilinx, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/* This file populates resource table for BM remote
 * for use by the Linux Master */

#include <openamp/open_amp.h>
#include "rsc_table.h"
#include "plat_addr_map.h"

#ifdef __ARM_ARCH_ISA_ARM
/* Place resource table in special ELF section */
#define __section_t(S)          __attribute__((__section__(#S)))
#define __resource              __section_t(.resource_table)
extern uint32_t __resource_table_start__[];
extern uint32_t __resource_table_end__[];
#define VRING_SIZE                  8
#define NUM_VRINGS                  0x02
#define VRING_ALIGN                 0x08
#define RING_TX                     (PSRAMUHS_C_TO_NC((uint32_t)__resource_table_end__ + 0))
#define RING_RX                     (RING_TX + VRING_BUF_SIZE)
#define SHARED_MEM_PA0              (RING_RX + VRING_BUF_SIZE)
#define VDEV0_VRING_RX_ADDRESS      RING_RX
#define VDEV0_VRING_TX_ADDRESS      RING_TX

#define RPMSG_IPU_C0_FEATURES        1

/* VirtIO rpmsg device id */
#define VIRTIO_ID_RPMSG_             7

/* Remote supports Name Service announcement */
#define VIRTIO_RPMSG_F_NS           0

struct remote_resource_table __resource a7resources = {
	/* Version */
	1,

	/* NUmber of table entries */
	NUM_TABLE_ENTRIES,
	/* reserved fields */
	{0, 0,},

	/* Offsets of rsc entries */
	{
	 offsetof(struct remote_resource_table, rpmsg_vdev),
	 },

	/* Virtio device entry */
	{ RSC_VDEV, VIRTIO_ID_RPMSG_, VIRTIO_ID_RPMSG, RPMSG_IPU_C0_FEATURES, 0, sizeof(struct fw_rsc_config), 0, NUM_VRINGS, {0, 0},},

	/* Vring rsc entry - part of vdev rsc entry */
	{RING_TX, VRING_ALIGN, VRING_SIZE, 1, 0},
	{RING_RX, VRING_ALIGN, VRING_SIZE, 2, 0},
};

const struct remote_memory_map share_memory_table[NUM_TABLE_ENTRIES] = {
	{SHARED_MEM_PA0, SHARED_MEM_SIZE, VDEV0_VRING_RX_ADDRESS, VDEV0_VRING_TX_ADDRESS},
};
#else
struct remote_memory_map share_memory_table[NUM_TABLE_ENTRIES];
#endif

void *get_resource_table (int rsc_id, int *len)
{
	(void) rsc_id;
	*len = sizeof(struct remote_resource_table);

#ifdef __ARM_ARCH_ISA_ARM
    // L1C_CleanInvalidateCacheRange(1, (uint32_t)rsc, (uint32_t)rsc+len);
    uint32_t rsc = PSRAMUHS_C_TO_NC((uint32_t)&a7resources);
    TRACE(0,"%s %d &a7resources:%p resource_table:0x%x ",__func__,__LINE__,&a7resources,rsc);
#else
    extern uint32_t a7_dsp_get_uncompressed_size(void);
    uint32_t rsc = PSRAMUHS_C_TO_NC(*(uint32_t *)(PSRAMUHS_BASE + a7_dsp_get_uncompressed_size() - 8));
#endif
    struct remote_resource_table *dump_rsc = (struct remote_resource_table *)rsc;
    TRACE(0,"%s %d version:%p ver:0x%x",__func__,__LINE__,&dump_rsc->version,dump_rsc->version);
    TRACE(0,"%s %d num:%p num:0x%x",__func__,__LINE__,&dump_rsc->num,dump_rsc->num);
    TRACE(0,"%s %d reserved:%p",__func__,__LINE__,&dump_rsc->reserved[0]);
    TRACE(0,"%s %d offset:%p offset:0x%x",__func__,__LINE__,&dump_rsc->offset[0],dump_rsc->offset[0]);
    TRACE(0,"%s %d rpmsg_vdev:%p",__func__,__LINE__,&dump_rsc->rpmsg_vdev);
    TRACE(0,"%s %d rpmsg_vdev type:%p type:0x%x ",__func__,__LINE__,&dump_rsc->rpmsg_vdev.type,dump_rsc->rpmsg_vdev.type);
    TRACE(0,"%s %d rpmsg_vdev id:%p id:0x%x",__func__,__LINE__,&dump_rsc->rpmsg_vdev.id,dump_rsc->rpmsg_vdev.id);
    TRACE(0,"%s %d rpmsg_vdev notifyid:%p notifyid:0x%x",__func__,__LINE__,&dump_rsc->rpmsg_vdev.notifyid,dump_rsc->rpmsg_vdev.notifyid);
    TRACE(0,"%s %d rpmsg_vdev dfeatures:%p dfeatures:0x%x",__func__,__LINE__,&dump_rsc->rpmsg_vdev.dfeatures,dump_rsc->rpmsg_vdev.dfeatures);
    TRACE(0,"%s %d rpmsg_vdev gfeatures:%p gfeatures:0x%x",__func__,__LINE__,&dump_rsc->rpmsg_vdev.gfeatures,dump_rsc->rpmsg_vdev.gfeatures);
    TRACE(0,"%s %d rpmsg_vdev config_len:%p config_len:0x%x",__func__,__LINE__,&dump_rsc->rpmsg_vdev.config_len,dump_rsc->rpmsg_vdev.config_len);
    TRACE(0,"%s %d rpmsg_vdev status:%p status:0x%x",__func__,__LINE__,&dump_rsc->rpmsg_vdev.status,dump_rsc->rpmsg_vdev.status);
    TRACE(0,"%s %d rpmsg_vdev num_of_vrings:%p num_of_vrings:0x%x",__func__,__LINE__,&dump_rsc->rpmsg_vdev.num_of_vrings,dump_rsc->rpmsg_vdev.num_of_vrings);
    TRACE(0,"%s %d rpmsg_vring0:%p da:0x%x",__func__,__LINE__,&dump_rsc->rpmsg_vring0,dump_rsc->rpmsg_vring0.da);
    TRACE(0,"%s %d rpmsg_vring1:%p da:0x%x",__func__,__LINE__,&dump_rsc->rpmsg_vring1,dump_rsc->rpmsg_vring1.da);

    return (void *)rsc;
}

void *get_memory_map (int dev_id)
{
#ifndef __ARM_ARCH_ISA_ARM
    extern uint32_t a7_dsp_get_uncompressed_size(void);
    uint32_t rsc = PSRAMUHS_C_TO_NC(*(uint32_t *)(PSRAMUHS_BASE + a7_dsp_get_uncompressed_size() - 8));
    struct remote_resource_table *dump_rsc = (struct remote_resource_table *)rsc;
    share_memory_table[0].mem_addr = dump_rsc->rpmsg_vring1.da + VRING_BUF_SIZE;
    share_memory_table[0].mem_size = SHARED_MEM_SIZE;
    share_memory_table[0].vring_rx_addr = dump_rsc->rpmsg_vring1.da;
    share_memory_table[0].vring_tx_addr = dump_rsc->rpmsg_vring0.da;
#endif
    return (void *)&share_memory_table[dev_id];
}
