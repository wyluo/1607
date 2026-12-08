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

#ifndef _RWNX_BIGDATA_H_
#define _RWNX_BIGDATA_H_

#include "plat_types.h"
#include "bwifi_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * enum bss_supported_proto - 802.11 mode values
 * @BSS_PROTO_11B:  11b
 * @BSS_PROTO_11G:  11g
 * @BSS_PROTO_11N:  11n
 * @BSS_PROTO_11A:  11a
 * @BSS_PROTO_11AC: 11ac
 * @BSS_PROTO_11AX: 11ax
 * @BSS_PROTO_11BE: 11be
 */
enum bss_supported_proto {
    BSS_PROTO_11B = 0,
    BSS_PROTO_11G,
    BSS_PROTO_11N,
    BSS_PROTO_11A,
    BSS_PROTO_11AC,
    BSS_PROTO_11AX,
    BSS_PROTO_11BE,
};

/**
 * enum bss_antenna_mode - Antenna mode values
 * @BSS_ANT_SISO:       SISO
 * @BSS_ANT_MIMO_2X2:   MIMO 2x2
 * @BSS_ANT_MIMO_3X3:   MIMO 3x3
 * @BSS_ANT_MIMO_4X4:   MIMO 4x4
 * @BSS_ANT_MIMO_6X6:   MIMO 6x6
 * @BSS_ANT_MIMO_8X8:   MIMO 8x8
 * @BSS_ANT_MIMO_16X16: MIMO 16x16
 */
enum bss_antenna_mode {
    BSS_ANT_SISO = 0,
    BSS_ANT_MIMO_2X2,
    BSS_ANT_MIMO_3X3,
    BSS_ANT_MIMO_4X4,
    BSS_ANT_MIMO_6X6,
    BSS_ANT_MIMO_8X8,
    BSS_ANT_MIMO_16X16,
};

/**
 * enum bss_akm_type - AKM (Roaming Method) values
 * @BSS_AKM_NONE:      None
 * @BSS_AKM_OKC:       OKC
 * @BSS_AKM_FT:        FT
 * @BSS_AKM_CCKM:      CCKM
 * @BSS_AKM_ADAPT_11R: Adaptive 11r
 * @BSS_AKM_SAE_FT:    WPA3 SAE-FT
 */
enum bss_akm_type {
    BSS_AKM_NONE = 0,
    BSS_AKM_OKC,
    BSS_AKM_FT,
    BSS_AKM_CCKM,
    BSS_AKM_ADAPT_11R,
    BSS_AKM_SAE_FT,
};

/* 802.11 K/V/R support bitmask definitions */
#define BSS_KVR_11K 0x01
#define BSS_KVR_11V 0x02
#define BSS_KVR_11R 0x04

/* KVIE bitmask definitions */
#define BSS_KVIE_QBSS_LOAD              0x00000001
#define BSS_KVIE_PROXY_ARP              0x00000002
#define BSS_KVIE_TFS                    0x00000004
#define BSS_KVIE_WNM_SLEEP              0x00000008
#define BSS_KVIE_TIM_BROADCAST          0x00000010
#define BSS_KVIE_BTM                    0x00000020
#define BSS_KVIE_DMS                    0x00000040
#define BSS_KVIE_LINK_MEASUREMENT       0x00000080
#define BSS_KVIE_NEIGHBOR_REPORT        0x00000100
#define BSS_KVIE_BEACON_REPORT_PASSIVE  0x00000200
#define BSS_KVIE_BEACON_REPORT_ACTIVE   0x00000400
#define BSS_KVIE_BEACON_REPORT_TABLE    0x00000800
#define BSS_KVIE_BSS_AVG_ACCESS_DELAY   0x00001000

/**
 * struct rwnx_bss_bigdata - The connected BSS info for Big-Data Collection
 */
struct rwnx_bss_bigdata {
    u8 bssid[ETH_ALEN];    /* Connected AP BSSID */
    u8 roam_cnt;           /* Roaming counter */
    u8 akm_suite;          /* Cached AKM suite */
    /* Parsed from Beacon IEs */
    u8 wifi_proto;         /* Supported 802.11 mode from Beacon IE */
    u8 antenna;            /* Antenna mode from Beacon IE */
    u8 mu_mimo;            /* MU-MIMO support from Beacon IE */
    u8 kvr_mode;           /* 11K/V/R bitmask from Beacon IE */
    u8 passpoint;          /* PassPoint version from Beacon IE */
    u8 country[3];         /* 2-letter country code + NUL from Country IE */
    u32 kvie;              /* KVIE bitmask from Beacon IE */
    /* Runtime fields retrieved at disconnect time (sta becomes invalid after) */
    u8 channel;            /* AP channel when disconnect */
    u8 bw;                 /* Bandwidth when disconnect */
    s8 rssi;               /* RSSI of last rx packet before disconnect */
    s8 snr;                /* SNR of last rx packet before disconnect */
    s8 noise;              /* Computed: rssi - snr */
    u32 data_rate;         /* Mbps when disconnect */
    /* Flags */
    bool valid;            /* BSS information is completed and valid */
    bool bcn_parsed;       /* Beacon has been parsed */
};

/* Forward declarations */
struct rwnx_vif;

/**
 * rwnx_bigdata_parse_beacon - Parse the Beacon IEs from the connected AP and store results into the cache
 *
 * @frame: Pointer to the full Beacon frame
 * @len: Length of the Beacon frame
 */
void rwnx_bigdata_parse_beacon(const u8 *frame, u16 len);

/**
 * rwnx_bigdata_on_connected - Cache the connection information of a BSS
 *
 * @vif: Pointer to VIF
 * @bssid: Pointer to the connected AP BSSID (ETH_ALEN bytes)
 * @roamed: Whether this is a firmware roam (true) or the first connection (false)
 */
void rwnx_bigdata_on_connected(struct rwnx_vif *vif,
                               const u8 *bssid, bool roamed);

/**
 * rwnx_bigdata_collect_bss_info - Collect the runtime information at disconnect time
 *
 * @vif: Pointer to VIF
 */
void rwnx_bigdata_collect_bss_info(struct rwnx_vif *vif);

/**
 * rwnx_bigdata_get_last_bss_info - Get last collected BSS information
 *
 * @info: Pointer to bwifi_bss_bigdata struct to fill
 * Returns: 0 on success, -1 if no data collected yet.
 */
int rwnx_bigdata_get_last_bss_info(struct bwifi_bss_bigdata *info);

#ifdef __cplusplus
}
#endif

#endif /* _RWNX_BIGDATA_H_ */
