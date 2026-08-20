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

#ifndef _DWC_USB3_CORE_H_
#define _DWC_USB3_CORE_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file
 * This file contains the interface to the Core Interface Layer.
 */

#define DWC_ENDXFER_FORCE       1
#define DWC_ENDXFER_NODELAY     2

#define dwc_usb3_is_hwo(desc)    ((desc)->control & DWC_DSCCTL_HWO_BIT)
#define dwc_usb3_is_ioc(desc)    ((desc)->control & DWC_DSCCTL_IOC_BIT)

#define dwc_usb3_get_xfercnt(desc)                \
    ((desc)->status >> DWC_DSCSTS_XFRCNT_SHIFT &        \
     DWC_DSCSTS_XFRCNT_BITS >> DWC_DSCSTS_XFRCNT_SHIFT)

#define dwc_usb3_get_xfersts(desc)                \
    ((desc)->status >> DWC_DSCSTS_TRBRSP_SHIFT &        \
     DWC_DSCSTS_TRBRSP_BITS >> DWC_DSCSTS_TRBRSP_SHIFT)

#define dwc_usb3_get_xfersofn(desc)                \
    ((desc)->control >> DWC_DSCCTL_STRMID_SOFN_SHIFT &    \
     DWC_DSCCTL_STRMID_SOFN_BITS >> DWC_DSCCTL_STRMID_SOFN_SHIFT)

#define dwc_usb3_get_eventsofn(event)                \
    ((event) >> DWC_DEPEVT_ISOC_UFRAME_NUM_SHIFT &    \
     DWC_DEPEVT_ISOC_UFRAME_NUM_BITS >> DWC_DEPEVT_ISOC_UFRAME_NUM_SHIFT)


/** @addtogroup init_api_grp Initialization API Routines
 *
 * These routines handle initialization of the CIL and PCD driver components
 * and the dwc_usb3 controller.
 */
/** @{ */
int dwc_usb3_pcd_check_snpsid(dwc_usb3_device_t *dev, uint32_t addr_ofs);
int dwc_usb3_pcd_common_init(dwc_usb3_device_t *dev,
                    volatile uint8_t __iomem *base,
                    dwc_usb3_core_params_t *core_params);
void dwc_usb3_pcd_common_remove(dwc_usb3_device_t *dev);
void dwc_usb3_pcd_device_init(dwc_usb3_device_t *dev, int soft_reset,
                     int restore);
void dwc_usb3_pcd_device_remove(dwc_usb3_device_t *dev);
/** @} */

/** @addtogroup misc_api_grp */
/** @{ */
int dwc_usb3_pcd_get_link_state(dwc_usb3_pcd_t *pcd);
void dwc_usb3_pcd_set_link_state(dwc_usb3_pcd_t *pcd, int state);
void dwc_usb3_pcd_remote_wake(dwc_usb3_pcd_t *pcd, int function);
void dwc_usb3_pcd_do_test_mode(unsigned long data);
void dwc_usb3_ena_usb3_phy_suspend(dwc_usb3_pcd_t *pcd);
void dwc_usb3_dis_usb3_phy_suspend(dwc_usb3_pcd_t *pcd);
void dwc_usb3_ena_usb2_suspend(dwc_usb3_pcd_t *pcd);
void dwc_usb3_dis_usb2_suspend(dwc_usb3_pcd_t *pcd);
void dwc_usb3_ena_usb2_phy_suspend(dwc_usb3_pcd_t *pcd);
void dwc_usb3_dis_usb2_phy_suspend(dwc_usb3_pcd_t *pcd);
/** @} */

/* Peripheral CIL Routines
 *
 * The following routines support managing the dwc_usb3 controller in
 * peripheral mode.
 */
void dwc_usb3_fill_desc(dwc_usb3_dma_desc_t *desc, dwc_dma_t dma_addr,
                   uint32_t dma_len, uint32_t stream, uint32_t type,
                   uint32_t ctrlbits, int own);
void dwc_usb3_start_desc_chain(dwc_usb3_dma_desc_t *desc);
void dwc_usb3_end_desc_chain(dwc_usb3_dma_desc_t *desc);
void dwc_usb3_enable_desc(dwc_usb3_dma_desc_t *desc);
void dwc_usb3_disable_desc(dwc_usb3_dma_desc_t *desc);
int dwc_usb3_xmit_fn_remote_wake(dwc_usb3_pcd_t *pcd, uint32_t intf);
int dwc_usb3_xmit_ltm(dwc_usb3_pcd_t *pcd, uint32_t value);
int dwc_usb3_xmit_host_role_request(dwc_usb3_pcd_t *pcd, uint32_t param);
int dwc_usb3_set_scratchpad_buf_array(dwc_usb3_pcd_t *pcd,
                         dwc_dma_t dma_addr);
int dwc_usb3_flush_fifo(dwc_usb3_pcd_t *pcd, uint32_t fifo_sel);
int dwc_usb3_dep_cfg(dwc_usb3_pcd_t *pcd,
                dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                uint32_t depcfg0, uint32_t depcfg1,
                uint32_t depcfg2);
int dwc_usb3_dep_xfercfg(dwc_usb3_pcd_t *pcd,
                dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                uint32_t depstrmcfg);
uint32_t dwc_usb3_dep_getepstate(dwc_usb3_pcd_t *pcd,
                   dwc_usb3_dev_ep_regs_t __iomem *ep_reg);
int dwc_usb3_dep_sstall(dwc_usb3_pcd_t *pcd,
                   dwc_usb3_dev_ep_regs_t __iomem *ep_reg);
int dwc_usb3_dep_cstall(dwc_usb3_pcd_t *pcd,
                   dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                   int clr_pend);
int dwc_usb3_dep_startxfer(dwc_usb3_pcd_t *pcd,
                  dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                  dwc_dma_t dma_addr, uint32_t stream_or_uf);
int dwc_usb3_dep_updatexfer(dwc_usb3_pcd_t *pcd,
                   dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                   uint32_t tri);
int dwc_usb3_dep_endxfer(dwc_usb3_pcd_t *pcd,
                dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                uint32_t tri, int flags, void *condition);

#ifdef DWC3_STAR_9000463548_WORKAROUND
int dwc_usb3_dep_endxfer_nowait(dwc_usb3_pcd_t *pcd,
                       dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                       uint32_t tri, int flags);
int dwc_usb3_dep_wait_endxfer(dwc_usb3_pcd_t *pcd,
                     dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                     void *condition);
#endif
int dwc_usb3_dep_startnewcfg(dwc_usb3_pcd_t *pcd,
                    dwc_usb3_dev_ep_regs_t __iomem *ep_reg,
                    uint32_t rsrcidx);
int dwc_usb3_core_enable_ep(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep);
int dwc_usb3_core_disable_ep(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep);
int dwc_usb3_get_device_speed(dwc_usb3_pcd_t *pcd);
int dwc_usb3_get_frame(dwc_usb3_pcd_t *pcd);
void dwc_usb3_set_address(dwc_usb3_pcd_t *pcd, int addr);
void dwc_usb3_ena_usb2_suspend(dwc_usb3_pcd_t *pcd);
void dwc_usb3_dis_usb2_suspend(dwc_usb3_pcd_t *pcd);
void dwc_usb3_accept_u1(dwc_usb3_pcd_t *pcd);
void dwc_usb3_accept_u2(dwc_usb3_pcd_t *pcd);
void dwc_usb3_enable_u1(dwc_usb3_pcd_t *pcd);
void dwc_usb3_enable_u2(dwc_usb3_pcd_t *pcd);
void dwc_usb3_disable_u1(dwc_usb3_pcd_t *pcd);
void dwc_usb3_disable_u2(dwc_usb3_pcd_t *pcd);
int dwc_usb3_u1_enabled(dwc_usb3_pcd_t *pcd);
int dwc_usb3_u2_enabled(dwc_usb3_pcd_t *pcd);
void dwc_usb3_clr_eps_enabled(dwc_usb3_pcd_t *pcd);

/* Common CIL Routines
 */
void dwc_usb3_dump_dbgregs(dwc_usb3_device_t *dev);
void dwc_usb3_dump_core_registers(dwc_usb3_device_t *dev);
void dwc_usb3_dump_dev_registers(dwc_usb3_pcd_t *pcd);
int dwc_usb3_dump_epcmd_regs(dwc_usb3_pcd_t *pcd,
            uint32_t ep_no, uint8_t is_in);

void dwc_usb3_set_tx_fifo_size(dwc_usb3_device_t *dev, int *sz);
void dwc_usb3_set_rx_fifo_size(dwc_usb3_device_t *dev, int size);
void dwc_usb3_init_eventbuf(dwc_usb3_device_t *dev, int bufno,
                   uint32_t *addr, int size, dwc_dma_t dma_addr);
void dwc_usb3_dis_flush_eventbuf_intr(dwc_usb3_device_t *dev, int bufno);
void dwc_usb3_enable_common_interrupts(dwc_usb3_device_t *dev);
void dwc_usb3_enable_device_interrupts(dwc_usb3_device_t *dev);
int dwc_usb3_handle_event(dwc_usb3_device_t *dev);
int dwc_usb3_irq(dwc_usb3_device_t *dev);

/**
 * This routine returns the current operating mode, host or device.
 *
 * @return 0 - Device Mode, 1 - Host Mode
 */
static __inline uint32_t dwc_usb3_mode(dwc_usb3_device_t *dev)
{
    return usb3_rd32(&dev->core_global_regs->gsts) & 0x1;
}

/**
 * This routine returns true if the current operating mode is Device.
 *
 * @return 1 - Device mode, 0 - Not Device mode
 */
static __inline int dwc_usb3_is_device_mode(dwc_usb3_device_t *dev)
{
    return dwc_usb3_mode(dev) != DWC_GSTS_HOST_MODE;
}

/**
 * This routine returns true if the current operating mode is Host.
 *
 * @return 1 - Host mode, 0 - Not Host mode
 */
static __inline int dwc_usb3_is_host_mode(dwc_usb3_device_t *dev)
{
    return dwc_usb3_mode(dev) == DWC_GSTS_HOST_MODE;
}

#ifdef __cplusplus
}
#endif

#endif /* _DWC_USB3_CORE_H_ */

