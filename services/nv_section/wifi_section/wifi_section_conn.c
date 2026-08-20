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

#include <stdint.h>
#include <string.h>

#include "hal_trace.h"
#include "wifi_section.h"
#include "wifi_section_conn.h"

static WIFI_SECTION_CONN_INFO_T* wifi_section_conn_info_p = NULL;

int wifi_section_conn_init() {
    if (NULL == wifi_section_conn_info_p) {
        wifi_section_conn_info_p = &(wifi_section_p->wifi_conn_info);
    }
    return 0;
}

int wifi_section_conn_get_ptr(void** ptr, int* size) {
    if (!ptr) { TRACE(0, "Err: !ptr"); return -1; }
    if (!size) { TRACE(0, "Err: !size"); return -1; }

    *ptr = wifi_section_conn_info_p;
    *size = sizeof(WIFI_SECTION_CONN_INFO_T);
    return 0;
}

int wifi_section_conn_set_config_by_index(int index, struct bwifi_quick_connect_config config, uint8_t type) {
    if (!wifi_section_conn_info_p) { TRACE(0, "Err: !wifi_section_conn_info_p"); return -1; }
    if (index < 0 || index >= WIFI_SECTION_CONN_MAX_CONFIG_COUNT) { TRACE(0, "Err: index invalid"); return -1; }
    if (type >= WIFI_SECTION_CONN_TYPE_COUNT) { TRACE(0, "Err: type invalid"); return -1; }

    WIFI_SECTION_CONN_CONFIG_ITEM_T* conn_config = &(wifi_section_conn_info_p->config_list[index]);
    // disable the MPU protection for write operation
    uint32_t lock = wifi_section_pre_write_operation();
    // update the enable state
    conn_config->config = config;
    conn_config->type = type;
    conn_config->is_used = 1;
    wifi_section_conn_info_p->curr_index = index;
    wifi_section_update_runtime_userdata();
    // enable the MPU protection after the write operation
    wifi_section_post_write_operation(lock);
    return 0;
}

int wifi_section_conn_set_config(struct bwifi_quick_connect_config config, uint8_t type) {
    if (!wifi_section_conn_info_p) { TRACE(0, "Err: !wifi_section_conn_info_p"); return -1; }
    if (type >= WIFI_SECTION_CONN_TYPE_COUNT) { TRACE(0, "Err: type invalid"); return -1; }

    int is_found = 0;
    int index = 0;
    WIFI_SECTION_CONN_CONFIG_ITEM_T* conn_config = NULL;
    for (int i = 0; i < WIFI_SECTION_CONN_MAX_CONFIG_COUNT; i++) {
        if (wifi_section_conn_info_p->config_list[i].is_used == 0) {
            is_found = 1;
            index = i;
            conn_config = &(wifi_section_conn_info_p->config_list[index]);
            break;
        }
    }
    if (!is_found) { TRACE(0, "Err: no unused index"); return -1; }

    // disable the MPU protection for write operation
    uint32_t lock = wifi_section_pre_write_operation();
    // update the enable state
    conn_config->config = config;
    conn_config->type = type;
    conn_config->is_used = 1;
    wifi_section_conn_info_p->curr_index = index;
    wifi_section_update_runtime_userdata();
    // enable the MPU protection after the write operation
    wifi_section_post_write_operation(lock);
    return 0;
}

int wifi_section_conn_get_config_by_index(int index, struct bwifi_quick_connect_config* config, uint8_t* type) {
    if (!wifi_section_conn_info_p) { TRACE(0, "Err: !wifi_section_conn_info_p"); return -1; }
    if (index < 0 || index >= WIFI_SECTION_CONN_MAX_CONFIG_COUNT) { TRACE(0, "Err: index %d invalid", index); return -1; }
    if (!config) { TRACE(0, "Err: !config"); return -1; }
    if (!type) { TRACE(0, "Err: !type"); return -1; }

    memset(config, 0, sizeof(struct bwifi_quick_connect_config));
    WIFI_SECTION_CONN_CONFIG_ITEM_T* conn_config = &(wifi_section_conn_info_p->config_list[index]);
    if (conn_config->is_used == 0) { return 0; }
    (*config) = conn_config->config;
    (*type) = conn_config->type;
    return 0;
}

int wifi_section_conn_del_config_by_index(int index) {
    if (index < 0 || index >= WIFI_SECTION_CONN_MAX_CONFIG_COUNT) { TRACE(0, "Err: index invalid"); return -1; }
    if (!wifi_section_conn_info_p) { TRACE(0, "Err: !wifi_section_conn_info_p"); return -1; }

    WIFI_SECTION_CONN_CONFIG_ITEM_T* conn_config = &(wifi_section_conn_info_p->config_list[index]);
    if (conn_config->is_used == 0) { return 0; }

    // disable the MPU protection for write operation
    uint32_t lock = wifi_section_pre_write_operation();
    // update the enable state
    conn_config->is_used = 0;
    memset(&(conn_config->config), 0, sizeof(struct bwifi_quick_connect_config));
    conn_config->type = WIFI_SECTION_CONN_TYPE_COUNT;
    wifi_section_update_runtime_userdata();
    // enable the MPU protection after the write operation
    wifi_section_post_write_operation(lock);
    return 0;
}

int wifi_section_conn_del_all_config() {
    if (!wifi_section_conn_info_p) { TRACE(0, "Err: !wifi_section_conn_info_p"); return -1; }

    // disable the MPU protection for write operation
    uint32_t lock = wifi_section_pre_write_operation();
    // update the enable state
    memset(wifi_section_conn_info_p->config_list, 0, sizeof(wifi_section_conn_info_p->config_list));
    wifi_section_conn_info_p->curr_index = 0;
    wifi_section_update_runtime_userdata();
    // enable the MPU protection after the write operation
    wifi_section_post_write_operation(lock);
    return 0;
}

int wifi_section_conn_get_config_list_used_count() {
    if (!wifi_section_conn_info_p) { TRACE(0, "Err: !wifi_section_conn_info_p"); return -1; }

    int used_count = 0;
    for (int i = 0; i < WIFI_SECTION_CONN_MAX_CONFIG_COUNT; i++) {
        if (wifi_section_conn_info_p->config_list[i].is_used == 1) { used_count++; }
    }
    return used_count;
}

int wifi_section_conn_index_is_used(int index) {
    if (!wifi_section_conn_info_p) { TRACE(0, "Err: !wifi_section_conn_info_p"); return -1; }

    return wifi_section_conn_info_p->config_list[index].is_used;
}

int wifi_section_conn_get_curr_index() {
    if (!wifi_section_conn_info_p) { TRACE(0, "Err: !wifi_section_conn_info_p"); return -1; }

    return wifi_section_conn_info_p->curr_index;
}

void wifi_section_conn_show() {
    if (!wifi_section_conn_info_p) { TRACE(0, "Err: !wifi_section_conn_info_p"); return; }

    WIFI_SECTION_CONN_CONFIG_ITEM_T* conn_config = NULL;
    TRACE(0, "curr_index: %d", wifi_section_conn_info_p->curr_index);
    for (int i = 0; i < WIFI_SECTION_CONN_MAX_CONFIG_COUNT; i++) {
        conn_config = &(wifi_section_conn_info_p->config_list[i]);
        TRACE(0, "%d(used %d):", i, conn_config->is_used);
        TRACE(0, "  [ssid] %s", conn_config->config.config.ssid);
        TRACE(0, "  [pwd] %s", conn_config->config.config.passwd);
        TRACE(0, "  [type] %d %s", conn_config->type, wifi_section_conn_type_to_string(conn_config->type));
        TRACE(0, "  [hidden] %d", conn_config->config.config.hidden);
        TRACE(0, "  [channel] %d", conn_config->config.channel);
    }
}
