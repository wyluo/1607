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
#ifndef APP_ULL_BIS_H_
#define APP_ULL_BIS_H_

#ifdef ULL_BIS_SUPPORT

#include "app_ull_trans.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief ULL BIS device role.
 *
 * Defines whether the local device acts as the audio source (capturing
 * microphone data and streaming it over BLE ISO) or the audio sink
 * (receiving ISO data and playing it back via I2S).
 */
enum ULL_BIS_ROLE_T {
    ULL_BIS_SOURCE  = 0,    ///< Audio source: capture mic and stream over BIS
    ULL_BIS_SINK    = 1,    ///< Audio sink: receive BIS and play via I2S
    ULL_BIS_ROLE_MAX
};

/**
 * @brief High-priority feature bitmask for ULL BIS.
 *
 * These bits are packed into the ull_bis_hdtp_hb_option field of the
 * vendor HCI command HCI_DBG_SET_LOW_LATENCY_BIG_PARAMS.
 */
enum ULL_BIS_HP_BIT_T {
    /// ULL BIS HDT-E bit, 4M PHY enable
    APP_ULL_BIS_HDT_E_EN       = 0x01, //bit 0

    /// ULL BIG higher band bit
    APP_ULL_BIS_HB_EN          = 0x02, //bit 1

    /// ULL BIS Fast ack enable bit
    APP_ULL_BIS_FA_EN          = 0x04, //bit 2
};

/**
 * @brief Open a ULL BIS audio stream with the given role and configuration.
 *
 * Initializes the internal environment, validates the configuration (invalid
 * enum values fall back to defaults with a trace warning), pre-computes
 * derived timing parameters, allocates the frame cache buffer, and starts
 * the appropriate BLE and audio subsystems:
 * - SOURCE: starts BLE scanning and microphone capture.
 * - SINK:   starts BLE advertising, microphone capture, and I2S playback.
 *
 * @param role The device role (ULL_BIS_SOURCE or ULL_BIS_SINK).
 * @param cfg  Pointer to stream configuration, or NULL to use all defaults.
 *             Individual fields set to 0 also fall back to defaults.
 */
void ull_bis_open(enum ULL_BIS_ROLE_T role, const ull_trans_bis_cfg_t *cfg);

/**
 * @brief Close the currently open ULL BIS audio stream.
 *
 * Stops all BLE and audio subsystems in reverse order of ull_bis_open():
 * stops BLE scanning/advertising, stops and closes the microphone capture
 * stream, stops and closes the I2S playback stream (sink only), re-enables
 * BT sleep, and releases the system frequency request.
 *
 * Safe to call multiple times; a no-op if no stream is currently open.
 */
void ull_bis_close(void);

/**
 * @brief Configure ISO quality reporting (sink side only).
 *
 * Controls the controller-side ISO quality report that, over a window of
 * @p evt_cnt_thr BIG events, reports the CRC-error count and the actual
 * lost-packet count. Reporting is disabled by default.
 *
 * The setting is cached. If the sink stream is already established, it is
 * applied immediately; otherwise it takes effect the next time the sink
 * link is set up. Has no effect in source role.
 *
 * @param enable       true to enable reporting, false to disable.
 * @param evt_cnt_thr  BIG-event span of one stats window (e.g. 0x03E8 = 1000).
 *                     A value of 0 keeps the previously configured span.
 */
void ull_bis_set_iso_quality_report(bool enable, uint16_t evt_cnt_thr);

/**
 * @brief Actively terminate the current ULL BIS (low-latency BIG).
 *
 * Sends the vendor debug HCI command HCI_DBG_TERMINATE_LOW_LATENCY_BIG
 * (0xFE8B) carrying the current BIS handle and the given disconnect reason,
 * then tears down the local audio/data path via ull_bis_close().
 *
 * No-op if no stream is currently open.
 *
 * @param reason  Disconnect reason code (e.g. 0x13 = Remote User Terminated).
 */
void ull_bis_terminate_big(uint8_t reason);

#ifdef __cplusplus
}
#endif

#endif

#endif // APP_ULL_BIS_H_
