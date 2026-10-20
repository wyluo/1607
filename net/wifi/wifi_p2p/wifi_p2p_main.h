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

#ifndef WIFI_P2P_MAIN_H
#define WIFI_P2P_MAIN_H

#include "plat_types.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "wifi_def.h"
#include "net_bitops.h"
#include "net_debug.h"
#include "wifi_p2p_connect.h"
#include "wifi_p2p_search.h"
#include "wifi_p2p_gc.h"
#include "wifi_p2p_go.h"
#include "wifi_p2p_info.h"
#include "wifi_p2p_event.h"
#include "wifi_p2p_debug.h"
#include "wifi_p2p_config.h"
#include "wifi_p2p_cmd.h"
#include "hal_trace.h"
#include "atomic_cm.h"

/*-----------------------------------------------------P2P common info -------------  --------------------*/
enum {
    /* P2P idle force listen */
    WIFI_P2P_FORCE_LISTEN,
    /* P2P idle fore find */
    WIFI_P2P_FORCE_FIND,
    /* P2P allow connect by peer */
    WIFI_P2P_ALLOW_CONNECT,
    /* P2P force re-conenct when P2P GC is connected */
    WIFI_P2P_FORCE_CONNECT,
    /* P2P active wps async */
    WIFI_P2P_WPS_ACTIVE_ASYNC,
    /* P2P connect to a exist group */
    WIFI_P2P_CONNECT_WITH_JOIN,
};

enum {
    WIFI_P2P_R_OK                  = 0,
    WIFI_P2P_R_COMMON_FAIL         = -1,
    WIFI_P2P_R_INVALID_ARG         = -2,  //invalid argument
    WIFI_P2P_R_INVALID_PASSWORD    = -3,  //invalid password
    WIFI_P2P_R_MEMORY_ERROR        = -4,  //no memory to allocate resource
    WIFI_P2P_R_INIT_FAIL           = -5,  //init wifi fail
    WIFI_P2P_R_NOT_INITED          = -6,  //wifi is not initialized
    WIFI_P2P_R_STATUS_ERROR        = -7,  //request in error STATUS
    WIFI_P2P_R_SCAN_REQ_FAIL       = -8,  //scan fail to start
    WIFI_P2P_R_SCAN_NO_AP_FOUND    = -9,  //scan result is NULL (didn't find any SSID)
    WIFI_P2P_R_NO_SUITABLE_NETWORK = -10, //no suitable network to connect
    WIFI_P2P_R_CONN_REQ_FAIL       = -11, //connect fail to start
    WIFI_P2P_R_CONN_FAIL           = -12, //connect procedure result in fail
    WIFI_P2P_R_CONN_NO_SSID_CONFIG = -13, //no saved SSID config to connect
    WIFI_P2P_R_DISC_FAIL           = -14, //disconnect procedure result in fail
    WIFI_P2P_R_WPS_NOT_FOUND       = -15, //couldn't find WPS AP
    WIFI_P2P_R_WPS_REQ_FAIL        = -16, //WPS fail to start
};

#define WIFI_P2P_DEV_PW_PUSHBUTTON                0x0004
#define WIFI_P2P_WPS_CONFIG_PUSHBUTTON            0x0080
#define WIFI_P2P_WPS_PIN_LEN                      8
#define WIFI_P2P_DEV_PW_PIN                       0x0008
#define WIFI_P2P_WPS_CONFIG_PIN                   0x0008

#define WIFI_P2P_WILDCARD_SSID                    "DIRECT-"
#define WIFI_P2P_GO_ROLE                          "GO"

#define WIFI_P2P_GO_ROLE_LEN                      3
#define WIFI_P2P_MAX_SSID_LEN                     32
#define WIFI_P2P_MAX_PWD_LEN                      64
#define WIFI_P2P_MAX_DEV_TYPE_LEN                 20
#define WIFI_P2P_MAX_SEC_DEV_TYPE_COUNT           5

#define WIFI_P2P_FIND_PARAM_LEN                   64
#define WIFI_P2P_GO_PARAM_LEN                     64
#define WIFI_P2P_LISTEN_INVALID_VALUE             0
#define WIFI_P2P_LISTEN_MAX_TIMEOUT               3600   //unit s
#define WIFI_P2P_LISTEN_MAX_TIMEOUT_PARAM         "3600"


#define WIFI_P2P_FORCE_LISTEN_FIND_TIME_PERIOD    600000 //unit ms
#define WIFI_P2P_SEARCH_TIME_DELAY                100    //unit ms

struct wifi_p2p_global_params {
    /* P2P config info */
    u32 cfg_flag;
    u8 cfg_mode;
    u8 cfg_intent;
    u8 cfg_op_chan;
    u8 cfg_sta_chan;
    u8 cfg_lis_chan;
    u8 cfg_p2p_2g4_ht40;
    u8 cfg_p2p_5g_ht40;
    char cfg_persist_ssid[WIFI_P2P_MAX_SSID_LEN + 1];
    char cfg_persist_pwd[WIFI_P2P_MAX_PWD_LEN + 1];
    u8 cfg_wps_methods;
    char cfg_wps_pin[WIFI_P2P_WPS_PIN_LEN + 1];
    u8 cfg_peer_mac[6];
    char cfg_wildcard_ssid[WIFI_P2P_MAX_SSID_LEN + 1];
    char cfg_p2p_name[WIFI_P2P_MAX_SSID_LEN + 1];
    char cfg_model_name[WIFI_P2P_MAX_SSID_LEN + 1];
    char cfg_p2p_device_type[WIFI_P2P_MAX_DEV_TYPE_LEN + 1];
    u8 cfg_p2p_sec_device_type_id;
    char cfg_p2p_sec_device_type[WIFI_P2P_MAX_SEC_DEV_TYPE_COUNT][WIFI_P2P_MAX_DEV_TYPE_LEN + 1];

    /* P2P connecting info */
    u32 con_flag;
    u8 con_stat;
    u8 con_peer_mac[6];
    struct bwifi_p2p_connect_config p2p_config;
    u32 pst_gc_conn_timeout;
    int inv_nid;
    int inv_op_freq;
    /* P2P find stat */
    u8 search_stat;
    u32 search_flag;
    char p2p_find_cmd[WIFI_P2P_FIND_PARAM_LEN + 1];
    int p2p_listen_time;
    /* P2P GC flag */
    u32 gc_flag;
    /* P2P GO flag */
    u32 go_flag;
    char go_param[WIFI_P2P_GO_PARAM_LEN + 1];
    u8 go_connect_gc_num;
    /* P2P info */
    u8 peer_wps_stat;
    char peer_oper_ssid[WIFI_P2P_MAX_SSID_LEN + 1];
    u8 peer_mac[6];
    int peer_oper_freq;
    u8 peer_dev_capab; /* peer device capab bitmap in P2P capab attribute */
    u8 peer_group_capab; /* peer group capab bitmap in P2P capab attribute */
    /* P2P main */
    u8 provdisc;
    u8 p2p_open;
    u8 p2p_current_status;
    /* P2P manager */
    u8 init;
    bool open;
    bool enhance_enable;
};

extern struct wifi_p2p_global_params p2p_global_params;

/**
 * Get P2P freq from chan.
 *
 * @chan: The wifi chan
 * Returns: freq, 0 is fail
 */
int wifi_p2p_channel_to_freq(u8 chan);

/**
 * Set persisent GO info
 *
 * @ssid: The persisent GO ssid
 * @pwd: The persisent GO passwod
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_persist_go_set(char *ssid, char *pwd);

/**
 * Start persisent GO param
 *
 * @param: The persisent GO freq and band....
 * example param:
 *      VHT40M: param is string "freq=5765 max_oper_chwidth=40 ht40 vht"
 *      HE 40M: param is string "freq=5765 max_oper_chwidth=40 ht40 vht he"
 *      HE 80M: param is string "freq=5765 max_oper_chwidth=80 ht40 vht he"
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_persist_go_start(char *param);

/**
 * Stop persisent GO param
 *
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_persist_go_stop(void);

/**
 * Connect persisent GO param with p2p vif.
 *
 * @p2p_config: Connection config
 * @timeout: MAX connect timeout. unit is ms.
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_connect_persist_go(struct bwifi_p2p_connect_config *p2p_config, int timeout);

/**
 * Disconnect persisent GO param with p2p vif.
 *
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_disconnect_persist_go(void);

/**
 * Connect p2p device with p2p normal flow(p2p nego/prov/invitation).
 *
 * @mac: The mac address of the p2p device to be connected to.
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_connect(u8 *mac);

/**
 * Disconnect p2p device with p2p normal flow(p2p nego/prov/invitation).
 *
 * @mac: The mac address of the p2p device to be disconnected to.
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_disconnect(u8 *mac);

/**
 * P2P GO, del station.
 *
 * @mac: peer mac address to delete, NULL to del all sta
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_del_station(u8 *mac);

/**
 * P2p service in listen mode.
 *
 * @timeout: p2p listen timeout
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_listen(int timeout);

/**
 * P2p service stop listen.
 *
 * Returns: void
 */
int wifi_p2p_stop_listen(void);

/**
 * P2p service in find mode.
 *
 * @param: p2p listen param which match wpa_supplicant.
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_find(char *param);

/**
 * P2p service stop find mode.
 *
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_stop_find(void);

/**
 * p2p service force listen when p2p is idle
 *
 * @param: p2p listen param which match wpa_supplicant.
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_force_listen(void);

/**
 * P2p service force find when p2p is idle
 *
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_force_find(char *param);

/**
 * P2p service force idle
 *
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_force_clr(void);

/**
 * Process p2p disconenct flow
 *
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
int wifi_p2p_process_disconnect(void);


/**
 * P2p main init
 *
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
void wifi_p2p_init(void);

/**
 * P2p main deinit
 *
 * Returns: WIFI_P2P_R_OK is success, other is fail
 */
void wifi_p2p_deinit(void);
#endif /* WIFI_P2P_MAIN_H */
