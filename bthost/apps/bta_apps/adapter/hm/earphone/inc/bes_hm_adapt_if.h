/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __BES_HM_ADAPTER_INTERFACE_H__
#define __BES_HM_ADAPTER_INTERFACE_H__

#include "bt_types.h"

#define HM_ADAPT_PARAM_2_8BITS_TO_16BITS(low, high)     (((high) << 8) | (low))
#define HM_ADAPT_PARAM_2_16BITS_TO_32BITS(low, high)    (((high) << 16) | (low))

#define HM_CCCD_UUID_ARRAY          {0x02, 0x29}
#define HM_BC_CODE_LEN              (16)

#define HM_BIT_MASK(bit)            (1 << (bit))

#define HM_CODEC_TYPE_mSBC      (0x01)
#define HM_CODEC_TYPE_LC3       (0x02)
#define HM_CODEC_TYPE_UNKNOWN   (0xFF)

void hm_adapt_if_connect_bt_device(const bt_bdaddr_t *addr, uint8_t page_count, uint16_t page_timeout);
void hm_adapt_if_remove_bt_device(const bt_bdaddr_t *addr);

void hm_adapt_if_connect_lea_device(const bt_bdaddr_t *addr, uint32_t duration);
void hm_adapt_if_remove_lea_device(const bt_bdaddr_t *addr);

bool hm_adapt_if_get_active_bt_device(bt_bdaddr_t *out_addr);
bool hm_adapt_if_get_active_lea_device(ble_bdaddr_t *out_addr);

#endif
