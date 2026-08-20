#ifndef __USBCDC_SERIAL_H__
#define __USBCDC_SERIAL_H__

#include "usb_cdc.h"

void usb_cdc_serial_init( void );

int usb_cdc_serial_recv( uint8_t *buf, uint32_t size );

#endif