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

#ifndef _RWNX_MOD_PARAM_H_
#define _RWNX_MOD_PARAM_H_

#ifndef LEGACY_OFDM_RX_MAX_IDX
#define LEGACY_OFDM_RX_MAX_IDX     7
#endif

#ifndef HT_RX_MAX_MCS
#define HT_RX_MAX_MCS              7
#endif

#if (LEGACY_OFDM_RX_MAX_IDX > 7) || (HT_RX_MAX_MCS > 7)
#error "LEGACY_OFDM_RX_MAX_IDX or HT_RX_MAX_MCS must be less than 7"
#endif

struct rwnx_mod_params {
    bool ht_on;
    bool vht_on;
    bool he_on;
    bool he_6ghz_on;
    int tx_mcs_map;
    int rx_mcs_map;
    int he_tx_mcs_map;
    int he_rx_mcs_map;
    bool he_ul_on;
    bool ldpc_on;
    bool stbc_on;
    bool gf_rx_on;
    int phy_cfg;
    int uapsd_timeout;
    bool ap_uapsd_on;
    bool sgi;
    bool sgi80;
    bool use_2040;
    bool use_80;
    bool custregd;
    bool custchan;
    int nss;
    int amsdu_rx_max;
    bool bfmee;
    bool bfmer;
    bool mesh;
    bool murx;
    bool mutx;
    bool mutx_on;
    unsigned int roc_dur_max;
    int listen_itv;
    bool listen_bcmc;
    int lp_clk_ppm;
    bool ps_on;
    int tx_lft;
    int amsdu_maxnb;
    int uapsd_queues;
    bool tdls;
    bool uf;
    char *ftl;
    bool dpsm;
    int tx_to_bk;
    int tx_to_be;
    int tx_to_vi;
    int tx_to_vo;
    int amsdu_tx;
    bool ant_div;
    bool amsdu_require_spp;
};

extern struct rwnx_mod_params rwnx_mod_params;

struct rwnx_hw;

int rwnx_handle_dynparams(struct rwnx_hw *rwnx_hw);
//void rwnx_custregd(struct rwnx_hw *rwnx_hw, struct wiphy *wiphy);
void rwnx_adjust_amsdu_maxnb(struct rwnx_hw *rwnx_hw);

/**
 * array_bit_set - Set a specific bit position inside an array of bits
 *
 * @array: Array of bits, represented as an array of bytes.
 * @pos: Bit position to be set
 */
static inline void array_bit_set(uint8_t array[], uint8_t pos)
{
    array[pos / 8] |= BIT(pos % 8);
}

/**
 * array_val_set - Set a value of a bit field inside an array of bits
 *
 * @array: Array of bits, represented as an array of bytes.
 * @lsb: Position of the LSB of the field inside the array of bits
 * @width: Width of the field
 * @val: Value to be set
 */
void array_val_set(uint8_t array[], int lsb, int width, uint8_t val);

#endif /* _RWNX_MOD_PARAM_H_ */
