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

#ifndef BWIFI_INTERFACE_H
#define BWIFI_INTERFACE_H

#include "plat_types.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "wifi_def.h"
#include "bwifi_common.h"
#include "bwifi_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    WIFI_USER_EVT_SCAN_DONE,
    WIFI_USER_EVT_SCHED_SCAN_DONE,
    WIFI_USER_EVT_CONN_INTER_STATE,
    WIFI_USER_EVT_CONNECTED,
    WIFI_USER_EVT_GOT_IP,
    WIFI_USER_EVT_DISCONNECTED,
    WIFI_USER_EVT_ROAM_COMPLETE,
    WIFI_USER_EVT_AP_ENABLED,
    WIFI_USER_EVT_AP_DISABLED,
    WIFI_USER_EVT_AP_STA_CONNECTED,
    WIFI_USER_EVT_AP_STA_DISCONNECTED,
    WIFI_USER_EVT_WORK_CHANNEL_CHANGE,
    WIFI_USER_EVT_COEX_MODE_CHANGE,
    WIFI_USER_EVT_P2PMODE_EVENT,

#if (WIFI_STACK_VER == 2)
    WIFI_USER_EVT_RM_EXT_EVENT,
    /* Wakeup source event: MCU woken up by Wi-Fi FW, reports the wakeup source. */
    WIFI_USER_EVT_WAKEUP_SRC,
#endif

    WIFI_USER_EVT_FATAL_ERROR,

    /* If user layer wants to take over the initiative of Wi-Fi reset,
     * register this event for the timing to trigger reset.
     * Mutually exclusive with RESET_START/RESET_DONE.
     */
    WIFI_USER_EVT_MAC_RESET_REQUEST,
    /* If user layer is only interested in the process of Wi-Fi reset,
     * register these events to get notify when reset start/end.
     */
    WIFI_USER_EVT_MAC_RESET_START,
    WIFI_USER_EVT_MAC_RESET_DONE,

    WIFI_USER_EVT_MAX
} WIFI_USER_EVT_ID;

enum bwifi_logic_dbg_report_type {
    LOGIC_DBG_REPORT_TYPE_TRIGGER = 0, /* Report the logic debug results by manual triggering */
    LOGIC_DBG_REPORT_TYPE_AUTO,        /* Report the logic debug results automatically */
    LOGIC_DBG_REPORT_TYPE_MAX          /* The maximum value of the count of reporting types */
};

/* Maximum number of subscribers for Wi-Fi user events. */
#define WIFI_USER_EVT_SUBSCRIBER_CNT             4

/* Generate bit mask for the specific Wi-Fi user event.
 * Usage: pass the suffix of the enum name, e.g., WIFI_USER_EVT_BIT(CONNECTED) expands
 * to (1UL << WIFI_USER_EVT_CONNECTED). */
#define WIFI_USER_EVT_BIT(suffix)                (1UL << (WIFI_USER_EVT_##suffix))

typedef void (*user_evt_handler_t)(WIFI_USER_EVT_ID evt_id, void *arg);

/*
 * Register the user event handler for Wi-Fi user events.
 * return 0 on success, or negative on failure.
 *
 * Note: sub_events is a bitmap indicating which events are subscribed.
 */
int bwifi_reg_user_evt_handler(uint32_t sub_events, user_evt_handler_t cb);
/*
 * Unregister the user event handler for Wi-Fi user events.
 * return 0 on success, or negative on failure.
 *
 * Note: sub_events is a bitmap indicating which events are unsubscribed.
 */
int bwifi_unreg_user_evt_handler(uint32_t sub_events, user_evt_handler_t cb);
/*
 * Register the handler for Wi-Fi management frames.
 * Note: subscribe_types is a bitmap of mgmt frame subtypes to subscribe, @ref wifi_mgmt_stype
 *       for definitions of specific frame types.
 */
void bwifi_reg_mgmt_recv_handler(wifi_mgmt_recv_handler cb, uint16_t subscribe_types);
/*
 * Unregister the handler for Wi-Fi management frames.
 */
void bwifi_unreg_mgmt_recv_handler(void);
/*
 * Register the handler for ethernet frame.
 */
void bwifi_reg_eth_input_handler(eth_input_handler cb);
/*
 * Unregister the handler for ethernet frame.
 */
void bwifi_unreg_eth_input_handler(void);
#ifdef __SNIFFER_MODE__
/*
 * Register the handler for sniffer frame.
 */
void bwifi_reg_sniffer_recv_handler(sniffer_recv_handler cb);
/*
 * Unregister the handler for sniffer frame.
 */
void bwifi_unreg_sniffer_recv_handler(void);
/*
 * Send sniffer cmd.
 * return 0 on success, or negative on failure.
 */
int bwifi_sniffer_cmd(int cmd, void *param);
#endif
#if WIFI_NET_TOOL_SUPPORT
/*
 * Add network test tool tcpdump element to wpa_supplicant
 */
typedef void (*bwifi_tcpdump_callback)(unsigned char *buf, int len);
void bwifi_reg_tcpdump_handler(bwifi_tcpdump_callback cb);
void bwifi_unreg_tcpdump_handler(void);
#endif
/*
 * Add network config to wifi stack
 * return the allocated network id, or negative on failure.
 */
int bwifi_add_network(struct bwifi_network_config *config);
/*
 * Modify network config item
 * return the result of current operation
 */
int bwifi_modify_network(struct bwifi_config_item *item);
/*
 * Get network configs saved in wifi stack
 * Set a maximum number of items to fetch, if count is 0,
 * just return the actual number of network configs currently saved.
 * return the number of fetched networks
 */
int bwifi_get_configured_networks(struct bwifi_network_info *network, int count);
/*
 * Delete network config saved in wifi stack
 * It will check ssid, passwd, hidden, web_keyid, bssid (if not zero),
 * if config is NULL or config->ssid is zero length, delete all.
 */
int bwifi_del_network(struct bwifi_network_config *config);

#if 0
/*
 * Save network config to flash (max 8)
 */
int bwifi_save_config(struct bwifi_network_config *config);
/*
 * Get network configs saved in flash
 * return the number of networks
 */
int bwifi_get_saved_config(struct bwifi_network_config *config, int count);
/*
 * Find network config saved in flash who matches with the specified ssid
 */
int bwifi_find_saved_config_by_ssid(const char *ssid, struct bwifi_network_config *config);
/*
 * Delete network config saved in flash
 * It will check ssid, passwd, hidden, web_keyid, bssid (if not zero),
 * if config is NULL or config->ssid is zero length, delete all.
 */
int bwifi_del_config(struct bwifi_network_config *config);
/*
 * wifi record interface
 */
int bwifi_find_record(const char *type, void *record_info);
int bwifi_add_record(void *record_info);
int bwifi_del_record(char *type);
#endif

/*
 * Scan for wildcard ssid and saved hidden ssids
 * you can get bss list from bwifi_get_scan_result
 * return bss number or error code
 */
int bwifi_scan(void);
/*
 * Scan for specified ssid (if not NULL) on the specified channels (if no 0)
 * you can get bss list from bwifi_get_scan_result
 * return bss number or error code
 */
int bwifi_config_scan(struct bwifi_scan_config *scan_config);
/*
 * Get scan result
 */
int bwifi_get_scan_result(struct bwifi_bss_info *result, int count);
/*
 * Clear saved scan list which is not in use
 */
void bwifi_flush_scan_result(void);
/*
 * Auto connect to an AP saved in wpa_supplicant
 */
int bwifi_auto_connect(void);
/*
 * Connect to an AP assigned by user config
 *
 * This function will add the network config to wpa_supplicant and trigger new connection.
 * If user wants to connect to another AP after connected:
 *   1. bwifi_disconnect()
 *   2. bwifi_connect(config)
 */
int bwifi_connect(struct bwifi_network_config *config);
/*
 * Connect to an AP via WPS PBC
 */
int bwifi_connect_wps_pbc(void);
/*
 * Connect to specified ssid, passwd can be NULL for unencrypted AP.
 */
int bwifi_connect_to_ssid(const char *ssid, const char *passwd, int8_t wep_keyid, uint8_t hidden,
                          uint8_t *bssid, struct bwifi_connect_config_extra *extra);

#ifdef IEEE8021X_SUPPORT
/*
 * Add client certificate and private key in wpa_supplicant
 */
int bwifi_set_eap_config(uint8_t *client_cert, uint32_t client_cert_len,
                         uint8_t *private_key, uint32_t private_key_len);
/*
 * Connect to enterprise ssid, passwd can't be NULL for eap_tls type
 */
int bwifi_connect_to_ssid_with_enterprise(const char *ssid, const char *identity,
                                          const char *passwd, BWIFI_EAP_TYPE_T eap_type,
                                          BWIFI_EAP_TYPE_T phase2_type);
#endif
/*
 * Connect to specified bssid, passwd can be NULL for unencrypted AP.
 */
int bwifi_connect_to_bssid(uint8_t *bssid, const char *passwd);
/*
 * Connect to specified network by network id allocated in wpa_supplicant.
 */
int bwifi_connect_to_nid(int nid);
/*
 * Disconnect to current connected AP or stop connecting to AP
 */
int bwifi_disconnect(void);

/*
 * Quick connect functions
 */
int bwifi_get_quick_connect_config(struct bwifi_quick_connect_config *quick_config);
int bwifi_set_quick_connect_config(struct bwifi_quick_connect_config *quick_config);
int bwifi_del_quick_connect_config(void);
int bwifi_quick_connect(struct bwifi_quick_connect_config *quick_config);

/*
 * Set timeout value for wifi connection progress.
 *
 * @timeout: Timeout value, in milliseconds.
 * Returns: void.
 */
void bwifi_set_connect_timeout(uint32_t timeout);

/*
 * Set the retry count for auto reconnection after disconnection.
 *
 * @retry_cnt: Retry count for auto reconnection.
 * Returns: void.
 */
void bwifi_set_reconnect_retries(uint8_t retry_cnt);

/*
 * Get current retry count of auto reconnection
 *
 * Returns: Retry count of auto reconnection.
 */
uint8_t bwifi_get_reconnect_retries(void);

/**
 * Get the SSID of current connection.
 *
 * @ssid: SSID buffer, 32 bytes data. Note:the length of the SSID buffer
 *        must not be less than SSID_MAX_LEN.
 * @ssid_len: Returned SSID length.
 * Returns: 0 - success, other - failure.
 */
int bwifi_get_current_ssid(uint8_t *ssid, uint8_t *ssid_len);

/**
 * Get the BSSID of current connection.
 *
 * @bssid: Buffer to store the retrieved BSSID.
 * Returns: 0 - success, other - failure.
 */
int bwifi_get_current_bssid(uint8_t *bssid);

/**
 * Get current connected BSS capability of station interface.
 *
 * @capa: Pointer to the structure containing the retrieved capability.
 * Returns: 0 - success, other - failure (e.g. not connected)
 */
int bwifi_get_current_bss_capa(struct bwifi_bss_capa *capa);

/**
 * Get the working channel of current connection.
 *
 * Returns: Current channel number.
 */
uint8_t bwifi_get_current_channel(void);

/**
 * Get the current RSSI of the station connection.
 *
 * Returns: RSSI value in dBm.
 */
int8_t bwifi_get_current_rssi(void);

/**
 * Get the current transmission rate of the station connection.
 *
 * Returns: Rate index,
 *          bit 31: MCS rate flag;
 *          bit 30:ShortGI flag;
 *          bit 29~26: BW (0:20M, 1:40M, other:reserved);
 *          bit 25-0: MCS index.
 */
int bwifi_get_current_rate(void);

/**
 * Get the link info statistics of current station connection which can be used to
 * evaluate network traffic.
 *
 * @info: Pointer to a bwifi_station_linkinfo struct to linkinfo statistics.
 * Returns: void.
 */
void bwifi_get_station_linkinfo(struct bwifi_station_linkinfo *info);

/**
 * Get the CCA busy ratio on the channel of station connection.
 *
 * Returns: Per thousand of CCA busy time over measurement time, calculated from
 *          last measure start on this channel to the time we obtained.
 */
uint32_t bwifi_get_cca_busy_ratio(void);

/**
 * Get device MAC address for specified interface type.
 *
 * @type: Interface type, station, AP or P2P.
 * @addr: Buffer to store the retrieved MAC address.
 * Returns: 0 - success, other - failure.
 */
int bwifi_get_dev_mac(BWIFI_INTF_TYPE_T type, uint8_t *addr);

#if !LWIP_SUPPORT
/*
 * Set netif ip addr to wifi mac layer for ARP filter feature
 *
 * This function should only be called when SDK inside LWIP is turned off
 * and DHCP procedure is also taken over by user's LWIP stack,
 * we need user to tell us the assigned local ip addr.
 */
int bwifi_set_ip_addr(BWIFI_INTF_TYPE_T type, struct ip_info *ip);
#endif

/*
 * Set netif ps config to wifi mac layer: only BES call it.
 *
 * @type: interface type, station, AP or P2P.
 * @ps: 0 = disable, 1 = enable
 * Returns: 0 on success or negtive on failure
 */
int bwifi_set_ps_cfg(BWIFI_INTF_TYPE_T type, uint8_t ps);


/*
 * Get netif ps config
 *
 * @type: interface type, station, AP or P2P.
 * Returns: ps set value
 */
uint8_t bwifi_get_ifa_ps_cfg(BWIFI_INTF_TYPE_T type);

/*
 * Set netif powersave config for user application
 *
 * @type: interface type, station, AP or P2P.
 * @ps: 0 = disable, 1 = enable
 * Returns: 0 on success or negtive on failure
 */
int bwifi_set_ifa_ps_cfg(BWIFI_INTF_TYPE_T type, uint8_t ps);

/**
 * Test whether wifi module is initialized
 *
 * Returns: true or false
 */
bool bwifi_init_done(void);

/*
 * Initialize wifi hardware and interface
 */
int bwifi_init(void);

/**
 * Deinitialize wifi hardware and interface
 * @flag: deinit control flag, refer to WIFI_DEINIT_FLAG_XXX in wifi_def.h
 */
int bwifi_deinit(uint8_t flag);

/*
 * Set country code
 * @country_code: Two octets string to represent a country code
 * If not set, we use the default country code CN.
 */
int bwifi_set_country_code(char *country);
/*
 * Get current country code
 */
int bwifi_get_country_code(char *country);

/*
 * Get supported channel list
 * @chan_list:  List of available channel frequency
 * Returns: Number of available channels - success, negative - failure
 */
int bwifi_get_supported_chan_list(int *chan_list);

/*
 * Set wpa log level
 */
int bwifi_set_wpa_log_level(char *level);

/*
 * Switch channel for specific interface mode
 * @type: Type of interface mode
 * @prim20_channel: primary channel
 * @bandwidth: bandwidth
 * @csa_count: Number of Beacons including CSA element until channel switch
 * @is_6ghz: Indicates whether it is a 6G channel
 * Returns: 0 on success or negtive on failure
 */
int bwifi_switch_channel(BWIFI_INTF_TYPE_T type, uint8_t prim20_channel, uint8_t bandwidth,
                         uint8_t csa_count, bool is_6ghz);

#ifdef __AP_MODE__
/*
 * Start softap with previous configuration
 */
int bwifi_softap_start(void);

/*
 * softap mode disconnect a station
 */
int bwifi_softap_disconnect_sta(uint8_t *mac_addr);

/*
 * Stop softap
 */
void bwifi_softap_stop(void);

/**
 * Set softap basic configuration
 *
 * @ssid: AP's SSID
 * @channel: Primary channel for AP to start on
 * @bandwidth:
 *     0 = 20M;
 *     1 = 40M;
 *     2 = 80M
 * @hidden: Whether to ignore broadcast SSID
 *     0 = broadcast ssid;
 *     1 = hide ssid with zero length;
 *     2 = hide ssid with zero contents
 * @security: Enum of security type
 * @password: User passphrase
 * @extra: Extra configuration
 *
 * Returns: 0 on success, nagtive if invalid arguments
 */
int bwifi_softap_set_config(char *ssid,
                            uint8_t channel, uint8_t bandwidth,
                            uint8_t hidden,
                            BWIFI_SEC_TYPE_T security,
                            char *passwd,
                            struct bwifi_softap_config_extra *extra);

/*
 * Set softap's maximum client number
 * This function should be called after bwifi_softap_set_config and
 * before bwifi_softap_start.
 * @sta_num: Maximum number of STAs
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_softap_set_max_client(int sta_num);
/*
 * Add vendor elements in softap's Beacon/ProbeRsp
 * @ie: Pointer to raw data of vendor elements
 * @ie_len: Length of vendor elements
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_softap_add_vendor_elements(const uint8_t *ie, size_t ie_len);
/*
 * Get softap's client list
 * @mac_list: Pointer to buffer to store the mac address list
 * @count: STA count to retrieve, returns the actual connected STA count
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_softap_get_station_list(struct bwifi_mac_addr *mac_list, int *count);
/*
 * bwifi_softap_get_sta_linkinfo - get link info of the specified peer station
 * @mac_addr: MAC address of the peer station
 * @info: Pointer to store the station's link info
 * Returns: 0 on success, nagtive on failure
*/
int bwifi_softap_get_sta_linkinfo(uint8_t *mac_addr, struct bwifi_station_linkinfo *info);
#endif

/*
 * Get the current status of STA interface
 *
 * Returns: Current status @ref BWIFI_STATUS_T, or BWIFI_STATUS_INVALID if the
 * status query failed (e.g. wifi not inited / mgmt send fail).
 */
BWIFI_STATUS_T bwifi_get_current_status(void);

/*
 * Get the current status of SoftAP interface
 *
 * Returns: Current status @ref BWIFI_SOFTAP_STATUS_T, or BWIFI_SOFTAP_STATUS_INVALID
 * if the status query failed.
 */
BWIFI_SOFTAP_STATUS_T bwifi_softap_get_current_status(void);

/*
 * This function is used for userspace to send an encapsulated mgmt frame.
 * @type:  Type of interface to send the frame
 * @data:  Pointer to the frame data
 * @len:   Length of the frame data
 * @noack: Whether need to wait for ack
 * @chan:  Channel on which to send, or 0 for not specified (interface working channel)
 */
int bwifi_send_mgmt_frame(BWIFI_INTF_TYPE_T type, const uint8_t *data, size_t len, int noack, uint8_t chan);

/*
 * Enable or disable Wi-Fi recovery mechanism on fatal error.
 * which is turned off by default for debug purpose.
 */
void bwifi_recovery_enable(bool en);

/**
 * Set fix data rate for Wi-Fi transmission
 * @mac_addr: MAC address of the peer STA
 * @fix_rate_idx
 *   - 0 ~ 3:   DSSS/CCK rates: 1, 2, 5.5, 11;
 *   - 4 ~ 5:   reserved;
 *   - 6 ~ 13:  legacy OFDM rates: 6, 9, 12, 18, 24, 36, 48, 54;
 *   - 14 ~ 21: 1*1 MCS rates: MCS0 ~ MCS7;
 *   - 0xff:    default value to disable the fix rate function.
 *   - value >= WIFI_FIX_RATE_MIN_VALUE (0x1<<16) is mask as a fix rate table.
 *           bit[0-7] rate idx 0
 *               bit[0-3] is MCS, bit[4-5] is BW, bit[6] is S-GI, bit[7] is HE DCM
 *           bit[8-15] rate idx 1
 *               bit[8-11] is MCS, bit[12-13] is BW, bit[14] is S-GI, bit[15] is HE DCM
 *           bit[16-23] rate idx 2
 *               bit[16-19] is MCS, bit[20-21] is BW, bit[22] is S-GI, bit[23] is HE DCM
 *           bit[24-31] rate idx 3
 *               bit[24-27] is MCS, bit[28-29] is BW, bit[30] is S-GI, bit[31] is HE DCM
 */
void bwifi_set_fix_rate(const uint8_t *addr, uint32_t fix_rate_idx);

#ifdef ENABLE_FW_KEEP_ALIVE
/*
 * Set ip keep alive feature's parameters.
 * @paras: ip alive parameters
 * Returns: The idx of tcp stream when adding one or the delete result when deleting one
 */
int bwifi_set_ip_alive(struct ip_alive_param *paras);

/*
 * Enable/disable ip keep alive function.
 * @period: interval to send tcp/udp heartbeat in seconds, set to 0 will stop sending out any
 *
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_enable_ip_alive(uint16_t period);
#endif

#ifdef __SET_MULTICAST_FILTER__
/*
 * Set a multicast address filter.
 * @mode: 0 - disable filter
 *        1 - enable filter
 *        2 - clean multicast address table
 *        3 - filter all multicast frames
 *        4 - add filter
 *        5 - del filter
 * @addr: mac address to filter
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_set_multicast_filter(uint8_t mode, uint8_t *addr);
#endif

#ifdef __SET_BROADCAST_FILTER__
/*
 * Enable/disable broadcast filter.
 * @enable: 0 - disable, 1 - enable
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_set_broadcast_filter(uint8_t enable);
#endif

#ifdef __SET_ARP_OFFLOAD__
/*
 * Enable/disable arp offload.
 * @enable: 0 - disable, 1 - enable
 * @ext_flag: 0 -internal, 1-export to user
 * @ipv4_addr: external ipv4 addr
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_set_arp_offload(uint8_t enable, uint8_t ext_flag, uint32_t ipv4_addr);
#endif

/*
 * Do wifi reset
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_reset(void);

/*
 * wifi power on/off
 * onoff: 1 - wifi power on, 0 - wifi power off
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_power_on(uint8_t onoff);

/*
 * get free buf to send
 * Returns: address of buf pointer
 */
static inline uint8_t ** bwifi_get_data_buf(void)
{
    return (uint8_t **)BWIFI_HAL_API_CALL(get_send_buf);
}

/*
 * send data buf
 * @devnum: dev interface number
 * @tx_buf: address of send buffer pointer
 * @tx_len: send data length
 * Returns: 0 on success, nagtive on failure
 */
static inline int bwifi_send_data_buf(uint8_t devnum, uint8_t **tx_buf, uint16_t tx_len)
{
    return BWIFI_HAL_API_CALL(data_send, devnum, tx_buf, tx_len);
}

#ifdef WIFI_RPMSG_WAKEUP_V2
/*
 * wakeup or sleep tx
 * @wakeup: wakeup or sleep
 * Returns: 0 on success, nagtive on failure
 */
static inline int bwifi_wakeup_tx(bool wakeup)
{
    return BWIFI_HAL_API_CALL(wakeup_tx, wakeup);
}
#endif

/*
 * bwifi_str_cmd - send string command
 * @type: command type, 0 - rf test, other - reserved
 * @cmd_buf: command string end with '\0'
 * @rsp_buf: pointer to the buffer that contains the response string
 * @rsp_size: size of the buffer
 * Returns: 0 - success, other - failure
 */
int bwifi_str_cmd(uint8_t type, char *cmd_buf, char *rsp_buf, size_t rsp_size);

/**
 * bwifi_dat_cmd - send data command to wifi subsystem
 * @type: command type @ref enum bwifi_dat_cmd_type
 * @data_buf: pointer of the buffer to send or receive data.
 * @buf_len: length of the data to be sent or buffer size to receive
 * Returns: 0 - success, other - failure
 */
int bwifi_dat_cmd(uint8_t type, uint8_t *data_buf, size_t buf_len);

/*
 * bwifi_check_capability - Check whether the macros in struct bwifi_hal_ops are aligned
 * Instruction: First, at the begining of bwifi_init(), the state of macros in bwifi_hal_ops
 * are saved with varible g_wifi_hal_cap; Then we can check the state of macros in bwifi_hal_ops
 * after bwifi_init() through call this function bwifi_check_capability().
 * Returns: 0 - success, other - failure
 */
extern uint32_t g_wifi_hal_cap;
static inline int bwifi_check_capability(uint32_t *localCap)
{
    uint32_t local_cap = 0;

#ifdef __AP_MODE__
    local_cap |= (1 << 0);
#endif

#ifdef ENABLE_FW_KEEP_ALIVE
    local_cap |= (1 << 1);
#endif

#ifdef __SNIFFER_MODE__
    local_cap |= (1 << 2);
#endif

#ifdef CSI_REPORT
    local_cap |= (1 << 3);
#endif

#ifdef __P2P_MODE_SUPPORT__
    local_cap |= (1 << 4);
#endif

#ifdef __SET_MULTICAST_FILTER__
    local_cap |= (1 << 5);
#endif

#ifdef __SET_BROADCAST_FILTER__
    local_cap |= (1 << 6);
#endif

#ifdef __SET_ARP_OFFLOAD__
    local_cap |= (1 << 7);
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
    local_cap |= (1 << 8);
#endif

#ifdef __SET_BEACON_FILTER__
    local_cap |= (1 << 9);
#endif

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
    local_cap |= (1 << 10);
#endif

    if (localCap)
        *localCap = local_cap;

    if (local_cap == g_wifi_hal_cap)
        return 0;
    else
        return -1;
}

/**
 * bwifi_ext_vendor_cmd - send ext vendor command to wifi subsystem
 * @hdr: include command id and length
 * Returns: 0 - success, other - failure
 */
int bwifi_ext_vendor_cmd(struct ext_vendor_cmd_info_hdr *hdr);

/*
 * Add custom mgmt frame defined ie info
 */
int bwifi_vendor_custom_ie_add(const uint8_t *ie_info, uint8_t ie_length, uint16_t trans_type);

/*
 * Delete custom mgmt frame defined ie info
 */
int bwifi_vendor_custom_ie_del(uint16_t trans_type);

/**
 * bwifi_set_driver_log_level - set driver log mode
 * @module: to do
 * @log_level: log level as KERN_XXX in net_debug.h
 * Returns: 0 - success, other - failure
 */
int bwifi_set_driver_log_level(char *module, int log_level);

#ifdef WIFI_BT_COEX_SUPPORT
/*
 * bwifi_set_epta_param - Set epta parameters for wifi/bt coex
 *
 * @wifi_dur: wifi duration of active window
 * @bt_dur: bt duration of active window
 * @mode: epta mode
 *        0 - periodic mode in which the wifi/bt active time is specified by wifi_dur/bt_dur, only support 100ms period
 *        1 - arbitrate mode by hw itself
 *        2 - wifi active only mode
 */
void bwifi_set_epta_param(int wifi_dur, int bt_dur, int mode);

/*
 * bwifi_bt_state_notify - Notify bt working state to wifi
 *
 * @state: bt state
 *         0 - bt not active, allow to alloc max duration for wlan
 *         1 - bt active, allow to alloc medium duration for wlan
 *         2 - bt a2dp active
 */
void bwifi_bt_state_notify(int state);

/**
 * bwifi_coex_test_cmd - execute the coex command
 * @value: pointer to the array of command arguments
 * @len: number of the arguments
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_coex_test_cmd(uint32_t *value, uint8_t len);
#endif

/********************************************************************************
 * Wi-Fi stack v1 only
 *******************************************************************************/

#if (WIFI_STACK_VER == 1)

#if WIFI_NET_TOOL_SUPPORT
/*
 * Add network test tool wifi status query pta element to wpa_supplicant
 * return the pta of current wifi status.
 */
float bwifi_get_epta_ratio(void);
#endif

/**
 * Enable or disable the statistics of the frames sent out and received
 * in the last interval_sec time.
 * @en: 0 = disable, 1 = enable
 * @interval_sec: time of the statistics in seconds
 * Returns: void
 *
 * @note    If enabled, the statistics information will be output via uart log.
 */
void bwifi_trans_stat_en(uint8_t en, uint8_t interval_sec);

/**
 * Get trans statistics which can be used to evaluate network traffic.
 * @stat: pointer to a bwifi_trans_stat struct to retrieve trans statistics
 * @clear: 1 = clear, 0 = keep
 * Returns: void
 *
 * @note    Elements in bwifi_trans_stat will be cleared every time this function
 *          is called if clear is set to 1.
 */
void bwifi_trans_stat_get(struct bwifi_trans_stat *stat, int8_t clear);

#ifdef WIFI_ON_CP
/*
 * reset wifi stack on cp
 */
int bwifi_reinit(void);
#endif
#endif  /* WIFI_STACK_VER == 1 */

/********************************************************************************
 * Wi-Fi stack v2 only
 *******************************************************************************/

#if (WIFI_STACK_VER == 2)

/**
 * Set driver to receive probe request frame or not
 * @enable: filter switch, 0 - close filter to rx probe request frame, other - opposite
 * Returns: 0 - success, other - failure
 */
int bwifi_set_probe_req_filter(uint8_t enable);

/**
 * Notice of Absence schedule request
 *
 * @type: Type of interface to schedule NoA
 * @config: NoA config parameters
 *
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_noa_request(BWIFI_INTF_TYPE_T type, struct bwifi_noa_config *config);

/**
 * Extend the NOA absence window for P2P GC on special scenario.
 *
 * This function can only take effect on P2P GC and initial configuration of NOA advanced
 * PS must be set before NOA starts. After NOA starts, this function can be called again
 * to reconfigure the extend parameter.
 *
 * @abs_offset: Offset time to current NOA absence window, in ms.
 *              Positive: forward; Negative: backward; 0: no extension.
 *
 * Returns: 0 on success, negative on failure.
 */
int bwifi_noa_gc_abs_extend(int abs_offset);

/**
 * Send TWT setup request to AP
 *
 * @mac_addr: MAC address of the peer STA
 * @setup_type: Setup request type (0 - request, 1 - suggest, 2 - demand)
 * @config: TWT config parameters
 *
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_twt_setup(const uint8_t *addr, uint8_t setup_type,
                    struct bwifi_twt_config *config);

/**
 * Send TWT teardown request
 * @mac_addr: MAC address of the peer STA
 * @flow_id: TWT flow id
 *
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_twt_teardown(const uint8_t *addr, uint8_t flow_id);

#ifdef __SET_ARP_KEEP_ALIVE__
/*
 * Enable/disable arp keepalive function
 * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
 * @enable: 1 - start, 0 - stop
 *
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_set_arp_keep_alive(uint8_t iftype, uint8_t enable);
#endif

#ifdef __SET_BEACON_FILTER__
/*
 * Enable/disable beacon filter function.
 * @enable: 1 - enable beacon filter, 0 - disable beacon filter
 *
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_set_beacon_filter(uint8_t enable);
#endif

/**
 * bwifi_set_lmac_module_log_level - set lmac modules log level
 * @module: module name string  match with rwnx_lmac_modules[]
 * @level: module log level
 * Returns: 0 - success, other - failure
 */
int bwifi_set_lmac_module_log_level(char *module, int level);

#ifdef DUMP_DEV_LOG_TO_DRIVER
/**
 * bwifi_set_lmac_log_mode - set lmac log mode
 * @log_mode: see NX_PRINT values
 * Returns: 0 - success, other - failure
 */
int bwifi_set_lmac_log_mode(uint8_t log_mode);
#endif /* DUMP_DEV_LOG_TO_DRIVER */

/**
 * bwifi_set_vif_info - set lmac vif info ext
 * @vif_idx: VIF index maintained in driver
 * @offset: Member's offset in struct vif_info_ext_tag of this vif
 * @value_len: Length of the value to set
 * @value: Pointer to the value set to this member
 * Returns: 0 - success, other - failure
 */
int bwifi_set_vif_info(int vif_idx, size_t offset, size_t value_len, void *value);

/**
 * bwifi_get_vif_tsf_offset - get lmac vif tsf offset
 * @iftype: Type of interface mode
 * @tsf_oft: Pointer to store the retrieved TSF offset of this vif
 * Returns: 0 - success, other - failure
 */
int bwifi_get_vif_tsf_offset(BWIFI_INTF_TYPE_T iftype, int64_t *tsf_oft);

#ifdef STA_HAS_P2P_CAPA
/**
 * bwifi_change_vif_type - Change the working type of a specified interface
 * @vif_idx: VIF index maintained in driver
 * @iftype: Work type of interface mode
 * Returns: 0 on success, others on failure
*/
int bwifi_change_vif_type(int vif_idx, BWIFI_INTF_WORK_TYPE_T iftype);
#endif

/**
 * bwifi_vendor_get_mac_capa - Get MAC capabilities, e.g. bandwidth, TX/RX MCS...
 * @info: MAC config, see struct bwifi_mac_config
 * Returns: 0 - success, other - failure
*/
int bwifi_vendor_get_mac_capa(struct bwifi_mac_config *info);

#ifdef __AP_MODE__
/**
 * bwifi_vendor_softap_add_entry - add an entry
 * @info: peer info, see struct bwifi_peer_info
 * Returns: 0 - success, other - failure
*/
int bwifi_vendor_softap_add_entry(struct bwifi_peer_info *info);

/**
 * bwifi_vendor_softap_del_entry - delete an entry
 * @mac_addr: sta mac address to delete, NULL to del all sta
 * Returns: 0 - success, other - failure
*/
int bwifi_vendor_softap_del_entry(uint8_t *mac_addr);

/**
 * bwifi_vendor_switch_channel - Switch channel without adopting the standard CSA procedure
 * @chs: Target switch channel list, see struct ch_switch_target, for each entry
 * mandatory:
 *       channel: New channel
 *       bandwidth: New bandwidth
 *       is_6ghz: Indicates whether it is a 6G channel
 * optional:
 *       target_tsf: Timestamp for scheduled channel switching,
 *                   only used on low latency scenario which requires
 *                   precise timing for channel switching now.
 * @ch_cnt: Number of target channel to switch
 * Returns: 0 - success, other - failure
*/
int bwifi_vendor_switch_channel(const struct ch_switch_target *chs, uint8_t ch_cnt);

/**
 * bwifi_vendor_softap_change_beaconing - softap start/stop transmit beacon
 * @enable: stop or re-start AP beacon transmit
 * Returns: 0 - success, other - failure
*/
int bwifi_vendor_softap_change_beaconing(bool enable);

/**
 * bwifi_softap_tbtt_move - Move softap's TBTT
 * @offset: Offset to apply to the TBTT, unit: us
 * Returns: 0 on success, others on failure
 */
int bwifi_softap_tbtt_move(int32_t offset);
#endif

/**
 * bwifi_csi_cap_req - csi_cap
 * @req: req, pointer to struct bwifi_csi_cap_req
 * Returns: 0 - success, other - failure
 */
#ifdef CSI_REPORT
int bwifi_csi_cap_req(struct bwifi_csi_cap_req *req);
#endif

#ifdef ADVANCED_CSA_SUPPORT
/**
 * bwifi_set_csa_mode - Set CSA mode
 * @csa_mode: mode to set,
 *            0 - CSA in Beacon (legacy mode)
 *            1 - CSA in Beacon but switch immediately
 *            2 - Additional CSA in Action frame to gurantee the reception
 *            3 - CSA in Action frame for switch immediately
 *            4 - CSA in Action frame for switch in schedule
 * @sched_time: Time in us after which the channel switch occurs,
 *              used in mode 3，otherwise set 0.
 * Returns: 0 - success, other - failure
*/
int bwifi_set_csa_mode(uint8_t csa_mode, uint32_t sched_time);
#endif

#ifdef WIFI_NARROW_BW_SUPPORT
/**
 * bwifi_vendor_set_narrow_bw - Set narrow bandwidth mode
 *
 * @bw: bandwidth: 0 - 20M(default), 1 - 10M, 2 - 5M
 * @mode: mode: 0 - 2.4g_ofdm(default), 1 - 5g, 2 - 2.4g_11b
 *
 * Returns: 0 on success, others on failure
 */
int bwifi_vendor_set_narrow_bw(uint8_t bw, uint8_t mode);
#endif

/**
 * bwifi_vendor_set_hw_bssid - Set HW bssid to FW
 *
 * @bssid: mac address to set
 *
 * Returns: 0 on success, others on failure
*/
int bwifi_vendor_set_hw_bssid(uint8_t *bssid);

/**
 * bwifi_vendor_set_key - Install/del a key with the given parameters
 *
 * @iftype: type of interface mode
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
int bwifi_vendor_set_key(BWIFI_INTF_TYPE_T iftype, uint8_t key_idx, uint8_t cipher, uint8_t *key,
                         int key_len, uint8_t *seq, int seq_len, uint8_t *mac_addr);

/*
 * Set wifi listen interval
 * @value: n of tbtt
 * Returns: 0 on success or negtive on failure
 */
int bwifi_set_listen_interval(uint32_t value);

/**
 * bwifi_diag - Set wifi diagnose module
 *
 * @cmd_buf: cmd string
 *  example: "tport pta"
 *  example: "fw 1" or "fw 0"
 *
 * Returns: 0 on success, others on failure
 */
int bwifi_diag(char *cmd_buf);

/**
 * bwifi_set_debug_gpio - set wifi debug gpio
 *
 * @enable: 1 - enable debug gpio, 0 - disable debug gpio
 * @gpio_pin: Pointer to the array of GPIO configuration,
 *            1 byte represents 1 GPIO (bit0~6 for pin num and bit7 for validity).
 * @count: Number of the configured GPIO pins
 *
 * Returns: 0 - success, other - failure
 */
int bwifi_set_debug_gpio(uint8_t enable, uint8_t *gpio_pin, int count);

#ifdef __WIFI_RM_EXTEND__
/**
 * bwifi_radio_measure - Do specific radio measure operation
 *
 * @iftype: Type of interface mode
 * @param: Radio measure parameters, ref to struct radio_measure_param
 *
 * Returns: 0 on success, others on failure
 */
int bwifi_radio_measure(BWIFI_INTF_TYPE_T iftype, struct radio_measure_param *param);
#endif

/**
 * bwifi_set_sleep_mode - Set wifi sleep mode
 * @sleep_config_item: enum wifi_sleep_config_item
 * @val: It varies according to the configuration item
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_sleep_mode(enum wifi_sleep_config_item sleep_config_item, uint8_t val);

/**
 * bwifi_set_user_sleep - set wifi user sleep request
 * @enable: sleep enable, 0 - disable sleep, 1 - enable sleep
 * @ctrl_mode: 0 - normal control, config user sleep in normal control flow
 *             1 - fast control, config user sleep in fast control flow
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_user_sleep(bool enable, uint8_t ctrl_mode);

/**
 * bwifi_set_pd_sleep - set wifi pd sleep request
 * @enable: pd sleep enable, 0 - disable sleep, 1 - enable sleep
 * Returns: BWIFI_R_OK on success, others on failure
 */
#ifdef WIFI_PD_SLEEP
int bwifi_set_pd_sleep(uint8_t enable);
#endif

#ifdef WIFI_LOGIC_DBG
/**
 * bwifi_get_logic_dbg_param - show the parameters of logic dbg
 * @start: running state, 0 - stopped, 1 - started
 * @report_types: current report types, @ref enum bwifi_logic_dbg_report_type
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_get_logic_dbg_param(bool *start, uint8_t *report_types);
/**
 * bwifi_set_logic_dbg_param - set the parameters of logic dbg
 * @start: running state, 0 - stopped, 1 - started
 * @report_types: expected report types, @ref enum bwifi_logic_dbg_report_type
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_logic_dbg_param(bool start, uint8_t report_types);
#endif

/**
 * bwifi_trigger_lmac_crash - trigger lmac crash
 * @ops: 0: Trigger exception by illegal access
 *       1: Trigger exception by assert
 * Returns: 0 - success, other - failure
 */
int bwifi_trigger_lmac_crash(uint8_t ops);

/**
 * bwifi_trigger_send - send data in trigger mode
 * @data: send buffer address
 * @data_len: send buffer length
 * @info_oft: offset of the tx control info in send buffer
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_trigger_send(const uint8_t *data, int data_len, int info_oft);

/**
 * bwifi_burst_tx_send - send a burst of frame list to the wifi subsystem
 * @list: qlist of net buffers (net_buf_tx_t) to send, payload starts with a
 *        struct burst_tx_info followed by the frame payload
 * @timestamp: expected transmit time stamp forwarded to the firmware. If 0, send immediately.
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_burst_tx_send(void *list, uint64_t timestamp);

/**
 * bwifi_bcn_q_tx_done_cb_set - Register BCN queue tx done callback
 *
 * @cb: BCN Q tx done callback
 *
 * Returns: 0 on success, others on failure
*/
int bwifi_bcn_q_tx_done_cb_set(wifi_mac_bcn_q_tx_done_handler cb);

#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
/**
 * bwifi_spurious_frame_recv_cb_set - Register spurious frame receive callback
 *
 * @iftype: the interface the callback to set
 * @ether_type: ether_type to filter
 * @cb: callback function to set
 *
 */
int bwifi_spurious_frame_recv_cb_set(spurious_frame_recv_handler cb);
#endif

/**
 * bwifi_radar_detected_info_cb_set - Register radar detected receive callback
 *
 * @cb: callback function to set
 *
 */
int bwifi_radar_detected_info_cb_set(radar_detected_info_recv_handler cb);

#ifdef __WIFI_RM_EXTEND__
/**
 * bwifi_rm_result_cb_set - Register radio measure result receive callback
 *
 * @cb: receive callback
 *
 * Returns: 0 on success, others on failure
*/
int bwifi_rm_result_cb_set(wifi_rm_result_recv_handler cb);
#endif

/**
 * bwifi_mib2_dbg_cfg - MIB2 dbg info function get/enable/clear
 * @cfg: 0 - get info; 1 - enable; 2 - clear
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_mib2_dbg_cfg(uint8_t cfg);

/**
 * bwifi_set_bcn_prefin - beacon prefinish function
 * @enable: 0 is disable, 1 is enable
 * @mode: bit0 - nodtim_beacon_lp_en, bit1 - dtim_beacon_lp_en
 * @vif_idx: vif idx
 * @pretbtt_margin: pretbtt_margin
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_bcn_prefin(uint8_t enable, uint8_t mode, uint8_t vif_idx, uint32_t pretbtt_margin);

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
/**
 * bwifi_tx_data_frame_ack_cb_set - Register tx data frame ack callback
 *
 * @cb: callback function to set
 *
 * Returns: 0 on success, others on failure
*/
int bwifi_tx_data_frame_ack_cb_set(wifi_tx_data_frame_ack_handler cb);
#endif

#ifdef WIFI_TX_PKTLOSS_IND
/**
 * bwifi_tx_pktloss_cb_set - Register tx pktloss information handler callback
 *
 * @cb: callback function to set
 *
 * Returns: 0 on success, others on failure
*/
int bwifi_tx_pktloss_cb_set(wifi_tx_pktloss_info_handler cb);
#endif

/**
 * bwifi_fix_policy_table_set - fix policy table
 * @enable: 0  disbale, 1 - enable
 * @value: the policy table
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_fix_policy_table_set(uint8_t enable, uint32_t value);

/**
 * bwifi_bss_color_phy_cfg_set - bss color phy cfg
 * @cfg0: config0
 * @cfg1: config1
 * @cfg2: config2
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_bss_color_phy_cfg_set(uint32_t cfg0, uint32_t cfg1, uint32_t cfg2);

/**
 * bwifi_nav_cfg_set - nav cfg set
 * @cfg0: config0
 * @cfg1: config1
 * @cfg2: config2
 */
int bwifi_nav_cfg_set(uint32_t cfg0, uint32_t cfg1, uint32_t cfg2);

/**
 * bwifi_read_fw_mem - Read a 32-bit word value from Wi-Fi FW memory
 * @addr:  Wi-Fi FW memory address to read
 * @value: Pointer to store the returned data value
 * Returns: 0 - success, other - failure
 */
int bwifi_read_fw_mem(uint32_t addr, uint32_t *value);

/**
 * bwifi_write_fw_mem - Write a 32-bit word value to Wi-Fi FW memory
 * @addr:  Wi-Fi FW memory address to write
 * @value: 32-bit data value to be written
 * Returns: 0 - success, other - failure
 */
int bwifi_write_fw_mem(uint32_t addr, uint32_t value);

/**
 * bwifi_get_fw_sys_stats - Get Wi-Fi FW system related statistics
 * @info: Pointer to store the returned Wi-Fi FW system statistics, see struct bwifi_fw_sys_stats
 * Returns: 0 - success, other - failure
 */
int bwifi_get_fw_sys_stats(struct bwifi_fw_sys_stats *info);

#ifdef WIFI_BT_COEX_SUPPORT
/**
 * bwifi_dump_coex_win_stats - Dump a certain amount of latest coex window records
 * Returns: 0 - success, other - failure
 */
int bwifi_dump_coex_win_stats(void);
#endif

/**
 * bwifi_get_tp_dbg_stats - get throughput debug statistics
 * @stats: debug statistic receive buffer
 */
int bwifi_get_tp_dbg_stats(struct bwifi_tp_dbg_stats *stats);

/**
 * bwifi_get_lp_dbg_info - get lowpower debug information
 * @info: debug information receive buffer
 */
int bwifi_get_lp_dbg_info(struct bwifi_lp_dbg_info *info);

/**
 * bwifi_enable_rate_stats - enable rate statistic
 * @enable: 0: enable; 1: disable
 *
 * Returns: 0 on success, others on failure
 */
int bwifi_enable_rate_stats(bool enable);

#ifdef WIFI_HW_ADAPTIVE_CCA
/**
 * bwifi_enable_hw_adaptive_cca - Enable HW Adaptive CCA
 * @enable: 0 - disable, 1 - enable
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_enable_hw_adaptive_cca(uint8_t enable);

/**
 * bwifi_config_hw_adaptive_cca - Configure HW Adaptive CCA
 * @params: The HW Adaptive CCA config params
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_config_hw_adaptive_cca(struct hw_adaptive_cca_params *params);
#endif

/**
 * bwifi_set_tsf_sw_update - Set TSF update by software
 *
 * @en: 0 to disable, otherwise to enable
 *
 * Returns: 0 on success, others on failure
*/
int bwifi_set_tsf_sw_update(uint8_t en);

/**
 * bwifi_set_txq_params - Set TXQ EDCA params
 * This function should be called after STA interface connected or SoftAP started
 *
 * @iftype: Type of interface mode
 * @ac: Access Category
 * @txop: Transmission opportunity limit
 * @cwmin: Contention window minimum
 * @cwmax: Contention window maximum
 * @aifs: Arbitration inter-frame space number
 *
 * Default params in spec:
 * Type    CWmin   CWmax   AIFS   TXOP
 * AC_BK   4       10      7      0
 * AC_BE   4       10      3      0
 * AC_VI   3       4       2      94
 * AC_VO   2       3       2      47
 *
 * Returns: 0 on success, others on failure
*/
int bwifi_set_txq_params(BWIFI_INTF_TYPE_T iftype, BWIFI_AC_TYPE_T ac, uint16_t txop,
                         uint16_t cwmin, uint16_t cwmax, uint8_t aifs);

/**
 * bwifi_set_freq_shift_1M - Set WIFI freq shift 1M
 * @en: 0 - disable, others enable
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_freq_shift_1M(uint8_t en);

#ifdef WIFI_ACKINFO
/**
 * bwifi_enable_ackinfo - enable ack info mode
 * @mode: ackinfo mode: 0 - disable ackinfo function
 *                      1 - send ack frame with ackinfo
 *                      2 - receive ack frame with ackinfo, the normal ack without ackinfo could be handled as well
 *                      3 - both send and receive ack frame with ackinfo
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_enable_ackinfo(uint8_t mode);

/**
 * bwifi_set_ackinfo - Set the content carried by the ACK
 * @val: 32bit ack info value
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_ackinfo(uint32_t val);
#endif

#ifdef WIFI_HT_GF
/**
 * bwifi_set_ht_gf - Set local HT_GF capability
 * @en: 0 - disable, others enable
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_ht_gf(uint8_t en);
#endif

#ifdef WIFI_AGC_DYN_UPDATE
/**
 * bwifi_update_agc_bin - Update agc bin
 * @idx: 0 - agc bin index0, 1 - agc bin index1
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_update_agc_bin(uint8_t idx);
#endif

/**
 * bwifi_set_phy_misc_config - Set phy misc config
 * @type: config type. refer to enum phy_misc_config_ops
 * @val:  config val
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_phy_misc_config(uint16_t type, uint16_t val);

/**
 * bwifi_set_mac_misc_config - Set mac misc config
 * @type: config type. refer to enum mac_misc_config_ops
 * @val:  config val
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_set_mac_misc_config(uint16_t type, uint16_t val);

#ifdef WIFI_BT_COEX_SUPPORT
/**
 * bwifi_coex_set_wifi_pri_map - set the WiFi priority map for coexistence
 * @type: WiFi state priority map type, refer to enum coex_wifi_state_type, valid range [0, 14]
 * @priority: 8-bit priority value,
 *            bits[7:4] - priority when bt_duration > 0
 *            bits[3:0] - priority when bt_duration = 0, each nibble range [0, 15]
 * Returns: BWIFI_R_OK on success, others on failure
 */
int bwifi_coex_set_wifi_pri_map(uint16_t type, uint8_t priority);
#endif

#ifdef WIFI_BT_P2P_TWS
/**
 * Notify TWS audio path switch between Wi-Fi and BT.
 *
 * @to_wifi: true - switch audio to Wi-Fi, false - switch to BT.
 * Returns: 0 - success, other - failure.
 */
int bwifi_tws_audio_switch(bool to_wifi);
#endif

#ifdef WIFI_BIGDATA_COLLECT
/**
 * Get the last connected BSS info at disconnect time for Big-Data collection.
 * Upper layer should call this upon receiving a disconnect notification.
 *
 * @info: Pointer to a bwifi_bss_bigdata struct.
 * Returns: 0 - success, other - failure.
 */
int bwifi_get_last_bss_info(struct bwifi_bss_bigdata *info);
#endif

#ifdef WIFI_DIAG
/**
 * bwifi_get_fw_hang_info() - Retrieve accumulated Wi-Fi FW hang information.
 *
 * The driver-side context is reset on a successful fetch,
 * so each hang event is reported once.
 *
 * @info: Pointer to store the hang information, see @ref struct bwifi_fw_hang_info
 *
 * Returns: 0 - success, other - failure (e.g. no hang recorded yet)
 */
int bwifi_get_fw_hang_info(struct bwifi_fw_hang_info *info);
#endif

#ifdef WIFI_WAKEUP_SRC_DIAG
/**
 * bwifi_set_wakeup_report - enable/disable wakeup event reporting
 * @enable: true to enable reporting wakeup source events, false to disable
 *
 * When enabled, a wakeup event is reported to the upper layer each time
 * the MCU is woken by the Wi-Fi firmware.
 *
 * Returns: 0 - success, other - failure
 */
int bwifi_set_wakeup_report(bool enable);
#endif

/**
 * bwifi_get_chan_survey - get the channel survey data
 * @survey: buffer to receive survey info; must be non-NULL
 * @max_cnt: capacity of @survey, must be > 0 and <= BWIFI_SURVEY_MAX_CNT
 *
 * Fills at most @max_cnt entries; only fully-validated channels are counted.
 * Uses signed counts so callers and cross-core peers stay symmetric (negative
 * @max_cnt is rejected).
 *
 * Returns: number of entries written (>=0), or BWIFI_R_INVALID_ARG /
 *          BWIFI_R_MEMORY_ERROR / other BWIFI_R_* on failure.
 */
int bwifi_get_chan_survey(struct bwifi_chan_survey_info *survey, int max_cnt);

#ifdef WIFI_SCHED_SCAN
/**
 * bwifi_set_sched_scan - set sched scan plans and start or stop sched scan
 * @type: Type of interface @ref BWIFI_INTF_TYPE_T
 * @start: False - stop, True - start
 * @plans: Plans string as "<interval>[:<iterations>] <interval>[:<iterations>] ..."
 *         where <interval> is in seconds and may end with <iterations>;
 *         the last plan loops forever. Must be non-empty when @start is
 *         true, ignored when @start is false.
 * Returns: BWIFI_R_OK - success, other - failure
 */
int bwifi_set_sched_scan(BWIFI_INTF_TYPE_T type, bool start, const char *plans);
#endif /* WIFI_SCHED_SCAN */

/**
 * bwifi_add_ba - Add a BA agreement for a peer station/TID
 * @vif_type: VIF type, @ref BWIFI_INTF_TYPE_T (WIFI_IF_STATION/WIFI_IF_SOFTAP/...)
 * @mac_addr: Peer station MAC address
 * @tid: TID for which the BA agreement is added
 *
 * Returns: 0 on success, others on failure.
 */
int bwifi_add_ba(int vif_type, const uint8_t *mac_addr, uint8_t tid);
#endif /* WIFI_STACK_VER == 2 */

#ifdef __cplusplus
}
#endif

#endif /* BWIFI_INTERFACE_H */
