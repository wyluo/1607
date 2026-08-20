/***************************************************************************
 *
 * Copyright (c) 2015-2024 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 *permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifdef BLE_HOST_SUPPORT

#include "ble_ranging_log.h"
#include "hal_trace.h"
#include "stdarg.h"

static int lera_log_func_internal(uint8_t log_lvl, const char *format, va_list var_args)
{
    return 0;
}

static int lera_log_dump_internal(const char *format, unsigned int size, const void *buffer, unsigned int count)
{
    if (size == sizeof(uint8_t))
    {
        return DUMP8(format, buffer, count);
    }
    else if (size == sizeof(uint16_t))
    {
        return DUMP16(format, buffer, count);
    }
    else if (size == sizeof(uint32_t))
    {
        return DUMP32(format, buffer, count);
    }

    return -1;
}

int lera_log_printf(uint8_t log_lvl, const char *format, ...)
{
    int ret = 0;
    va_list ap;
    va_start(ap, format);
    ret = lera_log_func_internal(log_lvl, format, ap);
    va_end(ap);
    return ret;
}

int lera_log_dump8(const char *format, const void *buffer, unsigned int count)
{
    return lera_log_dump_internal(format, sizeof(uint8_t), buffer, count);
}

int lera_log_dump16(const char *format, const void *buffer, unsigned int count)
{
    return lera_log_dump_internal(format, sizeof(uint16_t), buffer, count);
}

int lera_log_dump32(const char *format, const void *buffer, unsigned int count)
{
    return lera_log_dump_internal(format, sizeof(uint32_t), buffer, count);
}

#endif /* BLE_HOST_SUPPORT */
