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
#include "cmsis_nvic.h"
#include "hal_cmu.h"
#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "pmu.h"
#include "dwc_usb3_intf.h"
#include "dwc_usb3_core.h"
#include "dwc_usb3_gadget.h"
#include "pciephy.h"

static struct ASR_PUPHY_T * const usb3_phy = (struct ASR_PUPHY_T *)USB3_PHY_BASE;
static struct DWC3_CORE_GLB_T * const usb3_core_glb = (struct DWC3_CORE_GLB_T *)DWC3_CORE_BASE;
static struct DWC3_DEV_GLB_T * const usb3_dev_glb = (struct DWC3_DEV_GLB_T *)DWC3_DEV_BASE;

#define _____DEVICE_STATE______
int dwc_usb3_configured(void)
{
    return USB3_STATE_CONFIGURED == dwc_usb3_gadget_get_dev_state();
}

int dwc_usb3_suspended(void)
{
    return DWC_HIBER_SLEEPING == g_usb3_dev.hibernate;
}

void dwc_usb3_dump_glb_reg(void)
{
    dwc_usb3_dump_core_registers(&g_usb3_dev);
    dwc_usb3_dump_dev_registers(&g_usb3_dev.pcd);
}

#define _____EP_OPERATION______
//overwriten by specific user
WEAK usb_ep_t *dwc_usb3_get_usb_ep(uint8_t index)
{
    return NULL;
}

void dwc_usb3_stall_ep(uint8_t ep_id)
{
    usb_ep_t *usb_ep = dwc_usb3_get_usb_ep(ep_id);
    dwc_usb3_pcd_t *pcd = dwc_usb3_gadget_get_pcd();
    dwc_usb3_pcd_ep_t *pcd_ep = dwc_usb3_get_pcd_ep(usb_ep);

    dwc_usb3_pcd_ep_set_stall(pcd, pcd_ep);
}

void dwc_usb3_unstall_ep(uint8_t ep_id)
{
    usb_ep_t *usb_ep = dwc_usb3_get_usb_ep(ep_id);
    dwc_usb3_pcd_t *pcd = dwc_usb3_gadget_get_pcd();
    dwc_usb3_pcd_ep_t *pcd_ep = dwc_usb3_get_pcd_ep(usb_ep);

    dwc_usb3_pcd_ep_clear_stall(pcd, pcd_ep);
}

void dwc_usb3_stop_ep(uint8_t ep_id)
{
    usb_ep_t *usb_ep = dwc_usb3_get_usb_ep(ep_id);
    dwc_usb3_pcd_t *pcd = dwc_usb3_gadget_get_pcd();
    dwc_usb3_pcd_ep_t *pcd_ep = dwc_usb3_get_pcd_ep(usb_ep);
    dwc_usb3_pcd_req_t *pcd_req = dwc_usb3_gadget_get_request(pcd, pcd_ep);
    if (!pcd_req) {
        USB3_DEBUG("dwc_usb3_gadget_get_request nullptr!");
        return;
    }
    dwc_acquire_spinlock(&g_usb3_dev, &g_usb3_dev.pcd.lock);
    dwc_usb3_ep_dequeue(pcd, usb_ep, &pcd_req->usb_req);
    dwc_release_spinlock(&g_usb3_dev, &g_usb3_dev.pcd.lock);
    USB3_DEBUG("terminates reqs on ep[%u]! ", ep_id);
}

//usb request enqueue or requeue
int dwc_usb3_requeue(usb_ep_t *ep, usb_request_t *req)
{
    dwc_usb3_pcd_t *pcd = dwc_usb3_gadget_get_pcd();
    dwc_acquire_spinlock(&g_usb3_dev, &g_usb3_dev.pcd.lock);
    int ret = dwc_usb3_ep_enqueue(pcd, ep, req);
    dwc_release_spinlock(&g_usb3_dev, &g_usb3_dev.pcd.lock);
    return ret;
}

#define ____USB3_INIT______
/*
 * Hook to override the default Phy configuration in dwc_usb3_pcd_device_init()
 * with a HAPS-specific one
 */
static void haps_phy_config_hook(struct dwc_usb3_device *dev, int soft_reset,
                 int restore)
{
    dwc_usb3_core_global_regs_t __iomem *global_regs =
                        dev->core_global_regs;
    uint32_t temp;
    TRACE(0, "%s : phytype:0x%x", __FUNCTION__, dev->core_params->phy);
    switch (dev->core_params->phy) {
    case 3:        // 16-bit UTMI+ SNPS Phy
        temp = usb3_rd32(&global_regs->gusb2phycfg[0]);
        temp &= ~DWC_USB2PHYCFG_USB_TRD_TIM_BITS;
        temp |= DWC_USB2PHYCFG_16B_PHY_IF_BIT;
        temp |= 5 << DWC_USB2PHYCFG_USB_TRD_TIM_SHIFT;
        usb3_wr32(&global_regs->gusb2phycfg[0], temp);
        break;
    case 2:        // 8-bit UTMI+ / ULPI TI or SNPS Phy
    case 1:        // old 8-bit UTMI+ SNPS Phy
        temp = usb3_rd32(&global_regs->gusb2phycfg[0]);
        temp &= ~DWC_USB2PHYCFG_USB_TRD_TIM_BITS;
        temp &= ~DWC_USB2PHYCFG_16B_PHY_IF_BIT;
        temp |= 9 << DWC_USB2PHYCFG_USB_TRD_TIM_SHIFT;
        usb3_wr32(&global_regs->gusb2phycfg[0], temp);
        break;
    default:    // RocketIO Phy
        if (dev->core_params->usb2mode == 0) {
            /* Set rx-eq, differential swing */
            usb3_wr32((volatile uint32_t __iomem *)
                 (dev->base + dev->gasket_ofs + 8), 0x41);
#ifdef LECROY
            /* Rx-detect for LeCroy */
            usb3_wr32((volatile uint32_t __iomem *)
                 (dev->base + dev->gasket_ofs + 4), 0x200);
#else
            usb3_wr32((volatile uint32_t __iomem *)
                 (dev->base + dev->gasket_ofs + 4), 0);
#endif
        }
    }
}

//get the link state, detail in databook Table 5-26
int dwc_usb3_ltssm_status(void)
{
    uint8_t status = -1;
    uint32_t reg_val = usb3_core_glb->LTSSM;
    uint32_t link_state = (reg_val & (0x03c00000)) >> 22;//bit[25:22] LTDB Link State
    uint32_t sub_link_state = (reg_val & (0x003c0000)) >> 18;//bit[21:18] LTDB sub state

    switch (link_state) {
    case DWC_LINK_STATE_RX_DET:
        status = RX_DETECT;
        break;
    case DWC_LINK_STATE_POLL:
        if (sub_link_state == DWC_SUB_STATE_POLL_RXEQ) {
            status = POLLING;
        }
        break;
    case DWC_LINK_STATE_U0:
        status = U0;
        break;
    default:
        status = -1;
        break;
    }
    return status;
}

int usb3_ltssm_status_check(void)
{
    uint32_t link_status = 0;
    uint16_t try_cnt = 0;
    TRACE(0," ----usb3_polling_check----\n");

    while (try_cnt++ < 10000) {//50ms for now
        link_status = dwc_usb3_ltssm_status();

        switch (link_status) {
        //POLL_RXEQ
        case POLLING:
            pcie_usb3_polling_rxeq();
            TRACE(0," -------Enter Polling! -------  try_cnt:%u", try_cnt);
            return 0;
        //warmreset ,rx detection
        case RX_DETECT:
            pcie_usb3_rxdet_active();
            break;
        case U0:
            TRACE(0," -------Enter U0! -------");
            return 0;
        default:
            break;
        }

        usb3_udelay(50);
    }
    return -1;
}

//usb3.0 controller config + digital phy config
static void dwc_usb3phy_config(void)
{
    //POWER DOWN  2005 vbus no encap
    usb3_phy->POWER = ASR_PUPHY_POWER_UP;

    usb3_core_glb->CTL = 0x0011200a;
    usb3_core_glb->PIPECTL[0] = 0x010e0002;
    usb3_dev_glb->CFG = DWC_SPEED_SS_PHY_125MHZ_OR_250MHZ;
    usb3_dev_glb->CTL = DWC_DCTL_RUN_STOP_BIT;
    usb3_dev_glb->EVTEN = DWC_DEVTEN_CONNDONE_BIT;

    usb3_phy->MODE_CFG = (ASR_PUPHY_DYNAMIC_LOCK | ASR_PUPHY_STRONG_LOCK |
        ASR_PUPHY_LFPS_RX_FLITER | ASR_PUPHY_CDET_DOUBLE_LOCK |
        ASR_PUPHY_ONESZEROS_NUM(0x4) | ASR_PUPHY_LFPS_TPERIOD(0x1) |
        ASR_PUPHY_SSMODE_DELAY(0x1) | ASR_PUPHY_EBUF_RMID_POS(0x5) |
        ASR_PUPHY_EBUF_WMID_POS(0x5) | ASR_PUPHY_CDET_LOCK_NUM_MASK);

    usb3_phy->CLK_CFG = (ASR_PUPHY_RX_CLK_EN | ASR_PUPHY_TX_CLK_EN |
        ASR_PUPHY_PCLK_EN | ASR_PUPHY_PIPE_PCLK_EN |
        ASR_PUPHY_REFCLK_FREQ_24M | ASR_PUPHY_PHY_INIT_DONE);

    usb3_msleep(5);

    //POWER UP  2005 vbus no encap
    usb3_phy->POWER = ASR_PUPHY_POWER_DN;
}

/** Driver options struct, default values are defined here */
dwc_usb3_core_params_t usb3ss_module_params = {
    .burst = 1,
    .newcore = 0,
    .phy = 2,
    .wakeup = 0,
    .pwrctl = 0,//3 if support u1/u2
    .lpmctl = 1,
    .phyctl = 1,
    .usb2mode = 0,
    .hibernate = 0,
    .hiberdisc = 1,
    .clkgatingen = 0,
    .ssdisquirk = 0,
    .nobos = 0,
    .loop = 0,
    .nump = 16,
    .newcsr = 0,
    .rxfsz = 0,
    .txfsz = { 0, },
    .txfsz_cnt = 0,
};

/**
* This routine initializes the driver
* This routine must be called in a context that allows <strong>dwc_msleep()
* </strong> to be used, because that function is called while waiting for the
* core to come out of reset.
*/
int dwc_usb3_driver_init(uint32_t controller_addr, int soft_init)
{
    dwc_usb3_device_t *usb3_dev = &g_usb3_dev;
    uint32_t addr_ofs = DWC_USB3_OFFSET;
    int retval;
    USB3_DEBUG("dwc_usb3_driver_init, soft_init:%d", soft_init);
    memset(usb3_dev, 0, sizeof(*usb3_dev));
    dwc_init_spinlock(usb3_dev, &usb3_dev->pcd.lock);
    usb3_dev->base = (volatile uint8_t __iomem *)(long)controller_addr;

    /*
     * Checks that this device is really a dwc_usb3 controller. Also saves
     * the SNPSID register value in usb3_dev->snpsid for later use by the
     * PCD.
     */
    retval = dwc_usb3_pcd_check_snpsid(usb3_dev, addr_ofs);
    if (retval) {
        USB3_ERROR("bad value for SNPSID!\n");
        goto fail;
    }

    if (usb3ss_module_params.newcore && usb3_dev->snpsid < 0x5533109a)
        usb3_dev->snpsid = 0x5533109a;

    retval = dwc_usb3_gadget_ep0_init(usb3_dev);
    if (retval) {
        USB3_ERROR("EP0 initialization failed!\n");
        goto fail;
    }
    /*
     * Add our hook to override the default Phy register setup
     */
    usb3_dev->phy_config_hook = haps_phy_config_hook;

    /*
     * Initialize the dwc_usb3 core
     */
    retval = dwc_usb3_pcd_common_init(usb3_dev, usb3_dev->base + addr_ofs,
                      &usb3ss_module_params);
    if (retval) {
        USB3_ERROR("CIL initialization failed!\n");
        goto fail;
    }

    usb3_dev->cmn_initialized = 1;

    /*
     * Initialize the Function Driver interface
     */
    retval = dwc_usb3_gadget_init(usb3_dev);
    if (retval) {
        USB3_ERROR("gadget initialization failed!\n");
        goto fail;
    }

    usb3_dev->gadget_initialized = 1;

    /*
     * Initialize the PCD
     */
    retval = dwc_usb3_pcd_init(usb3_dev, soft_init);
    if (retval) {
        USB3_ERROR("PCD initialization failed!\n");
        goto fail;
    }

    usb3_dev->pcd_initialized = 1;
    usb3_dev->cmn_irq_installed = 1;
    return retval;

fail:
    dwc_usb3_driver_remove();
    return -1;
}

static int dwc_usb3_device_init(void)
{
    int ret = 0;
    //analog phy config
    pcie_usb3phy_open();
    //digital phy&controller config
    dwc_usb3phy_config();
    //analog phy auto calibrate
    pcie_usb3_auto_calibrate();

    ret = dwc_usb3_driver_init(USB3_BASE, 0);
    if (ret) {
        USB3_ERROR("dwc_usb3_driver_init failed! ret:0x%x", ret);
    }
    //wait linktraining finished and enter polling
    ret = usb3_ltssm_status_check();
    if (ret) {
        USB3_ERROR("usb3_polling_check timeout! ret:%d", ret);
    }

    return ret;
}

/**
 * This routine de-initializes the driver
 */
void dwc_usb3_driver_remove(void)
{
    dwc_usb3_device_t *usb3_dev = &g_usb3_dev;
    uint32_t *event_buf;
    dwc_dma_t event_buf_dma;
    USB3_DEBUG("dwc_usb3_driver_remove()");
    UNUSE(event_buf_dma);
    if (usb3_dev->cmn_irq_installed) {
        usb3_dev->cmn_irq_installed = 0;
    }

    if (usb3_dev->pcd_initialized) {
        usb3_dev->pcd_initialized = 0;
        dwc_usb3_pcd_remove(usb3_dev);
    }

    if (usb3_dev->gadget_initialized) {
        usb3_dev->gadget_initialized = 0;
        dwc_usb3_gadget_remove(usb3_dev);
    }

    if (usb3_dev->cmn_initialized) {
        usb3_dev->cmn_initialized = 0;
        dwc_usb3_pcd_common_remove(usb3_dev);
    }

    event_buf = usb3_dev->event_buf[0];
    event_buf_dma = usb3_dev->event_buf_dma[0];
    if (event_buf) {
        dwc_usb3_dis_flush_eventbuf_intr(usb3_dev, 0);
        usb3_dev->event_buf[0] = NULL;
    }

    if (usb3_dev->sysfs_initialized)
        usb3_dev->sysfs_initialized = 0;
    return;
}

/*
 * This routine is the top level interrupt handler for the Common
 * (Core and Device) interrupts
 */
static void dwc_usb3_irq_handler(void)
{
    dwc_acquire_spinlock(&g_usb3_dev, &g_usb3_dev.pcd.lock);
    dwc_usb3_irq(&g_usb3_dev);
    dwc_release_spinlock(&g_usb3_dev, &g_usb3_dev.pcd.lock);
    return;
}

static void enable_usb3_irq(void)
{
    NVIC_SetVector(USB3_IRQn, (uint32_t)dwc_usb3_irq_handler);
#ifdef USB_ISO
    NVIC_SetPriority(USB3_IRQn, IRQ_PRIORITY_HIGH);
#else
    NVIC_SetPriority(USB3_IRQn, IRQ_PRIORITY_NORMAL);
#endif
    NVIC_ClearPendingIRQ(USB3_IRQn);
    NVIC_EnableIRQ(USB3_IRQn);
}

int dwc_usb3_open(const struct DWC_USB3_CALLBACKS *c)
{
    if (dwc_usb3_gadget_callback_reg(c))
        return 1;

    if (dwc_usb3_gadget_get_dev_state() != USB3_STATE_UNCONNECTED) {
        return 2;
    }

    pmu_usb_config(PMU_USB_CONFIG_TYPE_DEVICE);
    hal_cmu_usb3_clock_enable();

    dwc_usb3_device_init();
    //check polling after init
    enable_usb3_irq();

    return 0;
}

int dwc_usb3_reopen(const struct DWC_USB3_CALLBACKS *c)
{
    if (dwc_usb3_gadget_callback_reg(c))
        return 1;

    if (dwc_usb3_gadget_get_dev_state() != USB3_STATE_UNCONNECTED) {
        return 2;
    }
    //dwc_sysfreq_req(DWC_SYSFREQ_USER_USB, USB_SYS_FREQ);
    //dwc_usb_recv_ep0 TODO !

    dwc_usb3_driver_init(USB3_BASE, 1);
    USB3_DEBUG("LTSSM:0x%x", usb3_rd32(&usb3_core_glb->LTSSM));
    // function software configuration shuld be done after this
    enable_usb3_irq();
    dwc_usb3_dump_glb_reg();
    return 0;
}

void dwc_usb3_close(void)
{
//TODO
}

void dwc_usb3_detect_disconn(void)
{
    // NOTE:
    // PHY detects the disconnection event by DP/DN voltage level change.
    // But DP/DN voltages are provided by vusb ldo inside chip, which has nothing
    // to do with VBUS. That is why USB controller cannot generate the disconnection
    // interrupt.
    // Meanwhile VBUS detection or charger detection can help to generate USB
    // disconnection event via this function.

   //TODO:  if (device_state != ATTACHED && callbacks.state_change) {
   //     callbacks.state_change(DWC_USB_EVENT_DISCONNECT, 0);
   // }
}

int dwc_usb3_remote_wakeup(int signal)
{
    return 0;
}

void dwc_usb3_lpm_sleep_enable(void)
{
}

void dwc_usb3_lpm_sleep_disable(void)
{
}

int dwc_usb3_irq_run(void)
{
    if (dwc_usb3_configured()) {
        return 1;
    }

    dwc_usb3_irq_handler();
    return 0;
}

