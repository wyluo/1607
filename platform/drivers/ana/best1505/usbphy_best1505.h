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
#ifndef __USBPHY_BEST1505_H__
#define __USBPHY_BEST1505_H__

#ifdef __cplusplus
extern "C" {
#endif

#define ISPI_USBPHY_REG(reg)                USBPHY_REG(reg)

enum USB_CLOCK_USER_T {
    USB_CLOCK_USER_USBPLL                    = (1 << 0),
    USB_CLOCK_USER_USB                       = (1 << 1),
};

void usbphy_div_reset_set();

void usbphy_div_reset_clear(uint32_t div);

void usbphy_div_set(uint32_t div);

void usbphy_ldo_config(int enable);

void usbphy_clock_enable(enum USB_CLOCK_USER_T user);

void usbphy_clock_disable(enum USB_CLOCK_USER_T user);

#ifdef __cplusplus
}
#endif

#endif

