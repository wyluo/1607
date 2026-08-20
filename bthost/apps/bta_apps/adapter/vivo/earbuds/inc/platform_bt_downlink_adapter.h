
/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __PLATFORM_BT_DOWNLINK_ADAPTER_H__
#define __PLATFORM_BT_DOWNLINK_ADAPTER_H__
#if defined(__cplusplus)
extern "C" {
#endif
#include "earbud_ux_api.h"
#include "nvrecord_ble.h"
#include "platform_bt_types.h"
typedef struct custom_sniff_info_t
{
    uint16_t    maxInterval;
    uint16_t    minInterval;
    uint16_t    attempt;
    uint16_t    timeout;
} custom_sniff_info_t;
/**
 * Retrieves the LEA (Low Energy Audio) link key for a paired device.
 *
 * @param addr The Bluetooth address of the remote device.
 * @param linkey A pointer to store the retrieved link key.
 * @param len The length of the link key buffer.
 * @return bool: TRUE if the retrieval was successful, FALSE otherwise.
 */
bool platform_get_lea_linkey(custom_base_bt_std_addr_t addr,uint8_t *linkey,uint8_t len);
/**
 * Configures whether Secure Connections support is enabled or disabled at the Link Manager Protocol (LMP) level.
 *
 * @param is_support_flag A boolean flag indicating whether Secure Connections support is enabled (`true`) or disabled (`false`).
 */
void ada_bt_lmp_set_secure_connections_support(bool is_support_flag);
bt_status_t vivo_continue_page_in_factory_mode(const bt_bdaddr_t *remote);
bt_status_t vivo_cancel_continue_page_in_factory_mode(const bt_bdaddr_t *remote);
#ifdef __cplusplus
}
#endif
#endif//__PLATFORM_BT_DOWNLINK_ADAPTER_H__
