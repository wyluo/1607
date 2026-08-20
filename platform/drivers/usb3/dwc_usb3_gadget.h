#ifndef _DWC_USB3_GADGET_H_
#define _DWC_USB3_GADGET_H_

typedef uint8_t *(*DWC_USB3_GET_DESCRIPTOR_CALLBACK)(uint8_t, uint16_t *);
typedef int (*DWC_USB3_SETUPRECV_CALLBACK)(dwc_usb3_pcd_t *, usb_device_request_t *);
typedef int (*DWC_USB3_CONNECT_CALLBACK)(dwc_usb3_device_t *, uint8_t);
typedef int (*DWC_USB3_DISCONNECT_CALLBACK)(dwc_usb3_device_t *);
typedef void (*DWC_USB3_RESET_CALLBACK)(dwc_usb3_device_t *);
typedef int (*DWC_USB3_INIT_CALLBACK)(dwc_usb3_device_t *);
typedef void (*DWC_USB3_REMOVE_CALLBACK)(dwc_usb3_device_t *);
typedef void (*DWC_USB3_NRDY_CALLBACK)(usb_ep_t *,usb_request_t *);
typedef void (*DWC_USB3_CMPL_CALLBACK)(usb_ep_t *,usb_request_t *);

struct DWC_USB3_CALLBACKS {
    DWC_USB3_GET_DESCRIPTOR_CALLBACK get_dev_desc;
    DWC_USB3_GET_DESCRIPTOR_CALLBACK get_config_desc;
    DWC_USB3_GET_DESCRIPTOR_CALLBACK get_string_desc;
    DWC_USB3_GET_DESCRIPTOR_CALLBACK get_qualifier_desc;
    DWC_USB3_GET_DESCRIPTOR_CALLBACK get_othercfg_desc;
    DWC_USB3_SETUPRECV_CALLBACK setup;
    DWC_USB3_CONNECT_CALLBACK connect;
    DWC_USB3_DISCONNECT_CALLBACK disconnect;
    DWC_USB3_RESET_CALLBACK reset;
    DWC_USB3_INIT_CALLBACK init;
    DWC_USB3_REMOVE_CALLBACK remove;
    DWC_USB3_NRDY_CALLBACK nrdy;
};

/** @addtogroup gadget_notif_grp Function Driver notification routines
 *
 * These routines receive notifications from the PCD when certain events occur
 * which the Function Driver may need to be aware of.
 */
int dwc_usb3_gadget_connect(dwc_usb3_pcd_t *pcd, int speed);
int dwc_usb3_gadget_disconnect(dwc_usb3_pcd_t *pcd);
int dwc_usb3_gadget_suspend(dwc_usb3_pcd_t *pcd);
int dwc_usb3_gadget_resume(dwc_usb3_pcd_t *pcd);
int dwc_usb3_gadget_setup(dwc_usb3_pcd_t *pcd, usb_device_request_t *ctrl);
int dwc_usb3_gadget_complete(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *ep,
                    dwc_usb3_pcd_req_t *pcd_req, int status);
void dwc_usb3_gadget_do_setup(dwc_usb3_pcd_t *pcd);
void dwc_usb3_gadget_nrdy_handle(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep);

/** @addtogroup gadget_callbk_grp Function Driver callback routines
 *
 * The PCD calls these routines when it needs something from the Function
 * Driver.
 */
void *dwc_usb3_gadget_alloc_dma(dwc_usb3_pcd_ep_t *ep, int size,
                       dwc_dma_t *mem_dma_ret);
void dwc_usb3_gadget_free_dma(dwc_usb3_pcd_ep_t *ep, int size, void *mem,
                     dwc_dma_t mem_dma);
dwc_usb3_pcd_req_t *dwc_usb3_gadget_get_request(dwc_usb3_pcd_t *pcd,
                               dwc_usb3_pcd_ep_t *ep);
void dwc_usb3_gadget_start_next_request(dwc_usb3_pcd_t *pcd,
                           dwc_usb3_pcd_ep_t *ep);
void dwc_usb3_gadget_isoc_ep_start(dwc_usb3_pcd_t *pcd,
                      dwc_usb3_pcd_ep_t *ep, uint32_t event);
void dwc_usb3_gadget_request_nuke(dwc_usb3_pcd_t *pcd,
                     dwc_usb3_pcd_ep_t *ep);
void dwc_usb3_gadget_set_ep_not_started(dwc_usb3_pcd_t *pcd,
                           dwc_usb3_pcd_ep_t *ep);
int dwc_usb3_gadget_ep0_complete(dwc_usb3_pcd_t *pcd, dwc_usb3_pcd_ep_t *pcd_ep,
                 dwc_usb3_pcd_req_t *pcd_req);

/** @gadget routines for Function Driver to use
 *
 * The PCD calls these routines when it needs something from the Function
 * Driver.
 */
int dwc_usb3_gadget_init(dwc_usb3_device_t *usb3_dev);
int dwc_usb3_gadget_callback_reg(const struct DWC_USB3_CALLBACKS *c);
int dwc_usb3_gadget_ep0_init(dwc_usb3_device_t *usb3_dev);
void dwc_usb3_gadget_remove(struct dwc_usb3_device *usb3_dev);
int dwc_usb3_ep_enqueue(dwc_usb3_pcd_t *pcd, usb_ep_t *usb_ep, usb_request_t *usb_req);
int dwc_usb3_ep_dequeue(dwc_usb3_pcd_t *pcd, usb_ep_t *usb_ep, usb_request_t *usb_req);
usb_request_t *dwc_usb3_alloc_request( usb_ep_t *usb_ep);
void dwc_usb3_free_request(usb_ep_t *usb_ep, usb_request_t *usb_req);
usb_ep_t *dwc_usb3_ep_enable(dwc_usb3_pcd_t *pcd, const void *epdesc,
                             const void *epcomp, int recover);
int dwc_usb3_ep_disable(dwc_usb3_pcd_t *pcd, usb_ep_t *usb_ep);

extern dwc_usb3_device_t g_usb3_dev;
static inline int dwc_usb3_gadget_get_dev_state(void)
{
    return g_usb3_dev.pcd.state;
}

static inline dwc_usb3_device_t *dwc_usb3_gadget_get_dev(void)
{
    return &g_usb3_dev;
}

static inline dwc_usb3_pcd_t *dwc_usb3_gadget_get_pcd(void)
{
    return &g_usb3_dev.pcd;
}

#endif
