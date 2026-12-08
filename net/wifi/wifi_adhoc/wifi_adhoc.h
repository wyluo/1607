/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

#ifndef WIFI_ADHOC_H
#define WIFI_ADHOC_H

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "net_list.h"
#include "bwifi_hal.h"

#ifndef ADHOC_MAX_LINK_NUM
#define ADHOC_MAX_LINK_NUM         10
#endif

#define ADHOC_TX_MAX_LEN              (1500)
#ifdef ADHOC_SHORT_HEADER
#define ADHOC_TX_PAD_LEN              (24 + 4) // machdr + FCS
#else
#define ADHOC_TX_PAD_LEN              (24 + 8 + 4) // machdr + LLC + FCS
#endif
#define ADHOC_XMIT_SYNC_MAX_RETRY_CNT (24)

#define ADHOC_BCN_IE_MAX_LEN          (128)
#define ADHOC_BCN_LEN                 (25)
#define ADHOC_BCN_MAX_LEN             (ADHOC_BCN_LEN + ADHOC_BCN_IE_MAX_LEN)

#define ADHOC_TX_FLAG_NO_ACK          (1<<0)
#define ADHOC_TX_FLAG_TRIGGER_BCN     (1<<1)

struct tx_infos {
    uint64_t timestamp;
    uint8_t  fhss_tx_cnt;
    uint8_t  retry_cnt;
    uint8_t  flag;
    uint8_t  resv;
    uint32_t offchan_freq;
};


struct __attribute__((packed)) adhoc_fhss_tx_step_info {
    uint64_t timestamp;
    uint8_t  channel;
    uint8_t  band;
    uint16_t freq;
};

struct __attribute__((packed)) adhoc_fhss_tx_info {
    struct adhoc_fhss_tx_step_info step[ADHOC_MAX_FHSS_TX_CNT];
    uint8_t remain_on_channel;
};

struct debug_txrx {
    int tx_delay_1ms_cnt;
    int tx_delay_10ms_cnt;
    int tx_cur_retry_cnt;
    int tx_acked_bitmap;
    int rx_cur_cnt;
};

enum adhoc_status_code {
    ADHOC_SUCCESS,
    ADHOC_FAIL_DEVICE_NOT_START,  /* adhoc not start */
    ADHOC_FAIL_DEVICE_EXIST,      /* adhoc has existed */
    ADHOC_FAIL_DEVICE_SLEEPING,   /* adhoc is sleeping */
    ADHOC_FAIL_INVALID_PARA,      /* invalid param input */
    ADHOC_FAIL_CREATE_LINK,       /* create adhoc link fail */
    ADHOC_FAIL_LINK_ADDED,        /* adhoc link has added */
    ADHOC_FAIL_LINK_ALL_USED,     /* all link has used */
    ADHOC_FAIL_LINK_NOT_FOUND,    /* adhoc link has not found */
    ADHOC_FAIL_COMMON_ERR,        /* common error */
};

enum adhoc_status {
    ADHOC_STARTED,
    ADHOC_STOPPED,
    ADHOC_SLEPT,
    ADHOC_AWAKE,
};

enum bandwidth_type {
    ADHOC_BANDWIDTH_20M,
    ADHOC_BANDWIDTH_40M,
    ADHOC_BANDWIDTH_80M,
    ADHOC_BANDWIDTH_MAX,       /* invalid */
};

enum protocol_type {
    ADHOC_PRO_HT,
    ADHOC_PRO_VHT,
    ADHOC_PRO_HE,
    ADHOC_PRO_DEFAULT,         /* default */
    ADHOC_PRO_MAX,             /* invalid */
};

enum link_status {
    ADHOC_LINK_SLEPT,
    ADHOC_LINK_ACTIVE,
};

enum param_type {
    PROTOCOL,
    BW,
    TX_MCS,
    RX_MCS,
    BA_WIN_SIZE,
};

enum afh_detect_mode {
    AFH_DETECT_STOP = 0,                    /* stop detect */
    AFH_DETECT_TX_IDLE_TRIGGER,             /* TX done trigger AFH detect */
    AFH_DETECT_SCAN_ALL_CONTINUOUS,         /* Scan all given channels in one pass */
    AFH_DETECT_MAX,
};

struct local_capa {
    u8 bandwidth;
    u8 tx_max_mcs;
    u8 rx_max_mcs;
    u8 protocol;
    u8 link_max_num;
    u8 rx_ba_win;
    u32 tx_ba_win;
};

struct link_quality {
    u8 rssi;
    u32 tx_suc_cnt;
    u32 tx_retry_cnt;
    u32 tx_fail_cnt;
    u32 rx_suc_cnt;
};

struct adhoc_link_stat {
    struct dlist list;
    u8 idx;
    u8 mac_addr[ETH_ALEN];
    u8 protocol;
    u8 bandwidth;
    u8 tx_mcs;
    u8 rx_mcs;
    u8 nss;
    u8 ba_win_size;
    struct link_quality plink_quality;
};

struct adhoc_self_stat {
    u8 version;
    u8 status;
    u8 channel_id;
    u8 protocol;
    u8 bandwidth;
    u8 tx_mcs;
    u8 rx_mcs;
    u8 ba_win_size;
    u8 link_num;
    u8 mac_addr_local[ETH_ALEN];
    u16 mtu;
    u32 active_link_maps;
    bool has_capa;
    struct local_capa capa;
    struct adhoc_link_stat adhoc_link_tab[ADHOC_MAX_LINK_NUM];
    struct dlist free_link_list;
    struct dlist used_link_list;
};

struct adhoc_conn_stat {
    struct adhoc_self_stat adhoc_self_info;
    struct adhoc_link_stat adhoc_link_info[ADHOC_MAX_LINK_NUM];
};

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
struct tx_data_frame_ctrl {
    u32 rate_ctrl_tb;      // rate control table
    u8 retry_cnt;          // retry count
    u8 format_mod;         // format of the modulation
    u8 *dest;              // destination mac address
    u8 *source;            // source mac address
    u32 data_len;          // user data length
    const u8 *data;        // user data
};

struct tx_data_frame_ack {
    u8 tx_retry_cnt;       // transmission retry count
    u8 tx_acked;           // indicating whether the data frame was successfully transmitted.
    u32 tx_time_tsf;       // transmission completed tsf time
#ifdef WIFI_ACKINFO
    u32 ackinfo;           // parameter carrying 32-bit ACK information
#endif
};
#endif

struct cca_detect_tm {
    /// Schedule request received timestamp
    uint32_t req_recv_tsf;
    /// Detection start timestamp
    uint32_t detect_start_tsf;
    /// Detection end timestamp
    uint32_t detect_end_tsf;
};

struct adhoc_switch_target {
    u8 channel;
    bool is_6ghz;
    u64 target_tsf;
};

struct adhoc_switch_target_list {
    u8 num;
    struct adhoc_switch_target targets[WIFI_MAX_CHAN_SWITCH_NUM];
};

struct afh_detect_param {
    u8 mode;               // Channel detection mode, see enum afh_detect_mode
    u8 user_process_result;// User process origin detect result
    u8 detect_counter;     // Channel detection counter, 255 stand for detect forever
    u32 detect_interval;   // Channel detection interval in us
    u32 detect_time;       // Per channel detection time in us
    u64 start_time;        // Channel detection start time in us
    u32 selected_channel;  // Target filter channel selected by the user, bit map, 2g4 or 5g
                           // 2g4:channel 1~13 --> [1,2,3,4,5,6,7,8,9,10,11,12,13]
                           // 5g: 1~28 -->
                           // [36,  40,  44,  48,  52,  56,  60,  64, 100, 104, 108, 112, 116, 120,
                           //  124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 169, 173, 177]
    u8 diff_th;            // Threshold of RSSI max-min difference in data preprocessing
    u8 max_acp;            // Difference between channel RSSI and maximum RSSI in data preprocessing
    u8 beta;               // Used to smooth the calculation of interference distribution.
    u8 target_ch_num;      // Number of non-overlapping channels desired by the user for selecting
};

/*
 * Per-frame header prepended to every burst-tx buffer that is carried by
 * the burst transmit path (see rwnx_burst_tx_start()).
 *
 * @dst_mac:     destination mac address
 * @src_mac:     source mac address
 * @payload_len: length in bytes of the payload that follows this header
 * @tid:         TID used to select the TXQ for the frame
 * @rate_info:   rate-control word, bit layout is identical to
 *               union rwnx_rate_ctrl_info.value (see hal_desc.h)
 */
struct burst_tx_info {
    u8  dst_mac[ETH_ALEN];
    u8  src_mac[ETH_ALEN];
    u16 payload_len;
    u8  tid;
    u32 rate_info;
};

/**
 * adhoc_set_mac_addr - Set given mac address into flash, then reboot.
 * @mac_addr: mac address
 *
 * @returns: see enum adhoc_status_code
*/
u8 adhoc_set_mac_addr(u8 *mac_addr);

#if (LWIP_SUPPORT && LWIP_ETHERNETIF)
/**
 * adhoc_ip_set - Set ip addr, netmask and gateway.
 *
 * @ip_addr: ip addr str
 * @netmask_addr: mask str
 * @gw_addr: gateway addr str
 *
 * example:
 *  "192.168.0.100"
 *  "255.255.255.0"
 *  "192.168.0.1"
*/
void adhoc_ip_set(const char *ip_addr, const char *netmask_addr, const char *gw_addr);
#else
static inline void adhoc_ip_set(const char *ip_addr, const char *netmask_addr, const char *gw_addr) {return ;}
#endif

/**
 * adhoc_get_local_capa - Get some device mac capa, like max supported protocol/bandwidth, etc.
 *
 * @returns: pointer to local capa - see struct local_capa
*/
struct local_capa *adhoc_get_local_capa(void);

/**
 * adhoc_update_link - Update a adhoc link
 * @mac_addr_peer: peer mac address
 * @para_type: param type to update, see param_type
 * @val: the param val to update
 *
 * @returns: see enum adhoc_status_code
*/
u8 adhoc_update_link(u8 *mac_addr_peer, enum param_type para_type, u8 val);

/**
 * adhoc_link_sleep - Make a link enter sleep
 *      After all link slept, the adhoc device will enter sleep.
 *
 * @mac_addr_peer: the peer mac address for a link
 *
 * @returns: see enum adhoc_status_code
*/
u8 adhoc_link_sleep(u8 *mac_addr_peer);

/**
 * adhoc_link_wakeup - Wakeup one link, then can transmit frame to it
 *
 * @mac_addr_peer: the peer mac address for a link
 *
 * @returns: see enum adhoc_status_code
*/
u8 adhoc_link_wakeup(u8 *mac_addr_peer);

/**
 * adhoc_channel_switch - Switch channel that the device used
 *
 * @channel: dest channel the adhoc device want
 * @is_6ghz: Indicates whether it is a 6G channel
 * @target_tsf: Timestamp for scheduled channel switching,
 *              only used on low latency scenario which requires
 *              precise timing for channel switching.
 * @extra_switch: Extra target list for scheduled channel switch,
 *                only used in low-latency scenarios that require precise timing
 *                and support slot control. Input NULL if not need extra switch.
 *
 * @returns: see enum adhoc_status_code
*/
u8 adhoc_channel_switch(u8 channel, bool is_6ghz, uint64_t target_tsf,
                        struct adhoc_switch_target_list *extra_switch);

/**
 * adhoc_get_status - Get adhoc connect status, include device and link info.
 *     Can use when adhoc not open
 *
 * @linkinfo_update: Whether need to update the link info
 *
 * @returns: adhoc_self_stat pointer - see struct adhoc_self_stat
*/
struct adhoc_self_stat *adhoc_get_status(bool linkinfo_update);

/**
 * adhoc_show_status - Show adhoc connect status, include device and link info.
 *     Can use when adhoc not open
 *
*/
void adhoc_show_status(void);

/**
 * adhoc_stop_beaconing - Stop beacon broadcast
 *
*/
void adhoc_stop_beaconing(void);

/**
 * adhoc_start_beaconing - Start beacon broadcast
 *
*/
void adhoc_start_beaconing(void);

/**
 * adhoc_set_ethernet_type - Set a type to populate type filed in ethernet frame.
 *      Ethernet frame with type match the set value will deliver to the
 *      data recv cb the user register before. If not set, will use a default value.
 *
 * @type: specific type to set
 *
*/
void adhoc_set_ethernet_type(u16 type);

/**
 * adhoc_tsf_sync_enable - Follow tsf of the target master adhoc, need stop local ban transmit
 *
 * @mac_addr: bssid of the target adhoc
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_tsf_sync_enable(u8 *mac_addr);

/**
 * adhoc_tsf_get - Get system tsf time
 *
 *@returns: current tsf
 *
*/
u64 adhoc_tsf_get(void);

/**
 * adhoc_start - Start a adhoc device
 *
 * @channel_id: channel the adhoc device use
 * @bandwidth: bandwidth type the adhoc device use, see bandwidth_type
 * @is_6ghz: Indicates whether adhoc work in 6G
 * @bcn: whether broadcast bcn
 * @security: security policy, wpa/wpa2/wpa-wpa2..., see BWIFI_SEC_TYPE_T
 * @passwd: password
 * @ssid: ssid
 * @hidden: Whether to ignore broadcast SSID
 *          0 = broadcast ssid;
 *          1 = hide ssid with zero length;
 *          2 = hide ssid with zero contents
 *
 * @returns: see enum adhoc_status_code
*/
u8 adhoc_start(u8 channel_id, enum bandwidth_type bandwidth, bool is_6ghz, bool bcn,
               BWIFI_SEC_TYPE_T security, char *passwd, char *ssid, uint8_t hidden);

/**
 * adhoc_stop - Stop adhoc
 *
 * @returns: void
*/
void adhoc_stop(void);

/**
 * adhoc_create_link - Create a adhoc link
 *
 * @mac_addr_peer: peer mac address
 * @protocol: protocol type peer device use, see protocol_type
 * @bandwidth: bandwidth type peer device use, see bandwidth_type
 * @tx_mcs: max tx mcs use, need to according with protocol
 * @rx_mcs: max rx mcs use, need to according with protocol
 * @nss: number of streams (VHT & HE only)
 *
 * @returns: see enum adhoc_status_code
*/
u8 adhoc_create_link(u8 *mac_addr_peer, enum protocol_type protocol,
                   enum bandwidth_type bandwidth, u8 tx_mcs, u8 rx_mcs, u8 nss);

/**
 * adhoc_del_link - Delete a adhoc link
 *
 * @mac_addr_peer: the link's mac address need to del
 *
 * @returns: see enum adhoc_status_code
*/
u8 adhoc_del_link(u8 *mac_addr_peer);

/**
 * adhoc_add_key - Add key to communicate with target adhoc
 *
 * @key_idx: index of the key
 * @cipher: cipher of the key @ref ENUM_WIFI_CIPHER_TYPE
 * @key: pointer to the key data
 * @key_len: length of the key data
 * @seq: pointer to the sequence number
 * @seq_len: length of the sequence number
 * @mac_addr: mac address to which the key is used, %NULL for a group key.
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_add_key(u8 key_idx, u8 cipher, u8 *key, int key_len, u8 *seq, int seq_len, u8 *mac_addr);

/**
 * adhoc_del_key - Del key for target adhoc
 *
 * @key_idx: index of the key
 * @mac_addr: mac address to which the key is used, %NULL for a group key.
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_del_key(u8 key_idx, u8 *mac_addr);

typedef void (*adhoc_recv_handler)(u8 *data, int length, void *arg);

typedef void (*adhoc_bcn_recv_handler)(void *bssid, u8 *data, int length, void *arg);

typedef void (*adhoc_cca_result_handler)(u16 channel, u32 busy_time, u32 detect_time, int average_rssi,
                                         float rssi_linear, void *arg);

typedef void (*adhoc_radar_recv_handler)(u16 freq);

typedef void (*adhoc_bcn_q_tx_done_handler)(uint32_t tx_retry_cnt, uint32_t tx_acked_bitmap, uint64_t tx_comp_timestamp, uint32_t ack_info, uint32_t *fhss_tx_comp_time);

typedef void (*adhoc_tx_data_frame_ack_handler)(void *arg);

typedef void (*adhoc_tx_pktloss_info_handler)(u8 vif_idx, u8 *addr, u32 tx_cont_fail_pkts);

/**
 * adhoc_afh_candidate_ch_result_handler - Callback for AFH (Adaptive Frequency Hopping)
 *                                         candidate channel detection results.
 *
 * This handler is invoked when the AFH channel detection completes, providing
 * the list of candidate channels along with their RSSI measurements.
 *
 * If process by WiFi driver, the following parameters are matter.
 * @ch_cnt:    Number of candidate channels the AFH scan found.
 * @ch_list:   Pointer to the array of candidate channel numbers (length = ch_cnt).
 *
 * If processed by user, the following parameters are not matter.
 * @avg_rssi:  Pointer to the array of average RSSI values for each channel (dBm).
 * @sm_rssi:   Pointer to the array of smoothed RSSI values for each channel (dBm).
 * @rssi_len:  Length of the RSSI arrays (equals AFH_MAX_CHANNELS).
 */
typedef void (*adhoc_afh_candidate_ch_result_handler)(u8 ch_cnt, u16 *ch_list,
                                                      s32 *avg_rssi, s16 *sm_rssi, int rssi_len);

/**
 * adhoc_recv_cb_register - Register the data recive callback function
 *
 * @cb: receive callback function pointer
 * @arg: pointer to argument
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_recv_cb_register(adhoc_recv_handler cb, void *arg);

/**
 * adhoc_bcn_recv_cb_register - Register the bcn recive callback function
 *
 * @cb: receive callback function pointer
 * @arg: pointer to argument
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_bcn_recv_cb_register(adhoc_bcn_recv_handler cb, void *arg);

/**
 * adhoc_spurious_recv_cb_register - Register the spurious recive callback function
 *      Receive peer data before create link, may carry some information
 *
 * @cb: receive callback function pointer
 * @arg: pointer to argument
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_spurious_recv_cb_register(adhoc_recv_handler cb, void *arg);

/**
 * adhoc_cca_detect_cb_register - Register the off work channel cca result recv callback
 *
 * @cb: receive callback function pointer
 * @arg: pointer to argument
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_cca_detect_cb_register(adhoc_cca_result_handler cb, void *arg);



/**
 * adhoc_csi_info_recv_cb_register - Register csi info recv callback
 *
 * @cb: receive callback function pointer
 * @arg: pointer to argument
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_csi_info_recv_cb_register(adhoc_radar_recv_handler cb, void *arg);

/**
 * adhoc_radar_detected_cb_register - Register radar detected event recv callback
 *
 * @cb: receive callback function pointer
 * @arg: pointer to argument
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_radar_detected_cb_register(adhoc_radar_recv_handler cb, void *arg);

/**
 * adhoc_bcn_q_tx_done_cb_register - Register bcn q tx done callback
 *
 * @cb: receive callback function pointer
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_bcn_q_tx_done_cb_register(adhoc_bcn_q_tx_done_handler cb);

/**
 * adhoc_tx_data_frame_ack_cb_register - Register tx data frame ack callback
 *
 * @cb: receive callback function pointer
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_tx_data_frame_ack_cb_register(adhoc_tx_data_frame_ack_handler cb);

/**
 * adhoc_tx_pktloss_info_cb_register - Register tx pktloss info callback
 *
 * @cb: receive callback function pointer
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_tx_pktloss_info_cb_register(adhoc_tx_pktloss_info_handler cb);

/**
 * adhoc_afh_candidate_ch_cb_register - Register AFH candidate channel callback
 *
 * @cb: receive callback function pointer
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_afh_candidate_ch_cb_register(adhoc_afh_candidate_ch_result_handler cb);

/**
 * adhoc_xmit - Transmit data in normal
 *
 * @dest: destination mac address
 * @source: source mac address
 * @data: pointer to the data need to send
 * @data_len: data length
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_xmit(const u8 *dest, const u8 *source, const u8 *data, int data_len);

/**
 * adhoc_xmit_sync - Transmit data in synchronization way
 *      It will specify the transmission time. And stop CCA and backoff during transmit process
 *
 * @timestamp: expect transmit time
 * @dest: destination mac address
 * @source: source mac address
 * @data_type: 802.1h data type
 * @data: pointer to the data need to send
 * @data_len: data length
 *
 * @returns: 0 on success, others on fail
 *
 * @Notes: Only support in adhoc_start(param bcn=0 mode)
 *
*/
int adhoc_xmit_sync(u64 timestamp, const u8 *dest, const u8 *source,
                  const u8 *data, int data_len);

/**
 * adhoc_fhss_tx - Transmit data with frequency hopping
 *
 * @timestamp: expect transmit time
 * @dest: destination mac address
 * @source: source mac address
 * @data_type: 802.1h data type
 * @data: pointer to the data need to send
 * @data_len: data length
 * @fhss_tx_cnt: if 0,this API is same as adhoc_xmit_sync. OR 1~3, means send 1~3 times.
 * @fhss_tx_info: config every tx time, tx channel
 *
 * @returns: void
 *
*/
void adhoc_fhss_tx(u64 timestamp, const u8 *dest, const u8 *source,
                  const u8 *data, int data_len, u8 fhss_tx_cnt, struct adhoc_fhss_tx_info *fhss_tx_info);

/**
 * adhoc_fhss_bcn_tx - Transmit bcn with frequency hopping
 *
 * @timestamp: expect transmit time
 * @fhss_tx_cnt: if 0,this API is same as adhoc_xmit_sync. OR 1~3, means send 1~3 times.
 * @fhss_tx_info: config every tx time, tx channel
 *
 * @returns: void
 *
*/
void adhoc_fhss_bcn_tx(u64 timestamp, u8 fhss_tx_cnt, struct adhoc_fhss_tx_info *fhss_tx_info);

/**
 * adhoc_xmit_sync_set_rates - fix rate ( (Used for adhoc_xmit_sync API))
 *
 * @retry_cnt: retry_cnt
 * @rates: an array with retry_cnt size.
 * @rate[0]..rate[retry_cnt-1]: the define is same as [union rwnx_rate_ctrl_info] and [idx_to_rate_cfg]
 *
*/
void adhoc_xmit_sync_set_rates(u8 retry_cnt, u32 *rates);

/**
 * adhoc_set_tx_ack_mode
 *
 * @no_ack: TRUE:no excepted ack; FALSE:normal ack
 *
*/
void adhoc_set_tx_ack_mode(bool no_ack);

/**
 * adhoc_trigger_bcn: trigger send beacon frame
 *
 * @timestamp: expect beacon transmit time
 *
*/
int adhoc_trigger_bcn(u64 timestamp);

/**
 * adhoc_bcn_ie_update - Update beacon vendor ie
 *
 * @ie: pointer to the added information
 * @ie_len: information length
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_bcn_ie_update(const u8 *ie, u32 ie_len);

/**
 * adhoc_freq_hop_cfg - Do frequency hop congfig
 *
 * @ch_array: pointer to the channel list
 * @ch_num: number of channel in the list
 * @start_time: the start time of hop frequency
 * @peroid: the peroid to hop
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_freq_hop_cfg(u8 *ch_array, u8 ch_num, u32 start_time, u32 period);

/**
 * adhoc_tx_cfg - Config some tx parameters (Used for adhoc_xmit API)
 *
 * @cfg_id: the id of config data
    0 - fix rate retry count
    1 - fix rate table
 * @cfg_data: pointer to the config data
    fix rate retry count:
        bit[0 - 1]: rate idx 0 tx count, max count = 3
        bit[2 - 3]: rate idx 1 tx count, max count = 3
        bit[4 - 5]: rate idx 2 tx count, max count = 3
        bit[6 - 7]: rate idx 3 tx count, max count = 3
    fix rate table:
        bit[0 - 7]: configuration of rate idx 0, bit[0-3] for MCS, bit[4-5] for BW, bit[6] is short-gi, bit[7] is HE DCM
        bit[8 - 15]: configuration of rate idx 1, the same definition as rate idx0
        bit[16 - 23]: configuration of rate idx 2, the same definition as rate idx0
        bit[24 - 31]: configuration of rate idx 3, the same definition as rate idx0
 * @cfg_len: length of the config data
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_tx_cfg(u8 cfg_id, u8 *cfg_data, u8 cfg_len);

/**
 * adhoc_send_link_info - Send link information to master
 *
 * @dest: pointer to the master mac address
 * @info: pointer to the information
 * @info_len: information length
 *
 * @returns: 0 on success to push data, others on fail
 *
*/
int adhoc_send_link_info(const u8 *dest, const u8 *info, int info_len);

/**
 * adhoc_detect_channel_cca - Detect given channel CCA busy given time in work mode.
 *      Detect result will report by cb register by user.
 *
 * @channel: channel to detect
 * @start_time: time to start detect cca, in us ref to TSF value
 * @detect_time: detect time, in us
 * @freq_hop: the freq after cca detect, eg.2412. 0 means back to origin channel
 * @flags: control flags.
 *         reference to cca_detect_flag
 * @is_6ghz: Indicates whether it is a 6G channel
 *
 * @returns: 0 on success to set/start detect, others on fail
 *
*/
int adhoc_detect_channel_cca(u16 channel, u64 start_time, u32 detect_time, u32 freq_hop, u8 flags,
                             bool is_6ghz);

/**
 * adhoc_get_no_pkt_rssi - Get rssi with no packet, energy over air.
 *
 * @returns: rssi value, unit dbm
 *
*/
int8 adhoc_get_no_pkt_rssi(void);

/**
 * adhoc_get_cur_tx_ack_bitmap
 *
 * @return: the ack bitmap of last tx. eg.bit(n)=1 means the n time tx has been acked.
*/
uint32_t adhoc_get_cur_tx_ack_bitmap(void);

/**
 * adhoc_get_cur_rx_succ_cnt
 *
 * @return: the count of current packet received.
*/
uint32_t adhoc_get_cur_rx_succ_cnt(void);

/**
 * adhoc_wifi_csi_cap_req - Capture once csi for the latest receive
 *
 * @return: 0 - sucess capture, other - fail.
*/
int adhoc_wifi_csi_cap_req(void);

/**
 * adhoc_check_open - Check if adhoc mode is opened
 *
 * @return: true - open, false - close.
*/
bool adhoc_check_open(void);

/**
 * adhoc_get_peer_query - Get station entry list
 *
 * @return: the count of entry list, -1 on fail.
*/
int adhoc_get_peer_query(struct bwifi_mac_addr *mac_list, int count);

#ifdef WIFI_MULTICAST_ACK
/**
 * adhoc_set_multicast_ack_cfg - Set BES multicast configuration.
 *  Depend on chip type
 *
 * @cfg: configuration, see struct bwifi_multicast_ack_cfg.
 *
 * @return: 0 - sucess, other - fail.
*/
int adhoc_set_multicast_ack_cfg(struct bwifi_multicast_ack_cfg *cfg);
#endif

#ifdef HARQ_MODE_SUPPORT
/**
 * adhoc_harq_xmit - Transmit data in HARQ mode
 *
 * @dest: destination mac address
 * @source: source mac address
 * @data: pointer to the data need to send
 * @data_len: data length
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_harq_xmit(const u8 *dest, const u8 *source, const u8 *data, int data_len);
#endif

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
/**
 * adhoc_xmit_rate_ctrl - Configure the rate, retry count and modulation mode for each data frame
 *
 * @tx_ctrl: configuration, see struct tx_data_frame_ctrl.
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_xmit_data_ctrl(struct tx_data_frame_ctrl *tx_ctrl);
#endif

/**
 * adhoc_afh_channel_detect - Detect given channels' RSSI
 *      Detect result will report by cb register by user.
 *
 * @band: detect band
 * @param: detect params, reference to struct afh_detect_param
 *
 * @returns: 0 on success to set/start detect, others on fail
 *
*/
int adhoc_afh_channel_detect(u8 band, struct afh_detect_param *param);

/**
 * adhoc_burst_xmit - Transmit burst data, max 128 packets
 * @tx_buf_list: list of net_buf_struct
 * @timestamp: expect transmit time
 *
 * Each net buffer payload shall start with struct burst_tx_info, followed by the frame data.
 *
 * @returns: 0 on success, others on fail
 *
*/
int adhoc_burst_xmit(struct qlist *tx_buf_list, u64 timestamp);

#ifdef __cplusplus
}
#endif

#endif
