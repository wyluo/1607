/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#ifndef __BWIFI_COMMON_H
#define __BWIFI_COMMON_H

#include "plat_types.h"

enum {
    BWIFI_R_OK                      = 0,
    BWIFI_R_COMMON_FAIL             = -1,
    BWIFI_R_INVALID_ARG             = -2,  /* Invalid argument */
    BWIFI_R_INVALID_PASSWORD        = -3,  /* Invalid password */
    BWIFI_R_MEMORY_ERROR            = -4,  /* No memory to allocate resource */
    BWIFI_R_INIT_FAIL               = -5,  /* Init wifi fail */
    BWIFI_R_NOT_INITED              = -6,  /* Wifi is not initialized */
    BWIFI_R_STATUS_ERROR            = -7,  /* Request in error STATUS */
    BWIFI_R_SCAN_REQ_FAIL           = -8,  /* Scan fail to start */
    BWIFI_R_SCAN_NO_AP_FOUND        = -9,  /* Scan result is NULL (didn't find any SSID) */
    BWIFI_R_NO_SUITABLE_NETWORK     = -10, /* No suitable network to connect */
    BWIFI_R_CONN_REQ_FAIL           = -11, /* Connect fail to start */
    BWIFI_R_CONN_FAIL               = -12, /* Connect procedure result in fail */
    BWIFI_R_CONN_NO_SSID_CONFIG     = -13, /* No saved SSID config to connect */
    BWIFI_R_DISC_FAIL               = -14, /* Disconnect procedure result in fail */
    BWIFI_R_WPS_NOT_FOUND           = -15, /* Couldn't find WPS AP */
    BWIFI_R_WPS_REQ_FAIL            = -16, /* WPS fail to start */
    BWIFI_R_NO_RESOURCE             = -17, /* No available resource to access */
    BWIFI_R_SEMA_FAIL               = -18, /* Semaphore fail */
};

typedef enum {
    BWIFI_STATUS_INVALID = -1, /* Query failed sentinel, must stay below all valid states */
    BWIFI_STATUS_IDLE = 0,
    BWIFI_STATUS_DISCONNECTING,
    BWIFI_STATUS_SCANNING,
    BWIFI_STATUS_CONNECTING,
    BWIFI_STATUS_WPS_CONNECTING,
    BWIFI_STATUS_CONNECTED,
    BWIFI_STATUS_DHCPING,
    BWIFI_STATUS_GOT_IP,
    BWIFI_STATUS_ONLINE_SCANNING,
    BWIFI_STATUS_END_DEF,
} BWIFI_STATUS_T;

typedef enum {
    BWIFI_SOFTAP_STATUS_INVALID = -1, /* Query failed sentinel, must stay below all valid states */
    BWIFI_SOFTAP_STATUS_OFF = 0,
    BWIFI_SOFTAP_STATUS_ON,
} BWIFI_SOFTAP_STATUS_T;

#ifdef __P2P_MODE_SUPPORT__
typedef enum {
    BWIFI_P2P_GO_ID,
    BWIFI_P2P_GC_ID,

    BWIFI_P2P_UNKNOWN_ID,
} BWIFI_P2P_ROLE_ID_T;

typedef enum {
    BWIFI_P2P_STATUS_INVALID = -1, /* Query failed sentinel, must stay below all valid states */
    BWIFI_P2P_STATUS_IDLE = 0,
    BWIFI_P2P_STATUS_P2P_FIND,
    BWIFI_P2P_STATUS_P2P_LISTEN,
    BWIFI_P2P_STATUS_P2P_CONNECTING,
    BWIFI_P2P_STATUS_P2P_DISCONNECTING,
    BWIFI_P2P_STATUS_CONNECTED,
    BWIFI_P2P_STATUS_DHCPING,
    BWIFI_P2P_STATUS_GOT_IP,
    BWIFI_P2P_STATUS_GO_STARTING,
    BWIFI_P2P_STATUS_GO_STARTED,
    BWIFI_P2P_STATUS_GO_DHCPD,
    BWIFI_P2P_STATUS_ONLINE_P2P_FIND,
    BWIFI_P2P_STATUS_ONLINE_P2P_LISTEN,
    BWIFI_P2P_STATUS_END_DEF,  /* Must be the last one */
} BWIFI_P2P_STATUS_T;
#endif /* __P2P_MODE_SUPPORT__ */

enum {
    FATAL_ERROR                     = 1,
    UMAC_CRASH                      = 2,
    USER_REQUEST                    = 3,
};

typedef enum {
    WIFI_IF_STATION = 0,
    WIFI_IF_SOFTAP,
    WIFI_IF_P2P,
#ifdef __AWARE_MODE_SUPPORT__
    WIFI_IF_NAN,
#endif
#ifdef __STA_AUX_SUPPORT__
    WIFI_IF_STA_AUX,    /* Auxiliary station */
#endif
    WIFI_IF_MAX,
} BWIFI_INTF_TYPE_T;

#endif /* __BWIFI_COMMON_H */
