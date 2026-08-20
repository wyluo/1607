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
#if (BLE_AUDIO_ENABLED)

#include "oppo_lea_adapter.h"
#include "nvrecord_ble.h"

#include "hal_trace.h"
#include "cmsis_os.h"
#include "string.h"

#include "bta_ble_api.h"
#include "bta_lea_api.h"
#include "bta_bt_api.h"

/* CONSTANT DEFINITION */
#define BONDED_WITH_LEA_SWITCH 8

/* GLOBAL VARIABLE DECLARATION */
struct oppo_lea_adapt_environment
{
    bool initialized;
} oppo_lea_adpt_env = {0};

/* FUNCTION DECLARATION */

static void oppo_lea_adapt_ase_state_status_ind(uint8_t con_lid, uint8_t ase_lid, bt_lea_ascs_ase_state_t state)
{

}

static void oppo_lea_adapt_media_state_changed_ind(uint8_t con_lid, bt_lea_mcp_playback_state_t media_state)
{

}

static void oppo_lea_adapt_cis_established_ind(const bt_lea_cis_info_t *ascs_cis_established)
{

}

static void oppo_lea_adapt_cis_disconnected_ind(uint8_t con_lid, uint8_t cig_id, uint8_t cis_id, uint8_t reason)
{

}

static void oppo_lea_adapt_mcp_set_cfg_cmp_ind(uint8_t con_lid, uint8_t media_lid, uint8_t char_type, uint8_t err_code)
{

}

static void oppo_lea_adapt_vcp_vcs_cccd_written_ind(uint8_t con_lid, uint8_t char_type)
{

}

static void oppo_lea_adapt_vcp_vcs_vol_changed_ind(uint8_t con_lid, uint8_t volume, uint8_t mute)
{

}

static void oppo_lea_adapt_tmap_role_value_ind(uint8_t con_lid, uint8_t err_code, uint16_t role_bf)
{

}

static void oppo_lea_adapt_pacs_reg_ntf_by_phone_ind(uint8_t con_lid)
{

}

static void oppo_lea_adapt_mob_conn_state_ind(uint8_t con_lid, const bt_lea_conn_state_t *p_conn_state)
{

}

static void oppo_lea_adapt_event_callback(const bt_lea_evt_packet_t *evt_pkt)
{
    bt_lea_evt_header_t *evt_header = (bt_lea_evt_header_t *)evt_pkt;

    TRACE(0, "[%s] event: %d", __func__, evt_header->type);

    switch (evt_header->type)
    {
        case BT_LEA_EVT_VOL_CHANGED:
        {
            oppo_lea_adapt_vcp_vcs_vol_changed_ind(evt_pkt->lea_vol_changed.con_lid, evt_pkt->lea_vol_changed.volume, evt_pkt->lea_vol_changed.mute);
            break;
        }
        case BT_LEA_EVT_VCP_VCS_CCCD_WRITTEN_IND:
        {
            oppo_lea_adapt_vcp_vcs_cccd_written_ind(evt_pkt->lea_vcp_vcs_cccd_written_ind.con_lid, evt_pkt->lea_vcp_vcs_cccd_written_ind.char_type);
            break;
        }
        case BT_LEA_EVT_STREAM_STATUS_CHANGED:
        {
            oppo_lea_adapt_ase_state_status_ind(evt_pkt->lea_stream_state.con_lid, evt_pkt->lea_stream_state.ase_lid, evt_pkt->lea_stream_state.curr_state);
            break;
        }
        case BT_LEA_EVT_MCP_MCC_CHAR_VALUE:
        {
            if (evt_pkt->lea_mcp_mcc_char_value.char_type != 12)
            {
                break;
            }

            bt_lea_mcp_playback_state_t state = (bt_lea_mcp_playback_state_t)(evt_pkt->lea_mcp_mcc_char_value.val_len ? *evt_pkt->lea_mcp_mcc_char_value.val : 0);

            oppo_lea_adapt_media_state_changed_ind(evt_pkt->lea_mcp_mcc_char_value.con_lid, state);
            break;
        }
        case BT_LEA_EVT_PACS_CCCD_WRITTEN_IND:
        {
            oppo_lea_adapt_pacs_reg_ntf_by_phone_ind(evt_pkt->lea_pacs_cccd_written_ind.con_lid);
            break;
        }
        case BT_LEA_EVT_CIS_ESTABLISHED_IND:
        {
            oppo_lea_adapt_cis_established_ind(evt_pkt->lea_cis_established_ind.p_cis_estb);
            break;
        }
        case BT_LEA_EVT_CIS_DISCONNECTED_IND:
        {
            oppo_lea_adapt_cis_disconnected_ind(evt_pkt->lea_cis_disconnected_ind.con_lid,
                                                evt_pkt->lea_cis_disconnected_ind.cig_id,
                                                evt_pkt->lea_cis_disconnected_ind.cis_id,
                                                evt_pkt->lea_cis_disconnected_ind.reason);
            break;
        }
        case BT_LEA_EVT_MCP_MCC_SET_CFG_CMP_IND:
        {
            oppo_lea_adapt_mcp_set_cfg_cmp_ind(evt_pkt->lea_mcp_mcc_set_cfg_cmp_ind.con_lid,
                                               evt_pkt->lea_mcp_mcc_set_cfg_cmp_ind.media_lid,
                                               evt_pkt->lea_mcp_mcc_set_cfg_cmp_ind.char_type,
                                               evt_pkt->lea_mcp_mcc_set_cfg_cmp_ind.err_code);
            break;
        }
        case BT_LEA_EVT_TMAP_READ_ROLE_CMP_IND:
        {
            oppo_lea_adapt_tmap_role_value_ind(evt_pkt->lea_tmap_read_role_cmp_ind.con_lid,
                                               evt_pkt->lea_tmap_read_role_cmp_ind.err_code,
                                               evt_pkt->lea_tmap_read_role_cmp_ind.role_bf);
            break;
        }
        case BT_LEA_EVT_MOB_CONNECTION_STATE:
        {
            oppo_lea_adapt_mob_conn_state_ind(evt_pkt->lea_mob_connection_state.conidx,
                                              &(evt_pkt->lea_mob_connection_state.state));
            break;
        }
        default:
        {
            // DEBUG_WARNING(0, "%s invalid evt!", __func__);
        } break;
    }
}

static void oppo_lea_adapt_addr_build(ble_bdaddr_t *bd_addr, const uint8_t *pBdAddr)
{
    bd_addr->addr_type = 0;
    memcpy(bd_addr->addr, pBdAddr, sizeof(bd_addr->addr));
}

/* FUNCTIONS */
void oppo_lea_adapt_init(void)
{
    if (oppo_lea_adpt_env.initialized == true)
    {
        return;
    }

    oppo_lea_adpt_env.initialized = true;

    bta_lea_register_event_callback(oppo_lea_adapt_event_callback);
}

void oppo_lea_adapt_deinit(void)
{
    oppo_lea_adpt_env.initialized = false;
}

bool oppo_lea_adapt_nv_record_get_lea_switch_state(const uint8_t *pBdAddr, uint8_t *switch_state)
{
    NV_RECORD_PAIRED_BLE_DEV_INFO_T *find_ptr = nv_record_blerec_get_ptr();

    if ((!find_ptr) || (0 == find_ptr->saved_list_num))
    {
        TRACE(0, "%s find data failed, ptr:%p", __func__, find_ptr);
        return false;
    }

    for (uint8_t find_index = 0; find_index < find_ptr->saved_list_num; find_index++)
    {
        if (!memcmp(find_ptr->ble_nv[find_index].pairingInfo.peer_addr.addr, pBdAddr, BLE_ADDR_SIZE))
        {
            *switch_state = get_bit(find_ptr->ble_nv[find_index].pairingInfo.bond_info_bf, BONDED_WITH_LEA_SWITCH);
            TRACE(0, "%s READ PEER DEVICE LEA SWITCH :%x", __func__, *switch_state);
            return true;
        }
    }

    return false;
}

bool oppo_lea_adapt_nv_record_set_lea_switch_state(const uint8_t *pBdAddr, uint8_t switch_state)
{
    NV_RECORD_PAIRED_BLE_DEV_INFO_T *find_ptr = nv_record_blerec_get_ptr();

    if ((NULL == find_ptr) || (0 == find_ptr->saved_list_num))
    {
        TRACE(0, "%s find data failed, ptr:%p", __func__, find_ptr);
        return false;
    }

    for (uint8_t find_index = 0; find_index < find_ptr->saved_list_num; find_index++)
    {
        if (!memcmp(find_ptr->ble_nv[find_index].pairingInfo.peer_addr.addr, pBdAddr, BLE_ADDR_SIZE))
        {
            uint32_t lock = nv_record_pre_write_operation();
            if (switch_state)
            {
                set_bit(find_ptr->ble_nv[find_index].pairingInfo.bond_info_bf, BONDED_WITH_LEA_SWITCH);
            }
            else
            {
                clr_bit(find_ptr->ble_nv[find_index].pairingInfo.bond_info_bf, BONDED_WITH_LEA_SWITCH);
            }
            nv_record_post_write_operation(lock);
            nv_record_update_runtime_userdata();
            TRACE(0, "%s WRITE PEER DEVICE LEA SWITCH :%x", __func__, switch_state);
            return true;
        }
    }
    return false;
}

uint8_t oppo_lea_adapt_get_lea_call_state(const uint8_t *pBdAddr)
{
    ble_bdaddr_t bd_addr = {{0}, 0};
    bt_lea_call_info_t calls[BT_LEA_CALL_LIST_SIZE_MAX];

    oppo_lea_adapt_addr_build(&bd_addr, pBdAddr);

    return bta_lea_ccp_get_call_state(&bd_addr, calls);
}

bool oppo_lea_adapt_3way_call_hold_active_and_accept_other(const uint8_t *pBdAddr)
{
    ble_bdaddr_t bd_addr = {{0}, 0};
    bt_lea_call_info_t calls[BT_LEA_CALL_LIST_SIZE_MAX];

    oppo_lea_adapt_addr_build(&bd_addr, pBdAddr);

    uint8_t call_state = bta_lea_ccp_get_call_state(&bd_addr, calls);

    if (call_state != BT_LEA_COM_CALL_STATE_THREE_WAY_INCOMING)
    {
        return false;
    }

    if (bta_lea_ccp_call_hold(&bd_addr, calls[0].call_id) == 0)
    {
        return (bta_lea_ccp_call_answer(&bd_addr, calls[1].call_id) == 0);
    }

    return false;
}

bool oppo_lea_adapt_3way_call_keep_active_and_release_other(const uint8_t *pBdAddr)
{
    ble_bdaddr_t bd_addr = {{0}, 0};
    bt_lea_call_info_t calls[BT_LEA_CALL_LIST_SIZE_MAX];

    oppo_lea_adapt_addr_build(&bd_addr, pBdAddr);

    uint8_t call_state = bta_lea_ccp_get_call_state(&bd_addr, calls);

    if (call_state != BT_LEA_COM_CALL_STATE_THREE_WAY_INCOMING &&
            call_state != BT_LEA_COM_CALL_STATE_THREE_WAY_HOLD_CALLING)
    {
        return false;
    }

    return (bta_lea_ccp_call_terminate(&bd_addr, calls[1].call_id) == 0);
}

bool oppo_lea_adapt_check_is_lea_connected(const uint8_t *pBdAddr)
{
    ble_bdaddr_t bd_addr = {{0}, 0};

    oppo_lea_adapt_addr_build(&bd_addr, pBdAddr);

    return bta_lea_is_lea_connected(&bd_addr);
}

bool oppo_lea_adapt_is_remote_support_lea(const uint8_t *pBdAddr)
{
    if (pBdAddr == NULL)
    {
        return false;
    }

    return bta_is_remote_support_lea((bt_bdaddr_t *)pBdAddr);
}

void oppo_lea_adapt_lea_feature_control(bool enable)
{
    bta_lea_enable_le_audio_feature(enable);
}

#endif /* BLE_AUDIO_ENABLED */
