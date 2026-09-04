/***************************************************************************
 *
 * Copyright 2020-2030 BES.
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
#include "findmy_api_bt_ble.h"
#include "findmy_api_system.h"
#include "factory_section.h"
#include "bes_gap_api.h"
#include "gap_service.h"
#include "gap_i.h"
#include "smp_i.h"
#include "app_ble.h"
#include "app_bt.h"
#include "bt_if.h"
#include "app_ble_findmy.h"
#include "bta_bt_api.h"
#include "app_ble_adv.h"
#ifdef IBRT
#include "bts_tws_api.h"
#endif

// #define FINDMY_DEBUG

/**********************************BLE API***********************************/

void findmy_api_ble_start_disconnect(uint8_t conidx)
{
    bes_ble_gap_start_disconnect(conidx);
}

void findmy_api_ble_refresh_adv(void)
{
    ble_findmy_adv_refresh();
}

int findmy_api_ble_get_peer_solved_addr(uint8_t conidx, uint8_t *addr_type, uint8_t *addr)
{
    ble_bdaddr_t peer_addr = {0};
    if (app_ble_get_peer_solved_addr(conidx, &peer_addr) == false) {
        return -1;
    }
    *addr_type = peer_addr.addr_type;
    memcpy(addr, peer_addr.addr, 6);
    return 0;
}

void findmy_api_update_conn_ltk(uint8_t conidx, uint8_t *ltk)
{
    gap_conn_item_t *conn = gap_get_conn_item(app_ble_get_conhdl_from_conidx(conidx));
    if (conn)
    {
        smp_conn_item_t *smp = conn->smp_conn;
        if (smp) {
            memcpy(smp->key_data.ltk, ltk, 16);
        }
    }
    else
    {
        FINDMY_TRACE(0, "%s err:: invalid conidx %d", __func__, conidx);
    }
}

uint8_t *findmy_api_ble_get_local_name(void)
{
    return factory_section_get_ble_name();
}

uint8_t *findmy_api_ble_get_local_addr(void)
{
    return factory_section_get_ble_address();
}

void findmy_api_ble_delete_all_entry(void)
{
    nv_record_ble_delete_findmy_record();
}

void findmy_api_ble_send_debug_data(uint8_t condix, uint8_t *data, uint16_t data_len)
{
#ifdef FINDMY_DEBUG
    ble_findmy_send_debug_data(condix, data, data_len);
#endif
}

void findmy_api_bleadv_add_service_data(void *buf, uint16_t service_uuid, uint8_t *data, uint16_t data_len)
{
    gap_dt_add_service_data((gap_dt_buf_t *)buf, service_uuid, data, data_len);
}

void findmy_api_bleadv_add_name(void *buf, bool use_legacy_pdu, const char *name)
{
    gap_dt_add_local_le_name((gap_dt_buf_t *)buf, use_legacy_pdu, name);
}

void findmy_api_bleadv_add_manu_data(void *buf, uint16_t company_id, uint8_t *data, uint16_t data_len)
{
    gap_dt_add_manufacturer_data((gap_dt_buf_t *)buf, company_id, data, data_len);
}

bool findmy_api_bleadv_is_allowed(void)
{
    if (ble_adv_is_allowed()) {
        return true;
    }
    return false;
}

/***********************************BT API***********************************/

void findmy_api_bt_set_access_mode(enum FINDMY_BT_ACCESS_MODE_E access_mode)
{
    uint8_t mode = FINDMY_BT_INVALID_MODE;
    switch (access_mode) {
        case FINDMY_BT_NOT_ACCESSIBLE:
            mode = BTIF_BAM_NOT_ACCESSIBLE;
            break;
        case FINDMY_BT_DISCOVERABLE_ONLY:
            mode = BTIF_BAM_DISCOVERABLE_ONLY;
            break;
        case FINDMY_BT_CONNECTABLE_ONLY:
            mode = BTIF_BAM_CONNECTABLE_ONLY;
            break;
        case FINDMY_BT_GENERAL_ACCESSIBLE:
            mode = BTIF_BAM_GENERAL_ACCESSIBLE;
            break;
        case FINDMY_BT_LIMITED_ACCESSIBLE:
            mode = BTIF_BAM_LIMITED_ACCESSIBLE;
            break;
        default:
            break;
    }
    if (mode != FINDMY_BT_INVALID_MODE) {
        app_bt_set_access_mode(mode);
    }
}

bool findmy_api_bt_update_name(void)
{
    static bool bt_name_updated = false;
    char *bt_name = (char *)factory_section_get_bt_name();
    if (bt_name_updated == false) {
        const char *suffix = " - Find My";
        // uint16_t new_name_len = strlen(bt_name) + strlen(suffix) + 1;
        char new_bt_name[270] = {0};
        memcpy(new_bt_name, bt_name, strlen(bt_name));
        memcpy(new_bt_name + strlen(bt_name), suffix, strlen(suffix));
        bta_bt_set_local_name((const char *)new_bt_name, strlen(new_bt_name) + 1);
        bt_name_updated = true;
        FINDMY_TRACE(0, "update name: %s", new_bt_name);
    } else {
        bta_bt_set_local_name((const char *)bt_name, strlen(bt_name) + 1);
        bt_name_updated = false;
        FINDMY_TRACE(0, "origin name: %s", bt_name);
    }
    FINDMY_TRACE(0, "%s state %d", __func__, bt_name_updated);
    return bt_name_updated;
}

void findmy_api_bt_update_name_directly(const char *name, uint8_t len)
{
    bta_bt_set_local_name(name, len);
}

bool findmy_api_bt_is_mobile_android(const bt_bdaddr_t *addr)
{
    bool ret = false;

#ifdef BT_DIP_SUPPORT
    ret = btif_dip_check_is_ios_device(addr);
#endif

    return ret;
}
