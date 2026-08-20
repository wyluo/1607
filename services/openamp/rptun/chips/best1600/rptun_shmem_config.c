#include <sys/types.h>
#include <stdint.h>
#include <string.h>
#include <rptun/rptun_internel.h>
#include "rptun/chips/rptun_chips.h"
#include "hal_trace.h"

static bool is_rsc_inited(struct rptun_rsc_s *rsc)
{
    return (rsc->rsc_tbl_hdr.ver == 1 && rsc->rsc_tbl_hdr.num == 1 &&
            rsc->offset[0] == offsetof(struct rptun_rsc_s, rpmsg_vdev));
}

int bes_shmem_setup_ipc_buffer(int role, uint32_t rsc_addr, uint32_t out_buf)
{
    struct rptun_rsc_s *rsc;

    rsc = (void *)(uintptr_t) rsc_addr;
    if (!is_rsc_inited(rsc)) {
        /* memset(rsc, 0, sizeof(struct rptun_rsc_s)); */
        rsc->rsc_tbl_hdr.ver = 1;
        rsc->rsc_tbl_hdr.num = 1;
        rsc->offset[0] = offsetof(struct rptun_rsc_s, rpmsg_vdev);
        rsc->rpmsg_vdev.type = RSC_VDEV;
        rsc->rpmsg_vdev.id = VIRTIO_ID_RPMSG;
        rsc->rpmsg_vdev.dfeatures = 1 << VIRTIO_RPMSG_F_NS
            | 1 << VIRTIO_RPMSG_F_ACK | 1 << VIRTIO_RPMSG_F_BUFSZ;
        rsc->rpmsg_vdev.num_of_vrings = 2;
        rsc->rpmsg_vdev.notifyid = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vdev.config_len = sizeof(struct fw_rsc_config);
        rsc->rpmsg_vring0.align = 8;
        rsc->rpmsg_vring0.num = 8;
        rsc->rpmsg_vring0.notifyid = RSC_NOTIFY_ID_ANY;
        rsc->rpmsg_vring1.align = 8;
        rsc->rpmsg_vring1.num = 8;
        rsc->rpmsg_vring1.notifyid = RSC_NOTIFY_ID_ANY;
        rsc->config.r2h_buf_size = 0x200;
        rsc->config.h2r_buf_size = 0x200;
    }

    if (role == RPTUN_ROLE_MASTER)
        rsc->rpmsg_vring0.da          = out_buf;
    else
        rsc->rpmsg_vring1.da          = out_buf;

    return 0;
}

