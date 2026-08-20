/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef _USB__COMPOSITE_DESC_H_
#define _USB__COMPOSITE_DESC_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdlib.h>

typedef uint8_t                                 uByte;
typedef	uint16_t                                uWord;

/** Compiler 'packed' attribute */
#define UPACKED                                 __attribute__ ((__packed__))

#define AUDIO_EPISO_IN                          1
#define AUDIO_EPISO_OUT                         1
#define AUDIO_EPINT_IN                          2

#define CDC_EPINT_IN                            3
#define CDC_BULK_IN                             4
#define CDC_BULK_OUT                            4

// Predefined CDC RELATED
#define CDC_CLASS                               0x02
#define ACM_SUBCLASS                            0x02
#define CDC_DATA_CLAS                           0x0A
#define CDC_INTF_COUNT                          0x02
#define CDC_IAD_DESC_LEN                        0x08
#define CDC_HEADER_DESC_LEN                     0x05
#define ACM_FUNC_DESC_LEN                       0x04
#define CDC_IAD_DESC_TYPE                       0x0B
#define CDC_DESC_TYPE                           0x24

#define CDC_MPS_EPINT                           16

// Predefined HID RELATED
#define HID_CLASS                               0x03
#define HID_SUBCLASS                            0x00

#define HID_INTERFACE_DESCRIPTOR_LENGTH         0x09

#define HID_INTERFACE_DESCRIPTOR_TYPE           0x21
#define HID_REPORT_DESCRIPTOR_TYPE              0x22

// Predefined Audio Channel Configuration Bits
#define AUDIO_CLASS                             0x01
#define SUBCLASS_AUDIOCONTROL                   0x01
#define SUBCLASS_AUDIOSTREAMING                 0x02
#define AUDIO_SPECIFICATION_VERSION             0x0100

// Packet interval
#ifdef USB_HIGH_SPEED
#define AUD_EP_INTERVAL                     0x04
#define HID_EP_INTERVAL                     0x06
#define CDC_INT_EP_INTERVAL                 0x04
#else
#define AUD_EP_INTERVAL                     0x01
#define HID_EP_INTERVAL                     0x04
#define CDC_INT_EP_INTERVAL                 0x01
#endif

struct usb_device_descriptor {
    uByte               bLength;
    uByte               bDescriptorType;
    uWord               bcdUSB;
    uByte               bDeviceClass;
    uByte               bDeviceSubClass;
    uByte               bDeviceProtocol;
    uByte               bMaxPacketSize;
    uWord               idVendor;
    uWord               idProduct;
    uWord               bcdDevice;
    uByte               iManufacturer;
    uByte               iProduct;
    uByte               iSerialNumber;
    uByte               bNumConfigurations;
} UPACKED;
typedef struct usb_device_descriptor usb_device_descriptor_t;

struct usb_config_descriptor {
	uByte	bLength;
	uByte	bDescriptorType;
	uWord	wTotalLength;
	uByte	bNumInterface;
	uByte	bConfigurationValue;
	uByte	iConfiguration;
	uByte	bmAttributes;
	uByte	bMaxPower;		/* max current in 2 mA units */
} UPACKED;
typedef struct usb_config_descriptor usb_config_descriptor_t;

struct usb_interface_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bInterfaceNumber;
    uByte        bAlternateSetting;
    uByte        bNumEndpoints;
    uByte        bInterfaceClass;
    uByte        bInterfaceSubClass;
    uByte        bInterfaceProtocol;
    uByte        iInterface;
} UPACKED;
typedef struct usb_interface_descriptor usb_interface_descriptor_t;

struct usb_endpoint_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bEndpointAddress;
    uByte        bmAttributes;
    uWord        wMaxPacketSize;
    uByte        bInterval;
} UPACKED;
typedef struct usb_endpoint_descriptor usb_endpoint_descriptor_t;

//cdc spec desc
struct association_interface_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bFirstInterface;
    uByte        bInterfaceCount;
    uByte        bFunctionClass;
    uByte        bFunctionSubClass;
    uByte        bFunctionProtocol;
    uByte        iFunction;
} UPACKED;
typedef struct association_interface_descriptor association_interface_descriptor_t;

struct cdc_header_functional_descriptor {
    uByte        bFunctionLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uWord        bcdCDC;
} UPACKED;
typedef struct cdc_header_functional_descriptor cdc_header_functional_descriptor_t;

struct call_management_functional_descriptor {
    uByte        bFunctionLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uByte        bmCapabilities;
    uByte        bDataInterface;
} UPACKED;
typedef struct call_management_functional_descriptor call_management_functional_descriptor_t;

struct acm_functional_descriptor {
    uByte        bFunctionLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uByte        bmCapabilities;
} UPACKED;
typedef struct acm_functional_descriptor acm_functional_descriptor_t;

struct union_functional_descriptor {
    uByte        bFunctionLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uByte        bControlInterface;
    uByte        bSubordinateInterface0;
} UPACKED;
typedef struct union_functional_descriptor union_functional_descriptor_t;

//audio spec desc
struct ac_interface_header_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uWord        bcdADC;
    uWord        wTotalLength;
    uByte        bInCollection;
    uByte        baInterfaceNr_1;
    uByte        baInterfaceNr_2;
} UPACKED;
typedef struct ac_interface_header_descriptor ac_interface_header_descriptor_t;

struct ac_input_terminal_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uByte        bTerminalID;
    uWord        wTerminalType;
    uByte        bAssocTerminal;
    uByte        bNrChannels;
    uWord        wChannelConfig;
    uByte        iChannelNames;
    uByte        iTerminal;
} UPACKED;
typedef struct ac_input_terminal_descriptor ac_input_terminal_descriptor_t;

struct ac_output_terminal_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uByte        bTerminalID;
    uWord        wTerminalType;
    uByte        bAssocTerminal;
    uByte        bSourceID;
    uByte        iTerminal;
} UPACKED;
typedef struct ac_output_terminal_descriptor ac_output_terminal_descriptor_t;

struct ac_feature_unit_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uByte        bUnitID;
    uByte        bSourceID;
    uByte        bControlSize;
    uWord        bmaControls_0;
    uWord        bmaControls_1;
    uWord        bmaControls_2;
    uByte        iFeature;
} UPACKED;
typedef struct ac_feature_unit_descriptor ac_feature_unit_descriptor_t;

struct as_interface_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uByte        bTerminalLink;
    uByte        bDelay;
    uWord        wFormatTag;
} UPACKED;
typedef struct as_interface_descriptor as_interface_descriptor_t;

struct as_in_interface_format_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uByte        bFormatType;
    uByte        bNrChannels;
    uByte        bSubframeSize;
    uByte        bBitResolution;
    uByte        bSamFreqType;
    uByte        tSamFreq1_0;
    uByte        tSamFreq1_1;
    uByte        tSamFreq1_2;
    uByte        tSamFreq2_0;
    uByte        tSamFreq2_1;
    uByte        tSamFreq2_2;
    uByte        tSamFreq3_0;
    uByte        tSamFreq3_1;
    uByte        tSamFreq3_2;
} UPACKED;
typedef struct as_in_interface_format_descriptor as_in_interface_format_descriptor_t;

struct as_out_interface_format_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubtype;
    uByte        bFormatType;
    uByte        bNrChannels;
    uByte        bSubframeSize;
    uByte        bBitResolution;
    uByte        bSamFreqType;
    uByte        tSamFreq1_0;
    uByte        tSamFreq1_1;
    uByte        tSamFreq1_2;
    uByte        tSamFreq2_0;
    uByte        tSamFreq2_1;
    uByte        tSamFreq2_2;
    uByte        tSamFreq3_0;
    uByte        tSamFreq3_1;
    uByte        tSamFreq3_2;
    uByte        tSamFreq4_0;
    uByte        tSamFreq4_1;
    uByte        tSamFreq4_2;
} UPACKED;
typedef struct as_out_interface_format_descriptor as_out_interface_format_descriptor_t;

struct as_endpoint_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bEndpointAddress;
    uByte        bmAttributes;
    uWord        wMaxPacketSize;
    uByte        bInterval;
    uByte        bRefresh;
    uByte        bSynchAddress;
} UPACKED;
typedef struct as_endpoint_descriptor as_endpoint_descriptor_t;

struct as_specific_endpoint_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uByte        bDescriptorSubType;
    uByte        bmAttributes;
    uByte        bLockDelayUnits;
    uWord        wLockDelay;
} UPACKED;
typedef struct as_specific_endpoint_descriptor as_specific_endpoint_descriptor_t;

//HID DESCRIPTOR
struct hid_interface_descriptor {
    uByte        bLength;
    uByte        bDescriptorType;
    uWord        bcdHID;
    uByte        bCountryCode;
    uByte        bNumDescriptor;
    uByte        bHidDescriptorType;
    uWord        wDescriptorLen;
} UPACKED;
typedef struct hid_interface_descriptor hid_interface_descriptor_t;

/**
 * @brief usb string
 */
struct usb_string
{
    uByte id;
    uByte count;
    const char *s;
};
typedef struct usb_string usb_str_t;

#ifdef __cplusplus
}
#endif

#endif
