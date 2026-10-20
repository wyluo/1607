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

#ifndef _WPA_AGENT_H_
#define _WPA_AGENT_H_

#include "stdint.h"
#include "stdbool.h"
#include "wpa_agent_notify.h"

#define WPA_GLOBAL_CTRL_IFACE_PORT 9878

/**
 * wpa_supplicant interface working mode.
*/
enum wpa_interface_mode
{
    /// Interface is working as a Station
    WPA_INTERFACE_MODE_STA,
    /// Interface is working as a SoftAP
    WPA_INTERFACE_MODE_AP,
    /// Interface is working as Wi-Fi P2P
    WPA_INTERFACE_MODE_P2P,
    /// Interface is working as an auxiliary station
    WPA_INTERFACE_MODE_STA_AUX,
};

/**
 * wpa_supplicant interface state.\n
 * The WPA task FSM looks like:
 * @verbatim
 +---------+        +---------------+        +------------+        +-----------+
 | STOPPED | <----> | NOT_CONNECTED | <----> | CONNECTING | <----> | CONNECTED |
 +---------+        +---------------+        +------------+        +-----------+
 @endverbatim
 */
enum wpa_interface_state
{
    /// Interface is not managed by wpa_supplicant
    WPA_INTERFACE_STATE_STOPPED,
    /// Interface is managed by wpa_supplicant but not connected
    WPA_INTERFACE_STATE_NOT_CONNECTED,
    /// Interface is managed by wpa_supplicant and in connection progress
    WPA_INTERFACE_STATE_CONNECTING,
    /// Interface is managed by wpa_supplicant and connected
    WPA_INTERFACE_STATE_CONNECTED,
};

/**
 * AP mode
 */
enum ap_mode
{
    /**
     * Automatic mode selection
     */
    AP_MODE_AUTO = 0,
    /**
     * Use non HT mode, 11g or 11a depending on the selected channel
     */
    AP_MODE_NON_HT,
    /**
     * Use HT (11n) mode
     */
    AP_MODE_HT,
    /**
     * Use VHT (11ac) mode. Fallback to HT if VHT is not possible
     */
    AP_MODE_VHT,
    /**
     * Use HE (11ax) mode. Fallback to VHT or HT if HE is not possible
     */
    AP_MODE_HE,
};

/**
 * Configuration for VIF_AP interface
 */
struct vif_ap_cfg
{
    /// Actual length of the SSID.
    uint8_t ssid_length;
    /// Array containing the SSID name.
    uint8_t ssid_array[32];
    /// Hidden or not;
    uint8_t hidden;
    /// Band (@ref ENUM_WIFI_BAND)
    uint8_t chan_band;
    /// Channel type (@ref ENUM_WIFI_BAND_WIDTH)
    uint8_t chan_type;
    /// Frequency for Primary 20MHz channel (in MHz)
    uint16_t chan_prim20_freq;
    /// Frequency center of the contiguous channel or center of Primary 80+80 (in MHz)
    uint16_t chan_center1_freq;
    /// Frequency center of the non-contiguous secondary 80+80 (in MHz)
    uint16_t chan_center2_freq;
    /**
     * Beacon interval in TU
     */
    int bcn_interval;
    /**
     * DTIM period (number of beacon between 2 DTIM beacon)
     */
    int dtim_period;
    /**
     * AP operation mode (may be silently changed if not supported)
     */
    enum ap_mode mode;
    /**
     * Bit field of Authentication and Key Management (@ref mac_akm_suite)
     * Supported combination are:\n
     * - MAC_AKM_NONE : for open security
     * - MAC_AKM_PRE_RSN : for WEP security (deprecated)
     * - MAC_AKM_PRE_RSN | MAC_AKM_PSK : For WPA1 security (deprecated)
     * - MAC_AKM_PSK : For WPA2 security
     * - MAC_AKM_SAE : For WPA3 security
     * - MAC_AKM_PSK | MAC_AKM_SAE : For WPA2/WPA3 security
     */
    uint32_t akm;
    /**
     * AP password/PSK passed as a string (i.e. MUST be terminated by a null byte)
     */
    char key[64 + 1];
    /**
     * Bit field of Cipher suites (@ref mac_cipher_suite) allowed for pairwise key
     * if AP security protocol is WPAx. Several ciphers can be selected and unsupported
     * ciphers are silently ignored (unless they are all unsupported).
     * Can be left to 0 to use default one (depending of AKM selected):\n
     * - WPA1: TKIP
     * - WPA2/WPA3: CCMP
     */
    uint32_t unicast_cipher;
    /**
     * Bit field of Cipher suites (@ref mac_cipher_suite) allowed for group key
     * if AP security protocol is WPAx. Only one cipher can be selected.
     * Can be left to 0 to use default one (depending of AKM selected)
     * - WPA1: TKIP
     * - WPA2/WPA3: CCMP
     */
    uint32_t group_cipher;
    /**
     * Management Frame Protection (0: disable, 1: allowed, 2: required)
     * (Ignored if not supported by selected AKM)
     */
    int mfp;
    /**
     * This vif_ap_cfg structure is transformed into wpa_supplicant configuration.
     * For clarity, not all configuration options provided by wpa_supplicant are exposed
     * and this field allow to overcome this limitation by and directly passing
     * wpa_supplicant configuration option.
     * The string should have the following format: <option1> <value1>\n <option2> <value2>\n...
     * For example: "ap_max_inactivity 500\n"
     */
    char *extra_cfg;
};

/// Authentication and Key Management suite
enum wpa_akm_suite
{
    /// No security
    WPA_AKM_NONE,
    /// Pre RSN (WEP or WPA)
    WPA_AKM_PRE_RSN,
    /// 00-0F-AC 1
    WPA_AKM_8021X,
    /// 00-0F-AC 2
    WPA_AKM_PSK,
    /// 00-0F-AC 3
    WPA_AKM_FT_8021X,
    /// 00-0F-AC 4
    WPA_AKM_FT_PSK,
    /// 00-0F-AC 5
    WPA_AKM_8021X_SHA256,
    /// 00-0F-AC 6
    WPA_AKM_PSK_SHA256,
    /// 00-0F-AC 7
    WPA_AKM_TDLS,
    /// 00-0F-AC 8
    WPA_AKM_SAE,
    /// 00-0F-AC 9
    WPA_AKM_FT_OVER_SAE,
    /// 00-0F-AC 11
    WPA_AKM_8021X_SUITE_B,
    /// 00-0F-AC 12
    WPA_AKM_8021X_SUITE_B_192,
    /// 00-0F-AC 14
    WPA_AKM_FILS_SHA256,
    /// 00-0F-AC 15
    WPA_AKM_FILS_SHA384,
    /// 00-0F-AC 16
    WPA_AKM_FT_FILS_SHA256,
    /// 00-0F-AC 17
    WPA_AKM_FT_FILS_SHA384,
    /// 00-0F-AC 18
    WPA_AKM_OWE,

    /// 00-14-72 1
    WPA_AKM_WAPI_CERT,
    /// 00-14-72 2
    WPA_AKM_WAPI_PSK,
};

/// Cipher suites
enum wpa_cipher_suite
{
    /// 00-0F-AC 1
    WPA_CIPHER_WEP40,
    /// 00-0F-AC 2
    WPA_CIPHER_TKIP,
    /// 00-0F-AC 4 (aka CCMP-128)
    WPA_CIPHER_CCMP,
    /// 00-0F-AC 5
    WPA_CIPHER_WEP104,
    /// 00-14-72 1
    WPA_CIPHER_WPI_SMS4,
    /// 00-0F-AC 6 (aka AES_CMAC)
    WPA_CIPHER_BIP_CMAC_128,
    /// 00-0F-AC 08
    WPA_CIPHER_GCMP_128,
    /// 00-0F-AC 09
    WPA_CIPHER_GCMP_256,
    /// 00-0F-AC 10
    WPA_CIPHER_CCMP_256,

    // following cipher are not supported by MACHW
    /// 00-0F-AC 11
    WPA_CIPHER_BIP_GMAC_128,
    /// 00-0F-AC 12
    WPA_CIPHER_BIP_GMAC_256,
    /// 00-0F-AC 13
    WPA_CIPHER_BIP_CMAC_256,

    WPA_CIPHER_INVALID = 0xFF
};

/// WPA event message callback type
typedef void (*wpa_agent_cb_t) (int vif_idx, enum wpa_event event,
                                void *event_params, void *arg);

/// Interface index used for global command/events
#define WPA_GLOBAL_VIF WIFI_IFACE_MAX
#define STA_VIF 0
#ifdef SOFTAP_USE_STA_MAC
#define AP_VIF  0
#else
#define AP_VIF  1
#endif
#define P2P_VIF 2
#ifdef WIFI_NAN_SUPPORT
#define NAN_VIF AP_VIF
#endif
#ifdef __STA_AUX_SUPPORT__
#define STA_AUX_VIF  P2P_VIF    // Auxiliary station (reuses P2P VIF, mutually exclusive with P2P)
#endif

#define ALLOC_REPLY_SIZE               2048

/**
 ****************************************************************************************
 * @brief Init WPA environment and create the WPA task
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_init(void);

/**
 ****************************************************************************************
 * @brief Terminate the WPA task and clear WPA environment
 *
 * @return 0 on success and != 0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_deinit(void);

/**
 ****************************************************************************************
 * @brief Let WPA task manage an interface
 *
 * This function adds an interface in the WPA task. After this the WPA task is able to
 * manage the connection for this interface.
 * This function is blocking until the interface is fully initialized in the WPA task (or
 * an error is returned during initialization).
 * @note If the AP configuration is already known @ref wpa_agent_create_network can be
 * used instead.
 *
 * @param[in] vif_idx  Index of the WPA interface
 *
 * @return 0 if wpa_supplicant has been successfully initialized and !=0 otherwise.
 ****************************************************************************************
 */
int wpa_agent_add_vif(int vif_idx, enum wpa_interface_mode mode);

/**
 ****************************************************************************************
 * @brief Remove interface from WPA task
 *
 * This function is blocking until WPA task completely remove all information about
 * the interface. If the interface is connected this will also properly disconnect the
 * interface.
 *
 * @param[in] vif_idx  Index of the WPA interface
 *
 * @return 0 if interface has been successfully removed and !=0 otherwise.
 ****************************************************************************************
 */
int wpa_agent_remove_vif(int vif_idx);

/**
 ****************************************************************************************
 * @brief Get interface state
 *
 * @param[in] vif_idx  Index of the WPA interface
 *
 * @return The matched network id if it is found, -1 otherwise.
 ****************************************************************************************
 */
int wpa_agent_get_vif_state(int vif_idx);

/**
 ****************************************************************************************
 * @brief Process events from WPA task
 *
 * @note This function is called in the context of the WPA task, and as such it cannot
 * block upon WPA task (e.g. it cannot send WPA command).
 *
 * @param[in] evt            Event from WPA task
 * @param[in] param          Event parameter
 * @param[in] param_len      Length, in bytes, of the param buffer
 * @param[in] vif_idx        Index of the interface
 ****************************************************************************************
 */
void wpa_agent_event_process(enum wpa_event event, void *param, int param_len, int vif_idx);

/**
 ****************************************************************************************
 * @brief Send command to the WPA task associated and retrieve the response
 *
 * This function is blocking until the command is executed by WPA task.
 * If interface has not been added to WPA task it immediately returns an error.
 *
 * A timeout of @p timeout_ms is set for the response, meaning that if WPA task
 * doesn't respond before the function will return an error.
 *
 * The response is truncated to fit inside the provided buffer, and if response is not
 * needed the parameter @p resp can be NULL. In any case (i.e. even if no response buffer
 * is provided) if the response starts with the string "FAIL" the functions returns 1.
 *
 * @param[in]     vif_idx        Index of the WPA interface, and @ref WPA_GLOBAL_VIF
                                 for global command.
 * @param[in]     resp_buf       Buffer to retrieve the response.
 * @param[in,out] resp_buf_len   Size, in bytes, of the response buffer.
 *                               If no error is reported, it is updated with the size
 *                               actually written in the response buffer.
 * @param[in]     timeout_ms     Timeout, in ms, allowed to the wpa_supplicant task to
 *                               execute the command (<0 means wait forever).
 * @param[in]     fmt            Command to send to the wpa_supplicant task. The command
 *                               is first formatted using optional parameters.
 *
 * @return <0 if an error occurred (invalid parameter, timeout, ...), 1 if the response
 * starts with "FAIL" and 0 otherwise.
 ****************************************************************************************
 */
int wpa_agent_execute_cmd(int vif_idx, char *resp_buf, int *resp_buf_len,
                          int timeout_ms, const char *fmt, ...);

/**
 ****************************************************************************************
 * @brief Find a specific network from WPA task
 *
 * List all configured networks in WPA task to check whether the network specified
 * by SSID and/or BSSID is already existed, if yes, return it's network id.
 *
 * @param[in] vif_idx        Index of the WPA interface.
 * @param[in] ssid           SSID of the network.
 * @param[in] ssid_len       Length of the SSID.
 * @param[in] bssid          BSSID of the network.
 *
 * @return The matched network id if it is found, -1 otherwise.
 ****************************************************************************************
 */
int wpa_agent_find_network(int vif_idx, uint8_t *ssid, uint8_t ssid_len, uint8_t *bssid);

/**
 ****************************************************************************************
 * @brief Add and configure a network to WPA task
 *
 * The network configuration is a string in which each token separated by a ';' is used
 * as parameter to 'SET_NETWORK' command.
 * If @p enable is true then the network is enabled after created and configured.
 * (see @ref wpa_agent_enable_network for details)
 *
 * @param[in] vif_idx        Index of the WPA interface.
 * @param[in] net_cfg        Network configuration.
 * @param[in] enable         Whether network should be enabled.
 *
 * @return The allocated network id on success, <0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_create_network(int vif_idx, char *net_cfg, bool enable);

/**
 ****************************************************************************************
 * @brief Configure a network of WPA task
 *
 * The network configuration is a string in which each token separated by a ';' is used
 * as parameter to 'SET_NETWORK' command.
 *
 * @param[in] vif_idx        Index of the WPA interface.
 * @param[in] net_cfg        Network configuration.
 * @param[in] nid            Network ID.
 *
 * @return 0 on success, <0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_set_network(int vif_idx, char *net_cfg, int nid);

/**
 ****************************************************************************************
 * @brief Remove a configured network from WPA task
 *
 *
 * @param[in] vif_idx        Index of the WPA interface.
 * @param[in] nid            Network id.
 *
 * @return 0 on success, <0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_remove_network(int vif_idx, int nid);

/**
 ****************************************************************************************
 * @brief Enable a wpa_supplicant network
 *
 * Enabling a network means that WPA task will try to connect to the AP configured
 * in this network. For interface configured as AP, this starts the AP.
 * The network must have been created with @ref wpa_agent_create_network first.
 *
 * @param[in] vif_idx  Index of the WPA interface.
 *
 * @return 0 on success, <0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_enable_network(int vif_idx);

/**
 ****************************************************************************************
 * @brief Disable a wpa_supplicant network
 *
 * Disabling a network means that WPA task will disconnect from the AP and will no
 * longer try to connect. For interface configured as AP, this stops the AP.
 * The network must have been created with @ref wpa_agent_create_network first.
 *
 * @param[in] vif_idx  Index of the WPA interface.
 *
 * @return 0 on success, <0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_disable_network(int vif_idx);

/**
 ****************************************************************************************
 * @brief Allow to connect any wpa_supplicant network
 *
 * This function is only used for interface configured as STA, prior to the call of
 * @ref wpa_agent_connect in auto connect situation.
 * Allowing any network means that all configured networks are enabled and allowed
 * in the following connection attempt.
 *
 * @param[in] vif_idx  Index of the WPA interface.
 *
 * @return 0 on success, <0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_allow_any_network(int vif_idx);

/**
 ****************************************************************************************
 * @brief Allow to connect a specific wpa_supplicant network
 *
 * This function is only used for interface configured as STA, prior to the call of
 * @ref wpa_agent_connect in connect to network id situation.
 * A specific network is enabled and allowed in the following connection attempt.
 *
 * @param[in] vif_idx  Index of the WPA interface.
 * @param[in] nid  Index of the specific network.
 *
 * @return 0 on success, <0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_allow_network_by_nid(int vif_idx, int nid);

/**
 ****************************************************************************************
 * @brief Connect to a wpa_supplicant network
 *
 * This function is only used for interface configured as STA.
 * WPA task will try to connect to the AP configured in the network just created,
 * or select a suitable one among all configured networks base on scan results
 * if it is allowed to connect any.
 * The network must have been created with @ref wpa_agent_create_network first.
 *
 * @param[in] vif_idx  Index of the WPA interface.
 * @param[in] parmas   Connection parameters
 * @return 0 on success, <0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_connect(int vif_idx, char *parmas);

/**
 ****************************************************************************************
 * @brief Disconnect to a wpa_supplicant network
 *
 * This function is only used for interface configured as STA.
 * WPA task will disconnect from the AP and will no longer try to connect.
 * No need to specify the network since it should be the one we currently
 * connect with.
 * The network will not be disabled or removed after disconnected.
 *
 * @param[in] vif_idx  Index of the WPA interface.
 *
 * @return 0 on success, <0 if error occurred.
 ****************************************************************************************
 */
int wpa_agent_disconnect(int vif_idx);

/**
 ****************************************************************************************
 * @brief Convert AKM bitfield in string to be used by wpa_supplicant
 *
 * Foreach akm set in the bitfield, its name is written in the buffer. Each element is
 * preceded with a space (including the first one) and a semi-colon is added at the end
 * of the buffer. In case of success a terminating null byte is included.
 *
 * @param[in] akm  Bitfield of akm (cf @ref mac_akm_suite)
 * @param[in] buf  Buffer where to write AKMs names
 * @param[in] len  Length of the buffer
 *
 * @return The number of bytes written (excluding the terminating null byte) and -1 if
 * the buffer is too small. In the latter case the buffer may not contain a terminating
 * null byte
 ****************************************************************************************
 */
int wpa_agent_akm_name(uint32_t akm, char *buf, int len);

/**
 ****************************************************************************************
 * @brief Convert Cipher suite bitfield in string to be used by wpa_supplicant
 *
 * Foreach cipher suite set in the bitfield, its name is written in the buffer. Each
 * suite is preceded with a space (including the first one) and a semi-colon is added at
 * the end of the buffer. In case of success a terminating null byte is included.
 *
 * @param[in] cipher  Bitfield of cipher suite (cf @ref mac_cipher_suite)
 * @param[in] buf     Buffer where to write Cipher suites names
 * @param[in] len     Length of the buffer
 *
 * @return The number of bytes written (excluding the terminating null byte) and -1 if
 * the buffer is too small. In the latter case the buffer may not contain a terminating
 * null byte
 ****************************************************************************************
 */
int wpa_agent_cipher_name(uint32_t cipher, char *buf, int len);

#endif /* _WPA_AGENT_H_ */
