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
#ifndef __WIFI_NAN_H__
#define __WIFI_NAN_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "bwifi_interface.h"
#define BIT_MAP_MAX_BYTES 64

enum nan_packet_type
{
    NAN_TYPE_NONE = 0,
    NAN_TYPE_SYNC_BEACON,
    NAN_TYPE_ACTION,
    NAN_TYPE_DISCOVERY_BEACON,
    NAN_TYPE_DATA,
    NAN_TYPE_BCAST,
};

struct nan_tx_config {
    BWIFI_INTF_TYPE_T type;
    uint8_t channel;
    uint8_t mac_addr[ETH_ALEN];
    int interval;
};

struct nan_faw_config
{
    uint8_t map_id;
    // bit map ctrl
    uint8_t bit_duration;
    uint8_t bit_period;
    uint8_t start_offset;
    // bit map
    uint8_t bitmap_length;
    uint8_t bitmap[BIT_MAP_MAX_BYTES];
    // chan info
    uint8_t channel;
    uint8_t bandwidth;
    // entry info
    uint8_t entry_id;
};

struct nan_s3_config
{
    uint8_t map_id;
    // S3 number used by one FAW
    uint8_t s3_count;
    uint8_t s3_id;
    // bit map ctrl
    uint8_t bit_duration;
    uint8_t bit_period;
    uint16_t start_offset;
    // bit map
    uint8_t bitmap_length;
    uint8_t bitmap[BIT_MAP_MAX_BYTES];
};

struct nan_ulw_config {
    // time map
    uint32_t start_tsf;
    uint32_t duration_us;
    uint32_t period_us;
    uint8_t count_down;
    // ULW Overwrite
    uint8_t schedule_id;
    uint8_t overwrite_all;
    uint8_t map_id;
    // chan entry
    uint8_t chan;
    uint8_t chan_avail;
};

/**
 * wifi_nan_dw_set - Set NAN DW params
 * @pre_time: A period of time in advance before NAN DW start
 * @duration: NAN DW duration
 * @interval: NAN DW interval
 * @returns: 0 - success; other - failure
*/
int wifi_nan_dw_set(uint16_t pre_time, uint16_t duration, uint16_t interval);

/**
 * wifi_nan_cluster_set - Config NAN cluster parameters
 * @cluster_id: NAN cluster
 * @hop_count: The number of hops to the Anchor Master
 * @returns: 0 - success; other - failure
*/
int wifi_nan_cluster_set(uint8_t *cluster_id, uint8_t hop_count);

/**
 * wifi_nan_enable - Enable NAN
 * @enable: 1 to enable
 * @vif_idx: vif interface index
 * @returns: 0 - success; other - failure
*/
int wifi_nan_enable(uint8_t enable, int vif_idx);

/**
 * wifi_nan_role_set -  Sync master nan tsf and set device role
 * @anchor_mac: Mac addr of the Anchor Master
 * @role: Device role
 * @returns: 0 - success; other - failure
*/
int wifi_nan_role_set(uint8_t *anchor_mac, uint8_t role);

/**
 * wifi_nan_send_sync_beacon - Send NAN sync beacon
 * @type: vif type index
 * @channel: work channel
 * @mac_addr: device mac addr
 * @returns: 0 - success; other - failure
*/
int wifi_nan_send_sync_beacon(BWIFI_INTF_TYPE_T type, uint8_t channel, uint8_t *mac_addr);

/**
 * wifi_nan_send_sync_bcast - Send NAN Broadcast frame
 * @type: vif type index
 * @channel: work channel
 * @mac_addr: device mac addr
 * @returns: 0 - success; other - failure
*/
int wifi_nan_send_sync_bcast(BWIFI_INTF_TYPE_T type, uint8_t channel, uint8_t *mac_addr);

/**
 * wifi_nan_send_action - Send NAN action
 * @type: vif type index
 * @channel: work channel
 * @mac_addr: device mac addr
 * @returns: 0 - success; other - failure
*/
int wifi_nan_send_action(BWIFI_INTF_TYPE_T type, uint8_t channel, uint8_t *mac_addr);

/**
 * wifi_nan_send_thread - Send NAN mgmt test thead
 * @input: tx config
*/
void wifi_nan_send_thread(struct nan_tx_config *input);

/**
 * wifi_nan_send_stop - Stop NAN mgmt test thead
*/
void wifi_nan_send_stop(void);

/**
 * wifi_nan_abs_mode_enable - Enable abs mode
 * @ac: access category in abs mode
 * @duration: abs mode window duration
*/
int wifi_nan_abs_mode_enable(uint8_t ac, uint32_t duration);

/**
 * wifi_nan_faw_set - Set NAN FAW params
 * @input: FAW param
*/
int wifi_nan_faw_set(struct nan_faw_config *input);

/**
 * wifi_nan_ndc_set - Set NAN NDC params
 * @input: NDC param
*/
int wifi_nan_ndc_set(struct nan_faw_config *input);

/**
 * wifi_nan_s3_set - Set NAN Sub Slot Schedule params
 * @input: Sub Slot Schedule param
*/
int wifi_nan_s3_set(struct nan_s3_config *input);

/**
 * wifi_nan_ulw_set - Set NAN Unaligned schedule params
 * @input: Unaligned schedule params
*/
int wifi_nan_ulw_set(struct nan_ulw_config *input);

/**
 * wifi_nan_ndl_set - Set NAN NDL params
 * @input: NDL schedule param
 * @sta_addr: NDL peer sta mac addr
*/
int wifi_nan_ndl_set(struct nan_faw_config *input, uint8_t *sta_addr);

/**
 * wifi_nan_ps_enable - Enable NAN power save
 * @ps_enable: 1 to enable; 0 to disable
 * @returns: 0 - success; other - failure
*/
int wifi_nan_ps_enable(uint8_t ps_enable);
#ifdef __cplusplus
}
#endif

#endif /* __WIFI_NAN_H__ */