/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#ifndef __RPTUN_CHIPS_H__
#define __RPTUN_CHIPS_H__

#ifndef __BSP_RPTUN_HEADER_ENTRY_H__
#error donnot use "rptun_chips.h", include "open-amp/rptun.h" please
#endif

#if __NuttX__
#include "nuttx/rptun/rptun.h"
#else
#include "rptun/rptun.h"
#include "rptun/rptun_openamp.h"
#endif

#include "plat_types.h"
#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(rptun)

#ifdef __cplusplus
extern "C" {
#endif

#define RPTUN_RESOURCE_SECTION          __attribute__((__section__(".resource_table")))

#define RPTUN_INIT_DECLARE(n)           CONCAT_NAME(up_rptun_init_, n)

/**
 * 0x00 ~ 0x02 for openamp notifyid
 * so that, command id start from 0x10
 */
#define RPTUN_MSG_MASK                  (0xFFFFFF00)
#define RPTUN_MSG_PANIC_MASK            (0x00000010)
#define RPTUN_MSG_PANIC                 (RPTUN_MSG_MASK | RPTUN_MSG_PANIC_MASK)
#define RPTUN_MSG_START_MASK            (0x00000011)
#define RPTUN_MSG_START                 (RPTUN_MSG_MASK | RPTUN_MSG_START_MASK)
#define RPTUN_MSG_RESET_MASK            (0x00000012)
#define RPTUN_MSG_RESET                 (RPTUN_MSG_MASK | RPTUN_MSG_RESET_MASK)
#define RPTUN_MSG_CLOSE_MASK            (0x00000013)
#define RPTUN_MSG_CLOSE                 (RPTUN_MSG_MASK | RPTUN_MSG_CLOSE_MASK)
#define RPTUN_MSG_NEED_PROC_MASK        (0x00000014)
#define RPTUN_MSG_NEED_PROC             (RPTUN_MSG_MASK | RPTUN_MSG_NEED_PROC_MASK)
#define RPTUN_MSG_PROC_DONE_MASK        (0x00000015)
#define RPTUN_MSG_PROC_DONE             (RPTUN_MSG_MASK | RPTUN_MSG_PROC_DONE_MASK)

/**
 * +----------------------------+   ------
 * |struct vring_desc[num]      |   (128*num)bits
 * +----------------------------+   ------
 * |struct vring_avail          |   32bits
 * +----------------------------+     +
 * |uint16_t[num]               |   (16*num)bits
 * +----------------------------+   ------
 * |uint16_t For align          |   16bits
 * +----------------------------+   ------
 * |struct vring_used           |   32bits
 * +----------------------------+     +
 * |struct vring_used_elem[num] |   (64*num)bits
 * +----------------------------+   ------
 * |uint16_t For align          |   16bits
 * +----------------------------+   ------
 */
#define RPTUN_VRING_SIZE(num, align)                                            \
        ((((num * sizeof(struct vring_desc))                                    \
        + sizeof(struct vring_avail) + (num * sizeof(uint16_t))                 \
        + sizeof(uint16_t) + align - 1) & ~(align - 1))                         \
        + sizeof(struct vring_used)                                             \
        + (num * sizeof(struct vring_used_elem)) + sizeof(uint16_t))

#define RPTUN_VRING_TOTAL_SIZE(num, buf_size, align)                            \
        ROUND_UP((RPTUN_VRING_SIZE(num, align) + (num * buf_size)), align)

#define RP_INFO(prompt, fmt, ...)                                               \
            metal_log(METAL_LOG_INFO, "[RPTUN] " prompt " :" fmt, ##__VA_ARGS__)

#define RP_WARN(prompt, fmt, ...)                                               \
            metal_log(METAL_LOG_WARNING, "[RPTUN] " prompt " :" fmt, ##__VA_ARGS__)

#define RP_ERR(prompt, fmt, ...)                                               \
            metal_log(METAL_LOG_ERROR, "[RPTUN] " prompt " :" fmt, ##__VA_ARGS__)

#define RP_ASSERT(v, prompt, fmt, ...)                                          \
            do {                                                                \
                if (!(v)) {                                                     \
                    metal_log(METAL_LOG_CRITICAL,                               \
                                "[RPTUN] " prompt " :" fmt, ##__VA_ARGS__);     \
                    metal_assert((v));                                          \
                }                                                               \
            } while(0)

#define _RPTUN_DECLARE(tunnel_name, name)           \
        rptun_##tunnel_name##_##name
#define RPTUN_DECLARE(tunnel, name)                 \
        _RPTUN_DECLARE(tunnel, name)

#define _RPTUN_FUNC_DECLARE(tunnel, func)           \
        rptun_func_##tunnel##_##func
#define RPTUN_FUNC_DECLARE(tunnel_name, func_name)  \
        _RPTUN_FUNC_DECLARE(tunnel_name, func_name)

#define _RPTUN_OPS_DECLARE(tunnel, ops)             \
        rptun_ops_##tunnel##_##ops
#define RPTUN_OPS_DECLARE(tunnel_name, ops_name)    \
        _RPTUN_OPS_DECLARE(tunnel_name, ops_name)

#define RPTUN_OPS_START(tunnel_name)                \
        RPTUN_OPS_DECLARE(tunnel_name, start)
#define RPTUN_OPS_CLOSE(tunnel_name)                \
        RPTUN_OPS_DECLARE(tunnel_name, close)
#define RPTUN_OPS_STARTED(tunnel_name)              \
        RPTUN_OPS_DECLARE(tunnel_name, started)
#define RPTUN_OPS_SEND(tunnel_name)                 \
        RPTUN_OPS_DECLARE(tunnel_name, send)

typedef int (*RPTUN_START_FUNC)(void *rx_hdlr, void *tx_hdlr);
typedef int (*PRTUN_CLOSE_FUNC)(void);
typedef int (*RPTUN_STARTED_FUNC)(void);
typedef int (*PRTUN_SEND_FUNC)(const void *data, unsigned int len);

typedef struct bes_rptun_dev_s {
    bool                    init;
    struct rptun_dev_s      rptun;
    rptun_callback_t        callback;
    void                   *rsc_addr;
    void                   *arg;
} bes_rptun_dev_t;

typedef struct bes_rptun_ops_s {
    RPTUN_START_FUNC        start;
    PRTUN_CLOSE_FUNC        close;
    RPTUN_STARTED_FUNC      started;
    PRTUN_SEND_FUNC         send;
} bes_rptun_ops_t;

typedef struct bes_rptun_ipc_cfg_s {
    uint32_t                ipc_local_id;
    uint32_t                ipc_rmt_id;
    uint32_t                ipc_chan_id;
} bes_rptun_ipc_cfg_t;

typedef struct bes_rptun_transq_cfg_s {
    uint32_t                transq_chan_id;
    uint32_t                transq_prio_id;
    void                   *transq_rsc_addr;
    uint32_t                transq_rsc_size;
} bes_rptun_transq_cfg_t;

typedef struct bes_rptun_vq_cfg_s {
    uint32_t                vq_ring_num;
    uint32_t                vq_ring_size;
    uint32_t                vq_ring_buffer;
} bes_rptun_vq_cfg_t;

typedef struct bes_rptun_impl_cfg_s {
    uint32_t                rptun_chan_id;
    uint32_t                rptun_role;
    bool                    rptun_auto_start;

    const char              rptun_rmt_name[8];
    const char              rptun_local_name[8];

} bes_rptun_impl_cfg_t;

typedef struct bes_rptun_impl_s {
    bes_rptun_vq_cfg_t      vq;
    bes_rptun_ops_t         ops;
    union {
        bes_rptun_ipc_cfg_t     ipc;
        bes_rptun_transq_cfg_t  transq;
    };
    bes_rptun_impl_cfg_t    rptun;
} bes_rptun_impl_t;

#ifdef __cplusplus
}
#endif

#endif /* __RPTUN_CHIPS_H__ */
