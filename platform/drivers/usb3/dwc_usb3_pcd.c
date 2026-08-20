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
/**
 * This file implements the Peripheral Controller Driver.
 * The Peripheral Controller Driver (PCD) is responsible for translating
 * requests from the Function Driver into the appropriate actions on the
 * dwc_usb3 controller. It isolates the Function Driver from the specifics
 * of the controller by providing an API to the Function Driver.
 */
#include "cmsis_nvic.h"
#include "dwc_usb3_pcd.h"
#include "dwc_usb3_core.h"
#include "dwc_usb3_gadget.h"

/**
 * This routine allocates the TRBs for an EP.
 *
 * @param ep            The EP for the allocation.
 * @param num_trbs      Number of TRBs to allocate.
 * @param trb_type      Type of the TRB.
 * @param iso_intvl     bInterval if this is an Isoc EP.
 * @param link          True if the TRBs should be linked in a circular chain
 *                      (only supported for Isoc EPs for now).
 * @param trbs_dma_ret  The DMA address of the allocation is returned through
 *                      this pointer.
 * @return              The address of the allocated memory, or NULL if the
 *                      allocation fails.
 */
dwc_usb3_dma_desc_t *dwc_usb3_pcd_trb_alloc(dwc_usb3_pcd_ep_t *ep, int num_trbs,
        int trb_type, int iso_intvl, int link, dwc_dma_t *trbs_dma_ret)
{
    dwc_usb3_dma_desc_t *trbs, *cur_trb;
    dwc_dma_t trbs_dma;
    int size, i;
#ifdef DWC_TEST_ISOC_CHAIN
    int j;
#endif

#ifdef DWC_TEST_ISOC_CHAIN
    size = num_trbs * 3 * 16;
    if (link)
        size += 16 * 3;
#else
    size = num_trbs * 16;
    if (link)
        size += 16;
#endif

    trbs = cur_trb = dwc_usb3_gadget_alloc_dma(ep, size, &trbs_dma);
    if (!trbs)
        return NULL;

    /* Now initialize the TRBs */
    for (i = 0; i < num_trbs; i++, cur_trb++) {
        if (trb_type == UE_ISOCHRONOUS) {
#ifdef DWC_ISOC_INTR_MODERATION
            /*
             * For small intervals, only set the IOC bit in every
             * 8th TRB, for interrupt moderation purposes
             */
            if (iso_intvl > 3 || (i & 7) == 7 || i == num_trbs - 1)
#endif
                dwc_usb3_fill_desc(cur_trb, 0, 0, 0,
                           DWC_DSCCTL_TRBCTL_ISOC_1ST,
                           DWC_DSCCTL_IOC_BIT |
                           DWC_DSCCTL_IMI_BIT |
                           DWC_DSCCTL_CSP_BIT, 0);
#ifdef DWC_ISOC_INTR_MODERATION
            else
                dwc_usb3_fill_desc(cur_trb, 0, 0, 0,
                           DWC_DSCCTL_TRBCTL_ISOC_1ST,
                           DWC_DSCCTL_IMI_BIT |
                           DWC_DSCCTL_CSP_BIT, 0);
#endif
#ifdef DWC_TEST_ISOC_CHAIN
            /* Add 2 more TRBs per entry, chain them to the 1st */
            dwc_usb3_start_desc_chain(cur_trb);
            cur_trb++;

            for (j = 0; j < 2; j++, cur_trb++)
                dwc_usb3_fill_desc(cur_trb, 0, 0, 0,
                           DWC_DSCCTL_TRBCTL_ISOC,
                           DWC_DSCCTL_IMI_BIT |
                           DWC_DSCCTL_CSP_BIT |
                           DWC_DSCCTL_CHN_BIT, 0);
            cur_trb--;
            dwc_usb3_end_desc_chain(cur_trb);
#endif
        }

        /* For types other than Isoc, the TRBs are initialized just
         * before the transfer is started.
         */
    }

    if (link) {
        dwc_usb3_fill_desc(cur_trb, trbs_dma, 0, 0,
                   DWC_DSCCTL_TRBCTL_LINK, 0, 1);
    }

    /* Init the pcd_ep structure */
    ep->dwc_ep.dma_desc = trbs;
    ep->dwc_ep.dma_desc_dma = trbs_dma;
    ep->dwc_ep.desc_size = size;
    ep->dwc_ep.desc_link = link;
    ep->dwc_ep.num_desc = num_trbs;
    ep->dwc_ep.desc_avail = num_trbs;
    ep->dwc_ep.desc_idx = 0;
    ep->dwc_ep.hiber_desc_idx = 0;

    if (trbs_dma_ret)
        *trbs_dma_ret = trbs_dma;
    return trbs;
}

/**
 * This routine frees the TRBs allocated by dwc_usb3_pcd_trb_alloc().
 *
 * @param ep    The EP for the allocation.
 */
void dwc_usb3_pcd_trb_free(dwc_usb3_pcd_ep_t *ep)
{
    dwc_usb3_dma_desc_t *trbs;
    dwc_dma_t trbs_dma;
    int size;

    if (ep->dwc_ep.dma_desc) {
        trbs = ep->dwc_ep.dma_desc;
        trbs_dma = ep->dwc_ep.dma_desc_dma;
        size = ep->dwc_ep.desc_size;
        ep->dwc_ep.dma_desc = NULL;
        ep->dwc_ep.dma_desc_dma = 0;

        dwc_usb3_gadget_free_dma(ep, size, trbs, trbs_dma);
    }
}

/**
 * This routine assigns and fills in the TRBs for a request.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ep    The EP for the transfer.
 * @param req   The request that needs the TRBs.
 */
void dwc_usb3_pcd_fill_trbs(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
                dwc_usb3_pcd_req_t *req)
{
    dwc_usb3_dma_desc_t *desc;
    dwc_dma_t desc_dma;
    uint32_t len, tlen, pkts, ctrl;
    int i;

    if (ep == pcd->ep0)
        return;

    /* Get the next DMA Descriptor (TRB) for this EP */
    desc = ep->dwc_ep.dma_desc + ep->dwc_ep.desc_idx * req->dwc_req.numbuf;
    desc_dma = (dwc_dma_t)((unsigned long)ep->dwc_ep.dma_desc_dma +
        (unsigned long)ep->dwc_ep.desc_idx * req->dwc_req.numbuf * 16);

    if (++ep->dwc_ep.desc_idx >= ep->dwc_ep.num_desc)
        ep->dwc_ep.desc_idx = 0;
    ep->dwc_ep.desc_avail--;

    req->dwc_req.trb = desc;
    req->dwc_req.trbdma = desc_dma;

    pkts = 0;

    if (ep->dwc_ep.is_in) {
        /* For IN, TRB length is just xfer length */
        len = req->dwc_req.length;

        if (ep->dwc_ep.type == UE_ISOCHRONOUS &&
                pcd->speed == USB_SPEED_HIGH) {
            pkts = (len + ep->dwc_ep.maxpacket - 1)
                    / ep->dwc_ep.maxpacket;
            if (pkts)
                pkts--;
        }
    } else {
        /* For OUT, TRB length must be multiple of maxpacket */
        if ((ep->dwc_ep.type == UE_ISOCHRONOUS ||
                ep->dwc_ep.type == UE_INTERRUPT) &&
                        ep->dwc_ep.maxpacket != DWC_SS_MAX_PACKET_SIZE)
            /* Might not be power of 2, so use (expensive?)
             * divide/multiply
             */
            len = ((req->dwc_req.length + ep->dwc_ep.maxpacket - 1)
                   / ep->dwc_ep.maxpacket) * ep->dwc_ep.maxpacket;
        else
            /* Must be power of 2, use cheap AND */
            len = (req->dwc_req.length + ep->dwc_ep.maxpacket - 1)
                  & ~(ep->dwc_ep.maxpacket - 1);

        req->dwc_req.length = len;
    }

    /* DMA Descriptor Setup */
    for (i = 0; i < req->dwc_req.numbuf; i++, desc++) {
        if (ep->dwc_ep.type == UE_ISOCHRONOUS) {
            if (i != req->dwc_req.numbuf - 1) {
                tlen = req->dwc_req.buflen[i];
                len -= tlen;
            } else {
                tlen = len;
            }

            if (i == 0)
                tlen |= pkts << DWC_DSCSTS_PCM1_SHIFT;

            dwc_usb3_fill_desc(desc, req->dwc_req.bufdma[i], tlen,
                       0, 0, 0, i != 0);
        } else {
            if (i != req->dwc_req.numbuf - 1) {
                ctrl = 0;
                tlen = req->dwc_req.buflen[i];
                len -= tlen;
            } else {
                ctrl = DWC_DSCCTL_LST_BIT;
                tlen = len;
            }

            dwc_usb3_fill_desc(desc, req->dwc_req.bufdma[i], tlen,
                       req->dwc_req.stream,
                       DWC_DSCCTL_TRBCTL_NORMAL, ctrl,
                       i != 0);
        }
    }

    /* Must do this last! */
    desc = req->dwc_req.trb;
    dwc_usb3_enable_desc(desc);
}

/**
 * This routine configures EP0 OUT to receive SETUP packets and configures
 * EP0 IN for transmitting packets.
 *
 * @param pcd           Programming view of dwc_usb3 peripheral controller.
 * @param restore       True if restoring endpoint state after hibernation.
 */
void dwc_usb3_ep0_activate(dwc_usb3_pcd_t *pcd, int restore)
{
    uint32_t diepcfg0, doepcfg0, diepcfg1, doepcfg1;
    uint32_t diepcfg2 = 0, doepcfg2 = 0;
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;

    //USB3_DEBUG("%s()\n", __func__);

    diepcfg0 = DWC_USB3_EP_TYPE_CONTROL << DWC_EPCFG0_EPTYPE_SHIFT;
    diepcfg1 = DWC_EPCFG1_XFER_CMPL_BIT | DWC_EPCFG1_XFER_IN_PROG_BIT |
           DWC_EPCFG1_XFER_NRDY_BIT | DWC_EPCFG1_EP_DIR_BIT;

    doepcfg0 = DWC_USB3_EP_TYPE_CONTROL << DWC_EPCFG0_EPTYPE_SHIFT;
    doepcfg1 = DWC_EPCFG1_XFER_CMPL_BIT | DWC_EPCFG1_XFER_IN_PROG_BIT |
           DWC_EPCFG1_XFER_NRDY_BIT;

    /* Default to MPS of 512 (will reconfigure after ConnectDone event) */
    diepcfg0 |= DWC_MAX_EP0_SIZE << DWC_EPCFG0_MPS_SHIFT;
    doepcfg0 |= DWC_MAX_EP0_SIZE << DWC_EPCFG0_MPS_SHIFT;

#ifdef DWC_UTE
    pcd->ep0->dwc_ep.tx_fifo_num = pcd->txf_map[1];
#endif
    diepcfg0 |= pcd->ep0->dwc_ep.tx_fifo_num << DWC_EPCFG0_TXFNUM_SHIFT;

    if (restore) {
        diepcfg0 |= DWC_CFG_ACTION_RESTORE
                    << DWC_EPCFG0_CFG_ACTION_SHIFT;
        diepcfg2 = pcd->ep0_in_save_state;
        //USB3_DEBUG("IN restore state=%08x\n", diepcfg2);
        doepcfg0 |= DWC_CFG_ACTION_RESTORE
                    << DWC_EPCFG0_CFG_ACTION_SHIFT;
        doepcfg2 = pcd->ep0_out_save_state;
        //USB3_DEBUG("OUT restore state=%08x\n", doepcfg2);
    }

    /*
     * Issue "DEPCFG" command to EP0-OUT
     */
    USB3_DEBUG("pcd_speed:%d", pcd->speed);
    ep_reg = &pcd->out_ep_regs[0];
    dwc_usb3_dis_usb2_suspend(pcd);

    /* If core is version 1.09a or later */
    if ((pcd->usb3_dev->snpsid & 0xffff) >= 0x109a) {
        /* Must issue DEPSTRTNEWCFG command first */
        dwc_usb3_dep_startnewcfg(pcd, ep_reg, 0);
    }

    dwc_usb3_dep_cfg(pcd, ep_reg, doepcfg0, doepcfg1, doepcfg2);
    //Issue "DEPSTRMCFG" command to EP0-OUT
    /* One stream */
    dwc_usb3_dep_xfercfg(pcd, ep_reg, 1);
    //Issue "DEPCFG" command to EP0-IN

    ep_reg = &pcd->in_ep_regs[0];
    dwc_usb3_dep_cfg(pcd, ep_reg, diepcfg0, diepcfg1, diepcfg2);
    //Issue "DEPSTRMCFG" command to EP0-IN

    /* One stream */
    dwc_usb3_dep_xfercfg(pcd, ep_reg, 1);

    dwc_usb3_ena_usb2_suspend(pcd);
    pcd->ep0->dwc_ep.active = 1;
}

/**
 * This routine activates an EP. The Device EP control registers for the EP
 * are configured as defined in the EP structure.
 *
 * @param pcd           Programming view of dwc_usb3 peripheral controller.
 * @param ep            The EP to activate.
 * @param restore       True if restoring endpoint state after hibernation.
 */
void dwc_usb3_ep_activate(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
              int restore)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg, *ep0_reg;
    uint32_t depcfg0, depcfg1, depcfg2 = 0;

//    USB3_DEBUG("%s() EP%d-%s\n", __func__, ep->dwc_ep.num,
//           (ep->dwc_ep.is_in ? "IN" : "OUT"));

    ep->dwc_ep.hiber_desc_idx = 0;

#ifdef DWC3_STAR_9000463548_WORKAROUND
    if (pcd->configuring)
        goto skip;
#endif
    /*
     * Get the appropriate EP registers
     */
    if (ep->dwc_ep.is_in)
        ep_reg = ep->dwc_ep.in_ep_reg;
    else
        ep_reg = ep->dwc_ep.out_ep_reg;

    dwc_usb3_dis_usb2_suspend(pcd);

    /* If this is first EP enable (ie. start of a new configuration) */
    if (!pcd->eps_enabled) {

#ifdef DWC3_STAR_9000463548_WORKAROUND
        dwc_usb3_dev_ep_regs_t __iomem *eptmp_reg;
        dwc_usb3_pcd_ep_t *eptmp;
        int i;

        /* For the workaround, we must wait for all EndXfers on all EPs
         * to complete before continuing
         */
        for (i = 0; i < pcd->num_in_eps; i++) {
            eptmp = pcd->in_ep[i];
            USB3_INFO("dwc IN EP%d=%lx tri-in=%d\n",
                   i, (unsigned long)eptmp, eptmp->dwc_ep.tri_in);
            if (eptmp->dwc_ep.tri_in) {
                eptmp_reg = eptmp->dwc_ep.in_ep_reg;
                eptmp->dwc_ep.condition = 0;
                dwc_usb3_dep_wait_endxfer(pcd, eptmp_reg,
                        &eptmp->dwc_ep.condition);
                eptmp->dwc_ep.tri_in = 0;
            }
        }

        for (i = 0; i < pcd->num_out_eps; i++) {
            eptmp = pcd->out_ep[i];
            USB3_INFO("dwc OUT EP%d=%lx tri-out=%d\n",
                   i, (unsigned long)eptmp, eptmp->dwc_ep.tri_out);
            if (eptmp->dwc_ep.tri_out) {
                eptmp_reg = eptmp->dwc_ep.out_ep_reg;
                eptmp->dwc_ep.condition = 0;
                dwc_usb3_dep_wait_endxfer(pcd, eptmp_reg,
                        &eptmp->dwc_ep.condition);
                eptmp->dwc_ep.tri_out = 0;
            }
        }
#endif
        pcd->eps_enabled = 1;

        /* NOTE: When setting a new configuration, we must issue a
         * "DEPCFG" command to physical EP1 (logical EP0-IN) first.
         * This resets the core's Tx FIFO mapping table
         */
        depcfg0 = DWC_USB3_EP_TYPE_CONTROL << DWC_EPCFG0_EPTYPE_SHIFT;
        depcfg0 |= DWC_CFG_ACTION_MODIFY << DWC_EPCFG0_CFG_ACTION_SHIFT;
        //this for EP0
        depcfg1 = DWC_EPCFG1_XFER_CMPL_BIT | DWC_EPCFG1_XFER_IN_PROG_BIT
            | DWC_EPCFG1_XFER_NRDY_BIT | DWC_EPCFG1_EP_DIR_BIT;

        switch (pcd->speed) {
        case USB_SPEED_SUPER:
            depcfg0 |= 512 << DWC_EPCFG0_MPS_SHIFT;
            break;

        case USB_SPEED_HIGH:
        case USB_SPEED_FULL:
            depcfg0 |= 64 << DWC_EPCFG0_MPS_SHIFT;
            break;

        case USB_SPEED_LOW:
            depcfg0 |= 8 << DWC_EPCFG0_MPS_SHIFT;
            break;
        }

        ep0_reg = &pcd->in_ep_regs[0];
        dwc_usb3_dep_cfg(pcd, ep0_reg, depcfg0, depcfg1, 0);

        /* If core is version 1.09a or later */
        if ((pcd->usb3_dev->snpsid & 0xffff) >= 0x109a) {
            /* Must issue DEPSTRTNEWCFG command first */
            ep0_reg = &pcd->out_ep_regs[0];
            dwc_usb3_dep_startnewcfg(pcd, ep0_reg, 2);
        }
    }

    /*
     * Issue "DEPCFG" command to EP
     */
    depcfg0 = ep->dwc_ep.type << DWC_EPCFG0_EPTYPE_SHIFT;
    depcfg0 |= ep->dwc_ep.maxpacket << DWC_EPCFG0_MPS_SHIFT;

    if (ep->dwc_ep.is_in) {
#ifdef DWC_UTE
        ep->dwc_ep.tx_fifo_num = pcd->txf_map[ep->dwc_ep.phys];
#endif
        depcfg0 |= ep->dwc_ep.tx_fifo_num << DWC_EPCFG0_TXFNUM_SHIFT;
    }

    if (pcd->usb3_dev->core_params->burst) {
//        USB3_DEBUG("Setting maxburst to %u\n",
//               ep->dwc_ep.maxburst);
        depcfg0 |= ep->dwc_ep.maxburst << DWC_EPCFG0_BRSTSIZ_SHIFT;
    }

    if (restore) {
        depcfg0 |= DWC_CFG_ACTION_RESTORE
                    << DWC_EPCFG0_CFG_ACTION_SHIFT;
        depcfg2 = ep->dwc_ep.save_state;
    }

    depcfg1 = ep->dwc_ep.num << DWC_EPCFG1_EP_NUM_SHIFT;
    if (ep->dwc_ep.is_in)
        depcfg1 |= DWC_EPCFG1_EP_DIR_BIT;

    /*Software can either set up transfers before the host attempts to move data on an endpoint (preset
     *transfers) or can set up transfers on demand (on-demand transfers). When using preset transfers,
     *software can safely disable the XferNotReady event in the endpoint configuration
     */
    depcfg1 |= DWC_EPCFG1_XFER_CMPL_BIT;
    depcfg1 |= DWC_EPCFG1_XFER_IN_PROG_BIT;
    depcfg1 |= DWC_EPCFG1_XFER_NRDY_BIT;
//    USB3_DEBUG("Setting bInterval-1 to %u\n",
//             ep->dwc_ep.intvl);
    depcfg1 |= ep->dwc_ep.intvl << DWC_EPCFG1_BINTERVAL_SHIFT;

    if (ep->dwc_ep.num_streams) {
//        USB3_DEBUG("Setting stream-capable bit\n");
        depcfg1 |= DWC_EPCFG1_STRM_CAP_BIT;
    }

    if (pcd->usb3_dev->core_params->ebc) {
        if (pcd->speed == USB_SPEED_SUPER ||
            pcd->speed == USB_SPEED_HIGH) {
//            USB3_DEBUG("Setting EBC enable bit\n");
            depcfg1 |= DWC_EPCFG1_EBC_MODE_BIT;
        }
    }

    /* Save the DEPCFG parameters for later */
    if (ep->dwc_ep.is_in) {
        ep->dwc_ep.param0in = depcfg0 & ~DWC_EPCFG0_CFG_ACTION_BITS;
        ep->dwc_ep.param1in = depcfg1;
    } else {
        ep->dwc_ep.param0out = depcfg0 & ~DWC_EPCFG0_CFG_ACTION_BITS;
        ep->dwc_ep.param1out = depcfg1;
    }

    dwc_usb3_dep_cfg(pcd, ep_reg, depcfg0, depcfg1, depcfg2);

    /*
     * Issue "DEPSTRMCFG" command to EP
     */

    /* If this EP hasn't been enabled yet in this configuration */
    if (!ep->dwc_ep.ena_once) {
        ep->dwc_ep.ena_once = 1;

        /* One stream */
//        USB3_DEBUG("Setting 1 stream resource\n");
        dwc_usb3_dep_xfercfg(pcd, ep_reg, 1);
    }

    dwc_usb3_ena_usb2_suspend(pcd);

#ifdef DWC3_STAR_9000463548_WORKAROUND
skip:
#endif
    /* Enable EP in DALEPENA reg */
    dwc_usb3_core_enable_ep(pcd, ep);

    ep->dwc_ep.active = 1;
    ep->dwc_ep.stall_clear_flag = 0;
}

/**
 * This routine reactivates an EP in software, only call in soft-init
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ep    The EP to deactivate.
 */
void dwc_usb3_ep_reactivate(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep)
{
    //dwc_usb3_dev_ep_regs_t __iomem  *ep0_reg;

    USB3_DEBUG("%s() EP%d-%s\n", __func__, ep->dwc_ep.num,
           (ep->dwc_ep.is_in ? "IN" : "OUT"));

    ep->dwc_ep.hiber_desc_idx = 0;

//    dwc_usb3_dis_usb2_suspend(pcd);

    /* If this is first EP enable (ie. start of a new configuration) */
    if (!pcd->eps_enabled) {
        pcd->eps_enabled = 1;
        /* NOTE: When setting a new configuration, we must issue a
         * "DEPCFG" command to physical EP1 (logical EP0-IN) first.
         * This resets the core's Tx FIFO mapping table
         */
        /* If core is version 1.09a or later */
//        if ((pcd->usb3_dev->snpsid & 0xffff) >= 0x109a) {
//            /* Must issue DEPSTRTNEWCFG command first */
//            ep0_reg = &pcd->out_ep_regs[0];
//            dwc_usb3_dep_startnewcfg(pcd, ep0_reg, 2);
//        }
    }

    /* If this EP hasn't been enabled yet in this configuration */
    if (!ep->dwc_ep.ena_once) {
        ep->dwc_ep.ena_once = 1;
    }

//    dwc_usb3_ena_usb2_suspend(pcd);

    /* Enable EP in DALEPENA reg */
//    dwc_usb3_core_enable_ep(pcd, ep);
    ep->dwc_ep.active = 1;
    ep->dwc_ep.stall_clear_flag = 0;
}

/**
 * This routine deactivates an EP.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ep    The EP to deactivate.
 */
static void ep_deactivate(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
    uint8_t tri;

    USB3_DEBUG("%s() EP%d-%s\n", __func__, ep->dwc_ep.num,
           (ep->dwc_ep.is_in ? "IN" : "OUT"));
    /*
     * Get the appropriate EP registers
     */
    if (ep->dwc_ep.is_in) {
        ep_reg = ep->dwc_ep.in_ep_reg;
        tri = ep->dwc_ep.tri_in;
        ep->dwc_ep.tri_in = 0;
    } else {
        ep_reg = ep->dwc_ep.out_ep_reg;
        tri = ep->dwc_ep.tri_out;
        ep->dwc_ep.tri_out = 0;
    }

    USB3_INFO("end: dwc EP=%lx tri=%d\n", (unsigned long)ep, tri);
    dwc_usb3_dis_usb2_suspend(pcd);

    /* Execute clear stall command */
    dwc_usb3_dep_cstall(pcd, ep_reg, 0);

    if (tri) {
#ifdef DWC3_STAR_9000463548_WORKAROUND
        /* For the workaround, we wait until the EP is re-enabled
         * before waiting for the end transfer to complete
         */
        dwc_usb3_dep_endxfer_nowait(pcd, ep_reg, tri - 1,
                        DWC_ENDXFER_FORCE);
        if (ep->dwc_ep.is_in)
            ep->dwc_ep.tri_in = tri;
        else
            ep->dwc_ep.tri_out = tri;
#else
        /* Execute end transfer command */
        ep->dwc_ep.condition = 0;
        dwc_usb3_dep_endxfer(pcd, ep_reg, tri - 1, DWC_ENDXFER_FORCE,
                     &ep->dwc_ep.condition);
#endif
    }

    dwc_usb3_ena_usb2_suspend(pcd);
    ep->dwc_ep.xfer_started = 0;

    /* Disable EP in DALEPENA reg */
    dwc_usb3_core_disable_ep(pcd, ep);

    ep->dwc_ep.active = 0;
}

/**
 * This routine sets up a SETUP stage transfer for EP0 and starts the transfer.
 *
 * @param pcd   Programming view of the PCD.
 */
void dwc_usb3_pcd_ep0_out_start(dwc_usb3_pcd_t *pcd)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
    dwc_usb3_dma_desc_t *desc;
    dwc_dma_t desc_dma;
    uint8_t tri;

    /* Get the SETUP packet DMA Descriptor (TRB) */
    desc = dwc_usb3_ep0_setup_desc(pcd);
    desc_dma = dwc_usb3_ep0_setup_desc_dma(pcd);

    /* DMA Descriptor setup */
    dwc_usb3_fill_desc(desc, dwc_usb3_ep0_setup_pkt_dma(pcd),
               pcd->ep0->dwc_ep.maxpacket, 0,
               DWC_DSCCTL_TRBCTL_SETUP, DWC_DSCCTL_LST_BIT, 1);
//    USB3_DEBUG("%s() desc=0x%08lx xfercnt=%u bptr=0x%08x:%08x\n",
//           __func__, (unsigned long)desc, dwc_usb3_get_xfercnt(desc),desc->bpth, desc->bptl);
//    USB3_DEBUG("0x%08x 0x%08x 0x%08x 0x%08x\n",
//           *((unsigned *)desc), *((unsigned *)desc + 1),
//           *((unsigned *)desc + 2), *((unsigned *)desc + 3));

    ep_reg = &pcd->out_ep_regs[0];
    dwc_usb3_dis_usb2_suspend(pcd);

    /* Issue "DEPSTRTXFER" command to EP0-OUT */
    wmb();
    tri = dwc_usb3_dep_startxfer(pcd, ep_reg, desc_dma, 0);
    pcd->ep0->dwc_ep.tri_out = tri + 1;

    dwc_usb3_ena_usb2_suspend(pcd);
}

/**
 * This routine sets up a data/status stage transfer for EP0 and starts the
 * transfer. If pcd->ep0->dwc_ep.is_in is 0 it will be an OUT transfer,
 * otherwise it will be an IN transfer.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param req   The request to start.
 */
void dwc_usb3_pcd_ep0_start_transfer(dwc_usb3_pcd_t *pcd,
                     dwc_usb3_pcd_req_t *req)
{
    dwc_usb3_pcd_ep_t *ep0 = pcd->ep0;
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
    dwc_usb3_dma_desc_t *desc;
    dwc_dma_t desc_dma;
    uint32_t desc_type, len;
    uint8_t tri;

//    USB3_DEBUG("%s(): ep%d-%s req=%lx xfer_len=%d xfer_cnt=%d xfer_buf=%lx\n",
//        __func__, ep0->dwc_ep.num, (ep0->dwc_ep.is_in ? "IN" : "OUT"),
//        (unsigned long)req, req->dwc_req.length, req->dwc_req.actual,
//        (unsigned long)req->dwc_req.buf[0]);

    /* Get the DMA Descriptor (TRB) for this request */
    if (ep0->dwc_ep.is_in) {
        req->dwc_req.trb = dwc_usb3_ep0_in_desc(pcd);
        req->dwc_req.trbdma = dwc_usb3_ep0_in_desc_dma(pcd);
    } else {
        req->dwc_req.trb = dwc_usb3_ep0_out_desc(pcd);
        req->dwc_req.trbdma = dwc_usb3_ep0_out_desc_dma(pcd);
    }

    desc = req->dwc_req.trb;
    desc_dma = req->dwc_req.trbdma;
    dwc_usb3_dis_usb2_suspend(pcd);

    if (ep0->dwc_ep.is_in) {
        /*
         * Start DMA on EP0-IN
         */
        ep_reg = ep0->dwc_ep.in_ep_reg;

        /* DMA Descriptor (TRB) setup */
        len = req->dwc_req.length;

//        USB3_DEBUG("IN EP0STATE=%d\n", pcd->ep0state);

        if (pcd->ep0state == EP0_IN_STATUS_PHASE) {
            if (ep0->dwc_ep.three_stage)
                desc_type = DWC_DSCCTL_TRBCTL_STATUS_3;
            else
                desc_type = DWC_DSCCTL_TRBCTL_STATUS_2;
        } else {
            desc_type = DWC_DSCCTL_TRBCTL_CTLDATA_1ST;
        }

        dwc_usb3_fill_desc(desc, req->dwc_req.bufdma[0],
                   len, 0, desc_type, DWC_DSCCTL_LST_BIT, 1);
//        USB3_DEBUG("IN desc=0x%08lx xferlen=%u bptr=0x%08x:%08x\n",
//               (unsigned long)desc, dwc_usb3_get_xfercnt(desc),
//               desc->bpth, desc->bptl);
#ifdef VERBOSE
//        USB3_DEBUG("0x%08x 0x%08x 0x%08x 0x%08x\n",
//               *((unsigned *)desc), *((unsigned *)desc + 1),
//               *((unsigned *)desc + 2), *((unsigned *)desc + 3));
#endif
        /* Issue "DEPSTRTXFER" command to EP0-IN */
        wmb();
        tri = dwc_usb3_dep_startxfer(pcd, ep_reg, desc_dma, 0);
        ep0->dwc_ep.tri_in = tri + 1;
    } else {
        /*
         * Start DMA on EP0-OUT
         */
        ep_reg = ep0->dwc_ep.out_ep_reg;

        /* DMA Descriptor (TRB) setup */
        len = (req->dwc_req.length + ep0->dwc_ep.maxpacket - 1) &
            ~(ep0->dwc_ep.maxpacket - 1);

//        USB3_DEBUG("OUT EP0STATE=%d\n", pcd->ep0state);

        if (pcd->ep0state == EP0_OUT_STATUS_PHASE) {
            if (ep0->dwc_ep.three_stage)
                desc_type = DWC_DSCCTL_TRBCTL_STATUS_3;
            else
                desc_type = DWC_DSCCTL_TRBCTL_STATUS_2;
        } else {
            desc_type = DWC_DSCCTL_TRBCTL_CTLDATA_1ST;
        }

        dwc_usb3_fill_desc(desc, req->dwc_req.bufdma[0],
                   len, 0, desc_type, DWC_DSCCTL_LST_BIT, 1);
//        USB3_DEBUG("OUT desc=0x%08lx xferlen=%u bptr=0x%08x:%08x\n",
//               (unsigned long)desc, dwc_usb3_get_xfercnt(desc),
//               desc->bpth, desc->bptl);
#ifdef VERBOSE
//        USB3_DEBUG("0x%08x 0x%08x 0x%08x 0x%08x\n",
//               *((unsigned *)desc), *((unsigned *)desc + 1),
//               *((unsigned *)desc + 2), *((unsigned *)desc + 3));
#endif
        /* Issue "DEPSTRTXFER" command to EP0-OUT */
        wmb();
        tri = dwc_usb3_dep_startxfer(pcd, ep_reg, desc_dma, 0);
        ep0->dwc_ep.tri_out = tri + 1;
    }

    dwc_usb3_ena_usb2_suspend(pcd);
}

/**
 * This routine continues control IN transfers started by ep0_start_transfer,
 * when the transfer does not fit in a single request.
 *
 * @param pcd Programming view of dwc_usb3 peripheral controller.
 * @param req The request to continue.
 */
void dwc_usb3_pcd_ep0_continue_transfer(dwc_usb3_pcd_t *pcd,
                    dwc_usb3_pcd_req_t *req)
{
    dwc_usb3_pcd_ep_t *ep0 = pcd->ep0;
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
    dwc_usb3_dma_desc_t *desc;
    dwc_dma_t desc_dma;
    uint8_t tri;

    /* Currently the EP0 buffer size in the gadget is at least 256 bytes,
     * and all control transfers are smaller than that, so this routine is
     * never called to continue a transfer. However it can be called to
     * send a 0-length packet after the end of a transfer, so the code here
     * only supports that case.
     */

    USB3_DEBUG("%s()\n", __func__);

    if (ep0->dwc_ep.is_in) {
        desc = dwc_usb3_ep0_in_desc(pcd);
        desc_dma = dwc_usb3_ep0_in_desc_dma(pcd);
        ep_reg = ep0->dwc_ep.in_ep_reg;

        /* DMA Descriptor Setup */
        dwc_usb3_fill_desc(desc, req->dwc_req.bufdma[0], 0, 0,
                   DWC_DSCCTL_TRBCTL_NORMAL, DWC_DSCCTL_LST_BIT,
                   1);

        /* Make sure all writes to TRB have completed */
        wmb();

        dwc_usb3_dis_usb2_suspend(pcd);
        tri = dwc_usb3_dep_startxfer(pcd, ep_reg, desc_dma, 0);
        ep0->dwc_ep.tri_in = tri + 1;
        dwc_usb3_ena_usb2_suspend(pcd);
    }
}

/**
 * This routine does the setup for a data transfer for an EP and starts
 * the transfer.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ep    The EP to start the transfer on.
 * @param req   The request to start.
 * @param event If non-zero, this is the first transfer for an Isoc EP, so we
 *              must calculate the starting uFrame and do a startxfer instead
 *              of an updatexfer.
 */
void dwc_usb3_pcd_ep_start_transfer(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
                    dwc_usb3_pcd_req_t *req, uint32_t event)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
    dwc_usb3_dma_desc_t *desc;
    dwc_dma_t desc_dma;
    uint32_t dsts;
    uint16_t current_uf, intvl, mask, now, target_uf = 0;
    uint8_t tri;
#if defined(DEBUG) || defined(ISOC_DEBUG)
    uint32_t dcfg;
    UNUSE(dcfg);
    UNUSE(desc);
#endif

//    USB3_DEBUG("%s(): ep%d-%s (%d phys) %lx max_pkt=%d req=%lx"
//            " xfer_len=%d xfer_cnt=%d xfer_buf=%lx\n",
//            __func__, ep->dwc_ep.num, (ep->dwc_ep.is_in ? "IN" : "OUT"),
//            ep->dwc_ep.phys, (unsigned long)ep, ep->dwc_ep.maxpacket,
//            (unsigned long)req, req->dwc_req.length,
//            req->dwc_req.actual, (unsigned long)req->dwc_req.buf[0]);

    ep->dwc_ep.hiber_desc_idx = 0;

    /* If first transfer for Isoc */
    if (event) {
        /* Get the uFrame of the host request */
        current_uf = event >> DWC_DEPEVT_ISOC_UFRAME_NUM_SHIFT &
                 DWC_DEPEVT_ISOC_UFRAME_NUM_BITS >>
                    DWC_DEPEVT_ISOC_UFRAME_NUM_SHIFT;

        /* Get the EP's interval */
        intvl = 1 << ep->dwc_ep.intvl;

        /* Get the EP's interval mask */
        mask = ~(intvl - 1);

        dsts = usb3_rd32(&pcd->dev_global_regs->dsts);
        now = dsts >> DWC_DSTS_SOF_FN_SHIFT &
              DWC_DSTS_SOF_FN_BITS >> DWC_DSTS_SOF_FN_SHIFT;
        if (now < (current_uf & 0x3fff))
            now += 0x4000;
        now += current_uf & 0xc000;

        /* Calculate a start time which is 2 or 4 intervals in the
         * future
         */
        target_uf = current_uf & mask;
again:
#ifdef SELA_PLATFORM
        target_uf += intvl;
#else
        if (intvl <= 8)
            target_uf += intvl << 2;
        else
            target_uf += intvl << 1;
#endif
        USB3_DEBUG("tgt:%1x now:%1x tgt-now:%1x\n",
                 target_uf, now, target_uf - now);
        if (target_uf - now >= 0x8000U)
            goto again;

#if defined(DEBUG) || defined(ISOC_DEBUG)
//        dcfg = usb3_rd32(&pcd->dev_global_regs->dcfg);
//        USB3_DEBUG("dcfg:0x%1x dsts:0x%1x uf:0x%1x"
//               " intvl:0x%1x cur_uf:0x%1x tgt_uf:0x%1x\n",
//               dcfg, dsts, dsts >> 3 & 0x3fff, intvl, current_uf,
//               target_uf);
//        USB3_DEBUG(
//                 "now:%1x bIvl:%1x ivl:%1x(u)f tgt:%1x\n",
//                 now, ep->dwc_ep.intvl + 1, intvl, target_uf);
#endif
        /* Make sure 'target_uf' is non-zero so the code below knows
         * that this is the first Isoc xfer. It will decrement the
         * value by 1 before using it
         */
        target_uf++;
    }

    ep->dwc_ep.send_zlp = 0;
    req->dwc_req.flags |= DWC_PCD_REQ_STARTED;
    desc = req->dwc_req.trb;
    desc_dma = req->dwc_req.trbdma;
    dwc_usb3_dis_usb2_suspend(pcd);
    wmb();

    if (ep->dwc_ep.is_in) {
        /*
         * Start DMA on EPn-IN
         */
        ep_reg = ep->dwc_ep.in_ep_reg;
//        USB3_DEBUG("IN desc=0x%08lx xferlen=%u bptr=0x%08x:%08x\n",
//               (unsigned long)desc, dwc_usb3_get_xfercnt(desc),
//               desc->bpth, desc->bptl);
//
//         USB3_DEBUG("%08x %08x %08x %08x (%08x)\n",
//                *((unsigned *)desc), *((unsigned *)desc + 1),
//                *((unsigned *)desc + 2), *((unsigned *)desc + 3),
//                (unsigned)desc_dma);
        /* If Isoc */
        if (ep->dwc_ep.type == UE_ISOCHRONOUS) {
            if (ep->dwc_ep.xfer_started) {
                /* Issue "DEPUPDTXFER" command to EP */
                dwc_usb3_dep_updatexfer(pcd, ep_reg,
                            ep->dwc_ep.tri_in - 1);
            } else if (target_uf) {
                /* Issue "DEPSTRTXFER" command to EP */
                tri = dwc_usb3_dep_startxfer(pcd, ep_reg,
                                 desc_dma,
                                 target_uf - 1);
                ep->dwc_ep.tri_in = tri + 1;
                ep->dwc_ep.xfer_started = 1;
            } else {
                //USB3_INFO(
                //       "Not starting isoc IN!\n");
            }
        } else {

            if (ep->dwc_ep.xfer_started) {
                /* Issue "DEPUPDTXFER" command to EP */
                dwc_usb3_dep_updatexfer(pcd, ep_reg,
                            ep->dwc_ep.tri_in - 1);
            } else {
                /* Issue "DEPSTRTXFER" command to EP */
                tri = dwc_usb3_dep_startxfer(pcd, ep_reg,
                            desc_dma,
                            req->dwc_req.stream);
                ep->dwc_ep.tri_in = tri + 1;
                ep->dwc_ep.xfer_started = 1;
            }
        }
    } else {
        /*
         * Start DMA on EPn-OUT
         */
        ep_reg = ep->dwc_ep.out_ep_reg;
//        USB3_DEBUG("OUT desc=0x%08lx xferlen=%u bptr=0x%08x:%08x\n",
//               (unsigned long)desc, dwc_usb3_get_xfercnt(desc),
//               desc->bpth, desc->bptl);
//        USB3_DEBUG("%08x %08x %08x %08x (%08x)\n",
//               *((unsigned *)desc), *((unsigned *)desc + 1),
//               *((unsigned *)desc + 2), *((unsigned *)desc + 3),
//               (unsigned)desc_dma);
        /* If Isoc */
        if (ep->dwc_ep.type == UE_ISOCHRONOUS) {
            if (ep->dwc_ep.xfer_started) {
                /* Issue "DEPUPDTXFER" command to EP */
                dwc_usb3_dep_updatexfer(pcd, ep_reg,
                            ep->dwc_ep.tri_out - 1);
            } else if (target_uf) {
                /* Issue "DEPSTRTXFER" command to EP */
                tri = dwc_usb3_dep_startxfer(pcd, ep_reg,
                                 desc_dma,
                                 target_uf - 1);
                ep->dwc_ep.tri_out = tri + 1;
                ep->dwc_ep.xfer_started = 1;
            } else {
                //USB3_INFO(
                //       "Not starting isoc OUT!\n");
            }
        } else {
            if (ep->dwc_ep.xfer_started) {
                USB3_DEBUG("[started] updatexfer");
                /* Issue "DEPUPDTXFER" command to EP */
                dwc_usb3_dep_updatexfer(pcd, ep_reg,
                            ep->dwc_ep.tri_out - 1);
            } else {
                /* Issue "DEPSTRTXFER" command to EP */
                tri = dwc_usb3_dep_startxfer(pcd, ep_reg,
                            desc_dma, req->dwc_req.stream);
                ep->dwc_ep.tri_out = tri + 1;
                ep->dwc_ep.xfer_started = 1;
            }
        }
    }

    dwc_usb3_ena_usb2_suspend(pcd);
}

/**
 * For restart after hibernation, we need to restart the transfer with the
 * address of the TRB that was last active before the hibernation. That address
 * was saved in the <em>hiber_desc_idx</em> field of struct dwc_ep by the
 * hibernation wakeup code.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ep    The EP to restart the transfer on.
 * @return      1 if a transfer was restarted, 0 if not.
 */
int dwc_usb3_pcd_isoc_ep_hiber_restart(dwc_usb3_pcd_t *pcd,
                       dwc_usb3_pcd_ep_t *ep)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
    dwc_usb3_dma_desc_t *desc;
    dwc_dma_t desc_dma;
    int owned;
    uint8_t *tri;
    UNUSE(desc);

    /* Need to restart after hibernation? */
    owned = ep->dwc_ep.hiber_desc_idx - 1;
    if (owned < 0)
        return 0;

    if (ep->dwc_ep.is_in) {
        ep_reg = ep->dwc_ep.in_ep_reg;
        tri = &ep->dwc_ep.tri_in;
    } else {
        ep_reg = ep->dwc_ep.out_ep_reg;
        tri = &ep->dwc_ep.tri_out;
    }

    USB3_DEBUG("Restarting Isoc xfer\n");
    desc = ep->dwc_ep.dma_desc + owned;
    desc_dma = (dwc_dma_t)
        ((unsigned long)ep->dwc_ep.dma_desc_dma + owned * 16);
    USB3_DEBUG("desc=%08lx\n", (unsigned long)desc);

#ifdef VERBOSE
    USB3_DEBUG("%08x %08x %08x %08x (%08x)\n",
           *((unsigned *)desc), *((unsigned *)desc + 1),
           *((unsigned *)desc + 2), *((unsigned *)desc + 3),
           (unsigned)desc_dma);
#endif

    dwc_usb3_dis_usb2_suspend(pcd);
    wmb();
    *tri = dwc_usb3_dep_startxfer(pcd, ep_reg, desc_dma, 0) + 1;
    dwc_usb3_ena_usb2_suspend(pcd);

    return 1;
}

/**
 * Stop any active xfer on a non-EP0 endpoint.
 */
static void dwc_usb3_stop_xfer(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;

    //USB3_DEBUG("%s()\n", __func__);

    if (ep->dwc_ep.is_in) {
        if (ep->dwc_ep.active && ep->dwc_ep.tri_in) {
            ep_reg = ep->dwc_ep.in_ep_reg;
            ep->dwc_ep.condition = 0;
            dwc_usb3_dep_endxfer(pcd, ep_reg, ep->dwc_ep.tri_in - 1,
                         DWC_ENDXFER_FORCE,
                         &ep->dwc_ep.condition);
            ep->dwc_ep.tri_in = 0;
        }
    } else {
        if (ep->dwc_ep.active && ep->dwc_ep.tri_out) {
            ep_reg = ep->dwc_ep.out_ep_reg;
            ep->dwc_ep.condition = 0;
            dwc_usb3_dep_endxfer(pcd, ep_reg, ep->dwc_ep.tri_out - 1,
                         DWC_ENDXFER_FORCE,
                         &ep->dwc_ep.condition);
            ep->dwc_ep.tri_out = 0;
        }
    }
}

/**
 * Stop any active xfers on the non-EP0 endpoints.
 */
void dwc_usb3_stop_all_xfers(dwc_usb3_pcd_t *pcd)
{
    int i;
    dwc_usb3_pcd_ep_t *ep;

    USB3_DEBUG("%s()\n", __func__);
    dwc_usb3_dis_usb2_suspend(pcd);

    /* Stop any active xfers on the non-EP0 IN endpoints */
    for (i = pcd->num_in_eps; i > 0; i--) {
        ep = pcd->in_ep[i - 1];
        USB3_DEBUG("dwc IN EP%d=%lx tri-in=%d\n", i, (unsigned long)ep,
            ep->dwc_ep.tri_in);
        dwc_usb3_stop_xfer(pcd, ep);
        dwc_usb3_gadget_request_nuke(pcd, ep);
        ep->dwc_ep.xfer_started = 0;
    }

    /* Stop any active xfers on the non-EP0 OUT endpoints */
    for (i = pcd->num_out_eps; i > 0; i--) {
        ep = pcd->out_ep[i - 1];
        USB3_DEBUG("dwc OUT EP%d=%lx tri-out=%d\n",
               i, (unsigned long)ep, ep->dwc_ep.tri_out);
        dwc_usb3_stop_xfer(pcd, ep);
        dwc_usb3_gadget_request_nuke(pcd, ep);
        ep->dwc_ep.xfer_started = 0;
    }

    dwc_usb3_ena_usb2_suspend(pcd);
}

/**
 * This routine completes the request for the EP. If there are additional
 * requests for the EP in the queue they will be started.
 */
static int dwc_usb3_ep_complete_request(dwc_usb3_pcd_t *pcd,
                    dwc_usb3_pcd_ep_t *ep,
                    dwc_usb3_pcd_req_t *req, uint32_t event)
{
    int is_last = 0, ret = 0;
    int now_uf, evt_uf, status, diff, intvl, tri, i;
    dwc_usb3_dma_desc_t *desc;
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
    uint32_t byte_count;
#if defined(DEBUG) || defined(ISOC_DEBUG)
    dwc_usb3_device_t *dev = pcd->usb3_dev;
    uint32_t bmudbg;
    static uint32_t old0, old1, old2, old3, old4;
    UNUSE(bmudbg);
    UNUSE(old0);
    UNUSE(old1);
    UNUSE(old2);
    UNUSE(old3);
    UNUSE(old4);
#endif

    //USB3_DEBUG("%s()\n", __func__);

    ep->dwc_ep.send_zlp = 0;
    desc = req->dwc_req.trb;
    //USB3_DEBUG("req=%lx desc=%lx\n", (unsigned long)req,(unsigned long)desc);

    if (!desc) {
        USB3_DEBUG("### %s, EP%d-%s request TRB is NULL! ###\n",
                 __func__, ep->dwc_ep.num, ep->dwc_ep.is_in ? "IN" : "OUT");
        return ret;
    }

    if (!(req->dwc_req.flags & DWC_PCD_REQ_STARTED)) {
        USB3_DEBUG("### %s, EP%d-%s request not started! ###\n",
                 __func__, ep->dwc_ep.num, ep->dwc_ep.is_in ?  "IN" : "OUT");
        if (ep->dwc_ep.type == UE_ISOCHRONOUS &&
            (event & DWC_DEPEVT_INTTYPE_BITS) ==
            DWC_DEPEVT_XFER_IN_PROG << DWC_DEPEVT_INTTYPE_SHIFT &&
            ep->dwc_ep.xfer_started == 0) {
            is_last = 1;
            goto done;
        }
        return ret;
    }

    if (dwc_usb3_is_hwo(desc)) {
        USB3_DEBUG("### %s, EP%d-%s HWO bit set! ###\n", __func__,
            ep->dwc_ep.num, ep->dwc_ep.is_in ? "IN" : "OUT");
        return ret;
    }

    if (ep->dwc_ep.type == UE_ISOCHRONOUS) {
        now_uf = dwc_usb3_get_frame(pcd);
        evt_uf = dwc_usb3_get_eventsofn(event);
        USB3_DEBUG(
            "ep:%1x evt:%08x frm:%04x now:%04x trb:%1lx len:%04x\n",
            ep->dwc_ep.num, event, evt_uf, now_uf,
            ((unsigned long)req->dwc_req.trbdma -
             (unsigned long)ep->dwc_ep.dma_desc_dma) /
            (req->dwc_req.numbuf * 16), dwc_usb3_get_xfercnt(desc));
        /*USB3_DEBUG("this trb: %08x %08x %08x %08x\n",
            *((unsigned *)desc), *((unsigned *)desc + 1),
            *((unsigned *)desc + 2), *((unsigned *)desc + 3));
        USB3_DEBUG("next trb: %08x %08x %08x %08x\n",
            *((unsigned *)desc + 4), *((unsigned *)desc + 5),
            *((unsigned *)desc + 6), *((unsigned *)desc + 7));*/

        status = dwc_usb3_get_xfersts(desc);
        if (status & DWC_TRBRSP_MISSED_ISOC_IN) {
            desc->status &= ~DWC_DSCSTS_TRBRSP_BITS;

#if defined(DEBUG) || defined(ISOC_DEBUG)
            /* Undocumented BMU debug register */
            bmudbg = usb3_rd32((volatile uint32_t __iomem *)
                        (dev->base + 0xc16c));
            USB3_DEBUG("(%01x) Missed Isoc! (cmpl as 0-len)\n", status);
            /*USB3_DEBUG("%08x %08x %08x %08x (%08x)\n",
                   *((unsigned *)desc), *((unsigned *)desc + 1),
                   *((unsigned *)desc + 2), *((unsigned *)desc + 3),
                   bmudbg);
            USB3_DEBUG("prev: %08x %08x %08x %08x (%08x)\n",
                     old0, old1, old2, old3, old4);*/
#endif
            /* Only valid to check uFrame on TRBs with IOC set */
            if (!dwc_usb3_is_ioc(desc))
                goto no_restart;

            /* Check uFrame from event to see if we are too far off
             * and need to restart the EP
             */
            evt_uf &= 0x3fff;
            diff = now_uf - evt_uf;
            if (diff < 0)
                diff += 0x4000;
            intvl = 1 << ep->dwc_ep.intvl;
            USB3_DEBUG("diff %1x intvl %1x\n", diff, intvl);
#if 0
            dwc_usb3_dump_dbgregs(pcd->usb3_dev);
#endif
            if (diff < intvl * 2)
                goto no_restart;

            /* Something has gone wrong, shut down the EP and then
             * restart it
             */
            USB3_DEBUG("Restart!\n");
            if (ep->dwc_ep.is_in) {
                ep_reg = ep->dwc_ep.in_ep_reg;
                tri = ep->dwc_ep.tri_in;
                ep->dwc_ep.tri_in = 0;
                USB3_DEBUG("IN tri=%1x\n", tri - 1);
            } else {
                ep_reg = ep->dwc_ep.out_ep_reg;
                tri = ep->dwc_ep.tri_out;
                ep->dwc_ep.tri_out = 0;
                USB3_DEBUG("OUT tri=%1x\n", tri - 1);
            }

            if (ep->dwc_ep.active && tri) {
                ep->dwc_ep.condition = 0;
                dwc_usb3_dis_usb2_suspend(pcd);
                dwc_usb3_dep_endxfer(pcd, ep_reg, tri - 1,
                             DWC_ENDXFER_FORCE |
                             DWC_ENDXFER_NODELAY,
                             &ep->dwc_ep.condition);
                dwc_usb3_ena_usb2_suspend(pcd);
            }

            ep->dwc_ep.xfer_started = 0;

            /* Tell caller to mark all queued requests as
             * not started
             */
            ret = -1;
no_restart:
            req->dwc_req.actual = 0;
            is_last = 1;
            goto done;

#if defined(DEBUG) || defined(ISOC_DEBUG)
        } else {
            old0 = *((unsigned *)desc);
            old1 = *((unsigned *)desc + 1);
            old2 = *((unsigned *)desc + 2);
            old3 = *((unsigned *)desc + 3);

            /* Undocumented BMU debug register */
            old4 = usb3_rd32((volatile uint32_t __iomem *)
                        (dev->base + 0xc16c));
#endif
        }
    }

    if (ep->dwc_ep.is_in) {    /* IN endpoint */
        for (i = 0; i < req->dwc_req.numbuf; i++, desc++) {
            if (dwc_usb3_get_xfercnt(desc) == 0) {
                req->dwc_req.actual += req->dwc_req.length;
                if (i == req->dwc_req.numbuf - 1)
                    is_last = 1;
            } else {
                USB3_INFO("Incomplete transfer!\n");
            }
        }

        if (i)
            desc--;
//        USB3_DEBUG("IN len=%d cnt=%d rem=%d is_last=%d\n",
//               req->dwc_req.length, req->dwc_req.actual,
//               dwc_usb3_get_xfercnt(desc), is_last);

    } else {        /* OUT endpoint */
        for (i = 0; i < req->dwc_req.numbuf; i++, desc++) {
            byte_count = req->dwc_req.length -
                        dwc_usb3_get_xfercnt(desc);
            req->dwc_req.actual += byte_count;
        }

        if (i)
            desc--;
//        USB3_DEBUG("OUT len=%d cnt=%d rem=%d\n",
//               req->dwc_req.length, req->dwc_req.actual,
//               dwc_usb3_get_xfercnt(desc));
        is_last = 1;
    }
done:
    if ((event & DWC_DEPEVT_INTTYPE_BITS) ==
        DWC_DEPEVT_XFER_CMPL << DWC_DEPEVT_INTTYPE_SHIFT) {
        if (ep->dwc_ep.is_in)
            ep->dwc_ep.tri_in = 0;
        else
            ep->dwc_ep.tri_out = 0;
    }

    /* Complete the request */
    if (is_last) {
        dwc_usb3_pcd_request_done(pcd, ep, req, 0);
        //USB3_INFO("ep_complete_request - start req %d-%s\n",
        //      ep->dwc_ep.num, ep->dwc_ep.is_in ? "IN" : "OUT");
        if (ep->dwc_ep.type != UE_ISOCHRONOUS || ep->dwc_ep.xfer_started)
            /* If there is a request in the queue start it. */
            dwc_usb3_gadget_start_next_request(pcd, ep);

#ifdef DWC_ISOC_INTR_MODERATION
        /* Handle Isoc interrupt moderation */
        if (ep->dwc_ep.type == UE_ISOCHRONOUS &&
            ep->dwc_ep.xfer_started && !dwc_usb3_is_ioc(desc))
            /* Tell caller we want to process next TRB */
            ret = 1;
#endif
    } else {
        USB3_INFO("### EP%d-%s is_last not set! ###\n",
               ep->dwc_ep.num, ep->dwc_ep.is_in ? "IN" : "OUT");
    }

    return ret;
}

/**
 * This routine handles non-EP0 transfers.
 *
 * This routine gets the request corresponding to the completed transfer
 * and then calls the core routine for handling the completion.
 */
void dwc_usb3_complete_request(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
                   uint32_t event)
{
    dwc_usb3_pcd_req_t *req;
    dwc_usb3_dma_desc_t *desc;
    int ret;

    //USB3_DEBUG("%s()\n", __func__);
    //USB3_INFO("Requests %d\n", pcd->request_pending);

    //req = ep->dwc_ep.num > 0 ? dwc_usb3_epn_gadget_get_request(pcd, ep) : dwc_usb3_gadget_get_request(pcd, ep);
    req = dwc_usb3_gadget_get_request(pcd, ep);
    if (!req) {
        USB3_INFO("%s(%lx), ep->dwc_ep.queue empty!\n", __func__, (unsigned long)ep);
        return;
    }
next:
    ret = dwc_usb3_ep_complete_request(pcd, ep, req, event);
    if (!ret)
        return;

    req = dwc_usb3_gadget_get_request(pcd, ep);
    if (!req)
        return;

    if (ret < 0) {
        /* Isoc restart - mark all requests in queue as not started */
        dwc_usb3_gadget_set_ep_not_started(pcd, ep);
    } else {
        /* ep_complete_request() wants to process next TRB */
        //USB3_DEBUG("Requests2 %d\n", pcd->request_pending);
        desc = req->dwc_req.trb;
        if (desc && (req->dwc_req.flags & DWC_PCD_REQ_STARTED) &&
            !dwc_usb3_is_hwo(desc)) {
            //USB3_DEBUG("Processing next TRB\n");
            goto next;
        }
    }
}

/**
 * Set the EP STALL.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ep    The EP to set the stall on.
 */
void dwc_usb3_pcd_ep_set_stall(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;

    USB3_INFO("%s(%lx)\n", __func__, (unsigned long)ep);
    USB3_INFO("ep_num=%d is_in=%d\n", ep->dwc_ep.num, ep->dwc_ep.is_in);

    if (ep->dwc_ep.is_in)
        ep_reg = ep->dwc_ep.in_ep_reg;
    else
        ep_reg = ep->dwc_ep.out_ep_reg;

    dwc_usb3_dis_usb2_suspend(pcd);
    dwc_usb3_dep_sstall(pcd, ep_reg);
    dwc_usb3_ena_usb2_suspend(pcd);
}

/**
 * Clear the EP STALL.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ep    The EP to clear the stall on.
 */
void dwc_usb3_pcd_ep_clear_stall(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;

    USB3_DEBUG("%s()\n", __func__);
    USB3_DEBUG("ep_num=%d is_in=%d\n", ep->dwc_ep.num, ep->dwc_ep.is_in);

    if (ep->dwc_ep.is_in)
        ep_reg = ep->dwc_ep.in_ep_reg;
    else
        ep_reg = ep->dwc_ep.out_ep_reg;

    dwc_usb3_dis_usb2_suspend(pcd);
    dwc_usb3_dep_cstall(pcd, ep_reg, 0);
    dwc_usb3_ena_usb2_suspend(pcd);
}

/**
 * This routine returns a pointer to Out EP struct with number ep_num.
 */
dwc_usb3_pcd_ep_t *dwc_usb3_get_out_ep(dwc_usb3_pcd_t *pcd, uint32_t ep_num)
{
    //USB3_DEBUG("%s(%d)\n", __func__, ep_num);

    if (ep_num == 0)
        return pcd->ep0;
    else
        return pcd->out_ep[ep_num - 1];
}

/**
 * This routine returns a pointer to In EP struct with number ep_num.
 */
dwc_usb3_pcd_ep_t *dwc_usb3_get_in_ep(dwc_usb3_pcd_t *pcd, uint32_t ep_num)
{
    //USB3_DEBUG("%s(%d)\n", __func__, ep_num);

    if (ep_num == 0)
        return pcd->ep0;
    else
        return pcd->in_ep[ep_num - 1];
}

/**
 * This routine gets a pointer to an EP from the wIndex address value of the
 * control request.
 */
dwc_usb3_pcd_ep_t *dwc_usb3_pcd_get_ep_by_addr(dwc_usb3_pcd_t *pcd, uint16_t index)
{
    uint32_t ep_num = UE_GET_ADDR(index);

    //USB3_DEBUG("%s(%d)\n", __func__, index);

    if (UE_GET_DIR(index) == UE_DIR_IN)
        return dwc_usb3_get_in_ep(pcd, ep_num);
    else
        return dwc_usb3_get_out_ep(pcd, ep_num);
}

/* USB Endpoint Operations */
/*
 * The following sections briefly describe the behavior of the Gadget API
 * endpoint operations implemented in the dwc_usb3 driver software. Detailed
 * descriptions of the generic behavior of each of these routines can be
 * found in the Linux header file include/linux/usb_gadget.h.
 *
 * The Gadget API provides wrapper routines for each of the function
 * pointers defined in usb_ep_ops. The Gadget Driver calls the wrapper
 * routine, which then calls the underlying PCD routine. The following
 * sections are named according to the wrapper routines. Within each
 * section, the corresponding dwc_usb3 PCD routine name is specified.
 *
 */

/**
 * This routine is called by the Function Driver for each EP (except EP0) to
 * be configured for the current configuration (SET_CONFIGURATION).
 *
 * This routine initializes the dwc_usb3_ep_t data structure, and then
 * calls dwc_usb3_ep_activate.
 */
int dwc_usb3_pcd_ep_enable(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
               const usb_endpoint_descriptor_t *ep_desc,
               const ss_endpoint_companion_descriptor_t *ep_comp, int recover)
{
    int num, dir;
    uint16_t maxpacket;
    uint8_t type;

//    USB3_DEBUG("%s(%lx,%lx,%lx,%lx)\n", __func__,
//           (unsigned long)pcd, (unsigned long)ep,
//           (unsigned long)ep_desc, (unsigned long)ep_comp);
//    USB3_DEBUG("ep=%lx is_in=%d\n", (unsigned long)ep,
//           ep->dwc_ep.is_in);

    if (ep->dwc_ep.usb_ep_desc) {
        USB3_INFO("%s, ep already enabled!\n", __func__);
    }

    ep->dwc_ep.usb_ep_desc = ep_desc;

    /*
     * Activate the EP
     */
    ep->dwc_ep.stopped = 0;

    num = UE_GET_ADDR(ep_desc->bEndpointAddress);
    if (ep->dwc_ep.num != num) {
        USB3_INFO("%s, EP num mismatch, is %d asked %d!\n",
               __func__, ep->dwc_ep.num, num);
    }

    dir = UE_GET_DIR(ep_desc->bEndpointAddress);
    if (ep->dwc_ep.is_in != (dir == UE_DIR_IN)) {
        USB3_INFO("%s, EP dir mismatch, is %d asked %d!\n",
               __func__, ep->dwc_ep.is_in, dir == UE_DIR_IN);
    }

    type = UE_GET_XFERTYPE(ep_desc->bmAttributes);
    maxpacket = UGETW(ep_desc->wMaxPacketSize);

    ep->dwc_ep.type = type;
    ep->dwc_ep.maxpacket = maxpacket & 0x7ff;
    ep->dwc_ep.intvl = 0;
    ep->dwc_ep.mult = 0;
    ep->dwc_ep.maxburst = 0;
    ep->dwc_ep.num_streams = 0;
    ep->dwc_ep.xfer_started = 0;

    if (pcd->speed == USB_SPEED_SUPER && ep_comp)
        ep->dwc_ep.maxburst = ep_comp->bMaxBurst;

    switch (type) {
    case UE_ISOCHRONOUS:
        if (pcd->speed == USB_SPEED_SUPER && ep_comp) {
            ep->dwc_ep.mult = USSE_GET_MAX_PACKET_NUM(
                        ep_comp->bmAttributes) + 1;
            /* 3 packets at most */
            if (ep->dwc_ep.mult > 3)
                return -DWC_E_INVALID;
        }
        /* FALL THRU */
    case UE_INTERRUPT:
        if (pcd->speed == USB_SPEED_SUPER) {
            ep->dwc_ep.intvl = ep_desc->bInterval - 1;
            break;
        }

        ep->dwc_ep.intvl = ep_desc->bInterval - 1;

        /*
         * Bits 12:11 specify number of _additional_
         * packets per microframe.
         */
        ep->dwc_ep.mult = (maxpacket >> 11 & 3) + 1;

        /* 3 packets at most */
        if (ep->dwc_ep.mult > 3)
            return -DWC_E_INVALID;

        break;

    case UE_BULK:
        if (pcd->speed == USB_SPEED_SUPER && ep_comp)
            ep->dwc_ep.num_streams =
                USSE_GET_MAX_STREAMS(ep_comp->bmAttributes);

        /* Set initial data PID */
        ep->dwc_ep.data_pid_start = 0;
        break;
    }
//
//    USB3_DEBUG("type=%u maxpkt=%u mult=%u maxbst=%u numstrm=%u\n",
//           type, maxpacket, ep->dwc_ep.mult, ep->dwc_ep.maxburst,
//           ep->dwc_ep.num_streams);

    if (recover)
        dwc_usb3_ep_reactivate(pcd, ep);
    else
        dwc_usb3_ep_activate(pcd, ep, 0);
    return 0;
}

/**
 * This routine is called when an EP (except EP0) is disabled due to
 * disconnect or change in configuration. Any pending requests will
 * terminate with a status of -ESHUTDOWN.
 *
 * This routine modifies the dwc_usb3_ep_t data structure for this EP,
 * and then calls ep_deactivate.
 */
int dwc_usb3_pcd_ep_disable(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep)
{
//    USB3_DEBUG("%s(%lx)\n", __func__, (unsigned long)ep);
//    USB3_DEBUG("ep=%lx is_in=%d\n", (unsigned long)ep, ep->dwc_ep.is_in);

    if (!ep->dwc_ep.usb_ep_desc)
        return -DWC_E_INVALID;

    ep_deactivate(ep->dwc_ep.pcd, ep);
    dwc_usb3_gadget_request_nuke(pcd, ep);
    ep->dwc_ep.usb_ep_desc = NULL;

    return 0;
}

/**
 * This routine submits an I/O Request to an EP.
 *
 * - When the request completes the request's completion callback is called
 *   to return the request to the driver.
 * - An EP, except control EPs, may have multiple requests pending.
 * - Once submitted the request cannot be examined or modified.
 * - Each request is turned into one or more packets.
 * - A BULK EP can queue any amount of data; the transfer is packetized.
 * - Zero-length packets are specified with the request 'zero' flag.
 */
int dwc_usb3_pcd_ep_submit_req(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
                   dwc_usb3_pcd_req_t *req, int req_flags)
{
    //USB3_DEBUG("%s()\n", __func__);

    /* EP0 Transfer? */
    if (ep == pcd->ep0) {
        switch (pcd->ep0state) {
        case EP0_IN_DATA_PHASE:
            USB3_DEBUG("%s ep0: EP0_IN_DATA_PHASE\n",__func__);
            break;

        case EP0_OUT_DATA_PHASE:
            USB3_DEBUG("%s ep0: EP0_OUT_DATA_PHASE\n", __func__);
            if (pcd->request_config) {
                /* Complete STATUS PHASE */
                ep->dwc_ep.is_in = 1;
                pcd->ep0state = EP0_IN_WAIT_NRDY;
                return 1;
            }
            break;

        case EP0_IN_WAIT_GADGET:
            USB3_DEBUG("%s ep0: EP0_IN_WAIT_GADGET\n", __func__);
            pcd->ep0state = EP0_IN_WAIT_NRDY;
            return 2;

        case EP0_OUT_WAIT_GADGET:
            USB3_DEBUG("%s ep0: EP0_OUT_WAIT_GADGET\n", __func__);
            pcd->ep0state = EP0_OUT_WAIT_NRDY;
            return 3;

        case EP0_IN_WAIT_NRDY:
            USB3_DEBUG("%s ep0: EP0_IN_WAIT_NRDY\n", __func__);
            pcd->ep0state = EP0_IN_STATUS_PHASE;
            break;

        case EP0_OUT_WAIT_NRDY:
            USB3_DEBUG("%s ep0: EP0_OUT_WAIT_NRDY\n",__func__);
            pcd->ep0state = EP0_OUT_STATUS_PHASE;
            break;

        default:
            USB3_INFO("%s ep0: odd state %d!\n",__func__, pcd->ep0state);
            return -DWC_E_SHUTDOWN;
        }

        ep->dwc_ep.send_zlp = 0;

        if ((req_flags & DWC_PCD_REQ_ZERO) &&
                req->dwc_req.length != 0 &&
                (req->dwc_req.length &
                    (ep->dwc_ep.maxpacket - 1)) == 0) {
            ep->dwc_ep.send_zlp = 1;
        }

        dwc_usb3_pcd_ep0_start_transfer(pcd, req);

#ifdef DWC3_STAR_9000463548_WORKAROUND
        if (pcd->configuring) {
            dwc_usb3_pcd_ep_t *ept;
            int i;

            pcd->configuring = 0;

            for (i = 0; i < pcd->num_in_eps; i++) {
                ept = pcd->in_ep[i];
                if (ept->dwc_ep.active)
                    dwc_usb3_ep_activate(pcd, ept, 0);
            }

            for (i = 0; i < pcd->num_out_eps; i++) {
                ept = pcd->out_ep[i];
                if (ept->dwc_ep.active)
                    dwc_usb3_ep_activate(pcd, ept, 0);
            }
        }
#endif
    } else {
        /* Setup and start the Transfer */
        dwc_usb3_pcd_ep_start_transfer(pcd, ep, req, 0);
    }

    return 0;
}

/**
 * This routine cancels an I/O request from an EP.
 */
void dwc_usb3_pcd_ep_cancel_req(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
                dwc_usb3_pcd_req_t *req, uint32_t stream)
{
    USB3_DEBUG("%s(%lx,%lx) stream %d\n", __func__,
           (unsigned long)ep, (unsigned long)req, stream);

    dwc_usb3_dis_usb2_suspend(pcd);
    dwc_usb3_stop_xfer(pcd, ep);
    dwc_usb3_ena_usb2_suspend(pcd);

    ep->dwc_ep.xfer_started = 0;
    dwc_usb3_pcd_request_done(pcd, ep, req, -DWC_E_DISCONNECT);
}

/**
 * usb_ep_set_halt stalls an endpoint.
 *
 * usb_ep_clear_halt clears an endpoint stall and resets its data toggle.
 *
 * Both of these routines are implemented with the same underlying routine.
 * The behavior depends on the value argument.
 *
 * @param pcd   The PCD structure.
 * @param ep    The endpoint to set halt or clear halt.
 * @param value - 0 means clear_halt.
 *              - 1 means set_halt.
 *              - 2 means clear stall lock flag.
 *              - 3 means set stall lock flag.
 */
void dwc_usb3_pcd_ep_set_halt(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
                  int value)
{
    USB3_DEBUG("%s(%lx,%d)\n", __func__, (unsigned long)ep, value);

    if (value == 0) {
        ep->dwc_ep.stall_clear_flag = 0;
        if (ep != pcd->ep0)
            dwc_usb3_pcd_ep_clear_stall(pcd, ep);

        if (ep->dwc_ep.stopped) {
            ep->dwc_ep.stopped = 0;

            /* If there is a request in the EP queue start it */
            if (ep != pcd->ep0 && ep->dwc_ep.is_in)
                dwc_usb3_gadget_start_next_request(pcd, ep);
        }
    } else if (value == 1) {
stall:
        if (ep == pcd->ep0) {
            ep->dwc_ep.is_in = 0;
            dwc_usb3_pcd_ep_set_stall(pcd, ep);
            pcd->ep0state = EP0_STALL;
        } else {
            dwc_usb3_pcd_ep_set_stall(pcd, ep);
        }

        ep->dwc_ep.stopped = 1;

    } else if (value == 2) {
        ep->dwc_ep.stall_clear_flag = 0;

    } else if (value == 3) {
        ep->dwc_ep.stall_clear_flag = 1;
        goto stall;
    }
}

/**
 * This routine completes a request. It calls the request callback.
 */
void dwc_usb3_pcd_request_done(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
                   dwc_usb3_pcd_req_t *req, int status)
{
    unsigned stopped = ep->dwc_ep.stopped;

//    USB3_DEBUG("%s(%lx,%lx,%d)\n", __func__,(unsigned long)ep, (unsigned long)req, status);

    if (ep != pcd->ep0) {
        req->dwc_req.flags &= ~DWC_PCD_REQ_STARTED;
        if (req->dwc_req.trb) {
            dwc_usb3_disable_desc(req->dwc_req.trb);
            ep->dwc_ep.desc_avail++;
            req->dwc_req.trb = NULL;
        }
    }

    /* don't modify queue heads during completion callback */
    ep->dwc_ep.stopped = 1;
    //dwc_usb3_direct_complete(pcd, ep, req, status);
    dwc_usb3_gadget_complete(pcd, ep, req, status);

    req->dwc_req.actual = 0;
    ep->dwc_ep.stopped = stopped;
}

/**
 * This routine is called when the Device is disconnected. It stops any
 * active requests and informs the Function Driver of the disconnect.
 */
void dwc_usb3_pcd_stop(dwc_usb3_pcd_t *pcd)
{
    dwc_usb3_pcd_ep_t *ep;
    int i;

//    USB3_DEBUG("%s()\n", __func__);

    /* don't disconnect drivers more than once */
    if (pcd->state == USB3_STATE_UNCONNECTED) {
        USB3_DEBUG("%s() Already Disconnected",__func__);
    } else {
        pcd->state = USB3_STATE_UNCONNECTED;

        /* report disconnect; the driver is already quiesced */
        dwc_usb3_gadget_disconnect(pcd);
    }

    dwc_usb3_dis_usb2_suspend(pcd);

    /* kill any outstanding requests, prevent new request submissions */
    for (i = 0; i < pcd->num_in_eps; i++) {
        ep = pcd->in_ep[i];
        dwc_usb3_stop_xfer(pcd, ep);
        dwc_usb3_gadget_request_nuke(pcd, ep);
        ep->dwc_ep.xfer_started = 0;
    }

    for (i = 0; i < pcd->num_out_eps; i++) {
        ep = pcd->out_ep[i];
        dwc_usb3_stop_xfer(pcd, ep);
        dwc_usb3_gadget_request_nuke(pcd, ep);
        ep->dwc_ep.xfer_started = 0;
    }

    dwc_usb3_ena_usb2_suspend(pcd);
}

/**
 * Gets the current USB frame number.
 */
int dwc_usb3_pcd_get_frame_number(dwc_usb3_pcd_t *pcd)
{
    return dwc_usb3_get_frame(pcd);
}

#define  ___PCD_INIT___
/**
 * This routine initializes the dwc_usb3 controller registers.
 *
 * If the <strong><em>soft_reset</em></strong> parameter is
 * <strong>true</strong>, then this routine must be called in a context that
 * allows <em>dwc_msleep()</em> to be used, because that function is called
 * while waiting for the core to come out of reset.
 *
 * This routine is called by dwc_usb3_pcd_init() when the driver is loaded,
 * so it normally does not need to be called separately, except in special
 * circumstances, such as when exiting from hibernation.
 *
 * @param dev           Programming view of dwc_usb3 controller.
 * @param soft_reset    True if doing a soft reset of the core.
 * @param restore       True if restoring register state after hibernation.
 */
void dwc_usb3_pcd_device_init(dwc_usb3_device_t *dev, int soft_reset,
                  int restore)
{
    dwc_usb3_core_global_regs_t __iomem *global_regs =
                        dev->core_global_regs;
    dwc_usb3_pcd_t *pcd = &dev->pcd;
    uint32_t temp;
    int i, ram_width, ram_depth, size;

    USB3_DEBUG("%s()\n", __func__);

    if (dev->program_gsbuscfg) {
        USB3_DEBUG("Programming SBUSCFG0,1 to %08x %08x\n",
               dev->gsbuscfg0, dev->gsbuscfg1);
        usb3_wr32(&global_regs->gsbuscfg0, dev->gsbuscfg0);
        usb3_wr32(&global_regs->gsbuscfg1, dev->gsbuscfg1);
    }

    if (dev->soft_reset_hook) {
        UNUSE(ram_depth);
        dev->soft_reset_hook(dev, soft_reset, restore);
    } else {
        /*
         * TODO Workaround: PCD can't handle soft reset during HNP.
         * RTL issue will be fixed. Skip the reset when called with
         * soft_reset=0. When not configured for OTG do the reset
         * unconditionally.
         */
        if (soft_reset) {
            /* Soft-reset the core */
            temp = usb3_rd32(&pcd->dev_global_regs->dctl);
            temp &= ~DWC_DCTL_RUN_STOP_BIT;
            temp |= DWC_DCTL_CSFT_RST_BIT;
            usb3_wr32(&pcd->dev_global_regs->dctl, temp);

            /* Wait for core to come out of reset */
            do {
                usb3_msleep(1);
                temp = usb3_rd32(&pcd->dev_global_regs->dctl);
            } while (temp & DWC_DCTL_CSFT_RST_BIT);

            /* Wait for at least 3 PHY clocks */
            usb3_msleep(1);
        }
        USB3_DEBUG("soft_reset the core\n");
    }

    /* Soft reset clears the GSBUSCFG registers, so write them again */
    if (dev->program_gsbuscfg) {
        USB3_DEBUG("Programming SBUSCFG0,1 to %08x %08x\n",
               dev->gsbuscfg0, dev->gsbuscfg1);
        usb3_wr32(&global_regs->gsbuscfg0, dev->gsbuscfg0);
        usb3_wr32(&global_regs->gsbuscfg1, dev->gsbuscfg1);
    }

    pcd->link_state = 0;
    pcd->wkup_rdy = 0;

    if (dev->phy_config_hook) {
        dev->phy_config_hook(dev, soft_reset, restore);
    }

    if (dev->fifo_sizing_hook) {
        dev->fifo_sizing_hook(dev, soft_reset, restore);
    } else {
        /*
         * Set Tx FIFO sizes
         */
        ram_width = (dev->hwparams0 >> DWC_HWP0_MDWIDTH_SHIFT &
                 DWC_HWP0_MDWIDTH_BITS >> DWC_HWP0_MDWIDTH_SHIFT) / 8;
        ram_depth = (dev->hwparams7 >> DWC_HWP7_RAM1_DEPTH_SHIFT &
                 DWC_HWP7_RAM1_DEPTH_BITS >> DWC_HWP7_RAM1_DEPTH_SHIFT)
            * ram_width;
        USB3_DEBUG("RAM width:%d RAM1 depth:%d\n", ram_width, ram_depth);

        for (i = 0; i < pcd->num_in_eps + 1; i++) {
            size = usb3_rd32(&global_regs->gtxfifosiz[i]);
            //USB3_DEBUG("Initial GTXFIFOSIZ%d = 0x%08x\n", i, size);
        }

        /* Only set if non-default Tx FIFO sizes were requested */
        if (dev->core_params->txfsz_cnt)
            dwc_usb3_set_tx_fifo_size(dev, dev->core_params->txfsz);

        /*
         * Set Rx FIFO size
         */
        ram_depth = (dev->hwparams7 >> DWC_HWP7_RAM2_DEPTH_SHIFT &
                 DWC_HWP7_RAM2_DEPTH_BITS >> DWC_HWP7_RAM2_DEPTH_SHIFT)
            * ram_width;
        //USB3_DEBUG("RAM2 depth:%d\n", ram_depth);
        size = usb3_rd32(&global_regs->grxfifosiz[0]);
        //USB3_DEBUG("Initial GRXFIFOSIZ0 = 0x%08x\n", size);
        size = dev->core_params->rxfsz;

        /* Only set if non-default Rx FIFO size was requested */
        if (size)
            dwc_usb3_set_rx_fifo_size(dev, size);
    }

    if (dev->gctl_init_hook) {
        dev->gctl_init_hook(dev, soft_reset, restore);
    } else {
        temp = usb3_rd32(&global_regs->gctl);
        temp &= ~(DWC_GCTL_PRT_CAP_DIR_BITS | DWC_GCTL_SCALE_DOWN_BITS);

#ifdef DWC_STAR_9000468158_WORKAROUND
        temp |= DWC_GCTL_U2RSTECN_BIT;
#endif

#ifdef CONFIG_USB3_OTG
        temp |= DWC_GCTL_PRT_CAP_OTG << DWC_GCTL_PRT_CAP_DIR_SHIFT;
#else
        temp |= DWC_GCTL_PRT_CAP_DEVICE << DWC_GCTL_PRT_CAP_DIR_SHIFT;
#endif
        //disable scramble
//        temp |= DWC_GCTL_DIS_SCRAMBLE_BIT;

#ifdef COSIM //only  for simulation
        /* Scale down, disable scrambling */
        temp |= 3 << DWC_GCTL_SCALE_DOWN_SHIFT | DWC_GCTL_DIS_SCRAMBLE_BIT;
#else
#if 0
        temp &= ~DWC_GCTL_PWR_DN_SCALE_BITS;

        switch (dev->core_params->phy) {
        case 3:        // 16-bit UTMI+ SNPS Phy
        case 2:        // 8-bit UTMI+ / ULPI TI or SNPS Phy
            /* Set power down scale */
            temp |= 0x270 << DWC_GCTL_PWR_DN_SCALE_SHIFT;
            break;
        case 1:        // old 8-bit UTMI+ SNPS Phy
            /* Set LFPS filter */
            usb3_wr32(&global_regs->gusb3pipectl[0],
                 DWC_PIPECTL_LFPS_FILTER_BIT |
                 1 << DWC_PIPECTL_TX_DEMPH_SHIFT);

            /* Set power down scale */
            temp |= 0x270 << DWC_GCTL_PWR_DN_SCALE_SHIFT;
            break;
        default:    // RocketIO Phy
            /* Set power down scale, disable scrambling */
            temp |= 0x1e84 << DWC_GCTL_PWR_DN_SCALE_SHIFT |
                DWC_GCTL_DEBUG_ATTACH_BIT |
                DWC_GCTL_DIS_SCRAMBLE_BIT;
        }
#endif
#endif
        USB3_DEBUG("USB3 global_regs->gctl:%u", temp);
        usb3_wr32(&global_regs->gctl, temp);
    }

    /* Initialize the Event Buffer registers */
    dwc_usb3_init_eventbuf(dev, 0, dev->event_buf[0], DWC_EVENT_BUF_SIZE,
                   dev->event_buf_dma[0]);
    dev->event_ptr[0] = dev->event_buf[0];

#ifdef CONFIG_USB3_OTG
    /* TODO Workaround: this is a workaround for OTG 3.0 where the utmi
     * clock doesn't come unless the device speed is momentarily programmed
     * to HS. This causes the peripheral state on OSTS to not get set
     * properly.
     */
    temp = usb3_rd32(&pcd->dev_global_regs->dcfg);
    temp &= ~(DWC_DCFG_DEVSPD_BITS << DWC_DCFG_DEVSPD_SHIFT);
    temp |= DWC_SPEED_HS_PHY_30MHZ_OR_60MHZ    << DWC_DCFG_DEVSPD_SHIFT;
    usb3_wr32(&pcd->dev_global_regs->dcfg, temp);
    usb3_udelay(200);
#endif

    USB3_DEBUG("USB mode set! usb2mode: %d", dev->core_params->usb2mode);
    /* If forcing to a USB2 mode was requested */
    if (dev->core_params->usb2mode == 1) {
        /* Set speed to Full */
        temp = usb3_rd32(&pcd->dev_global_regs->dcfg);
        temp &= ~(DWC_DCFG_DEVSPD_BITS << DWC_DCFG_DEVSPD_SHIFT);
        temp |= DWC_SPEED_FS_PHY_30MHZ_OR_60MHZ
                        << DWC_DCFG_DEVSPD_SHIFT;
        usb3_wr32(&pcd->dev_global_regs->dcfg, temp);

    } else if ((dev->core_params->usb2mode == 2)
#ifdef CONFIG_USB3_OTG
         /* Check the OTG_SS bit when in OTG mode to see if superspeed
          * is supported
          */
        || !(dev->hwparams6 & DWC_HWP6_EN_OTG_BIT)
#endif
    ) {
        /* Set speed to High */
        temp = usb3_rd32(&pcd->dev_global_regs->dcfg);
        temp &= ~(DWC_DCFG_DEVSPD_BITS << DWC_DCFG_DEVSPD_SHIFT);
        temp |= DWC_SPEED_HS_PHY_30MHZ_OR_60MHZ
                        << DWC_DCFG_DEVSPD_SHIFT;
        usb3_wr32(&pcd->dev_global_regs->dcfg, temp);

    } else {
        /* Set speed to Super */
        temp = usb3_rd32(&pcd->dev_global_regs->dcfg);
        temp &= ~(DWC_DCFG_DEVSPD_BITS << DWC_DCFG_DEVSPD_SHIFT);

        if ((dev->hwparams3 & DWC_HWP3_SSPHY_IFC_BITS) == 0)
            temp |= DWC_SPEED_HS_PHY_30MHZ_OR_60MHZ
                        << DWC_DCFG_DEVSPD_SHIFT;
        else
            temp |= DWC_SPEED_SS_PHY_125MHZ_OR_250MHZ
                        << DWC_DCFG_DEVSPD_SHIFT;
        usb3_wr32(&pcd->dev_global_regs->dcfg, temp);
    }

    /* If LPM enable was requested */
    if (dev->core_params->lpmctl) {
        /* Set LPMCap bit */
        temp = usb3_rd32(&pcd->dev_global_regs->dcfg);
        temp |= DWC_DCFG_LPM_CAP_BIT;
        usb3_wr32(&pcd->dev_global_regs->dcfg, temp);

        if (dev->core_params->lpmctl > 1) {
            /* Set AppL1Res bit */
            temp = usb3_rd32(&pcd->dev_global_regs->dctl);
            temp |= DWC_DCTL_APP_L1_RES_BIT;
            usb3_wr32(&pcd->dev_global_regs->dctl, temp);
        }
    }

    /* If non-default NUMP was requested */
    if (dev->core_params->nump > 0 && dev->core_params->nump <= 16) {
        /* Set NUMP */
        temp = usb3_rd32(&pcd->dev_global_regs->dcfg);
        temp &= ~DWC_DCFG_NUM_RCV_BUF_BITS;
        temp |= dev->core_params->nump << DWC_DCFG_NUM_RCV_BUF_SHIFT;
        usb3_wr32(&pcd->dev_global_regs->dcfg, temp);
    }

    if (dev->set_address_hook) {
        dev->set_address_hook(dev, soft_reset, restore);
    } else {
        if (!restore)
            /* Set device address to 0 */
            USB3_DEBUG("Set device address to 0!");
            dwc_usb3_set_address(pcd, 0);
    }

    /* Enable hibernation if supported */
    if (dev->core_params->hibernate &&
        (dev->hwparams1 & DWC_HWP1_EN_PWROPT_BITS) ==
        DWC_EN_PWROPT_HIBERNATION << DWC_HWP1_EN_PWROPT_SHIFT) {

        /* Enable global hibernation bit */
        temp = usb3_rd32(&global_regs->gctl);
        temp |= DWC_GCTL_GBL_HIBER_EN_BIT;
        if (dev->core_params->clkgatingen)
            temp &= ~DWC_GCTL_DSBL_CLCK_GTNG_BIT;
        else
            temp |= DWC_GCTL_DSBL_CLCK_GTNG_BIT;
        usb3_wr32(&global_regs->gctl, temp);
        USB3_DEBUG("Enable global hibernation gctl:0x%x!", temp);

        if (dev->core_params->lpmctl) {
            /* Set L1 hibernation values */
            temp = usb3_rd32(&pcd->dev_global_regs->dctl);
            temp &= ~DWC_DCTL_HIRD_THR_BITS;
            if (dev->hird_thresh)
                temp |= dev->hird_thresh << DWC_DCTL_HIRD_THR_SHIFT &
                    DWC_DCTL_HIRD_THR_BITS;
            else
                temp |= 0x1c << DWC_DCTL_HIRD_THR_SHIFT;

            /* Enable L1 hibernation */
            temp |= DWC_DCTL_L1_HIBER_EN_BIT;
            usb3_wr32(&pcd->dev_global_regs->dctl, temp);
        }

        if (!restore) {
            /* Issue Set Scratchpad Buffer Array command */
            dwc_usb3_set_scratchpad_buf_array(pcd,
                    pcd->hiber_scratchpad_array_dma);
        }

        /* Set GUSB2PHYCFG[6] (suspend 2.0 phy) */
        temp = usb3_rd32(&global_regs->gusb2phycfg[0]);
        temp |= DWC_USB2PHYCFG_SUS_PHY_BIT;
        if (dev->core_params->lpmctl)
            temp |= DWC_USB2PHYCFG_ENBL_SLP_M_BIT;
        usb3_wr32(&global_regs->gusb2phycfg[0], temp);

#ifndef SELA_PLATFORM
        /* Set GUSB3PIPECTL[17] (suspend SS phy) */
        temp = usb3_rd32(&global_regs->gusb3pipectl[0]);
        temp |= DWC_PIPECTL_SUS_PHY_BIT;
        usb3_wr32(&global_regs->gusb3pipectl[0], temp);
#endif
    } else {
    //USB3_DEBUG("hibernation not supported check phtctrl:%d", dev->core_params->phyctl);
        if (dev->core_params->phyctl) {
            /* Enable Phy suspend */
            dwc_usb3_ena_usb3_phy_suspend(pcd);
            dwc_usb3_ena_usb2_phy_suspend(pcd);
        } else {
            /* Disable Phy suspend */
            dwc_usb3_dis_usb3_phy_suspend(pcd);
            dwc_usb3_dis_usb2_phy_suspend(pcd);
        }
    }

#ifndef CONFIG_USB3_OTG
    /* Enable Global and Device interrupts */
    dwc_usb3_enable_device_interrupts(dev);
#endif
    /* Activate EP0 */
    dwc_usb3_ep0_activate(pcd, restore);

    if (dev->ep0_start_hook) {
        dev->ep0_start_hook(dev, soft_reset, restore);
    } else {
        /* Start EP0 to receive SETUP packets */
        dwc_usb3_pcd_ep0_out_start(pcd);
    }

    /* Enable EP0-OUT/IN in DALEPENA register */
    usb3_wr32(&pcd->dev_global_regs->dalepena, 3);

    pcd->eps_enabled = 0;

#ifndef CONFIG_USB3_OTG
    /* Set Run/Stop bit, and Keep-Connect bit if hibernation enabled */
    temp = usb3_rd32(&pcd->dev_global_regs->dctl);
    temp |= DWC_DCTL_RUN_STOP_BIT;
    if (dev->core_params->hibernate &&
        (dev->hwparams1 & DWC_HWP1_EN_PWROPT_BITS) ==
        DWC_EN_PWROPT_HIBERNATION << DWC_HWP1_EN_PWROPT_SHIFT)
        temp |= DWC_DCTL_KEEP_CONNECT_BIT;
    usb3_wr32(&pcd->dev_global_regs->dctl, temp);
#endif

#ifdef SSIC
    USB3_DEBUG("SSIC Initialization\n");
    temp = usb3_rd32(&dev->core_global_regs->gusb3pipectl[0]);
    temp |= DWC_PIPECTL_SSIC_EN_BIT;
    temp |= DWC_PIPECTL_PHY_SOFT_RST_BIT;
    usb3_wr32(&dev->core_global_regs->gusb3pipectl[0], temp);
    usb3_wr32(&dev->ssic_regs->sctl[0], 0);
    usb3_wr32(&dev->ssic_regs->sevt[0], 0xffffffff);
    usb3_wr32(&dev->ssic_regs->sevten[0], 0);
    usb3_wr32(&dev->ssic_regs->sevten[0],
         DWC_SEVTEN_ROM_INIT_CMPLT_EN_BIT | DWC_SEVTEN_MPHY_ST_CHNGD_EN_BIT);

    temp = usb3_rd32(&dev->core_global_regs->gusb3rmmictl[0]);
    temp &= ~(DWC_RMMICTL_AUTO_EXIT_RRAP_BIT | DWC_RMMICTL_AUTO_ROM_RRAP_BIT |
        DWC_RMMICTL_AUTO_EXIT_H8_BIT | DWC_RMMICTL_AUTO_ROM_H8_BIT);
    usb3_wr32(&dev->core_global_regs->gusb3rmmictl[0], temp);

    temp = usb3_rd32(&dev->core_global_regs->gusb3pipectl[0]);
    temp &= ~DWC_PIPECTL_PHY_SOFT_RST_BIT;
    usb3_wr32(&dev->core_global_regs->gusb3pipectl[0], temp);

    if (!handshake(dev, &dev->core_global_regs->gusb3rmmictl[0],
            DWC_RMMICTL_MPHY_STATE_BITS,
            (DWC_MPHY_STATE_HIBERN8 << DWC_RMMICTL_MPHY_STATE_SHIFT))) {
        USB3_ERROR("%s: wait for mphy state hibern8 timed out\n", __func__);
    }

    temp = usb3_rd32(&dev->ssic_regs->sevten[0]);
    temp |= (DWC_SEVTEN_RCMD_RES_SENT_EN_BIT |
        DWC_SEVTEN_RCMD_RES_RCVD_EN_BIT |
        DWC_SEVTEN_LACC_CMPLT_EN_BIT);
    usb3_wr32(&dev->ssic_regs->sevten[0], temp);

    temp = usb3_rd32(&dev->ssic_regs->sctl[0]);
    temp |= DWC_SCTL_CFG_DONE_BIT;
    usb3_wr32(&dev->ssic_regs->sctl[0], temp);

    if (!handshake(dev, &dev->ssic_regs->sctl[0], DWC_SCTL_CFG_DONE_BIT, 0)) {
        USB3_ERROR("%s: cfg done timed out\n", __func__);
    }
#endif
}

/**
 * Initialize the PCD software of the driver.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
void dwc_usb3_pcd_soft_init(dwc_usb3_device_t *dev)
{
    dwc_usb3_pcd_t *pcd = &dev->pcd;
    USB3_DEBUG("%s()\n", __func__);

    pcd->link_state = 0;
    pcd->wkup_rdy = 0;

    /* Initialize the Event Buffer registers */
    dwc_usb3_init_eventbuf(dev, 0, dev->event_buf[0], DWC_EVENT_BUF_SIZE,
                   dev->event_buf_dma[0]);
    dev->event_ptr[0] = dev->event_buf[0];

    pcd->speed = dwc_usb3_get_device_speed(pcd);
    USB3_DEBUG("pcd->speed:0x%x", pcd->speed);

    USB3_DEBUG("USB mode check! usb2mode: %d", dev->core_params->usb2mode);

    /* Activate EP0 */
    //dwc_usb3_ep0_activate(pcd, restore);
    /* Start EP0 to receive SETUP packets */
    //dwc_usb3_pcd_ep0_out_start(pcd);
    /* Enable EP0-OUT/IN in DALEPENA register */
//    usb3_wr32(&pcd->dev_global_regs->dalepena, 3);

    pcd->eps_enabled = 1;
}

/**
 * Initialize the PCD EP structures to their default state.
 *
 * @param pcd   The PCD structure.
 */
static void pcd_epinit(dwc_usb3_pcd_t *pcd)
{
    int num_out_eps = pcd->num_out_eps;
    int num_in_eps = pcd->num_in_eps;
    int ep_cntr, i;
    dwc_usb3_pcd_ep_t *ep;

    //USB3_DEBUG("%s(%lx)\n", __func__, (unsigned long)pcd);
    //USB3_DEBUG("num_out_eps=%d\n", num_out_eps);
    //USB3_DEBUG("num_in_eps=%d\n", num_in_eps);

    /*
     * Initialize the EP0 structure
     */
    ep = pcd->ep0;

    /* Init EP structure */
    ep->dwc_ep.dma_desc = NULL;
    ep->dwc_ep.dma_desc_dma = 0;
    ep->dwc_ep.usb_ep_desc = NULL;
    ep->dwc_ep.pcd = pcd;
    ep->dwc_ep.stopped = 1;
    ep->dwc_ep.is_in = 0;
    ep->dwc_ep.active = 0;
    ep->dwc_ep.phys = 0;
    ep->dwc_ep.num = 0;
#ifdef DWC_UTE
    pcd->txf_map[1] = 0;
#endif
    ep->dwc_ep.tx_fifo_num = 0;
    ep->dwc_ep.out_ep_reg = &pcd->out_ep_regs[0];
    ep->dwc_ep.in_ep_reg = &pcd->in_ep_regs[0];
    ep->dwc_ep.type = DWC_USB3_EP_TYPE_CONTROL;
    ep->dwc_ep.maxpacket = DWC_MAX_EP0_SIZE;
    ep->dwc_ep.send_zlp = 0;
    ep->dwc_ep.queue_sof = 0;

    pcd->ep0_req->dwc_req.buf[0] = NULL;
    pcd->ep0_req->dwc_req.bufdma[0] = 0;
    pcd->ep0_req->dwc_req.buflen[0] = 0;
    pcd->ep0_req->dwc_req.length = 0;
    pcd->ep0_req->dwc_req.actual = 0;

    /*
     * Initialize the EP1-n structures
     */
    ep_cntr = 0;

    for (i = 1; ep_cntr < num_out_eps; i++) {
        //USB3_DEBUG("initializing EP%d-OUT (out_ep[%d])\n", i, ep_cntr);
        ep = pcd->out_ep[ep_cntr];
        ep_cntr++;

        /* Init EP structure - but don't overwrite '.num', the gadget
         * has already set that
         */
        ep->dwc_ep.dma_desc = NULL;
        ep->dwc_ep.dma_desc_dma = 0;
        ep->dwc_ep.usb_ep_desc = NULL;
        ep->dwc_ep.pcd = pcd;
        ep->dwc_ep.stopped = 1;
        ep->dwc_ep.is_in = 0;
        ep->dwc_ep.active = 0;
        ep->dwc_ep.phys = ep_cntr << 1;
        ep->dwc_ep.tx_fifo_num = 0;
        ep->dwc_ep.out_ep_reg = &pcd->out_ep_regs[ep_cntr];
        /* Control until EP is activated */
        ep->dwc_ep.type = DWC_USB3_EP_TYPE_CONTROL;
        ep->dwc_ep.maxpacket = DWC_MAX_EP0_SIZE;
        ep->dwc_ep.send_zlp = 0;
        ep->dwc_ep.queue_sof = 0;
    }

    ep_cntr = 0;

    for (i = 1; ep_cntr < num_in_eps; i++) {
        //USB3_DEBUG("initializing EP%d-IN (in_ep[%d])\n", i, ep_cntr);
        ep = pcd->in_ep[ep_cntr];
        ep_cntr++;

        /* Init EP structure - but don't overwrite '.num', the gadget
         * has already set that
         */
        ep->dwc_ep.dma_desc = NULL;
        ep->dwc_ep.dma_desc_dma = 0;
        ep->dwc_ep.usb_ep_desc = NULL;
        ep->dwc_ep.pcd = pcd;
        ep->dwc_ep.stopped = 1;
        ep->dwc_ep.is_in = 1;
        ep->dwc_ep.active = 0;
        ep->dwc_ep.phys = ep_cntr << 1 | 1;
#ifdef DWC_UTE
        pcd->txf_map[ep_cntr << 1 | 1] = ep_cntr;
#endif
        ep->dwc_ep.tx_fifo_num = ep_cntr;
        ep->dwc_ep.in_ep_reg = &pcd->in_ep_regs[ep_cntr];

        /* Control until EP is activated */
        ep->dwc_ep.type = DWC_USB3_EP_TYPE_CONTROL;
        ep->dwc_ep.maxpacket = DWC_MAX_EP0_SIZE;
        ep->dwc_ep.send_zlp = 0;
        ep->dwc_ep.queue_sof = 0;
    }

    pcd->ep0state = EP0_IDLE;
    pcd->ep0->dwc_ep.maxpacket = DWC_MAX_EP0_SIZE;
    pcd->ep0->dwc_ep.type = DWC_USB3_EP_TYPE_CONTROL;
}

/**
 * Initialize the PCD portion of the driver.
 *
 * This routine should be called after dwc_usb3_pcd_common_init() and any
 * platform-specific initialization routines have been called.
 *
 * This routine must be called in a context that allows <em>dwc_msleep()</em>
 * to be used, because that function is called while waiting for the core to
 * come out of reset.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
int dwc_usb3_pcd_init(dwc_usb3_device_t *dev, int soft_init)
{
    //USB3_DEBUG("%s()\n", __func__);

    dev->pcd.usb3_dev = dev;
    dev->pcd.speed = USB_SPEED_UNKNOWN;
    /*
     * Initialize EP structures
     */
    pcd_epinit(&dev->pcd);
    /*
     * Initialize the Core (also enables interrupts and sets Run/Stop bit)
     */
    if (soft_init)
        dwc_usb3_pcd_soft_init(dev);
    else
        dwc_usb3_pcd_device_init(dev, 1, 0);

    return 0;
}

/**
 * Deinitialize the PCD portion of the driver.
 *
 * This routine should be called before any platform-specific deinitialization
 * routines and dwc_usb3_pcd_common_remove() are called.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
void dwc_usb3_pcd_remove(dwc_usb3_device_t *dev)
{
    USB3_DEBUG("%s()\n", __func__);
    dwc_usb3_pcd_device_remove(dev);
}

#define ___PCD_INTR____

/**
 * Helper routine for dwc_wait_pme_thread()
 */
static void dwc_wait_for_link_up(dwc_usb3_pcd_t *pcd)
{
    unsigned long flags = 1;
    uint32_t temp;
    int count = 5;

    while (count-- > 0) {
        usb3_msleep(20);
        dwc_acquire_spinlock_irq(pcd->usb3_dev, &pcd->lock, flags);
        temp = dwc_usb3_pcd_get_link_state(pcd);
        if (temp == 0) {
            USB3_INFO("Exiting from hibernation 2\n");
            pcd->usb3_dev->hiber_wait_connect = 0;

            /* Perform the steps in Section 9.1.3 "Initialization on
             * Connect Done" in [DWSS].
             */
            dwc_usb3_handle_connect_done_intr(pcd);
            dwc_exit_hibernation_after_connect(pcd, 0);
            count = 0;
        }

        dwc_release_spinlock_irq(pcd->usb3_dev, &pcd->lock, flags);
    }
}

/**
 * This routine enables the Event Buffer interrupt.
 */
static void ena_eventbuf_intr(dwc_usb3_device_t *dev, int bufno)
{
    uint32_t eventsiz;

    eventsiz = usb3_rd32(&dev->core_global_regs->geventbuf[bufno].geventsiz);
    eventsiz &= ~DWC_EVENTSIZ_INT_MSK_BIT;
    usb3_wr32(&dev->core_global_regs->geventbuf[bufno].geventsiz, eventsiz);
}

/**
 * This routine disables the Event Buffer interrupt.
 */
static void dis_eventbuf_intr(dwc_usb3_device_t *dev, int bufno)
{
    uint32_t eventsiz;

    eventsiz = usb3_rd32(&dev->core_global_regs->geventbuf[bufno].geventsiz);
    eventsiz |= DWC_EVENTSIZ_INT_MSK_BIT;
    usb3_wr32(&dev->core_global_regs->geventbuf[bufno].geventsiz, eventsiz);
}

/**
 * This routine disables the Event Buffer interrupt and flushes any pending
 * events from the buffer.
 */
void dwc_usb3_dis_flush_eventbuf_intr(dwc_usb3_device_t *dev, int bufno)
{
    uint32_t cnt;

    if (dev->hibernate >= DWC_HIBER_SLEEPING)
        return;

    dis_eventbuf_intr(dev, bufno);
    cnt = usb3_rd32(&dev->core_global_regs->geventbuf[bufno].geventcnt);
    usb3_wr32(&dev->core_global_regs->geventbuf[bufno].geventcnt, cnt);
}

/**
 * This routine reads the current Event Buffer count.
 */
static int get_eventbuf_count(dwc_usb3_device_t *dev, int bufno)
{
    uint32_t cnt;

    cnt = usb3_rd32(&dev->core_global_regs->geventbuf[bufno].geventcnt);
    return cnt & DWC_EVENTCNT_CNT_BITS;
}

/**
 * This routine writes the Event Buffer count.
 */
static void update_eventbuf_count(dwc_usb3_device_t *dev, int bufno, int cnt)
{
    usb3_wr32(&dev->core_global_regs->geventbuf[bufno].geventcnt, cnt);
}

/**
 * This routine fetches the next event from the Event Buffer.
 */
static uint32_t get_eventbuf_event(dwc_usb3_device_t *dev, int bufno, int size)
{
    uint32_t event;

    event = *dev->event_ptr[bufno]++;
    if (dev->event_ptr[bufno] >= dev->event_buf[bufno] + size)
        dev->event_ptr[bufno] = dev->event_buf[bufno];
    return event;
}

/**
 * This routine initializes an Event Buffer.
 */
void dwc_usb3_init_eventbuf(dwc_usb3_device_t *dev, int bufno,
                uint32_t *addr, int size, dwc_dma_t dma_addr)
{
    USB3_DEBUG("Event buf no.%d addr 0x%08lx phys 0x%08lx size %d\n",
           bufno, (unsigned long)addr, (unsigned long)dma_addr, size);
    usb3_wr32(&dev->core_global_regs->geventbuf[bufno].geventadr_lo,
         dma_addr & 0xffffffffU);   //set event addr lo & hi
#ifdef DWC_64_BIT_ARCH
    usb3_wr32(&dev->core_global_regs->geventbuf[bufno].geventadr_hi,
         dma_addr >> 32U & 0xffffffffU);
#else
    usb3_wr32(&dev->core_global_regs->geventbuf[bufno].geventadr_hi, 0);
#endif
    usb3_wr32(&dev->core_global_regs->geventbuf[bufno].geventsiz,
         size << 2);   //event buffer size: 256 bytes
    usb3_wr32(&dev->core_global_regs->geventbuf[bufno].geventcnt, 0);
}

/**
 * This routine initializes the commmon interrupts.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
void dwc_usb3_enable_common_interrupts(dwc_usb3_device_t *dev)
{
    /* Clear any pending interrupts */
    dwc_usb3_dis_flush_eventbuf_intr(dev, 0);

    ena_eventbuf_intr(dev, 0);
}

/**
 * This routine enables the Device mode interrupts.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
void dwc_usb3_enable_device_interrupts(dwc_usb3_device_t *dev)
{
    uint32_t devten;

    //USB3_DEBUG("%s()\n", __func__);

    /* Enable global interrupts */
    dwc_usb3_enable_common_interrupts(dev);

    devten = DWC_DEVTEN_DISCONN_BIT | DWC_DEVTEN_CONNDONE_BIT |
         DWC_DEVTEN_USBRESET_BIT | DWC_DEVTEN_HIBER_REQ_BIT |
         DWC_DEVTEN_WKUP_BIT;

    if (dev->snpsid >= 0x5533230a)
        devten |= DWC_DEVTEN_U3_L2L1_SUSP_BIT;
    else
        devten |= DWC_DEVTEN_ULST_CHNG_BIT;

    /* Enable device interrupts */
    usb3_wr32(&dev->pcd.dev_global_regs->devten, devten);

    USB3_DEBUG("%s() devten=%0x\n", __func__, usb3_rd32(&dev->pcd.dev_global_regs->devten));
}

/**
 * This routine handles all interrupt events. It is called by the
 * dwc_usb3_irq() interrupt handler routine, and by the enter_hibernation()
 * routine after clearing the Run/Stop bit and waiting for the Halted bit to
 * be set.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 * return       1 if an interrupt event was seen, 0 if not.
 */
int dwc_usb3_handle_event(dwc_usb3_device_t *dev)
{
    dwc_usb3_pcd_t *pcd = &dev->pcd;
    uint32_t event;
    int count, intr, physep, i;
    int ret = 0;
    static int msg_cnt;

    count = get_eventbuf_count(dev, 0);
//    if (count)
//        TRACE(0, "dwc_usb3_handle_event : Interrupt count %d\n", count);

    if ((count & DWC_EVENTCNT_CNT_BITS) ==
                    (0xffffffff & DWC_EVENTCNT_CNT_BITS) ||
        count >= DWC_EVENT_BUF_SIZE * 4) {
        if (msg_cnt > 100) {
            msg_cnt = 100;
            USB3_WARN("Too many bad events!!\n");
        } else {
            msg_cnt++;
            USB3_WARN("Bad event count 0x%01x in dwc_usb3_irq() !!\n", count);
        }

        dis_eventbuf_intr(dev, 0);
        update_eventbuf_count(dev, 0, count);
        count = 0;
    }

    if (!count)
        goto out;
    ret = 1;

#if defined(CONFIG_IPMATE) || defined(COSIM) || defined(VIRTIO_MODEL)
    dis_eventbuf_intr(dev, 0);
#endif

    for (i = 0; i < count; i += 4) {
        //USB3_DEBUG("Event addr 0x%08lx\n",(unsigned long)dev->event_ptr[0]);
        event = get_eventbuf_event(dev, 0, DWC_EVENT_BUF_SIZE);
        update_eventbuf_count(dev, 0, 4);
        if (event == 0) {
            USB3_INFO("## Null event! ##\n");

            /* Ignore null events */
            continue;
        }

        //USB3_DEBUG("Interrupt event 0x%08x\n", event);
        if (event & DWC_EVENT_NON_EP_BIT) {
            //USB3_DEBUG("Non-EP interrupt event\n");
            intr = event & DWC_EVENT_INTTYPE_BITS;

            if (intr == DWC_EVENT_DEV_INT << DWC_EVENT_INTTYPE_SHIFT) {
                //USB3_INFO( "## Device interrupt 0x%08x ##\n",event);
                ret = dwc_usb3_handle_dev_intr(pcd, event);
                if (ret) {
                    ret = 2;
                    goto out;
                }
                ret = 1;
            } else {
                //USB3_INFO("## Core interrupt 0x%08x ##\n",event);

                /* @todo Handle non-Device interrupts
                 * (OTG, CarKit, I2C)
                 */
            }
        } else {
            physep = event >> DWC_DEPEVT_EPNUM_SHIFT &
                DWC_DEPEVT_EPNUM_BITS >> DWC_DEPEVT_EPNUM_SHIFT;
            //TRACE(0,"## Physical EP%d interrupt 0x%08x ##\n",physep, event);
            //USB3_DEBUG("[EP%d] %s\n", physep >> 1 & 0xf,physep & 1 ? "IN" : "OUT");
            dwc_usb3_handle_ep_intr(pcd, physep, event);
        }
    }

#if defined(CONFIG_IPMATE) || defined(COSIM) || defined(VIRTIO_MODEL)
    ena_eventbuf_intr(dev, 0);
#endif
out:
    return ret;
}

/**
 * This interrupt indicates that the USB link state has changed to L2, U3, or
 * (if L1 Hibernation is enabled) L1, and software intervention is required.
 */
static int handle_hiber_req_intr(dwc_usb3_pcd_t *pcd, uint32_t event)
{
    int hird, is_superspeed;
    uint32_t state;

    USB3_INFO("HIBERNATION REQUEST\n");

    is_superspeed = !!(event & DWC_DEVT_HIBER_SS_BIT);
    state = event >> DWC_DEVT_HIBER_STATE_SHIFT &
        DWC_DEVT_HIBER_STATE_BITS >> DWC_DEVT_HIBER_STATE_SHIFT;
    USB3_INFO("state=%x, is_superspeed=%d\n", state, is_superspeed);

    /* TODO: Workaround */
    if (!(state == DWC_LINK_STATE_U3 ||
          //state == DWC_LINK_STATE_SS_DIS ||
          (!is_superspeed && (state == DWC_LINK_STATE_SLEEP)))) {
        USB3_INFO("HIBERNATION not handled\n");
        return 1;
    } /* End workaround */

    hird = event >> DWC_DEVT_HIBER_HIRD_SHIFT &
           DWC_DEVT_HIBER_HIRD_BITS >> DWC_DEVT_HIBER_HIRD_SHIFT;
    USB3_DEBUG("%s(%u), state=%d hird=%d ss=%d\n",
           __func__, event, state, hird, is_superspeed);

    /* Enter hibernation if supported */
    if (pcd->usb3_dev->core_params->hibernate &&
        (pcd->usb3_dev->hwparams1 & DWC_HWP1_EN_PWROPT_BITS) ==
        DWC_EN_PWROPT_HIBERNATION << DWC_HWP1_EN_PWROPT_SHIFT) {
        /* Tell kernel thread to save state and enter hibernation */
        pcd->usb3_dev->hibernate = DWC_HIBER_ENTER_SAVE;
        return 1;
    }

    return 0;
}

/**
 * This interrupt indicates that the device has been disconnected.
 */
extern void hal_psc_usb3_auto_power_down(void);
static int handle_disconnect_intr(dwc_usb3_pcd_t *pcd)
{
    dwc_usb3_device_t *dev = pcd->usb3_dev;
    uint32_t temp;

    USB3_INFO("DISCONNECT\n");

    /* Must set DCTL[8:5] to 5, according to 2.40a and later databook.
     * Assuming here this will be harmless on earlier cores.
     */
    temp = usb3_rd32(&pcd->dev_global_regs->dctl);
    temp &= ~DWC_DCTL_ULST_CHNG_REQ_BITS;
    temp |= DWC_LINK_STATE_REQ_RX_DETECT << DWC_DCTL_ULST_CHNG_REQ_SHIFT;
    usb3_wr32(&pcd->dev_global_regs->dctl, temp);

    dwc_usb3_clr_eps_enabled(pcd);
    dwc_usb3_pcd_stop(pcd);

    /* Enter hibernation if supported */
    if (dev->core_params->hibernate && dev->core_params->hiberdisc &&
        (dev->hwparams1 & DWC_HWP1_EN_PWROPT_BITS) ==
        DWC_EN_PWROPT_HIBERNATION << DWC_HWP1_EN_PWROPT_SHIFT) {
        /* Tell kernel thread to enter hibernation */
        dev->hibernate = DWC_HIBER_ENTER_NOSAVE;
        return 1;
    }

    return 0;
}

/**
 * This interrupt occurs when a USB Reset is detected. When the USB Reset
 * Interrupt occurs, all transfers are stopped and the device state is set
 * to DEFAULT.
 */
static void handle_usb_reset_intr(dwc_usb3_pcd_t *pcd)
{
    dwc_usb3_pcd_ep_t *ep;
    int i;
    //dwc_usb3_device_t *dev = pcd->usb3_dev;
    /* If UsbReset comes without Disconnect first, fake it, because the
     * gadget may need to see a disconnect first. The Synopsys UAS gadget
     * needs this.
     */
#if 1
    if (pcd->state != USB3_STATE_UNCONNECTED) {
        USB3_INFO("fake DISCONNECT");
        dwc_usb3_clr_eps_enabled(pcd);
        dwc_usb3_pcd_stop(pcd);
    } else
#endif
    {
        /* Stop any active xfers on the non-EP0 endpoints */
        dwc_usb3_stop_all_xfers(pcd);
        dwc_usb3_clr_eps_enabled(pcd);
    }

    /* Clear stall on each EP */
    for (i = 0; i < pcd->num_in_eps; i++) {
        ep = pcd->in_ep[i];
        if (ep->dwc_ep.active && ep->dwc_ep.stopped)
            dwc_usb3_pcd_ep_clear_stall(pcd, ep);
    }
    for (i = 0; i < pcd->num_out_eps; i++) {
        ep = pcd->out_ep[i];
        if (ep->dwc_ep.active && ep->dwc_ep.stopped)
            dwc_usb3_pcd_ep_clear_stall(pcd, ep);
    }

#ifndef SELA_PLATFORM_NOCTL
    /* Set Device Address to 0 */
    USB3_DEBUG("reset address to default 0!");
    dwc_usb3_set_address(pcd, 0);
#endif

}

void dwc_usb3_ramclk_select(dwc_usb3_device_t *dev, uint8_t clk_id)
{
    uint32_t temp;
    if (clk_id != 0 && clk_id != 1) {
        USB3_ERROR("ramclk_select clk_id %u error!", clk_id);
        return;
    }
    temp = usb3_rd32(&dev->core_global_regs->gctl);

    // if bus_clk < 125M , select clk sourece to pipe3clk   bit[7:6] 0:bus_clk 1:pipe3_clk
    temp &= ~(0x3 << DWC_GCTL_RAM_CLK_SEL_SHIFT);
    temp |= (clk_id << DWC_GCTL_RAM_CLK_SEL_SHIFT);

    usb3_wr32(&dev->core_global_regs->gctl, temp);
    USB3_DEBUG("select ram_clk_src clk_id:%u, regval:0x%x", clk_id, temp);

}

/**
 * This interrupt occurs when a Connect Done is detected.
 * Read the device status register and set the device speed in the data
 * structure. Set up EP0 to receive SETUP packets.
 */
void dwc_usb3_handle_connect_done_intr(dwc_usb3_pcd_t *pcd)
{
    dwc_usb3_device_t *dev = pcd->usb3_dev;
    dwc_usb3_pcd_ep_t *ep0 = pcd->ep0;
    int speed;
    uint32_t temp;
#ifndef SELA_PLATFORM_NOCTL
    uint32_t diepcfg0, doepcfg0, diepcfg1, doepcfg1;
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
#endif

#ifndef SELA_PLATFORM_NOCTL
    /* The timing on reconnect after hibernation is so tight that we
     * cannot afford the overhead of printing this to the dmesg log!
     */
    if (!dev->core_params->hibernate ||
        (dev->hwparams1 & DWC_HWP1_EN_PWROPT_BITS) !=
        DWC_EN_PWROPT_HIBERNATION << DWC_HWP1_EN_PWROPT_SHIFT)
        USB3_INFO("CONNECT\n");

#ifdef DEBUG_EP0
    dwc_usb3_print_ep0_state(pcd);
#endif
#endif /* SELA_PLATFORM_NOCTL */

    ep0->dwc_ep.stopped = 0;
    speed = dwc_usb3_get_device_speed(pcd);
    pcd->speed = speed;

#ifndef SELA_PLATFORM_NOCTL
#ifdef DWC_STAR_9000483510_WORKAROUND
    if (speed == USB_SPEED_SUPER) {
        USB3_DEBUG("superspeed need reset in connectdone!");
        handle_usb_reset_intr(pcd);
    }
#endif

    /* If LPM enable was requested */
    if (dev->core_params->lpmctl) {
        temp = usb3_rd32(&pcd->dev_global_regs->dctl);

        /* HIRD threshold must be set to 0 when in SS */
        temp &= ~DWC_DCTL_HIRD_THR_BITS;

        /* If not SS */
        if (speed != USB_SPEED_SUPER) {
            /* If hibernation enabled and non-default threshold */
            if (dev->core_params->hibernate &&
                (dev->hwparams1 & DWC_HWP1_EN_PWROPT_BITS) ==
                DWC_EN_PWROPT_HIBERNATION << DWC_HWP1_EN_PWROPT_SHIFT &&
                dev->hird_thresh) {
                /* Set requested threshold value */
                temp |= dev->hird_thresh << DWC_DCTL_HIRD_THR_SHIFT &
                        DWC_DCTL_HIRD_THR_BITS;
            } else {
                /* Set default threshold value */
                temp |= 0x1c << DWC_DCTL_HIRD_THR_SHIFT;
            }
        }

        usb3_wr32(&pcd->dev_global_regs->dctl, temp);
    }

    /* Set the MPS of EP0 based on the connection speed */
    switch (speed) {
    case USB_SPEED_SUPER:
        pcd->ep0->dwc_ep.maxpacket = 512;
        break;

    case USB_SPEED_HIGH:
    case USB_SPEED_FULL:
        pcd->ep0->dwc_ep.maxpacket = 64;
        break;

    case USB_SPEED_LOW:
        pcd->ep0->dwc_ep.maxpacket = 8;
        break;
    }

    diepcfg0 = DWC_USB3_EP_TYPE_CONTROL << DWC_EPCFG0_EPTYPE_SHIFT;
    diepcfg0 |= DWC_CFG_ACTION_MODIFY << DWC_EPCFG0_CFG_ACTION_SHIFT;
    diepcfg1 = DWC_EPCFG1_XFER_CMPL_BIT | DWC_EPCFG1_XFER_IN_PROG_BIT |
           DWC_EPCFG1_XFER_NRDY_BIT | DWC_EPCFG1_EP_DIR_BIT;

    doepcfg0 = DWC_USB3_EP_TYPE_CONTROL << DWC_EPCFG0_EPTYPE_SHIFT;
    doepcfg0 |= DWC_CFG_ACTION_MODIFY << DWC_EPCFG0_CFG_ACTION_SHIFT;
    doepcfg1 = DWC_EPCFG1_XFER_CMPL_BIT | DWC_EPCFG1_XFER_IN_PROG_BIT |
           DWC_EPCFG1_XFER_NRDY_BIT;

    diepcfg0 |= pcd->ep0->dwc_ep.maxpacket << DWC_EPCFG0_MPS_SHIFT;
    doepcfg0 |= pcd->ep0->dwc_ep.maxpacket << DWC_EPCFG0_MPS_SHIFT;

#ifdef DWC_UTE
    ep0->dwc_ep.tx_fifo_num = pcd->txf_map[0];
#endif
    diepcfg0 |= ep0->dwc_ep.tx_fifo_num << DWC_EPCFG0_TXFNUM_SHIFT;

    dwc_usb3_dis_usb2_suspend(pcd);

    /* Issue "DEPCFG" command to EP0-OUT */
    ep_reg = &pcd->out_ep_regs[0];
    dwc_usb3_dep_cfg(pcd, ep_reg, doepcfg0, doepcfg1, 0);

    /* Issue "DEPCFG" command to EP0-IN */
    ep_reg = &pcd->in_ep_regs[0];
    dwc_usb3_dep_cfg(pcd, ep_reg, diepcfg0, diepcfg1, 0);

    dwc_usb3_ena_usb2_suspend(pcd);
#endif /* SELA_PLATFORM_NOCTL */

    if (pcd->state == USB3_STATE_UNCONNECTED)
        pcd->state = USB3_STATE_DEFAULT;

    /* Inform the gadget of the connection and the speed */
    uint8_t clk_id = dwc_usb3_gadget_connect(pcd, speed);
    dwc_usb3_ramclk_select(dev, clk_id);

    if (dev->hiber_wait_connect) {
        /* Already did 'Perform the steps in Section 9.1.3
         * "Initialization on Connect Done" in [DWSS]'.
         */

        USB3_DEBUG("Hibernation wait connect\n");
        dev->hiber_wait_connect = 0;
        dwc_exit_hibernation_after_connect(pcd, 0);
    }
}

/**
 * This interrupt indicates that the USB link state has changed.
 */
static void handle_link_status_change_intr(dwc_usb3_pcd_t *pcd)
{
    int state;
    int speed;

    if (pcd->usb3_dev->snpsid >= 0x5533230a)
        return;

    state = dwc_usb3_pcd_get_link_state(pcd);
    speed = dwc_usb3_get_device_speed(pcd);
    pcd->speed = speed;
    USB3_DEBUG("LINK state=%d speed=%d\n", state, speed);

    switch (state) {
    case DWC_LINK_STATE_U0:
        if (pcd->usb3_dev->hiber_wait_u0) {
            pcd->speed = speed;
            if (pcd->remote_wakeup_enable)
                dwc_usb3_pcd_remote_wake(pcd, 0);
            pcd->usb3_dev->hiber_wait_u0 = 0;
        }

        /* If transitioning from 3->0 */
        if (pcd->link_state == DWC_LINK_STATE_U3) {
            USB3_DEBUG("Enabling function remote wake\n");
            pcd->wkup_rdy = 1;
        } else {
            pcd->wkup_rdy = 0;
        }

        pcd->link_state = state;
        break;

    case DWC_LINK_STATE_U3:
        /* If transitioning to 3 */
        if (pcd->link_state != DWC_LINK_STATE_U3)
            dwc_usb3_gadget_suspend(pcd);
        /* FALL-THRU */

    default:
        pcd->link_state = state;
        pcd->wkup_rdy = 0;
        break;
    }
}

/**
 * This interrupt indicates that the dwc_usb3 controller has detected a
 * resume or remote wakeup sequence.
 */
static void handle_wakeup_detected_intr(dwc_usb3_pcd_t *pcd)
{
    int state;

    USB3_DEBUG("++Resume or Remote Wakeup Detected Interrupt++\n");
    USB3_DEBUG("DSTS=0x%01x\n", usb3_rd32(&pcd->dev_global_regs->dsts));
    state = dwc_usb3_pcd_get_link_state(pcd);
    pcd->link_state = state;

    if (state == DWC_LINK_STATE_U0)
        dwc_usb3_gadget_resume(pcd);
}

/**
 * This interrupt indicates that a U3/L2-L1 Suspend event has occurred.
 */
static void handle_u3_l2l1_susp_intr(dwc_usb3_pcd_t *pcd)
{
    int state;

    if (pcd->usb3_dev->snpsid < 0x5533230a)
        return;

    state = dwc_usb3_pcd_get_link_state(pcd);
    USB3_DEBUG("LINK state=%d\n", state);

    switch (state) {
    case DWC_LINK_STATE_U0:
        /* If transitioning from 3->0 */
        if (pcd->link_state == DWC_LINK_STATE_U3) {
            USB3_DEBUG("Enabling function remote wake\n");
            pcd->wkup_rdy = 1;
        } else {
            pcd->wkup_rdy = 0;
        }

        pcd->link_state = state;
        break;

    case DWC_LINK_STATE_U3:
        /* If transitioning to 3 */
        if (pcd->link_state != DWC_LINK_STATE_U3)
            dwc_usb3_gadget_suspend(pcd);
        /* FALL-THRU */

    default:
        pcd->link_state = state;
        pcd->wkup_rdy = 0;
        break;
    }
}

/**
 * This routine handles the SOF Interrupts. At this time the SOF Interrupt
 * is disabled.
 */
static void handle_sof_intr(dwc_usb3_pcd_t *pcd)
{
    USB3_DEBUG("SOF\n");
}

/**
 * This interrupt indicates that an EP has a pending interrupt.
 */
void dwc_usb3_handle_ep_intr(dwc_usb3_pcd_t *pcd, int physep, uint32_t event)
{
    dwc_usb3_pcd_ep_t *ep;
    int epnum, is_in, temp;
    char *dir;

    //USB3_DEBUG("%s(%lx,%d,0x%08x)\n", __func__,(unsigned long)pcd, physep, event);

    /* Physical Out EPs are even, physical In EPs are odd */
    is_in = physep & 1;
    epnum = physep >> 1 & 0xf;

    /* Get EP pointer */
    if (is_in) {
        ep = dwc_usb3_get_in_ep(pcd, epnum);
        dir = "IN";
//        if (epnum)
//            USB3_DEBUG("%s(%lx,  ep%d, 0x%08x)\n",
//                __func__,(unsigned long)ep,  epnum, event);
    } else {
        ep = dwc_usb3_get_out_ep(pcd, epnum);
//        if (epnum)
//            USB3_DEBUG("%s(%lx, ep%d, 0x%08x)\n",
//                __func__,(unsigned long)ep, epnum, event);
        dir = "OUT";
    }

    //USB3_DEBUG("%s EP intr\n", dir);

#ifdef VERBOSE
//    USB3_DEBUG("EP%d-%s: type=%d mps=%d\n",
//           ep->dwc_ep.num, (ep->dwc_ep.is_in ? "IN" : "OUT"),
//           ep->dwc_ep.type, ep->dwc_ep.maxpacket);
#endif
#ifdef SELA_PLATFORM
    if (pcd->ep_event) {
        int evt = event >> DWC_DEPEVT_INTTYPE_SHIFT &
              DWC_DEPEVT_INTTYPE_BITS >> DWC_DEPEVT_INTTYPE_SHIFT;
        evt |= epnum << 8 | is_in << 15;
        *pcd->ep_event = evt;
    }
#endif

    temp = pcd->usb3_dev->hibernate;
    if (temp >= DWC_HIBER_SLEEPING && temp != DWC_HIBER_WAIT_U0 &&
        temp != DWC_HIBER_SS_DIS_QUIRK) {
        USB3_INFO("EP%d-%s: got event 0x%08x while hibernating\n",
              ep->dwc_ep.num, (ep->dwc_ep.is_in ? "IN" : "OUT"), event);
        return;
    }
    //USB3_DEBUG("EP interupt: 0x%x", event);
    switch (event & DWC_DEPEVT_INTTYPE_BITS) {
    case DWC_DEPEVT_XFER_CMPL << DWC_DEPEVT_INTTYPE_SHIFT:
//        USB3_DEBUG("[EP%d] %s xfer complete\n", epnum, dir);

        ep->dwc_ep.xfer_started = 0;

        if (ep->dwc_ep.type != UE_ISOCHRONOUS) {
            /* Complete the transfer */
            if (epnum == 0) {
                dwc_usb3_handle_ep0_xfer(pcd, event);
            } else {
                dwc_usb3_complete_request(pcd, ep, event);
//                USB3_DEBUG("[EP%d] %s xfer started:%u\n",
//                    epnum, dir, ep->dwc_ep.xfer_started);
            }
        } else {
            //USB3_INFO("[EP%d] %s xfer complete for ISOC EP!\n",epnum, dir);
        }

        break;

    case DWC_DEPEVT_XFER_IN_PROG << DWC_DEPEVT_INTTYPE_SHIFT:
//        USB3_DEBUG("[EP%d] %s xfer in progress\n", epnum, dir);

        if (ep->dwc_ep.type == UE_ISOCHRONOUS) {
#if 0
            uint32_t now_uf, evt_uf;

            /* Don't complete transfer if it's way in the past */
            now_uf = dwc_usb3_get_frame(pcd);
            evt_uf = dwc_usb3_get_eventsofn(event);
            now_uf &= DWC_DEPEVT_ISOC_UFRAME_NUM_BITS >>
                  DWC_DEPEVT_ISOC_UFRAME_NUM_SHIFT;
            if (now_uf - evt_uf < 0x8000)
#endif
                /* Complete the transfer */
            dwc_usb3_complete_request(pcd, ep, event);
        } else {
//            USB3_INFO(
//                "[EP%d] %s xfer in progress for non-ISOC EP!\n",
//                 epnum, dir);

            /* Complete the transfer */
            if (epnum == 0)
                dwc_usb3_handle_ep0_xfer(pcd, event);
            else
                dwc_usb3_complete_request(pcd, ep, event);
        }

        break;

    case DWC_DEPEVT_XFER_NRDY << DWC_DEPEVT_INTTYPE_SHIFT:
//        USB3_DEBUG("[EP%d] %s xfer not ready\n", epnum, dir);

        if (epnum == 0) {
            switch (pcd->ep0state) {
            case EP0_IN_WAIT_GADGET:
            case EP0_IN_WAIT_NRDY:
                if (is_in)
                    dwc_usb3_handle_ep0_xfer(pcd, event);
                break;
            case EP0_OUT_WAIT_GADGET:
            case EP0_OUT_WAIT_NRDY:
                if (!is_in)
                    dwc_usb3_handle_ep0_xfer(pcd, event);
                break;
            default:
                break;
            }
        } else if (ep->dwc_ep.type == UE_ISOCHRONOUS) {
 //           USB3_DEBUG("[EP%d] %s xfer not ready for ISOC EP!\n", epnum, dir);
            if (!ep->dwc_ep.xfer_started)
                dwc_usb3_gadget_isoc_ep_start(pcd, ep, event);
        } else {
        }

        break;

    case DWC_DEPEVT_FIFOXRUN << DWC_DEPEVT_INTTYPE_SHIFT:
        USB3_ERROR("[EP%d] %s FIFO Underrun Error!\n", epnum, dir);
        break;

    case DWC_DEPEVT_EPCMD_CMPL << DWC_DEPEVT_INTTYPE_SHIFT:
        USB3_ERROR("[EP%d] %s Command Complete!\n", epnum, dir);
        break;

    default:
        USB3_ERROR("[EP%d] %s Unknown event!\n", epnum, dir);
        break;
    }
}

/**
 * PCD interrupt handler.
 *
 * The PCD handles the device interrupts. Many conditions can cause a
 * device interrupt. When an interrupt occurs, the device interrupt
 * service routine determines the cause of the interrupt and
 * dispatches handling to the appropriate routine.
 */
int dwc_usb3_handle_dev_intr(dwc_usb3_pcd_t *pcd, uint32_t event)
{
    uint32_t dint = event >> DWC_DEVT_SHIFT & DWC_DEVT_BITS >> DWC_DEVT_SHIFT;
    int temp, ret = 0;

#ifdef VERBOSE
    //USB3_DEBUG("%s() event=%08x\n", __func__, event);
#endif
#ifdef SELA_PLATFORM
    if (pcd->dev_event)
        *pcd->dev_event = dint;
#endif

    temp = pcd->usb3_dev->hibernate;
    if (temp >= DWC_HIBER_SLEEPING && temp != DWC_HIBER_WAIT_U0 &&
        temp != DWC_HIBER_SS_DIS_QUIRK) {
        //USB3_INFO("Device: got event 0x%08x while hibernating\n",event);
        return 0;
    }

    switch (dint) {
    case DWC_DEVT_DISCONN:
        USB3_DEBUG("----- DEVICE EVENT ----- Disconnect\n");
        ret = handle_disconnect_intr(pcd);
        break;

    case DWC_DEVT_USBRESET:
        USB3_DEBUG("----- DEVICE EVENT0x%x ----- USB Reset\n", event);
        handle_usb_reset_intr(pcd);
        break;

    case DWC_DEVT_CONNDONE:
        USB3_DEBUG("----- DEVICE EVENT ----- Connect Done\n");
        dwc_usb3_handle_connect_done_intr(pcd);
        break;

    case DWC_DEVT_ULST_CHNG:
        USB3_DEBUG("----- DEVICE EVENT ----- Link Status Change\n");
        handle_link_status_change_intr(pcd);
        break;

    case DWC_DEVT_WKUP:
        USB3_DEBUG("----- DEVICE EVENT ----- Wakeup\n");
        handle_wakeup_detected_intr(pcd);
        break;

    case DWC_DEVT_HIBER_REQ:
        USB3_DEBUG("----- DEVICE EVENT ----- Hibernation Request\n");
        ret = handle_hiber_req_intr(pcd, event);
        break;

    case DWC_DEVT_U3_L2L1_SUSP:
        USB3_DEBUG("----- DEVICE EVENT ----- U3/L2-L1 Suspend Event\n");
        handle_u3_l2l1_susp_intr(pcd);
        break;

    case DWC_DEVT_SOF:
        USB3_DEBUG("----- DEVICE EVENT ----- Start of Frame\n");
        handle_sof_intr(pcd);
        break;

    case DWC_DEVT_ERRATICERR:
        USB3_DEBUG("----- DEVICE EVENT ----- Erratic Error\n");
        break;

    case DWC_DEVT_CMD_CMPL:
        USB3_DEBUG("----- DEVICE EVENT ----- Command Complete\n");
        break;

    case DWC_DEVT_OVERFLOW:
        USB3_DEBUG("----- DEVICE EVENT ----- Overflow\n");
        break;

    default:
        USB3_DEBUG("----- DEVICE EVENT ----- Unknown event!\n");
        break;
    }

    return ret;
}

/**
 * This is the common interrupt handler routine.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 * @param irq   IRQ number passed in by Linux kernel.
 * @return      1 if an interrupt event was seen, 0 if not.
 */
int dwc_usb3_irq(dwc_usb3_device_t *dev)
{
    int state, temp, ret;

#ifdef SSIC
    uint32_t gsts, sevt;

    gsts = usb3_rd32(&dev->core_global_regs->gsts);
    sevt = usb3_rd32(&dev->ssic_regs->sevt[0]);
    //USB3_DEBUG("%s: gsts=0x%08x, sevt=0x%08x\n", __func__, gsts, sevt);
#endif

    if (!dev->cmn_irq_installed)
        return 0;

#ifdef SSIC
    gsts = usb3_rd32(&dev->core_global_regs->gsts);
    if (gsts & DWC_GSTS_SSIC_IP_BIT) {
        dwc_usb3_handle_ssic_event(dev);
        ret = 1;
    }
#endif

    state = dev->hibernate;

    if (state != DWC_HIBER_SLEEPING && dev->snpsid >= 0x5533230a &&
                            dev->hiber_wait_u0) {
        /* Handle waiting for U0 after requesting link state RECOVERY,
         * because we don't have the link state change event enabled.
         * We also do this in dwc_wait_pme_thread() in case an event
         * doesn't come.
         */
        temp = dwc_usb3_pcd_get_link_state(&dev->pcd);
        dev->pcd.link_state = temp;
        USB3_DEBUG("intr WAIT_U0 state=%d\n", temp);

        if (temp == DWC_LINK_STATE_U0) {
            USB3_DEBUG("intr WAIT_U0 setting speed\n");
            dev->pcd.speed = dwc_usb3_get_device_speed(&dev->pcd);
            if (dev->pcd.remote_wakeup_enable)
                dwc_usb3_pcd_remote_wake(&dev->pcd, 0);
            dev->hiber_wait_u0 = 0;
        }
    }

    if (state >= DWC_HIBER_SLEEPING) {
        if (state == DWC_HIBER_WAIT_U0 ||
            state == DWC_HIBER_SS_DIS_QUIRK) {
            dev->hibernate = DWC_HIBER_AWAKE;
        } else {
            if (dev->pme_ready) {
#ifdef SELA_PLATFORM
                return 1;
#else
                ret = dwc_usb3_handle_pme_intr(dev);
                return ret;
#endif
            } else {
                if (state != DWC_HIBER_WAIT_LINK_UP)
                    USB3_INFO("Intr in hibernate but pme_ready not set\n");
                return 1;
            }
        }
    }

    ret = dwc_usb3_handle_event(dev);
    if (ret == 2)
        ret = 1;

#ifdef SSIC
    gsts = usb3_rd32(&dev->core_global_regs->gsts);
    sevt = usb3_rd32(&dev->ssic_regs->sevt[0]);
    USB3_DEBUG("%s DONE: gsts=0x%08x, sevt=0x%08x\n", __func__, gsts, sevt);
#endif

    return ret;
}

#define ___PCD_HIBER____
/**
 * This routine sends the core into hibernation, saving the core's runtime
 * state if requested.
 */
void dwc_enter_hibernation(dwc_usb3_pcd_t *pcd, int save_state)
{
    dwc_usb3_device_t *dev = pcd->usb3_dev;
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
    dwc_usb3_pcd_ep_t *ep;
    int num_in_eps, num_out_eps, i;
    uint32_t temp;

    USB3_DEBUG("%s(%d)\n", __func__, save_state);
    num_in_eps = pcd->num_in_eps;
    num_out_eps = pcd->num_out_eps;

    //select clk_src to bus_clk before enter U3
    dwc_usb3_ramclk_select(dev, 0);

    dev->hiber_wait_u0 = 0;
    dwc_usb3_dis_usb2_suspend(pcd);

    /* Issue an "End Transfer" command for all active transfers with the
     * ForceRM field set to 0, including the default control endpoint 0.
     */
    ep = pcd->ep0;
    if (ep->dwc_ep.active) {
        if (ep->dwc_ep.tri_in) {
            USB3_DEBUG("EndXfer on phys EP1 (IN)\n");
            ep_reg = ep->dwc_ep.in_ep_reg;
            ep->dwc_ep.condition = 0;
            dwc_usb3_dep_endxfer(pcd, ep_reg, ep->dwc_ep.tri_in - 1,
                         0, &ep->dwc_ep.condition);
            ep->dwc_ep.tri_in = 0;
        }

        if (ep->dwc_ep.tri_out) {
            USB3_DEBUG("EndXfer on phys EP0 (OUT)\n");
            ep_reg = ep->dwc_ep.out_ep_reg;
            ep->dwc_ep.condition = 0;
            dwc_usb3_dep_endxfer(pcd, ep_reg, ep->dwc_ep.tri_out - 1,
                         0, &ep->dwc_ep.condition);
            ep->dwc_ep.tri_out = 0;
        }
    }

    for (i = 0; i < num_in_eps; i++) {
        ep = pcd->in_ep[i];
        if (ep->dwc_ep.active && ep->dwc_ep.tri_in) {
            USB3_DEBUG("EndXfer on phys EP%d (IN)\n", i * 2 + 3);
            ep_reg = ep->dwc_ep.in_ep_reg;
            ep->dwc_ep.condition = 0;
            dwc_usb3_dep_endxfer(pcd, ep_reg, ep->dwc_ep.tri_in - 1,
                         0, &ep->dwc_ep.condition);
            ep->dwc_ep.tri_in = 0;
        }
        ep->dwc_ep.xfer_started = 0;
    }

    for (i = 0; i < num_out_eps; i++) {
        ep = pcd->out_ep[i];
        if (ep->dwc_ep.active && ep->dwc_ep.tri_out) {
            USB3_DEBUG("EndXfer on phys EP%d (OUT)\n", i * 2 + 2);
            ep_reg = ep->dwc_ep.out_ep_reg;
            ep->dwc_ep.condition = 0;
            dwc_usb3_dep_endxfer(pcd, ep_reg, ep->dwc_ep.tri_out - 1,
                         0, &ep->dwc_ep.condition);
            ep->dwc_ep.tri_out = 0;
        }
        ep->dwc_ep.xfer_started = 0;
    }

    if (save_state) {
        USB3_DEBUG("Saving state 1\n");

        /* Issue a "Get Endpoint State" endpoint command for each active
         * endpoint, and save the bits that are returned for use after
         * coming out of hibernation.
         *
         * In addition, software must remember if the endpoint is
         * currently in a Halted state. The endpoint is in a Halted
         * state if software has issued a "Set STALL" command and has
         * not issued a "Clear STALL" command.
         */
        ep = pcd->ep0;
        if (ep->dwc_ep.active) {
            USB3_DEBUG("Saving state of phys EP1 (IN)\n");
            ep_reg = ep->dwc_ep.in_ep_reg;
            pcd->ep0_in_save_state = dwc_usb3_dep_getepstate(pcd, ep_reg);
            USB3_DEBUG("IN save state=%08x\n", pcd->ep0_in_save_state);
            USB3_DEBUG("Saving state of phys EP0 (OUT)\n");
            ep_reg = ep->dwc_ep.out_ep_reg;
            pcd->ep0_out_save_state = dwc_usb3_dep_getepstate(pcd, ep_reg);
            USB3_DEBUG("OUT save state=%08x\n", pcd->ep0_out_save_state);
            ep->dwc_ep.stalled_save = ep->dwc_ep.stopped;
        }

        for (i = 0; i < num_in_eps; i++) {
            ep = pcd->in_ep[i];
            if (ep->dwc_ep.active) {
                USB3_DEBUG("Saving state of phys EP%d (IN)\n", i * 2 + 3);
                ep_reg = ep->dwc_ep.in_ep_reg;
                ep->dwc_ep.save_state = dwc_usb3_dep_getepstate(pcd, ep_reg);
                ep->dwc_ep.stalled_save = ep->dwc_ep.stopped;
            }
        }

        for (i = 0; i < num_out_eps; i++) {
            ep = pcd->out_ep[i];
            if (ep->dwc_ep.active) {
                USB3_DEBUG("Saving state of phys EP%d (OUT)\n", i * 2 + 2);
                ep_reg = ep->dwc_ep.out_ep_reg;
                ep->dwc_ep.save_state = dwc_usb3_dep_getepstate(pcd, ep_reg);
                ep->dwc_ep.stalled_save = ep->dwc_ep.stopped;
            }
        }
    } else {
        pcd->ep0state = EP0_IDLE;
    }

    dwc_usb3_ena_usb2_suspend(pcd);
    dev->hibernate = DWC_HIBER_SLEEPING;

    /* Set DCTL.RunStop to 0, DCTL.KeepConnect to 1 (or 0 if disconnected),
     * and wait for DSTS.Halted to be set to 1. Software must service any
     * events that are generated while it is waiting for Halted to be set
     * to 1.
     */
    temp = usb3_rd32(&pcd->dev_global_regs->dctl);
    temp &= ~DWC_DCTL_RUN_STOP_BIT;
    if (!save_state)
        temp &= ~DWC_DCTL_KEEP_CONNECT_BIT;
    usb3_wr32(&pcd->dev_global_regs->dctl, temp);

    USB3_DEBUG("Cleared Run/Stop bit, waiting for Halt bit\n");
    i = 25000;
    do {
        if (!dwc_usb3_handle_event(dev))
            usb3_udelay(2);
        temp = usb3_rd32(&pcd->dev_global_regs->dsts);
        if (--i == 0) {
            /* If there is data stuck in the Rx FIFO, then the
             * controller will never set the DevCtrlHlt bit. To
             * handle that case, after about 25ms flush any data
             * that remains in the Rx FIFO.
             */
            USB3_DEBUG("wait CTL_HLT timeout!\n");
            if (!(temp & DWC_DSTS_RXFIFO_EMPTY_BIT))
                dwc_usb3_flush_fifo(pcd, 0); // 0 = Rx FIFO
        }
    } while (!(temp & DWC_DSTS_DEV_CTRL_HLT_BIT));

    /* Unconditionally save GUCTL/GUCTL1 */
    dev->guctl_save = usb3_rd32(&dev->core_global_regs->guctl);
    dev->guctl1_save = usb3_rd32(&dev->core_global_regs->guctl1);

    if (save_state) {
        USB3_DEBUG("Saving state 2\n");

        /* Read the D* registers (DCTL, DCFG, DEVTEN) and G* registers
         * (GSBUSCFG0/1, GCTL, GTXTHRCFG, GRXTHRCFG, GTXFIFOSIZn,
         * GRXFIFOSIZ0, GUSB3PIPECTL0, GUSB2PHYCFG0) and save their
         * state.
         */
        dev->dcfg_save = usb3_rd32(&pcd->dev_global_regs->dcfg);
        USB3_DEBUG("DCFG=%08x\n", dev->dcfg_save);
        dev->dctl_save = usb3_rd32(&pcd->dev_global_regs->dctl);
        dev->gtxfifosiz0_save =
            usb3_rd32(&dev->core_global_regs->gtxfifosiz[0]);
        dev->gtxfifosiz1_save =
            usb3_rd32(&dev->core_global_regs->gtxfifosiz[1]);
        dev->gtxfifosiz2_save =
            usb3_rd32(&dev->core_global_regs->gtxfifosiz[2]);
        dev->gtxfifosiz3_save =
            usb3_rd32(&dev->core_global_regs->gtxfifosiz[3]);
        dev->grxfifosiz0_save =
            usb3_rd32(&dev->core_global_regs->grxfifosiz[0]);
        dwc_usb3_set_scratchpad_buf_array(pcd,
                    pcd->hiber_scratchpad_array_dma);

        /* Set the DCTL.CSS bit and wait for the save state process to
         * complete by polling for DSTS.SSS to equal 0.
         */
        temp = usb3_rd32(&pcd->dev_global_regs->dsts);
        USB3_DEBUG("DSTS before=%1x\n", temp);
        temp = usb3_rd32(&pcd->dev_global_regs->dctl);
        USB3_DEBUG("DCTL before=%1x\n", temp);
        temp |= DWC_DCTL_CSS_BIT;
        usb3_wr32(&pcd->dev_global_regs->dctl, temp);
        temp = usb3_rd32(&pcd->dev_global_regs->dctl);
        USB3_DEBUG("DCTL after=%1x\n", temp);

        USB3_DEBUG("Set CSS bit, waiting for SSS bit clear\n");
        do {
            usb3_udelay(1);
            temp = usb3_rd32(&pcd->dev_global_regs->dsts);
        } while (temp & DWC_DSTS_SSS_BIT);
        USB3_DEBUG("DSTS after=%1x\n", temp);
#if 0
        /* If the save failed, the DSTS.SRE field will indicate an
         * error.
         */
        if (temp & DWC_DSTS_SRE_BIT) {
            USB3_ERROR("### Save state failed! ###\n");

            /* What should we do here ?? */
            return;
        }
#endif
    }

    /* Communicate with the power controller to set the power state to D3 */
    dwc_usb3_power_ctl(dev, 0);
    dev->pme_ready = 1;

    USB3_INFO("In D3\n");

    /* Remove core well power */
    // This is "faked" by the FPGA
}

/**
 * This routine restarts any transfer that was in progress on an EP when the
 * core entered hibernation.
 */
static void dwc_reenable_xfer_and_restart(dwc_usb3_pcd_t *pcd,
                      dwc_usb3_pcd_ep_t *ep)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;
    dwc_usb3_dma_desc_t *desc;
    dwc_dma_t desc_dma;
    uint8_t *tri;
    int i, owned;

    USB3_DEBUG("%s()\n", __func__);
    USB3_DEBUG("phys EP%d-%s\n", ep->dwc_ep.phys,
           ep->dwc_ep.is_in ? "IN" : "OUT");
    desc = ep->dwc_ep.dma_desc;

    /* Find the first non-hw-owned TRB */
    for (i = 0; i < ep->dwc_ep.num_desc; i++, desc++) {
        if (!dwc_usb3_is_hwo(desc) &&
            !(dwc_usb3_get_xfersts(desc) & DWC_TRBRSP_XFER_IN_PROG)) {
            USB3_DEBUG("Found non-hw-owned TRB at %d\n", i);
            break;
        }
    }

    if (i == ep->dwc_ep.num_desc)
        desc = ep->dwc_ep.dma_desc;

    /* Find the first hw-owned TRB */
    for (i = 0, owned = -1; i < ep->dwc_ep.num_desc; i++) {
        /* If status == 4, this TRB's xfer was in progress prior to
         * entering hibernation
         */
        if (dwc_usb3_get_xfersts(desc) & DWC_TRBRSP_XFER_IN_PROG) {
            USB3_DEBUG("Found in-progress TRB at %d\n", i);

            /* Set HWO back to 1 so the xfer can continue */
            desc->control |= DWC_DSCCTL_HWO_BIT;
            owned = i;
            break;
        }

        /* Save the index of the first TRB with the HWO bit set */
        if (dwc_usb3_is_hwo(desc)) {
            USB3_DEBUG("Found hw-owned TRB at %d\n", i);
            owned = i;
            break;
        }

        desc++;
        if (desc == ep->dwc_ep.dma_desc + ep->dwc_ep.num_desc)
            desc = ep->dwc_ep.dma_desc;
    }

    wmb();
    ep->dwc_ep.hiber_desc_idx = 0;

    if (owned < 0)
        /* No TRB had HWO bit set, fine */
        return;

    USB3_DEBUG("desc=%08lx\n", (unsigned long)desc);

    /* Restart of Isoc EPs is deferred until the host polls the EP */
    if (ep->dwc_ep.type == UE_ISOCHRONOUS) {
        USB3_DEBUG("Deferring restart until host polls\n");
        ep->dwc_ep.hiber_desc_idx = owned + 1;
        return;
    }

#ifdef VERBOSE
    USB3_DEBUG("%08x %08x %08x %08x\n",
           *((unsigned *)desc), *((unsigned *)desc + 1),
           *((unsigned *)desc + 2), *((unsigned *)desc + 3));
#endif
    /* Now restart at the first TRB found with HWO set */
    if (ep->dwc_ep.is_in) {
        ep_reg = ep->dwc_ep.in_ep_reg;
        tri = &ep->dwc_ep.tri_in;
    } else {
        ep_reg = ep->dwc_ep.out_ep_reg;
        tri = &ep->dwc_ep.tri_out;
    }

    USB3_DEBUG("Restarting xfer\n");
    desc = ep->dwc_ep.dma_desc + owned;
    desc_dma = (dwc_dma_t)((unsigned long)ep->dwc_ep.dma_desc_dma + owned * 16);
    USB3_DEBUG("desc=%08lx\n", (unsigned long)desc);

    dwc_usb3_dis_usb2_suspend(pcd);
    *tri = dwc_usb3_dep_startxfer(pcd, ep_reg, desc_dma, 0) + 1;
    dwc_usb3_ena_usb2_suspend(pcd);
}

/**
 * This routine finishes exiting from hibernation once the device is connected.
 */
void dwc_exit_hibernation_after_connect(dwc_usb3_pcd_t *pcd, int connected)
{
    dwc_usb3_pcd_ep_t *ep;
    int num_in_eps, num_out_eps, i;
    uint32_t temp;

    USB3_DEBUG("%s(%d)\n", __func__, connected);

    /* Perform the steps in Section 9.1.5 "Initialization on
     * SetConfiguration or SetInterface Command" in [DWSS].
     *
     * While issuing the DEPCFG commands, set each endpoint's sequence
     * number and flow control state to the value read during the save.
     *
     * If the endpoint was in the Halted state prior to entering
     * hibernation, software must issue the "Set STALL" endpoint command
     * to put the endpoint back into the Halted state.
     */
    num_in_eps = pcd->num_in_eps;
    num_out_eps = pcd->num_out_eps;

    pcd->eps_enabled = 0;

    ep = pcd->ep0;
    if (ep->dwc_ep.active)
        /* Setting STALL on EP0 caused problems */
        ep->dwc_ep.stalled_save = 0;

    for (i = 0; i < num_in_eps; i++) {
        ep = pcd->in_ep[i];
        if (ep->dwc_ep.active) {
            ep->dwc_ep.ena_once = 0;
            USB3_DEBUG("Activating phys EP%d (IN)\n", i * 2 + 3);
            dwc_usb3_ep_activate(pcd, ep, 1);
            if (ep->dwc_ep.stalled_save) {
                ep->dwc_ep.stalled_save = 0;
                USB3_DEBUG("Stalling phys EP%d (IN)\n", i * 2 + 3);
                dwc_usb3_pcd_ep_set_stall(pcd, ep);
                ep->dwc_ep.stopped = 1;
            }
        }
    }

    for (i = 0; i < num_out_eps; i++) {
        ep = pcd->out_ep[i];
        if (ep->dwc_ep.active) {
            ep->dwc_ep.ena_once = 0;
            USB3_DEBUG("Activating phys EP%d (OUT)\n", i * 2 + 2);
            dwc_usb3_ep_activate(pcd, ep, 1);
            if (ep->dwc_ep.stalled_save) {
                ep->dwc_ep.stalled_save = 0;
                USB3_DEBUG( "Stalling phys EP%d (OUT)\n", i * 2 + 2);
                dwc_usb3_pcd_ep_set_stall(pcd, ep);
                ep->dwc_ep.stopped = 1;
            }
        }
    }

    /* (In this step, software re-configures the existing endpoints and
     * starts their transfers).
     *
     * When software issued the EndXfer command with the ForceRM field set
     * to '0' prior to entering hibernation, the core may have written back
     * an active TRB for the transfer, setting the HWO bit to '0'. Software
     * must ensure that the TRB is valid and set the HWO bit back to '1'
     * prior to re-starting the transfer in this step.
     */
    for (i = 0; i < num_in_eps; i++) {
        ep = pcd->in_ep[i];
        if (ep->dwc_ep.active) {
            USB3_DEBUG("Restarting xfer on phys EP%d (IN)\n", i * 2 + 3);
            dwc_reenable_xfer_and_restart(pcd, ep);
        }
    }

    for (i = 0; i < num_out_eps; i++) {
        ep = pcd->out_ep[i];
        if (ep->dwc_ep.active) {
            USB3_DEBUG("Restarting xfer on phys EP%d (OUT)\n", i * 2 + 2);
            dwc_reenable_xfer_and_restart(pcd, ep);
        }
    }

    /* If the core is already connected to the host (DSTS.USBLnkSt == 0, 2,
     * 3, 14, or 15), set DCTL.ULStChngReq to '8' as described in Table 7-47
     * of [DWSS].
     *
     * If the host initiated resume, this step completes the transition to
     * U0. If the host did not initiate resume, this step causes the device
     * to initiate resume (remote wakeup).
     */
    if (connected) {
        USB3_DEBUG("Already connected, requesting link state Recovery\n");
        dwc_usb3_pcd_set_link_state(pcd, DWC_LINK_STATE_REQ_RECOVERY);
        //dwc_udelay(pcd->usb3_dev, 1);
        //dwc_usb3_pcd_set_link_state(pcd, 0);
        pcd->usb3_dev->hiber_wait_u0 = 1;
        pcd->usb3_dev->hibernate = DWC_HIBER_WAIT_U0;
        temp = dwc_usb3_pcd_get_link_state(pcd);
        USB3_DEBUG("Link state %d\n", temp);
        pcd->link_state = temp;
    } else {
        pcd->usb3_dev->hiber_wait_u0 = 0;
    }
}

/**
 * This routine wakes the core from hibernation.
 */
int dwc_exit_hibernation(dwc_usb3_pcd_t *pcd, int restore_state)
{
    dwc_usb3_device_t *dev = pcd->usb3_dev;
    uint32_t temp;

    USB3_DEBUG("%s(%d)\n", __func__, restore_state);

    /* Enable core well power */
    // This is "faked" by the FPGA

    /* Communicate with the power controller to set the power state to D0 */
    dwc_usb3_power_ctl(dev, 1);
    dev->pme_ready = 0;

    USB3_INFO("In D0\n");
    dev->hibernate = DWC_HIBER_AWAKE;

    /* Unconditionally restore GUCTL/GUCTL1 */
    usb3_wr32(&dev->core_global_regs->guctl, dev->guctl_save);
    usb3_wr32(&dev->core_global_regs->guctl1, dev->guctl1_save);

    /* If the reset value of GSBUSCFG0/1 is not correct, write these
     * registers with the desired values.
     */
    if (dev->program_gsbuscfg) {
        usb3_wr32(&dev->core_global_regs->gsbuscfg0,
             dev->gsbuscfg0);
        usb3_wr32(&dev->core_global_regs->gsbuscfg1,
             dev->gsbuscfg1);
    }

    if (restore_state) {
        USB3_DEBUG("Restoring state\n");

        /* Issue a "Set Scratchpad Buffer Array" device generic command
         * and wait for completion by polling the DGCMD.CmdAct bit.
         */
        dwc_usb3_set_scratchpad_buf_array(pcd,
                    pcd->hiber_scratchpad_array_dma);

        /* Write '1' to DCTL.CRS to start the restore process and wait
         * for completion by polling the DSTS.RSS bit.
         */
        temp = usb3_rd32(&pcd->dev_global_regs->dsts);
        USB3_DEBUG("DSTS before=%1x\n", temp);
        temp = usb3_rd32(&pcd->dev_global_regs->dctl);
        USB3_DEBUG("DCTL before=%1x\n", temp);
        temp |= DWC_DCTL_CRS_BIT;
        usb3_wr32(&pcd->dev_global_regs->dctl, temp);
        temp = usb3_rd32(&pcd->dev_global_regs->dctl);
        USB3_DEBUG("DCTL after=%1x\n", temp);

        USB3_DEBUG("Set CRS bit, waiting for RSS bit clear\n");
        do {
            usb3_udelay(1);
            temp = usb3_rd32(&pcd->dev_global_regs->dsts);
        } while (temp & DWC_DSTS_RSS_BIT);
        USB3_DEBUG("DSTS after=%1x\n", temp);
#if 0
        /* If the restore failed, the DSTS.SRE field will indicate an
         * error.
         */
        if (temp & DWC_DSTS_SRE_BIT) {
            USB3_ERROR("### Restore state failed! ###\n");

            /* What should we do here ?? */
            return 1;
        }
#endif
        /* (Restore the remaining D* and G* registers) */
        usb3_wr32(&pcd->dev_global_regs->dcfg, dev->dcfg_save);
        USB3_DEBUG("DCFG=%08x\n", dev->dcfg_save);
        temp = usb3_rd32(&pcd->dev_global_regs->dcfg);
        USB3_DEBUG("DCFG read back %08x\n", temp);
        usb3_wr32(&pcd->dev_global_regs->dctl, dev->dctl_save);
        usb3_wr32(&dev->core_global_regs->gtxfifosiz[0],
             dev->gtxfifosiz0_save);
        usb3_wr32(&dev->core_global_regs->gtxfifosiz[1],
             dev->gtxfifosiz1_save);
        usb3_wr32(&dev->core_global_regs->gtxfifosiz[2],
             dev->gtxfifosiz2_save);
        usb3_wr32(&dev->core_global_regs->gtxfifosiz[3],
             dev->gtxfifosiz3_save);
        usb3_wr32(&dev->core_global_regs->grxfifosiz[0],
             dev->grxfifosiz0_save);
    }

    /* Configure the core as described in [DWSS] Section 9.1.1 "Device
     * Power-On or Soft Reset," excluding the first step (Soft Reset).
     */
    dwc_usb3_pcd_device_init(dev, 0, restore_state);

#ifdef CONFIG_USB3_OTG
    /* Enable Device mode interrupts */
    dwc_usb3_enable_device_interrupts(dev);

    /* Set Run/Stop bit, and Keep-Connect bit if hibernation enabled */
    temp = usb3_rd32(&pcd->dev_global_regs->dctl);
    temp |= DWC_DCTL_RUN_STOP_BIT;
    if (dev->core_params->hibernate &&
        (dev->hwparams1 & DWC_HWP1_EN_PWROPT_BITS) ==
        DWC_EN_PWROPT_HIBERNATION << DWC_HWP1_EN_PWROPT_SHIFT)
        temp |= DWC_DCTL_KEEP_CONNECT_BIT;
    usb3_wr32(&pcd->dev_global_regs->dctl, temp);
#endif

    /*
     * If the LNR (Link-state Not Ready) field of DSTS is set to 1,
     * continue polling the DSTS register until LNR=0.
     */
    for (;;) {
        temp = usb3_rd32(&pcd->dev_global_regs->dsts);
        if (temp & DWC_DSTS_LNR_BIT) {
            usb3_udelay(1);
        } else {
            break;
        }
    }

    /* Read the DSTS register to see the current link state. */
    temp = dwc_usb3_pcd_get_link_state(pcd);
    pcd->link_state = temp;

    if (temp > DWC_LINK_STATE_U3 &&
        temp != DWC_LINK_STATE_EARLY_SUSPEND &&
        temp != DWC_LINK_STATE_RESUME) {
        /* If the core is not connected to the host, wait for a Connect
         * Done event.
         */
        if (temp != DWC_LINK_STATE_RESET) {
            dev->hiber_wait_connect = 1;

            if (temp == DWC_LINK_STATE_SS_DIS &&
                /*pcd->speed != USB_SPEED_SUPER &&*/
                dev->core_params->ssdisquirk) {
                USB3_DEBUG(
                    "Link state SS_DIS, enabling quirk\n");
                dev->hibernate = DWC_HIBER_SS_DIS_QUIRK;
                return DWC_HIBER_SS_DIS_QUIRK;
            }

            USB3_DEBUG("Link state %d, waiting for connect"
                   " before exiting from hibernation\n", temp);
        } else {
            /* If the DSTS.USBLnkSt equals 14, it means a USB reset
             * was received while the core was entering or exiting
             * hibernation. Prior to performing the steps in
             * sections 9.1.2 and 9.1.3, software must write Resume
             * (8) into the DCTL.ULStChngReq field.
             */
            USB3_DEBUG("USB Reset received during hibernation,"
                   " requesting link state Recovery\n");
            dwc_usb3_pcd_set_link_state(pcd,
                        DWC_LINK_STATE_REQ_RECOVERY);
            //dwc_mdelay(dev, 1);
            //dwc_usb3_pcd_set_link_state(pcd, 0);
            dwc_usb3_set_address(pcd, 0);
            dev->hibernate = DWC_HIBER_WAIT_LINK_UP;
            return DWC_HIBER_WAIT_LINK_UP;
        }
    } else {
        USB3_DEBUG("Link state %d, exiting from hibernation\n",
               temp);
        dev->hiber_wait_connect = 0;

        /* Perform the steps in Section 9.1.3 "Initialization on
         * Connect Done" in [DWSS].
         */
        dwc_usb3_handle_connect_done_intr(pcd);

        dwc_exit_hibernation_after_connect(pcd, 1);
    }

    return 0;
}

/**
 * Routine that monitors the dev->hibernate variable and the 'debug'
 * register in the FPGA. dev->hibernate is set to 1 or 2 from the interrupt
 * handler when the core is requesting to enter hibernation. This routine
 * checks whether it is safe to do so (dev->hiber_cnt == 0) and then sets
 * dev->hibernate to 3 and puts the core into hibernation. dev->hibernate >= 3
 * tells the rest of the driver that it cannot access the hardware.
 *
 * When the core is in hibernation, this routine should be called periodically
 * to read the 'debug' register to see if the core is requesting to exit
 * hibernation. If so, it brings the core out of hibernation.
 *
 * Note that this is NOT the way a "real" device would enter and exit
 * hibernation. This code is ONLY for testing hibernation on the Synopsys
 * HAPS platform.
 */
int dwc_usb3_wait_pme(dwc_usb3_device_t *dev)
{
    dwc_usb3_pcd_t *pcd = &dev->pcd;
    unsigned long flags = 1;
    uint32_t temp;
    int state, i;

    dwc_acquire_spinlock_irq(dev, &pcd->lock, flags);
    temp = dev->hibernate;

    if (dev->hiber_cnt == 0) {
        if (temp == DWC_HIBER_ENTER_NOSAVE || temp == DWC_HIBER_ENTER_SAVE) {
            dwc_enter_hibernation(pcd, temp == DWC_HIBER_ENTER_SAVE);
            temp = DWC_HIBER_SLEEPING;
        }
    }

    if (temp == DWC_HIBER_WAIT_LINK_UP) {
        dev->hibernate = DWC_HIBER_AWAKE;
        temp = DWC_HIBER_AWAKE;
        dwc_release_spinlock_irq(dev, &pcd->lock, flags);
        dwc_wait_for_link_up(pcd);
        dwc_acquire_spinlock_irq(dev, &pcd->lock, flags);
    }

    if (temp == DWC_HIBER_WAIT_U0) {
        state = dwc_usb3_pcd_get_link_state(pcd);
        if (state == 0) {
            dev->hibernate = DWC_HIBER_AWAKE;
            temp = DWC_HIBER_AWAKE;
        }
    }

    if (temp == DWC_HIBER_SS_DIS_QUIRK) {
        for (i = 0; i < 500; i++) {
            temp = dev->hibernate;
            if (temp != DWC_HIBER_SS_DIS_QUIRK) {
                USB3_DEBUG("breaking loop after %d ms\n", i);
                break;
            }

            dwc_release_spinlock_irq(dev, &pcd->lock, flags);
            usb3_msleep(1);
            dwc_acquire_spinlock_irq(dev, &pcd->lock, flags);
        }

        if (temp == DWC_HIBER_SS_DIS_QUIRK) {
            if (dwc_usb3_pcd_get_link_state(pcd) == DWC_LINK_STATE_SS_DIS) {
                dwc_enter_hibernation(pcd, 0);
                temp = DWC_HIBER_SLEEPING;
            } else {
                dev->hibernate = DWC_HIBER_AWAKE;
                temp = DWC_HIBER_AWAKE;
            }
        }
    }

    dwc_release_spinlock_irq(dev, &pcd->lock, flags);
    usb3_msleep(1);

    return temp;
}

int dwc_usb3_handle_pme_intr(dwc_usb3_device_t *dev)
{
    int ret;

    USB3_DEBUG("%s()\n", __func__);

    ret = dwc_exit_hibernation(&dev->pcd, 1);
    if (ret)
        USB3_INFO("dwc_exit_hibernation() returned %d\n", ret);

    return 1;
}

void dwc_usb3_power_ctl(dwc_usb3_device_t *dev, int on)
{
    USB3_DEBUG("dwc_usb3_power_ctl :%d!", on);
}

#define __PCD_EP0____

/** The BOS Descriptor */

static usb_dev_cap_20_ext_desc_t cap1_desc = {
    sizeof(usb_dev_cap_20_ext_desc_t),    /* bLength */
    UDESC_DEVICE_CAPABILITY,        /* bDescriptorType */
    USB_DEVICE_CAPABILITY_20_EXTENSION,    /* bDevCapabilityType */
    UCONSTDW(USB_20_EXT_LPM),        /* bmAttributes */
};

static usb_dev_cap_ss_usb_t cap2_desc = {
    sizeof(usb_dev_cap_ss_usb_t),        /* bLength */
    UDESC_DEVICE_CAPABILITY,        /* bDescriptorType */
    USB_DEVICE_CAPABILITY_SS_USB,        /* bDevCapabilityType */
    0x0,                    /* bmAttributes */
    UCONSTW(USB_DC_SS_USB_SPEED_SUPPORT_SS    /* wSpeedsSupported */
        | USB_DC_SS_USB_SPEED_SUPPORT_HIGH
        | USB_DC_SS_USB_SPEED_SUPPORT_FULL),
    USB_DC_SS_USB_SPEED_SUPPORT_FULL,    /* bFunctionalitySupport */
    /* @todo set these to correct values unsupported U1U2 for now*/
    0,                    /* bU1DevExitLat (10 us) */
    UCONSTW(0),                /* wU2DevExitLat (256 us) */
};

static wusb_bos_desc_t bos_desc = {
    5,        /* bLength */
    WUDESC_BOS,                /* bDescriptorType */
    UCONSTW(sizeof(wusb_bos_desc_t)        /* wTotalLength */
        + sizeof(usb_dev_cap_20_ext_desc_t) + sizeof(usb_dev_cap_ss_usb_t)),
    2,                    /* bNumDeviceCaps */

};

/**
 * This routine starts the data stage of a 3-stage control command.
 * pcd->ep0state must be set to EP0_OUT_DATA_PHASE or EP0_IN_DATA_PHASE, and
 * pcd->ep0->dwc_ep.is_in must be set to 0 or 1 before calling this routine.
 * For IN, the data to be sent must be placed in pcd->ep0_status_buf before
 * the call.
 */
void dwc_usb3_pcd_ep0_data_stage(dwc_usb3_pcd_t *pcd, int length)
{
    pcd->ep0_req->dwc_req.buf[0] = (char *)pcd->ep0_status_buf;
    pcd->ep0_req->dwc_req.bufdma[0] = pcd->ep0_status_buf_dma;
    pcd->ep0_req->dwc_req.length = length;
    pcd->ep0_req->dwc_req.actual = 0;
    pcd->ep0_status_pending = 1;
    pcd->ep0->dwc_ep.send_zlp = 0;
    dwc_usb3_pcd_ep0_start_transfer(pcd, pcd->ep0_req);
}

/**
 * This routine processes the SET_ADDRESS Setup Commands.
 */
static void do_set_address(dwc_usb3_pcd_t *pcd)
{
    usb_device_request_t ctrl = pcd->ep0_setup_pkt->req;

    USB3_DEBUG("Do_set_address: ReqType:0x%x,addr:0x%x",
        ctrl.bmRequestType, UGETW(ctrl.wValue));

    if (ctrl.bmRequestType == UT_DEVICE) {
        dwc_usb3_set_address(pcd, UGETW(ctrl.wValue));
        pcd->ep0->dwc_ep.is_in = 1;
        pcd->ep0state = EP0_IN_WAIT_NRDY;
        pcd->state = (UGETW(ctrl.wValue) == 0) ? USB3_STATE_DEFAULT : USB3_STATE_ADDRESSED;
    }
}

/**
 * This routine stalls EP0.
 */
static void ep0_do_stall(dwc_usb3_pcd_t *pcd, int err_val)
{
    dwc_usb3_pcd_ep_t *ep0 = pcd->ep0;

    USB3_INFO("req %02x.%02x protocol STALL; err %d\n",
           pcd->ep0_setup_pkt->req.bmRequestType, pcd->ep0_setup_pkt->req.bRequest, err_val);
    ep0->dwc_ep.is_in = 0;
    dwc_usb3_pcd_ep_set_stall(pcd, ep0);
    ep0->dwc_ep.stopped = 1;
    pcd->ep0state = EP0_IDLE;
    dwc_usb3_pcd_ep0_out_start(pcd);
}

/**
 * Clear the EP halt (STALL), and if there are pending requests start
 * the transfer.
 */
static void do_clear_halt(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg;

    USB3_DEBUG("%s()\n", __func__);

    if (ep->dwc_ep.stall_clear_flag == 0) {
        if (ep != pcd->ep0)
            dwc_usb3_pcd_ep_clear_stall(pcd, ep);

        if (ep->dwc_ep.stopped) {
            ep->dwc_ep.stopped = 0;

            /* If there is a request in the EP queue start it */
            if (ep != pcd->ep0 && ep->dwc_ep.is_in)
                dwc_usb3_gadget_start_next_request(pcd, ep);
        }
    } else {
        dwc_usb3_dis_usb2_suspend(pcd);

        /* Clear sequence number using DEPCFG */
        if (ep->dwc_ep.is_in) {
            ep_reg = ep->dwc_ep.in_ep_reg;
            dwc_usb3_dep_cfg(pcd, ep_reg, ep->dwc_ep.param0in,
                     ep->dwc_ep.param1in, 0);
        } else {
            ep_reg = ep->dwc_ep.out_ep_reg;
            dwc_usb3_dep_cfg(pcd, ep_reg, ep->dwc_ep.param0out,
                     ep->dwc_ep.param1out, 0);
        }

        dwc_usb3_ena_usb2_suspend(pcd);
    }

    /* Start Control Status Phase */
    pcd->ep0->dwc_ep.is_in = 1;
    pcd->ep0state = EP0_IN_WAIT_NRDY;
}

/**
 * This routine handles the Get Descriptor request for the BOS descriptor
 * and the OTG descriptor, and passes all other requests to the Gadget driver.
 */
static void do_get_descriptor(dwc_usb3_pcd_t *pcd)
{
    usb_device_request_t ctrl = pcd->ep0_setup_pkt->req;
    uint8_t desc_type = UGETW(ctrl.wValue) >> 8;
    int ret;

#if defined(CONFIG_USB3_OTG) || !defined(__linux__) || !defined(DWC_BOS_IN_GADGET)
    uint16_t max = UGETW(ctrl.wLength);
    char *buf = pcd->ep0_status_buf;
    int length;
#endif

#ifdef DEBUG_EP0
    USB3_DEBUG("GET_DESCRIPTOR  RequestType:%02x. Request:%02x v%04x i%04x l%04x\n",
           ctrl.bmRequestType, ctrl.bRequest, UGETW(ctrl.wValue),UGETW(ctrl.wIndex), UGETW(ctrl.wLength));
#endif

    switch (desc_type) {
#ifdef CONFIG_USB3_OTG
    case UDESC_OTG:
        USB3_PRINT("GET_DESCRIPTOR(OTG)");
        buf[0] = 5;
        buf[1] = UDESC_OTG;
        pcd->speed == USB_SPEED_SUPER ? buf[2] = 0xd, buf[2] = 0x7;
        buf[3] = 0;
        pcd->speed == USB_SPEED_SUPER ? buf[4] = 0x3, buf[4] = 0x2;
        length = 5;
        dwc_usb3_pcd_ep0_data_stage(pcd, length < max ? length : max);
        break;
#endif

    case UDESC_BOS:
        USB3_PRINT("GET_DESCRIPTOR(BOS)");
        if (pcd->speed != USB_SPEED_SUPER &&
            pcd->usb3_dev->core_params->nobos) {
            USB3_ERROR("GET_DESCRIPTOR(BOS)  ERROR! speed:0x%x, nobos!",pcd->speed);
            ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
            return;
        }

        memcpy(buf, &bos_desc, sizeof(bos_desc));
        buf += sizeof(bos_desc);

        if (pcd->usb3_dev->core_params->besl) {
            uint32_t d = UGETDW(cap1_desc.bmAttributes);

            d |= USB_20_EXT_BESL | USB_20_EXT_BASELINE_BESL_VALID |
                USB_20_EXT_DEEP_BESL_VALID;
            d &= ~(USB_20_EXT_BASELINE_BESL_BITS |
                   USB_20_EXT_DEEP_BESL_BITS);
            d |= pcd->usb3_dev->core_params->baseline_besl <<
                USB_20_EXT_BASELINE_BESL_SHIFT;
            d |= pcd->usb3_dev->core_params->deep_besl <<
                USB_20_EXT_DEEP_BESL_SHIFT;
            USETDW(cap1_desc.bmAttributes, d);
        }

        if (pcd->usb3_dev->core_params->lpmctl == 0)
            USETDW(cap1_desc.bmAttributes, 0);

        memcpy(buf, &cap1_desc, sizeof(cap1_desc));
        buf += sizeof(cap1_desc);
        memcpy(buf, &cap2_desc, sizeof(cap2_desc));

#ifdef DWC_OPTIONAL_UUID
        //buf += sizeof(cap2_desc);
        //memcpy(buf, &cap3_desc, sizeof(cap3_desc));
#endif
        length = UGETW(bos_desc.wTotalLength);

        //length = sizeof(bos_wcid_desc);
        dwc_usb3_pcd_ep0_data_stage(pcd, length < max ? length : max);
        break;

    default:
        /* Call the Gadget driver's setup routine */
        ret = dwc_usb3_gadget_setup(pcd, &ctrl);
        if (ret < 0)
            ep0_do_stall(pcd, ret);
        break;
    }
}

/**
 * This routine processes the GET_STATUS Setup Commands.
 */
static void do_get_status(dwc_usb3_pcd_t *pcd)
{
    usb_device_request_t ctrl = pcd->ep0_setup_pkt->req;
    char *status = pcd->ep0_status_buf;
    dwc_usb3_pcd_ep_t *ep;
    int length;

#ifdef DEBUG_EP0
    USB3_DEBUG("GET_STATUS %02x.%02x v%04x i%04x l%04x\n",
           ctrl.bmRequestType, ctrl.bRequest, UGETW(ctrl.wValue),
           UGETW(ctrl.wIndex), UGETW(ctrl.wLength));
#endif

    if (UGETW(ctrl.wLength) != 2
#ifdef CONFIG_USB3_OTG
        && UGETW(ctrl.wIndex) != 0xf000
#endif
    ) {
        ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
        return;
    }

    switch (UT_GET_RECIPIENT(ctrl.bmRequestType)) {
    case UT_DEVICE:
#ifdef CONFIG_USB3_OTG
        /* HNP Polling */
        if (UGETW(ctrl.wIndex) == 0xf000)
            *status = pcd->wants_host ? 1 : 0;
        else
#endif
        {
            *status = 1; /* Self powered */

            if (pcd->speed == USB_SPEED_SUPER) {
                if (pcd->state == USB3_STATE_CONFIGURED) {
                    if (dwc_usb3_u1_enabled(pcd))
                        *status |= 1 << 2;

                    if (dwc_usb3_u2_enabled(pcd))
                        *status |= 1 << 3;

                    *status |= pcd->ltm_enable << 4;
                }
            } else {
                *status |= pcd->remote_wakeup_enable << 1;
            }
        }

        USB3_DEBUG("GET_STATUS(Device)=%02x\n", *status);
        *(status + 1) = 0;
        break;

    case UT_INTERFACE:
        *status = 0;
        if (pcd->usb3_dev->core_params->wakeup)
            *status |= 1;
        *status |= pcd->remote_wakeup_enable << 1;
        USB3_DEBUG("GET_STATUS(Interface %d)=%02x\n",
               UGETW(ctrl.wIndex), *status);
        *(status + 1) = 0;
        break;

    case UT_ENDPOINT:
        ep = dwc_usb3_pcd_get_ep_by_addr(pcd, UGETW(ctrl.wIndex));

        /* @todo check for EP stall */
        *status = ep->dwc_ep.stopped;
        USB3_DEBUG("GET_STATUS(Endpoint %d)=%02x\n",
               UGETW(ctrl.wIndex), *status);
        *(status + 1) = 0;
        break;

    default:
        ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
        return;
    }

#ifdef CONFIG_USB3_OTG
    if (UGETW(ctrl.wIndex) == 0xf000)
        length = 1;
    else
#endif
        length = 2;
    dwc_usb3_pcd_ep0_data_stage(pcd, length);
}

/**
 * This routine processes the SET_FEATURE Setup Commands.
 */
static void do_set_feature(dwc_usb3_pcd_t *pcd)
{
    usb_device_request_t ctrl = pcd->ep0_setup_pkt->req;
    dwc_usb3_pcd_ep_t *ep;
    int ret;

#ifdef DEBUG_EP0
    USB3_DEBUG("SET_FEATURE %02x.%02x v%04x i%04x l%04x\n",
           ctrl.bmRequestType, ctrl.bRequest, UGETW(ctrl.wValue),
           UGETW(ctrl.wIndex), UGETW(ctrl.wLength));
#endif

    switch (UT_GET_RECIPIENT(ctrl.bmRequestType)) {
    case UT_DEVICE:
        switch (UGETW(ctrl.wValue)) {
        case UF_DEVICE_REMOTE_WAKEUP:
            pcd->remote_wakeup_enable = 1;
            break;

//        case UF_TEST_MODE:
//            /* Setup the Test Mode tasklet to do the Test
//             * Packet generation after the SETUP Status
//             * phase has completed. */
//            pcd->test_mode = UGETW(ctrl.wIndex) >> 8;
//            dwc_usb3_task_schedule(&pcd->test_mode_tasklet);
//            break;
//          unsupported!

        case UF_DEVICE_B_HNP_ENABLE:
            USB3_DEBUG("SET_FEATURE: USB_DEVICE_B_HNP_ENABLE");
#ifdef CONFIG_USB3_OTG
            if (pcd->wants_host) {
                pcd->b_hnp_enable = 0;
                pcd->wants_host = 0;
                dwc_usb3_start_hnp(pcd);
            } else {
                pcd->b_hnp_enable = 1;
            }
#endif
            break;

        case UOTG_NTF_HOST_REL:
            USB3_DEBUG("SET_FEATURE: USB_NTF_HOST_REL");
#ifdef CONFIG_USB3_OTG
            dwc_usb3_host_release(pcd);
#endif
            break;

        case UOTG_B3_RSP_ENABLE:
            USB3_DEBUG("SET_FEATURE: USB_B3_RSP_ENABLE");
            break;

        case UF_DEVICE_A_HNP_SUPPORT:
            /* RH port supports HNP */
            USB3_DEBUG("SET_FEATURE: USB_DEVICE_A_HNP_SUPPORT");
            break;

        case UF_DEVICE_A_ALT_HNP_SUPPORT:
            /* other RH port does */
            USB3_DEBUG("SET_FEATURE: USB_DEVICE_A_ALT_HNP_SUPPORT");
            break;

        case UF_U1_ENABLE:
            USB3_PRINT("SET_FEATURE: UF_U1_ENABLE");
            if (pcd->speed != USB_SPEED_SUPER ||
                pcd->state != USB3_STATE_CONFIGURED) {
                USB3_ERROR("SET U1 ERROR! speed:0x%x, state0x%x",
                                    pcd->speed, pcd->state);
                ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
                return;
            }
            int pwr_ctl = (pcd->usb3_dev->core_params->pwrctl & 1);
            USB3_DEBUG("SET_U1_ENABLE? pwctl: 0x%x",pwr_ctl);
            if (pwr_ctl)
                dwc_usb3_enable_u1(pcd);
            break;

        case UF_U2_ENABLE:
            USB3_PRINT("SET_FEATURE: UF_U2_ENABLE");
            if (pcd->speed != USB_SPEED_SUPER ||
                pcd->state != USB3_STATE_CONFIGURED) {
                USB3_ERROR("SET U2 ERROR! speed:0x%x, state0x%x",
                    pcd->speed, pcd->state);
                ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
                return;
            }

            if (pcd->usb3_dev->core_params->pwrctl & 2)
                dwc_usb3_enable_u2(pcd);
            break;

        case UF_LTM_ENABLE:
            USB3_PRINT("SET_FEATURE: UF_LTM_ENABLE\n");
            if (pcd->speed != USB_SPEED_SUPER ||
                pcd->state != USB3_STATE_CONFIGURED ||
                UGETW(ctrl.wIndex) != 0) {
                ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
                return;
            }

            pcd->ltm_enable = 1;
            pcd->send_lpm = 1;
            break;

        default:
            ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
            return;
        }

        break;

    case UT_INTERFACE:
        /* if FUNCTION_SUSPEND ... */
        if (UGETW(ctrl.wValue) == 0) {
            /* if Function Remote Wake Enabled ... */
            if (UGETW(ctrl.wIndex) >> 8 & 2)
                pcd->remote_wakeup_enable = 1;
            else
                pcd->remote_wakeup_enable = 0;

            /* if Function Low Power Suspend ... */
            // TODO

            break;
        }

        ret = dwc_usb3_gadget_setup(pcd, &ctrl);
        if (ret < 0)
            ep0_do_stall(pcd, ret);
        return;

    case UT_ENDPOINT:
        ep = dwc_usb3_pcd_get_ep_by_addr(pcd, UGETW(ctrl.wIndex));
        if (UGETW(ctrl.wValue) != UF_ENDPOINT_HALT) {
            ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
            return;
        }

        ep->dwc_ep.stopped = 1;
        dwc_usb3_pcd_ep_set_stall(pcd, ep);
        break;
    }

    pcd->ep0->dwc_ep.is_in = 1;
    pcd->ep0state = EP0_IN_WAIT_NRDY;
}

/**
 * This routine processes the CLEAR_FEATURE Setup Commands.
 */
static void do_clear_feature(dwc_usb3_pcd_t *pcd)
{
    usb_device_request_t ctrl = pcd->ep0_setup_pkt->req;
    dwc_usb3_pcd_ep_t *ep;

    USB3_DEBUG("CLEAR_FEATURE %02x.%02x v%04x i%04x l%04x\n",
           ctrl.bmRequestType, ctrl.bRequest, UGETW(ctrl.wValue),
           UGETW(ctrl.wIndex), UGETW(ctrl.wLength));

    switch (UT_GET_RECIPIENT(ctrl.bmRequestType)) {
    case UT_DEVICE:
        switch (UGETW(ctrl.wValue)) {
        case UF_DEVICE_REMOTE_WAKEUP:
            pcd->remote_wakeup_enable = 0;
            break;

        case UF_TEST_MODE:
            /* @todo Add CLEAR_FEATURE for TEST modes. */
            break;

        case UF_U1_ENABLE:
            USB3_DEBUG("CLEAR_FEATURE: UF_U1_ENABLE\n");
            if (pcd->speed != USB_SPEED_SUPER ||
                pcd->state != USB3_STATE_CONFIGURED) {
                ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
                return;
            }

            dwc_usb3_disable_u1(pcd);
            break;

        case UF_U2_ENABLE:
            USB3_DEBUG("CLEAR_FEATURE: UF_U2_ENABLE\n");
            if (pcd->speed != USB_SPEED_SUPER ||
                pcd->state != USB3_STATE_CONFIGURED) {
                ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
                return;
            }

            dwc_usb3_disable_u2(pcd);
            break;

        case UF_LTM_ENABLE:
            USB3_DEBUG("CLEAR_FEATURE: UF_LTM_ENABLE\n");
            if (pcd->speed != USB_SPEED_SUPER ||
                pcd->state != USB3_STATE_CONFIGURED ||
                UGETW(ctrl.wIndex) != 0) {
                ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
                return;
            }

            pcd->ltm_enable = 0;
            pcd->send_lpm = 1;
            break;

        default:
            ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
            return;
        }

        break;

    case UT_INTERFACE:
        /* if FUNCTION_SUSPEND ... */
        if (UGETW(ctrl.wValue) == 0) {
            /* if Function Remote Wake Enabled ... */
            if (UGETW(ctrl.wIndex) >> 8 & 2) {
                pcd->remote_wakeup_enable = 0;
            }

            /* if Function Low Power Suspend ... */
            // TODO
            break;
        }

        ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
        return;

    case UT_ENDPOINT:
        ep = dwc_usb3_pcd_get_ep_by_addr(pcd, UGETW(ctrl.wIndex));
        if (UGETW(ctrl.wValue) != UF_ENDPOINT_HALT) {
            ep0_do_stall(pcd, -DWC_E_NOT_SUPPORTED);
            return;
        }

        do_clear_halt(pcd, ep);
        return;
    }

    pcd->ep0->dwc_ep.is_in = 1;
    pcd->ep0state = EP0_IN_WAIT_NRDY;
}

/**
 * This routine processes SETUP commands. The USB Command processing is
 * done in two places - the first being the PCD and the second being the
 * Gadget driver (for example, the File-Backed Storage Gadget driver).
 *
 * <table>
 * <tr><td> Command </td><td> Driver </td><td> Description </td></tr>
 *
 * <tr><td> GET_STATUS </td><td> PCD </td><td> Command is processed
 * as defined in chapter 9 of the USB 2.0 Specification. </td></tr>
 *
 * <tr><td> SET_FEATURE </td><td> PCD / Gadget driver </td><td> Device
 * and Endpoint requests are processed by the PCD. Interface requests
 * are passed to the Gadget driver. </td></tr>
 *
 * <tr><td> CLEAR_FEATURE </td><td> PCD </td><td> Device and Endpoint
 * requests are processed by the PCD. Interface requests are ignored.
 * The only Endpoint feature handled is ENDPOINT_HALT. </td></tr>
 *
 * <tr><td> SET_ADDRESS </td><td> PCD </td><td> Program the DCFG register
 * with device address received. </td></tr>
 *
 * <tr><td> GET_DESCRIPTOR </td><td> Gadget driver </td><td> Return the
 * requested descriptor. </td></tr>
 *
 * <tr><td> SET_DESCRIPTOR </td><td> Gadget driver </td><td> Optional -
 * not implemented by any of the existing Gadget drivers. </td></tr>
 *
 * <tr><td> GET_CONFIGURATION </td><td> Gadget driver </td><td> Return
 * the current configuration. </td></tr>
 *
 * <tr><td> SET_CONFIGURATION </td><td> Gadget driver </td><td> Disable
 * all EPs and enable EPs for new configuration. </td></tr>
 *
 * <tr><td> GET_INTERFACE </td><td> Gadget driver </td><td> Return the
 * current interface. </td></tr>
 *
 * <tr><td> SET_INTERFACE </td><td> Gadget driver </td><td> Disable all
 * EPs and enable EPs for new interface. </td></tr>
 * </table>
 *
 * When the SETUP Phase Done interrupt occurs, the generic SETUP commands
 * are processed by this routine. Calling the Gadget driver's
 * dwc_usb3_gadget_setup() routine from here processes the gadget-specific
 * SETUP commands.
 */
void dwc_usb3_pcd_do_setup(dwc_usb3_pcd_t *pcd)
{
    usb_device_request_t ctrl = pcd->ep0_setup_pkt->req;
    dwc_usb3_pcd_ep_t *ep0 = pcd->ep0;
    uint16_t wvalue, wlength;
    int ret;

    //USB3_DEBUG("%s(%lx)\n", __func__, (unsigned long)pcd);
    wvalue = UGETW(ctrl.wValue);
    wlength = UGETW(ctrl.wLength);

#ifdef DEBUG_EP0
    USB3_INFO("setup_pkt[0]=0x%08x\n",pcd->ep0_setup_pkt->d32[0]);
    USB3_INFO("setup_pkt[1]=0x%08x\n",pcd->ep0_setup_pkt->d32[1]);
    USB3_INFO("SETUP RequestType:%02x, Request:%02x, v%04x i%04x l%04x\n",
           ctrl.bmRequestType, ctrl.bRequest, wvalue,UGETW(ctrl.wIndex), wlength);
#endif

    /* Clean up the request queue */
    dwc_usb3_gadget_request_nuke(pcd, ep0);
    ep0->dwc_ep.stopped = 0;
    ep0->dwc_ep.three_stage = 1;

    if (ctrl.bmRequestType & UE_DIR_IN) {
        ep0->dwc_ep.is_in = 1;
        pcd->ep0state = EP0_IN_DATA_PHASE;
    } else {
        ep0->dwc_ep.is_in = 0;
        pcd->ep0state = EP0_OUT_DATA_PHASE;
    }

    if (wlength == 0) {
        ep0->dwc_ep.is_in = 1;
        pcd->ep0state = EP0_IN_WAIT_GADGET;
        ep0->dwc_ep.three_stage = 0;
    }

    if ((UT_GET_TYPE(ctrl.bmRequestType)) != UT_STANDARD) {
        /* handle non-standard (class/vendor) requests
         * in the gadget driver
         */
        ret = dwc_usb3_gadget_setup(pcd, &ctrl);
        if (ret < 0)
            ep0_do_stall(pcd, ret);
        return;
    }

    /* @todo NGS: Handle bad setup packet? */

//// --- Standard Request handling --- ////

    switch (ctrl.bRequest) {
    case UR_GET_STATUS:
        do_get_status(pcd);
        break;

    case UR_CLEAR_FEATURE:
        USB3_DEBUG("USB_CLEAR_FEATURE");
        do_clear_feature(pcd);
        break;

    case UR_SET_FEATURE:
        do_set_feature(pcd);
        break;

    case UR_SET_ADDRESS:
        do_set_address(pcd);
        break;

    case UR_SET_INTERFACE:
        USB3_DEBUG("USB_REQ_SET_INTERFACE");
        dwc_usb3_clr_eps_enabled(pcd);

#ifdef DWC3_STAR_9000463548_WORKAROUND
        pcd->configuring = 1;
#endif
        ret = dwc_usb3_gadget_setup(pcd, &ctrl);
        if (ret < 0) {
#ifdef DWC3_STAR_9000463548_WORKAROUND
            pcd->configuring = 0;
#endif
            ep0_do_stall(pcd, ret);
            return;
        }

        break;

    case UR_SET_CONFIG:
        USB3_DEBUG("SET_CONFIGURATION");
        dwc_usb3_clr_eps_enabled(pcd);

#ifdef DWC3_STAR_9000463548_WORKAROUND
        pcd->configuring = 1;
#endif
        if (pcd->ltm_enable)
            pcd->send_lpm = 1;

        ret = dwc_usb3_gadget_setup(pcd, &ctrl);
        if (ret >= 0) {
            if (wvalue != 0)
                pcd->state = USB3_STATE_CONFIGURED;
            else
                pcd->state = USB3_STATE_ADDRESSED;
        } else {
            USB3_ERROR("usb_set_config failed!");
            ep0_do_stall(pcd, ret);
#ifdef DWC3_STAR_9000463548_WORKAROUND
            pcd->configuring = 0;
#endif
            return;
        }

        /* Must wait until SetConfig before accepting U1/U2 link
         * control, otherwise we have problems with VIA hubs
         */
        USB3_DEBUG("usb_set_config success!");
        usb3_udelay(10000);
        if (pcd->usb3_dev->core_params->pwrctl & 1)
            dwc_usb3_accept_u1(pcd);
        if (pcd->usb3_dev->core_params->pwrctl & 2)
            dwc_usb3_accept_u2(pcd);

        pcd->ltm_enable = 0;
        break;

    case UR_GET_DESCRIPTOR:
        do_get_descriptor(pcd);
        break;

    case UR_SET_SEL:
        USB3_DEBUG("USB_REQ_SET_SEL");

        /* For now this is a no-op */
        dwc_usb3_pcd_ep0_data_stage(pcd, DWC_STATUS_BUF_SIZE < wlength ?
                        DWC_STATUS_BUF_SIZE : wlength);
        break;

    case UR_SET_ISOC_DELAY:
        USB3_DEBUG("USB_REQ_SET_ISOC_DELAY");

        /* For now this is a no-op */
        pcd->ep0->dwc_ep.is_in = 1;
        pcd->ep0state = EP0_IN_WAIT_NRDY;
        break;

    default:
        /* Call the Gadget driver's setup routine */
        ret = dwc_usb3_gadget_setup(pcd, &ctrl);
        if (ret < 0)
            ep0_do_stall(pcd, ret);
        break;
    }
}

/**
 * This routine starts the Zero-Length Packet for the IN status phase of a
 * control write transfer.
 */
static void setup_in_status_phase(dwc_usb3_pcd_t *pcd, void *buf,
                  dwc_dma_t dma)
{
    dwc_usb3_pcd_ep_t *ep0 = pcd->ep0;

//    USB3_DEBUG("%s()", __func__);

    if (pcd->ep0state == EP0_STALL) {
        //USB3_DEBUG("EP0 STALLED\n");
        return;
    }

    ep0->dwc_ep.is_in = 1;
    pcd->ep0state = EP0_IN_STATUS_PHASE;

    //USB3_DEBUG("EP0 IN ZLP\n");

    pcd->ep0_req->dwc_req.buf[0] = buf;
    pcd->ep0_req->dwc_req.bufdma[0] = dma;
    pcd->ep0_req->dwc_req.length = 0;
    pcd->ep0_req->dwc_req.actual = 0;
    dwc_usb3_pcd_ep0_start_transfer(pcd, pcd->ep0_req);
}

/**
 * This routine starts the Zero-Length Packet for the OUT status phase of a
 * control read transfer.
 */
static void setup_out_status_phase(dwc_usb3_pcd_t *pcd, void *buf,
                   dwc_dma_t dma)
{
    dwc_usb3_pcd_ep_t *ep0 = pcd->ep0;

//    USB3_DEBUG("%s()\n", __func__);

    if (pcd->ep0state == EP0_STALL) {
        USB3_DEBUG("EP0 STALLED\n");
        return;
    }

    ep0->dwc_ep.is_in = 0;
    pcd->ep0state = EP0_OUT_STATUS_PHASE;

    //USB3_DEBUG("EP0 OUT ZLP\n");

    pcd->ep0_req->dwc_req.buf[0] = buf;
    pcd->ep0_req->dwc_req.bufdma[0] = dma;
    pcd->ep0_req->dwc_req.length = 0;
    pcd->ep0_req->dwc_req.actual = 0;
    dwc_usb3_pcd_ep0_start_transfer(pcd, pcd->ep0_req);
}

#ifdef DEBUG_EP0
/**
 * This routine prints the ep0 state for debug purposes.
 */
void dwc_usb3_print_ep0_state(dwc_usb3_pcd_t *pcd)
{
#ifdef DEBUG
    char *str;

    switch (pcd->ep0state) {
    case EP0_IDLE:
        str = "EP0_IDLE";
        break;
    case EP0_IN_DATA_PHASE:
        str = "EP0_IN_DATA_PHASE";
        break;
    case EP0_OUT_DATA_PHASE:
        str = "EP0_OUT_DATA_PHASE";
        break;
    case EP0_IN_WAIT_GADGET:
        str = "EP0_IN_WAIT_GADGET";
        break;
    case EP0_OUT_WAIT_GADGET:
        str = "EP0_OUT_WAIT_GADGET";
        break;
    case EP0_IN_WAIT_NRDY:
        str = "EP0_IN_WAIT_NRDY";
        break;
    case EP0_OUT_WAIT_NRDY:
        str = "EP0_OUT_WAIT_NRDY";
        break;
    case EP0_IN_STATUS_PHASE:
        str = "EP0_IN_STATUS_PHASE";
        break;
    case EP0_OUT_STATUS_PHASE:
        str = "EP0_OUT_STATUS_PHASE";
        break;
    case EP0_STALL:
        str = "EP0_STALL";
        break;
    default:
        str = "EP0_INVALID";
    }

    USB3_DEBUG("%s(%d)\n", str, pcd->ep0state);
#endif
}
#endif

/**
 * This routine completes the ep0 control transfer.
 */
static int ep0_complete_request(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_req_t *req,
                dwc_usb3_dma_desc_t *desc, int status)
{
    dwc_usb3_pcd_ep_t *ep = pcd->ep0;
    int is_last = 0;

//    USB3_DEBUG("%s(%lx,%lx,%d)\n", __func__,
//           (unsigned long)req, (unsigned long)desc, status);

    if (pcd->ep0_status_pending && !req) {
        if (ep->dwc_ep.is_in) {
#ifdef DEBUG_EP0
            USB3_DEBUG("Do setup OUT status phase\n");
#endif
            pcd->ep0->dwc_ep.is_in = 0;
            pcd->ep0state = EP0_OUT_WAIT_NRDY;
        } else {
#ifdef DEBUG_EP0
            USB3_DEBUG("Do setup IN status phase\n");
#endif
            pcd->ep0->dwc_ep.is_in = 1;
            pcd->ep0state = EP0_IN_WAIT_NRDY;
        }

        pcd->ep0_status_pending = 0;
        return 1;
    }

    if (!req)
        return 0;

//    USB3_DEBUG("ep0state=%u\n", pcd->ep0state);

    if (pcd->ep0state == EP0_OUT_STATUS_PHASE ||
        pcd->ep0state == EP0_IN_STATUS_PHASE) {
        is_last = 1;

    } else if (ep->dwc_ep.is_in) {//EP0_IN_DATA_PHASE
#ifdef DEBUG_EP0
        USB3_DEBUG(
               "IN len=%d actual=%d xfrcnt=%d trbrsp=0x%02x\n",
               req->dwc_req.length, req->dwc_req.actual,
               dwc_usb3_get_xfercnt(desc),
               dwc_usb3_get_xfersts(desc));
#endif
        if (dwc_usb3_get_xfercnt(desc) == 0) {
            /* Is a Zero Len Packet needed? */
            if (req->dwc_req.flags & DWC_PCD_REQ_ZERO) {
#ifdef DEBUG_EP0
                USB3_DEBUG("Setup Rx ZLP\n");
#endif
                req->dwc_req.flags &= ~DWC_PCD_REQ_ZERO;
            }

            pcd->ep0->dwc_ep.is_in = 0;
            pcd->ep0state = EP0_OUT_WAIT_NRDY;
        }
    } else {//EP0_OUT_DATA_PHASE
    //out transfer, ep0 recv data callback
#ifdef DEBUG_EP0
        USB3_DEBUG(
               "OUT len=%d actual=%d xfrcnt=%d trbrsp=0x%02x\n",
               req->dwc_req.length, req->dwc_req.actual,
               dwc_usb3_get_xfercnt(desc),
               dwc_usb3_get_xfersts(desc));
#endif
        /* Is a Zero Len Packet needed? */
        if (req->dwc_req.flags & DWC_PCD_REQ_ZERO) {
#ifdef DEBUG_EP0
            USB3_DEBUG("Setup Tx ZLP\n");
#endif
            req->dwc_req.flags &= ~DWC_PCD_REQ_ZERO;
        }
        dwc_usb3_gadget_ep0_complete(pcd, ep, req);
        pcd->ep0->dwc_ep.is_in = 1;
        pcd->ep0state = EP0_IN_WAIT_NRDY;

    }

    /* Complete the ep0 request, complete the status transcation*/
    if (is_last) {
//        USB3_DEBUG("ep 0 is_last len=%d actual=%d\n",
//               req->dwc_req.length, req->dwc_req.actual);
        dwc_usb3_pcd_request_done(pcd, ep, req, status);
        return 1;
    }

    return 0;
}

/**
 * This routine handles EP0 Control transfers.
 *
 * The state of the control tranfers are tracked in <code>ep0state</code>.
 */
static void dwc_usb3_handle_ep0(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_req_t *req,
                uint32_t event)
{
    dwc_usb3_pcd_ep_t *ep0 = pcd->ep0;
    dwc_usb3_dma_desc_t *desc;
    uint32_t byte_count, len;
    int status;

#ifdef DEBUG_EP0
   // USB3_DEBUG("%s()\n", __func__);
    //dwc_usb3_print_(pcd);
#endif
    //USB3_DEBUG("HANDLE EP0\n");

    switch (pcd->ep0state) {
    case EP0_IN_DATA_PHASE:
        if (!req)
            req = pcd->ep0_req;
        desc = dwc_usb3_ep0_in_desc(pcd);
//        USB3_DEBUG("DATA_IN req=%lx", (unsigned long)req);
#ifdef DEBUG_EP0
        USB3_DEBUG("DATA_IN EP%d-%s: type=%d mps=%d trb.status=0x%08x\n",
            ep0->dwc_ep.num, (ep0->dwc_ep.is_in ? "IN" : "OUT"),
            ep0->dwc_ep.type, ep0->dwc_ep.maxpacket, desc->status);
#endif
        if (dwc_usb3_is_hwo(desc)) {
            USB3_INFO("### %s, EP%d-%s HWO bit set 1! ###\n",
                __func__, ep0->dwc_ep.num, ep0->dwc_ep.is_in ?"IN" : "OUT");
            goto out;
        }

        status = dwc_usb3_get_xfersts(desc);
        if (status & DWC_TRBRSP_SETUP_PEND) {
            /* Start of a new Control transfer */
//            USB3_DEBUG("IN SETUP PENDING\n");
            desc->status = 0;
        }

        byte_count = req->dwc_req.length - dwc_usb3_get_xfercnt(desc);
        req->dwc_req.actual += byte_count;
        req->dwc_req.buf[0] += byte_count;
        req->dwc_req.bufdma[0] += byte_count;
//        USB3_DEBUG("length=%d byte_count=%d actual=%d\n",
//            req->dwc_req.length, byte_count, req->dwc_req.actual);

        if (req->dwc_req.actual < req->dwc_req.length) {
#ifdef DEBUG_EP0
            dwc_usb3_dump_dbgregs(pcd->usb3_dev);
#endif
            //USB3_DEBUG("IN CONTINUE\n");
            //dwc_usb3_pcd_ep0_continue_transfer(pcd, req);
            //USB3_DEBUG("CONTINUE TRANSFER\n");
            //USB3_DEBUG("Stall EP0\n");
            ep0->dwc_ep.is_in = 0;
            dwc_usb3_pcd_ep_set_stall(pcd, ep0);
            ep0->dwc_ep.stopped = 1;
            pcd->ep0state = EP0_IDLE;
            dwc_usb3_pcd_ep0_out_start(pcd);

        } else if (ep0->dwc_ep.send_zlp) {
            //USB3_DEBUG("IN ZLP\n");
            dwc_usb3_pcd_ep0_continue_transfer(pcd, req);
            ep0->dwc_ep.send_zlp = 0;
//            USB3_DEBUG("EP0 IN CONTINUE TRANSFER\n");

        } else {
//            USB3_DEBUG("EP0 IN COMPLETE\n");
            /* This sets ep0state = EP0_IN/OUT_WAIT_NRDY */
            ep0_complete_request(pcd, req, desc, 0);
            //USB3_DEBUG("COMPLETE TRANSFER\n");
        }

        break;

    case EP0_OUT_DATA_PHASE:
        //USB3_DEBUG("EP0_OUT_DATA_PHASE");
        if (!req)
            req = pcd->ep0_req;
        desc = dwc_usb3_ep0_out_desc(pcd);
//        USB3_DEBUG("DATA_OUTreq=%lx", (unsigned long)req);
#ifdef DEBUG_EP0
        USB3_DEBUG("DATA_OUT EP%d-%s: type=%d mps=%d trb.status=0x%08x\n",
            ep0->dwc_ep.num, (ep0->dwc_ep.is_in ? "IN" : "OUT"),
            ep0->dwc_ep.type, ep0->dwc_ep.maxpacket, desc->status);
#endif
        if (dwc_usb3_is_hwo(desc)) {
            USB3_INFO("### %s, EP%d-%s HWO bit set 2! ###\n",
                __func__, ep0->dwc_ep.num, ep0->dwc_ep.is_in ?"IN" : "OUT");
            goto out;
        }

        status = dwc_usb3_get_xfersts(desc);
        if (status & DWC_TRBRSP_SETUP_PEND) {
            /* Start of a new Control transfer */
//            USB3_DEBUG("OUT SETUP PENDING");
        }

        len = (req->dwc_req.length + ep0->dwc_ep.maxpacket - 1) &
            ~(ep0->dwc_ep.maxpacket - 1);
        byte_count = len - dwc_usb3_get_xfercnt(desc);
        req->dwc_req.actual += byte_count;
        req->dwc_req.buf[0] += byte_count;
        req->dwc_req.bufdma[0] += byte_count;
//        USB3_DEBUG("length=%d byte_count=%d actual=%d, buf0:0x%x",
//            req->dwc_req.length, byte_count, req->dwc_req.actual, *req->dwc_req.buf[0]);

        /*if (req->dwc_req.actual < req->dwc_req.length) {
            USB3_DEBUG("OUT CONTINUE\n");
            dwc_usb3_pcd_ep0_continue_transfer(pcd, req);
            USB3_DEBUG("CONTINUE TRANSFER\n");

        } else*/ if (ep0->dwc_ep.send_zlp) {
            //USB3_DEBUG("OUT ZLP\n");
            dwc_usb3_pcd_ep0_continue_transfer(pcd, req);
            ep0->dwc_ep.send_zlp = 0;
//            USB3_DEBUG("EP0 CONTINUE TRANSFER");

        } else {
//            USB3_DEBUG("EP0 OUT COMPLETE\n");
            /* This sets ep0state = EP0_IN/OUT_WAIT_NRDY */
            ep0_complete_request(pcd, req, desc, 0);
//            USB3_DEBUG("EP0 COMPLETE TRANSFER");
        }

        break;

    case EP0_IN_WAIT_GADGET:
        pcd->ep0state = EP0_IN_WAIT_NRDY;
        break;

    case EP0_OUT_WAIT_GADGET:
        pcd->ep0state = EP0_OUT_WAIT_NRDY;
        break;

    case EP0_IN_WAIT_NRDY:
    case EP0_OUT_WAIT_NRDY:
        if (ep0->dwc_ep.is_in)
            setup_in_status_phase(pcd, dwc_usb3_ep0_setup_pkt(pcd),
                          dwc_usb3_ep0_setup_pkt_dma(pcd));
        else
            setup_out_status_phase(pcd, dwc_usb3_ep0_setup_pkt(pcd),
                           dwc_usb3_ep0_setup_pkt_dma(pcd));
        break;

    case EP0_IN_STATUS_PHASE:
    case EP0_OUT_STATUS_PHASE:
//        USB3_DEBUG("EP0_IN/OUT_STATUS_PHASE");
        if (ep0->dwc_ep.is_in)
            desc = dwc_usb3_ep0_in_desc(pcd);
        else
            desc = dwc_usb3_ep0_out_desc(pcd);
#ifdef DEBUG_EP0
//        USB3_DEBUG("STATUS EP%d-%s\n", ep0->dwc_ep.num,
//               (ep0->dwc_ep.is_in ? "IN" : "OUT"));
#endif
        ep0_complete_request(pcd, req, desc, 0);
        pcd->ep0state = EP0_IDLE;
        ep0->dwc_ep.stopped = 1;
        ep0->dwc_ep.is_in = 0;    /* OUT for next SETUP */

        if (pcd->send_lpm) {
            pcd->send_lpm = 0;

#if 0    // This is only for testing
            dwc_usb3_xmit_ltm(pcd,
                    32 << DWC_DGCMDPAR_BELT_VALUE_SHIFT |
                    DWC_LATENCY_VALUE_MULT_32768 <<
                    DWC_DGCMDPAR_BELT_SCALE_SHIFT);
#endif
        }

        /* Prepare for more SETUP Packets */
        dwc_usb3_pcd_ep0_out_start(pcd);
        break;

    case EP0_STALL:
        USB3_ERROR("EP0 STALLed, should not get here\n");
        break;

    case EP0_IDLE:
        USB3_ERROR("EP0 IDLE, should not get here\n");
        break;
    }
out:
#ifdef DEBUG_EP0
    dwc_usb3_print_ep0_state(pcd);
#endif
    return;
}

/**
 * This routine handles EP0 transfers.
 *
 * This routine gets the request corresponding to the current EP0 transfer. If
 * EP0 is in IDLE state, it calls dwc_usb3_do_setup() to begin processing
 * the next Setup request, otherwise it calls dwc_usb3_handle_ep0() to handle
 * the next stage of the current transfer.
 */
void dwc_usb3_handle_ep0_xfer(dwc_usb3_pcd_t *pcd, uint32_t event)
{
    dwc_usb3_pcd_ep_t *ep0 = pcd->ep0;
    dwc_usb3_pcd_req_t *req = NULL;

#ifdef DEBUG_EP0
    USB3_DEBUG("%s()\n", __func__);
#endif
    req = dwc_usb3_gadget_get_request(pcd, ep0);

    if (pcd->ep0state == EP0_IDLE) {
#ifdef DEBUG_EP0
        dwc_usb3_print_ep0_state(pcd);
        USB3_DEBUG("IDLE EP%d-%s\n", ep0->dwc_ep.num,
               (ep0->dwc_ep.is_in ? "IN" : "OUT"));
#endif
        pcd->request_config = 0;
        dwc_usb3_pcd_do_setup(pcd);
    } else {
        dwc_usb3_handle_ep0(pcd, req, event);
    }
}

