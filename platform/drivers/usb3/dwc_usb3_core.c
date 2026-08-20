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

/** @file
 *
 * The Core Interface Layer provides basic services for accessing and
 * managing the dwc_usb3 hardware. These services are used by both the
 * Peripheral Controller Driver and the On The Go Driver.
 *
 * The CIL manages the memory map for the core so that the PCD and OTG drivers
 * don't have to do this separately. The CIL also performs basic services
 * that are not specific to either the Device or OTG modes of operation.
 * These services include all functionality that requires specific
 * knowledge of the CSR layout or the DMA descriptor (TRB) layout. Also
 * included are services for invoking each of the commands provided by
 * the DGCMD and DEPCMD registers (see the "Control and Status Registers"
 * chapter of the USB3 controller databook for details).
 *
 * The Core Interface Layer has the following requirements:
 * - Provides basic controller operations.
 * - Minimal use of OS services.
 * - The OS services used will be abstracted by using inline functions
 *   or macros.
 *
 */
#include "cmsis_nvic.h"
#include "dwc_usb3_pcd.h"
#include "dwc_usb3_core.h"

/**
 * Fill in the four dwords of a DMA descriptor (aka a TRB).
 */
void dwc_usb3_fill_desc(dwc_usb3_dma_desc_t *desc, dwc_dma_t dma_addr,
            uint32_t dma_len, uint32_t stream, uint32_t type,
            uint32_t ctrlbits, int own)
{
    desc->bptl = (uint32_t)(dma_addr & 0xffffffffU);
#ifdef DWC_64_BIT_ARCH
    desc->bpth = (uint32_t)(dma_addr >> 32U & 0xffffffffU);
#else
    desc->bpth = 0;
#endif
    desc->status = dma_len << DWC_DSCSTS_XFRCNT_SHIFT;

    /* Note: If type is 0, leave original control bits intact (for isoc) */
    if (type)
        desc->control = type << DWC_DSCCTL_TRBCTL_SHIFT;

    desc->control |= stream << DWC_DSCCTL_STRMID_SOFN_SHIFT | ctrlbits;

    /* Must do this last! */
    if (own) {
        wmb();
        desc->control |= DWC_DSCCTL_HWO_BIT;
    }
}

/**
 * Make a DMA descriptor the start of a chain by setting its CHN bit and
 * clearing its IOC bit.
 *
 * @param desc  The DMA descriptor (TRB) to operate on.
 */
void dwc_usb3_start_desc_chain(dwc_usb3_dma_desc_t *desc)
{
    desc->control |= DWC_DSCCTL_CHN_BIT;
    desc->control &= ~DWC_DSCCTL_IOC_BIT;
}

/**
 * Make a DMA descriptor the end of a chain by clearing its CHN bit and
 * setting its IOC bit.
 *
 * @param desc  The DMA descriptor (TRB) to operate on.
 */
void dwc_usb3_end_desc_chain(dwc_usb3_dma_desc_t *desc)
{
    desc->control &= ~DWC_DSCCTL_CHN_BIT;
    desc->control |= DWC_DSCCTL_IOC_BIT;
}

/**
 * Enable a DMA descriptor by setting its HWO bit.
 *
 * @param desc  The DMA descriptor (TRB) to operate on.
 */
void dwc_usb3_enable_desc(dwc_usb3_dma_desc_t *desc)
{
    wmb();
    desc->control |= DWC_DSCCTL_HWO_BIT;
}

/**
 * Disable a DMA descriptor by clearing its HWO bit.
 *
 * NOTE: This must only be called if it is known that the hardware has finished
 * with the DMA descriptor, but for some reason the hardware has not cleared
 * the HWO bit.
 *
 * @param desc  The DMA descriptor (TRB) to operate on.
 */
void dwc_usb3_disable_desc(dwc_usb3_dma_desc_t *desc)
{
    desc->control &= ~DWC_DSCCTL_HWO_BIT;
    wmb();
}

/**
 * Spin on register bit until handshake completes or times out.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 * @param ptr   Address of register to read.
 * @param mask  Bit to look at in result of read.
 * @param done  Value of the bit when handshake succeeds.
 * @return      1 when the mask bit has the specified value (handshake done),
 *              0 when timeout has passed (handshake failed).
 */
static int _handshake(dwc_usb3_device_t *dev, volatile uint32_t __iomem *ptr,
              uint32_t mask, uint32_t done)
{
    uint32_t usec = 100000;
    uint32_t result;

    //USB3_DEBUG("%s()\n", __func__);

    do {
        result = usb3_rd32(ptr);
        if ((result & mask) == done) {
            //USB3_DEBUG("after DEPCMD=%08x\n", result);
            return 1;
        }

        usb3_udelay(1);
        usec -= 1;
    } while (usec > 0);

    return 0;
}

/*
 * Routines for sending the various Device commands to the hardware.
 * See description of DGCMD register in "Control and Status Registers"
 * section of the USB3 controller databook.
 */

/**
 * Send TRANSMIT FUNCTION WAKE DEVICE NOTIFICATION command to Device
 */
int dwc_usb3_xmit_fn_remote_wake(dwc_usb3_pcd_t *pcd, uint32_t intf)
{
    USB3_DEBUG("%s()\n", __func__);

    /* Use the generic Transmit Device Notification command if the core
     * supports it
     */
    if (pcd->usb3_dev->snpsid >= 0x5533210a) {
        /* Set param */
        usb3_wr32(&pcd->dev_global_regs->dgcmdpar,
             intf << DWC_DGCMDPAR_DEV_NOTIF_PARAM_SHIFT |
             DWC_DGCMD_FUNCTION_WAKE_DEV_NOTIF);
        USB3_DEBUG("DGCMDPAR=%08x\n",
               intf << DWC_DGCMDPAR_DEV_NOTIF_PARAM_SHIFT |
               DWC_DGCMD_FUNCTION_WAKE_DEV_NOTIF);

        /* Start the command */
        usb3_wr32(&pcd->dev_global_regs->dgcmd,
             DWC_DGCMD_XMIT_DEV_NOTIF | DWC_DGCMD_ACT_BIT);
        USB3_DEBUG("DGCMD=%08x\n",
               DWC_DGCMD_XMIT_DEV_NOTIF | DWC_DGCMD_ACT_BIT);
    } else {
        /* Set param */
        usb3_wr32(&pcd->dev_global_regs->dgcmdpar, intf);
        USB3_DEBUG("DGCMDPAR=%08x\n", intf);

        /* Start the command */
        usb3_wr32(&pcd->dev_global_regs->dgcmd,
             DWC_DGCMD_XMIT_FUNC_WAKE_DEV_NOTIF | DWC_DGCMD_ACT_BIT);
        USB3_DEBUG("DGCMD=%08x\n",
               DWC_DGCMD_XMIT_FUNC_WAKE_DEV_NOTIF | DWC_DGCMD_ACT_BIT);
    }

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &pcd->dev_global_regs->dgcmd,
          DWC_DGCMD_ACT_BIT, 0);

    return 0;
}

/**
 * Send LATENCY TOLERANCE MESSAGE DEVICE NOTIFICATION command to Device
 */
int dwc_usb3_xmit_ltm(dwc_usb3_pcd_t *pcd, uint32_t value)
{
    USB3_DEBUG("%s()\n", __func__);

    /* Use the generic Transmit Device Notification command if the core
     * supports it. Otherwise this function is a no-op.
     */
    if (pcd->usb3_dev->snpsid >= 0x5533210a) {
        /* Set param */
        usb3_wr32(&pcd->dev_global_regs->dgcmdpar,
             value << DWC_DGCMDPAR_DEV_NOTIF_PARAM_SHIFT |
             DWC_DGCMD_LATENCY_TOL_DEV_NOTIF);
        USB3_DEBUG("DGCMDPAR=%08x\n",
               value << DWC_DGCMDPAR_DEV_NOTIF_PARAM_SHIFT |
               DWC_DGCMD_LATENCY_TOL_DEV_NOTIF);

        /* Start the command */
        usb3_wr32(&pcd->dev_global_regs->dgcmd,
             DWC_DGCMD_XMIT_DEV_NOTIF | DWC_DGCMD_ACT_BIT);
        USB3_DEBUG("DGCMD=%08x\n",
               DWC_DGCMD_XMIT_DEV_NOTIF | DWC_DGCMD_ACT_BIT);

        /* Wait for command completion */
        handshake(pcd->usb3_dev, &pcd->dev_global_regs->dgcmd,
              DWC_DGCMD_ACT_BIT, 0);
    }

    return 0;
}

#ifdef CONFIG_USB3_OTG
/**
 * Send ROLE REQUEST DEVICE NOTIFICATION command to Device
 */
int dwc_usb3_xmit_host_role_request(dwc_usb3_pcd_t *pcd, uint32_t param)
{
#ifdef DEBUG
    char *type = "UNKNOWN";

    if (param == DWC_DGCMDPAR_HOST_ROLE_REQ_INITIATE)
        type = "INITIATE";
    else if (param == DWC_DGCMDPAR_HOST_ROLE_REQ_CONFIRM)
        type = "CONFIRM";

    USB3_DEBUG("%s() - %s\n", __func__, type);
#endif

    /* Use the generic Transmit Device Notification command if the core
     * supports it
     */
    if (pcd->usb3_dev->snpsid >= 0x5533210a) {
        /* Set param */
        usb3_wr32(&pcd->dev_global_regs->dgcmdpar,
             param << DWC_DGCMDPAR_DEV_NOTIF_PARAM_SHIFT |
             DWC_DGCMD_HOST_ROLE_REQ_DEV_NOTIF);
        USB3_DEBUG("DGCMDPAR=%08x\n",
               param << DWC_DGCMDPAR_DEV_NOTIF_PARAM_SHIFT |
               DWC_DGCMD_HOST_ROLE_REQ_DEV_NOTIF);

        /* Start the command */
        usb3_wr32(&pcd->dev_global_regs->dgcmd,
             DWC_DGCMD_XMIT_DEV_NOTIF | DWC_DGCMD_ACT_BIT);
        USB3_DEBUG("DGCMD=%08x\n",
               DWC_DGCMD_XMIT_DEV_NOTIF | DWC_DGCMD_ACT_BIT);
    } else {
        /* Set param */
        usb3_wr32(&pcd->dev_global_regs->dgcmdpar, param);
        USB3_DEBUG("DGCMDPAR=%08x\n", param);

        /* Start the command */
        usb3_wr32(&pcd->dev_global_regs->dgcmd,
             DWC_DGCMD_XMIT_HOST_ROLE_REQUEST | DWC_DGCMD_ACT_BIT);

        USB3_DEBUG("DGCMD=%08x\n",
               DWC_DGCMD_XMIT_HOST_ROLE_REQUEST | DWC_DGCMD_ACT_BIT);
    }

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &pcd->dev_global_regs->dgcmd,
          DWC_DGCMD_ACT_BIT, 0);

    return 0;
}
#endif

/**
 * Send SET SCRATCHPAD BUFFER ARRAY command to Device
 */
int dwc_usb3_set_scratchpad_buf_array(dwc_usb3_pcd_t *pcd, dwc_dma_t dma_addr)
{
    USB3_DEBUG("%s(%lx)\n", __func__, (unsigned long)dma_addr);

    /* Set param */
    usb3_wr32(&pcd->dev_global_regs->dgcmdpar,
         dma_addr & 0xffffffffU);
    USB3_DEBUG("DGCMDPAR=%08lx\n", (unsigned long)(dma_addr & 0xffffffffU));

    /* Start the command */
    usb3_wr32(&pcd->dev_global_regs->dgcmd,
         DWC_DGCMD_SET_SCRATCHPAD_ARRAY_ADR_LO | DWC_DGCMD_ACT_BIT);
    USB3_DEBUG("DGCMD=%08x\n",
           DWC_DGCMD_SET_SCRATCHPAD_ARRAY_ADR_LO | DWC_DGCMD_ACT_BIT);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &pcd->dev_global_regs->dgcmd,
          DWC_DGCMD_ACT_BIT, 0);

    return 0;
}

/**
 * Send SELECTED FIFO FLUSH command to Device
 */
int dwc_usb3_flush_fifo(dwc_usb3_pcd_t *pcd, uint32_t fifo_sel)
{
    USB3_DEBUG("%s()\n", __func__);

    /* Set param */
    usb3_wr32(&pcd->dev_global_regs->dgcmdpar, fifo_sel);
    USB3_DEBUG("DGCMDPAR=%08x\n", fifo_sel);

    /* Start the command */
    usb3_wr32(&pcd->dev_global_regs->dgcmd,
         DWC_DGCMD_SELECTED_FIFO_FLUSH | DWC_DGCMD_ACT_BIT);
    USB3_DEBUG("DGCMD=%08x\n",
           DWC_DGCMD_SELECTED_FIFO_FLUSH | DWC_DGCMD_ACT_BIT);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &pcd->dev_global_regs->dgcmd,
          DWC_DGCMD_ACT_BIT, 0);

    return 0;
}

/*
 * Routines for sending the various Endpoint commands to the hardware.
 * See description of DEPCMDn register in "Control and Status Registers"
 * section of the USB3 controller databook.
 */

/**
 * Send DEPCFG command to EP
 */
int dwc_usb3_dep_cfg(dwc_usb3_pcd_t *pcd,
             dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
             uint32_t depcfg0, uint32_t depcfg1, uint32_t depcfg2)
{
    //USB3_DEBUG("dep_cfg, ep_reg=%lx\n",(unsigned long)ep_reg);

    /* Set param 2 */
    usb3_wr32(&ep_reg->depcmdpar2, depcfg2);
    //USB3_DEBUG("DEPCFG2=%08x\n", depcfg2);

    /* Set param 1 */
    usb3_wr32(&ep_reg->depcmdpar1, depcfg1);
    //USB3_DEBUG("DEPCFG1=%08x\n", depcfg1);

    /* Set param 0 */
    usb3_wr32(&ep_reg->depcmdpar0, depcfg0);
    //USB3_DEBUG("DEPCFG0=%08x\n", depcfg0);

    /* Start the command */
    usb3_wr32(&ep_reg->depcmd,
         DWC_EPCMD_SET_EP_CFG | DWC_EPCMD_ACT_BIT);
    //USB3_DEBUG("DEPCMD=%08x\n",DWC_EPCMD_SET_EP_CFG | DWC_EPCMD_ACT_BIT);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);

    return 0;
}

/**
 * Send DEPXFERCFG command to EP
 */
int dwc_usb3_dep_xfercfg(dwc_usb3_pcd_t *pcd,
             dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
             uint32_t depstrmcfg)
{
    //USB3_DEBUG("dep_xfercfg, ep_reg=%lx\n",
           //(unsigned long)ep_reg);

    /* Set param 0 */
    usb3_wr32(&ep_reg->depcmdpar0, depstrmcfg);
    //USB3_DEBUG("DEPSTRMCFG=%08x\n", depstrmcfg);

    /* Start the command */
    usb3_wr32(&ep_reg->depcmd,
         DWC_EPCMD_SET_XFER_CFG | DWC_EPCMD_ACT_BIT);
//    USB3_DEBUG("DEPCMD=%08x\n",
//           DWC_EPCMD_SET_XFER_CFG | DWC_EPCMD_ACT_BIT);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);

    return 0;
}

/**
 * Send DEPGETEPSTATE command to EP
 */
uint32_t dwc_usb3_dep_getepstate(dwc_usb3_pcd_t *pcd,
                 dwc_usb3_dev_ep_regs_t __iomem *ep_reg)
{
    uint32_t retval;

    USB3_DEBUG("dep_getepstate, ep_reg=%lx\n", (unsigned long)ep_reg);

    /* Start the command */
    usb3_wr32(&ep_reg->depcmd,
         DWC_EPCMD_GET_EP_STATE | DWC_EPCMD_ACT_BIT);
    USB3_DEBUG("DEPCMD=%08x\n",
           DWC_EPCMD_GET_EP_STATE | DWC_EPCMD_ACT_BIT);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);

    /* Get state returned in DEPCMDPAR2 */
    retval = usb3_rd32(&ep_reg->depcmdpar2);

    return retval;
}

/**
 * Send DEPSSTALL command to EP
 */
int dwc_usb3_dep_sstall(dwc_usb3_pcd_t *pcd,
            dwc_usb3_dev_ep_regs_t __iomem *ep_reg)
{
    USB3_DEBUG("dep_sstall, ep_reg=%lx\n", (unsigned long)ep_reg);

    /* Start the command */
    usb3_wr32(&ep_reg->depcmd,
         DWC_EPCMD_SET_STALL | DWC_EPCMD_ACT_BIT);
    USB3_DEBUG("DEPCMD=%08x\n",
           DWC_EPCMD_SET_STALL | DWC_EPCMD_ACT_BIT);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);

    return 0;
}

/**
 * Send DEPCSTALL command to EP
 */
int dwc_usb3_dep_cstall(dwc_usb3_pcd_t *pcd,
            dwc_usb3_dev_ep_regs_t __iomem *ep_reg, int clr_pend)
{
    uint32_t depcmd;

    USB3_DEBUG("dep_cstall, ep_reg=%lx\n", (unsigned long)ep_reg);

    /* Fill clear stall command */
    depcmd = DWC_EPCMD_CLR_STALL | DWC_EPCMD_ACT_BIT;
    if (clr_pend)
        depcmd |= DWC_EPCMD_HP_FRM_BIT;

    /* Start the command */
    usb3_wr32(&ep_reg->depcmd, depcmd);
    USB3_DEBUG("DEPCMD=%08x\n", depcmd);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);

    return 0;
}

/**
 * Send DEPSTRTXFER command to EP
 */
int dwc_usb3_dep_startxfer(dwc_usb3_pcd_t *pcd,
               dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
               dwc_dma_t dma_addr, uint32_t stream_or_uf)
{
    uint32_t retval;

//    USB3_DEBUG("dep_startxfer, ep_reg=%lx\n",(unsigned long)ep_reg);

    /* Set param 1 */
    usb3_wr32(&ep_reg->depcmdpar1, dma_addr & 0xffffffffU);
    //USB3_DEBUG("TDADDRLO=%08lx\n",(unsigned long)(dma_addr & 0xffffffffU));

    /* Set param 0 */
#ifdef DWC_64_BIT_ARCH
    usb3_wr32(&ep_reg->depcmdpar0,dma_addr >> 32U & 0xffffffffU);
    //USB3_DEBUG("TDADDRHI=%08lx\n",(unsigned long)(dma_addr >> 32U & 0xffffffffU));
#else
    usb3_wr32(&ep_reg->depcmdpar0, 0);
    //USB3_DEBUG("TDADDRHI=%08x\n", 0);
#endif
    /* Start the command */
    usb3_wr32(&ep_reg->depcmd,
         stream_or_uf << DWC_EPCMD_STR_NUM_OR_UF_SHIFT |
         DWC_EPCMD_START_XFER | DWC_EPCMD_ACT_BIT);
//    USB3_DEBUG("DEPCMD=%08x\n",
//           stream_or_uf << DWC_EPCMD_STR_NUM_OR_UF_SHIFT |
//           DWC_EPCMD_START_XFER | DWC_EPCMD_ACT_BIT);

    /* Wait for command completion */
    retval = handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);
//    USB3_DEBUG("dwc_usb3_dep_startxfer handshake result:0x%x, 1 mean success",retval);
    retval = usb3_rd32(&ep_reg->depcmd);

    return retval >> DWC_EPCMD_XFER_RSRC_IDX_SHIFT &
           DWC_EPCMD_XFER_RSRC_IDX_BITS >> DWC_EPCMD_XFER_RSRC_IDX_SHIFT;
}

/**
 * Send DEPUPDTXFER command to EP
 */
int dwc_usb3_dep_updatexfer(dwc_usb3_pcd_t *pcd,
                dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                uint32_t tri)
{
    USB3_DEBUG("dep_updxfer, ep_reg=%lx, tri=%u\n", (unsigned long)ep_reg, tri);

    /* Start the command */
    usb3_wr32(&ep_reg->depcmd,
         tri << DWC_EPCMD_XFER_RSRC_IDX_SHIFT |
         DWC_EPCMD_UPDATE_XFER | DWC_EPCMD_ACT_BIT);
//    USB3_DEBUG("DEPCMD=%08x\n",
//           tri << DWC_EPCMD_XFER_RSRC_IDX_SHIFT |
//           DWC_EPCMD_UPDATE_XFER | DWC_EPCMD_ACT_BIT);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);
    //USB3_DEBUG("dwc_usb3_dep_updatexfer handshake result:0x%x, 1 mean success",retval);

    return 0;
}

/**
 * Send DEPENDXFER command to EP
 */
int dwc_usb3_dep_endxfer(dwc_usb3_pcd_t *pcd,
             dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
             uint32_t tri, int flags, void *condition)
{
    uint32_t depcmd;

    //USB3_DEBUG("dep_endxfer, ep_reg=%lx\n",(unsigned long)ep_reg);

    /* Fill end transfer command */
    depcmd = tri << DWC_EPCMD_XFER_RSRC_IDX_SHIFT | DWC_EPCMD_END_XFER;
    depcmd |= DWC_EPCMD_ACT_BIT;
    if (flags & DWC_ENDXFER_FORCE)
        depcmd |= DWC_EPCMD_HP_FRM_BIT;

    /* Start the command. */
    usb3_wr32(&ep_reg->depcmd, depcmd);
    //USB3_DEBUG("DEPCMD=%08x\n", depcmd);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);
    if (!(flags & DWC_ENDXFER_NODELAY))
        usb3_udelay(100);

    return 0;
}

#ifdef DWC3_STAR_9000463548_WORKAROUND
int dwc_usb3_dep_endxfer_nowait(dwc_usb3_pcd_t *pcd,
                dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                uint32_t tri, int flags)
{
    uint32_t depcmd;

    USB3_DEBUG("dep_endxfer_nowait, ep_reg=%lx\n", (unsigned long)ep_reg);

    /* Fill end transfer command */
    depcmd = tri << DWC_EPCMD_XFER_RSRC_IDX_SHIFT | DWC_EPCMD_END_XFER;
    depcmd |= DWC_EPCMD_ACT_BIT;
    if (flags & DWC_ENDXFER_FORCE)
        depcmd |= DWC_EPCMD_HP_FRM_BIT;

    /* Start the command. */
    usb3_wr32(&ep_reg->depcmd, depcmd);
    USB3_DEBUG("DEPCMD=%08x\n", depcmd);

    return 0;
}

int dwc_usb3_dep_wait_endxfer(dwc_usb3_pcd_t *pcd,
                  dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                  void *condition)
{
    /* Wait for command completion */
    handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);
    usb3_udelay(100);

    return 0;
}
#endif

/**
 * Send DEPSTRTNEWCFG command to EP
 */
int dwc_usb3_dep_startnewcfg(dwc_usb3_pcd_t *pcd,
                 dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                 uint32_t rsrcidx)
{
    //USB3_DEBUG("dep_startnewcfg, ep_reg=%lx\n",(unsigned long)ep_reg);

    /* Start the command */
    usb3_wr32(&ep_reg->depcmd,
         rsrcidx << DWC_EPCMD_XFER_RSRC_IDX_SHIFT |
         DWC_EPCMD_START_NEW_CFG | DWC_EPCMD_ACT_BIT);
    USB3_DEBUG("DEPCMD=%08x\n",
           rsrcidx << DWC_EPCMD_XFER_RSRC_IDX_SHIFT |
           DWC_EPCMD_START_NEW_CFG | DWC_EPCMD_ACT_BIT);

    /* Wait for command completion */
    handshake(pcd->usb3_dev, &ep_reg->depcmd, DWC_EPCMD_ACT_BIT, 0);

    return 0;
}

/**
 * Enable an EP in the DALEPENA register.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ep    The EP to enable.
 * @return      0 if succesful, -DWC_E_BUSY if already enabled.
 */
int dwc_usb3_core_enable_ep(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep)
{
    uint32_t ep_index_num, dalepena;

    ep_index_num = ep->dwc_ep.num * 2;

    if (ep->dwc_ep.is_in)
        ep_index_num += 1;

    dalepena = usb3_rd32(&pcd->dev_global_regs->dalepena);

    /* If we have already enabled this EP, leave it alone
     * (shouldn't happen)
     */
    if (dalepena & 1 << ep_index_num)
        return -DWC_E_BUSY;

    dalepena |= 1 << ep_index_num;
    usb3_wr32(&pcd->dev_global_regs->dalepena, dalepena);
    //USB3_DEBUG("enable_ep: DALEPENA=%08x\n", dalepena);
    return 0;
}

/**
 * Disable an EP in the DALEPENA register.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ep    The EP to disable.
 * @return      0 if succesful, -DWC_E_INVALID if already disabled.
 */
int dwc_usb3_core_disable_ep(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep)
{
    uint32_t ep_index_num, dalepena;

    ep_index_num = ep->dwc_ep.num * 2;

    if (ep->dwc_ep.is_in)
        ep_index_num += 1;

    dalepena = usb3_rd32(&pcd->dev_global_regs->dalepena);

    /* If we have already disabled this EP, leave it alone
     * (shouldn't happen)
     */
    if (!(dalepena & 1 << ep_index_num))
        return -DWC_E_INVALID;

    dalepena &= ~(1 << ep_index_num);
    usb3_wr32(&pcd->dev_global_regs->dalepena, dalepena);
    //USB3_DEBUG("disable_ep: DALEPENA=%08x\n", dalepena);
    return 0;
}

/**
 * Get the device speed from the device status register and convert it
 * to USB speed constant.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @return      The device speed.
 */
int dwc_usb3_get_device_speed(dwc_usb3_pcd_t *pcd)
{
    uint32_t dsts;
    int speed = USB_SPEED_UNKNOWN;

    dsts = usb3_rd32(&pcd->dev_global_regs->dsts);

    switch (dsts >> DWC_DSTS_CONNSPD_SHIFT &
        DWC_DSTS_CONNSPD_BITS >> DWC_DSTS_CONNSPD_SHIFT) {
    case DWC_SPEED_HS_PHY_30MHZ_OR_60MHZ:
        USB3_DEBUG("HIGH SPEED");
        speed = USB_SPEED_HIGH;
        break;

    case DWC_SPEED_FS_PHY_30MHZ_OR_60MHZ:
    case DWC_SPEED_FS_PHY_48MHZ:
        USB3_DEBUG("FULL SPEED");
        speed = USB_SPEED_FULL;
        break;

    case DWC_SPEED_LS_PHY_6MHZ:
        USB3_DEBUG("LOW SPEED");
        speed = USB_SPEED_LOW;
        break;

    case DWC_SPEED_SS_PHY_125MHZ_OR_250MHZ:
        USB3_DEBUG("SUPER SPEED");
        speed = USB_SPEED_SUPER;
        break;
    }

    return speed;
}

/**
 * Get the current microframe number.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @return      The current microframe number.
 */
int dwc_usb3_get_frame(dwc_usb3_pcd_t *pcd)
{
    uint32_t dsts;

    /* read current frame/microframe number from DSTS register */
    dsts = usb3_rd32(&pcd->dev_global_regs->dsts);

    return dsts >> DWC_DSTS_SOF_FN_SHIFT &
           DWC_DSTS_SOF_FN_BITS >> DWC_DSTS_SOF_FN_SHIFT;
}

/**
 * Get the current link state.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @return      The current link state.
 */
int dwc_usb3_pcd_get_link_state(dwc_usb3_pcd_t *pcd)
{
    uint32_t status, state;

    status = usb3_rd32(&pcd->dev_global_regs->dsts);
    state = status >> DWC_DSTS_USBLNK_STATE_SHIFT &
        DWC_DSTS_USBLNK_STATE_BITS >> DWC_DSTS_USBLNK_STATE_SHIFT;
    USB3_DEBUG("status=0x%08x state=%d\n", status, state);

    return state;
}

/**
 * Set state of USB link.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param state Link state to set.
 */
void dwc_usb3_pcd_set_link_state(dwc_usb3_pcd_t *pcd, int state)
{
    uint32_t dctl;

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    dctl &= ~DWC_DCTL_ULST_CHNG_REQ_BITS;
    usb3_wr32(&pcd->dev_global_regs->dctl, dctl);

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    dctl &= ~DWC_DCTL_ULST_CHNG_REQ_BITS;
    dctl |= state << DWC_DCTL_ULST_CHNG_REQ_SHIFT;
    usb3_wr32(&pcd->dev_global_regs->dctl, dctl);
}

/**
 * Send a Remote Wakeup to the host.
 *
 * @param pcd           Programming view of dwc_usb3 peripheral controller.
 * @param function      Function that caused the remote wakeup.
 */
void dwc_usb3_pcd_remote_wake(dwc_usb3_pcd_t *pcd, int function)
{
    /* For USB 3.0, send function remote wake notification */
    if (pcd->speed == USB_SPEED_SUPER)
        dwc_usb3_xmit_fn_remote_wake(pcd, function);
}

/**
 * Set the Device Address.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param addr  The address to set.
 */
void dwc_usb3_set_address(dwc_usb3_pcd_t *pcd, int addr)
{
    uint32_t dcfg;

    dcfg = usb3_rd32(&pcd->dev_global_regs->dcfg);
    dcfg &= ~DWC_DCFG_DEVADDR_BITS;
    dcfg |= addr << DWC_DCFG_DEVADDR_SHIFT;
    usb3_wr32(&pcd->dev_global_regs->dcfg, dcfg);
}

/**
 * Enable USB2 Phy suspend.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_ena_usb2_phy_suspend(dwc_usb3_pcd_t *pcd)
{
    dwc_usb3_device_t *dev = pcd->usb3_dev;
    int hiber = dev->core_params->hibernate &&
            (dev->hwparams1 & DWC_HWP1_EN_PWROPT_BITS) ==
            DWC_EN_PWROPT_HIBERNATION << DWC_HWP1_EN_PWROPT_SHIFT;
    int writeit = 0;
    uint32_t usb2phycfg;

    if (dev->core_params->phyctl || hiber || dev->core_params->lpmctl) {
        usb2phycfg = usb3_rd32(&dev->core_global_regs->gusb2phycfg[0]);

        if ((dev->core_params->phyctl || hiber) &&
            !(usb2phycfg & DWC_USB2PHYCFG_SUS_PHY_BIT)) {
            usb2phycfg |= DWC_USB2PHYCFG_SUS_PHY_BIT;
            writeit = 1;
        }

        if (dev->core_params->lpmctl &&
            !(usb2phycfg & DWC_USB2PHYCFG_ENBL_SLP_M_BIT)) {
            usb2phycfg |= DWC_USB2PHYCFG_ENBL_SLP_M_BIT;
            writeit = 1;
        }

        if (writeit)
            usb3_wr32(&dev->core_global_regs->gusb2phycfg[0], usb2phycfg);
    }
}

/**
 * Disable USB2 Phy suspend.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_dis_usb2_phy_suspend(dwc_usb3_pcd_t *pcd)
{
    uint32_t usb2phycfg;

    usb2phycfg = usb3_rd32(&pcd->usb3_dev->core_global_regs->gusb2phycfg[0]);

    if (usb2phycfg & (DWC_USB2PHYCFG_SUS_PHY_BIT |
              DWC_USB2PHYCFG_ENBL_SLP_M_BIT)) {
        usb2phycfg &= ~DWC_USB2PHYCFG_SUS_PHY_BIT;
        usb2phycfg &= ~DWC_USB2PHYCFG_ENBL_SLP_M_BIT;
        usb3_wr32(&pcd->usb3_dev->core_global_regs->gusb2phycfg[0],
             usb2phycfg);
    }
}

/**
 * Enable USB3 Phy suspend.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_ena_usb3_phy_suspend(dwc_usb3_pcd_t *pcd)
{
#ifndef SELA_PLATFORM
    uint32_t pipectl;

    pipectl = usb3_rd32(&pcd->usb3_dev->core_global_regs->gusb3pipectl[0]);
    if (!(pipectl & DWC_PIPECTL_SUS_PHY_BIT)) {
        pipectl |= DWC_PIPECTL_SUS_PHY_BIT;
        usb3_wr32(&pcd->usb3_dev->core_global_regs->gusb3pipectl[0], pipectl);
    }
#endif
}

/**
 * Disable USB3 Phy suspend.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_dis_usb3_phy_suspend(dwc_usb3_pcd_t *pcd)
{
#ifndef SELA_PLATFORM
    uint32_t pipectl;

    pipectl = usb3_rd32(&pcd->usb3_dev->core_global_regs->gusb3pipectl[0]);
    if (pipectl & DWC_PIPECTL_SUS_PHY_BIT) {
        pipectl &= ~DWC_PIPECTL_SUS_PHY_BIT;
        usb3_wr32(&pcd->usb3_dev->core_global_regs->gusb3pipectl[0], pipectl);
    }
#endif
}

/**
 * Enable USB2 Phy suspend if the device is connected at HS or FS.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_ena_usb2_suspend(dwc_usb3_pcd_t *pcd)
{
    if (pcd->speed == USB_SPEED_SUPER)
        return;

    dwc_usb3_ena_usb2_phy_suspend(pcd);
}

/**
 * Disable USB2 Phy suspend if the device is connected at HS or FS.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_dis_usb2_suspend(dwc_usb3_pcd_t *pcd)
{
    if (pcd->speed == USB_SPEED_SUPER)
        return;

    dwc_usb3_dis_usb2_phy_suspend(pcd);
}

/**
 * Enable the Device to accept U1 control commands from the Host.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_accept_u1(dwc_usb3_pcd_t *pcd)
{
    uint32_t dctl;

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    dctl |= DWC_DCTL_ACCEPT_U1_EN_BIT;
    usb3_wr32(&pcd->dev_global_regs->dctl, dctl);
}

/**
 * Enable the Device to accept U2 control commands from the Host.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_accept_u2(dwc_usb3_pcd_t *pcd)
{
    uint32_t dctl;

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    dctl |= DWC_DCTL_ACCEPT_U2_EN_BIT;
    usb3_wr32(&pcd->dev_global_regs->dctl, dctl);
}

/**
 * Enable U1 sleep.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_enable_u1(dwc_usb3_pcd_t *pcd)
{
    uint32_t dctl;
    USB3_DEBUG("%s", __FUNCTION__);

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    dctl |= DWC_DCTL_INIT_U1_EN_BIT;
    usb3_wr32(&pcd->dev_global_regs->dctl, dctl);
}

/**
 * Enable U2 sleep.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_enable_u2(dwc_usb3_pcd_t *pcd)
{
    uint32_t dctl;
    USB3_DEBUG("%s", __FUNCTION__);
    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    dctl |= DWC_DCTL_INIT_U2_EN_BIT;
    usb3_wr32(&pcd->dev_global_regs->dctl, dctl);
}

/**
 * Disable U1 sleep.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_disable_u1(dwc_usb3_pcd_t *pcd)
{
    uint32_t dctl;
    USB3_DEBUG("%s",__FUNCTION__);

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    dctl &= ~DWC_DCTL_INIT_U1_EN_BIT;
    usb3_wr32(&pcd->dev_global_regs->dctl, dctl);
}

/**
 * Disable U2 sleep.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_disable_u2(dwc_usb3_pcd_t *pcd)
{
    uint32_t dctl;
    USB3_DEBUG("%s",__FUNCTION__);

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    dctl &= ~DWC_DCTL_INIT_U2_EN_BIT;
    usb3_wr32(&pcd->dev_global_regs->dctl, dctl);
}

/**
 * Test whether U1 sleep is enabled.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @return      1 if enabled, 0 if not.
 */
int dwc_usb3_u1_enabled(dwc_usb3_pcd_t *pcd)
{
    uint32_t dctl;

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    return !!(dctl & DWC_DCTL_INIT_U1_EN_BIT);
}

/**
 * Test whether U2 sleep is enabled.
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @return      1 if enabled, 0 if not.
 */
int dwc_usb3_u2_enabled(dwc_usb3_pcd_t *pcd)
{
    uint32_t dctl;

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    return !!(dctl & DWC_DCTL_INIT_U2_EN_BIT);
}

/**
 * Clear 'eps_enabled' flag and 'ena_once' flags for all EPs, so EPs will get
 * completely reconfigured by SetConfig and SetInterface.
 */
void dwc_usb3_clr_eps_enabled(dwc_usb3_pcd_t *pcd)
{
    dwc_usb3_pcd_ep_t *ep;
    int i;

    pcd->eps_enabled = 0;

    for (i = 0; i < pcd->num_in_eps; i++) {
        ep = pcd->in_ep[i];
        if (ep)
            ep->dwc_ep.ena_once = 0;
    }

    for (i = 0; i < pcd->num_out_eps; i++) {
        ep = pcd->out_ep[i];
        if (ep)
            ep->dwc_ep.ena_once = 0;
    }
}

/**
 * This routine is called when the SET_FEATURE TEST_MODE Setup packet
 * is sent from the host. The Device Control register is written with
 * the Test Mode bits set to the specified Test Mode. This is done as
 * a tasklet so that the "Status" phase of the control transfer
 * completes before transmitting the TEST packets.
 */
void dwc_usb3_pcd_do_test_mode(unsigned long data)
{
    dwc_usb3_pcd_t *pcd = (dwc_usb3_pcd_t *)data;
    int test_mode = pcd->test_mode;
    uint32_t dctl;

    dctl = usb3_rd32(&pcd->dev_global_regs->dctl);
    dctl &= ~DWC_DCTL_TSTCTL_BITS;

    switch (test_mode) {
    case 1: // TEST_J
        dctl |= 1 << DWC_DCTL_TSTCTL_SHIFT;
        break;

    case 2: // TEST_K
        dctl |= 2 << DWC_DCTL_TSTCTL_SHIFT;
        break;

    case 3: // TEST_SE0_NAK
        dctl |= 3 << DWC_DCTL_TSTCTL_SHIFT;
        break;

    case 4: // TEST_PACKET
        dctl |= 4 << DWC_DCTL_TSTCTL_SHIFT;
        break;

    case 5: // TEST_FORCE_ENABLE
        dctl |= 5 << DWC_DCTL_TSTCTL_SHIFT;
        break;

    }

    usb3_wr32(&pcd->dev_global_regs->dctl, dctl);
}

/**
 * This routine calculates the number of IN EPs (excluding EP0)
 * using GHWPARAMS3 register values
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
static int calc_num_in_eps(dwc_usb3_device_t *dev)
{
    uint32_t num_in_eps = dev->hwparams3 >> DWC_HWP3_NUM_IN_EPS_SHIFT &
        DWC_HWP3_NUM_IN_EPS_BITS >> DWC_HWP3_NUM_IN_EPS_SHIFT;

    return num_in_eps - 1;
}

/**
 * This routine calculates the number of OUT EPs (excluding EP0)
 * using GHWPARAMS3 register values
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
static int calc_num_out_eps(dwc_usb3_device_t *dev)
{
    uint32_t num_eps = dev->hwparams3 >> DWC_HWP3_NUM_EPS_SHIFT &
        DWC_HWP3_NUM_EPS_BITS >> DWC_HWP3_NUM_EPS_SHIFT;
    uint32_t num_in_eps = dev->hwparams3 >> DWC_HWP3_NUM_IN_EPS_SHIFT &
        DWC_HWP3_NUM_IN_EPS_BITS >> DWC_HWP3_NUM_IN_EPS_SHIFT;

    return num_eps - num_in_eps - 1;
}

/**
 * This routine is called to initialize the dwc_usb3 CSR data structures. The
 * register addresses in the device structures are initialized from the
 * <strong><em>base</em></strong> address supplied by the caller. The calling
 * routine must make the OS calls to get the base address of the dwc_usb3
 * controller registers. The <strong><em>core_params</em></strong> argument
 * holds the parameters that specify how the core should be configured.
 *
 * @param dev           Programming view of dwc_usb3 controller.
 * @param base          Base address of dwc_usb3 core registers.
 * @param core_params   Pointer to the core configuration parameters.
 */
int dwc_usb3_pcd_common_init(dwc_usb3_device_t *dev, volatile uint8_t __iomem *base,
                 dwc_usb3_core_params_t *core_params)
{
    dwc_usb3_pcd_t *pcd;
    uint32_t temp;

//    USB3_DEBUG("%s(%lx,%lx)\n", __func__, (unsigned long)base,
//           (unsigned long)core_params);

    dev->core_params = core_params;
    dev->core_global_regs = (dwc_usb3_core_global_regs_t __iomem *)
                    (base + DWC_CORE_GLOBAL_REG_OFFSET);

#ifdef COSIM
    /* scramble-off, scaledown */
    usb3_wr32(&dev->core_global_regs->gctl, 0x38);
#endif

    pcd = &dev->pcd;

    pcd->dev_global_regs = (dwc_usb3_dev_global_regs_t __iomem *)
                    (base + DWC_DEV_GLOBAL_REG_OFFSET);
    pcd->in_ep_regs = (dwc_usb3_dev_ep_regs_t __iomem *)
                    (base + DWC_DEV_IN_EP_REG_OFFSET);
    pcd->out_ep_regs = (dwc_usb3_dev_ep_regs_t __iomem *)
                    (base + DWC_DEV_OUT_EP_REG_OFFSET);

#ifdef SSIC
    dev->ssic_regs = (dwc_usb3_ssic_regs_t __iomem *)
                    (base + DWC_SSIC_REG_OFFSET);
#endif

    /*
     * Store the contents of the hardware configuration registers here for
     * easy access later.
     */
    dev->hwparams0 = usb3_rd32(&dev->core_global_regs->ghwparams0);
    dev->hwparams1 = usb3_rd32(&dev->core_global_regs->ghwparams1);
    dev->hwparams2 = usb3_rd32(&dev->core_global_regs->ghwparams2);
    dev->hwparams3 = usb3_rd32(&dev->core_global_regs->ghwparams3);
    dev->hwparams4 = usb3_rd32(&dev->core_global_regs->ghwparams4);
    dev->hwparams5 = usb3_rd32(&dev->core_global_regs->ghwparams5);
    dev->hwparams6 = usb3_rd32(&dev->core_global_regs->ghwparams6);
    dev->hwparams7 = usb3_rd32(&dev->core_global_regs->ghwparams7);
    dev->hwparams8 = usb3_rd32(&dev->core_global_regs->ghwparams8);

    temp = usb3_rd32(&pcd->dev_global_regs->dcfg);
    USB3_DEBUG("dcfg=%08x\n", temp);

#if 0
    USB3_DEBUG("mode=%0x",
           dev->hwparams0 >> DWC_HWP0_MODE_SHIFT &
           DWC_HWP0_MODE_BITS >> DWC_HWP0_MODE_SHIFT);
    USB3_DEBUG("num_ep=%d",
           dev->hwparams3 >> DWC_HWP3_NUM_EPS_SHIFT &
           DWC_HWP3_NUM_EPS_BITS >> DWC_HWP3_NUM_EPS_SHIFT);
    USB3_DEBUG("num_in_ep=%d",
           dev->hwparams3 >> DWC_HWP3_NUM_IN_EPS_SHIFT &
           DWC_HWP3_NUM_IN_EPS_BITS >> DWC_HWP3_NUM_IN_EPS_SHIFT);
    USB3_DEBUG("dfq_fifo_depth=%d",
           dev->hwparams5 >> DWC_HWP5_DFQ_FIFO_DEPTH_SHIFT &
           DWC_HWP5_DFQ_FIFO_DEPTH_BITS >> DWC_HWP5_DFQ_FIFO_DEPTH_SHIFT);
    USB3_DEBUG("dwq_fifo_depth=%d",
           dev->hwparams5 >> DWC_HWP5_DWQ_FIFO_DEPTH_SHIFT &
           DWC_HWP5_DWQ_FIFO_DEPTH_BITS >> DWC_HWP5_DWQ_FIFO_DEPTH_SHIFT);
    USB3_DEBUG("txq_fifo_depth=%d",
           dev->hwparams5 >> DWC_HWP5_TXQ_FIFO_DEPTH_SHIFT &
           DWC_HWP5_TXQ_FIFO_DEPTH_BITS >> DWC_HWP5_TXQ_FIFO_DEPTH_SHIFT);
    USB3_DEBUG("rxq_fifo_depth=%d",
           dev->hwparams5 >> DWC_HWP5_RXQ_FIFO_DEPTH_SHIFT &
           DWC_HWP5_RXQ_FIFO_DEPTH_BITS >> DWC_HWP5_RXQ_FIFO_DEPTH_SHIFT);
    USB3_DEBUG("hwparams1=0x%x", dev->hwparams1);
    USB3_DEBUG("hwparams3=0x%x\n", dev->hwparams3);
#endif

    /* Initialize parameters from Hardware configuration registers. */
    dev->pcd.num_in_eps = calc_num_in_eps(dev);
    if (dev->pcd.num_in_eps > 15) {
        USB3_ERROR("Number of IN endpoints (%d) too large", dev->pcd.num_in_eps);
        return -DWC_E_INVALID;
    }

    dev->pcd.num_out_eps = calc_num_out_eps(dev);
    if (dev->pcd.num_out_eps > 15) {
        USB3_ERROR("Number of OUT endpoints (%d) too large", dev->pcd.num_out_eps);
        return -DWC_E_INVALID;
    }

#ifdef SELA_PLATFORM
    /* Limit the number of EPs to speed up simulation */
    if (dev->pcd.num_in_eps > dev->pcd.max_in_eps)
        dev->pcd.num_in_eps = dev->pcd.max_in_eps;
    if (dev->pcd.num_out_eps > dev->pcd.max_out_eps)
        dev->pcd.num_out_eps = dev->pcd.max_out_eps;
#endif

    return 0;
}

/**
 * This routine frees any allocations made by dwc_usb3_pcd_common_init().
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
void dwc_usb3_pcd_common_remove(dwc_usb3_device_t *dev)
{
}

/**
 * This routine ensures the device is really a dwc_usb3 controller, by reading
 * and verifying the SNPSID register contents. The value should be 0x5533XXXX,
 * which corresponds to "U3", as in "USB3 version X.XXX".
 *
 * The SNPSID value is also saved in <em>dev->snpsid</em> for later use in
 * determining if any version-specific operations need to be performed.
 *
 * This routine should be called before any other initialization routines, to
 * ensure that the <em>dev->snpsid</em> value is set in case any of the other
 * routines need it.
 *
 * @param dev           Programming view of dwc_usb3 controller.
 * @param addr_ofs      Offset to the Device registers in the CSR space. It is
 *                      needed because this routine is called early, before the
 *                      normal register access routines are functional.
 * @return              0 if the SNPSID value is valid, -DWC_E_INVALID if not.
 */
int dwc_usb3_pcd_check_snpsid(dwc_usb3_device_t *dev, uint32_t addr_ofs)
{
    dev->snpsid = usb3_rd32((volatile uint32_t __iomem *)
                    (dev->base + addr_ofs + 0x120));
    USB3_DEBUG("SNPSID: 0x%08x!\n", dev->snpsid);
    if ((dev->snpsid & 0xffff0000) != 0x55330000) {
        USB3_ERROR("bad value for SNPSID: 0x%08x!\n", dev->snpsid);
        return -DWC_E_INVALID;
    }

    return 0;
}

/**
 * This routine dumps the core's internal debug registers
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
void dwc_usb3_dump_dbgregs(dwc_usb3_device_t *dev)
{
    uint32_t rd_data, rd_data2;
    int i, num_eps;

    /* Dump the 11 LSP debug registers */
    for (i = 0; i < 11; i++) {
        usb3_wr32(&dev->core_global_regs->gdbglspmux, i << 4);
        rd_data = usb3_rd32(&dev->core_global_regs->gdbglsp);
        USB3_DEBUG("lsp%d: %08x\n", i, rd_data);
    }

    /* Dump the EP debug registers */
    num_eps = dev->hwparams3 >> DWC_HWP3_NUM_EPS_SHIFT &
          DWC_HWP3_NUM_EPS_BITS >> DWC_HWP3_NUM_EPS_SHIFT;
    for (i = 0; i < num_eps; i++) {
        usb3_wr32(&dev->core_global_regs->gdbglspmux, i);
        rd_data = usb3_rd32(&dev->core_global_regs->gdbgepinfo0);
        rd_data2 = usb3_rd32(&dev->core_global_regs->gdbgepinfo1);
        USB3_DEBUG(" ep%d: %08x %08x\n", i, rd_data, rd_data2);
    }

    /* Dump the BMU debug register */
    rd_data = usb3_rd32(&dev->core_global_regs->gdbgbmu);
    USB3_DEBUG("bmu: %08x\n", rd_data);
}

/**
 * This routine dumps the endpoint's cmd registers
 */
 int dwc_usb3_dump_epcmd_regs(dwc_usb3_pcd_t *pcd,
             uint32_t ep_no, uint8_t is_in)
{
    dwc_usb3_dev_ep_regs_t __iomem *ep_reg =
        is_in ? &pcd->in_ep_regs[ep_no] : &pcd->out_ep_regs[ep_no];
    uint32_t rd_data;

    USB3_DEBUG("dwc_usb3_dump_epcmd_regs, ep[%u], is_in:[%u]", ep_no, is_in);
    /* Get param 2 */
    rd_data = usb3_rd32(&ep_reg->depcmdpar2);
    USB3_DEBUG("DEPCFG2=%08x", rd_data);

    /* Get param 1 */
    rd_data = usb3_rd32(&ep_reg->depcmdpar1);
    USB3_DEBUG("DEPCFG1=%08x", rd_data);

    /* Get param 0 */
    rd_data = usb3_rd32(&ep_reg->depcmdpar0);
    USB3_DEBUG("DEPCFG1=%08x", rd_data);

    /* Get the command */
    rd_data = usb3_rd32(&ep_reg->depcmd);
    USB3_DEBUG("DEPCMD=%08x", rd_data);

    return 0;
}

/**
 * This routine reads the core global registers and prints them
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
void dwc_usb3_dump_core_registers(dwc_usb3_device_t *dev)
{
    volatile uint32_t __iomem *addr;

    USB3_DEBUG("------Core Global Registers------");
    addr = &dev->core_global_regs->gsbuscfg0;
    USB3_DEBUG("GSBUSCFG0    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gsbuscfg1;
    USB3_DEBUG("GSBUSCFG1    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gusb2phycfg[0];
    USB3_DEBUG("USB2PHYCFG0    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gevten;
    USB3_DEBUG("GEVTEN        @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->grxfifosiz[0];
    USB3_DEBUG("GRXFIFOSIZ0    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gtxfifosiz[0];
    USB3_DEBUG("GTXFIFOSIZ0    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gtxfifosiz[1];
    USB3_DEBUG("GTXFIFOSIZ1    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gtxfifosiz[2];
    USB3_DEBUG("GTXFIFOSIZ2    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gtxfifosiz[3];
    USB3_DEBUG("GTXFIFOSIZ3    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gtxthrcfg;
    USB3_DEBUG("GTXTHRCFG    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gusb2i2cctl[0];
    USB3_DEBUG("GUSB2I2CCTL0    @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->ggpio;
    USB3_DEBUG("GGPIO        @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->guid;
    USB3_DEBUG("GUID        @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &dev->core_global_regs->gsnpsid;
    USB3_DEBUG("GSNPSID        @0x%08lx : 0x%08x\n",
           (unsigned long)addr, usb3_rd32(addr));
}

/**
 * This routine reads the device registers and prints them
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 */
void dwc_usb3_dump_dev_registers(dwc_usb3_pcd_t *pcd)
{
    volatile uint32_t __iomem *addr;

    USB3_DEBUG("------Device Global Registers------");
    addr = &pcd->dev_global_regs->dcfg;
    USB3_DEBUG("DCFG        @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &pcd->dev_global_regs->dctl;
    USB3_DEBUG("DCTL        @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &pcd->dev_global_regs->dsts;
    USB3_DEBUG("DSTS        @0x%08lx : 0x%08x",
           (unsigned long)addr, usb3_rd32(addr));
    addr = &pcd->dev_global_regs->dgcmd;
    USB3_DEBUG("DGCMD    @0x%08lx : 0x%08x\n",
           (unsigned long)addr, usb3_rd32(addr));
}

/**
 * Set the size of the Tx FIFOs
 *
 * NOTE: The following code for setting the FIFO sizes only
 * works for cores configured with the 3 RAM option. Setting
 * FIFO sizes for the 2 RAM option is not implemented.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 * @param sz    New sizes for the FIFOs.
 */
void dwc_usb3_set_tx_fifo_size(dwc_usb3_device_t *dev, int *sz)
{
    dwc_usb3_core_global_regs_t __iomem *global_regs =
                        dev->core_global_regs;
    int i, ram_width, ram_depth, size, prev_start, txsz[DWC_MAX_TX_FIFOS];

    ram_width = (dev->hwparams0 >> DWC_HWP0_MDWIDTH_SHIFT &
             DWC_HWP0_MDWIDTH_BITS >> DWC_HWP0_MDWIDTH_SHIFT)
            / 8;
    ram_depth = (dev->hwparams7 >> DWC_HWP7_RAM1_DEPTH_SHIFT &
             DWC_HWP7_RAM1_DEPTH_BITS >> DWC_HWP7_RAM1_DEPTH_SHIFT)
            * ram_width;
    size = usb3_rd32(&global_regs->gtxfifosiz[0]);
    prev_start = size >> DWC_FIFOSZ_STARTADDR_SHIFT &
        DWC_FIFOSZ_STARTADDR_BITS >> DWC_FIFOSZ_STARTADDR_SHIFT;

    for (i = 0; i < dev->pcd.num_in_eps + 1; i++) {
        size = sz[i];

        if (i == 0 && size && size < 512 + 2 * ram_width) {
            USB3_INFO("Requested Tx FIFO %d size too small\n",
                   i);
            USB3_INFO("Not setting Tx FIFO sizes\n");
            goto txerr;
        }

        if (!size) {
            /* Default to 512 for EP0, 1K for others */
            size = i ? 1024 : 512;
            size += 2 * ram_width;
        }

        size = (size + ram_width - 1) & ~(ram_width - 1);
        USB3_DEBUG(
               "Tx FIFO %d size = %d bytes out of %d available\n",
               i, size, ram_depth);
        if (size > ram_depth) {
            USB3_INFO("Requested Tx FIFO %d size too large\n",
                   i);
            USB3_INFO("Not setting Tx FIFO sizes\n");
            goto txerr;
        }

        txsz[i] = size;
        ram_depth -= size;
    }

    for (i = 0; i < dev->pcd.num_in_eps + 1; i++) {
        size = txsz[i];
        USB3_DEBUG("Setting GTXFIFOSIZ%d = 0x%08x\n", i,
               (size / ram_width) << DWC_FIFOSZ_DEPTH_SHIFT |
               prev_start << DWC_FIFOSZ_STARTADDR_SHIFT);
        usb3_wr32(&global_regs->gtxfifosiz[i],
             (size / ram_width) << DWC_FIFOSZ_DEPTH_SHIFT |
             prev_start << DWC_FIFOSZ_STARTADDR_SHIFT);
        USB3_DEBUG("GTXFIFOSIZ%d = 0x%08x\n", i,
               usb3_rd32(&global_regs->gtxfifosiz[i]));
        prev_start += size / ram_width;
    }
txerr:
    return;
}

/**
 * Set the size of the Rx FIFO
 *
 * NOTE: The following code for setting the FIFO sizes only
 * works for cores configured with the 3 RAM option. Setting
 * FIFO sizes for the 2 RAM option is not implemented.
 *
 * @param dev   Programming view of dwc_usb3 controller.
 * @param size  New size for the FIFO.
 */
void dwc_usb3_set_rx_fifo_size(dwc_usb3_device_t *dev, int size)
{
    dwc_usb3_core_global_regs_t __iomem *global_regs =
                        dev->core_global_regs;
    uint32_t sz, rxthrcfg;
    int ram_width, ram_depth, prev_start, cnt, bst;

    ram_width = (dev->hwparams0 >> DWC_HWP0_MDWIDTH_SHIFT &
             DWC_HWP0_MDWIDTH_BITS >> DWC_HWP0_MDWIDTH_SHIFT)
            / 8;
    ram_depth = (dev->hwparams7 >> DWC_HWP7_RAM2_DEPTH_SHIFT &
             DWC_HWP7_RAM2_DEPTH_BITS >> DWC_HWP7_RAM2_DEPTH_SHIFT)
            * ram_width;
    sz = usb3_rd32(&global_regs->grxfifosiz[0]);
    prev_start = sz >> DWC_FIFOSZ_STARTADDR_SHIFT &
             DWC_FIFOSZ_STARTADDR_BITS >> DWC_FIFOSZ_STARTADDR_SHIFT;

    if (size < 512 + 24 + 16 + (ram_width == 16 ? 24 : 0)) {
        USB3_INFO("Requested Rx FIFO size too small\n");
        USB3_INFO("Not setting Rx FIFO size\n");
        goto rxerr;
    }

    size = (size + ram_width - 1) & ~(ram_width - 1);
    if (size > ram_depth) {
        USB3_INFO("Requested Rx FIFO size too large\n");
        USB3_INFO("Not setting Rx FIFO size\n");
        goto rxerr;
    }

    USB3_DEBUG("Setting GRXFIFOSIZ0 = 0x%08x\n",
           (size / ram_width) << DWC_FIFOSZ_DEPTH_SHIFT |
           prev_start << DWC_FIFOSZ_STARTADDR_SHIFT);
    usb3_wr32(&global_regs->grxfifosiz[0],
         (size / ram_width) << DWC_FIFOSZ_DEPTH_SHIFT |
         prev_start << DWC_FIFOSZ_STARTADDR_SHIFT);
    USB3_DEBUG("GRXFIFOSIZ0 = 0x%08x\n",
           usb3_rd32(&global_regs->grxfifosiz[0]));
    USB3_DEBUG("Rx FIFO size = %d bytes out of %d available\n",
           size, ram_depth);

    /*
     * If thresholding is enabled in GRXTHRCFG, update USBRxPktCnt according
     * to the new FIFO size
     */
    rxthrcfg = usb3_rd32(&global_regs->grxthrcfg);
    USB3_DEBUG("GRXTHRCFG = 0x%08x\n", rxthrcfg);
    if (rxthrcfg & DWC_RXTHRCTL_USB_RX_PKT_CNT_EN_BIT) {
        cnt = (size - ram_width * 4) / 1024;
        if (cnt > 0) {
            if (cnt > DWC_RXTHRCTL_USB_RX_PKT_CNT_BITS >>
                    DWC_RXTHRCTL_USB_RX_PKT_CNT_SHIFT)
                cnt = DWC_RXTHRCTL_USB_RX_PKT_CNT_BITS >>
                    DWC_RXTHRCTL_USB_RX_PKT_CNT_SHIFT;
            bst = rxthrcfg >>
                DWC_RXTHRCTL_USB_MAX_RX_BURST_SIZE_SHIFT &
                 DWC_RXTHRCTL_USB_MAX_RX_BURST_SIZE_BITS >>
                DWC_RXTHRCTL_USB_MAX_RX_BURST_SIZE_SHIFT;
            if (cnt > bst)
                cnt = bst;
            if (cnt < 1)
                goto disable;
            rxthrcfg &= ~DWC_RXTHRCTL_USB_RX_PKT_CNT_BITS;
            rxthrcfg |= cnt << DWC_RXTHRCTL_USB_RX_PKT_CNT_SHIFT;
        } else {
disable:
            rxthrcfg &= ~DWC_RXTHRCTL_USB_RX_PKT_CNT_EN_BIT;
        }
        USB3_DEBUG("Setting GRXTHRCFG = 0x%08x\n", rxthrcfg);
        usb3_wr32(&global_regs->grxthrcfg, rxthrcfg);
    }
rxerr:
    return;
}


/**
 * This routine deinitializes the dwc_usb3 controller registers.
 *
 * This routine is called by dwc_usb3_pcd_remove() when the driver is unloaded,
 * so it normally does not need to be called separately,
 *
 * @param dev   Programming view of dwc_usb3 controller.
 */
void dwc_usb3_pcd_device_remove(dwc_usb3_device_t *dev)
{
    dwc_usb3_core_global_regs_t __iomem *global_regs =
                        dev->core_global_regs;
    dwc_usb3_pcd_t *pcd = &dev->pcd;
    uint32_t temp;

    if (dev->hibernate >= DWC_HIBER_SLEEPING)
        return;

    /* Clear the Run/Stop and Keep-Connect bits */
    temp = usb3_rd32(&pcd->dev_global_regs->dctl);
    temp &= ~(DWC_DCTL_RUN_STOP_BIT | DWC_DCTL_KEEP_CONNECT_BIT);
    usb3_wr32(&pcd->dev_global_regs->dctl, temp);

    /* Disable device interrupts */
    usb3_wr32(&pcd->dev_global_regs->devten, 0);

    /* Disable hibernation if supported */
    if (dev->core_params->hibernate &&
        (dev->hwparams1 & DWC_HWP1_EN_PWROPT_BITS) ==
        DWC_EN_PWROPT_HIBERNATION << DWC_HWP1_EN_PWROPT_SHIFT) {
        /* Clear GUSB3PIPECTL[17] (suspend SS phy) */
        temp = usb3_rd32(&global_regs->gusb3pipectl[0]);
        temp &= ~DWC_PIPECTL_SUS_PHY_BIT;
        usb3_wr32(&global_regs->gusb3pipectl[0], temp);

        /* Clear GUSB2PHYCFG[6] (suspend 2.0 phy) */
        temp = usb3_rd32(&global_regs->gusb2phycfg[0]);
        temp &= ~DWC_USB2PHYCFG_SUS_PHY_BIT;
        temp &= ~DWC_USB2PHYCFG_ENBL_SLP_M_BIT;
        usb3_wr32(&global_regs->gusb2phycfg[0], temp);

        /* Disable L1 hibernation */
        temp = usb3_rd32(&pcd->dev_global_regs->dctl);
        temp &= ~DWC_DCTL_L1_HIBER_EN_BIT;
        usb3_wr32(&pcd->dev_global_regs->dctl, temp);

        /* Disable global hibernation bit */
        temp = usb3_rd32(&global_regs->gctl);
        temp &= ~DWC_GCTL_GBL_HIBER_EN_BIT;
        temp |= DWC_GCTL_DSBL_CLCK_GTNG_BIT;
        usb3_wr32(&global_regs->gctl, temp);
    }
}

#ifdef SSIC

static int ssic_read_attr(dwc_usb3_device_t *dev, uint32_t aid, uint32_t *aval)
{
    int i;
    uint32_t sevt = 0;
    uint32_t sctl = 0;
    uint32_t data = 0;

    USB3_DEBUG("%s: aid=0x%0x\n", __func__, aid);

    sctl |= DWC_SCTL_GO_ACC_BIT;
    sctl |= (aid << DWC_SCTL_AID_SHIFT);

    USB3_DEBUG("%s: writing sctl=0x%08x\n", __func__, sctl);
    usb3_wr32(&dev->ssic_regs->sctl[0], sctl);

    i = 100000;
    do {
        sevt = usb3_rd32(&dev->ssic_regs->sevt[0]);
        if (sevt & DWC_SEVT_LACC_CMPLT_BIT)
            break;
        usb3_udelay(1);
    } while (--i > 0);

    if (i == 0) {
        USB3_ERROR("%s: lacc timeout\n", __func__);
        return -1;
    }

    data = (sevt & DWC_SEVT_RDATA_RCVD_BITS) >> DWC_SEVT_RDATA_RCVD_SHIFT;
    if (aval)
        *aval = (uint8_t)data;

    USB3_DEBUG("%s: rdata=%02x\n", __func__, data);
    return 0;
}

static int ssic_write_attr(dwc_usb3_device_t *dev, uint32_t aid, uint32_t aval)
{
    int i;
    uint32_t sctl = 0;
    uint32_t sevt = 0;

    USB3_DEBUG("%s: aid=0x%0x aval=%0x\n", __func__, aid, aval);
    sctl |= (DWC_SCTL_GO_ACC_BIT | DWC_SCTL_RD_WR_N_BIT);
    sctl |= (aid << DWC_SCTL_AID_SHIFT);
    sctl |= (aval << DWC_SCTL_ADATA_SHIFT);
    USB3_DEBUG("%s: writing sctl=0x%08x\n", __func__, sctl);
    usb3_wr32(&dev->ssic_regs->sctl[0], sctl);

    i = 100000;
    do {
        sevt = usb3_rd32(&dev->ssic_regs->sevt[0]);
        if (sevt & DWC_SEVT_LACC_CMPLT_BIT)
            break;
        usb3_udelay(1);
    } while (--i > 0);

    if (i == 0 ) {
        USB3_ERROR("%s: lacc timeout\n", __func__);
        return -1;
    }

    return 0;
}

static int ssic_rrap_response(dwc_usb3_device_t *dev, int write, uint32_t aid, uint32_t aeid, uint32_t aval)
{
    int i;
    uint32_t sctl = 0;
    uint32_t sevt = 0;

    USB3_DEBUG("%s: aid=0x%0x, aeid=%0x, aval=%0x, write=%d\n",
          __func__, aid, aeid, aval, write);

    sctl |= (DWC_SCTL_GO_ACC_BIT | DWC_SCTL_RACC_BIT);
    if (write)
        sctl |= (DWC_SCTL_RD_WR_N_BIT);

    sctl |= ((aid << DWC_SCTL_AID_SHIFT) & DWC_SCTL_AID_BITS);
    sctl |= ((aeid << DWC_SCTL_EAID_SHIFT) & DWC_SCTL_EAID_BITS);
    sctl |= ((aval << DWC_SCTL_ADATA_SHIFT) & DWC_SCTL_ADATA_BITS);

    USB3_DEBUG("%s: writing sctl=0x%08x\n", __func__, sctl);
    usb3_wr32(&dev->ssic_regs->sctl[0], sctl);

    i = 100000;
    do {
        sevt = usb3_rd32(&dev->ssic_regs->sevt[0]);
        if (sevt & DWC_SEVT_RCMD_RES_SENT_BIT)
            break;
        usb3_udelay(1);
    } while (--i > 0);

    if (i == 0) {
        USB3_ERROR("%s: racc response send timeout\n", __func__);
        return -1;
    }

    USB3_DEBUG("%s: racc response sent result=0x%0x\n", __func__,
        (sevt & DWC_SEVT_RACC_RESULT_BITS) >> DWC_SEVT_RACC_RESULT_SHIFT);

    return 0;
}

static int ssic_cfg_done(dwc_usb3_device_t *dev)
{
    uint32_t temp;
    int usec = 100000;
    USB3_DEBUG("%s\n", __func__);

    temp = usb3_rd32(&dev->ssic_regs->sctl[0]);
    temp |= DWC_SCTL_CFG_DONE_BIT;
    usb3_wr32(&dev->ssic_regs->sctl[0], temp);

    do {
        uint32_t result = usb3_rd32(&dev->core_global_regs->gusb3rmmictl[0]);
        if (((result & DWC_RMMICTL_MPHY_STATE_BITS) >>
             DWC_RMMICTL_MPHY_STATE_SHIFT) != DWC_MPHY_STATE_HIBERN8) {
            break;
        }

        usb3_udelay(1);
        usec -= 1;
    } while (usec > 0);

    if (!usec) {
        USB3_ERROR("%s: cfg done timed out\n", __func__);
        return -1;
    }

    return 0;
}

static int dwc_usb3_handle_ssic_event(dwc_usb3_device_t *dev)
{
    int retval = -1;
    uint32_t sevt = usb3_rd32(&dev->ssic_regs->sevt[0]);
    uint32_t temp = sevt;
    USB3_DEBUG("%s: SSIC Event 0x%08x\n", __func__, sevt);

    sevt &= (DWC_SEVT_ROM_INIT_CMPLT_BIT |
        DWC_SEVT_LACC_CMPLT_BIT |
        DWC_SEVT_RCMD_RES_RCVD_BIT |
        DWC_SEVT_RCMD_RES_SENT_BIT |
        DWC_SEVT_MPHY_ST_CHNG_BIT |
        DWC_SEVT_OK_STRT_RRAP_BIT |
        DWC_SEVT_RRAP_ERROR_BIT);

    usb3_wr32(&dev->ssic_regs->sevt[0], sevt);

    sevt = temp;

    if (sevt & DWC_SEVT_MPHY_ST_CHNG_BIT) {
        uint32_t rmmictl = usb3_rd32(&dev->core_global_regs->gusb3rmmictl[0]);
        if (((rmmictl & DWC_RMMICTL_MPHY_STATE_BITS) >> DWC_RMMICTL_MPHY_STATE_SHIFT) ==
            DWC_MPHY_STATE_HIBERN8) {
            ssic_cfg_done(dev);
        }
    }

    if (sevt & DWC_SEVT_RCMD_RES_RCVD_BIT) {
        uint8_t rdata = (sevt & DWC_SEVT_RDATA_RCVD_BITS) >> DWC_SEVT_RDATA_RCVD_SHIFT;
        uint8_t rladdr = (sevt & DWC_SEVT_RLADDR_RCVD_BITS) >> DWC_SEVT_RLADDR_RCVD_SHIFT;
        uint8_t ruaddr = (sevt & DWC_SEVT_RUADDR_RCVD_BITS) >> DWC_SEVT_RUADDR_RCVD_SHIFT;
        int read = !!(sevt & DWC_SEVT_READ_RCVD_BIT);

        USB3_DEBUG("rdata=0x%02x, rladdr=0x%02x, ruaddr=0x%02x, read=%d\n",
               rdata, rladdr, ruaddr, read);

        if (ruaddr <= 0x3) {
            if (read)
                USB3_ERROR("Read not handled\n");
            else
                USB3_ERROR("Write not handled\n");
        } else if (ruaddr == 0x4) {
            /* DSP_DISCONNECT */
            if (rladdr == 0x0) {
                USB3_ERROR("DSP_DISCONNECT not handled\n");
            /* CONFIGURE_FOR_HS */
            } else if (rladdr == 0x1) {
                USB3_DEBUG("CONFIGURE_FOR_HS\n");
                ssic_rrap_response(dev, !read, rladdr, ruaddr, 0x0);
                ssic_write_attr(dev, 0x21, 0x2);
                ssic_write_attr(dev, 0xa1, 0x2);
                retval = 0;
            /* BURST_CLOSURE */
            } else if (rladdr == 0x2) {
                USB3_DEBUG("BURST_CLOSURE\n");
                ssic_rrap_response(dev, !read, rladdr, ruaddr, 0x0);
                ssic_cfg_done(dev);
            /* DISABLE_SCRAMBLING */
            } else if (rladdr == 0x3) {
                USB3_ERROR("DISABLE_SCRAMBLING not handled\n");
            /* DISABLE_STALL_IN_U0 */
            } else if (rladdr == 0x4) {
                USB3_ERROR("DISABLE_STALL_IN_U0 not handled\n");
            /* TEST_MODE */
            } else if (rladdr == 0xff) {
                USB3_ERROR("DISABLE_TEST_MODE not handled\n");
            } else {
                USB3_ERROR("UNKNOWN\n");
            }
        } else if (ruaddr == 0x5) {
            USB3_ERROR("UNKNOWN\n");
        } else if (ruaddr == 0x6) {
            USB3_ERROR("UNKNOWN\n");
        } else {
            USB3_ERROR("UNKNOWN\n");
        }
    }

    return retval;
}

#endif

