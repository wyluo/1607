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

#ifndef WIFI_DEF_H
#define WIFI_DEF_H

#ifdef __cplusplus
extern "C" {
#endif
#include "plat_addr_map.h"
//FIXME: Should not use chip-specific wifi_def header file.
//Move chip-specific definitions to platform/drivers/wifi/bestXXXX.
#if (WIFI_STACK_VER == 1)
#include CHIP_SPECIFIC_HDR(wifi_def)
#endif

/*
 * TYPE and STRUCT DEFINITIONS
 ****************************************************************************************
 */
enum ENUM_WIFI_RUN_MODE {
    WIFI_RUN_NORMAL_MODE   = 0, /* signaling mode */
    WIFI_RUN_TEST_MODE     = 1, /* nonsignaling test mode */
    WIFI_RUN_SIG_TEST_MODE = 2, /* special signaling test mode */
    WIFI_RUN_RESET_MODE    = 3, /* wifi reset mode, this is a temporary state! */
};

enum ENUM_WIFI_BAND {
    BAND_2G4 = 0,
    BAND_5G,
#if (WIFI_STACK_VER == 2)
    BAND_6G,
#endif
    DUAL_BAND
};

enum ENUM_WIFI_BAND_WIDTH {
    BAND_WIDTH_20M = 0,
    BAND_WIDTH_40M,
    BAND_WIDTH_80M,
    BAND_WIDTH_160M,
    BAND_WIDTH_320M,
    BAND_WIDTH_MAX
};

enum ENUM_WIFI_PROTOCOL {
    PROTOCOL_LEGACY,           /* 802.11a/b/g, non-HT */
    PROTOCOL_HT,               /* 802.11n, HT */
    PROTOCOL_VHT,              /* 802.11ac, VHT */
    PROTOCOL_HE,               /* 802.11ax, HE */
    PROTOCOL_EHT,              /* 802.11be, EHT */
};

/// Cipher suites
enum ENUM_WIFI_CIPHER_TYPE
{
    WIFI_CIPHER_NONE,
    WIFI_CIPHER_WEP,
    WIFI_CIPHER_TKIP,
    WIFI_CIPHER_CCMP,
    WIFI_CIPHER_BIP_CMAC_128,
    WIFI_CIPHER_GCMP,
    WIFI_CIPHER_SMS4,
    WIFI_CIPHER_GCMP_256,
    WIFI_CIPHER_CCMP_256
};

/// Definitions of sleep level
enum ENUM_WF_PLF_SLEEP_LVL
{
    /// cpu wfi state
    WF_PLF_SLEEP_WFI = 0,
    /// PLF idle state
    WF_PLF_SLEEP_IDLE,
    /// PLF close rf stats
    WF_PLF_SLEEP_CLOSE_RF,
    /// PLF doze stats
    WF_PLF_SLEEP_DOZE,
    /// PLF pd deep
    WF_PLF_SLEEP_PD
};

struct ip_info {
    uint32_t ip;               /**< IP address */
    uint32_t netmask;          /**< netmask */
    uint32_t gw;               /**< gateway */
};


#ifndef DPD_CALI_BY_CHANNEL
#define DPD_CALI_BY_CHANNEL     1 //wifi dpd cali by channel (signal mode)
#endif

#ifndef SUP_WIDTH_20_40
#define SUP_WIDTH_20_40         1 //HT20/40 support
#endif

//fem select
#ifndef WIFI_OUT_FEM
#define WIFI_OUT_FEM            0 //0: default; 1: outside fem, dpd no table calibration
#endif

//wifi band
#define WIFI_BAND_2G_ONLY      0    //only support 2g band
#define WIFI_BAND_5G_ONLY      1    //only support 5g band
#define WIFI_BAND_DUAL         2    //only support 2g&5g band
#define WIFI_BAND_TRIPLE       3    //only support 2g&5g&6g band

//wifi deinit flag
#define WIFI_DEINIT_FLAG_NET        (0x01 << 0)     // deinit net al and tcpip stack

/* =========================================================================
 * Wi-Fi/BT Coexistence Protocol Bits
 * Used for runtime feature injection between MCU and LMAC.
 * ========================================================================= */
/* Protect incoming STA connections when we are in SoftAP/P2P-GO mode */
#define COEX_FEAT_FLAG_SOFTAP_CONN_PROT   (1 << 0)

#ifdef __cplusplus
}
#endif

#endif /* WIFI_DEF_H */
