/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef _RWNX_TXRX_DEBUG_H_
#define _RWNX_TXRX_DEBUG_H_

#include "lmac_msg.h"

// Indicate this is a 802.11 mgmt frame, otherwise is a 802.3 data frame.
#define RWNX_TXRX_DBG_MGMT  (1U << 0)
// Indicate this is a TX frame, otherwise is a RX frame.
#define RWNX_TXRX_DBG_TX    (1U << 1)

/*
 * RX key frame must be a single frame. If it is an AMSDU, it will be
 * deaggregated before printing. The RX key frame will not exceed this limit.
 */
#define RWNX_KEY_FRAME_RX_MAX_LEN  600

/*
 * TX key frame debugging currently does not take AMSDU into account, so it
 * is processed as a single frame. The TX key frame will not exceed this limit.
 */
#define RWNX_KEY_FRAME_TX_MAX_LEN  600

/**
 * rwnx_txrx_debug_trace - Print key frame debug info from a TX or RX frame.
 *
 * @frame: TX/RX frame buffer (802.11 MAC or 802.3 ETH header).
 * @frame_len: Length of the frame.
 * @flag: Bitmap to identify the frame type.
 * @tx_status: Raw value of union rwnx_hw_txstatus for TX, 0 for RX.
 * @rssi: RX frame RSSI reported by the HW rx vector (rx_vect1.rssi1),
 *        printed for RX frames (data and mgmt); pass 0 for TX.
 * Returns: 0 on success, -1 on failure.
 */
int rwnx_txrx_debug_trace(const u8 *frame, u16 frame_len, u8 flag, u32 tx_status, s8 rssi);

/**
 * rwnx_txrx_sm_mgt_trace - Print FW internal SM management frame info during connection process
 *
 * Parses the 802.11 management frame embedded in the SM_MGT_FRAME_IND
 * indication and prints a formatted trace line.
 *
 * @ind: Pointer to sm_mgt_frame_ind structure from firmware.
 */
void rwnx_txrx_sm_mgt_trace(struct sm_mgt_frame_ind *ind);

/**
 * rwnx_tx_data_trace - Print TX debug info for key data frames (802.3).
 *
 * Filters for ARP, IP, and EAPOL ethertypes and delegates to
 * rwnx_txrx_debug_trace() with the TX flag set.
 *
 * @buf: TX frame buffer with 802.3 header.
 * @len: Length of the frame.
 * @tx_status: Raw value of union rwnx_hw_txstatus.
 */
void rwnx_tx_data_trace(const u8 *buf, u16 len, u32 tx_status);

/**
 * rwnx_rx_data_trace - Print RX debug info for key data frames (802.3).
 *
 * Filters for EAPOL, ARP, and IP ethertypes and delegates to
 * rwnx_txrx_debug_trace() with the RX flag (tx_status = 0).
 *
 * @buf: RX frame buffer with 802.3 header.
 * @len: Length of the frame.
 * @rssi: RSSI reported by the HW rx vector (rx_vect1.rssi1).
 */
void rwnx_rx_data_trace(const u8 *buf, u16 len, s8 rssi);

#endif
