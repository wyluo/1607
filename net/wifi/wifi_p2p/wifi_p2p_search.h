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
#ifndef WIFI_P2P_SEARCH_H
#define WIFI_P2P_SEARCH_H

#include "plat_types.h"

enum {
    /* P2P seach state machine */
    WIFI_P2P_SEARCH_IDLE                        = 0,
    /* P2P find stat */
    WIFI_P2P_SEARCH_START_FIND,
    /* P2P listen stat */
    WIFI_P2P_SEARCH_START_LISTEN,
};

enum {
    WIFI_P2P_SEARCH_FLAG_TIME_SELF_TRIGGER       = 0,
    WIFI_P2P_SEARCH_FLAG_LISTEN,
    WIFI_P2P_SEARCH_FLAG_FIND,
};

int wifi_p2p_search_get_stat(void);
int wifi_p2p_search_set_stat(int stat);
int wifi_p2p_search_get_flag(void);
void wifi_p2p_search_set_flag(u8 bit);
void wifi_p2p_search_clr_flag(u8 bit);
void wifi_p2p_search_clr_all_flag(void);
bool wifi_p2p_search_check_flag(u8 bit);
void wifi_p2p_search_start_listen(void);
void wifi_p2p_search_stop_listen(void);
bool wifi_p2p_search_can_search(void);
void wifi_p2p_search_start_find(void);
void wifi_p2p_search_stop_find(void);
void wifi_p2p_search_init(void);
void wifi_p2p_search_deinit(void);
#endif /* WIFI_P2P_SEARCH_H */
