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
#include "bthost_logger.h"

#if (BLE_ROLESWITCH_ENABLED)

#if (BLE_AUDIO_ENABLED) || (BLE_SEEMLESS_ENABLED)
#error 'Do not support ble role switch when lea or le seemless are enabled'
#endif

#include "bluetooth.h"

#include "app_ble.h"
#include "app_bt.h"
#include "ble_rs_app.h"

#include "nvrecord_extension.h"
#include "nvrecord_ble.h"
#include "nvrecord_bt.h"

#include "bluetooth_nv_mgr.h"

#include "gap_service.h"
#include "gap_i.h"
#include "gaf_service.h"

#include "bts_core_if.h"
#include "bts_tws_api.h"

/* DEFINITIONS */

/* ENUMERATIONS */
enum ble_rs_app_tws_sync_op
{
    BLE_RS_APP_TWS_SYNC_OP_BT_RECORD = 0,
    BLE_RS_APP_TWS_SYNC_OP_LE_RECORD = 1,
    BLE_RS_APP_TWS_SYNC_OP_SYNC_LE = 2,
    BLE_RS_APP_TWS_SYNC_OP_SYNC_IRK = 3,
};

/* STRUCTURES */
typedef struct ble_rs_app_info
{
    uint8_t addr[6];
    uint8_t ltk[16];
    uint8_t irk[16];
    uint8_t local_rand[8];
    uint16_t local_ediv;
    uint8_t bond_info_bf;
    uint8_t padding[3];
} ble_rs_app_sync_t;

struct ble_rs_app_information
{
    bool adv_enable;
} *p_rs_app_info = NULL;

/* DECLARATIONS */
static void ble_rs_app_smp_requirements_modify(uint16_t connhdl, ble_smp_require_t *p_requirements);
static void ble_rs_app_get_specific_irk_ia_handler(uint16_t connhdl, uint8_t **p_irk, bt_bdaddr_t **p_ia);
static void ble_rs_app_global_handler_ind(ble_event_t *event, void *output);
static void ble_rs_app_tws_sync_record_info(bool is_bt, uint8_t *p_buf, uint16_t len);

/* FUNCTIONS */
int ble_rs_app_init(void)
{
    DEBUG_INFO(1, "%s", __func__);

    if (p_rs_app_info != NULL)
    {
        return BT_STS_SUCCESS;
    }

    p_rs_app_info = (struct ble_rs_app_information *)bes_bt_buf_malloc(sizeof(struct ble_rs_app_information));

    if (p_rs_app_info == NULL)
    {
        return BT_STS_NO_RESOURCES;
    }

    memset(p_rs_app_info, 0, sizeof(*p_rs_app_info));

    p_rs_app_info->adv_enable = true;
    // SMP requirements modify
    app_ble_smp_require_modify_callback_register(ble_rs_app_smp_requirements_modify);
    // IRK/IA speicifc for handle connection
    app_ble_smp_get_specifc_irk_ia_callback_register(ble_rs_app_get_specific_irk_ia_handler);
    // LE event
    app_ble_core_register_global_handler_ind(ble_rs_app_global_handler_ind);

    return BT_STS_SUCCESS;
}

int ble_rs_app_deinit(void)
{
    if (p_rs_app_info == NULL)
    {
        return BT_STS_SUCCESS;
    }

    // SMP requirements modify
    app_ble_smp_require_modify_callback_register(NULL);
    // IRK/IA speicifc for handle connection
    app_ble_smp_get_specifc_irk_ia_callback_register(NULL);
    // Add ble record to nv before handler
    app_ble_gap_add_record_modify_callback_register(NULL);
    // Get nv record callback
    app_ble_gap_get_specifc_record_callback_register(NULL);
    // LE event deregister
    app_ble_core_unregister_global_handler_ind(ble_rs_app_global_handler_ind);

    bes_bt_buf_free(p_rs_app_info);
    p_rs_app_info = NULL;

    return BT_STS_SUCCESS;
}

static void ble_rs_app_smp_pairing_completed_handler(uint8_t conidx)
{
    gap_conn_item_t *conn = gap_get_conn_item(gap_zero_based_ble_conidx_as_hdl(conidx));

    if (conn == NULL)
    {
        DEBUG_VERBOSE(0, "%s err conidx = %d", __func__, conidx);
        return;
    }

    BleDevicePairingInfo pair_info = {0};
    BLE_ADDR_INFO_T peer_le_addr = {.addr_type = (conn->sec.peer_type & 0x01)};
    memcpy(peer_le_addr.addr, &conn->sec.peer_addr, sizeof(bt_bdaddr_t));
    if (nv_record_blerec_get_paired_dev_from_addr(&pair_info, &peer_le_addr))
    {
        if (bts_tws_if_is_tws_link_connected() == false)
        {
            pair_info.bond_info_bf |= CO_BIT_MASK(BONDED_SMP_NOT_SYNCED);
            bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_CTKD_OVER_BREDR, &pair_info);
            return;
        }

        ble_rs_app_tws_sync_record_info(false, (uint8_t *)&pair_info, sizeof(pair_info));
    }
    else
    {
        DEBUG_ERROR(1, "%s err can not find ble record", __func__);
    }
}

static void ble_rs_app_smp_key_ctkd_derived_handler(bool is_linkkey, const bt_bdaddr_t *ia_addr)
{
    if (is_linkkey == true)
    {
        btif_device_record_t record = {{{0}}, 0};

        if (nv_record_ddbrec_find(ia_addr, &record) != BT_STS_SUCCESS)
        {
            DEBUG_INFO(0, "%s invalid bt record", __func__);
            return;
        }

        ble_rs_app_tws_sync_record_info(true, (uint8_t *)&record, sizeof(record));
    }
    else
    {
        BleDevicePairingInfo pair_info = {0};
        BLE_ADDR_INFO_T addr = {{0}, 0};

        memcpy(addr.addr, ia_addr, sizeof(*ia_addr));

        if (nv_record_blerec_get_paired_dev_from_addr(&pair_info, (BLE_ADDR_INFO_T *)&addr) == false)
        {
            DEBUG_INFO(0, "%s invalid le record", __func__);
            return;
        }

        if (bts_tws_if_is_tws_link_connected() == false)
        {
            pair_info.bond_info_bf |= CO_BIT_MASK(BONDED_SMP_NOT_SYNCED);
            bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_CTKD_OVER_BREDR, &pair_info);
            return;
        }

        ble_rs_app_tws_sync_record_info(false, (uint8_t *)&pair_info, sizeof(pair_info));
    }
}

static void ble_rs_app_smp_requirements_modify(uint16_t connhdl, ble_smp_require_t *p_requirements)
{
    gap_conn_item_t *conn = gap_get_conn_item(connhdl);

    if (conn == NULL || conn->conn_type == HCI_CONN_TYPE_BT_ACL)
    {
        return;
    }

    p_requirements->init_key_dist |= GAP_KDIST_LINKKEY;
    p_requirements->resp_key_dist |= GAP_KDIST_LINKKEY;
}

static void ble_rs_app_get_specific_irk_ia_handler(uint16_t connhdl, uint8_t **p_irk, bt_bdaddr_t **p_ia)
{
    gap_conn_item_t *conn = gap_get_conn_item(connhdl);

    if (conn == NULL)
    {
        return;
    }

    DEBUG_VERBOSE(1, "%s %p %d", __func__, conn, conn->conn_type);

    if (p_irk != NULL)
    {
        if (conn != NULL)
        {
            *p_irk = (uint8_t *)gap_get_local_irk();
        }
        else
        {
            DEBUG_INFO(1, "Error conn null can not send local irk!!!");
        }
    }

    if (p_ia != NULL)
    {
        if (conn != NULL)
        {
            *p_ia = (bt_bdaddr_t *)gap_hci_bt_address();
        }
        else
        {
            DEBUG_INFO(1, "Error conn null can not send local ia!!!");
        }
    }
}

static void ble_rs_app_global_handler_ind(ble_event_t *event, void *output)
{
    const ble_event_handled_t *p = &(event->p);

    switch (event->evt_type)
    {
        case BLE_SMP_PAIRING_CMP_EVENT:
        {
            ble_rs_app_smp_pairing_completed_handler(p->pair_cmp_handled.conidx);
        }
        break;
        case BLE_SMP_CTKD_KEY_DERIVED_EVENT:
        {
            ble_rs_app_smp_key_ctkd_derived_handler(
                p->ctkd_key_derived.is_linkkey, &p->ctkd_key_derived.peer_addr);
        }
        break;
        default:
            break;
    }
}

static void ble_rs_app_tws_sync_info(void)
{
    uint8_t sync_info_buf[sizeof(ble_rs_app_sync_t) * BLE_RECORD_NUM + 1] = {BLE_RS_APP_TWS_SYNC_OP_SYNC_LE};
    ble_rs_app_sync_t *p_sync_info = (ble_rs_app_sync_t *)(sync_info_buf + 1);
    memset(p_sync_info, 0, sizeof(sync_info_buf) - 1);
    uint8_t i = 0;
    uint8_t j = 0;
    NV_RECORD_PAIRED_BLE_DEV_INFO_T *dev_info = nv_record_blerec_get_ptr();
    BleDeviceinfo *record = NULL;
    uint32_t count = dev_info->saved_list_num;
    for (i = 0; i < count; i++)
    {
        record = dev_info->ble_nv + i;

        if ((record->pairingInfo.bond_info_bf & CO_BIT_MASK(BONDED_SMP_NOT_SYNCED)) &&
                record->pairingInfo.peer_addr.addr_type == 0 &&
                record->pairingInfo.LTK[0] != 0 &&
                record->pairingInfo.IRK[0] != 0)
        {
            memcpy(p_sync_info[j].addr, record->pairingInfo.peer_addr.addr, 6);
            if (record->pairingInfo.bond_info_bf & CO_BIT_MASK(BONDED_SECURE_CONNECTION))
            {
                memcpy(p_sync_info[j].ltk, record->pairingInfo.LTK, GAP_KEY_LEN);
            }
            else
            {
                memcpy(p_sync_info[j].ltk, record->pairingInfo.LOCAL_LTK, GAP_KEY_LEN);
            }
            memcpy(p_sync_info[j].irk, record->pairingInfo.IRK, GAP_KEY_LEN);
            p_sync_info[j].bond_info_bf = record->pairingInfo.bond_info_bf;
            p_sync_info[j].local_ediv = record->pairingInfo.LOCAL_EDIV;
            memcpy(p_sync_info[j].local_rand, record->pairingInfo.LOCAL_RANDOM, 8);
            j++;
        }
    }

    tws_ctrl_send_cmd(APP_TWS_CMD_SEND_DEMO_APP_INFO, (uint8_t *)sync_info_buf, j * sizeof(ble_rs_app_sync_t) + 1);
}

static void ble_rs_app_tws_sync_record_info(bool is_bt, uint8_t *p_buf, uint16_t len)
{
    uint8_t *p_info = bes_bt_buf_malloc(len + 1);

    if (p_info == NULL)
    {
        return;
    }

    p_info[0] = is_bt ? BLE_RS_APP_TWS_SYNC_OP_BT_RECORD : BLE_RS_APP_TWS_SYNC_OP_LE_RECORD;
    memcpy(p_info + 1, p_buf, len);

    tws_ctrl_send_cmd(APP_TWS_CMD_SEND_DEMO_APP_INFO, p_info, len + 1);

    bes_bt_buf_free(p_info);
}

static void ble_rs_app_tws_sync_irk_info(void)
{
    if (bts_tws_if_is_nv_master() == false)
    {
        return;
    }

    uint8_t irk_info_buf[GAP_KEY_LEN + sizeof(uint8_t)] = {BLE_RS_APP_TWS_SYNC_OP_SYNC_IRK};

    memcpy(irk_info_buf + sizeof(uint8_t), gap_get_local_irk(), GAP_KEY_LEN);

    tws_ctrl_send_cmd(APP_TWS_CMD_SEND_DEMO_APP_INFO, irk_info_buf, sizeof(irk_info_buf));
}

static void ble_rs_app_tws_recv_bt_record(uint8_t *p_info, uint16_t len)
{
    DEBUG_INFO(1, "%s len = %d", __func__, len);

    if (len >= sizeof(btif_device_record_t))
    {
        btif_device_record_t *record = (btif_device_record_t *)(p_info);
        bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_CTKD_OVER_LE, record);
    }
}

static void ble_rs_app_tws_recv_le_record(uint8_t *p_info, uint16_t len)
{
    DEBUG_INFO(1, "%s len = %d", __func__, len);

    if (len >= sizeof(BleDevicePairingInfo))
    {
        BleDevicePairingInfo *record = (BleDevicePairingInfo *)(p_info);

        bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_CTKD_OVER_BREDR, record);

        app_ble_add_devices_info_to_resolving();
    }
}

static void ble_rs_app_tws_recv_le_info(uint8_t *p_info, uint16_t len)
{
    BleDevicePairingInfo record;

    uint8_t size = len / sizeof(ble_rs_app_sync_t);
    uint8_t i = 0;

    ble_rs_app_sync_t *p_info_list = (ble_rs_app_sync_t *)p_info;

    while (i < size)
    {
        memset(&record, 0, sizeof(record));

        record.peer_addr.addr_type = 0;
        record.enc_key_size = GAP_KEY_LEN;
        record.bond_info_bf |= (p_info_list[i].bond_info_bf & (~CO_BIT_MASK(BONDED_SMP_NOT_SYNCED)));
        memcpy(record.peer_addr.addr, p_info_list[i].addr, sizeof(bt_bdaddr_t));
        memcpy(record.IRK, p_info_list[i].irk, GAP_KEY_LEN);
        if (record.bond_info_bf & CO_BIT_MASK(BONDED_SECURE_CONNECTION))
        {
            memcpy(record.LTK, p_info_list[i].ltk, GAP_KEY_LEN);
        }
        else
        {
            memcpy(record.LOCAL_LTK, p_info_list[i].ltk, GAP_KEY_LEN);
        }
        record.LOCAL_EDIV = p_info_list[i].local_ediv;
        memcpy(record.LOCAL_RANDOM, p_info_list[i].local_rand, 8);
        bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_CTKD_OVER_BREDR, &record);
        i++;
    }

    if (size > 0)
    {
        app_ble_add_devices_info_to_resolving();
    }
}

static void ble_rs_app_tws_recv_irk_info(uint8_t *p_info, uint16_t len)
{
    uint8_t *irk = p_info;
    uint8_t tmp_buf[sizeof(BLE_BASIC_INFO_T) + offsetof(NV_RECORD_PAIRED_BLE_DEV_INFO_T, self_info)] = {0};

    if (len < GAP_KEY_LEN || bts_tws_if_is_nv_master() == true)
    {
        return;
    }

    NV_RECORD_PAIRED_BLE_DEV_INFO_T *local_self_info = nv_record_blerec_get_ptr();

    if (local_self_info == NULL)
    {
        return;
    }

    if (memcmp(local_self_info->self_info.ble_irk, irk, GAP_KEY_LEN) == 0)
    {
        return;
    }

    NV_RECORD_PAIRED_BLE_DEV_INFO_T *recv_self_info = (NV_RECORD_PAIRED_BLE_DEV_INFO_T *)tmp_buf;

    memcpy(&(recv_self_info->self_info), &(local_self_info->self_info), sizeof(BLE_BASIC_INFO_T));
    memcpy(recv_self_info->self_info.ble_irk, irk, GAP_KEY_LEN);

    nv_record_extension_update_tws_ble_info(recv_self_info);
    app_ble_set_local_irk(irk);

    app_ble_add_devices_info_to_resolving();
}

void ble_rs_app_tws_sync_info_receive_handler(uint8_t *p_info, uint16_t len)
{
    uint8_t op = *p_info;

    switch (op)
    {
        case BLE_RS_APP_TWS_SYNC_OP_BT_RECORD:
        {
            ble_rs_app_tws_recv_bt_record(p_info + 1, len - 1);
        }
        break;
        case BLE_RS_APP_TWS_SYNC_OP_LE_RECORD:
        {
            ble_rs_app_tws_recv_le_record(p_info + 1, len - 1);
        }
        break;
        case BLE_RS_APP_TWS_SYNC_OP_SYNC_LE:
        {
            ble_rs_app_tws_recv_le_info(p_info + 1, len - 1);
        }
        break;
        case BLE_RS_APP_TWS_SYNC_OP_SYNC_IRK:
        {
            ble_rs_app_tws_recv_irk_info(p_info + 1, len - 1);
        }
        break;
        default:
            break;
    }
}

void ble_rs_app_roleswitch_start(uint8_t curr_ui_role)
{
    DEBUG_INFO(0, "%s curr role %d", __func__, curr_ui_role);

    p_rs_app_info->adv_enable = false;

    app_ble_refresh_adv_state_generic();
}

void ble_rs_app_roleswitch_complete(uint8_t new_ui_role)
{
    DEBUG_INFO(0, "%s new role %d", __func__, new_ui_role);

    gap_set_le_public_address(gap_hci_bt_address());

    if (new_ui_role == BT_IBRT_SLAVE)
    {
        p_rs_app_info->adv_enable = false;

        app_ble_disconnect_all();
    }
    else
    {
        p_rs_app_info->adv_enable = true;

        app_ble_refresh_adv_state_generic();
    }
}

static void ble_rs_app_tws_disconnected(void)
{
    gap_set_le_public_address(gap_hci_bt_address());

    p_rs_app_info->adv_enable = true;
}

static void ble_rs_app_tws_connected(void)
{
    ble_rs_app_tws_sync_irk_info();
    ble_rs_app_tws_sync_info();

    gap_set_le_public_address(gap_hci_bt_address());

    if (bts_core_get_ui_role() == BT_IBRT_SLAVE)
    {
        p_rs_app_info->adv_enable = false;
    }
    else
    {
        p_rs_app_info->adv_enable = true;
    }
}

void ble_rs_app_tws_state_changed(bool connected)
{
    DEBUG_INFO(0, "%s connected %d", __func__, connected);

    if (connected)
    {
        ble_rs_app_tws_connected();
    }
    else
    {
        ble_rs_app_tws_disconnected();
    }
}

bool ble_rs_app_preapre_advertising(ble_adv_activity_t *adv, ble_adv_mgr_state_e state, app_ble_adv_activity_func func)
{
    bool custom_adv_enable = false;
    app_ble_adv_activity_func adv_prepare_func = func;

    if (p_rs_app_info == NULL || p_rs_app_info->adv_enable == false)
    {
        return false;
    }

    adv->user = USER_BLE_DEMO0;

    if (adv_prepare_func != NULL)
    {
        custom_adv_enable = adv_prepare_func(adv);
    }

    return custom_adv_enable;
}

#endif /// BLE_ROLESWITCH_ENABLED