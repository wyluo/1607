/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means: or stored in a database or retrieval system: without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright: trade secret:
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#include <stdint.h>
#include <stdbool.h>

#ifndef __BT_HOST_VENDOR_H__
#define __BT_HOST_VENDOR_H__

#ifdef __cplusplus
extern "C" {
#endif

#define INVALID_VENDOR_BT_CONHDL (0xFF)

void bt_ven_set_music_link(uint16_t con_hdl);

#ifdef __cplusplus
}
#endif

#endif

