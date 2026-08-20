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

#ifndef _WIFI_SECTION_CONN_H_
#define _WIFI_SECTION_CONN_H_

#include "bwifi_interface.h"

#define WIFI_SECTION_CONN_MAX_CONFIG_COUNT (4)

typedef enum {
    WIFI_SECTION_CONN_TYPE_AP,
    WIFI_SECTION_CONN_TYPE_P2P,
    WIFI_SECTION_CONN_TYPE_COUNT,
} WIFI_SECTION_CONN_TYPE_E;

#define wifi_section_conn_type_to_string(X) (                              \
    ( (X) == WIFI_SECTION_CONN_TYPE_AP )  ? "WIFI_SECTION_CONN_TYPE_AP"  : \
    ( (X) == WIFI_SECTION_CONN_TYPE_P2P ) ? "WIFI_SECTION_CONN_TYPE_P2P" : \
                                            "?" )

typedef struct {
    struct bwifi_quick_connect_config config;
    uint8_t type;
    uint8_t is_used;
} WIFI_SECTION_CONN_CONFIG_ITEM_T;

typedef struct {
    WIFI_SECTION_CONN_CONFIG_ITEM_T config_list[WIFI_SECTION_CONN_MAX_CONFIG_COUNT];
    int curr_index;
} WIFI_SECTION_CONN_INFO_T;

int wifi_section_conn_init();
int wifi_section_conn_get_ptr(void** ptr, int* size);
int wifi_section_conn_set_config_by_index(int index, struct bwifi_quick_connect_config config, uint8_t type);
int wifi_section_conn_set_config(struct bwifi_quick_connect_config config, uint8_t type);
int wifi_section_conn_get_config_by_index(int index, struct bwifi_quick_connect_config* config, uint8_t* type);
int wifi_section_conn_del_config_by_index(int index);
int wifi_section_conn_del_all_config();
int wifi_section_conn_get_config_list_used_count();
int wifi_section_conn_index_is_used(int index);
int wifi_section_conn_get_curr_index();
void wifi_section_conn_show();

#endif  // _WIFI_SECTION_CONN_H_