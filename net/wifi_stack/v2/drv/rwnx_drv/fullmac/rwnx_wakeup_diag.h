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

#ifndef _RWNX_WAKEUP_DIAG_H_
#define _RWNX_WAKEUP_DIAG_H_

#ifdef CONFIG_WIFI_WAKEUP_DIAG

#include <stdbool.h>

/* Forward declarations */
struct rwnx_hw;
struct ipc_e2a_msg;
struct net_buf_struct;

/* Wakeup diag context. */
struct rwnx_wakeup_diag {
    /* Report wakeup source to the upper layer */
    bool report_en;
    /* A wakeup event is pending for processing */
    bool evt_pending;
    /* First IPC status read in rwnx_task() while a wakeup is pending */
    u32 ipc_status;
};

/**
 * rwnx_wakeup_report_enable() - Enable or disable wakeup source reporting.
 *
 * When disable, wakeup source is still parsed and printed, but not reported
 * to upper layer.
 *
 * @rwnx_hw: Main driver data
 * @enable:  true to report the wakeup with classified source, false to suppress it
 *
 * @return None
 */
void rwnx_wakeup_report_enable(struct rwnx_hw *rwnx_hw, bool enable);

/**
 * rwnx_wakeup_mark_new_evt() - Mark that a new wakeup event occurred.
 *
 * IRQ/tasklet safe. Reset the IPC status to avoid reporting a stale value
 * for a later other source wakeup.
 *
 * @rwnx_hw: Main driver data
 *
 * @return None
 */
void rwnx_wakeup_mark_new_evt(struct rwnx_hw *rwnx_hw);

/**
 * rwnx_wakeup_record_ipc_status() - Record the first IPC status of the run.
 *
 * No-op unless a wakeup is pending, so the normal IRQ path is not impacted.
 *
 * @rwnx_hw: Main driver data
 * @status:  IPC status read in rwnx_task() for the pending wakeup
 *
 * @return None
 */
void rwnx_wakeup_record_ipc_status(struct rwnx_hw *rwnx_hw, u32 status);

/**
 * rwnx_wakeup_check_msg() - Check if the wakeup is coming from a message.
 *
 * If a wakeup is pending it is cleared and reported as a message wakeup
 * carrying the IPC message id.
 *
 * @rwnx_hw: Main driver data
 * @msg:     IPC message that woke the MCU (may be NULL)
 *
 * @return None
 */
void rwnx_wakeup_check_msg(struct rwnx_hw *rwnx_hw, struct ipc_e2a_msg *msg);

/**
 * rwnx_wakeup_check_data() - Check if the wakeup is coming from a data frame.
 *
 * If a wakeup is pending it is cleared, parsed/printed and reported as a
 * DATA wakeup with the frame payload.
 *
 * @rwnx_hw: Main driver data
 * @net_buf: Received frame buffer
 *
 * @return None
 */
void rwnx_wakeup_check_data(struct rwnx_hw *rwnx_hw, struct net_buf_struct *net_buf);

/**
 * rwnx_wakeup_check_mgmt() - Check if the wakeup is coming from a management frame.
 *
 * If a wakeup is pending it is cleared and reported as a MGMT wakeup.
 *
 * @rwnx_hw: Main driver data
 * @net_buf: Received frame buffer
 *
 * @return None
 */
void rwnx_wakeup_check_mgmt(struct rwnx_hw *rwnx_hw, struct net_buf_struct *net_buf);

/**
 * rwnx_wakeup_check_unspec() - Check if the wakeup is coming from an unspecific source.
 *
 * Check if the wakeup event is pending at the end of rwnx_task(); if still
 * pending, clear it and report other source wakeup carrying the first IPC status.
 *
 * @rwnx_hw: Main driver data
 *
 * @return None
 */
void rwnx_wakeup_check_unspec(struct rwnx_hw *rwnx_hw);

#endif /* CONFIG_WIFI_WAKEUP_DIAG */

#endif /* _RWNX_WAKEUP_DIAG_H_ */
