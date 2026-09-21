/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __USB_HOST_CORE_H__
#define __USB_HOST_CORE_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define USB_HOST_MAX_NUM_DESC_ENTRY                         30

/* bmRequestType :D7 Data Phase Transfer Direction  */
#define USB_REQ_DIR_MASK                                    0x80
#define USB_H2D                                             0x00
#define USB_D2H                                             0x80

/* bmRequestType D6..5 Type */
#define USB_REQ_TYPE_STANDARD                               0x00
#define USB_REQ_TYPE_CLASS                                  0x20
#define USB_REQ_TYPE_VENDOR                                 0x40
#define USB_REQ_TYPE_RESERVED                               0x60

/* bmRequestType D4..0 Recipient */
#define USB_REQ_RECIPIENT_DEVICE                            0x00
#define USB_REQ_RECIPIENT_INTERFACE                         0x01
#define USB_REQ_RECIPIENT_ENDPOINT                          0x02
#define USB_REQ_RECIPIENT_OTHER                             0x03

/* Table 9-4. Standard Request Codes  */
/* bRequest , Value */
#define USB_REQ_GET_STATUS                                  0x00
#define USB_REQ_CLEAR_FEATURE                               0x01
#define USB_REQ_SET_FEATURE                                 0x03
#define USB_REQ_SET_ADDRESS                                 0x05
#define USB_REQ_GET_DESCRIPTOR                              0x06
#define USB_REQ_SET_DESCRIPTOR                              0x07
#define USB_REQ_GET_CONFIGURATION                           0x08
#define USB_REQ_SET_CONFIGURATION                           0x09
#define USB_REQ_GET_INTERFACE                               0x0A
#define USB_REQ_SET_INTERFACE                               0x0B
#define USB_REQ_SYNCH_FRAME                                 0x0C

/* Table 9-5. Descriptor Types of USB Specifications */
#define  USB_DESC_TYPE_DEVICE                               0x01
#define  USB_DESC_TYPE_CONFIGURATION                        0x02
#define  USB_DESC_TYPE_STRING                               0x03
#define  USB_DESC_TYPE_INTERFACE                            0x04
#define  USB_DESC_TYPE_ENDPOINT                             0x05
#define  USB_DESC_TYPE_DEVICE_QUALIFIER                     0x06
#define  USB_DESC_TYPE_OTHER_SPEED_CONFIGURATION            0x07
#define  USB_DESC_TYPE_INTERFACE_POWER                      0x08
#define  USB_DESC_TYPE_INTERFACE_ASSOCIATION                0x0B
#define  USB_DESC_TYPE_HID                                  0x21
#define  USB_DESC_TYPE_HID_REPORT                           0x22

/* Descriptor Type and Descriptor Index  */
/* Use the following values when calling the function USBH_GetDescriptor  */
#define USB_DESC_DEVICE                                     ((USB_DESC_TYPE_DEVICE << 8) & 0xFF00)
#define USB_DESC_CONFIGURATION                              ((USB_DESC_TYPE_CONFIGURATION << 8) & 0xFF00)
#define USB_DESC_STRING                                     ((USB_DESC_TYPE_STRING << 8) & 0xFF00)
#define USB_DESC_INTERFACE                                  ((USB_DESC_TYPE_INTERFACE << 8) & 0xFF00)
#define USB_DESC_ENDPOINT                                   ((USB_DESC_TYPE_INTERFACE << 8) & 0xFF00)
#define USB_DESC_DEVICE_QUALIFIER                           ((USB_DESC_TYPE_DEVICE_QUALIFIER << 8) & 0xFF00)
#define USB_DESC_OTHER_SPEED_CONFIGURATION                  ((USB_DESC_TYPE_OTHER_SPEED_CONFIGURATION << 8) & 0xFF00)
#define USB_DESC_INTERFACE_POWER                            ((USB_DESC_TYPE_INTERFACE_POWER << 8) & 0xFF00)
#define USB_DESC_HID_REPORT                                 ((USB_DESC_TYPE_HID_REPORT << 8) & 0xFF00)
#define USB_DESC_HID                                        ((USB_DESC_TYPE_HID << 8) & 0xFF00)

/* Following USB Host status */
#define   USB_HOST_OK                                       0
#define   USB_HOST_FAIL                                     -1
#define   USB_HOST_TIMEOUT                                  -2
#define   USB_HOST_NOT_FIND                                 -3

#define SIGNAL_USB_HOST_GET_DATA                            (0x01 << 10)
#define SIGNAL_USB_HOST_DATA_FULL                           (0x01 << 11)

#define USB_HOST_MAX_NUM_PIPE                               12

//buffer header descriptor Index
#define USB_HOST_BUFFER_HEADER_LEN                          0
#define USB_HOST_BUFFER_HEADER_ERROR                        4
#define USB_HOST_BUFFER_HEADER_PIPE                         5
#define USB_HOST_BUFFER_HEADER_NUM_PACKETS                  6
#define USB_HOST_BUFFER_HEADER_TLEN(x)                      (8 + (x) * 8)
#define USB_HOST_BUFFER_HEADER_PLEN(x)                      (USB_HOST_BUFFER_HEADER_TLEN(x) + 2)
#define USB_HOST_BUFFER_HEADER_DESC_STATUS(x)               (USB_HOST_BUFFER_HEADER_TLEN(x) + 4)

#ifdef USB_SG_DMA

#define USB_HOST_NUM_CTRL_PIPE                              2
#define USB_HOST_NUM_ISO_PIPE                               1
#define USB_HOST_NUM_BULK_PIPE                              0
#define USB_HOST_NUM_INT_PIPE                               0

#define USB_HOST_SG_ISO_XFER_NUM                            2
#define USB_HOST_SG_ISO_PACKETS_NUM                         16
#define USB_HOST_SG_ISO_XFER_QUEUE_NUM                      32
//USB_HOST_BUFFER_HEADER_SIZE Always a multiple of 4
#define USB_HOST_BUFFER_HEADER_SIZE                         (8 + USB_HOST_SG_ISO_PACKETS_NUM * 8)
#else
#define USB_HOST_BUFFER_HEADER_SIZE                         16
#endif

enum USB_HOST_EP_TYPE_T {
    USB_HOST_CTRL = 0,
    USB_HOST_ISO  = 1,
    USB_HOST_BLUK = 2,
    USB_HOST_INT  = 3,
};

enum USB_HOST_BUFFER_STATE_T {
    USB_HOST_BUFFER_STATE_NONE = 0,
    USB_HOST_BUFFER_STATE_BUFFER_FULL,
    USB_HOST_BUFFER_STATE_ERROR
};

/* Following states are used for gState */
enum USB_HOST_STATE_T {
    USB_HOST_IDLE = 0,
    USB_HOST_DEV_DISCONNECTED,
    USB_HOST_DEV_WAIT_FOR_ATTACHMENT,
    USB_HOST_DEV_ATTACHED,
    USB_HOST_ENUMERATION,
    USB_HOST_SET_CONFIGURATION,
    USB_HOST_CLASS,
    USB_HOST_ABORT_STATE,
} ;

enum USB_CLASS_T {
    USB_CLASS_UAC = 0X01,
    USB_CLASS_CDC = 0X02,
    USB_CLASS_UVC = 0X0E,
    USB_CLASS_UNKNOWN = 0XFF,
};

enum USB_HOST_CTRL_T {
    USB_HOST_CTRL_WAKE = 0,
    USB_HOST_CTRL_SLEEP = 1,
};

enum USB_DIRECT_STREAM_ANALYSIS_RESULT {
    USB_DIRECT_STREAM_ANALYSIS_RESULT_BYPASS = 0,
    USB_DIRECT_STREAM_ANALYSIS_RESULT_VALID,
    USB_DIRECT_STREAM_ANALYSIS_RESULT_END,
};

enum USB_USER_ID_T {
    USB_USER_ID_UAC = 0,
    USB_USER_ID_CDC,
    USB_USER_ID_UVC,
    USB_USER_ID_NUM,
};

union USB_HOST_SETUP_T {
    uint8_t d8[8];

    struct {
        uint8_t bmRequestType;
        uint8_t bRequest;
        uint16_t wValue;
        uint16_t wIndex;
        uint16_t wLength;
    } b;
};

struct USB_HOST_BUFFER_T {
    uint8_t *buffer;
    uint32_t size;
    uint32_t cur_size;
    enum USB_HOST_BUFFER_STATE_T state;
};

#pragma pack(1)
struct USB_HOST_DEV_DESC_T {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint16_t bcdUSB;                /* USB Specification Number which device complies too */
    uint8_t bDeviceClass;
    uint8_t bDeviceSubClass;
    uint8_t bDeviceProtocol;
    /* If equal to Zero, each interface specifies its own class
    code if equal to 0xFF, the class code is vendor specified.
    Otherwise field is valid Class Code.*/
    uint8_t bMaxPacketSize;
    uint16_t idVendor;              /* Vendor ID (Assigned by USB Org) */
    uint16_t idProduct;             /* Product ID (Assigned by Manufacturer) */
    uint16_t bcdDevice;             /* Device Release Number */
    uint8_t iManufacturer;          /* Index of Manufacturer String Descriptor */
    uint8_t iProduct;               /* Index of Product String Descriptor */
    uint8_t iSerialNumber;          /* Index of Serial Number String Descriptor */
    uint8_t bNumConfigurations;     /* Number of Possible Configurations */
};

struct USB_HOST_CONFIGUARATION_DESCRIPTOR_T {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint16_t wTotalLength;          /* Total Length of Data Returned */
    uint8_t bNumInterfaces;         /* Number of Interfaces */
    uint8_t bConfigurationValue;    /* Value to use as an argument to select this configuration*/
    uint8_t iConfiguration;         /*Index of String Descriptor Describing this configuration */
    uint8_t bmAttributes;           /* D7 Bus Powered , D6 Self Powered, D5 Remote Wakeup , D4..0 Reserved (0)*/
    uint8_t bMaxPower;              /*Maximum Power Consumption */
};

struct USB_HOST_ENDPOINT_DESCRIPTOR_T {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bEndpointAddress;       /* indicates what endpoint this descriptor is describing */
    uint8_t bmAttributes;           /* specifies the transfer type. */
    uint16_t wMaxPacketSize;        /* Maximum Packet Size this endpoint is capable of sending or receiving */
    uint8_t bInterval;              /* is used to specify the polling interval of certain transfers. */
};

struct USB_HOST_INTERFACE_DESC_T {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bInterfaceNumber;
    uint8_t bAlternateSetting;      /* Value used to select alternative setting */
    uint8_t bNumEndpoints;          /* Number of Endpoints used for this interface */
    uint8_t bInterfaceClass;        /* Class Code (Assigned by USB Org) */
    uint8_t bInterfaceSubClass;     /* Subclass Code (Assigned by USB Org) */
    uint8_t bInterfaceProtocol;     /* Protocol Code */
    uint8_t iInterface;             /* Index of String Descriptor Describing this interface */
};

/* USB Interface Association Descriptor */
struct USB_HOST_INTERFACE_ASSOCIATION_DESC_T {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bFirstInterface;        /*Interface number of the VideoControl interface that is associated with this function*/
    uint8_t bInterfaceCount;        /*Number of contiguous Video interfaces that are associated with this function*/
    uint8_t bFunctionClass;         /*Class Code (Assigned by USB Org)*/
    uint8_t bFunctionSubClass;      /*Subclass Code (Assigned by USB Org)*/
    uint8_t bFunctionProtocol;      /*Not used. Must be set to PC_PROTOCOL_UNDEFINED.*/
    uint8_t iFunction;              /*Index to string descriptor that contains the string <Your Product Name> in Unicode. */
};
#pragma pack()

struct USB_HOST_CONFIGUARATION_INFO_T {
    uint8_t *data_cfg_desc;
    struct USB_HOST_CONFIGUARATION_DESCRIPTOR_T configuaration_desc;
    uint32_t desc_unit_num;
    uint8_t **desc_unit_ptr;
};

typedef void (*USB_HOST_STATE_CALLBACK_T)(enum USB_HOST_STATE_T status);
typedef void (*USB_HOST_ISOC_CALLBACK_T)(struct USB_HOST_BUFFER_T *buffer);
typedef enum USB_DIRECT_STREAM_ANALYSIS_RESULT(*USB_HOST_ISOC_DIRECT_ANALYSIS_CALLBACK_T)(uint8_t *data, uint32_t size);

int usb_host_open(enum USB_USER_ID_T user_id, USB_HOST_STATE_CALLBACK_T state_callback);

void usb_host_close(enum USB_USER_ID_T user_id);

int usb_host_alloc_pipe(uint8_t *pipe, struct USB_HOST_ENDPOINT_DESCRIPTOR_T *ep_desc);

int usb_host_close_pipe(uint8_t pipe);

int usb_host_update_pipe_mps(uint8_t pipe, uint8_t mps);

int usb_host_pipe_setup_xfer(uint8_t pipe, void *buffer, uint32_t *length);

int usb_host_control_transfer(union USB_HOST_SETUP_T *setup, uint8_t *buff, uint32_t len);

int usb_host_stream_transfer(uint8_t pipe,
                             uint32_t stream_size, uint8_t *buffer_for_data, uint32_t buffer_size, USB_HOST_ISOC_CALLBACK_T cb);

int usb_host_stream_buffer_completed(uint8_t pipe, struct USB_HOST_BUFFER_T *buffer);

int usb_host_direct_stream_transfer(uint8_t pipe, uint32_t stream_size, uint8_t *buffer_for_data, uint32_t buffer_size,
                                    USB_HOST_ISOC_CALLBACK_T cb, USB_HOST_ISOC_DIRECT_ANALYSIS_CALLBACK_T analysis_cb);

int usb_host_direct_stream_get_data(uint8_t pipe);

int usb_host_pipe_data_xfer(uint8_t pipe, void *buffer, uint32_t *length);

int usb_host_stream_stop(uint8_t pipe);

int usb_host_find_class(enum USB_CLASS_T class);

int usb_host_get_host_info(struct USB_HOST_CONFIGUARATION_INFO_T *info);

int usb_host_get_host_dev_desc(struct USB_HOST_DEV_DESC_T *desc);

int usb_host_ctrl(enum USB_HOST_CTRL_T ctrl);

int usb_host_check_error(uint8_t pipe, uint16_t len, int error);

int usb_host_check_desc_status(uint8_t pipe, uint16_t len, int desc_status);

uint32_t usb_host_addr_cache_to_uncache(uint32_t addr);

#ifdef __cplusplus
}
#endif

#endif
