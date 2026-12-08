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

#ifndef _RWNX_MAIN_H_
#define _RWNX_MAIN_H_

#include "rwnx_defs.h"

#define RWNX_ROC_MODIFY_THD             15  //ms
#define RWNX_ROC_MODIFY_TIME            30  //ms
#define RWNX_ROC_WAIT_IDLE_TIMEOUT      500 //ms
#define RWNX_ROC_WAIT_SUCCESS           200 //ms

#define RWNX_CONN_MAX_RETRIES           3

#ifdef CONFIG_BES_ADVANCED_CSA
/* may change */
#define RWNX_ACTION_CSA_SEND_DEFER_TIME     5       //ms
#define RWNX_ACTION_CSA_SEND_TIMEOUT        40      //ms
//for CSA mode 3
#define RWNX_ACTION_CSA_MIN_WAIT_TIME       10000   //us

#endif

/*********************************************************************
 * Helper functions
 *********************************************************************/
struct rwnx_hw *rwnx_hw_get(void);

struct rwnx_sta *rwnx_get_sta(struct rwnx_hw *rwnx_hw, const u8 *mac_addr);

struct mac_chan_def *rwnx_chan_get(struct rwnx_hw *rwnx_hw, int freq);
/*
 * Convert a linear channel index (same scheme as rwnx_freq_to_idx(), bands in
 * PHY_BAND_2G4->5G->6G order, NULL bands skipped) into the channel center
 * frequency in MHz, or 0 if idx is negative or out of the enabled range.
 */
u16 rwnx_idx_to_freq(struct rwnx_hw *rwnx_hw, int idx);
u8 rwnx_get_chan_flags(struct rwnx_hw *rwnx_hw, u16 freq);
u8 rwnx_freq_to_chan(u16 freq);
u16 rwnx_chan_to_freq(u8 chan, enum mac_chan_band band);

u8 *rwnx_build_bcn(struct rwnx_vif *vif, struct rwnx_bcn *bcn, struct rwnx_beacon_data *new);
void rwnx_chanctx_link(struct rwnx_vif *vif, u8 ch_idx,
                       struct mac_chan_op *chanop);
void rwnx_chanctx_unlink(struct rwnx_vif *vif);
int  rwnx_chanctx_valid(struct rwnx_hw *rwnx_hw, u8 idx);

void rwnx_external_auth_enable(struct rwnx_vif *vif);
void rwnx_external_auth_disable(struct rwnx_vif *vif);

const u8 *rwnx80211_find_ie(u8 eid, const u8 *ies, int len);
const u8 *rwnx80211_find_ext_ie(u8 ext_eid, const u8 *ies, int len);
const u8 *rwnx80211_find_oui_ie(u32 oui_type, const u8 *ies, int len);
const u8 *rwnx80211_find_p2p_attr(u8 attr_id, const u8 *attr, int len);

bool rwnx_vif_is_sta_aux(struct rwnx_vif *vif);

/*********************************************************************
 * Management Operations
 *********************************************************************/
int rwnx_add_key(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                 u8 key_idx, u8 cipher,
                 const u8 *key, int key_len,
                 const u8 *seq, int seq_len,
                 bool pairwise, const u8 *mac_addr);

int rwnx_del_key(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                 u8 key_idx, bool pairwise, const u8 *mac_addr);

int rwnx_get_key(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                 u8 key_idx, bool pairwise, const u8 *mac_addr,
                 const u8 **seq, int *seq_len);

struct cfgrwnx_ssid;
int rwnx_scan(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
              struct cfgrwnx_ssid *ssids, int ssid_cnt,
              const u8 *ie, size_t ie_len,
              int *freqs_in_mhz,
              bool no_cck, u16 duration,
              const u8 *bssid);

void rwnx_upload_connect_keys(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                              struct rwnx_connect_params *conn);
int rwnx_connect_retry(struct rwnx_vif *rwnx_vif, uint16_t status,
                       const u8 *assoc_rsp_ie, size_t assoc_rsp_ie_len);
int rwnx_connect(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                 const u8 *bssid, struct cfgrwnx_ssid *ssid,
                 int freq, const u8 *ie, size_t ie_len,
                 u16 auth_alg, struct rwnx_crypto_settings *crypto,
                 bool mfp_required, int uapsd,
                 const u8 *prev_bssid);
int rwnx_disconnect(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                    u16 reason_code);

int rwnx_change_station(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                        const u8 *mac, bool authorized);

int rwnx_external_auth_status(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                              u16 status);

#ifdef CONFIG_RWNX_RADAR
int rwnx_start_radar_detection(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                               struct mac_chan_op *chanop, u32 cac_time_ms);
#endif /* CONFIG_RWNX_RADAR */

#ifdef CONFIG_RWNX_IEEE80211R
int rwnx_update_ft_ies(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                       u16 md, const u8 *ies, size_t ies_len);
#endif /* CONFIG_RWNX_IEEE80211R */

#ifdef CONFIG_RWNX_CSA
int rwnx_channel_switch(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                        struct rwnx_csa_settings *params);

void rwnx_sta_csa_work(struct work_struct *work);

void rwnx_sta_csa_process_beacon(struct rwnx_vif *rwnx_vif, const u8 *frame, size_t length);

#ifdef CONFIG_BES_ADVANCED_CSA
int rwnx_send_action_csa(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif, u8 *dst_addr);
void rwnx_sta_csa_process_action(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif, u8 *csa_ie, u8 len);
#endif
#endif /* CONFIG_RWNX_CSA */

int rwnx_add_station(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                     const struct mac_addr *mac, struct rwnx_sta_settings *params);
int rwnx_del_station(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                     struct station_del_parameters *params);
int rwnx_get_sta_info(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                      const struct mac_addr *mac, uint32_t *inact_ms);
void rwnx_probe_client_work(struct work_struct *work);
int rwnx_probe_client(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                      const struct mac_addr *peer, u64 *cookie);

int rwnx_remain_on_channel(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                           int freq, u32 duration, u64 *cookie, bool internal);
int rwnx_cancel_remain_on_channel(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                                  u64 cookie);

int rwnx_mgmt_tx(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                 struct rwnx_mgmt_tx_params *params);
int rwnx_mgmt_tx_cancel_wait(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif);

int rwnx_start_ap(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                  struct rwnx_ap_settings *settings);
int rwnx_change_beacon(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                       struct rwnx_beacon_data *info);
int rwnx_stop_ap(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif);
int rwnx_set_txq_params(struct rwnx_hw *rwnx_hw,
                        struct rwnx_vif *vif,
                        struct rwnx_txq_params *params);
int rwnx_abort_scan(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif);

int rwnx_ap_add_entry(struct rwnx_hw *rwnx_hw, struct rwnx_vif *rwnx_vif,
                      const struct mac_addr *mac, u8 protocol_type,
                      u8 band_width, u8 tx_mcs, u8 rx_mcs, u8 nss);
int rwnx_switch_channel_bypass_csa(struct rwnx_hw *rwnx_hw, struct rwnx_vif *rwnx_vif,
                                   struct rwnx_ch_switch_target *target, u8 cnt);
int rwnx_ap_change_beaconing(struct rwnx_hw *rwnx_hw, struct rwnx_vif *rwnx_vif, bool bcn_enable);
int rwnx_set_tsf_sw_update(struct rwnx_hw *rwnx_hw, u8 enable);
int rwnx_set_hw_bssid(struct rwnx_hw *rwnx_hw, u8 *bssid);

int rwnx_set_country_code(struct rwnx_hw *rwnx_hw, char *country_code);

/*********************************************************************
 * Device/Interface Operations
 *********************************************************************/

int rwnx_enable_iface(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif);
int rwnx_disable_iface(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif);
int rwnx_set_iface(struct rwnx_hw *rwnx_hw, struct rwnx_vif *vif,
                   enum rwnx_iftype type);

int rwnx_drv_init(struct rwnx_plat *rwnx_plat, void **platform_data);
void rwnx_drv_deinit(struct rwnx_hw *rwnx_hw);

#endif /* _RWNX_MAIN_H_ */
