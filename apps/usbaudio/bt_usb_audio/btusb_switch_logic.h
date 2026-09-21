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
#ifndef _BTUSB_SWITCH_LOGIC_H_
#define _BTUSB_SWITCH_LOGIC_H_

#include <stdint.h>
#include <stdbool.h>
#include "btusb_audio.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Pure decision logic of the btusb_switch()/stack-ready-release state machine.
 * No rtos/bt-stack dependency is allowed in this file.
 */

/* actions the caller (btusb_audio.c) must map to real side effects */
enum BTUSB_LOGIC_ACT {
    BTUSB_LOGIC_ACT_NONE = 0,   /* nothing to do */
    BTUSB_LOGIC_ACT_SET_MODE,   /* stack not ready & no bt-side work: only sync mode state */
    BTUSB_LOGIC_ACT_PEND,       /* stack not ready: sync state, do usb-side action, defer bt-side */
    BTUSB_LOGIC_ACT_PROCESS,    /* stack ready: caller must queue the real switch
                                 * to its serialized execution context (the real
                                 * switch path calls into bt stack and may block,
                                 * it must not run on an arbitrary caller thread) */
};

struct BTUSB_LOGIC_CTX {
    enum BTUSB_MODE mode;     /* current ui mode */
    enum BTUSB_MODE pending;  /* deferred mode waiting for stack, INVALID if none */
    bool usb_is_on;
    bool stack_ready;
};

static inline void btusb_logic_reset(struct BTUSB_LOGIC_CTX *ctx)
{
    ctx->mode = BTUSB_MODE_INVALID;
    ctx->pending = BTUSB_MODE_INVALID;
    ctx->usb_is_on = false;
    ctx->stack_ready = false;
}

/*
 * decision of btusb_switch(mode):
 * updates ctx (mode/pending) and tells the caller what to do.
 * BTUSB_LOGIC_ACT_PROCESS does not change ctx: the caller falls through to
 * its original stack-ready path (which itself shortcuts the INVALID cases).
 */
static inline enum BTUSB_LOGIC_ACT btusb_logic_switch(struct BTUSB_LOGIC_CTX *ctx, enum BTUSB_MODE mode)
{
    if (ctx->mode == mode)
    {
        return BTUSB_LOGIC_ACT_NONE;
    }

    if (!ctx->stack_ready)
    {
        /* keep the original power-on semantics: switching to BT mode while
         * usb audio is off has nothing to close and nothing to defer,
         * only sync the mode state for the dongle ui. */
        if ((mode == BTUSB_MODE_BT) && !ctx->usb_is_on)
        {
            ctx->mode = mode;
            return BTUSB_LOGIC_ACT_SET_MODE;
        }

        /* defer the bt-side switch: the caller syncs the mode state and does
         * the usb-audio side action (which never touches bt stack) itself.
         * the pending mode is released by the stack-ready callback, no
         * polling is involved. */
        ctx->pending = mode;
        ctx->mode = mode;
        return BTUSB_LOGIC_ACT_PEND;
    }

    return BTUSB_LOGIC_ACT_PROCESS;
}

/*
 * decision of the stack-ready release:
 * called when the bt stack becomes ready (via app_notify_stack_ready).
 * when it returns BTUSB_LOGIC_ACT_PROCESS, *out_mode is the deferred mode to
 * switch to; the caller must run the real switch path in its own context.
 */
static inline enum BTUSB_LOGIC_ACT btusb_logic_release(struct BTUSB_LOGIC_CTX *ctx, enum BTUSB_MODE *out_mode)
{
    if (ctx->pending != BTUSB_MODE_INVALID)
    {
        *out_mode = ctx->pending;
        ctx->pending = BTUSB_MODE_INVALID;
        return BTUSB_LOGIC_ACT_PROCESS;
    }

    return BTUSB_LOGIC_ACT_NONE;
}

#ifdef __cplusplus
}
#endif
#endif /* _BTUSB_SWITCH_LOGIC_H_ */
