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
#ifndef WIFI_P2P_INFO_H
#define WIFI_P2P_INFO_H

#include "plat_types.h"

#define P2P_DEV_CAPAB_SERVICE_DISCOVERY         BIT(0)
#define P2P_DEV_CAPAB_CLIENT_DISCOVERABILITY    BIT(1)
#define P2P_DEV_CAPAB_CONCURRENT_OPER           BIT(2)
#define P2P_DEV_CAPAB_INFRA_MANAGED             BIT(3)
#define P2P_DEV_CAPAB_DEVICE_LIMIT              BIT(4)
#define P2P_DEV_CAPAB_INVITATION_PROCEDURE      BIT(5)

#define P2P_GROUP_CAPAB_GROUP_OWNER             BIT(0)
#define P2P_GROUP_CAPAB_PERSISTENT_GROUP        BIT(1)
#define P2P_GROUP_CAPAB_GROUP_LIMIT             BIT(2)
#define P2P_GROUP_CAPAB_INTRA_BSS_DIST          BIT(3)
#define P2P_GROUP_CAPAB_CROSS_CONN              BIT(4)
#define P2P_GROUP_CAPAB_PERSISTENT_RECONN       BIT(5)
#define P2P_GROUP_CAPAB_GROUP_FORMATION         BIT(6)
#define P2P_GROUP_CAPAB_IP_ADDR_ALLOCATION      BIT(7)

int wifi_p2p_info_set_peer(u8 *mac_addr, char *info);
int wifi_p2p_info_get_peer_wps_stat(u8 *mac_addr);
char *wifi_p2p_info_get_peer_oper_ssid(u8 *mac_addr);
int wifi_p2p_info_get_peer_oper_freq(u8 *mac_addr);
u8 *wifi_p2p_info_get_cur_peer_mac(void);
u8 wifi_p2p_info_get_peer_dev_capab(void);
u8 wifi_p2p_info_get_peer_group_capab(void);
int wifi_p2p_info_init(void);
int wifi_p2p_info_deinit(void);
#endif /* WIFI_P2P_INFO_H */
