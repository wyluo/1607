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

#ifndef _RWNX_HANG_H_
#define _RWNX_HANG_H_

#ifdef CONFIG_WIFI_DIAG
#include "wifi_drv_diag.h"
#include "rwnx_error_dbg.h"
#ifdef WIFI_COMPRESS_TRACE_SUPPORT
#include "ltrace_dump.h"
#endif

/* Size of the LMAC version string placed at the head of the get_info buffer */
#define RWNX_FW_VER_INFO_MAX      12

/* Bit flags to describe the hang type. CMD_TIMEOUT is sticky and may coexist with one of the
 * crash flags (assert/fault/mem-leak) when a timeout is followed by a FW fault. */
#define RWNX_HANG_CMD_TIMEOUT     (1 << 0)
#define RWNX_HANG_ASSERT          (1 << 1)
#define RWNX_HANG_FAULT           (1 << 2)
#define RWNX_HANG_MEM_LEAK        (1 << 3)

struct rwnx_fw_ctxt_record {
    /* FW PC register value */
    uint32_t pc;
    /* FW LR register value */
    uint32_t lr;
    /* FW SP register value */
    uint32_t sp;
};

#ifdef WIFI_COMPRESS_TRACE_SUPPORT
/* Union of the three crash payloads the FW can report. */
union rwnx_fw_crash_info {
    struct {
        struct lmac_assert_info info;
        uint32_t backtrace[LMAC_TRACE_BACKTRACE_NUM];
    } assert;
    struct {
        struct lmac_exception_info info;
        uint32_t regs[LMAC_FAULT_REG_NUM];
        uint32_t backtrace[LMAC_TRACE_BACKTRACE_NUM];
    } exception;
    struct lmac_mem_leak_info mem_leak;
};
#endif

/* Accumulated hang context. crash_info is heap-allocated on demand so that the
 * large union is not resident when no crash has occurred. */
struct rwnx_hang_ctxt {
    /* FW hang type */
    uint32_t hang_type;
    /* FW context records */
    struct rwnx_fw_ctxt_record fw_ctxt[WIFI_FW_BACKTRACE_CNT];
#ifdef WIFI_COMPRESS_TRACE_SUPPORT
    /* FW assert/exception/mem leak info */
    union rwnx_fw_crash_info *crash_info;
#endif
};

#ifdef WIFI_COMPRESS_TRACE_SUPPORT
/**
 * rwnx_hang_save_crash_info() - Save LMAC assert/fault/mem-leak payload.
 *
 * Called by the ltrace_dump fault callback (rwnx_ltrace_fault_handler() in
 * rwnx_utils.c) to store an FW assert/exception/mem-leak dump.
 *
 * @fault_type: ltrace message fault type (LTR_MSG_ASSERT_V2/FAULT_V2/MEM_LEAK)
 * @buf0: LMAC assert/exception/mem-leak info pointer
 * @len0: Buf0 length
 * @buf1: Fault register dump pointer (fault only), unused otherwise
 * @len1: Buf1 length
 * @buf2: Backtrace stack pointer (assert/fault), unused for mem-leak
 * @len2: Buf2 length
 *
 * @return None
 */
void rwnx_hang_save_crash_info(uint32_t fault_type,
                               uint8_t *buf0, uint16_t len0,
                               uint8_t *buf1, uint16_t len1,
                               uint8_t *buf2, uint16_t len2);
#endif

/**
 * rwnx_hang_save_fw_ctxt() - Record FW register snapshot on command timeout.
 *
 * @return None
 */
void rwnx_hang_save_fw_ctxt(void);

/**
 * rwnx_hang_get_info() - Serialise and return the accumulated hang context.
 *
 * Reached from the user layer via rwnx_cntrl_get_hang_info(). Copies the LMAC
 * version plus the hang context into @buf, then frees and zeroes the context so
 * each hang is reported exactly once.
 *
 * @buf: Caller-provided output buffer
 * @buf_len: Total length of @buf
 *
 * @return -1 on parameter error, -2 on no hang recorded, otherwise the bytes written.
 */
int rwnx_hang_get_info(uint8_t *buf, uint32_t buf_len);

#endif /* CONFIG_WIFI_DIAG */
#endif /* _RWNX_HANG_H_ */
