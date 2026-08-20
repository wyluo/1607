/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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

#ifndef __AIOT_GENERIC_H__
#define __AIOT_GENERIC_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

// #define CALCULATE_LATENCY_BY_BTTICK
typedef struct {
    uint32_t frame_send_start_ts;           //timestamp of TX start to pack one frame
    uint32_t frame_recv_done_ts;            //timestamp of RX receive a frame done via BLE/BT(running on specific core)
    uint32_t frame_decode_done_ts;          //timestamp of RX decode one H264 frame done
    uint32_t frame_flush_done_ts;           //timestamp of RX flush done one frame data to LCD
    uint32_t frame_recv_done_ts_systime;
} H264_TRANS_LATENCY_INFO_T;

#define MAX_RECORD_LATENCY_INFO     (15)
typedef struct {
    H264_TRANS_LATENCY_INFO_T   latency_info[MAX_RECORD_LATENCY_INFO];
    uint32_t                    write_index;
    uint32_t                    read_index;
} H264_TRANS_ANALYSIS_INFO_T;

#define PLAT_INIT_FLAG_WDG_EN      (1 << 0)
#define PLAT_INIT_FLAG_BT_EN       (1 << 1)
#define PLAT_INIT_FLAG_NET_EN      (1 << 2)
#define PLAT_INIT_FLAG_A7_EN       (1 << 3)
#define PLAT_INIT_FLAG_ESHELL_EN   (1 << 4)
#define PLAT_INIT_FLAG_ALL_EN      (0xFFFF)

int platform_driver_init(int flags);
int platform_framework_init(int flags);
void platform_deamon_start(void);
int platform_trace_disable(void);
int platform_trace_enable(void);

typedef void (*InitCall)(void);
#define USED_ATTR __attribute__((used))

#define APP_BEGIN(name)                                         \
    ({  extern InitCall __besinitcall_app_##name##_start;       \
        InitCall *initCall = &__besinitcall_app_##name##_start; \
        (initCall);                                             \
    })

#define APP_END(name)                                         \
    ({  extern InitCall __besinitcall_app_##name##_end;       \
        InitCall *initCall = &__besinitcall_app_##name##_end; \
        (initCall);                                           \
    })

#define INIT_APP_CALL(name)                                      \
    do {                                                    \
        InitCall *initcall = (InitCall *)(APP_BEGIN(name)); \
        InitCall *initend = (InitCall *)(APP_END(name));    \
        for (; initcall < initend; initcall++) {            \
            (*initcall)();                                  \
        }                                                   \
    } while (0)


#define LAYER_INITCALL(func, layer, clayer)                 \
    static const InitCall USED_ATTR __besinitcall_##layer##_##func \
        __attribute__((section(".besinitcall." clayer ".init"))) = func

#define APP_FEATURE_INIT(func) LAYER_INITCALL(func, app_feature, "app.feature")

void aiot_platform_pre_initializing_callback(void);
void aiot_platform_initialized_callback(void);
void aiot_rpc_fill_bt_tick_by_type(uint32_t offset_bytes, uint32_t op_index);
void* aiot_h264_trans_env_info_addr_get(void);

#ifdef __cplusplus
}
#endif
#endif // __AIOT_GENERIC_H__

