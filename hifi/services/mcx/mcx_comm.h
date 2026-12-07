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
#ifndef __MCX_COMM_H__
#define __MCX_COMM_H__

#include "plat_types.h"
#include "mcx_cfg.h"

#ifdef __cplusplus
extern "C" {
#endif

/* MCX_HAS_OS: 1 = use CMSIS-RTOS2 APIs; 0 = bare-metal mailbox.
 * Any project RTOS macro (RTOS, __NuttX__) implies MCX_HAS_OS=1. */
#ifndef MCX_HAS_OS
#  if defined(RTOS) || defined(__NuttX__)
#    define MCX_HAS_OS  1
#  else
#    define MCX_HAS_OS  0
#  endif
#endif

#if MCX_HAS_OS
#include "cmsis_os2.h"
#endif

#define MCX_VERSION_MAJOR 1
#define MCX_VERSION_MINOR 4
#define MCX_VERSION_PATCH 1

#define MCX_VERSION(a, b, c) (((a) << 16) | ((b) << 8) | (c))
#define MCX_VERSION_CODE     MCX_VERSION(MCX_VERSION_MAJOR, MCX_VERSION_MINOR, MCX_VERSION_PATCH)

#define MCX_PEER_NODE(node_a, node_b) \
    ((MCX_LOCAL_NODE == (node_a)) ? (node_b) : (node_a))

#define MCX_FLAG_SEND      (1 << 0)
#define MCX_FLAG_REQ_SYNC  (1 << 1)
#define MCX_FLAG_REQ_ASYNC (1 << 2)
#define MCX_FLAG_RESPONSE  (1 << 3)

#define MCX_REQUEST_CONTEXT_MAX_NUM   8

/* Status codes (mcx_status_t), MCAPI-style. */
typedef enum {
    MCX_OK = 0,
    MCX_PENDING,                /* operation accepted, completion deferred   */

    /* ---- legacy generic errors (unchanged values/order) ---- */
    MCX_ERR_INVALID_PARAM,
    MCX_ERR_BUSY,
    MCX_ERR_TIMEOUT,
    MCX_ERR_NO_MEM,
    MCX_ERR_SIZE,
    MCX_ERR_SEND,
    MCX_ERR_CONFLICT,
    MCX_ERR_NOT_OPEN,
    MCX_ERR_NOT_READY,
    MCX_ERR_NOT_FOUND,
    MCX_ERR_NOT_INIT,

    /* ---- MCAPI-style endpoint errors ---- */
    MCX_ERR_ENDP_INVALID,       /* malformed / unknown endpoint handle       */
    MCX_ERR_ENDP_LIMIT,         /* no more endpoint slots available          */
    MCX_ERR_ENDP_NOTCONN,       /* endpoint peer not connected / inited      */
    MCX_ERR_ENDP_INUSE,         /* (type,node,kind) slot has another owner   */

    /* ---- dynamic type allocation errors ---- */
    MCX_ERR_TYPE_NAME,          /* service name NULL / empty / too long      */
    MCX_ERR_TYPE_FULL,          /* master name->type table exhausted         */
    MCX_ERR_NO_MASTER,          /* DSP core cannot locate the master node    */
    MCX_ERR_PEER_NOT_REG,       /* peer has not advertised this type/kind    */

    /* ---- MCAPI-style message errors ---- */
    MCX_ERR_MSG_SIZE,           /* payload exceeds transport limit           */
    MCX_ERR_MSG_TRUNCATED,      /* receive buffer too small, data truncated  */

    /* ---- MCAPI-style request-handle errors ---- */
    MCX_ERR_REQUEST_LIMIT,      /* no free async request context             */
    MCX_ERR_REQUEST_INVALID,    /* malformed / stale request handle          */
    MCX_ERR_REQUEST_CANCELLED,  /* request was cancelled before completion   */
    MCX_ERR_WAIT_TIMEOUT,       /* mcx_wait() timed out                      */
} mcx_status_t;

typedef enum {
    MCX_NODE_NULL,

    MCX_NODE_BTH,
    MCX_NODE_M55,
    MCX_NODE_HIFI,
    MCX_NODE_SENS,
    MCX_NODE_CP_SUBSYS,
    MCX_NODE_CP_SUBSYS1,
    MCX_NODE_CP_SUBSYS2,

    MCX_NODE_CP,

    MCX_NODE_QTY
} mcx_node_id_t;

/* Opaque 8-bit service channel ("port"); values defined by the application. */
typedef uint8_t mcx_type_t;

/* Master-service wire protocol on MCX_TYPE_ALLOC_CHANNEL: first byte is an
 * opcode (mcx_master_op_t) multiplexing type-alloc (req/rsp) and reg-notify
 * (one-way). Fixed-width fields keep the structs layout-stable across cores. */
typedef enum {
    MCX_MASTER_OP_TYPE_ALLOC = 0,   /* request a type by name (req/rsp)       */
    MCX_MASTER_OP_REG_NOTIFY = 1,   /* receive-readiness transition (one-way) */
} mcx_master_op_t;

typedef struct {
    uint8_t  op;                          /* MCX_MASTER_OP_TYPE_ALLOC          */
    uint8_t  reserved[3];                 /* keep 4-byte alignment             */
    char     name[MCX_TYPE_NAME_MAX_LEN]; /* requested service name (NUL-term) */
} mcx_type_alloc_req_t;

typedef struct {
    int32_t  status;                      /* mcx_status_t result of allocation */
    uint8_t  type;                        /* assigned type when status==MCX_OK */
    uint8_t  reserved[3];                 /* keep 4-byte alignment             */
} mcx_type_alloc_rsp_t;

typedef enum {
    MCX_REG_KIND_RECV_REQUEST = 0,
    MCX_REG_KIND_RECV_SEND    = 1,
    MCX_REG_KIND_QTY,
} mcx_reg_kind_t;

#define MCX_REG_NOTIFY_LEN_V0    (4u)
#define MCX_REG_NOTIFY_LEN_V1    (8u)
#define MCX_REG_NOTIFY_VER       (1u)

typedef struct {
    uint8_t  op;                          /* MCX_MASTER_OP_REG_NOTIFY          */
    uint8_t  type;                        /* service type whose readiness changed */
    uint8_t  node;                        /* reporting DSP core (mcx_node_id_t)*/
    uint8_t  registered;                  /* 1 = open + callback, 0 = not ready */
    uint8_t  kind;                        /* mcx_reg_kind_t of this callback   */
    uint8_t  ver;                         /* MCX_REG_NOTIFY_VER of the sender  */
    uint8_t  reserved[2];                 /* keep 4-byte alignment             */
} mcx_reg_notify_t;

/* Opaque 32-bit endpoint handle. Bit layout (LSB first):
 *   [7:0] type, [15:8] node, [23:16] domain, [31:24] tag (0xEC validity). */
typedef uint32_t mcx_endpoint_t;

#define MCX_ENDPOINT_NULL        ((mcx_endpoint_t)0u)
#define MCX_DOMAIN_LOCAL         (0u)
#define MCX_ENDPOINT_TAG         (0xECu)

#define MCX_ENDPOINT_ENCODE(domain, node, type)                  \
    ( ((mcx_endpoint_t)MCX_ENDPOINT_TAG << 24)                   \
    | (((mcx_endpoint_t)(domain) & 0xFFu) << 16)                 \
    | (((mcx_endpoint_t)(node)   & 0xFFu) << 8)                  \
    | ((mcx_endpoint_t)(type)    & 0xFFu) )

#define MCX_ENDPOINT_TYPE(ep)    ((mcx_type_t)((ep) & 0xFFu))
#define MCX_ENDPOINT_NODE(ep)    ((mcx_node_id_t)(((ep) >> 8) & 0xFFu))
#define MCX_ENDPOINT_DOMAIN(ep)  (((ep) >> 16) & 0xFFu)
#define MCX_ENDPOINT_TAG_OF(ep)  (((ep) >> 24) & 0xFFu)
#define MCX_ENDPOINT_IS_VALID(ep) (MCX_ENDPOINT_TAG_OF(ep) == MCX_ENDPOINT_TAG)

/* Non-blocking request handle, filled by *_i() APIs and consumed by
 * mcx_test() / mcx_wait() / mcx_cancel(). */
typedef enum {
    MCX_REQUEST_STATE_IDLE = 0,
    MCX_REQUEST_STATE_PENDING,    /* in flight, completion not yet seen      */
    MCX_REQUEST_STATE_COMPLETE,   /* completed, result available             */
    MCX_REQUEST_STATE_CANCELLED,  /* cancelled by mcx_cancel()               */
} mcx_request_state_t;

/* Block forever in mcx_wait() (mirrors MCAPI_TIMEOUT_INFINITE). */
#define MCX_WAIT_FOREVER  ((uint32_t)0xFFFFFFFFu)

typedef struct {
    uint32_t            magic;        /* validity marker (MCX_MSG_MAGIC)      */
    mcx_request_state_t state;        /* current lifecycle state              */
    uint32_t            sequence;     /* matches mcx_message_t.sequence       */
    int32_t             context_index;/* slot in g_async_request_contexts     */
    mcx_status_t        result;       /* final completion status              */
    void               *recv_buf;     /* optional caller buffer for response  */
    uint32_t            recv_capacity;/* size of recv_buf in bytes            */
    uint32_t            recv_len;     /* bytes actually written to recv_buf   */
} mcx_request_t;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t type;
    uint32_t flags;
    uint32_t src_node;
    uint32_t dst_node;
    uint32_t sequence;
    uint32_t payload_len;
    uint32_t qos;
    uint32_t group_id;
    uint32_t extension_len;
    uint8_t extension[];
    /* Payload data follows the extension header */
} mcx_message_t;

_Static_assert(sizeof(mcx_message_t) % 4 == 0, "mcx_message_t must be 4-byte aligned");

typedef struct {
    uint32_t magic;
    uint32_t type;
    uint32_t dst_node;
    uint32_t sequence;
    uint32_t flags;
} mcx_response_context_t;

typedef mcx_status_t(*mcx_transport_recv_cb_t)(const mcx_message_t *msg);
typedef void(*mcx_message_recv_send_cb_t)(void *buf, uint32_t len);
typedef void(*mcx_message_recv_request_cb_t)(void *response_ctx, void *buf, uint32_t len);
typedef void(*mcx_message_async_cb_t)(void *buf, uint32_t len, void *user_data);
extern const mcx_node_id_t g_mcx_node;

typedef enum {
    MCX_MAILBOX_SEND,
    MCX_MAILBOX_RECV_SEND,
    MCX_MAILBOX_REQ,
    MCX_MAILBOX_RECV_REQ,
    MCX_MAILBOX_RECV_RESPONSE,
} mcx_mailbox_type_t;

typedef struct {
    bool in_use;
    bool cancelled;  /* set by mcx_cancel(); dispatcher skips send and frees slot */
    uint32_t sequence;
    mcx_message_async_cb_t cb;
    void *user_data;
    /* Optional back-pointer to a caller-owned asynchronous request handle. */
    mcx_request_t *req;
} mcx_async_request_context_t;

typedef struct {
    mcx_mailbox_type_t type;
    mcx_message_t *msg;
    mcx_message_async_cb_t cb;
    void *user_data;
    int32_t context_index;
} mcx_mailbox_t;

typedef struct {
    mcx_status_t (*init)(void *config);
    mcx_status_t (*deinit)(void);
    mcx_status_t (*send)(mcx_message_t *msg, uint32_t timeout_ms);
    mcx_status_t (*register_recv_cb)(mcx_transport_recv_cb_t recv_cb);
    uint32_t     (*get_max_msg_size)(void);
    unsigned int (*received_handler)(const void *data, unsigned int len);
    void         (*send_done_handler)(const void *data, unsigned int len);
} mcx_transport_ops_t;

typedef struct {
    bool (*is_running)(mcx_node_id_t node);
    bool (*is_opened)(mcx_node_id_t node);
    mcx_status_t (*open)(mcx_node_id_t node);
    mcx_status_t (*close)(mcx_node_id_t node);
} mcx_node_ops_t;

#ifdef __cplusplus
}
#endif
#endif
