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

#ifndef BWIFI_P2P_INTERFACE_H
#define BWIFI_P2P_INTERFACE_H

#include "plat_types.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "wifi_def.h"

#if LWIP_ETHERNETIF
#include "lwip/netif.h"
#endif
#include "bwifi_common.h"
#include "bwifi_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/*-----------------------------------------------------State machine interface --------------------------------------*/

/**
 * Get the current status of P2P interface
 *
 * Returns: Current status @ref BWIFI_P2P_STATUS_T, or
 * BWIFI_P2P_STATUS_INVALID if the status query failed.
 */
BWIFI_P2P_STATUS_T bwifi_p2p_get_current_status(void);

/*-----------------------------------------------------Common interface ---------------------------------------------*/

/**
 * P2P string command
 *
 * @cmd_buf: Buffer that contains the command string
 * @resp: Buffer to store the response string
 * @len: Length of the response string
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_cmd(char *cmd_buf, char *resp, int *resp_len);

/*-----------------------------------------------------Init interface -------------  --------------------------------*/

/**
 * Initialize P2P module
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_init(void);

/**
 * De-initialize P2P module
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_deinit(void);

/**
 * Open P2P device
 *
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_open(void);

/**
 * Close P2P device
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_close(void);

/**
 * Check whether the P2P device is opened
 *
 * Returns:
 *         true: P2P device is open,
 *         false: P2P device is close.
 */
bool bwifi_p2p_is_open(void);

/*-----------------------------------------------------Stack v1/v2 only  interface -------------  --------------------*/

#if (WIFI_STACK_VER == 1)
/* Invoke it as receive EVENT_P2P_WPS_CONNECTED after wps done, only version_1 invoke. */
/**
 * reconnect command after wps done
 *
 * Returns: BWIFI_R_OK is success, other is fail
*/
int bwifi_p2p_reconnect(void);
#endif

#if (WIFI_STACK_VER == 2)
/**
 * TDD timeslot repartition between station and P2P .
 *
 * @sta_dur: Station duration.
 * @p2p_dur: P2P duration.
 */
int bwifi_p2p_timeslot_repartition(int sta_dur, int p2p_dur);
#endif /* WIFI_STACK_VER == 2 */

/*-----------------------------------------------------P2P cfg interface ----------------------  --------------------*/

#ifdef __P2P_WFD_MODE_SUPPORT__
/**
 * Set P2P WFD element.
 *
 * @ie: The P2P ie, hex string buf.
 * @len: The len of the ie
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_wfd_subelem(uint8_t *ie, int len);

/**
 * Set P2P WFD element.
 *
 * @ie: The P2P ie, hex string buf.
 * @len: The len of the ie.
 * @ret_len: The valid len of the ie.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_get_wfd_subelem(uint8_t *ie, int len, int *ret_len);
#endif

/**
 * Set P2P wildcard ssid.
 *
 * @ssid: The P2P wildcard ssid.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_wildcard_ssid(char *ssid);

/**
 * Get P2P wildcard ssid.
 *
 * @ssid: the wild ssid string
 * @len: the wild ssid string len
 * Returns: BWIFI_R_OK: Success to get, other: Failure to get
 */
int bwifi_p2p_get_wildcard_ssid(char *ssid, uint8_t len);

/**
 * Set P2P enhance.  default is enable
 *
 * @enable: true or false
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_p2p_enhance(bool enable);


/**
 * Get P2P enhance.  default is enable
 *
 * @enhance_enable: P2P enhance status
 *
 * Returns: BWIFI_R_OK: Success to get, other: Failure to get
 */
int bwifi_p2p_get_p2p_enhance(bool *enhance_enable);

/**
 * Set P2P run_flag.
 *
 * @bit: enabld run flag bit
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_run_flag(uint8_t bit);


/**
 * Get P2P run flag.
 *
 * @flag: run flag
 * Returns: BWIFI_R_OK: Success to get, other: Failure to get
 */
int bwifi_p2p_get_run_flag(uint32_t *flag);

/**
 * Config 2.4G ht40
 *
 * @ht40, 1 is P2P 2.4G ht40 support, 0 is P2P 2.4G ht40 not support.
 * default is 2.4G not support ht40.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_2g4_ht40(uint8_t ht40);

/**
 * Config 5G ht40
 *
 * @ht40, 1 is P2P 5G ht40 support, 0 is P2P 5G ht40 not support.
 * default is 5G not support ht40.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_5g_ht40(uint8_t ht40);

/**
 * Config wps methods
 *
 * @wps_methods, wps config motheds, same with wpa_suppllicant.
 * default WPS_PBC
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_wps_methods(uint8_t wps_methods);

/**
 * Get P2P peer config method
 *
 * @methods: P2P peer config method
 * Returns: BWIFI_R_OK: Success to get, other: Failure to get
 */
int bwifi_p2p_get_wps_methods(uint8_t *methods);

/**
 * Set P2P operation channel
 *
 * @op_ch, P2P operation channel.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_op_channel(uint8_t op_ch);

/**
 * Get P2P operation channel
 *
 * @ch: P2P operation channel
 * Returns: BWIFI_R_OK: Success to get, other: Failure to get
 */
int bwifi_p2p_get_op_channel(uint8_t *ch);

/**
 * Config P2P name.
 *
 * @p2p_name, P2P device name.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_name(char *p2p_name);

/**
 * Get P2P wlan name.
 *
 * @name: p2p_name string
 * @len: p2p_name string len
 * Returns: BWIFI_R_OK: Success to get, other: Failure to get
 */
int bwifi_p2p_get_name(char *name, uint8_t len);

/**
 * Get P2P role
 *
 * Returns: P2P role.
 */
uint8_t bwifi_p2p_get_p2p_role(void);

/**
 * Get P2P peer mac address, only support P2P GC mode.
 *
 * @mac: mac address
 * @len: length of mac address
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_get_peer_mac(uint8_t *mac, uint8_t len);

/**
 * Config P2P GO intent.
 *
 * @go_intent: The P2P GO intent value.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_go_intent(uint8_t go_intent);

/**
 * Get P2P GO intent.
 *
 * @intent: P2P GO intent
 * Returns: BWIFI_R_OK: Success to get, other: Failure to get
 */
int bwifi_p2p_get_go_intent(uint8_t *intent);

/**
 * Set Primary Device Type (WPS)
 *
 * @device_type: The specified primary device type string. The format is <categ>-<OUI>-<subcateg>
 * and the character '-' is used to separate category and OUI and sub category.
 * eg. 11-0050F204-04 Audio Device, Headset (headphones + microphone)
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_device_type(const char *device_type);

/**
 * Set Secondary Device Types (P2P)
 *
 * @sec_device_type: The specified secondary device type string. Reference to @device_type in
 * bwifi_p2p_set_device_type().
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_sec_device_type(const char *sec_device_type);


/*-----------------------------------------------------P2P function interface ---------------------------------------*/
/**
 * set the command to wpa_supplicant
 *
 * @mac: The P2P peer mac
 * @buf: return The P2P peer info.
 * @len: The size of P2P peer info.
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_peer(char *mac, char *buf, int len);

/**
 * set the command to wpa_supplicant
 *
 * @buf: return The P2P peers info.
 * @len: The size of P2P peers info.
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_peers(char *buf, int len);

/**
 * Set persistent GO info
 *
 * @ssid: The persistent GO ssid
 * @pwd: The persistent GO password
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_persist_go_set(char *ssid, char *pwd);

/**
 * Start persistent GO param
 *
 * @param: The persistent GO freq and band....
 * example param:
 *      VHT40M: param is string "freq=5765 max_oper_chwidth=40 ht40 vht"
 *      HE 40M: param is string "freq=5765 max_oper_chwidth=40 ht40 vht he"
 *      HE 80M: param is string "freq=5765 max_oper_chwidth=80 ht40 vht he"
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_persist_go_start(char *param);

/**
 * P2P GO/GC, del station.
 *
 * @mac: peer mac address to delete, NULL to del all sta
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_remove_client(uint8_t *mac);

/**
 * Stop persistent GO param
 *
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_persist_go_stop(void);

/**
 * Connect persistent GO param with P2P vif.
 *
 * @p2p_config: P2P connection parameters
 * @timeout: MAX connect timeout. unit is ms.
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_connect_persist_go(struct bwifi_p2p_connect_config *p2p_config, int timeout);

/**
 * Disconnect persistent GO param with P2P vif.
 *
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_disconnect_persist_go(void);

/**
 * Connect P2P device with P2P normal flow(P2P nego/prov/invitation).
 *
 * @mac: The mac address of the P2P device to be connected to.
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_connect(uint8_t *mac);

/**
 * Disconnect P2P device with P2P normal flow(P2P nego/prov/invitation).
 *
 * @mac: The mac address of the P2P device to be disconnected to.
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_disconnect(uint8_t *mac);

/**
 * P2P start listen.
 *
 * @timeout: P2P listen timeout, MAX is WIFI_P2P_MAIN_LISTEN_MAX_TIMEOUT.
 * @force:
        if true, when P2P is idle, P2P GO switch to listen
        if false, when P2P is idle, P2P do nothing
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_listen(int timeout, bool force);

/**
 * P2P stop listen.
 *
 * Returns: void
 */
int bwifi_p2p_stop_listen(void);

/**
 * P2P start find.
 *
 * @param: P2P find param which match wpa_supplicant.
 * @force:
        if true, when P2P is idle, P2P GO switch to find
        if false, when P2P is idle, P2P do nothing
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_find(char *param, bool force);

/**
 * P2P stop find mode.
 *
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_stop_find(void);

/**
 * Clear the action by bwifi_p2p_find/bwifi_p2p_listen with param force is true.
 * At the same time P2P will stop listen and find, switch to idle.
 *
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_clr_force(void);

/**
 * Flush P2P scan result.
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_flush(void);

/**
 * Join an exist group
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_join(uint8_t *mac);

/**
 * Set module name of P2P device
 *
 * @module: module name
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_module_name(char *module_name);

/**
 * Get module name of P2P device
 *
 * @name: name string
 * @len: name string len
 * Returns: BWIFI_R_OK: Success to get, other: Failure to get
 */
int bwifi_p2p_get_module_name(char *name, uint8_t len);

/**
 * Set WPS PIN code string used by P2P device
 *
 * @pin: PIN code string
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_wps_pin(char *pin);

/**
 * Get WPS PIN code string used by P2P device
 *
 * @wps_pin: PIN code string
 * @len: PIN code string length
 * Returns: BWIFI_R_OK: Success to get, other: Failure to get
 */
int bwifi_p2p_get_wps_pin(char *wps_pin, uint8_t len);

/**
 * Activate WPS PBC for the specified device
 *
 * @p2p_dev_addr: address of P2P device
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_wps_pbc_active(char *p2p_dev_addr);

/**
 * Activate WPS PIN for the specified device
 *
 * @p2p_dev_addr: address of P2P device
 * @pin: PIN code string
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_wps_pin_active(char *p2p_dev_addr, char *pin);

/**
 * Set the flag for asynchronously starting the WPS activation process
 */
void bwifi_p2p_set_wps_active_async(void);

/**
 * Cancel WPS process
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_wps_cancel(void);

/*
 * Get Group Owner's client list
 * @mac_list: Pointer to buffer to store the mac address list
 * @count: GC count to retrieve, returns the actual connected client count
 * Returns: 0 on success, negative on failure
 */
int bwifi_p2p_go_get_client_list(struct bwifi_mac_addr *mac_list, int *count);

/*
 * GC get connected bssid
 * @bssid: Pointer to buffer to store the bssid
 * Returns: 0 on success, negative on failure
 */
int bwifi_p2p_gc_get_bssid(uint8_t *bssid);

/*
 * GC get the capability of connected GO.
 *
 * @capa: Pointer to the structure containing the retrieved capability
 * Returns: 0 on success, nagtive on failure
 */
int bwifi_p2p_gc_get_bss_capa(struct bwifi_bss_capa *capa);

/*
 * GC get the RSSI of GO.
 * Returns: the RSSI of GO.
 */
int bwifi_p2p_gc_get_go_rssi(void);

/*
 * Get link info of the specified peer station
 * @mac_addr: MAC address of the peer station
 * @info: Pointer to store the station's link info
 * Returns: 0 on success, negative on failure
 */
int bwifi_p2p_get_sta_linkinfo(uint8_t *mac_addr, struct bwifi_station_linkinfo *info);

/**
 * Get P2P status str
 * @status: P2P status; BWIFI_P2P_STATUS_INVALID (query failed)
 *
 * Returns: P2P status str, NULL if status is invalid
 */
const char *bwifi_p2p_status_str_get(BWIFI_P2P_STATUS_T status);

#ifdef __cplusplus
}
#endif

#endif /* BWIFI_INTERFACE_H */
