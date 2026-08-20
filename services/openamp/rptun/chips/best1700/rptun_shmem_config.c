/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include <stdio.h>
#include <stdlib.h>
//#include <nuttx/arch.h>
//#include <nuttx/board.h>
//#include <nuttx/userspace.h>

//#include <arch/board/board.h>

#include <string.h>
//#include <debug.h>
//#include <nuttx/mm/mm.h>
//#include <nuttx/rptun/rptun.h>
//#include <nuttx/syslog/syslog_rpmsg.h>

#include <sys/types.h>
#include <stdint.h>
#include <string.h>
#include <rptun/rptun_internel.h>
#include "system_subsys.h"
#include "hal_trace.h"
#include "rptun_shmem_config.h"

#include "plat_addr_map.h"

#undef _alert
#define _alert(fmt,...) hal_trace_printf(0,fmt,##__VA_ARGS__)

#define SYS_SHMEM_BASE  (AON_RAM_BASE+0x1000)
#define SYS_SHMEM_LEN   (0xA000)

#define AP2BTH_SHMEM_ADDR       (SYS_SHMEM_BASE)
#define AP2BTH_SHMEM_LEN        (10 * 1024 + 768)

#define AP2CP_SHMEM_ADDR        (AP2BTH_SHMEM_ADDR + AP2BTH_SHMEM_LEN)
#define AP2CP_SHMEM_LEN         (10 * 1024 + 768)

#define AP2DSP_SHMEM_ADDR       (AP2CP_SHMEM_ADDR + AP2CP_SHMEM_LEN)
#define AP2DSP_SHMEM_LEN        (10 * 1024 + 768)

#define AP2BTH_SYSLOG_BUFFER    (AP2DSP_SHMEM_ADDR + AP2DSP_SHMEM_LEN)
#define AP2BTH_SYSLOG_LEN       (2048)
#define AP2CP_SYSLOG_BUFFER     (AP2BTH_SYSLOG_BUFFER + AP2BTH_SYSLOG_LEN)
#define AP2CP_SYSLOG_LEN        (2048)

#define SHMEM_RESERVED_ADDR     (AP2CP_SYSLOG_BUFFER + AP2CP_SYSLOG_LEN)
#define SHMEM_RESERVED_LEN      (1 * 1024)

#if (SHMEM_RESERVED_ADDR+SHMEM_RESERVED_LEN)>(SYS_SHMEM_BASE+SYS_SHMEM_LEN)
#error "error bad SYS_SHMEM_LEN"
#endif

#define BES_RPTUN_HEAP_START    (SYS_SHMEM_BASE)

__attribute__((unused)) void bes_rptun_heap_init(void)
{
    _alert("BES_RPTUN_HEAP_START:%p\r\n", (void *)BES_RPTUN_HEAP_START);
#if 1//defined(CONFIG_BES1700_AP)
    memset((void *)BES_RPTUN_HEAP_START, 0, SYS_SHMEM_LEN);
#endif
}

int bes_global_shmem_get_ap2bth_shmem(unsigned int *addr, unsigned int *len)
{
    if (addr != NULL)
        *addr = AP2BTH_SHMEM_ADDR;
    if (len != NULL)
        *len = AP2BTH_SHMEM_LEN;
    return 0;
}

int bes_global_shmem_get_ap2cp_shmem(unsigned int *addr, unsigned int *len)
{
    if (addr != NULL)
        *addr = AP2CP_SHMEM_ADDR;
    if (len != NULL)
        *len = AP2CP_SHMEM_LEN;
    return 0;
}

int bes_global_shmem_get_ap2dsp_shmem(unsigned int *addr, unsigned int *len)
{
    if (addr != NULL)
        *addr = AP2DSP_SHMEM_ADDR;
    if (len != NULL)
        *len = AP2DSP_SHMEM_LEN;
    return 0;
}

#if 0
int bes_global_shmem_get_ns2se_shmem(unsigned int *addr, unsigned int *len)
{
    if (addr != NULL)
        *addr = SYS2TEE_SHMEM_ADDR;
    if (len != NULL)
        *len = SYS2TEE_SHMEM_LEN;
    return 0;
}

int bes_global_shmem_get_audio_shmem(unsigned int *addr, unsigned int *len)
{
    *addr = AUDIO_DMA_SHMEM_ADDR;
    *len = AUDIO_DMA_SHMEM_LEN;

    return 0;
}
#endif

int bes_global_shmem_get_bth_syslogbuffer(unsigned int *addr, unsigned int *len)
{
    if (addr != NULL)
        *addr = AP2BTH_SYSLOG_BUFFER;
    if (len != NULL)
        *len = AP2BTH_SYSLOG_LEN;
    return 0;
}


int bes_global_shmem_get_cp_syslogbuffer(unsigned int *addr, unsigned int *len)
{
    if (addr != NULL)
        *addr = AP2CP_SYSLOG_BUFFER;
    if (len != NULL)
        *len = AP2CP_SYSLOG_LEN;
    return 0;
}

__attribute__((unused)) int bes_global_shmem_setup_syslog_buffer(void)
{
#if defined(CONFIG_SYSLOG_RPMSG)
    unsigned int addr;
    unsigned int len;

#if defined(CONFIG_BES1700_BTH) || defined(CONFIG_BES1700_AUDIO)
    bes_global_shmem_get_bth_syslogbuffer(&addr, &len);
#elif defined(CONFIG_BES1700_CP)
    bes_global_shmem_get_cp_syslogbuffer(&addr, &len);
#elif defined(CONFIG_ARCH_TRUSTZONE_SECURE)
    static char syslogbuffer[4096];
    addr = (unsigned int)syslogbuffer;
    len  = sizeof(syslogbuffer);
#endif
    //syslog_rpmsg_init_early((void *)addr, len);
#endif
    return 0;
}

static bool is_rsc_inited(struct rptun_rsc_s *rsc)
{
    return (rsc->rsc_tbl_hdr.ver == 1 && rsc->rsc_tbl_hdr.num == 1 &&
            rsc->offset[0] == offsetof(struct rptun_rsc_s, rpmsg_vdev));
}

static unsigned int __ALIGNED(8) rpmsg_vring_master[8 * 1024];

__attribute__((unused)) int bes_global_shmem_setup_ipc_buffer(void)
{
    uint32_t rptun_shmem_base;
    struct rptun_rsc_s *rsc;
    bes_rptun_heap_init();

    /* setup ap2tee resource table */
#if SYS2TEE_SHMEM_LEN
    bes_global_shmem_get_ns2se_shmem((unsigned int *)&rptun_shmem_base, NULL);
    rsc = (void *)(uintptr_t)rptun_shmem_base;
    if (!is_rsc_inited(rsc)) {
        memset(rsc, 0, sizeof(struct rptun_rsc_s));
        rsc->rsc_tbl_hdr.ver          = 1;
        rsc->rsc_tbl_hdr.num          = 1;
        rsc->offset[0]                = offsetof(struct rptun_rsc_s,
                                        rpmsg_vdev);
        rsc->rpmsg_vdev.type          = RSC_VDEV;
        rsc->rpmsg_vdev.id            = VIRTIO_ID_RPMSG;
        rsc->rpmsg_vdev.dfeatures     = 1 << VIRTIO_RPMSG_F_NS
                                        | 1 << VIRTIO_RPMSG_F_ACK
                                        | 1 << VIRTIO_RPMSG_F_BUFSZ;
        //| VIRTIO_RING_F_MUST_NOTIFY;
        rsc->rpmsg_vdev.num_of_vrings = 2;
        rsc->rpmsg_vdev.notifyid      = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vdev.config_len    = sizeof(struct fw_rsc_config);
        rsc->rpmsg_vring0.align       = 8;
        rsc->rpmsg_vring0.num         = 8;
        rsc->rpmsg_vring0.notifyid    = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vring1.align       = 8;
        rsc->rpmsg_vring1.num         = 8;
        rsc->rpmsg_vring1.notifyid    = RSC_NOTIFY_ID_ANY;
        rsc->config.r2h_buf_size      = 0x100;
        rsc->config.h2r_buf_size      = 0x100;
#if SYS2TEE_SHMEM_LEN < (0x100*2*8)
#error "SYS2TEE_SHMEM_LEN too small than ring buffer";
#endif
    }
#endif

    /* setup ap2bth resource table */
#if AP2BTH_SHMEM_LEN
    bes_global_shmem_get_ap2bth_shmem((unsigned int *)&rptun_shmem_base, NULL);
    rsc = (void *)(uintptr_t)rptun_shmem_base;
    if (!is_rsc_inited(rsc)) {
        memset(rsc, 0, sizeof(struct rptun_rsc_s));
        rsc->rsc_tbl_hdr.ver          = 1;
        rsc->rsc_tbl_hdr.num          = 1;
        rsc->offset[0]                = offsetof(struct rptun_rsc_s,
                                        rpmsg_vdev);
        rsc->rpmsg_vdev.type          = RSC_VDEV;
        rsc->rpmsg_vdev.id            = VIRTIO_ID_RPMSG;
        rsc->rpmsg_vdev.dfeatures     = 1 << VIRTIO_RPMSG_F_NS
                                        | 1 << VIRTIO_RPMSG_F_ACK
                                        | 1 << VIRTIO_RPMSG_F_BUFSZ;
        //| VIRTIO_RING_F_MUST_NOTIFY;
        rsc->rpmsg_vdev.num_of_vrings = 2;
        rsc->rpmsg_vdev.notifyid      = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vdev.config_len    = sizeof(struct fw_rsc_config);
        rsc->rpmsg_vring0.align       = 8;
        rsc->rpmsg_vring0.num         = 8;
        rsc->rpmsg_vring0.notifyid    = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vring1.align       = 8;
        rsc->rpmsg_vring1.num         = 8;
        rsc->rpmsg_vring1.notifyid    = RSC_NOTIFY_ID_ANY;
        rsc->config.r2h_buf_size      = 0x200;
        rsc->config.h2r_buf_size      = 0x200;
#if AP2BTH_SHMEM_LEN < (0x200*2*8)
#error "AP2BTH_SHMEM_LEN too small than ring buffer";
#endif
    }
#endif

    /* setup ap2cp resource table */
#if AP2CP_SHMEM_LEN
    bes_global_shmem_get_ap2cp_shmem((unsigned int *)&rptun_shmem_base, NULL);
    rsc = (void *)(uintptr_t)rptun_shmem_base;
    if (!is_rsc_inited(rsc)) {
        memset(rsc, 0, sizeof(struct rptun_rsc_s));
        rsc->rsc_tbl_hdr.ver          = 1;
        rsc->rsc_tbl_hdr.num          = 1;
        rsc->offset[0]                = offsetof(struct rptun_rsc_s,
                                        rpmsg_vdev);
        rsc->rpmsg_vdev.type          = RSC_VDEV;
        rsc->rpmsg_vdev.id            = VIRTIO_ID_RPMSG;
        rsc->rpmsg_vdev.dfeatures     = 1 << VIRTIO_RPMSG_F_NS
                                        | 1 << VIRTIO_RPMSG_F_ACK
                                        | 1 << VIRTIO_RPMSG_F_BUFSZ;
        //| VIRTIO_RING_F_MUST_NOTIFY;
        rsc->rpmsg_vdev.num_of_vrings = 2;
        rsc->rpmsg_vdev.notifyid      = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vdev.config_len    = sizeof(struct fw_rsc_config);
        rsc->rpmsg_vring0.align       = 8;
        rsc->rpmsg_vring0.num         = 8;
        rsc->rpmsg_vring0.notifyid    = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vring1.align       = 8;
        rsc->rpmsg_vring1.num         = 8;
        rsc->rpmsg_vring1.notifyid    = RSC_NOTIFY_ID_ANY;
        rsc->config.r2h_buf_size      = 0x200;
        rsc->config.h2r_buf_size      = 0x200;
#if AP2CP_SHMEM_LEN < (0x200*2*8)
#error "AP2CP_SHMEM_LEN too small than ring buffer";
#endif
    }
#endif

    /* setup ap2dsp resource table */
#if AP2DSP_SHMEM_LEN
    bes_global_shmem_get_ap2dsp_shmem((unsigned int *)&rptun_shmem_base, NULL);
    rsc = (void *)(uintptr_t)rptun_shmem_base;
    if (!is_rsc_inited(rsc)) {
        /*memset(rsc, 0, sizeof(struct rptun_rsc_s));*/
        rsc->rsc_tbl_hdr.ver          = 1;
        rsc->rsc_tbl_hdr.num          = 1;
        rsc->offset[0]                = offsetof(struct rptun_rsc_s,
                                        rpmsg_vdev);
        rsc->rpmsg_vdev.type          = RSC_VDEV;
        rsc->rpmsg_vdev.id            = VIRTIO_ID_RPMSG;
        rsc->rpmsg_vdev.dfeatures     = 1 << VIRTIO_RPMSG_F_NS
                                        | 1 << VIRTIO_RPMSG_F_ACK
                                        | 1 << VIRTIO_RPMSG_F_BUFSZ;
        rsc->rpmsg_vdev.num_of_vrings = 2;
        rsc->rpmsg_vdev.notifyid      = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vdev.config_len    = sizeof(struct fw_rsc_config);
        rsc->rpmsg_vring0.align       = 8;
        rsc->rpmsg_vring0.num         = 8;
        rsc->rpmsg_vring0.notifyid    = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vring1.align       = 8;
        rsc->rpmsg_vring1.num         = 8;
        rsc->rpmsg_vring1.notifyid    = RSC_NOTIFY_ID_ANY;
        rsc->config.r2h_buf_size      = 0x200;
        rsc->config.h2r_buf_size      = 0x200;
#if 1//def RPMSG_ROLE_MASTER
        rsc->rpmsg_vring0.da          = (uint32_t)rpmsg_vring_master;
#else
        //rsc->rpmsg_vring1.da          = out_buf;
#endif
#if AP2DSP_SHMEM_LEN < (0x200*2*8)
#error "AP2DSP_SHMEM_LEN too small than ring buffer";
#endif
    }
#endif

    _alert("bes_global_shmem_setup_ipc_buffer exit\r\n");
    return 0;
}

