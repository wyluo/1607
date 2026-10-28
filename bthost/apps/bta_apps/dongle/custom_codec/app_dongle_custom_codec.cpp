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

#include <string.h>
#include "hal_trace.h"
#include "bta_dongle.h"
#include "gaf_codec_registry.h"
#include "app_dongle_custom_codec.h"

/* bta_dongle_open queues work before its service environment is allocated.
 * Cover that short interval without changing the shared service state. */
static bool open_pending;
bool app_dongle_custom_codec_open_begin(void)
{
    const bool previous = open_pending;
    open_pending = true;
    return previous;
}
void app_dongle_custom_codec_open_failed(bool previous_pending)
{
    open_pending = previous_pending;
}
void app_dongle_custom_codec_open_event(void)
{
    // Both outcomes complete the request; selection checks service state too.
    open_pending = false;
}

static bool selection_closed(void)
{
    const bta_dongle_info_t *info = NULL;
    const int status = bta_dongle_get_info(&info);
    // ERROR_STATE + NULL is the existing service's never-opened/closed result.
    const bool closed = (status == BTA_DONGLE_ERROR_STATE && !info) ||
        (status == BTA_DONGLE_ERROR_NO && info && info->state == BTA_DONGLE_STATE_CLOSED);
    if (open_pending || !closed) {
        TRACE(0, "[custom-codec] stop playback and dongle_close before set_codec");
        return false;
    }
    return true;
}

bool app_dongle_custom_codec_select(const char *input, uint32_t size,
    uint8_t selected_id[GAF_CODEC_WIRE_ID_SIZE])
{
    if (!input || !size) {
        return false;
    }
    const bool currently_custom = gaf_codec_find_by_id(selected_id) != NULL;
    if (currently_custom && !selection_closed()) {
        return true;
    }
    // Bounded decimal-prefix parsing, matching the legacy command's prefix
    // convention without a temporary-buffer length limit or integer overflow.
    uint32_t pos = 0;
    while (pos < size && (input[pos] == ' ' || input[pos] == '\t' ||
        input[pos] == '\r' || input[pos] == '\n')) {
        ++pos;
    }
    bool negative = false;
    if (pos < size && (input[pos] == '+' || input[pos] == '-')) {
        negative = input[pos] == '-';
        ++pos;
    }
    const uint32_t start = pos;
    unsigned type = 0;
    while (pos < size && input[pos] >= '0' && input[pos] <= '9') {
        type = type * 10 + (unsigned)(input[pos] - '0');
        if (type > UINT8_MAX) {
            return false;
        }
        ++pos;
    }
    if (pos == start || (negative && type)) {
        return false;
    }
    const bool custom_number = type >= GAF_CODEC_CUSTOM_TYPE_MIN;
    const GAF_CODEC_REGISTRATION_T *requested = NULL;
    if (custom_number) {
        requested = gaf_codec_find_by_type((uint8_t)type);
    } else if (type == 0) {
        const uint8_t lc3_id[GAF_CODEC_WIRE_ID_SIZE] = {0x06, 0, 0, 0, 0};
        requested = gaf_codec_find_by_id(lc3_id);
    }
    if (!requested && !custom_number && !currently_custom) {
        return false;
    }
    if (!currently_custom && !selection_closed()) {
        return true;
    }
    if (custom_number && !requested) {
        TRACE(0, "[custom-codec] unregistered type %u", type);
        return true;
    }
    if (!requested) {
        return false; // Closed custom path may switch back via the old table.
    }
    memcpy(selected_id, requested->codec_id, GAF_CODEC_WIRE_ID_SIZE);
    TRACE(0, "[custom-codec] UART selected %s type=%u", requested->name, requested->codec_type);
    return true;
}
