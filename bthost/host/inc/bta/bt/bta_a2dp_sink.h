/****************************************************************************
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

#pragma once

#include "bta_a2dp.h"

/**
 ****************************************************************************************
 *      ____ _____  _         _    ____  ____  ____    ____ ___ _   _ _  __
 *     | __ )_   _|/ \       / \  |___ \|  _ \|  _ \  / ___|_ _| \ | | |/ /
 *     |  _ \ | | / _ \     / _ \   __) | | | | |_) | \___ \| ||  \| | ' /
 *     | |_) || |/ ___ \   / ___ \ / __/| |_| |  __/   ___) | || |\  | . \
 *     |____/ |_/_/   \_\ /_/   \_\_____|____/|_|     |____/___|_| \_|_|\_\
 *
 ****************************************************************************************
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 ****************************************************************************************
 * @brief       Register the a2dp sink callbacks.
 * @param[in]   user: Indicate who registered.
 * @param[in]   callbacks: Pointer to callbacks for handling a2dp sink events.
 ****************************************************************************************
 */
void bta_a2dp_sink_register_callbacks(bt_a2dp_sink_callback_user_t user, bt_a2dp_sink_callbacks_t *callbacks);

/**
 ****************************************************************************************
 * @brief       Register the a2dp revied cmd request delay send response callback.
 * @param[in]   req_delay_cb: Pointer to callbacks for handling a2dp sink events.
 ****************************************************************************************
 */
void bta_a2dp_register_req_delay_rsp_callback(bt_a2dp_cmd_req_delay_rsp_cb req_delay_cb);

/**
 ****************************************************************************************
 * @brief       Get sep info by sequence number.
 * @param[in]   index: sequence number.
 * @param[out]  sep_info:    bt_a2dp_local_sep_info_t
 *               typedef struct {
 *                   uint16_t avdtp_version;
 *                   uint16_t a2dp_version;
 *                   uint16_t support_features;

 *                   uint8_t spec_codec_type;
 *                   uint8_t sub_codec_type;
 *                   uint8_t elem_len;
 *                   uint8_t *elements; //Elements contex shall be copied to avoid dangling pointers or memory leaks.

 *                   uint8_t seid;
 *                   bool discoverable;
 *                   uint8_t freq_mask;
 *                   uint8_t inuse;
 *               } bt_a2dp_local_sep_info_t;
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_a2dp_get_local_sep_info(uint8_t index, bt_a2dp_local_sep_info_t *sep_info);

/**
 ****************************************************************************************
 * @brief       Get A2DP codec info of specified address.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[out]  codec_info: bt_a2dp_codec_info_t.
 *               typedef struct {
 *                   bt_a2dp_codec_type_t codec;
 *                   bt_a2dp_sample_rate_t sample_rate;
 *                   bt_a2dp_frame_duration_t frame_duration;
 *                   bt_a2dp_bits_per_sample_t bits_per_sample;
 *                   bt_a2dp_channel_mode_t channel_mode;
 *                   uint8_t elem_len;
 *                   uint8_t *elements; //Elements contex shall be copied to avoid dangling pointers or memory leaks.
 *              } bt_a2dp_codec_info_t;
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_a2dp_get_config_codec_info(const bt_bdaddr_t *addr, bt_a2dp_codec_info_t *codec_info);

/**
 ****************************************************************************************
 * @brief       Initiate a connection to a2dp source.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_a2dp_connect(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Initiate a disconnection to a2dp source.
 * @param[in]   address: Pointer to the Bluetooth address of peer device
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_a2dp_disconnect(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Determine whether the a2dp sink is connected.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @return      Whether it is the connected.
 ****************************************************************************************
 */
bool bta_a2dp_is_connected(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Determine whether the current connection is initiated actively.
 * @param[in]   address: Pointer to the Bluetooth address of peer device.
 * @return      Whether it is the initiator.
 ****************************************************************************************
 */
bool bta_a2dp_is_initiator(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Determine whether the current is in streaming state.
 * @param[in]   address: Pointer to the Bluetooth address of peer device
 * @return      Whether it is the streaming.
 ****************************************************************************************
 */
bool bta_a2dp_is_streaming(const bt_bdaddr_t *addr);

/**
 ****************************************************************************************
 * @brief       Get a2dp lhdc llc config.
 * @return      llc config.
 ****************************************************************************************
 */
uint8_t bta_a2dp_get_lhdc_llc_config(void);

/**
 ****************************************************************************************
 * @brief       Get a2dp lhdc ext flags.
 * @return      ext flags.
 ****************************************************************************************
 */
bool bta_a2dp_lhdc_get_ext_flags(uint32_t flags);

/**
 ****************************************************************************************
 * @brief       Send delay report by a2dp sink.
 * @param[in]   addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   delay_ms: Time of delay.
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_a2dp_set_delay(const bt_bdaddr_t *addr, uint16_t delay_ms);

/**
 ****************************************************************************************
 * @brief       Accept a2dp custom cmd.
 * @param[in]   bd_addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   cmd: Pointer to callbacks for handling a2dp sink events.
 * @param[in]   accept: Whether to accept.
 * @return      Status of operation.
 ****************************************************************************************
 */
uint8_t bta_a2dp_accept_unknown_cmd(const bt_bdaddr_t *bd_addr, const bt_a2dp_unknown_cmd_t *cmd, bool accept);

/**
 ****************************************************************************************
 * @brief       Get A2DP stream state of specific mobile device address.
 * @param[in]   addr: Specify the mobile device address to get A2DP stream state.
 * @param[out]  a2dp_state: Pointer to A2DP stream state.
 * @return      Profile status.
 ****************************************************************************************
 */
bta_profile_status_t bta_get_a2dp_state(const bt_bdaddr_t *addr, bta_a2dp_state_t *a2dp_state);

/**
 ****************************************************************************************
 * @brief       Register A2DP sep capability.
 * @param[in]   codec_type: Specify A2DP codec type.
 * @param[in]   sep_priority: Specify A2DP stream codec sep priority.
 * @param[in]   elements: Specify A2DP stream codec elements.
 * @param[in]   len: Specify A2DP stream codec len of elements.
 ****************************************************************************************
 */
int bta_a2dp_codec_init(bt_a2dp_codec_type_t codec_type, uint8_t sep_priority, uint8_t *elements, uint8_t len);

/**
 ****************************************************************************************
 * @brief       Register A2DP sep capability.
 * @param[in]   bd_addr: Pointer to the Bluetooth address of peer device.
 * @param[in]   quick_switch_enable: Indicates that the current state supports fast switching mode
 * @return      0 if successful, non-zero otherwise.
 ****************************************************************************************
 */
int bta_a2dp_update_quick_switch_state(const bt_bdaddr_t *addr, bool quick_switch_enable);

void bta_register_codec_disable_callback(bool (*func_cb)(uint8_t *bt_addr, uint8_t codec_type, uint8_t *codec_info, uint8_t len));

void bta_register_codec_hires_enable_callback(bool (*func_cb)(uint8_t *bt_addr, uint16_t *codec_type));
#ifdef __cplusplus
}
#endif
