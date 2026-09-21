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
#ifndef __USB_HOST_DEF_H__
#define __USB_HOST_DEF_H__

#include "hal_trace.h"

#define LE16(addr)                              (((uint16_t)(*((uint8_t *)(addr)))) + \
                                                (((uint16_t)(*(((uint8_t *)(addr)) + 1))) << 8))

#define LE32(addr)                              ((((uint32_t)(*(((uint8_t *)(addr)) + 0))) + \
                                                (((uint32_t)(*(((uint8_t *)(addr)) + 1))) << 8) + \
                                                (((uint32_t)(*(((uint8_t *)(addr)) + 2))) << 16) + \
                                                (((uint32_t)(*(((uint8_t *)(addr)) + 3))) << 24)))

#define USB_ALT_SETTING_MPS(wMaxPacketSize)                         (wMaxPacketSize & 0x7ff)
#define USB_ALT_SETTING_MULTI(wMaxPacketSize)                       (((wMaxPacketSize & (3 << 11)) >> 11) + 1)
#define USB_ALT_SETTING_MAX_PAYLOAD_SIZE(wMaxPacketSize)            \
    (USB_ALT_SETTING_MPS(wMaxPacketSize) * USB_ALT_SETTING_MULTI(wMaxPacketSize))

#define USB_TRACE_ERR(str, ...)                 TRACE(1,"[USB ERR] %s:" str,__func__, ##__VA_ARGS__);
#define USB_TRACE_WARNING(str, ...)             TRACE(1,"[USB WARNING] %s:" str,__func__, ##__VA_ARGS__);
#define USB_TRACE_WARNING_IF(X,str, ...)        if(X) {TRACE(1,"[USB WARNING] %s:" str,__func__, ##__VA_ARGS__);};

#define USB_TRACE_DEBUG()                       TRACE(1,"[%s] LINE = %d",__func__, __LINE__);

#ifndef ROUND_DOWN
#define ROUND_DOWN(n, s)                        ((n) & ( ~ ((s) - 1)))
#endif

#define UVC_CACHE_SIZE                          32

/* USB config descriptors field offset */
#define USB_DESC_bLength                        0
#define USB_DESC_bDescriptorType                1

// #define USB_SKIP_REPETITIVE_CONNECT

#endif
