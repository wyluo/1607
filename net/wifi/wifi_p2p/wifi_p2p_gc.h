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
#ifndef WIFI_P2P_GC_H
#define WIFI_P2P_GC_H

#include "plat_types.h"

enum {
    WIFI_P2P_GC_PERSISTENT = 0,
    WIFI_P2P_GC_ENABLD,
    WIFI_P2P_GC_CONNECTED,
    WIFI_P2P_GC_RECONNECT,
    WIFI_P2P_GC_TERMINATE,
};

int wifi_p2p_gc_get_flag(void);
void wifi_p2p_gc_set_flag(u8 bit);
void wifi_p2p_gc_clr_flag(u8 bit);
void wifi_p2p_gc_clr_all_flag(void);
bool wifi_p2p_gc_check_flag(u8 bit);
int wifi_p2p_gc_connect(void);
int wifi_p2p_gc_disconnect(void);
int wifi_p2p_gc_init(void);
int wifi_p2p_gc_deinit(void);
#endif /* WIFI_P2P_GC_H */
