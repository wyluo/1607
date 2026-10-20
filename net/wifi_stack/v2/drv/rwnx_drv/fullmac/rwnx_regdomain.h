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

#include "rwnx_defs.h"

#ifndef _RWNX_REGDOMAIN_H_
#define _RWNX_REGDOMAIN_H_

/**
 * struct rwnx_chan_info - Channel information
 *
 * @band: RF band (@ref mac_chan_band)
 * @channel_num: Channel number
 * @flags: Additional information (@ref rwnx_reg_rule_flags)
 */
struct rwnx_chan_info {
    u8 band;
    u8 channel_num;
    u8 flags;
};

/**
 * struct rwnx_domain_subband_info - Regulatory Domain subband information
 *
 * @band: RF band (@ref mac_chan_band)
 * @first_channel_num: The first channel number within this rule
 * @chan_cnt: Number of channels within this rule
 * @max_band_width: Channel support max band width within this rule (@ref rwnx_max_band_width)
 * @flags: Additional information (@ref rwnx_reg_rule_flags)
 */
struct rwnx_domain_subband_info {
    u8 band;
    u8 first_channel_num;
    u8 chan_cnt;
    u8 max_band_width;
    u32 flags;
};

/**
 * struct rwnx_regdomain_rule - Rule group structure in bin file
 *
 * @sub_band_cnt: Number of sub-bands
 * @_pad: Alignment padding
 * @sub_band: Subband rule information (@ref rwnx_domain_subband_info)
 */
struct rwnx_regdomain_rule {
    u8 sub_band_cnt;
    u8 _pad[3];
    struct rwnx_domain_subband_info sub_band[];
};

/**
 * enum rwnx_chan_span - Channel Spacing in Mhz
 */
enum rwnx_chan_span {
    CHAN_SPAN_5 = 1,
    CHAN_SPAN_10 = 2,
    CHAN_SPAN_20 = 4,
    CHAN_SPAN_40 = 8
};

/**
 * enum rwnx_reg_rule_flags - Channel Regulatory rules
 *
 * @RWNX_NO_OFDM: OFDM modulation not allowed
 * @RWNX_NO_CCK: CCK modulation not allowed
 * @RWNX_NO_INDOOR: Indoor operation not allowed
 * @RWNX_NO_OUTDOOR: Outdoor operation not allowed
 * @RWNX_DFS: Dynamic Frequency Selection required
 * @RWNX_NO_IR: No Initiating Radiation (passive scan only)
 * @RWNX_AUTO_BW: Auto bandwidth upgrade allowed
 * @RWNX_NO_HT40MINUS: HT40- (secondary channel below) not allowed
 * @RWNX_NO_HT40PLUS: HT40+ (secondary channel above) not allowed
 * @RWNX_NO_80MHZ: 80 MHz bandwidth not allowed
 * @RWNX_NO_160MHZ: 160 MHz bandwidth not allowed
 * @RWNX_NO_320MHZ: 320 MHz bandwidth not allowed
 * @RWNX_NO_6GHZ_VLP: 6 GHz Very Low Power not allowed
 * @RWNX_NO_6GHZ_AFC: 6 GHz AFC (Standard Power) not allowed
 */
enum rwnx_reg_rule_flags {
    RWNX_NO_OFDM                = 1<<0,
    RWNX_NO_CCK                 = 1<<1,
    RWNX_NO_INDOOR              = 1<<2,
    RWNX_NO_OUTDOOR             = 1<<3,
    RWNX_DFS                    = 1<<4,
    RWNX_NO_IR                  = 1<<5,
    RWNX_AUTO_BW                = 1<<6,
    RWNX_NO_HT40MINUS           = 1<<7,
    RWNX_NO_HT40PLUS            = 1<<8,
    RWNX_NO_80MHZ               = 1<<9,
    RWNX_NO_160MHZ              = 1<<10,
    RWNX_NO_320MHZ              = 1<<11,
    RWNX_NO_6GHZ_VLP            = 1<<12,
    RWNX_NO_6GHZ_AFC            = 1<<13,
};

/**
 * enum rwnx_max_band_width - Channel supported maximum bandwidth
 */
enum rwnx_max_band_width {
    RWNX_BW_5,
    RWNX_BW_10,
    RWNX_BW_20,
    RWNX_BW_40,
    RWNX_BW_80,
    RWNX_BW_160,
    RWNX_BW_320,
};

/**
 * rwnx_regd_check_country_code - Check if a country code is supported
 *
 * @country_code: Country code to check
 *
 * Returns: true if the country code is supported, false otherwise
 */
bool rwnx_regd_check_country_code(const char *country_code);

/**
 * rwnx_regd_update_channel_rule - Update global channel regulatory state by country code
 *
 * @rwnx_hw: Hardware abstraction layer handle
 * @country_code: Country code
 *
 * Procedure:
 *   1. Mark all channels in all bands as CHAN_DISABLED
 *   2. Get available channel list for the country code
 *   3. Clear CHAN_DISABLED for available channels
 *   4. Set additional DFS/NO_IR flags for 5GHz channels
 */
void rwnx_regd_update_channel_rule(struct rwnx_hw *rwnx_hw, const char *country_code);

/**
 * rwnx_regd_get_supported_chan_list - Get list of currently enabled channel frequencies
 *
 * @chan_list: Output frequency array (in MHz)
 *
 * Returns: Number of enabled channels
 */
int rwnx_regd_get_supported_chan_list(int *chan_list);

#endif
