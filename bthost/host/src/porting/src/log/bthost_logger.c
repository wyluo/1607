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

#include <stdio.h>
#include "bthost_logger.h"

#include "hal_trace.h"

static uint8_t module_level[] =
{
    [TEST_MODULE] = TEST_LEVEL,
    [STACK_MODULE] = STACK_LEVEL,
    [SERVICE_MODULE] = SERVICE_LEVEL,

    [L2CAP_MODULE] = L2CAP_LEVEL,
    [HCI_MODULE] = HCI_LEVEL,

    [APP_BLE_MODULE] = APP_BLE_LEVEL,
    [CS_MODULE] = CS_LEVEL,
    [GAP_MODULE] = GAP_LEVEL,
    [GATT_MODULE] = GATT_LEVEL,
    [GAF_MODULE] = GAF_LEVEL,
    [SMP_MODULE] = SMP_LEVEL,

    [NAPP_MODULE] = NAPP_LEVEL,
    [NBTT_MODULE] = NBTT_LEVEL,
    [NDIP_MODULE] = NDIP_LEVEL,
    [HIOD_MODULE] = HIOD_LEVEL,
    [HIOH_MODULE] = HIOH_LEVEL,
    [HTST_MODULE] = HTST_LEVEL,
    [DTCP_MODULE] = DTCP_LEVEL,
    [NHCI_MODULE] = NHCI_LEVEL,
    [SSAP_MODULE] = SSAP_LEVEL,

    [RAP_MODULE] = RAP_LEVEL,
    [RAPS_MODULE] = RAPS_LEVEL,
    [RAPC_MODULE] = RAPC_LEVEL,
    [BTH_MID_MODULE] = BTH_MID_LEVEL,
};

static inline void check_level(uint8_t level)
{
    ASSERT(level <= LOGGER_LEVEL_FATAL, "%s illegal level %d", __func__, level);
}

void bthost_set_hci_level(uint8_t level)
{
    check_level(level);
    module_level[HCI_MODULE] = level;
}

void bthost_set_test_level(uint8_t level)
{
    check_level(level);
    module_level[TEST_MODULE] = level;
}

void bthost_set_stack_level(uint8_t level)
{
    check_level(level);

    module_level[STACK_MODULE] = level;

    module_level[L2CAP_MODULE] = level;

    module_level[CS_MODULE] = level;
    module_level[GAP_MODULE] = level;
    module_level[GATT_MODULE] = level;
    module_level[GAF_MODULE] = level;
    module_level[SMP_MODULE] = level;

    module_level[DTCP_MODULE] = level;
    module_level[NHCI_MODULE] = level;
    module_level[SSAP_MODULE] = level;

    module_level[RAP_MODULE] = level;
    module_level[RAPS_MODULE] = level;
    module_level[RAPC_MODULE] = level;
}

void bthost_set_service_level(uint8_t level)
{
    check_level(level);
    module_level[SERVICE_MODULE] = level;

    module_level[APP_BLE_MODULE] = level;

    module_level[NAPP_MODULE] = level;
    module_level[NBTT_MODULE] = level;
    module_level[NDIP_MODULE] = level;
    module_level[HIOD_MODULE] = level;
    module_level[HIOH_MODULE] = level;
    module_level[NSPP_MODULE] = level;
    module_level[HTST_MODULE] = level;
}

void bthost_set_middleware_level(uint8_t level)
{
    check_level(level);
    module_level[BTH_MID_MODULE] = level;
}

static inline bool check_module_level(uint32_t attr)
{
    uint8_t module = ATTR2MODULE(attr);
    uint8_t level = ATTR2LEVEL(attr);

    return module_level[module] <= level;
}

void bthost_dump(uint32_t attr, uint8_t size, const void *data, size_t count)
{
    if (!check_module_level(attr))
    {
        return;
    }

    const char *format = NULL;
    switch (size)
    {
    case sizeof(uint8_t):
        format = "%02x ";
    break;
    case sizeof(uint16_t):
        format = "%04x ";
    break;
    case sizeof(uint32_t):
        format = "%08x ";
    break;
    }

    hal_trace_dump(format, size, count, data);
}

void bthost_vlog(uint32_t attr, const char *format, va_list args)
{
    if (!check_module_level(attr))
    {
        return;
    }
    uint32_t raw_attr = 0;

    uint8_t level = ATTR2LEVEL(attr);

    uint32_t level_map[] =
    {
        [LOGGER_LEVEL_TRACE] = TR_ATTR_LEVEL(TR_LEVEL_VERBOSE),
        [LOGGER_LEVEL_DEBUG] = TR_ATTR_LEVEL(TR_LEVEL_DEBUG),
        [LOGGER_LEVEL_INFO]  = TR_ATTR_LEVEL(TR_LEVEL_INFO),
        [LOGGER_LEVEL_WARN]  = TR_ATTR_LEVEL(TR_LEVEL_WARN),
        [LOGGER_LEVEL_ERROR] = TR_ATTR_LEVEL(TR_LEVEL_ERROR),
        [LOGGER_LEVEL_FATAL] = TR_ATTR_LEVEL(TR_LEVEL_CRITICAL),
    };

    raw_attr |= level_map[level];

    if (attr & FLUSH_BIT)
    {
        raw_attr |= TR_ATTR_IMM;
    }

    uint8_t count = ATTR2COUNT(attr) + 1; // required by USE_TRACE_ID
    raw_attr |= TR_ATTR_ARG_NUM(count);

#if defined(__NuttX__) && !defined(CONFIG_ARCH_CHIP_DEBUG_H)
    extern int hal_trace_printf_va(uint32_t attr, const char *fmt, va_list ap);
    hal_trace_printf_va(raw_attr, format, args);
#else
    hal_trace_printf_internal(raw_attr, format, args);
#endif
}

void bthost_log(uint32_t attr, const char *format, ...)
{
    va_list args;
    va_start(args, format);

    bthost_vlog(attr, format, args);

    va_end(args);
}

void bthost_crash(uint32_t attr, const char *format, ...)
{
    va_list args;
    va_start(args, format);
    bthost_vlog(attr, format, args);
    va_end(args);

    uint8_t module = ATTR2MODULE(attr);
    uint16_t line = ATTR2LINE(attr);
    ASSERT(0, "%s %s :%d %p", bthost_module_strs[module], __func__, line, __builtin_return_address(0));

    __builtin_unreachable();
}

