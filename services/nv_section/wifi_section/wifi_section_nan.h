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

#ifndef _WIFI_SECTION_NAN_H_
#define _WIFI_SECTION_NAN_H_

#include <stdint.h>

#define WIFI_SECTION_NAN_INFO_SIZE (128)

int wifi_section_nan_init(void);
int wifi_section_nan_get_size(int *size);
int wifi_section_nan_set_info(uint8_t *info, uint32_t info_len);
int wifi_section_nan_get_info(uint8_t *buff, uint32_t len, uint32_t *used);

#endif  // _WIFI_SECTION_NAN_H_
