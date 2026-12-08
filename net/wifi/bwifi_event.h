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
#include "bwifi_common.h"

typedef struct {
    int ap_num;                     /**< number of scanning APs */
    //struct dl_list *ap_list;      /**< list of APs found */
} BWIFI_EVENT_STAMODE_SCANDONE_T;

/** Sched scan result notification */
typedef struct {
    uint32_t reqid;                      /**< Request id of the sched scan */
    uint8_t vif_idx;                     /**< VIF index in driver */
} BWIFI_EVENT_STAMODE_SCHED_SCANDONE_T;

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

#ifdef WIFI_WAKEUP_SRC_DIAG
/**
 * Wakeup source type, reported when the MCU is woken up by the Wi-Fi FW (LMAC).
 */
typedef enum {
    BWIFI_WAKEUP_SRC_DATA,               /**< Wakeup by a data frame */
    BWIFI_WAKEUP_SRC_MGMT,               /**< Wakeup by a management frame */
    BWIFI_WAKEUP_SRC_MSG,                /**< Wakeup by an IPC message */
    BWIFI_WAKEUP_SRC_OTHER,              /**< Wakeup by other source (not DATA/MGMT/MSG) */
} BWIFI_WAKEUP_SRC_TYPE;

/**
 * Maximum payload bytes carried in a wakeup-source event. Frame payloads are
 * truncated to this length; it covers the common headers end-to-end:
 * 14 (Ethernet) + 8 (LLC/SNAP) + 40 (IPv6) + 20 (TCP) = 82, rounded to 84.
 */
#define BWIFI_WAKEUP_SRC_FRAME_BYTES   84

/**
 * Wakeup source event information.
 *
 * The union member that is valid depends on @ref type:
 *  - DATA / MGMT: info.frame — payload carries the first
 *    @ref BWIFI_WAKEUP_SRC_FRAME_BYTES bytes of the frame (zero-padded
 *    when the frame is shorter) and len gives the number of valid bytes.
 *  - MSG: info.msg_id — the IPC message id, 0xFFFF when the message was null.
 *  - OTHER: info.ipc_status — the first ipc_host_get_status() value read in
 *    rwnx_task() for the IRQ that triggered the wakeup.
 */
typedef struct {
    uint8_t type;                                       /**< Wakeup source classification */
    union {
        struct {
            uint16_t len;                               /**< Valid bytes in payload */
            uint8_t payload[BWIFI_WAKEUP_SRC_FRAME_BYTES]; /**< First bytes of the frame */
        } frame;                                        /**< DATA/MGMT wakeup frame */
        uint16_t msg_id;                                /**< IPC message id, 0xFFFF on null msg (MSG) */
        uint32_t ipc_status;                            /**< First IPC status (OTHER) */
    } info;
} BWIFI_EVENT_WAKEUP_SRC_T;
#endif /* WIFI_WAKEUP_SRC_DIAG */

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

#ifdef __AWARE_MODE_SUPPORT__
#include "wifi_nan/bwifi_nan_types.h"
typedef union {
    struct bwifi_event_nan_srv_disc_result srv_disc_result;
    struct bwifi_event_nan_srv_reply srv_reply;
    struct bwifi_event_nan_publish_termination pub_term;
    struct bwifi_event_nan_subscribe_termination sub_term;
    struct bwifi_event_nan_srv_receive srv_recv;
    struct bwifi_event_nan_bootstrapping_indication bp_ind;
    struct bwifi_event_nan_bootstrapping_confirm bp_cfm;
    struct bwifi_event_nan_pairing_indication pairing_ind;
    struct bwifi_event_nan_pairing_confirm pairing_cfm;
    struct bwifi_event_nan_datapath_indication datapath_ind;
    struct bwifi_event_nan_datapath_confirm datapath_cfm;
    struct bwifi_event_nan_datapath_termination datapath_term;
    struct bwifi_event_nan_storage storage;
} BWIFI_NAN_EVENT_INFO_U;

typedef enum {
    EVENT_NAN_SRV_DISC_RESULT,
    EVENT_NAN_SRV_REPLIED,
    EVENT_NAN_SRV_PUB_TERMINATED,
    EVENT_NAN_SRV_SUB_TERMINATED,
    EVENT_NAN_SRV_RECEIVE,
    EVENT_NAN_BOOTSTRAPPING_INDICATION,
    EVENT_NAN_BOOTSTRAPPING_CONFIRM,
    EVENT_NAN_PAIRING_INDICATION,
    EVENT_NAN_PAIRING_CONFIRM,
    EVENT_NAN_DATAPATH_INDICATION,
    EVENT_NAN_DATAPATH_CONFIRM,
    EVENT_NAN_DATAPATH_TERMINATION,

    /* NAN persistent storage events. These are internal events between the
     * protocol stack and the user layer storage backend. They are pure
     * notifications (event + command pattern): the image data is exchanged by
     * value through the HAL commands nan_storage_get()/nan_storage_set()
     * (rpmsg IF_RMPSG_MGMT_NAN_STORAGE_GET/SET), so no cross-core shared
     * pointer is carried in the event. They are NOT exposed in
     * struct bwifi_nan_event_cb; the user layer storage ops registered via
     * bwifi_nan_init() are invoked directly in the event handler. */
    EVENT_NAN_STORAGE_READ,     /* protocol stack requests storage load */
    EVENT_NAN_STORAGE_WRITE,    /* protocol stack requests storage persist */
} BWIFI_NAN_EVENT_ID;

typedef struct {
    BWIFI_NAN_EVENT_ID nan_evt_id;
    BWIFI_NAN_EVENT_INFO_U nan_evt_info;
} BWIFI_EVENT_NAN_T;

int bwifi_nan_event_handler(BWIFI_NAN_EVENT_ID evt_id, BWIFI_NAN_EVENT_INFO_U *evt_info);

#endif /* __AWARE_MODE_SUPPORT__ */

typedef union {
    BWIFI_EVENT_STAMODE_SCANDONE_T            scan_done;          /**< Station scan (APs) done */
    BWIFI_EVENT_STAMODE_SCHED_SCANDONE_T      sched_scan_done;    /**< Sched scan result notification */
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
#ifdef __AWARE_MODE_SUPPORT__
    BWIFI_EVENT_NAN_T                         nan_event;          /**< NAN event */
#endif
#ifdef __WIFI_RM_EXTEND__
    BWIFI_RADIO_MEASURE_EVENT_T               rm_event;           /**< Radio Measurement event */
#endif
#ifdef WIFI_WAKEUP_SRC_DIAG
    BWIFI_EVENT_WAKEUP_SRC_T                  wakeup_src;         /**< Wakeup source info */
#endif
    BWIFI_EVENT_LMAC_FATAL_ERROR_T            fatal_err;          /**< LMAC fatal error */
} BWIFI_EVENT_INFO_U;

typedef enum {
    EVENT_STAMODE_SCAN_DONE                   = 0,  /**< Station finish scanning AP */
    EVENT_STAMODE_SCHED_SCAN_DONE             = 1,  /**< Station sched scan results are available */
    EVENT_STAMODE_CONNECTING                  = 2,  /**< Station is connecting to AP */
    EVENT_STAMODE_CONNECTED                   = 3,  /**< Station connected to AP */
    EVENT_STAMODE_DISCONNECTED                = 4,  /**< Station disconnected to AP */
    EVENT_STAMODE_AUTHMODE_CHANGE             = 5,  /**< Auth mode of the connected AP changed */
    EVENT_STAMODE_GOT_IP                      = 6,  /**< Station got IP from connected AP */
    EVENT_STAMODE_DHCP_TIMEOUT                = 7,  /**< Station DHCP timeout */
    EVENT_STAMODE_WPS_CONNECTED               = 8,  /**< WPS connected to AP */
    EVENT_STAMODE_ROAM_COMPLETE               = 9,  /**< Station roamed to another AP in the same ESS */
    EVENT_SAPMODE_AP_STARTED                  = 10, /**< Softap is started */
    EVENT_SAPMODE_AP_STOPPED                  = 11, /**< Softap is stopped */
    EVENT_SAPMODE_STA_CONNECTED               = 12, /**< A station connected to SoftAP */
    EVENT_SAPMODE_STA_DISCONNECTED            = 13, /**< A station disconnected to SoftAP */
    //EVENT_SAPMODE_PROBEREQRECVED            = 14,  /**< SoftAP received probe request packet */
    EVENT_WORK_CHANNEL_NOTIFY                 = 15, /**< Notify working channel changed */
    EVENT_COEX_MODE_CHANGE                    = 16, /**< WiFi/BT coex mode changed, switch between FDD and TDD */
    EVENT_P2PMODE_EVENT                       = 17, /**< P2P event */
    EVENT_NAN_EVENT                           = 18, /**< NAN event */
    EVENT_RADIO_MEASURE_NOTIFY                = 19, /**< Radio Measurement event */
    EVENT_WAKEUP_SRC_NOTIFY                   = 20, /**< MCU woken up by Wi-Fi FW (wakeup source reported) */
    EVENT_LMAC_FATAL_ERROR                    = 21, /**< LMAC got a fatal error */
    EVENT_UMAC_CRASH                          = 22, /**< UMAC (wifi stack v1) got crashed */
    EVENT_WIFI_DEINIT                         = 23, /**< Notify wifi deinit */
    EVENT_MAX
} BWIFI_SYSTEM_EVENT;

#define EVENT_RELEASE                           (BIT(EVENT_LMAC_FATAL_ERROR) | BIT(EVENT_WIFI_DEINIT))

/* Flag indicates the event is from auxiliary device. */
#define BWIFI_SYSTEM_EVENT_IS_FROM_AUX          BIT(7)

/* Mask of the event id bits in event_id, excluding the auxiliary device flag (bit 7). */
#define BWIFI_SYSTEM_EVENT_MASK                 (BWIFI_SYSTEM_EVENT_IS_FROM_AUX - 0x1U)

/* Extract the event id from an event_id value. */
#define BWIFI_SYSTEM_EVENT_GET(val)             ((BWIFI_SYSTEM_EVENT)((val) & BWIFI_SYSTEM_EVENT_MASK))

/* Set the auxiliary device flag. */
#define BWIFI_SYSTEM_EVENT_SET_AUX_FLAG(val)    ((val) |= BWIFI_SYSTEM_EVENT_IS_FROM_AUX)

/* Clear the auxiliary device flag. */
#define BWIFI_SYSTEM_EVENT_CLR_AUX_FLAG(val)    ((val) &= ~BWIFI_SYSTEM_EVENT_IS_FROM_AUX)

/* Check whether it is an auxiliary device. */
#define BWIFI_SYSTEM_EVENT_CHECK_AUX_FLAG(val)  (((val) & BWIFI_SYSTEM_EVENT_IS_FROM_AUX) != 0)

#ifdef __STA_AUX_SUPPORT__
#define BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(val)  \
        (BWIFI_SYSTEM_EVENT_CHECK_AUX_FLAG(val) ? WIFI_IF_STA_AUX : WIFI_IF_STATION)
#else
#define BWIFI_SYSTEM_EVENT_GET_STA_IFTYPE(val)  (WIFI_IF_STATION)
#endif

typedef struct bwifi_event {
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
