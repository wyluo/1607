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
#ifndef WIFI_P2P_GO_H
#define WIFI_P2P_GO_H

#include "plat_types.h"

struct wifi_p2p_go_info {
    int  group_ssid;
    char group_password[33];
    int  gc_num;
};

enum {
    WIFI_P2P_GO_PERSISTENT = 0,
    WIFI_P2P_GO_ENABLD,
    WIFI_P2P_GO_START,
};

int wifi_p2p_go_get_flag(void);
void wifi_p2p_go_set_flag(u8 bit);
void wifi_p2p_go_clr_flag(u8 bit);
void wifi_p2p_go_clr_all_flag(void);
bool wifi_p2p_go_check_flag(u8 bit);
int wifi_p2p_go_connect(int delay);
int wifi_p2p_go_stop(void);
int wifi_p2p_go_del_station(u8 *mac);
int wifi_p2p_go_init(void);
int wifi_p2p_go_deinit(void);
#endif /* WIFI_P2P_GO_H */
