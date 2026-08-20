/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifdef CUSTOMER_ADAPTER_HM_SUPPORT

#include <stdint.h>
#include <cstring>

#include "bes_hm_lib_adapter.h"

#include "bes_hm_adapt_svc_base.h"
#include "bes_hm_adapt_logger.h"

#include "bes_hm_adapt_if.h"

#include "nvrecord_ble.h"

#include "bt_lea_types.h"
#include "bta_ble_api.h"
#include "bts_lea_api.h"


#define HM_LOG_LEVEL HM_LOG_LEVEL_DEBUG
#define HM_LOG_TAG "HM_LE"


#if BLE_AUDIO_ENABLED

#define CODEC_FORMAT_mSBC   (0x05)
#define CODEC_FORMAT_LC3    (0x06)

hm_adapt_le_svc_info_t g_hm_adapt_le_svc_info[BLE_CONNECTION_MAX];

static void hm_adapt_lea_connection_state_cb(uint8_t con_lid, bt_lea_conn_state_t state)
{
    switch (state.acl_state)
    {
    case BT_LEA_ACL_CONNECTED:
    {
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_CONNECTED, con_lid);
    }
    break;
    case BT_LEA_ACL_DISCONNECTED:
    {
        bool is_mcp_connected = HM_ADAPT_LE_SVC_IS_CONNECTED(con_lid, HM_ADAPT_SVC_TYPE_MCP);
        bool is_vcp_connected = HM_ADAPT_LE_SVC_IS_CONNECTED(con_lid, HM_ADAPT_SVC_TYPE_VCP);
        bool is_ccp_connected = HM_ADAPT_LE_SVC_IS_CONNECTED(con_lid, HM_ADAPT_SVC_TYPE_CCP);
        bool is_lea_ctrl_connected = is_mcp_connected && is_vcp_connected;

        g_hm_adapt_le_svc_info[con_lid].svc_bfs = 0;

        if (is_mcp_connected)
        {
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_MEDIA_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(con_lid, 0));
        }

        if (is_lea_ctrl_connected)
        {
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_CONTROL_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(con_lid, 0));
        }

        if (is_ccp_connected)
        {
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_CALL_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(con_lid, 0));
        }

        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(con_lid, state.err_code));
    }
    break;
    default:
        break;
    }
}

static void hm_adapt_lea_adv_state_changed_cb(bt_lea_adv_state_t state, bt_lea_adv_type_t type)
{
    if (type == BT_LEA_ADV_RECONNECT)
    {
        switch (state)
        {
        case BT_LEA_ADV_START:
        {
            HM_ADAPT_SEND_MESSAGE_0(HM_LIB_MSG_LEA_ENTRY_RECONNECTING);
        }
        break;
        case BT_LEA_ADV_STOP:
        {
            HM_ADAPT_SEND_MESSAGE_0(HM_LIB_MSG_LEA_EXIT_RECONNECTING);
        }
        break;
        case BT_LEA_ADV_FAILED:
        {
        }
        break;
        }
    }
}

static void hm_adapt_lea_mcp_mcc_set_cfg_cmp_cb(uint8_t con_lid)
{
    if (HM_ADAPT_LE_SVC_IS_CONNECTED(con_lid, HM_ADAPT_SVC_TYPE_MCP))
    {
        return;
    }

    HM_ADAPT_LE_SVC_STATE_SET(con_lid, HM_ADAPT_SVC_TYPE_MCP, HM_ADAPT_SVC_STATE_CONNECTED);
    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_MEDIA_CONNECTED, con_lid);

    if (HM_ADAPT_LE_SVC_IS_CONNECTED(con_lid, HM_ADAPT_SVC_TYPE_VCP))
    {
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_CONTROL_CONNECTED, con_lid);
    }
}

static void hm_adapt_lea_media_svc_changed_cb(uint8_t con_lid)
{
    if (HM_ADAPT_LE_SVC_IS_DISCONNECTED(con_lid, HM_ADAPT_SVC_TYPE_MCP))
    {
        return;
    }

    HM_ADAPT_LE_SVC_STATE_SET(con_lid, HM_ADAPT_SVC_TYPE_MCP, HM_ADAPT_SVC_STATE_DISCONNECTED);
    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_MEDIA_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(con_lid, 0));

    if (HM_ADAPT_LE_SVC_IS_CONNECTED(con_lid, HM_ADAPT_SVC_TYPE_VCP))
    {
        HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_CONTROL_DISCONNECTED, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(con_lid, 0));
    }
}

static void hm_adapt_lea_media_state_changed_cb(uint8_t con_lid, uint8_t media_state)
{
    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_MEDIA_STATE_UPDATE, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(con_lid, media_state));
}

static void hm_adapt_lea_volume_changed_cb(uint8_t con_lid, uint8_t volume)
{
    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_CONTROL_VOLUME_UPDATE, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(con_lid, volume));
}

static void hm_adapt_lea_vcs_cccd_written_cb(uint8_t con_lid, bool ntf_enable)
{
    uint8_t new_state = ntf_enable ? HM_ADAPT_SVC_STATE_CONNECTED : HM_ADAPT_SVC_STATE_DISCONNECTED;

    if (HM_ADAPT_LE_SVC_STATE_GET(con_lid, HM_ADAPT_SVC_TYPE_VCP) == new_state)
    {
        return;
    }

    HM_ADAPT_LE_SVC_STATE_SET(con_lid, HM_ADAPT_SVC_TYPE_VCP, new_state);

    if (HM_ADAPT_LE_SVC_IS_CONNECTED(con_lid, HM_ADAPT_SVC_TYPE_MCP))
    {
        HM_ADAPT_SEND_MESSAGE_1(ntf_enable ? HM_LIB_MSG_LEA_CONTROL_CONNECTED : HM_LIB_MSG_LEA_CONTROL_DISCONNECTED, con_lid);
    }
}

static void hm_adapt_lea_call_svc_changed_cb(uint8_t con_lid)
{
    HM_ADAPT_LE_SVC_STATE_SET(con_lid, HM_ADAPT_SVC_TYPE_CCP, HM_ADAPT_SVC_STATE_DISCONNECTED);
    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_CALL_DISCONNECTED, con_lid);
}

static void hm_adapt_lea_call_state_changed_cb(uint8_t con_lid, uint8_t call_state)
{
    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_CALL_STATE_UPDATE, HM_ADAPT_PARAM_2_8BITS_TO_16BITS(con_lid, call_state));
}

static void hm_adapt_lea_ccp_tbc_set_cfg_cmp_cb(uint8_t con_lid)
{
    if (HM_ADAPT_LE_SVC_IS_CONNECTED(con_lid, HM_ADAPT_SVC_TYPE_CCP))
    {
        return;
    }

    HM_ADAPT_LE_SVC_STATE_SET(con_lid, HM_ADAPT_SVC_TYPE_CCP, HM_ADAPT_SVC_STATE_CONNECTED);
    HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_LEA_CALL_CONNECTED, con_lid);
}

static void hm_adapt_lea_ase_codec_cfg_value_ind_cb(const uint8_t codec)
{
    switch (codec) {
        case CODEC_FORMAT_mSBC:
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_AUDIO_DECODER_TYPE, HM_CODEC_TYPE_mSBC);
            break;
        case CODEC_FORMAT_LC3:
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_AUDIO_DECODER_TYPE, HM_CODEC_TYPE_LC3);
            break;
        default:
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_AUDIO_DECODER_TYPE, HM_CODEC_TYPE_UNKNOWN);
            break;
    }
}

static void hm_adapt_lea_event_handler(const bt_lea_evt_packet_t *p_evt_pkt)
{
    bt_lea_evt_header_t *p_evt_header = (bt_lea_evt_header_t *)p_evt_pkt;

    TRACE(0, "[%s] event: %d", __func__, p_evt_header->type);

    switch (p_evt_header->type)
    {
    case BT_LEA_EVT_MOB_CONNECTION_STATE:
    {
        hm_adapt_lea_connection_state_cb(p_evt_pkt->lea_mob_connection_state.conidx, p_evt_pkt->lea_mob_connection_state.state);
    }
    break;
    case BT_LEA_EVT_ADV_STATE:
    {
        hm_adapt_lea_adv_state_changed_cb(p_evt_pkt->lea_adv_state_changed.adv_state, p_evt_pkt->lea_adv_state_changed.adv_type);
    }
    break;
    case BT_LEA_EVT_MCP_MCC_SET_CFG_CMP_IND:
    {
        hm_adapt_lea_mcp_mcc_set_cfg_cmp_cb(p_evt_pkt->lea_mcp_mcc_set_cfg_cmp_ind.con_lid);
    }
    break;
    case BT_LEA_EVT_MCP_MCC_CHAR_VALUE:
    {
        if (p_evt_pkt->lea_mcp_mcc_char_value.char_type == 12)
        {
            hm_adapt_lea_media_state_changed_cb(p_evt_pkt->lea_mcp_mcc_char_value.con_lid, *p_evt_pkt->lea_mcp_mcc_char_value.val);
        }
    }
    break;
    case BT_LEA_EVT_VOL_CHANGED:
    {
        hm_adapt_lea_volume_changed_cb(p_evt_pkt->lea_vol_changed.con_lid, p_evt_pkt->lea_vol_changed.volume);
    }
    break;
    case BT_LEA_EVT_CALL_STATE_CHANGE:
    {
        hm_adapt_lea_call_state_changed_cb(p_evt_pkt->lea_call_state_change.con_lid,
            ((bts_lea_ccp_single_call_info_t *)p_evt_pkt->lea_call_state_change.param)->state);
    }
    break;
    case BT_LEA_EVT_CALL_SVC_CHANGED_IND:
    {
        hm_adapt_lea_call_svc_changed_cb(p_evt_pkt->lea_call_svc_changed_ind.con_lid);
    }
    break;
    case BT_LEA_EVT_VCP_VCS_CCCD_WRITTEN_IND:
    {
        hm_adapt_lea_vcs_cccd_written_cb(p_evt_pkt->lea_vcp_vcs_cccd_written_ind.con_lid, p_evt_pkt->lea_vcp_vcs_cccd_written_ind.ntf_enable);
    }
    break;
    case BT_LEA_EVT_MCP_MCC_SVC_CHANGED_IND:
    {
        hm_adapt_lea_media_svc_changed_cb(p_evt_pkt->lea_mcp_mcc_svc_changed_ind.con_lid);
    }
    break;
    case BT_LEA_EVT_CCP_TBC_SET_CFG_CMP_IND:
    {
        hm_adapt_lea_ccp_tbc_set_cfg_cmp_cb(p_evt_pkt->lea_ccp_tbc_set_cfg_cmp_ind.con_lid);
    }
    break;
    case BT_LEA_EVT_ASE_CODEC_CFG_VALUE_IND:
    {
        hm_adapt_lea_ase_codec_cfg_value_ind_cb(p_evt_pkt->lea_ase_codec_cfg_value_ind.codec_id.codec_id[0]);
    }
    break;
    default:
    {
    }
    break;
    }
}

static uint8_t hm_adapter_lea_adv_data_prepare_cb(uint8_t *p_data, uint8_t max_len) {
    uint8_t adv_data[] = { HM_DUAL_MODE_ADV_EXTRA_DATA };
    memcpy(p_data, adv_data, sizeof(adv_data));
    return sizeof(adv_data);
}

#endif // * BLE_AUDIO_ENABLED

void hm_adapt_le_event_handler(bt_ble_conn_evt_t *event, void *output)
{
    switch (event->evt_type)
    {
        case BT_BLE_LINK_CONNECTED_EVENT:
        {
            HM_ADAPT_SEND_MESSAGE_4(HM_LIB_MSG_BLE_CONNECTED, event->p.connect_handled.connhdl,
                                    *((uint32_t *)&(event->p.connect_handled.peer_bdaddr.addr[2])),
                                    *((uint16_t *)&(event->p.connect_handled.peer_bdaddr.addr[0])),
                                    event->p.connect_handled.peer_bdaddr.addr_type);
        }
        break;
        case BT_BLE_CONNECT_BOND_FAIL_EVENT:
        {
            uint16_t connhdl = bta_ble_get_conhdl_by_conidx(event->p.connect_bond_handled.conidx);
            ble_bdaddr_t ble_addr;
            bta_ble_get_addr_by_conidx(event->p.connect_bond_handled.conidx, &ble_addr);
            HM_ADAPT_SEND_MESSAGE_4(HM_LIB_MSG_BLE_ENCRYPT, connhdl,
                                    *((uint32_t *)&(ble_addr.addr[2])),
                                    *((uint16_t *)&(ble_addr.addr[0])),
                                    false);
        }
        break;
        case BT_BLE_CONNECT_ENCRYPT_EVENT:
        {
            uint16_t connhdl = bta_ble_get_conhdl_by_conidx(event->p.connect_encrypt_handled.conidx);
            ble_bdaddr_t ble_addr;
            bta_ble_get_addr_by_conidx(event->p.connect_encrypt_handled.conidx, &ble_addr);
            HM_ADAPT_SEND_MESSAGE_4(HM_LIB_MSG_BLE_ENCRYPT, connhdl,
                                    *((uint32_t *)&(ble_addr.addr[2])),
                                    *((uint16_t *)&(ble_addr.addr[0])),
                                    true);
        }
        break;
        case BT_BLE_DISCONNECT_EVENT:
        {
            HM_ADAPT_SEND_MESSAGE_4(HM_LIB_MSG_BLE_DISCONNECTED, event->p.disconnect_handled.connhdl,
                                    *((uint32_t *)&(event->p.disconnect_handled.peer_bdaddr.addr[2])),
                                    *((uint16_t *)&(event->p.disconnect_handled.peer_bdaddr.addr[0])),
                                    event->p.disconnect_handled.errCode);
        }
        break;
        case BT_BLE_CONN_PARAM_UPDATE_SUCCESSFUL_EVENT:
        {
            uint16_t connhdl = bta_ble_get_conhdl_by_conidx(event->p.conn_param_update_successful_handled.conidx);
            uint16_t conn_inerval = event->p.conn_param_update_successful_handled.con_interval;
            uint16_t conn_latency = event->p.conn_param_update_successful_handled.con_latency;
            uint16_t supervision_timeout = event->p.conn_param_update_successful_handled.sup_to;
            HM_ADAPT_SEND_MESSAGE_2(HM_LIB_MSG_BLE_CONN_PARAM_UPDATED,
                                    HM_ADAPT_PARAM_2_16BITS_TO_32BITS(connhdl, conn_inerval),
                                    HM_ADAPT_PARAM_2_16BITS_TO_32BITS(conn_latency, supervision_timeout));
        }
        break;
        case BT_BLE_MTU_EXECHANGE_EVENT:
        {
            uint16_t connhdl = bta_ble_get_conhdl_by_conidx(event->p.mtu_exec_handled.conidx);
            HM_ADAPT_SEND_MESSAGE_1(HM_LIB_MSG_BLE_MTU_EXCHANGE,
                                    HM_ADAPT_PARAM_2_16BITS_TO_32BITS(connhdl, event->p.mtu_exec_handled.mtu));
        }
        break;
        case BT_BLE_SMP_PAIRING_CMP_EVENT:
        {
            if (!event->p.pairing_cmp_handled.err_code)
            {
                uint16_t connhdl = bta_ble_get_conhdl_by_conidx(event->p.pairing_cmp_handled.conidx);
                ble_bdaddr_t ble_addr;
                bta_ble_get_addr_by_conidx(event->p.pairing_cmp_handled.conidx, &ble_addr);
                HM_ADAPT_SEND_MESSAGE_3(HM_LIB_MSG_BLE_PAIRING_DONE, connhdl,
                                        *((uint32_t *)&(ble_addr.addr[2])),
                                        *((uint16_t *)&(ble_addr.addr[0])));
            }
        }
        break;
        default:
        {
        }
        break;
    }
}

int hm_adapt_le_setup(void)
{
    bta_ble_register_event_callback(hm_adapt_le_event_handler);
#if BLE_AUDIO_ENABLED
    bta_lea_register_event_callback(hm_adapt_lea_event_handler);
    bta_lea_adv_customer_data_prepare_cb_register(hm_adapter_lea_adv_data_prepare_cb);
#endif
    return 0;
}


/* >>>>>> >>>>>> HM Adapter API >>>>>> >>>>>> */

uint8_t hm_adapt_ble_get_local_addr(uint8_t *addr)
{
    if (NULL == addr) return 0xFF;
    ble_bdaddr_t bleAddr = { 0 };
    bta_ble_get_local_addr(&bleAddr);
    memcpy(addr, bleAddr.addr, BT_BD_ADDR_LEN);
    return 0;
}

uint8_t hm_adapt_ble_get_addr_by_devid(uint8_t conidx, uint8_t *addr, uint8_t *addr_type)
{
    uint8_t error_code = 0;
    ble_bdaddr_t bleAddr;

    error_code = bta_ble_get_addr_by_conidx(conidx, &bleAddr);
    if (error_code)
    {
        memcpy(addr, bleAddr.addr, BT_BD_ADDR_LEN);
        *addr_type = bleAddr.addr_type;
    }

    return error_code;
}

uint16_t hm_adapt_ble_get_conhdl_by_devid(uint8_t conidx)
{
    return bta_ble_get_conhdl_by_conidx(conidx);
}

uint8_t hm_adapt_ble_disconn(uint8_t *addr)
{
    HM_LOG_D("%s", __func__);
    bt_bdaddr_t bdaddr;
    memcpy(bdaddr.address, addr, BT_ADDRESS_LEN);
    hm_adapt_if_remove_lea_device(&bdaddr);
    return 0;
}

uint8_t hm_adapt_ble_reconn(uint8_t *addr, uint8_t timeout)
{
    HM_LOG_D("%s", __func__);
    bt_bdaddr_t bdaddr;
    memcpy(bdaddr.address, addr, BT_ADDRESS_LEN);
    hm_adapt_if_connect_lea_device(&bdaddr, timeout);
    return 0;
}

#define HM_BLE_APP_ACTV_USER    (BT_BLE_GAP_ADV_ACTIVITY_USER_1)
#define HM_BLE_APP_ADV_USER     (BT_BLE_GAP_ADV_USER_BLE_CUSTOMER_0)

#define HM_BLE_DONGLE_ACTV_USER (BT_BLE_GAP_ADV_ACTIVITY_USER_2)
#define HM_BLE_DONGLE_ADV_USER  (BT_BLE_GAP_ADV_USER_BLE_CUSTOMER_1)

static bt_ble_gap_adv_type_t hm_adv_type_from_params(bool connectable, bool scannable, bool use_legacy_pdu)
{
    if (connectable && !scannable) {
        return use_legacy_pdu ? BT_GAP_ADV_TYPE_UNDIRECT : BT_GAP_ADV_TYPE_CONN_EXT_ADV;
    } else if (!connectable && scannable) {
        return BT_GAP_ADV_TYPE_NON_CONN_SCAN;
    } else if (connectable && scannable) {
        return BT_GAP_ADV_TYPE_UNDIRECT;
    } else {
        return BT_GAP_ADV_TYPE_NON_CONN_NON_SCAN;
    }
}

uint8_t hm_adapt_ble_appadv_set(const hm_ble_adv_param_t *param, const uint8_t *adv_data, uint8_t adv_data_len)
{
    if (param == NULL)
    {
        HM_LOG_E("%s param is NULL", __func__);
        return 0xFF;
    }
    if (adv_data_len > 256)
    {
        HM_LOG_E("%s data too long (%d bytes), cannot set", __func__, adv_data_len);
        return 0xFF;
    }
    bt_ble_gap_cus_adv_param_t adv_param = {
        .actv_user = HM_BLE_APP_ACTV_USER,
        .adv_user = HM_BLE_APP_ADV_USER,
        .own_addr_type = (param->own_addr_type == BLUETOOTH_ADDR_PUBLIC) ? BT_BLE_GAP_ADV_PUBLIC_STATIC : BT_BLE_GAP_ADV_RPA,
        .adv_interval_ms = param->adv_interval_ms,
        .adv_type = hm_adv_type_from_params(param->connectable, param->scannable, param->use_legacy_pdu),
        .adv_mode = param->use_legacy_pdu ? BT_GAP_ADV_MODE_LEGACY : BT_GAP_ADV_MODE_EXTENDED,
        .adv_data = adv_data,
        .adv_data_size = adv_data_len,
    };
    HM_LOG_D("%s connectable=%d scannable=%d use_legacy=%d adv_type=%d adv_mode=%d",
             __func__, param->connectable, param->scannable, param->use_legacy_pdu,
             adv_param.adv_type, adv_param.adv_mode);
    bta_ble_custom_adv_write_info(&adv_param);
    return 0;
}

uint8_t hm_adapt_ble_appadv_start(void)
{
    HM_LOG_D("%s", __func__);
    bta_ble_custom_adv_start(HM_BLE_APP_ACTV_USER);
    return 0;
}

uint8_t hm_adapt_ble_appadv_stop(void)
{
    HM_LOG_D("%s", __func__);
    bta_ble_custom_adv_stop(HM_BLE_APP_ACTV_USER);
    return 0;
}

uint8_t hm_adapt_ble_dongleadv_set(const hm_ble_adv_param_t *param, const uint8_t *adv_data, uint8_t adv_data_len)
{
    if (param == NULL)
    {
        HM_LOG_E("%s param is NULL", __func__);
        return 0xFF;
    }
    if (adv_data_len > 256)
    {
        HM_LOG_E("%s data too long (%d bytes), cannot set", __func__, adv_data_len);
        return 0xFF;
    }
    bt_ble_gap_cus_adv_param_t adv_param = {
        .actv_user = HM_BLE_DONGLE_ACTV_USER,
        .adv_user = HM_BLE_DONGLE_ADV_USER,
        .own_addr_type = (param->own_addr_type == BLUETOOTH_ADDR_PUBLIC) ? BT_BLE_GAP_ADV_PUBLIC_STATIC : BT_BLE_GAP_ADV_RPA,
        .adv_interval_ms = param->adv_interval_ms,
        .adv_type = hm_adv_type_from_params(param->connectable, param->scannable, param->use_legacy_pdu),
        .adv_mode = param->use_legacy_pdu ? BT_GAP_ADV_MODE_LEGACY : BT_GAP_ADV_MODE_EXTENDED,
        .adv_data = adv_data,
        .adv_data_size = adv_data_len,
    };
    HM_LOG_D("%s connectable=%d scannable=%d use_legacy=%d adv_type=%d adv_mode=%d",
             __func__, param->connectable, param->scannable, param->use_legacy_pdu,
             adv_param.adv_type, adv_param.adv_mode);
    bta_ble_custom_adv_write_info(&adv_param);
    return 0;
}

uint8_t hm_adapt_ble_dongleadv_start(void)
{
    HM_LOG_D("%s", __func__);
    bta_ble_custom_adv_start(HM_BLE_DONGLE_ACTV_USER);
    return 0;
}

uint8_t hm_adapt_ble_dongleadv_stop(void)
{
    HM_LOG_D("%s", __func__);
    bta_ble_custom_adv_stop(HM_BLE_DONGLE_ACTV_USER);
    return 0;
}

uint8_t hm_adapt_lea_music_operate(int (*func)(const ble_bdaddr_t *addr), const char *name)
{
    ble_bdaddr_t addr;
    int status = 0xFF;

    if (hm_adapt_if_get_active_lea_device(&addr))
    {
        status = func(&addr);
    }

    HM_LOG_D("%s %d", name, status);

    return status;
}

uint8_t hm_adapt_lea_music_play(void)
{
    return hm_adapt_lea_music_operate(bta_lea_mcp_media_play, __func__);
}

uint8_t hm_adapt_lea_music_pause(void)
{
    return hm_adapt_lea_music_operate(bta_lea_mcp_media_pause, __func__);
}

uint8_t hm_adapt_lea_music_forward(void)
{
    return hm_adapt_lea_music_operate(bta_lea_mcp_media_fast_fw, __func__);
}

uint8_t hm_adapt_lea_music_backward(void)
{
    return hm_adapt_lea_music_operate(bta_lea_mcp_media_fast_rw, __func__);
}

uint8_t hm_adapt_lea_volume_up(void)
{
    return hm_adapt_lea_music_operate(bta_lea_vcp_volume_up, __func__);
}

uint8_t hm_adapt_lea_volume_down(void)
{
    return hm_adapt_lea_music_operate(bta_lea_vcp_volume_down, __func__);
}

uint8_t hm_adapt_lea_next_track(void)
{
    return hm_adapt_lea_music_operate(bta_lea_mcp_media_next_track, __func__);
}

uint8_t hm_adapt_lea_prev_track(void)
{
    return hm_adapt_lea_music_operate(bta_lea_mcp_media_prev_track, __func__);
}

/* <<<<<< <<<<<< HM Adapter API <<<<<< <<<<<< */

#endif // CUSTOMER_ADAPTER_HM_SUPPORT
