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
#ifndef BWIFI_HAL_H
#define BWIFI_HAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "bwifi_event.h"
#include "wifi_def.h"
#include "net_misc.h"

#define BWIFI_MAX_COUNTRY_CODE_SIZE     2
#define BWIFI_CONFIG_VAL_LEN            100
#define WIFI_SCAN_DUMP
#define WIFI_COEX_MODE_FDD_BIT          (1<<0)
#define WIFI_COEX_MODE_FDD_HYBRID_BIT   (1<<1)
#define COEX_METRICS_PREFIX             "EPTA:"
#define COEX_NOTIFY_STAT_OFFSET         (0)
#define COEX_NOTIFY_TYPE_OFFSET         (1)
#define COEX_NOTIFY_MAX_LEN             (2)

#define WIFI_FIX_RATE_MIN_VALUE         (1<<16)

#define CHANNEL_2G4_NUM_MAX              (14)
#define CHANNEL_5G_NUM_MAX               (28)
#define CHANNEL_6G_NUM_MAX               (60)

#define ADHOC_MAX_FHSS_TX_CNT  3

typedef enum {
    WIFI_IF_WORK_STATION = 0,
    WIFI_IF_WORK_SOFTAP,
    WIFI_IF_WORK_P2P_GC,
    WIFI_IF_WORK_P2P_GO,
} BWIFI_INTF_WORK_TYPE_T;

typedef enum bwifi_security_type {
    BWIFI_SECURITY_UNSPEC = 0,          /*!< unspecific mode */
    BWIFI_SECURITY_NONE,                /*!< open access point */
    BWIFI_SECURITY_WEP40,               /*!< phrase conforms to WEP */
    BWIFI_SECURITY_WEP104,              /*!< phrase conforms to WEP EXTENDED */
    BWIFI_SECURITY_WPA,                 /*!< WPA-PSK */
    BWIFI_SECURITY_WPA2,                /*!< WPA2-PSK */
    BWIFI_SECURITY_WPA_WPA2,            /*!< WPA WPA2 mixed mode */
    BWIFI_SECURITY_WPA3_SAE,            /*!< WPA3-SAE */
    BWIFI_SECURITY_WPA3_SAE_WPA2,       /*!< WPA3-SAE WPA2 mixed mode*/
    BWIFI_SECURITY_MAX,
} BWIFI_SEC_TYPE_T;

typedef enum {
    BWIFI_MFP_DISABLE = 0,   /**< Disable MFP capability */
    BWIFI_MFP_ENABLE,        /**< Have MFP capability, but not require peer to support MFP */
    BWIFI_MFP_REQUIRED,      /**< Have MFP capability, and require peer to support MFP */
    BWIFI_MFP_DEFAULT,       /**< MFP is not specified, setting it based on our capability and network type */
} BWIFI_MFP_OPTION_T;

#ifdef IEEE8021X_SUPPORT
typedef enum bwifi_eap_type {
    BWIFI_EAP_NONE,
    BWIFI_EAP_TLS,
    BWIFI_EAP_PEAP,
    BWIFI_EAP_MD5,
    BWIFI_EAP_GTC,
    BWIFI_EAP_MSCHAPV2,
} BWIFI_EAP_TYPE_T;
#endif

/* Access Category enumeration */
typedef enum {
    WIFI_AC_BK = 0,
    WIFI_AC_BE,
    WIFI_AC_VI,
    WIFI_AC_VO,
    WIFI_AC_MAX,
} BWIFI_AC_TYPE_T;

enum bwifi_adhoc_flag {
    BWIFI_ADHOC_SETUP  = (0x1 << 0),
    BWIFI_ADHOC_SILENT = (0x1 << 1),
};

struct wifi_init_param {
    char      band;
    char      country[3];
    uint16_t *tx_power;
    uint16_t *tx_power_5G;
    uint8_t  *wifi_address;
    void     *fac_wifi;
    uint32_t  coex_mode;              /* bit0: 0 - TDD, 1 - FDD; bit1: HYBRID */
    uint32_t  sleep_mode;             /* 0 - normal mode, 1 - no sleep mode */
    uint8_t  *sw_matrix_desc;
    int       sw_matrix_desc_len;
    uint32_t *new_run_flag;           /* match with HOOK_CFG_S.new_run_flag in wifi_drv.c */
    uint32_t  mac_sleep_lock_bit;     /* match LMAC_SLEPP in wiif_drv.h */
#ifdef BES_SOFT_AGC_ANTI_NOISE
    uint32_t *agc_mode;               /* 0 - hw_agc, 1 - soft agc, 2 - invalid */
#endif
};

struct bwifi_mac_addr {
    uint8_t mac[ETH_ALEN];
};

struct bwifi_bss_info {
    uint8_t bssid[ETH_ALEN];
    uint8_t ssid[SSID_MAX_LEN];
    uint8_t ssid_len;
    uint8_t channel;
    int8_t rssi;
    BWIFI_SEC_TYPE_T security_type;
    /* user program couldn't free(ie),
     * and not available for Wi-Fi stack running on another CPU */
    uint8_t *ie;
    size_t ie_length;
};

struct bwifi_bss_capa {
    uint8_t bssid[ETH_ALEN];         /*!< BSSID of the connected AP/GO */
    BWIFI_SEC_TYPE_T sec_type;       /*!< Security type of the connected AP/GO */
    uint8_t wifi_proto;              /*!< BSS supported protocol version, @ref enum ENUM_WIFI_PROTOCOL */
};

struct bwifi_ssid {
    struct bwifi_ssid *next;
    uint8_t ssid[SSID_MAX_LEN];
    uint8_t ssid_len;
};

/* Scan IPC message, serialized flat structure (no pointers) transmitted via IPC (SDIO/RPMSG). */
struct bwifi_scan_msg {
    uint8_t ssid[SSID_MAX_LEN];
    uint8_t ssid_len;
    uint8_t channels[CHANNEL_2G4_NUM_MAX + CHANNEL_5G_NUM_MAX + 1];
    uint8_t channels_6g[CHANNEL_6G_NUM_MAX + 1];
    uint8_t band;
    uint8_t passive;
    uint8_t max_probes;
    uint32_t probe_interval_ms;
    uint32_t duration_ms;
};

struct bwifi_scan_config {
    /* List of specified SSIDs */
    struct bwifi_ssid *ssids;
    /* Array of 2ghz/5ghz channels (zero-terminated) to scan or NULL for all channels */
    uint8_t *channels;
    /* Array of 6ghz channels (zero-terminated) to scan or NULL for all channels */
    uint8_t *channels_6g;
    /* Bandmask for scan if no specified channels
     * 0 - AUTO, 1 - 2G4, 2 - 5G, 3 - 6G */
    uint8_t band;
    /* 0 - auto, active scan on radiation allowed channel
     * 1 - force to passive scan (no probe request is sent during scan) */
    uint8_t passive;
    /* Max number of probe requests to send out on each channel, @ref MAX_PROBE_REQ_NUM
     * 0 - not defined, use default value in lmac */
    uint8_t max_probes;
    /* Time between TX of successive probes
     * 0 - not defined, if max_probes > 1，must set a valid value */
    uint32_t probe_interval_ms;
    /* Time to wait on each channel for Beacon and probe response
     * 0 - not defined, use default value in lmac
     * Notice this value only takes effect on channels with active scan */
    uint32_t duration_ms;
};

/* Max size of the sched scan plans string, including the NUL terminator. */
#define BWIFI_SCHED_SCAN_PLANS_STRING_MAX_SIZE   64

/* Sched scan request */
struct bwifi_sched_scan_req {
    bool start;                                          /* False - stop, True - start */
    char plans[BWIFI_SCHED_SCAN_PLANS_STRING_MAX_SIZE];  /* Plans string. Only valid when @start is true */
};

struct bwifi_connect_config_extra {
    uint8_t mfp;                    /* @ref BWIFI_MFP_OPTION_T enum */
    uint8_t sec_type;               /* @ref BWIFI_SEC_TYPE_T */
};

struct bwifi_network_config {
    uint8_t ssid[SSID_MAX_LEN];
    uint8_t ssid_len;
    uint8_t passwd[65];             /* Password for encrypted ssid, "all zero" for unencryped ssid */
    int8_t  wep_keyid;              /* WEP key index, [0-3] default val:0 */
    uint8_t hidden;                 /* 0 - normal, 1- treat as hidden ssid */
    uint8_t bssid[ETH_ALEN];        /* Bssid or "all zero" */
    BWIFI_MFP_OPTION_T mfp;         /* MFP capability option */
    BWIFI_SEC_TYPE_T sec_type;      /* Security type of network */
#ifdef IEEE8021X_SUPPORT
    BWIFI_EAP_TYPE_T eap_type;      /* Method of EAP */
    BWIFI_EAP_TYPE_T phase2_type;   /* Type of EAP phase 2 */
    char    identity[32 + 1];       /* EAP user identity */
#endif
};

struct bwifi_network_info {
    uint8_t ssid[SSID_MAX_LEN];
    uint8_t ssid_len;
    uint8_t bssid[ETH_ALEN]; /* bssid or "all zero" */
    int nid;
    /**
     * disabled - Whether this network is currently disabled
     *
     * 0 = this network can be used (default).
     * 1 = this network block is disabled (can be enabled through
     * ctrl_iface, e.g., with wpa_cli or wpa_gui).
     * 2 = this network block includes parameters for a persistent P2P
     * group (can be used with P2P ctrl_iface commands)
     */
    int disabled;
};

struct bwifi_quick_connect_config {
    struct bwifi_network_config config;
    uint8_t channel;
    uint32_t ip[3]; /* struct ip_info ip */
};

struct bwifi_p2p_connect_config {
    struct bwifi_network_config config;
    /* The channel which is scanned in priority
     * If P2P GO is not found, then scan all channels */
    uint8_t channel;
    bool is_6ghz;
};

struct bwifi_ap_info {
    uint8_t ssid[SSID_MAX_LEN];
    uint8_t ssid_len;
    uint8_t channel;
    uint8_t bandwidth;
    uint8_t hidden;
    BWIFI_SEC_TYPE_T security;
    char passwd[64];
    uint16_t bcn_int;
    uint8_t dtim;
    uint8_t adhoc_flags;
    bool is_6ghz;
};

struct bwifi_softap_config_extra {
    uint16_t bcn_int;
    uint8_t dtim;
    uint8_t adhoc_flags;
    bool is_6ghz;
};

/* NOTE: Remember to update both the enum and the LINKINFO_RETURN_ARG_LEN macro when adding
 *       new entries. */
typedef enum {
    ALLINFO = 0,        /* Return type: struct bwifi_station_linkinfo */
    TXSUCC,             /* Return type: uint32_t */
    TXFAIL,             /* Return type: uint32_t */
    TXRETRY,            /* Return type: uint32_t */
    RXSUCC,             /* Return type: uint32_t */
    RXLEAK,             /* Return type: uint32_t */
    TXBPS,              /* Return type: uint32_t */
    RXBPS,              /* Return type: uint32_t */
    RSSI,               /* Return type: int8_t */
    CHANNEL,            /* Return type: uint8_t */
    TXRATE,             /* Return type: struct bwifi_rate_cfg */
    RXRATE,             /* Return type: struct bwifi_rate_cfg */
    TXFAIL_STAT,        /* Return type: struct bwifi_tx_fail_stats */
    TXDELAY,            /* Return type: struct bwifi_tx_delay_stats */
    RATE_STAT,          /* Return type: struct bwifi_rate_stats */
    LINKINFO_MAX,
} LINKINFO_ID;

/* Get argument size in bytes matching the input ID, which must be of LINKINFO_ID enum type.
 * Now maximum return size is for ALLINFO case, which is 216 bytes. */
#define LINKINFO_RETURN_ARG_LEN(id) \
        ((id) == ALLINFO ? sizeof(struct bwifi_station_linkinfo) : \
         ((id) == TXSUCC || (id) == TXFAIL || (id) == TXRETRY || \
          (id) == RXSUCC || (id) == RXLEAK || (id) == TXBPS || \
          (id) == RXBPS) ? sizeof(uint32_t) : \
         ((id) == RSSI) ? sizeof(int8_t) : \
         ((id) == CHANNEL) ? sizeof(uint8_t) : \
         ((id) == TXRATE || (id) == RXRATE) ? sizeof(struct bwifi_rate_cfg) : \
         ((id) == TXFAIL_STAT) ? sizeof(struct bwifi_tx_fail_stats) : \
         ((id) == TXDELAY) ? sizeof(struct bwifi_tx_delay_stats) : \
         ((id) == RATE_STAT) ? sizeof(struct bwifi_rate_stats) : \
         0)

#define BWIFI_RATE_RATE_NUM        5

#define BWIFI_FT_NON_HT          0
#define BWIFI_FT_NON_HT_DUP_OFDM 1
#define BWIFI_FT_HT_MF           2
#define BWIFI_FT_HT_GF           3
#define BWIFI_FT_VHT             4
#define BWIFI_FT_HE_SU           5
#define BWIFI_FT_HE_MU           6
#define BWIFI_FT_HE_ER           7
#define BWIFI_FT_HE_TB           8

struct bwifi_rate_cfg {
    uint32_t ft   : 4;
    uint32_t bw   : 3;
    /*
     * legacy: 0~3: cck, 4~11: ofdm
     * mcs: 0~11
     */
    uint32_t mcs  : 7;
    /*
     * pre_type: 0: short pre_type, 1: long pre_type
     * short gi: 0: normal gi, 1: short gi
     * he gi: 0: type 0.8, 1: type 1.6, 2: type 3.2
     */
    uint32_t gi   : 2;
    uint32_t nss  : 3;
    uint32_t dcm  : 1;
};

struct bwifi_tx_fail_stats {
    uint32_t life_timeout_pkts;
    uint32_t over_retry_pkts;
    uint32_t drop_tx_pkts;
};

struct bwifi_tx_delay_stats {
    uint32_t cfm_delay;       /* The average delay time for TX data to reach driver and receive the cfm */
    uint32_t cca_busy_ratio;
    uint32_t ack_delay;       /* The average delay time for TX data to reach FW and receive the ack */
};

struct bwifi_tx_rate_stats {
    struct bwifi_rate_cfg r_cfg;
    uint32_t tx_mpdu;
    uint32_t attempts;
};

struct bwifi_rx_rate_stats {
    struct bwifi_rate_cfg r_cfg;
    uint32_t mpdu;
};

struct bwifi_rate_stats {
    bool enable;
    struct bwifi_tx_rate_stats tx_stats[BWIFI_RATE_RATE_NUM];
    struct bwifi_rx_rate_stats rx_stats[BWIFI_RATE_RATE_NUM];
    uint32_t tx_mpdu;
    uint32_t tx_attempts;
    uint32_t rx_mpdu;
};

struct bwifi_trans_stat {
    uint32_t tx_succ_cnt;
    uint32_t tx_fail_cnt;
    uint32_t tx_retry_cnt;
    uint32_t rx_cnt;
    uint32_t rx_leak;
    uint32_t txbps;          /* Tx throughput bit/s */
    uint32_t rxbps;          /* Rx throughput bit/s */
    uint64_t tx_bytes;
    uint64_t rx_bytes;
#if (WIFI_STACK_VER == 2)
    struct bwifi_tx_fail_stats tx_fail;
    struct bwifi_tx_delay_stats tx_delay;
    struct bwifi_rate_stats rate_stats;
#endif
};

struct bwifi_station_linkinfo {
    struct bwifi_trans_stat stat;
    int8_t rssi;
    uint8_t channel;
#if (WIFI_STACK_VER == 2)
    struct bwifi_rate_cfg tx_nego_max_rate;
    struct bwifi_rate_cfg tx_highest_throughput;
    struct bwifi_rate_cfg tx_highest_probability_rate;
    struct bwifi_rate_cfg rx_rate;
#else
    /* BIT 31: MCS_FLAG = 1, BTI 30: ShortGI ,BIT[29-26]: BW(0 20M,1 40M,2 80M,3 160M), BIT[25-0]: MCS index
     * BIT 31: MCS_FALG = 0, BIT[0-25] is b/g tx rate
     * */
    int tx_rate;
    /* [hw rate]:
     * MCS rate value:     [14-21]={MCS0,MCS1,MCS2,MCS3,MCS4,MCS5,MCS6,MCS7}
     * 11g/11a rate value: [6-13]={6M, 9M,12M 18M,24M,36M,48M,54M}
     * 11b rate value:     [0-3]={1M,2M,5.5M,11M}
     */
    /* BIT 31: MCS_FLAG = 1, BIT 30: ShortGI, BIT[29-26]: BW(0 20M,1 40M,2 80M,3 160M), BIT[14-0] is [hw rate]
     * BIT 31: MCS_FALG = 0, BIT[29-26]: BW(0 20M,1 40M,2 80M,3 160M), BIT[14-0] is [hw rate]
     * */
    int rx_rate;
#endif
};

enum wifi_config_item {
    WIFI_CONFIG_ITEM_WAPI_CERT_PRIVATE_KEY = 0, /**< WAPI own private key */
    WIFI_CONFIG_ITEM_WAPI_CERT_AS_CERT,         /**< WAPI AS certification */
    WIFI_CONFIG_ITEM_WAPI_CERT_ASUE_CERT,       /**< WAPI ASUE certification */
    WIFI_CONFIG_ITEM_MAX
};

struct bwifi_config_item {
    int nid;                            /**< network index */
    int item_index;                     /**< config item index */
    int val_len;                        /**< config item value length */
    uint8_t val[BWIFI_CONFIG_VAL_LEN];  /**< config item value */
};

struct bwifi_noa_config {
    uint8_t count;                 /**< Number of absence - 255 for continuous and 0 for halt */
    uint16_t interval;             /**< Absence interval (in ms) */
    uint16_t duration;             /**< Absence duration (in ms) */
    bool dyn_noa;                  /**< If NoA can be paused for traffic reason */
};

struct bwifi_twt_config {
    uint8_t flow_type;             /**< flow type (0: announced, 1: unannounced) */
    uint8_t flow_id;               /**< flow_id = <0..7> */
    uint8_t wake_dur_unit;         /**< Unit of TWT minimum wake duration (0:256us, 1:tu) */
    uint8_t min_wake_dur;          /**< Nominal minimum TWT wake duration */
    uint8_t wake_int_exp;          /**< TWT wake interval exponent */
    uint8_t wake_int_mantissa;     /**< TWT wake interval mantissa */
};

enum bwifi_epta_state {
    EPTA_STATE_WIFI_DISCONNECTED = 0,
    EPTA_STATE_WIFI_SCANNING,
    EPTA_STATE_WIFI_CONNECTING,
    EPTA_STATE_WIFI_CONNECTED,
    EPTA_STATE_WIFI_GOT_IP,
    EPTA_STATE_WIFI_TTS_START,
    EPTA_STATE_WIFI_TTS_END,
    EPTA_STATE_BT_INACTIVE,
    EPTA_STATE_BT_ACTIVE,
    EPTA_STATE_BT_A2DP,
    EPTA_STATE_BT_SCO,
    EPTA_STATE_NUM
};

enum bwifi_epta_state_notify {
    NOTIFY_BT_STATE_INACTIVE                  = 0,
    NOTIFY_BT_STATE_ACTIVE                    = 1,
    NOTIFY_BT_STATE_A2DP                      = 2,
    NOTIFY_BT_STATE_SCO                       = 3,
    NOTIFY_BT_STATE_MAX,
};


enum bwifi_sniffer_cmd {
    SNIFFER_CMD_START,
    SNIFFER_CMD_STOP,
    SNIFFER_CMD_SETFILTER,
    SNIFFER_CMD_SETCH
};

enum bwifi_low_power_state {
    WIFI_LOW_POWER_DISABLE,
    WIFI_LOW_POWER_ENABLE,
};

enum bwifi_dat_cmd_type {
    DATA_CMD_RF_POWER_CFG_SET_ONE_CHAN,
    DATA_CMD_RF_POWER_CFG_SET_TABLE,
    DATA_CMD_RF_POWER_CFG_GET_TABLE,
};

#ifdef ENABLE_FW_KEEP_ALIVE
/*
 * ip keep alive feature's parameters.
 * @proto 0 for udp and 1 for tcp;
 * @klv_vendor different number stands for different vendor's keepalive configuration;
 * @idx add(idx=15) a tcp/udp keep alive stream, or the idx number(idx= 0-7) when reconfig one;
 *      set payload_len to 0 and payload to NULL when deleting one stream.
 * @src_port local port;
 * @dst_port tcp server's listen port;
 * @src_ip local ip address;
 * @dst_ip tcp server's ip address;
 * @payload payload of the keep alive packet.
 * @payload_len length of the payload.
 */
struct ip_alive_param
{
    uint8_t klv_vendor;
    uint8_t idx;
    uint8_t period;
    uint8_t proto;
    uint16_t src_port;
    uint16_t dst_port;
    uint32_t src_ip;
    uint32_t dst_ip;
    uint16_t payload_len;
    uint8_t *payload;
    uint8_t *key;
    uint8_t *iv;
};
#endif

#ifdef __SET_MULTICAST_FILTER__
struct multicast_filter_param
{
    uint8_t mode;
    uint8_t addr[ETH_ALEN];
};
#endif

#ifdef __P2P_MODE_SUPPORT__
struct wifi_p2p_cmd {
    uint8_t  *cmd;
    int cmd_len;
    uint8_t  *rsp;
    int *rsp_len;
};
#endif

#define VENDOR_CMD_GET_INFO  (1<<15)
#define VENDOR_CMD_ID_MASK   0x7FFF

enum EXT_VENDOR_CMD {
    GET_NET_IF,
    SET_WIFI_EXT_CUSTOM_IE,
    DEL_WIFI_EXT_CUSTOM_IE,
    SET_TDD_STAION_P2P_DUR,
    SET_LMAC_LOG_LEVEL,
    SET_LMAC_LOG_MODE,
    SET_WIFI_DIAG_CMD,
    SET_WIFI_DBG_GPIO,
    SET_SCAN_PARAM_EXT,
    SET_VIF_INFO,
    GET_VIF_TSF_OFFSET,
    CHANGE_VIF_TYPE,
    GET_WIFI_MAC_CAPA,
    SOFTAP_ADD_ENTRY,
    SOFTAP_DEL_ENTRY,
    SWITCH_CHANNEL_BYPASS_CSA,
    SOFTAP_CHANGE_BEACONING,
    SOFTAP_TBTT_MOVE,
    SET_CSA_MODE,
    SET_NARROW_BW,
    SET_LISTEN_INTERVAL,
    SET_HW_BSSID,
    SET_WIFI_KEY,
    RADIO_MEASURE_EXTEND,
    SET_WIFI_SLEEP_MODE,
    SET_WIFI_USER_SLEEP,
    SET_WIFI_PD_SLEEP,
    GET_LOGIC_DBG_PARAM,
    SET_LOGIC_DBG_PARAM,
    TRIGGER_LMAC_CRASH,
    SET_MULTICAST_ACK,
    MIB2_DBG_CFG,
    WIFI_HARQ_ENABLE,
    WIFI_HARQ_SET,
    WIFI_HARQ_SEND,
    WIFI_FIX_POLICY_TABLE,
    WIFI_BSS_COLOR_PHY_CFG,
    WIFI_NAV_CFG,
    HW_ADAPT_CCA_REQ,
    SET_TSF_SW_UPDATE,
    WIFI_ACKINFO_REQ,
    SET_TXQ_PARAMS,
    WIFI_NAN_REQ,
    SET_HT_GF,
    SET_FREQ_SHIFT,
    NOA_ADVANCED_PS,
    SET_PHY_MISC_CONFIG,
    SET_MAC_MISC_CONFIG,
    READ_FW_MEM,
    WRITE_FW_MEM,
    GET_FW_SYS_STATS,
    DUMP_COEX_WIN_STATS,
    TWS_AUDIO_SWITCH,
    UPDATE_AGC_BIN,
    GET_LAST_BSS_INFO,
    GET_FW_HANG_INFO,
    SET_WAKEUP_REPORT,
    GET_CHAN_SURVEY,
    ADD_BA,
};

struct ext_vendor_cmd_info_hdr {
    /* Identifier of the extended vendor command, the highest bit represents whether this is a GET cmd */
    uint16_t cmd_id;
    /* Length of the command payload, excluding this hdr */
    size_t cmd_len;
    /* The value to set, command with simple argument does not need to extend the definition */
    uint32_t val;
};

enum phy_misc_config_ops {
    PHY_STF_12US,
    PHY_PREAMBLE_GAIN,
    PHY_PRECOMP_GAIN_FLATNESS_OFF,
    PHY_DUAL_ANTE,
    PHY_PEAK_SEARCH_NDL,
    PHY_LDPC_DEC_MAX_RUN_COUNT,
    PHY_LDPC_DEC_END_RUN_COUNT,
    PHY_LDPC_DEC_NO_MITE,
    PHY_UPDATE_AGC,
    PHY_BYPASS_CCA,
};

/**
 * mac_misc_config_ops - Sub-command types for SET_MAC_MISC_CONFIG
 *
 * MAC_BCN_TXQ_ENABLE: enable/disable beacon tx queue (host side only,
 *                     not notified to FW)
 * MAC_TX_LFT:         set the tx lifetime (tx_lft) value, forwarded to FW
 *                     via CUSTOM_ID_MAC_MISC_CONFIG
 */
enum mac_misc_config_ops {
    MAC_BCN_TXQ_ENABLE,
    MAC_TX_LFT,
};

struct set_wifi_ext_custom_ie {
    struct ext_vendor_cmd_info_hdr hdr;
    uint16_t trans_type;
    uint8_t ie_info_len;
    uint8_t ie_info[];
};

struct get_net_if {
    struct ext_vendor_cmd_info_hdr hdr;
    int type;
    struct netif *net_if;
};

struct set_station_p2p_dur {
    struct ext_vendor_cmd_info_hdr hdr;
    int sta_dur;
    int p2p_dur;
};

#define LMAC_MAC_MODULE_LEN     7
struct lmac_log_level {
    struct ext_vendor_cmd_info_hdr hdr;
    char module[LMAC_MAC_MODULE_LEN + 1];
    int level;
};

#define WIFI_DIAG_CMD_BUF_LEN     20
struct set_wifi_diag {
    struct ext_vendor_cmd_info_hdr hdr;
    char cmd_buf[WIFI_DIAG_CMD_BUF_LEN + 1];
};

#define WIFI_DBG_GPIO_MAX_CNT     32
struct set_wifi_gpio {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t enable;
    uint8_t gpio[WIFI_DBG_GPIO_MAX_CNT];
    int valid_cnt;
};

struct set_scan_param_ext {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t max_probes;
    uint32_t probe_interval_ms;
    uint32_t duration_ms;
};

struct set_lmac_vif_info {
    struct ext_vendor_cmd_info_hdr hdr;
    int vif_idx;
    size_t offset;
    size_t len;
    uint8_t value[];
};

struct get_lmac_vif_tsf_oft {
    struct ext_vendor_cmd_info_hdr hdr;
    int64_t offset;
};

#ifdef STA_HAS_P2P_CAPA
struct change_lmac_vif_type {
    struct ext_vendor_cmd_info_hdr hdr;
    int vif_idx;
    uint8_t vif_type;
};
#endif

struct bwifi_mac_config {
    uint8_t protocol_type;
    uint8_t band_width;
    uint8_t tx_mcs;
    uint8_t rx_mcs;
};

struct get_wifi_mac_capa {
    struct ext_vendor_cmd_info_hdr hdr;
    struct bwifi_mac_config mac_config;
};

struct bwifi_peer_info {
    uint8_t mac_addr[ETH_ALEN];
    uint8_t channel;
    uint8_t protocol_type;
    uint8_t band_width;
    uint8_t tx_mcs;
    uint8_t rx_mcs;
    uint8_t nss;
};

#define WIFI_MAX_CHAN_SWITCH_NUM         4
struct ch_switch_target {
    uint64_t target_tsf;
    uint8_t channel;
    uint8_t band_width;
    bool is_6ghz;
};

struct ch_switch_desc {
    uint64_t target_tsf;
    uint8_t band;
    uint8_t band_width;
    uint16_t freq;
    uint16_t center1_freq;
    uint16_t center2_freq;
};

struct wifi_adhoc_req {
    struct ext_vendor_cmd_info_hdr hdr;
    union {
        struct bwifi_peer_info peer_info;
        struct {
            uint8_t ch_cnt;
            struct ch_switch_target chs[WIFI_MAX_CHAN_SWITCH_NUM];
        } switch_channel;
        bool bcn_enable;
    };
};

#ifdef __AP_MODE__
struct softap_tbtt_move {
    struct ext_vendor_cmd_info_hdr hdr;
    int32_t offset;
};
#endif

enum bwifi_csa_mode {
    BEACON_CSA                      = 0,
    BEACON_CSA_WITHOUT_NOTIFY,      // AP not notify CSA ie in old bcn, just switch and update new bcn.
    ACTION_CSA_FOR_PROTECTION,
    ACTION_CSA_FOR_SWITCH,
    ACTION_CSA_FOR_SWITCH_IN_SCHEDULE,
    CSA_MODE_MAX,
} ;

struct set_csa_mode {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t csa_mode;
    uint32_t sched_time;             // us
};

struct narrow_bw_cfg {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t bw;
    uint8_t mode;
};

struct set_hw_bssid_cfg {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t hw_bssid[ETH_ALEN];
};

struct set_key_cfg {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t vif_type;
    uint8_t *mac;
    uint8_t cipher;
    uint8_t key_idx;
    uint8_t *key;
    size_t key_len;
    uint8_t *seq;
    size_t seq_len;
};

#ifdef __WIFI_RM_EXTEND__
enum radio_measure_type {
    RADIO_MEASURE_CCA_BUSY_DETECT = 0,
    RADIO_MEASURE_AFH_2G4 = 1,
    RADIO_MEASURE_AFH_5G = 2,
    RADIO_MEASURE_MAX,
};

/// Describing CCA detection flags
enum cca_detect_flag
{
    /// Switch the frequency shift state after CCA detection
    SWITCH_FREQ_SHIFT_STAT = (1<<0),
    /// Enable to detect RSSI during CCA detection
    RSSI_DETECT_ENABLE = (1<<1),
    /// Use fast channel switch during CCA detection
    FAST_FREQ_SWITCH_ENABLE = (1<<2),
};

/*
 * Max number of channels supported by the 5GHz band
 * [36,  40,  44,  48,  52,  56,  60,  64, 100, 104, 108, 112, 116, 120,
 *  124, 128, 132, 136, 140, 144, 149, 153, 157, 161, 165, 169, 173, 177]
 */
#define AFH_MAX_CHANNELS           28
#define AFH_MAX_5G_CHAN_IDX_MASK   ((1ULL << (AFH_MAX_CHANNELS)) - 1)
#define AFH_MAX_2G4_CHAN_IDX_MASK  0x1FFF
struct radio_measure_param {
    enum radio_measure_type rm_type;
    union {
        struct {
            uint8_t  channel;
            uint32_t detect_time;
            uint64_t start_tsf;
            uint32_t freq_hop;
            uint8_t  flags;
            bool     is_6ghz;
        } cca_busy_detect;
#ifdef __WIFI_RM_EXTEND_AFH__
        struct {
            uint64_t start_tsf;
            uint32_t detect_time;
            uint32_t selected_channel;  /* Target filter channel selected by the user */
            uint8_t diff_th;            /* Threshold of RSSI max-min difference in data preprocess */
            uint8_t max_acp;            /* Difference between channel RSSI and maximum RSSI in data preprocess */
            uint8_t beta;               /* Used to smooth the calculation of interference distribution */
            uint8_t target_ch_num;      /* Number of non-overlapp channels desired by the user for selecting */
            uint8_t mode;
            uint8_t detect_counter;
            uint8_t user_process_result;
            uint32_t detect_interval;
        } afh_detect;
#endif
    };
};

struct radio_measure_req {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t iftype;
    struct radio_measure_param param;
};

struct radio_measure_result
{
    enum radio_measure_type rm_type;
    union {
        struct {
            uint16_t freq;
            uint32_t cca_detect_us;
            uint32_t cca_busy_us;
            int32_t  average_rssi;
            float    rssi_linear;
            uint32_t req_recv_tsf;
            uint32_t detect_start_tsf;
            uint32_t detect_end_tsf;
        } cca_busy_ind;
#ifdef __WIFI_RM_EXTEND_AFH__
        struct {
            uint8_t ch_count;
            uint16_t ch_list[AFH_MAX_CHANNELS];
            int32_t avg_rssi[AFH_MAX_CHANNELS];
            int16_t smooth_rssi[AFH_MAX_CHANNELS];
        } afh_channel_ind;
#endif
    };
};
#endif /* __WIFI_RM_EXTEND__ */

/// Definitions of sleep_config_item
enum wifi_sleep_config_item
{
    WIFI_SLEEP_MEM_KEEP_ALIVE = 0,
    WIFI_SLEEP_OSC_KEEP_ALIVE,
    WIFI_SLEEP_LEVEL,
};

struct wifi_set_sleep_mode {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t sleep_config_item;
    uint8_t val;
};

struct wifi_user_sleep_cfg {
    struct ext_vendor_cmd_info_hdr hdr;
    bool sleep_en;
    bool fastctrl;
};

struct get_logic_dbg_cfg {
    struct ext_vendor_cmd_info_hdr hdr;
    bool start;
    uint8_t report_types;
};

struct set_logic_dbg_cfg {
    struct ext_vendor_cmd_info_hdr hdr;
    bool start;
    uint8_t report_types;
};

#ifdef WIFI_MULTICAST_ACK
struct bwifi_multicast_ack_cfg
{
    uint8_t multicast_ack_en;            // Ack enable, bit:0
    uint8_t multicast_ack_id;            // Ack id carry in the response ack frame, bit:0-3
    uint16_t multicast_ack_duration;     // Ack duration, to calculate which time to response ack
    uint16_t multicast_ack_sifs;         // Ack sifs, to calculate which time to response ack, unit in maccore clk
    uint16_t multicast_ack_bitmap;       // bitmap the multicast frame carry
    uint16_t multicast_ack_resp_ext;     // Ext ack response time out, bit:0-9
    uint8_t tx_fcs_magic_word_en;        // Tx magic word en, bit:0
    uint8_t rx_fcs_magic_word_en;        // Rx magic word en, bit:0
    uint32_t fcs_magic_word;             // Magic word
    uint32_t rc_rate_tb;                 // Fixed retry rate, each 8 bit group stand one rate step.
                                         // Step|3|2|1|0|, bit |7|6|5-4|3-0| ==> |he dcm|short gi|bw|MCS|
    uint8_t rc_retry_tb;                 // Fixed retry cnt, each 2 bit stand one rate step. Step|3|2|1|0|
    uint8_t rc_opt;                      // Rc_opt flag
    uint16_t eth_type;                   // Frame ethernet type to use multicast ack
    uint8_t protocol;                    // Rate type to fixed, 0-ht, 1-vht, 2-he
};

struct set_multicast_ack_cfg {
    struct ext_vendor_cmd_info_hdr hdr;
    struct bwifi_multicast_ack_cfg params;
};
#endif

struct mib2_dbg_cfg {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t cfg;
    uint32_t mib2_dbginfo[16];
};

#ifdef HARQ_MODE_SUPPORT
#define HARQ_RATE_NUM          4
struct wifi_harq_param {
    uint8_t sta_id;
    uint8_t bw;
    uint8_t rate_idx[HARQ_RATE_NUM];
    uint8_t send_cnt[HARQ_RATE_NUM];
    uint8_t type_flag;
    uint16_t type_tid;
    uint16_t type_ether;
};

struct wifi_harq_cfg {
    struct ext_vendor_cmd_info_hdr hdr;
    struct wifi_harq_param param;
};

struct wifi_harq_enable_req {
    uint8_t harq_en;
    uint8_t harq_use_lsig;
};

struct bwifi_harq_enable_req {
    struct ext_vendor_cmd_info_hdr hdr;
    struct wifi_harq_enable_req en_cfg;
};
#endif

struct mm_bss_color_phy_cfg_req {
    uint32_t cfg0;    // cfg0
    uint32_t cfg1;    // cfg1
    uint32_t cfg2;    // cfg2
};

struct bwifi_bss_color_phy_cfg_req {
    struct ext_vendor_cmd_info_hdr hdr;
    struct mm_bss_color_phy_cfg_req cfg;
};

struct mm_fix_policy_table_req {
    uint8_t enable;               // fix_policy_table enable
    uint32_t policy_table_ptr;    // fix_policy_table pointer
};

struct bwifi_fix_policy_table_req {
    struct ext_vendor_cmd_info_hdr hdr;
    struct mm_fix_policy_table_req cfg;
};

struct mm_nav_cfg_req {
    uint32_t nav_cfg_dr;
    uint32_t nav_cfg_offset;
    uint32_t nav_cfg_offset_max;
};

struct bwifi_nav_cfg_req {
    struct ext_vendor_cmd_info_hdr hdr;
    struct mm_nav_cfg_req cfg;
};

#ifdef WIFI_HW_ADAPTIVE_CCA
enum {
    HW_ADAPT_CCA_ENABLE,
    HW_ADAPT_CCA_CONFIG,
};

struct hw_adaptive_cca_params {
    uint8_t test_mode_cca_thd;
    uint32_t enter_test_mode_thd;
    uint32_t exit_test_mode_thd;
    uint32_t mac_record_cnt_limit;
    uint32_t rx_else_cnt_enter;
    uint32_t rx_else_cnt_exit;
    uint32_t noise_exit_cnt;
    uint32_t noise_enter_cnt;
    uint32_t noise_percentage_enter;
    uint32_t noise_percentage_exit;
};

struct hw_adaptive_cca_opt {
    union {
        uint8_t enable;
        struct hw_adaptive_cca_params params;
    };
};

struct hw_adaptive_cca_req {
    struct ext_vendor_cmd_info_hdr hdr;
    struct hw_adaptive_cca_opt opt;
};
#endif

struct txq_params_set_req {
    struct ext_vendor_cmd_info_hdr hdr;
    uint8_t iftype;
    uint16_t ac;
    uint16_t txop;
    uint16_t cwmin;
    uint16_t cwmax;
    uint8_t aifs;
};

struct noa_advanced_ps_req {
    struct ext_vendor_cmd_info_hdr hdr;
    union noa_advanced_ps_param {
        int32_t abs_oft;
    } param;
};

/* End of ext vendor command struct defines */

#define WIFI_CUSTOM_IE_TRANS_BEACON         1
#define WIFI_CUSTOM_IE_TRANS_PROBE_REQ      2
#define WIFI_CUSTOM_IE_TRANS_PROBE_RSP      4
#define WIFI_CUSTOM_IE_TRANS_ASSOC_REQ      8

#define WIFI_CUSTOM_IE_INFO_MAX_LEN         255

#ifdef IEEE8021X_SUPPORT
struct bwifi_eap_config {
    uint32_t client_cert_addr;
    uint32_t client_cert_len;
    uint32_t private_key_addr;
    uint32_t private_key_len;
};
#endif

/**
 * bwifi_csi_cap_req
 * @bw: bit0 is 20M, bit1 is 40M, bit2 is 80M
 * @fmt: bit0 is ht, bit1 is vht, bit2 is he_su,bit3 is he_mu,bit4 is he_er,bit5 is he_tb,
 * @stbc: Space-Time Block Coding, 1 is need to capture
 * @mac_match: mac address match, 1 is need to match our mac
 * @lsig_len_min;
 * @lsig_len_max;
 * @mode: status done indication way: 0 is intrrupt, 1 is loop;
 * @fcs_match: FCS match: 0 is fcsfail, 1 is fcsok, 2 is fcs bypass;
 * @addr2_match: Addr2 match;
 * @pkt_match;
 * @type_match;
 * @subtype_match;
 * @only1_match, 1 is only addr1_match, 0 is all match including addr1_match, type_match, subtype_match, bw etc;
 * @group_mask: bit0 - group0, bit1 - group1, bit2 - group2, bit3 - group3;
 * @fctl_cfg[4]: fctl, same as type and subtype, of group 0/1/2/3;
 * @addr2: mac_addr2;
 */
struct bwifi_csi_cap_req {
    uint8_t bw;
    uint8_t fmt;
    uint8_t stbc;
    uint8_t mac_match;
    uint16_t lsig_len_min;
    uint16_t lsig_len_max;
    uint8_t csi_sniff;
    uint8_t mode;
#if (CHIP_WIFI_CSICAP_VER == 4)
    union {
        uint8_t match_value;
        struct {
            uint8_t fcs_match : 2;
            uint8_t addr2_match : 1;
            uint8_t pkt_match : 1;
            uint8_t type_match : 1;
            uint8_t subtype_match : 1;
            uint8_t only1_match : 1;
            uint8_t resv1 : 1;
        };
    };
    uint8_t group_mask;
    union {
        uint32_t fctl_value;
        uint8_t fctl_cfg[4];
    };
    uint8_t addr2[ETH_ALEN];
#endif
};

enum WIFI_BT_COEX_CMD {
    COEX_EPTA_STAT_NOTIFY = 0,
    COEX_EPTA_CONFIG,
    COEX_TEST,
    COEX_FEAT_FLAG_SET,
    COEX_SET_WIFI_PRI_MAP,
};

struct coex_cmd_param {
    uint8_t id;
    uint32_t *value;
    uint8_t len;
};

#ifdef WIFI_BT_COEX_SUPPORT
enum bwifi_coex_mode_type {
    BWIFI_COEX_MODE_BLOCKBT = 0,
    BWIFI_COEX_MODE_UNBLOCKBT,
    BWIFI_COEX_MODE_FDD,
    BWIFI_COEX_MODE_INVALID,
    BWIFI_COEX_MODE_MAX = BWIFI_COEX_MODE_INVALID,
};

struct bwifi_transq_cnt_stats {
    uint32_t succ;
    uint32_t fail;
};

struct bwifi_coex_stats_info {
    uint32_t total_time;
    uint8_t mode_prop[BWIFI_COEX_MODE_MAX];
    struct bwifi_transq_cnt_stats transq_stats;
};

struct bwifi_coex_stats {
    /* Coex BT status */
    uint32_t bt_state;
    /* Coex wifi duration */
    uint32_t wifi_dur;
    /* Coex BT duration */
    uint32_t bt_dur;
    /* Coex statistics information */
    struct bwifi_coex_stats_info stats_info;
};
#endif /* WIFI_BT_COEX_SUPPORT */

struct bwifi_latency {
    uint32_t max;           /* maximum latency */
    uint32_t min;           /* minimum latency */
    uint32_t avg;           /* average latency */
};

enum bwifi_mon_frame_type {
    BWIFI_MON_FRAME_NULL_ABSENCE = 0,
    BWIFI_MON_FRAME_NULL_PRESENCE,
    BWIFI_MON_FRAME_CTS2SELF,
    BWIFI_MON_FRAME_CFEND,

    BWIFI_MON_FRAME_MAX,
};

#ifdef WIFI_NETBUF_PREALLOC
/* RX buffer location information
   This structure is consistent with rwnx_rxbuf_loc_info structure */
struct bwifi_rxbuf_loc_info {
    uint32_t free_cnt;  /* The count of free buffer */
    uint32_t fw_cnt;    /* The count of buffer in FW */
    uint32_t tcpip_cnt; /* The count of buffer in TCPIP */
};
#endif

struct bwifi_mon_frame_stats {
    uint32_t succ_cnt;
    uint32_t fail_cnt;
};

struct bwifi_tp_dbg_stats {
#ifdef WIFI_BT_COEX_SUPPORT
    struct bwifi_coex_stats coex_stats;     /* coex statistics */
#endif
    struct bwifi_latency rx_proc_latency; /* latency statistics for rx process */
    struct bwifi_latency irq_latency;     /* latency statistics for rwnx irq task irq process */
    uint32_t rxbuf_unavail;               /* count of rxbuf being unavailable */
#ifdef WIFI_NETBUF_PREALLOC
    struct bwifi_rxbuf_loc_info rxbuf_loc_info; /* Rx buffer location information */
#endif
    struct bwifi_mon_frame_stats mon_frame[BWIFI_MON_FRAME_MAX]; /* monitor frame sending status */
};

struct bwifi_fw_sys_stats {
    /* Time spent in CPU sleep since last reset of the system statistics */
    uint32_t cpu_sleep_time;
    /* Time spent in DOZE since last reset of the system statistics */
    uint32_t doze_time;
    /* Total time spent since last reset of the system statistics */
    uint32_t stats_time;
};

/* Structure containing the statistics of beacon receiving status per VIF */
struct bwifi_iftype_bcn_stats {
    /* The count of TBTTs after connected */
    uint32_t tbtt_cnt;
    /* The count of successfully received beacons */
    uint32_t recv_bcn_cnt;
    /* The count of TIM checking in Low Power mode */
    uint32_t tim_check_cnt;
    /* The count of TIM indicating BC/MC traffic */
    uint32_t tim_set_bcmc_cnt;
    /* The count of TIM indicating Unicast traffic */
    uint32_t tim_set_uc_cnt;
    /* The beacon interval */
    uint32_t bcn_int;
};

struct bwifi_fw_bcn_stats {
    /* Interface typs mask with valid Beacon statistics data */
    uint8_t valid_iftypes;
    /* Per-VIF Beacon Statistics */
    struct bwifi_iftype_bcn_stats iftype_bcn[WIFI_IF_MAX];
};

struct bwifi_lp_dbg_info {
    /* System doze information */
    struct bwifi_fw_sys_stats sys_stats;
    /* Beacon statistics information */
    struct bwifi_fw_bcn_stats bcn_stats;
};

/* Upper bound of survey entries per request; must be >= 42 (2.4G 14 + 5G 28).
 * Over-limit @max_cnt: sender (`bwifi_get_chan_survey`) rejects, receiver clamps. */
#define BWIFI_SURVEY_MAX_CNT  (42)
/* Peer constants (BES_SURVEY_MAX_CNT, BES_IWPRIV_SURVEY_MAX_CNT) are also 42;
 * they live in other repos and cannot be #included here. Keep them in sync. */

/* Channel survey for one channel, packed into a single uint32_t bitfield so the
 * vendor payload fits the normal rpmsg buffer. When crossing cores both sides
 * must use the same bit layout. Only fully-validated channels (active+busy both
 * available) are reported; the 12-bit ms fields saturate at 4095, so consumers
 * should tolerate busy == active == 4095.
 */
struct bwifi_chan_survey_info {
    uint32_t channel           : 8;
    uint32_t chan_time_ms      : 12;
    uint32_t chan_time_busy_ms : 12;
};

/* Channel survey vendor payload (cmd_id = GET_CHAN_SURVEY | GET_INFO).  Driver fills
 * at most @max_cnt entries and reports the actual count via @out_cnt.  The
 * receiving side must not trust @max_cnt: validate hdr->cmd_len (sizes exclude
 * the ext_vendor_cmd_info_hdr) before filling survey[], or a cross-core overrun
 * is possible. sizeof()/offsetof() on the trailing flexible array are equivalent,
 * which is why it must not be nested in another struct.
 */
struct bwifi_chan_survey_req {
    struct ext_vendor_cmd_info_hdr hdr;
    int32_t max_cnt;                    /* in:  capacity of survey[] (entries) */
    int32_t out_cnt;                    /* out: actual entries filled */
    struct bwifi_chan_survey_info survey[];  /* @max_cnt entries, caller-allocated */
};

struct get_fw_sys_stats {
    struct ext_vendor_cmd_info_hdr hdr;
    struct bwifi_fw_sys_stats stats;
};

struct fw_mem_access {
    struct ext_vendor_cmd_info_hdr hdr;
    uint32_t addr;
    uint32_t value;
};

#ifdef WIFI_ACKINFO
enum {
    ACKINFO_ENABLE,
    ACKINFO_SET,
};

struct ackinfo_opt {
    uint8_t mode;
    uint32_t ackinfo;
};

struct ackinfo_req {
    struct ext_vendor_cmd_info_hdr hdr;
    struct ackinfo_opt opt;
};
#endif

#ifdef WIFI_NAN_SUPPORT
#define BIT_MAP_MAX_BYTES 64
enum {
    NAN_ENABLE,
    NAN_DW_SET,
    NAN_CLUSTER_SET,
    NAN_ROLE_SET,
    NAN_FRAME_SEND,
    NAN_ABS_MODE,
    NAN_FAW_SET,
    NAN_S3_SET,
    NAN_ULW_SET,
    NAN_NDL_SET,
    NAN_NDC_SET,
    NAN_PS_ENABLE,
};

/// Operating Channel
struct mac_chan
{
    /// Band (@ref mac_chan_band)
    uint8_t band;
    /// Channel type (@ref mac_chan_bandwidth)
    uint8_t type;
    /// Frequency for Primary 20MHz channel (in MHz)
    uint16_t prim20_freq;
    /// Frequency center of the contiguous channel or center of Primary 80+80 (in MHz)
    uint16_t center1_freq;
    /// Frequency center of the non-contiguous secondary 80+80 (in MHz)
    uint16_t center2_freq;
    /// Max transmit power allowed on this channel (dBm)
    int8_t tx_power;
    /// Additional information (@ref mac_chan_flags)
    uint8_t flags;
};

struct nan_faw_info
{
    uint8_t map_id;
    // bit map ctrl
    uint8_t bit_duration;
    uint8_t bit_period;
    uint16_t start_offset;
    // bit map
    uint8_t bitmap_length;
    uint8_t bitmap[BIT_MAP_MAX_BYTES];
    // chan entry
    struct mac_chan chan;
    uint8_t entry_id;
};

struct nan_s3_info
{
    uint8_t map_id;
    // S3 number used by one FAW
    uint8_t s3_count;
    uint8_t s3_id;
    // bit map ctrl
    uint8_t bit_duration;
    uint8_t bit_period;
    uint8_t start_offset;
    // bit map
    uint8_t bitmap_length;
    uint8_t bitmap[BIT_MAP_MAX_BYTES];
};

struct nan_ulw_info {
    // time map
    uint32_t start_tsf;
    uint32_t duration_us;
    uint32_t period_us;
    uint8_t count_down;
    // ULW Overwrite
    uint8_t schedule_id;
    uint8_t overwrite_all;
    uint8_t map_id;
    // chan entry
    uint8_t chan;
    uint8_t chan_avail;
};

struct nan_opt {
    uint8_t enable;
    int vif_idx;
    uint16_t pre_time;
    uint16_t duration;
    uint16_t interval;
    uint16_t cluster_id[ETH_ALEN/2];
    uint8_t hop_count;
    uint16_t anchor_mac[ETH_ALEN/2];
    uint8_t role;
    BWIFI_INTF_TYPE_T vif_type;
    uint8_t channel;
    uint8_t *value;
    uint8_t len;
    uint8_t frame_type;
    uint8_t abs_ac;
    uint32_t abs_duration;

    union {
        /// FAW schedule params
        struct nan_faw_info faw_info;
        /// Sub Slot schedule params
        struct nan_s3_info s3_info;
        /// Unaligned schedule params
        struct nan_ulw_info ulw_info;
    };

    uint8_t sta_addr[ETH_ALEN];
};

struct wifi_nan_req {
    struct ext_vendor_cmd_info_hdr hdr;
    struct nan_opt opt;
};

#include "wifi_nan/bwifi_nan_types.h"
#endif

#ifdef WIFI_BIGDATA_COLLECT
struct bwifi_bss_bigdata {
    uint8_t  oui[3];                 /* Remote device address OUI (3 bytes) */
    uint8_t  roam_cnt;               /* Roaming count before disconnect */
    uint8_t  akm;                    /* AKM roaming method (0=None..5=SAE-FT) */
    uint8_t  wifi_proto;             /* 802.11 mode (0=11b..6=11be) */
    uint8_t  antenna;                /* Antenna mode (0=SISO..6=16x16) */
    uint8_t  mu_mimo;                /* MU-MIMO support (0 or 1) */
    uint8_t  kvr_mode;               /* 11K/V/R bitmask (bit0=11K, bit1=11V, bit2=11R) */
    uint8_t  passpoint;              /* PassPoint version (0=None, 1=v1.0, 2=v2.0) */
    uint8_t  country[3];             /* Country code (2 ASCII letters + NUL) parsed from beacon Country IE */
    uint32_t kvie;                   /* KVIE bitmask */
    uint8_t  channel;                /* Channel number */
    uint8_t  bw;                     /* Bandwidth in MHz */
    int8_t   rssi;                   /* RSSI in dBm */
    int8_t   snr;                    /* SNR in dB */
    int8_t   noise;                  /* Noise level in dBm */
    uint32_t data_rate;              /* Wi-Fi data rate in Mbps */
};

struct get_last_bss_info_req {
    struct ext_vendor_cmd_info_hdr hdr;
    struct bwifi_bss_bigdata info;
};
#endif

/* ===========================================================================
 * Wi-Fi FW hang diagnostics data structures
 * ===========================================================================
 *
 * These types mirror the rwnx-side hang context (rwnx_hang.h) and are used to
 * carry a captured FW hang/crash snapshot up to the host via the
 * bwifi_get_fw_hang_info().
 * ===========================================================================
 */
#ifdef WIFI_DIAG
/* Hang type flags indicating the cause of a WiFi hang event.
 * CMD_TIMEOUT may be set together with one crash flag when a timeout is followed by a fault.
 */
#define WIFI_FW_CMD_TIMEOUT      (1 << 0)
#define WIFI_FW_ASSERT           (1 << 1)
#define WIFI_FW_FAULT            (1 << 2)
#define WIFI_FW_MEM_LEAK         (1 << 3)

#define WIFI_FW_VER_INFO_MAX     12
#define WIFI_FW_FAULT_REG_NUM    32
#define WIFI_FW_BACKTRACE_NUM    20
#define WIFI_FW_MEM_RECORD_NUM   32
#define WIFI_FW_CTXT_RECORD_NUM  10

/* Memory allocation record kept by the FW for memory leak diagnosis */
struct wifi_fw_mem_record {
    uint64_t time;
    uint32_t size;
    uint32_t caller;
    uint32_t addr;
    uint16_t msg_id;
};

/* FW memory leak information */
struct wifi_fw_mem_leak_info {
    uint32_t total_malloc_size;
    uint16_t free_record_num;
    uint16_t used_record_num;
    struct wifi_fw_mem_record last_alloc_req;
    struct wifi_fw_mem_record alloc_record[WIFI_FW_MEM_RECORD_NUM];
};

/* FW exception/fault register dump */
struct wifi_fw_exception_info {
    uint32_t ID;
    uint32_t CPU_ID;
    uint32_t REGS;
    uint32_t MSP;
    uint32_t PSP;
    uint8_t  PRIMASK;
    uint8_t  FAULTMASK;
    uint8_t  BASEPRI;
    uint8_t  CONTROL;
    uint32_t ICSR;
    uint32_t AIRCR;
    uint32_t SCR;
    uint32_t CCR;
    uint32_t SHCSR;
    uint32_t CFSR;
    uint32_t HFSR;
    uint32_t AFSR;
    uint32_t DFSR;
    uint32_t MMFAR;
    uint32_t BFAR;
    uint32_t MSPLIM;
    uint32_t PSPLIM;
};

/* FW assert information */
struct wifi_fw_assert_info {
    uint32_t ID;
    uint32_t CPU_ID;
    const char *FILE;
    const char *FUNC;
    uint32_t LINE;
    const char *FMT;
    uint32_t R[15];
#ifndef __ARM_ARCH_ISA_ARM
    uint32_t MSP;
    uint32_t PSP;
    uint32_t CONTROL;
#ifdef __ARM_ARCH_8M_MAIN__
    uint32_t MSPLIM;
    uint32_t PSPLIM;
#endif
#endif
};

/* FW command timeout context saved per timeout occurrence */
struct wifi_fw_ctxt_info {
    /* FW PC register value */
    uint32_t pc;
    /* FW LR register value */
    uint32_t lr;
    /* FW SP register value */
    uint32_t sp;
};

#ifdef WIFI_COMPRESS_TRACE_SUPPORT
/* Crash payload union.
 * The active member is selected by hang_type: assert / exception / mem_leak.
 * Mirrors union rwnx_fw_crash_info in rwnx_hang.h.
 */
union wifi_fw_crash_info {
    struct {
        struct wifi_fw_assert_info info;
        uint32_t backtrace[WIFI_FW_BACKTRACE_NUM];
    } assert;
    struct {
        struct wifi_fw_exception_info info;
        uint32_t regs[WIFI_FW_FAULT_REG_NUM];
        uint32_t backtrace[WIFI_FW_BACKTRACE_NUM];
    } exception;
    struct wifi_fw_mem_leak_info mem_leak;
};
#endif

/**
 * WiFi hang information
 *
 * Information about a Wi-Fi hang event collected from the FW.
 * The content of the union is selected by hang_type:
 *   - WIFI_FW_ASSERT:      assert
 *   - WIFI_FW_FAULT:       exception
 *   - WIFI_FW_MEM_LEAK:    mem_leak
 */
struct bwifi_fw_hang_info {
    char fw_ver[WIFI_FW_VER_INFO_MAX];
    uint32_t hang_type;
    struct wifi_fw_ctxt_info fw_ctxt[WIFI_FW_CTXT_RECORD_NUM];
#ifdef WIFI_COMPRESS_TRACE_SUPPORT
    union wifi_fw_crash_info lmac_crash;
#endif
};

struct wifi_fw_info_req {
    struct ext_vendor_cmd_info_hdr hdr;
    struct bwifi_fw_hang_info info;
};
#endif

struct set_add_ba_req {
    struct ext_vendor_cmd_info_hdr hdr;
    /* VIF type, @ref BWIFI_INTF_TYPE_T (WIFI_IF_STATION/WIFI_IF_SOFTAP/...) */
    int vif_type;
    /* Peer station MAC address */
    uint8_t mac_addr[ETH_ALEN];
    /* TID for which the BA agreement is added */
    uint8_t tid;
};

struct bwifi_rx_info {
    int8_t   rssi_20;
    int8_t   snr;
    int8_t   evm;
    int8_t   rssi_leg;
    int8_t   rssi_40;
    uint32_t tsf_low;
    uint32_t tsf_high;
    uint16_t length;
    uint16_t seq;
    uint8_t  tid;
    uint8_t  reserved;
    uint8_t  mac_src[ETH_ALEN];
    int32_t  tsf_diff;
};

struct bwifi_tx_done_info{
    uint32_t tx_retry_cnt;
    uint32_t tx_acked_bitmap;
    uint64_t tx_comp_timestamp;
    uint32_t ack_info;
    uint32_t fhss_tx_comp_time[ADHOC_MAX_FHSS_TX_CNT];
};

/**
 * bwifi_beacon_pre_finish_req
 * @enable: 0 is disable, 1 is enable
 * @mode: beacon pre-finish intr mode: 1 is nodtim_beacon_lp_en, 2 is dtim_beacon_lp_en
 * @vif_idx: vif_idx
 * @pretbtt_margin: pretbtt margin
 */
struct bwifi_beacon_pre_finish_req
{
    uint8_t enable;
    uint8_t mode;
    uint8_t vif_idx;
    uint8_t reserved;
    uint32_t pretbtt_margin;
};

/* Wi-Fi management frame subtypes for subscription by user layer.
 * The value comes from the subtype field of the frame control field defined
 * for a 802.11 management frame.
 *
 * Wrap enum values with BIT() on subscription, multiple types can be OR-ed.
 * e.g. BIT(WIFI_MGMT_STYPE_BEACON) | BIT(WIFI_MGMT_STYPE_ACTION). Use 0xFFFF
 * to subscribe all frame types. */
enum wifi_mgmt_stype {
    WIFI_MGMT_STYPE_ASSOCREQ = 0,
    WIFI_MGMT_STYPE_ASSOCRSP = 1,
    WIFI_MGMT_STYPE_REASSOCREQ = 2,
    WIFI_MGMT_STYPE_REASSOCRSP = 3,
    WIFI_MGMT_STYPE_PROBEREQ = 4,
    WIFI_MGMT_STYPE_PROBERSP = 5,
    WIFI_MGMT_STYPE_BEACON = 8,
    WIFI_MGMT_STYPE_ATIM = 9,
    WIFI_MGMT_STYPE_DISASSOC = 10,
    WIFI_MGMT_STYPE_AUTH = 11,
    WIFI_MGMT_STYPE_DEAUTH = 12,
    WIFI_MGMT_STYPE_ACTION = 13,
};

/**
  * wifi management frame recv handler.
  *
  * @frame: wifi management frame include mac header.
  * @length: the length of wifi management frame.
  * @param: custom param.
  */
typedef void (*wifi_mgmt_recv_handler)(uint8_t *frame, int length, void *param);

/**
  * The Wi-Fi tcpip input handler.
  *
  * The example: if tcpip is lwip, set ethernetif_input func.
  *
  * @param uint16_t devnum , 0 is station, 1 is softap.
  * @param void *buf, rx pkt data buf.
  * @param int size, the length of param buf.
  * @return null
  */
typedef void (*eth_input_handler)(uint8_t devnum, void *buf, int size);

#ifdef __SNIFFER_MODE__
/**
  * The Wi-Fi sniffer recv handler.
  *
  * The example: if wifi is sniffer mode, set bes_sniffer_rx_handler func.
  *
  * @param uint8 *data, rx pkt data buf.
  * @param uint32 length, the length of param buf.
  * @param int signal, the pkt rssi.
  * @return null
  */
typedef void (*sniffer_recv_handler)(const uint8_t *data, uint32_t length, int signal);
#endif

#ifdef CSI_REPORT
/**
  * The Wi-Fi csi recv handler.
  *
  * The example: if wifi is test debug mode, set csi_recv_handler func.
  *
  * @param const void *buf, rx csi data buf.
  * @param uint32_t size, the length of param buf.
  * @param uint8_t isStbc, stbc.
  * @return null
  */
typedef void (*csi_recv_handler)(const void *buf, uint32_t size, uint8_t isStbc);
#endif

/**
  * The Wi-Fi event handler.
  *
  * No complex operations are allowed in callback.
  * If users want to execute any complex operations, please post message to another task instead.
  *
  * @param BWIFI_SYSTEM_EVENT_T *event : WiFi event
  *
  * @return null
  */
typedef int (*evt_recv_handler)(BWIFI_SYSTEM_EVENT_T *event);


#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
/**
 * The spurious frame recv handler.
 *
 * @param buf the pointer to the frame payload
 * @param size the length of the frame payload
 * @param params the rx_info params
 *
 * @return null
 */
typedef void (*spurious_frame_recv_handler)(void *buf, uint16_t size, struct bwifi_rx_info *params);
#endif

/**
 * The radar detected info recv handler.
 *
 * @param freq the channel frequency that detected the radar.
 *
 * @return null
 */
typedef void (*radar_detected_info_recv_handler)(uint16_t freq);

#ifdef __WIFI_RM_EXTEND__
/**
* The radio measure result receive handler.
*
* @param param radio measurement result parmas.
*
* @return null
*/
typedef void (*wifi_rm_result_recv_handler)(struct radio_measure_result *param);
#endif

/**
 * The bcn_q_tx_done handler.
 *
 * @param wifi bcn q tx done params
 *
 * @return null
 */
typedef void (*wifi_mac_bcn_q_tx_done_handler)(struct bwifi_tx_done_info *param);

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
/**
  * wifi tx data frame ack handler.
  *
  * @param: tx_data_frame_ack contains the items to be fed back.
  *
  * @return null
  */
typedef void (*wifi_tx_data_frame_ack_handler)(void *param);
#endif

#ifdef WIFI_TX_PKTLOSS_IND
/**
  * wifi tx pktloss info handler.
  *
  * @vif_idx: vif index
  * @addr: mac address buffer
  * @tx_cont_fail_pkts: continuous number of MSDUs and MMPDUs sent to this STA but not received
  *                     corresponding ACK frames
  *
  * @return null
  */
typedef void (*wifi_tx_pktloss_info_handler)(uint8_t vif_idx, uint8_t *addr, uint32_t tx_cont_fail_pkts);
#endif

struct bwifi_hal_ops {
    /* wifi power status 0 - power on, 1 - power off */
    int power_status;

    /**
     * add_network - add network config to wifi stack
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @config: bwifi_network_config
     *
     * Returns: the allocated network id, or negative on failure
     */
    int (*add_network)(uint8_t iftype, struct bwifi_network_config *config);

    /**
     * modify_network - modify network config
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @item: bwifi_config_item contains the network id and modify item
     *
     * Returns: 0 - success, other - failure
     */
    int (*modify_network)(uint8_t iftype, struct bwifi_config_item *item);

    /**
     * get_networks - get network configs from wifi stack
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @network: bwifi_network_info array to store the fetched configs
     * @count: Maximum items to fetch, set to 0 for getting
     *         the number of network configs saved in wifi stack.
     *
     * Returns: the number of fetched networks on success, negative on failure
     */
    int (*get_networks)(uint8_t iftype, struct bwifi_network_info *network, int count);

    /**
     * del_network - delete a specific network config
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @config: bwifi_network_config
     *
     * Returns: 0 - success, other - failure
     */
    int (*del_network)(uint8_t iftype, struct bwifi_network_config *config);

    /**
     * enable_network - enable a specific network, or -1 for all networks
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @nid: network id
     *
     * Returns: 0 - success, other - failure
     */
    int (*enable_network)(uint8_t iftype, int nid);

    /**
     * disable_network - disable a specific network, or -1 for all networks
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @nid: network id
     *
     * Returns: 0 - success, other - failure
     */
    int (*disable_network)(uint8_t iftype, int nid);

    /**
     * scan - start to scan
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     *
     * Returns: 0 - success, other - failure
     */
    int (*start_scan)(uint8_t iftype);

    /**
     * config_scan - config specific scan
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @scan_config: scan config
     *
     * Returns: 0 - success, other - failure
     */
    int (*config_scan)(uint8_t iftype, struct bwifi_scan_config *scan_config);

    /**
     * abort_scan - cancel the ongoing scan
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * Returns: 0 - success, other - failure
     */
    int (*abort_scan)(uint8_t iftype);

    /**
     * get_scan_result - get scan results
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @result: bwifi_bss_info array to store the scan results
     * @count: max items to fetch
     *
     * Returns: the number of scanned bss
     */
    int (*get_scan_result)(uint8_t iftype, struct bwifi_bss_info *result, int count);

    /**
     * flush_scan_result - flush all scan results
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     *
     * Returns: 0 - success, other - failure
     */
    int (*flush_scan_result)(uint8_t iftype);

#ifdef WIFI_SCHED_SCAN
    /**
     * set_sched_scan - set sched scan plans and start or stop PNO
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @start: False - stop, True - start
     * @plans: NUL-terminated plans string "<interval>[:<iterations>] ..."
     *         (in seconds, the last plan loops forever), at most
     *         BWIFI_SCHED_SCAN_PLANS_STRING_MAX_SIZE - 1 characters.
     *         Must be non-empty when @start is true, ignored when
     *         @start is false.
     *
     * Returns: 0 - success, other - failure
     */
    int (*set_sched_scan)(uint8_t iftype, bool start, const char *plans);
#endif /* WIFI_SCHED_SCAN */

    /**
     * connect - start to connect
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     *
     * Returns: 0 - no suitable network found, 1 - connect success, other - connect fail
     */
    int (*start_connect)(uint8_t iftype);

    /**
     * wps_bss_find - find wps enabled bss
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @bss: bwifi_bss_info
     *
     * Returns: 0 - success, other - failure
     */
    int (*wps_bss_find)(uint8_t iftype, struct bwifi_bss_info * bss);

    /**
     * wps_connect - start wps connection
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @bssid: specific bssid to connect
     *
     * Returns: 0 - success, other - failure
     */
    int (*wps_connect)(uint8_t iftype, uint8_t *bssid);

    /**
     * disconnect - disconnect current connection
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     *
     * Returns: 0 - success, other - failure
     */
    int (*disconnect)(uint8_t iftype);

    /**
     * get_current_ssid - get the ssid of current connection
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @ssid: ssid buffer, 32 bytes data
     * @ssid_len: returned ssid length
     * Returns: 0 - success, other - failure
     */
    int (*get_current_ssid)(uint8_t iftype, uint8_t *ssid, uint8_t *ssid_len);

    /**
     * get_current_bssid - get the bssid of current connection
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @bssid: bssid buffer
     *
     * Returns: 0 - success, other - failure
     */
    int (*get_current_bssid)(uint8_t iftype, uint8_t *bssid);

    /**
     * get_current_bss_capa - get the capability of the BSS currently connected
     *                        by the given interface
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @capa: Pointer to the structure containing the retrieved capability
     *
     * Returns: 0 - success, other - failure
     */
    int (*get_current_bss_capa)(uint8_t iftype, struct bwifi_bss_capa *capa);

    /**
     * get_dev_mac - get device address of specific interface
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @addr: mac address buffer
     *
     * Returns: 0 - success, other - failure
     */
    int (*get_dev_mac)(uint8_t iftype, uint8_t *addr);

    /**
     * get_current_rate - get current tx rate
     *
     * Returns: rate index
     * bit 31: MCS rate flag
     * bit 30:ShortGI flag
     * bit 29~26: BW (0:20M, 1:40M, other:reserved)
     * bit 25-0: MCS index
     */
    int (*get_current_rate)(void);

    /**
     * get_station_linkinfo - get link info of the specified peer station
     * @mac_addr: MAC address of the peer station
     * @id: Identifier to specify which kind of information to be fetched, @ref LINKINFO_ID
     * @arg: Pointer to store the result, size should be at least LINKINFO_RETURN_ARG_LEN(id)
     *
     * Returns: 0 - success, other - failure
     */
    int (*get_station_linkinfo)(uint8_t *mac_addr, uint8_t id, void *arg);

    /**
     * set_ifa_ip - set ip address of specific interface
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @ip: Pointer to hex format ip address, netmask and gateway
     *
     * Returns: 0 - success, other - failure
     */
    int (*set_ifa_ip)(uint8_t iftype, uint32_t *ip);

    /**
     * work_channel_notify - notify current work channel
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @ch: channel number
     *
     * Returns: 0 - success, other - failure
     * Need to notify work channel to wifi hal to use the most suitable configuration
     * e.g. dpd parameter, coexistance mode, etc.
     */
    int (*work_channel_notify)(uint8_t iftype, uint8_t ch);

    /**
     * traffic_stat_en - enable wifi traffic statistic
     * @en: enable/disable statistic
     * @interval_sec: the interval of statistic (seconds)
     *
     * Returns: 0 - success, other - failure
     */
    int (*traffic_stat_en)(uint8_t en, uint8_t interval_sec);

    /**
     * get_tp_dbg_stats - get throughput debug statistics
     * @stats: Buffer to receive the throughput debug statistics
     * Returns: 0 - success, other - failure
     */
    int (*get_tp_dbg_stats)(struct bwifi_tp_dbg_stats *stats);

    /**
     * get_lp_dbg_info - get lowpower debug information
     * @info: Buffer to receive the low power debug information
     * Returns: 0 - success, other - failure
     */
    int (*get_lp_dbg_info)(struct bwifi_lp_dbg_info *info);

    /**
     * rate_stats_en - enable rate statistic
     * @enable: 0: enable; 1: disable
     *
     * Returns: 0 on success, others on failure
     */
    int (*rate_stats_en)(bool enable);

    /**
     * traffic_stat_get - get the latest traffic statistic
     * @stat: statistic data buffer
     * @clear: indicate if need to clear statistic data
     *
     * Returns: 0 - success, other - failure
     */
    int (*traffic_stat_get)(struct bwifi_trans_stat *stat, uint8_t clear);

    /**
     * init - wifi subsystem initialize
     * @flag: 0 - init during sys reboot, 1 - init during wifi reset
     *
     * Returns: 0 - success, other - failure
     */
    int (*init)(uint8_t flag);

    /**
     * deinit - wifi subsystem deinitialize
     * @flag: deinit control flag, refer to WIFI_DEINIT_FLAG_XXX in wifi_def.h
     *
     * Returns: 0 - success, other - failure
     */
    int (*deinit)(uint8_t flag);

    /**
     * add_if - add wifi interface
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     *
     * Returns: 0 - success, other - failure
     */
    int (*add_if)(uint8_t iftype);

    /**
     * del_if - delete wifi interface
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     *
     * Returns: 0 - success, other - failure
     */
    int (*del_if)(uint8_t iftype);

    /**
     * power_on - set power status of wifi subsystem
     * @onoff: 1 - power on, 0 - power off
     *
     * Returns: 0 - success, other - failure
     */
    int (*power_on)(uint8_t onoff);

    /**
     * ps_mode_set - set wifi power saving mode
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @ps: 0 - disable, 1 - enable, 0xFF - default setting
     *
     * Returns: 0 - success, other - failure
     */
    int (*ps_mode_set)(uint8_t iftype, uint8_t ps);

#ifdef __AP_MODE__
    /**
     * softap_start - start ap interface
     *
     * Returns: 0 - success, other - failure
     */
    int (*softap_start)(void);

    /** softap_stop - stop ap interface
     *
     * Returns: 0 - success, other - failure
     */
    int (*softap_stop)(void);

    /**
     * softap_config_set - set softap config parameters
     * @info: config parameters
     *
     * Returns: 0 - success, other - failure
     */
    int (*softap_config_set)(struct bwifi_ap_info *info);

    /**
     * softap_peer_num_set - set the maximum station number allowed to connect
     * @num: maximum station number
     *
     * Returns: 0 - success, other - failure
     */
    int (*softap_peer_num_set)(int num);

    /**
     * softap_vendor_elements_set - set vendor ie of softap
     * @ie: pointer to information element
     * @len: the length of information element
     *
     * Returns: 0 - success, other - failure
     */
    int (*softap_vendor_elements_set)(const uint8_t *ie, size_t ie_len);

    /**
     * softap_peer_query - query the mac address list of connected stations
     * @mac_list: buffer to store the fetched mac address(es)
     * @count: maximum peer count to fetch
     *
     * Returns: the number of connected station(s)
     */
    int (*softap_peer_query)(struct bwifi_mac_addr *mac_list, int count);

    /**
     * softap_disconnect_sta - disconnect a specified peer station
     * @mac_addr: mac address of the station to disconnect
     *
     * Returns: 0 - success, other - failure
     */
    int (*softap_disconnect_sta)(uint8_t *mac_addr);
#endif

    /**
     * channel_switch - switch channel for specific interface
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @prim20_channel: primary channel.
     * @bandwidth: bandwidth
     * @csa_count: Number of Beacons including CSA element until channel switch
     * @is_6g: Indicates whether it is a 6G channel
     *
     * Returns: 0 - success, other - failure
     */
    int (*channel_switch)(uint8_t iftype, uint8_t prim20_channel, uint8_t bandwidth,
                          uint8_t csa_count, uint8_t is_6ghz);

    /**
     * set_country_code - set country code of regulation domain
     * @country: country code represented by two ascii characters ended with '\0'
     *
     * Returns: 0 - success, other - failure
     */
    int (*set_country_code)(char *country);

    /**
     * get_country_code - get country code of regulation domain
     * @country: country code represented by two ascii characters ended with '\0'
     *
     * Returns: 0 - success, other - failure
     */
    int (*get_country_code)(char *country);

    /*
     * get_supported_chan_list - get supported channels list
     * @chan_list: List of available channel frequency
     *
     * Returns: Number of available channels - success, negative - failure
     * */
    int (*get_supported_chan_list)(int *chan_list);

    /**
     * set_wpa_log_level - set wpa_supplicant log level
     * @level: log level
     *
     * Returns: 0 - success, other - failure
     */
    int (*set_wpa_log_level)(char *level);

    /**
     * set_probe_req_filter - set driver to receive probe request frame or not
     * @enable: filter switch, 0 - close filter to rx probe request frame, other - opposite
     *
     * Returns: 0 - success, other - failure
     */
    int (*set_probe_req_filter)(uint8_t enable);

    /**
     * send_mgmt_frame - send mgmt frame on specific channel
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @data: frame buffer
     * @len: frame length
     * @noack: indicate whether need to wait for ack
     * @chan: channel number to send, or 0 for not specified (interface working channel)
     *
     * Returns: 0 - success, other - failure
     */
    int (*send_mgmt_frame)(uint8_t iftype, const uint8_t *data, size_t len,
                           int noack, uint8_t chan);

    /**
     * data_rate_set - set the rate to send data frame
     * @addr: MAC address of the peer STA
     * @rate_idx: rate index
     *   0 ~ 3:   DSSS/CCK rates: 1, 2, 5.5, 11;
     *   4 ~ 5:   reserved;
     *   6 ~ 13:  legacy OFDM rates: 6, 9, 12, 18, 24, 36, 48, 54;
     *   14 ~ 21: 1*1 MCS rates: MCS0 ~ MCS7;
     *   0xff:    auto-adjusting mode (default)
     *
     * Returns: 0 - success, other - failure
     */
    int (*data_rate_set)(const uint8_t *addr, uint32_t rate_idx);

    /**
     * noa_request - Notice of Absence schedule request
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @config: NoA config parameters
     *
     * Returns: 0 - success, other - failure
     */
    int (*noa_request)(uint8_t iftype, struct bwifi_noa_config *config);

    /**
     * twt_setup - send TWT setup request
     * @mac_addr: MAC address of the peer STA
     * @setup_type: Setup request type (0 - request, 1 - suggest, 2 - demand)
     * @config: TWT config parameters
     *
     * Returns: 0 - success, other - failure
     */
    int (*twt_setup)(const uint8_t *addr, uint8_t setup_type,
                     struct bwifi_twt_config *config);

    /**
     * twt_teardown - send TWT teardown request
     * @mac_addr: MAC address of the peer STA
     * @flow_id: TWT flow id
     *
     * Returns: 0 - success, other - failure
     */
    int (*twt_teardown)(const uint8_t *addr, uint8_t flow_id);

#ifdef ENABLE_FW_KEEP_ALIVE
    /**
     * Set ip keep alive feature's parameters.
     * @paras: ip alive parameters
     * Returns: The idx of tcp stream when adding one or the delete result when deleting one
     */
    int (*set_ip_alive)(struct ip_alive_param *paras);
#endif

#ifdef __RXF_HELPER__
    /**
     * rxf_enable - Enable/Disable rx filter
     * @en: Enable or disable rx filter
     * Returns: 0 - success, other - failure
     */
    int (*rxf_enable)(uint8_t en);
    /**
     * rxf_update - Set/Clear the rx filter
     * @buf: Buffer contained the formated rx filter configuration, and must be NULL for clearing
     * @len: Length used in rx filter buffer, and must be 0 for clearing
     * Returns: 0 - success, other - failure
     */
    int (*rxf_update)(uint8_t *buf, uint16_t len);
#endif

#ifdef __SET_MULTICAST_FILTER__
    /**
     * set_multicast_filter - set a multicast address filter
     * @paras: Include filter mode and address
     *   mode: 0 - disable filter
     *         1 - enable filter
     *         2 - clean multicast address table
     *         3 - filter all multicast frames
     *         4 - add filter
     *         5 - del filter
     *   addr: MAC address to filter
     * Returns: 0 - success, other - failure
     */
    int (*set_multicast_filter)(struct multicast_filter_param *paras);
#endif

#ifdef __SET_BROADCAST_FILTER__
    /**
     * set_broadcast_filter - enable/disable broadcast filter
     * @enable: 1 - enable broadcast filter, 0 - disable broadcast filter
     * Returns: 0 - success, other - failure
     */
    int (*set_broadcast_filter)(uint8_t enable);
#endif

#ifdef __SET_ARP_OFFLOAD__
    /**
     * set_arp_offload - enable/disable arp offload
     * @ipv4_addr: ipv4 address for arp offload, or 0 to disable
     * Returns: 0 - success, other - failure
     */
    int (*set_arp_offload)(uint32_t ipv4_addr);
#endif

#ifdef __SET_ARP_KEEP_ALIVE__
    /**
     * set_arp_keepalive - enable/disable arp keepalive in lmac
     * @iftype: Type of interface @ref BWIFI_INTF_TYPE_T
     * @enable: 1 - start, 0 - stop
     * Returns: 0 - success, other - failure
     */
    int (*set_arp_keepalive)(uint8_t iftype, uint8_t enable);
#endif

#ifdef __SET_BEACON_FILTER__
    /**
     * set_beacon_filter - enable/disable beacon filter in lmac
     * @enable: 1 - enable beacon filter, 0 - disable beacon filter
     * Returns: 0 - success, other - failure
     */
    int (*set_beacon_filter)(uint8_t enable);
#endif

    /**
     * coex_cmd - execute the coex command
     * @param: param for coex command
     * Returns: 0 - success, other - failure
     */
    int (*coex_cmd)(struct coex_cmd_param *param);

    /**
     * reset - wifi subsystem reset
     * Returns: 0 - success, other - failure
     */
    int (*reset)(void);

    /**
     * mgmt_recv_cb_set - set callback to handle mgmt frame
     * @hdl: call back func pointer
     * @subscribe_types: bitmask of mgmt frame subtypes to subscribe, @ref wifi_mgmt_stype
     *                   for definitions of specific frame types
     * Returns: 0 - success, other - failure
     */
    int (*mgmt_recv_cb_set)(wifi_mgmt_recv_handler hdl, uint16_t subscribe_types);

    /**
     * data_recv_cb_set - set callback to handle ethernet frame
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*data_recv_cb_set)(eth_input_handler hdl);

#ifdef __SNIFFER_MODE__
    /**
     * sniffer_recv_cb_set - set callback to handle sniffer frame
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*sniffer_recv_cb_set)(sniffer_recv_handler hdl);

    /**
     * sniffer cmd - send sniffer cmd.
     * @cmd: cmd id.
     * @param: match with cmd id.
     * Returns: 0 - success, other - failure
     */
    int (*sniffer_cmd)(int cmd, void *param);
#endif

#ifdef CSI_REPORT
    /**
     * csi_recv_cb_set - set callback to handle csi info
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*csi_recv_cb_set)(csi_recv_handler hdl);
    int (*csi_cap_req)(void* param);
#endif

    /**
     * eth_cb_set - set callback to handle ethernet frame
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    uint8_t **(*get_send_buf)(void);

    /**
     * eth_cb_set - set callback to handle ethernet frame
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*data_send)(uint8_t devnum, uint8_t **tx_buf, uint16_t tx_len);

#ifdef WIFI_RPMSG_WAKEUP_V2
    /**
     * wakeup_tx - set callback to handle wakeup or sleep tx
     * @wakeup: wakeup or sleep
     * Returns: 0 - success, other - failure
     */
    int (*wakeup_tx)(bool wakeup);
#endif

    /**
     * event_cb_set - set callback to handle event
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*event_cb_set)(evt_recv_handler hdl);

    /**
     * str_cmd - send string command to wifi subsystem
     * @type: command type, 0 - wifi rf test, other - reserved
     * @cmd_buf: command string ended with '\0'
     * @rsp_buf: response string ended with '\0'
     * @rsp_size: size of buffer to hold the rsp_buf's content
     * Returns: 0 - success, other - failure
     */
    int (*str_cmd)(uint8_t type, char *cmd_buf, char *rsp_buf, size_t rsp_size);

    /**
     * dat_cmd - send data command to wifi subsystem
     * @type: command type @ref enum bwifi_dat_cmd_type
     * @data_buf: pointer of the buffer to send or receive data
     * @buf_len: length of the data to be sent or buffer size to receive
     * Returns: 0 - success, other - failure
     */
    int (*dat_cmd)(uint8_t type, uint8_t *data_buf, size_t buf_len);

#ifdef __P2P_MODE_SUPPORT__
    /**
     * p2p_cmd - send string command to wifi P2P subsystem
     * @cmd_buf: command string ended with '\0'
     * @cmd_len: the sizeof(cmd_buf) '\0'
     * @rsp_buf: response string ended with '\0'
     * @rsp_size: size of buffer to hold the rsp_buf's content
     * Returns: 0 - success, other - failure
     */
    int (*p2p_cmd)(uint8_t *cmd_buf, uint8_t cmd_len, char *rsp_buf, int *rsp_size);

    /**
     * p2p_persistent_connect - start P2P persistent connection
     * @p2p_config: P2P connection parameters
     * Returns: 0 - success, other - failure
     */
    int (*p2p_persistent_connect)(struct bwifi_p2p_connect_config *p2p_config);
#endif

#ifdef IEEE8021X_SUPPORT
    /**
     * eap_config_set - set eap config to wpa_supplicant
     * @client_cert: pointer of the client cert buffer to be sent.
     * @client_cert_len: the sizeof client cert buffer to be sent.
     * @private_key: pointer of the private key buffer to be sent.
     * @private_key_len: the sizeof private key buffer to be sent.
     * Returns: 0 - success, other - failure
     */
    int (*eap_config_set)(uint8_t *client_cert, uint32_t client_cert_len, uint8_t *private_key,
                          uint32_t private_key_len);
#endif

    /**
     * ext_vendor_cmd - send ext vendor command to wifi subsystem
     * @hdr: include cmd id and cmd len
     * Returns: 0 - success, other - failure
     */
    int (*ext_vendor_cmd)(struct ext_vendor_cmd_info_hdr *hdr);

    /**
     * trigger_send - send bcn queue data with specific tx control info
     * @vif_idx: vif index
     * @bcn_addr: send buffer address
     * @bcn_len: send buffer length
     * @tim_oft: offset of the tx control info in send buffer
     * Returns: 0 - success, other - failure
     */
    int (*trigger_send)(uint8_t vif_idx, uint32_t bcn_addr, uint16_t bcn_len, uint16_t tim_oft);

    /**
     * burst_tx_send - send a burst-tx list to the wifi subsystem
     * @list: qlist of net buffers (net_buf_tx_t) to send, payload starts with a
     *        struct burst_tx_info followed by the frame payload
     * @timestamp: expected transmit time stamp forwarded to the firmware
     * Returns: 0 - success, other - failure
     */
    int (*burst_tx_send)(void *list, u64 timestamp);

    /**
     * bcn_q_tx_done_cb_set - set callback to handle bcn q tx done
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*bcn_q_tx_done_cb_set)(wifi_mac_bcn_q_tx_done_handler hdl);
#ifdef WIFI_SPURIOUS_FRAME_RECV_SUPPORT
    /**
     * spurious_frame_recv_cb_set - set callback to handle spurious
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*spurious_frame_recv_cb_set)(spurious_frame_recv_handler hdl);
#endif
    /**
     * radar_detected_recv_cb_set - set callback to handle radar detected recv
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*radar_detected_recv_cb_set)(radar_detected_info_recv_handler hdl);
#ifdef __WIFI_RM_EXTEND__
    /**
     * rm_result_cb_set - set callback to handle radio measure result
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*rm_result_cb_set)(wifi_rm_result_recv_handler hdl);
#endif
    /**
     * bwifi_set_bcn_prefin - beacon prefinish function
     * @param: struct bwifi_beacon_pre_finish_req
     * Returns: 0 - success, other - failure
     */
    int (*bcn_prefin)(struct bwifi_beacon_pre_finish_req *param);

#ifdef WIFI_TX_DATA_FRAME_RATE_CTRL
    /**
     * tx_data_frame_ack_cb_set - set callback to process the items carried by tx_cfm_tag
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*tx_data_frame_ack_cb_set)(wifi_tx_data_frame_ack_handler hdl);
#endif

#ifdef WIFI_TX_PKTLOSS_IND
    /**
     * tx_pktloss_cb_set - set callback to handle the detected packet loss information in TX.
     * @hdl: call back func pointer
     * Returns: 0 - success, other - failure
     */
    int (*tx_pktloss_cb_set)(wifi_tx_pktloss_info_handler hdl);
#endif

#ifdef __AWARE_MODE_SUPPORT__
    int (*nan_add_vif)(void);
    int (*nan_del_vif)(void);
    int (*nan_get_local_nmi)(uint8_t *nmi);
    int (*nan_storage_init)(uint32_t image_size);
    int (*nan_storage_deinit)(void);
    int (*nan_storage_get)(uint8_t *buf, uint32_t *len);
    int (*nan_storage_set)(const uint8_t *buf, uint32_t len);
    int (*nan_get_paired_dev_count)(uint32_t *count);
    int (*nan_delete_all_paired_dev)(void);
    int (*nan_start)(void);
    int (*nan_stop)(void);
    int (*nan_publish)(struct bwifi_nan_publish_cfg *cfg, int *pub_id);
    int (*nan_publish_cancel)(int pub_id);
    int (*nan_subscribe)(struct bwifi_nan_subscribe_cfg *cfg, int *sub_id);
    int (*nan_subscribe_cancel)(int sub_id);
    int (*nan_transmit)(struct bwifi_nan_transmit_cfg *cfg);
    int (*nan_update_publish)(struct bwifi_nan_update_publish_cfg *cfg);
    int (*nan_bootstrapping_req)(struct bwifi_nan_bootstrapping_req_cfg *cfg, int *bp_id);
    int (*nan_bootstrapping_resp)(struct bwifi_nan_bootstrapping_resp_cfg *cfg);
    int (*nan_pairing_req)(struct bwifi_nan_pairing_req_cfg *cfg, int *pairing_id);
    int (*nan_pairing_resp)(struct bwifi_nan_pairing_resp_cfg *cfg);
    int (*nan_datapath_req)(struct bwifi_nan_datapath_req_cfg *cfg, int *ndp_id);
    int (*nan_datapath_resp)(struct bwifi_nan_datapath_resp_cfg *cfg);
    int (*nan_datapath_end)(struct bwifi_nan_datapath_end_cfg *cfg);
#endif
};

extern struct bwifi_hal_ops whops;
#define BWIFI_HAL_API_CALL(func,...)    ((whops.func && (!whops.power_status || ((void *)whops.func == (void *)whops.power_on))) ? (int)whops.func(__VA_ARGS__) : -1)

extern struct wifi_init_param wifi_param;

#ifdef __cplusplus
}
#endif

#endif
