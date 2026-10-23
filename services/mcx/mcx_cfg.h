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
#ifndef __MCX_CFG_H__
#define __MCX_CFG_H__

#include "hal_trace.h"

/* MCX_LOG_TAG: fixed, greppable prefix prepended to every MCX log line.
 * Search any MCX log with the literal keyword "MCX|" or the regex "MCX\|".
 * Each level keeps the tag for uniform filtering across all output backends. */
#ifndef MCX_LOG_TAG
#define MCX_LOG_TAG "MCX|"
#endif

/* MCX_VERBOSE_TRACE: 1 enables MCX_LOG_D debug logs; 0 compiles them out.
 * MCX_LOG_I/W/E are always-on regardless of this switch. */
#ifndef MCX_VERBOSE_TRACE
#define MCX_VERBOSE_TRACE 0
#endif

#if MCX_VERBOSE_TRACE
#define MCX_LOG_D(str, ...) TR_DEBUG(TR_MOD(MCX), MCX_LOG_TAG str, ##__VA_ARGS__)
#else
#define MCX_LOG_D(str, ...) do { } while (0)
#endif
#define MCX_LOG_I(str, ...) TR_INFO(TR_MOD(MCX), MCX_LOG_TAG str, ##__VA_ARGS__)
#define MCX_LOG_W(str, ...) TR_WARN(TR_MOD(MCX), MCX_LOG_TAG str, ##__VA_ARGS__)
#define MCX_LOG_E(str, ...) TR_ERROR(TR_MOD(MCX), MCX_LOG_TAG str, ##__VA_ARGS__)

#ifndef MCX_MSG_BUFFER_SIZE
#define MCX_MSG_BUFFER_SIZE (4 * 1024)
#endif

/* Max concurrently registered (type, node) endpoints the framework tracks. */
#ifndef MCX_REG_TABLE_MAX_NUM
#define MCX_REG_TABLE_MAX_NUM 32
#endif

#ifndef MCX_THREAD_STACK_SIZE
#define MCX_THREAD_STACK_SIZE (3 * 1024)
#endif

/* Dynamic type allocation (master-arbitrated): apps request a type by name
 * via mcx_type_alloc(); the master core owns the name->type table. */
#ifndef MCX_TYPE_ALLOC_CHANNEL
#define MCX_TYPE_ALLOC_CHANNEL 0xFFu      /* reserved channel of the alloc service */
#endif

#ifndef MCX_TYPE_ALLOC_BASE
#define MCX_TYPE_ALLOC_BASE 1u            /* first type value handed out           */
#endif

#ifndef MCX_TYPE_ALLOC_MAX_NUM
#define MCX_TYPE_ALLOC_MAX_NUM 32         /* name->type table capacity             */
#endif

#ifndef MCX_TYPE_NAME_MAX_LEN
#define MCX_TYPE_NAME_MAX_LEN 24          /* service name length incl. NUL         */
#endif

#ifndef MCX_TYPE_ALLOC_TIMEOUT_MS
#define MCX_TYPE_ALLOC_TIMEOUT_MS 2000u   /* DSP wait for master to answer         */
#endif

#ifndef MCX_REG_WAIT_TIMEOUT_MS
#define MCX_REG_WAIT_TIMEOUT_MS 2000u     /* master wait for peer reg before fail  */
#endif

#ifndef MCX_REG_WAIT_POLL_MS
#define MCX_REG_WAIT_POLL_MS 5u           /* poll interval during reg wait         */
#endif

/* Send-path fallback wait for peer node boot (when mcx_wait_opened() skipped). */
#ifndef MCX_NODE_WAIT_TIMEOUT_MS
#define MCX_NODE_WAIT_TIMEOUT_MS 1000u
#endif

#ifndef MCX_NODE_WAIT_POLL_MS
#define MCX_NODE_WAIT_POLL_MS 100u
#endif

#define MCX_MSG_MAGIC 0x4D435858

#endif
