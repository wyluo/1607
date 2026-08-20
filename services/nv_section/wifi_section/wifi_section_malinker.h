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

#ifndef _WIFI_SECTION_MALINKER_H_
#define _WIFI_SECTION_MALINKER_H_

#include <stdint.h>

#define WIFI_SECTION_MALINKER_INFO_SIZE (1 * 1024)

int wifi_section_malinker_init();
int wifi_section_malinker_get_ptr(void** ptr, int* size);
int wifi_section_malinker_set_info(uint8_t* info, uint32_t info_len);
int wifi_section_malinker_get_info(uint8_t* buff, uint32_t len, uint32_t* used);

#endif  // _WIFI_SECTION_MALINKER_H_
