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

#include "internal.h"

#include "bt_service_thread.h"

#include <stdio.h>

void assert_thread()
{
    osThreadId_t current_thread_id = osThreadGetId();
    osThreadId_t bt_svc_thread_id = bt_svc_base_thread_get_id();
    ASSERT(current_thread_id == bt_svc_thread_id, "assert_thread %p %p", current_thread_id, bt_svc_thread_id);
}

struct _sstr_t _bdaddr2sstr(const struct bdaddr_t *addr)
{
    struct _sstr_t sstr = {0};

    if (addr)
    {
        snprintf(sstr.data, SSTR_MAX, "%02x:%02x", addr->address[0], addr->address[5]);
    }
    else
    {
        snprintf(sstr.data, SSTR_MAX, "(nil)");
    }

    return sstr;
}

bool bdaddrcmp(const struct bdaddr_t *a, const struct bdaddr_t *b)
{
    return 0 == memcmp(a->address, b->address, sizeof(struct bdaddr_t));
}



struct ui_attribute_t g_ui_attribute_value;
const struct ui_attribute_t *const g_ui_attribute = &g_ui_attribute_value;
