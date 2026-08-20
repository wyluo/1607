#ifndef _DWC_USB3_INTF_H_
#define _DWC_USB3_INTF_H_

#include "dwc_usb3_pcd.h"

struct DWC_USB3_CALLBACKS;

#define RX_DETECT    0
#define POLLING      1
#define U0           2

int dwc_usb3_open(const struct DWC_USB3_CALLBACKS *c);

int dwc_usb3_reopen(const struct DWC_USB3_CALLBACKS *c);

void dwc_usb3_close(void);

int dwc_usb3_driver_init(uint32_t controller_addr, int soft_init);

void dwc_usb3_driver_remove(void);

void dwc_usb3_stop_ep(uint8_t index);

int dwc_usb3_requeue(usb_ep_t *ep, usb_request_t *req);

int dwc_usb3_configured(void);

int dwc_usb3_irq_run(void);

int dwc_usb3_ltssm_status(void);

void dwc_usb3_dump_glb_reg(void);

#endif

