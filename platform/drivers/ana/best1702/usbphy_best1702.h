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
#ifndef __USBPHY_BEST1702_H__
#define __USBPHY_BEST1702_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "pmu.h"

#define ISPI_USBPHY_REG(reg)                USBPHY_REG(reg)

enum USB_CLOCK_USER_T {
    USB_CLOCK_USER_USBPLL                    = (1 << 0),
    USB_CLOCK_USER_USB                       = (1 << 1),
};

void usbphy_ldo_config(int enable);

void usbpll_freq_pll_config(uint32_t freq);

void usbpll_set_dig_div(uint32_t div);

void usbpll_set_dsi_div(uint8_t div);

void usbpll_init(void);

#ifdef __cplusplus
}
#endif

#endif

