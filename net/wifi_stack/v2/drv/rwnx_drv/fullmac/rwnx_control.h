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

#ifndef _RWNX_CONTROL_H_
#define _RWNX_CONTROL_H_

#include "plat_types.h"
#include "bwifi_hal.h"

/**
 * rwnx_cntrl_init - Initialize rwnx control module
 */
int rwnx_cntrl_init(void);

/**
 * rwnx_cntrl_deinit - Deinitialize rwnx control module
 *
 * Free private data buffer if one was allocated in rwnx_cntrl_init() handler.
 */
void rwnx_cntrl_deinit(void);

/**
 * rwnx_cntrl_set_mac_addr - Set mac addr to driver
 *
 * @mac_addr: Pointer to MAC address
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_mac_addr(uint8_t *mac_addr);

/**
 * rwnx_cntrl_get_station_linkinfo - Obtain link information based on MAC address
 *
 * @mac_addr: Pointer to MAC address
 * @id: Info id to be obtained @ref LINKINFO_ID
 * @arg: Pointer to store results
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_station_linkinfo(const uint8_t *mac_addr, uint8_t id, void *arg);

/**
 * rwnx_cntrl_set_ifa_ip_addr - Set IP address for the specified VIF index
 *
 * @vif_idx: VIF index
 * @ip: Pointer to hex format ip address
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_ifa_ip_addr(uint8_t vif_idx, uint32_t *ip);

/**
 * rwnx_cntrl_get_dev_mac - Get MAC address for specified net interface
 *
 * @vif_idx: VIF index
 * @addr: Pointer to MAC address
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_dev_mac(uint8_t vif_idx, uint8_t *addr);

/**
 * rwnx_cntrl_set_ps_mode - Set wifi power saving mode
 *
 * @vif_idx: VIF index
 * @ps: 0 - disable, 1 - enable, 0xFF - default setting
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_ps_mode(uint8_t vif_idx, uint8_t ps);

/**
 * rwnx_cntrl_probe_request_filter - Enable or disable probe request filter
 *
 * @enable: 1 - enable filter, 0 - disable filter
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_probe_request_filter(uint8_t enable);

/**
 * rwnx_cntrl_send_mgmt_frame - Send mgmt frame on specific channel
 *
 * @vif_idx: VIF index
 * @data: Pointer to encapsulated frame data
 * @len: Length of frame data
 * @noack: Indicate whether need to wait for ack
 * @chan: Channel number to send, or 0 for not specified
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_send_mgmt_frame(uint8_t vif_idx, const uint8_t *data, size_t len, int noack, uint8_t chan);

/**
 * rwnx_cntrl_set_rate - Set the rate to send data frame
 *
 * @mac_addr: MAC address of the peer STA
 * @rate_idx: Rate index
 *   0 ~ 3:   DSSS/CCK rates: 1, 2, 5.5, 11;
 *   4 ~ 5:   reserved;
 *   6 ~ 13:  legacy OFDM rates: 6, 9, 12, 18, 24, 36, 48, 54;
 *   14 ~ 21: 1*1 MCS rates: MCS0 ~ MCS7;
 *   0xff:    auto-adjusting mode (default)
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_rate(const uint8_t *mac_addr, int rate_idx);

/**
 * rwnx_cntrl_set_rate_table - Set the rate table to send data frame
 *
 * @mac_addr: MAC address of the peer STA
 * @fix_table: fix_table
 *      bit[0-7] is rate table idx 0 value
 *      bit[8-15] is rate table idx 1 value
 *      bit[16-23] is rate table idx 2 value
 *      bit[24-31] is rate table idx 3 value
 *
 * Returns: 0 on success, others on failure
*/
int rwnx_cntrl_set_rate_table(const uint8_t *mac_addr, int fix_table);

/**
 * rwnx_cntrl_noa_request - Start or stop a NoA schedule
 *
 * @vif_idx: VIF index to schedule NoA
 * @noa_count: Number of absence - 255 for continuous and 0 for halt
 * @noa_intv: Absence interval (in ms)
 * @noa_dur: Absence duration (in ms)
 * @dyn_noa: Indicate if NoA can be paused for traffic reason
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_noa_request(uint8_t vif_idx, uint8_t noa_count,
                           uint16_t noa_intv, uint16_t noa_dur,
                           bool dyn_noa);

/**
 * rwnx_cntrl_noa_advanced_ps - Set parameters for NOA advanced PS.
 *
 * @vif_idx: VIF index.
 * @param: Parameters to be configured.
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_noa_advanced_ps(uint8_t vif_idx, union noa_advanced_ps_param *param);

/**
 * rwnx_cntrl_twt_request - Send TWT setup request
 *
 * @mac_addr: MAC address of the peer STA
 * @setup_command: Setup request type (0 - request, 1 - suggest, 2 - demand)
 * @flow_type: 0 - announced, 1 - unannounced
 * @flow_id: 0 to 7
 * @wake_dur_unit: Unit of TWT minimum wake duration (0:256us, 1:tu)
 * @min_wake_dur: Nominal minimum TWT wake duration
 * @wake_int_exp: TWT wake interval exponent
 * @wake_int_mantissa: TWT wake interval mantissa
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_twt_request(const uint8_t *mac_addr, uint8_t setup_command,
                           uint8_t flow_type, uint8_t flow_id,
                           uint8_t wake_dur_unit, uint8_t min_wake_dur,
                           uint8_t wake_int_exp, uint8_t wake_int_mantissa);

/**
 * rwnx_cntrl_twt_teardown - Send TWT teardown request
 *
 * @mac_addr: MAC address of the peer STA
 * @flow_id: TWT flow id
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_twt_teardown(const uint8_t *mac_addr, uint8_t flow_id);

#ifdef __RXF_HELPER__
/**
 * rwnx_cntrl_rxf_enable - Enable/Disable rx filter
 *
 * @en: Enable or disable rx filter
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_rxf_enable(uint8_t en);

/**
 * rwnx_cntrl_rxf_update - Set/Clear the rx filter
 *
 * @buf: Buffer contained the formated rx filter configuration, and must be NULL for clearing
 * @len: Length used in rx filter buffer, and must be 0 for clearing
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_rxf_update(uint8_t *buf, uint16_t len);
#endif

#ifdef __SET_ARP_OFFLOAD__
/**
 * rwnx_cntrl_arp_offload - Enable/disable arp offload
 *
 * @ipaddr: ipv4 address for arp offload, or 0 for disable
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_arp_offload(uint32_t ipaddr);
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
/**
 * rwnx_cntrl_set_arp_keepalive - Enable/Disable arp keep alive in lmac
 *
 * @vif_idx: VIF index
 * @enable: 0 - disable keep alive, 1 - enable keep alive
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_arp_keepalive(uint8_t vif_idx, uint8_t enable);
#endif

#ifdef __SET_BEACON_FILTER__
/**
 * rwnx_cntrl_beacon_filter - Enable/Disable beacon filter in lmac
 *
 * @enable: 0 - disable beacon filter, 1 - enable beacon filter
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_beacon_filter(uint8_t enable);
#endif

#ifdef WIFI_BT_COEX_SUPPORT
/**
 * rwnx_cntrl_coex_cmd - Execute the coex command
 *
 * @id: Coex command id @ref enum rwnx_wifi_bt_coex_cmd
 * @val: Pointer to the array of command arguments
 * @len: Number of the arguments
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_coex_cmd(uint8_t id, uint32_t *value, uint8_t len);
#endif

/**
 * rwnx_cntrl_csi_cap_req - Set csi capability
 *
 * @param: Pointer to param
 *
 * Returns: 0 on success, others on failure
 */
#ifdef CSI_REPORT
int rwnx_cntrl_csi_cap_req(void *param);
#endif

/**
 * rwnx_cntrl_sta_p2p_timeslot_repartition_param - Reallocate time slot ratios for STA and P2P
 *
 * @sta_dur: Duration of STA
 * @p2p_dur: Duration of P2P
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_sta_p2p_timeslot_repartition_param(int sta_dur, int p2p_dur);

/**
 * rwnx_cntrl_get_lmac_log_level - Get the log level of the specified module
 *
 * @module: String pointer to module
 * @level: Pointer to store level
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_lmac_log_level(char *module, int *level);

/**
 * rwnx_cntrl_set_lmac_log_level - Set the log level for the specified module
 *
 * @module: String pointer to module
 * @level: Level to set
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_lmac_log_level(char *module, int level);

/**
 * rwnx_cntrl_get_lmac_log_mode - Get lmac log mode
 *
 * @log_mode: Pointer to store log mode
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_lmac_log_mode(uint8_t *log_mode);

/**
 * rwnx_cntrl_set_lmac_log_mode - Set lmac log mode
 *
 * @log_mode: Log mode to set
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_lmac_log_mode(uint8_t log_mode);

/**
 * rwnx_cntrl_set_scan_param_ext - Set extended scanning parameters
 *
 * @max_probes: Max number of probe requests to send out on each channel, @ref MAX_PROBE_REQ_NUM
 *              0 - not defined, use default value in lmac
 * @probe_interval: Time(ms) between TX of successive probes
 *                  0 - not defined, if max_probes > 1，must set a valid value
 * @duration: Time(ms) to wait on each channel for Beacon and probe response
 *            0 - not defined, use default value in lmac
 *            Notice this value only takes effect on channels with active scan
 *
 * Returns: 0 on success, others on failure
*/
int rwnx_cntrl_set_scan_param_ext(uint8_t max_probes, uint32_t probe_interval, uint32_t duration);

/**
 * rwnx_cntrl_set_vif_info - Set lmac vif info
 *
 * @vif_idx: VIF index
 * @offset: Member's offset in struct vif_info_ext_tag
 * @value_len: Value length
 * @value: Pointer to value
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_vif_info(int vif_idx, size_t offset, size_t value_len, void *value);

#ifdef STA_HAS_P2P_CAPA
/**
 * rwnx_cntrl_change_vif_type - Change the working type of a specified interface.
 * @vif_idx: VIF index
 * @vif_type: Working type of interface mode, @ref BWIFI_INTF_WORK_TYPE_T
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_change_vif_type(int vif_idx, uint8_t vif_type);
#endif

/**
 * rwnx_cntrl_get_mac_capa - Get MAC capabilities the device support.
 *
 * @protocol_type: Maximum protocol the device support, HT-0 VHT-1, HE-2
 * @band_width: Maximum bandwidth the device support, 20M-0, 40M-1, 80M-2
 * @tx_mcs: Maximum TX MCS the device support
 * @rx_mcs: Maximum RX MCS the device support
 *
 * Returns: 0 on success, others on failure
*/
int rwnx_cntrl_get_mac_capa(uint8_t *protocol_type, uint8_t *band_width, uint8_t *tx_mcs,
                            uint8_t *rx_mcs);

/**
 * rwnx_cntrl_ap_add_entry - Add a STA with the specified parameter configuration.
 *
 * @vif_idx: VIF index
 * @mac_addr: MAC address, not NULL
 * @protocol_type: Maximum prototol used by the STA, HT-0 VHT-1, HE-2
 * @band_width: Maximum bandwidth used by the STA, 20M-0, 40M-1, 80M-2
 * @tx_mcs: Maximum TX MCS used by the STA
 * @rx_mcs: Maximum RX MCS used by the STA, need to according the wifi protocol.
 * @nss: Maximum NSS used by the STA
 *
 * Returns: 0 on success, others on failure
*/
int rwnx_cntrl_ap_add_entry(uint8_t vif_idx, const uint8_t *mac_addr, uint8_t protocol_type,
                            uint8_t band_width, uint8_t tx_mcs, uint8_t rx_mcs, uint8_t nss);

/**
 * rwnx_cntrl_ap_del_entry - Delete a STA by MAC address
 *
 * @vif_idx: VIF index
 * @mac_addr: MAC address, not NULL
 *
 * Returns: 0 on success, others on failure
*/
int rwnx_cntrl_ap_del_entry(uint8_t vif_idx, const uint8_t *mac_addr);

/**
 * rwnx_cntrl_switch_channel_bypass_csa - Directly change channel, not in CSA way.
 *
 * @vif_idx: VIF index
 * @chs: Pointer to destination channel switch target list
 * @ch_cnt: Number of channel switch target
 *
 * Returns: 0 on success, others on failure
*/
int rwnx_cntrl_switch_channel_bypass_csa(uint8_t vif_idx, const struct ch_switch_desc *chs,
                                         uint8_t ch_cnt);

/**
 * rwnx_cntrl_ap_change_beaconing - AP mode, to stop/start beaconing.
 *
 * @vif_idx: VIF index
 * @bcn_enable: enable/disable AP bcn transmit
 *
 * Returns: 0 on success, others on failure
*/
int rwnx_cntrl_ap_change_beaconing(uint8_t vif_idx, bool bcn_enable);

/**
 * rwnx_cntrl_adhoc_config_set - BES ADHOC configuration
 *
 * @silent_mode: Whether to setup the ADHOC network in silent mode
 *
 * Returns: 0 on success, others on failure
*/
void rwnx_cntrl_adhoc_config_set(bool silent_mode);

/**
 * rwnx_cntrl_tbtt_move_req - Move softap's TBTT
 *
 * @offset: Offset to apply to the TBTT, unit: us
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_tbtt_move_req(int32_t offset);

/**
 * rwnx_cntrl_set_csa_mode - Set CSA mode when perform channel switch
 *
 * @csa_mode: CSA mode to set for channel switch
 * @sched_time: switch channel after time elapse
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_csa_mode(uint8_t csa_mode, uint32_t sched_time);

/**
 * rwnx_cntrl_set_narrow_bw - Set narrow bandwidth mode
 *
 * @bw: bandwidth: 0 - 20M(default), 1 - 10M, 2 - 5M
 * @mode: mode: 0 - 2.4g_ofdm(default), 1 - 5g, 2 - 2.4g_11b
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_narrow_bw(uint8_t bw, uint8_t mode);

/**
 * rwnx_cntrl_set_listen_interval - Set wifi listen interval
 *
 * @vif_idx: index of sta interface
 * @value: value of listen interval
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_listen_interval(uint8_t vif_idx, uint32_t value);

/**
 * rwnx_cntrl_set_hw_bssid - Set hw bssid to FW
 *
 * @bssid: mac address to set
 *
 * Returns: 0 on success, others on failure
*/
int rwnx_cntrl_set_hw_bssid(uint8_t *bssid);

/**
 * rwnx_cntrl_set_key - Install/del a key with the given parameters
 *
 * @vif_idx: interface index
 * @key_idx: index of the key
 * @cipher: cipher of the key @ref ENUM_WIFI_CIPHER_TYPE, WIFI_CIPHER_NONE means delete key
 * @key: pointer to the key data
 * @key_len: length of the key data
 * @seq: pointer to the sequence number
 * @seq_len: length of the sequence number
 * @mac_addr: mac address to which the key is used, %NULL for a group key.
 *
 * @return: 0 on success and <0 upon error.
*/
int rwnx_cntrl_set_key(int vif_idx, uint8_t key_idx, uint8_t cipher, uint8_t *key,
                       int key_len, uint8_t *seq, int seq_len, uint8_t *mac_addr);

/**
 * rwnx_cntrl_set_country_code - Set country code to driver
 *
 * @country_code: Two characters country code string
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_country_code(char *country_code);

/* rwnx_cntrl_get_supported_chan_list - Get supported channel list from driver
 *
 * @chan_list: List of available channel frequency
 *
 * Returns: Number of available channels
 */
int rwnx_cntrl_get_supported_chan_list(int *chan_list);

#ifdef __WIFI_RM_EXTEND__
/**
 * rwnx_cntrl_radio_measure - Do vendor radio measurement, like CCA busy detect
 * @vif_idx: VIF index
 * @param: Pointer to the request param
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_radio_measure(uint8_t vif_idx, struct radio_measure_param *param);
#endif

/**
 * rwnx_cntrl_set_sleep_mode - Set wifi sleep mode
 * @sleep_config_item: enum wifi_sleep_config_item
 * @val: It varies according to the configuration item
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_sleep_mode(uint8_t sleep_config_item, uint8_t val);

/**
 * rwnx_cntrl_user_sleep_cfg - Set wifi sleep enable/disable by user
 * @sleep_en: 0 - disable sleep, 1 - enable sleep
 * @fastctrl: 0 - normal control, config user sleep in normal control flow
 *            1 - fast control, config user sleep in fast control flow
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_user_sleep_cfg(bool sleep_en, bool fastctrl);

/**
 * rwnx_cntrl_set_pd_sleep - Set wifi pd sleep enable/disable by user
 * @sleep_en: 0 - disable pd sleep, 1 - enable pd sleep
 *
 * Returns: 0 on success, others on failure
 */
#ifdef WIFI_PD_SLEEP
int rwnx_cntrl_set_pd_sleep(uint8_t sleep_en);
#endif

#ifdef WIFI_LOGIC_DBG
/**
 * rwnx_cntrl_get_logic_dbg_param - show the parameters of logic dbg
 * @start: running state, 0 - stopped, 1 - started
 * @report_types: current report types
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_logic_dbg_param(bool *start, u8 *report_types);
/**
 * rwnx_cntrl_set_logic_dbg_param - set the parameters of logic dbg
 * @start: running state, 0 - stopped, 1 - started
 * @report_types: expected report types
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_logic_dbg_param(bool start, u8 report_types);
#endif

/**
 * rwnx_cntrl_trigger_send - Control to trigger send in bcn queue
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_trigger_send(uint8_t vif_idx, uint32_t bcn_addr, uint16_t bcn_len, uint16_t tim_oft);

/**
 * rwnx_cntrl_burst_tx_send - Send a burst of frame list at specified time
 * @list: List of net buffers (net_buf_tx_t) to send, the payload starts with a
 *        struct burst_tx_info followed by the frame payload
 * @timestamp: expected transmit time stamp forwarded to the firmware
 * Returns: number of frames enqueued on success, negative on failure
 */
int rwnx_cntrl_burst_tx_send(struct qlist *list, u64 timestamp);

/**
 * rwnx_cntrl_bcn_prefin
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_bcn_prefin(void* param);

/**
 * rwnx_cntrl_trigger_lmac_crash - trigger lmac crash by user.
 * @ops: 0: Trigger exception by illegal access
 *       1: Trigger exception by assert
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_trigger_lmac_crash(uint8_t ops);

#ifdef WIFI_MULTICAST_ACK
/**
 * rwnx_cntrl_set_multicast_ack - Set BES multicast configuration
 *
 * @param: Pointer to the config param
 * @len: Length of the param
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_multicast_ack(void *param, int len);
#endif

/**
 * rwnx_cntrl_get_mib2_dbginfo
 *
 * @pkt_dbg: get mib2_dbg info
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_mib2_dbginfo(void *mib2_dbginfo);

/**
 * rwnx_cntrl_set_mib2_dbginfo_enable
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_mib2_dbginfo_enable(void);

/**
 * rwnx_cntrl_set_mib2_dbginfo_clear
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_mib2_dbginfo_clear(void);

#ifdef HARQ_MODE_SUPPORT
/**
 * rwnx_cntrl_harq_enable - Enable HARQ feature
 * @enable: enable: 1 is enable
 * @use_lsig: determine that HARQ uses L-SIG
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_harq_enable(uint8_t enable, uint8_t use_lsig);

/**
 * rwnx_cntrl_harq_config - Set HARQ configuration
 * @sta_id: peer device id
 * @bw: bandwidth
 * @rate_idx: mcs
 * @send_cnt: retry count
 * @type_flag: the selects of data type
 * @type_id: ip package type
 * @type_ether: private package type
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_harq_config(uint8_t sta_id, uint8_t bw, uint8_t *rate_idx, uint8_t *send_cnt, uint8_t type_flag, uint16_t type_id, uint16_t type_ether);

/**
 * rwnx_cntrl_harq_send_test - Send frame in HARQ mode
 * @send_en: 1:start send; 0:stop send
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_harq_send_test(uint8_t send_en);
#endif

/**
 * rwnx_cntrl_fix_policy_table_set
 *
 * @param: Pointer to the config param
 * @len: Length of the param
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_fix_policy_table_set(void* param, int len);

/**
 * rwnx_cntrl_bss_color_phy_cfg_set
 *
 * @param: Pointer to the config param
 * @len: Length of the param
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_bss_color_phy_cfg_set(void* param, int len);

/**
 * rwnx_cntrl_nav_cfg_set
 *
 * @param: Pointer to the config param
 * @len: Length of the param
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_nav_cfg_set(void* param, int len);

/**
 * rwnx_cntrl_read_fw_mem - Read a 32-bit word value from Wi-Fi FW memory
 * @addr:  Wi-Fi FW memory address to read
 * @value: Pointer to store the returned data value
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_read_fw_mem(uint32_t addr, uint32_t *value);

/**
 * rwnx_cntrl_write_fw_mem - Write a 32-bit word value to Wi-Fi FW memory
 * @addr:  Wi-Fi FW memory address to write
 * @value: 32-bit data value to be written
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_write_fw_mem(uint32_t addr, uint32_t value);

/**
 * rwnx_cntrl_get_fw_sys_stats - Get Wi-Fi FW system related statistics
 * @stats: Pointer to store the returned Wi-Fi FW system statistics
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_fw_sys_stats(struct bwifi_fw_sys_stats *stats);

#ifdef WIFI_BT_COEX_SUPPORT
/**
 * rwnx_cntrl_dump_coex_win_stats - Dump a certain amount of latest coex window records
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_dump_coex_win_stats(void);
#endif

/**
 * rwnx_cntrl_get_tp_dbg_stats - Get throughput debug statistics
 * @stat: Buffer pointer to store the fetched result
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_tp_dbg_stats(struct bwifi_tp_dbg_stats *stats);

/**
 * rwnx_cntrl_get_lp_dbg_info - Obtain lowpower debug information
 *
 * @info: Buffer pointer to store the fetched result
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_lp_dbg_info(struct bwifi_lp_dbg_info *info);

/**
 * rwnx_cntrl_enable_rate_stats - Enable rate statistic for sta
 * @enable: 0: disable; 1: enable
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_enable_rate_stats(bool enable);

#ifdef WIFI_HW_ADAPTIVE_CCA
/**
 * rwnx_cntrl_enable_hw_adaptive_cca - Enable or Disable HW Adaptive CCA
 * @enable: 0 - disable, 1 - enable
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_enable_hw_adaptive_cca(uint8_t enable);

/**
 * rwnx_cntrl_config_hw_adaptive_cca - Configure HW Adaptive CCA
 * @params: The HW Adaptive CCA config params
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_config_hw_adaptive_cca(void *params);
#endif

/**
 * rwnx_cntrl_set_tsf_sw_update - Enable or disable TSF software udpate
 * @enable: 0 to disable, otherwise to enable
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_tsf_sw_update(uint8_t enable);

#ifdef WIFI_NAN_SUPPORT
/**
 * rwnx_cntrl_set_nan_culster - Config NAN cluster parameters
 * @cluster_id: NAN cluster
 * @hop_count: The number of hops to the Anchor Master
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_nan_culster(uint16_t *cluster_id, uint8_t hop_count);

/**
 * rwnx_cntrl_set_nan_dw - Config NAN DW parameters
 * @pre_time: A period of time in advance before NAN DW start
 * @duration: NAN DW duration
 * @interval: NAN DW interval
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_nan_dw(uint16_t pre_time, uint16_t duration, uint16_t interval);

/**
 * rwnx_cntrl_enable_nan - Enable NAN
 * @enable: 1 to enable
 * @vif_idx:interface index
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_enable_nan(uint8_t enable, int vif_idx);

/**
 * rwnx_cntrl_set_nan_role - Sync master nan tsf and set device role
 * @anchor_mac: Mac addr of the Anchor Master
 * @role: Device role; 0 - Anchor Master, 1 - Master, 2 - No_Master Sync, 3 - No_Master No_Sync
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_nan_role(uint16_t *anchor_mac, uint8_t role);

/**
 * rwnx_cntrl_send_nan_frame - Send NAN mgmt
 * @vif_idx: vif index
 * @data: Frame buf
 * @len: Frame len
 * @chan: work channle
 * frame_type: 1 - NAN sync beacon, 2 - NAN action
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_send_nan_frame(uint8_t vif_idx, const uint8_t *data, size_t len, uint8_t chan, uint8_t frame_type);

/**
 * rwnx_cntrl_enable_nan_abs_mode - Enable abs mode
 * @ac: access category in abs mode
 * @duration: abs mode window duration
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_enable_nan_abs_mode(uint8_t ac, uint32_t duration);

/**
 * rwnx_cntrl_set_nan_faw - Config NAN FAW parameters
 * @params: FAW schedule params
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_nan_faw(void *params);

/**
 * rwnx_cntrl_set_nan_s3 - Config NAN Sub Slot schedule params
 * @params: Sub Slot schedule params
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_nan_s3(void *params);

/**
 * rwnx_cntrl_set_nan_ulw - Config NAN Unaligned schedule params
 * @params: Unaligned schedule params
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_nan_ulw(void *params);

/**
 * rwnx_cntrl_set_nan_ndl - Config NAN NDL parameters
 * @params: NDL schedule params
 * @params: NDL peer sta mac addr
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_nan_ndl(void *params, uint8_t *sta_mac);

/**
 * rwnx_cntrl_set_nan_ndc - Config NAN NDC parameters
 * @params: NDC schedule params
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_nan_ndc(void *params);

/**
 * rwnx_cntrl_enable_nan_ps - Enable NAN power save
 * @ps_enable: 1 to enable
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_enable_nan_ps(uint8_t ps_enable);

/**
 * rwnx_cntrl_disable_discovery_bcn_tx - Disable NAN discovery BCN TX
 * @disable: 1 - stop discovery bcn transmission, 0 - allow discovery bcn transmission(default)
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_disable_discovery_bcn_tx(uint8_t disable);
#endif

#ifdef WIFI_ACKINFO
/**
 * rwnx_cntrl_enable_ackinfo - Enable ACK INFO
 * @mode: enable ack info mode: 1-enable tx; 2-enable rx; 3-enable tx+rx; others-disable ackinfo
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_enable_ackinfo(uint8_t mode);

/**
 * rwnx_cntrl_set_ackinfo - Set the content carried by the ACK
 * @ackinfo: 32bit ack info value
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_ackinfo(uint32_t ackinfo);
#endif

/**
 * rwnx_cntrl_set_txq_params - Set TXQ EDCA params
 *
 * @vif_idx: VIF index
 * @ac: Access Category
 * @txop: Transmission opportunity limit
 * @cwmin: Contention window minimum
 * @cwmax: Contention window maximum
 * @aifs: Arbitration inter-frame space number
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_txq_params(uint8_t vif_idx, uint16_t ac, uint16_t txop,
                              uint16_t cwmin, uint16_t cwmax, uint8_t aifs);

#ifdef WIFI_HT_GF
/**
 * rwnx_cntrl_set_ht_gf - Set local HT_GF capability
 *
 * @en: 0 - disable, others enable
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_ht_gf(uint8_t en);
#endif

/**
 * rwnx_cntrl_set_phy_misc_config - Set phy misc config
 *
 * @type: config type
 * @val: config val
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_phy_misc_config(uint16_t type, uint16_t val);

/**
 * rwnx_cntrl_set_mac_misc_config - Set mac misc config
 *
 * @type: config type
 * @val: config val
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_mac_misc_config(uint16_t type, uint16_t val);

#ifdef WIFI_BT_P2P_TWS
/**
 * rwnx_cntrl_tws_audio_switch - Notify audio path switch between Wi-Fi and BT.
 *
 * @to_wifi: true - switch audio to Wi-Fi, false - switch to BT
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_tws_audio_switch(bool to_wifi);
#endif

#ifdef WIFI_AGC_DYN_UPDATE
/**
 * rwnx_cntrl_set_phy_agc_update - Set WiFi FW update phy agc table.
 *
 * @type: shall set PHY_UPDATE_AGC, Since this parameter is defined within the bwifi interface,
 *  it needs to be passed to bwifi for configuration.
 * @agc_idx: agc_idx table index notify to fw.
 * @data_addr: agc table data address notify to fw.
 * @data_len: agc table length notify to fw.
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_phy_agc_update(uint16_t type, uint16_t agc_idx, uint32_t data_addr, uint16_t data_len);
#endif

#ifdef WIFI_BIGDATA_COLLECT
/**
 * rwnx_cntrl_get_last_bss_info - Get last connected BSS info for Big-Data collection
 *
 * @info: Pointer to bwifi_bss_bigdata struct
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_get_last_bss_info(struct bwifi_bss_bigdata *info);
#endif

#ifdef WIFI_DIAG
/**
 * rwnx_cntrl_get_hang_info - Get hang info.
 *
 * @buf: Buffer to store hang info.
 * @len: Buffer length.
 *
 * Returns: -1 on parameter error, -2 on no hang recorded, otherwise the bytes written.
 */
int rwnx_cntrl_get_hang_info(uint8_t *buf, uint32_t len);
#endif

#ifdef WIFI_WAKEUP_SRC_DIAG
/**
 * rwnx_cntrl_set_wakeup_report - Enable/disable wakeup source reporting.
 *
 * @enable: true to enable reporting wakeup source events, false to disable.
 *
 * Returns: 0 on success, others on failure
 */
int rwnx_cntrl_set_wakeup_report(bool enable);
#endif

/**
 * rwnx_cntrl_get_chan_survey - Get the channel survey data
 * @survey: caller-provided buffer to store the survey data
 * @max_cnt: capacity of @survey (max entries)
 *
 * @survey must be non-NULL and @max_cnt positive. At most @max_cnt entries are
 * copied (truncated if the device has more); on failure @survey is untouched.
 *
 * Returns: number of entries written (>= 0, <= max_cnt), or a negative errno
 *          (-EINVAL on invalid args, -ENODEV on missing device).
 */
int rwnx_cntrl_get_chan_survey(struct bwifi_chan_survey_info *survey, int max_cnt);

/**
 * rwnx_cntrl_add_ba - Add a BA agreement for a peer station/TID
 *
 * @vif_idx: VIF index
 * @mac_addr: Peer station MAC address
 * @tid: TID for which the BA agreement is added
 *
 * Returns: 0 on success, others on failure.
 */
int rwnx_cntrl_add_ba(int vif_idx, const uint8_t *mac_addr, uint8_t tid);

#endif /* _RWNX_CONTROL_H_ */
