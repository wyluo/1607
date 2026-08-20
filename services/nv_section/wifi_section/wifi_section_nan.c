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

#include <stdint.h>
#include <string.h>

#include "hal_trace.h"
#include "wifi_section.h"
#include "wifi_section_nan.h"

static uint8_t *wifi_section_nan_info_p = NULL;

int wifi_section_nan_init(void)
{
    if (!wifi_section_p)
        return -1;
    if (NULL == wifi_section_nan_info_p) {
        wifi_section_nan_info_p = wifi_section_p->nan_info;
    }
    return 0;
}

int wifi_section_nan_get_ptr(void **ptr, int *size)
{
    if (!ptr) {
        TRACE(0, "Err: !ptr"); return -1;
    }
    if (!size) {
        TRACE(0, "Err: !size"); return -1;
    }

    *ptr = wifi_section_nan_info_p;
    *size = WIFI_SECTION_NAN_INFO_SIZE;
    return 0;
}

int wifi_section_nan_get_size(int *size)
{
    if (!size) {
        TRACE(0, "Err: !size"); return -1;
    }
    *size = WIFI_SECTION_NAN_INFO_SIZE;
    return 0;
}

int wifi_section_nan_set_info(uint8_t *info, uint32_t info_len)
{
    if (!wifi_section_nan_info_p) {
        TRACE(0, "Err: !wifi_section_nan_info_p"); return -1;
    }
    if (!info) {
        TRACE(0, "Err: !info"); return -1;
    }
    if (info_len > WIFI_SECTION_NAN_INFO_SIZE) {
        TRACE(0, "Err: info_len %u is too long", info_len); return -1;
    }

// disable the MPU protection for write operation
    uint32_t lock = wifi_section_pre_write_operation();
    // update the enable state
    memset(wifi_section_nan_info_p, 0, WIFI_SECTION_NAN_INFO_SIZE);
    memcpy(wifi_section_nan_info_p, info, info_len);
    wifi_section_update_runtime_userdata();
    // enable the MPU protection after the write operation
    wifi_section_post_write_operation(lock);
    return 0;
}

int wifi_section_nan_get_info(uint8_t *buff, uint32_t len, uint32_t *used)
{
    if (!wifi_section_nan_info_p) {
        TRACE(0, "Err: !wifi_section_nan_info_p"); return -1;
    }
    if (!buff) {
        TRACE(0, "Err: !buff"); return -1;
    }
    if (len < WIFI_SECTION_NAN_INFO_SIZE) {
        TRACE(0, "Err: len %u is too short", len); return -1;
    }

    if (used) {
        (*used) = 0;
    }
    memcpy(buff, wifi_section_nan_info_p, WIFI_SECTION_NAN_INFO_SIZE);
    if (used) {
        (*used) = WIFI_SECTION_NAN_INFO_SIZE;
    }
    return 0;
}
