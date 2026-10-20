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

#include "bwifi_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    BWIFI_P2P_GO_ID                      = 0,
    BWIFI_P2P_GC_ID                      = 1,
    BWIFI_P2P_UNKNOWN_ID                 = 2,
} BWIFI_P2P_ROLE_ID;

typedef enum {
    BWIFI_P2P_STATUS_IDLE                  = 0,
    BWIFI_P2P_STATUS_P2P_FIND              = 1,
    BWIFI_P2P_STATUS_P2P_LISTEN            = 2,
    BWIFI_P2P_STATUS_P2P_CONNECTING        = 3,
    BWIFI_P2P_STATUS_P2P_DISCONNECTING     = 4,
    BWIFI_P2P_STATUS_CONNECTED             = 5,
    BWIFI_P2P_STATUS_DHCPING               = 6,
    BWIFI_P2P_STATUS_GOT_IP                = 7,
    BWIFI_P2P_STATUS_GO_STARTING           = 8,
    BWIFI_P2P_STATUS_GO_STARTED            = 9,
    BWIFI_P2P_STATUS_GO_DHCPD              = 10,
    BWIFI_P2P_STATUS_ONLINE_P2P_FIND       = 11,
    BWIFI_P2P_STATUS_ONLINE_P2P_LISTEN     = 12,
    BWIFI_P2P_STATUS_END_DEF,  /* Must be the last one */
} BWIFI_P2P_STATUS_T;


/*-----------------------------------------------------State machine interface --------------------------------------*/

/**
 * Change current wifi status
 *
 * Returns: @BWIFI_P2P_STATUS_T, P2P status
 */
BWIFI_P2P_STATUS_T bwifi_p2p_get_current_status(void);

/**
 * Get current wifi status
 *
 * @stat: The new wifi P2P status
 * Returns: void
 */
void bwifi_p2p_set_current_status(BWIFI_P2P_STATUS_T stat);

/*-----------------------------------------------------Common interface ---------------------------------------------*/


/*-----------------------------------------------------P2P event handle interface -----------------------------------*/

/**
 * P2p event handle, owner called by BES.
 *
 * @evt_id WIFI_USER_EVT_ID
 * @arg point to the type BWIFI_EVENT_P2P_T
 * Returns: true notify user this event.
 */
bool bwifi_p2p_event_handle(int evt_id, void *arg);

/*-----------------------------------------------------Supplicant interface -----------------------------------------*/

/**
 * Get P2P freq from chan.
 *
 * @cmd_buf: cmd buf send to wpa_supplicant
 * @resp: the wpa_supplicant resp buf.
 * @len:the wpa_supplicant resp buf len.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_cmd(char *cmd_buf, char *resp, int *resp_len);

/*-----------------------------------------------------Init interface -------------  --------------------------------*/

/**
 * init p2p. only BES call it.
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_init(void);

/**
 * deinit p2p. only BES call it.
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
 * Get P2P interface is open.
 *
 * Returns:
 *         true: P2P interface is open,
 *         false: P2P interface is close.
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
/*
 * TDD timeslot repartition between station and P2P .
 *
 * @sta_dur: station duration.
 * @p2p_dur: P2P duration.
 */
int bwifi_p2p_timeslot_repartition(int sta_dur, int p2p_dur);
#endif

/*-----------------------------------------------------P2P cfg interface ----------------------  --------------------*/

#ifdef __P2P_WFD_MODE_SUPPORT__
/**
 * Set P2P WFD element.
 *
 * @ie: The P2P ie, hex string buf.
 * @len: The len of the ie
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_wfd_subelem(u8 *ie, int len);

/**
 * Set P2P WFD element.
 *
 * @ie: The P2P ie, hex string buf.
 * @len: The len of the ie.
 * @ret_len: The valid len of the ie.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_get_wfd_subelem(u8 *ie, int len, int *ret_len);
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
 * Returns: the wild ssid  string.
 */
char *bwifi_p2p_get_wildcard_ssid(void);

/**
 * Set P2P enhance.  default is enable
 *
 * @enable: true or false
 * Returns: BWIFI_R_OK is success, other is fail.
 */
void bwifi_p2p_set_p2p_enhance(bool enable);


/**
 * Get P2P enhance.  default is enable
 *
 * Returns: true or false.
 */
bool bwifi_p2p_get_p2p_enhance(void);

/**
 * Set P2P run_flag.
 *
 * @bit: enabld run flag bit
 * Returns: BWIFI_R_OK is success, other is fail.
 */
void bwifi_p2p_set_run_flag(u8 bit);


/**
 * Get P2P run flag.
 *
 * Returns: true or false.
 */
int bwifi_p2p_get_run_flag(void);

/**
 * Config 2.4G ht40
 *
 * @ht40, 1 is P2P 2.4G ht40 support, 0 is P2P 2.4G ht40 not support.
 * default is 2.4G not support ht40.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_2g4_ht40(u8 ht40);

/**
 * Config 5G ht40
 *
 * @ht40, 1 is P2P 5G ht40 support, 0 is P2P 5G ht40 not support.
 * default is 5G not support ht40.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_5g_ht40(u8 ht40);

/**
 * Config wps methods
 *
 * @wps_methods, wps config motheds, same with wpa_suppllicant.
 * default WPS_PBC
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_wps_methods(u8 wps_methods);

/**
 * Get P2P peer config method
 *
 * Returns: P2P peer config methed.
 */
u8 bwifi_p2p_get_wps_methods(void);

/**
 * Set P2P operation channel
 *
 * @op_ch, P2P operation channel.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
void bwifi_p2p_set_op_channel(u8 op_ch);

/**
 * Get P2P operation channel
 *
 * Returns: P2P operation channel.
 */
u8 bwifi_p2p_get_op_channel(void);

/**
 * Set station connected channel
 *
 * @chan, station connected channel.
 */
void bwifi_p2p_set_sta_channel(u8 chan);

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
 * Returns: p2p_name string addr.
 */
char *bwifi_p2p_get_name(void);

/**
 * Get P2P role
 *
 * Returns: P2P role.
 */
u8 bwifi_p2p_get_p2p_role(void);

/**
 * Get P2P peer mac address, only support P2P GC mode.
 *
 * Returns: P2P role.
 */
u8 *bwifi_p2p_get_peer_mac(void);

/**
 * Config P2P GO intent.
 *
 * @go_intent: The P2P GO intent value.
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_set_go_intent(u8 go_intent);

/**
 * Get P2P GO intent.
 *
 * Returns: P2P GO intent value.
 */
u8 bwifi_p2p_get_go_intent(void);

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


/*-----------------------------------------------------P2P fucntion interface ---------------------------------------*/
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
int bwifi_p2p_remove_client(u8 *mac);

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
int bwifi_p2p_connect(u8 *mac);

/**
 * Disconnect P2P device with P2P normal flow(P2P nego/prov/invitation).
 *
 * @mac: The mac address of the P2P device to be disconnected to.
 * Returns: BWIFI_R_OK is success, other is fail
 */
int bwifi_p2p_disconnect(u8 *mac);

/**
 * P2p start listen.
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
 * Check whether P2P and STA interface can work concurrently.
 * If yes, ensure P2P listen/find is stopped before wifi connect.
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_concurrent_check(void);

/**
 * Join an exist group
 *
 * Returns: BWIFI_R_OK is success, other is fail.
 */
int bwifi_p2p_join(u8 *mac);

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
 * Returns:module name string
 */
char *bwifi_p2p_get_module_name(void);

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
 * Returns: WPS PIN code string
 */
char *bwifi_p2p_get_wps_pin(void);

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
 *
 * Returns: NULL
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

#ifdef __WIFI_P2P_RECOVERY__
/*
 * P2P interface recovery
 *     Persistent Group Owner (GO): Restart GO with previous configuration.
 *     Persistent Group Client (GC): Triggers reconnection to previous connected GO.
 *     Negotiated GO/GC: Only performs the P2P open operation (i.e., brings up the P2P interface),
 *                       It requires user to initiate the reconnection process on such case.
 * Returns: 0 on success, negative on failure
 */
int bwifi_p2p_recovery(void);
#endif

#ifdef __cplusplus
}
#endif

#endif /* BWIFI_INTERFACE_H */
