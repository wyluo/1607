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

#include "mcx.h"
#include "mcx_comm.h"
#include "mcx_example.h"
#include <string.h>

static POSSIBLY_UNUSED void mcx_example_recv_send_cb(void *buf, uint32_t len)
{
    MCX_LOG_I("mcx_example_recv_send_cb: %s, %d", (char *)buf, len);
}

static POSSIBLY_UNUSED void mcx_example_recv_request_cb(void *response_ctx, void *buf, uint32_t len)
{
    const char rsp_ptr[] = "response";
    mcx_status_t status = MCX_OK;
    MCX_LOG_I("mcx_example_recv_request_cb: %s, %d", (char *)buf, len);

    /* Reply through the response context (MCAPI-style: no endpoint needed,
     * the destination is recovered from response_ctx). */
    mcx_respond(response_ctx, (const uint8_t *)rsp_ptr, sizeof(rsp_ptr), &status);
    if (status != MCX_OK) {
        MCX_LOG_E("mcx_respond failed: %d", status);
    }
}

static POSSIBLY_UNUSED void mcx_example_async_cb(void *buf, uint32_t len, void *user_data)
{
    MCX_LOG_I("mcx_example_async_cb: %s, %d, %p", (char *)buf, len, user_data);
    MCX_LOG_I("send async cb success");
}

static POSSIBLY_UNUSED void mcx_example_req_async_cb(void *buf, uint32_t len, void *user_data)
{
    MCX_LOG_I("mcx_example_req_async_cb: %s, %d, %p", (char *)buf, len, user_data);
    MCX_LOG_I("request async cb success");
}

void mcx_example_init(void)
{
    /* Resolve the "demo" service type via the master. */
    mcx_type_t   demo_type = 0;
    mcx_status_t alloc_status = MCX_OK;
    mcx_type_alloc(MCX_TYPE_NAME_DEMO, &demo_type, &alloc_status);
    if (alloc_status != MCX_OK) {
        MCX_LOG_E("mcx_type_alloc(\"%s\") failed: %d", MCX_TYPE_NAME_DEMO, alloc_status);
        return;
    }

#define MCX_LINK(node_a, node_b, node_ops, transport_ops)                     \
    do {                                                                      \
        mcx_status_t   status = MCX_OK;                                       \
        mcx_endpoint_t ep =                                                   \
            mcx_endpoint_get(MCX_PEER_NODE(node_a, node_b),                   \
                             demo_type, &status);                             \
        if (status != MCX_OK) {                                               \
            MCX_LOG_E("mcx_endpoint_get failed: %d", status);                 \
            break;                                                            \
        }                                                                     \
        mcx_recv_send_register(ep, mcx_example_recv_send_cb, &status);        \
        if (status != MCX_OK) {                                               \
            MCX_LOG_E("mcx_recv_send_register failed: %d", status);           \
        }                                                                     \
        mcx_recv_request_register(ep, mcx_example_recv_request_cb, &status);  \
        if (status != MCX_OK) {                                               \
            MCX_LOG_E("mcx_recv_request_register failed: %d", status);        \
        }                                                                     \
        mcx_open(ep, &status);                                                \
        if (status != MCX_OK) {                                               \
            MCX_LOG_E("mcx_open failed: %d", status);                         \
        } else {                                                              \
            mcx_wait_opened(ep, 1000, &status);                               \
            if (status != MCX_OK) {                                           \
                MCX_LOG_E("mcx_wait_opened failed: %d", status);              \
            }                                                                 \
        }                                                                     \
    } while (0);
#include "mcx_link_table.h"
#undef MCX_LINK
}

/* Zero-copy send demo: alloc on MCX heap, fill in place, send without memcpy. */
void mcx_example_send_zero_copy(void)
{
    POSSIBLY_UNUSED const char zc_payload[] = "zero-copy send test!";
    POSSIBLY_UNUSED uint32_t zc_len = sizeof(zc_payload);
    POSSIBLY_UNUSED mcx_status_t status = MCX_OK;

    mcx_type_t demo_type = 0;
    mcx_type_alloc(MCX_TYPE_NAME_DEMO, &demo_type, &status);
    if (status != MCX_OK) {
        MCX_LOG_E("mcx_type_alloc(\"%s\") failed: %d", MCX_TYPE_NAME_DEMO, status);
        return;
    }

#define MCX_LINK(node_a, node_b, node_ops, transport_ops)                     \
    do {                                                                      \
        POSSIBLY_UNUSED mcx_endpoint_t ep =                                   \
            mcx_endpoint_get(MCX_PEER_NODE(node_a, node_b),                   \
                             demo_type, &status);                             \
        if (status != MCX_OK) {                                               \
            MCX_LOG_E("zc: mcx_endpoint_get failed: %d", status);             \
            break;                                                            \
        }                                                                     \
                                                                              \
        mcx_message_t *msg = mcx_msg_alloc(demo_type,                         \
                                           MCX_PEER_NODE(node_a, node_b),     \
                                           zc_len, 0);                        \
        if (msg == NULL) {                                                    \
            MCX_LOG_E("zc: mcx_msg_alloc failed");                            \
            break;                                                            \
        }                                                                     \
                                                                              \
        uint8_t *payload = mcx_msg_payload_ptr(msg);                          \
        memcpy(payload, zc_payload, zc_len);                                  \
                                                                              \
        mcx_msg_send(msg, &status);                                           \
        if (status != MCX_OK) {                                               \
            MCX_LOG_E("zc: mcx_msg_send failed: %d", status);                 \
        } else {                                                              \
            MCX_LOG_I("zc: mcx_msg_send ok, len=%d", zc_len);                 \
        }                                                                     \
        mcx_msg_free(msg);                                                    \
    } while (0);
#include "mcx_link_table.h"
#undef MCX_LINK
}

void mcx_example_deinit(void)
{
    /* Re-resolve the "demo" type (cached on DSP cores after init). */
    mcx_type_t   demo_type = 0;
    mcx_status_t alloc_status = MCX_OK;
    mcx_type_alloc(MCX_TYPE_NAME_DEMO, &demo_type, &alloc_status);
    if (alloc_status != MCX_OK) {
        MCX_LOG_E("mcx_type_alloc(\"%s\") failed: %d", MCX_TYPE_NAME_DEMO, alloc_status);
        return;
    }

#define MCX_LINK(node_a, node_b, node_ops, transport_ops)                     \
    do {                                                                      \
        mcx_status_t   status = MCX_OK;                                       \
        mcx_endpoint_t ep =                                                   \
            mcx_endpoint_get(MCX_PEER_NODE(node_a, node_b),                   \
                             demo_type, &status);                             \
        if (status != MCX_OK) {                                               \
            MCX_LOG_E("mcx_endpoint_get failed: %d", status);                 \
            break;                                                            \
        }                                                                     \
        mcx_recv_send_register(ep, NULL, &status);                            \
        mcx_recv_request_register(ep, NULL, &status);                         \
        mcx_close(ep, &status);                                               \
        if (status != MCX_OK) {                                               \
            MCX_LOG_E("mcx_close failed: %d", status);                        \
        }                                                                     \
    } while (0);
#include "mcx_link_table.h"
#undef MCX_LINK
}

void mcx_example_main(void)
{
    POSSIBLY_UNUSED const char ptr1[] = "send command test!";
    POSSIBLY_UNUSED const char ptr2[] = "send async command test!";
    POSSIBLY_UNUSED const char ptr3[] = "request command test!";
    POSSIBLY_UNUSED const char ptr4[] = "request async command test!";

    POSSIBLY_UNUSED uint8_t  resp[32] = {0};
    POSSIBLY_UNUSED uint32_t resp_len = sizeof(resp);
    POSSIBLY_UNUSED mcx_status_t status = MCX_OK;

    /* Resolve the "demo" service type (cached on DSP cores after init). */
    mcx_type_t demo_type = 0;
    mcx_type_alloc(MCX_TYPE_NAME_DEMO, &demo_type, &status);
    if (status != MCX_OK) {
        MCX_LOG_E("mcx_type_alloc(\"%s\") failed: %d", MCX_TYPE_NAME_DEMO, status);
        mcx_example_deinit();
        return;
    }

#define MCX_LINK(node_a, node_b, node_ops, transport_ops)                     \
    do {                                                                      \
        mcx_endpoint_t ep =                                                   \
            mcx_endpoint_get(MCX_PEER_NODE(node_a, node_b),                   \
                             demo_type, &status);                             \
        if (status != MCX_OK) {                                               \
            MCX_LOG_E("mcx_endpoint_get failed: %d", status);                 \
            break;                                                            \
        }                                                                     \
                                                                              \
        /* 1. Blocking fire-and-forget send. */                               \
        mcx_send(ep, (const uint8_t *)ptr1, sizeof(ptr1), &status);           \
        if (status != MCX_OK) { MCX_LOG_E("mcx_send failed: %d", status); }   \
                                                                              \
        /* 2. Async send (_i) + wait on the submission handle. */            \
        {                                                                     \
            mcx_request_t req;                                                \
            mcx_send_i(ep, (const uint8_t *)ptr2, sizeof(ptr2),               \
                       mcx_example_async_cb, NULL, &req, &status);            \
            if (status != MCX_OK) {                                           \
                MCX_LOG_E("mcx_send_i failed: %d", status);                   \
            } else {                                                          \
                mcx_wait(&req, 500, &status);                                 \
                MCX_LOG_I("mcx_send_i wait done: %d", status);                \
            }                                                                 \
        }                                                                     \
                                                                              \
        /* 3. Blocking request/response. */                                   \
        resp_len = sizeof(resp);                                              \
        mcx_request(ep, (const uint8_t *)ptr3, sizeof(ptr3),                  \
                    resp, &resp_len, 500, &status);                           \
        if (status == MCX_OK) {                                               \
            MCX_LOG_I("mcx_request resp: len=%d, data=%s", resp_len, resp);   \
        } else {                                                              \
            MCX_LOG_E("mcx_request failed: %d", status);                      \
        }                                                                     \
                                                                              \
        /* 4. Non-blocking request (_i) + wait on the bound buffer. */        \
        {                                                                     \
            mcx_request_t req = {0};                                          \
            uint8_t       arsp[32] = {0};                                     \
            /* Bind the response buffer before issuing the request. */        \
            req.recv_buf      = arsp;                                         \
            req.recv_capacity = sizeof(arsp);                                 \
            mcx_request_i(ep, (const uint8_t *)ptr4, sizeof(ptr4),            \
                          mcx_example_req_async_cb, NULL, &req, &status);     \
            if (status != MCX_OK) {                                           \
                MCX_LOG_E("mcx_request_i failed: %d", status);                \
            } else {                                                          \
                if (mcx_wait(&req, 1000, &status)) {                          \
                    MCX_LOG_I("mcx_request_i done: status=%d, len=%d, data=%s",\
                              status, req.recv_len, arsp);                    \
                } else {                                                      \
                    MCX_LOG_E("mcx_request_i wait timeout: %d", status);      \
                    mcx_cancel(&req, &status);                                \
                }                                                             \
            }                                                                 \
        }                                                                     \
    } while (0);
#include "mcx_link_table.h"
#undef MCX_LINK
}
