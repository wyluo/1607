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
#include "plat_types.h"
#include "arm_cmse.h"
#include "hal_location.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_uart.h"
#include "string.h"
#include "tz_trace.h"
#ifdef USE_TRACE_ID
#include "hal_trace_id.h"
#endif

#ifdef DEBUG
static struct CMNS_TRC_BUF *ns_trc_buf;
static uint32_t ns_trc_buf_len;
static NS_TRACE_APP_NOTIFY_T ns_trc_notif_cb;
static NS_TRACE_APP_OUTPUT_T ns_trc_output_cb;
static bool ns_started;
static bool ns_printing;

struct NS_SP_CTX {
    uint32_t ctrl_ns;
    uint32_t sp_ns;
    uint32_t splim_ns;
    bool     is_psp;
};

static void ns_sp_prepare(uint32_t new_sp, struct NS_SP_CTX *ctx)
{
    ctx->ctrl_ns = __TZ_get_CONTROL_NS();
    uint32_t ipsr = __get_IPSR();
    int in_handler = (ipsr != 0);

    if (in_handler) {
        /* Handler mode：NS must use MSP_NS */
        ctx->is_psp = false;
        ctx->sp_ns = __TZ_get_MSP_NS();
        ctx->splim_ns = __TZ_get_MSPLIM_NS();
        __TZ_set_MSP_NS(new_sp + CMNS_TRC_STACK_SZ);
        __TZ_set_MSPLIM_NS(new_sp);
        __ISB();
    } else {
        /* Thread mode：depend on SPSEL or force select*/
        uint32_t sp_sel = (ctx->ctrl_ns >> 1) & 1;

        if (sp_sel == 0) {
            ctx->is_psp = false;
            ctx->sp_ns = __TZ_get_MSP_NS();
            ctx->splim_ns = __TZ_get_MSPLIM_NS();
            __TZ_set_MSP_NS(new_sp + CMNS_TRC_STACK_SZ);
            __TZ_set_MSPLIM_NS(new_sp);
            __ISB();
        } else {
            ctx->is_psp = true;
            ctx->sp_ns = __TZ_get_PSP_NS();
            ctx->splim_ns = __TZ_get_PSPLIM_NS();
            __TZ_set_PSP_NS(new_sp + CMNS_TRC_STACK_SZ);
            __TZ_set_PSPLIM_NS(new_sp);
            __ISB();
        }
    }
}

static void ns_sp_restore(const struct NS_SP_CTX *ctx)
{
    if (ctx->is_psp == true) {
        __TZ_set_PSP_NS(ctx->sp_ns);
        __TZ_set_PSPLIM_NS(ctx->splim_ns);
    } else {
        __TZ_set_MSP_NS(ctx->sp_ns);
        __TZ_set_MSPLIM_NS(ctx->splim_ns);
    }
    __TZ_set_CONTROL_NS(ctx->ctrl_ns);
}

static int cmse_trace_global_tag_handler(char *buf, unsigned int buf_len)
{
#ifdef USE_TRACE_ID
    uint32_t id = hal_trace_get_tag(buf);
    hal_trace_set_tag(buf, SET_BITFIELD(id, TAG_VAL_SECURE, TAG_VAL_SECURE_SE));
    return (int)id;
#endif

    unsigned int len;
    const char tag[] = "SE/";
    const unsigned int tag_len = sizeof(tag) - 1;

    if (buf_len) {
        len = (buf_len <= tag_len) ? buf_len : tag_len;
        memcpy(buf, tag, len);
        return len;
    }

    return 0;
}

static void cmse_trace_notify_handler(enum HAL_TRACE_STATE_T state)
{
    struct NS_SP_CTX ctx;
    if (ns_trc_notif_cb) {
        if (ns_printing)
            return;
        ns_printing = true;

        uint32_t lock = int_lock_global();
        ns_sp_prepare((uint32_t)ns_trc_buf->stack, &ctx);
        ns_trc_notif_cb(state);
        ns_sp_restore(&ctx);
        int_unlock_global(lock);
        ns_printing = false;
    }
}

static void cmse_trace_output_handler(const unsigned char *buf, unsigned int len)
{
    struct NS_SP_CTX ctx;

    if (!ns_started) {
        hal_uart_printf_output(buf, len);
        return;
    }

    if (ns_trc_buf && ns_trc_buf_len && ns_trc_output_cb) {
        if (len > ns_trc_buf_len) {
            len = ns_trc_buf_len;
        }
        if (ns_printing)
            return;
        ns_printing = true;
        memcpy(ns_trc_buf->buf, buf, len);

        uint32_t lock = int_lock_global();
        ns_sp_prepare((uint32_t)ns_trc_buf->stack, &ctx);
        ns_trc_output_cb(ns_trc_buf->buf, len);
        ns_sp_restore(&ctx);
        int_unlock_global(lock);
        ns_printing = false;
    }
}

void cmse_trace_init(void)
{
    hal_uart_printf_init();
    hal_trace_global_tag_register(cmse_trace_global_tag_handler);
    hal_trace_app_register(HAL_TRACE_APP_REG_ID_0, cmse_trace_notify_handler, cmse_trace_output_handler);
}

void cmse_set_ns_start_flag(int started)
{
    if (started) {
        while (hal_uart_printf_busy());
    }
    ns_started = !!started;
}
#endif

CMSE_API
int TZ_cmse_register_ns_trace_callback_S(struct CMNS_TRC_BUF *buf,
                HAL_TRACE_APP_NOTIFY_T notif_cb, HAL_TRACE_APP_OUTPUT_T out_cb)
{
#ifdef DEBUG
    uint32_t len = sizeof(struct CMNS_TRC_BUF);
    buf = cmse_check_address_range(buf, len, CMSE_NONSECURE);
    if (!buf) {
        return 1;
    }
    ns_trc_buf = (struct CMNS_TRC_BUF *)buf;
    ns_trc_buf_len = CMNS_TRC_BUF_SZ;
    ns_trc_notif_cb = (NS_TRACE_APP_NOTIFY_T)cmse_nsfptr_create(notif_cb);
    ns_trc_output_cb = (NS_TRACE_APP_OUTPUT_T)cmse_nsfptr_create(out_cb);
#endif
    return 0;
}
