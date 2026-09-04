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
#include "cmsis.h"
#include "cmsis_os.h"

#include "heap_api.h"
#include "multi_heap_platform.h"
#include "multi_heap_internal.h"
#include "heap_porting.h"

#include "bthost_logger.h"

/* =========================================================
 * BT Stack – Boot-time memory
 * ========================================================= */

/// Memory reserved for BT stack core initialization during system boot.
/// Used for stack init, module registration, and static context setup.
#define BT_STACK_BOOT_MEM_SIZE_DEFAULT          (5 * 1024)

/* =========================================================
 * BT Stack – Classic Bluetooth (BR/EDR) connection memory
 * ========================================================= */

#if !defined(BLE_ONLY_ENABLED) && defined (BT_DEVICE_NUM)
/// Total memory reserved for BR/EDR connection runtime contexts.
/// Scales with maximum number of BT devices.
#define BT_STACK_BR_EDR_CONN_MEM_TOTAL           ((2 * 1024) * BT_DEVICE_NUM)
#else
/// BR/EDR disabled in BLE-only configuration.
#define BT_STACK_BR_EDR_CONN_MEM_TOTAL           (0)
#endif

/* =========================================================
 * BT Stack – BLE connection memory
 * ========================================================= */

#if defined(BLE_HOST_SUPPORT) && defined (BLE_CONNECTION_MAX)
/// Per-connection memory reserved for BLE Host runtime context,
/// including L2CAP, ATT, GATT, and connection state.
#define BT_STACK_BLE_CONN_MEM_PER_CONN           (5 * 1024)

/// Total BLE connection memory.
#define BT_STACK_BLE_CONN_MEM_TOTAL              (BT_STACK_BLE_CONN_MEM_PER_CONN * BLE_CONNECTION_MAX)
#else
/// BLE Host not enabled.
#define BT_STACK_BLE_CONN_MEM_TOTAL              (0)
#endif

/* =========================================================
 * BT Stack – GATT Server reserved memory
 * ========================================================= */

#if defined(BLE_AUDIO_ENABLED)
/// GATT Server reserved memory for BLE Audio services
/// (ASCS, PACS, BASS, CSIS, etc.).
#define BT_STACK_GATT_SERVER_MEM_RESERVED        (5 * 1024)

#elif (defined(BLE_HOST_SUPPORT) || defined(__GATT_OVER_BR_EDR__))
/// GATT Server reserved memory for generic BLE or GATT over BR/EDR use cases.
#define BT_STACK_GATT_SERVER_MEM_RESERVED        (3 * 1024)

#else
/// GATT Server not used.
#define BT_STACK_GATT_SERVER_MEM_RESERVED        (0)
#endif

/* =========================================================
 * BT Stack – BLE Audio memory
 * ========================================================= */

#if (BLE_AUDIO_ENABLED)
/// Memory reserved for BLE Audio module initialization during boot.
#define BT_STACK_BLE_AUDIO_BOOT_MEM_DEFAULT      (2 * 1024)

/// Per-connection BLE Audio runtime context memory,
/// including ASE, CIS, stream state, and audio control context.
#define BT_STACK_BLE_AUDIO_CONN_MEM_PER_CONN     (2 * 1024)

/// Total BLE Audio connection memory.
#define BT_STACK_BLE_AUDIO_CONN_MEM_TOTAL        \
        (BT_STACK_BLE_AUDIO_CONN_MEM_PER_CONN * BLE_AUDIO_CONNECTION_CNT)
#else
/// BLE Audio disabled.
#define BT_STACK_BLE_AUDIO_BOOT_MEM_DEFAULT      (0)
#define BT_STACK_BLE_AUDIO_CONN_MEM_TOTAL        (0)
#endif

#ifdef BTHOST_MIDDLEWARE
#define MIDDLEWARE_BUFFER_SIZE     (10 * 1024)
#define MIDDLEWARE_BUFFER_BIG_SIZE (25 * 1024)
#else
#define MIDDLEWARE_BUFFER_SIZE     (0)
#define MIDDLEWARE_BUFFER_BIG_SIZE (0)
#endif

#ifdef BLE_THROUGHPUT_TEST
#define HDT_THROUGHPUT_SMALL_BUFFER_SIZE        (5 * 1024 - (BT_STACK_BR_EDR_CONN_MEM_TOTAL + BT_STACK_BLE_CONN_MEM_TOTAL +\
                                                 BT_STACK_BLE_AUDIO_CONN_MEM_TOTAL + MIDDLEWARE_BUFFER_SIZE))
#define HDT_THROUGHPUT_BIG_BUFFER_SIZE          (80 * 1024 - (BT_STACK_GATT_SERVER_MEM_RESERVED + BT_STACK_BOOT_MEM_SIZE_DEFAULT +\
                                                 BT_STACK_BLE_AUDIO_BOOT_MEM_DEFAULT + MIDDLEWARE_BUFFER_BIG_SIZE))
#else
#define HDT_THROUGHPUT_SMALL_BUFFER_SIZE        (0)
#define HDT_THROUGHPUT_BIG_BUFFER_SIZE          (0)
#endif

#define BT_STACK_HEAP_MAX_BUFFER_SIZE_FOR_SML   (BT_STACK_BR_EDR_CONN_MEM_TOTAL + BT_STACK_BLE_CONN_MEM_TOTAL +\
                                                 BT_STACK_BLE_AUDIO_CONN_MEM_TOTAL + MIDDLEWARE_BUFFER_SIZE +\
                                                 HDT_THROUGHPUT_SMALL_BUFFER_SIZE)

#define BT_STACK_HEAP_MAX_BUFFER_SIZE_FOR_BIG   (BT_STACK_GATT_SERVER_MEM_RESERVED + BT_STACK_BOOT_MEM_SIZE_DEFAULT +\
                                                 BT_STACK_BLE_AUDIO_BOOT_MEM_DEFAULT + MIDDLEWARE_BUFFER_BIG_SIZE +\
                                                 HDT_THROUGHPUT_BIG_BUFFER_SIZE)

static uint8_t bt_stack_heap_b_pool[BT_STACK_HEAP_MAX_BUFFER_SIZE_FOR_BIG] __attribute__((aligned(32)));
static uint8_t bt_stack_heap_s_pool[BT_STACK_HEAP_MAX_BUFFER_SIZE_FOR_SML] __attribute__((aligned(32)));

/// STACK BUF API for internal use
#define BT_STACK_HEAP_BIG_BUFFER_LOW_LIMIT      (128)
#define BT_STACK_HEAP_BIG_BUFFER_HIGH_LIMIT     (1024*15)

static struct bt_heap_global_t bt_stack_heap;

int bt_stack_buf_count_available_buffers(int size)
{
    multi_heap_info_t heap_info = {0};

    if (!bt_heap_check_malloc_available(&bt_stack_heap, size))
    {
        return 0;
    }

    int ret = 0;
    uint16_t size_with_head = size + sizeof(struct bt_heap_buff_header_t);

    multi_heap_get_info(bt_stack_heap.bt_heap_b_handle, &heap_info);
    ret += heap_info.largest_free_block / size_with_head;

    multi_heap_get_info(bt_stack_heap.bt_heap_s_handle, &heap_info);
    ret += heap_info.largest_free_block / size_with_head;

    return ret;
}

bool bt_stack_buf_check_buffer_available(int size)
{
    return bt_heap_check_malloc_available(&bt_stack_heap, size);
}

unsigned char *bt_stack_buf_malloc_with_ca(uint16_t size, uint32_t ca, uint32_t line)
{
    return (unsigned char *)bt_heap_bt_malloc_with_ca(&bt_stack_heap, size, ca, line, false);
}

void bt_stack_buf_free_with_ca(unsigned char *buf, uint32_t ca, uint32_t line)
{
    bt_heap_free_with_ca(&bt_stack_heap, (struct bt_heap_buff_t *)buf, ca, line);
}

void bt_stack_buf_print_statistic(void)
{
    bt_heap_dump_statistics(&bt_stack_heap);
}

void bt_stack_buf_enable_debug(bool enable)
{
    bt_heap_enable_debug(&bt_stack_heap, enable);
}

void bt_stack_buf_init(void)
{
    bt_stack_heap.bt_heap_max_sml_size = BT_STACK_HEAP_MAX_BUFFER_SIZE_FOR_SML;
    bt_stack_heap.bt_heap_max_big_size = BT_STACK_HEAP_MAX_BUFFER_SIZE_FOR_BIG;
    bt_stack_heap.bt_heap_big_low_limit = BT_STACK_HEAP_BIG_BUFFER_LOW_LIMIT;
    bt_stack_heap.bt_heap_big_high_limit = BT_STACK_HEAP_BIG_BUFFER_HIGH_LIMIT;
    bt_stack_heap.bt_heap_b_pool = bt_stack_heap_b_pool;
    bt_stack_heap.bt_heap_s_pool = bt_stack_heap_s_pool;

    DEBUG_INFO(0, "BT STACK BUF: %d + %d", BT_STACK_HEAP_MAX_BUFFER_SIZE_FOR_SML, BT_STACK_HEAP_MAX_BUFFER_SIZE_FOR_BIG);

    bt_heap_init(&bt_stack_heap);
}

void bt_stack_buf_deinit(void)
{
    bt_heap_deinit(&bt_stack_heap);
}
