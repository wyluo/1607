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

#ifndef BWIFI_EVENT_H
#define BWIFI_EVENT_H

#ifdef  __cplusplus
extern "C"
{
#endif

#include "plat_types.h"
#include "net_misc.h"

typedef struct {
    int ap_num;                     /**< number of scanning APs */
    //struct dl_list *ap_list;      /**< list of APs found */
} BWIFI_EVENT_STAMODE_SCANDONE_T;

typedef enum {
    INTER_STATE_INVALID,            /* Invalid state */
    INTER_STATE_SCANNING,           /* Scanning */
    INTER_STATE_AUTHENTICATING,     /* Authentication start */
    INTER_STATE_AUTH_REJECT,        /* Authentication rejected by AP */
    INTER_STATE_AUTH_TIMEOUT,       /* Authentication timeout */
    INTER_STATE_ASSOCIATING,        /* Association start */
    INTER_STATE_ASSOC_REJECT,       /* Association request rejected by AP */
    INTER_STATE_ASSOC_TIMEOUT,      /* Association timeout */
    INTER_STATE_ASSOCIATED,         /* Associated to target AP */
    INTER_STATE_4WAY_HANDSHAKE,     /* 4way-handshake start */
    INTER_STATE_HANDSHAKE_FAIL,     /* 4way-handshake fail */
    INTER_STATE_GROUP_HANDSHAKE,    /* Group handshake start */
    INTER_STATE_END_DEF,
} BWIFI_CONNECT_INTER_STATE;

typedef struct {
    BWIFI_CONNECT_INTER_STATE state;     /**< Intermediate state during connection */
    uint16_t status_code;                /**< Status code for AUTH_REJECT and ASSOC_REJECT */
} BWIFI_EVENT_STAMODE_CONNECTING_T;

typedef struct {
    uint8_t ssid[SSID_MAX_LEN];          /**< SSID of connected AP */
    uint8_t ssid_len;                    /**< SSID length of connected AP */
    uint8_t bssid[ETH_ALEN];             /**< BSSID of connected AP */
    uint8_t channel;                     /**< channel of connected AP */
} BWIFI_EVENT_STAMODE_CONNECTED_T;

typedef struct {
    uint16_t reason;                     /**< reason of disconnection */
} BWIFI_EVENT_STAMODE_DISCONNECTED_T;

typedef struct {
    uint8_t old_mode;                    /**< the old auth mode of AP */
    uint8_t new_mode;                    /**< the new auth mode of AP */
} BWIFI_EVENT_STAMODE_AUTHMODE_CHANGE_T;

typedef struct {
    uint32_t ip;                         /**< IP address that station got from connected AP */
    uint32_t mask;                       /**< netmask that station got from connected AP */
    uint32_t gw;                         /**< gateway that station got from connected AP */
} BWIFI_EVENT_STAMODE_GOT_IP_T;

typedef struct {
    uint8_t ssid[SSID_MAX_LEN];          /**< SSID of connected AP */
    uint8_t ssid_len;                    /**< SSID length of connected AP */
    uint8_t bssid[ETH_ALEN];             /**< BSSID of connected AP */
    uint8_t channel;                     /**< channel of connected AP */
    bool renew_dhcp;                     /**< whether renew dhcp after roaming */
} BWIFI_EVENT_STAMODE_ROAM_COMPLETE_T;

typedef struct {
    uint32_t pac_rxc_rx_buf_in_ptr;
    uint32_t pac_rxc_rx_buf_out_ptr;
    uint32_t scheduler_events;
    uint32_t lmac_pc0;
    uint32_t lmac_pc1;
    uint32_t lmac_lr;
    uint32_t lmac_sp;
    uint32_t pac_ntd_status_peek;
    uint32_t pac_txc_status;
    uint32_t QUEUE_0_CONTROL;
    uint32_t QUEUE_1_CONTROL;
    uint32_t QUEUE_2_CONTROL;
    uint32_t QUEUE_3_CONTROL;
    uint32_t wlan_sw_override_1;
    uint32_t tsq_in_prog;
    uint32_t tsq_in_cmpl;
} BWIFI_LMAC_STATUS_DUMP_T;

typedef struct {
    uint8_t rst_flag;                    /**< reset flag to indicate status:
                                              0 - no reset; 1 - reset start; 2 - reset end */
    uint16_t error_cause;                /**< error cause (bitmask) */
    BWIFI_LMAC_STATUS_DUMP_T dump_info;  /**< LMAC status dump on fatal error */
} BWIFI_FATAL_ERROR_RESET_T;

typedef struct {
    uint16_t error_cause;                /**< error cause (bitmask) */
    BWIFI_LMAC_STATUS_DUMP_T dump_info;  /**< LMAC status dump on fatal error */
} BWIFI_EVENT_LMAC_FATAL_ERROR_T;

typedef struct {
    uint8_t mac[ETH_ALEN];               /**< MAC address of the station connected or disconnected */
    uint16_t reason;                     /**< reason of disconnection */
} BWIFI_AP_STA_INFO_T;

typedef struct {
    uint8_t mac[ETH_ALEN];               /**< MAC address of the station connected to soft-AP */
//    uint8_t aid;                       /**< the aid that soft-AP gives to the station connected to */
} BWIFI_EVENT_SAPMODE_STA_CONNECTED_T;

typedef struct {
    uint8_t mac[ETH_ALEN];               /**< MAC address of the station disconnects to soft-AP */
    uint16_t reason;                     /**< reason of disconnection */
} BWIFI_EVENT_SAPMODE_STA_DISCONNECTED_T;

//typedef struct {
//    int rssi;                            /**< Received probe request signal strength */
//    uint8_t mac[ETH_ALEN];               /**< MAC address of the station which send probe request */
//} BWIFI_EVENT_SAPMODE_PROBEREQRECVED_T;

typedef struct {
    uint8_t mode;                        /**< wifi/bt coex mode, 0: tdd, 1: fdd */
} BWIFI_EVENT_COEX_MODE_T;

typedef struct {
    uint8_t if_type;                     /**< Interface type, @ref BWIFI_INTF_TYPE_T */
    uint8_t channel;                     /**< Current working channel */
} BWIFI_EVENT_WORK_CHANNEL_NOTIFY_T;

#ifdef __WIFI_RM_EXTEND__
typedef struct {
    uint16_t freq;                       /**< CCA detect prime freq */
    uint32_t cca_detect_us;              /**< CCA detect total time, in us */
    uint32_t cca_busy_us;                /**< CCA busy time, in us */
} BWIFI_EVENT_CCA_BUSY_IND_T;

typedef enum {
    EVENT_RM_EXT_CCA_BUSY_IND = 0,
    EVENT_RM_EXT_MAX
} BWIFI_RADIO_MEASURE_EVENT_ID;

typedef union {
    BWIFI_EVENT_CCA_BUSY_IND_T   cca_busy_ind;
} BWIFI_RADIO_MEASURE_EVENT_INFO_U;

typedef struct {
    BWIFI_RADIO_MEASURE_EVENT_ID     event_id;       /**< Radio Measurement extend event id */
    BWIFI_RADIO_MEASURE_EVENT_INFO_U event_info;     /**< Radio Measurement extend event info */
} BWIFI_RADIO_MEASURE_EVENT_T;
#endif /* __WIFI_RM_EXTEND__ */

typedef struct {
    uint8_t channel;                                 /**< Current working channel */
} BWIFI_EVENT_SAPMODE_AP_STARTED_T;

#ifdef __P2P_MODE_SUPPORT__
#include "wifi_p2p/bwifi_p2p_evt.h"
#endif

#ifdef WIFI_NAN_SUPPORT
#include "wifi_nan/bwifi_nan_evt.h"
#endif /* WIFI_NAN_SUPPORT */

typedef union {
    BWIFI_EVENT_STAMODE_SCANDONE_T            scan_done;          /**< Station scan (APs) done */
    BWIFI_EVENT_STAMODE_CONNECTING_T          connecting;         /**< Station is connecting to AP */
    BWIFI_EVENT_STAMODE_CONNECTED_T           connected;          /**< Station connected to AP */
    BWIFI_EVENT_STAMODE_DISCONNECTED_T        disconnected;       /**< Station disconnected to AP */
    BWIFI_EVENT_STAMODE_AUTHMODE_CHANGE_T     auth_change;        /**< Auth mode of the connected AP changed */
    BWIFI_EVENT_STAMODE_GOT_IP_T              got_ip;             /**< Station got IP */
    BWIFI_EVENT_STAMODE_ROAM_COMPLETE_T       roam_complete;      /**< Station roamed to a new AP */
    BWIFI_EVENT_SAPMODE_AP_STARTED_T          ap_started;         /**< SoftAP is started */
    BWIFI_EVENT_SAPMODE_STA_CONNECTED_T       sta_connected;      /**< A station connected to SoftAP */
    BWIFI_EVENT_SAPMODE_STA_DISCONNECTED_T    sta_disconnected;   /**< A station disconnected to SoftAP */
    //BWIFI_EVENT_SAPMODE_PROBEREQRECVED_T      ap_probereqrecved;  /**< SoftAP received probe request packet */
    BWIFI_EVENT_WORK_CHANNEL_NOTIFY_T         notify_channel;     /**< Notify working channel changed **/
    BWIFI_EVENT_COEX_MODE_T                   coex_mode;          /**< WiFi/BT coex mode */
#ifdef __P2P_MODE_SUPPORT__
    BWIFI_EVENT_P2P_T                         p2p_event;          /**< P2P event */
#endif
#ifdef WIFI_NAN_SUPPORT
    BWIFI_EVENT_NAN_T                         nan_event;          /**< NAN event */
#endif
#ifdef __WIFI_RM_EXTEND__
    BWIFI_RADIO_MEASURE_EVENT_T               rm_event;           /**< Radio Measurement event */
#endif
    BWIFI_EVENT_LMAC_FATAL_ERROR_T            fatal_err;          /**< LMAC fatal error */
} BWIFI_EVENT_INFO_U;

typedef enum {
    EVENT_STAMODE_SCAN_DONE                   = 0,  /**< Station finish scanning AP */
    EVENT_STAMODE_CONNECTING                  = 1,  /**< Station is connecting to AP */
    EVENT_STAMODE_CONNECTED                   = 2,  /**< Station connected to AP */
    EVENT_STAMODE_DISCONNECTED                = 3,  /**< Station disconnected to AP */
    EVENT_STAMODE_AUTHMODE_CHANGE             = 4,  /**< Auth mode of the connected AP changed */
    EVENT_STAMODE_GOT_IP                      = 5,  /**< Station got IP from connected AP */
    EVENT_STAMODE_DHCP_TIMEOUT                = 6,  /**< Station DHCP timeout */
    EVENT_STAMODE_WPS_CONNECTED               = 7,  /**< WPS connected to AP */
    EVENT_STAMODE_ROAM_COMPLETE               = 8,  /**< Station roamed to another AP in the same ESS */
    EVENT_SAPMODE_AP_STARTED                  = 9,  /**< Softap is started */
    EVENT_SAPMODE_AP_STOPPED                  = 10, /**< Softap is stopped */
    EVENT_SAPMODE_STA_CONNECTED               = 11, /**< A station connected to SoftAP */
    EVENT_SAPMODE_STA_DISCONNECTED            = 12, /**< A station disconnected to SoftAP */
    //EVENT_SAPMODE_PROBEREQRECVED            = 13,  /**< SoftAP received probe request packet */
    EVENT_WORK_CHANNEL_NOTIFY                 = 14, /**< Notify working channel changed */
    EVENT_COEX_MODE_CHANGE                    = 15, /**< WiFi/BT coex mode changed, switch between FDD and TDD */
#ifdef __P2P_MODE_SUPPORT__
    EVENT_P2PMODE_EVENT                       = 16, /**< P2P event */
#endif
#ifdef WIFI_NAN_SUPPORT
    EVENT_NAN_EVENT                           = 17, /**< NAN event */
#endif
#ifdef __WIFI_RM_EXTEND__
    EVENT_RADIO_MEASURE_NOTIFY                = 18, /**< Radio Measurement event */
#endif
    EVENT_LMAC_FATAL_ERROR                    = 19, /**< LMAC got a fatal error */
    EVENT_UMAC_CRASH                          = 20, /**< UMAC (wifi stack) got crashed */
    EVENT_WIFI_DEINIT                         = 21, /**< Notify wifi deinit */
    EVENT_MAX
} BWIFI_SYSTEM_EVENT;

typedef struct bwifi_event {
    uint8_t vif_type;                    /**< VIF type */
    uint8_t reserved[3];                 /**< Reserved */
    BWIFI_SYSTEM_EVENT event_id;         /**< Event ID */
    BWIFI_EVENT_INFO_U event_info;       /**< Event information */
} BWIFI_SYSTEM_EVENT_T;

/*
 * Send wifi event, not open to customers
 */
int bwifi_send_event(BWIFI_SYSTEM_EVENT_T *event);

#ifdef  __cplusplus
}
#endif
#endif /*BWIFI_STATEMACHINE_H*/
