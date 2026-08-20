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
#include "dwc_usb3_pcd.h"
#include "dwc_usb3_core.h"
#include "dwc_usb3_gadget.h"

#define  ___ALLOCATE_DMA_MEMORY___
 /*** The following data structures must be in coherent DMA capable memory.
  *** All memory in the simulation environment is such, and physical address
  *** == virtual address, so we can just allocate these statically.
  ***/

 /** Event buffer */
 static uint32_t            g_event_buf[DWC_EVENT_BUF_SIZE];

 /** EP0 SETUP packet buffer */
 static char                g_ep0_setup_pkt[8];

 /** Data packet buffer used to return data for GET_STATUS and
  *  GET_DESCRIPTOR requests, up to 512 bytes in length
  */
 static char                g_ep0_status_buf[DWC_STATUS_BUF_SIZE];

 /** DMA descriptor (TRB) for EP0 SETUP packets */
 static UALIGNED16 dwc_usb3_dma_desc_t    g_ep0_setup_desc;

 /** DMA descriptor (TRB) for EP0 Data Out and Status Out phases */
 static UALIGNED16 dwc_usb3_dma_desc_t    g_ep0_out_desc;

 /** DMA descriptor (TRB) for EP0 Data In and Status In phases */
 static UALIGNED16 dwc_usb3_dma_desc_t    g_ep0_in_desc;

 /** @{ */
 /** DMA descriptor (TRB) pools for non-EP0 EPs */
 UALIGNED16 dwc_usb3_dma_desc_t    g_out_trb_pool[DWC_MAX_EPS - 1][DWC_NUM_ISOC_TRBS + 1];
 UALIGNED16 dwc_usb3_dma_desc_t    g_in_trb_pool[DWC_MAX_EPS - 1][DWC_NUM_ISOC_TRBS + 1];
 /** @} */

 /** @{ */
 /** Scratchpad buffers for hibernation support */
 static char                g_hiber_scratchpad[15][64];
 static struct dwc_hiber_scratchpad_array g_hiber_scratchpad_array;
 /** @} */

#define  __USB3_DEVICE_INFO_BUFFER__

 /** Driver context struct */
 dwc_usb3_device_t            g_usb3_dev;

 /** Endpoint context structs */
 static dwc_usb3_pcd_ep_t     g_ep0;
 static dwc_usb3_pcd_ep_t     g_out_ep[DWC_MAX_EPS - 1];
 static dwc_usb3_pcd_ep_t     g_in_ep[DWC_MAX_EPS - 1];

 /** EP0 PCD request */
 static dwc_usb3_pcd_req_t    g_ep0_req;

 /** PCD request pool */
 dwc_usb3_pcd_req_t           g_pcd_req[32];
 uint32_t                     g_pcd_req_bm;

 static struct DWC_USB3_CALLBACKS callbacks;

/******************************************************************************
 * Function Driver notification routines
 *
 * These routines receive notifications from the PCD when certain events occur
 * which the Function Driver may need to be aware of.
 *
 * These routines *must* have the exact names and parameters shown here,
 * because they are part of the API between the PCD and the Function Driver.
 ******************************************************************************/

/**
 * This routine receives Connect notifications from the PCD
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param speed Speed of the connection (as defined in usb.h).
 * @return      0 for success, else negative error code.
 */
int dwc_usb3_gadget_connect(dwc_usb3_pcd_t *pcd, int speed)
{
    USB3_DEBUG("%s()", __func__);
    return callbacks.connect(pcd->usb3_dev, speed);
}

/**
 * This routine receives Disconnect notifications from the PCD
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @return      0 for success, else negative error code.
 */
int dwc_usb3_gadget_disconnect(dwc_usb3_pcd_t *pcd)
{
    USB3_DEBUG("%s()", __func__);
    callbacks.disconnect(pcd->usb3_dev);
    return 0;
}

/**
 * This routine receives Suspend notifications from the PCD
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @return      0 for success, else negative error code.
 */
int dwc_usb3_gadget_suspend(dwc_usb3_pcd_t *pcd)
{
    USB3_DEBUG("%s()", __func__);
    return 0;
}

/**
 * This routine receives Resume notifications from the PCD
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @return      0 for success, else negative error code.
 */
int dwc_usb3_gadget_resume(dwc_usb3_pcd_t *pcd)
{
    USB3_DEBUG("%s()", __func__);
    return 0;
}

/**
 * This routine handles Get Descriptor requests.
 */
static int dwc_usb3_gadget_get_descriptor(dwc_usb3_pcd_t *pcd, usb_device_request_t *ctrl)
{
    uint8_t desc_type = UGETW(ctrl->wValue) >> 8;
    uint8_t desc_idx = UGETW(ctrl->wValue);
    uint16_t max = UGETW(ctrl->wLength);
    char *buf = pcd->ep0_status_buf;
    uint8_t *desc = NULL;
    uint16_t len = 0;

//    USB3_PRINT( "GADGET_GET_DESCRIPTOR: ReqType: %02x, Req:%02x Type:%u,idx%u",
//               ctrl->bmRequestType, ctrl->bRequest, desc_type, desc_idx);

    switch (desc_type) {
    case UDESC_DEVICE:
        if (desc_idx)
            return -DWC_E_NOT_SUPPORTED;

        if (callbacks.get_dev_desc) {
            desc = callbacks.get_dev_desc(pcd->speed, &len);
            if (desc && len > 0) {
                memcpy(buf, desc, len);
                USB3_PRINT( "GET_DEVICE_DESCRIPTOR");
                break;
            }
            return -DWC_E_NOT_SUPPORTED;
        }
        break;

    case UDESC_CONFIG:
        if (desc_idx)
            return -DWC_E_NOT_SUPPORTED;

        if (callbacks.get_config_desc) {
            desc = callbacks.get_config_desc(pcd->speed, &len);
            if (desc && len > 0) {
                memcpy(buf, desc, len);
                //USB3_PRINT( "GET_CONFIG_DESCRIPTOR");
                break;
            }
            return -DWC_E_NOT_SUPPORTED;
        }
        break;

    case UDESC_STRING:
        if (callbacks.get_string_desc) {
            desc = callbacks.get_string_desc(desc_idx, &len);
            if (desc && len > 0) {
                memcpy(buf, desc, len);
                //USB3_PRINT( "GET_STRING_DESCRIPTOR");
                break;
            }
            return -DWC_E_NOT_SUPPORTED;
        }
        break;

    case UDESC_DEVICE_QUALIFIER:
        if (desc_idx || pcd->speed == USB_SPEED_SUPER)
            return -DWC_E_NOT_SUPPORTED;

        if (callbacks.get_qualifier_desc) {
            desc = callbacks.get_qualifier_desc(pcd->speed, &len);
            if (desc && len > 0) {
                memcpy(buf, desc, len);
                //USB3_PRINT( "GET_QUALIFIER_DESCRIPTOR");
                break;
            }
            return -DWC_E_NOT_SUPPORTED;
        }
        break;

    case UDESC_OTHER_SPEED_CONFIGURATION:
        if (desc_idx || pcd->speed == USB_SPEED_SUPER)
            return -DWC_E_NOT_SUPPORTED;

         if (callbacks.get_othercfg_desc) {
            desc = callbacks.get_othercfg_desc(pcd->speed, &len);
            if (desc && len > 0) {
                memcpy(buf, desc, len);
                //USB3_PRINT( "GET_OTHER_SPEED_DESCRIPTOR");
                break;
            }
            return -DWC_E_NOT_SUPPORTED;
        }
        break;

    default:
        return -DWC_E_NOT_SUPPORTED;
    }

    if (buf == NULL || len == 0) {
        USB3_ERROR("desc info is NULL! desc_type: %u,desc_idx:%u",
            desc_type, desc_idx);
        return -DWC_E_NOT_SUPPORTED;
    }

    //USB3_DEBUG("Desc data len:%d, max:%u", len, max);
    pcd->ep0state = EP0_IN_DATA_PHASE;
    pcd->ep0_req->dwc_req.length = len < max ? len : max;
    pcd->ep0_status_pending = 1;
    pcd->ep0_req->dwc_req.buf[0] = pcd->ep0_status_buf;
    pcd->ep0_req->dwc_req.bufdma[0] = pcd->ep0_status_buf_dma;
    pcd->ep0_req->dwc_req.actual = 0;
    dwc_usb3_pcd_ep0_start_transfer(pcd, pcd->ep0_req);
    //USB3_DEBUG( "DESC START TRANSFER");
    return 0;
}

/**
 * This routine receives Setup request notifications from the PCD
 *
 * @param pcd   Programming view of dwc_usb3 peripheral controller.
 * @param ctrl  Pointer to the Setup packet for the request.
 * @return      0 for success, else negative error code.
 */
int dwc_usb3_gadget_setup(dwc_usb3_pcd_t *pcd, usb_device_request_t *ctrl)
{
    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)pcd);

//------Non-Standard handling-----
    if ((UT_GET_TYPE(ctrl->bmRequestType)) != UT_STANDARD) {
        return callbacks.setup(pcd, ctrl);
    }
/* @todo NGS: Handle bad setup packet? */

// --- Standard Request handling ---
    switch (ctrl->bRequest) {
    case UR_SET_FEATURE:
    case UR_SET_INTERFACE:
    case UR_GET_INTERFACE:
    case UR_SET_CONFIG:
    case UR_GET_CONFIG:
    case UR_SYNCH_FRAME:
        return callbacks.setup(pcd, ctrl);

    case UR_GET_DESCRIPTOR:
        return dwc_usb3_gadget_get_descriptor(pcd, ctrl);

    default:
        /* Call the Function Driver setup routines */
        return callbacks.setup(pcd, ctrl);
    }

    return 0;
}

/**
 * This routine receives Transfer Complete notifications from the PCD
 *
 * @param pcd           Programming view of dwc_usb3 peripheral controller.
 * @param pcd_ep        PCD EP for the transfer.
 * @param pcd_req       PCD request for the transfer.
 * @param status        Transfer status, 0 for success else negative error code.
 * @return              0 for success, else negative error code.
 */
int dwc_usb3_gadget_complete(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep,
                 dwc_usb3_pcd_req_t *pcd_req, int status)
{
    usb_ep_t        *usb_ep = &pcd_ep->usb_ep;
    usb_request_t   *usb_req = &pcd_req->usb_req;
    uint32_t        actual = pcd_req->dwc_req.actual;

    //USB3_DEBUG("%s(%lx) started:%d", __func__, (unsigned long)pcd_ep ,pcd_ep->dwc_ep.xfer_started);

    /* Remove the request from the queue */
    DWC_CIRCLEQ_REMOVE_INIT(&pcd_ep->dwc_ep.queue, pcd_req, entry);

    usb_req->status = status;
    usb_req->actual = actual;

    if (usb_req->complete) {
        dwc_release_spinlock(pcd->usb3_dev, &pcd->lock);
        usb_req->complete(usb_ep, usb_req);
        dwc_acquire_spinlock(pcd->usb3_dev, &pcd->lock);
    }

    if (pcd->request_pending > 0)
        --pcd->request_pending;
    return 0;
}

void dwc_usb3_gadget_nrdy_handle(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep)
{
}

/******************************************************************************
 * control transfer data stage complete, call this routine to free IN transcation
 * buffer or to use/memcpy OUT transcation data
*/
int dwc_usb3_gadget_ep0_complete(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep,
                 dwc_usb3_pcd_req_t *pcd_req)
{
    usb_request_t   *usb_req = &pcd_req->usb_req;
    usb_ep_t        *usb_ep = &pcd_ep->usb_ep;
//    USB3_DEBUG("%s(%lx)", __func__, (unsigned long)pcd_ep);
    USB3_ERROR_CONDITION(usb_req == NULL, " usb_req nullptr!");
    USB3_ERROR_CONDITION(usb_ep == NULL, " usb_ep nullptr!");
    if (usb_req->complete) {
        dwc_release_spinlock(pcd->usb3_dev, &pcd->lock);
        usb_req->complete(usb_ep, usb_req);
        dwc_acquire_spinlock(pcd->usb3_dev, &pcd->lock);
    }
    return 0;
}

/******************************************************************************
 * Function Driver callback routines
 *
 * The PCD calls these routines when it needs something from the Function
 * Driver.
 *
 * These routines *must* have the exact names and parameters shown here,
 * because they are part of the API between the PCD and the Function Driver.
 ******************************************************************************/

/**
 * This routine allocates coherent DMA memory. It is used by the PCD to
 * allocate memory for TRBs. The block of memory returned must have a start
 * address aligned to a 16-byte boundary.
 *
 * This routine may be called from interrupt context, so it must be able to
 * allocate coherent DMA memory in that context. One strategy would be to
 * preallocate a block of memory at initialization time, and hand out chunks
 * from that block in this routine.
 *
 * @param pcd_ep        PCD EP that memory block will be associated with.
 * @param size          Size of memory block to allocate, in bytes.
 * @param mem_dma_ret   Physical address of allocated memory block is returned
 *                      through this pointer.
 * @return              Address of allocated memory block, or NULL if allocation
 *                      fails.
 */
void *dwc_usb3_gadget_alloc_dma(dwc_usb3_pcd_ep_t *pcd_ep, int size, dwc_dma_t *mem_dma_ret)
{
    void        *mem;
    dwc_dma_t    mem_dma;

    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)pcd_ep);

    if (!pcd_ep->dwc_ep.num) {
        USB3_ERROR("USB epnum is 0 for pcd_ep!");
        return NULL;
    }

    if (pcd_ep->dwc_ep.is_in)
        mem = (void *)&g_in_trb_pool[pcd_ep->dwc_ep.num - 1];
    else
        mem = (void *)&g_out_trb_pool[pcd_ep->dwc_ep.num - 1];

    mem_dma = (dwc_dma_t)mem;
    *mem_dma_ret = mem_dma;

    return mem;
}

/**
 * This routine frees DMA memory allocated by dwc_usb3_gadget_alloc_dma().
 *
 * @param pcd_ep        PCD EP that memory block is associated with.
 * @param size          Size of memory block to free, in bytes.
 * @param mem           Address of memory block.
 * @param mem_dma       Physical address of memory block.
 */
void dwc_usb3_gadget_free_dma(dwc_usb3_pcd_ep_t *pcd_ep, int size, void *mem, dwc_dma_t mem_dma)
{
    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)pcd_ep);
}

/**
 * This routine returns the PCD request corresponding to the current transfer
 * request for an endpoint. The current transfer request is the first request
 * submitted that has not been completed yet.
 *
 * @param pcd           Programming view of dwc_usb3 peripheral controller.
 * @param pcd_ep        PCD EP to operate on.
 * @return              Pointer to PCD request, or NULL if no request available.
 */
dwc_usb3_pcd_req_t *dwc_usb3_gadget_get_request(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep)
{
    dwc_usb3_pcd_req_t *pcd_req;

    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)pcd_ep);

    /* Check for a pending request */
    if (DWC_CIRCLEQ_EMPTY(&pcd_ep->dwc_ep.queue)) {
        //USB3_DEBUG("ep->dwc_ep.queue empty");
        return NULL;
    }

    pcd_req = DWC_CIRCLEQ_FIRST(&pcd_ep->dwc_ep.queue);
    return pcd_req;
}

/**
 * This routine checks to see if there is another transfer request waiting
 * on an endpoint that has not been started yet. If so then that transfer is
 * started.
 *
 * @param pcd           Programming view of dwc_usb3 peripheral controller.
 * @param pcd_ep        PCD EP to operate on.
 */
void dwc_usb3_gadget_start_next_request(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep)
{
    dwc_usb3_pcd_req_t *pcd_req = NULL;

    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)pcd_ep);

    if (DWC_CIRCLEQ_EMPTY(&pcd_ep->dwc_ep.queue)) {
//        USB3_DEBUG("start_next EP%d-%s: queue empty started:%u",
//               pcd_ep->dwc_ep.num, pcd_ep->dwc_ep.is_in ? "IN" : "OUT", pcd_ep->dwc_ep.xfer_started);
        return;
    }

    DWC_CIRCLEQ_FOREACH(pcd_req, &pcd_ep->dwc_ep.queue, entry) {
        if (!(pcd_req->dwc_req.flags & DWC_PCD_REQ_STARTED)) {
//            USB3_DEBUG("start_next EP%d-%s: OK",
//                   pcd_ep->dwc_ep.num, pcd_ep->dwc_ep.is_in ? "IN" : "OUT");

            /* Setup and start the transfer */
            dwc_usb3_pcd_fill_trbs(pcd, pcd_ep, pcd_req);
            dwc_usb3_pcd_ep_start_transfer(pcd, pcd_ep, pcd_req, 0);
            return;
        }
    }

//    USB3_DEBUG("start_next EP%d-%s: all req active",
//           pcd_ep->dwc_ep.num, pcd_ep->dwc_ep.is_in ? "IN" : "OUT");
}

/**
 * Start an Isoc EP running at the proper interval, after receiving the initial
 * XferNrdy event.
 *
 * @param pcd           Programming view of dwc_usb3 peripheral controller.
 * @param pcd_ep        EP to operate on.
 * @param event         Event data containing the XferNrdy microframe.
 */
void dwc_usb3_gadget_isoc_ep_start(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep, uint32_t event)
{
    dwc_usb3_pcd_req_t *pcd_req = NULL;

    //USB3_DEBUG("%s(%lx,%x)", __func__, (unsigned long)pcd_ep, event);
    //USB3_DEBUG("%s(%08x)", __func__, event);

    if (DWC_CIRCLEQ_EMPTY(&pcd_ep->dwc_ep.queue)) {
        USB3_DEBUG("%s(%lx), ep->dwc_ep.queue empty",
               __func__, (unsigned long)pcd_ep);
        return;
    }

    if (pcd_ep->dwc_ep.desc_avail <= 0) {
        USB3_DEBUG("EP%d-%s: no TRB avail",
               pcd_ep->dwc_ep.num, pcd_ep->dwc_ep.is_in ? "IN" : "OUT");
        return;
    }

    /* If need to restart after hibernation, handle that and return */
    if (dwc_usb3_pcd_isoc_ep_hiber_restart(pcd, pcd_ep))
        return;

    /*
     * Start the next queued transfer at the target uFrame
     */

    DWC_CIRCLEQ_FOREACH(pcd_req, &pcd_ep->dwc_ep.queue, entry) {
        if (pcd_req->dwc_req.flags & DWC_PCD_REQ_STARTED)
            pcd_req = NULL;
        else
            break;
    }

    //USB3_DEBUG("req=%lx", (unsigned long)pcd_req);
    if (!pcd_req) {
        USB3_DEBUG("EP%d-%s: no requests to start",
               pcd_ep->dwc_ep.num, pcd_ep->dwc_ep.is_in ? "IN" : "OUT");
        return;
    }

    dwc_usb3_pcd_fill_trbs(pcd, pcd_ep, pcd_req);
    dwc_usb3_pcd_ep_start_transfer(pcd, pcd_ep, pcd_req, event);

    /*
     * Now start any remaining queued transfers
     */

    while (pcd_req != DWC_CIRCLEQ_LAST(&pcd_ep->dwc_ep.queue)) {
        pcd_req = DWC_CIRCLEQ_NEXT(pcd_req, entry);
        if (!(pcd_req->dwc_req.flags & DWC_PCD_REQ_STARTED)) {
            dwc_usb3_pcd_fill_trbs(pcd, pcd_ep, pcd_req);
            dwc_usb3_pcd_ep_start_transfer(pcd, pcd_ep, pcd_req, 0);
        }
    }
}

/**
 * This routine terminates all requests which are pending on an endpoint.
 *
 * @param pcd           Programming view of dwc_usb3 peripheral controller.
 * @param pcd_ep        EP to operate on.
 */
void dwc_usb3_gadget_request_nuke(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep)
{
    dwc_usb3_pcd_req_t *pcd_req;

    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)pcd_ep);
    pcd_ep->dwc_ep.stopped = 1;

    while (!DWC_CIRCLEQ_EMPTY(&pcd_ep->dwc_ep.queue)) {
        pcd_req = DWC_CIRCLEQ_FIRST(&pcd_ep->dwc_ep.queue);
        dwc_usb3_pcd_request_done(pcd, pcd_ep, pcd_req, -DWC_E_SHUTDOWN);
    }

    if (pcd_ep != pcd->ep0)
        pcd_ep->dwc_ep.hiber_desc_idx = 0;
}

/**
 * This routine marks all pending requests for an EP as not started.
 *
 * @param pcd           Programming view of dwc_usb3 peripheral controller.
 * @param pcd_ep        EP to operate on.
 */
void dwc_usb3_gadget_set_ep_not_started(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep)
{
    dwc_usb3_pcd_req_t *pcd_req;
    USB3_DEBUG("%s(%lx)", __func__, (unsigned long)pcd_ep);

    DWC_CIRCLEQ_FOREACH(pcd_req, &pcd_ep->dwc_ep.queue, entry) {
        if (pcd_req->dwc_req.flags & DWC_PCD_REQ_STARTED)
            pcd_req->dwc_req.flags &= ~DWC_PCD_REQ_STARTED;
    }
}

/******************************************************************************
 * Function Driver user-defined routines
 *
 * These routines are completely user-defined, and can implement whatever is
 * required for the application's Function Driver.
 *
 * The example code here implements a simple interface which allows external
 * code to implement the application's Function Driver by calling these
 * routines.
 ******************************************************************************/
/**
 * This routine enables a USB endpoint
 *
 * @param usb3_dev      Programming view of dwc_usb3 device.
 * @param epdesc        USB endpoint descriptor for the EP.
 * @param epcomp        USB SS endpoint companion descriptor for the EP.
 * @return              Pointer to USB EP context, or NULL on failure.
 */
usb_ep_t *dwc_usb3_ep_enable(dwc_usb3_pcd_t *pcd,
            const void *epdesc, const void *epcomp, int recover)
{
    const usb_endpoint_descriptor_t            *ep_desc = epdesc;
    const ss_endpoint_companion_descriptor_t   *ep_comp = epcomp;
    dwc_usb3_pcd_ep_t                *pcd_ep;
    dwc_usb3_dma_desc_t              *desc;
    dwc_dma_t                        desc_dma;
    usb_ep_t                         *usb_ep;
    int         ep_num, ep_dir, ep_type;
    int         link, num_trbs, retval;

    //USB3_DEBUG("%s()", __func__);

    ep_num = UE_GET_ADDR(ep_desc->bEndpointAddress);
    ep_dir = UE_GET_DIR(ep_desc->bEndpointAddress);
    ep_type = UE_GET_XFERTYPE(ep_desc->bmAttributes);
    link = 0;

    if (ep_num < 1 || ep_num >= DWC_MAX_EPS)
        return NULL;

    if (ep_dir == UE_DIR_IN)
        pcd_ep = pcd->in_ep[ep_num - 1];
    else
        pcd_ep = pcd->out_ep[ep_num - 1];
    usb_ep = &pcd_ep->usb_ep;

    /* Allocate the number of TRBs based on EP type */
    switch (ep_type) {
    case UE_INTERRUPT:
        num_trbs = DWC_NUM_INTR_TRBS;
        break;
    case UE_ISOCHRONOUS:
        num_trbs = DWC_NUM_ISOC_TRBS;
        link = 1;
        break;
    default:
        num_trbs = DWC_NUM_BULK_TRBS;
        break;
    }

//    USB3_DEBUG("ep%d-%s=%lx phys=%d pcd_ep=%lx", ep_num,
//           ep_dir == UE_DIR_IN ? "IN" : "OUT", (unsigned long)usb_ep,
//           pcd_ep->dwc_ep.phys, (unsigned long)pcd_ep);

    /* Set the TRB allocation for this EP */
    desc = dwc_usb3_pcd_trb_alloc(pcd_ep, num_trbs, ep_type, ep_desc->bInterval - 1,
                      link, &desc_dma);
    if (!desc)
        return NULL;

    /* Call the PCD API routine to enable the endpoint */
    retval = dwc_usb3_pcd_ep_enable(pcd, pcd_ep, ep_desc, ep_comp, recover);
    if (retval) {
        dwc_usb3_pcd_trb_free(pcd_ep);
        return NULL;
    }

    usb_ep->maxpacket = UGETW(ep_desc->wMaxPacketSize);
    usb_ep->desc = epdesc;

    return usb_ep;
}

/**
 * This routine disables a USB endpoint
 *
 * @param usb3_dev      Programming view of dwc_usb3 device.
 * @param usb_ep        USB EP to disable.
 * @return              0 for success, else negative error code.
 */
int dwc_usb3_ep_disable(dwc_usb3_pcd_t *pcd, usb_ep_t *usb_ep)
{
    dwc_usb3_pcd_ep_t    *pcd_ep;
    int            retval;

    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)usb_ep);
    pcd_ep = dwc_usb3_get_pcd_ep(usb_ep);

    /* Call the PCD API routine to disable the endpoint */
    retval = dwc_usb3_pcd_ep_disable(pcd, pcd_ep);

    dwc_usb3_pcd_trb_free(pcd_ep);

    return retval;
}

/**
 * This routine allocates a USB request object to use with the specified USB
 * endpoint. The contents of a USB request are defined by the Function Driver,
 * and are opaque to the PCD. The USB request is embedded inside of an enclosing
 * PCD request object (see the definition of struct dwc_usb3_pcd_req in pcd.h).
 * One request object is needed for each transfer that is submitted to the PCD.
 *
 * @param usb3_dev      Programming view of dwc_usb3 device.
 * @param usb_ep        USB EP for the request.
 */
 //request max =13, request per ep = 13/epnum
usb_request_t *dwc_usb3_alloc_request(usb_ep_t *usb_ep)
{
    dwc_usb3_pcd_req_t  *pcd_req;
    unsigned int        req_idx;

    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)usb_ep);

    for (req_idx = 0; req_idx < 32; req_idx++) {
        if (g_pcd_req_bm & (1 << req_idx)) {
            g_pcd_req_bm &= ~(1 << req_idx);
            pcd_req = &g_pcd_req[req_idx];
            memset(pcd_req, 0, sizeof(*pcd_req));
            pcd_req->usb_req.dma = DWC_DMA_ADDR_INVALID;
            return &pcd_req->usb_req;
        }
    }

    return NULL;
}

/**
 * This routine frees a USB request object
 *
 * @param usb3_dev      Programming view of dwc_usb3 device.
 * @param usb_ep        USB EP for the request.
 * @param usb_req       USB request to be freed.
 */
void dwc_usb3_free_request(usb_ep_t *usb_ep, usb_request_t *usb_req)
{
    dwc_usb3_pcd_req_t  *pcd_req = dwc_usb3_get_pcd_req(usb_req);
    unsigned int        req_idx = pcd_req - &g_pcd_req[0];

    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)usb_req);

    if (req_idx >= 32) {
        USB3_ERROR("Bad request index %u", req_idx);
        return;
    }

    g_pcd_req_bm |= 1 << req_idx;
}

/**
 * This routine submits a transfer request for a USB endpoint. The example code
 * maintains a queue of requests for each endpoint, so that the application can
 * start another transfer on the same endpoint without having to wait for the
 * first transfer to complete.
 * WARNING: this routine need to be called in dev_lock!!!
 * @param usb3_dev      Programming view of dwc_usb3 device.
 * @param usb_ep        USB EP for the transfer.
 * @param usb_req       USB request for the transfer.
 * @return              0 for success, else negative error code.
 */
int dwc_usb3_ep_enqueue(dwc_usb3_pcd_t *pcd, usb_ep_t *usb_ep, usb_request_t *usb_req)
{
    dwc_usb3_pcd_ep_t    *pcd_ep = dwc_usb3_get_pcd_ep(usb_ep);
    dwc_usb3_pcd_req_t   *pcd_req = dwc_usb3_get_pcd_req(usb_req);
    int            retval = 0, req_flags = 0;
    USB3_ERROR_CONDITION(pcd==NULL, "pcd==NULL!");
    USB3_ERROR_CONDITION(pcd_ep==NULL, "pcd_ep==NULL!");
    USB3_WARN_CONDITION(pcd->request_pending > 12, " warning! req_pending > 12!");
    //USB3_DEBUG("%s(%lx)", __func__, (unsigned long)usb_ep);

    usb_req->status = -DWC_E_IN_PROGRESS;
    usb_req->actual = 0;

    if (usb_req->zero)
        req_flags |= DWC_PCD_REQ_ZERO;

    pcd_req->dwc_req.buf[0] = usb_req->buf;
    pcd_req->dwc_req.bufdma[0] = usb_req->dma;
    pcd_req->dwc_req.buflen[0] = usb_req->length;
    pcd_req->dwc_req.numbuf = 1;
    pcd_req->dwc_req.length = usb_req->length;
    pcd_req->dwc_req.actual = 0;
    pcd_req->dwc_req.stream = usb_req->stream_id;
    pcd_req->dwc_req.flags = req_flags;

    DWC_CIRCLEQ_INIT_ENTRY(pcd_req, entry);
#if 1
    if (!DWC_CIRCLEQ_EMPTY(&pcd_ep->dwc_ep.queue)) {// not empty queue the request
        /* If queue is not empty, and this is not an Isoc transfer, then
         * don't submit the transfer. But we still queue the request so
         * it can be submitted later.
         */
//        USB3_DEBUG("q !empty, pend %d, stop %d, avail %d, start %d",
//               pcd->request_pending, pcd_ep->dwc_ep.stopped,
//               pcd_ep->dwc_ep.desc_avail, pcd_ep->dwc_ep.xfer_started);

        if (!pcd_ep->dwc_ep.stopped && pcd_ep->dwc_ep.type == UE_ISOCHRONOUS &&
            pcd_ep->dwc_ep.desc_avail > 0 && pcd_ep->dwc_ep.xfer_started)
            goto do_start;
    } else
#endif
    if (pcd_ep->dwc_ep.stopped || (pcd_ep != pcd->ep0 && pcd_ep->dwc_ep.desc_avail <= 0) ||
        (pcd_ep->dwc_ep.type == UE_ISOCHRONOUS && !pcd_ep->dwc_ep.xfer_started)) {
        /* If EP is stopped, or there is no TRB available, or this
         * is an Isoc transfer and the EP is not started, then don't
         * submit the transfer. But we still queue the request so it
         * can be submitted later.
         */
//        USB3_DEBUG(
//               " q empty, pend %d, stop %d, avail %d, start %d",
//               pcd->request_pending, pcd_ep->dwc_ep.stopped,
//               pcd_ep->dwc_ep.desc_avail, pcd_ep->dwc_ep.xfer_started);
    } else {
//        USB3_DEBUG(" q empty, pend %d, stop %d, avail %d, start %d",
//               pcd->request_pending, pcd_ep->dwc_ep.stopped,
//               pcd_ep->dwc_ep.desc_avail, pcd_ep->dwc_ep.xfer_started);
do_start:
        /* Call the PCD API routine to set up the request TRBs */
        dwc_usb3_pcd_fill_trbs(pcd, pcd_ep, pcd_req);

        /* Call the PCD API routine to submit the transfer request */
        retval = dwc_usb3_pcd_ep_submit_req(pcd, pcd_ep, pcd_req, req_flags);
    }
    if (!retval) {
        DWC_CIRCLEQ_INSERT_TAIL(&pcd_ep->dwc_ep.queue, pcd_req, entry);
        ++pcd->request_pending;
    }

    /* dwc_usb3_pcd_ep_submit_req() can return positive values for
     * Control transfers, don't propagate those from this function
     */
    return retval < 0 ? retval : 0;
}

/**
 * This routine cancels a transfer request for a USB endpoint. This is only
 * needed in exceptional cases, a normal transfer completion does not require
 * this.
 *
 * @param usb3_dev      Programming view of dwc_usb3 device.
 * @param usb_ep        USB EP for the transfer.
 * @param usb_req       USB request for the transfer.
 * @return              0 for success, else negative error code.
 */
int dwc_usb3_ep_dequeue(dwc_usb3_pcd_t *pcd, usb_ep_t *usb_ep, usb_request_t *usb_req)
{
    dwc_usb3_pcd_ep_t *pcd_ep = dwc_usb3_get_pcd_ep(usb_ep);
    dwc_usb3_pcd_req_t *pcd_req;

    USB3_DEBUG("%s(%lx)", __func__, (unsigned long)usb_ep);

    if (dwc_usb3_pcd_ep_num(pcd_ep) != 0 && !pcd_ep->dwc_ep.usb_ep_desc) {
        USB3_WARN( "%s, bad pcd_ep", __func__);
        return -DWC_E_INVALID;
    }

    /* Make sure it's actually queued on this EP */
    DWC_CIRCLEQ_FOREACH(pcd_req, &pcd_ep->dwc_ep.queue, entry) {
        if (&pcd_req->usb_req == usb_req)
            break;
    }

    if (!pcd_req) {
        USB3_WARN( "%s, no request in queue", __func__);
        return 0;
    }

    /* Call the PCD API routine to cancel the transfer request */
    dwc_usb3_pcd_ep_cancel_req(pcd, pcd_ep, pcd_req, usb_req->stream_id);

    return 0;
}

static uint8_t is_usb3_callback_valid(const struct DWC_USB3_CALLBACKS *c)
{
     if (c == NULL) {
        USB3_WARN( "%s: callback set is nullptr!", __func__);
        return 1;
    }
    if (c->get_dev_desc == NULL ||
        c->get_config_desc == NULL ||
        c->get_string_desc == NULL ||
        c->get_qualifier_desc == NULL ||
        c->get_othercfg_desc == NULL ||
        c->setup == NULL) {
        USB3_WARN( "%s: one or more callbacks are nullptr!", __func__);
        return 2;
    }
    return 0;
}

int dwc_usb3_gadget_callback_reg(const struct DWC_USB3_CALLBACKS *c)
{
    if (is_usb3_callback_valid(c))
        return 1;
    //register callback
    memcpy(&callbacks, c, sizeof(callbacks));
    return 0;
}

/**
 * Function Driver initialization routine
 *
 * @param usb3_dev      Programming view of dwc_usb3 device.
 * @return              0 for success, else negative error code.
 */
int dwc_usb3_gadget_init(dwc_usb3_device_t *usb3_dev)
{
    dwc_usb3_pcd_t       *pcd = &usb3_dev->pcd;
    dwc_usb3_pcd_ep_t    *ep;
    int            i;
    int retval;

    USB3_DEBUG("%s()", __func__);

    ep = pcd->ep0;
    ep->dwc_ep.num = 0;
    DWC_CIRCLEQ_INIT(&ep->dwc_ep.queue);

    for (i = 0; i < pcd->num_out_eps; i++) {
        ep = pcd->out_ep[i];
        ep->dwc_ep.num = i + 1;
        DWC_CIRCLEQ_INIT(&ep->dwc_ep.queue);
    }

    for (i = 0; i < pcd->num_in_eps; i++) {
        ep = pcd->in_ep[i];
        ep->dwc_ep.num = i + 1;
        DWC_CIRCLEQ_INIT(&ep->dwc_ep.queue);
    }

    /*
     * Initialize the Function Driver
     */
    retval = callbacks.init(usb3_dev);
    if (retval) {
        USB3_ERROR(" function initialization failed!");
        dwc_usb3_gadget_remove(usb3_dev);
    }

    return retval;
}

/**
 * Function Driver removal routine
 *
 * @param usb3_dev      Programming view of dwc_usb3 device.
 */
void dwc_usb3_gadget_remove(dwc_usb3_device_t *usb3_dev)
{
    USB3_DEBUG("%s()", __func__);
    callbacks.disconnect(usb3_dev);
}

int dwc_usb3_gadget_ep0_init(dwc_usb3_device_t *usb3_dev)
{
    if (!usb3_dev)
        return 1;
    uint8_t i;
    /*
     * Up to 32 Event Buffers are supported by the hardware, but we only
     * use 1
     */
    usb3_dev->event_buf[0] = g_event_buf;
    usb3_dev->event_buf_dma[0] = (dwc_dma_t)g_event_buf;

    /*
     * "allocate" all the data structures that must be in DMA memory
     */
    usb3_dev->pcd.ep0_setup_desc = &g_ep0_setup_desc;
    usb3_dev->pcd.ep0_setup_desc_dma = (dwc_dma_t)&g_ep0_setup_desc;
    usb3_dev->pcd.ep0_out_desc = &g_ep0_out_desc;
    usb3_dev->pcd.ep0_out_desc_dma = (dwc_dma_t)&g_ep0_out_desc;
    usb3_dev->pcd.ep0_in_desc = &g_ep0_in_desc;
    usb3_dev->pcd.ep0_in_desc_dma = (dwc_dma_t)&g_ep0_in_desc;
    usb3_dev->pcd.ep0_status_buf = g_ep0_status_buf;
    usb3_dev->pcd.ep0_status_buf_dma = (dwc_dma_t)g_ep0_status_buf;
    usb3_dev->pcd.ep0_setup_pkt = (union dwc_setup_pkt *)g_ep0_setup_pkt;
    usb3_dev->pcd.ep0_setup_pkt_dma = (dwc_dma_t)g_ep0_setup_pkt;

    for (i = 0; i < 15; i++) {
        g_hiber_scratchpad_array.dma_addr[i] = (u64)(long)&g_hiber_scratchpad[i];
        usb3_dev->pcd.hiber_scratchpad[i] = &g_hiber_scratchpad[i];
    }

    usb3_dev->pcd.hiber_scratchpad_array = &g_hiber_scratchpad_array;
    usb3_dev->pcd.hiber_scratchpad_array_dma = (dwc_dma_t)&g_hiber_scratchpad_array;

    /*
     * Now "allocate" the remaining data structures
     */
    usb3_dev->pcd.ep0_req = &g_ep0_req;
    usb3_dev->pcd.ep0 = &g_ep0;
    for (i = 0; i < DWC_MAX_EPS - 1; i++) {
        usb3_dev->pcd.out_ep[i] = &g_out_ep[i];
        usb3_dev->pcd.in_ep[i] = &g_in_ep[i];
    }

    g_pcd_req_bm = 0xffffffff;
    return 0;
}

